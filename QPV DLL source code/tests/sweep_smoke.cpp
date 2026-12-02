// Compiles the shipped duplicate-search block out of dupes-search.h against minimal
// Windows shims and exercises it end to end, so a syntax error, a type error or a
// broken result contract is caught here rather than on the MSVC box.
// Built with -fopenmp, so the "#pragma omp parallel for" clause is parsed too.
//
// The block tested spans popcount64() .. dupesScanEnd(), i.e. buildHamMask,
// hammingDistance, msdSumSquares, msdScore, decodeFingerprintBlob/Chunk, the pair
// fetch, the per-group sweep and the whole-scan cursor. It is text-sliced by
// run-tests.sh.
//
// The load-bearing test here is scanMatchesPerGroupSweep(): dupesScanStep() walks the
// whole candidate set from one entry point under a time budget, and the only thing
// keeping its cursor arithmetic honest is that it must produce, byte for byte, what the
// simple one-group-per-call dupesSweepPairs() produces.
//
// Two more invariants belong to the parallel sweep and are checked here as well:
//   - scanIsThreadCountIndependent(): the same candidate set must come back identical
//     whatever the team size is, down to a one-thread run. The pairs are collected into
//     one buffer per thread and concatenated in PLANNING order, so nothing about the
//     output may depend on who took which item or who finished first. It also requires the
//     sweep to really run wide when it is not pinned - dupesScanState.threads is the same
//     number the application's tooltip shows, so a build that quietly swept on one core
//     fails here rather than in front of a user;
//   - sweepReallocatesRarely(): the pair list must grow geometrically, not once per
//     batch. reserve() honours its request exactly, so the "reserve(size() + found)" this
//     replaced re-allocated and copied the whole accumulated list on every batch, which
//     is quadratic - 160 seconds of copying against 1.2 seconds of comparing on a scan
//     that yields seven million pairs. Nothing about the RESULT changes when that comes
//     back, so the capacity is what has to be watched.
//
// written by Marius Șucan with Claude Opus 5

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>
#include <emmintrin.h>

typedef unsigned int       UINT;
typedef unsigned long long UINT64;
typedef long long          INT64;
typedef int                INT;
typedef int                LONG;      // Windows LONG is 32-bit; "long" here is 64-bit
#define DLL_API extern "C"
#define DLL_CALLCONV
#define QPV_FORCEINLINE inline __attribute__((always_inline))

__attribute__((unused)) static void fnOutputDebug(std::string) {}
#define QPV_DBG(...) fnOutputDebug(__VA_ARGS__)

#include "header_extract.h"    // verbatim from dupes-search.h

// dupesScanEnd() and dupesClearPairs() forward-declare this so a scan can hand back its
// candidate rows without the sweep knowing where they came from. The query engine that
// defines it is not part of this test; query_engine.cpp covers that half.
void dupesQueryFreeRows() {}

#include "block_extract.cpp"   // verbatim from dupes-search.h

// ------------------------------------------------------------------------------------

static int failures = 0;

static void check(bool ok, const char *what) {
    printf("    %-58s %s\n", what, ok ? "ok" : "FAILED");
    if (!ok) failures++;
}

// xorshift, so the cases are the same on every machine and every libc
static UINT64 rngState = 88172645463325252ULL;
static void rngSeed(UINT64 s) { rngState = s ? s : 1; }
static UINT64 rnd64() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 7;
    rngState ^= rngState << 17;
    return rngState;
}
static UINT rndBelow(UINT n) { return (UINT)(rnd64() % n); }

// Fills one fingerprint record with a deterministic pattern; recSeed shifts it so no two
// records are identical (which would make every MSD zero and hide a real error).
static void fillRecord(std::vector<wchar_t> &blob, int rec, int stride, int recSeed) {
    for (int i = 0; i < stride; i++)
        blob[(size_t)rec * stride + i] = (wchar_t)(161 + ((i * 7 + recSeed * 29) % 256));
}

// The pairs used to be drained in 512-record chunks through dupesFetchPairs(). That entry
// point is gone: the sweep now leaves its results in dupesPairsList until dupesClearPairs()
// releases them, and AHK reads them through dupesApplyFilter()/dupesFetchFiltered() instead.
// Every caller below clears before it sweeps, so the whole list is exactly what the sweep
// just produced. dupesPairCount() is the exported view of that same list, so check the two
// agree while we are here - once, because this runs inside the per-case oracle loop.
static std::vector<DupePairRec> drainPairs() {
    static int reported = 0;
    if (!reported && dupesPairCount() != (UINT)dupesPairsList.size())
    {
       reported = 1;
       failures++;
       printf("    %-58s %s\n", "dupesPairCount() matches the pair list", "FAILED");
    }
    return dupesPairsList;
}

// ------------------------------------------------------------------------------------
// Stage 1 contract: what one sweep of one group has to hand back.

static void resultContract() {
    const int stride = 1024;
    const int n = 8;

    // record 3 carries no fingerprint, and its hash matches record 0 so it is forced
    // into pairs - that is the path that must yield the QPV_MSD_NONE sentinel
    UINT64 h[n]   = {1, 1, 3, 1, 0, 7, 1, 1};
    UINT64 fh[n]  = {1, 1, 3, 1, 0, 7, 1, 1};
    UINT   ids[n] = {10, 11, 12, 13, 14, 15, 16, 17};

    std::vector<wchar_t> blob((size_t)n * stride);
    for (int r = 0; r < n; r++)
        fillRecord(blob, r, stride, r);
    for (int i = 0; i < stride; i++)
        blob[(size_t)3 * stride + i] = (wchar_t)160;   // below 161 -> "no fingerprint"

    printf("  one group, one batch\n");
    dupesClearPairs();
    int hoff = 0;
    const UINT got = dupesSweepPairs(h, fh, NULL, ids, blob.data(), n, /*threshold*/ 4,
                                     0, 0, /*inverted*/ 0, /*flipped*/ 0,
                                     /*doMSD*/ 1, /*grayCompressor*/ 1, stride,
                                     /*stepping*/ 100, /*offsetu*/ 0, &hoff);
    check(hoff == n, "hoffset covers every outer index");
    check(got > 0, "the sweep found pairs");

    const std::vector<DupePairRec> ref = drainPairs();
    check(ref.size() == got, "the pair list holds exactly what the sweep counted");

    int sentinelPairs = 0, scoredPairs = 0, badId = 0, badHam = 0;
    for (size_t i = 0; i < ref.size(); i++) {
        const DupePairRec &r = ref[i];
        if (r.idA < 10 || r.idA > 17 || r.idB < 10 || r.idB > 17 || r.idA == r.idB)
           badId++;
        if ((int)r.hamDist >= 4)
           badHam++;
        if (r.idA == 13 || r.idB == 13) {
           if (r.mse == QPV_MSD_NONE) sentinelPairs++;
        } else if (r.mse != QPV_MSD_NONE)
           scoredPairs++;
    }
    check(badId == 0, "every pair references two distinct input IDs");
    check(badHam == 0, "every pair is strictly under the threshold");
    check(sentinelPairs > 0, "a record with no fingerprint scores QPV_MSD_NONE, not 0");
    check(scoredPairs > 0, "pairs with fingerprints get a real MSD score");
    check(dupesHaveMSD() == 1, "dupesHaveMSD() reports a sweep that computed MSD");

    // Batching must be transparent: the same input swept one outer index at a time has
    // to produce the same pairs, in the same order, as one batch covering everything.
    printf("  the same group, one outer index per batch\n");
    dupesClearPairs();
    UINT total = 0;
    int callOffset = 0;
    for (;;) {
        hoff = 0;
        const UINT rz = dupesSweepPairs(h, fh, NULL, ids, blob.data(), n, 4, 0, 0, 0, 0, 1, 1,
                                        stride, /*stepping*/ 0, callOffset, &hoff);
        callOffset += hoff;
        total += rz;
        if (hoff == 0) break;
    }
    check(total == got, "batched sweep finds the same number of pairs");

    const std::vector<DupePairRec> batched = drainPairs();
    check(batched.size() == ref.size(), "batched sweep returns the same record count");
    check(!ref.empty() && memcmp(ref.data(), batched.data(), ref.size() * sizeof(DupePairRec)) == 0,
          "batched sweep is byte-identical to the single-batch run");

    // A group whose fingerprints were never collected must still sweep on the hashes.
    printf("  MSD disabled\n");
    dupesClearPairs();
    hoff = 0;
    const UINT noMsd = dupesSweepPairs(h, fh, NULL, ids, NULL, n, 4, 0, 0, 0, 0,
                                       /*doMSD*/ 0, 1, stride, 100, 0, &hoff);
    check(noMsd == got, "the same pairs are found without fingerprints");
    const std::vector<DupePairRec> nomsd = drainPairs();
    int allSentinel = 1;
    for (size_t i = 0; i < nomsd.size(); i++)
        if (nomsd[i].mse != QPV_MSD_NONE) allSentinel = 0;
    check(allSentinel == 1, "every MSD reads as QPV_MSD_NONE when MSD is off");
    check(dupesHaveMSD() == 0, "and dupesHaveMSD() reports that it computed none");

    // The crop mask must not empty out: an over-wide crop is documented to mean "no
    // crop", because an empty mask makes every distance 0 and every image a duplicate.
    printf("  hash crop mask\n");
    check(buildHamMask(0, 0) == ~0ULL,       "no crop keeps all 64 bits");
    check(buildHamMask(80, 80) == ~0ULL,     "a crop wider than the hash means no crop");
    check(buildHamMask(1, 0) == ~1ULL,       "lCrop drops exactly that many low bits");
    check(popcount64(buildHamMask(2, 3)) == 59, "lCrop + rCrop drop the right count");

    dupesClearPairs();
    check(dupesPairsList.empty() && dupesPixData.empty() && dupesPixStride == 0,
          "dupesClearPairs releases everything");
}

// ------------------------------------------------------------------------------------
// Stage 2: the whole-scan cursor has to reproduce the per-group sweep exactly.

struct ScanCase {
    std::vector<UINT64>  hashes, flipped, inverted;   // inverted may be empty
    std::vector<UINT>    ids;
    std::vector<UINT>    groupStart;    // groups+1 entries
    std::vector<wchar_t> pix;
    int  stride;
    int  threshold;
    int  checkInverted, checkFlipped, doMSD, grayCompressor;
    UINT lCrop, rCrop;
};

// Stands in for the hash of row r's colour negative, derived from the hashes alone so no
// case draws from the RNG for it: usually the complement with a bit or two off, as ties
// and the median make a real one, and every 7th row a near copy of a row just after it,
// so the inverted comparison has matches to find that no complement would give.
static void fillNegatives(ScanCase &K) {
    const size_t n = K.hashes.size();
    K.inverted.resize(n);
    for (size_t r = 0; r < n; r++)
    {
        const UINT64 h = K.hashes[r];
        const UINT64 mix = h * 0x9E3779B97F4A7C15ULL;
        if (r % 7 == 3 && r + 1 < n)
           K.inverted[r] = K.hashes[r + 1 + (size_t)(mix >> 60) % (n - r - 1)] ^ (1ULL << ((mix >> 32) & 63));
        else
           K.inverted[r] = ~h ^ (1ULL << ((mix >> 8) & 63)) ^ ((mix & 1) ? (1ULL << ((mix >> 16) & 63)) : 0ULL);
    }
}

// Builds a candidate set with a realistic group-size distribution: mostly pairs and
// triples, occasionally one large group, plus the odd group of one that the sweep has to
// skip without losing its place.
static ScanCase makeCase(UINT64 seed, UINT groups, int stride) {
    rngSeed(seed);
    ScanCase K;
    K.stride = stride;
    K.threshold = 3 + (int)rndBelow(6);
    K.checkInverted = (rndBelow(4) == 0) ? 1 : 0;
    K.checkFlipped  = (rndBelow(3) == 0) ? 1 : 0;
    K.doMSD         = (rndBelow(4) != 0) ? 1 : 0;
    K.grayCompressor = 1 + (int)rndBelow(4);
    K.lCrop = (rndBelow(5) == 0) ? rndBelow(8) : 0;
    K.rCrop = (rndBelow(5) == 0) ? rndBelow(8) : 0;

    K.groupStart.push_back(0);
    for (UINT g = 0; g < groups; g++)
    {
        UINT m = 1 + rndBelow(4);
        if (rndBelow(12) == 0)
           m = 40 + rndBelow(90);      // one big group, to exercise the block splitter

        // a base hash per group, with a few bits flipped per member, so real pairs exist
        const UINT64 base = rnd64();
        for (UINT i = 0; i < m; i++)
        {
            UINT64 h = base;
            const int flips = (int)rndBelow(6);
            for (int f = 0; f < flips; f++)
                h ^= 1ULL << rndBelow(64);

            K.hashes.push_back(h);
            K.flipped.push_back(h ^ (rndBelow(2) ? 0ULL : 1ULL << rndBelow(64)));
            K.ids.push_back((UINT)K.ids.size() + 1);
        }
        K.groupStart.push_back((UINT)K.hashes.size());
    }

    fillNegatives(K);
    const size_t rows = K.hashes.size();
    K.pix.assign(rows * stride, 0);
    for (size_t r = 0; r < rows; r++)
    {
        if (rndBelow(20) == 0)                          // no fingerprint for this one
        {
           for (int i = 0; i < stride; i++)
               K.pix[r * stride + i] = (wchar_t)160;
           continue;
        }

        const int shift = (int)rndBelow(40);
        for (int i = 0; i < stride; i++)
        {
            int v = (int)((i * 13 + shift * 7 + (int)(r % 251)) % 256);
            if (rndBelow(64) == 0)
               v = (int)rndBelow(256);
            K.pix[r * stride + i] = (wchar_t)(161 + v);
        }
    }
    return K;
}

// The reference: AHK's stage-1 shape, one DllCall per group over per-group buffers.
static std::vector<DupePairRec> perGroupSweep(const ScanCase &K) {
    dupesClearPairs();
    const UINT groups = (UINT)K.groupStart.size() - 1;
    for (UINT g = 0; g < groups; g++)
    {
        const UINT a = K.groupStart[g], b = K.groupStart[g + 1];
        const UINT m = b - a;
        if (m < 2)
           continue;

        std::vector<UINT64> h(K.hashes.begin() + a, K.hashes.begin() + b);
        std::vector<UINT64> fh(K.flipped.begin() + a, K.flipped.begin() + b);
        std::vector<UINT64> ih;
        if (!K.inverted.empty())
           ih.assign(K.inverted.begin() + a, K.inverted.begin() + b);
        std::vector<UINT>   id(K.ids.begin() + a, K.ids.begin() + b);
        std::vector<wchar_t> px;
        if (K.doMSD)
           px.assign(K.pix.begin() + (size_t)a * K.stride, K.pix.begin() + (size_t)b * K.stride);

        int callOffset = 0;
        for (;;)
        {
            int hoff = 0;
            dupesSweepPairs(h.data(), fh.data(), ih.empty() ? NULL : ih.data(), id.data(), K.doMSD ? px.data() : NULL, m,
                            K.threshold, K.lCrop, K.rCrop, K.checkInverted, K.checkFlipped,
                            K.doMSD, K.grayCompressor, K.stride, /*stepping*/ 7, callOffset, &hoff);
            callOffset += hoff;
            if (hoff == 0) break;
        }
    }
    return drainPairs();
}

// The whole-scan path, fed in chunks and stepped under a budget - what AHK now drives.
static std::vector<DupePairRec> wholeScanSweep(const ScanCase &K, UINT feedChunk, int msBudget, int *stepsOut) {
    const UINT rows = (UINT)K.hashes.size();
    const UINT groups = (UINT)K.groupStart.size() - 1;
    dupesClearPairs();
    if (!dupesScanBegin(rows, groups, K.stride, K.grayCompressor, K.doMSD))
       return std::vector<DupePairRec>();

    for (UINT first = 0; first < rows; first += feedChunk)
    {
        const UINT count = (first + feedChunk <= rows) ? feedChunk : rows - first;
        dupesScanFeed(first, count, &K.hashes[first],
                      K.checkFlipped ? &K.flipped[first] : NULL,
                      (K.checkInverted && !K.inverted.empty()) ? &K.inverted[first] : NULL, &K.ids[first],
                      K.doMSD ? &K.pix[(size_t)first * K.stride] : NULL);
    }

    dupesScanSetGroups(K.groupStart.data(), groups);
    int steps = 0;
    while (dupesScanStep(K.threshold, K.lCrop, K.rCrop, K.checkInverted, K.checkFlipped, msBudget))
    {
        steps++;
        if (steps > 2000000) { printf("    runaway step loop\n"); failures++; break; }
    }
    if (stepsOut) *stepsOut = steps;
    return drainPairs();
}

static bool samePairs(const std::vector<DupePairRec> &a, const std::vector<DupePairRec> &b) {
    if (a.size() != b.size())
       return false;
    if (a.empty())
       return true;
    return memcmp(a.data(), b.data(), a.size() * sizeof(DupePairRec)) == 0;
}

static void scanMatchesPerGroupSweep() {
    printf("  whole-scan sweep vs the per-group sweep\n");
    int mismatches = 0, emptyCases = 0, totalPairs = 0, msdFlagBad = 0;
    for (UINT64 seed = 1; seed <= 12; seed++)
    {
        const ScanCase K = makeCase(seed * 7919, 60, 1024);
        const std::vector<DupePairRec> ref = perGroupSweep(K);
        totalPairs += (int)ref.size();
        if (ref.empty())
           emptyCases++;

        int steps = 0;
        const std::vector<DupePairRec> got = wholeScanSweep(K, 64, /*msBudget*/ 1, &steps);
        if (!samePairs(ref, got))
           mismatches++;

        // the filter runs after dupesScanEnd(), so the scan's MSD setting must outlive it
        dupesScanEnd();
        if (dupesHaveMSD() != K.doMSD)
           msdFlagBad++;

        // and again in one unbounded step, and with a feed chunk that covers everything
        const std::vector<DupePairRec> got2 = wholeScanSweep(K, (UINT)K.hashes.size(), 100000, NULL);
        if (!samePairs(ref, got2))
           mismatches++;
    }
    char msg[128];
    snprintf(msg, sizeof(msg), "12 candidate sets, %d pairs: identical record for record", totalPairs);
    check(mismatches == 0, msg);
    check(msdFlagBad == 0, "dupesHaveMSD() follows each scan's MSD setting past dupesScanEnd()");
    check(emptyCases <= 2, "the test data actually produces pairs");
    check(totalPairs > 200, "enough pairs to be worth comparing");
}

static void scanProgressAndCursor() {
    printf("  progress, cursor and state\n");
    const ScanCase K = makeCase(4242, 40, 1024);
    int steps = 0;
    const std::vector<DupePairRec> got = wholeScanSweep(K, 32, 1, &steps);

    const DupesScanState *S = (const DupesScanState*)dupesScanGetState();
    check(S->phase == 5, "phase reads 5 (done) once the step loop returns 0");
    check(S->done == S->total, "every planned comparison is accounted for");
    check(S->pairs == (INT64)got.size(), "state.pairs matches what the fetch handed back");
    check(S->rows == (LONG)K.hashes.size(), "state.rows is the candidate count");
    check(S->groups == (LONG)(K.groupStart.size() - 1), "state.groups is the group count");
    (void)steps;

    // total must be the triangular sum, which is what the progress bar divides by
    INT64 expect = 0;
    for (size_t g = 0; g + 1 < K.groupStart.size(); g++)
    {
        const INT64 m = K.groupStart[g + 1] - K.groupStart[g];
        expect += m * (m - 1) / 2;
    }
    check(S->total == expect, "state.total is the triangular comparison count");

    // Stepping a finished scan again must be a no-op, not a second pass. This used to read
    // as "the pair list is empty", which only held because the old dupesFetchPairs() had
    // consumed it; the list now survives until dupesClearPairs(), so what a second pass
    // would show is the count growing.
    const size_t pairsBefore = dupesPairsList.size();
    const int more = dupesScanStep(K.threshold, K.lCrop, K.rCrop, K.checkInverted, K.checkFlipped, 50);
    check(more == 0 && dupesPairsList.size() == pairsBefore, "stepping past the end finds nothing new");

    dupesScanEnd();
    check(dupesScanHashes.empty() && dupesPixData.empty() && dupesScanRows == 0,
          "dupesScanEnd releases the candidate set");
}

// The budget is the whole reason AHK can still cancel a scan: a step that runs away takes
// the cancel latency with it. One group of 3 000 images is 4.5 M comparisons, far more
// than any plausible single block, so a 1 ms budget has to come back repeatedly - and
// each return has to be prompt.
static void scanTimeBudget() {
    printf("  time budget\n");
    rngSeed(31337);
    ScanCase K;
    K.stride = 1024; K.threshold = 3; K.checkInverted = 0; K.checkFlipped = 0;
    K.doMSD = 0; K.grayCompressor = 1; K.lCrop = 0; K.rCrop = 0;
    const UINT m = 3000;
    for (UINT i = 0; i < m; i++) { K.hashes.push_back(rnd64()); K.flipped.push_back(0); K.ids.push_back(i + 1); }
    K.groupStart.push_back(0); K.groupStart.push_back(m);

    dupesClearPairs();
    dupesScanBegin(m, 1, K.stride, 1, 0);
    dupesScanFeed(0, m, K.hashes.data(), NULL, NULL, K.ids.data(), NULL);
    dupesScanSetGroups(K.groupStart.data(), 1);

    int steps = 0;
    double worstStepMs = 0.0;
    for (;;)
    {
        const std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
        const int more = dupesScanStep(K.threshold, 0, 0, 0, 0, /*msBudget*/ 1);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms > worstStepMs) worstStepMs = ms;
        if (!more) break;
        steps++;
        if (steps > 1000000) { printf("    runaway step loop\n"); failures++; break; }
    }

    const DupesScanState *S = (const DupesScanState*)dupesScanGetState();
    char msg[160];
    snprintf(msg, sizeof(msg), "4.5 M comparisons at a 1 ms budget: %d steps, worst %.1f ms", steps, worstStepMs);
    check(steps > 1, msg);
    check(worstStepMs < 250.0, "no single step runs away with the cancel latency");
    check(S->done == S->total && S->total == (INT64)m * (m - 1) / 2, "every comparison was made exactly once");

    // and the same scan in one go must find the same pairs
    const std::vector<DupePairRec> stepped = drainPairs();
    const std::vector<DupePairRec> oneShot = wholeScanSweep(K, m, 100000, NULL);
    check(samePairs(stepped, oneShot), "stepping changes nothing about the result");
    dupesClearPairs();
}

static void scanEdgeCases() {
    printf("  edge cases\n");
    dupesClearPairs();

    // every group a singleton: nothing to compare, and the cursor must still terminate
    ScanCase K = makeCase(99, 1, 1024);
    K.hashes.assign(5, 12345);
    K.flipped.assign(5, 12345);
    K.inverted.clear();
    K.ids.clear();
    for (UINT i = 0; i < 5; i++) K.ids.push_back(i + 1);
    K.groupStart.clear();
    for (UINT i = 0; i <= 5; i++) K.groupStart.push_back(i);
    K.pix.assign((size_t)5 * K.stride, (wchar_t)200);
    K.doMSD = 1; K.checkInverted = 0; K.checkFlipped = 0; K.threshold = 5;
    K.lCrop = K.rCrop = 0; K.grayCompressor = 1;
    int steps = 0;
    const std::vector<DupePairRec> none = wholeScanSweep(K, 5, 1, &steps);
    check(none.empty(), "a scan of nothing but singletons finds no pairs");
    check(((const DupesScanState*)dupesScanGetState())->phase == 5, "and still reaches phase 5");

    // fewer than two candidates: dupesScanBegin short-circuits rather than dividing by
    // zero or handing the sweep an empty boundary array
    dupesClearPairs();
    check(dupesScanBegin(1, 1, 1024, 1, 1) == 1, "dupesScanBegin(1 row) succeeds");
    check(((const DupesScanState*)dupesScanGetState())->phase == 5, "... and reports done");
    check(dupesScanStep(4, 0, 0, 0, 0, 10) == 0, "... and stepping it is a no-op");

    // a boundary array that runs off the end has to be rejected, not swept: it would
    // index the candidate arrays out of bounds
    dupesClearPairs();
    dupesScanBegin(4, 2, 1024, 1, 0);
    UINT bad[3] = {0, 2, 9};
    check(dupesScanSetGroups(bad, 2) == 0, "an out-of-range group boundary is rejected");
    check(((const DupesScanState*)dupesScanGetState())->phase == -1, "... and flagged as an error");
    check(dupesScanStep(4, 0, 0, 0, 0, 10) == 0, "... and the sweep refuses to run");

    // one big group in one step, to be sure the block splitter covers the last outer
    // index rather than stopping one short
    dupesClearPairs();
    ScanCase B;
    B.stride = 1024; B.threshold = 64; B.checkInverted = 0; B.checkFlipped = 0;
    B.doMSD = 0; B.grayCompressor = 1; B.lCrop = 0; B.rCrop = 0;
    const UINT m = 200;
    for (UINT i = 0; i < m; i++) { B.hashes.push_back(0); B.flipped.push_back(0); B.ids.push_back(i + 1); }
    B.groupStart.push_back(0); B.groupStart.push_back(m);
    const std::vector<DupePairRec> all = wholeScanSweep(B, m, 1, NULL);
    check(all.size() == (size_t)m * (m - 1) / 2, "a fully-matching group yields every pair exactly once");
    const std::vector<DupePairRec> ref = perGroupSweep(B);
    check(samePairs(ref, all), "... in the same order as the per-group sweep");

    dupesClearPairs();
}

// The result must not depend on how many threads swept it. This is the whole reason the
// items collect into buffers of their own and are concatenated in planning order rather
// than pushed into one shared list under a lock - and it is not a theoretical worry: the
// sweep that preceded this one appended under a critical section, so two identical scans
// of the same library could label the same images into different groups. See
// [[qpv-2026-08-dupes-sweep]].
static void scanIsThreadCountIndependent() {
    printf("  the team size changes nothing about the result\n");
    // big groups on purpose: a candidate set of nothing but pairs would be swept by one
    // thread whatever the team size, and prove nothing
    ScanCase K = makeCase(90210, 12, 1024);
    K.hashes.clear(); K.flipped.clear(); K.inverted.clear(); K.ids.clear(); K.groupStart.clear();
    rngSeed(5150);
    K.groupStart.push_back(0);
    for (int g = 0; g < 6; g++)
    {
        const UINT64 base = rnd64();
        const UINT m = 400 + rndBelow(400);
        for (UINT i = 0; i < m; i++)
        {
            UINT64 h = base;
            const int flips = (int)rndBelow(5);
            for (int f = 0; f < flips; f++)
                h ^= 1ULL << rndBelow(64);

            K.hashes.push_back(h);
            K.flipped.push_back(h);
            K.ids.push_back((UINT)K.ids.size() + 1);
        }
        K.groupStart.push_back((UINT)K.hashes.size());
    }
    K.pix.assign(K.hashes.size() * K.stride, (wchar_t)200);
    K.doMSD = 0; K.checkInverted = 0; K.checkFlipped = 0;
    K.threshold = 6; K.lCrop = K.rCrop = 0; K.grayCompressor = 1;

    const std::vector<DupePairRec> ref = perGroupSweep(K);
    check(ref.size() > 10000, "the candidate set yields enough pairs to be worth threading");

    // 0 is "one worker per hardware thread", which is what the application gets and the
    // only entry that proves the default is not secretly one
    int mismatches = 0, slotsSeen = 0, widestDefault = 0;
    const int teams[6] = {1, 2, 3, 5, 8, 0};
    for (int t = 0; t < 6; t++)
    {
        dupesSweepSetThreads(teams[t]);
        // step it by hand rather than through wholeScanSweep(), so the plan can be read
        // back after every step: it still holds the last block's items, and the slot each
        // one recorded is the thread that ran it
        const UINT rows = (UINT)K.hashes.size();
        const UINT groups = (UINT)K.groupStart.size() - 1;
        dupesClearPairs();
        dupesScanBegin(rows, groups, K.stride, K.grayCompressor, K.doMSD);
        dupesScanFeed(0, rows, K.hashes.data(), NULL, NULL, K.ids.data(), NULL);
        dupesScanSetGroups(K.groupStart.data(), groups);
        int guard = 0;
        while (dupesScanStep(K.threshold, K.lCrop, K.rCrop, K.checkInverted, K.checkFlipped, 1))
        {
            int lo = 1 << 30, hi = -1;
            for (size_t i = 0; i < dupesSweepPlan.size(); i++)
            {
                if (dupesSweepPlan[i].slot < lo) lo = dupesSweepPlan[i].slot;
                if (dupesSweepPlan[i].slot > hi) hi = dupesSweepPlan[i].slot;
            }
            if (hi > lo && teams[t] != 1)
               slotsSeen = 1;

            if (++guard > 200000) { printf("    runaway step loop\n"); failures++; break; }
        }

        if (!samePairs(ref, dupesPairsList))
           mismatches++;

        if (teams[t] == 0)
           widestDefault = (int)((const DupesScanState*)dupesScanGetState())->threads;

        dupesScanEnd();
    }
    dupesSweepSetThreads(0);
    dupesClearPairs();

    char msg[160];
    snprintf(msg, sizeof(msg), "%d pairs, teams of 1/2/3/5/8 and the default: identical", (int)ref.size());
    check(mismatches == 0, msg);
    check(slotsSeen == 1, "and more than one thread really did collect pairs");

    const int hw = (int)std::thread::hardware_concurrency();
    snprintf(msg, sizeof(msg), "unpinned, the sweep ran %d wide on a %d-thread machine", widestDefault, hw);
    if (hw > 1)
       check(widestDefault > 1, msg);
    else
       printf("    %-58s %s\n", "single-processor machine: nothing to widen", "skipped");

    // pinning has to be honoured too, or the case above proves nothing about the others
    dupesSweepSetThreads(3);
    check(dupesSweepSetThreads(3) == 3, "dupesSweepSetThreads pins the width");
    check(dupesSweepSetThreads(0) == hw || hw < 1, "... and 0 puts it back to the hardware count");
}

// The pair list has to grow the way push_back grows, not once per batch. dupesSweepPairs()
// is the sharp instrument for this: one call per outer index means one append per call, so
// counting how often the capacity changes counts re-allocations exactly. Geometric growth
// gets from nothing to a million records in about twenty steps; an exact reserve() per
// batch re-allocates on every single one of the 1 500 calls and copies everything it has
// so far each time.
static void sweepReallocatesRarely() {
    printf("  the pair list grows geometrically, not once per batch\n");
    const UINT n = 1500;
    std::vector<UINT64> h(n, 0x0123456789abcdefULL);   // identical: every pair survives
    std::vector<UINT>   ids(n);
    for (UINT i = 0; i < n; i++)
        ids[i] = i + 1;

    dupesClearPairs();
    size_t lastCap = dupesPairsList.capacity();
    int changes = 0, calls = 0, offset = 0;
    for (;;)
    {
        int hoff = 0;
        dupesSweepPairs(h.data(), h.data(), NULL, ids.data(), NULL, n, /*threshold*/ 1, 0, 0,
                        0, 0, /*doMSD*/ 0, 1, 0, /*stepping*/ 0, offset, &hoff);
        offset += hoff;
        calls++;
        if (dupesPairsList.capacity() != lastCap)
        {
           lastCap = dupesPairsList.capacity();
           changes++;
        }
        if (hoff == 0 || calls > 100000)
           break;
    }

    char msg[160];
    snprintf(msg, sizeof(msg), "%d appends of %d pairs re-allocated %d times",
             calls, (int)dupesPairsList.size(), changes);
    check(dupesPairsList.size() == (size_t)n * (n - 1) / 2, "every pair of an all-equal group is found");
    check(changes > 0 && changes < 64, msg);
    dupesClearPairs();
}

// Regression checks for audit fixes S8, S9, S10, S12.
static void auditRegressions() {
    printf("  audit regressions (S8, S9, S10, S12)\n");

    // S8: NULL pointers, signed INT overflow on offsetu + stepping, and flipped==NULL
    {
        UINT64 h[4] = {0x1111ULL, 0x1111ULL, 0x1111ULL, 0x1111ULL};
        UINT ids[4] = {1, 2, 3, 4};
        int hoff = 99;
        dupesClearPairs();
        check(dupesSweepPairs(h, NULL, NULL, ids, NULL, 4, 4, 0, 0, 0, 0, 0, 1, 0, 10, 0, NULL) == 0,
              "S8: hoffset==NULL returns 0 safely");
        check(dupesSweepPairs(NULL, NULL, NULL, ids, NULL, 4, 4, 0, 0, 0, 0, 0, 1, 0, 10, 0, &hoff) == 0 && hoff == 0,
              "S8: hashes==NULL sets hoffset=0 and returns 0");
        hoff = 99;
        check(dupesSweepPairs(h, NULL, NULL, NULL, NULL, 4, 4, 0, 0, 0, 0, 0, 1, 0, 10, 0, &hoff) == 0 && hoff == 0,
              "S8: ids==NULL sets hoffset=0 and returns 0");
        hoff = 99;
        check(dupesSweepPairs(h, NULL, NULL, ids, NULL, 4, 4, 0, 0, 0, 0, 0, 1, 0, -5, 0, &hoff) == 0 && hoff == 0,
              "S8: negative stepping sets hoffset=0 and returns 0");

        // offsetu=1, stepping=INT_MAX used to overflow signed INT and return 0 pairs
        dupesClearPairs();
        hoff = 0;
        const UINT gotOvf = dupesSweepPairs(h, NULL, NULL, ids, NULL, 4, 4, 0, 0, 0, 0, 0, 1, 0, 0x7FFFFFFF, 1, &hoff);
        check(gotOvf == 3 && hoff == 3,
              "S8: offsetu=1, stepping=INT_MAX does not overflow signed INT");

        // checkFlipped=1 with flipped==NULL must not emit every pair twice
        dupesClearPairs();
        hoff = 0;
        const UINT gotNullFlip = dupesSweepPairs(h, NULL, NULL, ids, NULL, 2, 4, 0, 0, 0, 1, 0, 1, 0, 10, 0, &hoff);
        check(gotNullFlip == 1 && dupesPairCount() == 1,
              "S8: checkFlipped=1 with flipped==NULL emits each pair once");
    }

    // S9: 32-bit UINT wraparound in decodeFingerprintChunk, dupesScanFeed, dupesScanSetGroups
    {
        dupesClearPairs();
        dupesScanBegin(4, 1, 16, 1, 1);
        std::vector<wchar_t> oneRec(16, (wchar_t)(161 + 42));
        decodeFingerprintChunk(oneRec.data(), 0xFFFFFFFFu, 1);
        check(dupesPixOK.size() == 4 && dupesPixOK[0] == 0,
              "S9: decodeFingerprintChunk rejects UINT wraparound");
        UINT64 h1[1] = {1};
        UINT id1[1] = {1};
        check(dupesScanFeed(0xFFFFFFFFu, 1, h1, NULL, NULL, id1, NULL) == 0,
              "S9: dupesScanFeed rejects UINT wraparound");
        UINT dummy[2] = {0, 4};
        check(dupesScanSetGroups(dummy, 0xFFFFFFFFu) == 0 &&
              ((const DupesScanState*)dupesScanGetState())->phase == -1,
              "S9: dupesScanSetGroups rejects groups==UINT_MAX");
    }

    // S10: single minimum-distance record per pair + inverted/flipped MSD scoring
    {
        // Symmetric / colliding flipped match: diff=0, diff3=2 -> 1 pair with hamDist=0
        UINT64 h[2]  = {0x123456789ABCDEF0ULL, 0x123456789ABCDEF0ULL};
        UINT64 fh[2] = {0x123456789ABCDEF0ULL ^ 0x3ULL, 0x123456789ABCDEF0ULL ^ 0x3ULL};
        UINT ids[2]  = {1, 2};
        dupesClearPairs();
        int hoff = 0;
        const UINT got = dupesSweepPairs(h, fh, NULL, ids, NULL, 2, 5, 0, 0, 0, 1, 0, 1, 0, 10, 0, &hoff);
        check(got == 1 && dupesPairsList.size() == 1 && dupesPairsList[0].hamDist == 0,
              "S10: colliding normal+flipped match emits 1 pair with min distance");

        // BreakDupesGroups=1 preserves hamDist=0 (not overwritten by worse flipped diff3=2)
        const UINT rows = dupesApplyFilter(0, 5, 0, 400, /*breakGroups*/ 1, 0, NULL, 0);
        check(rows == 2 && dupesFilterRows[0].hamDist == 0 && dupesFilterRows[1].hamDist == 0,
              "S10: BreakDupesGroups=1 keeps best distance instead of diff3");

        // Color-inverted pair with wantMSD=1 scores mse==0
        const int stride = 1024;
        UINT64 hi[2] = {0x0F0F0F0F0F0F0F0FULL, ~0x0F0F0F0F0F0F0F0FULL};
        UINT64 hiNeg[2] = {hi[1], hi[0]};   // each one's negative hashes as the other
        std::vector<wchar_t> invBlob((size_t)2 * stride);
        for (int i = 0; i < stride; i++)
        {
            const int v = (i * 19 + 7) % 256;
            invBlob[i] = (wchar_t)(161 + v);
            invBlob[stride + i] = (wchar_t)(161 + (255 - v));
        }
        dupesClearPairs();
        hoff = 0;
        const UINT gotInv = dupesSweepPairs(hi, NULL, hiNeg, ids, invBlob.data(), 2, 3, 0, 0,
                                            /*inverted*/ 1, /*flipped*/ 0, /*doMSD*/ 1, 1, stride, 10, 0, &hoff);
        check(gotInv == 1 && dupesPairsList[0].hamDist == 0 && dupesPairsList[0].mse == 0,
              "S10: wantMSD + checkInverted scores exact color negative as mse=0");

        // Horizontally mirrored 32x32 pair with wantMSD=1 scores mse==0
        UINT64 hf[2]  = {0xAAAAAAAAAAAAAAAAULL, 0x5555555555555555ULL};
        UINT64 hff[2] = {0x5555555555555555ULL, 0xAAAAAAAAAAAAAAAAULL};
        std::vector<wchar_t> flpBlob((size_t)2 * stride);
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
            {
                const int v = (x * 7 + y * 11) % 256;
                flpBlob[y * 32 + x] = (wchar_t)(161 + v);
                flpBlob[stride + y * 32 + (31 - x)] = (wchar_t)(161 + v);
            }
        dupesClearPairs();
        hoff = 0;
        const UINT gotFlp = dupesSweepPairs(hf, hff, NULL, ids, flpBlob.data(), 2, 3, 0, 0,
                                            /*inverted*/ 0, /*flipped*/ 1, /*doMSD*/ 1, 1, stride, 10, 0, &hoff);
        check(gotFlp == 1 && dupesPairsList[0].hamDist == 0 && dupesPairsList[0].mse == 0,
              "S10: wantMSD + checkFlipped scores exact horizontal mirror as mse=0");
    }

    // S12: dupesScanStep finishing without running a block still reports threads >= 1
    {
        dupesClearPairs();
        dupesScanBegin(1, 1, 1024, 1, 0);
        check(dupesScanStep(4, 0, 0, 0, 0, 10) == 0 &&
              ((const DupesScanState*)dupesScanGetState())->threads >= 1,
              "S12: empty dupesScanStep reports threads >= 1");

        dupesClearPairs();
        UINT64 h[2] = {1, 1};
        UINT ids[2] = {1, 2};
        UINT gs[2] = {0, 2};
        dupesScanBegin(2, 1, 1024, 1, 0);
        dupesScanFeed(0, 2, h, NULL, NULL, ids, NULL);
        dupesScanSetGroups(gs, 1);
        dupesScanOuter = dupesScanRows;
        check(dupesScanStep(4, 0, 0, 0, 0, 10) == 0 &&
              ((const DupesScanState*)dupesScanGetState())->phase == 5 &&
              ((const DupesScanState*)dupesScanGetState())->threads >= 1,
              "S12: dupesScanStep with outer>=rows reports threads >= 1");
    }

    dupesClearPairs();
}

static void mihSweepVerification() {
    printf("  MIH large-group sweep vs per-group brute force (O1)\n");
    int mismatches = 0, mihInverted = 0;
    size_t totalPairs = 0;

    // Cover r=0..10 (exact pigeonhole, 1-bit probe, and brute-force > QPV_MIH_MAX_R)
    // with inverted, flipped, crop, and MSD combinations on M >= QPV_MIH_MIN_GROUP.
    for (int r = 0; r <= 10; r++)
    {
        rngSeed(81000 + (UINT64)r * 131);
        ScanCase K;
        K.stride = 1024;
        K.threshold = r + 1;
        K.checkInverted = (r % 3 == 1) ? 1 : 0;
        K.checkFlipped  = (r % 2 == 0) ? 1 : 0;
        K.doMSD         = (r == 0 || r == 2 || r == 7 || r == 9) ? 1 : 0;
        K.grayCompressor = (r == 2) ? 2 : 1;
        K.lCrop = (r == 2 || r == 7) ? 1 : ((r == 4) ? 5 : 0);
        K.rCrop = (r == 2 || r == 7) ? 1 : ((r == 4) ? 3 : 0);

        const UINT M = 4300;
        K.groupStart.push_back(0);
        for (UINT i = 0; i < M; i++)
        {
            UINT64 h = rnd64();
            if (i > 0 && rndBelow(20) == 0)
            {
               h = K.hashes[rndBelow(i)];
               const int flips = (int)rndBelow(10);
               for (int f = 0; f < flips; f++)
                   h ^= 1ULL << rndBelow(64);
            }
            K.hashes.push_back(h);
            UINT64 fh = (rndBelow(3) == 0) ? h : rnd64();
            if (i > 0 && rndBelow(30) == 0)
               fh = K.hashes[rndBelow(i)] ^ (1ULL << rndBelow(64));
            K.flipped.push_back(fh);
            K.ids.push_back(i + 1);
        }
        K.groupStart.push_back(M);
        fillNegatives(K);

        if (K.doMSD)
        {
           K.pix.assign((size_t)M * K.stride, 0);
           for (UINT i = 0; i < M; i++)
           {
               if (i % 19 == 0)
               {
                  for (int k = 0; k < K.stride; k++) K.pix[(size_t)i * K.stride + k] = (wchar_t)160;
               }
               else
                  fillRecord(K.pix, (int)i, K.stride, (int)i);
           }
        }

        const std::vector<DupePairRec> ref = perGroupSweep(K);
        totalPairs += ref.size();
        const std::vector<DupePairRec> got = wholeScanSweep(K, M, 350, NULL);
        const DupesScanState *S = (const DupesScanState*)dupesScanGetState();
        if (!samePairs(ref, got) || S->phase != 5 || S->done != S->total)
           mismatches++;

        // dupesScanMihBlock is only ever set by a block the multi-index path swept
        if (K.checkInverted && dupesScanMihBlock > 0)
           mihInverted++;

        const std::vector<DupePairRec> got1ms = wholeScanSweep(K, M, 1, NULL);
        if (!samePairs(ref, got1ms))
           mismatches++;
    }
    char msg[160];
    snprintf(msg, sizeof(msg), "r=0..10 (M=4300, %zu pairs): byte-identical to brute force", totalPairs);
    check(mismatches == 0 && totalPairs > 500, msg);
    snprintf(msg, sizeof(msg), "%d of the inverted cases swept through the multi-index probe", mihInverted);
    check(mihInverted > 0, msg);

    // Mixed layout: small groups + MIH group with dense >300-member cluster (bitset scan)
    // + singleton + skewed all-identical group (skew fallback) + second MIH group.
    {
        rngSeed(54321);
        ScanCase K;
        K.stride = 1024;
        K.threshold = 4;
        K.checkInverted = 0;
        K.checkFlipped = 1;
        K.doMSD = 0;
        K.grayCompressor = 1;
        K.lCrop = 1;
        K.rCrop = 1;
        K.groupStart.push_back(0);

        for (int g = 0; g < 20; g++)
        {
            const UINT64 base = rnd64();
            for (int i = 0; i < 3; i++)
            {
                K.hashes.push_back(base ^ (1ULL << rndBelow(64)));
                K.flipped.push_back(base);
                K.ids.push_back((UINT)K.ids.size() + 1);
            }
            K.groupStart.push_back((UINT)K.hashes.size());
        }

        const UINT64 denseBase = rnd64();
        for (UINT i = 0; i < 4200; i++)
        {
            UINT64 h = (i < 400) ? (denseBase ^ (1ULL << (i & 63))) : rnd64();
            K.hashes.push_back(h);
            K.flipped.push_back(h ^ 2ULL);
            K.ids.push_back((UINT)K.ids.size() + 1);
        }
        K.groupStart.push_back((UINT)K.hashes.size());

        K.hashes.push_back(rnd64());
        K.flipped.push_back(0);
        K.ids.push_back((UINT)K.ids.size() + 1);
        K.groupStart.push_back((UINT)K.hashes.size());

        // Skewed group: 2100 identical hashes force skew-check fallback to brute force
        for (UINT i = 0; i < 4200; i++)
        {
            UINT64 h = (i < 2100) ? 0x0102030405060708ULL : rnd64();
            K.hashes.push_back(h);
            K.flipped.push_back(h);
            K.ids.push_back((UINT)K.ids.size() + 1);
        }
        K.groupStart.push_back((UINT)K.hashes.size());

        for (UINT i = 0; i < 4200; i++)
        {
            UINT64 h = rnd64();
            if (i > 10 && i % 40 == 0) h = K.hashes[K.hashes.size() - 5] ^ 4ULL;
            K.hashes.push_back(h);
            K.flipped.push_back(h);
            K.ids.push_back((UINT)K.ids.size() + 1);
        }
        K.groupStart.push_back((UINT)K.hashes.size());

        const std::vector<DupePairRec> ref = perGroupSweep(K);
        int teamBad = 0;
        const int teams[4] = {1, 2, 4, 0};
        for (int t = 0; t < 4; t++)
        {
            dupesSweepSetThreads(teams[t]);
            const std::vector<DupePairRec> got = wholeScanSweep(K, (UINT)K.hashes.size(), (t == 0) ? 350 : 1, NULL);
            if (!samePairs(ref, got))
               teamBad++;
        }
        dupesSweepSetThreads(0);
        check(teamBad == 0 && ref.size() > 2000000,
              "mixed small+denseMIH+single+skewFallback+MIH matches across teams 1/2/4/0");
    }

    dupesClearPairs();
}

// The inverted check compares against the negatives' hashes it is given. Row 0's negative
// hashes exactly like row 1 here, while the complement of row 0's hash is 32 bits from
// row 1, so only the given hash pairs them; with none given, the check is off.
static void invertedUsesTheGivenNegatives() {
    printf("  the inverted check uses the negatives it is given\n");
    UINT64 h[2]   = {0x0F0F0F0F0F0F0F0FULL, 0x5555555555555555ULL};
    UINT64 neg[2] = {h[1], ~h[1]};
    UINT   ids[2] = {1, 2};
    UINT   gs[2]  = {0, 2};
    int hoff = 0;
    dupesClearPairs();
    const UINT got = dupesSweepPairs(h, NULL, neg, ids, NULL, 2, /*threshold*/ 1, 0, 0,
                                     /*inverted*/ 1, /*flipped*/ 0, /*doMSD*/ 0, 1, 0, 10, 0, &hoff);
    check(got == 1 && dupesPairsList.size() == 1 && dupesPairsList[0].hamDist == 0,
          "dupesSweepPairs pairs a row with its given negative at 0");

    dupesClearPairs();
    hoff = 0;
    check(dupesSweepPairs(h, NULL, NULL, ids, NULL, 2, 1, 0, 0, 1, 0, 0, 1, 0, 10, 0, &hoff) == 0,
          "... and with no negatives given, finds nothing");

    dupesClearPairs();
    dupesScanBegin(2, 1, 1024, 1, 0);
    dupesScanFeed(0, 2, h, NULL, neg, ids, NULL);
    dupesScanSetGroups(gs, 1);
    while (dupesScanStep(1, 0, 0, 1, 0, 100)) {}
    check(dupesPairsList.size() == 1 && dupesPairsList[0].hamDist == 0,
          "the whole-scan path takes the fed negatives too");

    dupesClearPairs();
    dupesScanBegin(2, 1, 1024, 1, 0);
    dupesScanFeed(0, 2, h, NULL, NULL, ids, NULL);
    dupesScanSetGroups(gs, 1);
    while (dupesScanStep(1, 0, 0, 1, 0, 100)) {}
    check(dupesPairsList.empty(), "... and without them, finds nothing");
    dupesClearPairs();
}

// Exercises 8-way dihedral orientation matching (checkFlipped=2, brute force + MIH, across
// thread counts) and ZNCC pixel verification (doMSD=2, dupesHaveMSD()==2, orient-aware
// scoring, and dupesApplyFilter() acceptance).
static void dihedralAndZnccContract() {
    printf("  8-way dihedral sweep (brute force + MIH) and ZNCC verification\n");

    // 1. Small orientation-aware ZNCC vs MSD check: row 1 is Rot90 CW (orient 5) + linear
    //    brightness/contrast shift of row 0; row 2 is Rot270 CW (orient 6) + colour inverted.
    {
        const int stride = 1024;
        std::vector<unsigned char> img0(1024), img1(1024), img2(1024);
        rngSeed(99112233ull);
        for (int i = 0; i < 1024; i++)
            img0[i] = (unsigned char)(10 + rndBelow(90)); // [10..99] so 2*v+40 never clips
        // row 1 = Rot90 CW(img0) with brightness+contrast shift
        unsigned char tmp[1024];
        dupesTransform32(img0.data(), tmp, 5);
        for (int i = 0; i < 1024; i++) img1[i] = (unsigned char)(2 * tmp[i] + 40);
        // row 2 = Rot270 CW(img0) inverted
        dupesTransform32(img0.data(), tmp, 6);
        for (int i = 0; i < 1024; i++) img2[i] = (unsigned char)(255 - tmp[i]);

        // Pack into Chr(v+161) blob
        std::vector<wchar_t> blob(3 * stride);
        for (int i = 0; i < stride; i++) {
            blob[0 * stride + i] = (wchar_t)(img0[i] + 161);
            blob[1 * stride + i] = (wchar_t)(img1[i] + 161);
            blob[2 * stride + i] = (wchar_t)(img2[i] + 161);
        }

        // Row 0's dihedral slot 5 (index 4 in dih7) matches row 1's hash;
        // Row 0's invDihedral slot 6 (index 5 in invDih7) matches row 2's hash.
        const UINT64 h0 = 0x1111222233334444ULL;
        const UINT64 h1 = 0x5555666677778888ULL;
        const UINT64 h2 = 0x9999AAAABBBBCCCCULL;
        UINT64 hashes[3] = {h0, h1, h2};
        UINT64 inv[3]    = {0xDEADBEEFCAFEBABEULL, 0xCAFEBABEDEADBEEFULL, 0x0123456789ABCDEFULL};
        UINT64 dih[21];    for (int i = 0; i < 21; i++) dih[i] = 0xF0F0F0F0F0F0F0F0ULL ^ (UINT64)(i + 1) * 0x0101010101010101ULL;
        UINT64 invDih[21]; for (int i = 0; i < 21; i++) invDih[i] = 0x0F0F0F0F0F0F0F0FULL ^ (UINT64)(i + 1) * 0x0202020202020202ULL;
        // Note: in dupesCheckAndEmitPair, mainIndex (1 or 2) is compared against g_orient(secondIndex=0).
        // img1 = g_5(img0), so dupesScorePixOrient(pa=img1, pb=img0, orient=5) aligns g_5(img0) == img1!
        dih[0 * 7 + (5 - 1)]    = h1;
        invDih[0 * 7 + (6 - 1)] = h2;

        UINT ids[3] = {10, 20, 30};
        UINT gs[2]  = {0, 3};

        dupesClearPairs();
        check(dupesScanBegin(3, 1, stride, 1, /*doMSD=ZNCC*/ 2) == 1, "dupesScanBegin(doMSD=2) enables ZNCC mode");
        check(dupesScanFeed(0, 3, hashes, NULL, inv, ids, blob.data()) == 1, "dupesScanFeed loads ZNCC fingerprints");
        check(dupesScanFeedDihedral(0, 3, dih, invDih) == 1, "dupesScanFeedDihedral loads dihedral + invDihedral");
        check(dupesScanSetGroups(gs, 1) == 1, "dupesScanSetGroups succeeds for dihedral/ZNCC");
        while (dupesScanStep(/*thr*/ 2, 0, 0, /*inv*/ 1, /*dihedral*/ 2, 100)) {}

        check(dupesHaveMSD() == 2, "dupesHaveMSD() reports 2 when sweep ran in ZNCC mode");
        check(dupesPairsList.size() == 2, "dihedral+inverted sweep finds both Rot90 and Rot270+inv pairs");
        bool rot90ZnccZero = false, rot270InvZnccZero = false;
        for (size_t i = 0; i < dupesPairsList.size(); i++) {
            const DupePairRec &p = dupesPairsList[i];
            if (p.idA == 20 && p.idB == 10 && p.hamDist == 0 && p.mse == 0) rot90ZnccZero = true;
            if (p.idA == 30 && p.idB == 10 && p.hamDist == 0 && p.mse == 0) rot270InvZnccZero = true;
        }
        check(rot90ZnccZero,     "Rot90 CW + brightness/contrast shift gets ZNCC distance 0");
        check(rot270InvZnccZero, "Rot270 CW + colour inversion gets ZNCC distance 0");

        // dupesApplyFilter must apply [mseLo..mseHi] when dupesHaveMSD() == 2
        const UINT kept = dupesApplyFilter(0, 1, 0, 10, 0, 0, NULL, 0);
        check(kept == 3, "dupesApplyFilter keeps ZNCC pairs within [0..10]");
        const UINT dropped = dupesApplyFilter(0, 1, 1, 10, 0, 0, NULL, 0);
        check(dropped == 0, "dupesApplyFilter filters out ZNCC=0 pairs when mseLo=1");
    }

    // 2. Large MIH-eligible group (M = 4300 >= QPV_MIH_MIN_GROUP) with 8-way dihedral +
    //    inverted dihedral: whole-scan (MIH) across teams 1/2/4 must be byte-identical to
    //    single-group brute-force dupesSweepPairsDihedral().
    {
        const UINT M = 4300;
        rngSeed(55667788ull);
        std::vector<UINT64> hashes(M), inv(M), dih((size_t)M * 7), invDih((size_t)M * 7);
        std::vector<UINT> ids(M);
        for (UINT i = 0; i < M; i++) {
            hashes[i] = rnd64();
            inv[i]    = rnd64();
            for (int d = 0; d < 7; d++) {
                dih[(size_t)i * 7 + d]    = rnd64();
                invDih[(size_t)i * 7 + d] = rnd64();
            }
            ids[i] = i + 1;
        }
        // Plant matches across all 7 dihedral orientations and inverted dihedral orientations
        for (UINT i = 0; i < 70; i++) {
            const UINT a = i * 50 + 3;
            const UINT b = a + 17 + (i % 9);
            const int d = (int)(i % 7);
            if (i & 1)
                invDih[(size_t)a * 7 + d] = hashes[b] ^ (1ULL << (i % 64)); // distance 1
            else
                dih[(size_t)a * 7 + d] = hashes[b] ^ ((1ULL << (i % 32)) | (1ULL << (32 + (i % 32)))); // distance 2
        }

        // Brute-force reference via dupesSweepPairsDihedral
        dupesClearPairs();
        int hoff = 0;
        dupesSweepPairsDihedral(hashes.data(), dih.data(), inv.data(), invDih.data(), ids.data(),
                                NULL, M, /*thr*/ 4, 0, 0, /*inv*/ 1, /*doMSD*/ 0, 1, 0, (int)M, 0, &hoff);
        const std::vector<DupePairRec> ref = dupesPairsList;

        const UINT gs[2] = {0, M};
        int badTeams = 0, mihActiveCount = 0;
        const int teams[3] = {1, 2, 4};
        for (int t = 0; t < 3; t++) {
            dupesSweepSetThreads(teams[t]);
            dupesClearPairs();
            dupesScanBegin(M, 1, 1024, 1, 0);
            dupesScanFeed(0, M, hashes.data(), NULL, inv.data(), ids.data(), NULL);
            dupesScanFeedDihedral(0, M, dih.data(), invDih.data());
            dupesScanSetGroups(gs, 1);
            while (dupesScanStep(/*thr*/ 4, 0, 0, /*inv*/ 1, /*dihedral*/ 2, 200)) {}
            // dupesScanMihBlock is only ever set when the multi-index path swept the group
            if (dupesScanMihBlock > 0) mihActiveCount++;
            if (!samePairs(ref, dupesPairsList)) badTeams++;
        }
        // Also verify MIH activates at r = 6 (threshold 7, mult = 16), which the old
        // unscaled bfPairs cost check wrongly aborted to O(M^2 * 16) brute force.
        dupesClearPairs();
        dupesSweepSetThreads(2);
        dupesScanBegin(M, 1, 1024, 1, 0);
        dupesScanFeed(0, M, hashes.data(), NULL, inv.data(), ids.data(), NULL);
        dupesScanFeedDihedral(0, M, dih.data(), invDih.data());
        dupesScanSetGroups(gs, 1);
        while (dupesScanStep(/*thr*/ 7, 0, 0, /*inv*/ 1, /*dihedral*/ 2, 200)) {}
        const bool mihActiveR6 = (dupesScanMihBlock > 0);
        const std::vector<DupePairRec> mihR6 = dupesPairsList;
        dupesClearPairs();
        dupesSweepPairsDihedral(hashes.data(), dih.data(), inv.data(), invDih.data(), ids.data(),
                                NULL, M, /*thr*/ 7, 0, 0, /*inv*/ 1, /*doMSD*/ 0, 1, 0, (int)M, 0, &hoff);
        const bool r6Matches = samePairs(dupesPairsList, mihR6);
        dupesSweepSetThreads(0);
        check(badTeams == 0 && ref.size() >= 70 && mihActiveCount == 3,
              "large-group dihedral+invDihedral MIH activates and matches brute force byte-for-byte across teams 1/2/4");
        check(mihActiveR6 && r6Matches,
              "dihedral+invDihedral MIH activates at r=6 (mult=16) and matches brute force byte-for-byte");
    }

    dupesClearPairs();
}

int main() {
    resultContract();
    scanMatchesPerGroupSweep();
    scanProgressAndCursor();
    scanTimeBudget();
    scanEdgeCases();
    scanIsThreadCountIndependent();
    sweepReallocatesRarely();
    auditRegressions();
    mihSweepVerification();
    invertedUsesTheGivenNegatives();
    dihedralAndZnccContract();

    printf("\n  %s\n", failures ? "SWEEP SMOKE TEST FAILED" : "sweep smoke test passed");
    return failures ? 1 : 0;
}

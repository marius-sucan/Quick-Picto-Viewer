// dupes-search.h
//
// The duplicate-identification pipeline: everything that turns a library of images into a
// list of the near-identical ones. It was the middle third of qpv-main.cpp until it was
// lifted out whole - not one line of it changed on the way here.
//
// What lives in this file, top to bottom - which is the order it sat in inside
// qpv-main.cpp, not the order a scan runs it in:
//
//   - the records and the state AutoHotkey reads by byte offset - DupePairRec,
//     DupesScanState, DupeCandRow, DupeResultRow - which came out of qpv-main.h with it;
//   - the Hamming and mean-squared-difference sweep, per group (dupesSweepPairs) or over
//     a whole library from one entry point (dupesScanBegin/Feed/SetGroups/Step/End). It
//     runs across every core on std::thread and the unit of parallel work is a run of candidate ROWS,
//     which is the only unit that fills the machine for both shapes a real library comes
//     in. dupesScanState.threads reports how wide it actually ran;
//   - the threshold filter and the union-find grouping behind the similarity sliders
//     (dupesApplyFilter), plus the fetches AHK drains the results through;
//   - the candidate query engine, which steps the grouping SELECT itself and keeps only
//     the images that landed in a group of two or more, hashing each one's colour negative
//     for the inverted check (dupesEngineInit, dupesQuery*);
//   - hash generation - dHash, pHash, wHash (Haar) and d2Hash (2D double-gradient) over the
//     stored pixel fingerprints, written back through the database handle AHK owns
//     (dupesHashBegin/Step/End);
//   - the discrete cosine transform pHash is built on (calculateDCTcoeffs, calcPHashAlgo).
//
// A run goes the other way round: the hashes are generated once for the library, the query
// engine then picks the candidates and groups them, the sweep compares them, and the filter
// is what the similarity sliders re-run over the pairs the sweep left behind. On a library
// of a million images the sweep is where most of the time goes; it and the hash generation
// are the two halves of the pipeline that thread, and both do it the same way.
//
// The fingerprints the hashes are computed FROM are collected by dupes-pixels.h, which is
// included further down qpv-main.cpp and reads dupesPixCancel out of here, so that the one
// "stop" the user can press answers both halves of the work.
//
// This file is #included by qpv-main.cpp rather than compiled on its own. The pipeline
// shares fnOutputDebug(), the DLL_API / QPV_FORCEINLINE macros and M_PI with the rest of
// that translation unit, and sqlite-dynamic.h declares its SQLiteAPI instance static - so
// a second translation unit would quietly bind sqlite3.dll into a second copy of it and
// the collector would no longer be talking to the same binding as the query engine.
//
// tests/run-tests.sh text-slices the algorithms below out of this file and compiles them
// against Windows shims, which is the only way they can be checked on a machine that
// cannot build the DLL. The marker comments it anchors on say so where they are; leave
// them in place, and keep the function signatures it names at the start of a line.
//
// written by Marius Șucan with Claude Opus 5

#ifndef QPV_DUPES_SEARCH_H
#define QPV_DUPES_SEARCH_H

// The run-time binding to sqlite3.dll. It used to be #included halfway down this block,
// between the sweep and the query engine; it sits at the top now because the query engine,
// the hash loop and the fingerprint collector of dupes-pixels.h all go through it and this
// file is the first of the three.
#include "sqlite-dynamic.h"

// ---- the records and the state shared with AutoHotkey ---------------------------------
//
// Declared here rather than in qpv-main.h so the whole subsystem is one file. Everything
// below is read from AHK by byte offset, which is what the fixed layouts are about.

// One record per surviving image pair.
// The three parallel std::vector<UINT> this replaced needed three exports, three
// AHK buffers and three copies of what is one row.
struct DupePairRec {      // 16 bytes; AHK NumGet()s the fields at 0/4/8/12
    UINT idA;
    UINT idB;
    UINT hamDist;
    UINT mse;             // QPV_MSD_NONE when MSD is off or a fingerprint is missing
};

std::vector<DupePairRec>    dupesPairsList;
int                         dupesPairsMSD = 0;   // 0 off, 1 MSD, 2 ZNCC (pixel verifier used by the last sweep)
UINT                        dupesPairsMaxId = 0;
size_t                      dupesPairsMaxIdCount = 0;
std::vector<DupePairRec>    dupesSavedPairs;
int                         dupesSavedMSD = 0;
UINT                        dupesSavedMaxId = 0;
size_t                      dupesSavedMaxIdCount = 0;
bool                        dupesHasSavedPairs = false;
bool                        dupesSweepActive = false;
std::vector<unsigned char>  dupesPixData;   // decoded fingerprints, arraySize * dupesPixStride
std::vector<unsigned char>  dupesPixOK;     // 1 when that index carries a usable fingerprint
UINT                        dupesPixStride = 0;
int                         dupesPixScale = 1;   // graylevelCompressor, folded back in by msdScore()
size_t                      dupesPairsRead = 0;

// Progress and phase for the whole-scan duplicate sweep. AHK polls it with NumGet()
// through dupesScanGetState(), the way it polls thumbsPoolGetState(), so a tooltip and
// an ETA cost no DllCall of their own. Fixed layout - do not reorder.
#pragma pack(push, 8)
struct DupesScanState {
    volatile LONG  phase;      //  0   0 idle, 1 loading, 2 querying, 3 sweeping, 5 done, -1 cancelled
    volatile LONG  lastError;  //  4
    volatile INT64 done;       //  8   comparisons performed
    volatile INT64 total;      // 16   comparisons planned
    volatile INT64 pairs;      // 24   surviving pairs collected so far
    volatile LONG  groups;     // 32
    volatile LONG  rows;       // 36   candidate images
    volatile INT64 scanned;    // 40   rows the candidate query has stepped through
    volatile LONG  queryDone;  // 48   1 once the query has been walked to the end
    volatile LONG  threads;    // 52   widest crew the sweep actually ran a block with;
};                             //      0 from any qpvmain.dll older than the threaded sweep
#pragma pack(pop)

// The whole candidate set for one duplicate scan, laid out flat and grouped.
// dupesScanGroupStart holds groups+1 offsets into the arrays, so group g occupies
// [dupesScanGroupStart[g], dupesScanGroupStart[g+1]) and the last entry is the row
// count - the same shape a CSR sparse matrix uses for its rows.
std::vector<UINT64>         dupesScanHashes;
std::vector<UINT64>         dupesScanFlipped;      // empty unless findFlippedDupes=1
std::vector<UINT64>         dupesScanInverted;     // colour negatives' hashes; empty unless findInvertedDupes=1
std::vector<UINT64>         dupesScanDihedral;     // 7*rows hashes (orientations 1..7); empty unless dihedral=1
std::vector<UINT64>         dupesScanInvDihedral;  // 7*rows hashes of negative (1..7); empty unless dihedral=1 && inverted=1
std::vector<UINT>           dupesScanIDs;          // resultedFilesList row indexes
std::vector<UINT>           dupesScanGroupStart;
DupesScanState              dupesScanState = {};
UINT                        dupesScanRows = 0;
int                         dupesScanWantMSD = 0;
// Where every candidate row's group ends: row r is swept against [r+1, dupesScanRowEnd[r]).
// It is dupesScanGroupStart flattened to one entry per row, which is what lets a unit of
// work be any run of consecutive rows rather than a slice of one group - see the sweep
// below. A row no group covers gets r+1, i.e. nothing to compare, which is exactly what
// the group-walking cursor this replaced did with it. Built by dupesScanBuildRowEnd().
std::vector<UINT>           dupesScanRowEnd;
// Cursor: the next candidate row the sweep has to visit, plus the adaptive amount of work
// one parallel block aims for - see dupesScanStep().
UINT                        dupesScanOuter = 0;
INT64                       dupesScanBlock = 0;
UINT                        dupesScanMihBlock = 0;
// qpv-dupes-state-end - sliced by tests/run-tests.sh; leave the marker in place.

// One candidate row, as dupesFetchRows() hands it to AHK. The path is not in the record:
// every path of the scan lives end to end in one UTF-16 buffer (dupesGetPathBuffer()) and
// the row points at it, so AHK pays one StrGet per row and no DllCall at all.
#pragma pack(push, 8)
struct DupeCandRow {          // 32 bytes; AHK NumGet()s the fields at 0/8/16/24/28
    INT64  imgidu;            //  0
    INT64  fsize;             //  8
    double megapix;           // 16
    UINT   groupID;           // 24   1-based ordinal, ascending in scan order
    UINT   pathOffset;        // 28   UTF-16 code units into the path buffer
};
#pragma pack(pop)

std::vector<DupeCandRow>    dupesCandRows;
std::wstring                dupesPathBuf;     // every candidate path, NUL separated
UINT                        dupesCandGroups = 0;

// One image of the filtered duplicates list, in display order, as dupesFetchFiltered()
// hands it to AHK. AHK turns groupRoot and grpTag into the "root_tag" group ID column 23
// has always held, and copies hamDist / mse into columns 33 and 34.
#pragma pack(push, 8)
struct DupeResultRow {        // 20 bytes; AHK NumGet()s the fields at 0/4/8/12/16
    UINT imgIndex;            //  0   row index into bckpResultedFilesList
    UINT groupRoot;           //  4   union-find root: the smallest row index in the group
    UINT grpTag;              //  8   the group ID's suffix
    UINT hamDist;             // 12   this image's own closest match
    UINT mse;                 // 16
};
#pragma pack(pop)

std::vector<DupeResultRow>  dupesFilterRows;
// qpv-dupes-query-state-end - sliced by tests/run-tests.sh; leave the marker in place.

// ---- the pair sweep, the scan cursor and the threshold filter -------------------------

// POPCNT is an SSE4.2 instruction. This project builds with
// EnableEnhancedInstructionSet=SSE2 and ships a Win7 x64 DLL, and MSVC emits the
// instruction wherever __popcnt64() appears - /arch does not gate it - so using the
// intrinsic unconditionally faults with an illegal instruction on the x64 machines
// that predate it (Intel before Nehalem, AMD before K10). Hence the run-time check:
// the CPUID bit is read once at load and the branch below is perfectly predicted,
// which is noise next to the memory traffic of the sweep. DO NOT remove the SWAR
// fallback - hammingDistance() runs n*n/2 times per group and this is the one place
// where the baseline the project declares actually has teeth.
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_AMD64))
static bool qpvDetectPopcnt() {
    int regs[4] = {0, 0, 0, 0};
    __cpuid(regs, 1);
    return (regs[2] & (1 << 23))!=0;    // CPUID.01H:ECX.POPCNT[bit 23]
}
static const bool qpvHasPopcnt = qpvDetectPopcnt();
#endif

// SWAR population count, with the hardware instruction when this CPU has it.
inline int popcount64(UINT64 x) {
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_AMD64))
    if (qpvHasPopcnt)
       return (int)__popcnt64(x);
#elif defined(__GNUC__) || defined(__clang__)
    // without -mpopcnt this expands to a table or the same SWAR, never a bare POPCNT
    return __builtin_popcountll((unsigned long long)x);
#endif

    x -= (x >> 1) & 0x5555555555555555ULL;
    x  = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x  = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
}

// Builds the bit window the two crop settings describe: lCrop drops that many
// LOW bits, rCrop that many HIGH bits. That is what the 8x8 preview grid in
// updateUIimageHashPreview() promises; the old loop compared a 1-based counter
// against hamDistLBorderCrop and so dropped only lCrop-1 low bits while
// dropping rCrop high bits.
// A crop wider than the hash is treated as "no crop": the alternative is an
// empty mask, which makes every distance 0 and every image a duplicate.
inline UINT64 buildHamMask(UINT lCrop, UINT rCrop) {
    if (lCrop > 64) lCrop = 64;
    if (rCrop > 64) rCrop = 64;
    if (lCrop + rCrop >= 64)
       return ~0ULL;

    const UINT keep = 64 - lCrop - rCrop;
    return ((keep == 64) ? ~0ULL : ((1ULL << keep) - 1ULL)) << lCrop;
}

inline int hammingDistance(const UINT64 n1, const UINT64 n2, const UINT64 mask) {
    return popcount64((n1 ^ n2) & mask);
}

// "MSD was not computed for this pair" - the same sentinel calcMSDvalues()'s caller
// seeded MSE with; it is above every MSD bound the panel offers (0-400).
#define QPV_MSD_NONE 2500

// Sum of squared differences over two grayscale fingerprints.
// The accumulator cannot overflow the INT32 lanes _mm_madd_epi16 sums into:
// 1024 * 255^2 = 66,585,600, and graylevelCompressor only ever shrinks the operands
// (they are stored pre-division - see decodeFingerprintBlob).
QPV_FORCEINLINE INT64 msdSumSquares(const unsigned char *a, const unsigned char *b, const int count) {
    __m128i acc = _mm_setzero_si128();
    const __m128i zero = _mm_setzero_si128();
    int i = 0;
    for ( ; i + 16 <= count ; i += 16)
    {
        const __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        const __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
        const __m128i dlo = _mm_sub_epi16(_mm_unpacklo_epi8(va, zero), _mm_unpacklo_epi8(vb, zero));
        const __m128i dhi = _mm_sub_epi16(_mm_unpackhi_epi8(va, zero), _mm_unpackhi_epi8(vb, zero));
        acc = _mm_add_epi32(acc, _mm_madd_epi16(dlo, dlo));
        acc = _mm_add_epi32(acc, _mm_madd_epi16(dhi, dhi));
    }

    acc = _mm_add_epi32(acc, _mm_shuffle_epi32(acc, _MM_SHUFFLE(1, 0, 3, 2)));
    acc = _mm_add_epi32(acc, _mm_shuffle_epi32(acc, _MM_SHUFFLE(2, 3, 0, 1)));
    INT64 sum = (INT64)_mm_cvtsi128_si32(acc);
    for ( ; i < count ; i++)
    {
        const int d = (int)a[i] - (int)b[i];
        sum += (INT64)d * d;
    }

    return sum;
}

// What the interpreted calcMSDvalues() produced: Round(sqrt(sumOfSquares/(count/2))).
// The /2 is not a typo - it is the scale every stored userFindDupesMSElvl threshold is
// calibrated against - and AHK's Round() is half away from zero, so floor(x + 0.5) and
// not rint().
// scale folds graylevelCompressor back in. discretizeValue() stored Round(v/L)*L, which
// reaches 256 for v=255, L=2 and so does not fit a byte; the fingerprints are stored as
// the quotient Round(v/L) instead, and every difference is therefore L times too small.
// Sum of (L*d)^2 is L^2 * sum of d^2, so the factor comes back out here exactly - no
// clamping, and the operands stay bytes for the SSE2 path.
QPV_FORCEINLINE int msdScore(const unsigned char *a, const unsigned char *b, const int count, const int scale) {
    const INT64 sum = msdSumSquares(a, b, count) * (INT64)scale * (INT64)scale;
    return (int)floor(sqrt((double)sum / ((double)count / 2.0)) + 0.5);
}

// Color-inverted and horizontally-flipped MSD counterparts for API callers that enable
// checkInverted or checkFlipped alongside wantMSD. Named away from msdScore() so
// run-tests.sh's msd_extract slice keeps only msdSumSquares/msdScore.
static int dupesMsdScoreInverted(const unsigned char *a, const unsigned char *b, const int count, const int scale) {
    const int invMax = (scale > 1) ? (int)floor(255.0 / (double)scale + 0.5) : 255;
    INT64 sum = 0;
    for ( int i = 0 ; i < count ; i++)
    {
        const int d = (int)a[i] - (invMax - (int)b[i]);
        sum += (INT64)d * d;
    }
    sum *= (INT64)scale * (INT64)scale;
    return (int)floor(sqrt((double)sum / ((double)count / 2.0)) + 0.5);
}

static int dupesMsdScoreFlipped(const unsigned char *a, const unsigned char *b, const int count, const int scale) {
    if (count!=1024)
       return msdScore(a, b, count, scale);

    INT64 sum = 0;
    for ( int y = 0 ; y < 32 ; y++)
    {
        const unsigned char *ra = a + y * 32;
        const unsigned char *rb = b + y * 32;
        for ( int x = 0 ; x < 32 ; x++)
        {
            const int d = (int)ra[x] - (int)rb[31 - x];
            sum += (INT64)d * d;
        }
    }
    sum *= (INT64)scale * (INT64)scale;
    return (int)floor(sqrt((double)sum / ((double)count / 2.0)) + 0.5);
}

// Applies one of the 8 dihedral transforms (D4) to a 32x32 grayscale fingerprint:
//   0 Id, 1 FlipX, 2 FlipY, 3 Rot180, 4 Transpose, 5 Rot90 CW, 6 Rot270 CW, 7 Anti-transpose.
// Matches the exact DCT sign-flip / transpose order in calcPHashDihedral().
static void dupesTransform32(const unsigned char *src, unsigned char *dst, int orient) {
    switch (orient)
    {
    case 1: // FlipX
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[y * 32 + (31 - x)];
        return;
    case 2: // FlipY
        for (int y = 0; y < 32; y++)
            memcpy(dst + y * 32, src + (31 - y) * 32, 32);
        return;
    case 3: // Rot180
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[(31 - y) * 32 + (31 - x)];
        return;
    case 4: // Transpose
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[x * 32 + y];
        return;
    case 5: // Rot90 CW
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[(31 - x) * 32 + y];
        return;
    case 6: // Rot270 CW
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[x * 32 + (31 - y)];
        return;
    case 7: // Anti-transpose
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++)
                dst[y * 32 + x] = src[(31 - x) * 32 + (31 - y)];
        return;
    default:
        memcpy(dst, src, 1024);
        return;
    }
}

// Zero-mean Normalized Cross-Correlation (ZNCC) mapped to the [0..400] distance scale:
//   dist = round((1 - zncc) * 200)
// so 0 = identical (or linear brightness/contrast transform, zncc = +1.0), 50 = zncc 0.75,
// 200 = uncorrelated (zncc = 0.0), 400 = opposite (zncc = -1.0).
// Exact single-pass INT64 arithmetic; graylevelCompressor scale cancels out identically.
QPV_FORCEINLINE int znccScore(const unsigned char *a, const unsigned char *b, const int count, const int scale, const bool inverted = false) {
    if (a==NULL || b==NULL || count < 1)
       return QPV_MSD_NONE;

    INT64 sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
    int i = 0;
    if (count <= 65536)
    {
       __m128i vSumA  = _mm_setzero_si128();
       __m128i vSumB  = _mm_setzero_si128();
       __m128i vSumAA = _mm_setzero_si128();
       __m128i vSumBB = _mm_setzero_si128();
       __m128i vSumAB = _mm_setzero_si128();
       const __m128i zero = _mm_setzero_si128();
       for ( ; i + 16 <= count ; i += 16)
       {
           const __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
           const __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
           vSumA = _mm_add_epi64(vSumA, _mm_sad_epu8(va, zero));
           vSumB = _mm_add_epi64(vSumB, _mm_sad_epu8(vb, zero));
           const __m128i alo = _mm_unpacklo_epi8(va, zero);
           const __m128i ahi = _mm_unpackhi_epi8(va, zero);
           const __m128i blo = _mm_unpacklo_epi8(vb, zero);
           const __m128i bhi = _mm_unpackhi_epi8(vb, zero);
           vSumAA = _mm_add_epi32(vSumAA, _mm_madd_epi16(alo, alo));
           vSumAA = _mm_add_epi32(vSumAA, _mm_madd_epi16(ahi, ahi));
           vSumBB = _mm_add_epi32(vSumBB, _mm_madd_epi16(blo, blo));
           vSumBB = _mm_add_epi32(vSumBB, _mm_madd_epi16(bhi, bhi));
           vSumAB = _mm_add_epi32(vSumAB, _mm_madd_epi16(alo, blo));
           vSumAB = _mm_add_epi32(vSumAB, _mm_madd_epi16(ahi, bhi));
       }

       sa = (INT64)_mm_cvtsi128_si32(vSumA) + (INT64)_mm_cvtsi128_si32(_mm_srli_si128(vSumA, 8));
       sb = (INT64)_mm_cvtsi128_si32(vSumB) + (INT64)_mm_cvtsi128_si32(_mm_srli_si128(vSumB, 8));

       vSumAA = _mm_add_epi32(vSumAA, _mm_shuffle_epi32(vSumAA, _MM_SHUFFLE(1, 0, 3, 2)));
       vSumAA = _mm_add_epi32(vSumAA, _mm_shuffle_epi32(vSumAA, _MM_SHUFFLE(2, 3, 0, 1)));
       saa = (INT64)(UINT)_mm_cvtsi128_si32(vSumAA);

       vSumBB = _mm_add_epi32(vSumBB, _mm_shuffle_epi32(vSumBB, _MM_SHUFFLE(1, 0, 3, 2)));
       vSumBB = _mm_add_epi32(vSumBB, _mm_shuffle_epi32(vSumBB, _MM_SHUFFLE(2, 3, 0, 1)));
       sbb = (INT64)(UINT)_mm_cvtsi128_si32(vSumBB);

       vSumAB = _mm_add_epi32(vSumAB, _mm_shuffle_epi32(vSumAB, _MM_SHUFFLE(1, 0, 3, 2)));
       vSumAB = _mm_add_epi32(vSumAB, _mm_shuffle_epi32(vSumAB, _MM_SHUFFLE(2, 3, 0, 1)));
       sab = (INT64)(UINT)_mm_cvtsi128_si32(vSumAB);
    }

    for ( ; i < count ; i++)
    {
        const INT64 va = (INT64)a[i];
        const INT64 vb = (INT64)b[i];
        sa  += va;
        sb  += vb;
        saa += va * va;
        sbb += vb * vb;
        sab += va * vb;
    }

    const INT64 n = (INT64)count;
    const INT64 varA = n * saa - sa * sa;
    const INT64 varB = n * sbb - sb * sb;
    double zncc;
    if (varA <= 0 || varB <= 0)
    {
       if (varA <= 0 && varB <= 0)
       {
          if (inverted)
          {
             const int invMax = (scale > 1) ? (int)floor(255.0 / (double)scale + 0.5) : 255;
             zncc = ((int)a[0] == invMax - (int)b[0]) ? 1.0 : 0.0;
          }
          else
             zncc = (a[0] == b[0]) ? 1.0 : 0.0;
       }
       else
          zncc = 0.0;
    }
    else
    {
       INT64 num = n * sab - sa * sb;
       if (inverted)
          num = -num;
       zncc = (double)num / sqrt((double)varA * (double)varB);
       if (zncc > 1.0) zncc = 1.0;
       else if (zncc < -1.0) zncc = -1.0;
    }

    return (int)floor((1.0 - zncc) * 200.0 + 0.5);
}

DLL_API int DLL_CALLCONV dupesZnccScore(const unsigned char *a, const unsigned char *b, int count, int scale, int inverted) {
    return znccScore(a, b, count, scale, inverted!=0);
}

static int dupesMsdScoreOrient(const unsigned char *a, const unsigned char *b, const int count, const int scale, const int orient, const bool inverted) {
    if (orient==0 || count!=1024)
       return inverted ? dupesMsdScoreInverted(a, b, count, scale) : msdScore(a, b, count, scale);

    if (orient==1 && !inverted)
       return dupesMsdScoreFlipped(a, b, count, scale);

    unsigned char bt[1024];
    dupesTransform32(b, bt, orient);
    return inverted ? dupesMsdScoreInverted(a, bt, 1024, scale) : msdScore(a, bt, 1024, scale);
}

static int dupesZnccScoreOrient(const unsigned char *a, const unsigned char *b, const int count, const int scale, const int orient, const bool inverted) {
    if (orient==0 || count!=1024)
       return znccScore(a, b, count, scale, inverted);

    unsigned char bt[1024];
    dupesTransform32(b, bt, orient);
    return znccScore(a, bt, 1024, scale, inverted);
}

// PDQ-calibrated gradient quality score (0..100) computed from a 32x32 grayscale fingerprint.
// Downsamples 32x32 to 16x16 via exact 2x2 sums (0..1020), sums integer-quantized horizontal
// and vertical gradients (|a - b| * 25 / 255, dead-zoning +/-2 noise to 0), and scales to
// 0..100 via min(100, gradSum / 90). Strictly invariant under all 8 dihedral orientations
// and colour inversion (255 - p).
static int dupesGradientQuality(const unsigned char *img32) {
    if (img32==NULL)
       return 0;

    int block[16][16];
    for (int r = 0; r < 16; r++)
    {
        const unsigned char *row0 = img32 + (r * 2) * 32;
        const unsigned char *row1 = row0 + 32;
        for (int c = 0; c < 16; c++)
        {
            const int x = c * 2;
            block[r][c] = (int)row0[x] + (int)row0[x + 1] + (int)row1[x] + (int)row1[x + 1];
        }
    }

    int gradSum = 0;
    for (int r = 0; r < 16; r++)
    {
        for (int c = 0; c < 15; c++)
        {
            const int d = block[r][c] - block[r][c + 1];
            gradSum += ((d < 0 ? -d : d) * 25) / 255;
        }
    }
    for (int r = 0; r < 15; r++)
    {
        for (int c = 0; c < 16; c++)
        {
            const int d = block[r][c] - block[r + 1][c];
            gradSum += ((d < 0 ? -d : d) * 25) / 255;
        }
    }

    const int q = gradSum / 90;
    return (q > 100) ? 100 : q;
}

DLL_API int DLL_CALLCONV dupesCalcGradientQuality(const unsigned char *img32, UINT size) {
    if (img32==NULL || size!=1024)
       return -1;
    return dupesGradientQuality(img32);
}

// The fingerprints live in the database as Chr(gray + 161), so the AHK string holding
// them is one UTF-16 code unit per pixel in U+00A1..U+01A0 and needs no conversion on
// the way in - AHK hands over the pointer and this walks it.
// AHK pads records with no usable fingerprint with code units below 161; the first one
// of a record is the flag, which keeps the blob dense and the stride constant.
// grayCompressor mirrors discretizeValue(): Round(v/level)*level, half away from zero.
// Only the QUOTIENT Round(v/level) is stored - the product reaches 256 for v=255,
// level=2 and would not fit a byte - and dupesPixScale carries the level back into
// msdScore(), which is exact because every difference simply scales by it.
// Decodes count records into slots [firstIndex, firstIndex+count) of the already-sized
// dupesPixData. Split out of decodeFingerprintBlob() so a whole-library candidate set can
// arrive in chunks: at 2 KB of UTF-16 per image, one blob covering every candidate is
// hundreds of megabytes AHK would have to hold while the DLL holds the decoded copy too.
static void decodeFingerprintChunk(const wchar_t *blob, const UINT firstIndex, const UINT count) {
    if (blob==NULL || count==0 || dupesPixStride==0)
       return;

    const UINT stride = dupesPixStride;
    if ((size_t)firstIndex > dupesPixOK.size() || (size_t)count > dupesPixOK.size() - (size_t)firstIndex)
       return;

    const size_t endIndex = (size_t)firstIndex + (size_t)count;
    if (endIndex > dupesPixData.size() / (size_t)stride)
       return;

    for ( UINT rec = 0 ; rec < count ; rec++)
    {
        const wchar_t *src = blob + (size_t)rec * stride;
        if (src[0] < 161)
           continue;

        const size_t slot = (size_t)firstIndex + (size_t)rec;
        unsigned char *dst = &dupesPixData[slot * (size_t)stride];
        for ( UINT k = 0 ; k < stride ; k++)
        {
            int v = (int)src[k] - 161;
            if (v < 0) v = 0;
            else if (v > 255) v = 255;
            if (dupesPixScale > 1)
               v = (int)floor((double)v / dupesPixScale + 0.5);
            dst[k] = (unsigned char)v;
        }
        dupesPixOK[slot] = 1;
    }
}

static void decodeFingerprintBlob(const wchar_t *blob, const UINT count, const UINT stride, const int grayCompressor) {
    dupesPixStride = 0;
    dupesPixScale = (grayCompressor > 1) ? grayCompressor : 1;
    if (stride==0 || (size_t)count > ((size_t)-1) / (size_t)stride)
    {
       dupesPixData.clear();
       dupesPixOK.clear();
       return;
    }
    try
    {
       dupesPixData.assign((size_t)count * (size_t)stride, 0);
       dupesPixOK.assign(count, 0);
    }
    catch (...)
    {
       dupesPixData.clear();
       dupesPixOK.clear();
       return;
    }
    dupesPixStride = stride;
    decodeFingerprintChunk(blob, 0, count);
}

void dupesQueryFreeRows();
// The sweep's collecting buffers and its block plan, both defined with the sweep further
// down. Forward-declared so the two release paths above the sweep can hand them back.
static void dupesSweepReleaseScratch();

static void dupesDropSavedPairs() {
    std::vector<DupePairRec>().swap(dupesSavedPairs);
    dupesSavedMSD = 0;
    dupesSavedMaxId = 0;
    dupesSavedMaxIdCount = 0;
    dupesHasSavedPairs = false;
}

static void dupesRestoreSavedPairs() {
    if (!dupesHasSavedPairs)
       return;

    dupesPairsList.swap(dupesSavedPairs);
    dupesPairsMSD = dupesSavedMSD;
    dupesPairsMaxId = dupesSavedMaxId;
    dupesPairsMaxIdCount = dupesSavedMaxIdCount;
    dupesDropSavedPairs();
}

// Releases everything the duplicate scan holds. AHK calls it on every exit path from
// filterDupeResultsByHdist(), including the abandoned ones: a partially read pair list
// would otherwise be handed to the next scan ahead of its own results.
DLL_API UINT DLL_CALLCONV dupesClearPairs() {
    dupesQueryFreeRows();
    dupesSweepReleaseScratch();
    dupesDropSavedPairs();
    dupesSweepActive = false;
    dupesFilterRows.clear();
    dupesFilterRows.shrink_to_fit();
    dupesPairsList.clear();
    dupesPairsList.shrink_to_fit();
    dupesPairsMSD = 0;
    dupesPairsMaxId = 0;
    dupesPairsMaxIdCount = 0;
    dupesPixData.clear();
    dupesPixData.shrink_to_fit();
    dupesPixOK.clear();
    dupesPixOK.shrink_to_fit();
    dupesScanHashes.clear();     dupesScanHashes.shrink_to_fit();
    dupesScanFlipped.clear();    dupesScanFlipped.shrink_to_fit();
    dupesScanInverted.clear();   dupesScanInverted.shrink_to_fit();
    dupesScanDihedral.clear();   dupesScanDihedral.shrink_to_fit();
    dupesScanInvDihedral.clear(); dupesScanInvDihedral.shrink_to_fit();
    dupesScanIDs.clear();        dupesScanIDs.shrink_to_fit();
    dupesScanGroupStart.clear(); dupesScanGroupStart.shrink_to_fit();
    dupesScanRowEnd.clear();     dupesScanRowEnd.shrink_to_fit();
    dupesPixStride = 0;
    dupesPixScale = 1;
    dupesPairsRead = 0;
    dupesScanRows = 0;
    dupesScanWantMSD = 0;
    dupesScanOuter = 0;
    dupesScanBlock = 0;
    dupesScanMihBlock = 0;
    memset((void*)&dupesScanState, 0, sizeof(dupesScanState));

    return 1;
}

// ---- the parallel pair sweep -----------------------------------------------------------
//
// A scan of a large library spends nearly all of its time here, so the sweep runs across
// every core the machine has. What gets fanned out is a BLOCK OF CANDIDATE ROWS, not one
// group and not one outer index of one group, because a real candidate set is both shapes
// at once: grouping by file size and megapixels gives hundreds of thousands of groups of
// two or three, and grouping by aspect ratio and frame count gives a handful of groups one
// of which holds most of the library. Cutting the work up by group, or by the outer indexes
// inside one group, is what this used to do, and neither fills the machine for the first
// shape - a group of three has two outer indexes and two comparisons, which is not enough
// to be worth a team however it is sliced, so the sweep ran on one core no matter how many
// the machine had. Rows are the unit that serves both, and dupesScanRowEnd[] is what makes
// a row self-describing: it says where that row's own group ends, so a block of rows never
// has to care how many groups it spans.
//
// The result order is the one a serial run would have produced - row ascending, and inner
// index ascending within a row - because every item of the block collects into a buffer of
// its own and the buffers are concatenated in PLANNING order afterwards. Nothing about the
// output depends on how many threads ran, on which item they took or on the order they
// finished in. Both callers rely on that: it is what makes the whole-scan sweep
// byte-identical to the per-group one, and it is why two identical scans of the same
// library cannot come back with different groups. See [[qpv-2026-08-dupes-sweep]].

// The threads are std::thread and NOT OpenMP, deliberately.
//
// dupesSweepSetThreads() below makes the width settable and dupesScanState.threads reports
// what was really used, so "is it threading?" is a question the application can answer
// instead of a question about the compiler.
#include <thread>
#include <atomic>

#define QPV_MIH_MIN_GROUP   4096u
#define QPV_MIH_MAX_R       9
#define QPV_MIH_MAX_TABLES  6

struct DupesMIHIndex;

struct DupesSweepCtx {
    const UINT64 *hashes;
    const UINT64 *flipped;     // may alias hashes when flipped detection is off
    const UINT64 *inverted;    // colour negatives' hashes; NULL when inverted detection is off
    const UINT64 *dihedral;    // 7*rows hashes (orientations 1..7); NULL unless checkFlipped == 2
    const UINT64 *invDihedral; // 7*rows hashes of negative (1..7); NULL unless checkFlipped == 2 && checkInverted == 1
    const UINT   *ids;
    const UINT   *rowEnd;      // NULL: every row's group ends at flatEnd (the one-group entry point)
    UINT   flatEnd;
    UINT64 hamMask;
    int    threshold;
    int    checkInverted;
    int    checkFlipped;       // 0 off, 1 H-flip, 2 8-way dihedral
    int    pixMetric;          // 0 off, 1 MSD, 2 ZNCC
    const DupesMIHIndex *mih;
};

struct DupesSweepItem {
    UINT   firstRow, lastRow;
    int    slot;
    int    failed;            // this item ran out of memory; see dupesRunPlan()
    size_t begin, count;
};

struct DupesSweepBufBody {
    std::vector<DupePairRec> v;
    std::vector<UINT64> mihBits;
    std::vector<UINT>   mihHits;
    UINT maxId;
};

struct DupesSweepBuf {
    std::vector<DupePairRec> v;
    std::vector<UINT64> mihBits;
    std::vector<UINT>   mihHits;
    UINT maxId = 0;
    char pad[128 - (sizeof(DupesSweepBufBody) % 128)];
};

// Multi-index hashing CSR tables for one active large group.
struct DupesMIHIndex {
    UINT   groupStart = 0;
    UINT   groupEnd = 0;
    UINT   M = 0;
    UINT64 hamMask = 0;
    int    threshold = -1;
    int    checkInverted = 0;
    int    checkFlipped = 0;
    bool   hasInvDihedral = false;
    bool   attempted = false;
    bool   active = false;
    int    m = 0;
    int    maxFlip = 0;
    int    w = 0;
    UINT   byteLut[QPV_MIH_MAX_TABLES][8][256];
    std::vector<UINT> head[QPV_MIH_MAX_TABLES];
    std::vector<UINT> vals[QPV_MIH_MAX_TABLES];

    void releaseTables() {
        for (int k = 0; k < QPV_MIH_MAX_TABLES; k++)
        {
            std::vector<UINT>().swap(head[k]);
            std::vector<UINT>().swap(vals[k]);
        }
        active = false;
        m = 0;
        maxFlip = 0;
        w = 0;
    }

    void release() {
        releaseTables();
        groupStart = 0;
        groupEnd = 0;
        M = 0;
        hamMask = 0;
        threshold = -1;
        checkInverted = 0;
        checkFlipped = 0;
        hasInvDihedral = false;
        attempted = false;
    }

    bool matches(UINT r, const DupesSweepCtx &C) const {
        const bool wantInvDih = (C.checkInverted == 1 && C.checkFlipped == 2 && C.invDihedral != NULL);
        return attempted && groupEnd > groupStart && r >= groupStart && r < groupEnd
            && hamMask == C.hamMask && threshold == C.threshold
            && checkInverted == C.checkInverted && checkFlipped == C.checkFlipped
            && hasInvDihedral == wantInvDih;
    }
};

static DupesMIHIndex               dupesMIH;
static std::vector<DupesSweepItem> dupesSweepPlan;
static std::vector<DupesSweepBuf>  dupesSweepBufs;
static bool dupesSweepAllocFailed = false;

static void dupesSweepReleaseScratch() {
    dupesMIH.release();
    dupesSweepPlan.clear();  dupesSweepPlan.shrink_to_fit();
    dupesSweepBufs.clear();  dupesSweepBufs.shrink_to_fit();
}

// The shared cursor a block's workers pull items off. One relaxed increment per item is
// the whole of the coordination between them: an item is millions of comparisons, so the
// contention is nothing, and taking them one at a time is what balances a block whose items
// are not all equally heavy - the same thing schedule(dynamic) was there for.
static std::atomic<int> dupesSweepCursor(0);

// How wide a team may be. hardware_concurrency() is the logical processor count of this
// process's processor group, which is what the machine can actually run at once.
static int dupesSweepHW = 0;
static int dupesSweepWidthSet = 0;      // 0 = one worker per hardware thread

static int dupesSweepThreads() {
    if (dupesSweepWidthSet > 0)
       return dupesSweepWidthSet;

    if (dupesSweepHW==0)
    {
       const unsigned int hw = std::thread::hardware_concurrency();
       int t = (hw > 0) ? (int)hw : 1;
       if (t < 1)
          t = 1;

       if (t > 256)   // one collecting buffer per worker; a machine this wide is not the
          t = 256;    // problem this code has

       dupesSweepHW = t;
    }

    return dupesSweepHW;
}

// Pins the sweep to a fixed number of workers; 0 puts it back to one per hardware thread.
// Returns the width now in force.
//
// It exists for two reasons. tests/sweep_smoke.cpp sweeps one candidate set with teams of
// 1, 2, 3, 5 and 8 and requires all five to come back byte-identical, which is the only way
// to prove the result does not depend on how the work was cut up. And it is the switch to
// reach for when a machine behaves oddly: pinning the sweep to 1 turns a threading question
// into a plain measurement, without a rebuild.
DLL_API int DLL_CALLCONV dupesSweepSetThreads(int n) {
    if (n < 0)
       n = 0;

    if (n > 256)
       n = 256;

    dupesSweepWidthSet = n;
    return dupesSweepThreads();
}

// Runs body(i) for every i in [0, count) across the same crew width the sweep uses, and
// returns when the last one is done. The items come off a shared cursor rather than being
// split up front, so a machine that will not give us a thread is slower and not wrong -
// whatever the crew does not take, the calling thread does.
//
// body() must not throw: it runs on threads whose entry point is this lambda, and an
// exception out of one calls std::terminate. The only caller is the hash loop, whose three
// hash functions are arithmetic over a stack buffer.
//
// worthATeam is the caller saying whether one item is expensive enough to be worth handing
// to another thread, because count alone cannot tell: 512 items are 512 items whether each
// one is a DCT or a handful of comparisons. Starting and joining the crew costs about the
// same either way, and for the cheap hashes that is several times the work itself - see the
// measurements at the call site in dupesHashStep().
template <class F>
static void dupesParallelFor(const int count, F body, const bool worthATeam = true) {
    if (count < 1)
       return;

    int team = worthATeam ? dupesSweepThreads() : 1;
    if (team > count)
       team = count;

    if (team < 2)
    {
       for ( int i = 0 ; i < count ; i++)
           body(i);

       return;
    }

    std::atomic<int> cursor(0);
    std::atomic<int> *pCursor = &cursor;
    std::vector<std::thread> crew;
    const auto run = [pCursor, count, &body]() {
        for (;;)
        {
            const int i = pCursor->fetch_add(1, std::memory_order_relaxed);
            if (i >= count)
               break;

            body(i);
        }
    };

    try
    {
        crew.reserve((size_t)(team - 1));
        for ( int t = 1 ; t < team ; t++)
            crew.push_back(std::thread(run));
    }
    catch (...)
    {
        // out of threads or out of memory; the cursor covers whatever did not start
    }

    run();
    for ( size_t t = 0 ; t < crew.size() ; t++)
        crew[t].join();
}

// What one candidate row costs on top of its comparisons: the group-end lookup and the
// inner loop's setup, and for a singleton nothing else at all. Blocks are planned in these
// units rather than in comparisons, because a candidate set of 300 000 groups of three is
// almost no comparisons and a very great deal of loop - planned by comparisons alone, one
// block would swallow the entire scan and the cancel latency with it.
#define QPV_SWEEP_ROW_COST   4
// Never cut an item smaller than this: below it handing the item out costs more than
// running it does.
#define QPV_SWEEP_MIN_ITEM   4096
// And never plan more items than this in one block, whatever the arithmetic says.
#define QPV_SWEEP_MAX_ITEMS  4096

QPV_FORCEINLINE UINT qpvCtz64(UINT64 x) {
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_AMD64))
    unsigned long idx = 0;
    _BitScanForward64(&idx, x);
    return (UINT)idx;
#elif defined(_MSC_VER)
    unsigned long idx = 0;
    if (_BitScanForward(&idx, (unsigned long)(x & 0xFFFFFFFFu)))
       return (UINT)idx;
    _BitScanForward(&idx, (unsigned long)(x >> 32));
    return (UINT)(idx + 32);
#elif defined(__GNUC__) || defined(__clang__)
    return (UINT)__builtin_ctzll((unsigned long long)x);
#else
    UINT n = 0;
    while ((x & 1ULL) == 0) { x >>= 1; n++; }
    return n;
#endif
}

QPV_FORCEINLINE UINT dupesScorePixOrient(const int metric, const unsigned char *pa, const unsigned char *pb, const int stride, const int scale, const int orient, const bool inverted) {
    return (metric==2)
         ? (UINT)dupesZnccScoreOrient(pa, pb, stride, scale, orient, inverted)
         : (UINT)dupesMsdScoreOrient(pa, pb, stride, scale, orient, inverted);
}

QPV_FORCEINLINE void dupesCheckAndEmitPair(
    const DupesSweepCtx &C, const UINT secondIndex, const UINT mainIndex,
    const UINT64 hashSecond, const UINT64 invert2ndindex, const UINT64 flipped2ndindex,
    std::vector<DupePairRec> &out, UINT &maxId) {
    const UINT64 hMain = C.hashes[mainIndex];
    const UINT64 hamMask = C.hamMask;
    const int threshold = C.threshold;

    int bestDiff;
    unsigned int normMask = 0, invMask = 0;

    if (C.checkFlipped==2 && C.dihedral!=NULL)
    {
       bestDiff = hammingDistance(hMain, hashSecond, hamMask);
       if (bestDiff < threshold)
          normMask |= 1u;

       const UINT64 *dih = C.dihedral + (size_t)secondIndex * 7;
       for (int k = 0; k < 7; k++)
       {
           const int d = hammingDistance(hMain, dih[k], hamMask);
           if (d < bestDiff) bestDiff = d;
           if (d < threshold) normMask |= (1u << (k + 1));
       }

       if (C.checkInverted==1)
       {
          const int di0 = hammingDistance(hMain, invert2ndindex, hamMask);
          if (di0 < bestDiff) bestDiff = di0;
          if (di0 < threshold) invMask |= 1u;

          if (C.invDihedral!=NULL)
          {
             const UINT64 *invDih = C.invDihedral + (size_t)secondIndex * 7;
             for (int k = 0; k < 7; k++)
             {
                 const int d = hammingDistance(hMain, invDih[k], hamMask);
                 if (d < bestDiff) bestDiff = d;
                 if (d < threshold) invMask |= (1u << (k + 1));
             }
          }
       }

       if (bestDiff >= threshold)
          return;
    }
    else
    {
       const int diff  = hammingDistance(hMain, hashSecond, hamMask);
       const int diff2 = (C.checkInverted==1) ? hammingDistance(hMain, invert2ndindex, hamMask) : 900;
       const int diff3 = (C.checkFlipped==1)  ? hammingDistance(hMain, flipped2ndindex, hamMask) : 900;

       bestDiff = diff;
       if (diff2 < bestDiff) bestDiff = diff2;
       if (diff3 < bestDiff) bestDiff = diff3;

       if (bestDiff >= threshold)
          return;

       if (diff  < threshold) normMask |= 1u;
       if (diff3 < threshold) normMask |= 2u;   // orient 1 = FlipX
       if (diff2 < threshold) invMask  |= 1u;
    }

    UINT mse = QPV_MSD_NONE;
    if (C.pixMetric > 0 && dupesPixOK[mainIndex] && dupesPixOK[secondIndex])
    {
       const unsigned char *pa = &dupesPixData[(size_t)mainIndex * dupesPixStride];
       const unsigned char *pb = &dupesPixData[(size_t)secondIndex * dupesPixStride];
       const int stride = (int)dupesPixStride;
       bool haveMse = false;
       for (unsigned int m = normMask; m != 0; m &= m - 1)
       {
           const UINT s = dupesScorePixOrient(C.pixMetric, pa, pb, stride, dupesPixScale, (int)qpvCtz64(m), false);
           if (!haveMse || s < mse) { mse = s; haveMse = true; }
       }
       for (unsigned int m = invMask; m != 0; m &= m - 1)
       {
           const UINT s = dupesScorePixOrient(C.pixMetric, pa, pb, stride, dupesPixScale, (int)qpvCtz64(m), true);
           if (!haveMse || s < mse) { mse = s; haveMse = true; }
       }
    }

    const UINT idA = C.ids[mainIndex], idB = C.ids[secondIndex];
    if (idA > maxId) maxId = idA;
    if (idB > maxId) maxId = idB;
    out.push_back({ idA, idB, (UINT)bestDiff, mse });
}

QPV_FORCEINLINE UINT mihExtractKey(const UINT lut[8][256], const UINT64 h) {
    return lut[0][ h        & 0xFFu]
         | lut[1][(h >>  8) & 0xFFu]
         | lut[2][(h >> 16) & 0xFFu]
         | lut[3][(h >> 24) & 0xFFu]
         | lut[4][(h >> 32) & 0xFFu]
         | lut[5][(h >> 40) & 0xFFu]
         | lut[6][(h >> 48) & 0xFFu]
         | lut[7][(h >> 56)        ];
}

// Builds MIH CSR tables for [gStart, gEnd), or marks attempted=true, active=false on
// skew/OOM/unsupported parameters so the caller falls back to brute force.
static bool dupesMIHBuild(const DupesSweepCtx &C, const UINT gStart, const UINT gEnd) {
    dupesMIH.release();
    dupesMIH.groupStart = gStart;
    dupesMIH.groupEnd = gEnd;
    dupesMIH.M = (gEnd > gStart) ? (gEnd - gStart) : 0;
    dupesMIH.hamMask = C.hamMask;
    dupesMIH.threshold = C.threshold;
    dupesMIH.checkInverted = C.checkInverted;
    dupesMIH.checkFlipped = C.checkFlipped;
    dupesMIH.hasInvDihedral = (C.checkInverted == 1 && C.checkFlipped == 2 && C.invDihedral != NULL);
    dupesMIH.attempted = true;

    const UINT M = dupesMIH.M;
    if (M < QPV_MIH_MIN_GROUP || C.threshold < 1)
       return false;

    const int r = C.threshold - 1;
    if (r > QPV_MIH_MAX_R)
       return false;

    int activeBits[64];
    int B = 0;
    for (int b = 0; b < 64; b++)
        if ((C.hamMask >> b) & 1ULL)
           activeBits[B++] = b;

    if (r >= B || B < 8)
       return false;

    int lgM = 0;
    while ((1u << lgM) < M && lgM < 20)
        lgM++;

    int bestM = 0, bestFlip = 0, bestW = 0;
    double bestEst = 1e30;

    if (r + 1 <= QPV_MIH_MAX_TABLES)
    {
       const int mA = r + 1;
       int wA = B / mA;
       if (wA > lgM + 1) wA = lgM + 1;
       if (wA > 20) wA = 20;
       if (wA >= 8)
       {
          bestM = mA;
          bestFlip = 0;
          bestW = wA;
          bestEst = (double)mA * (4.0 + 6.0 * (double)M / (double)(1u << wA));
       }
    }

    if (r >= 2 && (r / 2) + 1 <= QPV_MIH_MAX_TABLES)
    {
       const int mB = (r / 2) + 1;
       int wB = B / mB;
       if (wB > lgM + 1) wB = lgM + 1;
       if (wB > 18) wB = 18;
       if (wB >= 11)
       {
          const double probes = (double)mB * (double)(1 + wB);
          const double estB = probes * (4.0 + 6.0 * (double)M / (double)(1u << wB));
          if (estB < bestEst)
          {
             bestM = mB;
             bestFlip = 1;
             bestW = wB;
             bestEst = estB;
          }
       }
    }

    if (bestM < 1)
       return false;

    int bitPos[QPV_MIH_MAX_TABLES][20];
    int bitCnt[QPV_MIH_MAX_TABLES] = {};
    for (int i = 0; i < B; i++)
    {
        const int k = i % bestM;
        if (bitCnt[k] < bestW)
           bitPos[k][bitCnt[k]++] = activeBits[i];
    }

    for (int k = 0; k < bestM; k++)
    {
        memset(dupesMIH.byteLut[k], 0, sizeof(dupesMIH.byteLut[k]));
        for (int outBit = 0; outBit < bestW; outBit++)
        {
            const int srcBit = bitPos[k][outBit];
            const int byteIdx = srcBit >> 3;
            const int inByteMask = 1 << (srcBit & 7);
            const UINT outMask = 1u << outBit;
            UINT *tbl = dupesMIH.byteLut[k][byteIdx];
            for (int v = 0; v < 256; v++)
                if (v & inByteMask)
                   tbl[v] |= outMask;
        }
    }

    const UINT nbuckets = 1u << bestW;
    const UINT maskKey = nbuckets - 1u;
    try
    {
        for (int k = 0; k < bestM; k++)
            dupesMIH.head[k].assign((size_t)nbuckets + 1, 0);
    }
    catch (...)
    {
        dupesMIH.releaseTables();
        return false;
    }

    const UINT64 *gh = C.hashes + gStart;
    const bool parBuild = (M >= 16384u && bestM >= 2);
    dupesParallelFor(bestM, [gh, M](int k) {
        UINT *hd = dupesMIH.head[k].data();
        const UINT (*lut)[256] = dupesMIH.byteLut[k];
        for (UINT i = 0; i < M; i++)
            hd[mihExtractKey(lut, gh[i]) + 1]++;
    }, parBuild);

    const double bfPairs = (double)M * (double)(M - 1) * 0.5;
    const int orientMult = (C.checkFlipped==2 && C.dihedral!=NULL) ? 8 : (C.checkFlipped==1 ? 2 : 1);
    const int invMult = (C.checkInverted==1) ? ((C.checkFlipped==2 && C.invDihedral!=NULL) ? 8 : 1) : 0;
    const int mult = orientMult + invMult;
    const double probeOps = (double)M * (double)bestM * (double)(1 + bestFlip * bestW) * (double)mult;
    double candEntries = 0.0;
    for (int k = 0; k < bestM; k++)
    {
        const UINT *cnt = dupesMIH.head[k].data() + 1;
        double sameAndFlip = 0.0;
        double invPairs = 0.0;
        for (UINT b = 0; b < nbuckets; b++)
        {
            const double c = (double)cnt[b];
            if (c == 0.0)
               continue;

            sameAndFlip += c * (c - 1.0) * 0.5;
            if (C.checkInverted==1)
               invPairs += c * (double)cnt[b ^ maskKey] * 0.5;

            if (bestFlip == 1)
            {
               for (int bit = 0; bit < bestW; bit++)
               {
                   const UINT nb = b ^ (1u << bit);
                   sameAndFlip += c * (double)cnt[nb] * 0.5;
                   if (C.checkInverted==1)
                      invPairs += c * (double)cnt[(b ^ maskKey) ^ (1u << bit)] * 0.5;
               }
            }
        }
        candEntries += sameAndFlip * (double)orientMult;
        if (invMult > 0)
           candEntries += invPairs * (double)invMult;
    }

    const double bfOps = bfPairs * (double)mult;
    if (candEntries > bfOps * 0.25 || candEntries * 6.0 + probeOps * 2.0 > bfOps * 0.70)
    {
       dupesMIH.releaseTables();
       return false;
    }

    try
    {
        for (int k = 0; k < bestM; k++)
            dupesMIH.vals[k].resize(M);
    }
    catch (...)
    {
        dupesMIH.releaseTables();
        return false;
    }

    dupesParallelFor(bestM, [gh, M, nbuckets](int k) {
        UINT *hd = dupesMIH.head[k].data();
        UINT *vl = dupesMIH.vals[k].data();
        const UINT (*lut)[256] = dupesMIH.byteLut[k];
        for (UINT b = 1; b <= nbuckets; b++)
            hd[b] += hd[b - 1];
        for (UINT i = 0; i < M; i++)
            vl[hd[mihExtractKey(lut, gh[i])]++] = i;
        memmove(hd + 1, hd, (size_t)nbuckets * sizeof(UINT));
        hd[0] = 0;
    }, parBuild);

    dupesMIH.m = bestM;
    dupesMIH.maxFlip = bestFlip;
    dupesMIH.w = bestW;
    dupesMIH.active = true;
    return true;
}

static void mihSweepRowsInto(const DupesSweepCtx &C, const DupesMIHIndex &MIH, const UINT firstRow, const UINT lastRow, DupesSweepBuf &buf) {
    const UINT gStart = MIH.groupStart;
    const UINT M = MIH.M;
    const int m = MIH.m;
    const int maxFlip = MIH.maxFlip;
    const int w = MIH.w;
    const UINT64 hamMask = C.hamMask;
    const int threshold = C.threshold;
    const int checkInverted = C.checkInverted;
    const int checkFlipped = C.checkFlipped;
    const UINT64 *givenHashesArray = C.hashes;
    const UINT64 *givenFlippedHashesArray = C.flipped;
    const UINT64 *givenInvertedHashesArray = C.inverted;
    std::vector<DupePairRec> &out = buf.v;
    std::vector<UINT> &hits = buf.mihHits;

    const size_t needWords = ((size_t)M + 63u) >> 6;
    if (buf.mihBits.size() < needWords)
       buf.mihBits.assign(needWords, 0ULL);

    UINT64 *bits = buf.mihBits.data();
    const size_t denseCap = ((needWords >> 2) > 256u) ? (needWords >> 2) : 256u;

    for ( UINT secondIndex = firstRow ; secondIndex <= lastRow ; secondIndex++)
    {
        const UINT localS = secondIndex - gStart;
        if (localS + 1 >= M)
           continue;

        const UINT64 hashSecond = givenHashesArray[secondIndex];
        const UINT64 invert2ndindex = (checkInverted==1) ? givenInvertedHashesArray[secondIndex] : 0;
        const UINT64 flipped2ndindex = (checkFlipped==1) ? givenFlippedHashesArray[secondIndex] : 0;

        UINT64 probes[16];
        int nProbes = 0;
        auto addProbe = [&](const UINT64 h) {
            for (int p = 0; p < nProbes; p++)
                if (((probes[p] ^ h) & hamMask) == 0)
                   return;
            probes[nProbes++] = h;
        };
        addProbe(hashSecond);
        if (checkInverted==1)
           addProbe(invert2ndindex);
        if (checkFlipped==1)
           addProbe(flipped2ndindex);
        else if (checkFlipped==2 && C.dihedral!=NULL)
        {
           const UINT64 *dih = C.dihedral + (size_t)secondIndex * 7;
           for (int d = 0; d < 7; d++)
               addProbe(dih[d]);
           if (checkInverted==1 && C.invDihedral!=NULL)
           {
              const UINT64 *invDih = C.invDihedral + (size_t)secondIndex * 7;
              for (int d = 0; d < 7; d++)
                  addProbe(invDih[d]);
           }
        }

        // Single-bucket exact lookup: vals[0] is already unique and ascending.
        if (m == 1 && maxFlip == 0 && nProbes == 1)
        {
           const UINT key = mihExtractKey(MIH.byteLut[0], hashSecond);
           const UINT *hd = MIH.head[0].data();
           const UINT *vl = MIH.vals[0].data();
           const UINT lo = hd[key], hi = hd[key + 1];
           if (lo == hi || vl[hi - 1] <= localS)
              continue;

           UINT pos = lo;
           if (vl[pos] <= localS)
           {
              UINT l = lo + 1, r = hi;
              while (l < r)
              {
                  const UINT mid = l + ((r - l) >> 1);
                  if (vl[mid] <= localS) l = mid + 1;
                  else r = mid;
              }
              pos = l;
           }
           for ( ; pos < hi ; pos++)
               dupesCheckAndEmitPair(C, secondIndex, gStart + vl[pos], hashSecond, invert2ndindex, flipped2ndindex, out, buf.maxId);
           continue;
        }

        hits.clear();
        bool denseBits = false;
        size_t hitCount = 0;

        auto probeBucket = [&](const UINT *hd, const UINT *vl, const UINT b, const UINT64 probeHash) {
            const UINT lo = hd[b];
            const UINT hi = hd[b + 1];
            if (lo == hi || vl[hi - 1] <= localS)
               return;

            UINT pos = lo;
            if (vl[pos] <= localS)
            {
               UINT l = lo + 1, r = hi;
               while (l < r)
               {
                   const UINT mid = l + ((r - l) >> 1);
                   if (vl[mid] <= localS) l = mid + 1;
                   else r = mid;
               }
               pos = l;
            }
            for ( ; pos < hi ; pos++)
            {
                const UINT cand = vl[pos];
                UINT64 &word = bits[cand >> 6];
                const UINT64 bit = 1ULL << (cand & 63);
                if ((word & bit) != 0)
                   continue;

                const UINT64 hMain = givenHashesArray[gStart + cand];
                if (hammingDistance(hMain, probeHash, hamMask) >= threshold)
                   continue;

                if (!denseBits)
                {
                   if (hits.size() < denseCap)
                      hits.push_back(cand);
                   else
                      denseBits = true;
                }
                word |= bit;
                hitCount++;
            }
        };

        auto probeKey = [&](const int k, const UINT key, const UINT64 probeHash) {
            const UINT *hd = MIH.head[k].data();
            const UINT *vl = MIH.vals[k].data();
            probeBucket(hd, vl, key, probeHash);
            if (maxFlip == 1)
            {
               for (int bit = 0; bit < w; bit++)
                   probeBucket(hd, vl, key ^ (1u << bit), probeHash);
            }
        };

        for (int k = 0; k < m; k++)
        {
            for (int p = 0; p < nProbes; p++)
                probeKey(k, mihExtractKey(MIH.byteLut[k], probes[p]), probes[p]);
        }

        if (hitCount == 0)
           continue;

        if (denseBits)
        {
           // Extract true matches directly from the bitset in ascending order (no sort).
           for (size_t wIdx = (size_t)(localS >> 6); wIdx < needWords; wIdx++)
           {
               UINT64 wv = bits[wIdx];
               if (wv == 0)
                  continue;

               bits[wIdx] = 0;
               const UINT base = (UINT)(wIdx << 6);
               while (wv != 0)
               {
                   const UINT bpos = qpvCtz64(wv);
                   wv &= wv - 1;
                   dupesCheckAndEmitPair(C, secondIndex, gStart + base + bpos, hashSecond, invert2ndindex, flipped2ndindex, out, buf.maxId);
               }
           }
        }
        else
        {
           for (size_t i = 0; i < hits.size(); i++)
               bits[hits[i] >> 6] = 0;

           if (hits.size() > 1)
              std::sort(hits.begin(), hits.end());

           for (size_t i = 0; i < hits.size(); i++)
               dupesCheckAndEmitPair(C, secondIndex, gStart + hits[i], hashSecond, invert2ndindex, flipped2ndindex, out, buf.maxId);
        }
    }
}

static void sweepRowsInto(const DupesSweepCtx &C, const UINT firstRow, const UINT lastRow, std::vector<DupePairRec> &out, UINT &maxId) {
    const UINT64 *givenHashesArray = C.hashes;
    const UINT64 *givenFlippedHashesArray = C.flipped;
    const UINT64 *givenInvertedHashesArray = C.inverted;
    const UINT   *rowEnd   = C.rowEnd;
    const int  checkInverted = C.checkInverted;
    const int  checkFlipped  = C.checkFlipped;

    for ( UINT secondIndex = firstRow ; secondIndex <= lastRow ; secondIndex++)
    {
        const UINT n = (rowEnd!=NULL) ? rowEnd[secondIndex] : C.flatEnd;
        if (secondIndex + 1 >= n)
           continue;

        const UINT64 hashSecond = givenHashesArray[secondIndex];
        const UINT64 invert2ndindex = (checkInverted==1) ? givenInvertedHashesArray[secondIndex] : 0;
        const UINT64 flipped2ndindex = (checkFlipped==1) ? givenFlippedHashesArray[secondIndex] : 0;

        for ( UINT mainIndex = secondIndex + 1 ; mainIndex < n ; mainIndex++)
            dupesCheckAndEmitPair(C, secondIndex, mainIndex, hashSecond, invert2ndindex, flipped2ndindex, out, maxId);
    }
}

static void dupesReservePairs(size_t need) {
    size_t cap = dupesPairsList.capacity();
    if (need <= cap)
       return;

    if (cap < 4096)
       cap = 4096;

    while (cap < need)
    {
        const size_t grown = cap + cap / 2;
        if (grown <= cap)
        {
           cap = need;
           break;
        }

        cap = grown;
    }

    dupesPairsList.reserve(cap);
}

static INT64 dupesPlanRows(const DupesSweepCtx &C, const UINT firstRow, const UINT lastRow, const INT64 costBudget, const INT64 itemTarget, UINT &stoppedAt, const UINT stopBeforeLarge = 0) {
    dupesSweepPlan.clear();
    stoppedAt = firstRow;
    if (firstRow > lastRow)
       return 0;

    const UINT  *rowEnd = C.rowEnd;
    const INT64  last = (INT64)lastRow;
    INT64 comparisons = 0, cost = 0;
    INT64 r = (INT64)firstRow;
    bool hitLarge = false;
    while (r <= last && !hitLarge)
    {
        const INT64 itemFirst = r;
        INT64 itemCost = 0;
        while (r <= last)
        {
            const UINT row = (UINT)r;
            const UINT end = (rowEnd!=NULL) ? rowEnd[row] : C.flatEnd;
            if (stopBeforeLarge > 0 && rowEnd!=NULL && r > (INT64)firstRow
                && (row == 0 || rowEnd[row - 1] <= row)
                && end > row && (end - row) >= stopBeforeLarge)
            {
               hitLarge = true;
               break;
            }
            const INT64 c = (end > row + 1) ? (INT64)(end - row - 1) : 0;
            comparisons += c;
            cost        += c + QPV_SWEEP_ROW_COST;
            itemCost    += c + QPV_SWEEP_ROW_COST;
            r++;
            if (itemCost >= itemTarget)
               break;
        }

        if (r == itemFirst)
           break;

        DupesSweepItem it;
        it.firstRow = (UINT)itemFirst;
        it.lastRow  = (UINT)(r - 1);
        it.slot   = 0;
        it.failed = 0;
        it.begin  = 0;
        it.count  = 0;
        try
        {
            dupesSweepPlan.push_back(it);
        }
        catch (...)
        {
            dupesSweepPlan.clear();
            dupesSweepAllocFailed = true;
            stoppedAt = firstRow;
            return 0;
        }
        if (costBudget > 0 && cost >= costBudget)
           break;

        if ((INT64)dupesSweepPlan.size() >= QPV_SWEEP_MAX_ITEMS)
           break;
    }

    stoppedAt = (UINT)r;
    return comparisons;
}

static INT64 dupesPlanMihRows(const UINT firstRow, const UINT groupEnd, const UINT rowBudget, const int nThreads, UINT &stoppedAt) {
    dupesSweepPlan.clear();
    stoppedAt = firstRow;
    if (firstRow >= groupEnd)
       return 0;

    UINT take = groupEnd - firstRow;
    if (rowBudget > 0 && take > rowBudget)
       take = rowBudget;
    if (take < 1)
       take = 1;

    UINT itemRows = take / (UINT)(nThreads * 8);
    if (itemRows < 32)
       itemRows = 32;
    const UINT minItemForCap = (take + QPV_SWEEP_MAX_ITEMS - 1) / QPV_SWEEP_MAX_ITEMS;
    if (itemRows < minItemForCap)
       itemRows = minItemForCap;

    const UINT planEnd = firstRow + take;
    UINT r = firstRow;
    while (r < planEnd)
    {
        UINT itemEnd = r + itemRows;
        if (itemEnd > planEnd)
           itemEnd = planEnd;

        DupesSweepItem it;
        it.firstRow = r;
        it.lastRow  = itemEnd - 1;
        it.slot   = 0;
        it.failed = 0;
        it.begin  = 0;
        it.count  = 0;
        try
        {
            dupesSweepPlan.push_back(it);
        }
        catch (...)
        {
            dupesSweepPlan.clear();
            dupesSweepAllocFailed = true;
            stoppedAt = firstRow;
            return 0;
        }
        r = itemEnd;
    }

    stoppedAt = planEnd;
    const INT64 rows = (INT64)(planEnd - firstRow);
    const INT64 hi = (INT64)(groupEnd - firstRow - 1);
    const INT64 lo = (INT64)(groupEnd - planEnd);
    return (hi + lo) * rows / 2;
}

static void dupesSweepWorker(const DupesSweepCtx *ctx, DupesSweepItem *items, const int nItems, DupesSweepBuf *bufs, const int slot) {
    std::vector<DupePairRec> &out = bufs[slot].v;
    for (;;)
    {
        const int i = dupesSweepCursor.fetch_add(1, std::memory_order_relaxed);
        if (i >= nItems)
           break;

        const size_t begin = out.size();
        int failed = 0;
        try
        {
            if (ctx->mih!=NULL)
               mihSweepRowsInto(*ctx, *ctx->mih, items[i].firstRow, items[i].lastRow, bufs[slot]);
            else
               sweepRowsInto(*ctx, items[i].firstRow, items[i].lastRow, out, bufs[slot].maxId);
        }
        catch (...)
        {
            failed = 1;
            if (!bufs[slot].mihBits.empty())
               std::fill(bufs[slot].mihBits.begin(), bufs[slot].mihBits.end(), 0ULL);
            bufs[slot].mihHits.clear();
        }

        items[i].slot   = slot;
        items[i].failed = failed;
        items[i].begin  = begin;
        items[i].count  = out.size() - begin;
    }
}

static size_t dupesRunPlan(const DupesSweepCtx &C, const int nThreads, int *teamOut) {
    const int nItems = (int)dupesSweepPlan.size();
    if (teamOut!=NULL)
       *teamOut = 0;

    if (nItems < 1)
       return 0;

    int team = nThreads;
    if (team > nItems)
       team = nItems;

    if (team < 1)
       team = 1;

    if ((int)dupesSweepBufs.size() < team)
    {
       try
       {
           dupesSweepBufs.resize((size_t)team);
       }
       catch (...)
       {
           if (dupesSweepBufs.empty())
           {
              try
              {
                  dupesSweepBufs.resize(1);
              }
              catch (...)
              {
                  dupesSweepAllocFailed = true;
                  return 0;
              }
           }
           team = (int)dupesSweepBufs.size();
       }
    }

    for ( int t = 0 ; t < team ; t++)
    {
        dupesSweepBufs[t].v.clear();
        dupesSweepBufs[t].maxId = 0;
    }

    DupesSweepItem *items = dupesSweepPlan.data();
    DupesSweepBuf  *bufs  = dupesSweepBufs.data();
    const DupesSweepCtx *ctx = &C;
    dupesSweepCursor.store(0, std::memory_order_relaxed);

    std::vector<std::thread> crew;
    if (team > 1)
    {
       try
       {
           crew.reserve((size_t)(team - 1));
           for ( int t = 1 ; t < team ; t++)
               crew.push_back(std::thread(dupesSweepWorker, ctx, items, nItems, bufs, t));
       }
       catch (...)
       {
       }
    }

    dupesSweepWorker(ctx, items, nItems, bufs, 0);
    for ( size_t t = 0 ; t < crew.size() ; t++)
        crew[t].join();

    if (teamOut!=NULL)
       *teamOut = (int)crew.size() + 1;

    size_t results = 0;
    for ( int i = 0 ; i < nItems ; i++)
    {
        results += dupesSweepPlan[i].count;
        if (dupesSweepPlan[i].failed!=0)
           dupesSweepAllocFailed = true;
    }

    if (results > 0)
    {
       try
       {
           dupesReservePairs(dupesPairsList.size() + results);
           for ( int i = 0 ; i < nItems ; i++)
           {
               const DupesSweepItem &it = dupesSweepPlan[i];
               if (it.count==0)
                  continue;

               const std::vector<DupePairRec> &src = dupesSweepBufs[it.slot].v;
               dupesPairsList.insert(dupesPairsList.end(), src.begin() + it.begin, src.begin() + it.begin + it.count);
           }
           if (dupesPairsMaxIdCount + results == dupesPairsList.size())
           {
              for (int t = 0; t < team; t++)
                  if (dupesSweepBufs[t].maxId > dupesPairsMaxId)
                     dupesPairsMaxId = dupesSweepBufs[t].maxId;
              dupesPairsMaxIdCount = dupesPairsList.size();
           }
       }
       catch (...)
       {
           dupesSweepAllocFailed = true;
       }
    }

    return results;
}

// Compares outer indexes [firstOuter, lastOuter] against everything after them inside the
// half-open candidate range [groupFirst, groupEnd), and appends the surviving pairs to
// dupesPairsList. Returns how many it appended.
//
// This is the one-group entry point dupesSweepPairs() drives, where every row of the range
// shares one group end and C.rowEnd is therefore NULL. dupesScanStep() does not come
// through here - it plans its own blocks, which is the whole point of the rewrite - but
// both go through the same planner, the same worker and the same concatenation, so the two
// cannot drift apart. tests/sweep_smoke.cpp asserts they agree record for record.
static UINT sweepOuterRange(const DupesSweepCtx &C, const UINT groupFirst, const UINT groupEnd, const UINT firstOuter, const UINT lastOuter) {
    (void)groupFirst;
    if (firstOuter > lastOuter || lastOuter >= groupEnd)
       return 0;

    // The group is flat here, so the cost of the range is closed-form: outer index m
    // compares against groupEnd-m-1 others, which is an arithmetic series.
    const INT64 rows = (INT64)lastOuter - (INT64)firstOuter + 1;
    const INT64 hi = (INT64)groupEnd - (INT64)firstOuter - 1;
    const INT64 lo = (INT64)groupEnd - (INT64)lastOuter - 1;
    const INT64 cost = (hi + lo) * rows / 2 + rows * QPV_SWEEP_ROW_COST;

    const int nThreads = dupesSweepThreads();
    INT64 itemTarget = cost / ((INT64)nThreads * 8);
    if (itemTarget < QPV_SWEEP_MIN_ITEM)
       itemTarget = QPV_SWEEP_MIN_ITEM;

    // One plan is capped at QPV_SWEEP_MAX_ITEMS items, so a range wide enough to overflow
    // it takes more than one pass. It cannot happen with the item size above; the loop is
    // what makes "sweeps the whole range" true rather than nearly true.
    size_t results = 0;
    UINT next = firstOuter;
    while (next <= lastOuter)
    {
        UINT stoppedAt = next;
        dupesPlanRows(C, next, lastOuter, -1, itemTarget, stoppedAt);
        if (stoppedAt <= next)
           break;

        results += dupesRunPlan(C, nThreads, NULL);
        next = stoppedAt;
    }

    return (UINT)results;
}

// Renamed from hammingDistanceOverArray() when the mean-squared difference moved in
// here: the signature gained four parameters, and an export whose argument list changes
// under a __stdcall caller is a stack corruption waiting for a stale qpvmain.dll. A new
// name makes a version mismatch a clean "function not found" instead.
//
// Sweeps ONE group per call, in batches of "stepping" outer indexes. The scan path
// (dupesScanBegin/Step) superseded it - it walks every group from one entry point under a
// time budget - but this stays exported and stays the simplest statement of what the
// sweep means. tests/sweep_smoke.cpp asserts the two agree record for record, which is
// the only guard there is against the cursor arithmetic in dupesScanStep() drifting.
// Shared single-group reference sweep backing dupesSweepPairs() and dupesSweepPairsDihedral().
static UINT dupesSweepPairsCore(UINT64 *givenHashesArray, UINT64 *givenFlippedHashesArray, UINT64 *givenDihedral7, UINT64 *givenInvertedHashesArray, UINT64 *givenInvDihedral7, UINT *givenIDs, const wchar_t *pixelBlob, UINT arraySize, int threshold, UINT hamDistLBorderCrop, UINT hamDistRBorderCrop, int checkInverted, int checkFlipped, int doMSD, int grayCompressor, int pixStride, int stepping, int offsetu, int* hoffset) {
    if (hoffset==NULL)
       return 0;

    *hoffset = 0;
    const UINT n = arraySize;
    if (givenHashesArray==NULL || givenIDs==NULL || n < 2 || offsetu < 0 || (UINT)offsetu >= n || stepping < 0)
       return 0;

    // The caller re-enters this for every batch of the same group, so the fingerprints
    // are decoded once on the first batch and reused. A short blob disables MSD rather
    // than reading past its end.
    if (offsetu==0)
    {
       if ((doMSD==1 || doMSD==2) && pixelBlob!=NULL && pixStride > 0)
          decodeFingerprintBlob(pixelBlob, arraySize, (UINT)pixStride, grayCompressor);
       else
       {
          dupesPixData.clear();
          dupesPixOK.clear();
          dupesPixStride = 0;
       }
    }

    DupesSweepCtx C;
    C.hashes      = givenHashesArray;
    C.flipped     = (givenFlippedHashesArray!=NULL) ? givenFlippedHashesArray : givenHashesArray;
    C.inverted    = givenInvertedHashesArray;
    C.dihedral    = givenDihedral7;
    C.invDihedral = (givenInvertedHashesArray!=NULL) ? givenInvDihedral7 : NULL;
    C.ids         = givenIDs;
    C.rowEnd      = NULL;
    C.flatEnd     = n;
    C.hamMask     = buildHamMask(hamDistLBorderCrop, hamDistRBorderCrop);
    C.threshold   = threshold;
    C.checkInverted = (givenInvertedHashesArray!=NULL) ? checkInverted : 0;
    if (checkFlipped==2 && givenDihedral7!=NULL)
       C.checkFlipped = 2;
    else if (checkFlipped==1 && givenFlippedHashesArray!=NULL)
       C.checkFlipped = 1;
    else
       C.checkFlipped = 0;
    C.pixMetric   = ((doMSD==1 || doMSD==2) && dupesPixStride > 0 && dupesPixOK.size() >= (size_t)arraySize) ? doMSD : 0;
    C.mih         = NULL;
    if (C.pixMetric > 0)
       dupesPairsMSD = C.pixMetric;

    // The caller walks the outer index in batches of "stepping" so it can show
    // progress and stay interruptible; the old code covered offsetu ..
    // offsetu+stepping inclusive, which is preserved here. Arithmetic stays in
    // INT64 so large stepping values cannot overflow signed 32-bit INT.
    const INT64 firstIndex = (INT64)offsetu;
    INT64 lastIndex = firstIndex + (INT64)stepping;
    if (lastIndex > (INT64)n - 1)
       lastIndex = (INT64)n - 1;

    if (lastIndex - firstIndex >= (INT64)0x7FFFFFFF)
       lastIndex = firstIndex + (INT64)0x7FFFFFFF - 1;

    if (firstIndex > lastIndex)
       return 0;

    const UINT results = sweepOuterRange(C, 0, n, (UINT)firstIndex, (UINT)lastIndex);
    *hoffset = (int)(lastIndex - firstIndex + 1);
    return results;
}

DLL_API UINT DLL_CALLCONV dupesSweepPairs(UINT64 *givenHashesArray, UINT64 *givenFlippedHashesArray, UINT64 *givenInvertedHashesArray, UINT *givenIDs, const wchar_t *pixelBlob, UINT arraySize, int threshold, UINT hamDistLBorderCrop, UINT hamDistRBorderCrop, int checkInverted, int checkFlipped, int doMSD, int grayCompressor, int pixStride, int stepping, int offsetu, int* hoffset) {
    return dupesSweepPairsCore(givenHashesArray, givenFlippedHashesArray, NULL, givenInvertedHashesArray, NULL, givenIDs, pixelBlob, arraySize, threshold, hamDistLBorderCrop, hamDistRBorderCrop, checkInverted, checkFlipped, doMSD, grayCompressor, pixStride, stepping, offsetu, hoffset);
}

// Single-group reference sweep for 8-way dihedral orientation matching (checkFlipped=2).
// Stays exported alongside dupesSweepPairs() so tests/sweep_smoke.cpp can hold the
// whole-scan dihedral sweep (brute force + MIH, across thread counts) byte-identical.
DLL_API UINT DLL_CALLCONV dupesSweepPairsDihedral(UINT64 *givenHashesArray, UINT64 *givenDihedral7, UINT64 *givenInvertedHashesArray, UINT64 *givenInvDihedral7, UINT *givenIDs, const wchar_t *pixelBlob, UINT arraySize, int threshold, UINT hamDistLBorderCrop, UINT hamDistRBorderCrop, int checkInverted, int doMSD, int grayCompressor, int pixStride, int stepping, int offsetu, int* hoffset) {
    return dupesSweepPairsCore(givenHashesArray, NULL, givenDihedral7, givenInvertedHashesArray, givenInvDihedral7, givenIDs, pixelBlob, arraySize, threshold, hamDistLBorderCrop, hamDistRBorderCrop, checkInverted, 2, doMSD, grayCompressor, pixStride, stepping, offsetu, hoffset);
}

// ---- the whole-scan sweep ------------------------------------------------------------
//
// One entry point walks every group instead of AHK entering the DLL once per group. On a
// library with 20 000 groups of two to four images that was 60 000+ DllCalls, each one
// preceded by three VarSetCapacity()s and an interpreted marshalling loop, around a few
// hundred nanoseconds of actual work.
//
// The candidate set is loaded once and the sweep is then driven by dupesScanStep(msBudget),
// which does a bounded chunk of work and returns so AHK can repaint and poll
// determineTerminateOperation(). Interruption therefore keeps exactly the shape it had;
// only the call count changed.
//
// In the application the set only ever arrives from SQLite, through dupesQueryBegin() and
// dupesScanBuildFromQuery(): AHK no longer has a query path of its own, so it has nothing
// to feed. dupesScanBegin/Feed/SetGroups stay exported because they are the seam
// tests/sweep_smoke.cpp drives the sweep through, without a database and without SQLite.

// Sizes the candidate arrays. rows is the total across every group; groups only reserves
// the boundary array, dupesScanSetGroups() is what actually fills it.
// Returns 1 on success, 0 if the allocation failed - a scan of a large library with MSD
// on asks for rows * pixStride bytes of fingerprints, which is the one allocation here
// big enough to fail.
DLL_API int DLL_CALLCONV dupesScanBegin(UINT rows, UINT groups, int pixStride, int grayCompressor, int doMSD) {
    dupesMIH.release();
    dupesScanHashes.clear();
    dupesScanFlipped.clear();
    dupesScanInverted.clear();
    dupesScanDihedral.clear();
    dupesScanInvDihedral.clear();
    dupesScanIDs.clear();
    dupesScanGroupStart.clear();
    dupesScanRowEnd.clear();
    dupesPixData.clear();
    dupesPixOK.clear();
    dupesDropSavedPairs();
    dupesSweepActive = false;
    dupesPairsList.clear();
    dupesPairsMSD = 0;
    dupesPairsMaxId = 0;
    dupesPairsMaxIdCount = 0;
    dupesPairsRead = 0;
    dupesScanRows = 0;
    dupesScanOuter = 0;
    dupesScanBlock = 0;
    dupesScanMihBlock = 0;
    dupesScanWantMSD = 0;
    dupesPixStride = 0;
    dupesPixScale = 1;
    memset((void*)&dupesScanState, 0, sizeof(dupesScanState));
    if (rows < 2)
    {
       dupesScanState.phase = 5;
       return 1;
    }

    try
    {
        dupesScanHashes.assign(rows, 0);
        dupesScanIDs.assign(rows, 0);
        if (groups < 0xFFFFFFFFu)
           dupesScanGroupStart.reserve((size_t)groups + 1);
        if ((doMSD==1 || doMSD==2) && pixStride > 0)
        {
           if ((size_t)rows > ((size_t)-1) / (size_t)pixStride)
              throw std::bad_alloc();
           dupesPixStride = (UINT)pixStride;
           dupesPixScale = (grayCompressor > 1) ? grayCompressor : 1;
           dupesPixData.assign((size_t)rows * (size_t)pixStride, 0);
           dupesPixOK.assign(rows, 0);
           dupesScanWantMSD = doMSD;
        }
    }
    catch (...)
    {
        dupesScanHashes.clear();
        dupesScanIDs.clear();
        dupesScanGroupStart.clear();
        dupesPixData.clear();
        dupesPixOK.clear();
        dupesPixStride = 0;
        dupesScanWantMSD = 0;
        dupesScanState.lastError = 1;
        dupesScanState.phase = -1;
        return 0;
    }

    dupesScanRows = rows;
    dupesSweepActive = true;
    dupesScanState.phase = 1;
    dupesScanState.rows = (LONG)rows;
    return 1;
}

// Copies count hashes into one of the optional per-row arrays, sizing it on first use.
static bool dupesScanFeedOptional(std::vector<UINT64> &dst, UINT firstIndex, UINT count, const UINT64 *src) {
    if (src==NULL)
       return true;

    if (dst.size() < dupesScanRows)
    {
       try
       {
          dst.assign(dupesScanRows, 0);
       }
       catch (...)
       {
          dst.clear();
          dupesScanState.lastError = 1;
          dupesScanState.phase = -1;
          return false;
       }
    }

    memcpy(&dst[firstIndex], src, (size_t)count * sizeof(UINT64));
    return true;
}

// Fills rows [firstIndex, firstIndex+count) from AHK-side buffers. flipped and inverted
// may be NULL when their detection is off, pixelBlob when MSD is off; pixelBlob holds
// count records of pixStride UTF-16 code units, the same Chr(gray+161) encoding the
// database stores.
DLL_API int DLL_CALLCONV dupesScanFeed(UINT firstIndex, UINT count, const UINT64 *hashes, const UINT64 *flipped, const UINT64 *inverted, const UINT *ids, const wchar_t *pixelBlob) {
    if (count==0 || firstIndex > dupesScanRows || count > dupesScanRows - firstIndex)
       return 0;

    if (hashes!=NULL)
       memcpy(&dupesScanHashes[firstIndex], hashes, (size_t)count * sizeof(UINT64));

    if (ids!=NULL)
       memcpy(&dupesScanIDs[firstIndex], ids, (size_t)count * sizeof(UINT));

    if (!dupesScanFeedOptional(dupesScanFlipped, firstIndex, count, flipped))
       return 0;

    if (!dupesScanFeedOptional(dupesScanInverted, firstIndex, count, inverted))
       return 0;

    if ((dupesScanWantMSD==1 || dupesScanWantMSD==2) && pixelBlob!=NULL)
       decodeFingerprintChunk(pixelBlob, firstIndex, count);

    return 1;
}

// Copies count * 7 dihedral hashes (orientations 1..7) into the optional dihedral array.
static bool dupesScanFeedOptional7(std::vector<UINT64> &dst, UINT firstIndex, UINT count, const UINT64 *src) {
    if (src==NULL)
       return true;

    const size_t total7 = (size_t)dupesScanRows * 7;
    if (dst.size() < total7)
    {
       try
       {
          dst.assign(total7, 0);
       }
       catch (...)
       {
          dst.clear();
          dupesScanState.lastError = 1;
          dupesScanState.phase = -1;
          return false;
       }
    }

    memcpy(&dst[(size_t)firstIndex * 7], src, (size_t)count * 7 * sizeof(UINT64));
    return true;
}

DLL_API int DLL_CALLCONV dupesScanFeedDihedral(UINT firstIndex, UINT count, const UINT64 *dihedral7, const UINT64 *invDihedral7) {
    if (count==0 || firstIndex > dupesScanRows || count > dupesScanRows - firstIndex)
       return 0;

    if (!dupesScanFeedOptional7(dupesScanDihedral, firstIndex, count, dihedral7))
       return 0;

    if (!dupesScanFeedOptional7(dupesScanInvDihedral, firstIndex, count, invDihedral7))
       return 0;

    return 1;
}

// Flattens the group boundaries into one entry per candidate row, so a block of work can
// be any run of rows: row r is compared against [r+1, dupesScanRowEnd[r]). A row that no
// group covers - neither dupesScanSetGroups() nor dupesScanBuildFromQuery() insists the
// boundaries start at 0 - gets r+1 and is stepped over, which is exactly what the cursor
// that walked groupStart did with it.
// Returns false only when the array cannot be allocated. That is four bytes a row against
// the eight of hash and the up-to-a-kilobyte of fingerprint the same scan already holds,
// so it is not a realistic failure; it is reported rather than ignored because a short
// dupesScanRowEnd would sweep the wrong ranges rather than none.
static bool dupesScanBuildRowEnd() {
    dupesScanRowEnd.clear();
    if (dupesScanRows < 1)
       return true;

    try
    {
        dupesScanRowEnd.resize(dupesScanRows);
    }
    catch (const std::bad_alloc&)
    {
        dupesScanRowEnd.clear();
        return false;
    }

    for ( UINT r = 0 ; r < dupesScanRows ; r++)
        dupesScanRowEnd[r] = r + 1;

    for ( size_t g = 0 ; g + 1 < dupesScanGroupStart.size() ; g++)
    {
        const UINT a = dupesScanGroupStart[g], b = dupesScanGroupStart[g + 1];
        if (b <= a || b > dupesScanRows)   // already rejected by the two callers; a
           continue;                       // malformed boundary must not index past the end

        for ( UINT r = a ; r < b ; r++)
            dupesScanRowEnd[r] = b;
    }

    return true;
}

// groupStart holds groups+1 ascending offsets into the candidate arrays; entry g is where
// group g starts and the last entry is the row count, so group g is
// [groupStart[g], groupStart[g+1]). Also computes the comparison total the progress bar
// divides by: the sweep is triangular, so a group of m images is m*(m-1)/2 comparisons
// and counting groups or images instead makes the bar crawl and then jump.
DLL_API int DLL_CALLCONV dupesScanSetGroups(const UINT *groupStart, UINT groups) {
    if (groupStart==NULL || groups==0 || dupesScanRows < 2)
    {
       dupesScanState.phase = 5;
       return 0;
    }

    if (groups==0xFFFFFFFFu || groups > dupesScanRows)
    {
       dupesScanGroupStart.clear();
       dupesScanState.lastError = 2;
       dupesScanState.phase = -1;
       return 0;
    }

    try
    {
       dupesScanGroupStart.assign(groupStart, groupStart + (size_t)groups + 1);
    }
    catch (...)
    {
       dupesScanGroupStart.clear();
       dupesScanState.lastError = 1;
       dupesScanState.phase = -1;
       return 0;
    }
    INT64 total = 0;
    for ( UINT g = 0 ; g < groups ; g++)
    {
        const UINT a = dupesScanGroupStart[g], b = dupesScanGroupStart[g + 1];
        if (b <= a || b > dupesScanRows)   // a malformed boundary array would run the
        {                                  // sweep off the end of the candidate arrays
           dupesScanGroupStart.clear();
           dupesScanState.lastError = 2;
           dupesScanState.phase = -1;
           return 0;
        }

        const INT64 m = (INT64)(b - a);
        total += m * (m - 1) / 2;
    }

    if (!dupesScanBuildRowEnd())
    {
       dupesScanGroupStart.clear();
       dupesScanState.lastError = 1;
       dupesScanState.phase = -1;
       return 0;
    }

    dupesMIH.release();
    dupesScanState.groups = (LONG)groups;
    dupesScanState.total = total;
    dupesScanOuter = 0;
    dupesScanBlock = 1 << 16;
    dupesScanMihBlock = 0;
    dupesScanState.phase = 3;
    return 1;
}

DLL_API int DLL_CALLCONV dupesScanStep(int threshold, UINT hamDistLBorderCrop, UINT hamDistRBorderCrop, int checkInverted, int checkFlipped, int msBudget) {
    if (dupesScanGroupStart.size() < 2 || dupesScanRows < 2 || dupesScanRowEnd.size() < (size_t)dupesScanRows)
    {
       dupesMIH.release();
       if (dupesScanState.phase!=-1)
       {
          if (dupesScanState.threads < 1)
             dupesScanState.threads = 1;
          dupesScanState.phase = 5;
       }

       return 0;
    }

    DupesSweepCtx C;
    C.hashes      = dupesScanHashes.data();
    C.flipped     = (dupesScanFlipped.size() >= dupesScanRows) ? dupesScanFlipped.data() : dupesScanHashes.data();
    C.inverted    = (dupesScanInverted.size() >= dupesScanRows) ? dupesScanInverted.data() : NULL;
    C.dihedral    = (dupesScanDihedral.size() >= (size_t)dupesScanRows * 7) ? dupesScanDihedral.data() : NULL;
    C.invDihedral = (dupesScanInvDihedral.size() >= (size_t)dupesScanRows * 7) ? dupesScanInvDihedral.data() : NULL;
    C.ids         = dupesScanIDs.data();
    C.rowEnd      = dupesScanRowEnd.data();
    C.flatEnd     = dupesScanRows;
    C.hamMask     = buildHamMask(hamDistLBorderCrop, hamDistRBorderCrop);
    C.threshold   = threshold;
    C.checkInverted = (C.inverted!=NULL) ? checkInverted : 0;
    if (checkFlipped==2 && C.dihedral!=NULL)
       C.checkFlipped = 2;
    else if (checkFlipped==1 && dupesScanFlipped.size() >= dupesScanRows)
       C.checkFlipped = 1;
    else
       C.checkFlipped = 0;
    C.pixMetric   = ((dupesScanWantMSD==1 || dupesScanWantMSD==2) && dupesPixStride > 0 && dupesPixOK.size() >= dupesScanRows) ? dupesScanWantMSD : 0;
    C.mih         = NULL;
    if (C.pixMetric > 0)
       dupesPairsMSD = C.pixMetric;

    if (msBudget < 1)
       msBudget = 1;

    if (dupesScanBlock < 4096)
       dupesScanBlock = 1 << 16;

    const double blockTargetMs = (double)msBudget / 8.0;
    const std::chrono::steady_clock::time_point tStart = std::chrono::steady_clock::now();
    const int nThreads = dupesSweepThreads();
    const bool mihPossible = (threshold >= 1 && (threshold - 1) <= QPV_MIH_MAX_R);
    dupesSweepAllocFailed = false;
    dupesScanState.phase = 3;

    while (dupesScanOuter < dupesScanRows)
    {
        if (dupesMIH.groupEnd > dupesMIH.groupStart && dupesScanOuter >= dupesMIH.groupEnd)
           dupesMIH.release();

        if (mihPossible)
        {
           const UINT cur = dupesScanOuter;
           const UINT curEnd = dupesScanRowEnd[cur];
           if (!dupesMIH.matches(cur, C))
           {
              if (dupesMIH.groupEnd > dupesMIH.groupStart)
                 dupesMIH.release();

              if ((cur == 0 || dupesScanRowEnd[cur - 1] <= cur)
                  && curEnd > cur && (curEnd - cur) >= QPV_MIH_MIN_GROUP)
              {
                 if (dupesMIHBuild(C, cur, curEnd))
                    dupesScanMihBlock = 0;
              }
           }

           if (dupesMIH.active && dupesMIH.matches(cur, C))
           {
              C.mih = &dupesMIH;
              if (dupesScanMihBlock < 128)
                 dupesScanMihBlock = (msBudget < 20) ? 1024u : 8192u;

              UINT stoppedAt = dupesScanOuter;
              const INT64 planned = dupesPlanMihRows(dupesScanOuter, dupesMIH.groupEnd, dupesScanMihBlock, nThreads, stoppedAt);
              if (dupesSweepAllocFailed)
              {
                 dupesMIH.release();
                 dupesScanState.lastError = 1;
                 dupesScanState.phase = -1;
                 return 0;
              }
              if (stoppedAt <= dupesScanOuter)
                 break;

              int team = 0;
              const std::chrono::steady_clock::time_point tBlock = std::chrono::steady_clock::now();
              const size_t got = dupesRunPlan(C, nThreads, &team);
              const double blockMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tBlock).count();
              if ((LONG)team > dupesScanState.threads)
                 dupesScanState.threads = (LONG)team;

              dupesScanState.pairs += (INT64)got;
              dupesScanState.done += planned;
              dupesScanOuter = stoppedAt;
              if (dupesSweepAllocFailed)
              {
                 dupesMIH.release();
                 dupesScanState.lastError = 1;
                 dupesScanState.phase = -1;
                 return 0;
              }

              if (dupesScanOuter >= dupesMIH.groupEnd)
                 dupesMIH.release();

              if (blockMs < blockTargetMs * 0.5 && dupesScanMihBlock < (1u << 20))
                 dupesScanMihBlock *= 2;
              else if (blockMs > blockTargetMs && dupesScanMihBlock > 128)
                 dupesScanMihBlock /= 2;

              if (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tStart).count() >= msBudget)
                 return 1;
              continue;
           }
        }
        else if (dupesMIH.groupEnd > dupesMIH.groupStart)
           dupesMIH.release();

        C.mih = NULL;
        INT64 itemTarget = dupesScanBlock / ((INT64)nThreads * 8);
        if (itemTarget < QPV_SWEEP_MIN_ITEM)
           itemTarget = QPV_SWEEP_MIN_ITEM;

        UINT stoppedAt = dupesScanOuter;
        const INT64 planned = dupesPlanRows(C, dupesScanOuter, dupesScanRows - 1, dupesScanBlock, itemTarget, stoppedAt, mihPossible ? QPV_MIH_MIN_GROUP : 0);
        if (dupesSweepAllocFailed)
        {
           dupesMIH.release();
           dupesScanState.lastError = 1;
           dupesScanState.phase = -1;
           return 0;
        }
        if (stoppedAt <= dupesScanOuter)
           break;

        int team = 0;
        const std::chrono::steady_clock::time_point tBlock = std::chrono::steady_clock::now();
        const size_t got = dupesRunPlan(C, nThreads, &team);
        const double blockMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tBlock).count();
        if ((LONG)team > dupesScanState.threads)
           dupesScanState.threads = (LONG)team;

        dupesScanState.pairs += (INT64)got;
        dupesScanState.done += planned;
        dupesScanOuter = stoppedAt;
        if (dupesSweepAllocFailed)
        {
           dupesMIH.release();
           dupesScanState.lastError = 1;
           dupesScanState.phase = -1;
           return 0;
        }

        if (blockMs < blockTargetMs * 0.5 && dupesScanBlock < (INT64)1 << 30)
           dupesScanBlock *= 2;
        else if (blockMs > blockTargetMs && dupesScanBlock > 4096)
           dupesScanBlock /= 2;

        if (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tStart).count() >= msBudget)
           return 1;
    }

    dupesMIH.release();
    if (dupesScanState.threads < 1)
       dupesScanState.threads = 1;
    dupesScanState.done = dupesScanState.total;
    dupesScanState.phase = 5;
    return 0;
}

// The progress block, for NumGet(). Offsets are in the DupesScanState declaration.
DLL_API void* DLL_CALLCONV dupesScanGetState() {
    return (void*)&dupesScanState;
}

// Releases the candidate set once the sweep is over, keeping the pair list so AHK can
// still drain it. On a large library with MSD on this is the several hundred megabytes of
// fingerprints, and it is worth handing back before AHK starts building its result rows.
DLL_API int DLL_CALLCONV dupesScanEnd() {
    dupesQueryFreeRows();
    dupesSweepReleaseScratch();
    dupesScanHashes.clear();     dupesScanHashes.shrink_to_fit();
    dupesScanFlipped.clear();    dupesScanFlipped.shrink_to_fit();
    dupesScanInverted.clear();   dupesScanInverted.shrink_to_fit();
    dupesScanDihedral.clear();   dupesScanDihedral.shrink_to_fit();
    dupesScanInvDihedral.clear(); dupesScanInvDihedral.shrink_to_fit();
    dupesScanIDs.clear();        dupesScanIDs.shrink_to_fit();
    dupesScanGroupStart.clear(); dupesScanGroupStart.shrink_to_fit();
    dupesScanRowEnd.clear();     dupesScanRowEnd.shrink_to_fit();
    dupesPixData.clear();        dupesPixData.shrink_to_fit();
    dupesPixOK.clear();          dupesPixOK.shrink_to_fit();
    dupesPixStride = 0;
    dupesPixScale = 1;
    dupesScanRows = 0;
    dupesScanWantMSD = 0;
    dupesScanOuter = 0;
    dupesScanBlock = 0;
    dupesScanMihBlock = 0;
    if (dupesHasSavedPairs)
    {
       if (dupesScanState.phase!=5 || dupesPairsList.empty())
          dupesRestoreSavedPairs();
    }
    else if (dupesSweepActive && dupesScanState.phase!=5)
    {
       dupesPairsList.clear();
       dupesPairsList.shrink_to_fit();
       dupesPairsMSD = 0;
       dupesPairsMaxId = 0;
       dupesPairsMaxIdCount = 0;
    }
    dupesSweepActive = false;
    if (dupesScanState.phase!=-1)
       dupesScanState.phase = 0;

    return 1;
}
// ---- the threshold filter and the grouping -------------------------------------------
//
// changeHdistLevelCached() ran all of this in the interpreter, from scratch, every time
// the user nudged a similarity slider: a pass over every surviving pair (millions on a
// large library), a union-find in AHK objects, and then sortDupeGroups() building one
// multi-megabyte "|"-delimited string, handing it to the Sort command and parsing it back.
// The pair list now stays in the DLL after the sweep, so a slider change is this function.
//
// Two behaviours are load-bearing and deliberately preserved:
//   - the smaller image index always wins as the union-find root, so a group's ID does
//     not depend on the order the pairs arrived in;
//   - BreakDupesGroups=1 keeps the OLD incremental single-pass labelling rather than the
//     union, because that option exists precisely to split a group by similarity.
// See [[qpv-2026-08-dupes-sweep]]. tests/filter_oracle.cpp fuzzes both against a
// transcription of the AHK they replaced.

// Path-compressed find. parent[] is seeded to the identity, and every union points the
// larger index at the smaller, so a component's root is always its smallest member.
static UINT dupesFindRoot(std::vector<UINT> &parent, UINT x) {
    UINT r = x;
    while (parent[r]!=r)
        r = parent[r];

    while (parent[x]!=r)
    {
        const UINT nx = parent[x];
        parent[x] = r;
        x = nx;
    }
    return r;
}

// isInRange() in AHK is inclusive at both ends.
QPV_FORCEINLINE bool dupesInRange(const UINT v, const int lo, const int hi) {
    return ((int)v >= lo && (int)v <= hi);
}

static int dupesCmpTagLexZFallback(UINT a, UINT b) {
    char sa[16], sb[16], rev[16];
    int na = 0, nb = 0, r = 0;
    UINT v = a;
    do { rev[r++] = (char)('0' + (v % 10)); v /= 10; } while (v!=0);
    while (r > 0) sa[na++] = rev[--r];
    sa[na++] = 'z';
    sa[na] = '\0';

    v = b;
    do { rev[r++] = (char)('0' + (v % 10)); v /= 10; } while (v!=0);
    while (r > 0) sb[nb++] = rev[--r];
    sb[nb++] = 'z';
    sb[nb] = '\0';

    return strcmp(sa, sb);
}

struct DupesTagRank65 { unsigned char r[65]; };

static const DupesTagRank65& dupesTagRankTable() {
    static const DupesTagRank65 tbl = []() {
        unsigned char idx[65];
        for (int i = 0; i <= 64; i++) idx[i] = (unsigned char)i;
        std::sort(idx, idx + 65, [](unsigned char a, unsigned char b) {
            return dupesCmpTagLexZFallback(a, b) < 0;
        });
        DupesTagRank65 out = {};
        for (int pos = 0; pos <= 64; pos++) out.r[idx[pos]] = (unsigned char)pos;
        return out;
    }();
    return tbl;
}

// Lexicographic comparison of decimal(a)+'z' vs decimal(b)+'z' for BreakDupesGroups=1.
QPV_FORCEINLINE int dupesCmpTagLexZ(UINT a, UINT b, const unsigned char *rank65) {
    if (a==b)
       return 0;
    if (a <= 64 && b <= 64)
       return (int)rank65[a] - (int)rank65[b];
    return dupesCmpTagLexZFallback(a, b);
}

// The group ID column 23 carries: "<root>_<tag>". Kept inline for tests/filter_oracle.cpp.
static inline std::string dupesGroupID(UINT root, UINT tag) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%u_%u", root, tag);
    return std::string(buf);
}

DLL_API int DLL_CALLCONV dupesHaveMSD();

DLL_API UINT DLL_CALLCONV dupesApplyFilter(int hamLo, int hamHi, int mseLo, int mseHi, int breakGroups, int remSingles, const unsigned char *imgKeep, UINT imgKeepCount) {
    dupesFilterRows.clear();
    const size_t n = dupesPairsList.size();
    if (n < 1)
    {
       dupesRestoreSavedPairs();
       return 0;
    }

    if (hamLo > hamHi)
       std::swap(hamLo, hamHi);
    if (mseLo > mseHi)
       std::swap(mseLo, mseHi);

    const bool allowMSE = (dupesHaveMSD() > 0);
    const UINT NONE = 0xFFFFFFFFu;
    const UINT minMembers = (UINT)((remSingles > 0) ? remSingles : 0);
    const size_t hintSlots = (dupesPairsMaxIdCount == n && dupesPairsMaxId < NONE)
                           ? ((size_t)dupesPairsMaxId + 1) : 0;

    try
    {
        if (breakGroups==1)
        {
           std::vector<UINT> rowRoot, rowTag, imgHam, imgMSE;
           size_t idSlots = 0, keptCount = 0;
           UINT minKeptId = NONE, maxKeptId = 0;

           for ( size_t i = 0 ; i < n ; i++)
           {
               const DupePairRec &p = dupesPairsList[i];
               if (!dupesInRange(p.hamDist, hamLo, hamHi))
                  continue;

               if (allowMSE && !dupesInRange(p.mse, mseLo, mseHi))
                  continue;

               if (imgKeep!=NULL && (p.idA >= imgKeepCount || (imgKeep[p.idA] & 1)==0))
                  continue;

               const UINT a = p.idA, b = p.idB;
               const UINT hiId = (a > b) ? a : b;
               if (hiId >= idSlots)
               {
                  if (hiId==NONE)
                  {
                     dupesRestoreSavedPairs();
                     return 0;
                  }
                  size_t newSlots = (idSlots == 0) ? hintSlots : (idSlots + idSlots / 2 + 64);
                  const size_t need = (size_t)hiId + 1;
                  if (newSlots < need) newSlots = need;
                  if (newSlots > (size_t)NONE) newSlots = (size_t)NONE;
                  rowRoot.resize(newSlots, NONE);
                  rowTag.resize(newSlots, 0);
                  imgHam.resize(newSlots, NONE);
                  imgMSE.resize(newSlots, NONE);
                  idSlots = newSlots;
               }

               const UINT loId = (a < b) ? a : b;
               if (loId < minKeptId) minKeptId = loId;
               if (hiId > maxKeptId) maxKeptId = hiId;
               keptCount++;

               const bool hasA = (rowRoot[a]!=NONE), hasB = (rowRoot[b]!=NONE);
               if (hasA && hasB)
               {
                  rowTag[a] = p.hamDist;
                  imgHam[a] = p.hamDist;
                  imgMSE[a] = p.mse;
                  rowTag[b] = p.hamDist;
                  imgHam[b] = p.hamDist;
                  imgMSE[b] = p.mse;
                  continue;
               }

               if (!hasA && !hasB)
               {
                  const UINT root = loId;
                  rowRoot[a] = rowRoot[b] = root;
                  rowTag[a] = rowTag[b] = p.hamDist;
                  imgHam[a] = imgHam[b] = p.hamDist;
                  imgMSE[a] = imgMSE[b] = p.mse;
                  continue;
               }

               const UINT root = hasA ? rowRoot[a] : rowRoot[b];
               if (!hasA) { imgHam[a] = 100; imgMSE[a] = QPV_MSD_NONE; }
               if (!hasB) { imgHam[b] = 100; imgMSE[b] = QPV_MSD_NONE; }
               rowRoot[a] = rowRoot[b] = root;
               rowTag[a] = rowTag[b] = p.hamDist;

               const UINT lowHam = (p.hamDist < imgHam[a]) ? p.hamDist : imgHam[a];
               const UINT lowHam2 = (lowHam < imgHam[b]) ? lowHam : imgHam[b];
               const UINT lowMSE = (p.mse < imgMSE[a]) ? p.mse : imgMSE[a];
               const UINT lowMSE2 = (lowMSE < imgMSE[b]) ? lowMSE : imgMSE[b];
               imgHam[a] = lowHam2;
               imgMSE[a] = lowMSE2;
               imgHam[b] = p.hamDist;
               imgMSE[b] = p.mse;
           }

           if (keptCount==0)
           {
              dupesRestoreSavedPairs();
              return 0;
           }

           const size_t activeSlots = (size_t)maxKeptId + 1;
           size_t orderCount = 0;
           for ( size_t idu = minKeptId ; idu < activeSlots ; idu++)
           {
               if (rowRoot[idu]==NONE)
                  continue;
               if (imgKeep!=NULL && idu < (size_t)imgKeepCount && (imgKeep[idu] & 2))
                  continue;
               orderCount++;
           }

           struct SortEnt { UINT root; UINT tag; UINT idu; };
           std::vector<SortEnt> order;
           order.reserve(orderCount);

           std::vector<UINT> seen;
           std::vector<UINT64> keepIDs;
           if (minMembers > 0)
              seen.assign(activeSlots, 0);

           for ( size_t idu = minKeptId ; idu < activeSlots ; idu++)
           {
               if (rowRoot[idu]==NONE)
                  continue;
               if (imgKeep!=NULL && idu < (size_t)imgKeepCount && (imgKeep[idu] & 2))
                  continue;

               const UINT root = rowRoot[idu];
               const UINT tag  = rowTag[idu];
               if (minMembers > 0)
               {
                  seen[root]++;
                  if (seen[root] > minMembers)
                     keepIDs.push_back(((UINT64)root << 32) | (UINT64)tag);
               }
               order.push_back({ root, tag, (UINT)idu });
           }

           const unsigned char *tagRank = dupesTagRankTable().r;
           std::sort(order.begin(), order.end(), [tagRank](const SortEnt &a, const SortEnt &b) {
               if (a.root!=b.root) return a.root < b.root;
               if (a.tag!=b.tag)   return dupesCmpTagLexZ(a.tag, b.tag, tagRank) < 0;
               return a.idu < b.idu;
           });

           if (minMembers > 0)
           {
              std::sort(keepIDs.begin(), keepIDs.end());
              keepIDs.erase(std::unique(keepIDs.begin(), keepIDs.end()), keepIDs.end());
           }

           dupesFilterRows.reserve(order.size());
           for ( size_t i = 0 ; i < order.size() ; i++)
           {
               if (minMembers > 0)
               {
                  const UINT64 gidKey = ((UINT64)order[i].root << 32) | (UINT64)order[i].tag;
                  if (!std::binary_search(keepIDs.begin(), keepIDs.end(), gidKey))
                     continue;
               }

               const UINT idu = order[i].idu;
               DupeResultRow row;
               row.imgIndex = idu;
               row.groupRoot = rowRoot[idu];
               row.grpTag = rowTag[idu];
               row.hamDist = (imgHam[idu]!=NONE) ? imgHam[idu] : 100;
               row.mse = (imgMSE[idu]!=NONE) ? imgMSE[idu] : QPV_MSD_NONE;
               dupesFilterRows.push_back(row);
           }
        }
        else
        {
           std::vector<UINT> parent, imgHam, imgMSE;
           size_t idSlots = 0, keptCount = 0;
           UINT minKeptId = NONE, maxKeptId = 0;

           for ( size_t i = 0 ; i < n ; i++)
           {
               const DupePairRec &p = dupesPairsList[i];
               if (!dupesInRange(p.hamDist, hamLo, hamHi))
                  continue;

               if (allowMSE && !dupesInRange(p.mse, mseLo, mseHi))
                  continue;

               if (imgKeep!=NULL && (p.idA >= imgKeepCount || (imgKeep[p.idA] & 1)==0))
                  continue;

               const UINT a = p.idA, b = p.idB;
               const UINT hiId = (a > b) ? a : b;
               if (hiId >= idSlots)
               {
                  if (hiId==NONE)
                  {
                     dupesRestoreSavedPairs();
                     return 0;
                  }
                  size_t newSlots = (idSlots == 0) ? hintSlots : (idSlots + idSlots / 2 + 64);
                  const size_t need = (size_t)hiId + 1;
                  if (newSlots < need) newSlots = need;
                  if (newSlots > (size_t)NONE) newSlots = (size_t)NONE;
                  const size_t oldSlots = idSlots;
                  parent.resize(newSlots);
                  for (size_t k = oldSlots; k < newSlots; k++)
                      parent[k] = (UINT)k;
                  imgHam.resize(newSlots, NONE);
                  imgMSE.resize(newSlots, NONE);
                  idSlots = newSlots;
               }

               const UINT loId = (a < b) ? a : b;
               if (loId < minKeptId) minKeptId = loId;
               if (hiId > maxKeptId) maxKeptId = hiId;
               keptCount++;

               const UINT ra = dupesFindRoot(parent, a), rb = dupesFindRoot(parent, b);
               if (ra!=rb)
                  parent[(ra > rb) ? ra : rb] = (ra < rb) ? ra : rb;

               if (imgHam[a]==NONE || p.hamDist < imgHam[a]) imgHam[a] = p.hamDist;
               if (imgHam[b]==NONE || p.hamDist < imgHam[b]) imgHam[b] = p.hamDist;
               if (imgMSE[a]==NONE || p.mse < imgMSE[a])     imgMSE[a] = p.mse;
               if (imgMSE[b]==NONE || p.mse < imgMSE[b])     imgMSE[b] = p.mse;
           }

           if (keptCount==0)
           {
              dupesRestoreSavedPairs();
              return 0;
           }

           const size_t activeSlots = (size_t)maxKeptId + 1;
           std::vector<UINT> grpHam(activeSlots, NONE);
           std::vector<UINT> seen(activeSlots, 0);
           for ( size_t idu = minKeptId ; idu < activeSlots ; idu++)
           {
               if (imgHam[idu]==NONE)
                  continue;

               const UINT r = dupesFindRoot(parent, (UINT)idu);
               parent[idu] = r;
               if (grpHam[r]==NONE || imgHam[idu] < grpHam[r])
                  grpHam[r] = imgHam[idu];

               if (imgKeep!=NULL && idu < (size_t)imgKeepCount && (imgKeep[idu] & 2))
                  continue;

               seen[r]++;
           }

           // Prefix sum over surviving roots gives direct (root, idu) output offsets.
           size_t totalOut = 0;
           for ( size_t r = minKeptId ; r < activeSlots ; r++)
           {
               const UINT cnt = seen[r];
               if (cnt > minMembers)
               {
                  seen[r] = (UINT)totalOut;
                  totalOut += cnt;
               }
               else
                  seen[r] = NONE;
           }

           if (totalOut > 0)
           {
              dupesFilterRows.resize(totalOut);
              DupeResultRow *dst = dupesFilterRows.data();
              for ( size_t idu = minKeptId ; idu < activeSlots ; idu++)
              {
                  if (imgHam[idu]==NONE)
                     continue;

                  if (imgKeep!=NULL && idu < (size_t)imgKeepCount && (imgKeep[idu] & 2))
                     continue;

                  const UINT r = parent[idu];
                  const UINT pos = seen[r];
                  if (pos==NONE)
                     continue;

                  seen[r] = pos + 1;
                  DupeResultRow &row = dst[pos];
                  row.imgIndex = (UINT)idu;
                  row.groupRoot = r;
                  row.grpTag = (grpHam[r]!=NONE) ? grpHam[r] : 0;
                  row.hamDist = imgHam[idu];
                  row.mse = (imgMSE[idu]!=NONE) ? imgMSE[idu] : QPV_MSD_NONE;
              }
           }
        }
    }
    catch (...)
    {
        dupesFilterRows.clear();
        dupesRestoreSavedPairs();
        return 0;
    }

    if (dupesFilterRows.size() >= 2)
       dupesDropSavedPairs();
    else if (dupesHasSavedPairs)
    {
       dupesRestoreSavedPairs();
       dupesFilterRows.clear();
    }

    return (UINT)dupesFilterRows.size();
}

DLL_API UINT DLL_CALLCONV dupesFilterRowCount() {
    return (UINT)dupesFilterRows.size();
}

DLL_API UINT DLL_CALLCONV dupesFetchFiltered(void *outArray, UINT firstIndex, UINT maxItems) {
    if (outArray==NULL || maxItems==0 || firstIndex >= dupesFilterRows.size())
       return 0;

    size_t n = dupesFilterRows.size() - firstIndex;
    if (n > (size_t)maxItems)
       n = (size_t)maxItems;

    memcpy(outArray, dupesFilterRows.data() + firstIndex, n * sizeof(DupeResultRow));
    return (UINT)n;
}

// How many pairs the last sweep produced. AHK used to hold them all in an array of
// four-element arrays purely so it could ask this and re-filter them.
DLL_API UINT DLL_CALLCONV dupesPairCount() {
    return (UINT)dupesPairsList.size();
}

// Whether the sweep computed MSD scores, which decides if the MSD bounds apply and if the panel
// offers its MSD fields. A pair missing a fingerprint keeps QPV_MSD_NONE and fails the bounds.
DLL_API int DLL_CALLCONV dupesHaveMSD() {
    return dupesPairsMSD;
}

// qpv-dupes-block-end - tests/run-tests.sh slices from the SWAR comment above down to
// this line and compiles it against Windows shims. Leave the marker in place.

// ---- the candidate query engine and hash generation -----------------------------------

// qpv-dupes-query-begin - the candidate query engine; sliced separately by the tests
// because it needs sqlite3 stubs the sweep does not.
//
// AHK used to run this query through Class_SQLiteDB.GetTable(), which is the legacy
// sqlite3_get_table() - it materialises the ENTIRE result set as a char** table, and the
// AHK class then copies all of it again into an array of per-row arrays. With MSD on, the
// SELECT drags a 2 KB fingerprint through every candidate row, so both copies carried it.
// AHK then walked the rows one at a time to build resultedFilesList and two hashtables.
//
// Here the DLL steps the statement itself: nothing is materialised twice, the fingerprints
// are decoded straight into the flat byte array the sweep compares, the hashes are parsed
// into UINT64 on the way past, and only images that actually landed in a group of two or
// more are kept. The query is also interruptible for the first time - GetTable() had no
// cancel path at all, and on a large library it runs for minutes.
//
// The grouping moved out of SQL with it. The old query discovered groups with a self-join
// against a GROUP BY subquery: full scan, temp B-tree, second scan, join probe. The rows
// now arrive sorted by the same key columns, so a group is simply a run of consecutive
// rows whose key tuple is unchanged - one scan and one sort.
//
// Reproducing SQLite's equality in C++ is the delicate part of that, and
// tests/sql_grouping.py is the specification: it diffs the two groupings over every column
// set the Find Duplicates panel can build. Two rules came out of it that are easy to miss:
//
//   - a row with a NULL in ANY key column is not a candidate. The old ON clause was a
//     chain of "=", and NULL = NULL is NULL rather than true, so no row of "a" ever joined
//     to the NULL bucket GROUP BY had made. Keeping those rows would invent enormous
//     phantom groups of everything that shares a missing property.
//   - imgfile and imgpixfmt are declared COLLATE NOCASE, so both the GROUP BY and the
//     ORDER BY fold ASCII case on them and the key builder has to fold it too.

static sqlite3      *dupesDB = NULL;      // private, read-only; AHK keeps its own handle
static std::mutex    dupesDBMutex;        // guards dupesDB lifetime against cross-thread dupesEngineCancel()
static sqlite3_stmt *dupesStmt = NULL;
static std::atomic<int> dupesCancelFlag(0);
static std::wstring  dupesEngineError;

// Read by the fingerprint collection pool of dupes-pixels.h, which is included much
// further down but has to answer the same cancel the query engine answers: the user only
// ever presses one "stop", and stopDupesEngineNow() only knows about dupesEngineCancel().
static std::atomic<int> dupesPixCancel(0);

struct DupesQueryCfg {
    int  keyCount = 0;
    UINT nocaseMask = 0;      // bit k set when key column k is COLLATE NOCASE
    int  hasHash = 0;
    int  hasFlip = 0;
    int  hasPix = 0;          // 0 none, 1 MSD (store), 2 ZNCC (store), 3 transient p.big (dihedral/quality only)
    int  pixStride = 0;
    int  grayCompressor = 1;
    int  negKind = 0;         // 2 dHash, 3 pHash, 4 wHash, 5 d2Hash: the negatives' fingerprint column is present
    int  pHashMode = 1;
    int  dihedral = 0;        // 1: compute 7 dihedral orientations from p.big (pHash only)
    int  minQuality = 0;      // 0: off, 1..100: drop rows with dupesGradientQuality(p.big) < minQuality
    int  negLUT[256] = {};
    unsigned char posByteLUT[256] = {};
    unsigned char negByteLUT[256] = {};
};
static DupesQueryCfg dupesQCfg;

// defined with the hash generation / DCT below
static void   dupesNegativeLUT(int *lut, int level);
static void   dupesBuildPHashByteLUTs(unsigned char *posLUT, unsigned char *negLUT, int level);
static UINT64 dupesNegativeHash(const unsigned char *fp, const int *lut, int kind, int mode);
static void   dupesPHashDihedralPosNeg(const unsigned char *givenArray, int compareMethod, UINT64 *outPos8, UINT64 *outNeg8);
DLL_API int DLL_CALLCONV calcPHashDihedral(const unsigned char *givenArray, UINT size, int compareMethod, UINT64 *out8);

// scan cursor: where the current run of equal-key rows began in the output arrays
static size_t dupesRunStart = 0;
static bool   dupesRunOpen = false;
static std::vector<unsigned char> dupesKeyCur, dupesKeyPrev;

// db is the connection the failed call ran on: the engine's own, or AHK's for the hash and
// pixel-collection statements. Its message is added only when its last call really failed;
// "not an error" and the row/done notices say nothing about the failure.
static void dupesSetError(const wchar_t *what, sqlite3 *db) {
    try
    {
        dupesEngineError = (what!=NULL) ? what : L"";
        if (db==NULL || SQ.errmsg16==NULL)
           return;

        const int code = (SQ.errcode!=NULL) ? (SQ.errcode(db) & 0xFF) : SQLITE_ERROR;
        if (code==SQLITE_OK || code==SQLITE_ROW || code==SQLITE_DONE)
           return;

        const wchar_t *m = (const wchar_t*)SQ.errmsg16(db);
        if (m!=NULL && m[0]!=0)
        {
           dupesEngineError += L": ";
           dupesEngineError += m;
        }
    }
    catch (...)
    {
        dupesEngineError.clear();
    }
}

// SQLite calls this every few thousand VM instructions, INCLUDING while it is sorting,
// which is the one place a step budget cannot reach. Returning non-zero aborts the
// statement with SQLITE_INTERRUPT. The flag is set by dupesEngineCancel(), which the
// interface thread calls when the user answers "yes" to "stop the current operation" -
// the main AHK thread is inside sqlite3_step() at that moment and cannot ask anything.
static int __cdecl dupesProgressCB(void*) {
    return dupesCancelFlag.load(std::memory_order_relaxed) ? 1 : 0;
}

// Opens the engine's own read-only connection on the database AHK already has open.
// Read-only makes the whole scan path incapable of touching the file, whatever else goes
// wrong, and leaves AHK's handle free to be used concurrently.
DLL_API int DLL_CALLCONV dupesEngineInit(const wchar_t *dbPath) {
    bindSQLiteOnce();
    dupesEngineError.clear();
    if (!SQ.ok || dbPath==NULL || dbPath[0]==0)
       return 0;

    if (dupesStmt!=NULL) { SQ.finalize(dupesStmt); dupesStmt = NULL; }
    {
       std::lock_guard<std::mutex> lk(dupesDBMutex);
       if (dupesDB!=NULL)
       {
          if (SQ.progress_handler!=NULL)
             SQ.progress_handler(dupesDB, 0, NULL, NULL);

          SQ.close_v2(dupesDB);
          dupesDB = NULL;
       }
    }

    const int need = WideCharToMultiByte(CP_UTF8, 0, dbPath, -1, NULL, 0, NULL, NULL);
    if (need <= 0)
       return 0;

    std::vector<char> utf8;
    try
    {
       utf8.resize((size_t)need);
    }
    catch (...)
    {
       dupesSetError(L"not enough memory to open the database", NULL);
       return 0;
    }
    WideCharToMultiByte(CP_UTF8, 0, dbPath, -1, utf8.data(), need, NULL, NULL);

    // FULLMUTEX because dupesEngineCancel() reaches this handle from the interface
    // thread; sqlite3_interrupt() is documented as safe either way, but a serialized
    // connection removes the question. A single-threaded build of sqlite3.dll ignores it.
    sqlite3 *newDB = NULL;
    const int rc = SQ.open_v2(utf8.data(), &newDB, SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, NULL);
    if (rc!=SQLITE_OK || newDB==NULL)
    {
       dupesSetError(L"could not open the database read-only", newDB);
       if (newDB!=NULL) SQ.close_v2(newDB);
       return 0;
    }

    dupesCancelFlag.store(0, std::memory_order_relaxed);
    if (SQ.progress_handler!=NULL)
       SQ.progress_handler(newDB, 4096, dupesProgressCB, NULL);

    // The database is opened by AHK with no pragmas at all. These two only affect this
    // connection and only make the scan cheaper: the ORDER BY sorts in RAM, and 64 MB of
    // page cache spares a re-read of the table on a second scan.
    if (SQ.exec!=NULL)
       SQ.exec(newDB, "PRAGMA temp_store=MEMORY; PRAGMA cache_size=-65536;", NULL, NULL, NULL);

    {
       std::lock_guard<std::mutex> lk(dupesDBMutex);
       dupesDB = newDB;
    }

    return 1;
}

DLL_API int DLL_CALLCONV dupesEngineRelease() {
    if (SQ.ok)
    {
       if (dupesStmt!=NULL) { SQ.finalize(dupesStmt); dupesStmt = NULL; }
       std::lock_guard<std::mutex> lk(dupesDBMutex);
       if (dupesDB!=NULL)
       {
          if (SQ.progress_handler!=NULL)
             SQ.progress_handler(dupesDB, 0, NULL, NULL);

          SQ.close_v2(dupesDB);
          dupesDB = NULL;
       }
    }

    dupesCandRows.clear();  dupesCandRows.shrink_to_fit();
    dupesPathBuf.clear();   dupesPathBuf.shrink_to_fit();
    dupesKeyCur.clear();    dupesKeyCur.shrink_to_fit();
    dupesKeyPrev.clear();   dupesKeyPrev.shrink_to_fit();
    dupesCandGroups = 0;
    dupesRunStart = 0;
    dupesRunOpen = false;
    return 1;
}

// Safe to call from any thread - and meant to be: the AHK thread that started the scan is
// blocked inside sqlite3_step() while SQLite sorts, so only another thread can stop it.
DLL_API int DLL_CALLCONV dupesEngineCancel() {
    dupesCancelFlag.store(1, std::memory_order_relaxed);
    dupesPixCancel.store(1, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lk(dupesDBMutex);
    if (dupesDB!=NULL && SQ.ok && SQ.interrupt!=NULL)
       SQ.interrupt(dupesDB);

    return 1;
}

DLL_API int DLL_CALLCONV dupesEngineReady() {
    bindSQLiteOnce();
    std::lock_guard<std::mutex> lk(dupesDBMutex);
    return (SQ.ok && dupesDB!=NULL) ? 1 : 0;
}

// Copies the last error out for the journal. Returns the number of characters written.
DLL_API int DLL_CALLCONV dupesEngineLastError(wchar_t *buf, int maxChars) {
    if (buf==NULL || maxChars < 1)
       return 0;

    int n = (int)dupesEngineError.size();
    if (n > maxChars - 1)
       n = maxChars - 1;

    if (n > 0)
       memcpy(buf, dupesEngineError.data(), (size_t)n * sizeof(wchar_t));

    buf[n] = 0;
    return n;
}

static void appendKeyBytes(std::vector<unsigned char> &out, const void *p, size_t n) {
    const unsigned char *b = (const unsigned char*)p;
    out.insert(out.end(), b, b + n);
}

// Builds the flat comparison key for the row the statement is sitting on: one tag byte
// per key column followed by its payload, so two rows belong to the same group exactly
// when their key blobs are identical. Returns false when any key column is NULL, which
// means the row is not a candidate at all (see the header comment).
static bool buildRowKey(sqlite3_stmt *st, const int firstCol, const int count, const UINT nocaseMask, std::vector<unsigned char> &out) {
    out.clear();
    for ( int k = 0 ; k < count ; k++)
    {
        const int col = firstCol + k;
        const int t = SQ.column_type(st, col);
        if (t==SQLITE_NULL)
           return false;

        if (t==SQLITE_INTEGER)
        {
           const sqlite3_int64 v = SQ.column_int64(st, col);
           const double d = (double)v;
           if (d >= -9223372036854775808.0 && d < 9223372036854775808.0 && (sqlite3_int64)d == v)
           {
              out.push_back(1);            // numeric: an INTEGER and a REAL of the same
              appendKeyBytes(out, &d, sizeof(d));   // value compare equal in SQLite
           } else
           {
              out.push_back(2);            // past 2^53 a double cannot stand in for it;
              appendKeyBytes(out, &v, sizeof(v));   // no such value occurs in this schema
           }
        }
        else if (t==SQLITE_FLOAT)
        {
           double d = SQ.column_double(st, col);
           if (d==0.0)                     // fold -0.0: its bits differ from +0.0 but
              d = 0.0;                     // SQLite compares the two equal

           out.push_back(1);
           appendKeyBytes(out, &d, sizeof(d));
        }
        else if (t==SQLITE_TEXT)
        {
           const wchar_t *s = (const wchar_t*)SQ.column_text16(st, col);
           int n = (s!=NULL) ? SQ.column_bytes16(st, col) / (int)sizeof(wchar_t) : 0;
           if (n < 0) n = 0;
           out.push_back(3);
           appendKeyBytes(out, &n, sizeof(n));
           const bool fold = (k < 32) && (((nocaseMask >> k) & 1u)!=0);
           for ( int i = 0 ; i < n ; i++)
           {
               wchar_t c = s[i];
               if (fold && c >= L'A' && c <= L'Z')   // SQLite's NOCASE folds ASCII only,
                  c = (wchar_t)(c + 32);             // and so does this

               appendKeyBytes(out, &c, sizeof(c));
           }
        }
        else
        {
           const unsigned char *b = (const unsigned char*)SQ.column_blob(st, col);
           int n = (b!=NULL) ? SQ.column_bytes(st, col) : 0;
           if (n < 0) n = 0;
           out.push_back(4);
           appendKeyBytes(out, &n, sizeof(n));
           if (n > 0)
              out.insert(out.end(), b, b + n);
        }
    }
    return true;
}

// The hashes are stored by ConvertBase(10,16,...) / ConvertBase(2,16,...), which is
// _i64tow with radix 16: lowercase hex, no prefix, no sign, no fixed width.
// AHK read them back as "0x" . hash, which turned an unusable value into 0 - and a hash
// of 0 sits at distance 0 from every other image with few set bits, which is exactly the
// phantom-group shape the ifnull() guard in the WHERE clause exists to prevent. Here an
// unparseable hash drops the row instead.
static bool parseHexHash(const wchar_t *s, int n, UINT64 &out) {
    out = 0;
    if (s==NULL || n < 1 || n > 16)
       return false;

    for ( int i = 0 ; i < n ; i++)
    {
        const wchar_t c = s[i];
        int v;
        if (c >= L'0' && c <= L'9')       v = c - L'0';
        else if (c >= L'a' && c <= L'f')  v = c - L'a' + 10;
        else if (c >= L'A' && c <= L'F')  v = c - L'A' + 10;
        else return false;

        out = (out << 4) | (UINT64)v;
    }
    return true;
}

// Releases the candidate rows and the path blob. Not static: dupesScanEnd() and
// dupesClearPairs() sit above the query engine and forward-declare it, so the sweep can
// hand back every byte of a scan without knowing how the rows were obtained.
void dupesQueryFreeRows() {
    dupesCandRows.clear();  dupesCandRows.shrink_to_fit();
    dupesPathBuf.clear();   dupesPathBuf.shrink_to_fit();
    dupesKeyCur.clear();    dupesKeyCur.shrink_to_fit();
    dupesKeyPrev.clear();   dupesKeyPrev.shrink_to_fit();
    dupesCandGroups = 0;
    dupesRunStart = 0;
    dupesRunOpen = false;
}

static void dupesQueryReset() {
    dupesMIH.release();
    dupesCandRows.clear();
    dupesPathBuf.clear();
    dupesScanHashes.clear();
    dupesScanFlipped.clear();
    dupesScanInverted.clear();
    dupesScanDihedral.clear();
    dupesScanInvDihedral.clear();
    dupesScanIDs.clear();
    dupesScanGroupStart.clear();
    dupesScanRowEnd.clear();
    dupesPixData.clear();
    dupesPixOK.clear();
    dupesSweepActive = false;
    dupesRestoreSavedPairs();
    dupesKeyCur.clear();
    dupesKeyPrev.clear();
    dupesPairsRead = 0;
    dupesCandGroups = 0;
    dupesRunStart = 0;
    dupesRunOpen = false;
    dupesScanRows = 0;
    dupesScanOuter = 0;
    dupesScanBlock = 0;
    dupesScanMihBlock = 0;
    memset((void*)&dupesScanState, 0, sizeof(dupesScanState));
}

// Schema v3 keeps the fingerprints as raw BLOBs in imagesPixels, one byte per pixel: the
// Chr(gray + 161) encoding above only ever existed so the values could survive being
// pasted into an SQL string literal, which bound parameters make unnecessary. Half the
// bytes, and the decode collapses to the grayCompressor division - which still has to
// happen here, exactly as above, because msdScore() multiplies the level back in.
static void decodeFingerprintBytes(const unsigned char *blob, const UINT firstIndex, const UINT count) {
    if (blob==NULL || count==0 || dupesPixStride==0)
       return;

    const UINT stride = dupesPixStride;
    if ((size_t)firstIndex > dupesPixOK.size() || (size_t)count > dupesPixOK.size() - (size_t)firstIndex)
       return;

    const size_t endIndex = (size_t)firstIndex + (size_t)count;
    if (endIndex > dupesPixData.size() / (size_t)stride)
       return;

    for ( UINT rec = 0 ; rec < count ; rec++)
    {
        const unsigned char *src = blob + (size_t)rec * stride;
        const size_t slot = (size_t)firstIndex + (size_t)rec;
        unsigned char *dst = &dupesPixData[slot * (size_t)stride];
        if (dupesPixScale > 1)
        {
           for ( UINT k = 0 ; k < stride ; k++)
               dst[k] = (unsigned char)floor((double)src[k] / dupesPixScale + 0.5);
        } else
           memcpy(dst, src, stride);

        dupesPixOK[slot] = 1;
    }
}

// Drops the run that is still open back off the output arrays. A run of one is not a
// duplicate group, and the old query never produced one: HAVING count(*)>1.
static void dupesCloseRun() {
    if (!dupesRunOpen)
       return;

    const size_t n = dupesCandRows.size();
    if (n - dupesRunStart >= 2)
    {
       dupesCandGroups++;
       for ( size_t i = dupesRunStart ; i < n ; i++)
           dupesCandRows[i].groupID = dupesCandGroups;
    } else
    {
       // truncate every parallel array back to where the run began
       if (dupesRunStart < n)
          dupesPathBuf.resize(dupesCandRows[dupesRunStart].pathOffset);

       dupesCandRows.resize(dupesRunStart);
       dupesScanHashes.resize(dupesRunStart);
       if (!dupesScanFlipped.empty())
          dupesScanFlipped.resize(dupesRunStart);

       if (!dupesScanInverted.empty())
          dupesScanInverted.resize(dupesRunStart);

       if (!dupesScanDihedral.empty())
          dupesScanDihedral.resize(dupesRunStart * 7);

       if (!dupesScanInvDihedral.empty())
          dupesScanInvDihedral.resize(dupesRunStart * 7);

       if ((dupesQCfg.hasPix==1 || dupesQCfg.hasPix==2) && dupesPixStride > 0)
       {
          dupesPixData.resize(dupesRunStart * dupesPixStride);
          dupesPixOK.resize(dupesRunStart);
       }
    }

    dupesRunOpen = false;
}

// Prepares the candidate query. The SELECT must list, in this exact order:
//   imgidu, fullPath, imgmegapix, fsize [, hash] [, flippedHash] [, fingerprint]
//   [, negFingerprint], then keyCount grouping key expressions,
// and must ORDER BY those key expressions followed by imgmegapix, fsize - the sort is
// what makes a group a run of consecutive rows, and the tail keeps the within-group order
// the old query produced.
// hasPix: 0 none, 1 MSD (stored in dupesPixData), 2 ZNCC (stored in dupesPixData),
//         3 transient p.big only (for dihedral hashes / quality filter, zero pixel RAM).
// negFingerprint is present when negKind names the hash (2 dHash, 3 pHash, 4 wHash, 5 d2Hash):
// the fingerprint that hash is made from, so the inverted check can compare against the hash
// of each image's colour negative.
// dihedral: 1 computes all 7 non-identity 8-way DCT pHash orientations from p.big
//           (and 7 inverted orientations when negKind==3).
// minQuality: 1..100 drops candidate rows whose dupesGradientQuality(p.big) < minQuality.
DLL_API int DLL_CALLCONV dupesQueryBeginEx(const wchar_t *sql, int keyCount, UINT nocaseMask, int hasHash, int hasFlip, int hasPix, int pixStride, int grayCompressor, int negKind, int pHashMode, int dihedral, int minQuality) {
    bindSQLiteOnce();
    dupesEngineError.clear();
    if (!SQ.ok || dupesDB==NULL || sql==NULL || keyCount < 1)
       return 0;

    if (dupesStmt!=NULL) { SQ.finalize(dupesStmt); dupesStmt = NULL; }

    dupesQueryReset();
    dupesCancelFlag.store(0, std::memory_order_relaxed);
    dupesQCfg.keyCount = keyCount;
    dupesQCfg.nocaseMask = nocaseMask;
    dupesQCfg.hasHash = (hasHash==1) ? 1 : 0;
    dupesQCfg.hasFlip = (hasFlip==1) ? 1 : 0;
    dupesQCfg.hasPix  = (hasPix >= 1 && hasPix <= 3 && pixStride > 0) ? hasPix : 0;
    dupesQCfg.pixStride = pixStride;
    dupesQCfg.grayCompressor = (grayCompressor > 1) ? grayCompressor : 1;
    dupesQCfg.negKind = (dupesQCfg.hasHash==1 && (negKind>=2 && negKind<=5)) ? negKind : 0;
    dupesQCfg.pHashMode = pHashMode;
    const int hasPixCol = (dupesQCfg.hasPix > 0) ? 1 : 0;
    dupesQCfg.dihedral   = (dupesQCfg.hasHash==1 && dihedral==1 && hasPixCol==1 && pixStride==1024) ? 1 : 0;
    dupesQCfg.minQuality = (minQuality > 0 && hasPixCol==1 && pixStride==1024) ? ((minQuality > 100) ? 100 : minQuality) : 0;
    if (dupesQCfg.negKind!=0)
       dupesNegativeLUT(dupesQCfg.negLUT, dupesQCfg.grayCompressor);
    if (dupesQCfg.dihedral==1)
       dupesBuildPHashByteLUTs(dupesQCfg.posByteLUT, dupesQCfg.negByteLUT, dupesQCfg.grayCompressor);

    if (dupesQCfg.hasPix==1 || dupesQCfg.hasPix==2)
    {
       dupesPixStride = (UINT)pixStride;
       dupesPixScale = dupesQCfg.grayCompressor;
       dupesScanWantMSD = dupesQCfg.hasPix;
    } else
    {
       dupesPixStride = 0;
       dupesPixScale = 1;
       dupesScanWantMSD = 0;
    }

    const int rc = SQ.prepare16_v2(dupesDB, sql, -1, &dupesStmt, NULL);
    if (rc!=SQLITE_OK || dupesStmt==NULL)
    {
       dupesSetError(L"could not prepare the duplicates query", dupesDB);
       dupesStmt = NULL;
       dupesScanState.lastError = 3;
       dupesScanState.phase = -1;
       return 0;
    }

    // the column count is fixed by the layout above; a mismatch means the caller and the
    // DLL disagree about the SELECT, which would silently read the wrong columns.
    // When hasPix already selects 32x32 p.big and negKind >= 3 (pHash/wHash/d2Hash) also
    // needs p.big, reuse that column instead of selecting p.big twice per row.
    const bool negReusesPix = (dupesQCfg.negKind >= 3 && hasPixCol==1 && dupesQCfg.pixStride==1024);
    const int hasNegCol = (dupesQCfg.negKind!=0 && !negReusesPix) ? 1 : 0;
    const int want = 4 + dupesQCfg.hasHash + dupesQCfg.hasFlip + hasPixCol + hasNegCol + keyCount;
    if (SQ.column_count!=NULL && SQ.column_count(dupesStmt)!=want)
    {
       dupesSetError(L"the duplicates query does not have the expected column layout", dupesDB);
       SQ.finalize(dupesStmt);
       dupesStmt = NULL;
       dupesScanState.lastError = 4;
       dupesScanState.phase = -1;
       return 0;
    }

    dupesScanState.phase = 2;
    return 1;
}

DLL_API int DLL_CALLCONV dupesQueryBegin(const wchar_t *sql, int keyCount, UINT nocaseMask, int hasHash, int hasFlip, int hasPix, int pixStride, int grayCompressor, int negKind, int pHashMode) {
    return dupesQueryBeginEx(sql, keyCount, nocaseMask, hasHash, hasFlip, hasPix, pixStride, grayCompressor, negKind, pHashMode, 0, 0);
}

// Steps the query for up to msBudget milliseconds. Returns 1 while rows remain, 0 when
// the whole result set has been consumed and the groups are closed, -1 on error or when
// the user cancelled.
DLL_API int DLL_CALLCONV dupesQueryStep(int msBudget) {
    if (!SQ.ok || dupesStmt==NULL)
       return -1;

    if (msBudget < 1)
       msBudget = 1;

    const int hasPixCol = (dupesQCfg.hasPix > 0) ? 1 : 0;
    const bool storePix = (dupesQCfg.hasPix==1 || dupesQCfg.hasPix==2);
    const bool negReusesPix = (dupesQCfg.negKind >= 3 && hasPixCol==1 && dupesQCfg.pixStride==1024);
    const int hasNegCol = (dupesQCfg.negKind!=0 && !negReusesPix) ? 1 : 0;
    const int base = 4 + dupesQCfg.hasHash + dupesQCfg.hasFlip + hasPixCol + hasNegCol;
    const int colHash = dupesQCfg.hasHash ? 4 : -1;
    const int colFlip = dupesQCfg.hasFlip ? (4 + dupesQCfg.hasHash) : -1;
    const int colPix  = hasPixCol ? (4 + dupesQCfg.hasHash + dupesQCfg.hasFlip) : -1;
    const int colNeg  = negReusesPix ? colPix : (hasNegCol ? (4 + dupesQCfg.hasHash + dupesQCfg.hasFlip + hasPixCol) : -1);
    const int negLen  = (dupesQCfg.negKind==2) ? 72 : 1024;
    const bool wantDih = (dupesQCfg.dihedral==1);
    const bool wantInvDih = (wantDih && colNeg >= 0 && dupesQCfg.negKind==3);
    const UINT stride = (UINT)dupesQCfg.pixStride;
    const std::chrono::steady_clock::time_point tStart = std::chrono::steady_clock::now();
    int sinceClock = 0;

    for (;;)
    {
        const int rc = SQ.step(dupesStmt);
        if (rc==SQLITE_ROW)
        {
           dupesScanState.scanned++;
           bool appending = false;
           size_t nPath = 0, nRows = 0, nHash = 0, nFlip = 0, nNeg = 0, nDih = 0, nInvDih = 0, nPixData = 0, nPixOK = 0;
           try
           {
              if (!buildRowKey(dupesStmt, base, dupesQCfg.keyCount, dupesQCfg.nocaseMask, dupesKeyCur))
              {
                 // a NULL key column: not a candidate, and it also breaks the run - two rows
                 // either side of it are not adjacent as far as grouping is concerned
                 dupesCloseRun();
                 dupesKeyPrev.clear();
              }
              else
              {
                 UINT64 hash = 0, flip = 0, neg = 0;
                 UINT64 dih7[7] = {}, invDih7[7] = {};
                 bool usable = true;
                 const unsigned char *px = NULL;
                 bool hasValidPix = false;

                 if (colPix >= 0)
                 {
                    px = (const unsigned char*)SQ.column_blob(dupesStmt, colPix);
                    const int pxlen = (px!=NULL) ? SQ.column_bytes(dupesStmt, colPix) : 0;
                    hasValidPix = (px!=NULL && pxlen==(int)stride);
                    if (dupesQCfg.minQuality > 0 && hasValidPix && stride==1024)
                    {
                       if (dupesGradientQuality(px) < dupesQCfg.minQuality)
                          usable = false;
                    }
                 }

                 if (usable && colHash >= 0)
                 {
                    const wchar_t *h = (const wchar_t*)SQ.column_text16(dupesStmt, colHash);
                    usable = parseHexHash(h, (h!=NULL) ? SQ.column_bytes16(dupesStmt, colHash) / (int)sizeof(wchar_t) : 0, hash);
                    flip = hash;
                    if (usable && colFlip >= 0)
                    {
                       const wchar_t *f = (const wchar_t*)SQ.column_text16(dupesStmt, colFlip);
                       // no flipped hash stored: mirroring its own hash makes the flipped
                       // comparison degenerate to the ordinary one, which is harmless. A 0
                       // would have matched every sparse hash in the group.
                       if (!parseHexHash(f, (f!=NULL) ? SQ.column_bytes16(dupesStmt, colFlip) / (int)sizeof(wchar_t) : 0, flip))
                          flip = hash;
                    }

                    bool invDone = false;
                    // no usable fingerprint: its own hash, as harmless as the flipped fallback
                    neg = hash;

                    if (usable && wantDih)
                    {
                       if (hasValidPix)
                       {
                          UINT64 all8[8], negAll8[8];
                          if (dupesQCfg.grayCompressor > 1)
                          {
                             unsigned char tmp[1024];
                             for (int k = 0; k < 1024; k++) tmp[k] = dupesQCfg.posByteLUT[px[k]];
                             dupesPHashDihedralPosNeg(tmp, dupesQCfg.pHashMode, all8, NULL);
                             if (wantInvDih)
                             {
                                for (int k = 0; k < 1024; k++) tmp[k] = dupesQCfg.negByteLUT[px[k]];
                                dupesPHashDihedralPosNeg(tmp, dupesQCfg.pHashMode, negAll8, NULL);
                             }
                          }
                          else
                          {
                             // Pure-AC DCT(255 - I) == -DCT(I) bit-for-bit, so all 16 dihedral
                             // hashes (8 positive + 8 negative) come out of one 2D DCT.
                             dupesPHashDihedralPosNeg(px, dupesQCfg.pHashMode, all8, wantInvDih ? negAll8 : NULL);
                          }

                          // Keep the identity hash consistent with all8[1..7] even when the
                          // DB holds a pre-AC pHash or a stale pHashMode / grayCompressor.
                          hash = all8[0];
                          for (int d = 0; d < 7; d++) dih7[d] = all8[d + 1];
                          if (wantInvDih)
                          {
                             neg = negAll8[0];
                             for (int d = 0; d < 7; d++) invDih7[d] = negAll8[d + 1];
                             invDone = true;
                          }
                       }
                       else
                       {
                          for (int d = 0; d < 7; d++) dih7[d] = hash;
                          if (wantInvDih)
                          {
                             for (int d = 0; d < 7; d++) invDih7[d] = neg;
                             invDone = true;
                          }
                       }
                    }

                    if (usable && colNeg >= 0 && !invDone)
                    {
                       const unsigned char *fp = negReusesPix ? (hasValidPix ? px : NULL)
                                                              : (const unsigned char*)SQ.column_blob(dupesStmt, colNeg);
                       const bool fpOk = negReusesPix ? hasValidPix : (fp!=NULL && SQ.column_bytes(dupesStmt, colNeg)==negLen);
                       if (fpOk)
                          neg = dupesNegativeHash(fp, dupesQCfg.negLUT, dupesQCfg.negKind, dupesQCfg.pHashMode);
                    }
                 }

                 // Hashes and quality checks are not in ORDER BY, so a skipped row can sit in
                 // the middle of an equal-key run. Skipping it without closing the run keeps
                 // the group intact; if the row belonged to a new key, the next usable row
                 // (or EOF) will close the previous run cleanly.
                 if (usable)
                 {
                    if (!dupesRunOpen || dupesKeyPrev!=dupesKeyCur)
                    {
                       dupesCloseRun();
                       dupesKeyPrev = dupesKeyCur;
                       dupesRunStart = dupesCandRows.size();
                       dupesRunOpen = true;
                    }

                    DupeCandRow row;
                    row.imgidu = (INT64)SQ.column_int64(dupesStmt, 0);
                    row.megapix = SQ.column_double(dupesStmt, 2);
                    row.fsize = (INT64)SQ.column_int64(dupesStmt, 3);
                    row.groupID = 0;
                    row.pathOffset = (UINT)dupesPathBuf.size();

                    const wchar_t *p = (const wchar_t*)SQ.column_text16(dupesStmt, 1);
                    const int plen = (p!=NULL) ? SQ.column_bytes16(dupesStmt, 1) / (int)sizeof(wchar_t) : 0;
                    // the parallel arrays must stay the same length, so a row goes in whole or not at
                    // all: dupesScanBuildFromQuery() indexes them in step
                    nPath = dupesPathBuf.size(); nRows = dupesCandRows.size(); nHash = dupesScanHashes.size();
                    nFlip = dupesScanFlipped.size(); nNeg = dupesScanInverted.size();
                    nDih = dupesScanDihedral.size(); nInvDih = dupesScanInvDihedral.size();
                    nPixData = dupesPixData.size(); nPixOK = dupesPixOK.size();
                    appending = true;

                    if (plen > 0)
                       dupesPathBuf.append(p, (size_t)plen);

                    dupesPathBuf.push_back(L'\0');
                    dupesCandRows.push_back(row);
                    dupesScanHashes.push_back(hash);
                    if (colFlip >= 0)
                       dupesScanFlipped.push_back(flip);

                    if (colNeg >= 0)
                       dupesScanInverted.push_back(neg);

                    if (wantDih)
                       dupesScanDihedral.insert(dupesScanDihedral.end(), dih7, dih7 + 7);

                    if (wantInvDih)
                       dupesScanInvDihedral.insert(dupesScanInvDihedral.end(), invDih7, invDih7 + 7);

                    if (storePix)
                    {
                       const size_t slot = dupesCandRows.size() - 1;
                       dupesPixData.resize((slot + 1) * stride, 0);
                       dupesPixOK.resize(slot + 1, 0);
                       // a fingerprint of the wrong length is treated as absent rather than
                       // decoded short: a partial one would score as a near-perfect match
                       if (hasValidPix)
                          decodeFingerprintBytes(px, (UINT)slot, 1);
                    }
                 }
              }
           }
           catch (...)
           {
              if (appending)
              {
                 dupesPathBuf.resize(nPath);
                 dupesCandRows.resize(nRows);
                 dupesScanHashes.resize(nHash);
                 dupesScanFlipped.resize(nFlip);
                 dupesScanInverted.resize(nNeg);
                 dupesScanDihedral.resize(nDih);
                 dupesScanInvDihedral.resize(nInvDih);
                 dupesPixData.resize(nPixData);
                 dupesPixOK.resize(nPixOK);
                 if (dupesRunOpen && dupesRunStart==nRows)
                    dupesRunOpen = false;
              }
              SQ.finalize(dupesStmt);
              dupesStmt = NULL;
              dupesScanState.lastError = 1;
              dupesScanState.phase = -1;
              dupesSetError(L"the duplicates query ran out of memory", NULL);
              return -1;
           }

           if (++sinceClock >= 256)
           {
              sinceClock = 0;
              if (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tStart).count() >= msBudget)
                 return 1;
           }
           continue;
        }

        if (rc==SQLITE_DONE)
        {
           dupesCloseRun();
           SQ.finalize(dupesStmt);
           dupesStmt = NULL;
           dupesScanState.queryDone = 1;
           dupesScanState.rows = (LONG)dupesCandRows.size();
           dupesScanState.groups = (LONG)dupesCandGroups;
           return 0;
        }

        // SQLITE_INTERRUPT is the cancel path; anything else is a real failure
        dupesSetError((rc==SQLITE_INTERRUPT) ? L"the duplicates query was cancelled" : L"the duplicates query failed", dupesDB);
        SQ.finalize(dupesStmt);
        dupesStmt = NULL;
        dupesScanState.lastError = (rc==SQLITE_INTERRUPT) ? 0 : 5;
        dupesScanState.phase = -1;
        return -1;
    }
}

DLL_API UINT DLL_CALLCONV dupesQueryRowCount() {
    return (UINT)dupesCandRows.size();
}

DLL_API UINT DLL_CALLCONV dupesQueryGroupCount() {
    return dupesCandGroups;
}

// The path buffer every DupeCandRow.pathOffset indexes into. Valid until the next
// dupesQueryBegin() or dupesEngineRelease().
DLL_API void* DLL_CALLCONV dupesGetPathBuffer() {
    return (void*)dupesPathBuf.c_str();
}

DLL_API UINT DLL_CALLCONV dupesFetchRows(void *outArray, UINT firstIndex, UINT maxItems) {
    if (outArray==NULL || maxItems==0 || firstIndex >= dupesCandRows.size())
       return 0;

    size_t n = dupesCandRows.size() - firstIndex;
    if (n > (size_t)maxItems)
       n = (size_t)maxItems;

    memcpy(outArray, dupesCandRows.data() + firstIndex, n * sizeof(DupeCandRow));
    return (UINT)n;
}

// Turns the query results into the sweep's candidate set. keepMask carries one byte per
// query row - 0 drops it - which is how AHK applies the filters it cannot push into SQL:
// the path regex and the "exclude the duplicates already in the list" set. Pass NULL to
// keep everything.
//
// Dropping rows can leave a group with a single member, and a group of one has nothing to
// compare, so the boundaries are recomputed rather than reused; the sweep then simply
// steps over the singletons.
//
// idBase is where AHK appended the first kept row: the sweep reports pairs by
// resultedFilesList row index, and the kept rows land there consecutively, so row k gets
// idBase + k + 1.
DLL_API int DLL_CALLCONV dupesScanBuildFromQuery(const unsigned char *keepMask, UINT maskCount, UINT idBase) {
    const UINT total = (UINT)dupesCandRows.size();
    if (total < 2)
    {
       dupesScanRows = 0;
       dupesScanState.phase = 5;
       return 0;
    }

    if (keepMask!=NULL && maskCount < total)
       return 0;

    const bool wantPix = ((dupesScanWantMSD==1 || dupesScanWantMSD==2) && dupesPixStride > 0 && dupesPixData.size() >= (size_t)total * dupesPixStride);
    const bool wantFlip = (dupesScanFlipped.size() >= total);
    const bool wantNeg  = (dupesScanInverted.size() >= total);
    const bool wantDih  = (dupesScanDihedral.size() >= (size_t)total * 7);
    const bool wantInvDih = (dupesScanInvDihedral.size() >= (size_t)total * 7);
    UINT kept = 0;
    UINT prevGroup = 0;
    dupesScanGroupStart.clear();
    dupesScanIDs.clear();

    try
    {
        dupesScanIDs.reserve(total);
        if (dupesCandGroups < 0xFFFFFFFFu)
           dupesScanGroupStart.reserve((size_t)dupesCandGroups + 1);

        for ( UINT i = 0 ; i < total ; i++)
        {
            if (keepMask!=NULL && keepMask[i]==0)
               continue;

            const UINT g = dupesCandRows[i].groupID;
            if (g!=prevGroup)
            {
               dupesScanGroupStart.push_back(kept);
               prevGroup = g;
            }

            // compact in place: kept <= i always, so this never overwrites a row it still
            // has to read
            dupesScanHashes[kept] = dupesScanHashes[i];
            if (wantFlip)
               dupesScanFlipped[kept] = dupesScanFlipped[i];

            if (wantNeg)
               dupesScanInverted[kept] = dupesScanInverted[i];

            if (wantDih && kept!=i)
               memmove(&dupesScanDihedral[(size_t)kept * 7], &dupesScanDihedral[(size_t)i * 7], 7 * sizeof(UINT64));

            if (wantInvDih && kept!=i)
               memmove(&dupesScanInvDihedral[(size_t)kept * 7], &dupesScanInvDihedral[(size_t)i * 7], 7 * sizeof(UINT64));

            if (wantPix)
            {
               if (kept!=i)
                  memmove(&dupesPixData[(size_t)kept * dupesPixStride], &dupesPixData[(size_t)i * dupesPixStride], dupesPixStride);

               dupesPixOK[kept] = dupesPixOK[i];
            }

            dupesScanIDs.push_back(idBase + kept + 1);
            kept++;
        }

        dupesScanHashes.resize(kept);
        if (wantFlip)
           dupesScanFlipped.resize(kept);

        if (wantNeg)
           dupesScanInverted.resize(kept);

        if (wantDih)
           dupesScanDihedral.resize((size_t)kept * 7);

        if (wantInvDih)
           dupesScanInvDihedral.resize((size_t)kept * 7);

        if (wantPix)
        {
           dupesPixData.resize((size_t)kept * dupesPixStride);
           dupesPixOK.resize(kept);
        }

        if (kept >= 2 && !dupesScanGroupStart.empty())
           dupesScanGroupStart.push_back(kept);
    }
    catch (...)
    {
        dupesScanGroupStart.clear();
        dupesScanIDs.clear();
        dupesScanRowEnd.clear();
        dupesScanRows = 0;
        dupesScanState.rows = 0;
        dupesScanState.groups = 0;
        dupesScanState.total = 0;
        dupesScanState.lastError = 1;
        dupesScanState.phase = -1;
        dupesSetError(L"not enough memory to prepare the duplicates sweep", NULL);
        return 0;
    }

    INT64 comparisons = 0;
    for ( size_t g = 0 ; g + 1 < dupesScanGroupStart.size() ; g++)
    {
        const INT64 m = (INT64)(dupesScanGroupStart[g + 1] - dupesScanGroupStart[g]);
        comparisons += m * (m - 1) / 2;
    }

    if (kept < 2 || dupesScanGroupStart.size() < 2 || comparisons < 1)
    {
       dupesScanGroupStart.clear();
       dupesScanRowEnd.clear();
       dupesScanRows = 0;
       dupesScanState.rows = 0;
       dupesScanState.groups = 0;
       dupesScanState.total = 0;
       dupesScanState.phase = 5;
       return 0;
    }

    dupesScanRows = kept;
    dupesScanState.rows = (LONG)kept;
    if (!dupesScanBuildRowEnd())
    {
       dupesScanGroupStart.clear();
       dupesScanRows = 0;
       dupesScanState.rows = 0;
       dupesScanState.groups = 0;
       dupesScanState.total = 0;
       dupesScanState.lastError = 1;
       dupesScanState.phase = -1;
       return 0;
    }

    dupesMIH.release();
    if (!dupesHasSavedPairs && !dupesPairsList.empty())
    {
       dupesSavedPairs.swap(dupesPairsList);
       dupesSavedMSD = dupesPairsMSD;
       dupesSavedMaxId = dupesPairsMaxId;
       dupesSavedMaxIdCount = dupesPairsMaxIdCount;
       dupesHasSavedPairs = true;
    }
    dupesPairsList.clear();
    dupesPairsMSD = 0;
    dupesPairsMaxId = 0;
    dupesPairsMaxIdCount = 0;
    dupesPairsRead = 0;
    dupesSweepActive = true;
    dupesScanState.groups = (LONG)(dupesScanGroupStart.size() - 1);
    dupesScanState.total = comparisons;
    dupesScanState.done = 0;
    dupesScanState.pairs = 0;
    dupesScanOuter = 0;
    dupesScanBlock = 1 << 16;
    dupesScanMihBlock = 0;
    dupesScanState.phase = 3;
    return 1;
}
// ---- hash generation ------------------------------------------------------------------
//
// generateSQLimageFingerPrintHash() produced 8 bytes per image through roughly three to
// five thousand interpreted operations: StrSplit() of the fingerprint into an AHK array,
// a per-element loop calling Ord() and discretizeValue(), then a 64-iteration loop
// building a binary STRING, then ConvertBase() through two msvcrt DllCalls - and for
// pHash, a 1024-iteration NumPut loop whose only purpose was to marshal the array the
// previous loop had just built. Every image also cost one string-built UPDATE statement,
// parsed from scratch by SQLite.
//
// Here the fingerprint is decoded once into ints, the hash is a few dozen arithmetic
// operations, the batch is hashed across cores, and the UPDATE is a prepared statement
// bound and reset per row. tests/hash_oracle.cpp checks all three against a reference
// implementation across every graylevelCompressor level.
//
// Reads and writes both go through the handle AHK owns, deliberately. The engine's own
// read-only connection would not see the rows this loop has already updated inside AHK's
// open transaction, so they would come back as "hash IS NULL" on the next batch forever.

DLL_API INT64 DLL_CALLCONV calcPHashAlgo(unsigned char *givenArray, UINT size, int compareMethod);

static sqlite3      *dupesHashDB = NULL;     // AHK's handle - never the engine's
static sqlite3_stmt *dupesHashSel = NULL;
static sqlite3_stmt *dupesHashUpd = NULL;
static int   dupesHashKind = 0, dupesHashPix = 0, dupesHashGray = 1, dupesHashMode = 1;
static INT64 dupesHashWritten = 0, dupesHashFailed = 0;
// images whose stored fingerprint is not the length this hash needs. They are not write
// failures - the write succeeds, it just has nothing to write - so they are counted apart
// from dupesHashFailed, which AHK reports as "failed to commit to database".
static INT64 dupesHashSkipped = 0;

// The keyset cursor: the highest imgidu this run has read, bound as ?2 of the SELECT.
// See the contract above dupesHashBegin() for what it is for and what happens without it.
static INT64 dupesHashCursor = 0;
// Consecutive batches that moved nothing at all; the backstop in dupesHashStillMoving().
static int   dupesHashStall = 0;
#define QPV_HASH_STALL_BATCHES 3

static int           dupesHashLUT[256];
static unsigned char dupesHashByteLUT[256];
static std::vector<int>           dupesHashPixBuf;
static std::vector<unsigned char> dupesHashByteBuf;

// discretizeValue(v, level) -> Round(v/level)*level, and AHK's Round() is half away from
// zero. Note this is the PRODUCT, not the quotient the MSD path stores: dHash, wHash and
// d2Hash compare and sum these integers directly rather than packing them into bytes, so
// 256 is a perfectly good value here. pHash is the exception - see below.
QPV_FORCEINLINE int dupesDiscretize(int v, int level) {
    if (level <= 1)
       return v;

    return (int)floor((double)v / level + 0.5) * level;
}

// 9x8 = 72 gray levels; every 9th value is skipped so the 64 comparisons never straddle a
// row. The first comparison is the most significant bit, because AHK built a binary
// string left to right and ConvertBase(2,16,...) reads it MSB first.
static UINT64 dupesDHash(const int *p) {
    UINT64 h = 0;
    for ( int i = 0 ; i < 72 ; i++)
    {
        if (((i + 1) % 9)==0)
           continue;

        h = (h << 1) | ((p[i] < p[i + 1]) ? 1ull : 0ull);
    }
    return h;
}

// Multi-resolution 2D Haar wavelet hash (wHash) computed directly from the 32x32 (1024)
// big fingerprint, replacing the legacy 8x8 lHash. Exact 32-bit integer arithmetic:
//   1. 2-level Haar lowpass 32x32 -> 8x8 via exact 4x4 pixel sums (max 4128).
//   2. Bit 0 (replacing DC at (0,0)): zero-mean radial center-vs-border Haar contrast
//      (4*inner4x4 - total8x8 > 0).
//   3. 3-level in-place integer Mallat 2D Haar DWT (8 -> 4 -> 2 -> 1), max |a| <= 264,192.
//   4. Pack all 63 non-DC Haar wavelet signs (a[r][c] > 0) LSB-first at bit (r*8 + c),
//      matching pHash so coarsest scales sit at the top-left (low bits) and finest level-1
//      details sit at the bottom-right (high bits, cropped first by hamDistRBorderCrop).
// Every bit is strictly invariant to linear brightness and positive contrast transforms.
static UINT64 dupesWHash(const int *p) {
    int a[8][8];
    int totalSum = 0, innerSum = 0;
    for ( int r = 0 ; r < 8 ; r++)
    {
        for ( int c = 0 ; c < 8 ; c++)
        {
            int s = 0;
            const int y0 = r * 4, x0 = c * 4;
            for ( int dy = 0 ; dy < 4 ; dy++)
            {
                const int *row = p + (y0 + dy) * 32 + x0;
                s += row[0] + row[1] + row[2] + row[3];
            }
            a[r][c] = s;
            totalSum += s;
            if (r >= 2 && r <= 5 && c >= 2 && c <= 5)
               innerSum += s;
        }
    }

    const int radial = 4 * innerSum - totalSum;

    int tmp[8];
    for ( int sz = 8 ; sz >= 2 ; sz >>= 1)
    {
        const int half = sz >> 1;
        for ( int r = 0 ; r < sz ; r++)
        {
            for ( int i = 0 ; i < half ; i++)
            {
                tmp[i]        = a[r][2 * i] + a[r][2 * i + 1];
                tmp[half + i] = a[r][2 * i] - a[r][2 * i + 1];
            }
            for ( int c = 0 ; c < sz ; c++)
                a[r][c] = tmp[c];
        }
        for ( int c = 0 ; c < sz ; c++)
        {
            for ( int i = 0 ; i < half ; i++)
            {
                tmp[i]        = a[2 * i][c] + a[2 * i + 1][c];
                tmp[half + i] = a[2 * i][c] - a[2 * i + 1][c];
            }
            for ( int r = 0 ; r < sz ; r++)
                a[r][c] = tmp[r];
        }
    }

    UINT64 h = (radial > 0) ? 1ull : 0ull;
    for ( int r = 0 ; r < 8 ; r++)
        for ( int c = 0 ; c < 8 ; c++)
            if ((r != 0 || c != 0) && a[r][c] > 0)
               h |= (1ull << (r * 8 + c));

    return h;
}

// 2D Double-Gradient hash (d2Hash) computed directly from the 32x32 (1024) big fingerprint.
// Exact integer area-box downsampling onto a 9x4 grid (32 horizontal gradient bits, MSB)
// and a 4x9 grid (32 vertical gradient bits, LSB). Along the 4-cell axis each strip sums 8
// pixels; along the 9-cell axis each cell c spans [32*c, 32*(c+1)] against source pixel i
// spanning [9*i, 9*(i+1)], so every cell has identical exact weight 32 * 8 = 256 (no float,
// no division, exact mirror symmetry, strict linear brightness/contrast invariance).
static UINT64 dupesDHash2D(const int *p) {
    int hgrid[4][9];
    for ( int r = 0 ; r < 4 ; r++)
    {
        int col[32] = {};
        for ( int dy = 0 ; dy < 8 ; dy++)
        {
            const int *row = p + (r * 8 + dy) * 32;
            for ( int x = 0 ; x < 32 ; x++)
                col[x] += row[x];
        }
        for ( int c = 0 ; c < 9 ; c++)
        {
            const int lo = 32 * c, hi = 32 * (c + 1);
            const int xStart = lo / 9;
            const int xEnd   = (hi + 8) / 9;
            int s = 0;
            for ( int x = xStart ; x < xEnd ; x++)
            {
                const int a = (lo > 9 * x) ? lo : 9 * x;
                const int b = (hi < 9 * (x + 1)) ? hi : 9 * (x + 1);
                if (b > a)
                   s += col[x] * (b - a);
            }
            hgrid[r][c] = s;
        }
    }

    int vgrid[9][4];
    for ( int c = 0 ; c < 4 ; c++)
    {
        int rowSum[32];
        for ( int y = 0 ; y < 32 ; y++)
        {
            const int *row = p + y * 32 + c * 8;
            rowSum[y] = row[0] + row[1] + row[2] + row[3] + row[4] + row[5] + row[6] + row[7];
        }
        for ( int r = 0 ; r < 9 ; r++)
        {
            const int lo = 32 * r, hi = 32 * (r + 1);
            const int yStart = lo / 9;
            const int yEnd   = (hi + 8) / 9;
            int s = 0;
            for ( int y = yStart ; y < yEnd ; y++)
            {
                const int a = (lo > 9 * y) ? lo : 9 * y;
                const int b = (hi < 9 * (y + 1)) ? hi : 9 * (y + 1);
                if (b > a)
                   s += rowSum[y] * (b - a);
            }
            vgrid[r][c] = s;
        }
    }

    UINT64 h = 0;
    for ( int r = 0 ; r < 4 ; r++)
        for ( int c = 0 ; c < 8 ; c++)
            h = (h << 1) | ((hgrid[r][c] < hgrid[r][c + 1]) ? 1ull : 0ull);

    for ( int r = 0 ; r < 8 ; r++)
        for ( int c = 0 ; c < 4 ; c++)
            h = (h << 1) | ((vgrid[r][c] < vgrid[r + 1][c]) ? 1ull : 0ull);

    return h;
}

// The 32x32 fingerprint, marshalled into the bytes calcPHashAlgo() reads. Discretised
// near-white greys can reach 256 or 258; clamped, because wrapped, white hashes as black.
static UINT64 dupesPHash(const int *p, int mode) {
    unsigned char buf[1024];
    for ( int i = 0 ; i < 1024 ; i++)
        buf[i] = (unsigned char)((p[i] > 255) ? 255 : p[i]);

    return (UINT64)calcPHashAlgo(buf, 32, mode);
}

// The hash a colour-inverted copy gets: its fingerprint is 255 - v, discretised and hashed
// as a stored one is. kind is dupesHashBegin()'s: 2 dHash, 3 pHash, 4 wHash, 5 d2Hash.
static void dupesNegativeLUT(int *lut, int level) {
    for ( int v = 0 ; v < 256 ; v++)
        lut[v] = dupesDiscretize(255 - v, level);
}

static void dupesBuildPHashByteLUTs(unsigned char *posLUT, unsigned char *negLUT, int level) {
    for ( int v = 0 ; v < 256 ; v++)
    {
        const int dp = dupesDiscretize(v, level);
        const int dn = dupesDiscretize(255 - v, level);
        posLUT[v] = (unsigned char)((dp > 255) ? 255 : dp);
        negLUT[v] = (unsigned char)((dn > 255) ? 255 : dn);
    }
}

static UINT64 dupesNegativeHash(const unsigned char *fp, const int *lut, int kind, int mode) {
    int p[1024];
    const int n = (kind==2) ? 72 : 1024;
    for ( int i = 0 ; i < n ; i++)
        p[i] = lut[fp[i]];

    if (kind==3)
       return dupesPHash(p, mode);
    if (kind==4)
       return dupesWHash(p);
    if (kind==5)
       return dupesDHash2D(p);

    return dupesDHash(p);
}

static int dupesHexHashLen(UINT64 v, wchar_t *out, int cap) {
    if (out==NULL || cap < 1)
       return 0;

    if (cap == 1)
    {
       out[0] = 0;
       return 0;
    }

    static const wchar_t kHex[16] = {
        L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7',
        L'8', L'9', L'a', L'b', L'c', L'd', L'e', L'f'
    };
    wchar_t rev[16];
    int r = 0;
    do {
        rev[r++] = kHex[v & 0xFu];
        v >>= 4;
    } while (v != 0);

    int n = 0;
    while (r > 0 && n < cap - 1)
        out[n++] = rev[--r];
    out[n] = 0;
    return n;
}

static inline void dupesHexHash(UINT64 v, wchar_t *out, int cap) {
    (void)dupesHexHashLen(v, out, cap);
}

DLL_API int DLL_CALLCONV dupesHashBegin(void *ahkDb, const wchar_t *selectSQL, const wchar_t *updateSQL, int hashKind, int pixCount, int grayCompressor, int pHashMode) {
    bindSQLiteOnce();
    dupesEngineError.clear();
    if (!SQ.ok || ahkDb==NULL || selectSQL==NULL || updateSQL==NULL)
       return 0;

    if (hashKind < 2 || hashKind > 5)
       return 0;

    if (pixCount!=((hashKind==2) ? 72 : 1024))
       return 0;

    if (dupesHashSel!=NULL) { SQ.finalize(dupesHashSel); dupesHashSel = NULL; }
    if (dupesHashUpd!=NULL) { SQ.finalize(dupesHashUpd); dupesHashUpd = NULL; }

    dupesHashDB = (sqlite3*)ahkDb;
    dupesHashKind = hashKind;
    dupesHashPix = pixCount;
    dupesHashGray = (grayCompressor > 1) ? grayCompressor : 1;
    dupesHashMode = pHashMode;
    dupesHashWritten = dupesHashFailed = dupesHashSkipped = 0;
    dupesHashCursor = 0;
    dupesHashStall = 0;
    for ( int v = 0 ; v < 256 ; v++)
    {
        dupesHashLUT[v] = dupesDiscretize(v, dupesHashGray);
        dupesHashByteLUT[v] = (unsigned char)((dupesHashLUT[v] > 255) ? 255 : dupesHashLUT[v]);
    }

    if (SQ.prepare16_v2(dupesHashDB, selectSQL, -1, &dupesHashSel, NULL)!=SQLITE_OK || dupesHashSel==NULL)
    {
       dupesSetError(L"could not prepare the hash-generation query", dupesHashDB);
       dupesHashSel = NULL;
       return 0;
    }

    if (SQ.prepare16_v2(dupesHashDB, updateSQL, -1, &dupesHashUpd, NULL)!=SQLITE_OK || dupesHashUpd==NULL)
    {
       dupesSetError(L"could not prepare the hash-generation update", dupesHashDB);
       SQ.finalize(dupesHashSel);
       dupesHashSel = NULL;
       dupesHashUpd = NULL;
       return 0;
    }

    return 1;
}

static int dupesHashStillMoving(INT64 cursorWas, INT64 wroteWas, INT64 skippedWas) {
    if (dupesHashCursor > cursorWas || dupesHashWritten > wroteWas || dupesHashSkipped > skippedWas)
    {
       dupesHashStall = 0;
       return 1;
    }

    if (++dupesHashStall < QPV_HASH_STALL_BATCHES)
       return 1;

    dupesSetError(L"the hash generation stopped making progress - the database is refusing every write", dupesHashDB);
    return -1;
}

DLL_API int DLL_CALLCONV dupesHashStep(int batch) {
    if (!SQ.ok || dupesHashSel==NULL || dupesHashUpd==NULL)
       return -1;

    if (batch < 1)
       batch = 256;

    if (dupesHashPix < 1 || (size_t)batch > ((size_t)-1) / (size_t)dupesHashPix)
    {
       dupesSetError(L"the hash generation ran out of memory", NULL);
       return -1;
    }

    const INT64 cursorWas = dupesHashCursor, wroteWas = dupesHashWritten, skippedWas = dupesHashSkipped;
    try
    {
        std::vector<INT64> ids;
        std::vector<INT64> badIds;    // written back after the SELECT is reset, never during
        ids.reserve((size_t)batch);
        const bool isPHash = (dupesHashKind==3);
        int *pix = NULL;
        unsigned char *bytePix = NULL;
        if (isPHash)
        {
           dupesHashByteBuf.resize((size_t)batch * (size_t)dupesHashPix);
           bytePix = dupesHashByteBuf.data();
        }
        else
        {
           dupesHashPixBuf.resize((size_t)batch * (size_t)dupesHashPix);
           pix = dupesHashPixBuf.data();
        }
        bool sawRow = false;

        SQ.reset(dupesHashSel);
        if (SQ.bind_int64!=NULL)
        {
           SQ.bind_int64(dupesHashSel, 1, batch);
           SQ.bind_int64(dupesHashSel, 2, dupesHashCursor);
        }

        for (;;)
        {
            const int rc = SQ.step(dupesHashSel);
            if (rc==SQLITE_ROW)
            {
               const unsigned char *s = (const unsigned char*)SQ.column_blob(dupesHashSel, 1);
               const int n = (s!=NULL) ? SQ.column_bytes(dupesHashSel, 1) : 0;
               const INT64 id = (INT64)SQ.column_int64(dupesHashSel, 0);
               sawRow = true;
               if (id > dupesHashCursor)
                  dupesHashCursor = id;

               if (n!=dupesHashPix)
               {
                  badIds.push_back(id);
                  continue;
               }

               if (isPHash)
               {
                  unsigned char *d = bytePix + ids.size() * (size_t)dupesHashPix;
                  for ( int i = 0 ; i < n ; i++)
                      d[i] = dupesHashByteLUT[s[i]];
               }
               else
               {
                  int *d = pix + ids.size() * (size_t)dupesHashPix;
                  for ( int i = 0 ; i < n ; i++)
                      d[i] = dupesHashLUT[s[i]];
               }

               ids.push_back(id);
               if ((int)ids.size() >= batch)
                  break;

               continue;
            }

            if (rc==SQLITE_DONE)
               break;

            dupesHashCursor = cursorWas;
            dupesSetError((rc==SQLITE_INTERRUPT) ? L"the hash generation was cancelled" : L"the hash-generation query failed", dupesHashDB);
            SQ.reset(dupesHashSel);
            return -1;
        }

        SQ.reset(dupesHashSel);

        if (!badIds.empty() && SQ.bind_text16!=NULL && SQ.bind_int64!=NULL)
        {
           for ( size_t i = 0 ; i < badIds.size() ; i++)
           {
               SQ.reset(dupesHashUpd);
               SQ.bind_text16(dupesHashUpd, 1, L"", 0, QPV_SQLITE_STATIC);
               SQ.bind_int64(dupesHashUpd, 2, badIds[i]);
               const int urc = SQ.step(dupesHashUpd);
               if (urc==SQLITE_DONE)
                  dupesHashSkipped++;
               else if (urc==SQLITE_INTERRUPT)
               {
                  SQ.reset(dupesHashUpd);
                  dupesSetError(L"the hash generation was cancelled", dupesHashDB);
                  return -1;
               }
               else
                  dupesHashFailed++;
           }

           SQ.reset(dupesHashUpd);
        }

        if (ids.empty())
           return sawRow ? dupesHashStillMoving(cursorWas, wroteWas, skippedWas) : 0;

        const int count = (int)ids.size();
        std::vector<UINT64> out((size_t)count, 0);
        const int kind = dupesHashKind, stride = dupesHashPix, mode = dupesHashMode;
        UINT64 *outData = out.data();

        if (isPHash)
        {
           dupesParallelFor(count, [bytePix, outData, stride, mode](int i) {
               outData[i] = (UINT64)calcPHashAlgo(bytePix + (size_t)i * stride, 32, mode);
           }, count >= 64);
        }
        else
        {
           const int *pixData = pix;
           for ( int i = 0 ; i < count ; i++)
           {
               const int *p = pixData + (size_t)i * stride;
               if (kind==2)      outData[i] = dupesDHash(p);
               else if (kind==4) outData[i] = dupesWHash(p);
               else              outData[i] = dupesDHash2D(p);
           }
        }

        wchar_t hex[32];
        for ( int i = 0 ; i < count ; i++)
        {
            const int hlen = dupesHexHashLen(out[i], hex, 32);
            SQ.reset(dupesHashUpd);
            if (SQ.bind_text16!=NULL)
               SQ.bind_text16(dupesHashUpd, 1, hex, hlen * (int)sizeof(wchar_t), QPV_SQLITE_STATIC);

            if (SQ.bind_int64!=NULL)
               SQ.bind_int64(dupesHashUpd, 2, ids[i]);

            const int rc = SQ.step(dupesHashUpd);
            if (rc==SQLITE_DONE)
               dupesHashWritten++;
            else if (rc==SQLITE_INTERRUPT)
            {
               SQ.reset(dupesHashUpd);
               dupesSetError(L"the hash generation was cancelled", dupesHashDB);
               return -1;
            }
            else
               dupesHashFailed++;
        }

        SQ.reset(dupesHashUpd);
        return dupesHashStillMoving(cursorWas, wroteWas, skippedWas);
    }
    catch (...)
    {
        dupesHashCursor = cursorWas;
        if (dupesHashSel!=NULL) SQ.reset(dupesHashSel);
        if (dupesHashUpd!=NULL) SQ.reset(dupesHashUpd);
        dupesSetError(L"the hash generation ran out of memory", NULL);
        return -1;
    }
}

DLL_API INT64 DLL_CALLCONV dupesHashWrittenCount() { return dupesHashWritten; }
DLL_API INT64 DLL_CALLCONV dupesHashFailedCount()  { return dupesHashFailed; }
DLL_API INT64 DLL_CALLCONV dupesHashSkippedCount() { return dupesHashSkipped; }

DLL_API int DLL_CALLCONV dupesHashHasKeyset() { return 1; }

DLL_API int DLL_CALLCONV dupesHashEnd() {
    if (SQ.ok)
    {
       if (dupesHashSel!=NULL) { SQ.finalize(dupesHashSel); dupesHashSel = NULL; }
       if (dupesHashUpd!=NULL) { SQ.finalize(dupesHashUpd); dupesHashUpd = NULL; }
    }

    dupesHashDB = NULL;
    std::vector<int>().swap(dupesHashPixBuf);
    std::vector<unsigned char>().swap(dupesHashByteBuf);
    return 1;
}
// qpv-dupes-query-end - sliced by tests/run-tests.sh; leave the marker in place.

// ---- the discrete cosine transform pHash is built on ----------------------------------
//
// The table and its two scale factors came out of qpv-main.h with the rest: nothing but
// calculateDCT() has ever read them. M_PI stayed behind, because the geometry and the
// colour code use it too.

const double div2sz = sqrt(2.0 / 32.0);      // used in dupesDCT8x16()
std::array<double, 1025>  DCTcoeffs;

double calcArrayAvgMedian(std::array<double, 64> givenArray, int modus) {
    const int n = (int)givenArray.size();
    if (modus==1) // median
    {
        std::nth_element(givenArray.begin(), givenArray.begin() + (n / 2), givenArray.end());
        if (n % 2 == 0)
        {
            const double lo = *std::max_element(givenArray.begin(), givenArray.begin() + (n / 2));
            return (lo + givenArray[n / 2]) / 2.0;
        }

        return givenArray[n / 2];
    }
    else
    {
        // All 64 entries are pure AC coefficients (u,v in 1..8), so average all 64.
        double thisSum = 0.0;
        for (int i = 0; i < n; i++)
            thisSum += givenArray[i];

        return thisSum / n;
    }
}

// Pre-scaled 8x16 even/odd symmetric 32-point DCT-II table for pure AC frequencies
// u in 1..8 (1 KB, L1-resident). Excluding u=0 (DC) and v=0 matches pHash.org / Meta PDQ:
// all 64 coefficients share the uniform orthonormal scale sqrt(2/32), bit 0 is no longer
// pinned to 1 by the positive DC term, and the hash is invariant to uniform brightness
// offsets and 1D lighting ramps.
struct alignas(16) DupesDCT8x16 {
    double odd[16][4];  // u = 1, 3, 5, 7
    double even[16][4]; // u = 2, 4, 6, 8
};

static const DupesDCT8x16& dupesDCT8x16() {
    static const DupesDCT8x16 table = []() {
        DupesDCT8x16 t = {};
        for (int j = 0; j < 16; j++)
        {
            const double angle = M_PI * (j + 0.5) / 32.0;
            for (int k = 0; k < 4; k++)
            {
                const int uo = k * 2 + 1;   // 1, 3, 5, 7
                const int ue = k * 2 + 2;   // 2, 4, 6, 8
                t.odd[j][k]  = div2sz * cos(uo * angle);
                t.even[j][k] = div2sz * cos(ue * angle);
            }
        }
        return t;
    }();
    return table;
}

DLL_API int DLL_CALLCONV calculateDCTcoeffs(int size) {
    if (size < 1 || size > 32)
       return 0;

    int thisIndex = 0;
    for (int i = 0; i < size; i++)
    {
        for (int j = 0; j < size; j++)
        {
            thisIndex++;
            DCTcoeffs[thisIndex] = cos(i * M_PI * (j + 0.5) / size);
        }
    }

    if (size == 32)
       (void)dupesDCT8x16();

    return 1;
}

// Computes the 8x8 pure-AC 2D DCT-II block F(u, v) for u, v in 1..8 from a 32x32 byte image.
// fpexels[i * 8 + j] stores F(u = i + 1, v = j + 1).
static void dupesDCTBlock18(const unsigned char *givenArray, std::array<double, 64> &fpexels) {
    const DupesDCT8x16 &T = dupesDCT8x16();
    alignas(16) double rows[32][8];

    // Pass 1: 32 rows x 8 horizontal AC frequencies u=1..8 (even/odd symmetry + SSE2)
    for (int y = 0; y < 32; y++)
    {
        const unsigned char *src = givenArray + y * 32;
        int rowSum = 0;
        for (int x = 0; x < 32; x++)
            rowSum += (int)src[x];
        // Subtracting twice the exact row mean (rowSum / 16.0, exact in IEEE-754) cancels
        // identically against even cosines u=2,4,6,8, eliminates 1e-15 dust on constant rows
        // (black/white/flat images hash cleanly to 0), and preserves DCT(255 - I) == -DCT(I)
        // bit-for-bit in IEEE-754.
        const double mean2 = (double)rowSum * 0.0625;
        __m128d o13 = _mm_setzero_pd();
        __m128d o57 = _mm_setzero_pd();
        __m128d e24 = _mm_setzero_pd();
        __m128d e68 = _mm_setzero_pd();
        for (int j = 0; j < 16; j++)
        {
            const int a = (int)src[j];
            const int b = (int)src[31 - j];
            const __m128d vo = _mm_set1_pd((double)(a - b));
            const __m128d ve = _mm_set1_pd((double)(a + b) - mean2);
            o13 = _mm_add_pd(o13, _mm_mul_pd(vo, _mm_load_pd(T.odd[j]  + 0)));
            o57 = _mm_add_pd(o57, _mm_mul_pd(vo, _mm_load_pd(T.odd[j]  + 2)));
            e24 = _mm_add_pd(e24, _mm_mul_pd(ve, _mm_load_pd(T.even[j] + 0)));
            e68 = _mm_add_pd(e68, _mm_mul_pd(ve, _mm_load_pd(T.even[j] + 2)));
        }
        double *dst = rows[y];
        _mm_store_pd(dst + 0, _mm_unpacklo_pd(o13, e24));
        _mm_store_pd(dst + 2, _mm_unpackhi_pd(o13, e24));
        _mm_store_pd(dst + 4, _mm_unpacklo_pd(o57, e68));
        _mm_store_pd(dst + 6, _mm_unpackhi_pd(o57, e68));
    }

    // Pass 2: 8 columns x 8 vertical AC frequencies v=1..8 -> 8x8 AC DCT block (1..8, 1..8)
    for (int u = 0; u < 8; u++)
    {
        __m128d o13 = _mm_setzero_pd();
        __m128d o57 = _mm_setzero_pd();
        __m128d e24 = _mm_setzero_pd();
        __m128d e68 = _mm_setzero_pd();
        for (int j = 0; j < 16; j++)
        {
            const double a = rows[j][u];
            const double b = rows[31 - j][u];
            const __m128d vo = _mm_set1_pd(a - b);
            const __m128d ve = _mm_set1_pd(a + b);
            o13 = _mm_add_pd(o13, _mm_mul_pd(vo, _mm_load_pd(T.odd[j]  + 0)));
            o57 = _mm_add_pd(o57, _mm_mul_pd(vo, _mm_load_pd(T.odd[j]  + 2)));
            e24 = _mm_add_pd(e24, _mm_mul_pd(ve, _mm_load_pd(T.even[j] + 0)));
            e68 = _mm_add_pd(e68, _mm_mul_pd(ve, _mm_load_pd(T.even[j] + 2)));
        }
        double *dst = fpexels.data() + u * 8;
        _mm_storeu_pd(dst + 0, _mm_unpacklo_pd(o13, e24));
        _mm_storeu_pd(dst + 2, _mm_unpackhi_pd(o13, e24));
        _mm_storeu_pd(dst + 4, _mm_unpacklo_pd(o57, e68));
        _mm_storeu_pd(dst + 6, _mm_unpackhi_pd(o57, e68));
    }
}

DLL_API INT64 DLL_CALLCONV calcPHashAlgo(unsigned char *givenArray, UINT size, int compareMethod) {
    if (givenArray == NULL || size != 32)
       return 0;

    std::array<double, 64> fpexels;
    dupesDCTBlock18(givenArray, fpexels);

    UINT64 hash = 0;
    const double compareTerm = calcArrayAvgMedian(fpexels, compareMethod);
    for (int x = 0; x < 64; x++)
    {
        if (fpexels[x] > compareTerm)
           hash |= (1ULL << x);
    }

    return (INT64)hash;
}

// Computes all 8 dihedral (D4) pHashes from one 32x32 DCT block directly in frequency space:
//   outPos8[0] Id, [1] FlipX, [2] FlipY, [3] Rot180,
//   outPos8[4] Transpose, [5] Rot90 CW, [6] Rot270 CW, [7] Anti-transpose.
// Uses s(k) = (-1)^(k+1) and shares medians/means across transpose pairs (0,4), (1,6), (2,5), (3,7),
// so all 8 orientations cost 1 DCT + 4 threshold calls and match calcPHashAlgo(dupesTransform32())
// bit-for-bit. When outNeg8 is non-NULL, also produces all 8 colour-negative orientations
// (255 - I) from the same DCT and thresholds: because dupesDCTBlock18() is pure-AC and
// centered on 255, F(255 - I) == -F(I) and T(-F) == -T(F) bit-for-bit, so (-f > -t) == (f < t).
static void dupesPHashDihedralPosNeg(const unsigned char *givenArray, int compareMethod, UINT64 *outPos8, UINT64 *outNeg8) {
    std::array<double, 64> f0, f1, f2, f3;
    dupesDCTBlock18(givenArray, f0);

    for (int i = 0; i < 8; i++)
    {
        const double si = (i & 1) ? 1.0 : -1.0;
        for (int j = 0; j < 8; j++)
        {
            const double sj = (j & 1) ? 1.0 : -1.0;
            const double v = f0[i * 8 + j];
            f1[i * 8 + j] = si * v;         // FlipX:  G1[i,j] = s(i)*F[i,j]
            f2[i * 8 + j] = sj * v;         // FlipY:  G2[i,j] = s(j)*F[i,j]
            f3[i * 8 + j] = si * sj * v;    // Rot180: G3[i,j] = s(i)*s(j)*F[i,j]
        }
    }

    const double t0 = calcArrayAvgMedian(f0, compareMethod); // also T(Transpose)
    const double t1 = calcArrayAvgMedian(f1, compareMethod); // also T(Rot270 CW)
    const double t2 = calcArrayAvgMedian(f2, compareMethod); // also T(Rot90 CW)
    const double t3 = calcArrayAvgMedian(f3, compareMethod); // also T(Anti-transpose)

    UINT64 h0 = 0, h1 = 0, h2 = 0, h3 = 0, h4 = 0, h5 = 0, h6 = 0, h7 = 0;
    UINT64 n0 = 0, n1 = 0, n2 = 0, n3 = 0, n4 = 0, n5 = 0, n6 = 0, n7 = 0;
    for (int i = 0; i < 8; i++)
    {
        for (int j = 0; j < 8; j++)
        {
            const int idx  = i * 8 + j;
            const int tidx = j * 8 + i;
            const UINT64 bit = 1ULL << idx;
            if (f0[idx]  > t0) h0 |= bit;
            if (f1[idx]  > t1) h1 |= bit;
            if (f2[idx]  > t2) h2 |= bit;
            if (f3[idx]  > t3) h3 |= bit;
            if (f0[tidx] > t0) h4 |= bit;   // Transpose:      F[j,i]
            if (f2[tidx] > t2) h5 |= bit;   // Rot90 CW:       s(i)*F[j,i] == f2[j,i]
            if (f1[tidx] > t1) h6 |= bit;   // Rot270 CW:      s(j)*F[j,i] == f1[j,i]
            if (f3[tidx] > t3) h7 |= bit;   // Anti-transpose: s(i)*s(j)*F[j,i] == f3[j,i]
            if (outNeg8 != NULL)
            {
               if (f0[idx]  < t0) n0 |= bit;
               if (f1[idx]  < t1) n1 |= bit;
               if (f2[idx]  < t2) n2 |= bit;
               if (f3[idx]  < t3) n3 |= bit;
               if (f0[tidx] < t0) n4 |= bit;
               if (f2[tidx] < t2) n5 |= bit;
               if (f1[tidx] < t1) n6 |= bit;
               if (f3[tidx] < t3) n7 |= bit;
            }
        }
    }

    outPos8[0] = h0; outPos8[1] = h1; outPos8[2] = h2; outPos8[3] = h3;
    outPos8[4] = h4; outPos8[5] = h5; outPos8[6] = h6; outPos8[7] = h7;
    if (outNeg8 != NULL)
    {
       outNeg8[0] = n0; outNeg8[1] = n1; outNeg8[2] = n2; outNeg8[3] = n3;
       outNeg8[4] = n4; outNeg8[5] = n5; outNeg8[6] = n6; outNeg8[7] = n7;
    }
}

DLL_API int DLL_CALLCONV calcPHashDihedral(const unsigned char *givenArray, UINT size, int compareMethod, UINT64 *out8) {
    if (givenArray == NULL || size != 32 || out8 == NULL)
       return 0;

    dupesPHashDihedralPosNeg(givenArray, compareMethod, out8, NULL);
    return 1;
}
// qpv-dct-block-end - tests/run-tests.sh slices calcArrayAvgMedian .. calcPHashAlgo out
// of here for the hash oracle. Leave the marker in place.

#endif // QPV_DUPES_SEARCH_H

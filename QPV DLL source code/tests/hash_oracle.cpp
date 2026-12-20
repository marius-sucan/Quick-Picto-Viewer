// Oracle for the perceptual hashes: the SHIPPED dupesDHash/dupesPHash/dupesWHash/dupesDHash2D
// and the fingerprint decode that feeds them, text-sliced out of dupes-search.h, against
// independent reference implementations.
//
//   processPixArrayChars: Ord(ch) - 161, then discretizeValue(v, level) = Round(v/L)*L
//   dHash:  72 values (9x8), every 9th skipped, a[i] < a[i+1], MSB first
//   pHash:  min(v, 255) into a byte (32x32), pure AC DCT-II (1..8 x 1..8), median/mean
//   wHash:  32x32 -> 8x8 Haar lowpass + 3-level Mallat 2D Haar DWT (63 AC > 0) + radial bit 0
//   d2Hash: 32x32 exact area-box 9x4 horizontal (32 MSB) + 4x9 vertical (32 LSB) gradients
//
// The byte is the subtle one: discretizeValue(255, 2) is 256, which a byte cannot hold.
// It is clamped to 255; wrapped to 0, white would hash as black.
//
// written by Marius Șucan with Claude Opus 5

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <emmintrin.h>
#include <windows.h>             // tests/shim/windows.h, via -Ishim

#define DLL_API extern "C"
#define DLL_CALLCONV
#define QPV_FORCEINLINE inline __attribute__((always_inline))

__attribute__((unused)) static void fnOutputDebug(std::string) {}
#define QPV_DBG(...) fnOutputDebug(__VA_ARGS__)

#include "../lib/sqlite-dynamic.h"
#include "header_extract.h"

// The DCT table and its two scale factors live in dupes-search.h outside the sliced region;
// copied here rather than sliced because they are three literal declarations, and the
// oracle's whole point is that everything with logic in it comes from the real source.
const double div2sz = sqrt(2.0 / 32.0);
std::array<double, 1025> DCTcoeffs;

#include "dct_extract.cpp"       // calculateDCT + calcPHashAlgo, verbatim
#include "block_extract.cpp"
#include "query_extract.cpp"

// ---- the reference ---------------------------------------------------------------

static double ahkRound(double x) { return (x >= 0.0) ? std::floor(x + 0.5) : std::ceil(x - 0.5); }
static int refDiscretize(int v, int level) {
    return (level != 1) ? (int)(ahkRound((double)v / level) * level) : v;
}

// processPixArrayChars(Row[2])
static std::vector<int> refDecode(const std::vector<wchar_t> &rec, int level) {
    std::vector<int> out;
    out.reserve(rec.size());
    for (size_t i = 0; i < rec.size(); i++)
        out.push_back(refDiscretize((int)rec[i] - 161, level));
    return out;
}

// the dHash loop in generateSQLimageFingerPrintHash(), building a binary string
static std::string refDHashBits(const std::vector<int> &a) {
    std::string bits;
    int thisIndex = 0;
    for (int i = 1; i <= 72; i++) {
        thisIndex++;
        if (thisIndex == 9) { thisIndex = 0; continue; }
        bits += (a[i - 1] < a[i]) ? '1' : '0';
    }
    return bits;
}

// Independent double-precision reference for 2D Haar wHash (32x32 -> 8x8 -> 3-level DWT + radial)
// Packed LSB-first matching pHash: bit 0 = (radial > 0), bit (r*8 + c) = (g[r][c] > 0).
static UINT64 refWHash(const std::vector<int> &a) {
    // 5-level Haar starting from 32x32: first two levels average 2x2 -> 16x16 -> 8x8
    double g[32][32];
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++)
            g[y][x] = (double)a[y * 32 + x];

    for (int sz = 32; sz >= 16; sz >>= 1) {
        const int half = sz >> 1;
        double nxt[32][32] = {};
        for (int r = 0; r < half; r++)
            for (int c = 0; c < half; c++)
                nxt[r][c] = 0.25 * (g[2*r][2*c] + g[2*r][2*c+1] + g[2*r+1][2*c] + g[2*r+1][2*c+1]);
        for (int r = 0; r < half; r++)
            for (int c = 0; c < half; c++)
                g[r][c] = nxt[r][c];
    }

    double innerMean = 0.0, outerMean = 0.0;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (r >= 2 && r <= 5 && c >= 2 && c <= 5) innerMean += g[r][c];
            else outerMean += g[r][c];
    innerMean /= 16.0;
    outerMean /= 48.0;

    // 3-level orthonormal 2D Haar on 8x8 (sqrt(2) scale preserves signs identically)
    const double invSqrt2 = 1.0 / std::sqrt(2.0);
    for (int sz = 8; sz >= 2; sz >>= 1) {
        const int half = sz >> 1;
        double tmp[8];
        for (int r = 0; r < sz; r++) {
            for (int i = 0; i < half; i++) {
                tmp[i]        = (g[r][2*i] + g[r][2*i+1]) * invSqrt2;
                tmp[half + i] = (g[r][2*i] - g[r][2*i+1]) * invSqrt2;
            }
            for (int c = 0; c < sz; c++) g[r][c] = tmp[c];
        }
        for (int c = 0; c < sz; c++) {
            for (int i = 0; i < half; i++) {
                tmp[i]        = (g[2*i][c] + g[2*i+1][c]) * invSqrt2;
                tmp[half + i] = (g[2*i][c] - g[2*i+1][c]) * invSqrt2;
            }
            for (int r = 0; r < sz; r++) g[r][c] = tmp[r];
        }
    }

    UINT64 h = (innerMean - outerMean > 1e-12) ? 1ULL : 0ULL;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if ((r != 0 || c != 0) && g[r][c] > 1e-12)
                h |= (1ULL << (r * 8 + c));
    return h;
}

// Independent continuous area-integral reference for 2D Double-Gradient (9x4 + 4x9 from 32x32)
static std::string refDHash2DBits(const std::vector<int> &a) {
    auto boxMean = [&](double x0, double x1, double y0, double y1) {
        double sum = 0.0, area = 0.0;
        for (int y = 0; y < 32; y++) {
            const double oy = std::min(y1, (double)(y + 1)) - std::max(y0, (double)y);
            if (oy <= 0.0) continue;
            for (int x = 0; x < 32; x++) {
                const double ox = std::min(x1, (double)(x + 1)) - std::max(x0, (double)x);
                if (ox <= 0.0) continue;
                sum  += (double)a[y * 32 + x] * ox * oy;
                area += ox * oy;
            }
        }
        return sum / area;
    };
    double hgrid[4][9], vgrid[9][4];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 9; c++)
            hgrid[r][c] = boxMean(c * 32.0 / 9.0, (c + 1) * 32.0 / 9.0, r * 8.0, (r + 1) * 8.0);
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 4; c++)
            vgrid[r][c] = boxMean(c * 8.0, (c + 1) * 8.0, r * 32.0 / 9.0, (r + 1) * 32.0 / 9.0);

    std::string bits;
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 8; c++)
            bits += (hgrid[r][c + 1] - hgrid[r][c] > 1e-12) ? '1' : '0';
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 4; c++)
            bits += (vgrid[r + 1][c] - vgrid[r][c] > 1e-12) ? '1' : '0';
    return bits;
}

// ConvertBase(2,16,bits): _wcstoui64 base 2, then _i64tow base 16 (lowercase, unsigned)
static std::string refBinToHex(const std::string &bits) {
    unsigned long long v = 0;
    for (size_t i = 0; i < bits.size(); i++) v = (v << 1) | (unsigned)(bits[i] == '1');
    char b[32]; snprintf(b, sizeof(b), "%llx", v); return b;
}
static std::string refIntToHex(unsigned long long v) {
    char b[32]; snprintf(b, sizeof(b), "%llx", v); return b;
}

// Independent naive 2D DCT-II reference over pure AC frequencies u,v in 1..8.
// Uses direct 32-point sums (no symmetry folding, no SSE2, no dupesDCT8x16 table) so
// any mistake in frequency indexing, lane unpacking, or mean/median thresholding is caught.
static UINT64 refNaivePHash(const unsigned char *img, int mode) {
    double rows[32][8];
    for (int y = 0; y < 32; y++)
        for (int u = 1; u <= 8; u++) {
            double s = 0.0;
            for (int x = 0; x < 32; x++)
                s += (double)img[y * 32 + x] * std::cos(u * M_PI * (x + 0.5) / 32.0);
            rows[y][u - 1] = div2sz * s;
        }
    std::array<double, 64> ac;
    for (int u = 0; u < 8; u++)
        for (int v = 1; v <= 8; v++) {
            double s = 0.0;
            for (int y = 0; y < 32; y++)
                s += rows[y][u] * std::cos(v * M_PI * (y + 0.5) / 32.0);
            ac[u * 8 + (v - 1)] = div2sz * s;
        }
    double thr = 0.0;
    if (mode == 1) {
        std::array<double, 64> tmp = ac;
        std::sort(tmp.begin(), tmp.end());
        thr = (tmp[31] + tmp[32]) / 2.0;
    } else {
        for (int i = 0; i < 64; i++) thr += ac[i];
        thr /= 64.0;
    }
    UINT64 h = 0;
    for (int i = 0; i < 64; i++)
        if (ac[i] > thr) h |= (1ULL << i);
    return h;
}

// calcDLLpHashAlgo(arrayChars, givenArray, mode)
static std::string refPHash(const std::vector<int> &a, int mode) {
    if (a.size() != 1024) return "";
    unsigned char buf[1024];
    for (int i = 0; i < 1024; i++) buf[i] = (unsigned char)((a[i] > 255) ? 255 : a[i]);
    const long long r = calcPHashAlgo(buf, 32, mode);
    return refIntToHex((unsigned long long)r);
}

// what the shipped code produces, through dupesHexHash()
static std::string shippedHex(UINT64 v) {
    wchar_t hex[32];
    dupesHexHash(v, hex, 32);
    std::string s;
    for (int i = 0; hex[i]; i++) s += (char)hex[i];
    return s;
}

// ---- driver ----------------------------------------------------------------------

static int failures = 0;
static void check(bool ok, const char *what) {
    printf("    %-62s %s\n", what, ok ? "ok" : "FAILED");
    if (!ok) failures++;
}

static UINT64 rngState = 1;
static void rngSeed(UINT64 s) { rngState = s ? s : 1; }
static UINT64 rnd64() {
    rngState ^= rngState << 13; rngState ^= rngState >> 7; rngState ^= rngState << 17;
    return rngState;
}
static UINT rndBelow(UINT n) { return (UINT)(rnd64() % n); }

// A fingerprint as the database stores it: Chr(gray + 161) per pixel.
static std::vector<wchar_t> makeRecord(int n, int kind) {
    std::vector<wchar_t> rec((size_t)n);
    for (int i = 0; i < n; i++) {
        int v;
        switch (kind) {
        case 0: v = (int)rndBelow(256); break;                 // uniform
        case 1: v = 128 + (int)rndBelow(5) - 2; break;         // near-flat, makes ties
        case 2: v = (rndBelow(2) ? 255 : 0); break;            // extremes
        case 3: v = (int)rndBelow(6); break;                   // dark
        case 4: v = 250 + (int)rndBelow(6); break;             // bright, hits the 256 case
        default: v = (i * 37) % 256; break;                    // a gradient
        }
        if (v < 0) v = 0; else if (v > 255) v = 255;
        rec[i] = (wchar_t)(v + 161);
    }
    return rec;
}

// the decode the shipped dupesHashStep() performs, extracted so it can be compared alone
static std::vector<int> shippedDecode(const std::vector<wchar_t> &rec, int level) {
    std::vector<int> out;
    out.reserve(rec.size());
    for (size_t i = 0; i < rec.size(); i++) {
        int v = (int)rec[i] - 161;
        if (v < 0) v = 0; else if (v > 255) v = 255;
        out.push_back(dupesDiscretize(v, level));
    }
    return out;
}

int main() {
    // S4 regressions: must run BEFORE calculateDCTcoeffs(32) is ever called
    {
        unsigned char sample[1024];
        for (int i = 0; i < 1024; i++)
            sample[i] = (unsigned char)((i * 37 + (i / 32) * 13) & 0xFF);

        check(calcPHashAlgo(NULL, 32, 1) == 0, "S4: calcPHashAlgo(NULL, 32, 1) returns 0 safely");
        const INT64 beforeInit = calcPHashAlgo(sample, 32, 1);
        check(beforeInit != 0, "S4: calcPHashAlgo works before calculateDCTcoeffs(32)");

        check(calculateDCTcoeffs(8) == 1, "S4: calculateDCTcoeffs(8) succeeds");
        const INT64 afterSmall = calcPHashAlgo(sample, 32, 1);
        check(afterSmall == beforeInit, "S4: calculateDCTcoeffs(8) cannot corrupt 32x32 pHash");

        if (!calculateDCTcoeffs(32)) {
            printf("    calculateDCTcoeffs(32) failed\n");
            return 1;
        }
        const INT64 afterInit = calcPHashAlgo(sample, 32, 1);
        check(afterInit == beforeInit, "S4: pre-init pHash matches post-calculateDCTcoeffs(32) bit for bit");
    }

    long long cases = 0, badDecode = 0, badD = 0, badW = 0, badD2 = 0, badP = 0;
    for (int level = 1; level <= 9; level++) {
        for (int trial = 0; trial < 240; trial++) {
            rngSeed((UINT64)level * 7919 + trial * 104729 + 1);
            const int kind = trial % 6;

            const std::vector<wchar_t> small = makeRecord(72, kind);
            const std::vector<int> want = refDecode(small, level);
            const std::vector<int> got = shippedDecode(small, level);
            if (want != got) badDecode++;

            if (refBinToHex(refDHashBits(want)) != shippedHex(dupesDHash(got.data()))) badD++;

            const std::vector<wchar_t> big = makeRecord(1024, kind);
            const std::vector<int> wantB = refDecode(big, level);
            const std::vector<int> gotB = shippedDecode(big, level);
            if (wantB != gotB) badDecode++;
            if (refIntToHex(refWHash(wantB)) != shippedHex(dupesWHash(gotB.data()))) badW++;
            if (refBinToHex(refDHash2DBits(wantB)) != shippedHex(dupesDHash2D(gotB.data()))) badD2++;
            for (int mode = 0; mode <= 2; mode++) {
                if (refPHash(wantB, mode) != shippedHex(dupesPHash(gotB.data(), mode))) badP++;
                cases++;
            }
            cases += 3;
        }
    }

    char msg[160];
    snprintf(msg, sizeof(msg), "%lld hash cases across 9 compressor levels", cases);
    check(badDecode == 0, "the fingerprint decode matches processPixArrayChars()");
    check(badD == 0, "dHash matches, bit for bit");
    check(badW == 0, "wHash (Haar 32x32) matches independent float DWT reference, bit for bit");
    check(badD2 == 0, "dHash 2D (32x32) matches independent continuous area-box reference, bit for bit");
    check(badP == 0, "pHash matches, in all three compare modes");
    check(cases > 5000, msg);

    // Semantic invariants for wHash and dHash 2D: brightness/contrast invariance, 64-bit
    // entropy across all 64 bit positions, and vertical gradient visibility for dHash 2D.
    {
        rngSeed(20260404ull);
        int badWInv = 0, badD2Inv = 0;
        int wBitOnes[64] = {}, d2BitOnes[64] = {};
        const int trials = 250;
        for (int t = 0; t < trials; t++) {
            int base[1024], bc[1024];
            for (int i = 0; i < 1024; i++) {
                const int v = 10 + (int)rndBelow(100);
                base[i] = v;
                bc[i]   = 2 * v + 35;
            }
            const UINT64 hw = dupesWHash(base), hd2 = dupesDHash2D(base);
            if (dupesWHash(bc) != hw) badWInv++;
            if (dupesDHash2D(bc) != hd2) badD2Inv++;
            for (int b = 0; b < 64; b++) {
                if ((hw >> b) & 1ULL)  wBitOnes[b]++;
                if ((hd2 >> b) & 1ULL) d2BitOnes[b]++;
            }
        }
        int badWEnt = 0, badD2Ent = 0;
        for (int b = 0; b < 64; b++) {
            if (wBitOnes[b]  < 75 || wBitOnes[b]  > 175) badWEnt++;
            if (d2BitOnes[b] < 75 || d2BitOnes[b] > 175) badD2Ent++;
        }
        // Pure vertical gradient: 1D dHash gets 0, dHash 2D must produce all 32 vertical bits
        int vgrad[1024], hgrad[1024];
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++) {
                vgrad[y * 32 + x] = y * 8;
                hgrad[y * 32 + x] = x * 8;
            }
        check(badWInv == 0,  "wHash is strictly invariant to linear brightness and contrast transforms");
        check(badD2Inv == 0, "dHash 2D is strictly invariant to linear brightness and contrast transforms");
        check(badWEnt == 0,  "all 64 bits of wHash (including radial bit 0) have balanced entropy");
        check(badD2Ent == 0, "all 64 bits of dHash 2D (32 H + 32 V) have balanced entropy");
        check(dupesDHash2D(vgrad) == 0x00000000FFFFFFFFULL && dupesDHash2D(hgrad) == 0xFFFFFFFF00000000ULL,
              "dHash 2D separates pure horizontal (MSB 32) and vertical (LSB 32) gradients");
    }

    // The 256 case: discretizeValue(255, 2) is 256, which a byte cannot hold.
    {
        std::vector<wchar_t> rec(1024, (wchar_t)(255 + 161));
        const std::vector<int> a = shippedDecode(rec, 2);
        check(a[0] == 256, "a discretised 255 at level 2 really is 256");
        check(refPHash(a, 1) == shippedHex(dupesPHash(a.data(), 1)),
              "... and both sides clamp it to 255 on the way into calcPHashAlgo");

        // 2D quadrant checkerboard (white vs black): wrapped, the white quadrants would
        // turn black and the image flat (hash 0), so every level that overflows must hash
        // like level 1 with a non-zero AC signature.
        std::vector<wchar_t> quad(1024);
        unsigned char raw[1024];
        for (int i = 0; i < 1024; i++) {
            raw[i] = (((i % 32) < 16) != ((i / 32) < 16)) ? 255 : 0;
            quad[i] = (wchar_t)(raw[i] + 161);
        }
        const UINT64 plain = (UINT64)calcPHashAlgo(raw, 32, 1);
        int whiteKept = 0;
        for (int level = 2; level <= 8; level += 2) {
            const std::vector<int> d = shippedDecode(quad, level);
            if (dupesPHash(d.data(), 1) == plain) whiteKept++;
        }
        check(plain != 0 && whiteKept == 4, "white stays white in pHash at levels 2, 4, 6 and 8");
    }

    // Independent 2D DCT-II (1..8 x 1..8) AC oracle: verifies pure AC frequencies,
    // full-64 mean/median thresholding, brightness/1D-ramp invariance, and bit-0 entropy.
    {
        rngSeed(20261202ull);
        int badMed = 0, badMean = 0, badShift = 0, badRamp = 0, bit0Ones = 0;
        const int trials = 200;
        for (int t = 0; t < trials; t++) {
            unsigned char img[1024], shifted[1024], ramped[1024];
            for (int y = 0; y < 32; y++) {
                for (int x = 0; x < 32; x++) {
                    // Range [20..180] so +40 offset and +x+y ramp never clip [0..255]
                    const int v = 20 + (int)rndBelow(161);
                    img[y * 32 + x]     = (unsigned char)v;
                    shifted[y * 32 + x] = (unsigned char)(v + 40);
                    ramped[y * 32 + x]  = (unsigned char)(v + x + y);
                }
            }
            const UINT64 gotMed  = (UINT64)calcPHashAlgo(img, 32, 1);
            const UINT64 gotMean = (UINT64)calcPHashAlgo(img, 32, 2);
            if (gotMed  != refNaivePHash(img, 1)) badMed++;
            if (gotMean != refNaivePHash(img, 2)) badMean++;
            if ((UINT64)calcPHashAlgo(shifted, 32, 1) != gotMed ||
                (UINT64)calcPHashAlgo(shifted, 32, 2) != gotMean)
                badShift++;
            if ((UINT64)calcPHashAlgo(ramped, 32, 1) != gotMed ||
                (UINT64)calcPHashAlgo(ramped, 32, 2) != gotMean)
                badRamp++;
            if (gotMed & 1ULL) bit0Ones++;
        }
        check(badMed == 0, "pHash median matches independent naive 2D DCT-II (1..8 x 1..8)");
        check(badMean == 0, "pHash mean matches independent naive 2D DCT-II (1..8 x 1..8)");
        check(badShift == 0, "pHash is strictly invariant to constant brightness offsets");
        check(badRamp == 0, "pHash is strictly invariant to 1D horizontal/vertical ramps");
        check(bit0Ones >= 60 && bit0Ones <= 140, "pHash bit 0 has balanced entropy (DC is not pinned to 1)");
    }

    // 8-way dihedral DCT pHash oracle: calcPHashDihedral() and single-DCT
    // dupesPHashDihedralPosNeg() must match calcPHashAlgo() run on each spatially
    // transformed 32x32 image and its colour negative (255 - img), bit for bit,
    // including symmetric and constant images, in both median and mean modes.
    {
        rngSeed(3141592653ull);
        int badDihMed = 0, badDihMean = 0, badNegMed = 0, badNegMean = 0;
        for (int t = 0; t < 160; t++) {
            unsigned char img[1024], neg[1024], tr[1024], ntr[1024];
            if (t == 150) {
                memset(img, 100, 1024); // uniform constant
            } else if (t == 151) {
                memset(img, 0, 1024);   // pure black
            } else if (t == 152) {
                memset(img, 255, 1024); // pure white
            } else if (t >= 153) {
                // mirror-symmetric pattern (zeros out odd frequencies exactly)
                for (int y = 0; y < 32; y++)
                    for (int x = 0; x < 16; x++) {
                        const unsigned char v = (unsigned char)rndBelow(256);
                        img[y * 32 + x] = v;
                        img[y * 32 + (31 - x)] = v;
                    }
            } else {
                for (int i = 0; i < 1024; i++)
                    img[i] = (unsigned char)rndBelow(256);
            }
            for (int i = 0; i < 1024; i++) neg[i] = (unsigned char)(255 - img[i]);

            UINT64 med8[8] = {}, mean8[8] = {}, nmed8[8] = {}, nmean8[8] = {};
            dupesPHashDihedralPosNeg(img, 1, med8, nmed8);
            dupesPHashDihedralPosNeg(img, 2, mean8, nmean8);
            UINT64 chk8[8] = {};
            if (calcPHashDihedral(img, 32, 1, chk8) != 1 || memcmp(chk8, med8, sizeof(med8)) != 0)
                badDihMed++;
            for (int o = 0; o < 8; o++) {
                dupesTransform32(img, tr, o);
                dupesTransform32(neg, ntr, o);
                if (med8[o]   != (UINT64)calcPHashAlgo(tr, 32, 1))  badDihMed++;
                if (mean8[o]  != (UINT64)calcPHashAlgo(tr, 32, 2))  badDihMean++;
                if (nmed8[o]  != (UINT64)calcPHashAlgo(ntr, 32, 1)) badNegMed++;
                if (nmean8[o] != (UINT64)calcPHashAlgo(ntr, 32, 2)) badNegMean++;
            }
        }
        check(calcPHashDihedral(NULL, 32, 1, NULL) == 0, "calcPHashDihedral rejects NULL arguments safely");
        check(badDihMed == 0,  "calcPHashDihedral matches spatial D4 transforms bit-for-bit (median)");
        check(badDihMean == 0, "calcPHashDihedral matches spatial D4 transforms bit-for-bit (mean)");
        check(badNegMed == 0 && badNegMean == 0,
              "single-DCT dupesPHashDihedralPosNeg matches 255-I bit-for-bit (median & mean)");
    }

    // PDQ-calibrated gradient quality score (0..100) on 32x32 fingerprints.
    {
        unsigned char flat[1024], noisyFlat[1024], ramp[1024], check2[1024], rich[1024], tr[1024], inv[1024];
        memset(flat, 128, 1024);
        rngSeed(77777ull);
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                const int idx = y * 32 + x;
                noisyFlat[idx] = (unsigned char)(128 + ((int)rndBelow(5) - 2)); // +/-2 dead-zoned noise
                ramp[idx]      = (unsigned char)(x * 8);                        // smooth linear ramp
                check2[idx]    = (((x >> 1) ^ (y >> 1)) & 1) ? 255 : 0;         // 2x2 high-contrast checker
                rich[idx]      = (unsigned char)rndBelow(256);
                inv[idx]       = (unsigned char)(255 - rich[idx]);
            }
        }
        check(dupesCalcGradientQuality(NULL, 1024) == -1 && dupesCalcGradientQuality(flat, 72) == -1,
              "dupesCalcGradientQuality rejects NULL or wrong size");
        check(dupesCalcGradientQuality(flat, 1024) == 0, "flat image scores gradient quality 0");
        check(dupesCalcGradientQuality(noisyFlat, 1024) == 0, "flat image with +/-2 noise dead-zones to quality 0");
        const int qRamp = dupesCalcGradientQuality(ramp, 1024);
        check(qRamp >= 10 && qRamp <= 25, "smooth linear ramp scores low quality (~16)");
        check(dupesCalcGradientQuality(check2, 1024) == 100, "high-contrast 2x2 checkerboard scores quality 100");
        const int qRich = dupesCalcGradientQuality(rich, 1024);
        int badSym = 0;
        for (int o = 0; o < 8; o++) {
            dupesTransform32(rich, tr, o);
            if (dupesCalcGradientQuality(tr, 1024) != qRich) badSym++;
        }
        check(qRich >= 50 && badSym == 0, "gradient quality is strictly invariant across all 8 dihedral transforms");
        check(dupesCalcGradientQuality(inv, 1024) == qRich, "gradient quality is strictly invariant under colour inversion");
    }

    // The hex format: ConvertBase produces lowercase, unsigned, no padding, and "0" for 0.
    check(shippedHex(0) == "0", "a zero hash is stored as \"0\", not as an empty string");
    check(shippedHex(0xFFFFFFFFFFFFFFFFull) == "ffffffffffffffff", "the top bit does not become a minus sign");
    check(shippedHex(0x1Aull) == "1a", "lowercase, unpadded");

    printf("\n  %s\n", failures ? "HASH ORACLE FAILED" : "hash oracle passed");
    return failures ? 1 : 0;
}

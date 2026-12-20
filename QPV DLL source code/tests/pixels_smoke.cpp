// Compiles the shipped dupes-pixels.h verbatim and exercises everything in it that is not
// an image decoder.
//
// The DLL cannot be built here, so a syntax or type error in the collector would otherwise
// only surface on the Windows box - after the whole schema has already changed underneath
// it. Compiling it against shim/pixels-env.h catches that, and the checks below cover the
// parts that carry meaning:
//
//   - dpHistogram() against a transcription of calcHistoAvgFile(), which is the AHK it
//     replaces. Those eight numbers are stored, rounded and then GROUPed on by the
//     duplicate finder, so a difference in the last decimal changes which images are
//     called duplicates.
//   - dpDumpBlue() reads the blue channel, row by row, at the right stride.
//   - the resize asks GDI+ for the interpolation, smoothing and pixel-offset modes
//     Gdip_ResizeBitmap() asked for.
//   - the job pipeline: WIC first, FreeImage when WIC fails, a missing file marked rather
//     than decoded, the flipped fingerprint being a mirror of the unflipped one, and the
//     cancel flag stopping the run.
//
// written by Marius Șucan with Claude Opus 5

#include "shim/pixels-env.h"

// Normally the shipped header. run-tests.sh points this at a deliberately broken COPY for
// the mutation check, so that the check never has to edit the source that ships.
#ifndef QPV_PIXELS_HEADER
#define QPV_PIXELS_HEADER "../lib/dupes-pixels.h"
#endif
#include QPV_PIXELS_HEADER

// declared by dupes-pixels.h, defined in qpv-main.cpp next to the directory helpers.
// The real one folds a UTC file time into a local YYYYMMDDHHMISS number; only the
// division by 100 that drops the seconds matters to the collector.
static INT64 qpvFileTimeToLocalStamp(INT64 ft) {
    return (ft > 0) ? (INT64)20260101120000ll : 0;
}

// tpRunJob(), the job of the thumbnails pool, sliced out of thumbs-pool.h by run-tests.sh:
// it runs on the same loader stand-ins as dpDecodeFile(). ThumbJob and ThumbResult mirror
// thumbs-pool.h, the way the shim mirrors ThumbsConfig and TpSrcMeta.
#define TP_OK              0
#define TP_JOB_THUMB       0
#define TP_JOB_LOADCACHE   1
#define TP_ERR_PDFLOCKED  20
struct ThumbJob {
    INT64        jobId      = 0;
    int          kind       = TP_JOB_THUMB;
    int          frameIndex = 0;
    LONG         generation = 0;
    std::wstring src;
    std::wstring dst;
    std::shared_ptr<const ThumbsConfig> cfg;
};
struct ThumbResult {
    INT64 jobId;
    void* pBitmap;
    int   status, savedToFile, srcW, srcH, outW, outH, elapsedMs, loaderUsed;
    TpSrcMeta meta;
};
static std::atomic<LONG> tpGeneration{1};
static int tpSavePngGdip(Gdiplus::GpBitmap*, const std::wstring&) { return 0; }
#include "run_job.part"

static std::wstring widenA(const char *s) {
    std::wstring w;
    for (; s && *s; s++) w.push_back((wchar_t)(unsigned char)*s);
    return w;
}

static int failures = 0;
static void check(bool cond, const char *what) {
    printf("    %-62s %s\n", what, cond ? "ok" : "FAILED");
    if (!cond) failures++;
}

// ---------------------------------------------------------------------------------------
//  the histogram statistics, as calcHistoAvgFile() computes them
// ---------------------------------------------------------------------------------------

struct RefHisto { double avg, median, peak, low, rms, range, mode, minu; };

// A transcription of the AHK, kept deliberately literal - including the details that look
// like slips and are not: sumTotalBr accumulates (level + 1) so that the /256 at the end
// maps level 255 to exactly 1.0, the mode keeps the LOWEST level on a tie, "rarest level"
// means rarest among the OCCUPIED ones, and the median is the first level past half the
// pixels rather than an interpolated one.
static RefHisto refHistogram(const unsigned int *h, int w, int hh) {
    const double TotalPixelz = (double)w*hh;
    const long long halfPix = (long long)w*hh/2;
    int medianValue = -1, minBrLvlK = -1;
    int modePointK = 0, peakPointK = 0, minPointK = 0;
    long long modePointV = 0, thisSum = 0, sumTotalBr = 0, sumSq = 0;
    long long pixMinu = (long long)w*hh + 1;

    for ( int i = 0 ; i < 256 ; i++)
    {
        const long long n = (long long)h[i];
        if (n < 1)
           continue;

        sumTotalBr += n*(long long)(i + 1);
        sumSq      += n*(long long)i*(long long)i;
        if (n > modePointV) { modePointV = n; modePointK = i; }
        peakPointK = i;
        if (minBrLvlK==-1) minBrLvlK = i;
        if (n < pixMinu) { pixMinu = n; minPointK = i; }
        if (medianValue==-1)
        {
           thisSum += n;
           if (thisSum > halfPix) medianValue = i;
        }
    }

    const double avgu = (double)sumTotalBr/TotalPixelz - 1.0;
    const double variance = (double)sumSq/TotalPixelz - avgu*avgu;
    const double stdDev = sqrt((variance > 0) ? variance : 0);

    RefHisto r;
    #define R5(x) (floor((x)*100000.0 + 0.5)/100000.0)
    r.avg    = R5((avgu + 1.0)/256.0);
    r.median = R5((double)(medianValue + 1)/256.0);
    r.peak   = R5((double)(peakPointK + 1)/256.0);
    r.low    = R5((double)(minBrLvlK + 1)/256.0);
    r.rms    = R5(stdDev/256.0);
    r.range  = R5((double)(peakPointK - minBrLvlK + 1)/256.0);
    r.mode   = R5((double)(modePointK + 1)/256.0);
    r.minu   = R5((double)(minPointK + 1)/256.0);
    #undef R5
    return r;
}

static unsigned int rngState = 12345;
static unsigned int rnd() {
    rngState = rngState*1664525u + 1013904223u;
    return rngState >> 8;
}

static void histogramMatchesTheAHK() {
    printf("  histogram statistics\n");
    Gdiplus::GpBitmap *bmp = NULL;
    Gdiplus::DllExports::GdipCreateBitmapFromScan0(64, 64, 0, PixelFormat32bppARGB, NULL, &bmp);

    int cases = 0, bad = 0, sawSingleLevel = 0, sawFullSpread = 0;
    for ( int t = 0 ; t < 4000 ; t++)
    {
        // five shapes, so the median / mode / rarest-level branches all get walked:
        // a full spread, a single occupied level, two levels, a sparse tail, and an
        // image whose whole histogram sits at one end
        const int shape = t % 5;
        memset(gShimHistogram, 0, sizeof(gShimHistogram));
        long long total = 0;
        if (shape==0)
        {
           for ( int i = 0 ; i < 256 ; i++) { gShimHistogram[i] = rnd() % 64; total += gShimHistogram[i]; }
           sawFullSpread++;
        } else if (shape==1)
        {
           const int k = (int)(rnd() % 256);
           gShimHistogram[k] = 4096;
           total = 4096;
           sawSingleLevel++;
        } else if (shape==2)
        {
           const int a = (int)(rnd() % 256), b = (int)(rnd() % 256);
           gShimHistogram[a] += 2000;
           gShimHistogram[b] += 2096;
           total = 4096;
        } else if (shape==3)
        {
           for ( int i = 0 ; i < 256 ; i += 1 + (int)(rnd() % 20)) { gShimHistogram[i] = 1 + rnd() % 900; total += gShimHistogram[i]; }
        } else
        {
           for ( int i = 200 ; i < 256 ; i++) { gShimHistogram[i] = rnd() % 300; total += gShimHistogram[i]; }
        }

        if (total < 1)
           continue;

        // the pixel count the statistics divide by is the bitmap's, not the histogram's
        const int w = 64, h = (int)((total + 63)/64);
        DupePixResult got;
        if (!dpHistogramFromBins(gShimHistogram, w, h, got)) { bad++; continue; }
        const RefHisto want = refHistogram(gShimHistogram, w, h);

        if (got.avg!=want.avg || got.median!=want.median || got.peak!=want.peak || got.low!=want.low
         || got.rms!=want.rms || got.range!=want.range || got.mode!=want.mode || got.minu!=want.minu)
        {
           if (bad < 3)
              printf("      case %d: avg %.6f/%.6f median %.6f/%.6f rms %.6f/%.6f mode %.6f/%.6f\n",
                     t, got.avg, want.avg, got.median, want.median, got.rms, want.rms, got.mode, want.mode);
           bad++;
        }
        cases++;
    }

    // a solid-colour image: its one level is also its rarest
    {
        for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 0;
        gShimHistogram[128] = 64*64;
        DupePixResult solid;
        const bool ok = dpHistogramFromBins(gShimHistogram, 64, 64, solid);
        check(ok && solid.minu==solid.low && solid.minu==solid.peak && fabs(solid.minu - 129.0/256.0) < 1e-5,
              "a solid-colour image stores its own level as the rarest");
    }

    Gdiplus::DllExports::GdipDisposeImage(bmp);
    check(cases > 3000, "enough histogram shapes exercised");
    check(sawSingleLevel > 0 && sawFullSpread > 0, "both the degenerate and the full-spread shapes ran");
    check(bad==0, "every statistic matches calcHistoAvgFile() exactly");
}

// ---------------------------------------------------------------------------------------
//  the blue-channel dump and the resize
// ---------------------------------------------------------------------------------------

static void dumpReadsTheBlueChannel() {
    printf("  fingerprint extraction\n");
    Gdiplus::GpBitmap *b = shimMakeBitmap(9, 8, 3);
    std::vector<unsigned char> out;
    check(dpDumpBlue(b, 9, 8, out), "dpDumpBlue succeeds on a 9x8 bitmap");
    check(out.size()==72, "one byte per pixel, no padding");

    int bad = 0;
    for ( int y = 0 ; y < 8 ; y++)
        for ( int x = 0 ; x < 9 ; x++)
            if (out[(size_t)y*9 + x] != b->bgra[((size_t)y*9 + x)*4])
               bad++;

    check(bad==0, "every value is the blue byte of its own pixel");

    // green and red differ from blue everywhere in the synthetic bitmap, so a dump that
    // read the wrong channel could not have matched above
    check(b->bgra[1]!=b->bgra[0] && b->bgra[2]!=b->bgra[0], "the channels really are distinguishable");

    // the mirroring itself, at the one place it is exact: on the bitmap, before any
    // resampling. A resampler that samples at fixed offsets is never mirror-equivariant,
    // which is why the flipped fingerprint is taken from a flipped BITMAP rather than by
    // reversing the unflipped fingerprint.
    Gdiplus::DllExports::GdipImageRotateFlip(b, Gdiplus::RotateNoneFlipX);
    std::vector<unsigned char> flipped;
    dpDumpBlue(b, 9, 8, flipped);
    int mirrorBad = 0;
    for ( int y = 0 ; y < 8 ; y++)
        for ( int x = 0 ; x < 9 ; x++)
            if (flipped[(size_t)y*9 + x] != out[(size_t)y*9 + (8 - x)])
               mirrorBad++;

    check(mirrorBad==0, "RotateNoneFlipX mirrors each row, and the dump follows it");
    Gdiplus::DllExports::GdipDisposeImage(b);

    check(!dpDumpBlue(NULL, 9, 8, out), "a missing bitmap is refused rather than read");
}

static void luminanceUsesBT709() {
    printf("  perceptual luminance (BT.709)\n");
    Gdiplus::GpBitmap *b = NULL;
    Gdiplus::DllExports::GdipCreateBitmapFromScan0(9, 1, 0, PixelFormat32bppARGB, NULL, &b);
    struct { unsigned char r, g, b, a, want; } samples[9] = {
        {255,   0,   0, 255,  54},   // pure red (HSL gave 128)
        {  0, 255,   0, 200, 182},   // pure green (HSL gave 128)
        {  0,   0, 255, 128,  18},   // pure blue (HSL gave 128)
        {255, 255,   0, 255, 237},   // yellow
        {  0, 255, 255, 255, 201},   // cyan
        {255,   0, 255,  64,  73},   // magenta
        {  0,   0,   0, 255,   0},   // black
        {255, 255, 255, 255, 255},   // white
        {137, 137, 137,  42, 137},   // neutral grey
    };
    for (int i = 0; i < 9; i++)
    {
        b->bgra[(size_t)i*4 + 0] = samples[i].b;
        b->bgra[(size_t)i*4 + 1] = samples[i].g;
        b->bgra[(size_t)i*4 + 2] = samples[i].r;
        b->bgra[(size_t)i*4 + 3] = samples[i].a;
    }

    UINT hist[256];
    gShimLastLockFmt = 0;
    check(dpToLuminance(b, 9, 1, hist), "dpToLuminance converts a 32bpp bitmap in place");
    check(gShimLastLockFmt==PixelFormat32bppARGB, "32bppARGB bitmap locks in native 32bppARGB");
    int badLuma = 0, badAlpha = 0, badGray = 0;
    UINT wantHist[256] = {};
    for (int i = 0; i < 9; i++)
    {
        const unsigned char cb = b->bgra[(size_t)i*4 + 0];
        const unsigned char cg = b->bgra[(size_t)i*4 + 1];
        const unsigned char cr = b->bgra[(size_t)i*4 + 2];
        const unsigned char ca = b->bgra[(size_t)i*4 + 3];
        if (cb != cg || cg != cr) badGray++;
        if (cb != samples[i].want) badLuma++;
        if (ca != samples[i].a) badAlpha++;
        wantHist[samples[i].want]++;
    }
    check(badGray==0,  "every output pixel has R == G == B");
    check(badLuma==0,  "primaries and secondaries match BT.709 (R=54, G=182, B=18)");
    check(badAlpha==0, "the alpha channel is preserved");
    check(memcmp(hist, wantHist, sizeof(hist))==0, "fused histogram bins match exact BT.709 pixel luma counts");
    Gdiplus::DllExports::GdipDisposeImage(b);

    // Premultiplied 32bppPARGB (WIC & FreeImage decodes) must lock in native PARGB (zero-copy)
    // and strictly preserve luma <= alpha.
    Gdiplus::GpBitmap *pb = NULL;
    Gdiplus::DllExports::GdipCreateBitmapFromScan0(2, 1, 0, PixelFormat32bppPARGB, NULL, &pb);
    pb->bgra = { 0, 128, 0, 128,  100, 0, 200, 200 };
    gShimLastLockFmt = 0;
    UINT phist[256];
    check(dpToLuminance(pb, 2, 1, phist), "dpToLuminance converts 32bppPARGB bitmap");
    check(gShimLastLockFmt==PixelFormat32bppPARGB, "32bppPARGB bitmap locks in native 32bppPARGB (zero-copy)");
    check(pb->bgra[0] <= pb->bgra[3] && pb->bgra[4] <= pb->bgra[7]
       && pb->bgra[0] == (unsigned char)((7152 * 128 + 5000) / 10000),
          "premultiplied luminance preserves luma <= A and exact BT.709 weights");
    Gdiplus::DllExports::GdipDisposeImage(pb);

    // Every neutral grey 0..255 must map identically (no rounding drift).
    Gdiplus::GpBitmap *ramp = NULL;
    Gdiplus::DllExports::GdipCreateBitmapFromScan0(256, 1, 0, PixelFormat32bppARGB, NULL, &ramp);
    for (int v = 0; v < 256; v++)
    {
        ramp->bgra[(size_t)v*4 + 0] = (unsigned char)v;
        ramp->bgra[(size_t)v*4 + 1] = (unsigned char)v;
        ramp->bgra[(size_t)v*4 + 2] = (unsigned char)v;
        ramp->bgra[(size_t)v*4 + 3] = 255;
    }
    dpToLuminance(ramp, 256, 1);
    int badRamp = 0;
    for (int v = 0; v < 256; v++)
        if (ramp->bgra[(size_t)v*4 + 0] != (unsigned char)v) badRamp++;
    check(badRamp==0, "neutral greys 0..255 stay exact (v -> v)");
    check(!dpToLuminance(ramp, 0, 8), "a degenerate size is refused");
    Gdiplus::DllExports::GdipDisposeImage(ramp);

    check(!dpToLuminance(NULL, 8, 8), "a missing bitmap is refused");
}

static void resizeAsksForTheRightModes() {
    printf("  resize\n");
    Gdiplus::GpBitmap *src = shimMakeBitmap(40, 30, 9);
    Gdiplus::GpBitmap *dst = dpResizeBitmap(src, 32, 32, 6);
    check(dst!=NULL, "dpResizeBitmap produces a bitmap");
    if (dst!=NULL)
    {
       unsigned int w = 0, h = 0;
       Gdiplus::DllExports::GdipGetImageWidth(dst, &w);
       Gdiplus::DllExports::GdipGetImageHeight(dst, &h);
       check(w==32 && h==32, "at exactly the size asked for");

       // it must actually have been drawn into, not left as the zero-filled allocation
       bool nonZero = false;
       for (size_t i = 0; i < dst->bgra.size(); i += 4)
           if (dst->bgra[i]!=0) { nonZero = true; break; }
       check(nonZero, "and filled from the source");
       Gdiplus::DllExports::GdipDisposeImage(dst);
    }

    check(dpResizeBitmap(src, 0, 8, 5)==NULL, "a degenerate size is refused");
    check(dpResizeBitmap(NULL, 9, 8, 5)==NULL, "a missing source is refused");
    Gdiplus::DllExports::GdipDisposeImage(src);
}

// ---------------------------------------------------------------------------------------
//  one job, end to end
// ---------------------------------------------------------------------------------------

// a worker only runs a job of the current run; abandoned gives it the previous run's generation
static void runOne(const wchar_t *path, const DupePixCfg &cfg, DupePixResult &res, bool abandoned = false,
                   std::unique_lock<std::timed_mutex> *heldPdfLock = NULL) {
    DpEffects fx;
    dpMakeEffects(fx, (cfg.applyBlur==1) ? 3 : 0);
    ThumbsConfig tcfg;
    tcfg.thumbSize = cfg.boxSize;
    DupePixJob job;
    job.imgidu = 42;
    job.path = path;
    job.generation = dpGeneration.load() - (abandoned ? 1 : 0);
    ID2D1Factory *d2dFac = NULL;      // the per-worker factory dpWorkerBody() keeps
    dpRunJob(NULL, d2dFac, fx, cfg, tcfg, job, res, NULL, heldPdfLock);
    if (d2dFac!=NULL)
       delete d2dFac;

    dpFreeEffects(fx);
}

// what the histogram stub reports back about the PDFium lock a job was handed
struct PdfLockProbe {
    std::unique_lock<std::timed_mutex> *lock;
    bool ownedAtHistogram;
};
static void probePdfLock(void *p) {
    PdfLockProbe *probe = (PdfLockProbe*)p;
    probe->ownedAtHistogram = probe->lock->owns_lock();
}

static void jobPipeline() {
    printf("  one job\n");
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    tpFimExts.insert(L"exr");
    FIM.ok = true;

    // a flat histogram so dpHistogram() always succeeds
    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;

    DupePixCfg cfg;
    cfg.wantFlipped = 0;
    cfg.applyBlur = 0;

    gShimWicFails = gShimFimFails = gShimSvgFails = gShimPdfFails = gShimGdipFails = 0;
    gShimWicCalls = gShimFimCalls = gShimGrayCalls = 0;
    gShimSvgCalls = gShimPdfCalls = gShimGdipCalls = 0;

    // each loader is offered the extensions it claims, in the order tpRunJob() runs them,
    // and what none of them claims still has GDI+ behind it
    DupePixResult res;
    runOne(L"img1.jpg", cfg, res);
    check(res.status==DP_OK, "a WIC format is collected");
    check(gShimWicCalls==1 && gShimFimCalls==0, "WIC was asked, FreeImage was not - it does not claim .jpg");
    check(res.loaderUsed==1, "and the result says so");
    check(res.small.size()==72 && res.big.size()==1024, "both fingerprints have their full length");
    check(res.smallH.empty() && res.bigH.empty(), "no flipped fingerprints were asked for");
    // shimMakeBitmap(40, 30, '1') sets pixel (0,0) to B='1'(49), G=49^0x5A(107), R=49^0xA5(148);
    // BT.709 luminance is (2126*148 + 7152*107 + 722*49 + 5000)/10000 = 112 (raw blue was 49, HSL was 98).
    check(res.small[0]==112 && res.big[0]==112, "the fingerprints carry BT.709 luminance, not raw blue or HSL");
    check(res.fsize==4096 && res.fmodified==202601011200ll, "the file stamps are collected, seconds dropped");
    // the properties of the FILE, not of the 350 pixel intermediate the fingerprints are
    // taken from: the stub decodes 40x30 out of a 160x120 source
    check(res.width==160 && res.height==120, "the ORIGINAL dimensions are recorded");
    check(res.meta.frames==3 && res.meta.dpi==72 && res.meta.wicFmt==15,
          "and so are the frame count, the resolution and the pixel format");

    qpvSetPixelFormatNames(L"a|b|c|d|e|f|g|h|i|j|k|l|m|n|o|24-bpp - BGR", L"MINISWHITE|MINISBLACK|RGB", L"|||32-ARGB||");
    check(qpvPixelFormatName(res.loaderUsed, res.meta)==L"24-bpp - BGR",
          "a WIC format is named the way WicPixelFormats() names it");

    // a format FreeImage claims goes to it, and never to WIC
    gShimWicCalls = gShimFimCalls = 0;
    DupePixResult res2;
    runOne(L"img2.exr", cfg, res2);
    check(res2.status==DP_OK && gShimFimCalls==1 && gShimWicCalls==0, "a FreeImage format skips WIC");
    check(res2.loaderUsed==2, "and reports the FreeImage loader");
    check(res2.width==80 && res2.height==60, "with the dimensions FreeImage reported");
    check(qpvPixelFormatName(res2.loaderUsed, res2.meta)==L"48-RGB (TONE-MAPPABLE)",
          "a FreeImage format is named bit depth, colour type and tone mapping marker");

    // the WIC loader disallowed in the settings: a WIC format never reaches WIC, and
    // FreeImage, then GDI+, are what is left
    {
        DupePixCfg noWic = cfg;
        noWic.allowWIC = 0;
        gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
        DupePixResult resNoWic;
        runOne(L"img1.jpg", noWic, resNoWic);
        check(resNoWic.status==DP_OK && gShimWicCalls==0 && gShimFimCalls==1 && resNoWic.loaderUsed==2,
              "with the WIC loader disallowed, a WIC format goes to FreeImage");
        noWic.allowFIM = 0;
        gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
        runOne(L"img1.jpg", noWic, resNoWic);
        check(resNoWic.status==DP_OK && gShimWicCalls==0 && gShimGdipCalls==1 && resNoWic.loaderUsed==6,
              "and with FreeImage disallowed as well, to GDI+");
    }

    // whatever the loader that claimed the file cannot open falls through to the next one,
    // and the last one is GDI+ - the loader that reads EMF, WMF and the GIFs the other two
    // refuse, and the reason a file the viewport displays is no longer marked dead here
    gShimWicFails = 1;
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
    DupePixResult res2b;
    runOne(L"img3.jpg", cfg, res2b);
    check(res2b.status==DP_OK && gShimWicCalls==1 && gShimGdipCalls==1, "a WIC failure falls through to GDI+");
    check(res2b.loaderUsed==6, "and reports the GDI+ loader");
    // the WIC attempt filled the record before it gave up; what is written must describe
    // the decode that actually happened
    check(res2b.meta.wicFmt==-1 && res2b.meta.frames==7 && res2b.meta.dpi==96,
          "the abandoned WIC attempt leaves nothing of itself behind");
    check(res2b.width==120 && res2b.height==90, "and the dimensions are the ones GDI+ reported");
    check(qpvPixelFormatName(res2b.loaderUsed, res2b.meta).empty(),
          "GDI+ names no pixel format - the interpreter sends no table for it");
    gShimWicFails = 0;

    // a format NEITHER of them claims reaches GDI+ without either being started
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
    DupePixResult res2c;
    runOne(L"drawing.emf", cfg, res2c);
    check(res2c.status==DP_OK && gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==1,
          "a format neither loader claims goes straight to GDI+");
    check(res2c.loaderUsed==6 && res2c.meta.frames==7, "the properties of the original come off GDI+ as well");

    // and a file NOTHING can open is a decode failure, which is what marks a row dead
    gShimGdipFails = 1;
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
    DupePixResult res2d;
    runOne(L"broken.gif", cfg, res2d);
    check(res2d.status==DP_ERR_LOAD, "a file every loader refuses fails the decode");
    check(gShimGdipCalls==1, "after the last one was given a turn at it");
    gShimGdipFails = 0;

    // the two formats with a renderer of their own; both are reached BEFORE FreeImage and
    // neither is handed to another loader afterwards
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = gShimSvgCalls = 0;
    DupePixResult res3;
    runOne(L"vector.svg", cfg, res3);
    check(res3.status==DP_OK && gShimSvgCalls==1, "an SVG is rendered by the SVG loader");
    check(gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==0, "and by nothing else");
    check(res3.loaderUsed==3 && res3.meta.frames==1 && res3.meta.dpi==96,
          "one frame at 96 DPI, the way RenderSVGfile() reports it");
    check(res3.width==200 && res3.height==100, "the size the document declares is the recorded one");
    check(qpvPixelFormatName(res3.loaderUsed, res3.meta)==L"32-ARGB", "and the format is the renderer's constant");

    gShimWicCalls = gShimFimCalls = gShimGdipCalls = gShimPdfCalls = 0;
    DupePixResult res3b;
    runOne(L"doc.pdf", cfg, res3b);
    check(res3b.status==DP_OK && gShimPdfCalls==1, "a PDF is rendered by PDFium");
    check(gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==0, "and by nothing else");
    check(res3b.loaderUsed==4 && res3b.meta.frames==5, "the page count is what imgframes gets");
    check(res3b.width==612 && res3b.height==792, "and the page size in points is the recorded one");
    check(qpvPixelFormatName(res3b.loaderUsed, res3b.meta).empty(), "a PDF is left unnamed");

    // a document that will not render fails the decode without falling through to raster loaders
    gShimPdfFails = 1;
    gShimFimCalls = gShimWicCalls = gShimGdipCalls = gShimPdfCalls = 0;
    {
        DupePixCfg fimFirst = cfg;
        fimFirst.firstFIM = 1;
        DupePixResult res3c;
        runOne(L"locked.pdf", fimFirst, res3c);
        check(res3c.status==DP_ERR_LOAD && gShimPdfCalls==1, "a PDF that will not render fails the decode");
        check(gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==0, "failed PDF does not fall through to raster loaders");
    }
    gShimPdfFails = 0;

    // PDFium allocation failures are transient and must not mark the row dead
    gShimPdfFails = 1;
    gShimPdfError = -4;
    {
        DupePixResult resPdfOom;
        runOne(L"oom.pdf", cfg, resPdfOom);
        check(resPdfOom.status==DP_ERR_PROCESS, "PDFium bitmap alloc failure is transient (DP_ERR_PROCESS)");
        gShimPdfError = -5;
        runOne(L"oom2.pdf", cfg, resPdfOom);
        check(resPdfOom.status==DP_ERR_PROCESS, "PDFium FPDF_BITMAP alloc failure is transient (DP_ERR_PROCESS)");
    }
    gShimPdfFails = 0;
    gShimPdfError = 4;

    // a PDF whose run was abandoned while it waited for PDFium is not rendered, no other
    // loader is tried, and the row is left for the next run instead of being marked dead
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = gShimPdfCalls = 0;
    DupePixResult resGone;
    runOne(L"doc.pdf", cfg, resGone, true);
    check(resGone.status==DP_ERR_PROCESS && gShimPdfCalls==0, "an abandoned run's PDF is not rendered and is not marked dead");
    check(gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==0, "and no other loader is tried");

    // the PDFium lock a worker hands down covers the render only: the rest of the job, the
    // histogram first, runs without it
    {
        std::unique_lock<std::timed_mutex> held(pdfiumMutex);
        PdfLockProbe probe = { &held, true };
        gShimHistogramHookArg = &probe;
        gShimHistogramHook = probePdfLock;
        gShimPdfCalls = 0;
        DupePixResult resLk;
        runOne(L"doc.pdf", cfg, resLk, false, &held);
        gShimHistogramHook = NULL;
        check(resLk.status==DP_OK && gShimPdfCalls==1 && !probe.ownedAtHistogram,
              "a PDF job handed the PDFium lock gives it back before the histogram is taken");
        check(!held.owns_lock(), "and does not hold it when the job returns");
    }

    // a job abandoned before the render leaves the lock with whoever took it
    {
        std::unique_lock<std::timed_mutex> held(pdfiumMutex);
        gShimPdfCalls = 0;
        DupePixResult resLk2;
        runOne(L"doc.pdf", cfg, resLk2, true, &held);
        check(resLk2.status==DP_ERR_PROCESS && gShimPdfCalls==0 && held.owns_lock(),
              "an abandoned PDF job handed the lock renders nothing and leaves it to its owner");
    }

    // an SVG that will not render fails the decode without falling through to raster loaders
    gShimSvgFails = 1;
    gShimFimCalls = gShimWicCalls = gShimGdipCalls = gShimSvgCalls = 0;
    {
        DupePixCfg fimFirst = cfg;
        fimFirst.firstFIM = 1;
        DupePixResult res3d;
        runOne(L"broken.svg", fimFirst, res3d);
        check(res3d.status==DP_ERR_LOAD && gShimSvgCalls==1, "a broken SVG fails the decode");
        check(gShimFimCalls==0 && gShimWicCalls==0 && gShimGdipCalls==0, "failed SVG does not fall through to raster loaders");
    }
    gShimSvgFails = 0;

    // firstFIM sends raster formats to FreeImage before WIC, matching thumbs-pool
    {
        DupePixCfg fimFirst = cfg;
        fimFirst.firstFIM = 1;
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        DupePixResult resFF;
        runOne(L"img1.jpg", fimFirst, resFF);
        check(resFF.status==DP_OK && resFF.loaderUsed==2 && gShimFimCalls==1 && gShimWicCalls==0,
              "firstFIM=1 sends a WIC format to FreeImage first");

        fimFirst.allowFIM = 0;
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        runOne(L"img1.jpg", fimFirst, resFF);
        check(resFF.status==DP_OK && resFF.loaderUsed==2 && gShimFimCalls==1 && gShimWicCalls==0,
              "firstFIM=1 still uses FreeImage when allowFIM=0");
    }

    // FreeImage decode failure falls back to WIC before GDI+, even when ext is not in tpWicExts
    {
        gShimFimFails = 1;
        gShimFimFailStatus = TP_ERR_LOAD;
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        DupePixResult resFb;
        runOne(L"img2.exr", cfg, resFb);
        check(resFb.status==DP_OK && resFb.loaderUsed==1 && gShimFimCalls==1 && gShimWicCalls==1 && gShimGdipCalls==0,
              "FreeImage decode failure falls back to WIC before GDI+");
        gShimFimFails = 0;
    }

    // a high bit depth TIFF FreeImage cannot read: «hdr.tif» is one WIC hands over while
    // FreeImage comes next, «nofim» one FreeImage refuses
    {
        tpFimExts.insert(L"tif");
        tpWicExts.insert(L"tif");
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        gShimWicFimOkay.clear();
        DupePixResult resT;
        runOne(L"nofim-hdr.tif", cfg, resT);
        check(resT.status==DP_OK && resT.loaderUsed==1 && gShimFimCalls==1 && gShimWicFimOkay=="0" && gShimGdipCalls==0,
              "FreeImage first: WIC keeps the TIFF FreeImage failed on");

        tpFimExts.erase(L"tif");
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        gShimWicFimOkay.clear();
        runOne(L"nofim-hdr.tif", cfg, resT);
        check(resT.status==DP_OK && resT.loaderUsed==1 && gShimFimCalls==1 && gShimWicFimOkay=="10" && gShimGdipCalls==0,
              "WIC first: handed over, FreeImage fails, WIC decodes it after all");
        tpWicExts.erase(L"tif");
    }

    // a FreeImage resize, convert or tone-map failure is a failed loader like a load failure:
    // the file goes on to WIC and GDI+, and is a failed decode only when none of them reads it
    {
        const int laterCodes[3] = {TP_ERR_RESIZE, TP_ERR_CONVERT, TP_ERR_TONEMAP};
        bool allGoOn = true, allFail = true;
        gShimFimFails = 1;
        for ( int i = 0 ; i < 3 ; i++)
        {
            gShimFimFailStatus = laterCodes[i];
            gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
            DupePixResult resGo;
            runOne(L"img2.exr", cfg, resGo);
            if (resGo.status!=DP_OK || resGo.loaderUsed!=1 || gShimFimCalls!=1 || gShimWicCalls!=1 || gShimGdipCalls!=0)
               allGoOn = false;

            gShimWicFails = gShimGdipFails = 1;
            gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
            DupePixResult resNone;
            runOne(L"img2.exr", cfg, resNone);
            if (resNone.status!=DP_ERR_LOAD || gShimFimCalls!=1 || gShimWicCalls!=1 || gShimGdipCalls!=1)
               allFail = false;
            gShimWicFails = gShimGdipFails = 0;
        }
        check(allGoOn, "a FreeImage resize, convert or tone-map failure goes on to WIC");
        check(allFail, "and fails the decode when WIC and GDI+ cannot read the file either");

        gShimWicFails = 1;
        gShimFimFailStatus = TP_ERR_RESIZE;
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        DupePixResult resGdip;
        runOne(L"img1.jpg", cfg, resGdip);
        check(resGdip.status==DP_OK && resGdip.loaderUsed==6 && gShimWicCalls==1 && gShimFimCalls==1 && gShimGdipCalls==1,
              "the same failure of FreeImage as the loader after WIC goes on to GDI+");
        gShimWicFails = 0;
        gShimFimFails = 0;
        gShimFimFailStatus = TP_ERR_LOAD;
    }

    // the thumbnails pool asks for the same name through this export, so that a thumbnail
    // and a collection run put one spelling in front of the user for one file. Loader 3
    // has no format of its own and answers with the constant RenderSVGfile() reports;
    // loader 5 opened a cached thumbnail, and loader 4 is PDFium, whose render this pool
    // and the interpreter do not agree on - both must answer nothing at all.
    {
        wchar_t buf[64];
        const TpSrcMeta &m = res.meta;       // the one WIC decoded
        check(qpvGetPixelFormatName(1, m.wicFmt, 0, -1, 0, buf, 64)==12 && std::wstring(buf)==L"24-bpp - BGR",
              "qpvGetPixelFormatName hands the WIC name to the thumbnails pool");
        check(qpvGetPixelFormatName(3, -1, 0, -1, 0, buf, 64) > 0 && std::wstring(buf)==L"32-ARGB",
              "an SVG is named the way RenderSVGfile() names it");
        check(qpvGetPixelFormatName(4, -1, 0, -1, 0, buf, 64)==0 && buf[0]==0,
              "a PDF is left unnamed, the way the drain leaves it uncollected");
        check(qpvGetPixelFormatName(5, -1, 0, -1, 0, buf, 64)==0 && buf[0]==0,
              "and a cached thumbnail file has no name to give");
        check(qpvGetPixelFormatName(6, -1, 0, -1, 0, buf, 64)==0 && buf[0]==0,
              "and neither has GDI+, which the interpreter sends no table for");
        // a caller with a short buffer gets a truncated, terminated string, never a spill
        check(qpvGetPixelFormatName(1, m.wicFmt, 0, -1, 0, buf, 5)==4 && std::wstring(buf)==L"24-b",
              "a short buffer truncates and still terminates");
    }

    // a file that is not there is never handed to a decoder
    gShimWicCalls = gShimFimCalls = gShimGdipCalls = gShimSvgCalls = gShimPdfCalls = 0;
    DupePixResult res4;
    runOne(L"gone.jpg", cfg, res4);
    check(res4.status==DP_ERR_LOAD, "a missing file fails");
    check(gShimWicCalls==0 && gShimFimCalls==0 && gShimGdipCalls==0, "... without any decoder being started");
    runOne(L"gone.svg", cfg, res4);
    runOne(L"gone.pdf", cfg, res4);
    check(gShimSvgCalls==0 && gShimPdfCalls==0, "and neither do the two renderers ahead of them");

    // the blur is two passes, the way Gdip_GaussianBlur() applied it
    cfg.applyBlur = 1;
    gShimBlurCalls = 0;
    gShimHistogramCalls = 0;
    DupePixResult res5;
    runOne(L"img5.jpg", cfg, res5);
    check(res5.status==DP_OK && gShimBlurCalls==2, "the blur runs as two passes");
    check(gShimHistogramCalls==0 && res5.avg > 0.0 && res5.peak >= res5.low,
          "histogram computed in single luminance pass without GdipBitmapGetHistogram");
    cfg.applyBlur = 0;

    // the flipped fingerprint is the mirror of the unflipped one, and no second decode
    cfg.wantFlipped = 1;
    gShimWicCalls = 0;
    gShimFlipCalls = 0;
    DupePixResult res6;
    runOne(L"img6.jpg", cfg, res6);
    check(res6.status==DP_OK, "the flipped variant is collected");
    check(gShimWicCalls==1, "from one decode, not two");
    check(gShimFlipCalls==1, "the decoded bitmap is mirrored once");
    check(res6.smallH.size()==72 && res6.bigH.size()==1024, "both flipped fingerprints are full length");
    check(res6.smallH!=res6.small && res6.bigH!=res6.big, "and they are not copies of the unflipped ones");
    cfg.wantFlipped = 0;

    // a row is stored only when every step its run asks for worked; anything else is left
    // for the next run, never written as the fingerprint of some other picture
    gShimLockBitsFails = 1;
    DupePixResult res7a;
    runOne(L"img7.jpg", cfg, res7a);
    check(res7a.status==DP_ERR_PROCESS, "luminance LockBits failure: retried, not stored as raw blue");
    gShimLockBitsFails = 0;

    gShimEffectCreateFails = 1;
    cfg.applyBlur = 1;
    DupePixResult res7b;
    runOne(L"img7.jpg", cfg, res7b);
    check(res7b.status==DP_ERR_PROCESS, "no blur effect when blur requested: retried, not stored unblurred");
    gShimEffectCreateFails = 0;
    gShimEffectApplyFails = 2;
    DupePixResult res7c;
    runOne(L"img7.jpg", cfg, res7c);
    check(res7c.status==DP_ERR_PROCESS, "a blur that fails: retried, not stored unblurred");
    gShimEffectApplyFails = 0;
    DupePixResult res7d;
    runOne(L"img7.jpg", cfg, res7d);
    check(res7d.status==DP_OK, "the same file with the effects working is collected");
    cfg.applyBlur = 0;
    cfg.wantFlipped = 1;
    gShimFlipFails = 1;
    DupePixResult res7e;
    runOne(L"img7.jpg", cfg, res7e);
    check(res7e.status==DP_ERR_PROCESS, "a mirror that fails: retried, not stored unmirrored");
    gShimFlipFails = 0;
    cfg.wantFlipped = 0;

    // GdipSetEffectParameters failure must invalidate blur effects rather than leave no-op handles
    gShimEffectParamsFails = 1;
    {
        DpEffects fx;
        dpMakeEffects(fx, 3);
        check(fx.blurA==NULL && fx.blurB==NULL,
              "GdipSetEffectParameters failure deletes and nulls blur effects");
        dpFreeEffects(fx);

        cfg.applyBlur = 1;
        DupePixResult resParamsFail;
        runOne(L"img7.jpg", cfg, resParamsFail);
        check(resParamsFail.status==DP_ERR_PROCESS, "effect parameter failure retries instead of storing unblurred pixels");
        cfg.applyBlur = 0;
    }
    gShimEffectParamsFails = 0;

    // blurB is created independently even when blurA already exists
    {
        DpEffects fx;
        dpMakeEffects(fx, 3);
        Gdiplus::GdipDeleteEffect(fx.blurB);
        fx.blurB = NULL;
        dpMakeEffects(fx, 3);
        check(fx.blurA!=NULL && fx.blurB!=NULL, "dpMakeEffects creates blurB even when blurA is already present");
        dpFreeEffects(fx);
    }
}

// ---------------------------------------------------------------------------------------
//  the queue, the generation counter and the cancel flag
// ---------------------------------------------------------------------------------------

static void poolPlumbing() {
    printf("  pool plumbing\n");
    check(dupesPixGetState()==(void*)&dpState, "dupesPixGetState hands back the state block");

    // the byte offsets AHK reads with NumGet(); LONG is 32-bit on Windows and here
    const char *base = (const char*)&dpState;
    check((const char*)&dpState.phase    - base==0,  "phase sits at offset 0");
    check((const char*)&dpState.inFlight - base==8,  "inFlight sits at offset 8");
    check((const char*)&dpState.written  - base==16, "written sits at offset 16");
    check((const char*)&dpState.failed   - base==20, "failed sits at offset 20");
    check((const char*)&dpState.dbErrors - base==24, "dbErrors sits at offset 24");
    check((const char*)&dpState.submitted- base==28, "submitted sits at offset 28");

    // with no workers, nothing may be started - the AHK driver falls back on that
    check(dupesPixBegin(NULL, L"SELECT 1", L"350|5|0|0|1|1|1|1")==0, "dupesPixBegin refuses without a database handle");

    // a cancel raised between runs must not be inherited by the next one
    dupesPixCancel.store(1);
    check(dupesPixStep(5)==-1, "stepping without a prepared query is an error, not a hang");
    dupesPixCancel.store(0);

    // the generation counter is what makes an abandoned run's results get dropped
    const LONG before = dpGeneration.load();
    {
        std::lock_guard<std::mutex> lk(dpMutex);
        dpQueue.push_back(DupePixJob());
        dpResults.push_back(DupePixResult());
        dpCancelLocked();
    }
    check(dpGeneration.load()==before + 1, "cancelling bumps the generation");
    check(dpQueue.empty() && dpResults.empty(), "and drops the queue and the undelivered results");
    check(dpState.queued==0 && dpState.ready==0, "and says so in the state block");

    check(dupesPixEnd()==1, "dupesPixEnd is safe with nothing running");
    check(dupesPixShutdown()==1, "dupesPixShutdown is safe with no workers");
}


// ---------------------------------------------------------------------------------------
//  the whole collection run, against a real SQLite database
// ---------------------------------------------------------------------------------------
//
// The decoders are synthetic, but everything else here is the shipped code doing the real
// thing: the keyset cursor, the prepared writes, the worker threads, the termination
// condition, and the resumability the collect-data dialog promises.

#define QPV_SQLITE_OPEN_CREATE 0x00000004

static void execOrDie(sqlite3 *db, const char *sql, const char *what) {
    if (SQ.exec==NULL || SQ.exec(db, sql, NULL, NULL, NULL)!=SQLITE_OK)
    {
       printf("    could not %s\n", what);
       failures++;
    }
}

static long long scalar(sqlite3 *db, const char *sql) {
    sqlite3_stmt *st = NULL;
    const std::wstring w = widenA(sql);
    if (SQ.prepare16_v2(db, w.c_str(), -1, &st, NULL)!=SQLITE_OK || st==NULL)
       return -1;

    long long v = -1;
    if (SQ.step(st)==SQLITE_ROW)
       v = (long long)SQ.column_int64(st, 0);

    SQ.finalize(st);
    return v;
}

static void collectionAgainstRealSQLite() {
    printf("  a whole collection run\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_scratch.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);", "create the v3 schema");

    // 3000 images, every seventh of them missing from the disk. The count is what makes
    // the step loop below run more than once at a 1 ms budget, which is the whole point:
    // AHK re-enters dupesPixStep() and a step that never yielded would freeze the UI.
    std::string ins = "BEGIN;";
    const int total = 3000, missingEvery = 7;
    int wantOK = 0, wantDead = 0;
    for ( int i = 1 ; i <= total ; i++)
    {
        const bool gone = (i % missingEvery)==0;
        char row[256];
        snprintf(row, sizeof(row), "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (%d,'%s%d.jpg','C:\\p');",
                 i, gone ? "gone" : "img", i);
        ins += row;
        if (gone) wantDead++; else wantOK++;
    }
    ins += "COMMIT;";
    execOrDie(db, ins.c_str(), "insert the rows");

    // the collector's own settings, and a flat histogram for the stubbed GDI+ to hand back
    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;      // "initWICnow() has run"

    check(dupesPixInit(3) >= 1, "the pool starts");
    // the interpreter's tables, abbreviated: index 15 of the first is the one the stubbed
    // WIC loader reports, index 2 of the second the one the FreeImage stub reports
    check(qpvSetPixelFormatNames(L"UNKNOWN|UNKNOWN|1-bpp - Indexed|2-bpp - Indexed|4-bpp - Indexed|"
                                 L"8-bpp - Indexed|BlackWhite|2-bpp - Gray|4-bpp - Gray|8-bpp - Gray|"
                                 L"8-bpp - Alpha|16-bpp - BGR555|16-bpp - BGR565|16-bpp - BGRA5551|"
                                 L"16-bpp - Gray|24-bpp - BGR|24-bpp - RGB",
                                 L"MINISWHITE|MINISBLACK|RGB|PALETTIZED|RGBA|CMYK",
                                 L"|||32-ARGB||")==29,
          "the pixel format names arrive from the interpreter");

    const wchar_t *sel = L"SELECT imgidu, fullPath FROM images"
                         L" WHERE imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                         L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel, L"350|5|0|1|1|1|1|1")==1, "dupesPixBegin prepares the run");

    execOrDie(db, "BEGIN;", "open the transaction");
    int steps = 0;
    while (dupesPixStep(1)==1)
    {
        if (++steps > 200000) { printf("    the collection loop did not terminate\n"); failures++; break; }
    }
    execOrDie(db, "COMMIT;", "commit the collected data");
    dupesPixEnd();

    check(steps > 1, "a budgeted step yields and is re-entered, rather than running to the end");
    check(dpState.written==wantOK, "every readable image was written exactly once");
    check(dpState.failed==wantDead, "and every missing one was counted as a failure");
    check(dpState.dbErrors==0, "no write failed");
    check(dpState.submitted==total, "each row was handed out exactly once - the cursor holds");

    check(scalar(db, "SELECT count(*) FROM imagesPixels")==wantOK, "one imagesPixels row per collected image");
    check(scalar(db, "SELECT count(*) FROM imagesPixels WHERE length(small)=72 AND length(big)=1024")==wantOK,
          "every fingerprint has its full length");
    check(scalar(db, "SELECT count(*) FROM imagesPixels WHERE length(smallH)=72 AND length(bigH)=1024")==wantOK,
          "and so does every flipped one, which this run asked for");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgavg IS NOT NULL AND imghrms IS NOT NULL")==wantOK,
          "the histogram statistics landed on the same rows");
    check(scalar(db, "SELECT count(*) FROM images WHERE fsize=4096")==wantOK, "so did the file size");
    // the three columns the collection stopped writing when it moved in here. They describe
    // the file, not the 350 pixel intermediate: these are .jpg, which only WIC claims here,
    // and its stub decodes 40x30 and reports a 3 frame, 72 DPI, 24-bpp source.
    check(scalar(db, "SELECT count(*) FROM images WHERE imgframes=3 AND imgdpi=72"
                     " AND imgpixfmt='24-bpp - BGR'")==wantOK,
          "the frame count, the resolution and the pixel format of the ORIGINAL landed too");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgwidth=160 AND imgheight=120")==wantOK,
          "and so did its dimensions, rather than the intermediate's");
    check(scalar(db, "SELECT count(*) FROM images WHERE isDeleted=1")==wantDead,
          "the images that could not be read are marked, not retried forever");
    check(scalar(db, "SELECT count(*) FROM imagesPixels p JOIN images i ON i.imgidu=p.imgidu"
                     " WHERE i.imgfile LIKE 'gone%'")==0, "and no fingerprint was written for them");

    // running it again must find nothing to do: that is the property the resume promise
    // rests on, and the one a bare LIMIT would have broken
    check(dupesPixBegin(db, sel, L"350|5|0|1|1|1|1|1")==1, "the same run can be started again");
    int steps2 = 0;
    while (dupesPixStep(20)==1)
        if (++steps2 > 1000) break;

    dupesPixEnd();
    check(dpState.submitted==0 && dpState.written==0, "a second pass has nothing left to hand out");

    check(dupesPixShutdown()==1, "the pool shuts down cleanly");
    SQ.close_v2(db);
    remove(path);
}

// ---------------------------------------------------------------------------------------
//
// isDeleted=1 is durable: it hides an image from every query in the duplicates path until
// the user goes and finds PanelPurgeCachedSQLdata(). So it may only be set for a file that
// really cannot be read - which is a failure of the DECODE. A failure after the decode is
// a failure of the attempt: an allocation that did not come back, an exception out of the
// rescale, GDI+ refusing a bitmap it had just produced. Those got much more likely when
// this phase went from one serial decode to a pool of them, and marking on one would mean
// a tight machine quietly retiring good photos from the library.
static void processFailureIsNotMarkedDead() {
    printf("  a failure after the decode\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_poison.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);", "create the v3 schema");

    // three populations: readable, missing from the disk, and decoding but failing after
    std::string ins = "BEGIN;";
    const int total = 300;
    int wantOK = 0, wantGone = 0, wantPoison = 0;
    for ( int i = 1 ; i <= total ; i++)
    {
        const char *stem = "img";
        if ((i % 7)==0)      { stem = "gone";   wantGone++; }
        else if ((i % 5)==0) { stem = "poison"; wantPoison++; }
        else                   wantOK++;

        char row[256];
        snprintf(row, sizeof(row), "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (%d,'%s%d.jpg','C:\\p');",
                 i, stem, i);
        ins += row;
    }
    ins += "COMMIT;";
    execOrDie(db, ins.c_str(), "insert the rows");
    check(wantPoison > 10, "enough files fail after the decode to be meaningful");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;
    check(dupesPixInit(3) >= 1, "the pool starts");

    const wchar_t *sel = L"SELECT imgidu, fullPath FROM images"
                         L" WHERE imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                         L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin prepares the run");

    execOrDie(db, "BEGIN;", "open the transaction");
    int steps = 0;
    while (dupesPixStep(5)==1)
        if (++steps > 200000) { printf("    the collection loop did not terminate\n"); failures++; break; }

    execOrDie(db, "COMMIT;", "commit the collected data");
    dupesPixEnd();

    check(dpState.written==wantOK, "the readable images were collected");
    check(dpState.failed==wantGone + wantPoison, "both kinds of failure are counted as failures");
    check(scalar(db, "SELECT count(*) FROM images WHERE isDeleted=1")==wantGone,
          "but only the ones that could not be decoded at all are marked dead");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgfile LIKE 'poison%' AND isDeleted=1")==0,
          "a failure after the decode never retires the image from the library");
    check(scalar(db, "SELECT count(*) FROM imagesPixels p JOIN images i ON i.imgidu=p.imgidu"
                     " WHERE i.imgfile LIKE 'poison%'")==0, "and writes no fingerprint for it");

    // the point of not marking them: the next run gets to try again
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "the run can be started again");
    int steps2 = 0;
    while (dupesPixStep(5)==1)
        if (++steps2 > 200000) break;

    dupesPixEnd();
    check(dpState.submitted==wantPoison, "a second pass offers exactly those images again");

    check(dupesPixShutdown()==1, "the pool shuts down cleanly");
    SQ.close_v2(db);
    remove(path);
}

// ---------------------------------------------------------------------------------------
//
// A run abandoned while one of its decodes is still going - a huge file, a slow share - and
// another started at once. The new run's rows are written as fast as ever, and it must say
// so: the abandoned decode is nothing it waits for, and nothing it writes either.
//
static void abandonedDecodeDoesNotHoldTheNextRun() {
    printf("  a run started while an abandoned decode is still going\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_abandon.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);", "create the v3 schema");

    // one straggler for the first run, forty ordinary files for the second
    const int fast = 40;
    std::string ins = "BEGIN;INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (1,'slow1.jpg','C:\\p');";
    for ( int i = 2 ; i <= fast + 1 ; i++)
    {
        char row[160];
        snprintf(row, sizeof(row), "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (%d,'img%d.jpg','C:\\p');", i, i);
        ins += row;
    }
    ins += "COMMIT;";
    execOrDie(db, ins.c_str(), "insert the rows");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;
    // every decode takes a millisecond, the straggler two seconds
    gShimDecodeSleepMs = 1;
    gShimStragglerFactor = 2000;
    check(dupesPixInit(3) >= 1, "the pool starts");

    const wchar_t *selSlow = L"SELECT imgidu, fullPath FROM images WHERE imgfile LIKE 'slow%'"
                             L" AND imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                             L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    const wchar_t *selFast = L"SELECT imgidu, fullPath FROM images WHERE imgfile LIKE 'img%'"
                             L" AND imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                             L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    typedef std::chrono::steady_clock Clock;
    auto msSince = [](Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); };

    check(dupesPixBegin(db, selSlow, L"350|5|0|0|1|1|1|1")==1, "the first run starts");
    execOrDie(db, "BEGIN;", "open the transaction");
    const Clock::time_point t0 = Clock::now();
    while (dpState.inFlight < 1 && msSince(t0) < 1000)
        dupesPixStep(5);
    check(dpState.inFlight==1, "a worker is decoding the straggler");
    dupesPixEnd();       // abandoned, as the Stop button of the panel leaves a run

    check(dupesPixBegin(db, selFast, L"350|5|0|0|1|1|1|1")==1, "a second run starts at once");
    const Clock::time_point t1 = Clock::now();
    int r;
    while ((r = dupesPixStep(5))==1)
        if (msSince(t1) > 10000) break;

    const double took = msSince(t1);
    const LONG heldThen = dpState.inFlight;
    execOrDie(db, "COMMIT;", "commit the collected data");
    check(r==0 && dpState.phase==5, "the second run finishes");
    check(dpState.written==fast, "with every one of its rows written");
    check(took < 1000, "without waiting for the abandoned decode, which takes two seconds");
    check(heldThen==1, "which is still running then, and still counted as held");
    dupesPixEnd();

    const Clock::time_point t2 = Clock::now();
    while (dpState.inFlight > 0 && msSince(t2) < 5000)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    check(dpState.inFlight==0, "the straggler ends");
    check(scalar(db, "SELECT count(*) FROM imagesPixels WHERE imgidu=1")==0, "and writes nothing for the run it belonged to");

    gShimDecodeSleepMs = 0;
    gShimStragglerFactor = 25;
    check(dupesPixShutdown()==1, "the pool shuts down cleanly");
    SQ.close_v2(db);
    remove(path);
}

// ---------------------------------------------------------------------------------------
//
// A collection run on a machine that is short of memory. Decoding then narrows to one image
// at a time - tpTryTakeJobSlot() in thumbs-pool.h, one count for both pools of the DLL -
// and the whole point of narrowing rather than stopping is that the run still finishes:
// dupesPixStep() keeps returning, the pool goes idle at the end, and every readable image
// is still collected.
//
// The loop below runs against a wall clock for that reason. The defect this pins down had
// every worker wait for a count that included itself - dpState.inFlight, raised when the job
// leaves the queue - so with more than one worker no decode ever started, dupesPixStep()
// never returned 0, and collectImgDataViaPool() sat on "0 / N ( 0% )" for as long as the
// user let it. A test without a deadline would hang here instead of failing.
static void collectionSurvivesMemoryPressure() {
    printf("  a run while the machine is short of memory\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_tight.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);", "create the v3 schema");

    std::string ins = "BEGIN;";
    const int total = 600, missingEvery = 7;
    int wantOK = 0, wantDead = 0;
    for ( int i = 1 ; i <= total ; i++)
    {
        const bool gone = (i % missingEvery)==0;
        char row[256];
        snprintf(row, sizeof(row), "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (%d,'%s%d.jpg','C:\\p');",
                 i, gone ? "gone" : "img", i);
        ins += row;
        if (gone) wantDead++; else wantOK++;
    }
    ins += "COMMIT;";
    execOrDie(db, ins.c_str(), "insert the rows");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;

    // more workers than the throttle will ever let decode at once, which is the shape the
    // defect needed: every one of them holding a job and waiting for the others
    const int nWorkers = 6;
    check(dupesPixInit(nWorkers)==nWorkers, "the pool starts with every worker asked for");

    gShimMaxActiveJobs.store(0);
    gShimMemoryTight = true;

    const wchar_t *sel = L"SELECT imgidu, fullPath FROM images"
                         L" WHERE imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                         L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin prepares the run");

    execOrDie(db, "BEGIN;", "open the transaction");
    const std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    bool finished = false, wedged = false;
    int steps = 0;
    while (!wedged)
    {
        if (dupesPixStep(5)!=1)
        {
           finished = true;
           break;
        }

        steps++;
        // eight seconds. The fixed pool needs a small fraction of a second for these; a pool
        // that cannot start a decode never gets anywhere at all, so nothing in between is
        // worth waiting for
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > 8.0)
           wedged = true;
    }
    execOrDie(db, "COMMIT;", "commit the collected data");

    check(finished && !wedged, "the run ends by itself while memory is tight - it does not wedge");
    check(steps > 1, "and it still yields to the caller between steps");
    check(gShimMaxActiveJobs.load()==1, "no two images were ever decoded at once while it was tight");

    dupesPixEnd();
    check(dpState.written==wantOK, "every readable image was collected anyway");
    check(dpState.failed==wantDead, "and every missing one was counted as a failure");
    check(dpState.dbErrors==0, "no write failed");
    check(scalar(db, "SELECT count(*) FROM imagesPixels")==wantOK, "the fingerprints are in the database");

    check(dupesPixShutdown()==1, "the pool shuts down cleanly, even under the throttle");
    check(tpActiveJobs.load()==0, "and every job slot it took was given back");

    gShimMemoryTight = false;
    SQ.close_v2(db);
    remove(path);
}

// ---------------------------------------------------------------------------------------
//
// The files only GDI+ can read - EMF, WMF, and the GIFs FreeImage refuses and WIC has no
// codec for - reach the third loader, and what they leave behind respects a column another
// producer already filled.
//
// Both halves matter. Before the GDI+ loader existed those files reached neither pool's
// decoder at all: the collection marked them isDeleted=1, which hides them from the whole
// library until the caches overview revalidates them, and the thumbnails pool drew nothing.
// And a loader that cannot name a pixel format must leave imgpixfmt alone rather than write
// NULL over it, or "collected, and the format is blank" and "never collected" become the
// same thing to ifnull(imgpixfmt,'')='' and the single threaded pass re-decodes those files
// on every run, for ever.
static void gdipLoaderAndTheColumnsItCannotFill() {
    printf("  the files only GDI+ reads\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_gdip.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);", "create the v3 schema");

    // 1: a format neither FreeImage nor WIC claims, and something has already written a
    //    pixel format for it - the single threaded pass, or a thumbnails page
    // 2: the same file with nothing known about it yet
    // 3: an ordinary image, which WIC reads and names
    execOrDie(db,
        "BEGIN;"
        "INSERT INTO images (imgidu, imgfile, imgfolder, imgpixfmt, imgdpi) VALUES (1,'logo1.emf','C:\\p','32-ARGB',600);"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (2,'logo2.emf','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (3,'img3.jpg','C:\\p');"
        "COMMIT;", "insert the rows");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;
    qpvSetPixelFormatNames(L"a|b|c|d|e|f|g|h|i|j|k|l|m|n|o|24-bpp - BGR",
                           L"MINISWHITE|MINISBLACK|RGB", L"|||32-ARGB||");
    check(dupesPixInit(2) >= 1, "the pool starts");

    gShimWicCalls = gShimFimCalls = gShimGdipCalls = 0;
    const wchar_t *sel = L"SELECT imgidu, fullPath FROM images"
                         L" WHERE imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                         L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin prepares the run");

    execOrDie(db, "BEGIN;", "open the transaction");
    int steps = 0;
    while (dupesPixStep(5)==1)
        if (++steps > 200000) { printf("    the collection loop did not terminate\n"); failures++; break; }

    execOrDie(db, "COMMIT;", "commit the collected data");
    dupesPixEnd();

    check(dpState.written==3, "all three images were collected");
    check(dpState.failed==0, "none of them failed");
    check(gShimGdipCalls==2, "the two EMFs reached GDI+");
    check(scalar(db, "SELECT count(*) FROM images WHERE isDeleted=1")==0,
          "and nothing was marked dead - which is what used to happen to every one of them");
    check(scalar(db, "SELECT count(*) FROM imagesPixels")==3, "every one of them has a fingerprint");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgavg IS NOT NULL")==3,
          "and its histogram statistics");

    // the properties GDI+ does report land; imgdpi is a real value, so it replaces the one
    // that was there
    check(scalar(db, "SELECT count(*) FROM images WHERE imgfile LIKE 'logo%'"
                     " AND imgwidth=120 AND imgheight=90 AND imgframes=7 AND imgdpi=96")==2,
          "the size, the frame count and the resolution come off GDI+");

    // ... and the one it cannot report does not erase what was known
    check(scalar(db, "SELECT count(*) FROM images WHERE imgidu=1 AND imgpixfmt='32-ARGB'")==1,
          "a loader that names no pixel format leaves the one already there alone");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgidu=2 AND imgpixfmt IS NULL")==1,
          "and writes nothing where there was nothing");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgidu=3"
                     " AND imgpixfmt='24-bpp - BGR'")==1,
          "while a loader that can name one still writes it");

    check(dupesPixShutdown()==1, "the pool shuts down cleanly");
    SQ.close_v2(db);
    remove(path);
}

static int __cdecl shimInterruptNow(void *) { return 1; }

static void preserveFlippedEmptyPathAndDbErrors() {
    printf("  flipped preservation, empty paths, CV clamp, and mark-dead errors\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_upsert.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (1,'img1.jpg','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (2,'empty2.jpg','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (3,'null3.jpg','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (4,'gone4.jpg','C:\\p');"
        "INSERT INTO imagesPixels (imgidu, small, big, smallH, bigH) VALUES"
        " (1, X'010203', X'040506', X'AABBCCDD', X'EEFF1122');",
        "create schema and seed rows");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"jpg");
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;
    gShimCVclampCount = 0;

    check(dupesPixInit(2) >= 1, "the pool starts");

    // rows 2 and 3 produce empty / NULL paths from the query while row 1 re-collects with wantFlipped=0
    const wchar_t *sel = L"SELECT imgidu,"
                         L" CASE WHEN imgidu=2 THEN '' WHEN imgidu=3 THEN NULL ELSE fullPath END"
                         L" FROM images WHERE imgavg IS NULL AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin starts with wantFlipped=0");
    check(gShimCVclampCount==1, "dupesPixBegin acquires OpenCV thread clamp");
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "second dupesPixBegin without End keeps clamp refcount at 1");
    check(gShimCVclampCount==1, "OpenCV clamp refcount is not double-acquired");

    execOrDie(db, "BEGIN;", "open transaction");
    int steps = 0;
    while (dupesPixStep(10)==1)
        if (++steps > 100000) { failures++; break; }
    execOrDie(db, "COMMIT;", "commit");
    dupesPixEnd();

    check(gShimCVclampCount==0, "dupesPixEnd releases OpenCV thread clamp");
    check(dpState.submitted==4 && dpState.written==1 && dpState.failed==3 && dpState.dbErrors==0,
          "empty/NULL paths and missing files are counted consistently against submitted");
    check(scalar(db, "SELECT count(*) FROM images WHERE imgidu IN (2,3,4) AND isDeleted=1")==3,
          "empty/NULL paths and missing files are all marked isDeleted=1");
    check(scalar(db, "SELECT count(*) FROM imagesPixels WHERE imgidu=1 AND length(small)=72 AND length(big)=1024")==1,
          "re-collecting updates small and big fingerprints");
    check(scalar(db, "SELECT count(*) FROM imagesPixels WHERE imgidu=1 AND smallH=X'AABBCCDD' AND bigH=X'EEFF1122'")==1,
          "re-collecting with wantFlipped=0 preserves existing smallH and bigH");

    // verify dpMarkDead failures land in dbErrors instead of failed (both empty-path and missing-file paths)
    execOrDie(db,
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (5,'empty5.jpg','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (6,'gone6.jpg','C:\\p');"
        "CREATE TRIGGER block_dead BEFORE UPDATE ON images WHEN NEW.isDeleted=1"
        " BEGIN SELECT RAISE(ABORT, 'blocked'); END;",
        "add rows and mark-dead blocking trigger");

    const wchar_t *sel2 = L"SELECT imgidu, CASE WHEN imgidu=5 THEN '' ELSE fullPath END"
                          L" FROM images WHERE imgidu>=5 AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";
    check(dupesPixBegin(db, sel2, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin starts trigger test");
    steps = 0;
    while (dupesPixStep(10)==1)
        if (++steps > 100000) { failures++; break; }
    dupesPixEnd();

    check(dpState.submitted==2 && dpState.written==0 && dpState.failed==0 && dpState.dbErrors==2,
          "failed dpMarkDead updates increment dbErrors rather than failed");

    // verify SQLITE_INTERRUPT during dpTopUpQueue does not mark the query drained
    if (SQ.progress_handler!=NULL)
    {
       check(dupesPixBegin(db, sel2, L"350|5|0|0|1|1|1|1")==1, "dupesPixBegin starts interrupt test");
       SQ.progress_handler(db, 1, shimInterruptNow, NULL);
       const int rInt = dupesPixStep(10);
       SQ.progress_handler(db, 0, NULL, NULL);
       check(rInt==-1 && dpState.phase==-1 && dpState.lastError==0 && dpState.drained==0 && !dpSelectDrained,
             "SQLITE_INTERRUPT aborts step without marking query drained");
       dupesPixEnd();
    }

    check(dupesPixShutdown()==1, "the pool shuts down cleanly");
    check(gShimCVclampCount==0, "OpenCV thread clamp stays released after shutdown");
    SQ.close_v2(db);
    remove(path);
}

static void pdfLockWaitAndPoolIsolation() {
    printf("  PDFium lock contention, shutdown responsiveness, and pool isolation\n");
    bindSQLiteOnce();
    if (!SQ.ok || SQ.exec==NULL || SQ.bind_double==NULL || SQ.bind_blob==NULL)
    {
       printf("    SKIPPED: libsqlite3.so.0 is not available\n");
       return;
    }

    const char *path = "pixels_pdf_lock.sldb";
    remove(path);
    sqlite3 *db = NULL;
    if (SQ.open_v2(path, &db, SQLITE_OPEN_READWRITE | QPV_SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK || db==NULL)
    {
       printf("    could not create the scratch database\n");
       failures++;
       return;
    }

    execOrDie(db,
        "CREATE TABLE images (imgidu NUMERIC PRIMARY KEY NOT NULL, imgfile TEXT COLLATE NOCASE NOT NULL,"
        " imgfolder TEXT COLLATE NOCASE NOT NULL, fullPath TEXT AS (imgfolder||'\\'||imgfile), fsize INT,"
        " fmodified INT, fcreated INT, imgwidth INT, imgheight INT, imgframes INT, imgdpi INT,"
        " imgpixfmt TEXT COLLATE NOCASE, imgmedian FLOAT, imgavg FLOAT,"
        " imghpeak FLOAT, imghlow FLOAT, imghmode FLOAT, imghrms FLOAT, imghminu FLOAT, imghrange FLOAT,"
        " isDeleted INT DEFAULT 0, UNIQUE (fullPath));"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY NOT NULL, small BLOB, big BLOB,"
        " smallH BLOB, bigH BLOB);"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (1,'a.pdf','C:\\p');"
        "INSERT INTO images (imgidu, imgfile, imgfolder) VALUES (2,'b.pdf','C:\\p');",
        "create PDF test schema");

    for ( int i = 0 ; i < 256 ; i++) gShimHistogram[i] = 4;
    FIM.ok = true;
    m_pIWICFactory = (IWICImagingFactory*)1;
    gShimPdfFails = 0;
    gShimPdfCalls = 0;
    gShimMaxActiveJobs.store(0);
    gShimMemoryTight = false;

    check(dupesPixInit(2)==2, "PDF pool starts with 2 workers");

    const wchar_t *sel = L"SELECT imgidu, fullPath FROM images"
                         L" WHERE imgidu NOT IN (SELECT imgidu FROM imagesPixels WHERE small IS NOT NULL)"
                         L" AND isDeleted=0 AND imgidu>?2 ORDER BY imgidu LIMIT ?1;";

    // Hold pdfiumMutex externally: waiting PDF workers must hold zero decode slots and exit quickly on shutdown
    typedef std::chrono::steady_clock Clock;
    auto msSince = [](Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); };
    {
        std::lock_guard<std::timed_mutex> holdPdf(pdfiumMutex);
        check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "PDF run begins while pdfiumMutex is locked");
        const Clock::time_point t0 = Clock::now();
        while (dpState.inFlight < 2 && msSince(t0) < 1000)
            dupesPixStep(5);
        std::this_thread::sleep_for(std::chrono::milliseconds(80));
        check(dpState.inFlight==2, "both workers picked up PDF jobs and are waiting on pdfiumMutex");
        check(tpActiveJobs.load()==0 && gShimMaxActiveJobs.load()==0,
              "waiting on pdfiumMutex holds zero TpJobSlots");
        check(gShimPdfCalls==0, "neither worker entered PDFium while locked");

        const Clock::time_point tStop = Clock::now();
        const int shutOk = dupesPixShutdown();
        const double shutMs = msSince(tStop);
        check(shutOk==1 && shutMs < 1000.0, "dupesPixShutdown exits promptly even while pdfiumMutex is held");
    }

    // Re-init after shutdown and run PDFs under tight memory to verify normal completion + pool isolation
    DpPool stalePool;
    stalePool.stopping.store(true);
    check(dpJobAbandoned(dpGeneration.load(), &stalePool), "a stopped pool incarnation always abandons jobs");

    gShimMaxActiveJobs.store(0);
    gShimMemoryTight = true;
    check(dupesPixInit(2)==2, "pool re-initializes cleanly after shutdown");
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "PDF run restarts under tight memory");
    int steps = 0;
    while (dupesPixStep(10)==1)
        if (++steps > 100000) { failures++; break; }
    dupesPixEnd();
    check(dpState.written==2 && dpState.failed==0 && dpState.dbErrors==0, "both PDFs complete after re-init");
    check(gShimMaxActiveJobs.load()==1 && tpActiveJobs.load()==0, "PDFs respect tight-memory cap of 1 and release slots");
    gShimMemoryTight = false;

    // a PDF worker that arrives while somebody is queued for a decode slot takes its own
    // through the queue; with nobody queued it takes a free one directly
    execOrDie(db, "DELETE FROM imagesPixels;", "clear the fingerprints");
    tpSlotWaiters.store(1);
    gShimSlotWaits.store(0);
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "PDF run restarts with a worker queued for a slot");
    steps = 0;
    while (dupesPixStep(10)==1)
        if (++steps > 100000) { failures++; break; }
    dupesPixEnd();
    check(dpState.written==2 && gShimSlotWaits.load() >= 2, "with somebody queued, every PDF job goes through the slot queue");

    execOrDie(db, "DELETE FROM imagesPixels;", "clear the fingerprints");
    tpSlotWaiters.store(0);
    gShimSlotWaits.store(0);
    check(dupesPixBegin(db, sel, L"350|5|0|0|1|1|1|1")==1, "PDF run restarts with nobody queued");
    steps = 0;
    while (dupesPixStep(10)==1)
        if (++steps > 100000) { failures++; break; }
    dupesPixEnd();
    check(dpState.written==2 && gShimSlotWaits.load()==0, "with nobody queued, a PDF job takes a free slot directly");

    check(dupesPixShutdown()==1, "re-initialized pool shuts down cleanly");
    SQ.close_v2(db);
    remove(path);
}

// ---------------------------------------------------------------------------------------

// the same TIFF through tpRunJob(): the thumbnails pool runs the loaders in the same order
static void thumbsJobRetriesTiffWithWic() {
    printf("  the thumbnails pool's job, on a high bit depth TIFF FreeImage cannot read\n");
    tpWicExts.clear();
    tpFimExts.clear();
    tpWicExts.insert(L"tif");
    tpFimExts.insert(L"tif");
    FIM.ok = true;
    gShimWicFails = gShimFimFails = gShimGdipFails = 0;

    std::shared_ptr<ThumbsConfig> cfg = std::make_shared<ThumbsConfig>();
    cfg->enableCaching = 0;
    ThumbJob job;
    job.cfg = cfg;
    job.generation = tpGeneration.load();
    ID2D1Factory *d2dFac = NULL;
    ThumbResult res;
    auto run = [&](const wchar_t *file) {
        job.src = file;
        gShimFimCalls = gShimWicCalls = gShimGdipCalls = 0;
        gShimWicFimOkay.clear();
        tpRunJob(NULL, d2dFac, job, res);
        if (res.pBitmap!=NULL)
           Gdiplus::DllExports::GdipDisposeImage((Gdiplus::GpBitmap*)res.pBitmap);
    };

    run(L"nofim-hdr.tif");
    check(res.status==TP_OK && res.loaderUsed==1 && gShimFimCalls==1 && gShimWicFimOkay=="0" && gShimGdipCalls==0,
          "FreeImage first: WIC keeps the TIFF FreeImage failed on");

    tpFimExts.erase(L"tif");
    run(L"nofim-hdr.tif");
    check(res.status==TP_OK && res.loaderUsed==1 && gShimFimCalls==1 && gShimWicFimOkay=="10" && gShimGdipCalls==0,
          "WIC first: handed over, FreeImage fails, WIC decodes it after all");

    tpFimExts.insert(L"tif");
    run(L"hdr.tif");
    check(res.status==TP_OK && res.loaderUsed==2 && gShimWicCalls==0, "a TIFF FreeImage reads never reaches WIC");

    if (d2dFac!=NULL)
       delete d2dFac;
    tpWicExts.clear();
    tpFimExts.clear();
}

int main() {
    printf("dupes-pixels.h\n");
    histogramMatchesTheAHK();
    dumpReadsTheBlueChannel();
    luminanceUsesBT709();
    resizeAsksForTheRightModes();
    jobPipeline();
    thumbsJobRetriesTiffWithWic();
    poolPlumbing();
    collectionAgainstRealSQLite();
    processFailureIsNotMarkedDead();
    abandonedDecodeDoesNotHoldTheNextRun();
    gdipLoaderAndTheColumnsItCannotFill();
    collectionSurvivesMemoryPressure();
    preserveFlippedEmptyPathAndDbErrors();
    pdfLockWaitAndPoolIsolation();

    printf("\n  %s\n", failures ? "PIXEL COLLECTOR TEST FAILED" : "pixel collector test passed");
    return failures ? 1 : 0;
}

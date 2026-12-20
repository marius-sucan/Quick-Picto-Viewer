#!/usr/bin/env bash
# Verifies the duplicate-search maths in dupes-search.h on a machine that cannot build
# the DLL (no MSVC, no WIC, no Direct2D). The functions under test are TEXT-SLICED out
# of the shipped sources on every run, so what is tested is what actually ships rather
# than a scratch copy that can drift.
#
# Flags match the project's x64/SSE2 baseline (EnableEnhancedInstructionSet=SSE2).
# GCC's inliner is not MSVC's - these tests are for correctness; treat the benchmark as
# an order of magnitude, not as a prediction of the shipped DLL.
#
# Usage:  ./run-tests.sh            correctness only
#         ./run-tests.sh --bench    also run the MSD, sweep and hash benchmarks
#
# written by Marius Șucan with Claude Opus 5

set -u
cd "$(dirname "$0")" || exit 1

CXXFLAGS="-O2 -std=c++17 -msse2 -mfpmath=sse -Wall"
# One file now: the pipeline, the records AHK reads by byte offset and the DCT all moved
# out of qpv-main.cpp/.h into dupes-search.h, so every slice below comes from the same
# place. thumbs-pool.h is named inline by the one slice that needs it.
SRC="../lib/dupes-search.h"
fail=0

for f in "$SRC"; do
    [ -r "$f" ] || { echo "cannot read $f - run this from inside the tests directory"; exit 1; }
done

# slice <output> <source> <awk-start-regex> <awk-end-regex> <min-lines>
# Fails loudly when an anchor stops matching: an empty or truncated slice would other-
# wise compile into a test that silently proves nothing.
slice() {
    local out=$1 src=$2 from=$3 to=$4 minlines=$5
    sed -n "/$from/,/$to/p" "$src" > "$out"
    local n; n=$(wc -l < "$out")
    if [ "$n" -lt "$minlines" ]; then
        echo "  ERROR: slicing '$from' out of $src gave $n lines (expected >= $minlines)."
        echo "         The anchor no longer matches - update run-tests.sh."
        fail=1
        return 1
    fi
    return 0
}

echo "== slicing the shipped sources =="
slice msd_extract.cpp    "$SRC" '^QPV_FORCEINLINE INT64 msdSumSquares' '^}' 20 || exit 1
slice msd_score.part     "$SRC" '^QPV_FORCEINLINE int msdScore'        '^}' 3  || exit 1
cat msd_score.part >> msd_extract.cpp && rm -f msd_score.part
slice zncc_extract.cpp   "$SRC" '^QPV_FORCEINLINE int znccScore'       '^}' 40 || exit 1
slice decode_extract.cpp "$SRC" '^static void decodeFingerprintChunk'  '^}' 20 || exit 1
slice decode_blob.part   "$SRC" '^static void decodeFingerprintBlob'   '^}' 5  || exit 1
cat decode_blob.part >> decode_extract.cpp && rm -f decode_blob.part
slice header_extract.h   "$SRC" '^\/\/ One record per surviving image pair' '^\/\/ qpv-dupes-query-state-end' 55 || exit 1
slice block_extract.cpp  "$SRC" '^\/\/ SWAR population count'          '^\/\/ qpv-dupes-block-end' 450 || exit 1
slice query_extract.cpp  "$SRC" '^\/\/ qpv-dupes-query-begin'          '^\/\/ qpv-dupes-query-end' 350 || exit 1
slice dct_extract.cpp    "$SRC" '^double calcArrayAvgMedian'          '^\/\/ qpv-dct-block-end' 100 || exit 1
slice thumbs_structs.part ../lib/thumbs-pool.h '^#pragma pack(push, 8)'  '^#pragma pack(pop)' 40 || exit 1
slice mem_limits.part     ../lib/thumbs-pool.h '^\/\/ Memory pressure'   '^#define TP_SLOT_POLL_MS' 20 || exit 1
slice mem_sample.part     ../lib/thumbs-pool.h '^\/\/ qpv-mem-sample-begin' '^\/\/ qpv-mem-sample-end' 30 || exit 1
slice slots_extract.part  ../lib/thumbs-pool.h '^\/\/ One attempt at taking a slot' '^\/\/ qpv-job-slot-end' 40 || exit 1
slice calc_dims.part      ../lib/thumbs-pool.h '^\/\/ qpv-calc-dims-begin'   '^\/\/ qpv-calc-dims-end' 30 || exit 1
slice gdip_loader.part    ../lib/thumbs-pool.h '^\/\/ qpv-gdip-loader-begin' '^\/\/ qpv-gdip-loader-end' 120 || exit 1
slice fim_defs.part       ../lib/thumbs-pool.h '^#define TP_JOB_THUMB'      '^#define TP_ERR_PDFLOCKED' 8 || exit 1
slice fim_config.part     ../lib/thumbs-pool.h '^struct ThumbsConfig {'  '^};' 20 || exit 1
slice fim_loader.part     ../lib/thumbs-pool.h '^\/\/ qpv-fim-loader-begin' '^\/\/ qpv-fim-loader-end' 250 || exit 1
slice run_job.part        ../lib/thumbs-pool.h '^static void tpRunJob' '^}' 150 || exit 1
slice wic_loader.part     ../lib/thumbs-pool.h '^\/\/ qpv-wic-loader-begin' '^\/\/ qpv-wic-loader-end' 250 || exit 1
slice wic_guards.part     ../lib/wic-loader.h '^static int WICcodecCrashFilter(DWORD code) {' '^\/\/ applyColorManagement() parses the ICC profile' 250 || exit 1
slice adapt_size.part     ../lib/pdfium-reader.h '^auto adaptImageGivenSize' '^}' 50 || exit 1
slice safe_release.part   ../lib/wic-loader.h '^template <typename T> inline void SafeRelease(T \*&p, std::string infos, int d) {' '^}' 10 || exit 1
slice icm_viewer.part     ../lib/wic-loader.h '^int applyColorManagement(IWICBitmapSource\* &thisWICbitmap' '^}' 100 || exit 1
echo "   ok"

echo
echo "== MSD oracle: the shipped port vs the AHK it replaced =="
if g++ $CXXFLAGS -o msd_oracle msd_oracle.cpp 2>&1; then
    for seed in 1 7 999 20260807 4242424; do
        ./msd_oracle $seed | tail -1
        [ "${PIPESTATUS[0]}" = "0" ] || fail=1
    done
else
    echo "  ERROR: msd_oracle.cpp did not compile"; fail=1
fi

echo
echo "== mutation check: the oracle must reject wrong maths =="
# Drops the graylevelCompressor factor msdScore() folds back in. If this still passes,
# the oracle is not actually testing anything and every result above is worthless.
cp msd_extract.cpp msd_extract.orig
sed -i 's|msdSumSquares(a, b, count) \* (INT64)scale \* (INT64)scale|msdSumSquares(a, b, count)|' msd_extract.cpp
if ! cmp -s msd_extract.cpp msd_extract.orig; then
    g++ $CXXFLAGS -o msd_mutant msd_oracle.cpp 2>/dev/null
    if ./msd_mutant 20260807 > /dev/null 2>&1; then
        echo "  ERROR: the mutant passed - the oracle proves nothing"; fail=1
    else
        echo "   ok - the mutant is caught"
    fi
    rm -f msd_mutant
else
    echo "  ERROR: the mutation did not apply - update the sed pattern"; fail=1
fi
mv msd_extract.orig msd_extract.cpp

cp zncc_extract.cpp zncc_extract.orig
sed -i 's|INT64 num = n \* sab - sa \* sb;|INT64 num = n * sab;|' zncc_extract.cpp
if ! cmp -s zncc_extract.cpp zncc_extract.orig; then
    g++ $CXXFLAGS -o zncc_mutant msd_oracle.cpp 2>/dev/null
    if ./zncc_mutant 20260807 > /dev/null 2>&1; then
        echo "  ERROR: the ZNCC mutant passed - ZNCC zero-mean is not being tested"; fail=1
    else
        echo "   ok - the ZNCC mutant is caught (missing zero-mean subtraction)"
    fi
    rm -f zncc_mutant
else
    echo "  ERROR: the ZNCC mutation did not apply - update the sed pattern"; fail=1
fi
cp zncc_extract.orig zncc_extract.cpp
sed -i 's|(INT64)(UINT)_mm_cvtsi128_si32(vSumAA)|(INT64)_mm_cvtsi128_si32(vSumAA)|' zncc_extract.cpp
if ! cmp -s zncc_extract.cpp zncc_extract.orig; then
    g++ $CXXFLAGS -o zncc_mutant msd_oracle.cpp 2>/dev/null
    if ./zncc_mutant 20260807 > /dev/null 2>&1; then
        echo "  ERROR: the ZNCC overflow mutant passed - unsigned 32-bit reduction is not being tested"; fail=1
    else
        echo "   ok - the ZNCC mutant is caught (signed int32 overflow in large-buffer reduction)"
    fi
    rm -f zncc_mutant
else
    echo "  ERROR: the ZNCC overflow mutation did not apply - update the sed pattern"; fail=1
fi
mv zncc_extract.orig zncc_extract.cpp

echo
echo "== sweep: compiles under -Wall -fopenmp, and the result contract holds =="
if g++ $CXXFLAGS -fopenmp -pthread -o sweep_smoke sweep_smoke.cpp 2>&1; then
    ./sweep_smoke || fail=1
else
    echo "  ERROR: sweep_smoke.cpp did not compile"; fail=1
fi

echo
echo "== and with no OpenMP in the build at all: same suite, same answers =="
# The sweep threads itself with std::thread and must not depend on OpenMP for anything -
# see the note above DupesSweepCtx for why. The build above has /openmp's equivalent on,
# because qpv-main.cpp is compiled that way and the header has to be clean in that
# translation unit; this one has it off, and if the two ever disagree something has crept
# back in. -Wno-unknown-pragmas because dupes-pixels.h and thumbs-pool.h are not in this
# slice but their pragmas would be flagged if they were.
if g++ $CXXFLAGS -Wno-unknown-pragmas -pthread -o sweep_serial sweep_smoke.cpp 2>&1; then
    ./sweep_serial > /dev/null && echo "   ok - the no-OpenMP build passes the same suite" || { ./sweep_serial | tail -20; fail=1; }
else
    echo "  ERROR: sweep_smoke.cpp did not compile without -fopenmp"; fail=1
fi
rm -f sweep_serial

echo
echo "== mutation checks: the parallel sweep must reject each way of getting it wrong =="
# Both mutations go into the SLICE, never into the shipped header. Each is a plausible
# version of the code, and each breaks one of the two properties the sweep rests on that
# no ordinary result check would notice.
#
# sweepMutant <sed-expression> <what it breaks>
sweepMutant() {
    local expr=$1 what=$2
    cp block_extract.cpp block_extract.orig
    sed -i "$expr" block_extract.cpp
    if cmp -s block_extract.cpp block_extract.orig; then
        echo "  ERROR: the mutation did not apply [$what] - update the sed pattern"; fail=1
        mv -f block_extract.orig block_extract.cpp
        return 1
    fi

    if ! g++ $CXXFLAGS -fopenmp -pthread -o sweep_mutant sweep_smoke.cpp 2>/dev/null; then
        echo "  ERROR: the mutant did not compile [$what] - the mutation is malformed"; fail=1
    elif ./sweep_mutant > /dev/null 2>&1; then
        echo "  ERROR: the mutant passed [$what] - that property is not being tested"; fail=1
    else
        echo "   ok - caught: $what"
    fi

    rm -f sweep_mutant
    mv -f block_extract.orig block_extract.cpp
}

# The items are concatenated in whatever order suits the loop rather than in planning
# order. It still finds every pair; it just hands them back in an order that depends on
# how the work was cut up, and the grouping downstream is order-dependent by design.
sweepMutant 's|^           for ( int i = 0 ; i < nItems ; i++)$|           for ( int i = nItems - 1 ; i >= 0 ; i--)|' \
    "the pairs are concatenated in item order no longer"
# reserve() asked for exactly what is needed, which is what the sweep used to do: correct,
# and quadratic in the number of pairs.
sweepMutant 's|    dupesPairsList.reserve(cap);|    dupesPairsList.reserve(need);|' \
    "the pair list re-allocated once per batch instead of geometrically"

echo
echo "== threshold filter and grouping vs the AHK they replaced =="
if g++ $CXXFLAGS -fopenmp -pthread -o filter_oracle filter_oracle.cpp 2>&1; then
    ./filter_oracle || fail=1
else
    echo "  ERROR: filter_oracle.cpp did not compile"; fail=1
fi

echo
echo "== perceptual hashes vs the AHK that computed them =="
if g++ $CXXFLAGS -Wno-sign-compare -Ishim -fopenmp -pthread -o hash_oracle hash_oracle.cpp -ldl 2>&1; then
    ./hash_oracle || fail=1
else
    echo "  ERROR: hash_oracle.cpp did not compile"; fail=1
fi

echo
echo "== mutation checks: hash_oracle must reject DC leakage, dihedral swaps, and broken wHash/d2Hash =="
hashMutant() {
    local part=$1 expr=$2 what=$3
    cp "$part" "$part.orig"
    sed -i "$expr" "$part"
    if cmp -s "$part" "$part.orig"; then
        echo "  ERROR: the mutation did not apply [$what] - update the sed pattern"; fail=1
        mv -f "$part.orig" "$part"
        return 1
    fi

    if ! g++ $CXXFLAGS -Wno-sign-compare -Ishim -fopenmp -pthread -o hash_mutant hash_oracle.cpp -ldl 2>/dev/null; then
        echo "  ERROR: the mutant did not compile [$what] - the mutation is malformed"; fail=1
    elif ./hash_mutant > /dev/null 2>&1; then
        echo "  ERROR: the mutant passed [$what] - that property is not being tested"; fail=1
    else
        echo "   ok - caught: $what"
    fi

    rm -f hash_mutant
    mv -f "$part.orig" "$part"
}
hashMutant dct_extract.cpp 's|const int ue = k \* 2 + 2;|const int ue = k * 2;|' \
    "DC frequency u=0 leaked back into the pHash DCT table"
hashMutant dct_extract.cpp 's|for (int i = 0; i < n; i++)|for (int i = 1; i < n; i++)|' \
    "mean mode skipped the first AC coefficient (1,1)"
hashMutant dct_extract.cpp 's#if (f2\[tidx\] > t2) h5 |= bit;#if (f1[tidx] > t1) h5 |= bit;#' \
    "dihedral Rot90 CW swapped with Rot270 CW"
hashMutant query_extract.cpp 's|const int radial = 4 \* innerSum - totalSum;|const int radial = 0;|' \
    "wHash radial 64th bit dropped"
hashMutant query_extract.cpp 's|((vgrid\[r\]\[c\] < vgrid\[r + 1\]\[c\]) ? 1ull : 0ull)|0ull|' \
    "dHash 2D vertical gradient half dropped"

echo
echo "== fingerprint collector: compiles, and its statistics match the AHK =="
# dupes-pixels.h is #included into qpv-main.cpp after gdiplus, wincodec and thumbs-pool.h.
# shim/pixels-env.h stands in for all of that, so the collector is compiled VERBATIM here
# rather than transcribed - which is the only chance to catch a type error in it before the
# MSVC box sees it.
if g++ $CXXFLAGS -Wno-sign-compare -Ishim -o pixels_smoke pixels_smoke.cpp -ldl -lpthread 2>&1; then
    ./pixels_smoke || fail=1
else
    echo "  ERROR: pixels_smoke.cpp did not compile"; fail=1
fi

echo
echo "== the decode throttle both worker pools share =="
# One slot while the machine is short of memory, and a waiter that is always let through
# afterwards. Both pools stop dead without the second property, and the collection pool did.
if g++ $CXXFLAGS -pthread -o throttle_slots throttle_slots.cpp 2>&1; then
    ./throttle_slots || fail=1
else
    echo "  ERROR: throttle_slots.cpp did not compile"; fail=1
fi

echo
echo "== mutation checks: the throttle test must reject each way of getting this wrong =="
# Every mutation goes into the SLICE, never into the shipped header, and each one is a
# plausible version of the code that the test has to notice. One that still passes means
# the property it stands for is not actually being tested.
#
# throttleMutant <part-file> <sed-expression> <what it breaks>
throttleMutant() {
    local part=$1 expr=$2 what=$3
    cp "$part" "$part.orig"
    sed -i "$expr" "$part"
    if cmp -s "$part" "$part.orig"; then
        echo "  ERROR: the mutation did not apply [$what] - update the sed pattern"; fail=1
        mv -f "$part.orig" "$part"
        return 1
    fi

    if ! g++ $CXXFLAGS -pthread -o throttle_mutant throttle_slots.cpp 2>/dev/null; then
        echo "  ERROR: the mutant did not compile [$what] - the mutation is malformed"; fail=1
    elif ./throttle_mutant > /dev/null 2>&1; then
        echo "  ERROR: the mutant passed [$what] - that property is not being tested"; fail=1
    else
        echo "   ok - caught: $what"
    fi

    rm -f throttle_mutant
    mv -f "$part.orig" "$part"
}

# two decodes at once under memory pressure, which is the state this exists to prevent
throttleMutant slots_extract.part 's|if (active>=cap)|if (active>=cap + 1)|' \
    "a second decode allowed while the machine is short of memory"
# the throttle lifted at the same reading that turned it on - the flapping this used to do
throttleMutant mem_sample.part 's|ms.dwMemoryLoad    <= TP_MEM_LOAD_LOW|ms.dwMemoryLoad    < TP_MEM_LOAD_HIGH|' \
    "no hysteresis: the throttle lifted at the reading that turned it on"
# every waiting worker let through on the first good reading, all starting a decoder at once
throttleMutant mem_sample.part 's|tpSlotCap.store(cap + 1, std::memory_order_release);|tpSlotCap.store(TP_SLOT_CAP_MAX, std::memory_order_release);|' \
    "the full worker count restored in one step instead of one decode per reading"
# and the fairness: a worker that just released a slot walking straight back into it
throttleMutant slots_extract.part 's|return tpSlotWaiters.load(std::memory_order_acquire)==0 \&\& tpTryTakeJobSlot();|return tpTryTakeJobSlot();|' \
    "arrivals allowed to barge past the workers already queued"

echo
echo "== the GDI+ loader of the two worker pools =="
# The third loader of the product: EMF, WMF and the GIFs FreeImage refuses and WIC cannot
# decode. thumbs-pool.h never reaches a compiler on this box, so this is the only thing that
# type-checks it before MSVC does - and it pins the two rules a reader cannot see: the file
# backed bitmap is disposed [it holds a lock on the file] and the frame is selected before
# the size is read.
if g++ $CXXFLAGS -o gdip_loader gdip_loader.cpp 2>&1; then
    ./gdip_loader || fail=1
else
    echo "  ERROR: gdip_loader.cpp did not compile"; fail=1
fi

echo
echo "== mutation check: the GDI+ loader must hand back a copy, not the file =="
# Returns the file-backed bitmap itself. It looks like an optimisation - one allocation
# fewer - and it leaves every file the loader ever touched locked for as long as the
# thumbnail lives, which is what GDIbmpFileConnected exists to avoid in the AHK.
cp gdip_loader.part gdip_loader.orig
sed -i 's|    Gdiplus::GpBitmap \*out = tpGdipResizeCopy(loaded, outW, outH, interpolation);|    Gdiplus::GpBitmap *out = loaded;|' gdip_loader.part
if ! cmp -s gdip_loader.part gdip_loader.orig; then
    g++ $CXXFLAGS -o gdip_mutant gdip_loader.cpp 2>/dev/null
    if ./gdip_mutant > /dev/null 2>&1; then
        echo "  ERROR: the mutant passed - the test proves nothing"; fail=1
    else
        echo "   ok - the mutant is caught (the file-backed bitmap is handed straight back)"
    fi
    rm -f gdip_mutant
else
    echo "  ERROR: the mutation did not apply - update the sed pattern"; fail=1
fi
mv -f gdip_loader.orig gdip_loader.part

echo
echo "== the FreeImage loader of the two worker pools, against the real FreeImage =="
# tpFIMthumb() and the tone mapping decision FIMapplyToneMapper() makes in the viewer, run
# against the Linux build of the FreeImage fork QPV ships - checked out and built next to this
# repository, or wherever QPV_FREEIMAGE_DIR says. Skipped without it: the fork's sample images
# and FreeImage_MustTonemap() are what is being tested against.
fimDir=${QPV_FREEIMAGE_DIR:-}
if [ -z "$fimDir" ]; then
    gitCommon=$(git rev-parse --path-format=absolute --git-common-dir 2>/dev/null)
    [ -n "$gitCommon" ] && fimDir="$(dirname "$gitCommon")/../FreeImage-library"
fi
fimSo=$(ls -t "$fimDir"/Dist/libfreeimage-*.so 2>/dev/null | head -1)
if [ -z "$fimSo" ]; then
    echo "  SKIPPED: no FreeImage fork build found (set QPV_FREEIMAGE_DIR to its checkout)"
elif g++ $CXXFLAGS -Ishim/fim -o fim_thumb fim_thumb.cpp -ldl -lpthread 2>&1; then
    mkdir -p fim_thumb_out
    QPV_FREEIMAGE_SO="$fimSo" ./fim_thumb "$fimDir" fim_thumb_out
    case $? in
      0) ;;
      2) echo "  SKIPPED: $fimSo predates FreeImage_MustTonemap()"; fimSo="" ;;
      *) fail=1 ;;
    esac
else
    echo "  ERROR: fim_thumb.cpp did not compile"; fail=1
fi

if [ -n "$fimSo" ] && [ -x fim_thumb ]; then
    echo
    echo "== mutation check: the FreeImage loader must reject a misplaced tone mapping decision =="
    #   A - the verdict asked of the thumbnail: the rescale dropped the ICC profile and the CICP
    #       tag, so a PQ image is shown as its code values and a colour managed RAW is tone
    #       mapped a second time;
    #   B - a PQ image tone mapped without being linearised first;
    #   C - UINT16 asked for a verdict, which LoadFimFile() never does;
    #   D - userPerformColorManagement never reaching the decoder;
    #   E - a PQ image linearised in its own primaries, BT.2020's, then shown as sRGB;
    #   F - a float or scalar image that is not tone mapped handed on as it is: GDI+ reads its
    #       bytes as colours;
    #   G - " (TONE-MAPPABLE)" decided by the format and the bit depth, not by the verdict: a
    #       RAW colour managed on load is marked although no option tone maps it;
    #   H - a low quality RAW not marked with colour management on, although high quality would
    #       tone map it before the display's colours;
    #   I - a linear RAW colour managed on load, so never tone mapped;
    #   J - a tone mapped thumbnail left in sRGB's colours on a wide gamut display;
    #   K - a linear RAW that is not tone mapped left without the display's colours;
    #   L - the pages left uncounted: a multi-page file is recorded as one page;
    #   M - APNG left out of the multi-page formats;
    #   N - a JPEG turned by its Exif orientation.
    cp fim_loader.part fim_loader.orig
    for mutant in A B C D E F G H I J K L M N; do
        cp fim_loader.orig fim_loader.part
        extra=""
        case $mutant in
          A) sed -i 's|    const int verdict = tpFIMtoneMapVerdict(dib, GFT);|    const int verdict = tpFIMtoneMapVerdictOnThumb(dib, GFT);|' fim_loader.part
             extra="-DQPV_FIM_MUTANT"; label="the verdict taken on the thumbnail" ;;
          B) sed -i 's|    if (toneMap \&\& verdict==FITM_PQ \&\& FIM.ConvertToLinear!=NULL)|    if (false \&\& toneMap)|' fim_loader.part
             label="PQ code values tone mapped as they are" ;;
          C) sed -i '/    if (FIM.GetImageType(dib)==FIT_UINT16)/{N;d;}' fim_loader.part
             label="UINT16 given a verdict" ;;
          D) sed -i 's|       loadArgs \|= FIF_LOAD_DISPLAY_ICC;|       ;|' fim_loader.part
             label="FIF_LOAD_DISPLAY_ICC left out" ;;
          E) sed -i 's|FIM.ConvertToLinear(dib, FI_LINEAR_SRGB_PRIMARIES)|FIM.ConvertToLinear(dib, 0)|' fim_loader.part
             label="PQ linearised in BT.2020's primaries" ;;
          F) sed -i 's|    if (!toneMap \&\& loadedType>=FIT_INT16 \&\& loadedType<=FIT_COMPLEX)|    if (false)|' fim_loader.part
             label="float and scalar images left as they are" ;;
          G) sed -i 's/       if (verdict==FITM_OPTIONAL || verdict==FITM_REQUIRED || verdict==FITM_PQ)/       if ((GFT==FIF_PFM || GFT==FIF_RAW || GFT==FIF_JXR || GFT==FIF_HDR || GFT==FIF_EXR) \&\& fimSrcBPP>32)/' fim_loader.part
             label="the marker decided by the format and the bit depth" ;;
          H) sed -i 's/(cfg->colorManage!=1 || FIM.ApplyDisplayICCProfile!=NULL)/(cfg->colorManage!=1)/' fim_loader.part
             label="a colour managed low quality RAW left unmarked" ;;
          I) sed -i 's|    if (displayICC==1)|    if (displayICC!=0)|' fim_loader.part
             label="a linear RAW colour managed on load" ;;
          J) sed -i 's/       if ((displayICC==2 || (displayICC==1 \&\& keptLight)) \&\& FIM.ApplyDisplayICCProfile!=NULL)/       if (false)/' fim_loader.part
             label="tone mapped thumbnails left in sRGB's colours" ;;
          K) sed -i 's|    if (displayICC==2 \&\& !toneMap)|    if (false)|' fim_loader.part
             label="an untone mapped linear RAW left without the display's colours" ;;
          L) sed -i 's|       meta->frames = tpFIMpageCount(GFT, path);|       meta->frames = 1;|' fim_loader.part
             label="the pages left uncounted" ;;
          M) sed -i 's/ \&\& GFT!=FIF_APNG//' fim_loader.part
             label="APNG left out of the multi-page formats" ;;
          N) sed -i 's|    // a JPEG loads as stored: no loader of QPV turns it by its Exif orientation|    else if (GFT==FIF_JPEG) loadArgs = 0x0008;|' fim_loader.part
             label="a JPEG turned by its Exif orientation" ;;
        esac

        if cmp -s fim_loader.part fim_loader.orig; then
            echo "  ERROR: mutant $mutant did not apply - the sed pattern no longer matches"; fail=1
            continue
        fi

        g++ $CXXFLAGS -Ishim/fim $extra -o fim_mutant fim_thumb.cpp -ldl -lpthread 2>/dev/null
        if QPV_FREEIMAGE_SO="$fimSo" ./fim_mutant "$fimDir" fim_thumb_out > /dev/null 2>&1; then
            echo "  ERROR: mutant $mutant passed ($label) - the test proves nothing"; fail=1
        else
            echo "   ok - mutant $mutant is caught ($label)"
        fi
        rm -f fim_mutant
    done
    mv -f fim_loader.orig fim_loader.part
fi

echo
echo "== WIC colour management in the thumbnails pool and the viewer =="
# The colour transform tpWICload() builds per call, against fake WIC objects that keep real
# reference counts: which frames get one, that it is read by the scaler and never sits under
# it, that every failure ends in a plain decode, and that nothing leaks or is released twice.
# The viewer's applyColorManagement() is run too, for its fallbacks.
if g++ $CXXFLAGS -Wno-unused-function -Wno-unused-variable -o wic_icm wic_icm.cpp 2>&1; then
    ./wic_icm || fail=1
else
    echo "  ERROR: wic_icm.cpp did not compile"; fail=1
fi

echo
echo "== mutation check: WIC colour management must keep its failures harmless =="
#   A - a chain that cannot read the transform is not decoded again without it;
#   B - the scaler reads the frame, past the transform that was built;
#   C - the transform is never released;
#   D - an EXIF sRGB frame is given a transform, and loses its scaled decode for nothing;
#   E - applyColorManagement() falls back on a colour context CreateColorContext() never made;
#   F - applyColorManagement() takes an untagged 64bppRGBA image for Adobe RGB;
#   G - so does the pool.
cp wic_loader.part wic_loader.orig
cp icm_viewer.part icm_viewer.orig
for mutant in A B C D E F G; do
    cp wic_loader.orig wic_loader.part
    cp icm_viewer.orig icm_viewer.part
    target=wic_loader
    case $mutant in
      A) sed -i 's|    if (retryPlain)|    if (false \&\& retryPlain)|' wic_loader.part
         label="no plain decode after a failed transform" ;;
      B) sed -i 's|HRESULT hrs = WICguardedScalerInit(pScaler, pSource, nSize\[0\], nSize\[1\], mode, \&sehCode);|HRESULT hrs = WICguardedScalerInit(pScaler, pFrame, nSize[0], nSize[1], mode, \&sehCode);|' wic_loader.part
         label="the scaler reads the frame past the transform" ;;
      C) sed -i '/^    WICsafeRelease(pTransform);$/d' wic_loader.part
         label="the transform leaked" ;;
      D) sed -i 's|              skip = 1;|              skip = 0;|' wic_loader.part
         label="EXIF sRGB given a transform" ;;
      E) target=icm_viewer
         sed -i 's|if (isCMYKimg==1 \&\& pSrcColorContext!=NULL) {|if (isCMYKimg==1) {|' icm_viewer.part
         label="the viewer dereferences a context that was never made" ;;
      F) target=icm_viewer
         sed -i 's|if (isCMYKimg==1 \&\& pSrcColorContext!=NULL) {|if (sFmt==GUID_WICPixelFormat64bppRGBA \&\& pSrcColorContext!=NULL) { hr = pSrcColorContext->InitializeFromExifColorSpace(2); } else if (isCMYKimg==1 \&\& pSrcColorContext!=NULL) {|' icm_viewer.part
         label="the viewer takes untagged 64bppRGBA for Adobe RGB" ;;
      G) sed -i 's|hr = (isCMYK \&\& pSrcContext!=NULL) ? pSrcContext->InitializeFromExifColorSpace(5) : E_FAIL;|hr = (pSrcContext!=NULL) ? pSrcContext->InitializeFromExifColorSpace(isCMYK ? 5 : 2) : E_FAIL;|' wic_loader.part
         label="the pool takes untagged RGB for Adobe RGB" ;;
    esac

    if cmp -s $target.part $target.orig; then
        echo "  ERROR: mutant $mutant did not apply - the sed pattern no longer matches"; fail=1
        continue
    fi

    g++ $CXXFLAGS -Wno-unused-function -Wno-unused-variable -o wic_mutant wic_icm.cpp 2>/dev/null
    # mutant E is a NULL dereference: it is caught by the crash, not by a FAILED line
    if ./wic_mutant > /dev/null 2>&1; then
        echo "  ERROR: mutant $mutant passed ($label) - the test proves nothing"; fail=1
    else
        echo "   ok - mutant $mutant is caught ($label)"
    fi
    rm -f wic_mutant
done
mv -f wic_loader.orig wic_loader.part
mv -f icm_viewer.orig icm_viewer.part

echo
echo "== the records the thumbnails pool shares with AutoHotkey =="
# Nothing else pins these: the AHK walks thumbsPoolFetch()'s array with a stride and byte
# offsets it writes out by hand, so a field inserted in ThumbResult compiles and then hands
# AHK a bitmap pointer read out of the middle of another record.
if g++ $CXXFLAGS -o thumbs_record thumbs_record.cpp 2>&1; then
    ./thumbs_record || fail=1
else
    echo "  ERROR: thumbs_record.cpp did not compile"; fail=1
fi

echo
echo "== mutation check: the collector must reject wrong maths and a wedged pool =="
# Both mutants go into a COPY - the shipped header is never edited, so an interrupted run
# cannot leave it broken.
#   A - drops the "- 1" from the mean, which is the one term that looks like an off-by-one
#       and is not: sumTotalBr accumulates (level + 1) so the /256 maps level 255 to
#       exactly 1.0;
#   B - restores the memory throttle the pool shipped with, which waited on a count that
#       included the waiting worker itself. It bites only while memory is tight, which is
#       why it survived every other test in the file: with every worker holding a job,
#       dpState.inFlight never falls back to 1, no decode ever starts, dupesPixStep() never
#       reports the pool idle, and collectImgDataViaPool() sits on "0 / N ( 0% )" for ever.
for mutant in A B C; do
    case $mutant in
      A) sed 's|const double avgu     = (double)sumTotalBr/totalPixelz - 1.0;|const double avgu     = (double)sumTotalBr/totalPixelz;|' \
             ../lib/dupes-pixels.h > pixels_mutant.h
         label="the mean is computed without its offset" ;;
      B) sed 's|    return tpWaitForJobSlot(\[jobGeneration\] {|    while (tpMemoryIsTight() \&\& dpState.inFlight > 1)\n       std::this_thread::sleep_for(std::chrono::milliseconds(2));\n    return tpWaitForJobSlot([jobGeneration] {|' \
             ../lib/dupes-pixels.h > pixels_mutant.h
         label="a worker waits for a count that includes itself" ;;
      C) sed 's|(2126 \* (int)px\[2\] + 7152 \* (int)px\[1\] + 722 \* (int)px\[0\] + 5000) / 10000|(std::max({(int)px[2], (int)px[1], (int)px[0]}) + std::min({(int)px[2], (int)px[1], (int)px[0]})) / 2|' \
             ../lib/dupes-pixels.h > pixels_mutant.h
         label="desaturation falls back to HSL lightness (max+min)/2" ;;
    esac

    if cmp -s pixels_mutant.h ../lib/dupes-pixels.h; then
        echo "  ERROR: mutant $mutant did not apply - the sed pattern no longer matches"; fail=1
        continue
    fi

    g++ $CXXFLAGS -Wno-sign-compare -Ishim -DQPV_PIXELS_HEADER='"pixels_mutant.h"' -o pixels_mutant pixels_smoke.cpp -ldl -lpthread 2>/dev/null
    # mutant B is a deadlock: it is caught by the wall clock in the test, not by a wrong
    # number, so this one takes the deadline to answer
    if ./pixels_mutant > /dev/null 2>&1; then
        echo "  ERROR: mutant $mutant passed ($label) - the test proves nothing"; fail=1
    else
        echo "   ok - mutant $mutant is caught ($label)"
    fi
    rm -f pixels_mutant
done
rm -f pixels_mutant.h

echo
echo "== ordered-scan grouping vs the self-join it replaced (SQL only) =="
if command -v python3 >/dev/null 2>&1; then
    python3 sql_grouping.py || fail=1
else
    echo "  SKIPPED: python3 not available"
fi

echo
echo "== database import: the fingerprints survive the renumbering =="
if command -v python3 >/dev/null 2>&1; then
    python3 import_merge.py || fail=1
else
    echo "  SKIPPED: python3 not available"
fi

echo
echo "== candidate query engine, against a real SQLite database =="
# sqlite-dynamic.h binds sqlite3 by name at run time, so pointing its LoadLibraryW at
# libsqlite3.so runs the shipped engine against the genuine article rather than a mock.
if ! command -v python3 >/dev/null 2>&1; then
    echo "  SKIPPED: python3 not available to build the test database"
elif ! ls /usr/lib/*/libsqlite3.so.0 >/dev/null 2>&1 && ! ls /usr/lib/libsqlite3.so.0 >/dev/null 2>&1; then
    echo "  SKIPPED: libsqlite3.so.0 not available"
else
    python3 make_test_db.py testdb.sldb || fail=1
    if g++ $CXXFLAGS -Wno-sign-compare -Ishim -fopenmp -pthread -o query_engine query_engine.cpp -ldl 2>&1; then
        ./query_engine testdb.sldb || fail=1
    else
        echo "  ERROR: query_engine.cpp did not compile"; fail=1
    fi

    echo
    echo "== mutation check: the hash loop must reject four regressions =="
    # Four things a passing suite would otherwise say nothing about. The first two only
    # show up on a database holding a fingerprint of the wrong length, and the last two
    # only on one that refuses the writes:
    #   A - answering "nothing left to do" for a batch that was entirely unhashable, which
    #       ended the whole run and reported it as finished;
    #   B - marking those rows with the string "0" instead of an empty hash. "0" is a real
    #       hash value, so it lands them all in one phantom duplicate group.
    #   C - a keyset cursor that never advances. Invisible on a healthy run - the rows
    #       leave the result set as they are written either way - and the whole point of
    #       the cursor, which is that each row is offered exactly once whatever happens
    #       to it.
    #   D - the stall backstop never firing, which is the plain-LIMIT fallback re-reading
    #       the same batch for ever in front of a user who can only press cancel.
    cp query_extract.cpp query_extract.orig
    for mutant in A B C D E F; do
        cp query_extract.orig query_extract.cpp
        case $mutant in
          A) sed -i 's|return sawRow ? dupesHashStillMoving(cursorWas, wroteWas, skippedWas) : 0;|return 0;|' query_extract.cpp
             label="a batch of only unhashable rows ends the run" ;;
          B) sed -i 's|SQ.bind_text16(dupesHashUpd, 1, L"", 0, QPV_SQLITE_STATIC);|SQ.bind_text16(dupesHashUpd, 1, L"0", 2, QPV_SQLITE_STATIC);|' query_extract.cpp
             label="the marker is the string \"0\"" ;;
          C) sed -i 's|if (id > dupesHashCursor)|if (0)|' query_extract.cpp
             label="the keyset cursor never advances" ;;
          D) sed -i 's|if (++dupesHashStall < QPV_HASH_STALL_BATCHES)|if (1)|' query_extract.cpp
             label="a loop that moves nothing is never stopped" ;;
          E) sed -i 's|if (dupesGradientQuality(px) < dupesQCfg.minQuality)|if (0)|' query_extract.cpp
             label="gradient quality filter stops dropping flat images" ;;
          F) sed -i 's|if (wantDih && kept!=i)|if (0)|' query_extract.cpp
             label="keepMask skips compacting dupesScanDihedral" ;;
        esac

        if cmp -s query_extract.cpp query_extract.orig; then
            echo "  ERROR: mutant $mutant did not apply - the anchor no longer matches"; fail=1
            continue
        fi

        g++ $CXXFLAGS -Wno-sign-compare -Ishim -fopenmp -pthread -o query_mutant query_engine.cpp -ldl 2>/dev/null
        if ./query_mutant testdb.sldb > /dev/null 2>&1; then
            echo "  ERROR: mutant $mutant passed ($label) - the test proves nothing"; fail=1
        else
            echo "   ok - mutant $mutant is caught ($label)"
        fi
    done
    mv -f query_extract.orig query_extract.cpp
    rm -f query_mutant
fi

echo
echo "== the PDF writer: document structure, kept JPEGs, placement, the destination =="
# pdf-writer.h is #included into qpv-main.cpp rather than compiled on its own, and all it
# needs from windows.h is a handful of file calls, which shim/pdf-env.h maps onto POSIX; so
# pdf_writer.cpp compiles the whole shipped file VERBATIM. With pdftoppm installed, the test
# also renders pages.
rm -rf pdf_writer_out
if g++ $CXXFLAGS -o pdf_writer pdf_writer.cpp 2>&1; then
    ./pdf_writer pdf_writer_out || fail=1
else
    echo "  ERROR: pdf_writer.cpp did not compile"; fail=1
fi

echo
echo "== mutation check: the PDF writer's mistakes must be caught =="
# The mutants go into a COPY of pdf-writer.h - the shipped source is never edited, so an
# interrupted run cannot leave it broken.
#   A - orientation 6 drawn with the matrix of orientation 8;
#   B - an xref offset one byte off its object;
#   C - EOI not recognised, so the copy of the scans runs on;
#   D - a page that failed is not rolled back;
#   E - the Exif segment embedded along with the JPEG.
for mutant in A B C D E; do
    case $mutant in
      A) sed 's|case 6:  m\[0\] = 0;  m\[1\] = -h; m\[2\] = w;|case 6:  m[0] = 0;  m[1] = h; m[2] = -w;|' ../lib/pdf-writer.h > pdf_writer_mutant.h
         label="orientation 6 is drawn as 8" ;;
      B) sed 's|w->offsets\[n\] = pdfwTell(w);|w->offsets[n] = pdfwTell(w) + 1;|' ../lib/pdf-writer.h > pdf_writer_mutant.h
         label="an xref offset misses its object" ;;
      C) sed 's|else if (c==0xD9)$|else if (c==0xD9 \&\& false)|' ../lib/pdf-writer.h > pdf_writer_mutant.h
         label="the scans are copied past EOI" ;;
      D) sed 's|^       pdfwRollback(w, mark);|       ;|' ../lib/pdf-writer.h > pdf_writer_mutant.h
         label="a page that failed stays in the file" ;;
      E) sed 's#c==0xE0 || c==0xEE;#c==0xE0 || c==0xEE || c==0xE1;#' ../lib/pdf-writer.h > pdf_writer_mutant.h
         label="Exif is embedded with the JPEG" ;;
    esac

    if cmp -s pdf_writer_mutant.h ../lib/pdf-writer.h; then
        echo "  ERROR: mutant $mutant did not apply - the sed pattern no longer matches"; fail=1
        continue
    fi

    rm -rf pdf_writer_out
    if ! g++ $CXXFLAGS -DQPV_PDF_WRITER_SOURCE='"pdf_writer_mutant.h"' -o pdf_writer_mutant pdf_writer.cpp 2>/dev/null; then
        echo "  ERROR: mutant $mutant did not compile"; fail=1
        continue
    fi
    if ./pdf_writer_mutant pdf_writer_out > /dev/null 2>&1; then
        echo "  ERROR: mutant $mutant passed ($label) - the test proves nothing"; fail=1
    else
        echo "   ok - mutant $mutant is caught ($label)"
    fi
done
rm -rf pdf_writer_mutant pdf_writer_mutant.h pdf_writer_out

if [ "${1:-}" = "--bench" ]; then
    echo
    echo "== MSD benchmark =="
    g++ $CXXFLAGS -o msd_bench msd_bench.cpp 2>&1 && ./msd_bench

    echo
    echo "== duplicate sweep benchmark, at library scale =="
    # -mpopcnt on purpose: the shipped DLL uses the POPCNT instruction whenever the CPU
    # reports it, and without the flag gcc expands __builtin_popcountll into a libgcc call
    # no shipped build ever executes. The correctness tests above stay on the plain SSE2
    # baseline, which is what the DLL is compiled against.
    g++ $CXXFLAGS -mpopcnt -pthread -o sweep_bench sweep_bench.cpp 2>&1 && ./sweep_bench

    echo
    echo "== hash generation benchmark, at library scale =="
    # The measurements the comments around dupesHashStep() and
    # generateSQLimageFingerPrintHash() quote: the keyset cursor against the plain LIMIT
    # and against a keyset with no planner hint, whether each hash is worth a crew, and
    # what the fingerprint decode costs at either end of the compressor range. It builds a
    # 200 000 row database first, so give it a minute.
    if ! ls /usr/lib/*/libsqlite3.so.0 >/dev/null 2>&1 && ! ls /usr/lib/libsqlite3.so.0 >/dev/null 2>&1; then
        echo "  SKIPPED: libsqlite3.so.0 not available"
    else
        g++ $CXXFLAGS -Wno-sign-compare -Ishim -mpopcnt -pthread -o hash_bench hash_bench.cpp -ldl 2>&1 && ./hash_bench
    fi
fi

echo
if [ "$fail" = "0" ]; then
    echo "ALL TESTS PASSED"
else
    echo "SOME TESTS FAILED"
fi
exit $fail

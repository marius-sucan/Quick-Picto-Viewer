# qpvmain.dll tests

`qpvmain.dll` builds only under MSVC on Windows — WIC, Direct2D, OpenMP, `windows.h` — so a
change to it cannot be checked by building the project on a Linux box or in CI. The parts
that carry the meaning are self-contained, though, so these tests slice the functions under
test straight out of the shipped sources and compile *those* against minimal Windows shims.

Most of the suite covers the duplicate-identification pipeline, which is what it was written
for; `pdf_writer.cpp` covers the PDF writer of "Join images into a single file".

The slicing is the point. A scratch copy of an algorithm drifts from the shipped one and
then proves nothing; `run-tests.sh` re-extracts from `../lib/dupes-search.h` on every run and
fails loudly if an anchor stops matching. The markers it anchors on
(`qpv-dupes-block-end`, `qpv-dupes-query-begin`, `qpv-dupes-state-end`, `qpv-dct-block-end`,
`qpv-job-slot-end` and friends) are comments in the sources; leave them there.

`dupes-search.h` is the whole duplicate-identification pipeline in one file — the sweep,
the grouping, the candidate query engine, hash generation, the DCT, and the records
AutoHotkey reads by byte offset. It used to be the middle third of `qpv-main.cpp`, with
the records in `qpv-main.h`, which is why the anchors are worded the way they are.

## Running

```sh
./run-tests.sh            # correctness
./run-tests.sh --bench    # correctness, then the MSD, sweep and hash benchmarks
```

Needs `g++`. `python3` and `libsqlite3.so.0` unlock four more suites; without them those are
skipped rather than failed. Exits non-zero if anything fails.

## What is covered

**`msd_oracle.cpp`** — the shipped `msdScore()`, `znccScore()`, and `decodeFingerprintBlob()`
against independent references: a reimplementation of the retired AHK MSD (`calcMSDvalues()` and
`processPixArrayCharsAsSTR()`) and a two-pass float64 Pearson ZNCC mapped onto `[0..400]`
(`round((1 - zncc) * 200)`). ~3 600 randomised fingerprint pairs per seed across all nine
`graylevelCompressor` levels, over five distributions, plus explicit boundary, linear
brightness/contrast invariance, colour-negative, and degenerate flat cases. Every value must
match exactly — MSD/ZNCC scores are compared against user thresholds on the `[0..400]` scale.

Three details that are easy to get wrong and that this pins down:

- AHK's `Round()` is **half away from zero**, so the port uses `floor(x + 0.5)`, not `rint()`.
- `calcMSDvalues()` divided by `size/2`, not `size`. That looks like a typo and is not: it is
  the scale every stored `userFindDupesMSElvl` is calibrated against.
- `discretizeValue(255, 2)` is **256** and does not fit a byte. The MSD path stores the
  quotient `Round(v/L)` and multiplies the factor back in `msdScore()`, which is exact
  because every difference simply scales by L. Clamping to 255 instead would shift results at
  compressor ≥ 2 — the oracle's reference is deliberately left unclamped so that mistake
  cannot pass.

**The mutation check** — `run-tests.sh` deliberately breaks the sliced `msdScore()` (drops the
gray-scale factor) and requires the oracle to *fail*. An oracle that passes a known-wrong
implementation is worse than no oracle, so this runs on every invocation.

**`sweep_smoke.cpp`** — compiles the whole block from `popcount64()` through the whole-scan
cursor under `-Wall -fopenmp`, so a syntax or type error surfaces here rather than on the
MSVC box, and then exercises the result contract: the fetch drains exactly what the sweep
counted, every pair is under the threshold, a record with no fingerprint scores
`QPV_MSD_NONE` rather than 0 (0 would read as a *perfect* match), MSD-off leaves every score
at the sentinel, and the crop mask never empties out.

The load-bearing test is `scanMatchesPerGroupSweep()`. `dupesScanStep()` walks the whole
candidate set from one entry point under a time budget, with an adaptive block size and a
cursor that is a plain candidate-row index; the only thing keeping that arithmetic honest is
that it must produce, **byte for byte**, what the simple one-group-per-call
`dupesSweepPairs()` produces. That is why `dupesSweepPairs()` is still exported even though
AHK no longer calls it.

The inverted check compares against the hashes of the images' colour negatives that the
caller hands over, the way the flipped hashes are handed over.
`invertedUsesTheGivenNegatives()` pins that both entry points use them and that the check is
off without them, and the large-group cases give negatives that are not plain complements, so
the multi-index probe is held to brute force for them as well.

Two more stages belong to the parallel sweep, which fans a block of candidate rows out
across every core on `std::thread` — not OpenMP; the note above `DupesSweepCtx` says why,
and the short version is that both worker pools of the DLL call `omp_set_num_threads(1)`
when they start and there is no guarantee vcomp keeps that per thread:

- `scanIsThreadCountIndependent()` sweeps one candidate set with teams of 1, 2, 3, 5, 8 and
  the unpinned default (`dupesSweepSetThreads()` is what pins it) and requires all six to be
  byte-identical to the per-group reference. Each item of a block collects into a buffer of
  its own and the buffers are concatenated in **planning** order, never in the order the
  threads finished; the grouping downstream is order-dependent by design, so an output that
  depended on the team size would label the same images into different groups on different
  machines. It also requires the unpinned run to report `dupesScanState.threads > 1` on a
  multi-processor machine — the same number the application's tooltip shows — so a build
  that quietly swept on one core fails here instead of in front of a user.
- `sweepReallocatesRarely()` counts how often `dupesPairsList` changes capacity across 1 500
  appends. `reserve()` honours its request *exactly*, so the `reserve(size() + found)` this
  replaced re-allocated and copied the whole accumulated list on every batch — quadratic in
  the number of pairs, and by a wide margin the most expensive thing the sweep did: 160
  seconds of copying against 1.2 seconds of comparing hashes, on a candidate set that yields
  seven million pairs. Nothing about the *result* changes when that comes back, which is why
  the capacity is what gets watched.

`run-tests.sh` also builds `sweep_smoke.cpp` **without** `-fopenmp` and runs the same suite.
Nothing in the sweep depends on OpenMP any more, and this is what keeps it that way — the
other build has it on, because `qpv-main.cpp` is compiled that way and the header has to be
clean in that translation unit.

One shape of fix is ruled out and worth recording: the crew is created per block and joined
before the block returns, **never parked between blocks**. A pooled version was written
first, and it hung `query_engine` on exit the first time it ran — a DLL has nowhere safe to
join a worker thread at process shutdown, because `ExitProcess` kills every other thread
before the CRT runs this file's static destructors, and `~thread` on a joinable thread calls
`std::terminate`.

**The sweep mutation checks** — two plausible versions of the code that break exactly those
two properties and nothing else: concatenating the items in whatever order suits the loop
rather than in planning order, and going back to an exact `reserve()` per batch.

**`filter_oracle.cpp`** — `dupesApplyFilter()` against a transcription of
`changeHdistLevelCached()` and `sortDupeGroups()`. This is where a difference is invisible:
nothing crashes, the duplicates are simply grouped or ordered slightly differently. Both
modes are fuzzed — the union path (smallest image index always the root, so the grouping
cannot depend on pair arrival order) and the `BreakDupesGroups=1` incremental path, which
deliberately re-labels a group by the distance of the pair being walked and *is* order
dependent.

**`hash_oracle.cpp`** — `dHash`, `pHash`, `wHash` (Haar 32×32, replacing legacy `lHash`), and
`d2Hash` (2D Double-Gradient 32×32) across every compressor level and all three pHash compare
modes, against independent references:

- `pHash` uses pure AC frequencies `(1..8 × 1..8)` (matching `pHash.org` / Meta PDQ): bit 0 has
  balanced entropy rather than being pinned to `1` by DC `(0,0)`, mean mode averages all 64 AC
  terms, and the hash is strictly invariant to constant brightness offsets and 1D ramps.
  `calcPHashDihedral()` and single-DCT `dupesPHashDihedralPosNeg()` are checked bit-for-bit
  against all 8 spatial D4 transforms (`dupesTransform32()`) and their colour negatives
  (`255 - I`) in both median and mean modes, and `dupesCalcGradientQuality()` is checked across
  flat, noisy-flat, ramp, checkerboard, dihedral, and colour-inverted inputs.
- `wHash` (`dupesWHash()`, `hashKind=4`, from `32×32` `big`, packed LSB-first with radial bit 0
  at `(0,0)` and finest level-1 scales at high bits matching `pHash`) is checked bit-for-bit
  against an independent float64 5-level orthonormal Haar DWT + radial center-vs-border
  reference, plus brightness/contrast invariance and 64-bit entropy.
- `d2Hash` (`dupesDHash2D()`, `hashKind=5`, from `32×32` `big`) is checked bit-for-bit against an
  independent continuous area-integral `9×4` + `4×9` double-gradient reference, plus
  brightness/contrast invariance, 64-bit entropy, and horizontal/vertical gradient separation.
- Five mutation checks in `run-tests.sh` catch `u=0` leakage, skipped index `0` in mean mode,
  swapped Rot90/Rot270 dihedral orientations, dropped `wHash` radial bit 0, and dropped `d2Hash`
  vertical gradients.
- `discretizeValue()` returns `Round(v/L)*L` — the **product**, unlike the MSD path — so a
  near-white grey can reach 256 or 258. pHash clamps it to 255 on the way into its byte;
  wrapped, white would hash as black, which a 2D white/black quadrant image checks at levels 2
  to 8.

**`pixels_smoke.cpp`** — `dupes-pixels.h`, the parallel fingerprint / histogram collector,
compiled **verbatim** against `shim/pixels-env.h`. In the real build that header is
`#include`d into `qpv-main.cpp` after gdiplus, wincodec, OpenMP and `thumbs-pool.h`; none of
those exist here, so the shim stands in for the pieces the collector actually touches. That
is the only chance to catch a type error in it before the MSVC box sees it, and the checks
around the compile cover everything that is not an image decoder:

- **the histogram statistics** against a transcription of `calcHistoAvgFile()`, over five
  histogram shapes so the median, mode and rarest-level branches all get walked. Those
  eight numbers are stored, `Round()`ed and then GROUPed on by the duplicate finder, so a
  difference in the last decimal changes which images are called duplicates.
- **perceptual luminance (`dpToLuminance()`)**: BT.709 weights (`0.2126 R + 0.7152 G + 0.0722 B`,
  exact integer rounding) on primaries, secondaries, and neutral greys `0..255` with alpha
  preserved, native `PixelFormat32bppPARGB` zero-copy locking, and fused single-pass 256-bin
  histogram tallying without invoking `GdipBitmapGetHistogram()`.
- **the blue-channel dump**, at the right stride, and `RotateNoneFlipX` mirroring each row.
  The flipped fingerprint is taken from a flipped *bitmap* rather than by reversing the
  unflipped fingerprint, because no resampler that samples at fixed offsets is
  mirror-equivariant — the test says so where it is exact and only where it is exact.
- **one job**: the loader chain, in the order `tpRunJob()` runs it — SVG and PDF to the two
  renderers of their own and to nothing else, then FreeImage for the extensions it claims,
  then WIC for the ones it declares, then GDI+ for everything left over, including whatever
  the loader that did claim the file could not open. A missing file is marked rather than
  handed to a decoder, a file every loader refuses is a decode failure, and the blur is
  applied as the two passes `Gdip_GaussianBlur()` applied. Which loader a file reaches
  decides what its fingerprints are measured on, so this is where a reordering shows up.
- **a high bit depth TIFF FreeImage cannot read**, in both pools: `tpRunJob()` is sliced out
  of `thumbs-pool.h` and runs on the same stand-ins. FreeImage first, WIC is told FreeImage
  had its turn and keeps the file; WIC first, it hands the file over, FreeImage fails, and WIC
  decodes it after all.
- **the properties of the original file** — `imgwidth`, `imgheight`, `imgframes`, `imgdpi`
  and `imgpixfmt` — taken before anything is scaled or converted, and named with the tables
  the interpreter sends through `qpvSetPixelFormatNames()`. The stubbed loaders report a
  source larger than the bitmap they return, so a value read off the 350 pixel intermediate
  instead of the file cannot pass. A WIC attempt that fails and falls through to FreeImage
  must leave nothing of itself in the record either, or the database is told a `.psd` is
  whatever WIC thought before it gave up.
- **`qpvGetPixelFormatName()`**, which is the same naming handed to the *thumbnails* pool
  so that one file gets one spelling however it was decoded. A cached thumbnail file must
  answer nothing at all, and a short buffer must truncate rather than spill.
- **a whole collection run against a real SQLite database**: 3000 rows, three worker
  threads, a 1 ms budget. It asserts that the step loop yields and is re-entered, that every
  readable image is written exactly once, that unreadable ones are marked `isDeleted=1`
  instead of being retried, and that a second pass finds nothing left — which is the
  resumability the collect-data dialog promises, and the property a bare `LIMIT` cursor
  would have broken. An image is handed to a worker and written *later*, so it still
  matches the query while it is being decoded; `dpTopUpQueue()` therefore walks a keyset
  cursor on `imgidu` rather than re-running a plain `LIMIT`.

- **the files only GDI+ reads** — EMF, WMF and the GIFs FreeImage refuses. They reach the
  third loader and are collected; before it existed they reached no decoder at all and the
  collection marked them `isDeleted=1`, which hides an image from the whole library until
  the caches overview revalidates it. The same test covers the `COALESCE` in the UPDATE: a
  loader that cannot name a pixel format — PDFium, GDI+ — must leave `imgpixfmt` as it
  found it, because "collected, and the format is blank" and "never collected" are the same
  thing to `ifnull(imgpixfmt,'')=''` and the single threaded pass would then re-decode those
  files on every run, for ever.

- **a run on a machine that is short of memory**, six workers, driven against a wall clock.
  Decoding then narrows to one image at a time (see `throttle_slots.cpp` below) and the
  point of narrowing rather than stopping is that the run still ends by itself, with every
  readable image collected. `shim/pixels-env.h` drives `tpMemoryIsTight()` for it, since
  nothing else here can make the machine short of memory on demand. The deadline is what
  turns the failure this pins down into a failed check instead of a hung test.

Two mutation checks for it, both applied to a **copy** of the header so an interrupted run
cannot leave the shipped source broken. **A** drops the `- 1` from the mean, which is the one
term that looks like an off-by-one and is not. **B** restores the memory throttle the pool
shipped with: a worker waiting on `dpState.inFlight`, a count raised when the job leaves the
queue and therefore including the waiter itself. With every worker holding an image it never
fell back to 1, no decode ever started, `dupesPixStep()` never reported the pool idle, and
`collectImgDataViaPool()` sat on `0 / N ( 0% )` in front of the user for as long as they let
it. It only bites while memory is tight, which is how it got past every other test here.

**`throttle_slots.cpp`** — the decode throttle both pools share, sliced out of the shipped
`thumbs-pool.h`: the thresholds, `tpMemoryIsTight()`, `tpTryTakeJobSlot()`,
`tpTryTakeJobSlotNow()`, `tpReleaseJobSlot()`, `TpJobSlot` and `tpWaitForJobSlot()`, which
both pools wait in (`dpAcquireJobSlot()` in `dupes-pixels.h` is the collection pool's, with a
wider predicate). One count for the whole DLL is deliberate: `QPV_ShowThumbnails()` is
reached from a timer and lists a page *while* a collection run is in progress, so both pools
decode at the same time, and a counter per pool would let each believe it is alone.

The memory readings and the clock are the test's own, which is what makes any of this
testable at all: `GlobalMemoryStatusEx()` and `GetTickCount64()` are shimmed, so a test can
say what the machine reports and move time forward itself, and a frozen clock keeps the
memory state from changing under the threaded tests. Five properties:

- at most one decode at a time while memory is short, twelve threads taking forty images
  each through the single slot, and a waiter always let through afterwards;
- the throttle is entered and left at **different** readings. Most of the pressure is its
  own doing — the decodes it throttles are what put the machine over the line — so one set
  of thresholds lifts it the moment it has worked, and puts the machine straight back over;
- and it is lifted one decode per reading rather than all at once, for the same reason;
- what turns it on: the percentage, the free physical memory, the commit headroom, and the
  address space left to *this process*, which is the wall the 32 bits build hits while
  `GlobalMemoryStatusEx()` still reports gigabytes free;
- neither pool can lock the other out. A worker that has just released a slot asks for
  another one microseconds later while everybody else is asleep, so it wins any race decided
  by who asks first — the count or the mutex, it makes no difference. Slots are handed out
  in the order the workers queued for them instead.

Four mutation checks, one per property that has a single line to get wrong: a second decode
allowed while the machine is short, the throttle lifted at the reading that turned it on, the
full worker count restored in one step, and arrivals allowed to barge past the queue.

**`gdip_loader.cpp`** — `tpGDIPload()`, the third loader of the product, sliced out of the
shipped `thumbs-pool.h` together with `tpCalcIMGdimensions()` and compiled against
`shim/gdip-env.h`. It exists because EMF and WMF have neither a FreeImage plugin nor a WIC
codec, and a GIF that FreeImage refuses and WIC cannot decode is still drawn in the viewport
by `LoadFileWithGDIp()`; until it was written, both pools ran out of loaders on those files.

The shim maps `__try`/`__except` onto a dead branch rather than dropping them, so both blocks
and the filter expression are type-checked — nothing else here ever puts that code in front
of a compiler. Beyond the compile it pins the two rules a reader cannot see by looking at the
function: the bitmap handed back is a **copy** and the file-backed original is disposed
(`GdipCreateBitmapFromFile()` keeps the file mapped for as long as its bitmap lives — what
`GDIbmpFileConnected` tracks in the AHK — and the copy is also what turns the 8bpp indexed
bitmap a GIF decodes into into the 32bpp one the effects and the histogram need), and the
frame is selected *before* the size is read, because the frames of an animated GIF need not
all be the size of the first. The mutation check hands the file-backed bitmap straight back.
It also checks that `useICM=1` opens the file through `GdipCreateBitmapFromFileICM()`.

**`fim_thumb.cpp`** — `tpFIMthumb()`, the FreeImage loader both pools share, sliced out of the
shipped `thumbs-pool.h` and run against the **real** FreeImage: the Linux build of the fork
QPV ships, bound by the shipped `freeimage-dynamic.h` through `dlopen()` (`shim/fim/windows.h`),
on the fork's own sample images. It runs when the fork is checked out and built next to this
repository, or where `QPV_FREEIMAGE_DIR` points, and is skipped otherwise.

It pins the decision `FIMapplyToneMapper()` makes in the viewer, and where in the loader it
can be made. `FreeImage_MustTonemap()` has to be asked about the bitmap *as loaded*: the
rescale keeps neither the ICC profile nor, through OpenCV, the CICP tag, so asked afterwards a
PQ AVIF reads as display encoded and is shown as its code values, and a RAW that colour
management made display encoded on load is tone mapped a second time. The PQ thumbnail must
equal the one tone mapped from linear light, which is measured, as is the brightness a RAW
gains from the display's colours. `shim/fim-env.h` resizes like OpenCV does, keeping nothing
but the pixels, because a stand-in that kept the metadata would hide exactly that mistake.
The PQ image is linearised in sRGB's primaries: left in BT.2020's and shown as sRGB it loses a
quarter of its colourfulness, which is what the chroma comparison catches, since the channel
means barely move. With colour management on, a RAW decoded at high quality is loaded as
linear light and tone mapped first; `FreeImage_ApplyDisplayICCProfile()` then gives the
thumbnail the display's colours, or, when it is not tone mapped, gives them to the full-size
bitmap before the rescale drops its ICC profile, matching what `FIF_LOAD_DISPLAY_ICC` gives
a library without the function. With a Display P3 display set, the PQ image must still be
tone mapped - the fork's `FIF_LOAD_DISPLAY_ICC` leaves PQ alone - and the tone mapped
thumbnails of the PQ image, the OpenEXR image and the RAW must then be converted to it. Float and integer one-channel images that
are not tone mapped must come back as an even grey ramp: handed on as they are, GDI+ reads
their bytes as colours. The ` (TONE-MAPPABLE)` marker follows the verdict too: a RAW colour
managed on load carries none, because no option tone maps it, and a low quality RAW is marked
unless colour management could only come on load. The eleven mutants take the verdict from the
thumbnail, skip the linearisation, give UINT16 a verdict, leave `FIF_LOAD_DISPLAY_ICC` out,
linearise in BT.2020's primaries, hand float images on unconverted, mark by format and bit
depth, leave a colour managed low quality RAW unmarked, colour manage a linear RAW on load,
leave tone mapped thumbnails in sRGB's colours, and leave a linear RAW that is not tone mapped
without the display's colours.

It also counts the pages of the eight formats `LoadFimFile()` opens as multi-page: a TIFF, a
GIF, a WebP, an MNG, an AVIF sequence, a HEIF collection, a JPEG XL animation and an APNG it
writes, with a still JPEG XL and a single HEIF image as controls. A JPEG is never opened as
multi-page, and a failed load is not counted. A JPEG of Exif orientation 6 keeps its stored
600x400, loaded without `JPEG_EXIFROTATE`. Three more mutants leave the pages uncounted,
leave APNG out of the multi-page formats, and turn a JPEG by its Exif orientation.

**`wic_icm.cpp`** — the colour transform `tpWICload()` builds when colour management is on,
sliced out of `thumbs-pool.h` together with the WIC guards of `wic-loader.h` and
`adaptImageGivenSize()`, and compiled against `shim/wic-env.h`: the WIC interfaces with the
SDK's signatures, and fakes behind them that keep real reference counts (`HRESULT` is 32 bits
there, or every `FAILED()` is false under LP64). Colour fidelity needs Windows; what is pinned
is the rest. Which frames get a transform: an embedded profile, a non-sRGB EXIF colour space,
the fallbacks `applyColorManagement()` applies, not EXIF sRGB. Where it sits: on the frame,
read by the scaler, never under a scaler that interpolates. That every failure, including
a transform that only fails in `CopyPixels()`, ends as a plain thumbnail rather than a failed
or a full size one. And that each decode releases every object it made, exactly once. The
viewer's own `applyColorManagement()` is sliced in too, with `wic-loader.h`'s `SafeRelease()`,
and driven the way `LoadWICimage()` drives it, cleanup call included: an untagged RGB image is
sRGB and gets no transform, and a failed `CreateColorContext()` leaves nothing to fall back
on, which the code it replaced dereferenced. The mutants drop the plain retry, let the scaler
read the frame past the transform, leak the transform, give EXIF sRGB a transform, restore
that dereference (caught by the crash), and take untagged RGB for Adobe RGB in the viewer and
in the pool.

**`thumbs_record.cpp`** — the layout of `ThumbResult` and `ThumbsPoolState`, sliced out of
the shipped `thumbs-pool.h`. Nothing else pins them: `thumbsPoolFetch()` fills an array of
records and `QPV_ThumbsPoolDrain()` / `poolRecordImgProps()` / `QPV_ThumbsPoolPending()`
walk it with a stride and byte offsets written out by hand in the AHK. A field inserted in
the middle of `ThumbResult` compiles perfectly and then hands AutoHotkey a GDI+ bitmap
pointer read out of the middle of the next record. Every offset asserted here appears as a
literal in `quick-picto-viewer.ahk`; when this test fails, the AHK is what has to change —
and `initThumbsPool()` refuses a `qpvmain.dll` that predates the current record, because a
version mismatch is the same corruption from the other side.

**`pdf_writer.cpp`** — the PDF writer behind "Join images into a single file". This one does
not slice: `pdf-writer.h` is `#include`d into `qpv-main.cpp` rather than compiled on its own,
and all it needs from `windows.h` is a handful of file calls, which `shim/pdf-env.h` maps onto
POSIX. So the whole shipped file is compiled **verbatim** — no anchors, nothing to drift. The
GDI+ and OpenCV half of `PdfWriterAddBitmap()` stays in `qpv-main.cpp` and is not covered; the
page it hands over, `pdfwAddJpegData()`, is.

The writer streams: every page goes to `<destination>.part` as it is added, and only a
finished document replaces the destination. What the test pins:

- the file a reader walks: every xref offset lands on its own object, every stream is as long
  as its `/Length` says, the page tree counts every page. Offsets are kept in 64 bits; an
  offset past 4 GiB still fits the ten digits of an xref entry, and one past them makes the
  document fail rather than come out corrupt;
- rollback: a page that fails half way — a JPEG without EOI, 3 MB of scan data of which part
  had already been flushed to disk — leaves no byte and no object behind;
- kept JPEGs are embedded byte for byte, minus what a decoder does not need: Exif, XMP,
  comments and Photoshop segments are dropped, an ICC profile becomes an `ICCBased` colour
  space written once per document, and the copy stops at EOI, so a video or a second image
  appended to the file stays out. Arithmetic, lossless and 12-bit coding, CMYK, and RGB that
  only the component IDs mark as such are refused, so AHK decodes those files instead;
- the eight EXIF orientations are drawn with the right matrix, and with `pdftoppm` installed
  the pages are rendered and their four coloured quadrants checked;
- the destination: left alone when the document is abandoned or the disk fills up, refused
  up front when another program holds it open, and replaced only by a complete file.

The JPEGs come from a small encoder in the test itself — baseline, progressive, greyscale and
with restart markers — so no image library is needed.

**The mutation check** — `run-tests.sh` puts five mistakes into a *copy* of `pdf-writer.h`
(orientation 6 drawn as 8, an xref offset one byte off, EOI not recognised, no rollback, Exif
kept) and requires the test to fail on each. The `QPV_PDF_WRITER_SOURCE` define exists for
that; it defaults to the shipped file.

**`import_merge.py`** — the database import, executed by SQLite rather than simulated.
`importSLDBintoSLDB()` renumbers every `imgidu`, so fingerprints keyed by it have to be
re-keyed: the old side table is set aside, the imported database is `ATTACH`ed, and one
`INSERT ... SELECT` with a `COALESCE` per column puts them back. The `COALESCE` is what
makes a file present in **both** databases take the imported fingerprint where it has one
and keep the existing one where it does not — the same rule the merge applies to every
other column. That branch could not fire until 2026-08-10: such a file used to get a second
plan slot, so the merge looked its main row up at an index nothing had filled, wrote the
imported record alone, and had it rejected by `UNIQUE (fullPath)`. This test is what says
that is over.

**`sql_grouping.py`** — the ordered-scan grouping against the self-join it replaced, over
every column set the Find Duplicates panel can build and four precisions, on a synthetic
database with the real `images` schema. `keyEquals()` in it is the specification the C++
`buildRowKey()` implements. It is what turned up the two rules that are easy to miss:

- a row with a **NULL in any grouping column is not a candidate**. The old `ON` clause was a
  chain of `=`, and `NULL = NULL` is NULL rather than true, so no row ever joined to the NULL
  bucket `GROUP BY` had made. Keeping those rows invents enormous phantom groups of
  everything that shares a missing property.
- `imgfile` and `imgpixfmt` are declared `COLLATE NOCASE`, so both the `GROUP BY` and the
  `ORDER BY` fold ASCII case and the key builder has to fold it too.

**`query_engine.cpp`** — the whole candidate-query engine against a *real* SQLite database
(`make_test_db.py` builds one with the real schema). `sqlite-dynamic.h` binds sqlite3 by name
at run time, so `tests/shim/windows.h` points `LoadLibraryW` at `dlopen("libsqlite3.so.0")`
and the shipped engine runs against the genuine article — nothing about it is mocked, only
the loader underneath. Covers the grouping equivalence again (this time through the actual
C++), the row/path/fingerprint/hash round trip through the `imagesPixels` join, the
keep-mask recut, cancellation, and the hash-generation loop end to end: the values land on
the right rows and the batch loop terminates. Cancellation is covered both ways: through
`dupesEngineCancel()`, and through the Escape key that `dupesProgressCB()` polls while
SQLite sorts (the shim's `GetAsyncKeyState` answers its `qpvT_escapeDown` flag), checking
the phase -1 / lastError 0 pair the interpreter uses to tell that stop from a failure.

The colour negatives run end to end as well: images and their exact negatives, hashed by the
generation loop, must meet at distance 0 through the engine's negatives column and the sweep,
for dHash, pHash, wHash and d2Hash at compressor levels 1 and 4, and once more with the flipped hash
and the MSD fingerprint in the same query; a keep mask has to close the negatives' hashes up
with the rows it keeps.

Every hash case runs **twice**, once per query shape, because one `qpvmain.dll` has to serve
both. `generateSQLimageFingerPrintHash()` sends a keyset cursor — `AND images.imgidu>?2
ORDER BY images.imgidu LIMIT ?1` — when the DLL beside it exports `dupesHashHasKeyset()`,
and the plain `LIMIT ?1` when it does not; binding `?2` of a statement that has no `?2` is a
no-op, which is what makes one build work with both. The pairing that would break silently
is the other one: a DLL that never binds `?2` leaves it NULL, `imgidu>NULL` is true of no
row, and the run would hash nothing while reporting success.

The load-bearing case is **a database that refuses every write** (a `BEFORE UPDATE` trigger
that `RAISE(ABORT)`s). The loop ends because rows stop matching the `SELECT`, and only a
successful write makes that happen, so this is the one shape where something else has to
bound the run — and it is the only place the cursor is *observable*: on a healthy run a
cursor that advances and one that stands still produce identical output at very different
cost. With the cursor, every row is offered exactly once and the run reports every one of
them as a failed write; with the plain `LIMIT` the same rows come back until the stall
backstop in `dupesHashStillMoving()` answers -1, which is what stops the loop re-reading,
re-hashing and re-failing the same 512 rows in front of a user who can only press cancel.
Four mutants guard all of it: answering "nothing left to do" for an entirely unhashable
batch, marking those rows `"0"` instead of empty, a cursor that never advances, and a
backstop that never fires.

`wchar_t` is 4 bytes here and 2 on Windows, while sqlite3's `*16` entry points always speak
2-byte UTF-16 — on Windows those coincide, which is exactly why the engine can read
`sqlite3_column_text16()` straight into a `const wchar_t*`. The shim's `GetProcAddress`
returns adapters for the five `*16` functions so the difference stays in the loader.

**`msd_bench.cpp`** — times the SSE2 MSD against a scalar loop. Order of magnitude only:
GCC's inliner is not MSVC's, and this says nothing about the AHK interpreter the port
replaced.

**`sweep_bench.cpp`** — drives `dupesScanStep()` over library-sized candidate sets exactly
the way AHK does, and reports comparisons per second along with how many cores the sweep
actually used (wall time against process CPU time). The three shapes are the ones a real
library produces: hundreds of thousands of groups of two or three (grouping by file size and
megapixels), one group holding most of the library (grouping by aspect ratio and frame
count, which is the fallback the Find Duplicates panel drops to), and a long tail of sizes.
Built with `-mpopcnt` on purpose — the shipped DLL uses the POPCNT instruction whenever
CPUID reports it, and without the flag gcc expands `__builtin_popcountll()` into a libgcc
call no shipped build ever executes. The correctness tests stay on the plain SSE2 baseline.

**`hash_bench.cpp`** — the shipped `dupesHashBegin`/`Step`/`End`, driven the way
`generateSQLimageFingerPrintHash()` drives it, over a synthetic 200 000 image database with
the real schema and the real indexes. It exists because three comments now quote numbers,
and a number in a comment that nobody can reproduce is a number that drifts:

- **the cursor.** Nothing indexes `dHash IS NULL`, so the plain `LIMIT` restarts the scan at
  the first image of the library on every batch and walks past everything already hashed.
  Its batches grow with the run — 2.2 ms to 21 ms — where the cursor's stay in a 0.1 to 4 ms
  band; 4.9 s against 0.8 s for the whole run. The third row is the same keyset query with
  the unary plus removed from `isDeleted`: 36 s, because the planner then drives it off
  `imgsAliveIndex` and sorts the result to satisfy the `ORDER BY`. That is what the plus is
  for, and why it must survive anyone tidying the SQL.
- **the crew.** `dupesSweepSetThreads()` pins the width from outside, so the same pHash run
  is measured on one worker and on all of them: 8.0 s against 2.7 s. Beside it, what one
  image costs each hash — dHash, wHash, d2Hash and pHash — against
  0.15 ms to start and join a crew at all, which is the whole of the argument behind
  `dupesParallelFor()`'s `worthATeam`.
- **the fingerprint decode**, at `graylevelCompressor` 1 and 9. They cost the same now, which
  is the visible half of `discretizeValue()` having become a 256 entry table built once per
  run rather than a divide, a floor and a multiply per byte.

## Conventions

Built with `-O2 -std=c++17 -msse2 -mfpmath=sse` to match the project's x64/SSE2 baseline
(`EnableEnhancedInstructionSet=SSE2` in `qpv-main.vcxproj`, which is why `popcount64()` is
SWAR rather than a POPCNT intrinsic).

`min`/`max` are `windows.h` macros in the real build but `std::` templates under g++ —
equivalent for same-typed arguments, worth remembering if a future test pulls in code that
uses them. `LONG` is typedef'd to `int`, because Windows' `LONG` is 32-bit and `long` here is
not; the `DupesScanState` byte offsets AHK reads depend on it.

Generated extracts, the test database and the binaries are git-ignored; only the harness
sources are tracked.

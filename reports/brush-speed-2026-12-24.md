# The brush: where the time goes, and how to make it faster

2026-12-24. An analysis with options; no application code was changed. Sources read at `9ee8827` (branch development).

**Asked:** ideas and suggestions to further optimize the brush system, to make it faster, from a deep analysis.

**What was done:**

- both paint loops, everything they call per step, and the whole of `lib/paint-brush.h` were read;
- the real application ran under headless Wine (stock AutoHotkey 1.1.37.02, the committed `qpvmain.dll`) with a simulated pointer: 101 strokes, 1,672 steps, with over 70 functions wrapped to log their calls and times;
- the DLL's brush was timed on its own, built with g++, and two faster versions of its paint rows were written and compared with it byte for byte;
- a faster repaint was tried inside a test copy of the application (option A1);
- a timing script for Windows was written, because Wine's window and GDI+ timings do not carry over to your machine (section 7).

Line numbers are those of `quick-picto-viewer.ahk` unless a file is named.

## Words used here

| Word | Meaning |
|---|---|
| dab | one stamp of the brush, one call of `PaintBrushLarge()` |
| step | one round of the paint loop that lays dabs: read the pointer, lay the dabs up to it, repaint |
| viewport | the picture area of the main window |
| layer | one of the transparent windows stacked over the main window |
| push | one `UpdateLayeredWindow()` call: it hands a whole viewport-sized canvas to a layer |
| normal image / huge image | painted as a GDI+ bitmap / painted in place in the FreeImage bitmap (`viewportQPVimage`) |
| airbrush | `BrushToolOverDraw`; when off, the DLL keeps a map of the opacity already laid by the stroke |
| stepping | `BrushToolStepping`, the distance between dabs; NONE is 0 |
| MP | megapixels |

Where a time comes from is always said: **Wine** = the application or the DLL under Wine; **g++** = the DLL's source built on Linux. Both ran on a 4-core i7-7700T. Use them to compare one line with another, not to predict your times.

## 1. The short version

1. **The repaint is the cost, not the painting.** With the default brush on a 12 MP image, a step takes 83 ms (Wine) and the DLL 0.4 ms of it. Each step redraws the whole viewport and pushes three whole layers, even for a 50 px dab.
2. **Repainting only what the dabs touched made a step four times faster:** 81 → 19 ms with the default brush, 16 → 78 steps in the same stroke (Wine, option A1). It needs only the script, no DLL build.
3. **Two overlays are rebuilt at every step.** The navigation box is redrawn from the whole image: on a 100 MP normal image that takes a step from 80 to 327 ms (Wine). The histogram adds 25 to 60 ms per step when zoomed in, and about 40 ms on a fitted huge image (Wine).
4. **The loop's clock is the next limit.** `A_TickCount` moves in steps of 15.6 ms, so the loop cannot pass 40 steps a second with stepping on, or 64 with NONE, even if a step cost nothing (calculated, section 4). Today the repaint hides this; after A1 it will not.
5. ✅ **Every stroke pays for the whole image, even a single click.** A normal image is copied twice at the end of the stroke, a huge one once at its start: 100 MP takes about 400 ms and 56 ms (Wine). Now both kinds copy only the tiles that the stroke touches (C1, C1b, C2).
6. **The DLL matters from about 300 px up.** Its paint rows can be 4.5 to 26 times faster at 300 px and above with byte-identical results (g++, option D1). For small brushes it is already fast enough.
7. **The effects brush wastes over 1 ms on every dab** (Wine) when light or contrast is set, rebuilding two colour tables that do not change during a stroke (option D2).

**What I would do, in this order:**

| Order | Option | What it gives | Where | Result on screen or in the image |
|---|---|---|---|---|
| 1 | A1: repaint only what the dabs touched | the largest gain, for every brush and image | script | same image; tiny preview differences during the stroke |
| 2 | ✅ B1: an exact clock for the loop | up to 65 steps a second instead of 40 | script | denser strokes with stepping NONE |
| 3 | ✅ C1 and C1b: copy and keep only what changed (normal images) | far less memory for the undo levels; no copy of the whole image after a stroke | script | identical |
| 4 | D1: faster paint rows | large solid and soft brushes | DLL | identical |
| 5 | D2 + D3: tables and original pixels once | effects brush; small brushes with Hard light and most of the blend modes after it | DLL | identical |
| 6 | ✅ C2: undo by touched tiles (huge images) | no whole-image copy at the start of a stroke | script | identical |

**This order rests on what a push and a clear cost, and I only know that under Wine,** where they take 60 of the 83 ms. It holds if sections A and B of the timing script (section 7) show whole-layer pushes and clears of several ms on your machine. If they take about 1 ms, the loop's clock is already the limit today: B1, C1 and D1 come first and A1 last. Please run the script before choosing.

If A1 is more than you want to change, A2 and A3 are small edits that give roughly half of its gain.

## 2. What a step does today

After laying its dabs, the loop throws away the cached picture and calls `dummyResizeImageGDIwin()` (:85277-85279), the same full redraw that zooming uses. For every step, whatever the brush size:

| Work | Times per step | ms per step (Wine) |
|---|---|---|
| push a whole layer: picture, live preview, selection and outlines | 3 | 33.2 |
| clear a whole canvas | 3 | 26.5 |
| draw the resized picture on the canvas | 1 | 11.4 |
| resize the visible part of the image (OpenCV, nearest) | 1 | 6.3 |
| copy the canvas into `ViewPortBMPcache` | 1 | 2.4 |
| everything else in the script | | about 3 |
| **the dab itself, `PaintBrushLarge()`** | 1 | **0.4** |

*Default brush (solid, 50 px, stepping NONE), 12 MP image fitted in a 950x723 viewport.*

- **Two of the three pushes show nothing new.** `additionalHUDelements()` (:87353) clears and pushes the live-preview layer, which stays empty for the brush panel, then the selection layer. Nothing on that one follows the pointer: the selection, the symmetry axis, the cloner's source point and the info box all stay as they are during a stroke. Together: 39 of the 81 ms of a redraw (Wine).
- **The new `ViewPortBMPcache` is never used.** The next step throws it away.
- **When zoomed in,** two more clears are added.
- **Huge images** resize with FreeImage, convert to 32 bits and make two copies of the result; a step costs about the same (89 against 80 ms, Wine).

### Costs that depend on the view

| View | Without | With | |
|---|---|---|---|
| navigation box, 12 MP image, zoom 100% | 88 ms | 119 ms | normal |
| navigation box, 100 MP image, zoom 100% | 80 ms | **327 ms** | normal |
| navigation box, 100 MP image, zoom 100% | 90 ms | 105 ms | huge |
| histogram, zoom 100% | 88 ms | 113 ms | normal |
| histogram, zoom 400% | 82 ms | 143 ms | normal |
| histogram, fitted | 87 ms | 126 ms | huge |
| selection visible | 81 ms | 97 ms | normal |

*Median ms per step, Wine.*

- **Navigation box:** `killQPVscreenImgSection()` (:88867) also empties the box's cache, so `coreCreateVPnavBox()` (:83013) draws the whole image into a small box again. On normal images GDI+ does that draw, and it slows down with the image's size.
- **Histogram:** `drawHUDelements()` (:85905) copies the canvas and recounts it at every step on huge images and on any zoomed image. Fitted normal images keep theirs.
- **Info box:** when it is on, each step also checks the file on disk and lays out the text again (`drawinfoBox()`, :80824). Read in the code, not timed.

### Messages that pile up

Each redraw posts five «hide this» messages through `QPV_post()` (:503), each with a timer of its own. The loop runs under `Critical`, so none can run before the stroke ends. After a 3-second stroke of 37 steps, 198 of them ran one after the other (Wine). It costs little at 12 steps a second, but the number grows with the speed gained elsewhere.

### Painting on an alpha mask

`ActDrawAlphaMaskBrushNow()` (:85565) does better: one push per step. Its cost is the host panel's live preview, 52 to 139 ms per step (Wine), most of it in the preview of the fill and colour panels. The visible part of the mask is also copied at each step (:16633, :18781, :55990): 1.1 MP in most of the panels tried, 4.3 MP in the transform panel, where the copy takes 13 of about 60 ms.

## 3. What the DLL costs

Per dab, shipped DLL under Wine, no other load:

| Brush | 20 px | 50 px | 300 px | 990 px |
|---|---|---|---|---|
| solid, airbrush on | 0.03 | 0.05 | 0.5 | 5.7 |
| soft 60, airbrush off | 0.05 | 0.05 | 1.7 | 9.6 |
| the same with Hard light | 0.2 | 0.4 | 2.2 | 13.0 |
| effects: light and contrast | **1.8** | **1.5** | 2.2 | 10.4 |
| effects: blur 25 | 0.2 | 0.2 | 2.0 | **57** |

*ms per dab. The 20 px soft figure is the one taken with a pause between dabs (0.047); without the pause it read 0.19, an outlier.*

A step lays about 4 dabs with a 300 px brush at stepping 10. With both symmetries on it laid up to 30 in the runs, because a slow step has more distance to cover.

**Why the paint rows are slow:** every pixel goes through the general path, meaning the rotated distance in double precision, the opacity map in floating point, and a blend function with several integer divisions. That holds even in the middle of the brush, where the answer is the same for thousands of neighbours, and in areas the stroke has already filled.

**Suspected, measured and cleared** (section 7 says which ones to check on Windows):

- locking the bitmap for each dab: 0.004 ms, no conversion, since the image is already in the format asked for (Wine);
- waking the DLL's threads for small brushes: 0.05 against 0.03 ms after a pause (Wine);
- one DLL call per step instead of one per dab: no gain by itself (g++, byte-identical prototype);
- the selection test for each pixel: 10 to 35% at 300 px and up (g++), not a priority.

## 4. The loop's clock

`dabsDelay` is 15 ms, or 5 ms with stepping NONE (:85047), and is compared with `A_TickCount` (:85129). On Windows that counter normally moves every 15.6 ms, in jumps of 15 or 16:

| Cost of the repaint | Stepping on, today | Stepping on, exact clock | NONE, today | NONE, exact clock |
|---|---|---|---|---|
| 1 to 5 ms | 40 | 65 | 64 | about 187 |
| 12 ms | 40 | 65 | 64 | 81 |
| 20 ms | 40 | 49 | 49 | 49 |
| 30 ms | 33 | 33 | 33 | 33 |

*Steps a second, calculated from the 15.6 ms tick, not measured. Section E of the timing script checks the first row on your machine.*

«Greater than 15» fails when the jump is exactly 15, and the loop then waits for a second tick.

The delay itself is a sensible limit and I do not suggest removing it. The point is that it waits longer than it says.

## 5. The options

Each says where it lives, what supports it, and what to watch for.

### A. Repaint less

**A1. Repaint only what the step's dabs touched.** *Script. Tried in a test copy.*

Instead of the full redraw: take the rectangle the dabs covered, resize only that part, draw it clipped on the canvas, and hand only that rectangle to the picture layer (`UpdateLayeredWindowIndirect()` with a dirty rectangle). The existing full redraw after the stroke puts everything else in order.

| Normal 12 MP image (Wine) | ms per step, today | with A1 | Steps in the stroke, today | with A1 |
|---|---|---|---|---|
| solid 50, fitted | 81 | 19 | 16 | 78 |
| soft 300, fitted | 84 | 24 | 16 | 53 |
| solid 50, zoom 73% | 81 | 20 | 17 | 72 |
| solid 50, zoom 100% | 78 | 18 | 17 | 85 |
| solid 50, zoom 400% | 74 | 18 | 17 | 87 |
| soft 300, zoom 100% | 100 | 97 | 14 | 14 |

The last line does not improve because, at that size, the stepping asks for 73 px of travel before the next step: the pointer sets the pace there, not the repaint. Around 18 ms the loop's clock takes over (B1).

The canvas was compared with a full redraw after eight strokes. At 100% and 400% the picture matched exactly. At fractional zooms about 1% of the pixels differed at worst, at most 74 of 660,000 by more than 8 levels: nearest neighbour picks the next source pixel along some columns. The full redraw at the end removes them.

To watch for:

- The scroll bars and the histogram are on the same canvas, and the test copy painted over them. They must be cut out of the clip.
- Flips, viewport colour effects and the texture background need the full redraw: use A1 when none is active, otherwise do as today.
- Images with alpha need the hatch redrawn inside the rectangle first.
- Symmetry needs a rectangle for each mirrored dab.
- Huge images need the same through `ImageGetResizedRect()`. Not tried.

✅ **A2. Skip the two overlay pushes during a stroke.** *Script, a few lines.* While `whileLoopExec=1` in the brush panel, `drawHUDelements()` would not call `additionalHUDelements()`. That removes 39 of 81 ms (Wine, from the profile), and the navigation box's rebuild with it. The first step of a stroke still draws both layers: the symmetry axis appears with it. In the info box, the memory usage and the refresh speed stay as they are until the stroke ends. A1 includes this.

✅ **A3. Leave the navigation box and the histogram alone during a stroke.** *Script, a few lines.* They refresh when the stroke ends. With both shown on a 100 MP normal image, a step went from 582 to 96 ms (Wine, zoom 100%). If you want the box live, building it with `OpenCV_GdipResizeBitmap()` instead of GDI+ costs 3.5 instead of 50 ms on a 24 MP image (Wine). This helps outside the brush too, whenever the box is built.

✅ **A4. Do not copy the canvas into `ViewPortBMPcache` during a stroke.** *Script, one condition.* Saves 2.4 ms per step at 0.69 MP and 3.5 ms at 2 MP (Wine). The full redraw after the stroke rebuilds it. The copy stays when the view is flipped or has colour effects, and with some backgrounds of transparent images: the redraw needs it there. A1 includes this.

**A5. Do not post the «hide» messages during a stroke.** *Script.* A1 and A2 remove most of them. Otherwise, `QPV_post()` could keep one pending timer for each target.

### B. The loop

✅ **B1. An exact clock.** *Script, about five lines.* `QueryPerformanceCounter` sets `thisZeit` in the loop, with the same 15 and 5 ms. On its own it does nothing visible while a step takes longer than 15 ms. With a 9 ms repaint and a tick of 15.6 ms (both simulated under Wine), a stroke goes from 31 to 52 steps a second with stepping on, and from 62 to 95 with NONE. Bulge and pinch keep the coarse tick: they deform the image at each step, so more steps would make them stronger.

**A1 and B1 change how stepping NONE looks.** NONE lays one dab for each pointer position read, so faster steps mean more dabs and smaller gaps. I expect this to be welcome, but it is a visible change. In airbrush mode the opacity follows the distance travelled (`brushAirFlowOpacity()`, :85536), so the paint should not get darker.

**B2. Read the pointer's path between steps.** *Script.* `GetMouseMovePointsEx()` returns the positions Windows recorded since the last step. A fast curve would then be painted as a curve, not as straight segments. This is about quality more than speed, and matters less once steps are frequent. Try it after A1 and B1.

**B3. Small per-dab work.** *Script.* The script spends 0.1 to 0.3 ms per dab outside the DLL (Wine). Working out the stroke's constants before the loop would save part of it. Only worth it for small brushes with dense stepping, about 20 dabs per step in the runs.

### C. The start and the end of a stroke

| 100 MP image (Wine) | When | Time | Memory |
|---|---|---|---|
| normal: two whole copies (:85306-85307) | after every stroke | about 400 ms | 403 MB kept as an undo level, per stroke |
| huge: copy into the undo buffer (:84944) | before every stroke | 56 ms; 181 ms the first time | one buffer, reused |

The loop does not read the pointer during these, so a quick second stroke can lose its beginning.

✅ **C1. Normal images: copy only what changed into `UserMemBMP`.** *Script.* **Done in `13167b8`:** when the stroke ends, only the tiles of 256x256 px that it reached are exchanged between the painted bitmap and the edited image.

- **On Windows this saves time at the first redraw after the stroke,** not at its end. Your timing script measured 0.004 ms for a copy of 24 MP: the GDI+ of Windows puts the copying off until one of the two bitmaps is locked, even if only for reading, and the next redraw does that. With Microsoft's GDI+ under Wine, that redraw took 113 to 132 ms at 24 MP and 249 to 263 ms at 100 MP. Now it takes 34 to 49 ms at both sizes, like any other redraw.
- **The two bitmaps do hold the same picture when a stroke starts,** in every run. The exception is a view that the private mode or the dithering has altered. The stroke then replaces the whole image, as it did before. (Since `043edda` there is no exception: such a stroke starts from the real picture.)
- **The caches that show the picture** (the reduced copies, the navigation box, the histogram) are renewed with every level, because the two bitmaps now keep their handles.

✅ **C1b. Undo levels that keep only what changed.** *Script.* **Done in `13167b8` and `e5e07e9`,** for every tool that records levels. After nine edits of 600x450 px on a 100 MP image, the app takes 1,000 MB instead of 4,804. Section 9 has the rule for each tool, the checks and the figures.

**C1c. The same for the viewport's copy, after the other tools and after an undo.** *Script, not done.* These still give the viewport a copy of the whole picture, and the first redraw pays for it: 45 to 75 ms at 24 MP and about 205 ms at 100 MP (Microsoft's GDI+ under Wine), as before. The areas are known now, so only they could be copied. The price is safety: today each edit and each undo renews that copy entirely, so nothing wrong in it can last. I would leave it, unless the wait after an edit on large images bothers you.

✅ **C2. Huge images: save tiles as the stroke reaches them.** *Script; no change in the DLL was needed, see `brush-undo-2026-12-25.md`.* The DLL already divides the image into 128x128 tiles for the opacity map. Saving a tile's pixels the first time a dab enters it would replace the whole copy. «Undo» puts the tiles back. The cost then follows the stroke, not the image. By proportion, a click on a 1,000 MP image costs about half a second today.

### D. The DLL

**D1. Faster rows for the solid and soft brushes in Normal mode.** *DLL. Prototype byte-identical on 1,500 random strokes.*

- the middle of the brush, where the mask is constant, is filled 16 pixels at a time;
- pixels already at the stroke's opacity are skipped 16 at a time;
- the soft edge is computed two pixels at a time;
- the opacity arithmetic comes from a table, built when the opacity changes.

| A step of 4 dabs (g++, 8 threads) | 50 px | 300 px | 990 px | 3960 px |
|---|---|---|---|---|
| solid, airbrush on | 0.06 → 0.02 | 1.6 → 0.08 | 18.5 → 0.7 | 245 → 11 |
| solid, airbrush off | 0.03 → 0.02 | 0.8 → 0.08 | 7.8 → 0.5 | 94 → 4 |
| soft 60, airbrush off | 0.07 → 0.06 | 2.0 → 0.4 | 21 → 3.8 | 257 → 44 |
| soft 60, airbrush on, opacity 128 | 0.08 → 0.06 | 2.5 → 0.4 | 27 → 3.5 | 350 → 43 |
| soft 100, airbrush off | 0.09 → 0.07 | 2.9 → 0.5 | 31 → 4.9 | 395 → 58 |

*ms per step, today → prototype.*

The prototype covers 24-bit pixels, which are the huge images without alpha. **Normal images reach the DLL as 32-bit**, so they need a second version: the same arithmetic plus the alpha rules. I expect a similar gain where the image is opaque, but I have not written or tested it. The other brushes, blend modes and selections would keep today's path.

**D2. Build the effects brush's tables once per setting.** *DLL, a few lines.* The brightness and contrast tables, 65,536 entries each, are refilled on every dab (`lib/paint-brush.h`:434-450). Keep the last two settings and refill only when they change. A 20 px dab should go from about 1.5 ms (Wine) to 0.1 ms or less, like the other small brushes. The tables stay as they are, since replacing them with formulas was slower when it was tried earlier.

**D3. Refresh the original pixels only under the dab.** *DLL, a few lines.* With Hard light and the blend modes after it in the list (except Colour dodge, Vivid light and Clip to alpha) and the airbrush off, each dab checks every pixel of all the tiles it touches, one by one (:601-655 of the same file), so a 20 px dab checks at least 16,384 pixels on huge images. Limiting it to the dab's own box is enough. At 20 px today: 0.09 against 0.02 ms on one thread (g++).

**D4. The blur of the effects brush.** *DLL, needs a decision.* 57 ms per dab at 990 px with blur 25 (Wine). Each dab blurs its whole square, though neighbouring dabs overlap by three quarters. Blurring once for a step would save most of it, but dabs of the same step would no longer blur each other's result, so the look changes. I would leave it unless you use the blur brush at large sizes.

### E. Painting on an alpha mask

Its loop stays separate, with its own lock, call and stepping.

**E1. Do not copy the mask in the transform panel.** *Script, one line.* At :16633 the visible part of the mask is copied, then handed to `OpenCV_GdipResizeBitmapARGB()`. That function already accepts a source rectangle, so it can read the mask directly. Saves 13 of about 60 ms per step (Wine). It should give the same pixels; not tested. The copies at :18781 and :55990 cost about 4 ms and serve a GDI+ draw, so they need a closer look first.

**E2. Pace this loop by an exact clock too.** *Script.* It calls `Sleep, 2` at every pass (:85676), which took 10.5 ms under Wine, and then tests `A_TickCount` as well (:85677). Section E of the script shows how long that sleep really is on your machine. Worth it only for the cheap previews (mask only, transform).

**E3. The host panel's preview** is the larger part for the fill and colour panels, 67 to 110 of the 78 to 139 ms a step takes there (Wine). Making it follow only the painted rectangle means changing each panel's preview. I would not start there.

### F. Larger changes, not suggested now

Painting on a thread of its own, or drawing the viewport with Direct2D, would separate the pointer from the repaint. Both mean reworking the canvas and layers that every tool shares. I would only come back to them if A1 and B1 prove insufficient on your machine.

## 6. Decisions for you

1. **Run the timing script first?** It takes half a minute and tells whether A1 deserves the first place. I suggest yes, and to send me the results file.
2. **A1 or A2 + A3?** A1 gains the most and adds a second way to draw the picture. A2 and A3 are a handful of lines for about half the gain. I suggest A1.
3. ✅ **Navigation box and histogram during a stroke:** still until the stroke ends, or live? Decided: still.
4. ✅ **The loop's delay with an exact clock (B1):** keep 15 and 5 ms, or lower the 15? Decided: keep both.
5. ✅ **Whole undo levels on normal images:** keep them (C1 only), or plan C1b as separate work? Decided: C1b, with areas that are swapped and a rule for each tool.
6. **The DLL options:** D1, D2 and D3 together need one build from you. D2 and D3 are small; D1 is the larger one, with a 32-bit version to write. Take all three?

## 7. The timing script for your machine

`reports/brush-bench-2026-12-24/brush-bench.ahk`: run it with AutoHotkey 1.1 (64-bit) from its folder. It takes about half a minute, covers the screen for about two seconds, and writes `brush-bench-results.txt` beside itself. It was tested under Wine only.

| Section | What to look at | What it decides |
|---|---|---|
| A | three whole layers against one 320x320 rectangle | how much A1 gains for you |
| B | whole clears and draws against clipped ones | the same |
| C | the navigation box by GDI+ and by OpenCV; the copy of the whole image; the lock and unlock lines | A3, C1; whether the lock for each dab is as cheap on Windows |
| D | milliseconds per dab, by brush and size, with and without a pause | D1, D2, D3; whether waking the threads is as cheap on Windows |
| E | steps a second the clock allows; the real length of `Sleep, 2` | B1, E2 |

If pushes and clears turn out to cost about 1 ms, use the other order given under the table in section 1.

## 8. What was not run

- Nothing ran on Windows. No Wine or g++ time above is a prediction for your machine.
- g++ is not MSVC, so D1's gain will differ in your build.
- A1 was tried on opaque normal images only: no alpha, flips, viewport effects, symmetry or huge images.
- Options other than A1 and D1 were not built, apart from the single DLL call per step that gained nothing. Their gains come from the measured cost of what they remove.
- Pen input, textures, random position and size, and high-DPI screens were read in the code but not timed.
- Some runs shared the processor. The counts are exact, but the times of the navigation box at 12 MP, the histogram, the selection and the mask panels were taken four runs at a time, so they are somewhat high. A1's before and after were taken two at a time, both under the same load. The rest ran alone.

## 9. Which tools change pixels outside the selection

*Added on 2026-12-26. Sources and line numbers: `f4d2967`. Normal images only. The faults marked ✅ were fixed the same day, one commit for each. After them, the undo levels were changed to keep only what a tool changes (C1b, below).*

**Asked:** does any image editing tool go outside the selection when it is applied? If none did, an undo level could keep only the selection's rectangle (option C1b).

**Yes, so that rectangle is not enough for every tool:**

- **Draw lines, Draw shapes, Paste in place and Transform** go outside with ordinary settings.
- **Flood fill and the brush** do so when they are told to ignore the selection or to work outside it.
- **«Invert selection area»** changes everything but the selection, in every tool that has it.
- **Viewport colour adjustments,** when they are on, are first applied to the whole image, in the same undo level as the tool's own work. Most tools do this.
- **All the other tools stay inside.** Some of them changed one stray row or column in a rare case, which is fixed.

| Word | Meaning |
|---|---|
| box | the selection's rectangle, from `imgSelX1, imgSelY1` to `imgSelX2, imgSelY2` |
| shape | what is selected inside the box: all of it, an ellipse or a custom shape, turned or not |
| undo level | the picture kept for one undo step |

### How it was checked

Every function that records an undo level on normal images was read. The tools then ran in the application under Wine: about 13,900 edits of a 360x240 image, opaque or with transparency, with up to 31 selections (rectangles, ellipses and custom shapes, turned, 2 px thin, across the image's edges). Each undo level was compared with the one before it, byte by byte. As a check of the method, 14 settings were also applied from the real panels, and gave the same pictures as the direct calls.

After the first five fixes, 13,949 edits were run again and compared with the version before them. 12,651 gave the same pictures. The others:

| Edits | Why they differ |
|---|---|
| 558 | the selection is turned or curved: whole pixels now |
| 501 | the tool is random: noise, dissolve |
| 147 | the selection was one pixel short of the whole image: the stray pixel |
| 86 | auto colours: small selections, or levels of the entire image |
| 5 | Transform with the old place erased |
| 1 | a panel had not finished when the first log was written; run again twice, the version before gave the same picture |

After the next five fixes, 13,910 edits were run again against the version before those five. 13,323 gave the same pictures. The others:

| Edits | Why they differ |
|---|---|
| 473 | the tool is random: noise, dissolve |
| 82 | auto colours with the levels of the entire image |
| 6 | auto colours on an ellipse with a hole: the corners around the hole |
| 26 | the brush, inside or outside a turned ellipse: 3 px at the edge of a plain stroke, up to 40 px with smudge |

### Tools that go outside

| Tool | When | How far, in the runs | Stays inside when |
|---|---|---|---|
| Draw lines (panel 30) | «Pen alignment» is Centred or Outside; for some types with Inside too, see below | up to 83 px, pen of 20 px | the pen is Inside and «Crop output» is on |
| Draw shapes (65) | «Pen clipping to shape» is No clipping or Outside | up to 65 px, pen of 20 px | it is Inside |
| Paste in place (24), Transform (31) | «Original image size», if the object does not fit in the box | up to 159 px, object of 200x150 | another size is chosen, or «Crop manipulated image» is on |
| Transform (31) | «Erase the initially selected area»: the place the object came from is cleared | as far as the object was moved | the option is off |
| Flood fill (66), brush (64) | the selection is ignored, or outside is chosen | anywhere | inside is chosen |
| every tool with «Invert selection area» | the option is on | everything but the selection | the option is off |

**Draw lines, with the pen set to Inside:**

| Type | Past the box, pen of 20 px |
|---|---|
| Margins, Rays, Grid, Spiral, centre not moved | none; 1 px if the selection is 2 px thin |
| Mid lines, Diagonals | none, unless the pen is thicker than the selection: up to 29 px (mid lines with a pen of 60 px) |
| a single diagonal, pen of 40 px with square caps | up to 46 px, with most selections |
| Circular / Polar | up to 27 px, mostly when the selection is turned |
| Maurer rose | up to 73 px, at the tips of the petals |
| Rays, Grid, Spiral, centre moved | up to 56 px; 206 px for the spiral «Cone» |
| a free line | up to 41 px |

«Inside» only moves the lines inwards by half the pen. What clips them is «Crop output», for Rays, Grid, Spiral and Polar. In Draw shapes, «Inside» does clip.

The farthest pixels are sharp corners. GDI+ extends a corner to a tip that can reach 5 pen widths past it; the longest one here reached 4.2.

### Changes to the whole image, before the tool's own work

- **Viewport colour adjustments.** `mergeViewPortEffectsImgEditing()` (:18034) applies them to the whole image, and one undo level holds both changes. With blur, text, fill, sharpen and colours, all 86,400 pixels changed. Erase, the flips and the older colours panel (74) do not call it. The brush does if «Auto-apply viewport colour effects to image» is on, which is the default.
- **«Auto-expand canvas».** Paste, Transform, Fill, Insert text, lines and shapes can enlarge the image, so their undo level has another size than the one before. Crop, resize, canvas size and rotation by 90° do the same.
- **A reduced colour depth or a turned view.** `mergeViewPortRotationImgEditing()` (:84801) first records a whole-image level of its own. The tool's level is not affected.

### ✅ Changes nobody can see

Draw lines and Draw shapes blended over the whole image (:23738). With «Swap blended layers» or the blend mode Behind, on an image with transparency, every fully transparent pixel lost the colour hidden under its transparency. Outside the box, 25,236 pixels changed that way, and none of them looked different.

**Fixed in `e5e07e9`:** only the box of the drawn lines is blended. The other pixels keep every byte, so an undo level needs no more than that box.

### ✅ One stray pixel

It happened when the selection was a rectangle that started at the image's top left corner, or 1 px from it, and left out only the last column, the last row or both. These tools then changed that last column and row too: erase, invert, grey, the flips, colours (74, 89 and the viewport's), sharpen, symmetry, and the zoom, horizontal, vertical and spin blurs.

`createImgSelPath()` (:88184) asked `testEntireImgSelected()` whether the whole image is selected. That test accepts 1 px less on each side, and the outline was then made 2 px wider and taller.

**Fixed in `5754b11`:** the outline asks for an exact match. In 1,008 edits with 9 selections of about the size of the image, pixels past the selection changed in 125 before and in none now. «Select all», a new selection and dragging past the image's edges give the exact size of the image, so they still count as the whole image.

### Tools that stay inside the box

Fill, Fill behind, Insert text, erase, invert, grey, the flips, both colour panels (74 and 89), viewport colours applied to the selection, auto colours, sharpen, all the blurs, pixelate, edges, noise, symmetry, rectangular to polar and back. Apart from the stray pixel, now fixed, and from Fill with coordinates in reverse order (see «Also seen»), nothing changed outside in any run, with «Limit selection to image boundaries» on or off.

Fill, Fill behind, Insert text and Paste in place draw their own shape in the box. They can therefore go past the selection's shape, for example an ellipse, but not past its box.

### The same runs with Microsoft's GDI+

The figures above come from Wine's own GDI+. While the undo levels were checked, the same edits also ran with Microsoft's, in the version of Windows 7 (1.1.7601), still under Wine. Its edges are soft and its effects work, so it answers some questions that were left for Windows:

- **The tools that stay inside the box do so there too:** 7,646 edits changed nothing outside it, nor did 620 with the GDI+ effects.
- **Lines and shapes reach as far as in the tables,** give or take 2 px, except these (pen of 20 px):

  | | Wine's GDI+ | Microsoft's |
  |---|---|---|
  | Circular / Polar, pen inside, centred, outside | 27, 30, 24 px | 1, 11, 21 px |
  | an ellipse in Draw shapes | 65 px | 11 px |
  | Rays, centre moved, pen inside | 31 px | 54 px |
  | Maurer rose, pen inside, centred, outside | 73, 78, 83 px | 77, 84, 90 px |

  So the longest tips on ellipses and polar lines are Wine's own. No tip got further than 5 pen widths from its line, which the undo levels rely on.
- **The gradient mask at 180 degrees** (point 3 of «Found since») comes out right.
- **«Fill behind» does have the fault that was suspected:** point 8 of «Seen while doing the undo levels», fixed since.
- **The earlier fixes hold:**
  - 43 tools on 20 selections at the image's edges, some turned or with a hole: no pixel changes outside the exact shape. The exceptions are the flood fills, and «Fill behind» with an ellipse, whose hole is an ellipse too. Erase, invert and the colours panel reach every pixel inside, the first row and column too.
  - Transform with nothing changed and the old place erased keeps every pixel: in all 210 cases on huge images, with all 34 ellipses and turned rectangles tried there, and with 14 of 16 shapes on normal images. The other two lose 4 and 8 px, where a corner of the hole lies exactly on half a pixel.
  - On huge images, an object that moves is erased exactly where it was, in all 180 cases.
  - «Blur twice in one go» works on all 384 sizes tried, with the real blur.

### ✅ What it means for undo levels (C1b)

**Done in `13167b8` (the levels and the brush) and `e5e07e9` (the other tools).** Each undo level of a normal image keeps only the areas that changed. Undo and redo exchange them with the image, as on huge images. The DLL stays as it is. The three choices were yours:

1. **Swapping:** a level always holds the pixels that are not on display, so the same exchange serves the undo and the redo.
2. **Every byte comes back,** also the colours hidden in fully transparent pixels.
3. **Flood fill:** the DLL applies the selection for «inside» and «outside», as on huge images.

**The rule for each tool.** Each area gets 2 px more on every side.

| Tools | What the level keeps |
|---|---|
| Fill, both colour panels, auto colours, sharpen, symmetry, all the blurs, pixelate, edges, noise, polar | the box |
| Insert text | the rectangle of the text |
| Erase, invert, grey, the flips, Fill behind | the bounds of the outline they work in |
| Paste, Transform | the object's rectangle, and the bounds of the place that was erased |
| Draw lines, Draw shapes | the bounds of the drawn path, with 5 pen widths around |
| Flood fill | the rectangle that the DLL returns with the filled region |
| Brush | the tiles of 256x256 px that the stroke reached |
| any tool with «Invert selection area», and viewport colours | the whole image |
| crop, canvas, resize, rotation, pasting an image | the whole image |

A tool that names no areas gets the whole image. A new tool is therefore safe without a rule; it only takes more memory. Comparing the pictures after each edit, which I had suggested, was not needed.

**What it gives.** Edits of 600x450 px, with Microsoft's GDI+ under Wine, one run at a time, the average of two:

| | 24 MP, before | 24 MP, now | 100 MP, before | 100 MP, now |
|---|---|---|---|---|
| Memory, with the image open | 403 MB | 404 MB | 982 MB | 982 MB |
| **Memory, after nine edits** | **1,320 MB** | **415 MB** | **4,804 MB** | **1,000 MB** |
| Erase | 58 ms | 64 ms | 200 ms | 225 ms |
| Fill | 130 ms | 136 ms | 336 ms | 330 ms |
| Grey | 111 ms | 106 ms | 326 ms | 320 ms |
| Insert text | 122 ms | 98 ms | 318 ms | 327 ms |
| Draw lines (Margins) | 226 ms | 156 ms | 772 ms | 540 ms |
| Blur, box | 126 ms | 108 ms | 332 ms | 336 ms |
| Flip | 270 ms | 258 ms | 944 ms | 961 ms |
| A stroke, 60 px brush | 565 ms | 576 ms | 596 ms | 611 ms |
| Undo or redo of one of these | 8 ms | 18 ms | 8 ms | 18 ms |
| First redraw after a stroke | 122 ms | 44 ms | 256 ms | 40 ms |

- **The gain is memory.** An edit takes about as long as before. Lines and shapes are faster, because they blend less. Undo and redo take about 10 ms longer at any size.
- **Up to 100 levels, as before, but now they fit.** At 100 MP, each level used to take 382 MB. Once 85% of the memory was in use, the number of levels stayed where it was. Now the oldest ones go at that point, as many as the new one needs room for, and three always stay. With «Limit memory usage» on there are two, as before.

**How it was checked.** The application ran under Wine twice: with Wine's own GDI+, and with Microsoft's, in the version of Windows 7. After every edit, undo and redo had to bring back every byte of the whole image:

| What | How many | Wrong |
|---|---|---|
| every tool, on up to 31 selections | 13,910 edits | 0 |
| edits, undos, redos and jumps over several levels, in random order | 10,320 steps, 5,137 of them edits | 0 |
| the same, with the size of the image changing in between | 1,920 steps, 1,056 of them edits | 0 |
| strokes of all the brushes, on images of up to 3001x2003 px | 363 strokes with Wine's GDI+, 444 with Microsoft's | 0 |
| the first edits of 18 opened files, from 1 to 32 bits per pixel | 54 edits | 0 |
| the real GDI+ effects (blur, sharpen, negative, contrast), with Microsoft's GDI+ only | 2,806 edits | 0 |

To test the check itself, 13 faults were built into copies of the code, such as an area 1 px too small. It found all of them.

**The tools draw what they drew before,** except here:

- **Flood fill, inside or outside the selection:** on turned and curved ones, up to about 195 px along the edge differ. The fill also stops at that edge now. Before, it went on beyond it and could come back in at another place. A click on the wrong side fills nothing, and a message says so.
- **Lines and shapes:** the hidden colours described above.
- **Fill,** when the corners of the selection are in reverse order, or when it reaches outside the image although it is limited to it. Only a test can set that (see «Also seen»).
- **An edit that draws nothing adds no level any more:** a stroke beside the image, or lines that lie entirely outside it.
- **Noise, dissolve, and the brushes bulge and pinch** draw something else at every run, so only their undo could be compared, not their pictures.

**Older faults that went away with this:**

- With «Limit memory usage» on, one undo took back two strokes.
- With it on, the histogram was missing after half of the edits (42 of 84), and once the navigation box still showed the picture before the edit.
- With «Record undo levels» switched off after some edits, undo skipped a picture.
- The first level, which is the opened image, could get the transparency flag of the first tool. Lines lost that flag on redo.
- After undoing a crop or a resize, the size shown for the image stayed the old one.
- A stroke on the dithered view of an edited image, with «Auto-apply viewport colour effects» on, added no level, so undo did not bring back the picture before it.

### ✅ Selections that are not whole pixels

As you said, a fraction in the selection is a bug. Two ways led to one, and a third place made fractions out of a whole selection. In the runs no tool wrote outside the box because of them. What suffered was the picture inside: it was cut out at whole pixels and drawn back at a fraction of a pixel, so it moved by up to half a pixel and got softer.

1. ✅ **Selection properties, «Percentages».** Typing 12.7, 20.3, 60.1 and 70.9 on the 360x240 image gave a selection from 45.72, 48.72 to 216.36, 170.16. The fractions were still there after the redraw and after the panel was closed. `updateUIselPropPanel()` (:58169-58172) rounded to three decimals. **Fixed in `400b414`:** whole pixels, with the limit to the image on or off, past its edges and with the corners reversed.
2. ✅ **Transform, on a turned selection.** Opening the panel set the selection from 101.417801, 59.999992 to 198.417801, 149.999992, and closing it without applying left the fractions there. They came from the next point (:51966-51968). **Fixed in `840a925`:** it opens at 101, 60 to 199, 150, the size of the object itself.
   - With nothing changed and «Erase the initially selected area» on, turned shapes lost 35 to 87 px at their edges. Now they lose none.
   - «Reset position» and then Apply damaged 4 of 8 shapes. Now none.
   - With «Limit selection to image boundaries» off, a selection at the image's left or top edge opened 2 px outside it, and the object was resampled. Now it opens in its own place, on huge images too.
3. ✅ **The bounds of a turned or curved shape.** `GetPathRelativeBounds()` (:26028) rounded the width and the height, but not the `x` and `y` that its callers use: colours, noise, the blurs, pixelate and edges. **Fixed in `840a925`:** the bounds are the whole pixels that cover the entire shape.
   - With settings that should change nothing, 46 of 182 runs (7 tools, 26 selections) changed the picture before. None does now.
   - Noise and edges stopped with an error box when the whole image was selected and turned by 90°. Now they work.
   - Copies, crops and the text recognition need the shape without a margin. They keep the bounds they had, and their pictures are the same, byte for byte.

The other ways to set a selection give whole numbers: mouse, typed pixels, pasted coordinates, auto-expand, selection undo. Typed pixels and pasted coordinates were run, the rest were read. As a safety net, `ViewPortSelectionManageCoords()` (:87776) could also round the coordinates; it already sorts them at each redraw. That was not added.

### Also seen

- ✅ **Transform erased 2 px too many,** to the right of the old place and below it, when the new selection covered the whole image: 82x62 instead of 80x60. It was the test behind the stray pixel again: it looked at the new selection while the old one was being drawn. **Fixed in `59de8b4`:** the old place, its preview and the shape of the object come from the same outline, without the 2 px.
  - The object's own shape had the same fault. A rectangle with a cavity lost a thin line around the cavity (101 to 212 px), and the whole image turned by 90° lost 480 px.
  - With nothing changed and the old place erased, 38 of 40 shapes now keep every pixel. The other two have a corner of the cavity exactly on half a pixel, and Wine rounds it one way for the object and the other way for the erased area (24 and 8 px).
- ✅ **Auto colours (80) showed an error and changed nothing** when the selection was under 84 px wide or high. `QPV_autoContrastBitmap()` (:20871-20873) then cropped 1 px more than its thumbnail has. With «Adjust the colours based on the entire image» it also failed on 120x90, and small files failed in a batch. **Fixed in `f578913`:** all sizes work, from 2x2 px.
  - The thumbnail is a sixth of the selection's size, and now has about 14 px a side at least, which you decided to keep. How many of the selection's pixels lie beyond the measured levels, and so turn black or white (medians on 8 photos, calculated in Python):

    | Thumbnail for selections under 84 px | 16 px | 24 px | 40 px | 60 px | from 84 px |
    |---|---|---|---|---|---|
    | a sixth of the size, as for larger ones | 49% | 20% | 12% | 5% | 3% |
    | about 14 px a side (applied) | 1% | 2% | 3% | 3% | 3% |
    | none, the selection's own pixels | 0% | 0% | 0% | 0% | 3% |

    The own pixels are the gentlest, but the effect then jumps at 84 px. With 14 px a side it grows evenly.
  - Where the tool worked before, the result is the same, byte for byte.
- **The spiral «Cone», with its centre moved,** shifts by the window's size and not by the selection's (:24230-24234). The preview should then differ from the result unless the zoom is 100% (read, not run).
- **Draw shapes: the preview hides the longest tips.** It cuts them at 1.25 pen widths past the box (:24703-24708), and Apply does not. The tip of a right triangle reached 55 px with a pen of 20 px, of which the preview would show 25 (the preview was read, not run).
- ✅ **Fill clears the wrong area if X1 > X2 or Y1 > Y2** (:20135). The test set such a selection directly. In the application each redraw sorts the coordinates first, and I found no way around that. **Fixed in `f0a6b1c`,** because the undo level relies on the box: both orders of the corners gave the same picture in all 392 comparisons.

### ✅ Found while fixing

1. ✅ **Turned by 90 or 270 degrees with «Keep aspect ratio on rotation», at the image's left or top edge:** erase, grey, colours and sharpen are 2 px off (run); invert, the flips, symmetry and the zoom blurs use the same outline (read).

   | Selection | Columns or rows it covers | Changed |
   |---|---|---|
   | the whole image, 360x240 | columns 100 to 259 | 98 to 261 |
   | 0,0 to 120,90 | columns 26 to 93 | 24 to 93 |
   | 0,60 to 110,150 | columns 18 to 91 | 18 to 89 |
   | 120,0 to 210,120 | rows 26 to 93 | 26 to 91 |

   `createImgSelPath()` adds its 2 px before the turn, on what is then another side of the rectangle, and the turned shape is fitted into the widened box. **Fixed in `a71969c`:** the 2 px are left out for these turns when the ratio is kept. On 20 selections, 43 tools now change nothing outside the exact shape, apart from the flood fills that ignore the selection on purpose, and a fill with an ellipse, whose hole is an ellipse too. The outline on the screen is exact there too.
2. ✅ **Auto colours, «based on the entire image, regardless of the selected area»:** the levels do depend on the selected area. The thumbnail of the whole image is made to fit a sixth of the selection's size, not of the image's. In one photo of 3840x2160, 10% of the pixels were beyond the levels measured with a 600x400 selection, 17% with 300x200, and none with the whole image selected (calculated in Python, on 7 photos). **Fixed in `6a872d1`:** a selection now gets exactly what the whole image gets, on normal and on huge images. Before, the same pixels could differ by up to 214 of 255 levels.
   - The thumbnail takes its size from the image, still with about 14 px a side at least.
   - «Both» measured its second pass on a picture in which only the selection had got the first one. This was the larger part of the fault.
   - A rectangle with a hole kept its first row and column unadjusted, and an ellipse with a hole kept the corners around it, with the option off too. Both are cured.
   - It takes longer: 0.41 s instead of 0.33 for 300x200 px in a 24 MP image, and 0.96 s instead of 0.48 with «Both».
3. ✅ **Blur (GDI+) with «Blur twice in one go» fails on almost a third of the sizes,** with «Failed to blur the selected image area»: 113 of 384 plain rectangles, from 90x60 to 113x75 px. The half-size picture is enlarged with its ratio kept, and comes back 1 px smaller than the selection. The calculation alone gives the same 113 sizes, so Windows should fail on them too. **Fixed in `f7ad3fd`:** it is enlarged to the exact size. Of 960 runs on 412 sizes, the 242 that failed work now, and the others give the same pixels.
   - The preview in the panel had the same fault with large fonts: with a blend mode it showed neither the blur nor the blending.
4. ✅ **Percentages on wide images.** The boxes show two decimals, so changing the units there and back can move a coordinate: by 1 px at 24,000 px wide and by up to 3 px at 60,000. Up to 10,000 px it was exact. **Fixed in `9cbcb6b`:** the boxes show three decimals from 10,000 px in the longer side of the image, and four from 100,000. Smaller images keep two. In the real panel, 8,523 columns on six image sizes came back as they were.
5. ✅ **Huge images, Transform with a turned ellipse:** the object is resampled even when nothing was changed, which softens it slightly: at most 6 levels of 255 on a photo (16 on a wide ellipse), and up to 200 on random pixels, where any resampling shows. Rectangles, turned or not, and ellipses that are not turned stay exact.
   - **On Windows it was probably worse:** the object, gradients, pixelate and noise should have shrunk inside the ellipse, by up to 12% (calculated). The size GDI+ measured for the ellipse decided it, and Windows measures more precisely than Wine.
   - **Fixed in `249d12e`:** the DLL gets the selection's own box, as for rectangles. With nothing changed, 26 of 28 shapes keep every pixel (3 before). The other two reach outside the image; the fix in point 2 of the next list cures them.
   - The same function deleted a GDI+ path twice for every turned ellipse. The second time, the memory could belong to something else, so this could damage the image or crash. That is cured too.
   - `Gdip_GetRotatedEllipseDimensions()` and the precise mode (21) of `getAccuratePathBounds()` have no callers any more. I left them in.

### Found since

1. ✅ **The 2 px that `createImgSelPath()` added at the image's left and top edge.** They caused the first fault above, and still showed in four places:
   - **A rectangle with a hole at one of those edges:** the hole was up to 2 px off, so 29 of 43 tools changed pixels that are not selected, and missed some that are.
   - **The outline on the screen** was 2 px too large for rectangles with a hole, and for those turned by 180 degrees, or by 90 or 270 without «Keep aspect ratio on rotation». It happened wherever the selection was; the tools changed the right pixels. The preview of erase had the same fault, and in the previews of colours and symmetry the hole was off.
   - **The spin blur,** near those two edges: up to 13 levels of 255 off on a photo, and up to 103 on a picture full of hard edges. The zoom blur was not affected, and the horizontal and vertical ones by 1 level at most.
   - **The colours panel with a gradient as alpha mask,** at those two edges: the gradient was stretched over a box 2 px larger. At most 9 levels of 255, so hardly visible.

   **Fixed in `f244045`:** the 2 px are gone everywhere, and with them the parameter that 11 callers used to switch them off.
   - **Why they were there:** you added them in 2023 (`3d5da2e`), when «fill behind» filled this outline with soft edges and did not quite cover the first row and column. Today it draws its own outline. The tools only clip to this one, and a clip has no soft edges.
   - **Run under Wine:** 43 tools on 20 selections, before and after. They differ only where the 2 px were, and no tool changes a pixel outside the exact shape any more, except the four that do not follow the selection (three flood fills, and «fill behind» with its own shape). All 240 outlines are exact; 64 were not. Eight tools give the same result at the edge as in the middle of the image, to the pixel; the spin blur and the gradient mask did not before.
   - **One side effect:** in the colours panel, the fault in point 3 now shows at the image's left edge too, where the 2 px hid it.
2. ✅ **Huge images, Transform on a selection that reaches outside the image.** With an ellipse, a custom shape or a turned rectangle, a part of the picture was lost even if nothing was changed, when «Erase the initially selected area» was on: 1,081 to 2,519 px on selections of 160x120 and 140x110 px, and up to 10,498 px when the selection was larger than the whole image. The panel cuts the selection at the image's edges and fits the object's shape into what is left, but the place that was erased kept the shape of the whole selection.
   - **Fixed in `d8f408f`:** both get the same box, as the preview already showed it. It took two lines in `MainPanelTransformArea()`. I compared the preview with the result in 16 cases: the erased place has the same shape in both, apart from 1 or 2 px along its outline, where the preview is drawn at another scale. Before, up to 4,073 px differed.
   - **Run under Wine,** 15 shapes at 7 places, on an opaque image and one with transparency. With nothing changed, all 210 cases keep every pixel (58 before). When the object moves, exactly the pixels painted at the new place are erased at the old one, in all 180 cases. Undo and redo bring back every pixel.
   - **Your choice:** the object's shape is still squeezed into the visible part of the selection. Normal images move the visible part of the shape as you drew it. Doing that here would take a padded 32-bit copy of the whole selection box, but no DLL build.
3. **A linear gradient as alpha mask, on a selection turned by 180 degrees:** the first column gets the other end of the gradient, so erase clears it although it should stay, or the reverse. It is an older fault, seen with erase and the colours panel on a selection in the middle of the image. It happens with «No gradient tiling», the default, and with «Tiled gradient», not with the three flipped modes. Radial and box gradients are right. The first column lies exactly where the gradient ends and starts again. **It is Wine's own fault:** with Microsoft's GDI+ all the columns are right, in the four modes tried. Nothing to fix.
4. ✅ **Leaving the vector editor, or loading a shape, could damage memory.** `VPcreateSelPath()` (:6438) keeps the last outline to use it again. Its «kill» call, made by `stopDrawingShape()` and `BTNloadCustomShape()`, deleted that GDI+ path but kept the handle, so the next outline deleted it a second time. By then the memory could belong to something else, which could damage the image or crash the app. It took an outline that was not a plain rectangle before. It was an older fault.
   - **Fixed in `e0fe290`:** one line clears the handle.
   - **Run under Wine, in the app's own steps:** three shapes loaded, then the vector editor opened and closed twice. 5 double deletions before, none after. 20 outlines compared: the same in both versions.
5. **Every toolbar icon deletes a brush twice.** `ImageButton.Create()` in `lib/Class_ImageButton.ahk` deletes the brush of the background (:409) and then deletes it again (:478), unless the button shows a caption, which makes a new brush in between. It happens for each of the five states of a button: 105 times for a toolbar with 21 icons, at every start and each time the toolbar is built again, as when the vector editor opens and closes. It has been so since v5.9.0 (`4ab936d`, March 2023). It is the same kind of fault as point 4, but the two deletions follow each other closely, so the memory is less likely to belong to something else by then. I have not seen it do harm. One line would cure it, by clearing `PBRUSH` after the first deletion: I tried that on a copy, and Wine's heap checks found nothing any more, from the start of the app to the end of the steps in point 4.

### Seen while doing the undo levels

All of these are older. ✅ marks a fixed one. Line numbers: `e5e07e9`.

1. ✅ **Symmetry with «90° rotation», on a new image:** the pattern comes out in another scale, and a part of the selection can turn black. A new image gets the resolution of its preset (72 DPI for the screen sizes, 150 and 300 for A4), and GDI+ goes by it when `coreSymmetricaImageGenerator()` (:59465) draws the turned tile without saying how large it is. It happens in all five modes when the scale is left at 100% (run, with Microsoft's GDI+). Giving the size would cure it, in one line. Opened JPEG, PNG, TIFF and BMP files are not affected, whatever their own resolution. **Fixed in `4ff4693`:** the turned tile is drawn with its size. At 72, 150 and 300 DPI the pattern is now the one of 96 DPI, in all five modes, and at 96 DPI nothing changed, every byte (run, with Microsoft's GDI+).
2. ✅ **Flood fill on huge images starts one row above the click** (run): a click on the first row of a coloured area filled the area above it. `HugeImagesApplyGenericFilters()` (:23385) counts the rows from the bottom and needs `imgH - 1 - y`. One line as well. **Fixed in `7c4238c`:** huge images now fill the same row as normal ones, at every zoom level tried (run). Clicks on the lower half of a zoomed-in pixel are point 9.
3. ✅ **The private mode and the dithered view («Black/white») can become permanent.** The whole image then gets blurred, or black and white (run; for the dithered view, with «Auto-apply viewport colour effects» off):
   - on an image that was edited before: with a brush stroke, and with «Purge undo levels»;
   - on an image just opened: with any tool, and undo only goes back to the altered view. Opening the file again shows it as it was.

   **Fixed in `043edda`,** the way you chose:
   - An edit starts from the real picture, and the private mode is turned off. That holds for all the tools, the brush and a pasted image.
   - The dithered view is written into the image by the edit and turned off, also by the flips, the Erase tool, and the brush without «Auto-apply». One undo takes back both, and the colours return.
   - «Apply colour effects inside selection» dithers only the selection.
   - «Purge undo levels» keeps the real picture of an edited image, in colour, and turns both views off.

   Run with six tools, a paste and the purge, on images just opened and edited before, with transparency and without, each time compared with the same edit made without the view. If the file of a just opened image can no longer be read, the edit starts from the altered view, as before.
4. ✅ **An edited image with transparency counts as opaque once the dithered view was shown,** until the next undo or redo (run). `CloneScreenMainBMP()` clears the flag and does not set it again. **Fixed in `2372215`:** the views no longer change the flag of an edited image. The views with fewer colours did the same and are fixed as well. The opposite fault, after turning the view, is point 10.
5. ✅ **An outdated preview,** on images with transparency, when a panel stays open after «Apply» and the number of levels no longer grows: with «Limit memory usage» on, or at 100 levels. It came 6 or 7 times in 24 edits before, and 3 to 5 times now (run). `getImgOriginalSelectedAreaEdit()` (:56411) tells the pictures apart by a bitmap's address, which Windows can give out again. The result of «Apply» is right. Adding `UserMemBMP` to its key, as other previews have it, should cure it. **Fixed in `f7b1d91`,** in another way: each recorded edit empties that cache, so an address given out again no longer matters. No outdated preview in 216 edits (run).
6. ✅ **Eraser strokes that remove nothing** still mark the image as having transparency (run). Strokes with the blending mode «Replace» did so too. **Fixed in `74ad025`:** after such a stroke on an opaque image, the painted tiles are checked, and the flag is set only if a pixel is no longer opaque. An erasure of 12 pixels is still noticed (run). The check takes about 1 ms for each tile of 256 × 256 px, and it stops at the first one with transparency.
7. ✅ **Pasting an image while the thumbnails are shown** recorded no undo level, and kept the picture opened before it in memory (run): `PasteClipboardIMG()` (:26614) overwrote `gdiBitmap` without freeing it. My test called the function directly. In the application, Ctrl+V, the toolbar and the menus paste files there (`MenuPasteHDropFiles()`). The one way found to the fault was a quick search left open while the view was switched: Enter on «Paste clipboard» still pasted the image. **Fixed in `e36a47e`:** while the thumbnails are shown, `PasteClipboardIMG()` pastes files as well. In the image view, a pasted image was already a new undo level, and undo brings back the picture before it, every byte (run).
8. ✅ **«Fill behind» gives the first row and the first column of the selection only half of the colour** (run, with Microsoft's GDI+). With an opacity of 200, those pixels got 100. It is the fault you cured in April 2023: it came back in v6.0 alpha (`e555678`, December 2023), when the tool got an outline of its own, drawn with soft edges. Two lines cure it: GDI+'s pixel offset set to «half» while the outline is filled. I tried that on a copy: every row and column then gets the full colour, and curves keep their soft edges. **Fixed in `6b434ea`,** for the inverted selection as well, where it was the first row and column of the image. Nothing else changed in straight selections (run).
9. ✅ **Flood fill does not start on the pixel under the mouse** (run, with Microsoft's GDI+), on normal and huge images. `ActFloodFillNow()` rounded the position to the nearest edge between two pixels:
   - zoomed in, a click on the right or lower half of a pixel filled from the next column or row;
   - in a mirrored view, every click filled one column or row further, at 100% as well;
   - a click on the first row or column of the image did nothing.

   **Fixed in `6949f74`:** the fill starts on the pixel drawn at the middle of the clicked screen pixel. At 100%, all 76 clicks tried were right, mirrored or not, in the corners and on the first row and column too; clicks one pixel outside the image are still refused. At 800%, all 116 were right on a normal image. At 330%, 111 of 116 were, and the other five lay exactly on the line between two pixels. At 50%, a screen pixel covers four image pixels, and the fill starts from one of them. On huge images zoomed in, point 11 still gets in the way.
10. ✅ **An opaque edited image counts as one with transparency once its view was turned and turned back,** until the next undo or redo (run). `CloneScreenMainBMP()` set the flag for the turned copy and did not take it back. **Fixed in `0702357`:** the flag of the edited image is kept aside while its view is turned. Run at 90° and 45°, with undo levels and without, and with an undo, a redo, an edit, a paste, the private mode or the dithered view in between. The turned view itself looks the same as before.
11. **Huge images zoomed in are drawn up to half an image pixel off their place** (run, in that mode on a small image, with Microsoft's GDI+). `retrieveQPVscreenImgSection()` rounds the visible part to whole image pixels, but draws it from the edge of the window. At 800% that is up to 4 screen pixels, and it changes while the view is moved. The flood fill then takes the pixel beside the one you see: 44 of 116 clicks were right at 800%, against 11 before point 9 was fixed, and all 116 when the view began on a whole pixel. The brush and the selection use the same positions, so they should be off by as much (read). Normal images do not have it: `visiblePartOfScaledBitmap()` places them exactly, and could do the same here.
12. **A view turned by 90°, 180° or 270° is drawn one pixel off** (run, with Microsoft's GDI+): one column or row of the image is lost, both at 180°, and a transparent one appears at the opposite edge. At 180° and 270° in high quality, the other pixels also change slightly. An edit makes it permanent, because it writes the turned view into the image; undo brings the image back. `Gdip_RotateBitmapAtCenter()` draws these angles like any other, while `Gdip_ImageRotateFlip()` turns them exactly.

### What was not run

- **Windows itself.** Everything ran under Wine, the undo levels and the fixes also with Microsoft's GDI+. That one is from Windows 7, and the memory and the speed on your machine are other questions. Worth a look there:
  - A long series of edits with different tools on a large photo, then undo all the way back and redo all the way forward. The Task Manager should show a few MB more for each edit, not hundreds.
  - Brush strokes in quick succession, with an undo in between.
  - Thick lines with sharp corners that reach out of the selection, then undo: no tip may stay behind.
  - Flood fill inside and outside a turned selection: its edges, and the message after a click on the wrong side.
  - Flood fill at a high zoom level, and with the image mirrored: it must start from the pixel under the pointer.
  - A brush stroke and an erase in the private mode, and on the dithered view of a large photo: what you see right after it, and after an undo.
  - Selection properties, «Percentages», on an image over 10,000 px wide: the longer numbers must fit in their boxes.
- **Huge images,** over 536 MP. They use other code, and already keep a rectangle or tiles. Transform, auto colours, erase, invert, pixelate, gradients and the flood fill were run in that mode, on small images.

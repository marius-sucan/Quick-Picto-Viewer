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
5. **Every stroke pays for the whole image, even a single click.** A normal image is copied twice at the end of the stroke, a huge one once at its start: 100 MP takes about 400 ms and 56 ms (Wine).
6. **The DLL matters from about 300 px up.** Its paint rows can be 4.5 to 26 times faster at 300 px and above with byte-identical results (g++, option D1). For small brushes it is already fast enough.
7. **The effects brush wastes over 1 ms on every dab** (Wine) when light or contrast is set, rebuilding two colour tables that do not change during a stroke (option D2).

**What I would do, in this order:**

| Order | Option | What it gives | Where | Result on screen or in the image |
|---|---|---|---|---|
| 1 | A1: repaint only what the dabs touched | the largest gain, for every brush and image | script | same image; tiny preview differences during the stroke |
| 2 | ✅ B1: an exact clock for the loop | up to 65 steps a second instead of 40 | script | denser strokes with stepping NONE |
| 3 | C1: copy less when a stroke ends (normal images) | half the pause between strokes on large images | script | identical |
| 4 | D1: faster paint rows | large solid and soft brushes | DLL | identical |
| 5 | D2 + D3: tables and original pixels once | effects brush; small brushes with Hard light and most of the blend modes after it | DLL | identical |
| 6 | C2: undo by touched tiles (huge images) | no whole-image copy at the start of a stroke | DLL + script | identical |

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

✅ **B2. Read the pointer's path between steps.** *Script.* `GetMouseMovePointsEx()` returns the positions Windows recorded since the last step, up to 64. With stepping on, a fast curve is painted as a curve, not as straight segments; the dabs keep their spacing. This is about quality more than speed, and matters less once steps are frequent. Straight segments remain for a pen with pressure on, for random positions, and when the recorded positions do not end where the loop read the pointer. Stepping NONE keeps one dab per step (decided), and the smudge, bulge and pinch brushes work once per step.

**B3. Small per-dab work.** *Script.* The script spends 0.1 to 0.3 ms per dab outside the DLL (Wine). Working out the stroke's constants before the loop would save part of it. Only worth it for small brushes with dense stepping, about 20 dabs per step in the runs.

### C. The start and the end of a stroke

| 100 MP image (Wine) | When | Time | Memory |
|---|---|---|---|
| normal: two whole copies (:85306-85307) | after every stroke | about 400 ms | 403 MB kept as an undo level, per stroke |
| huge: copy into the undo buffer (:84944) | before every stroke | 56 ms; 181 ms the first time | one buffer, reused |

The loop does not read the pointer during these, so a quick second stroke can lose its beginning.

**C1. Normal images: copy only what changed into `UserMemBMP`.** *Script.* If it holds the same picture as the painted bitmap when the stroke starts, only the stroke's rectangle needs copying, which halves the pause. The code I read keeps the two equal (the merges at the start of a stroke, the end of a stroke, undo), but I did not compare them in a run: that comes first. Two cautions: several caches recognize a change by the bitmap's handle, so they need the undo level's number to tell the pictures apart; and when `UserMemBMP` does not exist yet, the whole copy stays.

**C1b. Undo levels that hold only the stroke's rectangle.** *Script, larger.* This removes the other half and most of the memory: a stroke over a tenth of a 100 MP image would keep 40 MB, not 403. `recordUndoLevelNow()` (:17398) already stores an offset with each level, but nothing reads it back: undo restores the whole bitmap (:17690-17703). Undo and redo would have to apply rectangles, for every tool that records levels. I would treat it as a project of its own.

**C2. Huge images: save tiles as the stroke reaches them.** *DLL and script.* The DLL already divides the image into 128x128 tiles for the opacity map. Saving a tile's pixels the first time a dab enters it would replace the whole copy. «Undo» puts the tiles back. The cost then follows the stroke, not the image. By proportion, a click on a 1,000 MP image costs about half a second today.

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
5. **Whole undo levels on normal images:** keep them (C1 only), or plan C1b as separate work? I suggest C1 now.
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

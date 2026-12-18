# Insert text: a faster live preview

2026-12-18. An analysis with measured options; no application code was changed. Sources read at `3eeaa38` (branch development); line numbers are those of `quick-picto-viewer.ahk` there.

**Asked:** find speed optimization opportunities in `livePreviewInsertTextinArea()` and in `coreInsertTextInAreaBox()`, with 2x gains or more.

**What was done:**

- both functions were read line by line, with everything they call: the GDI text helpers, the bitmap wrappers, `HardWrapTextFontBased()`, `getImgOriginalSelectedAreaEdit()`, and the DLL routines `SetColorAlphaChannel`, `ColorizeGrayImage`, `BlendBitmaps` and `openCVresizeBitmapExtended`;
- the real application ran under headless Wine (stock AutoHotkey 1.1.37.02, 8 threads, viewport 950x723) with 29 of its functions wrapped, so that each preview logged every call, the size of every bitmap and the time of each call: 22 runs, 2,533 timed previews, 56 scenarios (text, options, selection and zoom combined);
- three options were built as kit-only prototypes (P1, P2 and P5 below) and timed alone and together over the same 13 scenarios, P5 twice and the combination three times; the other options are priced by the time of the steps they would remove.

**Wine and Windows.** Wine's GDI and GDI+ are not Windows'. What carries over: which steps run, how many pixels each one touches, the DLL's passes (the same machine code) and AutoHotkey's own loops. What does not: the milliseconds of GDI+ draws. Wine's GDI+ took about 100 ns per destination pixel for a bilinear scaled draw here, most likely several times what Windows' GDI+ needs. Each option below says which kind of work it removes, so that you can tell how much of its gain should hold on your machine; section 6 names the timing script that settles it. All times are Wine's. Frame times are medians of the steps of each case (two runs of `3eeaa38` and of P5, three of the combination, one of P1 and of P2), render times means; two runs of the same build differ by up to 15% per case, so smaller differences are noise.

## Words used here

| Word | Meaning |
|---|---|
| render | one `coreInsertTextInAreaBox()` call: the text drawn into a bitmap |
| frame | one preview request: `corelivePreviewsImageEditing()`, which clears the layer, calls the text preview and pushes the layer to its window |
| kept render | `prevBMPu`: the text block of the last render, reused by the frames after it |
| text block | the rendered text's bounding box |
| canvas | the bitmap a render draws its lines into |
| preview scale | `thisFactor`: how many times smaller than the image the preview draws the text |
| line bitmap | the bitmap GDI draws one line into |
| visible part | the part of the text block inside the viewport |
| push | `doLayeredWinUpdate()`: the whole viewport handed to its layered window |
| plain path | the text drawn straight onto the layer, with no copy of the picture and no blend |
| colour step | a frame after the font colour changed: a render whose line bitmaps all come from the line cache |
| typing step | a frame after one character was typed at the end: a render that draws one line anew |
| move step | a frame after the selection moved by one pixel: the kept render is reused |
| fit | the zoom that fits the 4800x3200 test image in the viewport: 0.198 |

## 1. The short version

1. **Two kinds of cost.** A render runs when the text, an option, the selection's size, the window or the image changes: at every keystroke and at every step of a selection resize. A frame runs for every preview request, moves and pans included, and reuses the kept render when it can. Every frame also pays two costs outside both functions: the clear (4 to 5 ms) and the push (about 11 ms). With a small text box the text preview's own work is 3 to 7 ms of an 18 to 23 ms frame, so taking all of it away gives at most 1.4x by itself; the faster small-box steps measured below also had a faster clear and push (section 6).
2. **Where the time goes** at `3eeaa38`:

| Scenario | Colour step | of which the render | Move step |
|---|---|---|---|
| «Hello world», font 60, selection 300x120, fit | 27 ms | 2.5 ms | 18 ms |
| the same at zoom 1 | 28 ms | 3.3 ms | 21 ms |
| «Hello world», selection 4400x2800, zoom 5 | 137 ms | 2.8 ms | 75 ms |
| 3,264 characters, word-wrapped, selection 4400x2800, fit | 274 ms | 135 ms (wrap 27) | 78 ms |
| the same at zoom 1 | 395 ms | 179 ms (wrap 27) | 147 ms |
| thirty lines, selection 4400x2800, fit | 98 ms | 76 ms | 32 ms |
| three lines at font 300, zoom 1: the box fills the viewport | 191 ms | 9 ms | 120 ms |
| four lines, «Unified block», contour 10, blur 10, selection 4400x2800, fit | 74 ms | 54 ms | 20 ms |
| the same at zoom 1 | 265 ms | 181 ms | 61 ms |

3. **The options that reach 2x** (✅ marks an applied one):

| Option | Acts on | Measured | Kind of work removed |
|---|---|---|---|
| ✅ R1. Zoomed out, render at the on-screen scale (P1) | renders below zoom 1 | renders at fit 1.9 to 2.5x (1.4x when every line is drawn anew) | pixels in every per-line pass: carries |
| ✅ R2. «Unified block»: the canvas at the text block's size | renders with «Unified block» in a selection larger than the text | renders 2.0 to 3.6x (at most) | DLL and fill passes over the whole selection: carries |
| ✅ R3. Word wrap: one measurement per paragraph | renders of long word-wrapped text | the wrap itself 5x or more (estimate); with R1, long text at fit 135 → about 40 ms (by subtraction) | AutoHotkey's loop and one GDI call per character: carries |
| ✅ R4. Zoomed in, render only the visible part of each line | renders of long lines zoomed in | about 4 times less line work at zoom 1 (by count, not run) | pixels: carries |
| F1. The plain path for «None» (P2) | frames with «None», no gamma correction, no mask | move steps 1.7 to 1.9x where the machine did not slow them (section 6); 2x and more only with F2 | a viewport-sized copy, a blend, a hatch fill and a draw per frame: partly GDI+ |
| F2. Only the visible part resized, by the DLL (P5) | frames with a large text box zoomed in | 1.7 to 2.4x | a GDI+ bilinear resample replaced by OpenCV's: depends on Windows' GDI+ |

4. **Together.** P1, P2 and P5 in one build, three runs against two runs of `3eeaa38`. Colour steps were steady from run to run. Move steps came out in two groups under Wine, in every run of a build with the plain path: steps in which every call ran 2 to 3 times slower than in the others (section 6). Both groups are given:

| Case | Colour step | Move step, fast group | Move step, slow group |
|---|---|---|---|
| three lines at font 300, zoom 1 | 191 → 46 ms (4.2x) | 120 → 19 ms (6.5x) | 45 ms (2.7x) |
| «Hello world», selection 4400x2800, zoom 5 | 137 → 29 ms (4.8x) | 75 → 15 ms (5.1x) | 38 ms (2.0x) |
| long text, fit | 274 → 95 ms (2.9x) | 78 → 16 ms (4.9x) | 38 ms (2.1x) |
| long text, zoom 1 | 395 → 278 ms (1.4x) | 147 → 32 ms (4.6x) | 56 ms (2.6x) |
| thirty lines, fit | 98 → 48 ms (2.0x) | 32 → 11 ms (2.8x) | 24 ms (1.3x) |
| three lines at font 300, fit | 47 → 26 ms (1.8x) | 28 → 11 ms (2.6x) | 28 ms (1.0x) |
| four unified lines, fit | 74 → 38 ms (1.9x) | 20 → 11 ms (1.8x) | 28 ms (0.7x) |
| four unified lines, zoom 1 | 265 → 217 ms (1.2x) | 61 → 14 ms (4.3x) | 39 ms (1.5x) |
| thirty lines, zoom 1 | 86 → 82 ms (1.0x) | 23 → 13 ms (1.8x) | 32 ms (0.7x) |
| «Hello world», small boxes at fit and zoom 1 (four cases) | 1.3 to 1.5x | 1.8 to 2.1x | 0.7 to 0.8x |

Under 2x: the renders at zoom 1, where the render itself is the cost (only R2, R3 and R4 act there), and the small boxes, whose frames are mostly the clear and the push.

5. **Below 2x on their own** (section 5): the viewport-sized copy that `getImgOriginalSelectedAreaEdit()` makes at every frame only to crop from it, the copy of the kept render at every frame, the crop at the end of each render, and the line cache's copies.

## 2. How the preview works today

**When a render happens.** `livePreviewInsertTextinArea()` builds a key of the text, 33 options, the selection's size, the viewport's size and the image's size (:18469). It reuses the kept render when the key is unchanged, or when the last call was less than 50 ms ago (it then arms a timer for a fresh render), or when only the view moved while lines had been left out by the culling (:18467-18482). Otherwise it calls `coreInsertTextInAreaBox()` (:18490), crops the text block out of the canvas (:18496) and keeps it. The zoom is not in the key: a zoom step reuses the kept render unless lines were left out.

**What a render does** (`coreInsertTextInAreaBox()`, :13290):

1. two fonts: the full size and the preview size (the font size divided by the preview scale);
2. with «Word-wrap», `HardWrapTextFontBased()` (:13353), on every render;
3. the canvas, at the selection's size divided by the preview scale (:13387); centred one-line text gets a canvas one line high (:13362-13367);
4. zoomed in, with several lines and no turned selection: a measuring pass that leaves the lines outside the window undrawn (:13430-13512);
5. per line (:13514-13684): the line bitmap by GDI (`Gdi_DrawTextInBox()`: a DIB, `TextOut`, a copy into a GDI+ bitmap); the line cache, keyed by line index, stores a copy of each new line bitmap and hands out a copy on a hit; the blur when «Apply blur» is on and the block is not unified; the ARGB conversion; the alpha from the mask (DLL `SetColorAlphaChannel`); background rectangles; the draw onto the canvas; the contour bitmap the same way;
6. with «Unified block» (:13407-13417, :13710-13771): the canvas cleared to black, then blurred and colourized whole (DLL), and drawn into a second canvas of the same size, clipped to the text block.

**What a frame does** (:18507-18636): a copy of the kept render (:18480, :18503); the turn, if any, from its own cache; a copy of the picture under the box (:18572: `getImgOriginalSelectedAreaEdit()` keeps the viewport-sized picture per view, then copies it whole and crops the copy); a new bitmap of the box's part inside the viewport; the kept render drawn into it, scaled by GDI+ with bilinear interpolation (:18584); the mask, if any; the DLL blend (:18617); a hatch fill and a 1:1 draw onto the layer (:18619-18620). `corelivePreviewsImageEditing()` then pushes the whole layer.

The blend runs in every frame, «None» included. The test at :18560 reads `TextInAreaBlendMode>0`, and the list's values run from 1 («None») to 26 (`RegAction(…, 1, 26)`, :60028), so it is always true: «None» blends with mode 0, a plain alpha-over.

**The preview scale** (:13315-13322): below zoom 1 it is 1 − 2·zoom + 1.25 + size/80; from zoom 1 to 4, zoom/2 + size/80; both clamped to 1.3-13; above zoom 4, 2 for fonts above 30 and 1 otherwise; fonts below 14 always get 1. Zoomed out, the preview draws more pixels than it shows: at fit with font 60 the scale is 2.52, four times the on-screen pixels (font 20: 5.7 times; font 300: 0.8). From zoom 1 on it draws fewer pixels and enlarges them: 1.3 times in width at zoom 1, 10 times at zoom 5 (font 60).

## 3. Options for the render (`coreInsertTextInAreaBox()`)

✅ marks an applied one.

### ✅ R1. Zoomed out, render at the on-screen scale

**Now.** At fit, the long text's 27 line bitmaps are 1,722x31 pixels each; they are shown at half that width and height. Every per-line pass works on four times the pixels shown: the GDI draw, the copy into GDI+, the cache copies, the ARGB conversion, the alpha pass, the draw onto the canvas, and then the frame's crop, copies and scaled draw.

**Change (prototype P1, one line after :13322):** in preview mode below zoom 1, `thisFactor := max(thisFactor, min(1/zoomLevel, TextInAreaFontSize/8))`: the text at the on-screen scale, the preview font never under 8 px.

**Measured** (renders, means of 3 to 4 per case; P1 alone did not log its renders, so these are the P1+P2+P5 build against P5, which share P1's renderer and HEAD's respectively):

| Case at fit | 3eeaa38 | R1 | Gain |
|---|---|---|---|
| long text, colour step | 135 ms | 64 ms | 2.1x |
| long text, typing step | 125 ms | 67 ms | 1.9x |
| thirty lines, colour step | 76 ms | 36 ms | 2.1x |
| thirty lines, strikeout toggled (every line drawn anew) | 91 ms | 65 ms | 1.4x |
| four unified lines with contour and blur | 54 ms | 21 ms | 2.5x |

From zoom 1 on nothing changes. Alone, the frames at fit gain 0.9 to 1.7x: the frame's own work stays (section 4). With F1 and F2 the colour steps at fit reach 1.8 to 2.9x for the larger texts (section 1, point 4).

**Cost.**

- The kept render becomes zoom-dependent. Today a zoom step reuses it; with R1, a render made zoomed out looks soft after zooming in, until the next change. Three ways: the zoom joins the key (a render at every zoom step); a render 300 ms after the zoom stops, as culled lines get since 12-15 (finding 4's fix); or nothing. Applied: the second.
- ✅ At small preview fonts GDI rounds line heights and widths differently. At fit the long text's preview block came out 16 px taller (518 against 502, about 4%) and 8 px narrower than at `3eeaa38`: the line breaks are the same (the wrap uses the full-size font), each line is a little taller. Preview only; Apply is untouched.
  Fixed after R4: the preview places each line in the box Apply gives it, measured with the full-size font, each edge rounded once, and stretches its smaller line into that box. At zoom 0.1 and 230 pt, seven lines ended up to 134 image pixels away from Apply's (13 on screen; 42 before R1); now within 4.

### ✅ R2. «Unified block»: the canvas at the text block's size

**Now.** With «Unified block» the render clears the whole canvas to black (:13416), blurs it whole (:13743), colourizes it whole (:13744), and draws it into a second canvas of the same size (:13712, :13763). The canvas is the selection's size divided by the preview scale, whatever the text's size: for a 4400x2800 selection, 1495x951 at fit and 2914x1854 (5.4 MP) at zoom 1 with font 80; the four lines need 411x297 of it.

**Measured** (the canvas study: the same four lines with contour 10 and blur 10, in the 4400x2800 selection and in a tight 1400x700 one; renders, means of 3 per case; the tight case is the most R2 can give):

| Step | Fit: 4400x2800 → tight | Zoom 1: 4400x2800 → tight |
|---|---|---|
| colour step | 51.5 → 21.0 ms (2.5x) | 184.8 → 53.3 ms (3.5x) |
| typing step | 54.9 → 21.0 ms (2.6x) | 189.2 → 52.2 ms (3.6x) |
| strikeout toggled (every line drawn anew) | 68.9 → 34.8 ms (2.0x) | 197.4 → 62.7 ms (3.1x) |
| the whole frame, colour step (medians) | 76 → 43 ms (1.8x) | 267 → 151 ms (1.8x) |

At zoom 1 the frame keeps 80 to 100 ms of its own work besides the render; with F2 that part shrinks too.

**Two ways:**

- (a) after the line loop, cut the canvas to the block plus the blur's reach, before the blur and the colourize: two small edits; the clear stays whole, so part of the gain stays out (at zoom 1 the clear alone took 56 ms of a 187 ms render under Wine; on Windows a fill of 5.4 MP should cost less, so (a) may come closer to (b) there);
- (b) size the canvas to the block before the loop: run the measuring pass (:13430) in unified mode too, and give the two graphics a translate transform, so the loop's own coordinates stay as they are. The full gain; the measuring pass and the loop must keep matching, as they must today. Applied: (b), in the preview and in Apply, with the canvas's origin subtracted in the two draws instead of a transform; lines squeezed by letter spacing keep the canvas's left edge at the selection's, since GDI+ rounds the first column of a scaled draw by its place.

Either way the result is returned with offsets inside the smaller bitmap, so neither caller changes: both crop with `Gdip_CloneBmpCoreArea(obju[1], obju[2] … obju[5])` (:18324, :18496). Apply runs the same code at full size: the same waste, larger. Pixels stay the same when the cut keeps the blur's reach.

### ✅ R3. Word wrap: one measurement per paragraph

**Now.** `HardWrapTextFontBased()` (:13059) walks the text one character at a time. At each character it measures the whole current line with two spaces (`GetTextExtentExPoint`, :13110), and at each soft break it rebuilds the whole text so far to insert the line break (`ST_Insert`, :13118). For 3,264 characters: 3,264 GDI calls that measure about 220,000 characters together, a regular-expression test per character, and a copy of the text per line. It runs at every render, also when only a colour changed: 21 to 57 ms, median 27 ms, over 68 renders; 15 to 45% of the long text's render.

Its early stop (:13087) misses most of the time. `cH` grows only at typed line breaks and at words longer than a line, never at soft wraps, and it adds line heights in preview pixels to a box height in image pixels. A long paragraph is wrapped to its end even when the box holds a fraction of it: in a 1600x1200 selection the same 3,264 characters wrap to 77 lines of which about 15 fit, and the wrap still took 21 to 23 ms of a 48 to 77 ms render.

**Change, three parts that can be taken apart:**

- (a) one `GetTextExtentExPoint` call per paragraph, with its array of per-character extents: the width of any run of characters is then a difference of two numbers, and the loop does arithmetic only. The greedy rule stays the same (including its quirk: after a soft break the carried line is measured from its delimiter), so the breaks stay the same as long as GDI's extents add up, which they do for TrueType fonts (this call applies no kerning). My estimate: 2 to 5 ms for the 3,264 characters, against 27; not run;
- (b) count soft wraps in the early stop, in one unit;
- (c) keep the last wrap with its inputs (text, font, size, weight, style flags, width, letter spacing, line spacing): a colour, border, blur or alignment change skips the wrap.

**Gain.** The wrap itself 5x or more by (a). The render alone 1.2 to 1.8x. With R1, the long text at fit: 64 ms with R1, minus most of its 27 ms wrap, about 40 ms against 135 at `3eeaa38` (3.4x, by subtraction).

**Scope.** Apply and the huge-image renderer wrap through the same function (:13353, :13812): their breaks must stay the same, so (a) needs a before-and-after check over several texts, fonts and widths before it goes in.

Applied: all three parts, after `872ef3a` fixed the breaks that follow a word longer than the line (each such word moved every later break one character left, splitting words). Measured under Wine: the wrap 27 → 14 ms, not the 5x estimated above, as AutoHotkey's loop over the characters is most of what is left; a kept wrap 0.05 ms; in a 1600x1200 selection at fit the wrap stops after 17 lines instead of 77, and renders there take 1.8 to 2.4x less time.

### ✅ R4. Zoomed in, render only the visible part of each line

**Now.** The measuring pass leaves out lines above and below the window, never the parts of a line beside it. At zoom 1 the long text draws 13 of its 27 lines, each 3,352 px wide, of which about 730 are in the window (22%); the draws onto the canvas alone took 124 to 129 ms of renders of 178 to 226 ms.

**Change (not prototyped):** each line's bitmap only over the window's columns plus a margin: GDI clips `TextOut` into a narrower DIB given a negative x offset. The kept render then depends on the view, as culled lines already make it: pans re-render once they stop.

**Gain, by count:** about 4 times less line work at zoom 1 for lines four times wider than the window; the per-line overhead and the wrap stay. A larger change than R1 to R3: the line cache's key and the squeeze of lines wider than the selection (:13563-13569) are involved.

Applied: to every line but those of «Rotate text by 90°» and of a turned selection, when the window and its margin do not span the selection's width. The kept render's key also holds the view's X and the selection's position: a pan or a selection move renders once it stops, where a move used to leave the lines that came into view missing. Measured under Wine on the long text at 100%: renders 154 → 64 ms for a colour step, 177 → 79 for a typing step, frames 1.3 to 1.4x faster; at fit nothing is measured or cut.

## 4. Options for the frame (`livePreviewInsertTextinArea()`)

### F1. The plain path for «None»

**Now.** With «None», every frame still copies the picture under the box, scales the text into a new bitmap, blends the two (mode 0: alpha-over), fills a hatch and draws the result onto the layer (section 2).

**Change (prototype P2):** with «None» (after `protectAlphaBlendMode()`), no gamma correction, no mask and a normal image, draw the kept render straight onto the layer, scaled; skip the rest.

**Measured** (medians):

| Case | Move step 3eeaa38 → F1 | Colour step 3eeaa38 → F1 |
|---|---|---|
| «Hello world», selection 300x120, fit | 18 → 10 ms (1.9x) in 4 steps, 26 ms in 2 | 27 → 20 ms (1.4x) |
| thirty lines, fit | 32 → 19 ms (1.7x) | 98 → 99 ms (1.0x) |
| three lines at font 300, zoom 1 | 120 → 71 ms (1.7x) | 191 → 142 ms (1.3x) |
| «Hello world», selection 4400x2800, zoom 5 | 75 → 43 ms (1.7x) in 3 steps, 72 ms in 3 | 137 → 103 ms (1.3x) |
| «Hello world», selection 4400x2800, zoom 1 | 23 → 35 ms (0.7x), all six steps | 31 → 27 ms (1.1x) |

Per frame it removes a viewport-sized copy, a blend of the box's visible area, a hatch fill and a 1:1 draw; it keeps the scaled draw, now onto the layer. It also spares pans the rebuild of the picture copy (14 to 18 ms after a view change at zooms 1 and 5). The one slower case is a 273x61 block enlarged onto the layer at zoom 1, steady over its six steps (34 to 40 ms against 22 to 27): Wine's draw onto the layer was slower than onto a bitmap there. I cannot tell whether Windows does the same.

**Pixels.** Over opaque images the result is the same: mode 0 is alpha-over. Over images with alpha the text lies over the main window's own checkerboard, not over a copied picture on a hatch. The scaled draw then goes through the layer's half-pixel offset mode: at fit the text's left edge landed 2 px further right. With F2 that shift is gone: the plain path draws F2's resized part 1:1.

### F2. Only the visible part resized, by the DLL

**Now.** The kept render is scaled by GDI+ into the box's part inside the viewport (:18584). Zoomed in, that draw was 53 to 69% of the frame: about 100 ns per destination pixel under Wine.

**Change (prototype P5):** `visiblePartOfScaledBitmap()` (the transform preview's helper since `ba83f6f`) picks the visible source rectangle; the DLL's `openCVresizeBitmapExtended` resizes it, linearly when enlarging and by area when reducing; a 1:1 draw places it. The transform preview's `OpenCV_GdipResizeBitmapARGB()` asks for nearest neighbour, which makes enlarged text blocky, so P5 used a copy of it with the interpolation as a parameter.

**Measured** (medians):

| Case | Colour step 3eeaa38 → F2 | Move step 3eeaa38 → F2 |
|---|---|---|
| three lines at font 300, zoom 1 | 191 → 88 ms (2.2x) | 120 → 63 ms (1.9x) |
| «Hello world», selection 4400x2800, zoom 5 | 137 → 56 ms (2.4x) | 75 → 43 ms (1.7x) |
| long text, zoom 1 | 395 → 311 ms (1.3x) | 147 → 80 ms (1.8x) |
| long text, fit | 274 → 209 ms (1.3x) | 78 → 49 ms (1.6x) |
| small boxes | no change | no change |

The resize itself took 1.5 to 13 ms (area reduction at fit is the dearer case; with R1 it becomes nearly 1:1). Pixels: the same text within 0.5% of its pixels; at zoom 5 the box's bottom edge 2 px lower, from the helper's snapping to whole viewport pixels.

**Windows.** F2's gain is Wine's GDI+ against OpenCV. On Windows it holds as far as GDI+'s bilinear draw there is slower than OpenCV's resize of the visible part. Parts B and D of the 12-16 timing script measure exactly those two on your machine (section 6).

## 5. Below 2x on their own

- **The picture copy's whole-viewport clone.** `getImgOriginalSelectedAreaEdit()` copies its kept viewport-sized picture whole at every call, only to crop the copy (:55005, :55014). Cropping the kept one directly gives the same pixels and saves one viewport-sized copy per frame for all seven callers (the transform, fill and text previews among them): 1.2 to 2.0 ms per frame under Wine, a third of the text preview's own frame work with small boxes, nothing near 2x of a frame. F1 makes the call unnecessary for the text preview's plain path.
- **The copy of the kept render at every frame** (:18480): nothing changes it unless it is turned. 0.1 to 0.8 ms for most texts, 11 ms for the long text at zoom 1 (a 3366x1674 block).
- **The crop at the end of each render** (:18496): 22 to 27 ms for the long text at zoom 1. R2's offsets would let the frame draw from the canvas directly.
- **The line cache and the conversion.** Besides the GDI draw, each line bitmap is copied one to three times per render: into GDI+, into the cache or out of it, and into ARGB (Wine's GDI+ skips that conversion; Windows' does it).
- **The DLL passes on line bitmaps.** `SetColorAlphaChannel` on thirty small line bitmaps took 7 to 58 ms under Wine from one run to the next, for well under a megapixel. That is the cost of starting the DLL's OpenMP threads thirty times, not of the pixels; on Windows the threads start faster. One pass over a whole block would avoid it, but only as part of a render built on one DIB for all lines, which is a rewrite of the renderer.

## 6. What the numbers cannot tell

- **Windows' GDI+ speed.** F1's and F2's gains are mostly GDI+ work removed or replaced. `reports/transform-preview-bench-2026-12-16/preview-bench.ahk` times the building blocks on your machine in a minute or two: part B the scaled draw by interpolation mode, whole destination against visible part; part D OpenCV's resize of the visible part plus the 1:1 draw; part E the blend and the picture copy; part F the push. If part B's bilinear draw of the visible part is already within a factor of 2 of part D, F2 brings little on Windows.
- **The two groups of steps.** With the plain path (P2 and the combination) the move steps fell into two groups in every run, 15 to 25 ms apart; in a slow step every call took 2 to 3 times longer, the copies, the clear and the push included (the push 4.7 ms in a fast step, 10 to 13 ms in a slow one). At `3eeaa38` the push took a steady 10.7 ms and the steps did not split. My reading, not proven: the DLL's OpenMP threads, and OpenCV's, keep spinning for a while after a pass and take the CPU from the main thread and from Wine's server; `3eeaa38` runs a DLL pass in every frame just before the push, the plain path only in some. Another program on this machine also used the CPU at times. Whether Windows shows either effect is not known; the 12-16 script's part F times a full push.
- **The glyphs.** Under Wine each line draws as a solid block, so `TextOut`'s own cost is Wine's; the bitmap sizes, counts and every pass after it are real.
- **Right after a DLL pass**, the next GDI+ step ran up to twice as slowly under Wine (the scaled draw: 94 to 105 ms in a colour step against 38 to 46 ms in a move step, the same draw). This looks like the DLL's OpenMP threads still spinning on the cores; a machine with fewer cores than threads would show it too. The move steps are the cleaner measure of the frame's own work.
- **Not run:** R2 to R4 as code, F1 with a mask, huge images, images with alpha, the turned selection under P2 and P5 beyond its pixel counts, and any Windows run.

## 7. Decisions for you

1. Which options to take: R1, R2, R3 (a, b, c), R4, F1, F2, and the copies of section 5.
2. R1: how the kept render follows the zoom: the zoom in the key (a render per zoom step), a render 300 ms after the zoom stops, or nothing. And whether the preview block may be a few percent taller than Apply's at small zoom.
3. R2: (a) the cut after the loop (smaller edit, part of the gain) or (b) the canvas sized before the loop (full gain); preview only, or Apply too.
4. R3: which of (a), (b), (c). (a) needs the before-and-after check of the breaks.
5. F1: also with a mask (the masked text drawn straight onto the layer needs no blend either), and on huge images, or only as prototyped.
6. F2: the interpolation for text: linear when enlarging and area when reducing (as prototyped), or nearest neighbour like the transform preview (faster, blocky when enlarged).
7. Whether to run the 12-16 timing script on Windows before F1 and F2 are taken.

## 8. The kit

`.claude/scratch/text-preview-speed-2026-12-18/` (not in the repository's history): a copy of the 12-18 fill kit's scripts plus these files.

| File | What it is |
|---|---|
| `tp-patch.py` | wraps 29 functions of the scratch copy (30 in the P5 builds); every render's own time is logged in the runs from P125b on |
| `tests-tp.ahk` | scenarios: `testTPa` plain text, `testTPb` unified/border/blur on one line, `testTPc` long word-wrapped text, `testTPd` thirty lines, `testTPe` a large box with «None», «Multiply», a mask, a turned selection and gamma correction, `testTPf` the canvas study, `testTPg` the 13-case set run on each build, `testTPh` layer snapshots |
| `mkproto.py` | `mkproto.py <in> <out> p1 p2 p5`: the prototypes, each anchor asserted |
| `src/` | `head.ahk` (`3eeaa38`, sha256 `bc11d98983a82dad`), `p1.ahk`, `p2.ahk`, `p5.ahk`, `p125.ahk` |
| `analyse-tp.py`, `table-tp.py`, `compare-tp.py`, `renders-tp.py`, `prevfn.py` | the stage split of one frame, the per-case table, build against build (frames), build against build (renders), the preview function's own time |
| `results/` | the logs: `H-*`, `H2-*` and `H3-testTPf` at `3eeaa38`, `P1-`, `P2-`, `P5-`, `P5b-`, `P125-`, `P125b-`, `P125c-*`, the snapshots in `*-testTPh-pages/`, and `load-P125c.txt` (the machine's load average during that run) |

Run: `./run.sh <tag> <test> <source>`; `./run-list.sh <list>` for several.

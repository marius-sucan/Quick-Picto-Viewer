# Transform / paste in place: a faster live preview, also when zoomed in

2026-12-16. An analysis with options, written before any application code was changed: sources read at `cdbca9d` (branch development). Groups A and B were then applied, one commit per option; **section 10** says what was built, what it changed and how it was checked. Sections 1 to 9 describe the code as it was at `cdbca9d`.

**Asked:** ideas and approaches to speed up the live preview in the viewport of «Paste in place» (panel 24) and «Transform selected area» (panel 31), also when zoomed in.

**What was done:**

- every function on the preview's path was read, in `quick-picto-viewer.ahk`, `lib/module-interface.ahk` and the DLL sources;
- the real application ran under headless Wine (stock AutoHotkey 1.1.37.02) with 42 of its functions wrapped, so that each step of the preview logged its calls, the size of every bitmap it made and the time of each call: 23 runs; 1,026 recorded steps in the 17 profile runs (section 3);
- a timing script for Windows was written, since Wine's GDI+ and window timings say nothing about your machine (section 8).

Line numbers are those of `quick-picto-viewer.ahk` at `cdbca9d` unless a file is named.

## Words used here

| Word | Meaning |
|---|---|
| viewport | the picture area of the main window |
| object | the image being pasted or transformed |
| stamp | the working copy of the object that the preview processes, `viewportStampBMP`; never larger than the viewport |
| on-screen size | the object's size in viewport pixels at the current zoom, the parts outside the viewport included |
| visible part | the part of the object inside the viewport |
| layer | one of the four transparent windows stacked over the main window |
| push | one `UpdateLayeredWindow()` call, which hands a whole viewport-sized canvas to a layer |
| step | one frame of an interaction: one mouse step of a drag, or one slider step |
| MP | megapixels |
| the gate | the megapixel test at :16281-16285 that replaces the preview with a grey box |
| plain path | no blend mode, no gamma correction: the object is simply drawn on its layer |
| blend path | a blend mode is chosen: the object is mixed with a copy of the picture behind it |

## 1. The short version

1. **Zoomed in, the preview is refused, because a frame costs too much there.** When the object's on-screen size exceeds the viewport's megapixels plus 2, the gate draws a flat grey box (:16281-16285, :16436-16447); «Force larger-than-viewport preview» lifts the gate and brings the slow frames of points 2 and 3. On a 1920x1080 viewport that is 4.07 MP: a 900x600 object from 275% zoom on, and any object above about 2470x1650 already at 100%. The test counts the whole on-screen size, not the visible part, so a size drag can cross it and lose the picture mid-drag (run: «plain», zoom 2.2, step «size»).
2. **In the plain path the gate protects nothing.** With «Force larger-than-viewport preview» ticked, a step at zoom 4 or 8 costs the same as one at zoom 2.2 (run, Wine: 84 and 90 against 93 ms; work per visible megapixel 2 in all three): GDI+ fills only the pixels inside the viewport. The gate can go for this path. Wine's GDI+ showed this; whether Windows' behaves the same is one line of the timing script, and option A2 makes it certain either way.
3. **In the blend path the cost follows the on-screen size, several times over.** A move step at zoom 4 copies 26.6 MP, resamples 8.6 MP and blends 8.6 MP to show 0.69 MP (run: 65 megapixels of work for each one shown; 359 ms under Wine against 109 ms at 100%). A size step adds a 9.3 MP resize (798 ms). At zoom 8 a move step copies 104 MP for the same 0.69 MP (1.1 s; a size step 2.8 s). Nothing here needs more than the visible part; the functions to do it on the visible part alone already exist.
4. **What every step pays, at any zoom:** two full-viewport pushes and two full-viewport clears per drag step (one for the selection frame, one for the object), a full copy of the stamp made only to draw it, and, with a blend mode, a copy of the whole viewport frame per step.
5. **Turn and opacity steps rebuild everything.** The opacity value sits in the key of the kept bitmap, although at 100% or below it is only used when drawing: each opacity step re-runs the whole chain (with an alpha mask the mask is rebuilt, with colour adjustments the GDI+ colour effects run again). A turn step resamples the object twice and makes 5 to 11 bitmap copies.
6. **The loops wait on their own between two steps.** A drag waits 16 to 31 ms after each render, a slider 70 to 78 ms, whatever the step cost (F13). Once the steps are cheap, these waits are what limits the rate: about 40 steps a second for a drag and 13 for a slider at the very most.
7. **Zoomed in, the preview shows the stamp, not the object.** The stamp is cut to the viewport's size when the panel opens (:50316-50324). A 3600x2400 object is previewed from a 954x636 stamp in the test viewport, enlarged 3.8 times at 100% zoom, although the full object is in memory.

**The options I would take first** (details in sections 5 and 6):

| Order | Option | What it gives | Where |
|---|---|---|---|
| 1 | A1 + A2: no gate in the plain path; ask for the visible part only | the preview exists at any zoom | AHK, a few lines |
| 2 | A4: opacity out of the kept bitmap's key | an opacity step costs what a move step costs | AHK, three key lines |
| 3 | A6: nearest neighbour for the object, as the picture under it already is | a cheaper draw on every step | AHK, a few lines |
| 4 | A8 or C1: the blend path on the visible part only | blend modes at any zoom, bounded by the viewport | AHK only (A8), or the DLL's existing fill engine (C1) |
| 5 | A5: one push per drag step | one full-viewport push and one clear less on every drag step | AHK |
| 6 | B1: the picture's own recipe for the object (OpenCV resize of the visible part, then a 1:1 draw) | the object costs what the picture itself costs per frame | AHK, existing DLL export |
| 7 | B2 or C3: turn and skew at draw time | a turn step costs what a move step costs | AHK (B2) or a new DLL export (C3) |
| 8 | E1: the loops' waits | more steps a second once a step is cheap | AHK |

Which of these matter most on your machine depends on what GDI+ and the window pushes cost there; `reports/transform-preview-bench-2026-12-16/preview-bench.ahk` measures each building block in a minute or two (section 8).

## 2. How the preview works today

### 2.1 Layers

`createGDIPcanvas()` (:77926) makes two viewport-sized bitmaps with a GDI+ drawing surface each: the main canvas (`glHDC` / `glPG`), where the picture is drawn, and a second one (`2NDglHDC` / `2NDglPG`) that every overlay shares. Four layers take pushes from them (`lib/module-interface.ahk`:702-708, bottom to top):

| Layer | While a transform / paste panel is open it holds | Pushed from |
|---|---|---|
| `hGDIthumbsWin` | the picture | main canvas (:87157-87158) |
| `hGDIwin` | the object's preview, the erased area's hatch, the crop outline, the viewport grid | second canvas (:6345) |
| `hGDIselectWin` | the selection frame at rest | second canvas (:85804) |
| `hGDIinfosWin` | the selection frame while it is dragged; messages | second canvas (:86852) |

The second canvas is a scratch surface: each writer clears it, draws, and pushes it to its own layer. A push always hands over the whole viewport (`doLayeredWinUpdate()`, :5794-5839).

While an editing panel is open the picture itself is drawn with nearest neighbour at every zoom and never refined (`mustGoIntoLowQuality := 2`, :86956-86957; run: one picture render per zoom step, OpenCV mode 6). The second canvas keeps the viewport's quality setting: with «high quality» on, its interpolation mode is 6, HighQualityBilinear (:77946, :77962; run: `ipol 6` on every layer draw).

### 2.2 Who asks for a frame

| Trigger | Path | Pace |
|---|---|---|
| dragging the selection (move, size, turn, skew) | the loop at :10471-10790 calls `drawImgSelectionOnWindow("live")` (:10786), which pushes the frame to `hGDIinfosWin` (:86852) and then calls `livePreviewsImageEditing("live-selection")` (:86853) | the loop reads the mouse anew at each pass, so no stale steps queue up; at most one step per 25 ms plus the step's own time (:10758) |
| dragging a slider | `GuiSlidersResponder()` calls `livePreviewsImageEditing()` (:110671) | the same kind of loop; 50 ms after the last render ended (:110661) |
| any other control | `updateUIpastePanel()` (:49702), at most one per 70 ms | |
| every render of the picture (zoom step, window size, end of a pan) | `additionalHUDelements()` → `livePreviewsImageEditing("coords")` (:85745) | once per picture render |
| panning | the object's layer is blanked instead (:85737-85744) | |

All of them end in `corelivePreviewsImageEditing()` (:6269): clear the second canvas (:6277), `corePasteInPlaceActNow()` (:16116), the grid, one push to `hGDIwin` (:6345). Both loops render synchronously: the time of a step is the time until the next mouse reading.

### 2.3 The object and its stamp

`MainPanelTransformArea()` (:50251) keeps two bitmaps:

- `userClipBMPpaste`, the object. On ordinary images it is the full selection (:50317, :25420) or the full clipboard image. On huge images (FreeImage mode) it is itself a viewport-sized copy (:25418, :50376-50377); the real pixels are fetched at Apply.
- `viewportStampBMP`, the stamp: the object reduced to fit the viewport when it is larger (:50321-50324, :50371-50380), else a plain copy. It is made once, when the panel opens.

The preview works on the stamp alone. Apply works on `userClipBMPpaste`.

### 2.4 One frame

`corePasteInPlaceActNow()` in preview mode, in order:

| # | Stage | Lines | Runs when | Kept between frames |
|---|---|---|---|---|
| 1 | copy of the stamp | :16202 | the key at :16194 changed | the end result of stages 1-6, `prevClipBMP` (:16472-16473) |
| 2 | opacity above 100% added to the alpha channel (DLL) | :16212 | with stage 1 | |
| 3 | blur, then carving the original selection's shape | :16214-16222, `realtimePasteInPlaceBlurrator()` :14569 | with stage 1 | its own result, by its own key (:14581); a hit hands out a copy (:14584) |
| 4 | orientation, flips, turn, skew | :16224-16232, `realtimePasteInPlaceRotator()` :14477 → `RotateAndSkewBitmap()` :14435 | with stage 1 | its own result (:14488); a hit hands out a copy (:14491) |
| 5 | alpha mask, when no blend mode is chosen | :16234-16245, `realtimePasteInPlaceAlphaMasker()` :15955 | with stage 1 | its own result (:15976); a hit hands out a copy (:15979) |
| 6 | colour adjustments (two GDI+ effects) | :16247-16261, `applyPersonalizedColorsBMP()` :16037 | with stage 1 | nothing of its own |
| 7 | size and position on screen; **the gate** | :16264-16285 | every frame | |
| 8 | blend path: the object resized to its on-screen size; the picture behind it fetched at that size; the glass blur; the blend (DLL) | :16312-16359 | every frame | the resized object replaces the kept bitmap (:16327, :16472-16473); the backdrop by position (:16671) |
| 9 | blend path with a mask: mask at the on-screen size, merge (DLL) | :16366-16381 | every frame | by its own key |
| 10 | copy of the bitmap to draw | :16365 | every frame | |
| 11 | draw on the layer: scaled to the on-screen size, opacity through a colour matrix | :16435 (:16399-16416 for images with transparency) | every frame | |

The key of stage 1 (:16194) holds the tool's options, the turn, the skew and **the opacity**; it does not hold the selection's position or size. So a move or a size step reuses the kept bitmap and runs stages 7 to 11 only; a turn step, a skew step and an opacity step run everything.

### 2.5 The gate

```
VPmpx := Round((ResizedW * ResizedH)/1000000, 3)
MAINmpx := Round((mainWidth * mainHeight)/1000000, 3) + 2
allowPreviewThis := (previewMode!=1 || VPmpx<MAINmpx || forceSlowLivePreviewMode=1) ? 1 : 0
If (VPmpx>530 && previewMode=1)
   allowPreviewThis := 0
```

`ResizedW` x `ResizedH` is the on-screen size. When the test fails, stages 8 to 11 are skipped and a half-transparent grey rectangle (or the crop shape) is filled instead (:16436-16447). «Force larger-than-viewport preview» (:50533) overrides it up to 530 MP; its tooltip says «QPV can become utterly slow if this option is activated...».

### 2.6 Huge images

The same function serves huge images, with these differences: no blur, no turn, no mask; the colour adjustments go through the DLL (:16248-16259); the picture behind the object comes from the kept screen section, copied whole at each call (`retrieveQPVscreenImgSection("last")`, :87259-87262, used at :16630). The stamp and the «object» are both copies fitted to the viewport (run: a 900x600 selection gave a 953x635 stamp), so a zoomed-in preview cannot be sharper than the stamp without reading the image again.

## 3. What a step costs today

### 3.1 Method

The kit (section 8) renames 42 functions of a scratch copy of the application and puts recording wrappers in their place; nothing else is changed. A test opens a 4800x3200 photograph-like image, selects 900x600 pixels, opens «Transform selected area», sets a zoom level with the selection centred, and performs the steps the drag loop and the slider loop perform: two calls with nothing changed, four move steps, four size steps, four turn steps of 3°, four opacity steps, then one zoom step. Each step is recorded on its own; a table row is the median of a kind's steps after the first. The viewport quality was «high» unless noted.

How to read a table row:

| Cell | Meaning |
|---|---|
| Zoom «4 forced» | zoom 4 with «Force larger-than-viewport preview» ticked |
| Preview «shown, kept» | the object is drawn; stages 1 to 6 of section 2.4 did not run, the kept bitmap was reused |
| Preview «shown, rebuilt» | the object is drawn; stages 1 to 6 ran again |
| Preview «grey box» | the gate refused the frame |
| «4 x, 2.31» | four bitmaps (or passes, or draws) of 2.31 MP in all; bitmaps under 0.02 MP are left out |
| Pushes | layer pushes during the step |
| Wine ms | the step's time under Wine, for comparing rows only |

Three things to keep in mind when reading the tables:

- **The viewport of the headless Wine session is 954x727, 0.69 MP.** There the gate sits at 2.69 MP. A 1920x1080 viewport has 3 times, a 3840x2160 one 12 times as many pixels; megapixel figures scale with them.
- **Megapixels are the measure, not milliseconds.** The megapixel counts are exact and hold on any machine. Wine's GDI+ and its layered windows have nothing in common with Windows' in speed; its milliseconds are given only to compare one row with another. The DLL's passes are the same machine code on both.
- «Work per visible MP» adds up every megapixel copied, resampled, passed through the DLL or drawn on the layer during the step, and divides by the megapixels of the object that end up visible. It is a rough measure of waste, not a time.

### 3.2 Plain path

Scenario «plain»: no blend mode, opacity 100%. Object 900x600, stamp 900x600.

| Zoom | Step | Preview | Object on screen, MP | Visible, MP | Bitmaps copied | Resampled by GDI+ into bitmaps | DLL passes, colour effects | Drawn on the layer (visible MP) | Pushes | Work per visible MP | Wine ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.2 | move | shown, kept | 0.02 | 0.02 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.02 | 2 | 26 | 33 |
| 0.2 | size | shown, kept | 0.02 | 0.02 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.02 | 2 | 24 | 35 |
| 0.2 | turn | shown, rebuilt | 0.02 | 0.02 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.02 | 2 | 197 | 96 |
| 0.2 | opacity | shown, rebuilt | 0.02 | 0.02 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.02 | 1 | 51 | 21 |
| 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 40 |
| 1 | size | shown, kept | 0.58 | 0.58 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.58 | 2 | 2 | 91 |
| 1 | turn | shown, rebuilt | 0.48 | 0.48 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.48 | 2 | 9 | 138 |
| 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 1 | 3 | 25 |
| 2.2 | move | shown, kept | 2.61 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 93 |
| 2.2 | size | **grey box** | 2.80 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 1 | 38 |
| 2.2 | turn | shown, rebuilt | 2.33 | 0.69 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.69 | 2 | 6 | 159 |
| 2.2 | opacity | shown, rebuilt | 2.61 | 0.69 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 1 | 3 | 83 |
| 4 | move | **grey box** | 8.64 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 1 | 33 |
| 4 | size | **grey box** | 9.26 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 1 | 33 |
| 4 | turn | **grey box** | 7.72 | 0.69 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 2 | 5 | 95 |
| 4 | opacity | **grey box** | 8.64 | 0.69 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 1 | 2 | 20 |
| 4 forced | move | shown, kept | 8.64 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 84 |
| 4 forced | size | shown, kept | 9.26 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 95 |
| 4 forced | turn | shown, rebuilt | 7.72 | 0.69 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.69 | 2 | 6 | 153 |
| 4 forced | opacity | shown, rebuilt | 8.64 | 0.69 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 1 | 3 | 76 |
| 8 forced | move | shown, kept | 34.56 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 90 |
| 8 forced | size | shown, kept | 37.02 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 89 |
| 8 forced | turn | shown, rebuilt | 30.87 | 0.69 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.69 | 2 | 6 | 150 |
| 8 forced | opacity | shown, rebuilt | 34.56 | 0.69 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 1 | 3 | 81 |

### 3.3 Blend path

Scenario «blend»: «Multiply», opacity 100%, same object.

| Zoom | Step | Preview | Object on screen, MP | Visible, MP | Bitmaps copied | Resampled by GDI+ into bitmaps | DLL passes, colour effects | Drawn on the layer (visible MP) | Pushes | Work per visible MP | Wine ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.2 | move | shown, kept | 0.02 | 0.02 | 4 x, 0.76 | 0 x, 0.00 | 1 x, 0.02 | 2 x, 0.04 | 2 | 38 | 72 |
| 0.2 | size | shown, kept | 0.02 | 0.02 | 4 x, 0.76 | 1 x, 0.02 | 1 x, 0.02 | 2 x, 0.05 | 2 | 37 | 75 |
| 0.2 | turn | shown, rebuilt | 0.02 | 0.02 | 5 x, 3.21 | 2 x, 0.56 | 1 x, 0.02 | 2 x, 0.04 | 2 | 198 | 159 |
| 0.2 | opacity | shown, rebuilt | 0.02 | 0.02 | 3 x, 0.58 | 1 x, 0.02 | 1 x, 0.02 | 2 x, 0.04 | 1 | 31 | 33 |
| 1 | move | shown, kept | 0.54 | 0.54 | 4 x, 2.31 | 0 x, 0.00 | 1 x, 0.54 | 2 x, 1.08 | 2 | 7 | 109 |
| 1 | size | shown, kept | 0.58 | 0.58 | 4 x, 2.43 | 2 x, 1.16 | 1 x, 0.58 | 2 x, 1.15 | 2 | 9 | 172 |
| 1 | turn | shown, rebuilt | 0.48 | 0.48 | 8 x, 4.66 | 2 x, 1.02 | 1 x, 0.48 | 2 x, 0.96 | 2 | 15 | 187 |
| 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 3 x, 1.62 | 0 x, 0.00 | 1 x, 0.54 | 2 x, 1.08 | 1 | 6 | 56 |
| 2.2 | move | shown, kept | 2.61 | 0.69 | 4 x, 8.53 | 1 x, 2.61 | 1 x, 2.61 | 2 x, 1.39 | 2 | 22 | 190 |
| 2.2 | size | **grey box** | 2.80 | 0.69 | 1 x, 2.67 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 4 | 44 |
| 2.2 | turn | shown, rebuilt | 2.33 | 0.69 | 8 x, 10.21 | 3 x, 5.21 | 1 x, 2.33 | 2 x, 1.39 | 2 | 28 | 342 |
| 2.2 | opacity | shown, rebuilt | 2.61 | 0.69 | 3 x, 5.77 | 1 x, 2.61 | 1 x, 2.61 | 2 x, 1.39 | 1 | 18 | 214 |
| 4 | move | **grey box** | 8.64 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 1 | 32 |
| 4 | size | **grey box** | 9.26 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 2 | 1 | 33 |
| 4 | turn | **grey box** | 7.72 | 0.69 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 2 | 5 | 95 |
| 4 | opacity | **grey box** | 8.64 | 0.69 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 0 x, 0.00 | 1 | 2 | 20 |
| 4 forced | move | shown, kept | 8.64 | 0.69 | 4 x, 26.61 | 1 x, 8.64 | 1 x, 8.64 | 2 x, 1.39 | 2 | 65 | 359 |
| 4 forced | size | shown, kept | 9.26 | 0.69 | 4 x, 28.46 | 2 x, 18.51 | 1 x, 9.26 | 2 x, 1.39 | 2 | 83 | 798 |
| 4 forced | turn | shown, rebuilt | 7.72 | 0.69 | 8 x, 26.36 | 3 x, 15.97 | 1 x, 7.72 | 2 x, 1.39 | 2 | 74 | 703 |
| 4 forced | opacity | shown, rebuilt | 8.64 | 0.69 | 3 x, 17.82 | 1 x, 8.64 | 1 x, 8.64 | 2 x, 1.39 | 1 | 53 | 511 |
| 8 forced | move | shown, kept | 34.36 | 0.69 | 4 x, 103.77 | 1 x, 34.36 | 1 x, 34.36 | 2 x, 1.39 | 2 | 251 | 1107 |
| 8 forced | size | shown, kept | 36.92 | 0.69 | 4 x, 111.44 | 2 x, 73.83 | 1 x, 36.92 | 2 x, 1.39 | 2 | 322 | 2832 |
| 8 forced | turn | shown, rebuilt | 30.87 | 0.69 | 8 x, 95.82 | 3 x, 62.28 | 1 x, 30.87 | 2 x, 1.39 | 2 | 274 | 2280 |
| 8 forced | opacity | shown, rebuilt | 34.56 | 0.69 | 3 x, 69.66 | 1 x, 34.56 | 1 x, 34.56 | 2 x, 1.39 | 1 | 202 | 1902 |

### 3.4 The other scenarios, a few rows of each

| Scenario | Set-up (object 900x600 unless noted) |
|---|---|
| opacity50 | no blend mode, opacity 50% |
| blendglass | «Multiply» with the glass effect «Moderate» |
| mask | a linear gradient alpha mask, no blend mode |
| colourfx | «Colour adjustments» ticked: hue, saturation, brightness |
| blur | «Image blur» 20 |
| blendmask | «Multiply» and the linear gradient mask |
| bigobject, bigobjectblend | an object of 3600x2400, its stamp 954x636; plain and «Multiply» |
| alphablend | an image with an alpha channel (2400x1600), object 600x400, «Multiply» |
| hugeplain, hugeblend | the same image in huge-image mode; plain and «Multiply» |
| plainlowq | plain, with the viewport quality «low»: the layer draws in mode 5, nearest neighbour |
| gamma | plain, with «Gamma correction» ticked |

| Scenario | Zoom | Step | Preview | Object on screen, MP | Visible, MP | Bitmaps copied | Resampled by GDI+ into bitmaps | DLL passes, colour effects | Drawn on the layer (visible MP) | Pushes | Work per visible MP | Wine ms |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| opacity50 | 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 47 |
| opacity50 | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 5 x, 3.24 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.48 | 2 | 9 | 147 |
| opacity50 | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 2 x, 1.08 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 1 | 3 | 24 |
| blendglass | 1 | move | shown, kept | 0.54 | 0.54 | 5 x, 2.85 | 0 x, 0.00 | 2 x, 1.08 | 2 x, 1.08 | 2 | 9 | 113 |
| blendglass | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 9 x, 5.14 | 2 x, 1.02 | 2 x, 0.96 | 2 x, 0.96 | 2 | 17 | 196 |
| blendglass | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 3 x, 1.62 | 0 x, 0.00 | 1 x, 0.54 | 2 x, 1.08 | 1 | 6 | 58 |
| mask | 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 43 |
| mask | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 8 x, 5.40 | 1 x, 0.54 | 1 x, 0.72 | 1 x, 0.48 | 2 | 15 | 253 |
| mask | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 4 x, 2.16 | 0 x, 0.00 | 1 x, 0.54 | 1 x, 0.54 | 1 | 6 | 62 |
| colourfx | 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 40 |
| colourfx | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 5 x, 3.24 | 1 x, 0.54 | 1 x, 0.72 | 1 x, 0.48 | 2 | 10 | 140 |
| colourfx | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 2 x, 1.08 | 0 x, 0.00 | 1 x, 0.54 | 1 x, 0.54 | 1 | 4 | 25 |
| blur | 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 42 |
| blur | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 6 x, 3.78 | 1 x, 0.54 | 0 x, 0.00 | 1 x, 0.48 | 2 | 10 | 140 |
| blur | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 3 x, 1.62 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 1 | 4 | 26 |
| blendmask | 1 | move | shown, kept | 0.54 | 0.54 | 6 x, 3.39 | 0 x, 0.00 | 2 x, 1.08 | 2 x, 1.08 | 2 | 10 | 111 |
| blendmask | 1 | turn | shown, rebuilt | 0.48 | 0.48 | 11 x, 6.11 | 2 x, 1.02 | 2 x, 0.96 | 2 x, 0.96 | 2 | 19 | 258 |
| blendmask | 1 | opacity | shown, rebuilt | 0.54 | 0.54 | 5 x, 2.70 | 0 x, 0.00 | 2 x, 1.08 | 2 x, 1.08 | 1 | 9 | 63 |
| bigobject | 1 forced | move | shown, kept | 8.64 | 0.69 | 1 x, 0.61 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 89 |
| bigobjectblend | 1 forced | move | shown, kept | 8.64 | 0.69 | 4 x, 26.61 | 1 x, 8.64 | 1 x, 8.64 | 2 x, 1.39 | 2 | 65 | 359 |
| alphablend | 1 | move | shown, kept | 0.24 | 0.24 | 3 x, 1.17 | 0 x, 0.00 | 1 x, 0.24 | 2 x, 0.48 | 2 | 8 | 80 |
| alphablend | 4 forced | move | shown, kept | 3.84 | 0.69 | 3 x, 8.37 | 1 x, 3.84 | 1 x, 3.84 | 2 x, 1.39 | 2 | 25 | 226 |
| hugeplain | 1 | move | shown, kept | 0.54 | 0.54 | 1 x, 0.61 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.54 | 2 | 2 | 83 |
| hugeplain | 4 forced | move | shown, kept | 8.64 | 0.69 | 1 x, 0.61 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 88 |
| hugeblend | 1 | move | shown, kept | 0.54 | 0.54 | 3 x, 1.77 | 0 x, 0.00 | 1 x, 0.54 | 2 x, 1.08 | 2 | 6 | 104 |
| hugeblend | 4 forced | move | shown, kept | 8.64 | 0.69 | 3 x, 17.97 | 1 x, 8.64 | 1 x, 8.64 | 2 x, 1.39 | 2 | 53 | 349 |
| plainlowq | 2.2 | move | shown, kept | 2.61 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 50 |
| plainlowq | 4 forced | move | shown, kept | 8.64 | 0.69 | 1 x, 0.54 | 0 x, 0.00 | 0 x, 0.00 | 1 x, 0.69 | 2 | 2 | 44 |
| gamma | 1 | move | shown, kept | 0.54 | 0.54 | 4 x, 2.31 | 0 x, 0.00 | 0 x, 0.00 | 2 x, 1.08 | 2 | 6 | 52 |
| gamma | 4 forced | move | shown, kept | 8.64 | 0.69 | 4 x, 18.51 | 1 x, 8.64 | 0 x, 0.00 | 2 x, 1.39 | 2 | 41 | 318 |

### 3.5 What one step is made of

A move step at 100% zoom, plain path (run «plain», zoom 1, move, third step; Wine milliseconds):

```
drawImgSelectionOnWindow  live                                                     43 ms
   drawTextInBox                                                                     1    the selection's text box, a new bitmap per step
   doLayeredWinUpdate → hGDIinfosWin                                                 5    push 1: the selection frame
   corelivePreviewsImageEditing                                                     19
      corePasteInPlaceActNow                                                         7
         trGdip_CloneBitmap 900x600                                                  1    the kept bitmap, copied to be drawn
         draw on the layer, 900x600 → 900x600, mode 6                                5
      doLayeredWinUpdate → hGDIwin                                                   7    push 2: the object
```

The 18 ms not listed are the script's own work on the selection frame (its path, lines and dots through GDI+) and two clears of the canvas.

A move step at zoom 4 with «Force larger-than-viewport preview», blend path (run «blend», zoom 4 forced, move, third step):

```
drawImgSelectionOnWindow  live                                                    359 ms
   doLayeredWinUpdate → hGDIinfosWin                                                11    push 1
   corelivePreviewsImageEditing                                                    329
      corePasteInPlaceActNow                                                       309    object's rectangle: -1239,-777, 3600x2400
         getImgSelectedAreaEditMode                                                225    the backdrop
            trGdip_CloneBitmap 954x727                                               1       the whole viewport frame, copied
            draw into a new 3600x2400 bitmap                                       199       the crop, mostly outside the frame
            trGdip_CloneBitmap 3600x2400                                            22       a copy for the function's own cache
         trGdip_CloneBitmap 3600x2400                                               15    the backdrop copied to be blended into
         QPV_BlendBitmaps 3600x2400                                                 28    8.64 MP blended
         draw on the layer, 3600x2400, clipped to 954x727                           15    the backdrop
         draw on the layer, 3600x2400, clipped to 954x727                           15    the blended result over it
      doLayeredWinUpdate → hGDIwin                                                  11    push 2
```

### 3.6 What the numbers say

- **Plain path, any zoom:** one copy of the stamp, one draw clipped to the viewport, two pushes. The draw's cost follows the visible part: zoom 2.2 and zoom 4 forced cost the same. Small objects are dominated by the fixed part of a step: at zoom 0.2 the copy and the draw take 3 of the step's 33 ms under Wine, the two pushes 10, the script's work on the selection frame the rest.
- **Blend path:** below 100% the work is small in megapixels, but four bitmaps are made per move step, among them a copy of the whole viewport frame. Once the object is larger than the viewport, the work grows with the on-screen size: 22 MP of work per visible MP at zoom 2.2, 65 at zoom 4, 251 at zoom 8, and the gate is the only thing that stops it.
- **Plain path with «Gamma correction» ticked:** it fetches the backdrop as the blend path does (:16312-16319) and draws it under the object, so it has the blend path's copies without the blend: 41 MP of work per visible MP at zoom 4.
- **A size step in the blend path** resizes the kept bitmap anew at each step, from the previous step's result (the trace shows `src 3684x2456 → 3726x2484`, not `900x600 → …`); see S1 in section 7.
- **A turn step** rebuilds as much at zoom 0.2 as at 100% (the stamp is turned at its full size whatever the object's size on screen): 197 MP of work per visible MP at zoom 0.2.
- **An opacity step** is a rebuild in every scenario («shown, rebuilt»), and with a mask or colour adjustments it re-runs them.
- **One zoom step** renders the picture once and the preview once, with four pushes (the message, the picture, the object, the selection frame).

## 4. Findings

Each finding names a cost of the present code. «Run» means the instrumented run shows it; «read» means it follows from the code alone.

**F1. The gate removes the preview when zoomed in, and the plain path does not need it.** (run) The gate's quantity is the on-screen size (:16281); the plain path's cost follows the visible part (section 3.2: zoom 2.2 against zoom 4 forced). The gate also trips at 100% zoom for any object larger than the viewport plus 2 MP, and in the middle of a size drag (run «plain», zoom 2.2: the move steps are shown, the size steps are grey).

**F2. The blend path processes the whole on-screen size, and so does the plain path with gamma correction.** (run) At :16327-16328 the object and the backdrop are brought to `ResizedW` x `ResizedH`; `QPV_BlendBitmaps()` (:16357) runs over all of it; the result is drawn clipped. Per move step at zoom 4 forced: three bitmaps of 8.64 MP made and four alive at once (138 MB at this small viewport; 553 MB at zoom 8), 65 MP of work per visible MP. With a mask (stage 9) the mask and one more merge pass are added at the same size. With «Gamma correction» ticked and no blend mode, the backdrop is still fetched and drawn at the on-screen size (run «gamma», zoom 4 forced: 18.5 MP copied, 8.6 MP resampled per move step).

**F3. The backdrop is fetched by copying the whole viewport frame, at each step.** (run) `getImgSelectedAreaEditMode()` keeps a viewport copy with the viewport effects applied (`prevBlurredBMP`), meant to last while the view is the same (:16682), but disposes it right after use (:16734-16735), so the test at :16682 is always true: each step copies `ViewPortBMPcache` whole (:16687), re-applies the viewport's colour effects if any, crops (:16733), and copies the crop once more for a cache that only an identical frame can hit (:16757; its key holds the position, :16671). Run «blend», zoom 1, move: `trGdip_CloneBitmap 954x727`, `trGdip_CloneBitmapArea → 900x600`, `trGdip_CloneBitmap 900x600` inside this function, then one more copy at :16348. On images with transparency `getImgOriginalSelectedAreaEdit()` (:54799) does keep its copy per view, at the picture's full visible size.

**F4. Bitmaps are copied to be read.** (run) The bitmap to draw is copied at each frame (:16365) and disposed after the draw (:16457). Each cached stage hands out a copy on a hit and stores a copy on a miss (:14491, :14509, :14584, :14647, :15979, :16032, :25330, :25379). Counts per step, stamp-sized or larger: move 1 (plain), 4 (blend), 5 (blend with glass), 6 (blend with a mask); turn 5 (plain), 6 (with blur), 8 (with a mask, or with a blend mode), 11 (both).

**F5. The opacity is in the keys.** (run) `PasteInPlaceOpacity` is part of the key at :16194 and of the masker's at :16237. Up to 100% it is applied only by the draw (:16419, :16435) or by the blend (:16356); above 100% the part that changes the bitmap, `opacityExtra`, is in the keys on its own. So each opacity step below 100% rebuilds the kept bitmap for nothing: 2 copies (plain), plus the mask's rebuild (run «mask»: 4 copies and a DLL pass per step), plus both GDI+ colour effects (run «colourfx»: `applyPersonalizedColorsBMP` at each step).

**F6. A turn step resamples twice and rebuilds what comes after the turn.** (run) Stage 4 turns the stamp into a new bitmap through GDI+ (:14464-14465), then the draw resamples that bitmap again to the on-screen size. Stages 5 and 6 come after the turn, so the mask is regenerated and the colour effects are re-applied at each step, on the larger turned bitmap (run «mask», turn: 8 copies, 5.4 MP; run «colourfx», turn: the effects on 0.72 MP instead of 0.54).

**F7. The stages ignore how small the object is on screen.** (run) Zoomed out, a turn step still turns the full stamp: at zoom 0.2 the object covers 0.02 MP and the step copies 3.2 MP and resamples 0.54 MP.

**F8. Each drag step pushes twice and clears twice.** (run) `drawImgSelectionOnWindow("live")` clears the second canvas (:86675), draws the frame and pushes it to `hGDIinfosWin` (:86852); then the preview clears the same canvas (:6277), draws the object and pushes it to `hGDIwin` (:6345). A push copies the whole viewport whatever was drawn. This is the fixed part of every drag step; on a large viewport it grows with the viewport, not with the object.

**F9. The layer draw takes GDI+'s costlier forms.** (read; the run shows the mode) With the viewport quality on, the object is drawn in mode 6 (HighQualityBilinear) over a picture that is itself nearest neighbour while the panel is open (section 2.1); run «plainlowq» shows the same steps in mode 5 at about half the time under Wine (50 against 93 ms at zoom 2.2). The source is a 32-bit bitmap with straight alpha, which GDI+ is known to draw more slowly than a premultiplied one; an opacity below 100% goes through a colour matrix (`lib/Gdip_All.ahk`:1700-1705), a slower path still. How much each of these costs on Windows is what part B of the timing script measures; Wine cannot tell.

**F10. Zoomed in, the preview enlarges the stamp.** (run «bigobject») For an object larger than the viewport the stamp is a reduction (3600x2400 → 954x636). At 100% zoom the preview shows it enlarged 3.8 times; the object itself is in memory on ordinary images.

**F11. The glass effect blurs at each step.** (run «blendglass») `applyVPeffectsAdvOnBMP()` (:16346, :25310) copies the backdrop crop, blurs it, and copies the result for a cache whose key holds the position (:16343): per move step two more copies and one blur pass of the on-screen size. Above zoom 2 with the object partly outside the viewport the blur is skipped (:16339-16340).

**F12. In the blend path the backdrop is drawn, then the blended result over it.** (run) On images without transparency both draws at :16415 and :16435 cover the same rectangle (run «blend»: two layer draws of the same size at each step); the second already contains the first.

**F13. The loops wait between two steps, whatever a step costs.** (read; the two timer figures were measured) The drag loop sleeps 1 ms at each pass (:10493) and renders when more than 25 ms of `A_TickCount` have gone by since the last render ended (:10758, :10787). AutoHotkey's `Sleep, 1` lasts 10 to 15.6 ms and `A_TickCount` moves in steps of 10 to 15.6 ms (AutoHotkey's documentation; part I of the timing script gave 10.6 ms and 16 ms under Wine), and nothing in QPV or its DLL raises the system timer's resolution (no `timeBeginPeriod` or `NtSetTimerResolution` in the sources). With 15.6 ms steps the test «more than 25» passes at the second timer step after the render: 16 to 31 ms of waiting, about 23 on average, added to every step. The slider loop tests 50 ms (:110661), but before that it reads the mouse through `GetPhysicalCursorPos()` (:110588), which hands out a position up to 70 ms old (`lib/shell-stuff.ahk`:2369-2374) and sleeps 10 ms while that position is unchanged (:110591-110596): a slider step every 70 to 78 ms at the most. Today these waits are a part of each step; once a step costs a few milliseconds they are nearly all of it.

**F14. No frame is ever skipped as unchanged.** (run, step «idle») A call with nothing changed redraws and pushes again.

## 5. Options

For each option: what would change, where, what the gain rests on, whether the preview would then differ from Apply, and what it needs. None of them changes Apply.

### Group A: small changes in the AHK code, each on its own

✅ marks what was applied (section 10).

✅ **A1. No gate in the plain path.** At :16283, let the plain path through whatever its megapixels: no blend mode after `protectAlphaBlendMode()`, and «Gamma correction» unticked, since with it the plain path fetches a backdrop at the on-screen size (:16312-16319; run «gamma»). The gamma-corrected plain path is covered by A8 or C1 instead. Basis: section 3.2, the draw is clipped. A mask without a blend mode is applied to the stamp (stage 5), so it rides along. Preview against Apply: unchanged. Risk: Windows' GDI+ might not clip as cheaply as Wine's; part B of the timing script («whole» at zoom 16 against zoom 1.03) answers that, and A2 removes the question.

✅ **A2. Ask for the visible part only.** Instead of drawing the whole bitmap into an on-screen rectangle of any size, compute the visible part and its source rectangle in the bitmap, and draw only that (`Gdip_DrawImage()` already takes a source rectangle). The picture's own draw does exactly this at :87036-87049, with the edges snapped to whole pixels (`snapImgEdgeToVPpixel()`). The destination then never exceeds the viewport, whatever the zoom, on any GDI+. It also is the first half of B1 and A8. Preview against Apply: unchanged.

✅ **A3. No copy to draw; fewer copies between stages.** The plain path can draw the kept bitmap itself; :16365 and :16457 need a flag saying whether `thisBMP` is its own bitmap. The stages could hand out the kept bitmap instead of a copy when the caller only reads it. Basis: F4. Gain: one stamp-sized copy per step; three to six per turn step. Risk: a stage disposing a bitmap someone still reads; `validBMP()` already makes a second dispose harmless.

✅ **A4. Opacity out of the kept bitmap's key.** Three key lines change together: `PasteInPlaceOpacity` leaves the key of the kept bitmap (:16194) and the plain path's masker key (:16237), and it **enters** the blend path's masker key (:16372), which so far received it only through the first key and whose input, the blended bitmap, does depend on the opacity. `opacityExtra` stays where it is. Run `testSPt`, an opacity change from 100% to 50% and back with nothing else changed, on three texts of the script:

| Text | plain | mask | blend | blend + mask |
|---|---|---|---|---|
| `cdbca9d` | rebuilt; follows | rebuilt; follows | rebuilt; follows | rebuilt; follows |
| opacity out of :16194 only | kept; follows | kept; follows | kept; follows | kept; **stale: 0 of 900 pixels change** |
| the three lines | kept; follows | kept; follows | kept; follows | kept; follows |

With a blend mode and a mask the mask is still merged again at each opacity step, as it must be. Basis: F5. An opacity step then costs what a move step costs. Preview against Apply: unchanged.

✅ **A5. One push per drag step.** In the «live» branch with a panel open (:86850-86853), draw the object first, then the selection frame on the same canvas, and push once, to one layer. `hGDIinfosWin` is cleared when the drag begins (:86536-86538) and everything is redrawn when it ends (:10799-10800). Saves one full-viewport push and one full-viewport clear per step. Variant A5b: keep both pushes but hand `UpdateLayeredWindowIndirect()` a dirty rectangle for the object's layer (the union of the object's previous and present rectangles); it helps only while the object is small on screen, where a step is already cheap, and the selection frame's guide lines span the viewport (:86705-86708). Part F of the timing script measures a push and a quarter-viewport dirty push.

✅ **A6. Nearest neighbour for the object.** Set the second canvas to mode 5 for the object's draw. While a panel is open the picture is nearest neighbour already, so the object would match what it sits on. A variant keeps mode 6 for the frame drawn when the mouse is released (the drag's end redraws anyway, :10800). Basis: F9; part B of the timing script. Preview against Apply: the preview's smoothing changes; Apply's does not.

✅ **A7. The backdrop without the whole-viewport copy.** Three separate lines of work: (a) when no viewport effect and no glass blur is active, crop `ViewPortBMPcache` directly instead of copying it first (:16687); (b) keep `prevBlurredBMP` while the view and the frame are unchanged, as :16682 intends. Removing the dispose at :16734-16735 is not enough: the key that would then guard it, `prevFXid` (:16667-16668), holds the view but not the frame's content (no undo level, no `UserMemBMP`; those sit only in `thisState`, :16671), so the backdrop would go stale after an Apply with the panel kept open or an undo. The key needs the frame's identity: the identity string that `QPV_ShowImgonGui()` builds for the frame (:86991; it is static to that function, so it would have to be handed out) or a count of renders, not the handle of `ViewPortBMPcache`, which is disposed and created again at each render (:87076-87077) and whose address can come back; (c) drop the copy at :16757, whose cache only an identical frame can use. Basis: F3. Saves two viewport-sized copies per blend step. And (d), F12: with a blend mode on images without transparency, skip the draw at :16415; the gamma-corrected plain path needs that draw.

✅ **A8. The blend path on the visible part only.** Compute the visible part as in A2. Bring only that part of the kept object to its on-screen size (one GDI+ draw with a source rectangle into a new bitmap of the visible part's size); crop the backdrop to the same rectangle, which lies inside the viewport frame by construction; blend the two (the present `QPV_BlendBitmaps()`); draw at 1:1. Every bitmap is at most viewport-sized, at any zoom; the gate and the 530 MP limit lose their purpose for this path. The kept bitmap stays the stamp-sized one, which also ends S1. With a mask and a blend mode (stage 9), the simplest route is to apply the mask to the stamp as the plain path does and to let the blend weigh it through the object's alpha; the preview could then differ slightly from Apply at the mask's soft edges. Basis: F2. Preview against Apply: the same picture, except the mask note.

✅ **A9. The glass blur once per view.** With A7(b) in place, key included, blur the kept viewport copy once (the function has the parameter for it, :16713-16717, unused since the call at :16344 was replaced) and crop from it at each step. The blur then costs one viewport-sized pass when the view changes and nothing per move. Preview against Apply: near the object's edges the blur takes in real neighbours instead of the crop's own border; Apply blurs the crop.

**A10. The opacity through the push.** `doLayeredWinUpdate()` takes an opacity for the whole layer (:5794, :5834), applied by the compositor at no cost per pixel; in the plain path the object could be drawn at full opacity and the layer pushed at the slider's value, with no colour matrix. The drawback is that the layer does not hold the object alone: the erased area's hatch, the crop outline and the viewport grid (section 2.1) would fade with it, so they would have to move to another layer first. Opacities above 100% stay as they are.

### Group B: restructuring, still without a DLL build

✅ **B1. The picture's own recipe for the object.** The picture is drawn each frame as: OpenCV resize of the visible source rectangle to its on-screen size in the DLL (`OpenCV_GdipResizeBitmap()`, :15537; `lib/open-cv-func.h`:397), giving a premultiplied bitmap «meant to be drawn», then a 1:1 nearest-neighbour draw (:87061-87067). The object can take the same route: source = the kept bitmap, rectangle = the visible part mapped back. OpenCV's resize is multi-threaded and vectorized; GDI+'s scaled draw is neither. The 1:1 draw of a premultiplied bitmap is GDI+'s cheapest. Mode 6 (nearest on pixel centres) while dragging, linear or cubic for the frame after the mouse is released, if wanted. An opacity below 100% still needs a colour matrix on the 1:1 draw, or C2. Basis: it is the path the picture already takes at every frame at the same viewport size, so the object would cost about what the picture costs; part D of the timing script against part B. Preview against Apply: the resampling filter differs (OpenCV's against GDI+'s).

✅ **B2. Turn, skew, orientation and flips at draw time.** In the plain path, replace stage 4 by a world transform on the second canvas for the object's draw (a matrix built as in `determineSizeRotateSkew()`, :14397, followed by the scale and the position). One resample instead of two, no turned bitmap, no copies; a turn step then runs stages 7 to 11 only, like a move step, because the turn leaves the key. Keep stage 4 as it is whenever a mask is on (the mask is laid over the turned bitmap) and for Apply. In the blend path the same matrix can draw the object straight into the visible part's bitmap of A8. Basis: F6; part C of the timing script. Preview against Apply: edges of a turned object are no longer smoothed in nearest-neighbour mode; the sizes follow the same formulas.

✅ **B3. Smaller stamps for small on-screen sizes.** Keep the stamp at full, half, quarter and eighth size and run stages 1 to 6 on the smallest one that still covers the on-screen size. Zoomed out, a turn, blur, mask or colour step then touches 4 to 64 times fewer pixels. The level becomes part of the keys; the blur amounts are already scaled to the stamp (:14602-14603). Basis: F7. Preview against Apply: none beyond what the stamp already causes.

✅ **B4. The full object as the source when zoomed in.** When the on-screen size exceeds the stamp's and `userClipBMPpaste` is larger than the stamp, take the visible part from the object, not from the stamp. With no stage active (no blur, no colour adjustment, no turn) this is a different source bitmap for B1 or A2 and costs nothing more per frame. With stages active, they would have to run on the full object once (as Apply does) and be kept; that fits a render made after the mouse is released, with the stamp serving while it moves. Ordinary images only: on huge images the object is a viewport-sized copy too. Basis: F10. Preview against Apply: closer to Apply than today.

**B5. The object kept at its on-screen size.** After B1, keep the resized visible part (or the whole object at its on-screen size while that is at most about twice the viewport) between frames. A move step inside the viewport then needs no resampling: a 1:1 draw at the new position. Going one step further, the kept bitmap can be a premultiplied GDI bitmap blitted with `AlphaBlend()`, whose constant-alpha argument gives the opacity without a colour matrix (part G of the timing script). `AlphaBlend()` does not mirror, so a flipped viewport would need the kept bitmap flipped.

✅ **B6. Keep the object while panning.** Today the object's layer is blanked during a pan (:85737-85744), because a preview frame costs too much there. Once a step is cheap, the preview can be rendered at each pan step like the picture.

**B7. Skip a frame that would be identical.** Compare one key made of everything the frame depends on with the last pushed one, and return early. Basis: F14. The gain is small (the redundant calls are the ones after a zoom step and on panel events), and the risk is the class of defect the 12-15 audit found five times: a key that lacks an input, and so a stale preview. I would not take it.

### Group C: with the DLL

**C1. The fill engine of huge images as the preview's engine.** `FillSelectArea()` (`qpv-main.cpp`:947) already does, in one multi-threaded pass, what stages 8 to 11 do in five: it stretches an overlay over the selection box with a bilinear or cubic filter computed per destination pixel (`rescaleBitmapJIT` = 2, :996-1036), drops whatever falls outside the buffer it is given, applies the opacity and the blend mode (mode 0 is «Normal»), and writes the result into that buffer. It is how a transform is applied on huge images (:22577-22637). The fill tool's huge-image preview already runs it on a capture of the visible viewport (`livePreviewHugeImageFillSelArea()`, :19091-19227). A transform preview on the same pattern: copy the visible part of the viewport frame; declare the object's on-screen rectangle as the selection box, relative to that copy; call `FillSelectArea()` with the kept stamp as the overlay; draw the copy at 1:1. One copy, one pass and one draw of the visible part, for the plain path and for every blend mode, at any zoom, with no new DLL code and no DLL build. What it does not cover: a turn (the stretch is axis-aligned; stage 4 stays in front of it), nearest neighbour (its cheapest filter is bilinear), and one difference in arithmetic: for an overlay with an alpha channel its opacity is subtractive (:1103-1104) where GDI+'s is multiplicative, so half-transparent pixels of the object would fade differently in the preview than at Apply on ordinary images. The erased area's hatch would not be part of the backdrop it blends with, as in today's blend path. The selection state it reads is global to the DLL (`prepareSelectionArea()`), which every caller sets before its own call, as the present previews do.

**C2. Two small additions to existing exports.** (a) An opacity argument for `openCVresizeGdipBitmap()`: its output is premultiplied, so scaling all four channels in the same pass gives the opacity without a colour matrix on the draw (B1). (b) A variant of `BlendBitmaps()` (`qpv-main.cpp`:420) that reads the backdrop from one buffer and writes to another, each with its own stride and start: with `trGdip_LockBits()` on a rectangle of `ViewPortBMPcache` (:18767 takes x, y, w, h) the backdrop is then read in place, with no copy at all.

**C3. A compositor of its own for the preview.** One export that takes the object's pixels, an inverse affine matrix (scale, turn, skew, flips), the backdrop's pixels, a rectangle, the opacity, the blend mode and a filter (nearest or bilinear), and writes premultiplied pixels straight into the second canvas, whose pixel pointer `CreateDIBSection()` returns (`lib/gdi.ahk`:2260 has the parameter; :77960 does not ask for it). Per frame: one multi-threaded pass over the visible part; no GDI+ at all, no intermediate bitmap, a turn at no extra cost, nearest neighbour available, the opacity multiplicative as at Apply. `FillSelectArea()`'s per-axis tables (`buildJITaxis()`, :788) and `CalculateNewBlendModes()` are the parts to build it from; OpenCV's `warpAffine()`, already linked, is the alternative for the geometry. This is the fastest a CPU preview can be: the work is one read and one write per visible pixel. Needs a DLL build and its matching AHK commit.

**C4. Rendering off the main thread.** With C3 the frame is a single DLL call with plain-data arguments, so it can run on a worker thread: the drag loop hands over the newest parameters and returns at once, the worker renders into a second buffer and posts a message when a frame is ready, a newer request replaces an unstarted one. The selection frame would then follow the mouse at the loop's own pace even when the object's frame takes long. It needs the lifetime rules the thumbnails pool already has (no bitmap freed while a job reads it). Worth it only if C3 alone still leaves long frames, which I do not expect below very large viewports.

### Group D: larger changes

**D1. The graphics card.** Direct2D or DirectComposition can hold the object as a texture and draw it with any matrix, opacity and blend effect at no CPU cost per frame. It would replace the layered-window scheme for this layer (Windows 8 or later for a transparent composition surface over a child window), and the DLL would own the device. The largest change here by far; I list it for completeness.

**D2. The object in a window of its own.** A layered window sized to the object, pushed once; a move is then `SetWindowPos()`, done by the compositor with no pixels touched by QPV. It fails for blend modes (the result depends on what is underneath), needs clipping against the toolbar and the window's edges, and differs on Windows 7, where the layers are not child windows. B5 gets most of its effect with none of this.

### Group E: the loops

**E1. Count the wait from the start of the last render, with a finer clock.** In the drag loop, measure the 25 ms from the moment the previous render began, with `QueryPerformanceCounter()` instead of `A_TickCount`, and skip the `Sleep, 1` on a pass that is going to render: the gap between two steps becomes the larger of 25 ms and the step's own time, instead of the step's time plus 16 to 31 ms. In the slider loop, read the mouse without the 70 ms cache (the loop already calls `MouseGetPos` through `GetMouseCoord2wind()` at :110631) and use the drag loop's 25 ms. `GetPhysicalCursorPos()` itself should stay as it is: the toolbar's zoom slider depends on its cache for its pace. Basis: F13; part I of the timing script. Preview against Apply: none. Risk: the sleeps in the slider loop were put there against lock-ups (:110582); `Sleep, -1`, which lets pending messages through without waiting, has to stay at each pass. The gain shows only after the steps themselves are cheap; with a 60 ms step it is a third, with a 10 ms step it is most of the time.

## 6. Ranking

Gain is given per kind of step. «Differs» says whether the preview would then look different from Apply.

| Option | Helps | Gain rests on | Differs from Apply | Needs | Effort | Risk |
|---|---|---|---|---|---|---|
| A1 no gate, plain path | zoomed in, plain | run: clipped draw | no | AHK | minutes | low; check on Windows |
| A2 visible part only | zoomed in, plain | read: the picture does it | no | AHK | hours | low |
| A4 opacity out of the kept bitmap's key | opacity steps | run: F5, `testSPt` | no | AHK | minutes | low with all three lines; a stale preview with fewer |
| A6 nearest neighbour | every step | timing script, part B | smoothing only | AHK | minutes | low |
| A3 fewer copies | every step; turn steps most | run: F4 | no | AHK | hours | medium: ownership of bitmaps |
| A5 one push per drag step | every drag step | run: F8; timing script, part F | no | AHK | hours | medium: layer contents during a drag |
| A7 backdrop without the viewport copy | blend steps | run: F3 | no | AHK | hours | medium: (b) needs the frame's identity in its key |
| A8 blend on the visible part | blend, zoomed in | run: F2 | mask edges, slightly | AHK | a day | medium: coordinates, flips, masks |
| A9 glass blur per view | blend + glass moves | run: F11 | blur at the object's edges | AHK | hours, after A7 | medium: the same key |
| A10 opacity through the push | opacity below 100%, plain path | read | no | AHK | hours | medium: what else sits on the layer |
| B1 the picture's recipe | every step | the picture's own frame cost | filter | AHK, existing export | a day | low |
| B2 turn at draw time | turn and skew steps | run: F6; timing script, part C | edge smoothing | AHK | a day or two | medium: matching Apply's geometry |
| B3 smaller stamps | zoomed out: turn, blur, mask, colour steps | run: F7 | no | AHK | a day | medium: keys |
| B4 full object when zoomed in | sharpness, not speed | run: F10 | closer to Apply | AHK | a day or two | medium |
| B5 object kept at on-screen size | move steps | timing script, part G | no | AHK | a day | medium |
| C1 the fill engine as preview engine | blend and plain, any zoom | read: one pass; it is the huge-image Apply | opacity of half-transparent pixels | AHK, existing export | a day or two | medium: the DLL's selection conventions |
| C2 small export additions | opacity; backdrop | read | no | DLL build | hours | low |
| C3 preview compositor | everything | read: one pass over the visible part | no, by design | DLL build | several days | medium |
| C4 worker thread | long frames | read | no | DLL build, after C3 | several days | high |
| E1 the loops' waits | every drag and slider step, once steps are cheap | read: F13; timing script, part I | no | AHK | hours | medium: the loops' message handling |
| D1 graphics card | everything | | | new subsystem | weeks | high |

Two routes through this table:

- **AHK only:** A1, A4, A6, A2, then A8 with A7, then A5, B1, B2, and E1 once a step costs less than the loops' waits. After A1 to A6 the plain preview exists at every zoom and its steps are lighter; after A8 the blend preview and the gamma-corrected one do too.
- **Through the DLL:** A1, A4, A6 first all the same (minutes each), then C1 for the blend path without a build, and C3 as the end state, which makes A2, A3, A7, A8, B1, B2 and B5 unnecessary. E1 belongs to this route too.

## 7. Seen in passing

These are not about speed. None was changed for this report; S1 has since gone with A8 (section 10).

✅ **S1. In the blend path a size drag resizes its own previous result.** (run) :16327 replaces the kept bitmap by its resized version and :16472-16473 keeps that, so the next size step starts from it. A box dragged smaller and back keeps the small size's pixels until some option changes the key. Zooming in does the same, since the kept bitmap has the on-screen size of the zoom at which it was made. Run `testSPs`, «Multiply», one row of the preview compared with a fresh render of the same view: after a zoom to 50% from the view the panel opened in (the whole image fitted to the window, about 20%), 84 of the row's 450 pixels differ; after a drag to one eighth of the size and back, 109 of 450. The same with no blend mode: 0 and 0. So a blend-mode preview looked at after zooming in is built from the smaller zoom's pixels until an option changes. A8 and C1 end this, as the kept bitmap stays the stamp.

**S2. The turn ignores «High quality image resampling», at Apply too.** `orientRotateSkewPasteObject()` passes `thisImgQuality` to `RotateAndSkewBitmap()` (:14537), a variable that function never sets, so the turn is always made with GDI+'s default interpolation. Run `testSPr` (box ticked, turn 15°, Apply): `RotateAndSkewBitmap … q` with an empty quality, and its draw in mode 3 (bilinear), with and without a blend mode. The final draw without a blend mode does use mode 7.

**S3. At Apply with a blend mode, the object is resized by the viewport's quality setting.** :16324 overwrites `thisImgQuality` with 3 or 5 according to `userimgQuality`; the «High quality image resampling» box (:16168) no longer counts for the resize at :16327. Run `testSPr` (box ticked, viewport quality low, «Multiply», Apply): `trGdip_ResizeBitmap … q5 → 946x750`, nearest neighbour, in the image that is saved.

**S4. `getImgSelectedAreaEditMode()` resizes with an unset quality.** `thisImgQuality` is used at :16636, :16743 and :16745 and never assigned there, so those resizes use GDI+'s default (bilinear) where nearest neighbour was probably meant. Preview only.

## 8. The kit, the timing script, and what was not checked

**Kit:** `.claude/scratch/transform-preview-speed-2026-12-16/` (not in the repository's history; a copy of the 12-16 paste-tool kit's scripts plus the files below; `README.txt` there).

| File | What it is |
|---|---|
| `sp-patch.py` | wraps 42 functions of the scratch copy; adds one log line after the gate |
| `tests-sp.ahk` | the scenarios `testSPa` … `testSPq` and `testSPu` (gamma correction); the side runs `testSPr` (S2, S3), `testSPs` (S1) and `testSPt` (A4); `spFrames()` performs and records the steps |
| `analyse.py` | per step: megapixels by kind of work, visible megapixels, counts; `--md` for the tables here, `--trace "scenario|zoom|step|n"` for one step's calls |
| `run-bench.sh` | runs the timing script under the kit's Wine |
| `src/a4naive.ahk`, `src/a4.ahk` | the script with the opacity out of :16194 only, and with A4's three lines; used by `testSPt` alone |
| `results/H-testSP*.txt` | the logs of this report, source sha256 `563e1335b15e4f63`; `N-testSPt.txt` and `A-testSPt.txt` are the two A4 texts |

**Timing script:** `reports/transform-preview-bench-2026-12-16/preview-bench.ahk`. It uses nothing but GDI+, GDI and `qpvmain.dll` from the repository's root, takes the primary screen's size as the canvas, and writes `preview-bench-results.txt` beside itself. A layered window covers the screen for about a second during part F. Its parts:

| Part | Measures | For |
|---|---|---|
| A | copy of a canvas-sized bitmap; clearing the layer | F4, F8 |
| B | one draw of the object on the layer at zoom 1.03, 4 and 16: nearest / HQ bilinear / HQ bicubic, straight against premultiplied source, whole destination against visible part only, with and without a colour matrix | A1, A2, A6, F9 |
| C | a turn: into a bitmap and then drawn (as today) against one draw through a world transform | B2 |
| D | OpenCV resize of the visible part, then the 1:1 draw, plain and at 50% opacity | B1, C2 |
| E | the blend pass and the backdrop's copy at 1, 4 and 16 times the canvas's area (up to 100 MP) | A8, F2 |
| F | a full push; a quarter-canvas dirty push | A5 |
| G | `AlphaBlend()` 1:1 with and without constant alpha; `BitBlt()` | B5 |
| H | the two GDI+ colour effects on a canvas-sized bitmap | F5, F6 |
| I | how long one `Sleep, 1` lasts; the smallest step of `A_TickCount` | F13, E1 |

The script was run under Wine only to see that every part works; part H cannot run there (Wine has no GDI+ effects) and is unverified. Two of its Wine results concern native code and should hold in order of magnitude: on the 8-thread test machine OpenCV resized the visible 0.69 MP in 2 to 6 ms (nearest), 4 ms (linear) and 7 to 9 ms (cubic), and one blend pass took 3.6 ms for 0.69 MP, 14 ms for 2.8 MP and 57 ms for 11.1 MP.

**Not checked:**

- anything on Windows: every millisecond in this report is Wine's;
- that Windows' GDI+ clips a draw with an oversized destination as cheaply as Wine's (A1 rests on it; A2 does not);
- the loops themselves: the steps were performed by calling what a loop pass calls, so F13's waits are read from the code and the two timer figures, not timed in a real drag;
- the paste tool (panel 24) on its own: it shares every function measured here with the transform tool, and only the transform tool was run;
- alpha-mask painting (the brush) inside these panels, which has its own preview path (`livePreviewAlphaMasking()`);
- the GDI+ colour effects' cost: under Wine they change no pixel and take no time.

## 9. Decisions for you

Answered on 2026-12-16: 1 and 4, the gate and its checkbox removed; 2, A8; 3, always. 5, 6 and 7 are open.

1. **The gate (A1).** Remove it for the plain path at once, or first run the timing script and decide by part B?
2. **Blend path, zoomed in.** A8 (AHK only, the present functions on the visible part) or C1 (the fill engine, one pass, but the opacity of half-transparent object pixels fades differently in the preview than at Apply on ordinary images)?
3. **Nearest neighbour for the object (A6).** Always, as the picture is while a panel is open, or only while the mouse button is held, with a smoother frame on release?
4. **«Force larger-than-viewport preview».** Once the plain and the blend path are bounded by the viewport, the box has nothing left to force. Remove it, or keep it for the paths not yet converted?
5. **A DLL compositor (C3).** Is a new export for the preview acceptable as the end state, or should the preview stay on GDI+ and the existing exports?
6. **The loops' waits (E1).** Are the 25 ms and 50 ms intervals and the 70 ms mouse reading meant as limits, or only as protection for slow steps?
7. **S1 to S4.** Fix them as their own small changes, or leave them for the tool's next audit?

## 10. Applied: groups A and B

2026-12-16, on «apply group a and b», with these choices of yours: the plain draw through OpenCV like the picture (B1); nearest neighbour always (A6); the blend path with the present functions on the visible part (A8); the megapixel test and its checkbox removed (A1); one push per drag step (A5, so A10 is dropped); B4 only with no effect active; B7 left out. One commit per option on `development`, none pushed. Only `quick-picto-viewer.ahk` changed: no DLL build is needed. Line numbers elsewhere in this report are still those of `cdbca9d`.

### 10.1 The commits

| | Option | Commit | In one line |
|---|---|---|---|
| ✅ | A4 | `53933d3` | the opacity left the kept bitmap's key (three key lines) |
| ✅ | A6 | `370f349` | nearest neighbour for the object's draws |
| ✅ | A2 | `50d88a9` | only the visible part is drawn; `visiblePartOfScaledBitmap()` is shared with the picture |
| ✅ | B1 | `26535d7` | the visible part is resized by OpenCV and drawn 1:1: `drawBitmapVisiblePart()` |
| ✅ | A7 | `ac9fc34` | the backdrop is cut straight from the kept frame; `viewportFrameSerial()` |
| ✅ | A8 | `2df5776` | blend modes, gamma correction and masks work on the visible part; S1 is gone with it |
| ✅ | A9 | `50ce827` | the «glass» blur is made once per view |
| ✅ | A1 | `af9df83` | no megapixel test, no grey box, no «Force larger-than-viewport preview» |
| ✅ | A3 | `6659841` | kept bitmaps are lent and drawn, not copied |
| ✅ | A5 | `4470ab4` | one push per drag step (panels 24 and 31, with «Live preview» on) |
| ✅ | B2 | `43c7b9f` | turn and skew are applied at the draw |
| ✅ | B3 | `fbb4886` | a smaller stamp serves when the object is shown small |
| ✅ | B4 | `6b0f42d` | zoomed in with no effect on, the object itself is the source |
| ✅ | B6 | `ba9fb03` | the object stays on screen while the picture is panned |
| ✅ | | `89c016c` | a clean-up after A1: the frame's exit for mask painting, which nothing reaches any more, removed |
| ✅ | B3 | `3a0ad7f` | your answer of 12-17: the smaller stamps take every n-th pixel, and serve only when a stage is active |
| | B5 | not built | your answer of 12-17: left out |
| | A10, B7 | not built | your choices |

Each commit message says what it builds on, what changes in the preview and what was run for it.

### 10.2 Before and after

One freshly rebuilt preview frame in the test viewport (950x723, 0.69 MP). «Before» is `108a42d` with «Force larger-than-viewport preview» ticked; without it, every row from zoom 4 on was a grey box. «Megapixels handled» adds up the size of every bitmap a recorded call made, copied, resized, blended or drew. The times are Wine's and were taken while up to four other test runs shared the machine: a single row can be off by a factor of two (the «blend» row at zoom 1 is), so read them as orders of magnitude. The megapixels are what carries over to Windows.

| Scenario | Zoom | Megapixels handled, before | after | Largest bitmap, before | after | Frame under Wine, before | after |
|---|---|---|---|---|---|---|---|
| plain | 1 | 2.7 | 1.6 | 0.54 MP | 0.54 MP | 37 ms | 40 ms |
| plain | 4 | 7.7 | 2.5 | 5.53 MP | 0.73 MP | 75 ms | 31 ms |
| plain | 8 | 36.7 | 2.6 | 34.56 MP | 0.76 MP | 118 ms | 42 ms |
| opacity | 4 | 7.7 | 2.5 | 5.53 MP | 0.73 MP | 83 ms | 63 ms |
| mask | 4 | 8.8 | 3.1 | 5.53 MP | 0.73 MP | 82 ms | 44 ms |
| colourfx | 4 | 8.2 | 3.1 | 5.53 MP | 0.73 MP | 143 ms | 43 ms |
| blend | 1 | 6.6 | 4.9 | 0.69 MP | 0.54 MP | 60 ms | 92 ms |
| blend | 4 | 57.6 | 6.9 | 5.53 MP | 0.73 MP | 514 ms | 116 ms |
| blend | 8 | 347.9 | 7.2 | 34.56 MP | 0.76 MP | 2998 ms | 76 ms |
| blendmask | 4 | 90.8 | 9.6 | 5.53 MP | 0.73 MP | 944 ms | 124 ms |
| glass | 1 | 6.5 | 4.2 | 0.69 MP | 0.54 MP | 94 ms | 43 ms |
| turn | 4 | 9.1 | 1.3 | 4.65 MP | 0.54 MP | 79 ms | 32 ms |
| turnblend | 4 | 46.7 | 7.3 | 4.21 MP | 0.72 MP | 393 ms | 134 ms |
| turnmask | 4 | 10.7 | 4.8 | 4.65 MP | 0.83 MP | 80 ms | 52 ms |
| alphablend | 4 | 23.5 | 7.7 | 2.46 MP | 0.73 MP | 265 ms | 120 ms |
| hugeblend | 4 | 57.1 | 7.7 | 5.53 MP | 0.73 MP | 488 ms | 111 ms |
| big | 1 | 11.0 | 0.7 | 8.64 MP | 0.69 MP | 88 ms | 22 ms |
| big | 8 | 356.5 | 1.5 | 354.08 MP | 0.76 MP | 75 ms | 36 ms |
| bigblend | 4 | 1384.2 | 5.8 | 138.17 MP | 0.72 MP | 10218 ms | 67 ms |
| paste | 4 | 6.1 | 1.8 | 5.53 MP | 0.73 MP | 72 ms | 45 ms |
| brushblend | 4 | 96.9 | 9.6 | 5.53 MP | 0.73 MP | 836 ms | 121 ms |

A frame drawn from the kept bitmap (a move step) now handles the visible part alone: one OpenCV resize (1.2 to 1.9 ms for a full viewport there) and one 1:1 draw, plus the backdrop's cut and the blend when a blend mode is on.

### 10.3 What looks different

Against the preview as it was, and against Apply, whose code path is not touched (its image checksum was compared with `108a42d`'s in 55 scenarios after A8, A3, B2, B3 and B4, and at the end).

- **A scaled object is not smoothed** (A6, B1). It is sampled in nearest neighbour on pixel centres, the way the picture under an open panel is. A selection transformed in place equals the picture pixel for pixel at 100%, 200%, 400% and 800%. Apply's resampling still follows the quality options.
- **No grey box** (A1): the preview exists at every zoom; the checkbox is gone from the panel's first tab.
- **Blend modes and masks** (A8): identical where nothing is scaled. A gradient mask is made at the stamp's size and enlarged: 1 or 2 levels of 255 off in places.
- **«Glass»** (A9): within the blur's reach of the object's edges (60 px at level 4 at 100%) the blur takes in the picture beyond the object's rect. Apply blurs the rect alone, as the preview did.
- **A turned or skewed object** (B2), without a mask: its outline is not smoothed, and its pixels can sit up to a pixel from where they were. With a mask, and at Apply, the turn is made as before.
- **Zoomed out** (B3, as changed by `3a0ad7f`): with a stage active (blur, mask, colour adjustment, orientation, flip, cut-out shape, opacity above 100%, turn under a mask) and the object shown at half the stamp's size or less, the stages work on a stamp reduced to every second, fourth or eighth pixel. A shape cut out or turned at the smaller size can have its outline up to 3 px off, and the content sits within half a pixel of where it was. With no stage active nothing changed: the stamp itself is drawn, and a selection in place at 34% differs from the picture under it in 5 thousand of 62 thousand pixels, as before B3.
- **Zoomed in on an object larger than the viewport** (B4): with no effect on, the preview shows the object's own pixels where it showed the stamp enlarged; switching an effect on (blur, turn, flip, mask, colour adjustment, opacity above 100%) takes it back to the stamp, which is visible as a loss of sharpness. The object's box now comes from the object's size, as at Apply: the stamp's rounded proportions put it up to 3 px off at 800%.
- **While panning or zooming with the mouse held, and on a keyboard turn of the selection** (B6): the object stays visible in the two panels and follows each step. A pan step renders one preview frame more than before (10.5).
- **Dragging the selection** (A5): the same picture, from one layer.

### 10.4 How it was checked

All under headless Wine with stock AutoHotkey 1.1.37.02, the real application driven by test functions appended to a scratch copy. The kit (`.claude/scratch/transform-preview-speed-2026-12-16/`, `README.txt` there) grew by:

| File | What it does |
|---|---|
| `mkfix.py` | builds each commit's text from the one before, by replacements that must match exactly once; the committed file's sha256 was compared with the tested text's each time |
| `tests-sx.ahk` | a matrix of scenarios (plain, opacity, masks, blur, colour adjustments, erase, blend modes, glass, gamma correction, crops, orientation, turn, skew, original size, stretch, images with transparency, huge images, a large object, the paste tool, mirrored viewports, an elliptical selection, viewport colour effects, mask painting) at zoom 34% to 800% and four positions: 470 views, each dumped as raw pixels after a fresh render and compared with the render from the kept bitmap; chains of option changes rendered with and without kept bitmaps; drag steps and pan steps with every layered window's content recorded; 720 direct calls of `getImgSelectedAreaEditMode()` shaped like those of the other tools that share it; Apply in 55 scenarios |
| `compare.py`, `shift1.py`, `turncheck.py`, `levelcheck.py` | two builds' dumps against each other: identical or not, borders moved by a pixel, coverage near an outline, displacement |
| `compare.py --align`, `blendcheck.py`, `maskcheck.py`, `pastecheck.py`, `pan.py` | a build against what must hold: the object over its own pixels equals the picture; a «Multiply» preview equals the plain preview multiplied with the picture; a masked one within 2 levels; a pasted image against its file; a pan step's layer against the frame at rest and the picture of that step |
| `budget.py` | megapixels handled per recorded call: the largest bitmap in 510 frames is now 0.83 MP |
| `drag.py`, `applycmp.sh` | the layers laid over one another after each drag step; Apply's checksums |

**Not checked:**

- anything on Windows. The pixel results that come from `qpvmain.dll` (the OpenCV resizes, the blend, the masks) are the same code there; the ones that come from GDI+ are not;
- GDI+'s nearest-neighbour draw through a world transform (B2), above all: Wine samples on pixel corners, which puts a 180 degree turn one pixel away from the same orientation, at `108a42d` as now;
- the GDI+ colour effects: under Wine they change no pixel, so a visible stand-in was patched into the kit's copy to see that colour adjustments reach the kept bitmap;
- real mouse drags and pans: the steps were made by calling what a pass of the loop calls;
- under B6, the scrollbars, the navigation box, the drag-zoom and the toolbar's zoom buttons: they raise the same flag and call the same redraw as the pan and the keyboard turn that were run, which I know by reading;
- Apply on huge images: it is not among the 55 scenarios (the preview scenarios on huge images are);
- timings: see 10.2.

Of more than 200 test runs, one ended with the process defunct after `ExitApp`, its work done and logged, while five runs shared the machine and little memory was free. It did not happen again; I name it because I cannot say what it was.

### 10.5 Open

1. **B5, the object kept at its on-screen size:** left out, by your answer of 12-17. It would have saved a move step the resize of the visible part, 1.2 to 1.9 ms for a full viewport.

2. **B6 costs a preview frame per pan step**, and more than a move step's frame where something is made per view: each pan step is a new view, so the «glass» blur of A9 and a viewport colour effect's copy of the frame are made again at each. Under Wine, alone on the machine, the picture's own redraw included:

   | Object | Pan step before | after |
   |---|---|---|
   | plain, or with a mask | 115-125 ms | 130-170 ms |
   | blend mode | 115-125 ms | 140-225 ms |
   | blend mode with «glass» | 120-125 ms | 155-245 ms |
   | blend mode under a viewport colour effect | 165-170 ms | 285-315 ms |

   If panning feels heavier on Windows, `ba9fb03` is the commit to drop.

3. **The loops' waits (E1) are now the limit** more often than the frame: a drag waits 16 to 31 ms after each render and a slider 70 to 78 ms (F13). Not touched.

4. **S2, S3 and S4** are as they were. S1 went with A8.

5. **Nothing is pushed.** `git push origin development` sends the nineteen commits.

6. **Choices I made on the way, yours to overrule:**

   a. A5 applies to panels 24 and 31 only, and only with «Live preview» on; everything else keeps two pushes.

   b. B2 leaves the turn in its stage with a mask, with an elliptical cut-out and on huge images; orientation and flips stay in the stage always.

   c. B3's thresholds: the half, quarter and eighth stamp when the object is shown at no more than that fraction of the stamp, and none on huge images, with «minimize memory usage», while a mask is painted, with a custom-shape mask and with a soft-edged cut-out. You chose every n-th pixel over area averaging (`3a0ad7f`). In that commit I also limited the smaller stamps to frames with a stage active: every n-th pixel in two steps still left a plain object in place 14.6 thousand pixels away from the picture at 34% (17.9 with area averaging), and without a stage a smaller stamp saves nothing.

   d. B4 was asked «only with no effect active», and so it is for the object's own pixels; the box from the object's size applies with effects on too.

   e. B6 reaches everything that raises the panning flag, not the pan alone.

   f. A9 gave `getImgSelectedAreaEditMode()`'s blur argument a meaning no caller relied on; A1 also dropped the preview's cap of the on-screen size to GDI+'s bitmap limits.

   g. `9339a61`, `89c016c`, `c067cfe` and this section's last commit were not asked for: the report's updates and one clean-up.

7. **To try first on Windows:** a turned object against Apply (B2 rests on GDI+'s own sampling); colour adjustments (no-ops under Wine); a pan with a blend mode (point 2); a selection drag in both panels.

### 10.6 Found on the way

- With the box ticked, the grey box still came past 530 megapixels on screen (a 3600x2400 object at 800%).
- A5's first version drew the frame fainter with «Live preview» off: with the preview off the step draws the selection a second time through `drawImgSelectionOnWindow()`, which recolours the pens it keeps. With the preview off the step now keeps its two pushes.
- GDI+'s high-quality reduction, as Wine implements it, gave a worse zoomed-out preview than every n-th pixel of the stamp, so B3's smaller stamps were made by the DLL, first by area averaging and, since `3a0ad7f`, by nearest neighbour: the same code on Windows either way.
- An object larger than the viewport had its box worked out from the stamp's rounded proportions: 7200x4797 where Apply uses 7200x4800. B4's commit takes the object's size.

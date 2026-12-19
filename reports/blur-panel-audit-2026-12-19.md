# «Blur filters» panel audit, 2026-12-19

Scope: panel 26, «Blur filters» (`PanelBlurSelectedArea()` :55466), every control and button on it, its change handler
`updateUIblurPanel()` (:57473), its preview (`livePreviewBlurPanel()` :57712, `getTinyPreviewAreaBitmap()` :88671,
the clicks on the preview handled by `PanelsPanIMGpreviewClick()` :57633), «Proceed» (`BtnBlurSelectedArea()` :58717)
and `BlurSelectedArea()` (:24658) in both of its modes. The second mode, `BlurSelectedArea("pixelate")`, is what the
«Pixelate» panel (78) runs, through the same preview function; findings 13 and 14 come from it. The DLL code it calls
was read too: `openCVblurFilters()` (`QPV DLL source code/lib/open-cv-func.h:163`), `PrepareAlphaChannelBlur()`
(`qpv-main.cpp:370`), `BlendBitmaps()` / `CalculateNewBlendModes()` (`qpv-main.cpp:420`, `lib/blend-modes.h:257`),
`SetBitmapAsAlphaChannel()` (`qpv-main.cpp:112`) and `dissolveBitmap()` (`qpv-main.cpp:1619`).

Line numbers are `quick-picto-viewer.ahk` on `development` at `aeefdc0`. The audit changed no code.

Fourteen findings, five small things, two things seen in passing and eight decisions. Each one says how it was checked:
**run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means it
follows from the code and was not run. All fourteen findings were run. Nothing was run on Windows. Each run carries a tag
such as BD.1: the two letters name its batch (listed under «How this was checked»), the numbers its step in the batch's
log.

Under Wine, GDI+ effects (`Gdip_BitmapApplyEffect()`) change no pixel. So «Blur (GDI+)», the «Blur twice» path that
goes with it, «Apply colour adjustments», the invert in the soft-edge + alpha-mask combination and a viewport colour
matrix merged without a gamma or a threshold could not be judged by pixels; they are read only, and each needs a check on
Windows.

## Terms

- **Apply**: pressing «Proceed», which closes the panel and runs `BlurSelectedArea()`.
- **The preview**: the 325x395 box on the panel's left (with normal fonts) that shows part of the image with the effect.
  It is not drawn in the viewport. **The 2x preview**: a short click on the preview toggles `doubleBlurPreviewArea`
  (:57696), meant to show twice the area at half size. **The no-effects view**: Shift or Ctrl + click on the preview
  shows the same area without the effect (`livePreviewsPanelNoEffects()`, :57689-:57692).
- **Box**: the rectangle that bounds the selection; `BlurSelectedArea()` blurs a copy of the box and draws it back
  clipped to the selection's shape.
- **Straight ARGB**: the 32-bit buffers QPV hands to qpvmain.dll hold colours not multiplied by their alpha, so a fully
  transparent pixel still carries a colour, here called its **hidden colour**. **Transparent white / black ground**: an
  area of fully transparent pixels whose hidden colour is white (255,255,255,0) or black (0,0,0,0).
- **Soft-edge width**: the distance over which «Soft edges» fades the blur at the selection's edge; the Apply computes
  it from Blur X, Blur Y and the «Edge softness level» list (0.3x … 4x).
- **The limit**: the option «Limit selection to image boundaries» (`LimitSelectBoundsImg`, on by default).
- **Viewport colour adjustments**: the colour modes of the viewport («Inverted colours», «Greyscale» and the rest, with
  gamma and threshold); any image edit merges them into the image first (`mergeViewPortEffectsImgEditing()` :17993).
- **Linear gamma**: the setting `userimgGammaCorrect`, which makes blend modes mix colours in linear light.
- **Saved, read back**: the panel keeps its options under `HKCU\Software\Quick Picto Viewer\PanelOptions`;
  `ReadSettingsBlurPanel()` (:55244) reads them when the panel opens and writes them with `act=1`.
- **Pixel notation**: «230:FFFF0B0B» is column 230 of the row named, «0,30 FFE02121» is x 0, y 30; the values are
  alpha, red, green and blue in hexadecimal.
- **Off by N levels**: the largest difference of one colour channel, 0 to 255. Preview-against-Apply comparisons lay the
  Apply's result over the preview's grey (0x666666) and compare the same image pixels, away from the box's edges and the
  preview area's own border.
- **The kit**: the test scripts in `.claude/scratch/blur-panel-audit-2026-12-19/` that start the real app under Wine,
  drive the panel and log what it does (under «How this was checked»).

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | On images with transparency, the OpenCV modes mix the hidden colour of transparent pixels into the visible ones: a transparent white ground turns a red edge pink and «Dilate» paints an opaque white frame; on a transparent black ground the edges facing rows without a visible pixel darken | high | run | **fixed**, `051f68b`, `d25a892` |
| 2 | «Soft edges» on small selections: at a soft-edge width of half the box the Apply changes nothing (an undo level is recorded all the same); at widths beyond the box the soft edge vanishes and the full blur applies; the preview shows neither | medium | run | **fixed**, `bd6d967` |
| 3 | With the limit off, a selection past the image's edge tints the image's left and top edges grey and darkens its bottom edge | low | run | open; the tint is gone in modes 2-9 with `051f68b` |
| 4 | Opening the panel with the whole image selected saves «Soft edges» and «Invert selection» as unticked; with no alpha mask defined, «Apply alpha mask» too | medium | run | open |
| 5 | The preview flattens the image onto grey before it blurs: on images with transparency it shows another result than the Apply («None», «Protect alpha channel», «Behind»), and the grey bleeds into the top and bottom edges of an image shorter than the box | medium | run | open |
| 6 | With a blend mode, the preview blends against the image without the viewport colour adjustments, which the Apply merges first | low | run | open |
| 7 | The preview ignores linear gamma | low | run | open |
| 8 | On an image not taller than the preview box, the 2x preview does not zoom out, yet halves the blur, and moves the area to the image's left edge | low | run | open |
| 9 | With the 2x preview on, the no-effects view shows another area, squeezed out of its proportions | low | run | open |
| 10 | Transparent black pixels on rows that hold a visible pixel come out of the Apply at alpha 1, coloured like that row | low | run | **fixed** for modes 2-9, `051f68b` |
| 11 | The soft-edge levels «2x», «3x» and «4x» give 3, 4 and 5 times the width | low | run | open |
| 12 | «Median blur» keeps Blur Y active but uses only the average of X and Y | low | run | open |
| 13 | «Pixelate»: the preview's «Blur radius» is twice the Apply's | low | run | open |
| 14 | «Pixelate»: the preview ignores «Pixelation mode» | low | run | open |

## 1. Transparent pixels' hidden colour bleeds into the visible ones

**Checked:** runs BD.1 to BD.5, BP.1.

Modes 2 to 9 («Box blur» to «Close») call `openCVblurFilters()`, which runs `cv::blur`, `cv::stackBlur`,
`cv::GaussianBlur`, `cv::medianBlur`, `cv::dilate`, `cv::erode` or `cv::morphologyEx` on the straight-ARGB buffer
as four independent channels (`lib/open-cv-func.h:163-:205`). A fully transparent pixel then lends its hidden colour to
its neighbours at full weight, and the morphological filters take each channel's maximum or minimum separately. Before
the blur, `QPV_PrepareAlphaChannelBlur(zBitmap, 1, 1)` (:24759) gives transparent pixels a neighbour's colour, but only
those that are exactly 0x00000000 (`qpv-main.cpp:388`, `:411`), and only along rows: it carries the last visible colour
of a row, so a row without any visible pixel stays black. A transparent ground of any other hidden colour reaches the
filters as it is, and so does a black one above and below a shape. «Dissolve» moves whole pixels and mixes nothing, so
it is not affected. «Blur (GDI+)» was not judged (GDI+ effects are no-ops under Wine); a check on Windows is owed.

**Runs** (images 480x320, an opaque red block at 40..239 x 60..259 on a transparent ground; selection 180,100-300,220;
the pixels of row 160 across the block's right edge):

- BD.1, transparent white ground, «Box blur» X 20 Y 20: the block's own opaque pixels turned pink, 230:FFFF0B0B,
  234:FFFF2E2E, 238:FFFF3E3E (green and blue up to 62), and the halo outside went from pink to near white,
  240:79FF8686 … 248:18FFE7E7. BD.5, «Gaussian blur (slow)», the same: 238:FFFF3939, 240:71FF8E8E.
- BD.3, transparent white ground, «Dilate» X 10 Y 10: columns 236 to 244 became opaque white (FFFFFFFF), a frame
  around the red block's edge inside the selection.
- Controls on a transparent black ground, along rows that cross the block: BD.2 kept the block pure red
  (230..238:FFFF0000) with a red halo of falling alpha (240:7AFF0000 … 248:19FF0000); BD.4's «Dilate» grew the red block
  (to 244:FFFF0000), as dilating should.
- BP.1, transparent black ground, a selection 180,240-300,300 across the block's bottom edge (row 259), «Box blur» X 10
  Y 10, column 230: row 245 stayed FFFF0000, but row 258, inside the opaque block, became FFC40000 (red 196), and below
  the block row 262 read 46460000 (red 70 at alpha 70): the black of the rows below the block darkened its bottom edge,
  the dark halo the fill is meant to prevent.

QPV's loader keeps the hidden colour: tw.png's ground read 00FFFFFF in the bitmap before the Apply (pixel format
0x26200A). Many editors write transparent white. QPV's own clears default to it too (`trGdip_GraphicsClear()`
:19229), but under Wine «Erase selected area» left transparent black (BH.1); what it leaves on Windows was not checked.

The same defect in the effects brush was #38 of bug-audit-2026-10-06-dll.md, fixed in `d1eb566` by blurring
alpha-weighted colours where the region holds transparency; `openCVblurFilters()` was not part of that fix.

Fix direction (decision 1): blur colours weighted by alpha, the convention of the zoom and rotation blurs and of that
brush fix, or fill every transparent pixel, whatever its colour and wherever it lies, before the filters run.

**Status: fixed in `051f68b` and `d25a892`**, on Marius's choices for decision 1 and on two questions put to him
afterwards: the DLL premultiplies, inside `openCVblurFilters()`, so every caller gets it, and the blur panel drops the
row fill before the OpenCV modes (finding 10). Where the alpha varies across the buffer, the eight filters run on
premultiplied colours, divided back afterwards and rounded to nearest; a buffer at one alpha everywhere, an opaque one
included, costs one read pass and is filtered as before (`d25a892`). The alpha-mask blur passes the export's new last
argument, `asData`, and filters its channels as they are (`d25a892`). The change reuses `gdipPremultiplyRows()` and
`WICunpremultiplyBGRA()`, and widens `gdipRowsNotOpaque()` into `gdipRowsAlphaNot()`. qpvmain.dll must be rebuilt:
until then the OpenCV modes run without the row fill, and transparent black darkens edges along the rows too
(C2-Bd, the committed text with the prebuilt DLL: «Box blur» on the black ground read 230:FFF40000 … 238:FFC10000 on
row 160, against FFFF0000 at `d0c82f3`).

The finding still held at `d0c82f3`: BD and BP gave the readings above, pixel for pixel (C1-Bd, C1-Bp). The DLL cannot
be built here, so the fix was checked in the app through a **stand-in**: a kit-only change that makes
`QPV_BlurBitmapFilters()` lock the bitmap as premultiplied ARGB (0xE200B), so that GDI+ premultiplies and divides around
the prebuilt DLL. Wine's GDI+ divides by truncating, so red 255 at an alpha below 255 comes back as 254 (FE) there; the
DLL rounds to nearest. **Grounds apart** is the largest channel difference between the results on the transparent
white and the transparent black ground, both laid over black, grey and white.

- Blur panel (BV: modes 2 to 9 with «None», «Erode» and «Open» with «Replace», BP's rows on both grounds, photo-a as an
  opaque control): at `d0c82f3` the grounds were 63 to 65 levels apart for the three blurs and BP's rows, and 255 for
  «Dilate»; on the stand-in (P-Bv) at most 1, in every case; on the fix's text with the stand-in (F-Bv) 0, and
  transparent pixels away from the block stayed 00000000 (01FF0000 before: finding 10). «Box blur»'s row 160 on the
  white ground read 230:FFFE0000 … 240:79FE0000, red at the alpha it had; «Dilate» grew the red block. photo-a came out
  byte-identical.
- Other callers (BW, at `d0c82f3` and on the stand-in): the transform tool's «Image blur» 20 had the same pink edge
  (grounds 65 levels apart) and agreed within 1 level on the stand-in. The fill tool's glass («Weak», 15 px) gave both
  grounds the same dark edge at `d0c82f3` (x 240 of row 160: red 72 at alpha 151) and a red one on the stand-in (153).
  The transform tool's «Glass» changed no pixel in that set-up. Read only: the brush tip's blur and «weird noise» blur
  transparent pixels too. After the blur, the image callers lower or mix the alpha (`SetBitmapAsAlphaChannel()` takes
  the minimum, `MergeBitmapsWithMask()` mixes); Pixelate sets it to the most common level when the box is nearly
  uniform. The text tool's bitmaps and the panel previews are opaque: the text tool's blurs came out byte-identical on
  the stand-in (BY.1: blur, border blur, unified background, a line wider than the box, vertical text).
- Alpha masks are data (BY.2). A mask taken from «Main image» or «Transformed object» keeps the image's transparency,
  and the grey conversion leaves its alpha. On the stand-in, a blurred mask read 0 under fully transparent pixels where
  the unblurred one reads the hidden colour (255 on the white ground), and its edge no longer took the hidden colour
  (grey 75, against 147 to 190 on white and 28 to 46 on black). Marius chose to keep masks as they were: since
  `d25a892` the mask blur passes `asData`, and on that text with the stand-in skipped for it (F2-By) all eight masks
  matched `d0c82f3`, pixel for pixel.
- Requantizing (harness): at one alpha everywhere, the 8-bit round trip moved colours by up to 1 level at alpha 200, 2
  at 128, 3 at 64, 8 at 20 and 30 at 5, never more than 1 once drawn. Marius chose to skip premultiplying there:
  since `d25a892` every alpha from 255 to 0, and `asData`, give the bytes of `d0c82f3` in all eight modes, and the
  widened scanner matches the old one and a scalar reference in 14,800 cases. Where the alpha varies, a pixel left
  below 255 still comes back within 255/alpha levels.
- Cost (harness on `d25a892`'s code, 8 threads, this machine): the scan of an opaque 1920x1080 buffer 0.1 ms (1.0 ms
  at 3840x2160); a buffer whose alpha varies everywhere adds about 1.3 ms to premultiply and 3.1 ms to divide back (5.2
  and 12.6 ms at 3840x2160). The panel's preview is opaque.
- A g++ harness on the sliced shipped code, `d0c82f3` against the fix, with stand-in filters (no OpenCV here): the two
  grounds give the same bytes in all eight modes and both kernel shapes (before: up to 64 levels apart, 255 with
  «Dilate»); random images that differ only under alpha 0 give the same bytes (before: up to 30 levels apart); opaque
  32-bit and 24-bit images are byte-identical to `d0c82f3`; box and Gaussian stay within 1.04 levels of an
  alpha-weighted reference once drawn, alpha exact; row padding untouched; 1 and 8 threads alike; AddressSanitizer and
  UndefinedBehaviorSanitizer silent.

Not run: Windows, the rebuilt DLL, OpenCV's own filters (the harness's stand-ins round differently), «Blur (GDI+)»,
the fill tool's preview of the glass, the brush tip's blur, «weird noise» (random each time), the transform tool's
«Glass» where it shows, and the text renderer of huge images.

## 2. «Soft edges» on small selections: no blur, or no soft edge

**Checked:** runs BB.2.1 to BB.2.5, BR.1.1 to BR.1.3, BS.1 to BS.3, BB.1.

`BlurSelectedArea()` builds the soft-edge mask with `carvePathFromBitmap()` (:24867): the shape is drawn shrunk by the
soft-edge width on every side, at box size minus twice the width (:20379), and the mask is then box-blurred by the same
width. A box four widths across or more keeps a fully blurred middle and fades only at its edge, as meant; narrower, the
core (box minus twice the width) no longer spans the mask's blur, and the full blur shrinks to a point: at three widths
only the box's centre, 2x2 px, gets it (BT.1, under «Status» below). A box exactly
two widths across leaves an empty mask: nothing changes. A box narrower than that gives the drawing a negative size,
which GDI+ draws mirrored and enlarged; once the width passes the box's size the shape covers the whole box, the mask
has no edge left, and the soft edge vanishes. The Apply runs to the end and records an undo level either way; the
preview never shows soft edges.

**Runs** (photo-a, a 40x40 selection 140,86-180,126 across the red block's corner, «Box blur»; changed pixels of the
1,600 in the box): X 20 Y 20 without soft edges 820 (BB.2.1); with soft edges «1x», width 20, **0** (BB.2.2), and
`undoLevelsRecorded` went to 2 all the same; «0.3x», width 7: 660 (BB.2.3); «0.6x», width 13: 522 (BB.2.4); X 8 Y 8 at
«1x», width 8: 264 (BB.2.5); at «2x», «3x» and «4x», widths 60, 80 and 100: 820 each (BR.1.1 to BR.1.3), and the
images of «2x» and «4x» were identical, pixel for pixel, to the one without soft edges (BS.1 to BS.3). The changes
between 820 and 0 are the fade at work; the defects are the two ends. On the 120x130 selection of BB.1 the blur at X 10
changed 1,934 pixels at «1x» and 1,022 at «4x» (width 50).

Decision 2.

**Status: fixed in `bd6d967`**, on Marius's choices for decision 2: cap the soft-edge width inside
`carvePathFromBitmap()`, so that every caller that shrinks a shape gets it, and run the fill and transform tools too.
He first chose a cap at a third of the box. A run then showed that a third keeps the full blur only at a point, so he
chose a quarter. **Mask strength** below is (soft − original) ÷ (full blur − original) per pixel, 100 % being the full
blur, counted where the full blur changes the pixel. On the 40x40 box, width 13 (a third, BT.1) gives 100 % only on the
centre's 2x2 px and 92 % a pixel away; width 10 (a quarter, BU.2) gives 100 % over the middle 10x10 px, and width 8 (a
fifth, BU.4) over about 14 px across. The question put to him said that a third gives the centre 86 %: that came from
samples taken every 3 px, which missed the centre. These were measured on
rectangles only. Where `carvePathFromBitmap()` shrinks the shape (`doDecalage`
1), the width is now at most a quarter of the mask's shorter side. Where the fill tool's preview drops the blur, it
insets its shape with its own matrix (`insetu`, :19811, from `f46903d`); that inset takes the same cap, in viewport
pixels. Every case below was run at `de29a77` (before) and on the fix (after); in the fill and transform cases the
preview and the Apply agree, before and after. **Fill strength** is 0 (no fill) to 255 (full fill).

- **Blur panel** (BB, BR, BS, BT, BU again): at «1x» the 40x40 box changes 617 pixels instead of 0 (BB.2.2); at «2x»,
  «3x» and «4x» it changes 617 instead of the 820 of no soft edges (BR.1). BS's «2x» and «4x» images are identical to
  each other and differ from the one without soft edges. Widths under the cap give the same changed-pixel counts as
  before (BB.1.1 to BB.1.4, BB.2.3, BB.2.5), and the same images, pixel for pixel (BT.2, BU.1 to BU.4); so do the
  images without soft edges (BB.3).
- **Fill tool, «Object blur»** (SE.1: a 40x40 rectangle at zoom 1, fill strength along its middle row and column):
  blur 10 fades to a fully filled middle, before and after. Before, blur 14 peaked at 163, blur 20 filled nothing,
  blur 40 filled the whole box without a fade (243 and 249), and blur −20 filled the whole box instead of a frame
  around a hole. After, blur 14, 20 and 40 give blur 10's result, and −20 gives −10's frame.
- **Fill tool, the preview where it drops the blur** (SE.2: the same box at zoom 3, across the window's left edge):
  before, blur 20 previewed nothing and blur 40 the whole box, as their Apply filled. After, both preview blur 10's
  inset, and their Apply gives blur 10's fade.
- **Transform tool, «Soft edges»** (SE.3: a 40x30 piece of the red block moved over white; the width is «Image blur»
  ÷ 4 + 4): before, widths 10, 19 and 44 gave a red peak of 91 %, an object nearly gone (4 % red) and a hard edge.
  After, all three fade over 7 px into full red. Width 6 («Image blur» 8) is unchanged.

Two changes follow from the cap. On a box narrower than four widths, every level above the cap gives the same
result: on BB.1's 120x130 box, «3x» and «4x» now change 1,507 pixels, as «2x» does, instead of 1,274 and 1,022. A
negative «Object blur» always leaves an unfilled middle. Not changed: the blur panel's preview still shows no soft
edges. Not run: Windows. «Paste in place» from the paste panel never reaches this cut (read: the soft edges are cut
only with the transform tool, `PasteInPlaceToolMode` 1, :14768).

## 3. A selection past the image's edge tints the image's edges

**Checked:** runs BE.1 to BE.4 with the limit off, BR.2.1 and BR.2.2 with it on.

`BlurSelectedArea()` takes the box without bounds (`calcImgSelection2bmp(1, …)` :24682) and copies it with
`Gdip_CloneBmpCoreArea(…, ignoreBounds 1, addBgr 1)` (:24751). The part of that copy outside the image is filled
0x01828282 (grey at alpha 1) only left of and above the image; the rectangle excluded from that fill is the copy's full
width and height from the image's corner (:80599-:80602), so the bands right of and below the image stay 0x00000000.
`PrepareAlphaChannelBlur()` then carries each row's last colour into the band at the right, but rows below the image
hold nothing to carry and stay black. The straight blur mixes these bands into the image's edge pixels at full weight;
the Apply composites the result over the opaque image, so the alpha stays 255 and only the colour shifts.

**Runs** (photo-a, «Box blur» X 30 Y 30): BE.1, selection -60,-60 to 100,100 over the red block's corner: 0,30 became
FFE02121, 1,60 FFE02020, 5,60 FFE41C1C, 60,0 FFE02121, 60,5 FFE41C1C, 15,60 still FFFF0000: the red turns greyish over
about 10 px from the left and top edges. BE.3, selection 400,240 to 560,400 over the blue block's corner: 479,319 became
FF0000DE, 440,319 FF0000BF, 440,315 FF0000C5, the bottom edge darkened; the right edge, 479,280, stayed FF0000FF. The
controls BE.2 (0,0-100,100) and BE.4 (380,220-480,320) left every sampled pixel unchanged.

With the limit on (the default) the same selections, set the same way and redrawn in the viewport once, were clamped to
0,0-100,100 and 400,240-480,320, and the Apply left every sampled pixel unchanged (BR.2.1, BR.2.2). Decision 8.

With finding 1's fix (`051f68b`) the bands outside the image weigh nothing in modes 2 to 9. On finding 1's stand-in
(P-Be) the tint was gone: BE.1's 0,30 read FFFE0000 and 0,0 FFFF0101, BE.3's 479,319 FF0000FF and 440,319 FF0000FE.
The fill of small thing d is unchanged.

## 4. Opening the panel saves options it only greys out

**Checked:** runs BA.1 to BA.3.

When the whole image is selected (`testAllowSelInvert()` false), the panel sets `blurAreaSoftEdges` and
`BlurAreaInverted` to 0 (:55492-:55496, :55526-:55527) and unticks and greys both boxes (:55550-:55556). With no alpha
mask defined it sets `BlurAreaAlphaMask` to 0 (:55523-:55524). The first preview render saves every option
(`livePreviewBlurPanel()` calls `WriteSettingsBlurPanel()` at :57713, 100 ms after the opening), and so does the
handler's 300 ms timer (:57534). The user's choices are lost, not only greyed out for this selection.

**Runs:** BA.2, «Soft edges» and «Invert selection» saved ticked, the whole image selected, the panel opened and
closed: the registry then held 0 for both. BA.3, a partial selection, the panel reopened: «Soft edges» unticked. BA.1,
«Apply alpha mask» saved ticked with no mask defined: 0 in the registry 0.8 s after the opening.

The same forcing on huge images is decision 6 of image-editing-panels-audit-2026-12-12.md (seen again in BK.1).
Decision 3.

## 5. The preview flattens the image onto grey

**Checked:** runs BG.1 to BG.3, BL.1, BD.1.

`getTinyPreviewAreaBitmap()` clears the preview's bitmap to opaque grey 0xFF666666 and draws the image onto it
(:88691, :88717); `livePreviewBlurPanel()` then blurs and blends that opaque copy (:57745-:57819). It never sees the
image's alpha, and it calls `QPV_BlendBitmaps()` without «Protect alpha channel» and without `protectAlphaBlendMode()`
(:57811), which the Apply uses (:24894; with «Protect alpha channel» on an image with alpha, «None» blends as «Clip to
alpha»). On an image with transparency the preview therefore shows the grey mixed into the blur, which the Apply never
does:

- BG.1, «None», transparent black ground (red channel along row 160, the Apply laid over grey): the Apply kept the
  block's inner edge opaque red (232 to 238 all 255) and spread the red outwards (240: alpha 122, 175 over the grey);
  the preview faded the inner edge into the grey instead (233 at 232, 189 at 238). 1,010 of 10,201 pixels off, by up to
  73 levels.
- BG.2, «None» with «Protect alpha channel»: the Apply kept the shape (240 to 250 stayed transparent: 102, the grey
  itself); the preview showed the same spread as BG.1. 2,020 pixels off.
- BG.3, «Behind»: the Apply spread the red behind the transparent pixels, as in BG.1; the preview showed no change (a
  sharp edge, 240: 102). 1,010 pixels off, by up to 73 levels.
- BD.1, transparent white ground: the Apply's pink edge (finding 1, 255,64,64 over grey) against the preview's
  182,49,49; 2,020 pixels off.
- BL.1, photo-a (opaque, 320 px high in a 395 px box), the whole image selected, «Box blur» X 20: the grey above and
  below the image blurs into it: the image's top row read 182,49,49 in the preview and 255,0,0 after the Apply, which
  reflects the image at its edge; 3,250 of the 4,225 pixels of the top 13 rows off, 547 of 88,075 in the middle rows
  (at the preview area's own right border).

Decision 4.

## 6. The preview's blend modes ignore the viewport colour adjustments

**Checked:** runs BF2.1, BF2.2 (BF.2 and BF.3 do not count: see below).

`livePreviewBlurPanel()` clones the lower layer for the blend (`bgrBMPu` :57738) before it applies the viewport colour
adjustments to the preview (:57740-:57744); the blurred upper layer gets them. The Apply merges the adjustments into the
image first (:24671), so both of its layers carry them.

**Runs** (photo-a, «Box blur» X 10, selection 20,20-300,250, viewport «Inverted colours» plus a threshold of 0.5, which
makes the merge draw through an image-attributes object that Wine applies): BF2.2, «Darken»: 14,105 of 46,031 pixels
off; inside the red block the Apply gave cyan (0,255,255), the preview black (0,0,0). The control BF2.1, «None»: 0
pixels off. BF.2 and BF.3 ran the same without the threshold: Wine left their Apply uninverted, because a plain colour
matrix is merged through a GDI+ effect (`applyVPeffectsOnBMP()` :25652); they show nothing about QPV.

Decision 4.

## 7. The preview ignores linear gamma

**Checked:** runs BF.5, BF.6.

The Apply passes `userimgGammaCorrect` to `QPV_BlendBitmaps()` (:24894); the preview passes 0 (:57811). **Runs**
(photo-a, «Average», «Box blur» X 10): with linear gamma on, 3,032 of 46,031 pixels off, by up to 42 levels (at the arrow's
corner, 180,130: 138 after the Apply, 96 in the preview), and the preview was identical, pixel for pixel, to the one with
linear gamma off; with it off, 0 pixels off (BF.6). Decision 4.

## 8. The 2x preview on a short image: no zoom, half the blur, another area

**Checked:** run BC.1, control BC.2.

`livePreviewBlurPanel()` halves both radii whenever the 2x preview is on (:57722-:57723). `getTinyPreviewAreaBitmap()`
doubles the area it shows only when the image is taller than the box (`ald` :88703-:88706), but it computes where the
area starts from the doubled size first (:88699-:88700). On an image not taller than the box (395 px with normal fonts)
the 2x preview therefore shows the image at full size, starting from a different column, with half the blur.

**Run:** photo-a (480x320), «Box blur» X 40: the two previews without blur, 2x off and on, showed the image at the same
size but from x 63 and from x 0 (19,120 pixels differ); the red block's ramp was 38 px wide with 2x off and 20 px with it
on. On tall-a (300x1000), taller than the box, the 2x preview does zoom out, and the halved radius matches (BC.2). The
2x preview's placement on such images is seen in passing U of image-editing-panels-audit-2026-12-12.md, still open.

## 9. The no-effects view with the 2x preview on

**Checked:** runs BO.1.1 to BO.2.2.

The no-effects view takes its bitmap through `livePreviewAddNoiser("none")`, which asks `getTinyPreviewAreaBitmap()`
for the noise panels' sizing (`0`, :25371) where the blur previews ask for theirs (`1`, :57714). With the 2x preview off
the two sizings agree; with it on they differ.

**Runs** (blur 0, so the preview itself shows the plain image): 2x off, the preview and the no-effects view were
identical on photo-a and tall-a (BO.1.1, BO.2.1). 2x on, photo-a: 24,643 of 128,375 pixels differ; the no-effects view
squeezed the whole image to the box's width (480 px into 325) at its full height (BO.1.2). tall-a: 73,875 pixels differ;
the view squeezed 790 rows into 395 at full width (BO.2.2).

The two sizings were kept apart on purpose when `getTinyPreviewAreaBitmap()` was written (`142bcb2`, Marius's choice);
the fix would only hand this view the blur panels' sizing.

## 10. Transparent black pixels come out at alpha 1

**Checked:** runs BD.2, BD.4, BH.1, BP.1.

`QPV_PrepareAlphaChannelBlur(zBitmap, 1, 1)` (:24759) gives each 0x00000000 pixel the colour of the last visible pixel
of its row and an alpha of 1 (`qpv-main.cpp:370-:415`), so that the blur does not darken edges. Nothing sets them back:
where the blur brings nothing else, they keep that alpha.

**Runs:** BD.2 and BD.4 (transparent black ground, «Box blur» and «Dilate»): 295,110 and 290,215, inside the selection
but far from the red block, went from 00000000 to 01FF0000; 320,160, outside the selection, stayed 00000000. BH.1:
photo-a, x 160..479 erased with «Erase selected area» (transparent black under Wine), then a blur across the edge:
170,50 became 01FF0000. BP.1, a selection reaching 40 rows below the red block: rows that hold part of the block (245,
258) read 01FF0000 and 01A20000 at 250 and 290; rows 262 and 264, which hold no visible pixel, stayed 00000000 at 250
and 290 (at 230 they hold the blur's dark fade of finding 1); from row 266 on every pixel stayed 00000000.

The pixels stay invisible (alpha 1 of 255), but the image no longer holds fully transparent pixels there. The finding
lives in the same function as finding 1 (decision 1).

**Status: fixed for modes 2 to 9 in `051f68b`** (decision 1): `BlurSelectedArea()` runs the row fill only before «Blur
(GDI+)», «Dissolve» and Pixelate, which keep their alpha-1 pixels. On the fix's text with finding 1's stand-in (F-Bv),
295,110 and 290,215 stayed 00000000 on the transparent black ground in all ten cases.

## 11. The soft-edge levels «2x», «3x» and «4x» give 3, 4 and 5 times

**Checked:** run BB.1 (the kit logs the width the Apply computes).

The width is `(X + Y)/2` times the level's factor: `level/3` up to «1x», `level − 1` above (:24864). «2x» is level 4,
hence 3 times. **Run** (X 10, Y 10): widths 3, 7, 10, 30, 40 and 50 for «0.3x», «0.6x», «1x», «2x», «3x» and «4x».
The formula and the labels came together in `2be0611` (2021), when the list ended with «5x». Decision 6.

## 12. «Median blur» uses only the average of X and Y

**Checked:** runs BB.3.6, BB.3.7.

`openCVblurFilters()` gives `cv::medianBlur` one square size, the average of the two (`lib/open-cv-func.h:172`, `:189`),
while the panel keeps Blur Y active for this mode (:57518). **Run:** X 40 Y 0 and X 20 Y 20 gave identical images
(0 pixels differ; 95 changed against the original). Decision 7.

## 13. «Pixelate»: the preview's blur is twice the Apply's

**Checked:** run BI.4.

The Apply blurs the pixelated area by `Round(blurAreaAmount*0.5)` (:24842-:24843); the preview by `blurAreaAmount`
(:57792-:57794). **Run** (pixelation amount 2, «Blur radius» 30, photo-a): the red block's ramp on row 60 was 14 px wide
after the Apply and 28 px in the preview. Decision 4.

## 14. «Pixelate»: the preview ignores «Pixelation mode»

**Checked:** runs BI.1 to BI.3.

The preview always pixelates with `QPV_PixelateBitmap()`, the «Loose fitting» mode (:57746-:57752); the Apply rescales
down and up for «Rescale (Nearest neighbour)» and «Rescale (Bicubic)» (:24761-:24766). **Runs** (amount 15): the three
previews were identical (0 pixels differ); the three results differed, by 3,143 pixels («Loose fitting» against
«Nearest neighbour»), 2,048 («Loose fitting» against «Bicubic») and 1,095. Decision 4.

## Small things

✅ marks a fixed one.

a. **«Circular (SLOW)» is never saved** (run BA.1): `ReadSettingsBlurPanel()` has no `RegAction` for
   `blurAreaCircular` (:55244-:55263); the registry held nothing after it was ticked, and every session starts with it
   unticked.

b. **«Swap blended layers» and «Protect alpha channel» stay enabled where they cannot act** (run BN.4 for the state,
   read for the rest): with «None», swapping changes nothing (`CalculateNewBlendModes()` swaps only for modes above 0),
   and «Protect alpha channel» acts only on images with alpha. «Apply colour adjustments» and its four sliders do grey
   out with «None» (BN.4).

c. **Dead code in the «Blur twice» block** (read): the block runs only for «Blur (GDI+)» (:24799), yet holds branches
   for «Dissolve» and the OpenCV modes (:24811, :24818); `dhMatrix` is made, scaled and translated (:24806), then deleted
   unused.

d. **The fill outside the image covers only the left and top bands** (read; the mechanism of finding 3): in
   `Gdip_CloneBmpCoreArea()` the excluded rectangle is `w` x `h` from the image's corner (:80599), and the `x2`, `y2` it
   computes for the image's far edges are not used.

e. **An Apply that changes nothing still records an undo level** (run BB.2.2): «Undo action» then appears on the
   quick-action bar for an edit that did not happen (finding 2's empty mask is one way there).

## Seen in passing

✅ marks a fixed one.

- **A. «Convert / teleport viewport image to FreeImage» replaced the selection** (run BK.1, not examined): a selection
  of 20,20-300,250 on photo-a read 0,0-480,320 after the teleport. It may be deliberate; outside this audit.
- **B. The transform tool's «Image blur» leaves transparent black pixels at alpha 1** (run BW.2.2, at `d0c82f3` and on
  finding 1's stand-in: 250:01FF0000 on row 200): finding 10's row fill, in `realtimePasteInPlaceBlurrator()` (:14761).
  Since `051f68b` it prevents nothing there either.

## Already reported, still open

From image-editing-panels-audit-2026-12-12.md; not re-raised here:

- Finding 18: a change made less than 0.3 s before «Radial blur» is pressed is lost (not re-run).
- Small things a and b (the selection is shown before the panel can open and stays shown after Cancel), c (the panel
  opens without an image) and e (when `QPV_PixelateBitmap()` fails, the exit at :24789 leaves `metaBitmap`, `bgrBMPu`
  and, when the call failed on a valid bitmap, `pixiBMP` undisposed; read again at `aeefdc0`).
- Seen in passing T (turned selections are drawn back at fractional coordinates) and U (the 2x preview sits
  off-centre; tall-a's half-size image fills the left half again in BO.2.2).
- Decision 6 (on a huge image the panel forces «Invert selection» and «Apply alpha mask» off although Proceed converts
  the image first; shared variables). BK.1 saved both as 0 after a teleported image.

Finding 17 of that report (the greyed Blur Y) is fixed (`c23c275`); batch BM confirms that the preview and the Apply
compute the same radii in every mode.

## Checked and found correct

Run unless marked read.

- The preview matches the Apply pixel for pixel (0 of 46,031 pixels off) for modes 2 to 9, each with «Equal X/Y» off,
  on, and «Blur twice» (BM, 24 cases), for «None» and «Darken» at opacity 128, and for «Subtract» with and without «Swap
  blended layers» (BJ.1), on an opaque image without viewport colour adjustments or linear gamma.
- «Replace» with soft edges (BJ.2), «Invert selection» (BJ.3: nothing changed inside the selection, the outside blurred,
  «Soft edges» greyed), soft edges on an ellipse and on a rectangle turned by 30° (BN.1, BN.2: nothing changed outside
  the shape or in the box's corners).
- «Apply alpha mask» with a linear gradient, dark at the left (BQ.2): the mean change of the green channel along the
  red block's edges was 10.8 at the left, 16.3 in the middle and 32.5 at the right, against 33.1 everywhere without the
  mask (BQ.1).
- The «Blending mode:» label resets the list to «None» (BN.5); «Radial blur» opens panel 69 (BA.4).
- A teleported image: Proceed converts it and blurs it like the normal image (BK.1, where the selection was the whole
  image, the teleport having replaced it: row 60 matches BF.1's).
- `GuiControl` with «Enabled» and «Disabled» (:57522, and :57456 in «Radial blur»'s handler) enables and disables:
  AutoHotkey matches the sub-command by its prefix and reads only a trailing digit (read, `script.h` of the v1.1
  source).
- At the end of `BlurSelectedArea()` the soft-edge mask is disposed twice under two names; `trGdip_DisposeImage()` skips
  the second call (read).
- The soft-edge + alpha-mask combination (:24870-:24884): the soft mask is inverted and multiplied with the alpha mask,
  or lightened with it when the mask's colours are reversed; both give the intersection of the two (read; the invert is
  a GDI+ effect).

## Not run

The preview's drag and the viewport click that moves the preview area; «Cancel»; «Blur (GDI+)» and its «Blur twice»
(GDI+ effects); «Apply colour adjustments»; large fonts and the shorter preview boxes of Windows 7 and XP; images over
536 MP, where Proceed asks to down-scale first.

## Decisions to make before fixing

1. **Findings 1 and 10.** Blur alpha-weighted colours in `openCVblurFilters()` (as the zoom and rotation blurs do; the
   morphological modes would then work on premultiplied colours), or fill every transparent pixel before the filters,
   whatever its hidden colour and in rows without a visible pixel too (simpler, but it keeps finding 10's alpha-1
   pixels unless they are reset to alpha 0 after the blur)? Answered: the DLL premultiplies, inside
   `openCVblurFilters()` for every caller, and the row fill goes for modes 2 to 9; then the alpha-mask blur keeps
   filtering its channels as data, and a buffer at one alpha everywhere is filtered straight (finding 1's status).
2. **Finding 2.** Cap the soft-edge width at a share of the selection's size (say a third), warn before an Apply that
   would change nothing, or keep it? Answered: a cap at a quarter, in `carvePathFromBitmap()` (finding 2's status).
3. **Finding 4.** Grey the boxes without changing their saved values, as the panel could do for decision 6 of the 12-12
   report too?
4. **Findings 5, 6, 7, 13 and 14 against the rule that previews keep their speed** (Marius, 2026-11-26). 6, 7 and 13
   cost nothing (clone the lower layer after the viewport adjustments; pass linear gamma; halve the radius). 14 costs
   one down- and up-scale of the 325x395 area. 5 needs the blur on the unflattened area and the grey laid under it
   afterwards, one more pass. Which of them are wanted?
5. **«Equal X/Y» also scales the radius** (run BB.3, the kit logs the radii): ticked, X 20 becomes 30 for «Box blur»
   (x 1.51) and 37 for «Gaussian / stack blur» and «Gaussian blur (slow)» (x 1.85); unticked with Y 20 it stays 20. The
   preview does the same, since `0894f70` (2024). Meant?
6. **Finding 11.** Change the labels («3x|4x|5x») or the factor (`level − 2`, which halves the widths of the top three
   levels for saved settings)?
7. **Finding 12.** Grey Blur Y for «Median blur», or keep the average and say so?
8. **Finding 3.** Fill the bands outside the image with the image's edge pixels, or clamp the box to the image (the
   filters then reflect at the edge, as they do inside)?

## How this was checked

The kit, `.claude/scratch/blur-panel-audit-2026-12-19/`, is a copy of the 12-12 kit (`image-editing-panels-2026-12-12`)
with `tests-bp.ahk` appended. `run.sh <tag> <test>` copies the app with the repo's DLLs and resources into `app/`,
appends the test wrappers, logs QPV's messages, tooltips and journal errors, and runs the real application under the
private Wine with the stock AutoHotkey 1.1.37.02, without a display. `QPV_PROBE=1` makes `bp-probe.py` add two log lines
to the copy's `BlurSelectedArea()`: the radii it computes and the soft-edge width; nothing else changes. `mkbp.py` makes
the two RGBA images (tb.png, tw.png); `pvcmp.py` compares a saved preview with the saved Apply over a given box;
`bcmeasure.py` measures the preview ramps of BC. Logs: `results/H-B?.txt`, all on the text of `aeefdc0` (source hash
738678b6287898df in each log's first line); the saved previews and images are in `results/H-B?-pages/`.

- **BA**: the controls at the opening, what the opening saves (partial selection; whole image; no alpha mask),
  «Circular», «Radial blur».
- **BB**: the soft-edge width per level; small selections with soft edges; the radii with «Equal X/Y»; «Median blur»
  with X 40 Y 0 against X 20 Y 20.
- **BC**: the 2x preview on photo-a and tall-a, with and without blur.
- **BD**: «Box blur», «Dilate» and «Gaussian blur (slow)» on the transparent white and black grounds, the preview saved.
- **BE**: selections past the image's edges with the limit off, against selections inside.
- **BF**: the preview against the Apply with blend modes, viewport «Inverted colours» and linear gamma; **BF2**: the
  inverted cases again with a viewport threshold, so that Wine performs the merge.
- **BG**: the transparent black ground with «None», «None» + «Protect alpha channel» and «Behind».
- **BH**: «Erase selected area», then «Box blur» and «Dilate» across the erased edge.
- **BI**: «Pixelate»: the three modes, and the blur radius.
- **BJ**: opacity, «Swap blended layers», «Replace» with soft edges, «Invert selection», an alpha mask (counts only).
- **BK**: a teleported image. **BL**: the whole of photo-a, the preview against the Apply at the image's edges.
- **BM**: modes 2 to 9 with «Equal X/Y» off and on and «Blur twice», the preview against the Apply.
- **BN**: soft edges on an ellipse and a turned rectangle; BJ.4's control without the mask; the gates on tab 2 with tab
  2 shown; the «Blending mode:» label.
- **BO**: the no-effects view against the preview at blur 0, 2x off and on. **BP**: rows beyond the red block on the
  transparent black ground. **BQ**: the alpha mask's effect, measured as the mean change. **BR**: soft-edge widths beyond
  the 40x40 box; BE.1 and BE.3 with the limit on. **BS**: that box without soft edges and at «2x» and «4x», images
  saved.
- **BT**, **BU** (for finding 2's fix): that box at soft-edge widths 13 and 7 (BT), and 10 and 8 with their references
  without soft edges (BU), images saved; `strength.py <original> <full blur> <soft…>` maps the mask strength every 3 px
  (it misses the box's centre: read single pixels for a peak). Logs
  `H-Bt`, `H-Bu` at `de29a77`; `F-Bb`, `F-Br`, `F-Bs`, `F-Bt`, `F-Bu` on the fix (source hash 5e6d44f1842f3326).
- **SE** (for finding 2's fix), kit `.claude/scratch/soft-edge-cap-2026-12-19/`: a copy of the 12-18 fill kit's scripts
  (`fill-core-bugs-2026-12-18`, whose `fc-patch.py` adds notes to the fill preview and Apply and an invert stub that Wine
  needs for a negative «Object blur») plus `tests-se.ahk`: **SEa** the fill on the 40x40 box at zoom 1, **SEb10**,
  **SEb20**, **SEb40** the preview's dropped blur at zoom 3, one blur a run, **SEc** the transform tool's soft edges.
  Logs `H-SE*` at `de29a77`, `F-SE*` on the fix.
- For finding 1's fix: **C1-Bd** and **C1-Bp**, BD and BP again at `d0c82f3` (source hash 5e6d44f1842f3326).
  **BV**: modes 2 to 9 on tw.png and tb.png with «None», «Erode» and «Open» with «Replace», BP's rows on both grounds,
  photo-a; `C1-Bv` at `d0c82f3`, `P-Bv` on the stand-in (`pargb-patch.py`, source 612a3cec69d54eb0), `F-Bv` on the
  fix's text with the stand-in (264d7a4f7e69974d); `bvcmp.py <pages>` lays each pair over black, grey and white.
  **P-Be**: BE on the stand-in. **BW**, kit `.claude/scratch/blur-alpha-callers-2026-12-19/` (the soft-edge kit's
  scripts plus `mkbp.py` and `tests-bw.ahk`): the fill tool's glass, the transform tool's «Image blur» and «Glass», each
  on both grounds; `H-Bw` at `d0c82f3`, `P-Bw` on the stand-in; `bwcmp.py`. **BY**, same kit: the text tool's blurs
  (five set-ups) and an alpha mask from «Main image», all grey and red, the mask blur off and on, on both grounds;
  `H-By` with the prebuilt DLL, `P-By` on `051f68b`'s text with the stand-in, `F2-By` on `d25a892`'s text with a
  stand-in that keeps the plain lock for `asData`. **C2-Bd**: BD on `051f68b`'s text with the prebuilt DLL (until the
  rebuild). Its `harness/` holds the g++ harness: `gen.py` and `gen2.py` slice the shipped functions around
  `stub.inc`'s stand-in filters; `tests.inc`, `tests2.inc` (requantizing, costs) and `tests3.inc` (`d25a892`);
  `mkfix-f1.py` and `mkfix-f1b.py` build the fix texts.

Traps met: AutoHotkey disables every control of the tab not shown (`ControlUpdateCurrentTab()`), so the tab-2 gates
were read with tab 2 shown (BN.4); BA's readings of tab-2 controls mean nothing. GDI+ effects are no-ops under Wine: the
Apply of BF.2 and BF.3 was never inverted, and «Blur (GDI+)» changes no pixel. Pillow's `getbbox()` on an RGBA
difference looks at alpha only: compare pixels one by one. Changed-pixel counts cannot show an alpha mask's strength
(BJ.4 and its control BN.3 changed nearly the same counts); BQ measures the mean change. The preview shows the image
from `thisPrevieCoordX` (:88699) at 1:1 with normal fonts, 37 px down for a 320 px high image in a 395 px box.

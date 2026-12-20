# Insert text, paste in place and fill selection area: audit, 2026-12-15

Scope: three live image-editing tools, each followed from its panel to the pixels it writes:

- **Insert text** (panel 32): `PanelInsertTextArea()` :59762, its handler `updateUIInsertTextPanel()` :60046, the preview
  `livePreviewInsertTextinArea()` :18133, Apply `InsertTextSelectedArea()` :17969, the text renderer both share
  (`coreInsertTextInAreaBox()` :13283), and the second renderer used on huge images (`coreInsertTextHugeImages()` :13680,
  called by `HugeImagesApplyInsertText()` :21547).
- **Paste in place** (panel 24) with **Transform selected area** (panel 31), which is the same panel and code
  (`MainPanelTransformArea()` :50096, `updateUIpastePanel()` :49553, `corePasteInPlaceActNow()` :16003 for preview and
  Apply, `PasteInPlaceSelectedArea()` :14207, `HugeImagesApplyPasteInPlace()` :22121).
- **Fill selection area** (panel 23): `PanelFillSelectedArea()` :53215, `updateUIfillPanel()` :58308, the preview
  (`coreFillSelectedArea()` :19272), Apply (`coreImageFillSelectedArea()` :19534, a separate implementation), the
  huge-image preview (`livePreviewHugeImageFillSelArea()` :18979) and the huge-image Apply (the fill branch of
  `HugeImagesApplyGenericFilters()` :22341).
- What the three share: the alpha-mask tabs (`generateAlphaMaskBitmap()` :15601, `realtimePasteInPlaceAlphaMasker()`
  :15842), `QPV_PrepareHugeImgSelectionArea()` :14831, and the DLL functions they call (`FillSelectArea`,
  `DrawTextBitmapInPlace`, `SetBitmapAsAlphaChannel`, `MergeBitmapsWithMask`, the blend modes).

Line numbers are `quick-picto-viewer.ahk` on `development` at `509d9f8`; `cpp:` means `QPV DLL source code/qpv-main.cpp`
at the same commit. The audit changed no code.

The three tools were part of `live-editing-panels-audit-2026-12-08.md`, which covered fifteen panels. Its findings,
small things and «seen in passing» entries are not repeated here, and the ones Marius judged intended (its findings 10,
13, 14, 16 and 17) are left alone. This audit read every line of the three chains and compared, control by control,
what the panel shows, what the preview draws, what Apply writes on a normal image and what it writes on a huge image.

Twenty-five findings (26 to 29 were added with the fixes), a list of small things, and three lists at the end: preview differences that look deliberate,
things checked and found correct, and decisions to make before fixing. Each finding says how it was checked: **run**
means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02, and the log is in the kit
(under «How this was checked»); **read** means it follows from the code and was not run. Every finding has a run; the
parts that are only read say so. Nothing was run on Windows. Each run carries a tag such as TF.9: the tags are listed
with their logs at the end.

**Status, 2026-12-15, evening.** Findings 1 to 5 are fixed, on Marius's answers to decisions 1 and 2 (settled below):
finding 1 in `4e0dca3`, 2 in `7548fb2`, 3 in `f83ef64`, 4 in `41369d1` and 5 in `4615841`. Before any change the five were run again at
`7dbf643`, whose `quick-picto-viewer.ahk` is that of `509d9f8`: the eleven logs of the audit's kit came out line for
line the same (TF.53's hashes of a random pattern aside). The fixes turned up two defects the audit had not seen:
finding 26, found while checking finding 1 and fixed in `fb7425d` at Marius's request, and finding 27, found while fixing
finding 4, open. Finding 2's fix also covers «Auto colours», which read alpha masks the same way, as Marius chose. A
second kit (under «How this was checked») ran each fix alone, then every test on the committed text. Each fixed finding
ends with what changed and its runs. Line numbers are those of `509d9f8` throughout, the status notes included.

**Status, 2026-12-15, night.** The commits above were pushed on Marius's «push» (`7dbf643..de8b2d6`). At his request the
text preview also leaves out the turned and the centred lines the window does not show (`248d318`, under finding 4;
pushed with its report, `4230b2c`). That change also ends a drift of the lines left out, which the audit had listed as
a deliberate preview difference (corrected there).

**Status, 2026-12-16.** At Marius's rule the colour-channel list no longer acts on the «User painted bitmap» source: the
list is greyed there, and an image captured as the mask is stored as grey (`711ba0f`, then Marius's `161cdae` and
`f61c474`; a follow-up under finding 2).
That narrows decision 1.

**Status, 2026-12-16, findings 6 to 10.** The five are fixed, on Marius's answers to four questions, decision 3 among
them (each is settled under its finding): finding 6 in `979f884`, 7 in `b326099`, 8 in `9d40e78`, 9 in `8e17c11` and 10 in `ee1d6c8`.
Before any change the five were run again at `c67b8b1`: the audit's five batches came out line for line as at
`509d9f8`, apart from TF.29's pans, which finding 4's fix changed. Seven more runs at `c67b8b1` (FY.1 to FY.7, a fourth
kit, under «How this was checked») widened two findings: the key of finding 8 also lacked «Reveal initial rect», and in
finding 10 a skew never expanded the canvas, live preview or not. Each commit's text ran its finding's runs, and the
committed text ran all of them and twelve more batches of the audit and the second kit around the changed code. Two
runs made after the commits take finding 7's fix through the DLL's stretching path (FY.8) and finding 10's through a
turned elliptical selection (FY.9). Each fixed finding ends with what changed and its runs.

**Status, 2026-12-16, findings 11 to 15.** The five are fixed, on Marius's answers to four questions, decisions 4 and 5
among them (each is settled under its finding): finding 11 in `61711b6`, 12 in `881c904`, 13 in `5918974`, 14 in `95fb3c2`
and 15 in `47b75bb`. Before any change the five were run again at `dfc1215`, whose `quick-picto-viewer.ahk` is that of
`ee1d6c8`: TF.5 and TF.8 came out line for line as in the audit, and the fourth kit's logs of that same text hold TF.20,
TF.24, TF.30, TF.40 and TF.53 as written. More runs at `dfc1215` (FZ.1 to FZ.5, a fifth kit, under «How this was
checked») widened three findings: in finding 11 a turned elliptical object is drawn too large as well, and the «Centre
point» anchor places a skewed object from the wrong size; in finding 12 the key also lacked the ellipse's section,
«Vector path type», «Keep aspect ratio on rotation» and the sign of «Object blur», while the points of a custom shape
cannot change with the panel open; in finding 15 the box also does nothing where it is enabled, in «Paste in place» and
with «Reveal initial rect». They also found finding 28, an elliptical object cut short with the «90°» or «270°»
orientation, fixed in `1227065` at Marius's request. Each commit's text ran its finding's runs, and the committed text ran
all of them and twenty-two batches of the earlier kits around the changed code: the same lines, but where the fixes act.
Each fixed finding ends with what changed and its runs.

**Status, 2026-12-16, findings 16 to 20.** The five are fixed, on Marius's answers to decisions 5 to 8 (each is settled
under its finding): finding 16 in `8967997`, 17 in `cb13241`, 18 in `baee69c`, 19 in `952d08c` and 20 in `216f5c9`.
Before any change the five were run again at `20e46ee`, whose `quick-picto-viewer.ahk` is that of `47b75bb`: the audit's
four batches came out line for line as the fifth kit's logs of that text, TF.53's hashes of a random pattern aside. More
runs at `20e46ee` (FW.1 to FW.5, a sixth kit, under «How this was checked») widened four findings: in finding 17 a free
turn, a skew, «Flip vertically», «180°», a blend mode, «Paste in place» and, after Apply, a view mirrored by the
viewport's own flip; in finding 18 four more places where the box is offered and nothing is adjusted, two of them on
huge images; in finding 19 the alpha mask's linear gradient, huge images and the texture mode; in finding 20 the
«Replace» blend mode. They also found finding 29, the converse of finding 20 on a huge image without alpha, fixed in
`045c789` at Marius's request. Each commit's text ran its finding's runs, and the committed text ran all of them and
thirty-six batches of the earlier kits, the audit's twenty-four among them: the same lines, but where the fixes act.
Each fixed finding ends with what changed and its runs.

**Status, 2026-12-16, findings 21, 22, 24, 25 and 27.** The five are fixed, on Marius's answers to three questions,
decision 9 among them (each is settled under its finding): finding 21 in `fac27d6`, 22 in `753fdd6`, 24 in `d05f8bc`, 25 in
`4c13f73` and 27 in `b32340d`. Finding 23 stays open. Before any change the five were run again at `2dc3745`, whose
`quick-picto-viewer.ahk` is that of `045c789`: the sixth kit's logs of that text hold TF.19, TF.26, TF.31 and TF.37 as
written, and FX.5 came out line for line as in the audit. More runs at `2dc3745` (FV.1 to FV.5, a seventh kit, under
«How this was checked») widened two findings: in finding 22 an inverted fill at «Object blur» 1 is previewed on the
wrong side of the shape; in finding 27 the alpha masker's key holds the text as well, and a change made within 50 ms of
a render never renders. They also gave finding 21 two unequal opacities, in both orders, which TF.26 had not. Each
commit's text ran its finding's runs, and the committed text ran all of them and forty-four batches of the earlier
kits: the same lines as on `2dc3745`'s text, but where the fixes act (TF.19, TF.26, TF.31, TF.37), in the hashes of
random patterns (TF.53, FZ.2g, FZ.2h) and in the kit's own path. Each fixed finding ends with what changed and its runs.

## Terms

- **A live tool**: a panel that draws its effect over the image in the viewport (the **preview**) and changes the image
  only at **Apply**. The preview is drawn on its own window layer; the runs read colours from that layer and, after
  Apply, from the image.
- **Normal image / huge image**: QPV holds an image with GDI+ (normal) or, beyond GDI+'s limits, with FreeImage
  (**huge-image mode**, `viewportQPVimage.imgHandle` set). The two have separate Apply code. «Convert / teleport viewport
  image to FreeImage» (`MenuPerformTeleportToFIM()`) puts any image in huge-image mode, which is how the runs reached it.
- **Greyed**: a control the panel's handler disables or hides for the current combination of options.
- **The alpha-mask tabs**: the «Alpha mask» and «Paint mask» tabs the three panels add on normal images. A mask has a
  **type** («No alpha mask», «Linear gradient», «Radial gradient», «Box gradient», «Image bitmap», «Custom shape»).
  Only «Image bitmap» shows two more lists: the bitmap's source and its **colour channel** («Red», «Green», «Blue»,
  «Alpha», «All grey»; the variable `alphaMaskBMPchannel`). Since `711ba0f` the channel list is greyed, and ignored, when
  the source is «User painted bitmap».
- **Saved**: written to the registry under `PanelOptions` by the panel's settings writer and read back when a panel
  opens. A variable that is not saved lasts until QPV exits.
- **The masker**: `realtimePasteInPlaceAlphaMasker()`, the function that applies the alpha mask to what a tool is about
  to draw. It keeps its last result.
- **The hatch**: the chequered pattern drawn where a result is transparent, in the previews as in the viewport.
- **A cache key**: a function that keeps its last result compares a string made of its inputs (the key) with the one
  of the last call, and returns the kept result when they are equal. An input missing from the key leaves an old
  result on screen.
- **Blend-mode numbering**: the panels' lists start at 1 («None»); «Clip to alpha» is 24, «Replace» 25, «Behind» 26.
  The DLL receives the list value minus 1.
- **The kit**: the test scripts in `.claude/scratch/text-paste-fill-audit-2026-12-15/` that start the real app under
  Wine, drive the panels and log what they do.

## Summary

| # | Finding | Tool | Harm | Checked | Status |
|---|---------|------|------|---------|--------|
| 1 | With the alpha mask's colour-channel list left on «Alpha», Apply fills nothing, or, inverted, the whole image; the preview shows a normal fill | fill | high | run | **fixed**, `4e0dca3` |
| 2 | That hidden list switches gradient and shape masks off (with «Invert mask» it hides everything); with a blend mode on it is ignored and blue is read | text, paste, fill | medium-high | run | **fixed**, `7548fb2`; follow-up `711ba0f` |
| 3 | Huge image: «Crop manipulated image» with «Rectangle» crops with the fill panel's last shape | paste / transform | medium-high | run | **fixed**, `f83ef64` |
| 4 | The text lines outside the window when the preview was rendered stay missing after a pan; with «Rotate text by 90°» lines in view are missing | text | medium | run | **fixed**, `41369d1`; follow-up `248d318` |
| 5 | Zoomed out, turned text is larger in the preview than Apply draws it | text | medium | run | **fixed**, `4615841` |
| 6 | Huge image: bottom-aligned text with a positive line spacing is cut and misplaced | text | medium | run | **fixed**, `979f884` |
| 7 | Huge image: gradients run upside down compared with normal images | fill | medium | run | **fixed**, `b326099` |
| 8 | With an alpha mask and no blend mode, «Flip horizontally / vertically» do not reach the preview | paste / transform | medium | run | **fixed**, `9d40e78` |
| 9 | Image with alpha, a blend mode on: the preview applies the opacity twice | paste / transform | medium | run | **fixed**, `8e17c11` |
| 10 | «Auto-expand canvas» ignores a turned object when the live preview is off | paste / transform | medium | run | **fixed**, `ee1d6c8` |
| 11 | «Original image size»: a skewed object is squeezed in the preview | paste / transform | low-medium | run | **fixed**, `61711b6` |
| 12 | With an alpha mask, the preview ignores «Roundness», «New random seed» and other shape options | fill | low-medium | run (those two), read (the others) | **fixed**, `881c904` |
| 13 | The greyed «Border blur» slider sets the padding of every text line | text | low-medium | run | **fixed**, `5918974` |
| 14 | «Draw only the border»: the border is blurred by «Text blur» on normal images and by «Border blur» on huge ones | text | low-medium | run (which blur is used), read (the pixels) | **fixed**, `95fb3c2` |
| 15 | The greyed «Soft edges» box still softens the edge | transform | low | run | **fixed**, `47b75bb` |
| 16 | The greyed «Glass effect» list still applies; under «Replace» it is offered and ignored | paste / transform | low | run (greyed), read («Replace») | **fixed**, `8967997` |
| 17 | A mask taken from the «Transformed object» does not follow the object's flips and turns | paste / transform | low | run (flip, «90°»), read (free turns) | **fixed**, `cb13241` |
| 18 | «Apply colour adjustments» is offered for a solid colour with a blend mode, and does nothing on a normal image | fill | low | run | **fixed**, `baee69c` |
| 19 | «No gradient tiling» does nothing for a linear gradient | fill | low | run | **fixed**, `952d08c` |
| 20 | «Erase background behind the object»: on an image without alpha the preview shows no erasing | fill | low | run | **fixed**, `216f5c9` |
| 21 | Huge image: colour adjustments are previewed at full strength and applied at the colours' opacity | fill | low | run | **fixed**, `fac27d6` |
| 22 | «Object blur» at 1: the preview shows no fill | fill | low | run | **fixed**, `753fdd6` |
| 23 | An inverted fill switches «Auto-expand canvas» off for the three tools, and saves it | fill | low | run | open |
| 24 | «Leet speak» leaves digits as they are and writes V for W | text | low | run | **fixed**, `d05f8bc` |
| 25 | «Protect alpha channel» with no blend mode protects nothing, unlike in the other tools | fill | low | run | **fixed**, `4c13f73` |
| 26 | With an «Image bitmap» alpha mask taken from an image with transparent parts, the fill's Apply masks those parts less than the preview shows, or not at all | fill | medium | run | **fixed**, `fb7425d` |
| 27 | A change of letter case alone in the text box does not reach the preview | text | low | run | **fixed**, `b32340d` |
| 28 | With the «90°» or «270°» orientation, a turned or skewed elliptical object loses its two ends, in the preview and after Apply | transform | medium | run | **fixed**, `1227065` |
| 29 | Huge image without alpha: «Erase background behind the object» and «Replace» preview a half-transparent colour that Apply writes opaque | fill | low | run | **fixed**, `045c789` |

## 1. Fill: with the colour-channel list on «Alpha», Apply fills nothing

**Checked:** run TF.9, TF.58.

The fill's Apply builds a black-and-white picture of the shape to fill (`carvePathFromBitmap()` with its last argument
2, :19612) and uses it as the alpha of the colour layer (:19641):

```
rzA := QPV_SetBitmapAsAlphaChannel(gradientsBMP, maskBitmap, !FillAreaInverted, 0, alphaMaskBMPchannel)
```

The last argument is the alpha-mask tab's colour-channel choice. It is passed here for a mask QPV drew itself, which
has no meaningful channels: the picture is an opaque white bitmap with the shape painted opaque black (:19853-19857).
For 1, 2, 3 and 5 the DLL reads red, green or blue, which are equal in a grey picture. For 4, «Alpha», it reads the
picture's alpha (`cpp:`134-135), which is 255 everywhere. Inverted for a normal fill, that gives the colour layer an
alpha of 0 everywhere: nothing is filled. With «Invert selection area» the value is not inverted, the colour layer
stays opaque everywhere and the whole image is filled, the selection included. «Erase background behind the object»
uses the same argument once more (:19644).

The list is shown only for the «Image bitmap» mask type (:49659-49661). Its variable starts at 5 (:284), is not saved,
and keeps its value for the session, also after the mask type goes back to «No alpha mask» and in the other panels
that have the tabs. So once «Alpha» was chosen anywhere, every fill on a normal image fails until QPV restarts or the
list is found again. The preview does not use the picture (it clips the colour layer with the shape's path, :19486),
so it keeps showing the fill. The legitimate case fails too: a fill masked by the image's own alpha channel
(«Image bitmap», «Main image», «Alpha») is exactly the combination that fills nothing.

**Run TF.9:** a white 480×320 image, selection 100,60-300,200, solid `00FF00`. As opened (the list at 5): the preview's
green box was 199×139 and Apply's 198×138. Then, in the «Alpha mask» tab: type «Image bitmap», channel «Alpha», type
back to «No alpha mask» (the list is hidden again). The preview's box was the same 199×139; after Apply the image had
no green pixel, and no message was shown. With «Invert selection area»: every sampled pixel of the image was
green (38400 samples), where the same fill with the list back on «All grey» left the selection white (31400 samples,
the pixel 200,130 white).

**Run TF.58**, the legitimate case: an image with alpha, a solid `FF0000` fill over an opaque white area, mask «Image
bitmap» from the «Main image». With the channel «All grey» the preview showed the fill and Apply wrote red in the
selection (how much cannot be compared under Wine: «What Wine cannot show»). With «Alpha» the preview showed red over
the selection (148×79) and after Apply the selection had no red pixel.

**Fix direction:** pass no channel (or 1) where the mask is QPV's own picture, at :19641 and :19644.

**Status: fixed in `4e0dca3`.** Apply reads the shape's mask without a channel argument, that is from red (:19641,
:19644); the picture is grey, so any colour channel gives the same, and the list reaches the fill only through the
alpha mask itself (finding 2).

Runs at `7dbf643`, before the fix: TF.9 and TF.58 as written (the audit's kit, logs `C-testTFf`, `C-testTFu`), and
FX.1.3 (the second kit, log `H2-testFXa`), finding 1's own case in the one form Wine draws as Windows does («Invert
mask» ticked, see the second kit): an image with a block of transparent white, a `0000FF` fill, mask «Image bitmap» from
the «Main image», «Alpha»; the preview filled the block (`0,0,255`) and Apply left it empty (`0,0,0,0`). With the fix
(logs `F1-*`, `D6-*`): TF.9.1's Apply fills the 198×138 box, TF.9.2's inverted Apply leaves the selection white (31400
samples, as with «All grey»), and FX.1.3's Apply fills the block, as the preview does. TF.58 cannot show the fix under
Wine: with «Invert mask» unticked Wine's Apply gives the mask's complement («What Wine cannot show»), which for «Alpha»
over an opaque area is no fill at all (with fix 1 alone, `F1-testTFu`, red appeared only where the image's
half-transparent block lands in the mask: finding 26).

## 2. The hidden colour-channel list governs masks it does not belong to

**Checked:** run TF.18 (insert text, gradient mask), TF.51 (the fill's preview), TF.49 and TF.64 (transform, blend
mode).

Two more effects of the same list.

**a. Gradient and shape masks.** `realtimePasteInPlaceAlphaMasker()` applies every mask through
`QPV_SetBitmapAsAlphaChannel(…, alphaMaskBMPchannel)` (:15907). The gradient masks are drawn in opaque greys
(:15772-15773), and «Custom shape» as opaque white on black (:15755-15760), so with the list on «Alpha» the DLL reads
255 everywhere: the mask does nothing, and with «Invert mask» it hides the whole object. The list is hidden for these
mask types, so nothing on screen explains it. Preview and Apply agree with each other here.

**Run TF.18:** insert text, a green text block, «Linear gradient» mask from 0 to 255. With the list on «All grey» the
block's red channel ran 233, 179, 125, 71 across four points in the preview and 233, 179, 124, 70 after Apply. With
the list set to «Alpha» (hidden, the type still «Linear gradient»): 0 at all four points, preview and Apply: no mask.
With «Invert mask» as well: all four points white in the preview and after Apply: the text was not drawn at all.
**Run TF.51:** the fill's preview with the same mask over a solid `00FF00`: the green ran 51, 180, 255, 255 across four
points with «All grey» and was 255 at all four with «Alpha». (The fill's Apply then fills nothing: finding 1.)

**b. With a blend mode, the list is ignored.** When the transform or paste tool has a blend mode on, the mask is
applied by `QPV_MergeBitmapsWithMask()` instead, called without a channel (:15905). Its `whichChannel` defaults to 0
(:15095), and the DLL uses it as a byte offset into the pixel (`cpp:`1162), where 0 is blue. So an «Image bitmap» mask
is read from the blue channel whatever the list says, unless the list is on «All grey», which converts the bitmap to
grey first (:15706-15707).

**Run TF.49:** the transform tool on the photo's lower-right part (white with a blue block), moved over a white area;
mask «Image bitmap» from the «Transformed object», channel «Red». With «No blend mode» the blue block was hidden, in
the preview and after Apply (red is 0 there). With «Multiply» the blue block was drawn, `0,0,255` at both sampled
points, in the preview and after Apply. **Run TF.64**, the other way round: the photo's red block, the same mask and
channel. With «No blend mode» it was drawn (`255,0,0` at two points); with «Multiply» both points were white, in the
preview and after Apply: the red block, whose blue is 0, was hidden. A blue block drawn and a red one hidden with
the list on «Red»: the mask is read from blue.

The same call without a channel serves other tools' masks (:20642, :58100, :83017); they were not run.

**Fix direction:** in the masker, pass the list's value only for an «Image bitmap» mask, and pass it to
`QPV_MergeBitmapsWithMask()` too, translated to that function's offsets. Decision 1.

**Status: fixed in `7548fb2`**, on Marius's answer to decision 1. The masker asks `generateAlphaMaskBitmap()` for a mask
already turned grey by the chosen channel (its `doGrayScale` argument, which nine of its eleven callers passed) and
reads it as grey (:15883, :15907): gradient and shape masks no longer pass through the list, and with a blend mode on
the chosen channel is what `QPV_MergeBitmapsWithMask()` reads. «Auto colours» with «Apply alpha mask»
(`PolarRectSelectedArea()` :20641), the eleventh caller, built its mask the same way and merged it from blue; it asks
for a grey mask too, as Marius chose. Two side effects: an «Image bitmap» mask on «Red», «Green», «Blue» or «Alpha»
costs one more pass when it is rebuilt («All grey», the default, paid it already), and the mask's Brightness and
Contrast now act on an «Alpha» mask in every tool, as they did in the fill's Apply (GDI+ effects, not checked under
Wine). The mask's blur, OpenCV's per-channel `cv::blur`, keeps an «Alpha» mask's soft edge after the conversion. The
masker also serves «Adjust image colours (legacy)», the simple colour adjustments, erase / invert / greyscale and
«Symmetry», with their previews; they get the same change and were not run.

Runs at `7dbf643`, before the fix: TF.18, TF.51, TF.49 and TF.64 as written (logs `C-*`), and FX.4 (log `H-testFXd`):
«Auto colours» over an image with a reddish block (200,60,60) and a bluish one (60,60,200), the whole image selected so
that the mask lies 1:1, mask «Image bitmap» from the «Main image»: «Red» and «Blue» gave the same result, the reddish
block `242,14,14` and the bluish `47,47,211`: both read blue. With the fix (logs `F2a-*`, `F2ax-testFXd`, `D6-*`): with
the list on «Alpha», TF.18's text keeps its gradient (233, 179, 125, 71 in the preview, 233, 179, 124, 70 after Apply, as
with «All grey») and with «Invert mask» the inverted one; TF.51's fill preview keeps its gradient; under «Multiply» TF.49
hides the blue block and TF.64 draws the red one, in the preview and after Apply, as with no blend mode; FX.4's «Red»
gives the reddish block `211,47,47` and the bluish `14,14,242`, the mirror of «Blue», which is unchanged.

**Follow-up, `711ba0f`** (2026-12-16), on Marius's rule that the list be ignored when the source is «User painted
bitmap», and his answers to three questions: store an image captured or imported as the mask as grey; grey the list,
rather than hide it, for that source; drop the three places that set the list when they make a painted mask (starting
to paint set «Red», capturing «All grey», «Rasterize alpha mask» «Red»).

Until then the list picked the painted bitmap's channel as it does a source image's, in `generateAlphaMaskBitmap()`;
and while painting, the text and fill previews passed it to `SetBitmapAsAlphaChannel` with the raw bitmap, where «All
grey» (5) has no case and reads red. Painted strokes are grey, so the list mattered for «Alpha» (255 everywhere) and for
an image captured as the mask, which was stored in colour and read by luma until painting began, then by red.

Now `SetImageAsAlphaMask()` converts the captured image by luma before the merge offer (`QPV_ConvertToGrayscale()` with
5, the grey «All grey» gives), for the selection, the whole image, a file and the clipboard; `generateAlphaMaskBitmap()`
leaves this source's colours as they are (`711ba0f` converted it as «All grey», which maps a grey to itself; Marius
dropped that pass in `161cdae` and joined the remaining calls into one condition in `f61c474`); the two previews pass
no channel; and «Copy to clipboard» and «Rasterize alpha mask» skip their GDI+ desaturate for it.
`updateUIalphaMaskStuff()` greys the list while the source is «User painted bitmap». No route converts the bitmap's
colours any more (`generateAlphaMaskBitmap()`, for Apply and the masker; the two previews, from red; colour adjustments
while painting, through `QPV_MergeBitmapsWithMask()`, from blue; the painting overlay), and they read the same values
because the bitmap is always grey: every way of choosing a brush colour turns it grey while painting, and what
`generateAlphaMaskBitmap()` does to it (turning, resizing, brightness, contrast, blur) acts on the three channels
alike. A new writer of `userAlphaMaskBmpPainted` has to store grey too.

Runs CH.1 to CH.8 (the third kit, under «How this was checked»; `H2-*` on `4230b2c`'s text, `N-*` on `711ba0f`'s), on
an image of grey 100 with a reddish block (200,60,60) and a bluish one (60,60,200), the whole image selected, a
`0000FF` fill with «Invert mask» ticked; values at the reddish, bluish and grey points. Before: a captured image was
stored in colour, and «Red», «Blue», «Alpha» and «All grey» gave four masks (200/60/100, 60/200/100, 255, 102/76/100)
and four Apply results; while painting, «All grey» read red in the fill preview (`0,0,55` at the reddish point,
against `0,0,153` with painting off) and in the text preview; capturing set the list to «All grey», painting and
«Rasterize alpha mask» to «Red». After: the captured image is stored as 102/76/100; every list value gives that mask,
the preview and the Apply of «All grey» before (Apply `80,24,177`, `18,18,239`, `39,39,194`), and so do the fill and
text previews while painting; «Main image» still follows the list (60/200/100 on «Blue», 200/60/100 on «Red»); the
list keeps «Blue» through capturing, painting and «Rasterize alpha mask», and is greyed only for «User painted
bitmap». CH.9: capturing with the selection hidden, which takes the whole image, and through a file, the clipboard's
route, stores grey as well, on that image and on one with transparency (red 76, blue 29, a half-transparent green 150
at alpha 128). On `161cdae`'s text (`P-*`), CH.1 to CH.8 gave the same lines as on `711ba0f`'s; `f61c474` only joins
`161cdae`'s two calls into one condition, and was not run.

## 3. Huge image: the transform tool's rectangular crop uses the fill panel's shape

**Checked:** run TF.35, TF.56, TF.57.

On a huge image the transform and paste tools hand their crop shape to `QPV_PrepareHugeImgSelectionArea()` as mode 4
(:22480-22481, :22488). That function starts by sorting out the fill's and the crop's simple shapes (:14844-14849):

```
If (mode=3 && FillAreaShape=3 && FillAreaEllipseSection<1440 || mode=4 && PasteInPlaceCropSel=1)
   mode := 3
Else If (mode=3 && FillAreaShape=1 || mode=4 && PasteInPlaceCropSel=1)
   mode := 0
Else If (mode=3 && FillAreaShape=3 || mode=4 && PasteInPlaceCropSel=3)
   mode := 1
```

`mode=4 && PasteInPlaceCropSel=1`, the crop's «Rectangle», stands in the first test as well as in the second, where it
belongs. The first one wins: the mode becomes 3, the fill tool's, and the shape is then built from `FillAreaShape`
(:14956), the fill panel's shape list. While that variable is 1 the result is still a rectangle. After the fill panel
was used with another shape in the session, or opened on an elliptical or freeform selection (:53226-53231), the
transform tool's rectangle is cropped as an ellipse, a triangle or the custom shape. The preview builds its crop from
`PasteInPlaceCropSel` (:16274) and shows the rectangle.

The crop is on without the user asking whenever the transformed selection was turned: on a huge image the panel then
ticks «Crop manipulated image» itself with «Rectangle» and the selection's angle (:50129-50136, :50308-50310).

**Run TF.35:** a huge image; the fill panel opened, its shape list set, the panel closed with Cancel; then the
transform tool on the photo's red block, «Crop manipulated image» ticked, shape «Rectangle», the object moved over a
white area. With the fill's list left on «Rectangle»: the four corners and the centre of the object were red, in the
preview and after Apply. With the fill's list left on «Ellipse»: the preview showed the four corners red; after Apply
the four corners kept the original image (black, white, white and blue at the sampled points) and only the centre was
red.

**Run TF.57** (and TF.56), the crop tab untouched: a rectangular selection inside the red block, turned by 20°, opened
the panel with the crop ticked, «Rectangle» and the angle 20. The red along image rows 180, 210 and 240 was at columns
247-269, 239-321 and 282-313 in the preview, in both runs. After Apply with the fill's list on «Rectangle»: 247-282,
236-323 and 283-312, the turned rectangle. With the fill's list on «Ellipse»: 244-296, 235-326 and 268-312, an
ellipse.

**Fix direction:** drop `|| mode=4 && PasteInPlaceCropSel=1` from the first test.

**Status: fixed in `f83ef64`.** The first test reads `If (mode=3 && FillAreaShape=3 && FillAreaEllipseSection<1440)`;
the crop's «Rectangle» reaches the second test and is cropped by the DLL's rotated rectangle (mode 0). That also takes
the selection's cavity, as the preview did: the preview allows the cavity for «Rectangle» and «Ellipse» on huge images
(:16273) and the panel enables its slider for those two (:49597), but at `7dbf643` the huge Apply cropped a hollow
selection solid.

Runs at `7dbf643`, before the fix: TF.35 and TF.57 as written (logs `C-testTFl`, `C-testTFt`), and FX.3 (log
`H-testFXc`): TF.57's case with the fill's list on «Rectangle», `rotateSelBoundsKeepRatio` 0 and 1, then a cavity of
0.5, along whose row 210 the preview showed the hollow (227-253 and 309-332) and Apply cropped solid (225-334). With the
fix (logs `F3-*`, `D6-*`): TF.35.2's four corners are red after Apply; TF.57.2 crops the turned rectangle (rows 180, 210
and 240: 247-280, 236-323 and 285-312, as TF.57.1); FX.3's rows stay within 2 pixels of those of the polygon path for
both ratios, and the cavity is cropped (225-252 and 307-334 along row 210). FX.6 (logs `H-testFXf`, `D6-testFXf`)
moves the same turned selection past the image's right and bottom edges (to 400,250): Apply's rows stay within a pixel
of those at `7dbf643` (416-456 and 427-463 along rows 262 and 290, against 415-456 and 426-464).

## 4. Insert text: lines outside the window at render time stay missing

**Checked:** run TF.29 (after a pan), TF.46 («Rotate text by 90°»).

For speed, the preview does not render the text lines that fall outside the window: `coreInsertTextInAreaBox()` gets
the window's top and bottom as offsets inside the selection (:18177-18181) and renders only the first two characters
of a line beyond them, to keep its height (:13425, :13443). The preview keeps the resulting bitmap and reuses it while
its inputs are the same (:18169). The view's position was meant to be one of them when lines were left out (:18167):

```
thisPos := (skippedLines>0) ? "a" prevDestPosY zoomLevel : 0
```

but `skippedLines` is set to 0 (:13406) and never counted up, so the view's position is never part of the key. After
a pan the old bitmap is drawn at the new place, with empty space where the lines that were outside the window should
be. They come back only when something else in the key changes (the text, an option, the selection's size).

**Run TF.29:** a 480×320 image at zoom 6, ten lines of text filling the selection, top aligned, per-line background
(so each line is a solid block). «Bold» was unticked at that view, which renders the text there; the window showed
image rows 99 to 220. Along one window column the text was drawn from the top to row 707, the last row the layer
shows. After six steps down
(image rows 188 to 309) the text ended at window row 186, which is image row 219, the first view's bottom; it stayed
so 2.5 s later. A fresh render at that view drew it to window row 498 (image row 271). Panning up from that fresh
render showed the opposite gap: at image rows 40 to 160 the preview showed no text at all, and at rows 10 to 131 only
the first line. Apply wrote all ten lines (image rows 10 to 269).

**With «Rotate text by 90°»** lines are missing without any pan. The lines are left out by their place before the
turn, against the window's vertical range (:13410 switches this off for a turned selection and for centred text, but
not for `TextInAreaVerticalia`). After the turn those rows are columns, so the test drops lines that are in view.

**Run TF.46:** the same image and zoom, ten lines turned by 90°: along one window row the preview had the text from
x 0 to 225 and from 551 to 711, with a gap of two lines in between; Apply wrote that image row from x 10 to 279
without a gap.

**Fix direction:** count the lines left out in `skippedLines`, so the key holds the view when it matters, and do not
leave lines out with `TextInAreaVerticalia=1`. The first makes a zoomed-in preview render again at each pan step.
Decision 2.

**Status: fixed in `41369d1`**, on Marius's answer to decision 2: render once the pan stops. The renderer counts the
lines it leaves out (:13425) and leaves none out with «Rotate text by 90°» (:13410). The preview keys its kept text on
the view only when lines were left out, and now stores that key after the render, so a change in the count costs no
second render. While the view moves, the kept text is drawn as before, the lines left out missing at the edges: a call
made by a view change alone reuses it and arms a 300 ms timer, which each further step re-arms, and the timer's call
renders the text for the view the pan stopped on. Dragging the image runs no preview at all (`vpImgPanningNow`); the
steps come from the keyboard and the wheel. The 300 ms was not put to Marius; a key held down repeats only after
the keyboard's repeat delay (about 500 ms by default), so a held arrow key renders once between its first and second
step (to be checked on Windows).

Runs at `7dbf643`, before the fix: TF.29 and TF.46 as written (logs `C-testTFk`, `C-testTFo`), and FX.2 (log
`H-testFXb`): after one render, no render in 30 pan steps, and at the end only window rows 0-186 drawn, where the fix
draws 0-486. With the fix (logs `D6-testFXb`, `D6-testTFk`, `D6-testTFo`): TF.29's text reaches the bottom of every
view on the way down and up, and ends at window row 498 where the text ends; TF.46 has no gap (window columns 0-711).
FX.2, renders under Wine (Windows will differ): the audit's case (ten lines at zoom 6, 36 to 125 ms a render) and 60
lines of 120 «M» on the 4800×3200 image at zoom 1 (0.9 to 1.2 s a render, 41 of the 60 lines left out) gave one render
per stop: 6 for six steps 1.3 s apart, 1 for twelve steps 20 ms apart, 1 for twelve steps 60 ms apart, none at an
unchanged view. Measured before the choice: rendering at each step (twelve renders for the 60 ms steps, 13 s in the
long case, log `F4-testFXb`) and never leaving lines out (3.3 s a render in the long case, against 0.9 s, log
`NC-testFXb`); after it, a 100 ms wait still rendered at every other 60 ms step (log `C6-testFXb`). Turned text now
renders every line: in FX.7 (logs `H-testFXg`, `D6-testFXg`), the long case with «Rotate text by 90°» took 1.0 to 1.1 s
a render, against 0.28 to 0.30 s at `7dbf643`, which left out lines in view; pans render nothing, no line being left
out. Leaving out turned lines by the window's horizontal range would bring the cost back down.

**Follow-up, `248d318`**, at Marius's request, on his answers to three questions: measure the lines left out instead of
drawing their first two characters, for all text; leave out centred lines too; leave a selection turned by an angle as
it is. A measuring pass places every line before any is drawn, sized as `Gdi_DrawTextInBox()` sizes it (its size part
is now `Gdi_MeasureTextInBox()`). From the block's size, the preview's own fit (`fitTurnedTextBox()`, taken out of the
preview) and the alignment give each turned line its columns after the clockwise turn, and the centring gives each
centred line its rows; the lines out of the window, with a line's height around it, are measured and not drawn. The
kept text is keyed on the view's X for turned text.

Runs (the second kit; `T1-*` on the new text, `B6-*` on that of `de8b2d6`, `NC6-testFXj` on `de8b2d6`'s with no line
left out): FX.8 pans turned text left and right at zoom 6 (ten short lines that fit; thirty long lines shrunk to fit,
aligned right and centred), and FX.9 pans centred text up and down. The green runs were the same on both texts at every
step, while the new one left out 4 of 10, 17 of 30 and 12 of 30 lines at its first render, and 1 to 3 of 10 for the
centred text. FX.7's long turned case renders in 0.13 s, 50 of its 60 lines left out, against 1.0 to 1.1 s. When lines
were left out, each pan stop now renders turned or centred text again (about 0.1 s each for FX.9's ten centred lines,
which `de8b2d6` panned without rendering), as top-aligned text already did; top-aligned text costs as before (FX.2).
The other text runs (TF.1-3, TF.5, TF.6, TF.17-20, TF.29, TF.44-46, TF.50, TF.59-65, FX.5, and the 2026-12-14 kit's
mask runs `testTMa`, `testTMb`, `testTMc`, `testTMf`) gave the same results on both texts, except TF.17 and TF.29,
where the new text ends where Apply does. A line wider than the selection is squeezed to its width and loses height;
its two drawn characters were not squeezed, so each line left out above the window pushed the lines after it down:
FX.10's block was 260 px high with no line left out and on the new text, 262 to 264 px on `de8b2d6`'s, and TF.29's last
line ended 2 px below Apply's (TF.17: 5 px).

## 5. Insert text: turned text is larger in the preview when zoomed out

**Checked:** run TF.1, TF.2; controls TF.1b, TF.3.

Text turned by «Rotate text by 90°» or by a turned selection is drawn at its own size unless it is larger than the
selection, in which case it is shrunk to fit. Apply decides that in image pixels (:18042-18047). The preview has the
turned bitmap at a reduced size (the text is rendered with a smaller font for speed, factor `scaleuPreview`, :13331)
and the selection in window pixels, and compares the two as they are (:18213-18218):

```
ppw := Round((max(kW, kH) * zoomLevel) * scaleuPreview)
bW := (kW>imgSelW) ? imgSelW : ppw
bH := (kH>imgSelH) ? imgSelH : ppw
```

`kW` and `kH` are bitmap pixels, `imgSelW` and `imgSelH` window pixels. When the bitmap is wider in its own pixels
than the selection is on screen, although on screen it would fit, the preview takes the «too large» branch and
`calcIMGdimensions()` then scales the text up to the selection's width (it enlarges whatever fits, `lib/Gdip_All.ahk`
:9266-9274). That needs `zoomLevel × scaleuPreview` below 1. The factor grows with the font size and shrinks with
the zoom (:13308-13315), so the condition holds for a zoomed-out image and a font that is not large for it: at zoom 0.5
for sizes up to about 60, at zoom 0.2 up to about 250, and at any zoom below 1 for sizes under 14.

**Run TF.1:** a 4800×3200 image shown whole (zoom 0.095), selection 1000,800-2000,2300, six lines at font size 100,
«Rotate text by 90°»: the preview's text box measured 989×463 image pixels, the selection's full width; Apply drew
792×392. With the box unticked (TF.1b) the two agreed: 379×800 and 392×792. **TF.2**, the box unticked and the
selection turned by 30°: 968×1179 in the preview, 728×872 after Apply. **TF.3**, a 480×320 image at zoom 0.95 with
«Rotate text by 90°»: 160×80 and 161×79, no difference (there the product is above 1).

**Fix direction:** compare `kW * zoomLevel * scaleuPreview` with `imgSelW`, and the same for the height. No cost.

**Status: fixed in `4615841`.** The preview compares the text's size on screen, `kW * zoomLevel * scaleuPreview` and
the same for the height, with the selection's (:18214-18215), as Apply compares the two in image pixels.

Runs at `7dbf643`, before the fix: TF.1 to TF.3 as written (log `C-testTFa`). With the fix (logs `F5-testTFa`,
`D6-testTFa`): TF.1 measures 800×379 in the preview for 792×392 after Apply, TF.2 716×863 for 728×872; the controls
TF.1b and TF.3 are unchanged.

## 6. Huge image: bottom-aligned text with a positive line spacing is cut

**Checked:** run TF.6.

The two text renderers place bottom-aligned lines differently. Both start below the box and step up; a guard puts the
first line (the last line of text) flush with the bottom (:13517-13522 and :13806-13811):

```
thisY := thisY - imgH - lnSpace
If (thisY>prevY)
   thisY := maxH - imgH
```

In `coreInsertTextInAreaBox()` `prevY` starts at 0 (:13406), so the guard fires for the first line. In
`coreInsertTextHugeImages()` it starts at the box's height (:13728), the guard does not fire, and the first line sits
one line spacing above the bottom. The box's height is then reduced by the line spacing (:13850), which fits a
negative value and is wrong for a positive one: the box comes out one spacing too short, the last line passes its
bottom, and `DrawTextBitmapInPlace` drops the rows outside (`cpp:`1271-1273).

The line spacing in question is «Line spacing» minus twice the line's padding, or «Line spacing» itself with a
per-line background (:13701). It is positive whenever the slider is above the padding.

**Run TF.6:** selection 40,40-440,280, two lines at font size 40 (each 53 rows high), bottom aligned, per-line
background. Line spacing 40, normal image: the lines at rows 134-186 and 227-279. The same image in huge-image mode:
174-226 and 267-279: the last line 13 rows high instead of 53, and the first 40 rows lower. Line spacing 0 and -20
gave the same rows in both modes (174-279 and 194-279), and top-aligned text with spacing 40 was right on the huge
image (40-92, 133-185). On a huge image the preview is drawn by the other renderer (:18181), so it shows the text
whole (read; the huge preview was not measured in this run).

**Fix direction:** start `prevY` at 0 in the huge renderer and drop the correction at :13850, or apply it only when
the line spacing is negative.

**Status: fixed in `979f884`**, on Marius's choice of the first direction. `coreInsertTextHugeImages()` now starts as
`coreInsertTextInAreaBox()` does: `prevY` at 0 (:13728), so the guard puts the first line flush with the bottom; the
correction at :13850 is gone, with the offset `hha` that only served it (:13845, :13851, :13886). Bottom-aligned text
also stops where the normal renderer stops, after a line wholly above the box (`(thisY + imgH)<0` at :13834, as at
:13579), where it stopped after a line that starts above it. With the lines placed lower, the old stop would drop the
partly visible top lines of text that passes the box's top with a negative spacing (FY.7, below, with the fix minus
that change).

Runs at `c67b8b1`, before the fix: TF.6 as written (log `H-testTFd`), and FY.7 (the fourth kit, log `H-testFYc`):
bottom-aligned lines in a box 100 rows high, 40,40-440,140, the top line the widest, so that image column 240 meets it
alone. With a spacing of 40 and three lines, the normal image showed the second line's last 7 rows and the first line,
rows 40-46 and 87-139 along column 60, and the huge image only rows 127-139; with -40 and seven lines the two agreed
(rows 40-139 along column 60, the top line at rows 40-61 along column 240). With the fix (logs `C1-*`, `N-*`): TF.6's
huge rows are the normal ones with a spacing of 40, 134-186 and 227-279, and unchanged with 0 and -20; FY.7's huge rows
are the normal ones in both cases. With the fix minus the new stop (log `F6p-testFYc`) the huge image lost the top line
at -40 (column 240 empty).

## 7. Huge image: gradients run upside down

**Checked:** run TF.22; control TF.25.

On a normal image a linear gradient at angle 90 runs from the first colour at the top to the second at the bottom. On
a huge image the same settings give the first colour at the bottom. The huge Apply draws the gradient with GDI+
(:22405), locks its bits (:22418) and hands them to `FillSelectArea`, which copies row by row (`cpp:`1042) into
FreeImage's buffer. GDI+ stores the top row first and FreeImage the bottom row first, and nothing flips the gradient
in between. The huge-image preview flips its own gradient to match (:19034), so preview and Apply agree with each
other; what differs is the direction between normal and huge images, and between the huge image and the gradient
thumbnail in the panel's «Fill» tab, which is drawn unflipped (:49797-49803). The same holds for anything vertical in
a gradient: the angle's sign, the vertical offset set by dragging in the thumbnail, the centre of a radial or box
gradient.

**Run TF.22:** selection 100,60-300,260, linear gradient `000000` to `FFFFFF`, angle 90. Brightness down the middle
column at seven rows, normal image: 13, 51, 90, 128, 166, 204, 243 in the preview and the same within 1 after Apply.
The same image in huge-image mode: 240, 203, 164, 126, 87, 50, 11 in the preview and after Apply. **TF.25** (control):
zoomed in with the selection past the window's bottom, the huge preview still matched its Apply.

**Fix direction:** flip the gradient before the huge Apply and drop the preview's flip. Decision 3.

**Status: fixed in `b326099`**, on Marius's answer to decision 3: the normal image's direction, the gradient's rows handed
over bottom row first. Once the gradient's bits are locked, the huge Apply passes `FillSelectArea` the last row's
address and the stride negated (:22418-22426). The DLL reaches the gradient's rows through signed offsets on both its
paths (`cpp:`1042, and the stretching tables of `cpp:`1035, which the samplers add to the row's address at `cpp:`835
and 898), so it reads the bottom
row first, the order FreeImage stores rows in. No pass over the gradient and no copy of it are added, which a GDI+ flip,
the other option, would cost on a gradient of up to 536 megapixels (GDI+'s cap). The huge preview's flip at :19034 is
gone. A normal image, a huge one, their previews and the panel's thumbnail now run the same way.

Runs at `c67b8b1`, before the fix: TF.22 and TF.25 as written (log `H-testTFj`), and FY.6 (log `H-testFYc`): a linear
gradient at angle 30 and a radial one whose centre is moved down by 0.3 of the selection's height (`clrGradientOffY`),
brightness at nine points of the selection 100,60-300,260. On the normal image the three rows of points read 6, 83, 161
/ 51, 127, 205 / 96, 172, 250 from the top; on the huge image 94, 171, 249 / 50, 127, 205 / 5, 82, 160, in the preview
and after Apply; the radial gradient's white top row came out at the bottom. With the fix (logs `C2-*`, `N-*`): TF.22's
huge preview and Apply read 13 to 243 from the top, as on the normal image; TF.25, zoomed in with the selection past the
window's bottom, reads 6 to 159 in the preview and after Apply; at FY.6's nine points the huge image reads the normal
image's values for both gradients. TF.14, TF.15 and TF.26, at angle 0, are unchanged.

Those runs reached only the DLL's direct path, each gradient being the size of its box. FY.8 took the stretching path,
which a gradient capped below its box's size takes, through two kit builds that make the huge Apply's gradient at half
size: the committed text with that change (log `J7b-testFYd`), and the same with a GDI+ flip and a positive stride in
place of the stride (log `J7a-testFYd`). The two logs are the same line for line. For a linear gradient at 90 and at
30, the radial one and an inverted fill, which stretches the gradient over the whole image, the huge Apply ran the
normal image's way, within 2 levels at every point.

## 8. Paste / transform: with an alpha mask, flips do not reach the preview

**Checked:** run TF.11 (transform), TF.33 (paste in place).

With an alpha mask on and no blend mode, the object is masked right after it is flipped and turned (:16111-16132).
The masker keeps its last result under a key the caller builds (:16124):

```
thisIDu := "a" previewMode PasteInPlaceBlurAmount PasteInPlaceToolMode PasteInPlaceOrientation VPselRotation getAlphaMaskIDu() opacityExtra PasteInPlaceOpacity
```

The flips, the skew and «Soft edges» change the object and are not in it; the masker adds only the bitmap's size
(:15863). A flip keeps the size, so the masker returns the masked object from before the flip, and the panel's own
cache then keeps that until another option changes. Apply does not use the cache (:15919-15920) and flips.

**Run TF.11:** the transform tool on the photo's upper-left part, whose red block is on the left. Without a mask,
«Flip horizontally» moved the red from image columns 2-157 to 81-239 in the preview. With a «Linear gradient» mask on,
ticking the box left the red at 2-157; Apply wrote it at 80-238. **TF.33:** «Paste in place» of a second photo with
the mask on: the red stayed at columns 0-159 in the preview after the flip; Apply wrote it at 320-478.

**Fix direction:** add `PasteInPlaceOrientFlipX`, `PasteInPlaceOrientFlipY`, `shearImgX`, `shearImgY` and
`PasteInPlaceBlurEdgesSoft` to the key.

**Status: fixed in `9d40e78`**, on Marius's answer: the report's five inputs and a sixth. The runs below found that the key
also lacked «Reveal initial rect» (`PasteInPlaceRevealOriginal`, toggled from the menus by
`toggleRevealRectPasteInPlace()` :50004), which decides whether the transformed object is carved to the selection's
shape (:14507) and how it is turned (:14425). A flip, «Soft edges», «Reveal initial rect» and a skew of the other sign
keep the object's size, the one thing the masker adds to the key. The key at :16124 now holds
`PasteInPlaceOrientFlipX`, `PasteInPlaceOrientFlipY`, `shearImgX`, `shearImgY`, `PasteInPlaceBlurEdgesSoft` and
`PasteInPlaceRevealOriginal`, the inputs of the blurrator and the rotator it lacked. The colour sliders act after the
mask and stay out of it, so moving them masks nothing again.

Runs at `c67b8b1`, before the fix: TF.11 and TF.33 as written (logs `H-testTFg`, `H-testTFk`), and three more with the
linear gradient mask and no blend mode (log `H-testFYa`), each against the same case with no mask, where the preview
followed the change. FY.1, an elliptical selection transformed and «Reveal initial rect» ticked: the box's corners
stayed empty in the preview and were filled after Apply. FY.2, the skew turned from +0.5 to -0.5: the preview kept the
+0.5 shape at four corner points. FY.3, «Flip vertically»: the red block stayed at image rows 0-104 in the preview and
Apply wrote it at 54-158; and «Soft edges» ticked with «Image blur» at 5 (the box is enabled from 2): the edge stayed
hard in the preview. With the fix (logs `C3-*`, `N-*`): the preview flips the red block to image columns 81-239 in
TF.11 and 321-479 in TF.33, where Apply writes it (80-238, 320-478), and in FY.1 to FY.3 the preview shows what Apply
writes at every point: the corners at the mask's alpha over the image beneath, the -0.5 shape, rows 54-158 and the soft
edge. TF.36 (finding 17), which flips a transformed object masked by its own unflipped copy, now shows the flipped blue
block in the preview where Apply writes it; finding 17 itself, the mask not following the flip, is unchanged.

## 9. Paste / transform on an image with alpha: the opacity counts twice in the preview

**Checked:** run TF.12, TF.21, TF.34.

With a blend mode on, the object is blended into a copy of the background, and the opacity slider is part of that
blend (:16244-16245). On an image that has an alpha channel the preview then draws the background and, over it, the
blended copy with the opacity once more (:16285-16299):

```
thisOpacity := (PasteInPlaceOpacity>255) ? 1 : PasteInPlaceOpacity/255
r1 := trGdip_DrawImage(A_ThisFunc, G2, thisBMP, imgSelPx, imgSelPy,,,,,,, thisOpacity)
```

Apply, and the preview on an image without alpha, draw the blended copy at full opacity (:16307-16309). So at 50% the
preview shows a quarter of the effect.

**Run TF.21:** an image with alpha, a red block transformed over a white area, «Multiply», opacity 128, no mask: the
preview showed `255,191,191`, Apply wrote `255,127,127`. With «No blend mode» the two agreed. **TF.12**, the same with
a gradient mask on, which lightens the result: on the image with alpha `255,223,223` in the preview and `255,190,190`
after Apply; on the photo without alpha `255,191,191` and `255,190,190`. **TF.34:** «Paste in place» on the image with alpha, «Multiply», opacity 128:
a black area of the pasted photo was `191,191,191` in the preview and `127,127,127` after Apply.

**Fix direction:** draw `thisBMP` at full opacity in that branch when a blend mode is on.

**Status: fixed in `8e17c11`.** In that branch the blended copy is drawn at full opacity when a blend mode is on (:16298),
as the other branch draws it (:16307-16309).

Runs at `c67b8b1`, before the fix: TF.12, TF.21 and TF.34 as written (logs `H-testTFg`, `H-testTFj`, `H-testTFk`), and
FY.5 (log `H-testFYb`): the alpha image's red block transformed over the image's half-transparent green block (alpha
128) and over white, «Multiply», opacity 128, with the backdrop of transparency set to plain white
(`UserVPalphaBgrStyle` 3), so that the preview can be compared with an image pixel drawn over white. Over the
half-transparent block the preview showed `111,191,79`, and Apply wrote `73,108,0` at alpha 223, `96,126,32` over white,
which the viewport showed; over white `255,191,191` and `255,127,127`. With the fix (logs `C4-*`, `N-*`): TF.12's
preview reads `255,191,191` for Apply's `255,190,190` on the image with alpha, TF.21's and TF.34's previews equal their
Apply (`255,127,127`, `127,127,127`), and FY.5's preview reads `95,127,31` over the half-transparent block and
`255,127,127` over white. With «No blend mode» (TF.21.2, FY.5.2) nothing changed.

## 10. Paste / transform: «Auto-expand canvas» ignores a turned object when the live preview is off

**Checked:** run TF.39.

Before Apply expands the canvas it works out where the object will land (`testAllowOutsidePasteInPlace()` :14178).
For a turned object it needs the turned size, and it takes the fact that the object is turned from the last preview
(:14187, :14195):

```
If (VPselRotation>0 && prevPasteInPlaceVPcoords[5]=1 && !viewportQPVimage.imgHandle)
```

`prevPasteInPlaceVPcoords` is written only by the preview (:16184), and the preview returns before that when the live
preview is off (:16028). With the «Live preview» button off, the array holds what the last drawn preview left, usually
«not turned»: the object's unturned size is used, the canvas is not expanded, or not enough, and the turned object's
corners are cut at the image's edge.

**Run TF.39:** the transform tool on a 160×100 area near the photo's lower-right corner, «Original image size»,
«Auto-expand canvas» ticked, the object turned by 45°. With the live preview on, Apply grew the image from 480×320 to
484×384. With the live preview switched off before the turn, the image stayed 480×320.

**Fix direction:** decide from `VPselRotation` and the skew, which are known without a preview.

**Status: fixed in `ee1d6c8`**, on Marius's answer: the size the Apply's rotator gives the object, and
`prevPasteInPlaceVPcoords` removed. The runs below found the canvas too small with the live preview on as well: the
turn was sized by `Gdip_GetRotatedDimensions()` alone (:14187-14193), so a skew never expanded the canvas. Whenever the
object is turned or skewed on a normal image, `testAllowOutsidePasteInPlace()` now sizes it with
`determineSizeRotateSkew()` (:14297), the function `RotateAndSkewBitmap()` sizes the turned bitmap with (:14335), given
what the rotator gives it (:14425): the turn, the skew, the ellipse of a transformed elliptical selection and «Reveal
initial rect». `prevPasteInPlaceVPcoords`, which the preview wrote for this test alone (:16184), is gone with its
declaration (:213) and a commented tooltip (:14203). For a turned elliptical selection the canvas now takes the
ellipse's own bounds, as the object has them; the old code took a turned rectangle's even with the live preview on,
since the transform panel zeroes `EllipseSelectMode` when it opens (:50300) and the ellipse branch at :14189 never ran
there.

Runs at `c67b8b1`, before the fix: TF.39 as written (log `H-testTFn`), and FY.4 (log `H-testFYb`), TF.39's case with a
skew. Skewed by 1.0, the image stayed 480×320 with the live preview on and off, and the object was cut at the image's
right edge; turned by 30° and skewed by 0.5, it grew to 489×367 with the live preview on and stayed 480×320 with it
off. With the fix (logs `N-*`, the fifth commit's text): TF.39 grows to 484×384 with the live preview off, as with it
on; FY.4 grows to 560×320 for the skew and to 485×367 for the turn and the skew, with the live preview on and off; 485 is
the width the rotator gives that object, where the turn alone gave 489. FY.9 (logs `H-testFYe`, `N-testFYe`), TF.39's
area as an ellipse turned by 45°: at `c67b8b1` the canvas grew to 484×384 with the live preview on, where the object
reached row 343 (351 with «Reveal initial rect»), and stayed 480×320 with it off, the object cut at row 319; with the
fix it grows to 480×352 in all four cases, the size of the object's bitmap, which holds the object whole (rows 343 and
351).

## 11. Paste / transform, «Original image size»: a skewed object is squeezed in the preview

**Checked:** run TF.30.

With «Original image size» Apply draws the object at the size of the bitmap it ends with, after turn and skew
(:16410-16411). The preview works its size out again from the untouched object, counts a turn (:16427-16433) and
leaves the skew out, then draws the skewed bitmap into that smaller box (:16323). The skew is set by a drag in the
viewport (:10519-10521).

**Run TF.30:** the transform tool on the photo's 240×160 upper-left part, «Original image size». Unskewed, the red
block measured 160×106 in the preview. With a horizontal skew of 0.5 the preview's red still measured 160×106 (with
fewer red samples); Apply wrote it 212×106.

**Fix direction:** in the preview take the skewed and turned bitmap's own size times its scale, as Apply does.

**Status: fixed in `61711b6`**, on Marius's answer: the size Apply's rotator gives the object. With «Original image size»
the preview now sizes a turned or skewed object with `determineSizeRotateSkew()` (:14297), the function
`RotateAndSkewBitmap()` sizes the turned bitmap with, given what the rotator gives it (:14425): the turn, the skew, the
ellipse of a transformed elliptical selection and «Reveal initial rect», as finding 10's fix does for «Auto-expand
canvas». The runs below found more than the skew: the turn was counted alone, and its ellipse branch tested
`EllipseSelectMode`, which the transform panel zeroes when it opens (:50300), so a turned elliptical object was sized as
a turned rectangle and drawn too large; with the «Centre point» anchor a skewed object was placed from the squeezed
size. A block at the top of `PasteInPlaceCalcObjSize()` that worked the same turned size out into variables nothing read
(:16396-16406) is gone.

Runs at `dfc1215`, before the fix: TF.30 as written (the fourth kit's log `N-testTFk` of that text), and FZ.1 (log
`H-testFZa`): the transform tool on the photo's 200×130 upper-left part, moved over white to 170,40, «Original image
size», the red counted right of column 160, where the image's own red block does not reach. The preview's red box
against Apply's: unchanged, 157×107 and 159×106; turned by 30°, 190×169 and 190×170; skewed by 0.5 along X, 160×107 and
212×106, by 0.4 along Y, 157×105 and 159×170; «90°» and skewed by 0.5, 103×158 and 185×159; with the «Centre point»
anchor and that skew, 157×105 from column 232 and 212×106 from column 198; the elliptical selection 10,10-150,100 turned
by 30°, 145×131 and 129×104, skewed by 0.5, 123×88 and 147×88. With the fix (logs `C1-testFZa`, `N-*`): 212×107,
157×168, 185×158, 208×105 from column 200, 128×104 and 145×88, each edge within 2 px of Apply's; TF.30's preview reads
212×106, as Apply. The blend modes resize the object to the same box (:16215, and :16288 on an image with alpha), so
they had the squeeze too: skewed by 0.5 with «Multiply» (FZ.1p, log `H-testFZi`), 160×107 against 212×106, and on the
image with alpha (FZ.1q) 158×105; with the fix 212×107 and 208×105. The «90°» ellipse turned by 30° (FZ.1j) agrees
since finding 28's fix.

## 12. Fill: with an alpha mask, the preview ignores «Roundness»

**Checked:** run TF.40 («Roundness»), TF.53 («New random seed»); read for the other options.

The same kind of key as in finding 8, in the fill's preview (:19505). It holds the colours, the gradient, the blend
mode, the selection and the shape's number, but not what shapes the shape: `FillAreaRectRoundness`,
`FillAreaEllipseSection`, `FillAreaCurveTension`, the points of a custom shape; nor the pattern
(`FillAreaWelcomePattern`), the gradient's centre (`clrGradientCoffX`, `clrGradientCoffY`), or the pattern's seed:
«New random seed» clears the gradient's cache only (:47580-47581). With a mask on, the preview keeps the old shape
until another option changes. Apply does not use the cache.

**Run TF.40:** «Rounded rectangle», solid `00FF00`, «Linear gradient» mask. At «Roundness» 4 a point near the
selection's corner was filled in the preview (`0,201,0`). At 98 it was still `0,201,0`; Apply left that point white.
Without the mask the preview followed: the point was empty at 98. **Run TF.53:** a «Random squares» pattern fill:
without a mask «New random seed» changed the preview (a hash of its colours over the selection went from 1036876574 to
1147683466); with the mask on the hash was 1922700245 before and after.

**Fix direction:** add those variables to the key (and a counter the seed button bumps).

**Status: fixed in `881c904`**, on Marius's answer. The key (:19505) now also holds `FillAreaRectRoundness`,
`FillAreaEllipseSection`, `FillAreaCurveTension`, `rotateSelBoundsKeepRatio`, `FillAreaWelcomePattern`,
`clrGradientCoffX`, `clrGradientCoffY` and `FillAreaBlurAmount`, whose sign the key's absolute amount lost: an «Object
blur» of 8 and one of −8 gave the same key. «New random seed» changes a seed kept inside `coredrawWelcomeImg()`, which no
key sees, so it now drops the masker's kept result as it drops the gradient's (:47580-47581); no counter was added. The
finding was wrong about the points of a custom shape: they cannot change while the panel is open, since «Edit vector
shape» closes the panel first and `CloseWindow()` drops the masker's kept result (:103119), and the shape's flips act
only with `EllipseSelectMode` 2, which the panel zeroes; `closedLineCustomShape` and the Bézier flag follow
`FillAreaClosedPath` and `FillAreaCurveTension` in the panel's handler.

Runs at `dfc1215`, before the fix: TF.40 and TF.53 as written (the fourth kit's logs `N-testTFn`, `N-testTFs` of that
text), and FZ.2 (log `H-testFZb`): a white image, selection 100,60-300,200, solid `00FF00`, «Linear gradient» mask
(A 200, B 255); for each option a signature of the preview's colours over the selection before the change, after it,
and after the masker's kept result was dropped by hand. With the mask on, «Roundness» 4 to 98, the ellipse's section
1440 to 700, «Vector path type» from «Polygonal» to «Curve» on a five-point custom shape, «Keep aspect ratio on rotation»
on a selection turned by 30°, «Object blur» 8 to −8, the pattern list and «New random seed» left the signature as it was
and the reset changed it; the opacity, which the key held, changed it at once. Without the mask every change showed.
With the fix (logs `C3-testFZb`, `N-*`) each change shows at once and the reset changes nothing; TF.40's corner point is
empty at «Roundness» 98, as after Apply, and TF.53's «New random seed» changes the masked preview. Wine draws the radial
gradient flat (FZ.2j: the gradient's bitmap the same with its centre moved), so the centre, which the gradient's own key
already held, is read, not run.

## 13. Insert text: the greyed «Border blur» slider sets every line's padding

**Checked:** run TF.5, TF.8.

Each text line is rendered with a padding around it, where the border and the blur can spread. Both renderers take it
from the larger of the two blur sliders (:13324-13325, :13695-13696):

```
thisBlurAmount := (TextInAreaDoBlurs=1) ? max(TextInAreaBlurAmount, TextInAreaBlurBorderAmount) // 2 : 0
obs := borderSize := (TextInAreaBorderOut>1) ? TextInAreaBorderSize//2 + thisBlurAmount : thisBlurAmount
```

With «No border» the «Border blur» slider is greyed (:60117) and its value still counts. The padding widens each
line's background, moves the lines apart or together, and narrows the width the text wraps at.

**Run TF.8:** with «No border» and «Apply blur effect» ticked, the «Border blur» slider's enabled flag was 0 once the
«Colours» tab was shown. **TF.5:** two lines at font size 40 with a per-line background, «Text blur» 2: with the greyed
slider at 1 the text's box was 157×109 after Apply (158×110 in the preview); with it at 200 the box was 355×279
(356×278).

**Fix direction:** use `TextInAreaBlurBorderAmount` only when `TextInAreaBorderOut>1`.

**Status: fixed in `5918974`**, after finding 14's fix, on Marius's answer to decision 5 for this slider: the code stops
reading it. In both renderers (:13324, :13695) the padding now takes «Text blur» without a border, «Border blur» for a
border drawn alone (which since finding 14's fix «Border blur» alone blurs), and the larger of the two otherwise: each
slider counts where it acts, which is where it is enabled. «Text margins» replace the padding as before (small thing c).

Runs at `dfc1215`, before the fix: TF.5 and TF.8 as written (logs `H-testTFc`, `H-testTFe`), and FZ.3 (log
`H-testFZc`): two lines of «MMMM» at font size 40, text, background and border all `00FF00`, «Apply blur effect» on.
With «No border», «Text blur» 2 and «Border blur» 1 or 200, the padding was 1 or 100 and the text's box 157×109 or
355×279 after Apply. With a «Centred» border of 4 px it was 3 or 102 and 161×117 or 359×279: there «Border blur» acts.
With «Draw only the border», «Text blur» 60 and «Border blur» 5, it was 32 and 219×233. With the fix (logs `C5-*`,
`N-*`): 1 and 157×109 at «Border blur» 200 as well, so TF.5's two boxes are the same; 3 and 102 with the «Centred»
border, as before; 4 and 163×121 for the border drawn alone, and 32 with «Border blur» 60.

## 14. Insert text, «Draw only the border»: another slider blurs the border on huge images

**Checked:** run TF.20 (which amount each renderer uses, logged by lines the kit adds); the pixels are read: under
Wine a blurred text bitmap is drawn without its soft edge.

With «Draw only the border» the normal renderer picks the border's bitmap as the line's bitmap (:13461) and blurs it
with the «Text blur» amount (:13484-13485); the block that uses «Border blur» is skipped in this mode (:13546). The
huge renderer blurs the border's bitmap with «Border blur» (:13769-13770). Both sliders are enabled. On a huge image
the preview is drawn by the normal renderer, so the preview and Apply use different sliders. With «Unified block» as
well, the normal renderer blurs the finished block, which then holds only borders, with «Text blur» (:13642-13643;
read).

**Run TF.20:** «Centred» border, «Draw only the border», «Text blur» 40, «Border blur» 5. Normal image: the border's
bitmap was blurred by 40 at Apply (by 26, the reduced value, in the preview). Huge image: by 26 in the preview, by 5
at Apply.

**Fix direction:** decision 4: which slider governs a border drawn alone.

**Status: fixed in `95fb3c2`**, on Marius's answer to decision 4: «Border blur», as on huge images. With «Draw only the
border» the normal renderer, which draws every preview, now blurs the line's bitmap, the border, with «Border blur»
(:13382), and so the finished block with «Unified block» (:13642-13643); the huge renderer did already (:13769-13770).
«Text blur» is greyed in that mode (:60118), as the text colour already is: it acts on nothing there.

Runs at `dfc1215`, before the fix: TF.20 as written (the fourth kit's log `N-testTFi` of that text), and FZ.4 (log
`H-testFZd`): a «Centred» border of 6 px, «Draw only the border», «Draw background» and «Unified block», «Text blur» 40,
«Border blur» 5. On the normal image the finished block was blurred by 40 at Apply (31 in the preview); on the huge image
the border by 5 at Apply; both sliders were enabled. With the fix (logs `C4-*`, `N-*`): TF.20's border and FZ.4's block
are blurred by 5 at Apply (3 and 4 in the preview, the reduced value), as on the huge image, and «Text blur» is greyed.
Under Wine a blurred text bitmap draws without its soft edge, so the amounts come from the kit's log lines.

## 15. Transform: the greyed «Soft edges» box still softens the edge

**Checked:** run TF.24.

«Soft edges» is enabled only while «Image blur» is above 1 (:49571-49572). The transform tool cuts its object to the
shape of the selection it came from, for an elliptical, turned or hollow selection also without any blur (:16101),
and softens that cut whenever the box is ticked (:14530-14531):

```
thisAmount := (PasteInPlaceBlurEdgesSoft=1) ? thisAmount//4 + 4 : 0
```

With «Image blur» at 0 that is 4, and it also moves the cut inwards.

**Run TF.24:** an ellipse inside the photo's red block, transformed over a white area, «Image blur» 0. The box was
disabled in both runs. Saved unticked: the ellipse's edge was hard after Apply (along one row, white at column 196
and pure red at 200). Saved ticked: the edge ran white, `255,245,245`, `255,143,143`, `255,41,41`, red from column
200 to 208, and the solid red area in the preview shrank from 139×87 to 129×78.

**Fix direction:** soften only when `PasteInPlaceBlurAmount>1`, or leave the box enabled for the transform tool.
Decision 5.

**Status: fixed in `47b75bb`**, on Marius's answer to decision 5 for this box: the code follows the box. The cut softens
only while «Image blur» is above 1 (:14530-14531), its amount and its inward shift alike. The runs below found the box
enabled where nothing reads it: in «Paste in place», where only the transform tool's cut reads it, it is greyed now
(:49571); with «Reveal initial rect», which skips the cut, it stays enabled and does nothing, as before.

Runs at `dfc1215`, before the fix: TF.24 as written (the fourth kit's log `N-testTFj` of that text), and FZ.5 (log
`H-testFZe`): at «Image blur» 1, the box greyed and ticked, the ellipse's edge was softened by 4 after Apply, as in TF.24;
a rectangle at «Image blur» 10, the box enabled, by 6 when ticked; with «Reveal initial rect», and in «Paste in place» of
photo-b.png at «Image blur» 10, the box enabled, ticked and unticked gave the same preview and the same image; on a huge
image the box is greyed and no cut is made. With the fix (logs `N-*`, the sixth commit's text): TF.24's and FZ.5's greyed
boxes leave the edge hard, the pure red 139×87 in the preview as with the box unticked; the enabled box at «Image blur»
10 softens as before; in «Paste in place» the box is greyed.

## 16. Paste / transform: the greyed «Glass effect» list still applies

**Checked:** run TF.28 (greyed and applied); read for «Replace».

The list is enabled while the blend list is not on «No blend mode» (:49606-49607). The code decides by the blend mode
it will really use (:16031, :16213-16217), and on an image with alpha «No blend mode» with «Protect alpha channel»
is blended as «Clip to alpha» (`protectAlphaBlendMode()` :15275). The glass blur then runs with the list greyed. In
the other direction, «Replace» leaves the list enabled and the code excludes it (:16213).

**Run TF.28:** an image with alpha, «No blend mode», the glass list saved as «Strong»; the list was disabled. With
«Protect alpha channel» ticked the list stayed disabled, and the preview blurred the background by 171 and Apply by
180, the «Strong» value, blending as mode 24.

**Fix direction:** enable the list by the same test the code uses. Decision 5.

**Status: fixed in `8967997`**, on Marius's answer to decision 5 for this list: the list follows the code, enabled where
the glass acts and greyed where it does not. The test is the blend mode the code uses (`protectAlphaBlendMode()`,
:15275): above «No blend mode», not «Replace», on a normal image (:49606). «No blend mode» with «Protect alpha channel»
on an image with alpha enables the list, and «Replace» greys it. The code that blurs is unchanged.

Runs at `20e46ee`, before the fix: TF.28 as written (log `H-testTFj`), and FW.1 (logs `H-testFWa`, `H-testFWg`): under
«Replace» on the photo the list was enabled and the glass never ran, in the preview or at Apply; with «Protect alpha
channel» ticked on the photo, which has no alpha, the list was greyed and no glass ran; «Clip to alpha» chosen on the
image with alpha enabled the list and blurred by 171 and 180. With the fix (logs `C1-*`, `N-*`): the list is greyed
under «Replace» and enabled in TF.28 once the box is ticked; the glass blurs as before in every case.

## 17. Paste / transform: a mask taken from the «Transformed object» does not follow it

**Checked:** run TF.41 (flip), TF.52 (the «90°» orientation); read for a free turn.

The mask type «Image bitmap» can take its bitmap from the «Transformed object». It is read from the object as it was
before the panel's changes (:15651-15652), stretched to the size of the object after them, and applied to the
flipped and turned object (:16111-16132). The mask is not flipped or turned with it. The mask's own «Angle» slider
turns it, but there is nothing for a flip or for the 90° orientations, and a 90° turn stretches the mask across the
swapped sides.

**Run TF.41:** the photo's lower-right part (white with a blue block on the right), masked by its own red channel,
which hides the blue block. Unflipped: no blue in the preview, none after Apply. With «Flip horizontally» saved before
the panel opened: the left half of the blue block was drawn (image columns 2-78 in the preview, blue at 40,250 after
Apply) and the object's white area on the other side was hidden instead. **Run TF.52:** the same object with the
«90°» orientation and «Fill selection area entirely»: unturned, no blue in the preview or after Apply; turned, blue
was drawn at image columns 2-78 in the preview and 0-80 after Apply.

**Fix direction:** give the mask the object's flips and orientation when its source is the object. Decision 6.

**Status: fixed in `cb13241`**, on Marius's answer to decision 6: the mask follows all of the object's geometry. The
steps that orient, flip, turn and skew the object moved out of `realtimePasteInPlaceRotator()` (:14403-14452) into a new
function, `orientRotateSkewPasteObject()`, which the rotator calls on the object and `generateAlphaMaskBitmap()` on the
mask's source when that is the «Transformed object» (:15685). At the Apply of «Paste in place» that function first flips
the source as the viewport is flipped, as Apply does to the object (:16050-16051); the preview's copy of the object is
flipped so when the panel opens (:50273). The mask's own «Angle» still turns it on top. Both of the mask's caches now
hold the orientation, the flips, the skew, the ellipse mode, the tool mode and «Reveal initial rect» in their keys
(:15664, :14553); the turn was there already. The mask view, «Rasterize alpha mask» and the start of mask painting build
the mask the same way and follow too. When one of those settings changes, the preview turns the mask's source once more.
The rotator's unused scale factor (:14407-14409) was left out of the move.

Runs at `20e46ee`, before the fix: TF.41 and TF.52 as written (logs `H-testTFn`, `H-testTFs`), and FW.2 (logs
`H-testFWb`, `H-testFWg`, `H-testFWh`). The photo's lower-right quarter, masked by its own red channel, which hides its
blue block, and moved to 0,120-240,280, showed blue in the preview when turned by 30° (13×32) or by 90° (34×103),
flipped vertically (158×53), at «180°» (158×105) and flipped under «Multiply» (78×103), and after Apply within 2 px of
those; «Paste in place» of photo-b.png, flipped, showed 78×51. A skew of 0.5 showed no blue, but the mask hid white that
the object shows: 2259 white samples in the preview against 2620 with no mask (turned by 30°, 1215 against 1777;
flipped, 2714 against 4739; unchanged, 4739 both). In a view mirrored by the viewport's own flip, «Paste in place»
showed no blue in the preview and 79×52 after Apply. With the fix (logs `C2-*`, `N-*`): no blue in any of these cases,
in the preview or after Apply, TF.41 and TF.52 included, and the masked object shows as much white as the unmasked one
(skewed, 2620 both; flipped, 4739 both; turned by 30°, 1775 against 1777, at the turned edges).

## 18. Fill: «Apply colour adjustments» is offered where it does nothing

**Checked:** run TF.27.

The box is enabled, and the blend list's label becomes «Blending mode + FX», for a glass effect, for any fill mode
other than a solid colour, or for a blend mode other than «None», «Replace» and «Behind» (:58330, :58347). On a normal image the
adjustments are applied in two places only: to the gradient, pattern or texture (:19390-19391, :19581-19582) and to
the blurred background of the glass effect (:19432-19433, :19627-19632). A solid colour with a blend mode and no
glass passes neither. On a huge image the same settings do adjust the result (:22494), which is probably where the
panel's rule comes from.

**Run TF.27:** normal image, solid colour, «Multiply», no glass, the box ticked, brightness 100: the box was enabled
and the label read «Blending mode + FX», and `applyPersonalizedColorsBMP()` was not called once, neither for the
preview nor for Apply. With a linear gradient it was called for both.

**Fix direction:** decision 7: adjust the blended result on normal images too, or enable the box only where it acts.

**Status: fixed in `baee69c`**, on Marius's answer to decision 7: the box is greyed where nothing is adjusted, and the
blend list's label drops «+ FX» with it (:58330, :58347); the sliders of «Adjust colours» follow the box, as before. On
a normal image it is enabled for a gradient, a pattern or a texture, which are adjusted before the blend, and for a
glass effect whose list is enabled; on a huge image for the blend modes «Darken» to «Inverted difference», whose result
is adjusted (:19096, :22494), unless «Erase background behind the object» or «Fill behind» is ticked. A glass effect
under an opaque colour and «No blend mode» still enables it, though the glass itself shows nothing there.

Runs at `20e46ee`, before the fix: TF.27 as written (log `H-testTFj`), and FW.3 (log `H-testFWc`). The box was enabled
and nothing was adjusted (on a normal image no call of `applyPersonalizedColorsBMP()`; on a huge image the same pixels
with the box ticked and unticked) in four more places: on a normal image with a saved glass greyed by «Erase background»
or by «Replace», and with «Clip to alpha» on the image with alpha; on a huge image with a linear gradient and no blend
mode (64, 128, 192 in the preview and 64, 128, 191 after Apply, either way) and with «Clip to alpha» (128 either way).
«Multiply» on a huge image, the control, turned 128 into 228. The panel sets the glass to «No glass effect» on huge
images, so a saved glass does not reach them. With the fix (logs `C3-testFWc`, `N-*`): the box is greyed and the label
reads «Blending mode» in those four cases and for TF.27's solid colour; it stays enabled for TF.27's gradient and for
«Multiply» on the huge image; no pixel changed.

## 19. Fill: «No gradient tiling» does nothing for a linear gradient

**Checked:** run TF.23.

The tiling list is shown for every gradient. For a linear one its value reaches GDI+ through
`clampInRange(FillAreaGradientWrapped - 1, 0, 3, 1)` (:19732); with the last argument 1 that function wraps a value
above the range round to the lowest (:79495-79500), so «No gradient tiling» becomes «Tiled gradient». (GDI+ has no
untiled mode for linear brushes.) The radial and box gradients get the value unchanged and do stop. The alpha mask's
linear gradient is built the same way (:15783; read).

**Run TF.23:** linear gradient `000000` to `FFFFFF` at scale 30. Brightness along the gradient at thirteen points,
with «No gradient tiling»: 237, 45, 107, 174, 237, 45, 107, 174, 237, 45, 107, 174, 237 in the preview. With «Tiled
gradient»: the same thirteen values. Apply gave 234, 43, 106, 170, … for both.

**Fix direction:** decision 8: hide the entry for linear gradients, or fill the area beyond the gradient with its
end colours.

**Status: fixed in `952d08c`**, on Marius's answer to decision 8: «No gradient tiling» works. GDI+ has no untiled mode
for linear brushes, so the gradient is drawn as before and a new function, `fillLinearGradientEnds()`, paints its end
colours past both of its ends, in the brush's own turned frame, much as the radial and box gradients show their outer
colour. It does so in the fill on normal and huge images (:19805), in the alpha mask's linear gradient (:15823), which
every tool with alpha masks uses, and in the panels' small gradient previews (:49835). Both tiling lists start on «No
gradient tiling», so a linear gradient that is scaled down, moved or turned now shows its end colours where it showed
repeats. In the texture mode the entry now gives GDI+'s clamp mode (:19786): the texture is drawn once, and the rest of
the shape is left unfilled.

Runs at `20e46ee`, before the fix: TF.23 as written (log `H-testTFj`), and FW.4 (logs `H-testFWd`, `H-testFWf`,
`H-testFWh`): «No gradient tiling» and «Tiled gradient» gave the same colours along a row in the alpha mask's linear
gradient at scale 30, in a fill turned by 30° and on a huge image, in the preview and after Apply; in the texture mode,
with a texture taken across the red block's corner, «No gradient tiling» and «Tiled - flip X/Y» gave the same preview
and the same image. With the fix (logs `C4-*`, `N-*`): along TF.23's row the preview reads 0 five times, then 45, 107,
174, 237, then 255 four times, and Apply 0, then 43, 106, 170, 234, then 255: one ramp with its end colours past it,
where both read the ramp three times. The turned fill, the huge image and the mask's gradient show the same, the band of
the turned one shifting from row 80 to row 160 (the mask's Apply shows its complement under Wine: «What Wine cannot
show»). «Tiled gradient» gives what it gave. In the texture mode «No gradient tiling» draws the texture once, at the
selection's corner, and leaves the rest of the shape unfilled, in the preview and after Apply.

## 20. Fill: «Erase background behind the object» does not show in the preview of an image without alpha

**Checked:** run TF.32.

With the box ticked, the fill replaces the image under the shape, so a half-transparent colour leaves the image
half-transparent there. The preview shows that by drawing a hatch under its result, but only when the image already
has an alpha channel (:19446-19447). On an opaque image there is no hatch; the half-transparent result is drawn over
the image, which shows through, and the preview looks like an ordinary half-transparent fill. Apply erases, and marks
the image as having alpha (:19597-19598). The huge-image preview draws the hatch in every case (:19075-19077).

**Run TF.32:** `00FF00` at opacity 100 over a white area, the box ticked. On the opaque photo the preview layer was a
flat `0,100,0` at six points; on the image with alpha it alternated between `144,244,144` and `10,110,10`, the hatch.
After Apply both images had `0,255,0` at alpha 100 there.

**Fix direction:** draw the hatch whenever «Erase background behind the object» is ticked.

**Status: fixed in `216f5c9`**: the preview draws its hatch under the result whenever the fill replaces the image's
pixels (:19446), which «Erase background behind the object» and the «Replace» blend mode do alike at Apply (:19598,
:19643-19650), as it did on an image with alpha. No question was needed. The finding's last sentence went too far: the
huge-image preview draws the hatch for «Erase background» and on 32-bit images, not for «Replace» on a 24-bit one; and
there the hatch promises an erase that Apply cannot do (finding 29).

Runs at `20e46ee`, before the fix: TF.32 as written (log `H-testTFk`), and FW.5 (log `H-testFWe`): on the opaque photo,
«Replace» chosen in the blend list, «Erase background» with a half-transparent gradient and an inverted fill with «Erase
background» all previewed with no hatch, while Apply left alpha 100 and flagged the image as having alpha; an opaque
colour, the control, previewed and applied opaque. With the fix (logs `C5-*`, `N-*`): the hatch shows through in the
three cases and in TF.32 on the opaque photo, alternating as on the image with alpha; the opaque colour and Apply are
unchanged.

## 21. Huge image: the fill's colour adjustments are previewed at full strength

**Checked:** run TF.26 (one usable point).

After a blended fill on a huge image the colour adjustments are applied to the result with an opacity. The preview
uses the first colour's opacity for a solid colour and 255 for a gradient (:19095-19097); Apply uses, for a gradient,
the larger of the two colours' opacities (:22496).

**Run TF.26:** a gradient with both opacities at 100, «Multiply», brightness 100, over a white area: the preview
showed `255,255,255` at the sampled point and Apply wrote `209,209,209`. The other two points lay on black and were 0
in both.

**Fix direction:** one rule for both; Apply's looks like the intended one.

**Status: fixed in `fac27d6`**, on Marius's answer: the preview takes Apply's rule, the colour's opacity for a solid
colour and the larger of the two colours' opacities for a gradient (:19095; Apply's :22496 is unchanged).

Runs at `2dc3745`, before the fix: TF.26 as written (the sixth kit's log `N-testTFj`, the same text), and FV.1 (log
`H-testFVa`) on a white image, where every point is usable. With opacities 100 and 200 the preview showed 255 at three
points along the gradient where Apply wrote 235, 244 and 252; with 200 and 100 it showed 135, 255 and 255 where Apply
wrote 122, 233 and 250. A solid colour at 100 gave 194 in both, and without the colour adjustments the preview and Apply
agreed at every point. With the fix (logs `C21-testFVa`, `N-testFVa`): the preview shows what Apply writes at every
point, in both orders, which also shows that Apply takes the larger opacity; the solid colour and the runs without
adjustments are unchanged.

## 22. Fill: «Object blur» at 1 empties the preview

**Checked:** run TF.31.

A negative «Object blur» fills around the shape instead of inside it. The preview decides the side twice, with two
different thresholds: `ainvertus := (FillAreaBlurAmount>1) ? 1 : 0` when it cuts the colour layer (:19331, :19361) and
`FillAreaBlurAmount>0` when it cuts the blended result (:19456). At exactly 1 the first cut takes the negative side
and the second the positive one, and nothing is left. Apply tests `FillAreaBlurAmount<0` (:19613).

**Run TF.31:** solid `00FF00`. At 2 the preview and Apply both showed the fill. At 1 the preview showed the image
unchanged at two points inside the selection; Apply filled them. (At -1 the preview was empty inside, as a negative
value means; Apply could not be judged under Wine, which leaves `Gdip_BitmapApplyInvert()` without effect.)

**Fix direction:** `FillAreaBlurAmount>0` at :19331.

**Status: fixed in `753fdd6`**: the cut of the colour layer tests `FillAreaBlurAmount>0` (:19331), as the cut of the
blended result and Apply do.

Runs at `2dc3745`, before the fix: TF.31 as written (the sixth kit's log `N-testTFk`), and FV.2 (log `H-testFVb`), which
widened the finding: with «Invert selection area» ticked, «Object blur» 1 filled the inside of the shape in the
preview, the part the inverted selection leaves out, while Apply filled the outside; with «Multiply» the preview at 1
was empty inside, as with no blend mode. With the fix (logs `C22-testFVb`, `C2-testFVb`, `N-testFVb`): at 1 the
preview fills the side Apply fills, in all three cases; at 2, 0 and -1 the lines are those of `2dc3745`.

## 23. Fill: an inverted fill switches «Auto-expand canvas» off for the three tools

**Checked:** run TF.48.

The canvas cannot expand for an inverted selection, so the panel greys «Auto-expand canvas» (:58344) and Apply sets
its variable to 0 (:58550-58551, again at :18325-18326). The variable is the saved setting itself, shared by the
fill, text and paste panels, and the fill's settings writer, armed 350 ms earlier (:58464), saves it while it is 0.
The box in the panel stays ticked.

**Run TF.48:** «Auto-expand canvas» saved as 1, «Invert selection area» ticked. Before Apply: variable 1, registry 1,
the box greyed. After Apply, the panel left open: variable 0, registry 0, the box still showing a tick. «Insert text»
opened next had the option off.

**Fix direction:** use a local copy in the two Apply functions.

## 24. Insert text: «Leet speak» leaves digits unchanged and writes V for W

**Checked:** run TF.19.

The table (:13258) maps letters to digits and digits to letters, and V and W to each other. `applyTextTransform()`
applies the pairs one after another to the whole text (:13267-13268), in the order the table is walked: `!`, the
digits, `?`, then the letters. Each digit becomes its letter and that letter then becomes the digit again; V becomes W
and then every W, the new ones included, becomes V. The same function serves the «Apply case» button and the
rendering.

**Run TF.19:** `VW vw 1234567890 ABEGIOSTZ` became `VV VV 1234567890 483610572`.

The V and W half is in `bug-audit-2026-08-27.md` and the three audits before it, and is still there; the digits are
new.

**Fix direction:** transform character by character in one pass.

**Status: fixed in `d05f8bc`**, on Marius's answer: the table as written, each character looked up once.
`applyTextTransform()` reads the text one character at a time (:13267-13268) and replaces each that has an entry in the
table, letters in either case. The table's digit keys lose their quotes (:13258): a digit read from the text is an
integer key, and a probe under Wine found that a quoted digit key is never found that way. The «Apply case» button and
both renderers call the function.

Runs at `2dc3745`, before the fix: TF.19 (the sixth kit's log `N-testTFi`) and FV.3 (log `H-testFVc`): both alphabets
came out with V where V and W stood, the digits unchanged, and «Apply case» wrote TF.19's result into the box. With the
fix (logs `C24t-testFVc`, `C3-testFVc`, `N-testFVc`): TF.19's string becomes `WV WV IZEASGTB9O 483610572`, «Leet 1337
Speak 2026» becomes «£337 IEET 5P34K ZOZG», `?` and `!` become `¿` and `¡` as before, and other characters stay as they
are; «Apply case» writes the same into the box, and a second «Apply case» gives `VW VW 1234567890 ABEGIOSTZ` back. A text
of 34,000 characters took 16 ms under Wine.

## 25. Fill: «Protect alpha channel» with no blend mode protects nothing

**Checked:** run TF.37.

In insert text, paste in place, the lines and the brushes, the box with «No blend mode» blends as «Clip to alpha» on
an image with alpha (`protectAlphaBlendMode()` :15275, used at :17987 and :16031; `63d9c32` brought text, lines and
brushes in line with the paste). The fill has its own box (`FillAreaCutGlass`, :53304) and passes the blend list's value as it is (:19326, :19564); with «No blend
mode» the DLL ignores the request (`lib/blend-modes.h` :273). So the same two settings clip in the other tools and
fill everything here.

**Run TF.37:** an image with alpha, a solid `0000FF` fill over a block whose alpha is 128, «No blend mode». With the
box unticked and with it ticked the block came out `0,0,255` at alpha 255.

**Fix direction:** decision 9: is the fill meant to follow the other tools?

**Status: fixed in `4c13f73`**, on Marius's answer to decision 9: the fill follows the other tools.
`protectAlphaBlendMode()` (:15275) takes the fill's own box as an optional second argument, and the fill takes its blend
mode from it where it decides the mode: the normal preview (:19326), the normal Apply (:19564), the huge preview
(:19070) and the huge Apply (:22462). As in the paste and the text, `FillSelectedArea()` decides before auto-expanding
the canvas, which flags an opaque image as having alpha, and hands the mode to the Apply. The box's part in the glass's
test (small thing p) is unchanged.

Runs at `2dc3745`, before the fix: TF.37 as written (the sixth kit's log `N-testTFl`), and FV.4 (log `H-testFVd`): with
the box ticked the block was opaque blue in the preview as well, and on a huge image with alpha (32-bit) in the preview
and after Apply. The reference, insert text on TF.59's setup (FV.4r, log `H-testFVf`): with «No blend mode» and the box
ticked its preview showed 8,8,136 at the block, the blue at half alpha over the hatch, and Apply wrote `0,0,255,128`.
With the fix (logs `C25-testFVd`, `C4-testFVd`, `N-testFVd`): the fill gives the reference's 8,8,136 and `0,0,255,128`,
on the normal and on the huge image; with the box unticked, and on the opaque white beside the block, nothing changed.
An opaque photo with the selection past its corner and «Auto-expand canvas» on (FV.4g, logs `H-testFVg`, `C4-testFVg`,
`N-testFVg`) has its new margin filled with the box ticked, as before; a kit-only text that decides after the expand
(`X25-testFVg`) left that margin transparent, `0,0,0,0`, while its preview showed it filled.

## 26. Fill: Apply weighs an «Image bitmap» mask by its source's alpha

**Checked:** run FX.1.4 (the second kit), after the audit, while checking finding 1.

With an alpha mask on, the fill's Apply combines the mask with the shape's own black-and-white mask by a blend
(:19623: «Lighten», or «Multiply» for an inverted fill) and uses the result as the colour layer's alpha. The mask from
`generateAlphaMaskBitmap()` keeps the alpha of its source image, and the DLL's blend weighs the top layer by its alpha
(`lib/blend-modes.h`: over a pixel of alpha 0 the bottom layer stays as it is). So where the source is half transparent
the mask counts by half, and where it is transparent not at all, the shape alone deciding. The preview's masker reads
the mask's value whatever its alpha (`SetBitmapAsAlphaChannel`), so preview and Apply differ. Gradient and shape masks
are opaque and not concerned.

**Run FX.1.4:** the image with alpha, whose green block 200,0-239,39 is half transparent (`0,255,0,128`), the whole
image selected (the «Main image» mask is the whole image fitted to the selection, so it then lies 1:1), a `0000FF` fill,
mask «Image bitmap» from the «Main image», channel «Green», «Invert mask» ticked. The block's green, 255, inverted, hides
the fill: the preview showed no fill there; Apply wrote `0,85,170,191`, the blue at half strength over the block. The
red block, whose green is 0, was filled in both.

A fully transparent pixel reads as black (in FX.1.1 the preview filled a block of transparent white, under «Invert
mask»). With «Invert mask» unticked, the default, black hides the fill in the preview, while Apply, ignoring the mask
there, fills (read: Wine shows the complement in that case).

**Fix direction:** make the mask opaque before the blend.

**Status: fixed in `fb7425d`**, at Marius's request: before the blend the mask takes the alpha of the shape's mask, which
is opaque (`QPV_SetBitmapAsAlphaChannel(alphaMaskGray, maskBitmap, 0, 1, 4)`, the idiom of :20410). With the fix (log
`D6-testFXa`): FX.1.4's Apply leaves the block as it was (`0,255,0,128`), as the preview shows; the red block is filled
as before, and FX.1.1 to FX.1.3 are unchanged.

## 27. Insert text: a change of letter case alone does not reach the preview

**Checked:** run FX.5 (the second kit), after the audit, while fixing finding 4.

The script never sets `StringCaseSense`, so `=` and `!=` compare strings without regard to case. The text preview
keeps its render while `thisState=prevState` (:18169, and `thisState!=prevState` at :18172; since `41369d1` also
`baseState=prevBase`), and the renderer keeps a line's bitmap while `cachedRawTXTbmps[A_Index, 3]=thisTXTid` or
`cachedRawTXTbmps[A_Index, 4]=thisPartialTXTid` (:13428); all of these keys hold the text. Typing «L» over «l» changes
none of them, so the preview keeps the old letters, also when another option renders it again, until the line changes
otherwise. Apply renders anew and writes the new text.

**Run FX.5:** at `7dbf643`, «llllllllll» at font size 40 measured 103×51 in the preview; with the box changed to
«LLLLLLLLLL» the preview still measured 103×51, and again after the text's opacity was set to 254, which renders again;
Apply wrote 259×52.

**Fix direction:** compare those keys with `==`, which respects case.

**Status: fixed in `b32340d`**: the keys are compared with `==`, the inequality written `!(a==b)` as elsewhere in the
script: the preview's tests (:18169, :18172, and `baseState==prevBase` since `41369d1`), the renderer's line key (:13428,
whose second test went with `248d318`) and the masker's key (:15864). The masker's key ends with the text preview's state,
so with an alpha mask the masker gave back its old masked bitmap after the preview had rendered anew. The masker serves
every tool with alpha masks; a key of its that differs only in letter case now renders once more.

Runs at `2dc3745`, before the fix: FX.5 (log `H-testFXe`), line for line as in the audit, and FV.5 (logs `H-testFVe`,
`H2-testFVe`), with a first line that keeps the text box the same size: the second line kept the width of «llll» in the
preview, without an alpha mask and with a «Linear gradient» mask that hides nothing, and a change made within 50 ms of a
render, which the preview answers with its last bitmap and a timer, never rendered: the timer is set only when the key
differs. With the fix (logs `C27-testFVe`, `C27-testFXe`, `N-testFVe`, `N-testFXe`): FX.5's preview measures 259×51 as
soon as the case changes (Apply 259×52), FV.5's second line is as wide as Apply writes it, with the mask too, and the
change within 50 ms shows the old bitmap at once and the new text 800 ms later. A kit-only text with the masker left as
it was (`C27p-testFVe`) kept the old line under the mask until the text's opacity changed.

## 28. Transform: with the «90°» or «270°» orientation, a turned elliptical object loses its ends

**Checked:** run FZ.1j, FZ.1n, FZ.1o (the fifth kit, while confirming finding 11).

For a transformed elliptical selection the rotator crops the turned or skewed bitmap to the bounds
`determineSizeRotateSkew()` gives the object (`realtimePasteInPlaceRotator()` :14434-14452). It measured the object
(:14411) before turning it to its orientation (:14412-14413), so with «90°» or «270°» the crop took the bounds of the
unoriented ellipse, wider and lower than the turned bitmap, and cut the ellipse's two ends off, in the preview and after
Apply alike.

**Run FZ.1n:** the elliptical selection 10,10-150,100 transformed, «90°», turned by 30°, «Original image size»: the
rotator turned the 90×140 object into a 116×146 bitmap and cropped it to 146×117 at -15,14; after Apply the ellipse's
red ran along column 272 from row 60 to row 176, the crop's whole height, and measured 105×116 (FZ.1j), where the turned
ellipse measures 105×129. Skewed by 0.5 instead (FZ.1o, log `H-testFZi`), it measured 112×89, where the skewed ellipse
measures 114×139. «90°» without a turn or skew (FZ.1k) and a turned rectangle (FZ.1l) were whole.

**Status: fixed in `1227065`**, at Marius's request: the rotator measures the object after its orientation and flips
(:14411 moved below :14420), so the crop takes the bounds of the bitmap it turned, as it does without an orientation.
With the fix (logs `C2-*`, `N-*`): the crop is 117×146 at 0,0, and the ellipse measures 105×129 after Apply (red along
column 272 from row 69 to row 182) and 103×129 in the preview; skewed, 114×139 after Apply and 112×137 in the preview.

## 29. Huge image without alpha: «Erase background» and «Replace» preview an erase that Apply cannot do

**Checked:** run FW.5e, FW.5f (found while confirming finding 20).

On a huge image the preview fills a 32-bit copy of the view, which keeps the colour's alpha, and for «Erase background
behind the object» it also draws the hatch under the shape (:19077). A 24-bit image has no alpha channel. Apply turns
«Erase background» into «Replace» (:22461); the DLL's «Replace» writes the colour with its alpha, and a 24-bit image
keeps only the colour, opaque. So the preview of a half-transparent colour shows an erase that Apply does not do: the
converse of finding 20.

**Run FW.5e:** the photo teleported to a 24-bit huge image, `00FF00` at opacity 100, «Erase background» ticked, TF.32's
selection: the preview layer alternated between `145,245,145` and `10,110,10`, the hatch under a half-transparent green;
after Apply the pixels were `0,255,0`, opaque, and the image had no alpha. **Run FW.5f:** «Replace» chosen in the blend
list instead: a flat `0,100,0` on the preview layer, which shows the image through it, and `0,255,0` after Apply. A
32-bit huge image erased as its preview showed (FW.5g: the hatch, then alpha 100).

**Status: fixed in `045c789`**, on Marius's answer: on a huge image that is not 32-bit, «Erase background behind the
object» is greyed (:58360) and the panel unticks it when it opens (:53262-53264), as it does «Fill behind» on huge
images without alpha; «Replace» stays in the list, and its preview makes the replaced colour opaque, as Apply writes it
(:19085-19092). Nothing changes on 32-bit huge images. With the fix (log `N-testFWe`): on the 24-bit image the box is
greyed and unticked, so FW.5e's fill is a plain one, half-transparent in the preview and after Apply alike (`0,100,0`:
the six points lie on the arrow's black, not on white, here as in TF.32); FW.5f's «Replace» previews `0,255,0`, as Apply
writes it; the 32-bit image erases as before (`N-testFWh`). The panel writes its settings when it opens, so the untick
is kept, as «Fill behind»'s is, and a later normal image opens with the box unticked.

## Small things

✅ marks a fixed one.

a. **Opening a panel changes the selection for good** (run TF.38, TF.43). «Insert text» sets the selection's type to
   a rectangle when it opens (:59786) and does not put it back: an elliptical selection was a rectangle after Cancel.
   The transform panel replaces a turned ellipse 100,60-300,200 by the box of its shape, unturned, with fractional
   coordinates (113.716743,59.999996-286.716743,199.999996), and Cancel leaves that; «Paste in place» squares the
   selection the same way, leaves it so after Cancel, and makes no record in the selection history. The fill panel
   left the selection as it was.

b. **The font picker changes an odd size** (read). «Font picker» hands the dialog half the size and doubles what
   comes back (:60012, :60028): 25 becomes 24 when the dialog is confirmed without a change. It also redraws the
   preview without running the panel's handler, so the border's limit (:60056-60057) is not applied until the next
   change.

c. **«Text margins» replaces the padding instead of adding to it** (run TF.50). Any value above 1 becomes the line's
   padding in place of the one worked out from the border and the blur (:13326-13327); 1 is ignored. A margin smaller
   than half the border cuts the border at the line's edge. With a «Centred» border of 40 px in the text's colour, two
   lines measured 195×185 at margins 0 and at 1, and 161×117 at 3: the border, 20 px wide around the letters, was cut
   to 3.

d. **An inverted fill with a blend mode forces «Tiled gradient»** (read): `updateUIfillPanel()` sets
   `FillAreaGradientWrapped := 1` (:58322-58323) without changing the list, and the writer saves it.

e. **«High quality image resampling» never reaches the turn and the skew** (read): `realtimePasteInPlaceRotator()`
   passes `thisImgQuality` to `RotateAndSkewBitmap()` (:14425), a variable that function never sets, so GDI+'s default
   interpolation is used at any setting.

f. **The transform panel's Reset leaves some options on** (read): «Protect alpha channel», the flipped blend layers,
   «Soft edges» and, on a huge image, the two «Alternate … adjustment mode» boxes are not reset
   (:50477-50508), although the Help text says Reset makes sure «no effects are applied». It also sets
   `FillAreaGradientAngle`, the fill panel's angle, to 0 (:50485).

g. **A comment says «multiply / screen», the code passes lighten** (read, :19618): the DLL's mode 5 is «Lighten»;
   «Screen» is 6. With the mask applied through a minimum afterwards the result is as intended for hard shapes.

h. **Dead code** (read): `skippedLines` (finding 4); `thisBlendMode` in the text preview's mask key (:18291), never
   set in that function; the two `thisObjBlurAmount<0` branches of the fill's preview (:19481-19484), a value that is
   an absolute amount. `skippedLines` is counted since `41369d1`, and the two branches are gone since `f46903d`
   (finding 2 of `fill-preview-audit-2026-12-18.md`); the mask key's `thisBlendMode` remains.

i. **The character «┘» in the text becomes a line break** (read): the renderers use it to mark an empty line
   (:13336, :13422) and do not expect it in the text.

j. **A pie section left by the fill panel shows in the huge transform's crop preview** (read): the preview's crop
   path reads `FillAreaEllipseSection` (:18489), whose slider the transform panel hides on a huge image (:49588); the
   huge Apply crops a whole ellipse (:14848-14849).

k. **A preview can be shown for a selection Apply refuses** (read): with «Auto-expand canvas» ticked and a blend
   mode on, insert text and the paste refuse a selection that lies wholly outside the image (:58610-58614,
   :49878-49882), while their previews draw it (:18150, :16028).

l. **After an Apply on a huge image with the fill panel left open, the next preview fails** (run TF.14, TF.22,
   TF.25, TF.26): the journal gets «livePreviewHugeImageFillSelArea(): Failed to capture viewport bitmap required for
   the live preview». In those runs the preview worked again after the panel was closed and opened; whether a redraw
   alone brings it back was not checked.

m. **The rotator's ellipse crop is idle since finding 28's fix** (read; run FZ.1n): `RotateAndSkewBitmap()` already
   makes the turned bitmap the size of the ellipse's bounds, so the crop (:14434-14452) takes the whole bitmap at 0,0,
   one column wider for the bounds' rounding (117×146 from 116×146). It could be removed; it was left as it is. Since
   `cb13241` it sits in `orientRotateSkewPasteObject()`.

n. **Two getters of the GDI+ library hand GDI+ an empty pointer** (read): `Gdip_GetLinearGrBrushTransform()` and
   `Gdip_GetWorldTransform()` (`lib/Gdip_All.ahk` :4307, :6277) pass the address of a variable holding 0 where GDI+
   expects a matrix it fills; Wine's GDI+ then writes 24 bytes into that 8-byte variable. Nothing calls them;
   `fillLinearGradientEnds()` (finding 19) creates its matrix itself.

o. **The mask builder measures a flag** (read): `generateAlphaMaskBitmap()` reads the size of `externBMP`, which holds 1
   or 0, not a bitmap (:15660), so that part of its key stays empty. The source's handle is in the key, so nothing goes
   stale.

p. **The fill's «Protect alpha channel» also switches the glass at a blurred edge** (read): the box takes part in the
   test that lets the glass blur run under a colour of full opacity (:19394-19397 in the preview, :19585-19588 at
   Apply). Unticked, a non-zero «Object blur» runs the glass (:19426, :19627), which shows through the object's blurred
   edge; ticked, it does not. Its tooltip speaks only of the background's alpha. The preview and Apply test it alike.

## Preview differences that look deliberate

Not findings: each trades exactness for speed, which Marius has asked previews to keep. Listed so that nobody takes
them for new defects.

- The text preview renders with a smaller font and scales the result by the ratio of two measured widths (:13323,
  :13331), and its bitmap is reused across zoom levels (the zoom is not in its key): in TF.17 a render kept from zoom
  0.95 and reused at zoom 6 ended at row 266, where Apply ends at 269. TF.29's 271 against 269, first listed here, was
  not deliberate: the lines left out of the render kept their unsqueezed height (fixed in `248d318`, under finding 4).
- The fill's preview drops «Object blur», and the fill's and paste's previews drop the glass blur, when the zoom is
  above 2 and the selection is not wholly in view, or when the selection is larger than the viewport (:19328, :16227).
- The paste preview draws a grey placeholder for an object larger than the viewport unless «Force larger-than-viewport
  preview» is ticked (:16170, :16324-16336).

## Checked and found correct

- A selection that overhangs the image's corner (-60,-40 to 200,150) with «Auto-expand canvas» off, and «Limit
  selection area to image boundaries» off and on (run TF.65). With the limit on the three panels saw the selection as
  0,0-200,150. In both states the fill, the text and a pasted photo were written where their previews showed them,
  within 4 pixels. With the limit off the text's preview also draws the part that lies outside the image (its box
  started at -60,-40), which Apply cannot write.
- The plain geometry agrees between preview and Apply: the transform tool's three fit modes with the object turned by
  30° (run TF.61: the same runs of pixels along three rows, within 2 pixels), the fill's six simple shapes on a
  selection turned by 30° (run TF.62: the boxes within 4 pixels) and insert text's nine alignments (run TF.63: the
  boxes within 1 pixel).
- «Rotate text by 90°» turns the same way on a normal and a huge image (run TF.45: a long and a short line landed in
  the same columns, preview and Apply).
- The transform tool's «90°» and «270°» orientations agree between preview and Apply and between normal and huge
  images (run TF.47: the red block at columns 293-399 for «90°» and 240-346 for «270°» in all four, within a pixel).
- The text preview follows «Rotate text by 90°» although the box is not in its key: the turn is applied after the
  kept bitmap (run TF.1 to TF.1b).
- A selection whose first corner is the lower-right one is put in order before the fill panel uses it (run TF.16).
- The huge-image fill preview crops its flipped gradient correctly when the selection passes the window (run TF.25).
- Blend modes on an image with alpha, for insert text and for the fill: «None», «Multiply», «Clip to alpha» and
  «Behind» over a half-transparent block and over opaque white gave the same colours in the preview and after Apply
  (run TF.59, TF.60; where the result is half-transparent the preview shows it over its hatch).
- «Replace» in the text preview and at Apply: the preview asks the DLL for mode 110 and Apply for 100 (:18303,
  :18093); with the opacity argument at 0, as both pass it, the two modes give the same pixel (`lib/blend-modes.h`
  :274-301; read).
- `livePreviewInsertTextinArea()` calls `calcImgSelection2bmp()` with image sizes it has not read yet (:18166); with
  its first argument 1 that function does not use them (read).
- On a huge image the text's box is cropped at the left and bottom edges before `FillSelectArea` and needs no crop at
  the top and right, where the DLL's loop stops by itself (:21623-21643; read).
- Viewport flips are not merged into the image by these tools (:17623), so text drawn in a mirrored view is mirrored
  on screen in the preview and after Apply alike (read).
- The fill's Apply combines the shape with the alpha mask by «Lighten» on inverted greys and then takes the minimum
  with the colour's alpha, which for hard shapes equals what the preview's masker does (read; no run could confirm
  it: «What Wine cannot show»).

## Decisions to make before fixing

1. **Findings 1 and 2.** Should the channel list act only on «Image bitmap» masks (QPV's own masks always read as
   grey), and should it also act when a blend mode is on? Should the list's value be saved, or reset to «All grey»
   when the mask type changes? **Settled, 2026-12-15:** the list acts only on «Image bitmap» masks, with or without a
   blend mode, through a grey mask built by `generateAlphaMaskBitmap()`, «Auto colours» included; its value stays in
   memory as before, like the mask's type and source (finding 2, `7548fb2`). **Narrowed, 2026-12-16:** the list is
   greyed, and ignored, when the source is «User painted bitmap», which is always grey: an image captured as the mask
   is stored as grey, and starting to paint, capturing and «Rasterize alpha mask» no longer set the list (finding 2,
   `711ba0f`).
2. **Finding 4.** A zoomed-in text preview that leaves lines out has to render again when the view moves. At each pan
   step (exact, slower while panning), or once when the pan ends, or should lines stop being left out below some
   number of lines? **Settled, 2026-12-15:** once the pan stops, 300 ms after the last step (finding 4, `41369d1`).
3. **Finding 7.** Which direction is right on a huge image: the normal image's (flip the gradient at Apply, drop the
   preview's flip), or leave both as they are? **Settled, 2026-12-16:** the normal image's; the huge Apply hands the
   gradient's rows over bottom row first, and the preview no longer flips its gradient (finding 7, `b326099`).
4. **Finding 14.** With «Draw only the border», which slider blurs the border: «Border blur» (as on huge images) or
   «Text blur» (as on normal ones)? **Settled, 2026-12-16:** «Border blur»; «Text blur» is greyed in that mode (finding
   14, `95fb3c2`).
5. **Findings 13, 15 and 16.** For a greyed control, should the code stop reading it, or should the control be
   enabled where the code reads it («Soft edges» for an elliptical transform, «Glass effect» under «Protect alpha
   channel»)? **Settled for findings 13 and 15, 2026-12-16:** the code stops reading the greyed control: the padding
   counts each blur slider only where it acts (finding 13, `5918974`), and the cut softens only above «Image blur» 1, the
   box also greyed in «Paste in place» (finding 15, `47b75bb`). **Settled for finding 16, 2026-12-16:** the other
   way: the list is enabled where the code applies the glass, «No blend mode» with «Protect alpha channel» on an image
   with alpha included, and greyed where it does not, «Replace» included (finding 16, `8967997`).
6. **Finding 17.** Should a mask taken from the «Transformed object» be flipped and turned with it? **Settled,
   2026-12-16:** yes, with all of the object's geometry: orientation, flips, turn and skew, and at a paste's Apply the
   viewport's flip (finding 17, `cb13241`).
7. **Finding 18.** Should colour adjustments act on a solid colour with a blend mode on normal images, as on huge
   ones, or should the box be greyed there? **Settled, 2026-12-16:** greyed wherever nothing is adjusted, by each kind
   of image's rule (finding 18, `baee69c`).
8. **Finding 19.** Hide «No gradient tiling» for linear gradients, or make it work? **Settled, 2026-12-16:** make it
   work: the end colours past a linear gradient's ends, and a texture drawn once (finding 19, `952d08c`).
9. **Finding 25.** Should the fill's «Protect alpha channel» with «No blend mode» clip to alpha, as in the other
   tools? **Settled, 2026-12-16:** yes: on an image with alpha the pair blends as «Clip to alpha», in the preview and at
   Apply, on normal and huge images, decided before auto-expanding (finding 25, `4c13f73`).
10. **Small thing a.** Should Cancel put back the selection's type and angle in «Insert text», «Paste in place» and
    the transform panel?
11. **Small thing c.** Is «Text margins» meant to replace the padding, or to add to it?

## How this was checked

The kit is `.claude/scratch/text-paste-fill-audit-2026-12-15/` (not in the repository's history; a copy of the
scripts of the 2026-12-14 kit plus `tests-tf.ahk`, `tf-patch.py`, `run-seq.sh` and three more test images).
`./run.sh <tag> <test function>` copies the repository's `quick-picto-viewer.ahk` and `lib/`, appends the test
functions, links the repository's DLLs and starts the real application under headless Wine with the stock AutoHotkey
1.1.37.02; the log lands in `results/<tag>.txt` and starts with the first 16 hex digits of the source's sha256,
`e5871ff80ca7356a` for `509d9f8`. `qpvmain.dll` is the repository's binary (`66fcc7d`, 2026-12-02); the DLL's source
has had only an unused include and a comment removed since.

A test drives a panel as a user would where it matters: lists and boxes through their controls, so the panel's
handler runs; sliders by setting their variable and redrawing them; the selection by its coordinates; pans through
`PanIMGonScreen()`; Apply through `applyIMGeditFunction()`. It reads the preview from the preview layer (`2NDglHDC`)
right after `corelivePreviewsImageEditing()`, and the image after Apply from the GDI+ or FreeImage bitmap. Most cases
use solid colours so that a position or a size can be read as a bounding box or a run of pixels.

`tf-patch.py` adds four log lines to the scratch copy, used by findings 14, 16 and 18: which blur amount each text
renderer gives a line's bitmap, the glass blur the transform tool uses, and each call of
`applyPersonalizedColorsBMP()`.

| Log | Runs |
|-----|------|
| `H-testTFa` | TF.1, TF.1b, TF.2, TF.3 (finding 5) |
| `H-testTFb` | TF.4 (a first pan test that did not reach finding 4's case) |
| `H-testTFc` | TF.5 (finding 13) |
| `H-testTFd` | TF.6 (finding 6) |
| `H-testTFe` | TF.7 (a second pan test, text out of view), TF.8 (finding 13) |
| `H-testTFf` | TF.9 (finding 1), TF.10 (finding 2, first try) |
| `H-testTFg` | TF.11 (finding 8), TF.12 (finding 9) |
| `H-testTFh` | TF.14, TF.15 (gradient tests at an angle that told nothing), TF.16 |
| `H-testTFi` | TF.17 (preview differences), TF.18 (finding 2), TF.19 (finding 24), TF.20 (finding 14) |
| `H-testTFj` | TF.21 (finding 9), TF.22 (finding 7), TF.23 (finding 19), TF.24 (finding 15), TF.25, TF.26 (finding 21), TF.27 (finding 18), TF.28 (finding 16) |
| `H-testTFk` | TF.29 (finding 4), TF.30 (finding 11), TF.31 (finding 22), TF.32 (finding 20), TF.33 (finding 8), TF.34 (finding 9) |
| `H-testTFl` | TF.35 (finding 3), TF.36 (finding 17, first try), TF.37 (finding 25) |
| `H-testTFm` | TF.38 (small thing a) |
| `H-testTFn` | TF.39 (finding 10), TF.40 (finding 12), TF.41 (finding 17), TF.43 (small thing a) |
| `H-testTFo` | TF.44 (no data), TF.45, TF.46 (finding 4) |
| `H-testTFp` | TF.47 |
| `H-testTFq` | TF.48 (finding 23), TF.49 (finding 2) |
| `H-testTFr` | TF.50 (small thing c) |
| `H-testTFs` | TF.51 (finding 2), TF.52 (finding 17), TF.53 (finding 12), TF.56 (finding 3) |
| `H-testTFt` | TF.57 (finding 3) |
| `H-testTFu` | TF.58 (finding 1) |
| `H-testTFv` | TF.59, TF.60 |
| `H-testTFw` | TF.61, TF.62, TF.63 |
| `H-testTFx` | TF.64 (finding 2), TF.65 |

**The second kit, for the fixes** (2026-12-15, evening): `.claude/scratch/text-paste-fill-fixes-1-5-2026-12-15/`,
a copy of this kit's scripts plus `tests-fx.ahk` (FX.1 to FX.10), `mkcull.py` (the follow-up's text), `fx-patch.py` (logs each text-preview render with its
duration and the count of lines left out), `mkfix.py` (builds a text with any of the fixes from `7dbf643`'s, each
replacement asserted), `run-list.sh` (one run per line: tag, test, text) and two more test images (a block of
transparent white; mid-tones for «Auto colours»). This kit gave the runs before the fixes, as `results/C-*`. With
«Invert mask» ticked the fill's Apply calls no GDI+ invert, so FX.1 compares a masked fill's Apply with its preview
pixel for pixel under Wine. Not checked for the fixes: Windows, and the GDI+ effects they touch (Brightness and
Contrast on an «Alpha» mask, finding 2; finding 26 with «Invert mask» unticked).

| Log (second kit) | Text | Runs |
|-----|------|------|
| `H2-testFXa`, `H-testFXb` [case B with 40 «M» a line], `H-testFXc`, `H-testFXd`, `H-testFXe`, `H-testFXf`, `H-testFXg` | `7dbf643` | FX.1 to FX.7 before the fixes |
| `F1-*`, `F2a-*`, `F2ax-testFXd`, `F3-*`, `F5-testTFa` | each fix alone | the finding's TF runs, FX.1, FX.3, FX.4 |
| `F4-testFXb`, `NC-testFXb` | fix 4 rendering at each step; `7dbf643` leaving no line out | decision 2's alternatives |
| `C6-*` | the fixes with a 100 ms pan wait | superseded by `D6-*` |
| `D6-*` | the committed text (sha256 `fbe1005da5bde264`) | the eleven TF logs above, FX.1 to FX.7 |
| `B6-*`, `B6b-testTMb`, `NC6-testFXj` | `de8b2d6` (`NC6`: no line left out) | the follow-up's baselines |
| `T1-*`, `T1b-testTMb` | `248d318` (sha256 `07d0d6cf1516404f`) | the follow-up: FX.7 to FX.10 and the text runs |

**The third kit, for the painted bitmap** (2026-12-16): `.claude/scratch/painted-mask-channel-2026-12-16/`, a copy of
the second kit's scripts plus `tests-ch.ahk` (CH.1 to CH.9) and `mkchange.py` (builds `711ba0f`'s text from
`4230b2c`'s, each replacement asserted); the committed text is the tested one. It turns painting mode on but paints no
stroke. Not checked: Windows; the GDI+ desaturate the copy and the rasterizing now skip for the painted source; the
transform and paste panels, panels 70, 74 and 89, the «Transformed object» source and colour adjustments while
painting (read only). Under Wine the capture's flattening of transparency (`Gdip_BitmapConvertFormat()` to 24 bpp and
back) leaves the alpha as it was, on both texts.

| Log (third kit) | Text | Runs |
|-----|------|------|
| `H-testCHa`, `H-testCHb` | `4230b2c` | first tries: the paint tab hid the list's state, and the text missed the points |
| `H2-testCHa`, `H2-testCHb`, `H2-testCHc` | `4230b2c` (sha256 `07d0d6cf1516404f`) | CH.1 to CH.9 before the change |
| `N-testCHa`, `N-testCHb`, `N-testCHc` | `711ba0f` (sha256 `1c273646f5c6a15e`) | CH.1 to CH.9 after |
| `P-testCHa`, `P-testCHb` | `161cdae` (sha256 `f1c42a4ad4d52085`) | CH.1 to CH.8 with the painted bitmap's pass dropped: the same lines as `N-*` |

**The fourth kit, for findings 6 to 10** (2026-12-16): `.claude/scratch/text-paste-fill-fixes-6-10-2026-12-16/`, a
copy of the third kit's scripts plus `tests-fy.ahk` (FY.1 to FY.9) and `mkfix.py` (builds any of the fixes from
`c67b8b1`'s text, each replacement asserted, the options not chosen included, and a kit-only change that makes the huge
Apply's gradient at half size, for FY.8); the five commits' texts are the tested ones. A second runner, in a copy of the Wine prefix, took half the batches. Not checked: Windows; the speed of the
bottom-up gradient against a GDI+ flip, and either on a gradient of GDI+'s full size; huge images opened from disk.

| Log (fourth kit) | Text | Runs |
|-----|------|------|
| `H-testTFd`, `H-testTFg`, `H-testTFj`, `H-testTFk`, `H-testTFn` | `c67b8b1` (sha256 `cd10f5f9abe1c58a`) | the five findings' runs before the fixes: the audit's lines, but for TF.29 |
| `H-testFYa`, `H-testFYb`, `H-testFYc` | `c67b8b1` | FY.1 to FY.7 before the fixes |
| `C1-*` to `C4-*` | the first four commits' texts | each finding's runs: 6 (`C1`), 7 (`C2`), 8 (`C3`), 9 (`C4`) |
| `N-*` | the committed text, the fifth commit's (sha256 `35329c8495e7c4eb`) | all of the above |
| `F6p-testFYc` | fix 6 without its new stop | FY.7 |
| `J7b-testFYd`, `J7a-testFYd` | the committed text, and the same with option 7a in place of 7b, each with the huge Apply's gradient at half size | FY.8, after the commits |
| `H-testFYe`, `N-testFYe` | `c67b8b1`, the committed text | FY.9, after the commits |
| `H-*` and `N-*` of `testTFh`, `testTFi`, `testTFl`, `testTFo`, `testTFp`, `testTFq`, `testTFs`, `testTFt`, `testTFw`, `testTFx`, `testFXc`, `testFXf` | `c67b8b1`, the committed text | TF.14 to TF.20, TF.35 to TF.37, TF.44 to TF.49, TF.51 to TF.53, TF.56, TF.57, TF.61 to TF.65, FX.3 and FX.6, around the changed code: the same lines, but TF.36 (under finding 8) and TF.53's hashes of a random pattern |

**The fifth kit, for findings 11 to 15** (2026-12-16): `.claude/scratch/text-paste-fill-fixes-11-15-2026-12-16/`, a copy
of the fourth kit's scripts plus `tests-fz.ahk` (FZ.1 to FZ.5), `fz-patch.py` (log lines: the padding each text renderer
works out, the blur on the unified block, the transform tool's cut and the rotator's crop), `mkfix.py` (builds any of
the fixes from `dfc1215`'s text, each replacement asserted, the options not chosen included) and `compare.sh` (a log
against its baseline, the fifth kit's own log lines left out). The six commits' texts are the tested ones. A second
runner, in a copy of the Wine prefix, took half the batches. Not checked: Windows; blurs and soft edges as pixels; the
radial gradient's centre.

| Log (fifth kit) | Text | Runs |
|-----|------|------|
| `H-testFZa` to `H-testFZi`, `H-testTFc`, `H-testTFe` | `dfc1215` (sha256 `35329c8495e7c4eb`, that of `ee1d6c8`) | FZ.1 to FZ.5, the probes FZ.1j to FZ.1q and FZ.2j, TF.5 to TF.8, before the fixes |
| `C1-*` to `C5-*` | the first five commits' texts | each finding's runs: 11 (`C1`), 28 (`C2`), 12 (`C3`), 14 (`C4`), 13 (`C5`) |
| `N-*` | the committed text, the sixth commit's (sha256 `1fce069288b2dc79`) | FZ.1 to FZ.5, and `testTFc`, `testTFd`, `testTFe`, `testTFg`, `testTFh`, `testTFi`, `testTFj`, `testTFk`, `testTFl`, `testTFn`, `testTFo`, `testTFp`, `testTFq`, `testTFs`, `testTFt`, `testTFw`, `testTFx`, `testFYa`, `testFYb`, `testFYe`, `testFXc`, `testFXf` against the logs of `dfc1215`'s text (here, or the fourth kit's `N-*`): the same lines, but where the fixes act |

**The sixth kit, for findings 16 to 20** (2026-12-16): `.claude/scratch/text-paste-fill-fixes-16-20-2026-12-16/`, a copy
of the fifth kit's scripts plus `tests-fw.ahk` (FW.1 to FW.5) and `mkfix.py` (builds any of the six fixes from
`20e46ee`'s text, each replacement asserted; fix 17 moves the rotator's geometry by slicing it out of the source). Its
`fz-patch.py` puts the fifth kit's note on the rotator's crop in whichever function holds the crop, and `compare.sh`
compares a log with this kit's `H-*`, else with the fifth kit's `N-*` of the same text. The six commits' texts are the
tested ones. A second runner, in a copy of the Wine prefix, took half the batches. Not checked: Windows; there, the end
colours of finding 19 rely on what Wine does and the gradient's angle already relied on: a linear brush made in
GDI+'s vertical mode keeps that turn in its transform, which `GdipSetLineTransform` replaces, so the gradient runs
along the brush rectangle's width; the texture's clamp mode; colour adjustments and the glass blur as pixels.

| Log (sixth kit) | Text | Runs |
|-----|------|------|
| `H-testTFj`, `H-testTFk`, `H-testTFn`, `H-testTFs` | `20e46ee` (sha256 `1fce069288b2dc79`, that of `47b75bb`) | the five findings' runs before the fixes: the fifth kit's `N-*` lines, TF.53's hashes aside |
| `H-testFWa` to `H-testFWh` | `20e46ee` | FW.1 to FW.5 before the fixes (`H-testFWd`'s FW.4a read the preview before drawing it, and its FW.4b texture was all red: `H-testFWf` redoes both) |
| `H-testTFa`, `H-testTFb`, `H-testTFf`, `H-testTFm`, `H-testTFr`, `H-testTFu`, `H-testTFv` | `20e46ee` | baselines for the audit batches the fifth kit had not run on that text |
| `C1-*` to `C5-*` | the first five commits' texts | each finding's runs: 16 (`C1`), 17 (`C2`), 18 (`C3`), 19 (`C4`), 20 (`C5`) |
| `N-*` | the committed text, the sixth commit's (sha256 `e2a82d73398febac`) | FW.1 to FW.5, the audit's batches `testTFa` to `testTFx`, and `testFXc`, `testFXf`, `testFYa`, `testFYb`, `testFYe`, `testFZa`, `testFZb` and `testFZe` to `testFZi` of the earlier kits: the same lines as on `20e46ee`'s text, but where the fixes act, in the hashes of random patterns, in the order of two display lines and in the kit's own path |

**The seventh kit, for findings 21, 22, 24, 25 and 27** (2026-12-16): `.claude/scratch/text-paste-fill-fixes-21-27-2026-12-16/`,
a copy of the sixth kit's scripts plus `tests-fv.ahk` (FV.1 to FV.5, FV.4r and FV.4g) and `mkfix.py` (builds any of the
fixes from `2dc3745`'s text, each replacement asserted, the options not chosen included, and two kit-only texts: fix 27
without the masker, and fix 25 deciding after auto-expanding). Its `tm-patch.py` accepts the text preview's test in
either form, and `compare.sh` compares a log with this kit's `H-*`, else with the sixth kit's `N-*`, of the same text.
`probes/` holds three scripts run alone on stock AutoHotkey 1.1.37.02: `=`, `==` and `!==` on strings that differ in
case, lookups of quoted and unquoted digit keys, and the one-pass «Leet speak» forms with their timing. The five commits'
texts are the tested ones. A second runner, in a copy of the Wine prefix, took half the batches. Not checked: Windows;
fix 25 with an inverted selection, an «Object blur» or the glass.

| Log (seventh kit) | Text | Runs |
|-----|------|------|
| `H-testFVa` to `H-testFVg`, `H2-testFVe`, `H-testFXe` | `2dc3745` (sha256 `e2a82d73398febac`, that of `045c789`) | FV.1 to FV.5, FV.4r, FV.4g and FX.5 before the fixes (`H-testFVd`'s FV.4.3 and FV.4.4, insert text drawn at font 30, missed their points: FV.4r redoes them; `H-testFVe`'s FV.5.3 read the window after the timer had run: `H2-testFVe` redoes it) |
| `C21-testFVa` (the first commit's text), `C22-testFVb`, `C24t-testFVc`, `C25-testFVd`, `C27-testFVe`, `C27-testFXe` | each fix alone on `2dc3745`'s text | each finding's runs |
| `C2-testFVb`, `C3-testFVc`, `C4-testFVd`, `C4-testFVg` | the second to fourth commits' texts | each finding's runs |
| `C21b-testFVa`, `C24l-testFVc`, `C25g-testFVd` | the options not chosen: Apply at 255, letters only, the box greyed under «No blend mode» | the finding's runs |
| `C27p-testFVe`, `X25-testFVg` | kit only: fix 27 without the masker; fix 25 deciding after auto-expanding | FV.5, FV.4g |
| `N-*` | the committed text, the fifth commit's (sha256 `563e1335b15e4f63`) | FV.1 to FV.5, FV.4r, FV.4g and FX.5, and the audit's batches `testTFa` to `testTFx`, `testFXc`, `testFXf`, `testFYa`, `testFYb`, `testFYe`, `testFZa`, `testFZb`, `testFZe` to `testFZi` and `testFWa` to `testFWh` of the earlier kits, against the sixth kit's `N-*` logs of `2dc3745`'s text: the same lines, but where the fixes act (TF.19, TF.26, TF.31, TF.37), in the hashes of random patterns (TF.53, FZ.2g, FZ.2h) and in the kit's own path |

**What Wine cannot show.** Each text line is drawn as a solid block, so the text runs measure where lines are and how
large, not glyphs or soft edges. Timing was not measured. GDI+ effects change no pixel under Wine. That takes out the
fill's colour adjustments on normal images (`applyPersonalizedColorsBMP()`), the image-bitmap mask's brightness and
contrast, and `Gdip_BitmapApplyInvert()` (`lib/Gdip_All.ahk` :9375), which is such an effect. The fill's Apply calls
it to turn the alpha mask round, for a normal fill whenever «Invert mask» is unticked (:19620-19622), and for a
negative «Object blur» (:19613-19614). So under Wine a masked fill's Apply comes out with the mask's complement: in
TF.40 the selection's centre was `0,227,0` on the preview layer and `227,255,227` after Apply, and in TF.58 the
amounts of red differ. Those two runs are used only for what does not depend on the mask's direction: the point
outside the shape in TF.40, and the empty selection with the list on «Alpha» in TF.58, where the mask's content is not
read at all. How a masked fill's Apply compares with its preview, pixel for pixel, needs Windows.

**Not run:** anything on Windows; huge images opened from disk (all huge-image runs used a teleported 480×320 image);
alpha painting; the fill's textures, and its patterns beyond TF.53; the paste from the clipboard (the paste runs used a file); the
free turns in finding 17; the shape options other than «Roundness» in finding 12; a view flipped with the viewport's
flips; the «Custom shape» mask; the huge transform's source-over-destination cases.

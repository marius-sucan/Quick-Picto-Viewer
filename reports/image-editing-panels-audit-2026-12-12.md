# Image-editing panels audit (the panels that are not live tools), 2026-12-12

Scope: the thirteen image-editing panels that QPV opens as regular panels (`createSettingsGUI(<id>, A_ThisFunc)`, without
`isImgLiveEditor`), their buttons and the actions those run. The fifteen live tools are covered by
live-editing-panels-audit-2026-12-08.md and are left out here; so are, at Marius's choice, the tools that act on files
rather than on the image in the viewport: «Resize/rotate/crop» (panel 18, and its advanced mode, panel 4), «JPEG
lossless operations» (12) and «Adjust HDR tone-mapping» (42).

- Filters: 26 «Blur filters» (`PanelBlurSelectedArea()` :54933), 69 «Radial blur» (:54732), 78 «Pixelate» (:54825),
  79 «Sharpen» (:62560), 43 «Detect edges» (:55122), 44 «Add noise» (:55246), 80 «Automatic contrast / levels»
  (`PanelAutoColors()` :62437);
- transform: 28 «Adjust canvas size» (`PanelAdjustImageCanvasSize()` :95754), 73 «Resize image»
  (`PanelEditorImgResize()` :52146), 17 «Auto-crop image(s)» (`PanelImgAutoCrop()` :103390);
- helpers: 27 «New image» (`PanelNewImage()` :55435), 34 «Selection properties» (`PanelIMGselProperties()` :56058),
  72 «Load freeform shape», the vector shapes manager (`PanelManageVectorShapes()` :52436);
- what they share: `createSettingsGUI()` :28470, `CloseWindow()` :102927, `BtnCloseWindow()` :33010, the preview area
  (`getTinyPreviewAreaBitmap()` :88111, `PanelsPanIMGpreviewClick()` :57118, the viewport clicks of `WinClickAction()`
  :10230), `downscaleHugeImagesForEditing()` :17469 and the quick-action bar after an Apply (`quickBarUndoReopen()`
  :28080).

Line numbers are `quick-picto-viewer.ahk` on `development` at `2717350`. The audit changed no code.

Eighteen findings, a list of small things, twenty-one things seen in passing and seven decisions. Each one says how it was
checked: **run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means
it follows from the code and was not run. Findings 1 to 13 were run, and 15 to 17 when they were fixed; 14, 18 and most
small things are read. Nothing was run on Windows. Each run carries a tag such as IC.2: the two letters name its batch
(listed under «How this was checked»), the number its step in the batch's log.

## Terms

- **A regular panel**: a settings panel opened without `isImgLiveEditor`; the thirteen here are such panels. While one
  is open, QPV refuses clicks, keys and menus in the main window, except the viewport clicks that move the preview area
  of panels 26, 69, 78, 79, 43 and 44 (:10230-:10242). **Apply** is a panel's main button («Proceed», «Add noise»,
  «Adjust canvas» and so on).
- **Huge-image mode**: the image held by FreeImage (`viewportQPVimage.imgHandle` set) instead of GDI+. QPV uses it for
  images over 536 MP or 199000 px on a side; «Convert / teleport viewport image to FreeImage»
  (`MenuPerformTeleportToFIM()`) puts any image in it (**teleports** it), which is how most runs reached it.
- **Saved, read back**: the panels keep their options under `HKCU\Software\Quick Picto Viewer\PanelOptions`;
  `RegAction(1, name)` writes one (**saved**), a panel's `ReadSettings*()` reads them when it opens (**read back**).
  A blank written there reads back as the variable's value at that moment (`INIaction()` :74440), which in a new session
  is the start-up value.
- **Marked files**: files selected in the files list (`markedSelectFile>0`). `getSelectedFiles(0, 1)` drops a selection
  of exactly one file (:40767), so «marked» here means two or more.
- **The one-second guard**: `msgBoxWrapper()` stamps `lastLongOperationAbort` when a box closes (:34103), and
  `CloseWindow()` refuses to close a panel for the next 1000 ms unless it is called with `"yes"` (:102957-:102960);
  `BtnCloseWindow()` passes `"yes"`.
- **W x H mode** of «Adjust canvas size»: «Add margins to current image dimensions» unticked, the canvas given by width
  and height; **margins mode**: that box ticked, the canvas given by margins added to the image.
- **MP**: megapixels, millions of pixels.
- **The kit**: the test scripts in `.claude/scratch/image-editing-panels-2026-12-12/` that start the real app under Wine,
  drive it and log what it does (under «How this was checked»).

## Summary

| # | Finding | Panel | Harm | Checked | Status |
|---|---------|-------|------|---------|--------|
| 1 | «Create new image» over an edited image leaks the edited image, one full-size bitmap per Create | 27 | high | run | **fixed**, `5d9a4f4` |
| 2 | Opening «Resize image» overwrites the saved batch and save settings with their start-up values | 73 | high | run | open |
| 3 | «Adjust canvas size» with margins draws the image 1 px right and down; with no edges margin and no right (bottom) margin it cuts off the image's last column (row) | 28 | high | run | **fixed**, `4c23646` |
| 4 | «Adjust canvas size» in W x H mode turns the canvas by the rotation of the advanced «Resize/rotate/crop» (90° swaps width and height) | 28 | high | run | **fixed**, `0e6a97c` |
| 5 | «Add noise» fills the whole box of a rotated rectangle and the hole of a selection with a cavity | 44 | high | run | **fixed**, `504d9d6` |
| 6 | With files marked, «Adjust canvas size» ignores the typed size, and «Use % percentages» loads the screen size, to which «Resize image» then resizes the image | 28, 73 | high | run | **fixed**, `b8cbffe` |
| 7 | Huge image: «Pixelate» with colour adjustments applies the opacity twice and sets «Avoid clamping» from the paste-in-place sliders | 78 | medium | run | **fixed**, `bed42f0` |
| 8 | Huge image with files marked: «Auto-crop» blanks three shared settings and saves the blanks | 17 | medium | run | **fixed**, `d1857ba` |
| 9 | «Detect edges» and «Add noise» applied within a second of a box run with their panel left open | 43, 44 | medium | run | **fixed**, `973d892` |
| 10 | «Automatic contrast / levels» set to «Both» records two undo levels; one Undo takes back only the second pass | 80 | medium | run | **fixed**, `5f80f45` |
| 11 | Huge image smaller than the preview box, or with the 2x preview smaller than twice the box: the previews of «Blur filters», «Radial blur» and «Pixelate» stay blank | 26, 69, 78 | medium | run | **fixed**, `7389e8f` |
| 12 | With files marked, opening «Auto-crop» turns the converter's PDF choice into PNG and saves it | 17 | low | run | open |
| 13 | A new image over GDI+'s limits replaces an image with unsaved edits without asking, and its undo history is purged | 27 | high | run | **fixed** by Marius, `3e4bd4d` |
| 14 | Huge image: «Pixelate» gives a box filter for «Nearest neighbour», and nearest neighbour for «Bicubic» with «Invert selection area» | 78 | medium | read | open |
| 15 | Saved freeform shapes reload with their cavity cut to 0.49 | 72, 34 | medium | run | **fixed**, `2bb5f59` |
| 16 | «Coordinates mode» in «Selection properties» moves the selection to the top-left quarter | 34 | medium | run | **fixed**, `fd1e612`, `8332bb7` |
| 17 | «Blur filters»: the greyed-out Blur Y still decides «Proceed», the vertical radius of «Dissolve» and the soft edges' width | 26 | low | run | **fixed**, `c23c275` |
| 18 | A change made less than 0.3 s before switching between «Blur filters» and «Radial blur» is lost | 26, 69 | low | read | open |

## 1. «Create new image» over an edited image leaks the edited image

**Checked:** runs IE and IL.

`BtnCreateNewImage()` assigns the new bitmap to `UserMemBMP` (:56717) before it hands it to `wrapRecordUndoLevelNow()`
(:56726). That function sees `newBitmap=UserMemBMP`, works on a clone of it (:16881), and then disposes `UserMemBMP`
(:16895), which is now the new bitmap, not the edited image. Nothing else holds the edited image: undo levels keep
their own clones (`recordUndoLevelNow()` :16929, :17008). So each «Create new image» over an edited image loses a
bitmap the size of that image. When editing ends, `terminateIMGediting()` frees the bitmaps whose maker's name holds
«recordUndoLevelNow» (:17108); one made by a tool stays allocated until QPV ends.

**Run IE:** photo-a inverted in a selection, then «Create new image» at 300x200 twice. After each Create the previous
`UserMemBMP` was still a valid bitmap (width 480, then 300) held by neither `UserMemBMP`, `gdiBitmap` nor any undo
level; QPV's own count of live bitmaps rose by two per Create (27, 29, 31), one of them the expected undo level.
**Run IL:** the same two Creates, then photo-b shown: the edited photo's bitmap, made by
`EraseOrInvertOrGraySelectedArea()`, was still alive; the one made by `wrapRecordUndoLevelNow()` had been freed and its
address reused by photo-b's loader.

Fix direction: let `wrapRecordUndoLevelNow()` do the swap, as its other callers do (no `UserMemBMP := newBitmap` first).

**Status: fixed in `5d9a4f4`**, on Marius's answer, after a re-run at `9c7da5c` (the lines in this paragraph are at that
commit). His `3e4bd4d` had closed the route above: the line that set `isImgOpen` is commented out (:56662), so
`BtnCreateNewImage()` no longer calls `wrapRecordUndoLevelNow()`, and it runs `askAboutFileSave()` and
`terminateIMGediting()` for every image before it makes the new one (:56663-:56670). One route stayed open: an edited
image saved in place, then «Create new image». The save sets `currentImgModified := 2` (:61727); with two or more undo
levels, `terminateIMGediting()` then returns at :17097 without freeing `UserMemBMP` or the undo levels, and
`UserMemBMP := newBitmap` (:56742) drops the edited image. One bitmap was lost per edit, save and Create, and the old
undo levels stayed with the new image: Undo brought back the photo, Redo the edited photo, and the new image could not
be reached again. The fix calls `terminateIMGediting("forced")` (:56670), which skips those early returns whenever
there is a bitmap or an undo level to free.

Runs at `9c7da5c`, before the fix (logs M-I?): IE and IL as written left no bitmap behind. IM: photo-a inverted, saved
in place with «Save image» in the save panel (35), «Create new image» 300x200: the edited 480x320 bitmap stayed alive,
held by nothing, and QPV's count of live bitmaps rose from 27 to 28; the two undo levels of the photo stayed; Undo
showed «Undo [ 1 / 2 ]» and the photo, Redo the inverted photo; the bitmap was still alive after photo-b was shown. IO:
as IM, then a second Create, which freed the first new image. IN: two inverts, the «save?» box answered «Discard»: the
edited bitmap was freed and the undo levels purged. With the fix (logs F-I?): in IM and IO the edited bitmap was freed
(live bitmaps 27, then 25) and no undo level stayed (Undo and Redo «0 / 0», the new image shown); IN, IE and IL were
unchanged; IK matched its `2717350` log except the random noise counts of IK.2.2 and IK.3, the unsaved route, which
no longer leaks since `3e4bd4d` (25 live bitmaps instead of 32).

## 2. Opening «Resize image» overwrites the saved batch and save settings

**Checked:** run IF.1.

`updateUIresizeImgEditPanel()`, which runs when panel 73 opens and at every change in it, ends with `SetTimer,
WriteSettingsImageProcessing, -250` (:52399). That writer (:39279) saves about 35 settings that belong to other panels
(`coreReadSettingsImageProcessing(1)` :39283): the destination folder and «use it», the output format, the conflict
action, the rotation and crop of «Resize/rotate/crop», the «simple» operations, JPEG quality and subsampling, lossless,
compression, GIF palette options and more. They are read only by panels 4 and 18 (:96008, :104694), the converter, the
save panel (its format options), auto-crop (some of them, :103374) and the batch workers, never at start-up. In a
session where «Resize image» opens before those, it saves their start-up values over the user's. Panel 73's own writer
is `WriteSettingsEditorResizePanel()` (:52131).

**Run IF.1:** values written to the registry as a previous session would leave them, then panel 73 opened and closed
with Cancel: `ResizeDestFolder` `C:\kit-dest` became the last opened folder stored in the settings file,
`userDesireWriteFMT` 5 became 9, `userJpegQuality` 55 became 90, `userActionConflictingFile` 3 became 1,
`ResizeRotationUser` 33 became 0, `userJpegSubsampling` 3 became 2, `ResizeUseDestDir` 1 became 0.

## 3. «Adjust canvas size» with margins draws the image 1 px right and down

**Checked:** runs IC.1.1 and IC.1.2.

In margins mode («Add margins to current image dimensions») the canvas is `L + R + C + width` wide (:23965), C being
«Edges margin», but the image goes to `Round(L + (C+1)/2)` (:23982, and the same for Y at :23983). For an even C,
0 included, that is `L + C/2 + 1`: the left margin gets one pixel more than asked and the right one pixel less. With C=0
and no right margin the image's last column falls outside the canvas and column 0 stays transparent (or takes the
background colour); the same holds for rows with Top/Bottom.

**Run IC.1.1:** photo-a (480x320, red at its top-left), Top 50, nothing else: the canvas was 480x370 as shown, but
canvas pixels (0,50), (1,50) and (0,51) were transparent and (1,51) red, so the image sat at (1,51); its last column and
row were cut off. **Run IC.1.2:** «Edges margin» 10 alone, on the 480x370 result of IC.1.1: the canvas was 490x380 and
the image ended at x=485, a right margin of 4 px for 6 on the left.

**Status: fixed in `4c23646`**, after a re-run at `ed28778`; the lines in this paragraph are at `4d2506b`. The re-run
(batch KA, logs Y-Ka) loaded photo-a afresh for each case and found the image in the canvas by its red top-left and blue
bottom-right corners. Every case put it 1 px right of and below the place asked: Top 50 at (1,51), Left 20 alone at
(21,1), each with its last column and row outside the canvas; «Edges margin» 10 gave 6 px on the left and top and 4 on
the right and bottom, 11 gave 6 and 5; Top 7, Left 5, Right 3 and Bottom 9 became 8, 6, 2 and 8. With «Fill with a
background colour», a 1 px strip of the colour ran down the image's left side. The fix places the image at
`L + (C+1)//2` and `T + (C+1)//2` (:24018-:24019): an even edges margin splits evenly, and an odd one gives its extra
pixel to the left and top, as before (Marius's pick). On the fix (Z-Ka) each case put the whole image where its margins
say: at (0,50) and (20,0), 5 px on every side for an edges margin of 10, 6 and 5 for 11, and 7, 5, 3 and 9 for the
mixed case; the background colour stayed outside the image.

## 4. «Adjust canvas size» in W x H mode turns the canvas by another panel's rotation

**Checked:** run IC.2.

The width and height boxes of panel 28 call `EditResizeDimension()`, which it shares with the batch panels 4 and 18. It
passes the result through `Gdip_GetRotatedDimensions()` with `ResizeRotationUser` (:96760, :96776), the «Rotation»
slider of the advanced «Resize/rotate/crop» (panel 4, `PanelResizeImageWindow()` :95977, slider at :96068). «Adjust
canvas» uses those «Calculated» values (`BTNadjustCanvasAction()` :95910). Once panel 4 or its simple mode, panel 18,
has loaded a saved rotation in the session (:96008, :104694), or the user has set one there, panel 28 swaps width and
height at 90° and makes the rotated bounding box at other angles; the image is then drawn into that canvas and
clipped.

**Run IC.2:** rotation 90 saved; the simple «Resize/rotate/crop» (panel 18) opened (it read 90) and closed; panel 28 in
W x H mode, width 600 on a 490x380 image: the boxes showed 600x465, «Calculated» 465x600, and «Adjust canvas» made a
465x600 canvas.

**Status: fixed in `0e6a97c`**, after a re-run at `ed28778` (batch KB, logs Y-Kb): a rotation of 90 saved and read by
panel 18, then panel 28 in W x H mode with width 600 on a fresh photo-a: «Calculated» 400x600 and a 400x600 canvas; at
30°, 720x646, the box of 600x400 turned by 30°. `EditResizeDimension()` now turns the size only while panel 4, the one
with the rotation slider, is open (:96850-:96851 at `4d2506b`). Panel 73 never calls that function (its boxes and both
toggles go to `updateUIresizeImgEditPanel()`), so the fix concerns panel 28 alone. On the fix (Z-Kb) both angles gave a
600x400 canvas, and panel 4 at 90° still showed 400x600 (KB.3), as at `ed28778`.

## 5. «Add noise» fills the whole box of a rotated rectangle and the hole of a cavity

**Checked:** runs IG.1.2, IH and IK.2.

`coreAddNoiseSelectedArea()` cuts the noise to the selection's shape only when `EllipseSelectMode>0` (:24762-:24764);
for a rectangle it clips to the path's bounding box (:24777) and draws the noisy copy over all of it (:24779, :24785).
A rectangle rotated in the selection options or with a cavity therefore gets noise in its whole box. «Detect edges» clips
to the path whatever the shape (:24618), and the huge-image noise passes the rotation on (:22612).

**Run IH:** the white rectangle 40,120-150,300 of photo-a rotated by 30°, Gaussian noise at 100: 13547 pixels changed,
99% of their bounding box 40,147-149,271, its four corners included. «Invert colours» on the same selection changed
7050 pixels, 51% of that box, and none of its corners. **Runs IG.1.2 and IK.2:** the same rectangle unrotated with
cavity 0.5: noise changed the centre, inside the hole, in 32 and 27 of 36 pixels sampled; «Invert colours» on the same
selection left it untouched (0 of 36) and changed the area around it.

**Status: fixed in `504d9d6`**, on Marius's second pick, after a re-run at `3cff556` (batches KE, KK, KL and KM, logs
AH-Ke, AH-Kk, AH-Kl and AH-Km); the lines in this paragraph are at `979ca54`. In the white rectangle of photo-a rotated
by 30°, Gaussian noise changed 99% of the shape's box and all four of its corners, where «Invert colours» changed 51%
and none (KE.1, KE.2); with a cavity of 0.5 it changed 31 of 36 pixels at the centre of the hole, the invert none (KE.3,
KE.4); ellipses kept to their shape (KE.7, KE.9). KK counts the pixels the noise changes outside the set «Invert
colours» changes in the same selection: 6587 for the rotated rectangle, 4344 for the cavity, 8277 for both, and 0 for an
ellipse, an ellipse with a cavity and the plain rectangle (KK.1 to KK.6). The way of ellipses and freeform shapes, a
carve that set the noise's alpha from the path, had two gaps of its own. Plasma noise with «Allow transparency» off is a
24-bit bitmap (`createPlasmaNoiseBitmap()`), which drops that alpha, so the plasma covered the whole box: 4300 pixels
outside an ellipse (KL.5), 5975 outside a freeform pentagon (KM.5), 6702 outside the rotated rectangle and 4950 in the
cavity (KK.8, KK.9). And the box of a path with fractional bounds, a rotated one or a curve, starts at fractional
coordinates (`GetPathRelativeBounds()` keeps the path's world bounds): drawn back there inside the box clip, it changed
159 pixels around a rotated ellipse, 110 of them with their alpha lowered, some to 0 (KL.2), and 289 around the freeform
pentagon, all of them with their alpha lowered (KM.3). A wider carve, Marius's first pick, left both gaps (logs AF-Kk
and AF-Kl: 6702 pixels outside with opaque plasma; 275 around the rotated rectangle, 233 of them with their alpha
lowered); the same text with the path clip added left none (AC-Kk, AC-Kl), and Marius then picked the path clip without
the carve. The Apply now clips its clear and its draw to the selection's path (`coreAddNoiseSelectedArea()`
:24805-:24808), as «Detect edges», blur and pixelate do; the preview keeps the box. On the fix (AG-Ke, AG-Kk, AG-Kl,
AG-Km): the rotated rectangle's noise had the invert's box, 40,148-149,272, and touched none of its corners (KE.1), the
cavity's centre stayed untouched (KE.3, KE.5), and KK, KL and KM found no pixel changed outside the shape in any of
their twenty-two cases, freeform shapes and opaque plasma included, and no alpha lowered there; the plain rectangle and
the ellipses gave what they gave at `3cff556`. Inside the shape, three pixels at the rotated rectangle's tips still lost
alpha (KM.1; one at `3cff556`): seen in passing T. Seen in passing S was the alpha mask, which the 24-bit plasma dropped
the same way (fixed in `bcee167`).

## 6. With files marked, «Adjust canvas size» ignores the typed size and «Use % percentages» loads the screen size

**Checked:** runs IC.3 and IG.4.

`EditResizeDimension()` returns early when files are marked (:96730-:96741), as the batch panels need; panels 28 and 73
always edit the image in the viewport. In panel 28 the «Calculated» size therefore never changes and «Adjust canvas»
answers «The provided image dimensions are equal to the initial ones». `TglRszInPercentage()` loads the screen
resolution into the boxes when files are marked (:96803-:96805), before it looks at panels 28 and 73; panel 73 then
resizes the image to that.

**Run IC.3:** photo-b and photo-c marked, the shown image 465x600; panel 28, width 600: «Calculated» stayed 465x600 and
«Adjust canvas» gave that box; «Use % percentages» ticked and unticked filled in 1024x768, the screen of the Wine
desktop. **Run IG.4:** the same two files marked, photo-a 480x320, panel 73 with the preset «Custom dimensions»: the same
toggle filled in 1024x768, the panel showed «Image size: 1 024 x 683 px», and «Resize image» made the image 1024x683.

**Status: fixed in `b8cbffe`**, on Marius's answer to decision 2 (both panels ignore marked files), after a re-run at
`ed28778` (batch KC, photos b and c marked, a fresh photo-a shown, logs Y-Kc). In panel 28 «Calculated» stayed 480x320
through width 600, height 500, «Keep aspect ratio» off and on again, «Use % percentages» on with a width of 50 % and off
again, and «Adjust canvas» answered that the dimensions were unchanged; unticking «%» filled in 1024x768. A third gate
kept «Keep aspect ratio» dead too: `TglRszKeepAratio()` recomputes only when no file is marked or both boxes are
ticked. In panel 73 the toggle filled in 1024x768 and «Resize image» made photo-a 1024x683. The fix skips the
marked-files branches for panels 28 and 73 in `EditResizeDimension()` (:96818 at `4d2506b`), `TglRszInPercentage()`
(:96894) and `TglRszKeepAratio()` (:96931); panels 4 and 18 keep them. On the fix (Z-Kc) panel 28 followed each change
(600x400, 600x500, 600x400, 480x320, 240x160, and 480x320 after unticking «%»), and «Adjust canvas» made a 600x400
canvas with the files still marked. In panel 73 the toggle filled in 480x320, so the first «Resize image» refused
(«The provided values are identical to the original size»), and width 600 then resized photo-a to 600x400. Panel 4
with the same files still fills in the screen size (KC.3), as at `ed28778`. Panel 73 also unmarked every file after a
resize; it keeps them now (seen in passing P).

## 7. Huge image: «Pixelate» applies the opacity twice to its colour adjustments

**Checked:** run IJ; the comparison with normal images is read.

With a blend mode and «Apply colour adjustments», `HugeImagesApplyGenericFilters("pixelate")` passes `blurAreaOpacity`
to the colour pass on the small copy (`AdjustImageColorsPrecise` :22529) and again to the pixelation's blend
(`PixelateHugeBitmap` :22537), so the colour shift scales with the square of the opacity. On normal images the colour
adjustments are applied at full strength (`applyBlurColorsFX()` :24080) and the result is blended once at the opacity
(:24335). The same branch also sets the super-global `userImgAdjustNoClamp` («Avoid clamping (slower)» of panel 89,
«Adjust image colours», :95018) from the paste-in-place sliders (:22526), so panel 89's batch and the huge-image colour
filters use that value until panel 89 is opened again.

**Run IJ:** the 200x100 greys (100 | 200) teleported, Pixelate 2, blend «Lighten», Brightness +100: the grey of 100
became 178 at opacity 255 and 120 at opacity 128, a shift of 26% of the full one where one fade gives 50% (the grey of
200 reached 255 at full opacity, a clipped value, so it does not count). With the paste-in-place Brightness 50 and
Contrast -10, `userImgAdjustNoClamp` went from 0 to 1. The normal path's colour adjustments go through GDI+ effects,
which change no pixel under Wine, so the two paths could not be compared there.

**Status: fixed in `bed42f0`**, on Marius's pick, after a re-run at `3cff556` (batch KF, logs AH-Kf and AH-Kfb); the
lines in this paragraph are at `979ca54`. On the teleported greys, «Pixelate» 2 with «Lighten» and Brightness +100 turned
the grey of 100 into 178 at opacity 255 and into 120 at 128 (KF.1, KF.2), as at `2717350`; `userImgAdjustNoClamp` went
from 0 to 1 with the paste-in-place Brightness at 50 and Contrast at -10, and from 1 to 0 with both at 0 (KF.3). With the
panel's «Contrast» at -50 as well, the grey of 200 came out 203 or 200 depending only on the paste-in-place sliders (KF.4,
KF.5): the clamping reached the pixels. The colour pass now runs at full strength (:22558) and `PixelateHugeBitmap` fades
it once, as the blend does on normal images. Its clamping is a local with the same rule on the panel's own Brightness and
Contrast (:22555, Marius's pick; the «Contrast» slider is `BlurAreaGamma`, passed in the contrast place), so panel 89's
«Avoid clamping» is left alone. On the fix (AF-Kf, AF-Kfb): at opacity 128 the greys became 139 and 228, one fade (KF.2,
KF.3); at 255, 178 and 255 as before; `userImgAdjustNoClamp` kept its 0 or 1; KF.4 and KF.5 both gave 203, the clamping
now following the panel's own sliders. Seen in passing Q is the same write in three more places.

## 8. Huge image with files marked: «Auto-crop» blanks three shared settings and saves the blanks

**Checked:** run IF.2.

`UpdateUIautoCropParams()` reads the conflict action, «Preserve file date/time», the format and «Convert on save» back
from the panel whenever files are marked (:103559-:103567), but the panel builds those controls only when
`allowMulti=1`, which also needs a normal image (:103453). `GuiControlGet` on a control that does not exist blanks its
variable, and the panel's writer (:103576) then saves `userDesireWriteFMT`, `userActionConflictingFile` and
`PreserveDateTimeOnSave` blank; the converter, the resize panels and the save panel share them. The gate should be
`allowMulti`. A single marked file does not trigger it: `getSelectedFiles(0, 1)` (:103438) drops it first.

**Run IF.2:** the three seeded as 5, 2 and 1; photo-a teleported, two files marked, panel 17 opened: the three
variables were blank at once, and so were the registry values 800 ms later.

**Status: fixed in `d1857ba`**, on Marius's pick, after a re-run at `3cff556` (batches KG and KH, logs AH-Kg and
AH-Kh); the lines in this paragraph are at `979ca54` unless marked. Panel 17 has two layouts: with two or more files
marked on a normal image it shows the batch controls (destination folder, conflict action, «Preserve file date/time»,
«Convert on save to:» with its format list, quality) and «Process files», the **batch layout**; otherwise «Apply»,
«Preview» and «Save image», the **single-file layout** (`allowMulti` :103540). KG.1 repeated IF.2: the format, the
conflict action and «Preserve file date/time» went blank in memory and in the registry, and so did «Convert on save to:»
(`convertOnAutoCrop`) in memory, where it is not saved; a normal image with the files marked (KG.2) and a teleported one
without (KG.3) kept the seeded 5, 2 and 1. The harm reached the next batch opening (KH): with nothing seeded again, the
format list stood at PNG instead of JP2, the conflict list showed no entry, «Preserve file date/time» was unticked and
«Convert on save to:» ticked (a blank `Checked%convertOnAutoCrop%`, :103563 at `3cff556`, ticks the box), and the writer
saved 8, a blank and 0; a batch from there converts every file to PNG (read). Recomputing `allowMulti` in the updater, as
this report first suggested, would not hold: «<<» and «>>» change the image under the open panel (`BtnNextImg()`
:95218). KG.4 opened the panel on the teleported photo-a with files marked and pressed «Next image»: the single-file
layout stayed over photo-b, a normal image, and the next update blanked the three again. The updater now reads the four
only when the panel built them, that is when its format list exists (`GuiControlGet, hasBatchCtrls, Hwnd,
userDesireWriteFMT` :103646), as the print panel does for its page range; seen in passing R uses the same test. Blanks
saved before the fix read back as the start-up values in a new session (`INIaction()`), and the next save replaces them
(read). On the fix (AF-Kg, AF-Kh): KG.1 and KG.4 kept 5, 2 and 1 in memory and in the registry, with «Convert on save
to:» unticked; KH's next opening showed JP2, «Auto-rename», «Preserve file date/time» ticked and «Convert on save to:»
unticked; KG.2 and KG.3 kept 5, 2 and 1, as at `3cff556`, where KG.2 had read «Convert on save to:» as ticked, KG.1's
blank. KN changed the four controls without their g-labels and ran the updater: the new values reached memory and the
registry, at `3cff556` and on the fix (AH-Kn, AG-Kn). Finding 12 (the converter's PDF shown as PNG) is untouched.

## 9. «Detect edges» and «Add noise» applied within a second of a box run with their panel left open

**Checked:** runs ID.1 and IG.3 for panel 43; panel 44 read.

`BtnIDedgesNow()` and `BtnAddNoiseNow()` close their panel with a plain `CloseWindow()` (:55347, :55355), which the
one-second guard refuses; the other Apply buttons use `BtnCloseWindow()`. Within a second of any box (panel 43's own «?»
help box, the down-scale question of `downscaleHugeImagesForEditing()`, a warning) the filter is applied with the panel
still open, and the quick bar then offers no «Reopen panel» (:28088); a second press applies the filter again (read).
Panel 44 has no box of its own before its Apply, so only a box from elsewhere sets it off.

**Run ID.1:** a 200100x300 TIFF opened in huge-image mode, panel 43, «Process image», the down-scale box answered «Yes»:
the image became 199000x298, modified, with two undo levels recorded, and panel 43 stayed open. Panel 79 in the same
steps (ID.2) closed. **Run IG.3:** photo-a, panel 43, the «?» box answered, «Process image» 300 ms later: the image was
marked modified with two undo levels, and the panel stayed open. No pixel was probed in either run.

**Status: fixed in `973d892`**, on Marius's pick, after a re-run at `926a8d1` (batches KS, ID and KU, logs AT-Ks, AT-Id
and AT-Ku); the lines in this paragraph are at `7389e8f`. KS.1 repeated IG.3 (panel 43, its «?» box answered, «Process
image» 300 ms later) and KS.6 the same after setting `lastLongOperationAbort` to the current time, as a closing box sets
it (:34145): both times the filter was applied, the panel stayed open, the quick bar offered only «Undo action», and a
second press applied the filter again. Panel 44 has no box of its own, so KS.3 ran it with that stamp set by hand: the
same. ID.1 repeated the down-scale route on the 200100x300 TIFF: panel 43 stayed open over the edited image, and KU.1,
the same with the bar logged, showed only «Undo action». Without a box (KS.2, KS.4), and for panel 79 after the stamp
(KS.5) or after its down-scale box (ID.2, KU.2), the panel closed and the bar offered «Reopen panel». Both Apply buttons
now close their panel with `BtnCloseWindow()` (:55405, :55413), as the other Apply buttons do; it calls
`CloseWindow("yes")`, which the one-second guard lets through (:103049). On the fix (FX-Ks, FX-Id, FX-Ku): KS.1, KS.3,
KS.6, ID.1 and KU.1 closed the panel with the one edit recorded, and KS.1, KS.3, KS.6 and KU.1 logged «Reopen panel» on
the bar (ID does not log it); KS.2, KS.4, KS.5, ID.2 and KU.2 went as at `926a8d1`.

## 10. «Automatic contrast / levels» set to «Both» records two undo levels

**Checked:** run IG.2.

For «Both» on a normal image `BTNdoAutoImgColors()` calls `PolarRectSelectedArea()` twice (:62536, :62537), and each
call records an undo level (`wrapRecordUndoLevelNow()` :20620). One Undo takes back only the second pass, which often
changes nothing visible. The huge-image path records one level for both passes (:21447).

**Run IG.2:** the greys (100 | 200), «Both»: they became 0 and 255 and `undoLevelsRecorded` went from 0 to 3, the
level of the unedited image included; after one Undo they were still 0 and 255, after a second one 100 and 200.

**Status: fixed in `5f80f45`**, on Marius's pick, after a re-run at `926a8d1` (batch KT, log AT-Kt); the lines in this
paragraph are at `7389e8f`. KT.1 repeated IG.2: three undo levels, the first Undo left 0 and 255, the second gave 100
and 200 back. After an «Invert colours» of the greys' left half (155 | 200), «Both» added two levels and the first Undo
changed nothing visible (KT.2.1). With «Minimize memory usage» on, QPV keeps one step back, and each edit first records
the image as it stands as that step (`recordUndoLevelNow("init")` :16929): after «Both» the step held the contrast pass,
so no Undo brought the inverted greys back (KT.2.2), and «Both» could not be undone. On cast-a, a 400x300 image of low
contrast with a warm cast, the first Undo after «Both» changed 13673 to 111894 pixels: it took back the levels pass
alone (KT.4). `PolarRectSelectedArea()` now runs the two passes itself (:20621-:20653): each crops the area from the
image the pass before left, adjusts it and draws it back inside the selection's shape, as the two calls did, and the
undo level is recorded once, at the end (:20658); `BTNdoAutoImgColors()` makes one call for every mode (:62593). A first
pass that skips its level (`wrapRecordUndoLevelNow(…, 0)`) would not do: with «Minimize memory usage» the second pass
would again record the contrast pass as the step back. The other fix put to Marius, both passes on the crop before it is
drawn (as the batch, `batchAutoColorsFiles()`, and the huge-image route, `HugeImagesApplyAutoColors()`, run them), was
built and run as well (log V2-Kt): one level too, but pixels other than the two calls' wherever the selection is not a
plain rectangle, the alpha mask is on, or «Adjust the colours based on the entire image» is ticked (KT.4.2 to KT.4.4:
13673 to 107565 pixels, up to 255 per channel; with the entire image ticked the levels pass took the original image's
statistics). On the fix (FX-Kt): «Both» recorded one level; one Undo gave 100 and 200 back (KT.1), and the inverted
greys, also with «Minimize memory usage» (KT.2.1, KT.2.2); the four cast-a results matched those at `926a8d1` pixel for
pixel, and one Undo gave the original back each time (KT.4). With «Record undo levels» off nothing changed (KT.3), and
the huge-image route is untouched. The other callers of `PolarRectSelectedArea()` gave the same pixels before and after
the change, with one level each (KT2, logs AT-Kt2 and FX-Kt2): «Image contrast» and «RGB levels» alone in four
selections (an ellipse; a rotated rectangle with «entire image»; a rotated rectangle with the alpha mask; the whole
image), and «Rectangular to polar» and «Polar to rectangular» on a rectangle and an ellipse. When a pass fails to draw,
the passes stop and none is kept (read; the two calls kept the contrast pass when the levels pass failed).

## 11. Huge image smaller than the preview box: the blur previews stay blank

**Checked:** runs IA.3, IB, ID.3 and IJ.

For the previews of panels 26, 69 and 78 (`uniformScale=1`) `getTinyPreviewAreaBitmap()` resets the area it copies to
the size of the preview box (:88141-:88146), undoing the bounds to the image set just before (:88135-:88136), which
the noise previews keep. On a huge-mode image it asks `ImageGetResizedRect()` (:88149-:88152) for a rectangle that runs
past the image whenever the image is narrower or shorter than the box (with normal fonts 325x395 px for 26, 325x390 for
78, 330x330 for 69); `FreeImage_RescaleRect()` answers null, nothing is drawn, and the preview shows the grey fill
plus a journal error at each refresh. Normal images go through GDI+, which accepts such a rectangle.

**Run IB:** photo-a teleported (480x320): `ImageGetResizedRect()` gave a bitmap for 325x320 and none for 325x395, with
the image quality setting at 0 and at 1; panels 26 and 69 journalled «trGdip_DrawImage(). Internal error - invalid
bitmap. Function called by getTinyPreviewAreaBitmap() with pBMP=0» at both settings, and so did 78 (IA.3). **Run ID.3:**
the same for panel 69 on the 200100x300 TIFF, a real huge image, 300 px high. **Run IJ:** the same for 78 on the
200x100 greys.

**Status: fixed in `7389e8f`**, on Marius's pick, after a re-run at `926a8d1` (batches KR, KR2 and KR3, logs AT-Kr,
AT-Kr2 and AT-Kr3); the lines in this paragraph are at `7389e8f`. Each preview was read back from its control and
compared with the preview of the same image shown normally. KR teleported photo-a (480x320) and tall-a (300x1000): all
twelve previews of panels 26, 69 and 78 were grey, each with the journal error, with and without the 2x preview (a short
click on the preview toggles it, `PanelsPanIMGpreviewClick()` :57237). KR2 found it wider: the 2x preview doubles the
area copied when the image is taller than the box (:88202-:88205), so mid-a, 500x600, between the box and twice it, gave
blank previews with the 2x preview (KR.16) and correct ones without it (KR.14). The teleported big-a, 800x900, over
twice the box, gave the normal previews pixel for pixel, with the preview area where the panel puts it (KR.10, KR.12)
and at the image's far corner (KR.18, KR.20). The huge-image branch now asks `ImageGetResizedRect()` only for the part
of the area inside the image (:88210-:88212) and draws it at the scale of the whole area (:88213), so the rest of the
box keeps its grey, as GDI+ leaves it for normal images; the sizes the function hands back are unchanged, and «Radial
blur» places its centre with them. On the fix (FX-Kr, FX-Kr2): the fifteen blank previews matched their normal twins
pixel for pixel, without journal errors; the other 45 matched those at `926a8d1`. The noise previews of panels 43, 44
and 79 go through the same branch with an area that never runs past the image: KR3 found 43 and 79 identical before and
after the change (AT-Kr3, V1-Kr3); three of the four huge-image previews of 44 were identical too, and the fourth and
those of normal images differed only in the noise pattern, the image in the same place. ID.3 on the 200100x300 TIFF no
longer journals the error (FX-Id). Seen in passing U is the 2x preview's placement, left as it is.

## 12. With files marked, opening «Auto-crop» turns the converter's PDF choice into PNG

**Checked:** run IF.3.

The format list of panel 17 has no PDF, so it shows the converter's PDF (14) as PNG (8) (`getSharedWriteFmtIndex()`
:64632, :103472). `UpdateUIautoCropParams()` reads the shown entry back into `userDesireWriteFMT`, and the panel's writer
saves it (:103377) even when the panel is cancelled.

**Run IF.3:** `userDesireWriteFMT` seeded as 14, two files marked, panel 17 opened and cancelled: the registry held 8.

## 13. A new image over GDI+'s limits replaces an image with unsaved edits without asking

**Checked:** run IK.1.

`BtnCreateNewImage()` asks «save changes?» only when the current image is in huge-image mode (:56642). For a size over
GDI+'s limits (over 536 MP, or over 199000 px on a side: `isImgSizeTooLarge()` :12328) it shows only «32-bits RGBA /
24-bits RGB / Abandon» (:56622-:56632) and then, from a timer, converts the new image with `convertImageIntoHugeImage()`
(:56737-:56738), which calls `terminateIMGediting()` (:21253). That disposes `UserMemBMP` and every undo level
(:17097-:17112); its early return (:17093) needs `currentImgModified=2`, and «Create new image» has just set it to 1
(:56715). An edited normal image is therefore gone with no question and no undo.

**Run IK.1:** photo-a inverted in a selection (two undo levels), then «New image» 200100x10 (2 MP, over the side
limit): the only box was the «32-bits / 24-bits» one, answered «32-bits RGBA»; after the conversion the image was
200100x10 in huge-image mode with `undoLevelsRecorded=0`, and Undo answered «No undo action recorded».

**Status: fixed by Marius in `3e4bd4d`**, as a run at `cd39664` showed (batch KV, log HD-Kv); no code changed here, and
the lines in this paragraph are at `cd39664`. Since that commit `BtnCreateNewImage()` calls `askAboutFileSave()` for
every image before it makes the new one (:56698), not only for huge ones, and then ends the edit
(`terminateIMGediting("forced")` :56705, from finding 1's fix), so a size over GDI+'s limits goes the way of any other.
Photo-a inverted twice, then «New image» 200100x10: the size box, then the save question; «Cancel» kept the edit (three
undo levels, the inverted pixels), «Discard» made the 200100x10 image, «Save» opened the save panel over the edited
photo (KV.2 to KV.4); the same at 300x200 (KV.6); a new image made with no list open and edited twice was asked about
under its name, New-4.img (KV.8). What is left is `askAboutFileSave()`'s own rule, there since 2020: it asks only with
more than two undo levels (:67206, :67210), and one edit records two, the image before it and after it. IK.1's single
invert is therefore still dropped without a question (KV.1: the 200100x10 image, no undo level, Undo «No undo action
recorded»), at 300x200 too (KV.5), and on every other route that calls that function; with «Minimize memory usage» one
edit is asked about (KV.7). Left as it is, on Marius's pick. Small thing d is unchanged: KV.1's size box still says
«exceed 536 MPx».

## 14. Huge image: «Pixelate» picks other filters than its list says

**Checked:** read.

On a huge image the list reads «Rescale (Nearest neighbour)|Rescale (Bicubic)|Rescale (Bilinear)». Without «Invert
selection area» the index minus 1 goes to `FreeImage_RescaleRect()` (:22515), where 0 is FILTER_BOX: «Nearest
neighbour» averages each block. With it the same value goes to `trFreeImage_Rescale()` (:22513), which subtracts 1 again
(:15346) before `openCVresizeBitmapExtended()` passes it to `cv::resize()` (open-cv-func.h, lines 208 and 236), where 0
is nearest and 1 linear: «Bicubic» becomes nearest neighbour. The other entries keep their meaning.

## 15. Saved freeform shapes reload with their cavity cut to 0.49

**Checked:** read; run when it was fixed (batch KW).

The cavity runs 0 to 0.99 everywhere it is set (`updateFillInnerCavity()` :53128, the paste of coordinates :56185, the
drag :10511), and `saveCurrentVectorShape()` writes it as it is (:53095). The loaders cut it to 0.49:
`BTNloadCustomShape()` (:52808-:52809), `loadSimplifiedPreviousVectorShape()` (:51045-:51046) and the gallery
thumbnails (:52890). A shape saved with cavity 0.8 reloads as a much thicker ring.

**Status: fixed in `2bb5f59`**, on Marius's pick, after a run at `cd39664` (batch KW, log HD-Kw; the app had its own
copy of `resources`, so the shapes saved by the test stayed out of the repo); the lines in this paragraph are at
`8332bb7`. A pentagon saved with a cavity of 0.6, 0.8 or 0.95, written as such, came back at 0.49 through «Load»
(`BTNloadCustomShape()`), which then rewrote the temporary copy at 0.49; 0.3 and 0.49 came back whole (KW.1). The
temporary copy, written at 0.8, came back at 0.49 through the restore of the last shape
(`loadSimplifiedPreviousVectorShape()`) and the gallery's «Last temporarily saved» (KW.2), and the gallery drew the
thumbnails of 0.6, 0.8 and 0.95 as that of 0.49, 1429 dark pixels of 4096 (KW.3). «Invert colours» in the pentagon
changed 23950 pixels with a cavity of 0.8, and 50396 with the same shape loaded from its file (KW.4). The 0.49 dates
from 2022 (`dfe4c8b`), when the cavity was an inset of at most 0.48; since `d57c211` (2024) it is the scale of the hole,
set from 0 to 0.99. The three readers now take 0 to 0.99 (:51104-:51105, :52866-:52867, :52948-:52949). On the fix
(FX2-Kw) every cavity came back as saved through all three, and the temporary copy kept it (KW.1, KW.2); the
thumbnails' dark pixels fell as the cavity grew, 1634, 1429, 1260, 852 and 441 (KW.3); the loaded pentagon changed
23950 pixels, as the one set to 0.8 (KW.4). Shapes saved before `d57c211` hold the inset's value, which has read as
another hole since then; nothing in the file tells the two apart, and those values, at most 0.48, read the same before
and after the fix (read).

## 16. «Coordinates mode» in «Selection properties» moves the selection to the top-left quarter

**Checked:** read; run when it was fixed (batch KX).

`updateUIchangeSelectionType()` writes 0, 0 and half the image (or 0, 0, 50, 50 %) into the four boxes (:56362-:56371)
and applies them (:56373). The list is enabled only with «Define image selection coordinates in:» ticked, when the
boxes drive the selection. `updateUIselEditsPropPanel()` (:56227) converts the current coordinates and is not used
here. See decision 4.

**Status: fixed in `fd1e612` and `8332bb7`**, on Marius's answer to decision 4 (convert) and his pick for the
follow-up, after a run at `cd39664` (batches KX, KXB and KXC, logs HD-Kx, HD2-Kx, HD3-Kxb and HD4-Kxc); the lines in
this paragraph are at `8332bb7`. The list stays greyed until «Define image selection coordinates in:» is ticked; then
«Percentages» put 0, 0, 50, 50 in the boxes and the selection at 0,0-240,160 on photo-a, and «Pixels» 0, 0, 240, 160
(KX.1); a selection of 33,47-401,289, one of 12345,10-13999,70 on wide-a, 15000x80, and, with «Limit selection to image
boundaries» off, two reaching past the image's top-left edge went to the top-left quarter at every change (KX.4, KX.5,
KX.6). `updateUIchangeSelectionType()` now has `updateUIselEditsPropPanel()` write the current selection in the new
unit (:56418), pixels rounded to whole ones (:56288-:56291), percentages to two decimals as before. Writing a box runs
its g-label, so the boxes still drive the selection, and in percentages it moves by their rounding, at most 0.005 % of
a side. On the text of `c23c275` (FX2-Kx): photo-a's 40,40-440,280 read 8.33, 12.50, 91.67, 87.50 in percentages, the
selection then 39.984,40-440.016,280, and 40, 40, 440, 280 again in pixels (KX.1); 33,47-401,289 went to
33.024,47.008-400.992,288.992 and back at each of four changes (KX.4); on wide-a, 13999 became 13999.5 in percentages
and 14000 in pixels, and kept those values at the next changes (KX.5); a value typed afterwards moved the selection
(KX.4: X1 50; KX.5: Y2 50 %, 40 px). A run after that commit found the percentages applied through `Abs()`
(FX3-Kxb): -50,-30-200,150 came back as 50,30-200,150, and -300,-30-100,150 as 100,30-300,150 (KX.6); a typed -10 %
gave +48 px there and at `cd39664` alike (KX.8). Since `8332bb7` percentages keep their sign (:56516-:56519), as pixels
do: on its text (FX4-…) both selections kept their place through the changes, to the rounding (KX.6), a typed -10 %
gave -48 px with the limit off and 0 with it on, as a typed -48 px does (KX.8), and KX.1 to KX.5 gave what FX2-Kx gave.
The switch shows whole pixels; the panel's builder writes the coordinates as they are, so opened again after
«Percentages» it shows 33.024000 and the like (KX.7), as it showed 0.000000 at `cd39664`.

## 17. «Blur filters»: the greyed-out Blur Y still decides «Proceed», «Dissolve» and the soft edges

**Checked:** read; run when it was fixed (batches KY and KZ).

For «Blur (GDI+)» and «Dissolve» the panel greys out Blur Y and «Equal X/Y» (:57000-:57004). «Proceed» is enabled by
`max(X, Y)` (:56975) while the Apply tests X alone for «Blur (GDI+)» (:24142): with X at 0 and a Y of 40 left from
another mode, «Proceed» is enabled and answers «You have set the blur amount to zero». «Dissolve» takes its vertical
radius from the greyed-out Blur Y (:24277); the preview does the same.

**Status: fixed in `c23c275`**, on Marius's pick, after a run at `cd39664` (batches KY and KZ, logs HD-Ky, HD2-Ky and
HD-Kz; KZ ran on a copy of the source that logs the soft edges' width); the lines in this paragraph are at `8332bb7`.
With «Equal X/Y» unticked, as another mode can leave it, «Blur (GDI+)» at X 0 and Y 40 had «Proceed» enabled, which
answered «You have set the blur amount to zero» (KY.1). «Dissolve» spread photo-a's red block across its right edge and
down its bottom one by 2 and 31 px at X 0 and Y 20, by 32 and 2 at X 20 and Y 0, by 16 and 31 at X 10 and Y 20, and by
31 and 17 at X 20 and Y 10 (KY.4, KY.5, KY.9, KY.10 in HD2-Ky); the saved previews gave 2 and 30, 31 and 2, 17 and 30,
31 and 17; with «Equal X/Y» ticked, 32 and 32 (KY.6). A third effect turned up: the soft edges' width is the average of
X and Y (`BlurSelectedArea()` :24346), so the greyed Y set it as well: 55 px for X 10 and Y 100, against 10 for Y 10, in
«Blur (GDI+)» and «Dissolve» alike (KZ.1 to KZ.3). The GDI+ blur changes no pixel under Wine (KY.3), so its cases check
the button, the box and the width only. Where Blur Y is greyed («Blur (GDI+)», «Dissolve», or «Equal X/Y» ticked), X
now stands for it in «Proceed»'s gate (`updateUIblurPanel()` :57021), in `BlurSelectedArea()` (:24168: the radii and
the soft edges) and in the preview (`livePreviewBlurPanel()` :57258). «Add noise», which reads the same two settings,
is unchanged. On the fix (FX2-Ky, FX2-Kz): «Proceed» was greyed for X 0 with Y 40 or 20 (KY.1, KY.4); «Dissolve»
spread the block by 32 and 29 px at X 20 and Y 0, by 17 and 17 at X 10 and Y 20, and by 31 and 31 at X 20 and Y 10, the
previews by 30 and 32, 16 and 17, 30 and 31 (the dissolve is random: the spreads vary by a pixel or two between runs);
the soft edges were 10 px wide for X 10 and Y 100 (KZ.1, KZ.3). Where Y is active nothing changed: «Gaussian / stack
blur» at X 0 and Y 20 changed the same 4485 pixels (KY.8), and at X 10 and Y 100 kept its soft edges at 55 px, with
the same 2623 pixels changed (KZ.5). The previews of panels 26, 69 and 78 in batch KR matched FX-Kr pixel for pixel
(FX2-Kr). The gate also enables the mode list: with X at 0 and Y at 20 in «Gaussian / stack blur», choosing «Dissolve»
or «Blur (GDI+)» now greys the list with «Proceed» until Blur X is raised (KY.11, FX3-Kyb), where both stayed enabled
at `cd39664` (HD3-Kyb); the list already greys so with «Equal X/Y» ticked and X under 2, and Marius kept it.

## 18. A change made just before switching between «Blur filters» and «Radial blur» is lost

**Checked:** read.

Both panels save their options from a 300 ms timer (:57019, :56953). «Radial blur» in panel 26 and «Gaussian» in panel
69 close the panel and open the other (`OpenPanelZoomBlur()` :55046, `OpenPanelBlur()` :54820), whose
`ReadSettings*()` reads the registry at once (:54744). The first panel's pending write then runs and saves what was
just read, the old values: a change of opacity, blend mode, inversion, mask or colours made less than 0.3 s before the
switch is lost in both panels.

## Small things

✅ marks a fixed one.

a. **The selection stays shown after Cancel** (run IA.1): panels 26, 69, 78, 79, 43, 44 and 34 show the selection when
   they open (:54940, :54739, :54832, :62567, :55129, :55253, :56068), and Cancel leaves it shown. The filter openers
   keep `wasSelect := editingSelectionNow` (:54938 and the like) and never read it.

b. **The selection is shown before the panel can open** (read): the same openers toggle it before `createSettingsGUI()`
   may refuse (the one-second guard) or close a live tool, whose `CloseWindow()` then puts `editingSelectionNow` back as
   it was when the live tool opened (:103031).

c. **No image** (runs IA.2, IK.4): with a list loaded and its shown file broken, the «imgsLoaded» key context still
   holds (Shift+B reaches 26), and panels 26, 69, 78, 79, 43, 44, 80 and 34 open. The Apply buttons are enabled; that
   of 26, 69, 43 and 44 closes the panel and fails with journal lines only («mergeViewPortEffectsImgEditing() error ...
   operation abandoned»), that of 79 and 80 closes it with nothing logged. 78's is greyed: the pixelation amount starts
   at 0 on a fresh profile (:285). 28 and 73 refuse with «No image seems to be loaded».

d. **The new-image box names the wrong limit** (run IK.1): for a new image over 199000 px on a side but small in
   megapixels (200100x10, 2 MP) the box still says «The image dimensions exceed 536 MPx» (:56626).

e. **«Loose fitting» failure leaks** (read): when `QPV_PixelateBitmap()` fails (:24223-:24224) the exit leaves the
   whole-image copy `metaBitmap` (:24159) and `bgrBMPu` (:24193) undisposed.

f. **«D» presets keep «Invert noise»** (read): `BtnUIpresetsClouds()` sets `UserAddNoiseInvert := 0` (:55222, :55236)
   but not the box, and the submit in `updateUIaddNoisePanel()` (:55394) reads the tick back.

g. **A failed noise records an undo level** (read): `coreAddNoiseSelectedArea()` returns «error» when the noise bitmap
   fails (:24740), which `addNoiseSelectedArea()` does not treat as failure (:24669): an unchanged undo level, no
   message. In preview mode that exit leaves the Graphics of :24699.

h. **«Radial blur» does not save «Apply colour adjustments»** (read): `ReadSettingsZoomBlurPanel()` (:54697) has no
   `blurAreaApplyFX`; only 26 and the symmetry panel save it.

i. **«Sharpen» and «Automatic contrast / levels» forget their position** (read): they compute `winPos` but do not pass
   it (:62643, :62502), so `repositionedWindow` is 0 (:28338) and the position is never kept.

j. **Blend-mode limits past the lists** (read): «Detect edges» lists 23 rows but reads and caps 24 (:55088, :55377,
   :24607); «Add noise» lists 24 and reads up to 26 (:55102). Only a stored value out of range reaches them.

k. **«Automatic contrast / levels» saves none of its options** (read): its mode, intensity and «entire image» have no
   `RegAction`, and «Manual adjustments» drops a change not yet applied.

l. **«Sharpen» after a huge-image conversion** (read): two early returns (:20314, :20329) leave the image-loading state
   that `downscaleHugeImagesForEditing()` set.

m. **«Resize image» pressed within 50 ms of a change** (read): `updateUIresizeImgEditPanel()` returns blank sizes inside
   its 50 ms gate (:52315), which also gates the call from the Apply (:52201).

n. **«Save image» in single-file «Auto-crop»** (read): it opens the save panel even when nothing was cropped
   (`BTNsaveAutoCroppedFile()` :103915-:103919; the crop returns early on a whole-image selection, :25310).

o. **«Select all» and «Select none» in «Selection properties»** (read): opened from a live tool, they close the panel
   without going back to the tool (`BTNselectEntireImg()` :56376-:56377, `BTNselectNoneImg()` :56211); only «Back» does.

p. **A false journal error for the Torus** (read): loading the built-in Torus sets `EllipseSelectMode := 1` and then
   saves the temporary copy (:52709-:52717), which `saveCurrentVectorShape()` refuses for any non-freeform shape
   (:53068), so «Failed to save vector shape to disk...» is journalled (:52631).

q. **«Rename» in the shapes manager** (read): the name box starts with the last saved shape's name, not the selected
   one (:52599); renaming to the same name or a case-only change is refused as «Another vector shape exists»; the
   results of `FileMove` and `FileRecycle` are not checked, so «Delete» always reports success.

r. **Alt letters used twice in a panel** (read): 28 «&Adjust canvas» and «C&ancel» (:95834, :95836); 17 with files
   marked «&Preserve file date/time» and «&Process files», «&Convert on save to:» and «&Cancel» (:103470, :103515,
   :103471, :103524); 27 «&Create new image» and «&Cancel» (:55484, :55486); 34 «&Select all» and «&Select none»
   (:56124, :56125); 44 «&Allow transparency» and «&Add noise» (:55315); 80 «&Adjust the colours based on the entire
   image», «&Auto-adjust» and «C&ancel» (:62494, :62499, :62500), and in the thumbnails «&Preserve file dates and times»
   and «&Process images» (:62485, :62499).

## Seen in passing

✅ marks a fixed one.

- **A. «Apply viewport colours» to marked files saves the batch settings unread** (read): its multi-file branch
  (:96382-:96398) sets seven of the settings of finding 2 for its own batch and calls `WriteSettingsResizePanel()`
  (:96332), which saves them and the rest of that list without reading them first, so the user's saved values give way
  to the batch's and to start-up values. It is outside the thirteen panels.

B to E turned up on 2026-12-13, when the other callers of `terminateIMGediting()` were checked after finding 1; their
lines are at `3448b73`. All four come from its early return (:17097), which keeps the edit of a saved image
(`currentImgModified=2`) while the place in the list is the one being edited (`imgIndexEditing`).

- ✅ **B. A saved edited image outlives «Remove index entry», and «Save image» then writes it over the next file** (run
  IP): «Remove index entry» (`remCurrentEntry()` :34760, from the delete box :41696) puts the next file at the same place
  and shows it (:34812-:34813); the display's `terminateIMGediting()` (:78846) kept the edit. Run IP: photo-a inverted
  and saved, its entry removed: the title named photo-b, but the viewport and `UserMemBMP` held the edited photo-a; an
  invert edited that copy, Undo and Redo went through photo-a's levels, and «Save image» wrote photo-a's pixels into
  photo-b.png. In the thumbnails, removing the edited entry left the edit at its place, saved or not (IV). Without the
  save the display ended the edit and photo-b showed (control IT).
  **Fixed in `533a45c`**, on Marius's answer: the early return also needs the file shown to be the one saved
  (`lastZeitIMGsaved[7]`, the «||» of a deleted entry ignored); `lastZeitIMGsaved` is cleared where the edit ends, no
  longer on every call, so it outlives the early return; `remCurrentEntry()` ends the edit with
  `terminateIMGediting("forced")` when it removes the edited entry. With the fix: in IP photo-b showed its own pixels
  after the removal, the invert and Undo stayed on photo-b, and photo-b.png kept photo-b; in IV removing another entry
  kept the edit, saved or not, and removing the edited one ended it; in IW two `terminateIMGediting()` calls on the
  saved photo-a kept the edit and the save record, and showing photo-b ended both.
- ✅ **C. «JPEG lossless operations» on a saved edited image: the file changes, QPV keeps showing and editing the old
  image** (run IS): opening the panel calls `terminateIMGediting()` (:94377), which keeps the saved edit; after the
  operation `RefreshImageFile()` (:94523) reloads through `IDshowImage(currentFileIndex, 3)` (:66969) and ends nothing.
  Run IS: a JPEG inverted and saved, then «Flip horizontally»: the file on disk was flipped, the viewport and
  `UserMemBMP` were not, and the next invert edited the unflipped image. A «Save image» then would write the old
  orientation back (read). Without the save the flipped file shows, and the one unsaved edit is dropped without a
  question (control IU). The fix of B does not cover it (same place, same file).
  Run again at `4b3c360` first (logs T-…): IS as before; the save question came when the panel opened (JF), «Cancel»
  there kept the panel closed (JG), and «Save» led through the save panel back to C (JH); in the thumbnails, opening the
  panel with the focus on another file ended the edit and its undo levels, without a question when saved (JI), after
  «Discard» when not (JJ); a saved edit stayed over the transformed file when the edited file was the focused one (JK),
  in a batch (JM, JQ) and with «Active file only» (T-JAO).

  First fixed in `cbb6c23` and `5b78297` (logs C-… and C2-…); Marius reverted both on 2026-12-14 (`a6b2bb8`, `252bc85`)
  and **fixed it himself in `923e853` and `d66afe1`**, then `f642557` after a review (L, M, N); the crop refusal is
  `d320d22`, on his rule. Lines here at `d320d22`:
  - the panel no longer asks or ends anything when it opens (`PanelJpegPerformOperation()` :94387);
  - «Perform operation» on one file asks (`askAboutFileSave()`) in the image view, and in the thumbnails when the
    focused entry is the edited one (:94534); a successful operation on the edited file ends the edit with
    `terminateIMGediting("forced")` (:94553) before `RefreshImageFile()`, a failed one keeps it;
  - a batch (files marked) asks first; once past its own confirmation, `batchJpegLLoperations()` ends the edit
    (:94608), its file marked or not, and the shown image is reloaded (:94526, F). A «No» at the batch's confirmation
    ends nothing. A saved edit whose file is not marked loses its undo levels (JP, JT): intended, Marius;
  - the alpha gate is gone (H);
  - «Crop image to selection» refuses while the image is being edited (`warnEditedImgCropPrevented()` :41681, called
    at :94531): an edited bitmap, any undo level or any FreeImage action refuses it, whatever the sizes, since the
    selection is drawn over the edit and the crop applies to the file. In the thumbnails only the edited file is
    refused; batches of marked files are not checked (Marius's pick).

  On the redo (logs V-…, W-… and X-…, under «How this was checked»): IS, IU, JF to JO, JQ to JS, JU to JZ, JXB to JXD,
  JAO, JN2, JY2, JVT, JVB, JHA and JO1 gave the results of the reverted fix: JF asks at «Perform operation», JG's
  «Cancel» keeps the edit and the panel, JI and JJ keep the edit, JK to JN, JQ, JR and JAO end it and show the
  transformed file, JO and JS («Discard», the edited file not marked) end it; JP and JT end the saved edit, as said.
  With `923e853` alone the question never came for one file: JF lost two unsaved inverts (U-JF); `d66afe1` added it.
  With `d320d22` a crop over an edit is refused, also over two inverts of the same size (X-JCA), with the crop as the
  only edit, which gets no question (X-JCE), after a save (X-JCG), on a teleported image (X-JVC) and with «Record undo
  levels» off (X-JCJ); the file stays 480x320 and the edit stays. Without an edit the crop is right (X-JCD, 408x248).
  The way out keeps the selection: «Reload image» + «Discard», then the crop, 408x248 (X-JCH); after a save, «Purge
  undo levels», then the crop (X-JCI, 408x240: QPV saved that JPEG on another block grid). «<<» and «>>» need
  nothing: `coreNextPrevImage()` asks before another image is shown (JY). The multi-threaded batches were not run
  (batches of two or three files run on one thread); they wait for their workers before they return
  (`WorkLoadMultiCoreHandler()` :39036), so the reload after them cannot meet a file being written (read).
- ✅ **D. «Purge undo levels» purges nothing on a saved edited image** (run IR.1): `MenuPurgeUndos()` (:17043) calls
  `terminateIMGediting()` (:17053), whose early return keeps the levels and `UserMemBMP`.
  **Fixed by Marius in `5e62818`**: the purge calls `terminateIMGediting("forced")`. With the fix (IR.1, IX): the purge
  freed `UserMemBMP` and both undo levels (live bitmaps 27 to 24); the viewport and the file kept the saved pixels; Undo
  then did nothing; a new invert started two new levels on the saved image, and its Undo went back to the saved pixels;
  showing photo-b left no edit behind.
- ✅ **E. Ctrl+V over an edited image leaks the edited image** (run IQ): `PasteClipboardIMG()` assigns
  `UserMemBMP := clipBMP` (:25664) before `wrapRecordUndoLevelNow(clipBMP)` (:25666), finding 1's mechanism at
  `2717350`, so finding 1's fix direction («as its other callers do») does not hold for this caller. Run IQ: photo-a
  inverted, not saved, photo-c pasted: the edited bitmap stayed alive, held by nothing, also after photo-b was shown.
  Every route was run again at `172d4e7` (lines there: :25669, :25671). `wrapRecordUndoLevelNow()` sees the paste
  equal to `UserMemBMP`, records a clone of it and disposes of the paste, so the edited bitmap is lost whenever the
  paste lands on an edited image: an unsaved edit (IQ), a saved one (IZ), an edited earlier paste (JB), with «Record
  undo levels» off (JA), and by the scanner route (JE, `PasteClipboardIMG("scanner", …)` called directly). Whether it
  is freed later depends on its maker: the end of the edit (`gdipObjectsTerminator("recordUndoLevelNow")`) frees only
  bitmaps whose maker's label contains «recordUndoLevelNow». The bitmap a tool made (IQ, IZ, JE) stayed alive after
  photo-b was shown, one full-size bitmap per paste, until the welcome screen (`resetMainWin2Welcome()`, the only
  sweep with no filter; read) or the exit; those of JA and JB were freed when the edit ended (JA.2, JB.5). Undo and
  Redo were right in every run (IZ, JB, JE). Not affected: a paste over an image with no edit (JD), over a huge image
  (JC: the FreeImage image is dropped, the paste gets no undo level, nothing is left behind), with nothing open
  (JB.1). The thumbnails branch leaks the same way when called directly (IY) and keeps the previous image's undo
  levels, but nothing reaches it (read): there Ctrl+V runs `MenuPasteHDropFiles()`, the three menus list the paste
  only outside thumbnails mode, the scanner returns, and a custom key runs only a function that the menus of the
  current mode list (`testFuncIsInMenus()`).
  **Fixed in `09d1448`**: `UserMemBMP := clipBMP` only in the branch without the undo record, so
  `wrapRecordUndoLevelNow()` takes the paste itself and frees the edited image (`corePasteClipboardImg()` and the
  scanner route already hand it over in the core format). With the fix the edited bitmap was freed at the paste: in
  IQ, IZ and JE one live bitmap fewer, also after photo-b was shown; in JA and JB one fewer until the end of the edit,
  the same after it. Undo and Redo gave the same pixels; JC, JD and IY matched their logs before it.

F to L turned up on 2026-12-13, while C was run again; their lines are at `4b3c360`, those of the fixes at `d320d22`.
F, G, H and L were fixed with C, on Marius's picks, and redone by Marius with it on 2026-12-14.

- ✅ **F. After a batch of «JPEG lossless operations», the image view keeps the old pixels of the shown file** (run JU):
  both batch routes end with an unforced redraw (`dummyTimerDelayiedImageDisplay(100)`, :94645 and :39144 in the
  multi-threaded handler), which reuses the bitmap in memory: with no edit at all, entry 1 flipped on disk still showed
  unflipped. **Fixed by Marius in `923e853`** (first in `cbb6c23`, reverted): the shown image is reloaded after every
  batch (`SetTimer, RefreshImageFile, -150` :94526); V-JU shows the flipped file. The files list's batches are O.
- ✅ **G. The files list's flips, rotations and crop transform the edited image's file and leave the old edit shown**
  (runs JX, JXB, JXC, JXD, JCC): Shift+H/V/0/9 in the thumbnails and the menu's «Flip image(s) horizontally» to «Crop
  image(s) to viewport selection» (`coreQuickImageFilesListActions()` :96497) never ask and never end the edit. A saved
  edit stayed over the flipped file (JX one file, JXB a batch from the thumbnails, JXD from the image view); an unsaved
  one stayed unflipped over the flipped file, so «Save image» would undo the flip (JXC); a crop applied the selection
  drawn over a 240x160 edit to the 480x320 file in proportion (T-JCC, 368x248 cut from another place). **Fixed by
  Marius in `923e853` and `f642557`** (first in `cbb6c23`, reverted), with the rules of C:
  `coreQuickImageFilesListActions()` (:96536) asks in the image view, for a batch, and in the thumbnails when the focus
  is on the edited file (:96547, N); after a batch, or after the edited file was transformed, it ends the edit
  (:96576). `BtnPerformSimpleProcessing()` and `batchSimpleProcessing()` return 1 only once past their confirmation, so
  panel 18 keeps its behaviour. The crop refuses while the image is being edited (:96544, `d320d22`, see C). V-JX,
  V-JXB and V-JXD end the saved edit and show the flipped file, V-JXC asks first, W-JXF and W-JXG (the focus on another
  file) neither ask nor end the edit, X-JCC refuses.
- ✅ **H. In the thumbnails, panel 12 fails on every focused JPEG once an image with alpha was viewed** (run JW): the
  single-file operation runs only when `currIMGdetails.HasAlpha!=1` (:94503), and in the thumbnails `currIMGdetails`
  describes the image last loaded in the image view, not the focused file: after an RGBA PNG, the flip of a focused JPEG
  ended with «The JPEG operation has failed. The file might not be a JPEG…». **Fixed by Marius in `923e853`**: the gate
  is gone (first in `cbb6c23` and `5b78297`, reverted). With the panel open over the edit, an erase, which sets
  `HasAlpha`, made the gate refuse the JPEG once «Discard» was answered (C-JHA on `cbb6c23`; at `4b3c360` the opening
  reloaded the file first, T-JHA). The transform itself refuses a file that is not a JPEG (`openStdIOU()` in the
  FreeImage fork checks the type before writing). V-JW and V-JHA flip the JPEG.
- ✅ **I. «Save» in the save question asked from the thumbnails opens the files list's save panel** (run JLS):
  `askAboutFileSave()` answers «Save» with `PanelSaveImg()` (:67208), which in the thumbnails opens «Save indexed files
  list» (`PanelSaveSlideShowu()`, :46852); the image is not saved. The same at `4b3c360`, where the question came when
  panel 12 opened, and on the fix of C, where it comes at «Perform operation». **Fixed by Marius in `d63fbd3` and
  `f642557`**: «Save» opens the image save panel (`PanelSaveImg("img-save")` :46867) after `MenuReturnIMGedit()` has
  shown the edited image (:67229, `f642557`, M). W-JLS opens it on the edited image; W-JLS2 and W-JXH (a batch from the
  thumbnails with the focus on another file) save the edited file and leave the others untouched.
- **J. «Discard» at panel 12's opening collapsed the selection, and «Crop image to selection» then cut the JPEG to 5x3
  px** (runs JCA and JCB at `4b3c360`; PH-JCA logs the crop's inputs): with two unsaved edits and a selection of
  40,40-440,280, the crop received 0,0-2,2, the relative coordinates 0 to 0.01, the floor of
  `capSelectionRelativeCoords()` (:80950); the selection had collapsed after the edit ended at the opening. Without an
  edit the same crop was right (PH-JCD, 408x248). Which call zeroed it was not traced; `defineRelativeSelCoords()` never
  saw an empty image size there (PH2-JCA). The fix of C removes this route, since the edit now ends after the crop
  (C-JCA and PF-JCA, 408x248), and the routes of the fix that end an edit while a selection is shown keep it (C-JN2, a
  batch; C-JY2, «>>» + «Discard», then a crop of photo-b, 408x248). Other places that end an unsaved edit and then use
  the selection were not checked. Marius's redo keeps this route closed (V-JCA, 408x248, before `d320d22`); since
  `d320d22` a crop over an edit is refused, and the way out keeps the selection (X-JCH: «Reload image» + «Discard»,
  then the crop, 408x248). Open: the cause.
- **K. Two more actions write over the edited image's file without ending the edit** (read): «Resize/rotate/crop» (panel
  18, `BtnPerformSimpleProcessing()` :104843) when its save dialog overwrites the file or a batch has no destination
  folder, and «Apply viewport colour adjustments» (Shift+U, `filesListApplyColors()` :96400), which ends with an
  unforced redraw too (:96473). Left as they are on Marius's pick, to be run first. Open.
- ✅ **L. A teleported image edited, then transformed from the thumbnails, stays shown** (runs JVT, JVB):
  `terminateIMGediting()` does not drop the FreeImage image of a teleported or huge image, and from the thumbnails
  `RefreshImageFile()` reloads nothing, so after «Discard» and the flip (one file, or a batch with it marked) the image
  view showed the old edited image with its three undo actions over the flipped file, at `4b3c360` (T-JVT) and on
  `cbb6c23` (C-JVT, C-JVB); in the image view the forced reload dropped it (JV). **Fixed by Marius in `923e853` and
  `f642557`** (first in `5b78297`, reverted): `terminateIMGediting("forced")` now ends a FreeImage edit (:17069): it
  frees the shown section, the huge undo levels and the shown bitmap, so the image view loads the file, and clears
  `currentImgModified` and `imgIndexEditing`. `923e853` asked for two FreeImage actions, and the teleport alone counts
  one: a teleported image without another edit stayed shown over the flipped file with `currentImgModified` at 1
  (V-JVT0, at `d63fbd3`; the same at `4b3c360`, T-JVT0), and a crop of a teleported JPEG left `currentImgModified` at 1
  (V-JVC). `f642557` takes one action: W-JVT0 shows the flipped file, W-JVC clears the flag; V-JVT and V-JVB show the
  flipped file.

M to O turned up on 2026-12-14, while Marius's redo of C was checked; their lines are at `d320d22`.

- ✅ **M. «Save» answered in the thumbnails wrote the edited image over the focused file** (run JXG, at `d63fbd3`): the
  image save panel, its «Save image» (`BTNsaveImgPanel()`) and `SaveClipboardImage()` take the file from
  `currentFileIndex`, which in the thumbnails is the focused entry. Photo-a edited twice, the focus on photo-b, Shift+H:
  the question named photo-a, «Save» opened the save panel for photo-b, and «Save image» wrote photo-a's edit into
  j-photo-b.jpg; QPV then held photo-b as the edited image. Before `d63fbd3` that «Save» opened the files list's save
  panel (I). **Fixed by Marius in `f642557`**: `askAboutFileSave()` shows the edited image first (`MenuReturnIMGedit()`
  :67229), as `ToggleThumbsMode()` does after its own question (:4848); W-JXH saves photo-a and leaves photos b and c
  untouched. Every caller of `askAboutFileSave()` stops on «Save», so the switch to the image view leaves none
  half-run (read).
- ✅ **N. The files list's flips, rotations and crop asked with the focus on another file, and «Discard» kept the
  edit** (run JXF, at `d63fbd3`): since `923e853` `coreQuickImageFilesListActions()` asked on every call; with the
  focus on photo-b, «Discard» flipped photo-b and kept photo-a's edit, and «Save» there led to M. **Fixed by Marius in
  `f642557`**: one file in the thumbnails asks only when the focus is on the edited file (:96547); W-JXF and W-JXG
  flip photo-b without a question and keep the edit.
- **O. After a files-list batch from the image view, or a flip from the thumbnails, the image view keeps the old
  pixels** (runs JXE, JNE): no edit, photos a and b marked, Shift+H in the image view: both flipped on disk, the view
  still unflipped (JXE); photo-a viewed, then panel 12 flips it from the thumbnails, then the image view: unflipped
  (JNE). The bitmap in memory is reused for a file changed on disk, F's mechanism through two more routes. The same at
  `4b3c360` (T-JXE, T-JNE); `5b78297` reloaded after the batch (C2-JXE), not after the flip (C2-JNE). With an edit that
  ends, the view is right (V-JXD). Left as it is (Marius).

P turned up on 2026-12-14, while findings 3, 4 and 6 were fixed; its lines are at `ed28778`.

- ✅ **P. «Resize image» unmarked every file after a resize** (run KD): `BTNimgResizeEditor()` ended with a silent
  `dropFilesSelection(1)` (:52359), there since the panel came in (`dfe4c8b`, 2022), as in «Create new image» (:56778);
  the clipboard paste (`PasteClipboardIMG()` :25692) does the same, and both still do. The resize's huge-image branch
  and the other edits keep the files' selection. Y-Kd: photos b and c marked, «Resize image» to 600x400, and no file was
  marked afterwards. **Fixed in `4d2506b`**, on Marius's pick («remove the unmarking, but make sure it doesn't break
  anything»): nothing that runs after a resize reads the marks: the save question, the save panel and its «Save image»,
  the quick-action bar's «Reopen panel», Undo and Redo, the shortcut contexts (read). Z-Kd kept both marks through the
  resize, Undo, Redo, panel 73 opened again (its sizes taken from the 600x400 image) and «Adjust canvas» to 300x200.

Q to T turned up on 2026-12-15, while findings 5, 7 and 8 were fixed; their lines are at `3cff556`.

- ✅ **Q. The fill tool and paste-in-place on huge images set the «Avoid clamping» of «Adjust image colours»** (read):
  `HugeImagesApplyCLRfxPasteInPlace()` (:22325), the fill branch of `HugeImagesApplyGenericFilters()` (:22487) and
  `livePreviewHugeImageFillSelArea()` (:19095) set the super-global `userImgAdjustNoClamp` from the paste-in-place
  Brightness and Contrast, as the huge pixelate did (finding 7, run KF.3). Panel 89's Apply
  (`AdjustColorsSimpleSelectedArea()` :17933, its huge-image branch :22653), its preview (:58084) and its batch
  (`coreFreeImageSimpleColorsAdjust()` :104698) then used that value until panel 89 was opened again; the fill preview's
  own call passes 0 and never used it. **Fixed in `bfb357e`**, on Marius's pick: the two colour passes keep their rule
  in a local (:22324, :22486 at `979ca54`), and the preview's line is gone. Not run: the fill tool and paste-in-place on
  huge images.
- ✅ **R. «Save image» of «Auto-crop» ran the batch over the marked files** (run KI): `BTNsaveAutoCroppedFile()` chose
  the batch when files were marked and the image shown was not a huge one (:103999), whatever layout the panel had been
  built with (finding 8 names the two). After «Next image» (`BtnNextImg()` :95223) had put photo-b, a normal image, under
  the single-file layout built on the teleported photo-a, «Save image» auto-cropped photos b and c on disk («Performing
  image auto-crop on 2 files»; both skipped, having no border) instead of cropping the shown image and opening the save
  panel. With «Save file[s] in the specified destination folder» unticked, the batch writes over the originals
  (`batchAutoCropFiles()`, read). **Fixed in `979ca54`**, on Marius's pick: the batch also needs the batch controls
  (:103994-:103996 at `979ca54`), the test of finding 8. On the fix KI computed the crop of photo-b and opened the save
  panel, the files untouched; the batch layout's «Process files» still runs the batch (KJ, as at `3cff556`).
- ✅ **S. «Add noise» ignored the alpha mask for plasma noise without transparency** (run KO): with «Allow transparency»
  off, `createPlasmaNoiseBitmap()` makes a 24-bit bitmap (:15570), and `QPV_SetBitmapAsAlphaChannel()` locks it as
  32-bit ARGB, so the alpha that the mask sets (:24809) is lost when the lock is released; nothing fails or is logged.
  KQ gave a 24-bit bitmap a black mask: its alpha stayed 255, where a 32-bit clone of it took 0. Run KO at `b2ec0f4`
  (log AH3-Ko), under a linear-gradient mask black on the left and white on the right: opaque plasma changed the left
  and the right 20 px of the selection by 241 per channel on average, as without the mask (KO.2, KO.4), where Gaussian
  noise changed them by 15 and 87 and opaque «weird noise» by 44 and 254 (KO.1, KO.5). Finding 5's shape went the same
  way until its fix (KL.5: 4300 pixels outside an ellipse). **Fixed in `bcee167`**, on Marius's request («convert the
  plasma to 32 bits first»): the mask first gives the noise the core 32-bit ARGB format (`convertBmpToCoreFormat()`
  :24799 at `bcee167`), a clone, as pastes and edits get it; the in-place `Gdip_BitmapSetColorDepth(…, 32)` answers
  NotImplemented under Wine (KQ), where it could not be checked. On the fix (AS3-Ko) opaque plasma changed the left by
  42 and the right by 241 (KO.2); the other cases kept their values.
- **T. On a rotated or curved selection, the filters draw their box back at fractional coordinates** (run KM.1; read for
  the other filters): `GetPathRelativeBounds()` (:25232) passes the path's world bounds on unrounded, and «Add noise»
  (:24814, :24821), blur and pixelate (`BlurSelectedArea()` :24211, :24228, :24381) and «Detect edges» (:24632, :24658)
  clone the box there and draw it back there, so GDI+ resamples it by the fraction. Where the shape touches the box's
  edge, its faded border shows inside the shape: three pixels at the rotated rectangle's tips lost alpha after the noise
  (KM.1 on `979ca54`; one at `3cff556`). Since finding 5's fix the noise no longer lets that border through outside the
  shape (KL). The sub-pixel shift of the rest of the box cannot be seen on photo-a's white. Open.

U turned up on 2026-12-15, while findings 9, 10 and 11 were fixed; its lines are at `7389e8f`.

- **U. The 2x preview of «Blur filters», «Radial blur» and «Pixelate» sits off-centre** (runs KR.7, KR.15): with the 2x
  preview the area is drawn at half size, but `getTinyPreviewAreaBitmap()` places it at the offset that centres the
  image at full size (`cX`, `cY` :88192-:88193), which is 0 for an image wider or taller than the box. tall-a, 300x1000,
  fills the left half of the box (KR.7: content from x 8 to 166 of 325), and mid-a, 500x600, its top-left (KR.15:
  254x304 of 325x395); normal and huge images alike, the latter since finding 11's fix. Open: Marius chose to keep it
  out of that fix.

## Checked and found correct

These come from the readers' notes and are read, unless marked run.

- The re-open timers (`SetTimer, Panel…` at :20321, :24104, :24106, :24147, :24154, :24376, :24509, :62448) are not
  dropped by the one-second guard in the normal flow: panels 26, 69, 78, 79 and 80 close with `BtnCloseWindow()` before
  any box, so `createSettingsGUI()` finds no panel to close. All but :62448 fire only after «Reopen panel».
- «Radial blur» and «Gaussian» (the switch between 26 and 69) are never refused: `BtnCloseWindow()` forces the close.
- The viewport click and drag of panels 26, 69, 78, 79, 43 and 44 move their preview area (:10230-:10242).
- Blur, radial blur, sharpen, edges and auto colours clip to the selection's path; QPV rotates paths within their box.
- `BtnResetBlendMode()` covers every panel here that has a blend mode.
- No super-global is used as a silent local in the forty functions of the filter panels scanned for it.
- The huge-only «I», «A», «A» boxes of panel 78 are panel 89's colour options, not those of the viewport: they do not
  touch «Adjust viewport image view» (panel 10).
- `ChangeImageCanvasSize()` frees its objects on every exit; `batchAutoCropFiles()` locks each destination name;
  `coreAutoCropFileProcessing()` frees its bitmaps on every exit; the shapes manager's thumbnails free theirs.
- Names typed in the shapes manager are cleaned (`filterFileName()`) and an overwrite asks.
- The other callers of `terminateIMGediting()` (2026-12-13, lines at `3448b73`) leave no saved edit behind: «Close image
  and files list» and the teleport to FreeImage free it (run IR.2, IR.3); `renewCurrentFilesList()` and
  `RefreshImageFileAction()` set `currentImgModified := 0` first; `SortFilesList()` clears `imgIndexEditing` after the
  sort; the slideshow ends the edit at its next image; `DeletePicture()` keeps the deleted image in memory on purpose;
  the rest restart or quit QPV. Not run: `doOpenStartFolder()` and `coreShowTheImage()` (with «Attempt to minimize memory usage»).
  Since `9fc27cf` (Marius) «Close image and files list» and the teleport call `terminateIMGediting("forced")`, so they
  end a saved edit themselves; IR at `9fc27cf` gave the same results as before it (Q-Ir).

## Decisions to make before fixing

1. **Finding 2.** Drop the call to `WriteSettingsImageProcessing` from panel 73 (it has its own writer), or read those
   settings first? Seen in passing A raises the same question.
2. **Finding 6.** Should panels 28 and 73 ignore marked files altogether, since they edit only the viewport image?
   **Settled, 2026-12-14:** yes, in `b8cbffe`; panel 73 no longer unmarks the files after a resize either (seen in
   passing P, `4d2506b`).
3. **Finding 13.** Ask «save changes?» before a new image over GDI+'s limits, as the huge-image branch does, or refuse
   it while the image has unsaved edits? Small thing d is the same box.
   **Settled, 2026-12-15:** Marius's `3e4bd4d` asks it for every new image; one edit is still dropped without a
   question, by `askAboutFileSave()`'s rule for all its callers, left as it is (his pick).
4. **Finding 16.** Convert the coordinates when the mode changes (`updateUIselEditsPropPanel()`), or is the reset meant?
   **Settled, 2026-12-15:** convert, in `fd1e612`.
5. **«In Blur» / «Emboss» of «Detect edges»** (read): with a blend mode the slider also sets how many times the filter
   and blend repeat, 1 to 10 (:24540; the preview at :24845). Keep the double meaning, or give it its own control?
6. **Shared variables** (read): Pixelate's «Blur radius» is the X of «Blur filters» (`blurAreaAmount`); «Add noise»
   uses their Blur Y and «Equal X/Y»; the origin of «Radial blur» (`tinyPrevAreaCoordX/Y`) is reset by 26, 78, 79, 43
   and 44 when they open (:54965 and the like), and is not scaled when the Apply shrinks an image over 536 MP (:24443).
   Give them their own variables? On a huge image 26 also forces «Invert» and the mask off and 79 forces its mode to
   «Default» although both Apply buttons convert the image first, and «Pixelation mode» names other filters under the
   same saved index on normal and huge images.
7. **«Load» in the shapes manager** (read): it replaces a drawn freeform path and the «Last temporarily saved» copy
   without asking (:52782-:52817). Keep it, or keep the drawn path somewhere first?

## How this was checked

Two helper agents read the panels, one the seven filters, the other the transform panels and the three helpers; I read
the shared plumbing. Every finding of theirs reported here was read again at its lines before it went in, and every
line cite was checked against its source line. The small things come from their notes and mine; what they say beyond
the cited lines is the reading of whoever found them; a, c and d were run. The runs are mine. Every press of a panel
button in the runs went through a posted click, which also reaches a greyed button; IK.4 logs the buttons' state for
small thing c, and the other Apply buttons pressed have no greying rule or were enabled by the values set.

The kit is `.claude/scratch/image-editing-panels-2026-12-12/`, a copy of the kit of small-h-leaks-2026-12-12 with this
audit's batches in `tests-ie.ahk`. `run.sh <tag> <test function>` copies the app with the repo's DLLs, deletes
`PanelOptions` from the registry, appends the tests through `patch-pr.py` (OSD messages, tooltips and journal errors
become log lines) and makes the test images with `mkimages.py` (480x320 photos; 200x100 greys of 100 and 200; with
`QPV_HUGE=1`, 200100x300 TIFFs that open in huge-image mode). `run-batches.sh <prefix> <tests...>` runs them in turn.
Logs are in `results/H-<batch>.txt`. Wine is the FreeImage fork's private one, on a copy of its prefix.

Batches (the function is `testI<letter>`), all at `2717350`:

- **H-Ia**: every opener on a normal image, on a list whose shown file is broken, on a teleported image (findings 11;
  small things a, c).
- **H-Ib**: `ImageGetResizedRect()` inside and past a 480x320 FreeImage image; the blur previews at image quality 0
  and 1 (11).
- **H-Id** (`QPV_HUGE=1`): the down-scale question with panels 43, 79 and 69 (9, 11).
- **H-Ic**: canvas margins, the saved rotation loaded by panel 18, marked files in panels 28 and 73 (3, 4, 6).
- **H-Ie**: «Create new image» over an edited image, twice (1).
- **H-If**: settings saved by opening panel 73, by auto-crop on a teleported image and on a normal one (2, 8, 12).
- **H-Ig**: noise in a rotated rectangle and in a cavity, auto colours «Both» and two Undos, edges after the «?» box,
  marked files in panel 73 (5, 10, 9, 6).
- **H-Ih**: the changed area of noise and of «Invert colours» in the rotated rectangle (5).
- **H-Ij**: huge-image pixelate with colour adjustments at opacity 255 and 128 (7, 11).
- **H-Ik**: a new image over the side limit over an edited photo; the cavity under «Invert colours» and under noise;
  the bitmaps after two Creates; the broken file again, logging the buttons' state (13, 5, 1; small things c, d).
- **H-Il**: the makers of the bitmaps left by two Creates, before and after another image is shown (1).

Finding 1 was run again on 2026-12-13 with three more batches in `tests-im.ahk`: IM (edit, «Save image», Create, Undo,
Redo), IN (two edits, «Discard» in the «save?» box) and IO (edit, «Save image», two Creates). Logs **M-I?** are IE, IL,
IM, IN and IO at `9c7da5c`; **F-I?** are the same and IK on the fix (`run.sh <tag> <test> <source .ahk>`).

Seen in passing B to E were run with eight batches in `tests-ip.ahk`: IP (saved, «Remove index entry», invert, Undo,
Redo, «Save image»), IQ (Ctrl+V over an edited photo), IR (after a save: «Purge undo levels», «Close image and files
list», the teleport), IS (saved JPEG, «Flip horizontally», invert), IT and IU (the controls of IP and IS without the
save), IV (thumbnails: another entry removed, then the edited one, saved and not), IW (two `terminateIMGediting()`
calls on the saved file, then another file). Logs **N-I?** are IP to IW at `3448b73`; **G-I?** are IP, IT, IV, IW, IQ,
IR, IS and IM to IO with the fix of B; IQ, IR, IS and IM to IO matched their logs before it. **P-Ir** and **P-Ix** are
IR and IX (after a save: «Purge undo levels», the file, Undo, invert, Undo, another file) at `5e62818`, the fix of D;
IR.2 and IR.3 matched G-Ir. **Q-Ir** is IR at `9fc27cf`, which forces the end of the edit in «Close image and files
list» and the teleport; it matched P-Ir. E was run again with seven more batches: IY (thumbnails mode, called
directly), IZ (paste over a saved edit, Undo, Redo), JA («Record undo levels» off), JB (paste over an edited paste,
Undo, end of the edit), JC (paste over a huge image), JD (paste over an image with no edit, Undo, Redo), JE (the
scanner route, called directly, Undo). Logs **R-I?** and **R-J?** are IQ and these seven at `172d4e7`; **S-I?** and
**S-J?** the same with the fix of E. The JPEGs come from PIL
(`mkjpegs.py`): GDI+ under Wine does not write JPEG.

C and F to K were run on 2026-12-13 with the batches of `tests-jf.ahk` (`mkjpegs.py` also makes `jpegs3`, three JPEGs,
and `jpegalpha`, an RGBA PNG beside a JPEG): JF, JG and JH (two unsaved edits, the question answered «Discard»,
«Cancel», «Save»), JI to JL (the thumbnails, the focus on another file or on the edited one, saved or not), JM to JT
(batches with the edited file marked or not, saved or not, from the image view and from the thumbnails), JU (a batch
without an edit), JV (a teleported JPEG), JW (the alpha gate), JX, JXB, JXC and JXD (the files list's flip), JY
(«Auto-crop selection», the panel closed, «>>»), JZ (the view rotated), JCA, JCB and JCC (crops over an edit of the same
size and of another), JCD (a crop without an edit), JAO («Active file only»), JLS («Save» from the thumbnails). Logs
**T-…** are IS, IU and these at `4b3c360`, **C-…** the same on the fix of C; **PH-…** and **PF-…** are JCA and JCD with
the crop's inputs logged, at `4b3c360` and on the fix. The box answers are queued before each press, as in IN.

After a second review: JN2 and JY2 (a selection through a batch and through «>>» + «Discard», then a crop), JVT and JVB
(a teleported image edited, from the thumbnails, one file and a batch), JVC (a crop of a teleported JPEG), JHA (an erase
and an invert, then a flip), JO1 (one unsaved edit, its file not marked). Logs **T-…** of JHA, JVT and JO1 are at
`4b3c360`, **C-…** on `cbb6c23`, **C2-…** on `5b78297` (IS, JF, JI to JM, JQ, JU, JV, JVB, JVC, JVT, JW, JX, JXB, JXC,
JCA, JCB, JAO and JHA), both reverted; **PH2-JCA** logs `defineRelativeSelCoords()` calls with an empty size, at
`4b3c360`.

Marius's redo of C was run on 2026-12-14 with the same batches and thirteen more: JVT0 (the teleport alone, one
FreeImage action), JXE (a files-list batch without an edit, from the image view), JXF and JXG (the files-list flip with
the focus on another file, the question answered «Discard», and «Save» then «Save image»), JXH (the same as a batch,
«Save» then «Save image»), JLS2 (JLS, then «Save image» and the files read back), JNE (no edit: panel 12's flip from
the thumbnails of the image last viewed), JCE (a crop as the only edit), JCF (the files-list crop with the focus on
another file), JCG (a crop after a save), JCH and JCI (the ways out: «Reload image» with «Discard», «Purge undo levels»
after a save, then the crop), JCJ («Record undo levels» off, then the crop). **U-JF** is at `923e853`; **V-…** at
`d66afe1` (IS, IU, JF to JT, without JH) and `d63fbd3` (the rest, and JH); **W-…** at `f642557`; **X-…** at `d320d22`;
**T-JXE**, **T-JVT0** and **T-JNE** at `4b3c360`; **C2-JXE**, **C2-JVT0** and **C2-JNE** on `5b78297`. `cmp-u.sh`
compares two logs with the bitmap handles, the ticks and the kit's paths masked.

Findings 3, 4 and 6 were run again on 2026-12-14 with the batches of `tests-kc.ahk`, each case on a freshly loaded
photo-a: KA (margins mode: Top 50; Left 20; «Edges margin» 10; 11; Top 7, Left 5, Right 3 and Bottom 9; Top 50 with a
background colour; `kcPlace()` finds the image by its red top-left and blue bottom-right corners), KB (a rotation of 90°
and of 30° read by panel 18, then panel 28 in W x H mode; panel 4 as the control), KC (photos b and c marked: panel
28's boxes and toggles, panel 73's «%» toggle and «Resize image»; panel 4 as the control) and KD (73's resize with the
files marked, Undo, Redo, 73 and 28 opened again; seen in passing P). Logs **Y-K?** are at `ed28778`, **Z-K?** on the
text of `4d2506b`; the start-up «Error loading INI settings» journal lines vary from run to run and were left out of
the comparisons. That text loaded cleanly on the stock interpreter, with `/iLib` and in full.

Findings 5, 7 and 8 were run again on 2026-12-15 with the batches of `tests-ke.ahk`, each case on a freshly loaded
image: KE (Gaussian noise and «Invert colours» in the white rectangle of photo-a rotated by 30°, with a cavity of 0.5,
with both; an ellipse with and without a cavity; the plain rectangle; «weird noise» in the rotated rectangle), KK (the
pixels the noise changes inside and outside the set «Invert colours» changes in the same selection, nine cases, modes 2
and 3 without transparency among them), KL (the pixels outside that set again, with their largest channel change and
their alpha: rotated rectangles and ellipses, plasma with and without transparency), KF (IJ, and a ticked «Avoid
clamping» with the paste-in-place sliders at 0), KFB (KF with «Contrast» -50, under both settings of the paste-in-place
sliders), KG (IF.2; a normal image with files marked and a teleported one without; «Next image» under the open panel),
KH (the next batch opening after the blanks), KI («Save image» of the single-file layout over a normal image with files
marked), KJ («Process files» of the batch layout), KM (alpha inside and outside the invert's set: the rotated rectangle
and ellipse, and a freeform pentagon plain, rotated, with a cavity and with opaque plasma) and KN (the batch layout's
four controls changed without their g-labels, then the updater run). Logs **AH-…** are at `3cff556`; **AF-…** on the
first text of the fixes, the same as `979ca54` for 7, Q, 8 and R, with finding 5 then fixed by a wider carve; **AC-Kk**
and **AC-Kl** on that text with the path clip added; **AG-Ke**, **AG-Kk**, **AG-Kl**, **AG-Km** and **AG-Kn** on
`979ca54`. Both fix texts loaded cleanly on the stock interpreter, with `/iLib` and in full.

Seen in passing S was run on 2026-12-15 with two more batches: KO (a linear-gradient alpha mask, black on the left, over
Gaussian noise, plasma with and without transparency and opaque «weird noise», and plasma without the mask; the mean
change per channel of the left and right 20 px of the selection) and KQ (a 24-bit bitmap converted in place and cloned
to 32-bit ARGB, each then given a black mask). Logs **AH3-Ko** are at `b2ec0f4`, **AS3-Ko** on the text of `bcee167`,
**AS-Kq** a probe that calls the functions directly. The text of `bcee167` loaded cleanly on the stock interpreter, with
`/iLib` and in full.

Findings 9, 10 and 11 were run again on 2026-12-15 with the batches of `tests-kr.ahk` and the images of `mkkr.py`
(tall-a, 300x1000; cast-a, 400x300, of low contrast with a warm cast; big-a, 800x900; mid-a, 500x600): KR (the previews
of 26, 69 and 78 on photo-a and tall-a, normal and teleported, with and without the 2x preview, each read from its
control with `STM_GETIMAGE` and saved), KR2 (the same on big-a and mid-a, and big-a with the preview area at its far
corner), KR3 (the noise previews of 43, 44 and 79 on photo-a and big-a), KS (panels 43 and 44 applied 300 ms after the
«?» box or after `lastLongOperationAbort` was set by hand, and alone; panel 79 as the control; the quick bar's buttons
listed in touch-screen mode, where it shows) and KT («Both» on the greys with Undo and Redo, after an invert with and
without «Minimize memory usage», with «Record undo levels» off, and on cast-a in four selections, each result saved),
KT2 (the other callers of `PolarRectSelectedArea()`: «Image contrast» and «RGB levels» alone in four selections and both
polar transforms, each result saved) and KU (ID's down-scale route for 43 and 79, the quick bar logged); ID and KU ran
with `QPV_HUGE=1`. `krcmp.py` compares the previews of a normal image with those of its teleported twin. Logs **AT-…**
are at `926a8d1`; **V1-…** on the first text of the three fixes, which differs from the committed one by two comment
lines; **V2-Kt** on the other fix of finding 10 (both passes on the crop); **FX-…** on the text of `7389e8f`. The texts
of `973d892`, `5f80f45` and `7389e8f` loaded cleanly on the stock interpreter, with `/iLib` and in full.

Findings 13, 15, 16 and 17 were run again on 2026-12-15 with the batches of `tests-kv.ahk` and the images of `mkkv.py`
(wide-a, 15000x80): KV (photo-a inverted once or twice, then «Create new image» at 200100x10 and at 300x200, the save
question answered «Cancel», «Discard» or «Save»; with «Minimize memory usage»; a new image made with no list open), KW
(a freeform pentagon saved with cavities from 0.3 to 0.95 and read back by «Load», the restore of the last shape and
«Last temporarily saved»; the gallery thumbnails' dark pixels; «Invert colours» in the pentagon; run with
`QPV_RESCOPY=1`, which gives the app its own copy of `resources`), KX («Coordinates mode» changed while the boxes drive
the selection, on photo-a and wide-a, then a value typed; the boxes written by `updateUIselEditsPropPanel()`, as a
conversion would write them), KY («Blur filters» with «Equal X/Y» unticked: «Proceed»'s state, and the red block's
spread in the image and in the saved previews, measured by `kyprev.py`) and KZ (the soft edges' width, on a copy of the
source that logs it, made by `mkprobe-kz.py`). Logs **HD-…** and **HD2-…** are at `cd39664` (HD2-Kx and HD2-Ky with the
cases KX.4, KX.5, KY.9 and KY.10 added); **FX2-…** are on the text of `c23c275`, and FX2-Kr is batch KR on it,
compared with FX-Kr by `pagecmp.py`. After a review of those commits: KXB (two selections past the top-left edge with
«Limit selection to image boundaries» off; the panel opened again after «Percentages»), KXC (a negative X1 typed in
each unit, the limit on and off) and KYB (the blur mode list after «Dissolve» and «Blur (GDI+)» are chosen with X at
0); logs **HD3-…** and **HD4-…** are at `cd39664`, **FX3-…** on the text of `c23c275`, **FX4-…** on that of `8332bb7`,
where FX4-Kx is batch KX again. The texts of `2bb5f59`, `fd1e612`, `c23c275` and `8332bb7` loaded cleanly on the stock
interpreter, with `/iLib` and in full.

Not run: findings 14 and 18, the small things marked «read»; anything on Windows. Under Wine, colour effects applied
through GDI+ change no pixel, so the colour adjustments of the blur panels on normal images could not be measured
(finding 7 compares with them by reading). Panel 72 keeps its shapes in the repo's tracked `resources/vector-shapes/`
(the kit links `resources` to the repo), so no run used its Save, Rename or Delete. IC.1.2, IC.2 and IC.3 ran on the
image the step before had changed (`prShow()` does not reload the image already shown); each step says which.

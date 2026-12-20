# Live image-editing panels audit, 2026-12-08

Scope: the fifteen panels QPV opens as live image-editing tools (`createSettingsGUI(…, isImgLiveEditor=1)` :28355),
with what their controls, previews and Apply run, and the plumbing they share:

- 23 «Fill shapes in selected area» (`PanelFillSelectedArea()` :53037), 25 «Erase selected area» (:53965), 68 «Fill
  behind image» (:54014), 65 «Draw shapes in selected area» (:53290), 30 «Draw parametric lines» (:53597);
- 24 «Paste in place» and 31 «Advanced live transform» (`MainPanelTransformArea()` :49924), 32 «Insert text in image»
  (:59575), 81 «Generate symmetries» (:53801), 55 «Desaturate selected area» (:53753), 74 «Adjust image colours
  (legacy)» and 10 «Adjust viewport image view» (one builder, `coreColorsAdjusterWindow()` :94500), 89 «Adjust image
  colours» (`PanelAdjustColorsSimpleWindow()` :94704);
- 64 «Brushes tool» (`PanelBrushTool()` :46956), 66 «Colour bucket tool» (`PanelFloodFillTool()` :53906), 70 «Define
  alpha mask» (`PanelSoloAlphaMasker()` :53178), and the alpha-mask tabs that panels 23, 24/31, 32, 70, 74 and 89 add
  (`uiADDalphaMaskTabs()` :59710, `updateUIalphaMaskStuff()` :49458, `generateAlphaMaskBitmap()` :15585);
- the shared plumbing: `createSettingsGUI()`, `CloseWindow()` :102695, `applyIMGeditFunction()` :6170,
  `corelivePreviewsImageEditing()` :6261, the collapsed widget (`CreateCollapsedPanelWidget()` :26702,
  `toggleImgEditPanelWindow()` :94449), `BTNopenPrevPanel()` :53235, `openPreviousPanel()` :27922,
  `quickBarUndoReopen()` :27965, and the menus shown while a live tool is open (`InvokeMenuBarEditorFile()` :69508,
  `BuildImgLiveEditMenu()` :72412, `createMenuLiveTools()` :72197).

Line numbers are `quick-picto-viewer.ahk` on `development` at `532e39e`. The audit changed no code.

Thirty-three findings, a list of small things and one thing seen in passing. Each one says how it was checked: **run**
means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means it follows from
the code and was not run. Every finding was run; parts of findings 21, 23, 28, 32 and 33 are read. Nothing was run on
Windows. Each run carries a tag such as EC.2 or EH.4: the two letters name
its batch (listed under «How this was checked»), the number its step in the batch's log.

**Status, 2026-12-08.** Findings 1 to 4 are fixed, on Marius's answers to four questions asked before the fixes (none of
the decisions below concerned them): finding 1 in `11d6093`, finding 2 in `2ed07c5`, finding 3 in `621a0e1`, finding 4 in
`bce1f69`. Before the fixes the four were run again at `70ba4f4`, whose `quick-picto-viewer.ahk` is that of `532e39e`,
with a second kit (batches Q and R, under «How this was checked»), and held as written. Those runs also took up what the
first ones had left out: the Apply of panels 55 and 74 with files marked (finding 1 had been run on the selection only),
the batch with the link off, a «Fill behind» tick left by a 32-bit image with alpha (**RGBA**) reaching a 24-bit one, and
huge images opened from disk. Each of the four ends with what changed and its runs.

**Status, 2026-12-09.** Findings 13, 14, 16 and 17 are intended, not bugs, in Marius's view; each ends with that status,
and decision 5 is settled with finding 16. Marius fixed findings 15, 21 and 27 in `9002b43` and finding 11 in `22549b5`,
each as the report proposed (for 15 and 21, the first option of decisions 4 and 7, now settled); `9002b43` also removed
the settings writer's half of finding 4's fix (under finding 4). Those changes were read at `22549b5`, not run. Finding 5
is fixed in `2937754`, on Marius's answer to decision 2 (the whole image); it was run again before the fix, at `838307a`,
with a third kit (batches B1 and B2, under «How this was checked»), and ends with what changed and its runs. Open:
findings 6 to 10, 12, 18 to 20, 22 to 26 and 28 to 33, the small things and seen in passing A. Line numbers stay those
of `532e39e`, except in the status notes, which cite the commit they name.

**Status, 2026-12-09, later.** Findings 6 to 10 were run again at `c4f1aae` before any change, with a fourth kit (under
«How this was checked»), and held as written; finding 7 has a second case, and finding 9 does more harm than written
(both under their findings). Marius then answered the questions on them: finding 6 is fixed in `4f5ba9c`, finding 7 in
`5dc6290` (decision 1, now settled), finding 8 in `3562078` and finding 9 in `59407d7`; finding 10 is intended, not a
bug, in his view. Each ends with what changed and its runs; none was run on Windows. Seen in passing B to D are new.
Open: findings 12, 18 to 20, 22 to 26 and 28 to 33, the small things and seen in passing A to D.

**Status, 2026-12-09, evening.** Findings 12, 18, 19 and 20 were run again at `3baa27f` before any change, with a sixth
kit (under «How this was checked»), and held as written; finding 18 does more harm than written, finding 19 has a second
line and finding 20 an Offset Y case (each under its finding). Marius then answered four questions: finding 12 is fixed
in `4005f65` (decision 3, now settled), finding 18 in `2b4f1e4` (decision 6, now settled), finding 19 in `0cdd83c` and
finding 20 in `dc3e106`. Marius's `633fadb`, which came in meanwhile, touches none of their code: the four fixes were
built again over it and their batches run again on those texts, with the same results. `633fadb` changes the «Airbrush
mode» of the alpha-mask tabs (finding 24); it was not run, and finding 24 stays open here. Each of the four ends with
what changed and its runs; none was run on Windows. Seen in passing E and F are new. Open: findings 22 to 26 and 28 to
33, the small things and seen in passing A to F.

**Status, 2026-12-09, night.** Findings 22 to 26 were run again at `48e19e2` before any change, with a seventh kit
(under «How this was checked»). Findings 22, 23, 25 and 26 held as written; finding 23's welcome-screen case, read
before, held in a run too, and the finding has two more cases (under the finding). Finding 24 was already fixed by
Marius's `633fadb`, and the run confirms it. Marius then answered four questions: finding 22 is fixed in `86feb8c` (the
second colour only), finding 23 in `3ff0d2a`, finding 25 in `02f29b3` and finding 26 in `b9c69b4` (decision 8, now
settled); seen in passing G is new and, on his answer, fixed in `3963341`. Each ends with what changed and its runs;
none was run on Windows. Open: findings 28 to 33, the small things and seen in passing A to F.

**Status, 2026-12-09, late.** Marius could not reproduce finding 28. Run again at `09cd33b` with an eighth kit (under
«How this was checked»), it held only in part. Its read half, that the panel's slider keeps the old value, was wrong:
the toolbar sliders' `dummy` handler marks them as twins that the panel's slider follows. Its saving half holds only
when nothing else in the panel changes before it closes. The finding is corrected, and on Marius's answer fixed in
`c07cb4a`; not run on Windows. Seen in passing H is new. Open: findings 29 to 33, the small things and seen in passing
A to F and H.

**Status, 2026-12-10.** Marius reported that the «Paint mask» tab does not save or restore its settings in some panels.
Run at `a4d9864` with a ninth kit (under «How this was checked»), finding 29 proved wider than written: panel 74 reads and
saves none of the settings of its two alpha-mask tabs, the grey among them. Two more defects came up, now findings 34
(the grey gets lighter each time painting ends) and 35 (panels 23 and 32 lose the mask brush's opacity when the toolbar
is shown). On Marius's answers, finding 29 is fixed in `67546fd`, finding 34 in `a8033a0` and finding 35 in `2b02696`.
Marius's `185b1d2`, which came in meanwhile, touches none of their code: the three fixes were built over it and run on
those texts. Each ends with what changed and its runs; none was run on Windows. Seen in passing I to K are new; I, which
the fixes of findings 29 and 35 widen, is decision 11. Open: findings 30 to 33, the small things, seen in passing A to F
and H to K, and decisions 9 to 11.

**Status, 2026-12-10, afternoon.** Marius answered decision 11: painting's end gives the brush tool back the colours
and opacities it had when painting started; which colour is active stays shared, as the brush type is (finding 16).
Seen in passing I was run again before the change, at `bab977b`, whose `quick-picto-viewer.ahk` is that of
`2b02696`, with a new batch of the ninth kit (E, under «How this was checked»), and held in panels 70, 74 and 89,
through the close button too, and in the registry after an exit with painting on. It is fixed in `ce2a8f3`; not run
on Windows. Open: findings 30 to 33, the small things, seen in passing A to F, H, J and K, and decisions 9 and 10.

**Status, 2026-12-10, evening.** Findings 30 to 33 were run again at `10c397f` before any change, with a tenth kit
(under «How this was checked»), and held as written. Finding 30 does more harm than written: the next tool that starts
from `UserMemBMP` erases the stroke left out. Finding 32 is wider: with «Limit memory usage» on, the whole mask leaks
at every preview frame, in panel 70 and in the masker every live tool's preview uses. Finding 33's expanded canvas,
read before, held in runs, and on a freshly opened image Undo cannot remove it (each under its finding). Marius's
`1ac80da`, which came in meanwhile, touches none of their code; the fixes were built over it. On Marius's answers,
finding 30 is fixed in `89af70b` (decision 9, now settled), finding 31 in `aba041c`, finding 32 in `73814f3` and
finding 33 in `803917a`. Each ends with what changed and its runs; none was run on Windows. `1ac80da` fixes seen in
passing C. Seen in passing L and M are new. Open: the small things, seen in passing A, B, D to F, H and J to M, and
decision 10.

**Status, 2026-12-12.** Small thing h was run again at `1da5a02` before any change, with an eleventh kit (under «How
this was checked»), and held. The parametric lines leak at every preview frame too, the flood fill's leak takes only an
exact fill clicked on the fill colour, and the paste's leaks on one exit only (under the item). Marius's `44f0a9b`,
which came in meanwhile, touches none of its code; the fixes were built over it. On Marius's answers, small thing h is
fixed in `e09a232` to `7a5891d`, one commit a leak; not run on Windows. On his request, the false
«prepareSelectionArea() failed» journal error those runs showed is fixed in `efd3053` (under the eleventh kit). Open:
the small things other than h, seen in passing A, B, D to F, H and J to M, and decision 10.

**Status, 2026-12-13.** Seen in passing K and L were run before any change, with a twelfth kit (under «How this was
checked»): at `6959993`, whose fill panel saved its pattern under a name ending in a space, which stopped every read of
its settings, with that name corrected in the kit's copy as Marius's `3e4bd4d` then did; and at `3e4bd4d`. K is wider
than written: after the toolbar is shown again, the toolbar keeps the line tool's opacity. L held only for the canvas:
the failures it names leave the selection where a success does, and the failures that reach the selection restore put
back a wrong one (under each item). The runs also showed seen in passing N and O, new. On Marius's answers, K is fixed
in `578a914`, N in `8e44234` and L in `5e4c895`; not run on Windows. Open: the small things other than h, seen in
passing A, B, D to F, H, J, M and O, and decision 10.

**Status, 2026-12-13, later.** The open small things were read again at `c7630d6`, with every commit Marius made since
`532e39e`; nothing was run. Three are fixed by Marius: b in `6959993` and `3e4bd4d`, e and f in `1ac80da`. `1ac80da`
also drops the second mnemonic of small thing a, whose wrong check stays (under each item). Open: the small things a,
c, d, g and i to r, seen in passing A, B, D to F, H, J, M and O, and decision 10.

**Status, 2026-12-14.** Marius reported that the insert-text preview ignores the alpha mask, which alpha painting
shows. Run at `169384b` with a thirteenth kit (under «How this was checked»): the preview built the mask at the
selection's size for a bitmap the size of the text box, which `QPV_SetBitmapAsAlphaChannel()` refuses, so the mask showed
only for a box past the window's edge. It is fixed in `201f7f4`: a gradient mask read 18 to 237 across the box in the
preview, 19 to 239 after Apply. The alpha masker behind that preview kept stale results: finding 36, new, fixed in
`a968b74`. On Marius's answer, `312bfff` turns the mask off when panel 32 opens on a huge image, whose Apply applies
none. The three are pushed, on his request; not run on Windows. Open: the small things a, c, d, g and i to r, seen in
passing A, B, D to F, H, J, M and O, and decision 10.

## Terms

- **A live tool**: a panel opened with `isImgLiveEditor=1`. It draws its effect over the image in the viewport (the
  **preview**) and changes the image only at **Apply**. Panels are named here by their ID, the value of `AnyWindowOpen`
  while they are open (23 is the fill panel).
- **Huge-image mode**: the image held by FreeImage (`viewportQPVimage.imgHandle` set) instead of GDI+. QPV uses it for
  images beyond GDI+'s limits; «Convert / teleport viewport image to FreeImage» (`MenuPerformTeleportToFIM()`) puts any
  image in it, which is how the runs reached it. Its undo keeps rectangles of the image (`recordUndoLevelHugeImagesNow()`);
  the **huge undo history** is the list of those.
- **Saved, read back**: the panels keep their options under `HKCU\Software\Quick Picto Viewer\PanelOptions`. `RegAction(1,
  name)` writes one (**saved**); the panel's `ReadSettings*()` reads them when it opens (**read back**), clamped to a
  range. A setting that is never saved returns to the script's start-up value at the next start.
- **A submit**: `Gui, Submit` copies each control's value into its variable. A panel's `updateUI*()` handler does it at
  every control change, and its write timer then saves the options.
- **The alpha-mask tabs**: the «Alpha mask» and «Paint mask» tabs that `uiADDalphaMaskTabs()` adds to a panel; the second
  one turns on painting of the mask with a brush (**alpha painting**).
- **Marked files**: files selected in the files list (`markedSelectFile>0`), which some panels process as a batch.
- **A dab**: one stamp of the brush; a stroke is a row of dabs along the mouse's path.
- **MP**: megapixels, millions of pixels.
- **The kit**: the test scripts in `.claude/scratch/edit-panels-audit-2026-12-08/` that start the real app under Wine,
  drive it and log what it does (under «How this was checked»).

## Summary

| # | Finding | Panel | Harm | Checked | Status |
|---|---------|-------|------|---------|--------|
| 1 | With files marked in the list, «Desaturate» and «Adjust image colours (legacy)» replace the selection with the whole image, and Apply edits the whole image | 55, 74 | high | run | **fixed**, `11d6093` |
| 2 | «Link RGB thresholds» is ignored by the huge-image Apply and by the batch: only red is thresholded | 89 | high | run | **fixed**, `2ed07c5` |
| 3 | «Fill behind image» on a huge image without alpha leaves «Fill behind» ticked and greyed; every fill on huge images is then refused | 68, 23 | high | run | **fixed**, `621a0e1` |
| 4 | After «Random patterns» or «Texture», the fill panel on a huge image blanks «Shape fill mode» and saves the blank; fills then go wrong on any image | 23 | high | run | **fixed**, `bce1f69`; writer's half removed by Marius, `9002b43` |
| 5 | Huge-image brush: Undo restores only the selection's box; strokes outside it stay | 64 | high | run | **fixed**, `2937754` |
| 6 | Huge-image transform with «Erase the initially selected area»: Undo cannot bring the erased area back | 31 | high | run | **fixed**, `4f5ba9c` |
| 7 | On a huge image, the viewport colours, legacy colours and symmetry panels convert the image to GDI+, drop its undo history, and do not open | 10, 74, 81 | medium-high | run | **fixed**, `5dc6290` |
| 8 | The brush angle's randomizer pins every positive angle to 0° | 64 | medium | run | **fixed**, `3562078` |
| 9 | Setting the brush's symmetry centre blanks the cloner's source X | 64 | medium | run (the offsets), read (the DLL's use) | **fixed**, `59407d7` |
| 10 | Insert text on a huge image leaves roundness at 33 and drops the selection's rotation and cavity | 32 | medium | run | **intended**, not a bug (Marius) |
| 11 | «Gradient tiling mode» is saved under a wrong key; tiling 2-4 is lost at the next start | 23 | medium | run | **fixed** by Marius, `22549b5` |
| 12 | Pattern «Amount / Style / Detail» and the texture sliders return to their defaults when the panel is opened again | 23 | medium | run | **fixed**, `4005f65` |
| 13 | Opening «Draw shapes» or «Draw parametric lines» on a huge image saves «Continuous» line style (and «Centred» pen alignment) over the user's | 65, 30 | medium | run (65), read (30) | **intended**, not a bug (Marius) |
| 14 | Opening the fill panel on a huge image saves «Glass effect: Not activated» over the user's | 23 | medium | run | **intended**, not a bug (Marius) |
| 15 | Insert text: «Flip text horizontally», «Apply blur effect» and «Rotate text by 90°» are never saved | 32 | medium | run | **fixed** by Marius, `9002b43` |
| 16 | Five panels with alpha-mask tabs save the brush type as 1 or 2: the brush panel forgets Cloner, Smudge, Eraser… | 64 + 5 | medium | run (70), read (the others) | **intended**, not a bug (Marius) |
| 17 | Brush options changed less than 0.3 s before closing the panel are not saved | 64 | medium | run | **intended**, not a bug (Marius) |
| 18 | Cancel in «Adjust image colours (legacy)» resets the viewport's colour mode and colour depth, and saves that | 74, 10 | medium | run | **fixed**, `2b4f1e4` |
| 19 | Huge image: «Wetness» 21 and 22 mix the start colour with the vertically mirrored pixel | 64 | medium | run | **fixed**, `0cdd83c` |
| 20 | Symmetry «Align to selection area»: the offset sliders show one part of the pattern and Apply writes another | 81 | medium | run | **fixed**, `dc3e106` |
| 21 | Huge image: the flood fill's selection-mode shortcut steps into «Use alpha mask», which the panel does not offer there | 66 | medium | run (Wine), read (Windows) | **fixed** by Marius, `9002b43` |
| 22 | «Stacked ridgelines» preview keeps the old band colours after the second colour changes | 23 | low | run | **fixed**, `86feb8c` |
| 23 | A pattern applied without a preview reuses the layout of an earlier selection or of the welcome screen | 23 | low | run | **fixed**, `3ff0d2a` |
| 24 | In the alpha-mask tabs, «Airbrush mode» does nothing | 70 + 5 | low | run (70), read (the others: same builder) | **fixed** by Marius, `633fadb` |
| 25 | «Fill behind image»: «Roundness» runs the fill panel's handler; the value is not saved | 68 | low | run | **fixed**, `02f29b3` |
| 26 | «Draw parametric lines», «Circular / Polar»: freehand drawing stays on while its box is greyed | 30 | low | run | **fixed**, `b9c69b4` |
| 27 | «Apply tool / Enter» is listed for the viewport colours and brush panels, and closes them | 10, 64 | low | run | **fixed** by Marius, `9002b43` |
| 28 | Flood fill toolbar sliders: a value set there is saved only by a later change in the panel, which keeps the old tolerance's greyed boxes | 66 | low | run | **fixed**, `c07cb4a` |
| 29 | «Adjust image colours (legacy)» never reads or saves its alpha-mask tabs; the grey used is never remembered | 74 | medium | run | **fixed**, `67546fd` |
| 30 | A brush stroke started within 0.35 s of the last one is not recorded for undo | 64 | low | run | **fixed**, `89af70b` |
| 31 | Symmetry's Apply calls the alpha masker in preview mode: the mask's blur is about half | 81 | low | run | **fixed**, `aba041c` |
| 32 | The alpha-mask preview leaks a bitmap per frame when the selection crosses the image or window edge | alpha tabs | low | run | **fixed**, `73814f3` |
| 33 | A fill that fails leaks a copy of the image and keeps an expanded canvas | 23 | low | run | **fixed**, `803917a` |
| 34 | The mask brush's grey gets about 5% lighter each time alpha painting ends, and is saved so | alpha tabs | medium | run | **fixed**, `a8033a0` |
| 35 | With the toolbar shown, «Fill shapes» and «Insert text» put their colours' opacity in place of the mask brush's | 23, 32 | low | run | **fixed**, `2b02696` |
| 36 | Insert text with an alpha mask: the preview keeps the previous text after an edit that keeps the box's size, and its old crop after a pan with the box past both window edges | 32 | low | run | **fixed**, `a968b74` |

## 1. With files marked, «Desaturate» and «Adjust image colours (legacy)» edit the whole image

**Checked:** run EC.2.

The preview of panels 55 and 74 is `livePreviewSimpleColorsAdjustImage()` (:57790), shared with panel 89. When files are
marked it replaces the selection with the whole image (:57814-57819):

```
If markedSelectFile
{
   EllipseSelectMode := imgSelX1 := imgSelY1 := 0
   trGdip_GetImageDimensions(useGdiBitmap(), imgW, imgH)
   imgSelX2 := imgW, imgSelY2 := imgH
}
```

These are the global selection variables. The reset fits panel 89 only: with files marked, its Apply refuses to edit the
image in the viewport and offers the batch instead (:58050). Panels 55 and 74 have no batch and no such check: their
Apply (`BtnGraySelectedArea()` :57965, `BtnAdjustColorsImgSelectedArea()` :58005) then desaturates or recolours the whole
image. With «Invert selection area» ticked, Apply is refused instead, since everything is selected.

**Run EC.2:** two files marked, an ellipse selection 60,50-200,150: after the panel opened and drew one preview, the
selection was 0,0-480,320 with `EllipseSelectMode=0`, for 55, 74 and 89; it stayed so after the panel closed. With no file
marked, the selection was unchanged.

**Fix direction:** limit the reset to panel 89 (`extraMode` is blank only for it), or drop it there too and let 89's batch
ignore the selection.

**Status: fixed in `11d6093`**, on Marius's answer: the reset for panel 89 only, which keeps it as it was. The reset now
tests `If (markedSelectFile && !extraMode)` (:57814): panels 55 and 74 keep the user's selection with files marked;
89's preview still widens it to the whole image, which its «Process files» changes, and leaves it so after closing.

Runs at `70ba4f4`, before the fix (Q.1, log H-Q2): EC.2 as written, and both Applies with files marked greyed the whole
photo: panel 55 turned the blue 400,280 into 29,29,29 and the red 20,20 into 76,76,76; panel 74 («Greyscale» with a
threshold, see the Wine note under «How this was checked») turned them into 23,23,23 and 78,78,78. Without marked files
only the ellipse changed. With the fix (Q.1, log F-Q): with files marked, 55 and 74 keep 60,50-200,150 and leave the
pixels outside the ellipse as they were; 89 still widens the selection to 0,0-480,320.

## 2. «Link RGB thresholds» is ignored on huge images and in batches

**Checked:** run EG.1 (huge image), EK.11 (batch).

With «Link RGB thresholds» ticked (the default, :377) the G and B sliders are disabled and the R value stands for all
three. The preview (:57872-57873), the normal Apply (`AdjustColorsSimpleSelectedArea()` :17887-17889) and the «No colour
filters» test (:58042-58043) substitute it:

```
threB := (userImgAdjustLinkThresholds=1) ? userImgAdjustThreR : userImgAdjustThreB
threG := (userImgAdjustLinkThresholds=1) ? userImgAdjustThreR : userImgAdjustThreG
```

The huge-image Apply (`HugeImagesApplyGenericFilters()` :22511) and the batch worker (`coreFreeImageSimpleColorsAdjust()`
:104369) pass `userImgAdjustThreR, userImgAdjustThreG, userImgAdjustThreB` as they are, so green and blue get their hidden
sliders' values, usually -1 (no threshold).

**Run EG.1:** a grey image (left half 100, right half 200), link on, RGB threshold 32768: the normal Apply gave 0,0,0
and 255,255,255; the same Apply in huge-image mode gave 0,100,100 and 255,200,200.

**Run EK.11:** the batch worker `coreFreeImageSimpleColorsAdjust()` on the same grey image, with the same settings, wrote 0,100,100 and 255,200,200.

**Status: fixed in `2ed07c5`**, on Marius's answer: inline. The «color filters» branch of
`HugeImagesApplyGenericFilters()` (:22511) and `coreFreeImageSimpleColorsAdjust()` (:104369) now pass R's value for G and
B when linked, with the same two lines as the other four sites.

Runs at `70ba4f4`, before the fix (Q.2, log H-Q2): EG.1 and EK.11 as written. With the fix (Q.2, log F-Q): the huge-image
Apply and the batch worker give 0,0,0 and 255,255,255, as the normal Apply does. With the link off the batch worker gives
0,100,100 and 255,200,200, before and after the fix.

## 3. «Fill behind image» on a huge image without alpha blocks every later fill

**Checked:** run EH.3.

On a huge image «Fill behind image» sets `FillAreaDoBehind := 1` and opens the fill panel instead (:54015-54019). That
panel shows «Fill behind (semi-) transparent pixels» ticked, and disabled unless the image has alpha (:58181-58182); its
Apply refuses when the image is not 32-bit (:58375-58381). No menu entry checks for alpha (:69341, :72211, :108848).
`FillAreaDoBehind` is not saved, and on huge images nothing resets it: the panel's «Reset» does not either.

**Run EH.3:** a huge 24-bit image: the panel opened ticked and greyed; Apply answered «You have selected to fill behind
semi-transparent pixels. However, the current image does not seem to have an alpha channel or is not a 32-bit image.
Operation abandoned.». «Fill shapes» opened afterwards showed the same ticked, greyed box and gave the same refusal. The
user cannot untick it; it lasts until the fill panel opens on a normal image or QPV restarts. On a 32-bit image without
alpha the Apply passes and the «behind» fill changes nothing (read).

**Status: fixed in `621a0e1`**, on Marius's answer: refuse with a message. On a huge image without alpha
(`currIMGdetails.HasAlpha` not 1, the box's own test), «Fill behind image» opens nothing and shows the warning «The image
lacks an alpha channel. There is nothing to fill behind.» (:54014), and the fill panel unticks «Fill behind» when it opens
(:53081-53085), which also clears a tick left by an earlier huge RGBA image. Huge RGBA images and normal images behave as
before.

Runs at `70ba4f4`, before the fix: EH.3 as written (Q.3.1, log H-Q3); a second route, «Fill behind image» on a huge RGBA
image and then «Fill shapes» on a huge 24-bit one (Q.3.3, log H-Q3): the box ticked and greyed, Apply refused; the same
on a 200100×300 RGB TIFF opened from disk in huge-image mode (R.2, log H-R). With the fix (logs F-Q, F-R): on the 24-bit
images «Fill behind image» shows the warning and opens nothing; «Fill shapes» opens unticked, also after the RGBA image,
and fills. On RGBA huge images, teleported (Q.3.2) or opened from disk (R.1, `HasAlpha=1`), «Fill behind image» opens
ticked and enabled and fills behind a half-transparent green (0,255,0 at alpha 128 became 127,128,0, opaque), before and
after the fix.

## 4. After «Random patterns» or «Texture», the fill mode goes blank on a huge image

**Checked:** run EF.4 (blank and saved), EK.6b and EL.3 (the fills that follow).

On huge images the «Shape fill mode» list has four rows (`bonusDl` :53131); a saved «Random patterns» (5) or «Texture» (6)
is chosen past its end, the list shows nothing, and the next submit sets `FillAreaColorMode` blank. The write timer saves
the blank, and the read back accepts it: nothing clamps this variable outside `RegAction(act, "FillAreaColorMode",, 2, 1,
6)` (:50370), which gives the blank in memory back as its default.

**Run EF.4:** mode 6 on a normal image, then the fill panel on a huge image: the list showed nothing,
`FillAreaColorMode` was blank, and after one control change the registry held a blank.

**What follows:** the huge-image preview and Apply then test `FillAreaColorMode=1` false and fill opaque with the first
colour, ignoring «Opacity» (:18987-18988, :22307-22308). Back on a normal image the list stays blank, `drawFillSelGradient()`
makes no brush, and Apply fails (finding 33's path) until a mode is chosen again or QPV restarts.

**Run EK.6b:** a huge image, red at opacity 128 over white: with the mode blank the pixel became 255,0,0; with «Solid
colour» 255,127,127. **Run EL.3:** the mode blank in memory and in the registry, the fill panel on a normal image: the list
showed nothing, and each Apply said «Failed to create gradient bitmap: drawFillSelGradient(). Tool cannot be applied.»
and «Failed to fill selected area»; the image was unchanged.

**Status: fixed in `bce1f69`**, on Marius's answer: keep the saved mode. On a huge image the fill panel shows «Solid
colour» in place of «Random patterns», «Texture» or a blank (:53081-53085), and the settings writer does not save that
«Solid colour» over a saved 5 or 6 (:50370): normal images keep the user's mode, and a mode picked on the huge image is
saved as before. A blank saved before the fix is read back as the start-up value 1 at the next start (read).

Runs at `70ba4f4`, before the fix (Q.4, log H-Q2): EF.4, EK.6b and EL.3 as written, from «Texture» and from «Random
patterns». With the fix (Q.4, log F-Q): on the huge image the list shows «Solid colour» and the registry keeps 6 or 5;
red at opacity 128 on white fills 255,127,127; on the normal image again the list shows «Texture» or «Random patterns»
and Apply fills, with no «Failed…» message. «Radial gradient» and then «Solid colour» picked on the huge image are both
saved (Q.4.3).

**Changed in `9002b43`** by Marius: the settings writer saves `FillAreaColorMode` again with no test (:50372), so the
«Solid colour» the panel forces on a huge image is saved over a saved 5 or 6, as with findings 13 and 14, which he
judges intended. The panel still shows «Solid colour» there in place of a blank (:53089-53090), so no blank is saved and the
fills that follow work (read, not run).

## 5. Huge-image brush: Undo restores only the selection's box

**Checked:** run EJ.1.

`ActPaintBrushNow()` (:82807) records the huge undo before a stroke from `InitHugeImgSelPath()` (:82941-82948):

```
useSelArea := (editingSelectionNow=1 && BrushToolOutsideSelection>1) ? 1 : 0
If (isLarge=1 || useSelArea=1)
{
   …
   objuSel := InitHugeImgSelPath(0, imgW, imgH)
   If (isLarge=1)
      recordUndoLevelHugeImagesNow(objuSel.bX1, objuSel.bY1, objuSel.bImgSelW, objuSel.bImgSelH)
```

`InitHugeImgSelPath()` returns the selection's box whenever a selection is shown, whatever the brush's «Ignore selection»
or «Paint outside selection» says. A stroke outside that box is not in the undo record: Ctrl+Z leaves it on the image. The
flood fill's huge path records the whole image in the same case (`allView`, :22449, :22476). Recording the whole image at
every stroke is slow on a huge image; a stroke's bounding box would be the cheap record, but the box is known only after
the stroke.

**Run EJ.1:** a huge image, a selection 60,50-120,100, «Ignore selection», a magenta stroke along y=280 from x=200 to 300
(the kit fed the stroke loop a mouse path): the pixel 250,280 went from white to magenta, and after Undo it was still
magenta. A control stroke inside the box, at 90,75, was undone back to red.

**Status: fixed in `2937754`**, on Marius's answer to decision 2: the whole image. `ActPaintBrushNow()` (:83006-83010)
records the selection's box only for «Paint inside selection» with a selection shown. In every other case on a huge
image it records the whole image, `recordUndoLevelHugeImagesNow(0, 0, imgW, imgH)`, as a stroke without a selection
always did. The cost named above is smaller since `838307a`: a record of the same size and depth as the undo level
already kept is copied into that level, about five times faster than a fresh copy when `FreeImage.dll` was timed alone
under Wine, so only the first stroke of a series pays for a fresh whole-image copy. Being image-sized, the record is
also subject to what a stroke without a selection is: the memory guard can refuse it (the stroke is then painted with
no undo), and a record that takes over about 1.8 s switches undo recording off for the session.

Runs at `838307a`, before the fix (logs B1-head, B2-before; `82ec30a` gave the same B1 log). With the selection
100,80-300,240 shown, a dab at 400,50 stayed after Undo under «Ignore selection area» and under «Paint outside
selection»; a dab across the box's right edge kept the part outside the box (300,146-314,174); with an elliptical
selection and «Paint outside selection», a dab in the box's corner kept the part outside the box. With the selection
60,50-120,100, EJ.1's stroke stayed, as did a stroke that left the box (its part from x=120 on) and a smudge stroke
outside the box. «Paint inside selection» painted nothing outside the box, with the simple, soft, eraser, effects,
smudge, pinch and bulge brushes and with X symmetry, and each of those strokes was undone.

With the fix (logs B1-fixed, B2-fixed): Undo removes every one of those strokes; the image then equals, in every pixel
byte, a copy taken before the stroke. «Paint inside selection» still records the box (200×160 and 60×50 in the runs)
and paints and undoes as before. With that selection rotated by 45° or made elliptical, «Paint inside selection» painted
nothing outside the box either (log B3-fixed, run with the fix only). The cloner was not run, and the runs used a
480×320 24-bit image.

## 6. Huge-image transform with «Erase the initially selected area» cannot be undone

**Checked:** run EN.1.

`HugeImagesApplyPasteInPlace()` (:21988) erases the source area first with recording off (:22139-22151), then pastes
with a record of the destination's box, taken after the erase (:22173):

```
r := HugeImagesApplyGenericFilters("erase initially selected area", 0, 0, 0)    ; allowRecord=0
…
r := HugeImagesApplyGenericFilters(friendly, 1, hFIFimgA, 0)                    ; records the destination box
```

The huge undo keeps one rectangle per level. Undo puts back the destination box as it was after the erase: the source
area stays transparent. The normal path records the whole bitmap (`wrapRecordUndoLevelNow()`) and is right.

**Run EN.1:** a huge 32-bit image, the red area 20,20-120,90 moved to 300,200-400,270 with «Erase» on: after Apply the
source pixel 40,40 had alpha 0 and the destination 350,235 was red. The first Undo turned the destination blue again and
left the source at alpha 0; a second Undo swapped the destination back to red (the record holds one rectangle), and the
source stayed at alpha 0.

**Status: fixed in `4f5ba9c`**, on Marius's answer: the box around both areas (the other choice was the whole image).
With «Erase» on, `HugeImagesApplyPasteInPlace()` measures the destination and the initial area with `InitHugeImgSelPath()`,
as the paste and the erase measure them, and records the box around both before the erase (:22187-22209); the paste then
records nothing (`allowRecord`, :22233, which the paste's branch of `HugeImagesApplyGenericFilters()` now honours,
:22401). Undo restores both areas, and a second Undo puts the transform back. Without «Erase» the paste records its own
box, as before. The record now runs while the initial area is the selection, so the selection history ends with the
initial area where it ended with the destination: a selection undo right after Apply takes one more step.

Runs at `c4f1aae`, before the fix (logs C-EN, H-Sf and H-Sf2, under «How this was checked»): EN.1 as written; with
«Image orientation» at 0° (the branch that crops the source) and at 270° (the fresh profile's, which EN.1 had taken:
seen in passing C), and with the source rotated by 30°, every pixel byte compared with copies taken before and after
Apply: after Undo the initial area (20,20-119,89; 32,20-108,88 rotated) still differed from the copy taken before Apply,
and a second Undo gave the applied image back. With the fix (log F6-Sf2): the level is the box 20,20-400,270
(20,20-374,270 at 270°), and after Undo the image equals the copy taken before Apply in all three; a second Undo equals
the applied image. Without «Erase» the level is the destination's box, 300,200-400,270, before and after the fix. EN.1
with the four fixes (log F9-EN): the source pixel 40,40 is opaque red again after the first Undo. With the source
rotated by 45° and by 30° under «rotateSelBoundsKeepRatio» 0 (the runs above had 1), the erase stayed inside the
initial area's box and Undo restored every byte (log F9-Sw).

## 7. On a huge image, panels 10, 74 and 81 convert the image and do not open

**Checked:** run EB.1, EB.2, EB.4.

`createSettingsGUI()` (:28380) calls `downscaleHugeImagesForEditing()` (:17456) for every live tool that is not in its
list of panels that handle huge images, and returns on its answer 1, «converted»:

```
rzx := isVarEqualTo(IDwin, 12, 23, 24, 25, 30, 31, 32, 55, 64, 65, 66, 70, 89) ? 0 : downscaleHugeImagesForEditing()
If (rzx<0 || rzx=1)
   Return
```

Below 536.7 MP it asks nothing: it makes a GDI+ bitmap at GDI+'s size limits, discards the FreeImage image and
`recordUndoLevelHugeImagesNow("kill")` empties the huge undo history. Then the panel does not open. A second press opens
it on the GDI+ image. This has been so since the gate was written (`e555678`).

Panel 10, «Adjust viewport image view» (Shift+U), only changes how the viewport shows the image, yet it takes the same
path.

**Run EB:** a teleported 480×320 image: Shift+U's panel, «Generate symmetries» and «Adjust image colours (legacy)» each
showed «Please wait, resizing image to 480 x 320 pixels», left the FreeImage image gone (huge undo actions 1 → 0) and
`AnyWindowOpen=0`. «Fill behind image» and the fill panel kept the huge image.

**A second case** (run S, fourth kit, at `c4f1aae`, log H-S): QPV asks only above 536.7 MP, but GDI+ also caps a side at
199000 pixels. A 200100×300 TIFF (60 MP) opened in huge-image mode was shrunk to 199000×298, without a question, when
panel 74, 10 or 81 opened; the conversion leaves `currentImgModified` as it was.

**Status: fixed in `5dc6290`**, on Marius's answers to decision 1: panel 10 opens without a conversion, the panels that
convert open at once, and QPV asks whenever the image would shrink. `createSettingsGUI()` lists panel 10 with the panels
that keep the FreeImage image and returns only on a refusal or an error (:28445-28451); after a conversion it resets the
image-loading state the conversion set, which stayed at 1 before (H-Sc). `createSettingsGUI()` (:28488),
`applyIMGeditFunction()` (:6181) and `CloseWindow()` (:102844) still set «Original colours» on huge images for every
other live tool, but not for panel 10, whose colours the huge-image view applies (`applyVPeffectsOnBMP()`, called by
`retrieveQPVscreenImgSection()`): they stay after the panel closes. `downscaleHugeImagesForEditing()` asks whenever the
size would change (:17469), now with the image's size: «The open image is 200100 x 300 pixels, 60.0 megapixels. The image
editing tool you intend to use is not currently implemented for images above 536 MPx or 199000 pixels on either side. Do
you want to down-scale the image?» A conversion that keeps the size stays silent, and still empties the huge undo
history. A refusal leaves the panel closed and the image as it was.

Runs at `c4f1aae`, before the fix (logs C-EB, H-S, H-Sc, H-St): EB as written; the 200100×300 TIFF shrunk by panels 74,
10 and 81 without a question; after a conversion `imageLoading` stayed 1 for at least 2 s. Two experiments, each on
`c4f1aae`'s text with one change, not committed (logs X7a-Sb4, X7b-Sc): panel 10 kept from the conversion opened on the
FreeImage image, and its «Inverted colours» with a threshold turned the red square cyan, in the window and in the section
the huge-image view drew, until closing put the red back; with the gate returning only on a refusal, panels 74 and 81
opened at the first press, and 74's preview and Apply worked. With the fix (logs F7-EB, F7-St, F7-Sb3, F7-Sc, F7-Sv):
panel 10 opens on the FreeImage image with the huge undo history kept, and the cyan stays after closing, as on a normal
image; panels 74 and 81 convert and open at the first press, `imageLoading` 0; on the 200100×300 TIFFs the question
comes for 74 and 81, «No» leaves the image whole and the panel closed, «Yes» converts and opens it; panel 10 asks
nothing. After «Yes» on the RGBA TIFF, panel 74 ends on the FreeImage image again: seen in passing B, which `c4f1aae`
shows at the second press.

Panel 10's other controls, each on a fresh teleported 480×320 image (run Sz, log F9-Sz, no journal error): the flips,
the histogram, the zoom mode and «Align to centre» keep the FreeImage image; the colour depth, its dithering, the rotation
and the background texture make the view load the file again, which replaces the image in memory and empties the huge
undo history. The colour depth does so at `c4f1aae` too, through its menu with no panel open, and panel 10 did it there
to the converted copy (run Sy, logs H-Sy, F9-Sy): seen in passing D.

Sz set the rotation's value in the test, not through the slider. Panel 10 enables the slider only when the image, turned
by 45° at its full size, fits GDI+'s limits (:95384-95392 at `61f1953`), and `changeImgRotationInVP()` makes the same test
(:12340 at `61f1953`). A teleported 480×320 image passes it: the slider is active, and a rotation loads the file again
(run DR.2, fifth kit, at `61f1953`). An image in huge-image mode because of its size never passes it: on the 200100×300
TIFF the slider is disabled, and a rotation is refused with «The image cannot be rotated in the viewport» (run DS).

## 8. The brush angle's randomizer pins every positive angle to 0°

**Checked:** run EJ.3.

The angle slider runs -180 to 180 (:47044) and the stroke passes `BrushToolAngle + 180`, 0 to 360, to the DLL in degrees.
With «Angle» randomness above 0 the result is clamped to 0..180 (:82927, and per dab :83095):

```
thisToolAngle := clampInRange(thisToolAngle + gR, 0, 180)
thisToolAngle := clampInRange(BrushToolAngle + 180 + gR, 0, 180)
```

Every positive angle, set by hand or by «Auto-rotate» while the pen moves right or down, gives 180 for every dab: a level
ellipse with no randomness. Angles just below 0 lose the upper half of their spread. Textured brushes turn their texture
by the same value (:82977). The bound should be 360 (or the value wrapped).

**Run EJ.3:** soft brush, aspect 60, random angle 30, a stroke of eight dabs: at angle +60 (passed as 240) the stroke start
and every dab got 180; at angle -60 (120) they got 114, 134, 126, 94, 115, 146, 112, 122, 131.

**Status: fixed in `3562078`**, on Marius's answer: the angle wraps around 360 (`Mod(Mod(a, 360) + 360, 360)`, :83003
and :83174), so each angle keeps the whole spread of its randomness. Runs of batch EJ: at `c4f1aae` (log C-EJ) as
written; with the fix (log F8-EJ, in the fourth kit, whose patcher accepts the new lines), at angle +60 the stroke start
and the dabs got 220, 251, 267, 218, 245, 267, 266, 213, 249, and at -60 119, 136, 133, 98, 136, 96, 132, 135, 90. The
kit's notes show that EJ.3 ran on the image EJ.1 had teleported (`prShow(1)` does not load the image already shown
again); the angle is worked out alike for both kinds of image.

## 9. «Set centre» for symmetry blanks the cloner's source

**Checked:** run EH.5 (the variable), EJ.4 (the offsets in a stroke), read (the DLL's use of a blank offset).

The cloner keeps its source in `tinyPrevAreaCoordX/Y`. The symmetry centre pick, `BtnSetBrushSymmetryCoords()` (:5863,
line 5870) and `setNewBrushSymmetryPoints()` (:5888), sets `tinyPrevAreaCoordX := "n"` and then `""`; Y is left as it
was. The cloner's X offset (:83324-83333) is then `cur_tkX - ""`, blank, while Y still uses the old source: the source
the user set is gone, without a word. What the DLL makes of the blank offset (passed as a `double`) was not traced
(read).

**Run EH.5:** source 40/30, then `setNewBrushSymmetryPoints()`: X blank, Y 30. **Run EJ.4:** cloner, source 40/40 (set
by the kit, not through «Define source»): a dab at 300,280 had the offset 260,240; after the centre pick a dab at 300,240
had the offset «blank»,200.

**Run Sd** (fourth kit, `c4f1aae`, log H-Sd), through «Set centre» (`BtnSetBrushSymmetryCoords()`) and the click handler
(`WinClickAction()`, the pick's mouse loop fed by the kit): while the pick waited, the cloner's source read «n»/40;
after the pick, blank/40, and the cloner dab and its mirror got the offsets «blank»,200. «Set centre» then Cancel
(`StopCaptureClickStuff()`) left the «n» in place: the next Ctrl+Shift click, the cloner's source shortcut, set the
symmetry point (from 0.4167,0.4719 to 0.25,0.3125, relative) instead of the cloner's source, and blanked X again.

**Status: fixed in `59407d7`**, on Marius's answer: a Static flag. `setNewBrushSymmetryPoints()` keeps the pending pick
in a Static (:5884-5891): «Set centre» sets it (:5871), the click handler asks it (:10165), and `endCaptureCloneBrush()`
(:2619), which the end of the pick, Cancel and every panel opening call, clears it. Nothing writes the cloner's source
any more. With the fix (logs F9-Sd, F9-EJ): the source stays 40/40 while the pick waits and after it, and the dab and
its mirror got the offsets 260,200 and 60,200; after a cancelled pick the Ctrl+Shift click set the cloner's source to
120/100 and left the symmetry point; EJ.4 kept 40/40 and gave 260,200 and 140,200.

## 10. Insert text on a huge image leaves roundness at 33 and drops rotation and cavity

**Checked:** run EF.1.

`HugeImagesApplyInsertText()` sets the shared selection options for its background box (:21526-21529):

```
orr := FillAreaShape
FillAreaShape := 2
FillAreaRectRoundness := 33
VPselRotation := innerSelectionCavityX := innerSelectionCavityY := 0
```

Only `FillAreaShape` is restored (:21535), and the selection's coordinates (:21544-21546). The normal renderer saves and
restores the roundness (:13639-13642).

**Run EF.1:** rotation 30, roundness 70, cavity 0.2: after Apply, rotation 0, roundness 33, cavity 0. The selection
outline loses its rotation and cavity at once. `FillAreaRectRoundness` goes into every selection undo record, and
«Draw shapes», which never reads it back, then draws rounded rectangles at 33.

**Status: intended, not a bug** (Marius, 2026-12-09: «it is not a bug, leave it as is»), asked after a run at `c4f1aae`
that held as written (log C-EF).

## 11. «Gradient tiling mode» is saved under a wrong key

**Checked:** run EC.1.

`ReadSettingsFillAreaPanel()` (:50378) lacks the empty section argument its neighbours have:

```
RegAction(act, "FillAreaGradientWrapped", 2, 1, 5)       ; section "2", type 1 [0/1], min 5
```

The value goes under `…\Quick Picto Viewer\2`, and the read back treats it as a 0/1 flag: «Tiled - flip X», «- flip Y»
and «- flip X/Y» (2-4) read back as the start-up value 5, «No gradient tiling».

**Run EC.1:** tiling 3 saved: `PanelOptions` had no value, the key `\2` held 3; a read with the start-up value gave 5.

**Status: fixed by Marius in `22549b5`**: the line has its empty section argument (:50380), so the value goes under
`PanelOptions` and reads back clamped to 1-5 (read, not run). A value left under `…\Quick Picto Viewer\2` is no longer read.

## 12. Pattern knobs and texture sliders return to their defaults

**Checked:** run EE (tab 1: no reset), EE2 (the new patterns and texture); read (the old patterns' 10/1/1), run Ga.3
(sixth kit).

The three sliders under the pattern list serve every fill mode. `updateUIfillPanel()` relabels them for the mode when
the «Fill» tab is shown (:58196-58225), and `GuiSetSliderProperties()` (:110237) resets a slider to its default whenever
its label changes (:110241). The panel builds them with the gradient labels («Scale: $€%», «Position A», «Position B»,
:53147-53149), so the first time the tab is shown after the panel opens every label changes, and Amount/Style/Detail
(patterns 8-23) become 50/0/5, the old patterns' knobs 10/1/1, texture's scale and size 100/30/30; the write timer then
saves the defaults.

**Run EE2:** «Phyllotaxis» at 80/7/2, saved; panel closed and opened again: on tab 1 still 80/7/2; with tab 2 shown,
50/0/5 in memory and in the registry. «Texture» at 150/90/120 came back as 100/30/30. A reset on a change of mode may be
meant; on reopening it loses the user's values.

**Runs at `3baa27f`** (sixth kit, log H-Ga): «Phyllotaxis» at 80/7/2 came back as 50/0/5 (Ga.1), «Texture» at
150/90/120 as 100/30/30 (Ga.2), and «Corner anchored circles» at 30/5/3 as 10/1/1, the old patterns' knobs (Ga.3); each
time the defaults were saved. A linear gradient at 150/40/160 kept its values (Ga.4): its labels are those the panel is
built with. With the panel open the reset follows the labels, not the pattern (Ga.5): «Phyllotaxis» to «Corner anchored
circles» kept Style 7 (both say «Style: $€»), and «Spirograph» to «Phyllotaxis» kept all three.

**Status: fixed in `4005f65`**, on Marius's answer: only the reset on reopening goes. `setFillAreaPatternSliders()`
(:58385 at `4005f65`) holds the labels and ranges of each mode, taken out of `updateUIfillPanel()`, which calls it
(:58293). The panel's builder calls it too, right after the three sliders (:53236), with `keepValues` 1, which
`GuiSetSliderProperties()` takes as `keepValue` (:110367-110371): the sliders get the saved mode's labels and keep the
values read back. A change of mode or pattern with the panel open resets them as before. With the fix (log F12-Ga),
Ga.1 to Ga.3 kept 80/7/2, 150/90/120 and 30/5/3, in memory and in the registry; Ga.4 to Ga.6 gave the lines of
`3baa27f`. The pattern itself is still not saved (small thing b), so after a restart the kept values serve the start-up
pattern; texture sizes above 200 come back as 200 (seen in passing F). Marius's `3e4bd4d` has since saved the pattern
(small thing b).

## 13. Opening «Draw shapes» or «Draw parametric lines» on a huge image overwrites line style

**Checked:** run ED.4 (panel 65), read (panel 30).

On a huge image `PanelDrawShapesInArea()` sets `DrawLineAreaDashStyle := 1` (:53322), and `PanelDrawParametricLines()`
also `DrawLineAreaContourAlign := 2` (:53618), because huge images draw only continuous, centred lines. Both are then
saved by the panels' write timers as the user's choices.

**Run ED.4:** «Dashes» (3) saved; the shapes panel on a huge image and one control change: the registry held 1. Back on
normal images the panels open on «Continuous» (and «Centred»).

**Status: intended**, not a bug, in Marius's view (2026-12-09). Nothing changes.

## 14. Opening the fill panel on a huge image overwrites «Glass effect»

**Checked:** run EH.2.

`PanelFillSelectedArea()` sets `FillAreaGlassy := alphaMaskingMode := 1` on huge images (:53084); the write timer saves
`FillAreaGlassy` (`alphaMaskingMode`'s writer is skipped in huge mode). Same pattern as finding 13.

**Run EH.2:** glass 4 saved; the fill panel on a huge image: the registry held 1.

**Status: intended**, not a bug, in Marius's view (2026-12-09). Nothing changes.

## 15. Three «Insert text» boxes are never saved

**Checked:** run ED.3.

`ReadSettingsTextInArea()` saves «Flip text vertically» twice and «Flip text horizontally» never (:59521-59522):

```
RegAction(act, "TextInAreaFlipV",, 1)
RegAction(act, "TextInAreaFlipV",, 1)
```

«Apply blur effect» (`TextInAreaDoBlurs`, :59683) and «Rotate text by 90°» (`TextInAreaVerticalia`, :59649) have no line
at all, while the blur amounts they switch on are saved.

**Run ED.3:** all four ticked and saved: only `TextInAreaFlipV` was in the registry.

**Status: fixed by Marius in `9002b43`**, on decision 4's first option: `ReadSettingsTextInArea()` saves
`TextInAreaVerticalia`, `TextInAreaDoBlurs` and `TextInAreaFlipH` in place of the second `TextInAreaFlipV` line
(:59530-59532); all three are super-globals (read, not run).

## 16. Panels with alpha-mask tabs save the brush type as 1 or 2

**Checked:** run ED.2 (panel 70), read (the others).

`uiADDalphaMaskTabs()` clamps the global `BrushToolType` for its two-row brush list (:59770):

```
BrushToolType := clampInRange(BrushToolType, 1, 2)
```

and the handlers of panels 23, 24/31, 32, 70 and 89 schedule `WriteSettingsBrushPanel()` (:58320, :49454, :59949,
:58344, :57332). The brush panel has eight types: Cloner, Eraser, Effects, Smudge, Pinch and Bulge (3-8) become «Soft
edges brush» (2) once one of those panels opens and a control changes. Panel 74 changes it in memory only; the brush panel
reads the saved value back when it opens.

**Run ED.2:** type 5 saved; «Define alpha mask» opened (2 in memory), one control change: the registry held 2, and the
brush panel opened on 2. The drop-down is bound to `vBrushToolType`, so the mask tab needs a variable of its own.

**Status: intended**, not a bug, in Marius's view (2026-12-09). Nothing changes; decision 5 is settled with it.

## 17. Brush options changed just before closing are lost

**Checked:** run EH.4.

`updateUIbrushTool()` saves 0.3 s after a change (`SetTimer, WriteSettingsBrushPanel, -300`, :47798, :47829, :47879).
`ReadSettingsBrushPanel()` writes texture, blur strength, wetness, cloner, colour effects and every pen-pressure option
only while `AnyWindowOpen=64` (:50489). A close within 0.3 s resets `AnyWindowOpen` first, and `CloseWindow()` writes no
brush options.

**Run EH.4:** blur strength 5 → 77, close after 0.1 s: the registry held 5; after 0.7 s: 77.

**Status: intended**, not a bug, in Marius's view (2026-12-09). Nothing changes.

## 18. Cancel in «Adjust image colours (legacy)» resets the viewport's colours

**Checked:** run EI.1.

Panel 74 works through the viewport's colour pipeline: opening it moves the viewport's colour depth into the panel
(`DesaturateAreaLevels := usrColorDepth`, :94538) and sets `usrColorDepth := 1`. Every close of 74, Apply or Cancel,
then runs (:102771-102779):

```
usrColorDepth := imgFxMode := 1
ColorDepthDithering := DesaturateAreaDither
INIaction(1, "ColorDepthDithering", "General")
INIaction(1, "usrColorDepth", "General")
INIaction(1, "imgFxMode", "General")
```

**Run EI.1:** viewport in personalised colours (`imgFxMode` 2; the batch's label said greyscale, which is 4) with 4-bit
colour depth; panel 74 opened and cancelled: 1 and 1 in memory and in the INI. The settings of «Adjust viewport image
view» (10) are gone though nothing was applied. After an Apply the reset is needed; whether Cancel should restore them is
a decision (below).

**Runs at `3baa27f`** (sixth kit, logs H-Gb, H-Ge): greyscale (`imgFxMode` 4) with 4 bits and dithering, panel 74 opened
and cancelled: 1 and 1, in memory and in the INI (Gb.1). The panel's sliders are the viewport's personalised colours
(`updatePanelColorSliderz()`), so Cancel does more harm than written: with personalised colours at brightness 1.5, a
brightness moved in panel 74 to 0.5 (`lumosAdjust`) stayed after Cancel and was saved (Gb.3). The panel's «Dithering»
unticked, then Cancel: the viewport's dithering became 0 (Ge.2). Opening panel 10 over panel 74 closes it the same way:
panel 10 opened on «Original image colours» with that brightness (Ge.3). An Apply with «Close panel on apply» off and on
reset the mode and depth to 1 (Gb.4, Ge.1); in Ge.1 (greyscale and a threshold, which Wine renders) the red pixel 40,40
of the selection became black.

**Status: fixed in `2b4f1e4`**, on Marius's answer: Cancel restores everything panel 74 changed.
`legacyColorsPanelState()` (:94797 at `2b4f1e4`) keeps the viewport's colour settings when the panel opens (:94666):
colour mode, colour depth, dithering, brightness, contrast, saturation, gamma, hue, channels, threshold and curves. The
Apply drops them (:58106), before the close that «Close panel on apply» makes; `CloseWindow()` restores and saves them
when they are still kept (:102926), and otherwise resets the mode and depth as before. Values moved in panel 74 and
cancelled are forgotten. With the fix (logs F18-Gb, F18-Ge): Gb.1 and Ge.2 came back to greyscale, 4 bits and
dithering; Gb.2 and Gb.3 to personalised colours, 8 bits and brightness 1.5; in Ge.3 panel 10 opened on those, its
brightness slider at 0.11, which is 1.5; Gb.4 and Ge.1 gave the lines of `3baa27f`, the pixels included. The viewport
draws the restored colours (run Gi): over «Inverted colours», the red pixel 40,40 still drew cyan after Cancel (log
R18-Gi), where at `633fadb` it drew red again (log H-Gi).

## 19. Huge image: «Wetness» 21 and 22 read the mirrored pixel

**Checked:** run EJ.2.

For wetness 21 and 22 the stroke starts with the colour under the cursor (:82891):

```
coloruA := (isLarge=1) ? FreeImage_GetPixelColor(viewportQPVimage.imgHandle, kX, kY, 1) : Gdip_GetPixelColor(whichBitmap, kX, kY, 1)
```

`kY` counts from the top; FreeImage counts rows from the bottom (`lib/freeimage-wrapper.ahk`:906). The per-dab sampling
in the same function flips it (`imgH - tkY`, :83203). On a huge image the start colour comes from the row as far from the
bottom as the cursor is from the top.

**Run EJ.2:** a huge image, simple brush, wetness 22, one dab at 40,40 on red: the start colour read was 0xffffff, the
white of the mirrored row 279.

**Runs at `3baa27f`** (sixth kit, logs H-Gc, H-Gg): single dabs with wetness 22 and 21 (Gc). On the normal image the
start colour was that under the cursor: red at 40,40, blue at 331,213, white at 331,212; on the teleported one, white
at all three, from rows 279, 106 and 107. The per-dab sampling of wet strokes, `getPixelColorAvgFreeImage(…, tkX,
imgH - tkY, …)` (:83319 at `3baa27f`), flips the row but lands one row above the cursor, and its four samples around it
are mirrored too (read). A stroke with wetness 10 along row 215, three rows under the top edge of the blue block (Gg):
the normal image sampled blue at each dab, the huge one 0x8787ff, blue mixed with the white above the edge.

**Status: fixed in `0cdd83c`**, on Marius's answer: both rows. The start colour reads row `imgH - 1 - kY` (:83020 at
`0cdd83c`) and the per-dab sampling `imgH - 1 - tkY` (:83335); the four samples around it stay mirrored. With the fix
(logs F19-Gc, F19-Gg): the huge image's start colours were red, blue and white, as on the normal image, and the stroke
along row 215 sampled blue at each dab, with the normal image's first mix (0xf300ff). A 24-bit FreeImage pixel reads
with alpha 0; the start colour keeps only red, green and blue.

## 20. Symmetry: the offset sliders preview one area and Apply writes another

**Checked:** run EK.2.

With «Align to selection area», «Offset X/Y» choose which part of the pattern fills the selection. The preview scales by
the selection's size and caps the offset at one selection width (`livePreviewSymmetricaImgArea()` :57530, lines
57607-57611):

```
mxz := clampInRange(ozw - zw, 0, zw)            ; zw: the selection, ozw: the pattern
tx := Round(zw * (UserSymmetricaSelOffX/200))
offX := clampInRange(tx, 0, mxz)
```

Apply moves over the whole free range (`SymmetrySelectedArea()` :20357, lines 20426-20429):

```
nmX := clampInRange(zw - nw, 1, zw)             ; zw: the pattern, nw: the selection
offX := Round(nmX * (UserSymmetricaSelOffX/200))
```

They agree only at 0 %, when the selection is half the pattern, and at 100 % when it is wider than half. A 200 px
selection on a 1000 px image at 100 %: the preview shows columns 200-400, Apply writes 800-1000.

**Run EK.2:** a 480×320 image, selection 0,0-100,320, Offset X at 100 %: the preview took the offset 95 in its
456-pixel pattern (21 % of the width), Apply 380 of 480 (79 %).

**Runs at `3baa27f`** (sixth kit, logs H-Gd, H-Gf), the preview's offset in its 456×304 pattern against Apply's in
480×320: a 100 px wide selection at Offset X 100 %, 95 against 380, and at 50 %, 48 against 190; 240 px at 100 % and
50 %, 228 against 240 and 114 against 120, alike; 200 px at 75 %, 143 against 210; 400 px at 100 %, 76 against 80,
alike, but at 50 %, 76 against 40. Offset Y with an 80 px high selection: 76 against 240 at 100 %, 38 against 120 at
50 %.

**Status: fixed in `dc3e106`**, on Marius's answer: the preview follows Apply. `livePreviewSymmetricaImgArea()` moves the
offsets over the part of its pattern that the selection leaves free (:57696-57699 at `dc3e106`), as
`SymmetrySelectedArea()` does (:20443). With the fix (logs F20-Gd, F20-Gf), every case took the same share of the pattern
in both: 361 against 380 (79 %), 181 against 190, 200 against 210, 38 against 40; Offset Y 228 against 240 at 100 % and
114 against 120 at 50 %; 361,228 against 380,240 for a 100×80 selection at 100 % and 100 %. Apply keeps its floor of one
pixel (`clampInRange(zw - nw, 1, zw)`): a selection as wide as the image moves by up to one pixel at Apply and not in the
preview (read).

## 21. Huge image: the flood fill's selection-mode shortcut steps into a hidden mode

**Checked:** run EF.2 and EG.2 (Wine), read (Windows).

On huge images the panel lists three selection modes and turns a saved 4, «Use alpha mask», into 1 (:53949-53951).
Shift+K (`toggleBrushDrawInOutModes()`, also on the toolbar and in the menus) cycles 1-4 anyway and chooses the row
(:81914):

```
FloodFillSelectionMode := clampInRange(FloodFillSelectionMode + 1, 1, 4, 1)
```

**Runs EF.2, EG.2:** from «Flood inside», two presses: the tooltip said «ALPHA MASK SELECTION», `FloodFillSelectionMode`
was 4, the list still showed «Flood outside»; after a control change the variable was 3 (Wine keeps the old row when a
`Choose` is past the end). On Windows `CB_SETCURSEL` past the end clears the list (read), so the submit would leave the
mode blank, and the huge fill would ignore the selection. Before any submit, mode 4 acts as «Flood inside» on huge images
(read). The shortcut should stop at 3 there.

**Status: fixed by Marius in `9002b43`**, on decision 7's first option: on huge images the shortcut cycles 1 to 3
(`tmax`, :81925-81926; read, not run).

## 22. «Stacked ridgelines» preview keeps the old band colours

**Checked:** run EK.3.

`coredrawWelcomeImg()` (:76118) returns its cached pattern while its key is unchanged (:76132-76136). The ridgeline bands
mix with the second colour (`p.bgr`, :76218, used at :77468), and the key does not hold `FillArea2ndColor`. A change of
the second colour redraws the gradient layer (its own key has the colour) but gets the cached bands; Apply, which never
uses that cache, has the new colour. The key also lacks the drawing size, so after a zoom the preview stretches the
old-sized bitmap until another option changes (that part may be a speed trade).

**Run EK.3:** after a first preview, the second colour set to FFFFFF and then 000000: both previews got the cached bands
(the kit's log line in `coredrawWelcomeImg()`: «cache hit=1»); Apply drew them anew with 000000.

**Runs at `48e19e2`** (seventh kit, log H-V22), each colour set as the colour picker sets it: the variable,
`RegAction()`, then `livePreviewsImageEditing()`, which never drops the pattern cache. The cached bands were those of
the panel's first drawing, made with the default second colour FF2211, so the previews with FFFFFF and with 000000 both
showed them (the pattern bitmap's mean ARGB 188,129,34,28 both times); with both caches dropped, 000000 gave
188,15,18,21. After a zoom from 95% to 100% the preview asked for 120×100 and got the cached 114×95. Apply drew with
000000.

**Status: fixed in `86feb8c`**, on Marius's answer: the second colour only. The cache key holds `FillArea2ndColor` when
the pattern is the ridgelines (:76247 at `86feb8c`). A zoom still reuses the cached bitmap, stretched, until another
option changes, so that a zoom step does not redraw the pattern: under Wine a 750×500 redraw took 1-58 ms for the
sixteen new patterns and 40-435 ms for the old ones (run V22.4). With the fix (logs F22-V22, FG-V22): FFFFFF and 000000
gave different previews (191,129,130,125 and 191,21,22,17), the second equal to a drawing with the caches dropped.

## 23. A pattern applied without a preview reuses an old layout

**Checked:** run EL.1 (an earlier selection), read (the welcome screen).

For the new patterns, Apply draws in the frame of the last drawn layout (`prevObj`: size, angle, the a..d alphas), so
that the result matches the preview (`drawFillSelGradient()` :19691-19699, `coredrawWelcomeImg()` :76155-76156,
:76191-76196). It checks only that the pattern type matches. With the live preview off (or skipped, e.g. a selection
off the viewport) the frame can belong to another selection, or to the welcome screen (random angle, window size): the
pattern comes out stretched to the new box and turned by the old angle.

**Run EL.1:** «Phyllotaxis» previewed on a wide selection 40,100-440,160 (a frame of 190×28); live preview off; a tall
selection 200,20-260,300: Apply drew 60×280 in the 190×28 frame. With the preview on, the preview redrew in a 28×133
frame and Apply used that.

**Runs at `48e19e2`** (seventh kit, logs H-V23, H-V23b, H-V23c): EL.1's case held, Apply drew the tall selection,
60×280, in the wide one's 190×28 frame. The welcome screen's case held too (V23c.1): with «Solid colour» saved, the
welcome screen's call made directly (start mode 1, «Phyllotaxis»), then the panel opened, the live preview turned off
and the pattern chosen, Apply drew the 200×200 selection in the welcome screen's 950×723 frame, turned by its random
9.1°. Opening a live tool turns the live preview on (`createSettingsGUI()` :28509 at `48e19e2`), so the panel must open
on another fill mode for the case to arise; a first try (V23.2) opened on the «Patterns» mode saved by V23.1, and its
opening preview replaced the frame. Two more cases with the live preview off: «Rectangles» previewed with «Amount» 10,
then 40: Apply drew the 10 stored rectangles, with the preview's pixels exactly; and «New layout» before Apply: Apply
kept the previewed layout.

**Status: fixed in `3ff0d2a`**, on Marius's answer: the same area and options. The stored layout carries a key of the
area (the selection's size, or the image's when inverted), its rotation, the inversion, the start mode, «Amount»,
«Style», «Detail» and the layout seed (:76280-76288 at `3ff0d2a`); without a match Apply draws the layout anew at its
own size, as it did when the pattern differed. With the fix (logs F23-V23, F23-V23b, FG-V23, FG-V23b, FG-V23c): the tall
selection, the welcome screen's frame (now 200×200 at 0°), the raised «Amount» and «New layout» drew fresh layouts. A
previewed Apply still used the preview's frame with «Close panel on apply» ticked, inverted (228×152 for the 480×320
image), rotated by 30° and on a canvas auto-expanded for a selection past the image's corner, and so did a selection
moved without a change of size.

## 24. In the alpha-mask tabs, «Airbrush mode» does nothing

**Checked:** run EF.3 (panel 70), read (the other panels: the same builder).

The box is the only control of `uiADDalphaMaskTabs()` with a fixed handler, `gupdateUIbrushTool` (:59773), and
`updateUIbrushTool()` returns at once unless the brush panel is open (:47714). Nothing submits it: the next stroke keeps
the old mode and the change is not saved.

**Run EF.3:** panel 70, painting tab, simple brush: the box unticked, `BrushToolOverDraw` still 1.

**Status: fixed by Marius in `633fadb`**, run at `48e19e2` (seventh kit, log H-V24). The box has its own handler,
`UIalphaToggleAirBrush()` (:59895 at `48e19e2`), which reads it and saves it, and the mask brush halves its opacity in
airbrush mode (:83681). In panel 70 each click on the box set the variable and the registry; one black dab on the white
mask gave FF000000 with the box unticked and FF7F7F7F with it ticked; the panel opened again with 1 in memory showed the
saved 0. The other panels were not run (the same builder). Seen in passing G was found on the way.

## 25. «Fill behind image»: «Roundness» is not saved

**Checked:** run EH.1.

Panel 68 builds «Roundness» with the fill panel's handler (:54055, `"updateUIfillPanel"`), which returns unless panel 23
is open. The slider's own preview follows the drag, but the handler that schedules `WriteSettingsFillBehindAreaPanel()`
never runs.

**Run EH.1:** roundness 10 → 90 ending with `updateUIfillPanel()`: the registry kept 10 and the panel reopened on 10;
with `updateUIfillBehindPanel()`, 90 and 90.

**Runs at `48e19e2`** (seventh kit, log H-V25) through the slider's own handler, `uiSlidersArray[…, 6]`, called as at a
drag's end: it was `updateUIfillPanel()`; with 90 set, the registry kept 10 and the panel reopened on 10.

**Status: fixed in `02f29b3`**: the slider runs `updateUIfillBehindPanel()` (:54144 at `02f29b3`). With the fix (logs
F25-V25, FG-V25): the registry held 90 and the panel reopened on 90.

## 26. «Circular / Polar»: freehand drawing stays on while its box is greyed

**Checked:** run EI2.

`updateUIdrawParamLinesPanel()` disables «Freehand draw mode» for generator 7 with «Line generator» ticked (:56650-56651),
but `isFreeHandModus()` counts 7 as freehand (:9954):

```
linez := (AnyWindowOpen=30 && (DrawLineAreaBorderCenter<4 || DrawLineAreaBorderCenter=7 || DrawLineAreaLineGenerator=0)) ? 1 : 0
actu := (DrawLineAreaBorderCenter<4 || DrawLineAreaLineGenerator=0) ? "SettingsGUIA: Enable" : "SettingsGUIA: Disable"
```

**Run EI2:** generator 7, «Line generator» ticked: the box ticked and disabled, `isFreeHandModus(5)` 1. A click inside the
selection starts a new box instead of moving it, and the user cannot untick the box there.

**Runs at `48e19e2`** (seventh kit, log H-V26): generators 1 to 8 with the box and «Line generator» ticked: the box
enabled for 1-3 and greyed for 4-8; `isFreeHandModus(5)` 1 for 1-3 and for 7, 0 for 4, 5, 6 and 8. The `=7` came in
`283377f`, when the list had six generators; «Circular / Polar» took the number 7 in `4a1b38a`.

**Status: fixed in `b9c69b4`**, on Marius's answer to decision 8: 7 is dropped from `isFreeHandModus()` (:9962 at
`b9c69b4`). With the fix (logs F26-V26, FG-V26): `isFreeHandModus(5)` is 0 for generator 7, as for 4, 5, 6 and 8; 1-3
are unchanged.

## 27. «Apply tool / Enter» is listed for panels 10 and 64, and closes them

**Checked:** run EA.1, EA.4 (menu bar), EK.10 (context menu).

The menu bar's File menu (:69522) and the viewport's context menu (:72425) leave out the panels that have nothing to apply,
but a comma is missing:

```
If (!isVarEqualTo(AnyWindowOpen, 10  64, 66) && imgEditPanelOpened=1)
```

`10  64` joins into `1064`, so only 66 is left out. For panels 10 and 64 the item runs `applyIMGeditFunction()`, whose
last branch closes the panel.

**Run EA:** the File menu listed «Appl&y tool / Enter» with panel 10 and panel 64 open, as with 23; the call closed both.
**Run EK.10:** with panel 10 open the context menu recorded «Collapse tool panel», «Cancel / close panel», «Apply tool»,
«Apply colour effects inside selection»…

**Status: fixed by Marius in `9002b43`**: both tests read `isVarEqualTo(AnyWindowOpen, 10, 64, 66)` (:69533, :72436),
so neither menu lists «Apply tool» for panels 10, 64 and 66 (read, not run).

## 28. Flood fill toolbar sliders are saved only by a later change in the panel

**Checked:** run EK.9, V28 (eighth kit); read (the fill below tolerance 3).

`tlbrFloodFillSlidersInvoker()` (:108217-108222) gives the toolbar's opacity and similarity sliders the handler `dummy`,
which does nothing; the brush's twin passes `updateUIbrushSoloSlidersTool`, which saves through the panel's handler.
The fill uses the new value, and `GuiUpdateSliders()` redraws the panel's slider with it: `dummy` on a toolbar slider
marks a twin that the panel's slider follows (:110348, :110508). Nothing saves the value until another control of the
panel runs `updateUIfloodFillPanel()` (:47471): closed before that, the panel opens again on the saved value, and so
does the next start. That handler's «tolerance below 3» greying is not redone either: «Cartoon mode» stays ticked and
the four boxes keep their state, a display fault only, since the fill ignores cartoon mode below 3 (:22453, :82733). A
Ctrl+click on the toolbar slider, which asks for a value, sets it and redraws neither slider: stock AutoHotkey calls
`dummy()` and drops the two extra arguments.

The first version of this finding said the panel's slider kept the old value. That half was read, not run, and was
wrong. EK.9 read the registry 0.9 s after the change and never closed the panel.

**Run EK.9:** «End» on the toolbar's similarity slider: `FloodFillTolerance` 255, the registry still 10; «Home» on the
panel's own slider: 0, and the registry 0.

**Runs at `09cd33b`** (eighth kit, logs H-V28, H-V28b): «End» on the toolbar slider: the panel's slider read «Tolerance:
100%», but its control shrank from 229 to 135 px, the toolbar slider's width, since it was drawn into that slider's
bitmap; the next change in the panel restored it (seen under Wine). Closed with «Close» and opened again with nothing
else touched: 10 again. With «Follow thin lines» clicked after the change: 255 saved and read back. Tolerance 255 with
«Cartoon mode» ticked, then «Home» on the toolbar slider: 0, the box still ticked and the four boxes enabled; «Home» on
the panel's slider unticked and greyed them. A Ctrl+click giving 128 (the kit stands in for the held Ctrl and the box):
128 in memory, the panel's slider still at 0%, the registry 0, and 0 after reopening. The opacity slider, «Home»: 3 in
memory, the registry still 205, and 205 after reopening.

**Status: fixed in `c07cb4a`**, on Marius's answer: a toolbar slider marked `dummy` runs its panel twin's handler
(:110124 at `c07cb4a`), so `updateUIfloodFillPanel()` redoes the greying and saves, as when the panel's own slider moves;
a Ctrl+click also redraws both sliders (:110208); the twin is drawn with its own bitmap (:110678). With the fix (log
F-V28): 255 in the registry at once and after reopening; the panel's slider kept its 229 px; «Home» from the toolbar
unticked «Cartoon mode» and greyed the four boxes; the Ctrl+click showed 50% and saved 128; the opacity slider saved 3,
read back as 4 (seen in passing H). A mouse drag, twelve positions (V28d.1, the kit standing in for the mouse): 226
saved, the panel's slider kept its 229 px; it was redrawn 14 times and its screen-reader label set twice, against 13 and
0 at `09cd33b` (logs F-V28d, H-V28d); the drag took 1140 ms against 1072 ms, 720 of them the kit's waits. With the panel
collapsed (V28d.2), «End» was saved at once and the panel opened again on 255.

## 29. «Adjust image colours (legacy)» never reads or saves its alpha-mask tabs

**Checked:** run EL.4.

When alpha painting is turned off, `toggleAlphaPaintingMode()` (:81535) saves `brushAclrAlpha`/`brushBclrAlpha` and only
then sets them from the brush colours (:81721-81724); turning it on reads them back from the registry first (:81636-81637).
So the value saved is the one read when painting started. Panels 23, 24/31, 32, 70 and 89 save the new grey through their
own write timers; panel 74's handler does not, so there the registry never changes.

**Run EL.4:** panel 74, the registry holding ffFFff: painting on gave ffFFff; with 202020 used, off: 222222 in memory,
the registry still ffFFff; on again: ffFFff. The same with C0C0C0. Every activation brings back the saved white.

**Wider than written** (ninth kit, at `a4d9864`): the grey is one setting of many. `coreColorsAdjusterWindow()` (:94635 at
`a4d9864`) calls neither `ReadSettingsBrushPanel()` nor `ReadSettingsAlphaMaskPanel()`, which the other five panels with
the tabs call when they open (:50210, :53127, :53276, :59683, :94885), and `UpdateUIadjustVPcolors()` saves only the
colour adjustments (:95470). Panel 74's tabs therefore show what an earlier panel left in memory, or the start-up values
when 74 is the first panel opened (nothing else reads these settings at start-up), and a change made in them is lost when
the next panel reads the registry. The order described above is the grey's half: in the other panels the handler, which
`BtnTabsInfoUpdate()` runs after each toggle (:52027), saves the new grey about 350 ms later and hides it.

**Runs at `a4d9864`** (log H-APab; H2-APab at `185b1d2` the same): the registry held brush size 111, softness 77,
«Invert mask» ticked and position A 50; panel 74, opened first, showed 50, 60, unticked and 0 (AP.1). Size 222 and
softness 33 set through 74's handler left the registry at 111 and 77 (AP.2), and «Define alpha mask» (70), opened next,
showed 111 and 77 (AP.3); the same change in 70 was saved (AP.4). Three painting cycles in 74 with the greys 808080 and
404040 left the registry as it was (AP.5). In 70, with 303030 set while painting, the registry read in the same thread
just after painting ended still held the old 606060, and 1.2 s later 333333, lightened by finding 34 (AP.5b, at
`185b1d2`).

**Status: fixed in `67546fd`**, on Marius's answers: panel 74 reads both tabs' settings when it opens (:94672-94673 at
`67546fd`) and its handler saves them as the other panels do (:95470-95475); painting's end computes the greys before it
saves them (:81855-81858). Cancel keeps the tabs' changes, as in the other panels; finding 18's restore covers the
viewport's colours only. Saving in 74 also saves the brush type as 1 or 2 (finding 16, intended) and the greys as the
brush tool's colours (seen in passing I, fixed in `ce2a8f3`). With the fix (log F1-APab): 74 opened on 111, 77, ticked
and 50; 222 and 33 were saved, and 70 opened on them; the registry followed 74's greys; in AP.5b the registry held the
new grey at once.

## 30. A stroke within 0.35 s of the previous one is not recorded

**Checked:** run EJ5.

At the end of a stroke `ActPaintBrushNow()` copies the image to `UserMemBMP` and records undo only if the previous stroke
ended more than 350 ms before (:83295). A quick second dab is painted but not recorded: Undo goes back past both, Redo
brings back only the first. Readers of `UserMemBMP` (the flood fill, :82664) miss the dab until the next recorded stroke.
The gate looks like a debounce for the undo list, which would not need to skip the `UserMemBMP` copy.

**Run EJ5:** two dabs, A then B at once: the undo levels went 0 → 2 after A and stayed 2 after B, and `UserMemBMP`
lacked B; Undo removed both, Redo brought back A only. Two dabs 0.8 s apart: 2 → 4 levels, and Redo brought back both.

**Status: fixed in `89af70b`**, on Marius's answer to decision 9: every stroke is recorded. The 350 ms gate is gone from
both of its sites, the stroke's start, which records the first level while fewer than two exist (:83161 at `89af70b`),
and its end, which copies the image to `UserMemBMP` and records the level (:83459); `lastInvoked` went with it. A quick
stroke now costs what every slower one already did: a copy of the image for `UserMemBMP` and one for the undo level.

**Runs at `10c397f`** (tenth kit, batch Za, log H-Za): dab B started 10 ms after dab A ended; the undo levels went
0 → 2 after A and stayed 2 after B, `UserMemBMP` lacked B, Undo removed both and Redo brought back A only (Z30.1); dabs
800 ms apart went 2 → 4 and both came back (Z30.2). Worse than written (Z30.3): after dabs E and F, F started 22 ms
after E ended, the brush panel closed and a fill of 20,20-80,60 applied elsewhere, F was gone from the image:
`FillSelectedArea()` starts from `UserMemBMP`, as 29 lines of the script do (`validBMP(UserMemBMP) ? UserMemBMP :
gdiBitmap`). **With the fix** (log F2-Za): B was recorded (2 → 3) and in `UserMemBMP`, Undo removed B only and Redo
brought it back; F survived the fill.

## 31. Symmetry's Apply calls the alpha masker in preview mode

**Checked:** run EL.5.

`SymmetrySelectedArea()` calls `realtimePasteInPlaceAlphaMasker(1, zBitmap, …)` (:20449). Every other Apply passes 0
(insert text :18033, desaturate :20055, the colour tools :17799, :17892). In preview mode `generateAlphaMaskBitmap()`
takes the viewport bitmap for «current image» masks (:15634) and scales a mask image's blur by the selection's size
(:15703-15704), and the masker keeps the result cached: the same mask gives a different edge with this tool.

**Run EL.5:** the mask «Image bitmap» of the main image, blur 100, one selection: Symmetry's Apply called the masker with
previewMode 1 and blurred the mask by 46; Desaturate's Apply with previewMode 0, and 84.

**Status: fixed in `aba041c`.** `SymmetrySelectedArea()` passes 0 (:20466 at `aba041c`), and the cache key that only
preview mode used is gone.

**Runs at `10c397f`** (tenth kit, batch Za, Z31, log H-Za): as in EL.5, 46 against 84; `backupGdiBMP` was not valid at
either Apply, so both masks came from the same image. The caches preview mode leaves were freed when the panel closed.
**With the fix** (log F2-Za): Symmetry's Apply called the masker with previewMode 0 and blurred the mask by 84, as
Desaturate's; 68 bitmaps were live after it, against 71 before the fix (70 before each Apply).

## 32. The alpha-mask preview leaks a bitmap per frame

**Checked:** run EM (selection past the edge), read (`minimizeMemUsage`).

When the selection reaches past the image or the window, `livePreviewAlphaMasking()` crops the mask with
`getRectFromBitmap()` (:54347), which returns a new bitmap, and never frees it (the dispose is commented out). With
`minimizeMemUsage` on, `generateAlphaMaskBitmap()` does not cache (:15815-15819) and the whole mask it returns each frame
leaks too. Dragging a slider or the selection piles them up.

**Run EM:** «Define alpha mask», a linear gradient, «Limit selection to image bounds» off, selection 300,200-600,400 on a
480×320 image: ten previews left ten more live bitmaps made by `getRectFromBitmap()` (2 → 12); ten more with the
selection inside the image left none.

**Status: fixed in `73814f3`**, widened on Marius's answer. With «Limit memory usage» on (`minimizeMemUsage`),
`generateAlphaMaskBitmap()` keeps no cache and the mask it returns is the caller's, but in preview mode neither
`livePreviewAlphaMasking()` nor `realtimePasteInPlaceAlphaMasker()` freed it (the masker freed it only outside preview
mode, :15909-15911 at `1ac80da`): every preview frame of every live tool with an alpha mask leaked a whole mask. Both
now free the crop and, unless the generator kept it, the mask (:15886, :15910 and :54434, :54444-54445 at `73814f3`).
The generator hands out its cache only while memory usage is not limited (:15661), so a mask it cached before the
option was turned on is replaced, never freed by a caller. In the masker, a crop outside preview mode was freed twice
and the mask it came from kept (read; every caller that passes a selection uses preview mode); each is now freed once.

**Runs at `10c397f`** (tenth kit, batches Zb and Zc, logs H-Zb, H-Zc): in panel 70 with a linear gradient and the
selection past the image, ten previews left ten crops alive (Z32.1, as EM); inside the image, none (Z32.2). With «Limit
memory usage» on before the panels opened, ten previews left ten masks alive in panel 70 (Z32.6.1) and ten in
«Desaturate», through the masker (Z32.6.2); all stayed after the panels closed. Past the image, with the option on, 19
more in panel 70 (Z32.4). Turned on over filled caches, the option changed nothing (Z32.3, Z32.5): the caches answered.
**With the fix** (logs F2-Zb, F2-Zc): no case left a bitmap, though the crop ran ten times in Z32.1 and Z32.4 as before;
in Z32.3 the mask cached before the option was turned on was freed (56 → 55 live bitmaps).

## 33. A failed fill leaks a copy of the image

**Checked:** run EL.3 (the leak), read (the expanded canvas).

`FillSelectedArea()` (:18271) clones the whole image, then returns on a failed core fill (:18334-18339) without
disposing the clone or calling `coreFillSelectedArea("kill")`. If the canvas had been expanded for a selection past the
edge, the expansion stays and the selection is not restored. Finding 4's blank mode reached this path at every Apply,
until `bce1f69`.

**Run EL.3:** three Applies with finding 4's blank mode: the live GDI+ bitmaps QPV tracks went 57 → 57 → 58 → 59.

**Status: fixed in `803917a`**, on Marius's answers: a failed fill leaves the image as it was and frees only its copy.
Both failures after the expansion, the fill's and that of the copy's allocation, now take one branch (:18353-18381 at
`803917a`). It frees the copy and, when the canvas was expanded, crops it back to the original image, which the
expansion only padded with transparent borders (:18358), then puts back the selection, `currIMGdetails.HasAlpha` and
the coordinates the expansion shifted, `prevImgSelX1` to `prevImgSelY2`, `VPstampBMPx` and `VPstampBMPy`
(:18361-18373). `currentImgModified` stays 1, as after any failed fill: `mergeViewPortEffectsImgEditing()` sets it
before the expansion (:17558 at `1ac80da`). The fill's caches stay for a retry, and with them a painted alpha mask:
`coreFillSelectedArea("kill")` still runs only after a fill that worked.

**Runs at `10c397f`** (tenth kit, batches Zb and Zc, logs H-Zb, H-Zc) and at `1ac80da` (batch Zd, log H2-Zd): finding
4's blank mode still fails (Marius's `9002b43` removed the writer's guard, under finding 4), and its Applies added a
live bitmap each from the second on (Z33.1, as EL.3). The expanded canvas, read before, held. The kit makes the fill
fail (`drawFillSelGradient()` returns nothing) or its copy (none is made); either left the image grown (600×400,
511×360, 620×420, 570×400) with `HasAlpha` 1, and past the top or left edge the coordinates shifted. On a freshly
opened image the expansion
records the original as the first undo level and leaves the grown canvas unrecorded, so Undo changed nothing (Z33.3,
Z33.5, D1, D3); after an earlier edit, Undo went to the level before that edit, and Redo to the edit's, without the
expansion (Z33.7). **With the fix** (logs F2-Zb, F2-Zc, F2-Zd): the blank mode's Applies left no bitmap; each forced failure left
the image as before Apply, its signature (every 8th pixel of every 8th row) the same, with the selection, `HasAlpha`
and the shifted coordinates back, also for a rotated ellipse past the top-left corner and for a rectangle past both
sides after an edit (D1, D2), and with the copy's message for the copy (D3); Undo then acted as if the Apply had not
run. A fill that works (Z33.4, Z33.6, D4) expanded the canvas and recorded it, and Undo brought the original size back
(at `10c397f` and `1ac80da` Z33.4 and D4 did not, through seen in passing M).

## 34. The mask brush's grey gets lighter each time alpha painting ends

**Checked:** run AP.5, AP.6, AP.7 (ninth kit, at `a4d9864` and `185b1d2`); read (the picker, the colour dialog).

`convertColorToGrayscale()` (:50835 at `a4d9864`) weights red, green and blue by 0.308, 0.650 and 0.095 (:50837-50839),
which add up to 1.053, and snaps a result within 2 of 0 or 255 to it. When painting ends, `toggleAlphaPaintingMode()`
converts the brush colours again (:81857-81858), though they are greys already, and the result is saved: an unchanged
grey comes back about 5% lighter at each start and reaches white after enough cycles. The picker (:50723) and the colour
dialog (:60903) convert a colour picked in the tab with the same weights, so a grey picked there is lightened at once
(read; the kit's dialog stub answers before the conversion). Only alpha painting uses the function.

**Runs at `a4d9864`** (logs H-APab, H-APc): in 70, three painting cycles with nothing touched gave 808080 → 878787 →
8E8E8E → 969696 and 404040 → 434343 → 474747 → 4B4B4B, each value saved (AP.5); C0C0C0 → CACACA → D5D5D5 (AP.6). At
`185b1d2` (log H2-APab), 245 of the 256 greys changed (AP.7), F1F1F1 and up all to FFFFFF.

**Status: fixed in `a8033a0`**, on Marius's answer: the Rec. 709 weights 0.2126, 0.7152 and 0.0722 that the app's
greyscale effects use (:50837-50839 at `a8033a0`; the effects at :29750, :38282). They add up to 1, so a grey maps to
itself. Picked colours give other greys than before: FF0000 gives 363636 (was 4F4F4F), FF9900 A4A4A4 (was B2B2B2). With
the fix (log F2-APab): 808080 and 404040 stayed through three cycles in 70 and in 74; of the 256 greys only 010101 and
020202 (to 000000) and FDFDFD and FEFEFE (to FFFFFF) change, by the snap.

## 35. With the toolbar shown, «Fill shapes» and «Insert text» lose the mask brush's opacity

**Checked:** run AP.6 (ninth kit, at `a4d9864`, the toolbar shown and hidden).

The mask brush has its own saved greys (`brushAclrAlpha`, `brushBclrAlpha`) but paints with the brush tool's opacities,
`BrushToolAopacity` and `BrushToolBopacity`. With the toolbar shown and painting off, the handlers of panels 23 and 32
copy their colours' opacities into those (:58364-58372, :60038-60049 at `a4d9864`), so that the toolbar shows the
panel's colours; painting's end runs the handler, and its start restores only the greys (:81770-81773). The opacity set
in the «Paint mask» tab is lost each time painting ends.

**Runs at `a4d9864`** (logs H-APc, H-APc-notb): with the toolbar shown, opacity A set to 60 in the tab came back as 250,
the fill's and the text's opacity, after painting ended, and stayed 250 when painting started again, in 23 and in 32. In
70, and in all three with the toolbar hidden, it stayed 60.

**Status: fixed in `2b02696`**, on Marius's answer: the mask brush has its own saved opacities, `brushAopacityAlpha` and
`brushBopacityAlpha` (:142 at `2b02696`; read and saved with the other mask settings, :50552-50553). Painting's start
puts them in the brush's opacities and redraws the tab's two sliders (:81775-81786); its end saves the opacities in use
(:81868-81873). Until the first end they are blank, and painting starts on the brush tool's opacities as before. With the
fix (logs F3-APc, F3-APc-notb): 60 came back at each start in 23 and 32 with the toolbar shown, the slider drawn at 23%;
70, and the toolbar hidden, as before. Batch AB on the same text (log F3-APab) gave the results of findings 29 and 34
again. Painting's start now hands the mask's opacities to the brush tool (seen in passing I, fixed in `ce2a8f3`).

## 36. Insert text: with an alpha mask, the preview keeps the previous text

**Checked:** run TM.5, TM.6, TM.7, TM.9 (thirteenth kit, at `169384b`).

The insert-text preview masks its text through the alpha masker, `realtimePasteInPlaceAlphaMasker()` (:15842 at
`169384b`). The masker keeps its last result under the ID it is given (a string of the values the result depends on)
and the size of the bitmap, and returns that result while both match, a failed one too (:15863-15864, :15910,
:15919-15920). The ID that `livePreviewInsertTextinArea()` gives (:18289-18290) names the text's options but not the
text, «Rotate text by 90°» or the crop of a text box that passes the window. The text box is the rendered text's own
rectangle, which the mask spans. So, with a mask on:

- an edit that keeps the box's size, such as a change to a line shorter than the longest, shows the previous text;
- zoomed in, with the box past both window edges, a pan keeps the bitmap's size, and the preview keeps the old crop:
  the mask stays where it was while the text moves.

Either lasts until another value of the ID changes. Apply is not affected.

**Runs at `169384b`** (logs H2-TMb, H3-TMc): a white image, the text and its background the same green, a linear
gradient mask from 0 at the left to 255 at the right. In TM.5 the middle line of three went from MM to MMMM and back:
with the mask on, a hash of the preview over the box stayed the same for all three (the mask itself was missing then,
see the status of 2026-12-14); with it off, MMMM changed the hash and MM brought it back. In TM.7, two lines of twelve
M at zoom 2.55 made a box from -112 to 1061 in a 950-pixel window; after a pan of 89 pixels the mask's weights across
the box read 37, 74, 110, 147, 183, 220 where a freshly built preview read 18, 54, 91, 127, 164, 200. With `201f7f4`
alone (logs F1-TMb, F1c-TMc) the mask showed, over the previous text and with the old crop.

**Status: fixed in `a968b74`.** The ID carries `prevState`, the state the reused text bitmap was rendered from,
«Rotate text by 90°», and the crop's offset inside the box (`objSel.dx - sx`, `objSel.dy - sy`), which stays 0 for a
box in view (:18293 at `a968b74`). It does not carry the panel's text: within 50 ms of a preview,
`livePreviewInsertTextinArea()` reuses its last render while the panel's values are already new (:18169 at `169384b`),
so an ID built from the text would keep the old render under the new text, and the render 100 ms later (:18316) would
get it back. With the fix (logs F3-TMb, F3-TMc, F3b-TMe): MM, MMMM, MM gave three hashes, the first and last equal;
MMMM set within 50 ms of a preview (TM.6) showed the old text at once and its own 900 ms later; after the pan the
weights read 18, 54, 91, … as in a fresh preview; ten 89-pixel moves of a box in view masked nothing again (TM.9: no
cache miss, as at `169384b`). A first version keyed on the window's position masked again at every move (log F2b-TMe:
ten misses) and was replaced before it was pushed. The time of a preview call changed by less than the runs' noise
(TM.8: with the mask off, which the fix does not touch, the same call averaged 36 to 71 ms from one run to another). Not
run on Windows.

## Small things

✅ marks a fixed one.

a. **«Switch live tool» checks the wrong entry** (read): `createMenuLiveTools()` checks and disables «Adjust image
   colours» when panel 74 is open (:72243), but that entry opens panel 89 (:72217); with 89 open nothing is checked, and
   choosing it again only logs «You cannot reopen the same window». «&Insert te&xt» has two mnemonics.

   **Status: half fixed by Marius in `1ac80da`** (read, not run): the entry is «Insert te&xt» (:72397 and :72411 at
   `c7630d6`). The check stays wrong: with panel 74 open it marks «&Adjust image colours» (:72424-72425), which opens
   panel 89 (:94971), and no entry is checked while panel 89 is open.

b. ✅ **The chosen pattern is never saved** (run ED.1): `FillAreaWelcomePattern` has no `RegAction`; the registry held
   nothing after a save, and the list starts on «Horizontal lines» at every start.

   **Status: fixed by Marius in `6959993` and `3e4bd4d`** (read, not run): `ReadSettingsFillAreaPanel()` saves the
   pattern and reads it back clamped to 1-23, the list's 23 patterns (:50534 at `c7630d6`); the panel reads it when it
   opens (:53188) and saves it through `WriteSettingsFillAreaPanel()` (:58513). `6959993` wrote the name with a
   trailing space (status of 2026-12-13); `3e4bd4d` dropped the space.

c. **Slider ranges differ from the read-back clamps** (read), so an end value moves by one or more after a restart: text,
   border and background opacity 2-255 vs 3-255 (:59665-59676, :59534-59544); `imgColorsFXopacity` 3-255 vs 2-255
   (:94514, :94669); line thickness up to 1400 on images over 250 MP vs 700 (:53367, :53696, :50412, :53571); eraser
   opacity 0-255 vs 4-255 (:53993, :53973); texture size 10-250 vs 0-200 (:58225-58226, :50375-50376); flood fill
   opacity 3-255 vs 4-255 and tolerance 0-255 vs 0-256 (:53935, :53944, :47475, :47481); brush size 1-990, 2-980, 2-950
   vs 2-990; `alphaMaskPreviewOpacity` 1-255 vs 10-255 (:53216, :50467).

d. **Settings never saved** (read): `DrawLineAreaCropShape`, `DrawLineAreaPolarMode`, `DrawLineAreaPolarSection`,
   `DrawLineAreaThickScale`, `DrawLineAreaMitersBorder`, `FillAreaBlurAmount`, `FillAreaDoBehind`, `EraseAreaUseAlpha`,
   `BlendModesPreserveAlpha`, `BlendModesFlipped`, `UserSymmetricaCenteringMode`, `FloodFillEightWays`,
   `FloodFillCartoonMode`, `FloodFillSelectionMode`, `BrushToolBlendMode`, the `BrushToolRandom*` options,
   `BrushToolSymmetryX/Y`, `BrushToolPenData` (no `RegAction` or `INIaction` names any of them). Symmetry's hue, saturation, brightness and contrast sliders (`BlurArea*`)
   are saved only by the blur panels' readers (:54573-54584). Some are surely meant for the session only.

e. ✅ **`BtnDrawShapeSelectedArea()` submits the wrong panel** (read): it calls `updateUIfillPanel("noPreview")`
   (:58407), which returns at once in panel 65. No effect found: every control already submits through its own handler.

   **Status: fixed by Marius in `1ac80da`** (read, not run): `BtnDrawShapeSelectedArea()` (:58566 at `c7630d6`) no
   longer calls `updateUIfillPanel()`.

f. ✅ **`PasteInPlaceOrientation` reads back clamped to 1-7** (:49806) for a four-row list (:50192): only an old or
   hand-edited 5-7 reaches it, and then the next submit leaves it blank.

   **Status: fixed by Marius in `1ac80da`** (read, not run), with seen in passing C: the setting is read back clamped
   to 1-4 (:49942 at `c7630d6`), the list's four rows (:50330).

g. **«Sliced pie» reads inverted** (read): ticked draws an open arc, unticked a pie wedge (`createPiePath()`
   :23773-23781). The fill panel forces 0 (:53090) and «Fill behind image» 1 (:54037), so the two fill different shapes
   for the same partial ellipse.

h. ✅ **Small GDI+ leaks** (read; run L1 to L5, eleventh kit): the erase preview on a huge image under 32 bits replaces
   its checkers brush by a black one and leaks the brush and its 4×4 bitmap at each redraw (:54190-54201);
   `HugeImagesDrawParametricLines()` leaks one path per Apply for generators 4-8 (:21766-21778);
   `livePreviewHugeImageFillSelArea()` disposes a bitmap while its bits are locked and leaks the gradient bitmap and a
   path when a lock fails (:18970-18980); `ActFloodFillNow()` leaks a full-image clone and its Graphics when a
   selection-mode fill returns 0 (:82737-82776); `MainPanelTransformArea()` keeps the FreeImage copy of a pasted file
   when the panel fails to open on a huge image (:50010-50033, :50059-50068).

   **Runs at `1da5a02`** (batch La, log H-La; at `44f0a9b` the same results, log H2-La): all five held. The kit counts
   the GDI+ paths, brushes and Graphics objects made and deleted through `lib/Gdip_All.ahk`, and the bitmaps in QPV's
   own record; the failures that are hard to cause (a LockBits, the paste's viewport stamp, the DLL's lines mask) were
   forced. Ten preview frames of the erase panel on a teleported 24-bit image left ten checkers brushes, with «Fade
   selected area» on or off; none on a 32-bit huge image or a normal image (L1). Beyond what is written above:

   - the empty margins path also leaks in `coreDrawParametricLinesTool()`, one per preview frame on normal and huge
     images and one per normal-image Apply, for generators 4 to 8 (ten frames, ten paths); the huge Apply also leaked
     its lines path when the DLL's mask preparation failed (L2);
   - the huge fill preview also leaks the invert path when the image copy's lock fails, with «Invert selection area»
     (L3);
   - the flood fill needs no failure to return 0: an exact fill (tolerance 0) in selection mode 2 or 3, clicked on a
     pixel of the fill colour, returns 0 and leaves the full-size copy and its Graphics at each click (L4);
   - the paste leaks on the «Failed to retrieve and prepare the image» exit only; the run forced the viewport stamp to
     fail (L5). Read, not run: the same exit follows a failed copy of the stamp, a failed rescale already frees the
     FreeImage copy (`rescaleFIMbmpGDIp()`), and so does the exit for a panel that does not open.

   **Status: fixed**, on Marius's answers (2026-12-12): the erase preview deletes the checkers brush before the black
   brush replaces it (`e09a232`, :54328); the parametric lines delete the margins path when another generator made the
   lines, in `HugeImagesDrawParametricLines()` (:21873-21874) and `coreDrawParametricLinesTool()` (:23632-23633), and
   the huge Apply deletes its lines path when the mask preparation fails (:22034-22035; `192ce19`); the huge fill
   preview's two lock failures delete the invert path, and the gradient's unlocks the image copy before disposing it and
   disposes the gradient bitmap (:18991, :19019-19024; `88dbda1`); the flood fill frees its copy and Graphics whenever
   it made them (:82978-82982, `962c317`); the paste's failure exit frees the FreeImage copy this call loaded, through
   its own handle, not `oldSelectionArea[11]`, which a call that loaded nothing may hold from before (:50178-50179,
   `7a5891d`). Line numbers at `7a5891d`.

   **Runs with the fixes** (log F-La): every count above is 0, the forced mask failure included; no path, brush or
   Graphics is deleted twice and no bitmap is disposed while locked; the paste's exit frees its copy, and a broken file
   pasted after a paste that opened frees nothing. The preview layer after the last frame (every 8th pixel of every 8th
   row) and the image after each Apply and flood fill have the signatures of H2-La. Not run: the paste's clipboard
   route, which ends in the same exit; a flood fill in selection mode 4 (the alpha mask) and one in mode 3 that changes
   pixels, through the moved frees; the lock and stamp failures other than forced; Windows.

i. **The flood fill refuses the first row and column** (read): `ActFloodFillNow()` tests `kX<1 || kY<1` (:82685) and
   answers «Please click inside the image» there.

j. **Dead or idle branches** (read): `coreDrawLinesStuffTool()`'s `DrawLineAreaBlendMode>0` (:23658) is always true, so
   its gamma branch never runs (`>1` was likely meant); `TextInAreaValign=13` (:18129) can never be; `drawFillSelGradient()`
   compares the colours, not their opacities, with 254 (:19742), in a block its caller can never reach (:19251-19252,
   :19270).

k. **Brush leftovers** (read): the «Size × 2/4» label is set when the panel is built (:47037) and is wrong after moving
   between normal and huge images with the panel open; a «Replace» blend mode left from the soft brush forces airbrush on
   the simple brush and the eraser, whose blend list is hidden (:83025, :83379).

l. **Alpha-mask leftovers** (read): `generateAlphaMaskBitmap()` takes the size of `externBMP`, a 0/1 flag, instead of
   the bitmap (:15644), so the mask image's size is not in the preview's cache key; `Choose%uiPasteInPlaceAlphaDrawMode%`
   on a check box (:59771) does nothing; while alpha painting, a click on the transform panel's «Paint alpha mask» tab
   moves `CurrentPanelTab` past the last tab (`BtnTabsInfoUpdate()` :51938-51942).

m. **Panel 74's «Invert selection area»** (read) is `EraseAreaInvert`, shared with panels 25 and 55: it is saved at Apply
   (:58015) but panel 74 never reads it back, so it shows whatever the erase or desaturate panel loaded last.

n. **`UpdateUIadjustVPcolors()` passes undefined `actionu, b`** to `livePreviewsImageEditing()` (:95307): panel 74's
   slider drags skip the 25 ms slider debounce and redraw at every event.

o. **The fill-behind preview is not clipped to the shape** (read, preview only): outside an ellipse or triangle it shows
   the image faded over the hatch (:54429-54440), where Apply leaves the image as it is.

p. **`compositingQuality` sits in the PageUnit slot** (read): `trGdip_GraphicsFromImage(A_ThisFunc, newBitmap, 7, 4,
   compositingQuality)` at :17746 and :17849; the other tools pass `7, 4,, compositingQuality`. Harmless: the area is
   cleared before its one draw.

q. **The Undo / Reopen bar shows after a refused Apply** (read): `applyIMGeditFunction()` calls `quickBarUndoReopen()`
   whatever the tool's function did (:6213-6214), e.g. after «Operation abandoned».

r. **`prevOpenedWindow[5]` and `[6]` are never read** (read): `createSettingsGUI()` stores 0 and `o_ImgQuality` there
   (:28419, :28480).

## Seen in passing

✅ marks a fixed one.

- **A. A test that is always false** (read): `WinClickAction()` tests `prevOpenedWindow[1, 1]=-1` (:10121), a field of a
  number, which is always blank; the -1 it looks for is `prevOpenedWindow[1]`, set at :106450. Only the 400 ms half of the
  guard of panels 1, 33 and 61 works.

- **B. Panel 74 reloads an RGBA image converted from huge-image mode** (run Su, fourth kit): after the conversion of a
  200100×300 RGBA TIFF opened in huge-image mode, opening «Adjust image colours (legacy)» draws the image anew through
  `ResizeImageGDIwin()`, `CloneScreenMainBMP()` and `LoadBitmapForScreen()`, which loads the file with `LoadFimFile()`,
  then `ReloadThisPicture()` runs: the panel stays open over the FreeImage image, 200100×300 again, with no selection.
  At `c4f1aae` it happens at the second press (log H-Su), since `5dc6290` at the first (F7-Su). The RGB TIFF and panel
  81 keep the converted image. Not traced further.

- ✅ **C. A fresh profile turns the transformed area by 270°** (read; run EN.1, Sf2.2): `PasteInPlaceOrientation` starts at
  4 (:256 at `c4f1aae`), the list's «270°» (:50242), until a value is saved; the panel's reset sets 1 (:50304). EN.1
  took the rotation branch for that reason («Rotating the image at 90°», FreeImage turning counter-clockwise), and in
  Sf2.2, with 4 set, the moved 100×70 area landed turned, as 49×70.

  **Status: fixed by Marius in `1ac80da`** (read, not run): the setting starts at 1 (:257 at `1ac80da`) and is read
  back clamped to 1-4 (:49888).

- **D. The viewport's colour depth reloads a huge image from its file** (run Sy at `c4f1aae` and `59407d7`): on a
  teleported image with no panel open, `MenuSetImageDepth4bits()` sets `RefreshImageFile`, which loads the file through
  `CloneScreenMainBMP()` and `LoadFimFile()`: the FreeImage image, with whatever the file lacks, and the huge undo history
  are gone. `CloneScreenMainBMP()` keys its cache on the dithering and the viewport rotation as well (:80159 at
  `c4f1aae`), and panel 10's colour depth, dithering, rotation and background texture take the same path (run Sz,
  finding 7); the rotation only on an image small enough for its slider (finding 7, run DR.2). A real huge file with
  unsaved edits was not tried.

  **Status, 2026-12-09:** Marius blocked the simulated colour depth on huge images in `c06e401` and `3773c1e`: Q and
  Shift+Q refuse with a message (:11354 at `61f1953`), the menus leave out its items, and panel 10 disables its depth
  list and its dithering and background texture boxes, and hides «B/W dithering». `61f1953` sets the depth back to the
  default, and saves it, when a huge image opens from disk. After that load it builds again the **reload key**, the
  settings that `ResizeImageGDIwin()` compares with those of the last load to decide whether to load the file again. Run
  D (fifth kit; logs head-3773c1e-D, reset-only-D, new-D): 4 bits on a normal image, then each 200100×300 TIFF opened,
  inverted, zoomed and redrawn. At `3773c1e` the depth stayed at 4 bits and the RGBA TIFF's `HasAlpha` became 0. With
  the reset alone, the next redraw loaded the file again and the inversion was lost. At `61f1953` the depth is the
  default, the file loads once, the inversion stays and `HasAlpha` stays 1. A teleport with 4 bits set also leaves the
  depth at the default (run DR.1). Still open (read, not run): the Preferences box «Perform dithering on colour depth
  changes» (:60115 at `61f1953`) makes a huge image load its file again; panel 40's depth list (:45306) works in
  thumbnails mode while a huge image is still held, and the file loads again on the way back; after a huge image was
  shown, Q is refused in thumbnails mode too.

- **E. The alpha mask's «Scale» returns to 100 whenever a panel with the mask tabs opens** (run Ga.6, sixth kit, panel
  70; read for panels 23, 24/31, 32, 74 and 89): `uiADDalphaMaskTabs()` builds the slider as «Scale: $€ %» (:59841 at
  `dc3e106`) and `updateUIalphaMaskStuff(1)` relabels it «Scale: $€%» (:49544), without the space, so
  `GuiSetSliderProperties()` resets it to 100 (to 1 for «Blur strength», mask type 5), as in finding 12. Panel 70 runs
  that relabel from a timer as it opens (:53318), the other panels when the mask's tab is shown. The scale is never saved
  (its `RegAction()` is commented out, :50543), so the loss is within a session: in Ga.6 a scale of 150 on a
  linear-gradient mask came back as 100 when panel 70 opened again.

- **F. Texture sizes above 200 come back as 200** (run Gh, sixth kit, at `dc3e106`): «Texture» gives its two size
  sliders the range 10 to 250 (:58411 at `dc3e106`), while the fill panel reads `FillAreaGradientPosA` and
  `FillAreaGradientPosB` back clamped to 0-200 (:50456-50457). Since finding 12's fix the values survive reopening, which
  shows it: 150/250/240, saved as such, came back as 150/200/200 and were saved so.

- ✅ **G. While a mask is painted, T toggles «Airbrush mode» but not the tab's box, and the panel's next change undoes
  it** (run V24.2, seventh kit, panel 70; read for panels 23, 32, 74 and 89): `toggleBrushAirMode()` (:81462 at `48e19e2`)
  flips `BrushToolOverDraw` and saves it, but ticks the box only for panels 64, 24 and 31. In panel 70 the variable and
  the registry became 1 and the box stayed unticked; the panel's own handler, `updateUIalphaMaskerPanel()`, then read the
  box back: 0, saved.

  **Status: fixed in `3963341`**, on Marius's answer: the box is ticked in panels 23, 32, 70, 74 and 89 too (:81476 at
  `3963341`). With the fix (log FG-V24): the box followed to 1, and the handler kept it.

- **H. A flood fill opacity of 3 comes back as 4** (run V28.6, eighth kit, at `c07cb4a`): both opacity sliders, the
  panel's and the toolbar's, reach 3 (:54021, :108383 at `c07cb4a`), while `ReadSettingsFloodFillPanel()` reads the
  value back clamped to 4-255 (:47556). In F-V28 the toolbar's «Home» saved 3, and the panel opened again on 4.

- ✅ **I. After alpha painting, the brush tool keeps the mask brush's greys and opacities** (run AP.6, AP.8, ninth kit):
  painting's start puts the greys in `BrushToolAcolor` and `BrushToolBcolor` (:81772-81773 at `a4d9864`), the colours of
  the brush tool (64) and the toolbar, and its end does not put the old ones back; each panel's settings writer saves
  them under the brush's keys (`delayedWriteTlbrColors()` :50827, through :50557). Only panels 23 and 32 with the toolbar
  shown put their own colours back. At `a4d9864` red and blue became 434343 and CACACA, and the «Brushes tool» opened
  with those, in 70 with the toolbar shown or hidden and in 23 and 32 with it hidden (logs H-APc, H-APc-notb). Since
  `67546fd` panel 74 saves them too (log F1-APab). Since `2b02696` the mask's opacities follow the same way: with nothing
  moved, the brush tool kept 200 and 120 at `a8033a0` and opened on 60 and 90 at `2b02696` (AP.8, logs H3-APd, F3-APd).
  With the toolbar shown, opening panel 23 or 32 already puts those panels' colours in the same keys (AP.6.2, AP.6.3:
  FF0000 and 200 became 252525 and 250), so the keys act as one current colour, as the brush type does in finding 16.
  Decision 11.

  **Status: fixed in `ce2a8f3`**, on Marius's answer to decision 11. Painting's start keeps the brush tool's two
  colours and two opacities in a static of `toggleAlphaPaintingMode()` (:81674, :81850 at `ce2a8f3`) before it puts the
  mask's in their place; its end, once the mask's are saved, puts them back, saves them under the brush's keys at once
  (`delayedWriteTlbrColors(1)`) and redraws the tab's swatches and opacity sliders (:81876-81884). Panels 23 and 32
  with the toolbar shown then put their own colours in, as before (:81892). Which colour is active
  (`BrushToolUseSecondaryColor`) stays shared, on his answer. Reading the mask's settings and the swap now run after
  the mask bitmap is made (:81846-81860), so a start whose bitmap cannot be made leaves the brush tool's colours alone
  (read: no run reached that branch, :81835-81843). After painting ends, the greyed opacity sliders of the «Paint mask»
  tab show the brush tool's opacities, as when the panel opens (78% in the runs, where the mask's 23% stayed before).
  Each end follows a start that filled the static (read): opening a panel clears `liveDrawingBrushTool`, and of the
  other sites that set it to 1, the keys, the brush menus and the mouse need it set already, the toolbar's brush buttons
  and the selection toggles act only in panels 64 and 66, and `tlbrChangeBrushWet()` and `tlbrChangeBrushFXblur()` are
  never called; in the mask panels only the toggle's start turns painting on.

  **Runs at `bab977b`** (batch E, log H4-APe), the brush tool at FF0000/200 and 0000FF/120, the mask at 404040/C0C0C0
  and 60/90: with opacity A moved to 33 while painting, memory and registry held 404040, C0C0C0, 33 and 90 right after
  painting's end, read in the same thread, in 70, 74 and 89, and the «Brushes tool» opened with them (AP.9); ended
  through the close button, 404040, C0C0C0, 60 and 90 (AP.10); after an exit with painting on, the registry kept
  404040, C0C0C0, 44 and 90 under the brush's keys (AP.12). **With the fix** (logs F4-APe, F4-APc, F4-APc-notb,
  F4-APd, F4-APab): right after painting's end the brush tool had FF0000, 0000FF, 200 and 120 back, in memory and in
  the registry, in 70, 74 and 89, while the mask kept 33/90 and its greys, which came back at the next start; the
  «Brushes tool» opened on FF0000/200 and 0000FF/120; the same through the close button, the active colour staying B;
  after the exit the registry held FF0000, 0000FF, 200 and 120, and the mask 44/90. In AP.6 and AP.8 the brush tool
  opened on its own colours and opacities, the toolbar shown or hidden, except after 23 and 32 with the toolbar shown,
  which put their own colours in as before; the mask's 60 came back at each start. Batch AB gave the results of
  findings 29 and 34 again; only the brush tool's colours after each end differ, now its own.

- **J. Painting a mask from «No alpha mask» unticks «Invert mask» and saves it** (run AP.5, ninth kit): with no mask to
  start from, painting's first start sets `alphaMaskColorReversed` to 0 (:81810-81814 at `a4d9864`), and the panel's
  writer saves it; in AP.5 the registry went from 1 to 0. Read as deliberate, since a fresh white bitmap inverted would
  hide the whole area; not asked.

- ✅ **K. The toolbar pairs the fill colour with the line tool's opacity** (read; run K.1 to K.4, twelfth kit):
  `fromPanelColorsToColorsSwatch()` gives «FillAreaColor» `DrawLineAreaOpacity` (:50815 at `a4d9864`). When painting
  ends, the fill panel's handler puts `FillAreaOpacity` back about 100 ms later, so AP.6.2 ended on 250, the fill's.

  **Runs at `3e4bd4d`** (batch KLb, log H-KLb), the toolbar shown, the line tool's opacity 77 and the fill's 180 and 140
  saved: opening the fill panel saved 77 as colour A's opacity, and the panel's handler put 180 back within half a
  second (K.1.1); when alpha painting ended in it, A held 77, in memory and in the registry, until the handler ran
  within a second (K.2); after the toolbar was hidden and shown again, A kept 77 (K.3, 1.7 s later); with the secondary
  colour active, A kept 77 and B took 180 (K.1.3, seen in passing N). «Draw shapes» gave A its own 77 (K.4).

  **Status: fixed in `578a914`**: the first colour takes `FillAreaOpacity` (:50876 at `5e4c895`, in N's form). With the
  fix (log F-KLb): 180 in memory and in the registry 120 ms after the panel opened, in the same thread as painting's
  end, and after the toolbar came back; «Draw shapes» still gave 77.

- ✅ **L. Paste in place, insert text and draw shapes keep an expanded canvas when they fail** (read; run KLa, KLc, KLd,
  KLf, twelfth kit): like the fill before `803917a` (finding 33), the three expand the canvas first (:14234, :17963,
  :22838 at `1ac80da`) and leave it, unrecorded, when the image copy or its graphics cannot be made; those branches also
  return before the selection is put back (:14248-14262, :17973-17983, :22855-22865). Paste in place's failed transform
  (:14276) and insert text's failed drawing (:18085) put the selection back but keep the canvas. Not run; not asked.

  **Runs at `6959993`** (batches KLa and KLc, logs H-KLa, H-KLc) **and at `3e4bd4d`** (batches KLd and KLf, logs H-KLd,
  H-KLf), a 480×320 image, «Auto-expand canvas» on, the selection -60,-40 to 200,150, turned by 15° for insert text and
  draw shapes and by 20° in the pastes of KLd and KLf, the failures forced by the kit: every failure kept the grown
  canvas, as written; what was read about the selection was wrong both ways. When the image copy or its graphics failed,
  the selection stayed where a successful Apply leaves it, moved with the canvas, its rotation kept (paste 0,-8 to
  260,182 on 540×352, text 0,0 to 260,190 on 540×360, shapes 10,10 to 270,200 on 550×370). The failures that reach the
  restore (the paste's transform, the text's drawing, the shapes' blend) put back the last level of the selection
  history, which held nothing of this Apply: on a freshly opened image the expansion's own rectangle without rotation
  (paste -60,-32 to 480,320), after an edit the selection's old coordinates, -60,-40 to 200,150, on the grown canvas. A
  retry after them grew the canvas again: on a fresh image 594×384 (paste), 600×400 (text), 630×430 (shapes) and 600×400
  (parametric lines with a generator; KLd), after an edit 600×384, 600×400, 620×420 and 600×400 (KLf). In H-KLa the text
  box was empty and insert text's own drawing failed, with the same result.

  **Status: fixed in `5e4c895`**, on Marius's answers (record the moved selection, restore it at every exit, through a
  helper; the canvas stays grown): the expansion records the moved selection in the selection history (:14238, :17976,
  :22893 at `5e4c895`), and every exit, the early returns included, puts it back through `restoreLastSelUndoLevel()`
  (:17350; :14264, :14292, :17998, :18113, :22914, :22948), which the fill's restore also calls (:18409). With the fix
  (logs F-KLa, F-KLc, F-KLd, F-KLf): every failure, on a fresh image or after an edit, left the moved selection with its
  rotation, and a retry drew, one undo level more, without growing the canvas again. A failed Apply leaves one more
  level in the selection history, the moved selection. Successful Applies left the same selections and history counts as
  before; with the selection inside the image, where the canvas does not grow, the selections were the same. The fill,
  whose restore only moved into the helper, gave the same lines in the tenth kit's batch Zd before and after (logs H-Zd,
  F-Zd). Not run: free lines in parametric lines (they skip the expansion); Windows.

- **M. A tool that fails after expanding the canvas can cost the image's first undo level when it is opened again**
  (run D2, D4 at `1ac80da`, Z33.4 at `10c397f`, tenth kit): on a freshly opened image the expansion records the original
  as the first level, and `recordUndoLevelNow()` then refuses a record whose key equals that one (:16915-16921 at
  `1ac80da`); the key holds the image bitmap's address. When the tool fails, nothing is recorded after it, and the guard
  stays armed. If the same file, opened again, gets the same address (read), the first-level record of its first edit
  is refused («already recorded undo state» in the journal), the first level is taken later, from the edited image,
  and Undo cannot bring the original back. In D4, after D3's failed fill, Undo kept the expanded 510×320; Z33.4, after
  Z33.3, kept 600×400; in D2, after D1, Undo stopped at the earlier edit's result. Z33.6, after Z33.5's failure,
  recorded the original: the address differed. Since `803917a` the fill no longer arms the guard: its rollback's
  first-level call, with a first level present, clears it (:16963 at `1ac80da`); Z33.4, D2 and D4 recorded the
  original in F2-Zb and F2-Zd, with no refusal. The three tools of seen in passing L still can. Not traced further; not asked.
  In the twelfth kit, a paste in place that failed after a failed paste of the same file journaled «already recorded
  undo state» and recorded no first level: Undo left the grown 540×352 (L.1.3 of H-KLa and of F-KLa: `5e4c895` does
  not change it).

- ✅ **N. With the secondary colour active, the toolbar pairs the fill panel's second colour with the first one's
  opacity** (run K.1.3, twelfth kit): the colour swap button puts the fill panel's first colour in the toolbar's active
  slot, B when the secondary colour is active (`BtnToggleBrushColors()` :47289 at `3e4bd4d`), and in «Solid colour»
  mode the panel's handler gives the active slot `FillAreaOpacity` (:58411). `fromPanelColorsToColorsSwatch()` put the
  first colour in A and the second in B whatever slot was active (:50852-50860), and the handler's other modes paired
  the opacities the same way (:58415-58416). In K.1.3 (log H-KLb), «Solid colour» with the secondary colour active,
  A became 22aa44/77 (K) and B aa22cc/180: the active slot showed the second colour with the first one's opacity.

  **Status: fixed in `8e44234`**, on Marius's answer (the swap button's slots): both place each colour, with its
  opacity, where the swap button does (:50872-50882, :58437-58438 at `5e4c895`). With the fix (log F-KLb), K.1.3 gave A
  aa22cc/140 and B 22aa44/180; K.1.1 and K.1.2, the secondary colour off, A 22aa44/180 and B aa22cc/140, as before. In
  «Linear gradient» with the secondary colour active (K.1.4, batch KLe), the toolbar held A 22aa44/180 and B aa22cc/140
  at `3e4bd4d` (log H-KLe), A aa22cc/140 and B 22aa44/180 with the fix (F-KLe). With the swap button pressed twice in
  «Solid colour» and in «Linear gradient» (K.5), each press followed by the panel's handler and by
  `fromCurrentPanelToColorsSwatch()`: at `3e4bd4d` the latter moved the toolbar's colours to the other slots, A
  aa22cc/77 and B 22aa44/180 after the first press, and in «Linear gradient» the handler gave A, 22aa44, the other
  colour's 140; on `578a914`'s text (log FK-KLe) the colours still moved, with their own opacities; with the fix the
  toolbar kept A 22aa44/180 and B aa22cc/140 throughout, only the active slot changing.

- **O. Draw shapes and parametric lines fail without a word** (read; run L.3.2, L.3.3 of KLc, twelfth kit): when the
  lines cannot be drawn or the blend fails, `DrawLinesInSelectedArea()` frees its bitmap and shows no message
  (:22926-22940 at `5e4c895`), where paste in place and insert text say «Failed to …» at the same step. With the
  drawing forced to fail, KLc logged no message, before and after `5e4c895`. Not asked.

## Checked and found correct

- F8 and the «Large UI fonts» and «Dark mode» rebuilds after panel 10 (run EA.2, EA.3): `openPreviousPanel()` calls
  `coreColorsAdjusterWindow()` with no argument, which opens 10, not 74.
- `imgFxMode := 1` in `applyIMGeditFunction()` and `createSettingsGUI()` sets the super-global: huge images show no
  viewport effects.
- «Fill behind image» on a huge image opens the fill panel with «Fill behind» ticked (:54015-54019): by design; finding 3
  is about images without alpha.
- The 350 ms gate of `corelivePreviewsImageEditing()` (:6287) clears the tool's preview right after an Apply; read as
  keeping the preview off the result just applied (not run, intent not confirmed).
- `DrawLineAreaBlendMode` is read back clamped to 26 by both readers (:50413, :53570): the cap of 24 noted with the
  symmetry fixes of 2026-11-02 is gone.
- The insert-text preview's cache key lacks rotation by 90° and the blend mode, both applied after the cached bitmap
  (that is the text bitmap's cache; the alpha masker's, which comes after the turn, is finding 36).
- Symmetry has no huge-image branch: its Apply converts the image first (`mergeViewPortEffectsImgEditing()`).
- The transform tool's 90° and 270° turns agree between GDI+ and FreeImage (:22065-22067); `HugeImagesApplyPasteInPlace()`'s
  `mustCopy` covers the three view-aliasing cases.
- The alpha-mask cache: only preview results are cached, and every caller that disposes or edits its result asks for a
  fresh one.
- The brush's huge-image clone source rebases FreeImage's bottom-up rows correctly (:83351-83358), and its stroke-time
  wet sampling flips Y (:83203).
- The drop-down sizes against their `Choose` and read-back ranges, other than findings 4 and 21 and small thing f.
- After a huge-image brush Undo the shown selection stays as it was, also with the whole-image record of `2937754` (run
  Sg, fourth kit, at `c4f1aae` and at `82ec30a`): `undoRedoHugeImagesAct()` puts the selection back as its last step.

## Decisions to make before fixing

1. **Finding 7.** Should «Adjust viewport image view» (10) skip the conversion on huge images? Should the other panels
   open after converting, instead of needing a second press? Should QPV ask before converting below 536.7 MP, since the
   huge undo history is lost? **Settled, 2026-12-09:** 10 skips the conversion, the others open once converted, and QPV
   asks whenever the image would shrink, in `5dc6290`.
2. **Finding 5.** On a huge image, record the whole image when the brush ignores or paints outside the selection (slow
   on each stroke), or a record of the stroke's box taken before it (needs the box first)? **Settled, 2026-12-09:** the
   whole image, in `2937754`.
3. **Finding 12.** Reset the pattern and texture sliders only on a change of mode or pattern, and keep them on reopening?
   **Settled, 2026-12-09:** kept on reopening; a change of mode or pattern with the panel open resets them as before, in
   `4005f65`.
4. **Finding 15.** Save «Apply blur effect» and «Rotate text by 90°» with the other options, or keep them for the
   session only? Flip H is plainly a slip. **Settled, 2026-12-09:** saved, in Marius's `9002b43`.
5. **Finding 16.** Give the mask tab's brush list its own variable (e.g. a separate `alphaBrushType`), or keep the shared
   one and only stop the save? **Settled, 2026-12-09:** neither; Marius judged finding 16 intended.
6. **Finding 18.** Should Cancel in panel 74 restore the viewport's colour mode, colour depth and dithering?
   **Settled, 2026-12-09:** a close without an Apply restores everything panel 74 changed in the viewport's colours, its
   sliders included, in `2b4f1e4`.
7. **Finding 21.** Stop the shortcut at 3 on huge images, or offer «Use alpha mask» there? **Settled, 2026-12-09:**
   stopped at 3, in Marius's `9002b43`.
8. **Finding 26.** Is freehand drawing meant for «Circular / Polar» (then enable the box), or not (then drop 7 from
   `isFreeHandModus()`)? **Settled, 2026-12-09:** not meant; 7 dropped, in `b9c69b4`.
9. **Finding 30.** Is the 350 ms gate meant to merge quick dabs into one undo step? If so, should it still update
   `UserMemBMP`? **Settled, 2026-12-10:** every stroke is recorded, its own undo step, in `89af70b`.
10. **Small things d and g.** Which of the never-saved options are meant for the session only, and is «Sliced pie»
    inverted on purpose?
11. **Seen in passing I.** Should alpha painting's end give the brush tool back the colours and opacities it had when
    painting started? **Settled, 2026-12-10:** yes, the colours and the opacities; which colour is active stays
    shared; in `ce2a8f3`.

## How this was checked

Three helper agents each read one group of panels (fill, erase, fill behind, shapes, lines; paste, transform, text,
symmetry, desaturate, the colour panels; brush, flood fill, alpha masker and the mask tabs); I read the shared plumbing.
Every finding of theirs reported here was read again at its lines before it went in, and every line cite was checked
against its source line. The small things come from their notes and mine: their cites were checked against the source lines, but
what they say beyond those lines is the reading of whoever found them; only b was run. The runs are mine.

The kit is `.claude/scratch/edit-panels-audit-2026-12-08/`: `run.sh <tag> <test function>` (the print kit's runner,
`print-fixes-14-15-2026-12-08/`), which copies the app with the repo's DLLs, deletes `PanelOptions` from the registry,
appends `tests-base.ahk` (that kit's helpers) and `tests-ep.ahk` (this audit's batches) through `patch-pr.py` (OSD
messages, tooltips and journal errors become log lines; its print stubs are idle here), and makes the test images with
`mkimages.py` (480×320 photos; 200×100 greys of 100 and 200). Logs are in `results/<tag>.txt`. Huge-image mode came from
«Convert / teleport viewport image to FreeImage» on a 480×320 image.

Batches (the function is `testEp<letter>`), all at `532e39e`:

- **A-EA**: menus, Apply and reopening with panels 10, 64, 23 (findings 27; F8 and the rebuild, found correct).
- **A-EB**: panels 10, 81, 68, 74, 23 opened on a huge image (finding 7).
- **A-EC**: gradient tiling saved and read (11); panels 55, 74, 89 with and without marked files (1).
- **A-ED**: pattern knobs on tab 1, brush type, insert-text boxes, line style on a huge image (16, 15, 13; small thing b).
- **A-EE**, **A-EE2**: pattern and texture sliders, reopened with tab 2 shown (12).
- **A-EF**: insert text on a huge image, the flood fill shortcut, «Airbrush mode», the fill mode after «Texture» (10, 21,
  24, 4).
- **A-EG**: simple colour thresholds on a normal and a huge image; the flood fill shortcut then a submit (2, 21).
- **A-EH**: fill-behind roundness, glass on a huge image, fill behind on a huge 24-bit image, brush options closed early,
  the symmetry centre pick (25, 14, 3, 17, 9).
- **A-EI**, **A-EI2**: Cancel in panel 74; polar freehand with and without «Line generator» (18, 26).
- **A-EJ**, **A-EJ5**: brush strokes: huge-image undo, wetness start colour, angle randomizer, cloner after the centre
  pick, two quick dabs (5, 19, 8, 9, 30).
- **A-EK**: transform with erase (first try, superseded by A-EN), symmetry offsets, ridgeline cache, the toolbar slider,
  the context menu, the batch thresholds, the huge-image fill opacity (20, 22, 28, 27, 2, 4).
- **A-EL**: the pattern frame without preview, the failed fills, alpha painting in panel 74, the mask in Symmetry and
  Desaturate (23, 33, 4, 29, 31).
- **A-EM**: the mask preview with the selection past the image (32).
- **A-EN**: transform with «Erase» on a huge image, then Undo twice (6).

For the later batches `ep-patch.py` changes the scratch copy after `patch-pr.py`: `ActPaintBrushNow()` reads the kit's
mouse path (`epLClick()`, `epMouse()`) instead of the mouse, and log lines (`[kit] …`) report the brush angle, the wet
start colour, the cloner offsets, the symmetry offsets, the pattern cache and frame, the masker's mode, the mask blur and
the mask crop.

Noise in the logs: «Error loading INI settings» journal lines (a new profile); Wine's «unimplemented function
gdiplus.dll.GdipSetPenUnit» (the parametric lines' pens). Traps: under Wine a `GuiControl, Choose` past the end of a list
keeps the old row (finding 21); finding 7 converted the teleported image when a later step opened panel 74, which spoiled
A-EK's steps 7 and 8 (run again in A-EL); a selection set by the kit needs `defineRelativeSelCoords()`, or the next
redisplay puts the old one back (A-EK's step 4, run again in A-EL), and «Limit selection to image bounds» clamps it to
the image (A-EL's step 2, run again in A-EM); A-EJ's step 5 ran with no files list (run again in A-EJ5).

In A-EN the huge-image transform showed «Rotating the image at 90°» though no rotation was asked: the fresh profile's
orientation is «270°» (seen in passing C), and the moved area, red all over, hid the turn.

**Second kit (2026-12-08, findings 1 to 4):** `.claude/scratch/live-edit-fixes-1-4-2026-12-08/`, a copy of the first
with batch Q (`testEpQ` in `tests-q.ahk`: findings 1, 2, 4 and 3, in that order) and batch R (`testEpR` in `tests-r.ahk`:
«Fill behind image» on a 200100×300 RGBA TIFF and an RGB one, opened from disk in huge-image mode with
`allowWICloader := 0` and `alwaysOpenWithFIM := 1`; `mkimages.py` makes the two only with `QPV_HUGE=1`). `run.sh <tag>
<test function> <source>` as before. Logs in its `results/`: H-Q2, H-Q3 and H-R at `70ba4f4`; F-Q and F-R with the four
fixes, on the file `bce1f69` commits (sha256 4f3a59f1…). **Wine note:** under Wine panel 74's «Greyscale» changes no
pixel when it goes through GDI+'s effects (`Gdip_CreateEffect()`, `Gdip_BitmapApplyEffect()`), with or without marked
files (log H-Q); with a threshold set (`userImgVPthreshold := 100`) it goes through an ImageAttributes draw, which Wine
renders, so Q.1 sets one.

**Third kit (2026-12-09, finding 5):** `.claude/scratch/undo-record-speed-2026-12-09/apptest/`, made for the huge-image
undo record change of `838307a`. `run.sh <tag> <test function> <image under work/img> <source dir>` copies the app as the
other kits do; `patch.py` appends `tests-undo.ahk`, makes `GetMouseCoord2wind()` return the kit's point, and makes the
brush loop read the kit's mouse path (`uLClick()`). Batch B1 (`testB1`): single dabs without a selection and with one in
each of the brush's three selection modes, five more brush types, an elliptical selection. Batch B2 (`testB2`): strokes
of several dabs, EJ.1's among them, and two strokes without a selection. Batch B3 (`testB3`): «Paint inside selection»
with the selection rotated by 45° and with an elliptical one. After each stroke the kit compares every pixel byte of the
image with a copy taken before it, calls Undo, and compares again. Logs in its `results/`: B1-base at `82ec30a`, B1-head
and B2-before at `838307a`, B1-fixed, B2-fixed and B3-fixed at `2937754`.

Not examined: in B3, with the selection 100,80-300,240 rotated by 45° (`rotateSelBoundsKeepRatio` 0), a dab at 186,50, on
the rotated corner that reaches above the unrotated box, painted nothing under «Paint inside selection».

**Fourth kit (2026-12-09, findings 6 to 10):** `.claude/scratch/live-edit-fixes-6-10-2026-12-09/`, a copy of the second
kit. `run.sh` builds `tests-all.ahk` in the app folder and takes `QPV_PREFIX` and `QPV_APP`, so a second runner can work
on copies of the Wine prefix and of `app/` (`app2/`). After `ep-patch.py` (its angle anchors accept the new lines),
`s-patch.py` changes the scratch copy for the tests: the symmetry pick's mouse loop and the cloner's source pick read the
kit's mouse path, `WinClickAction()` takes Ctrl+Shift from `epCtrlShift`, and log lines (`[kit] …`) report the viewport
effects' decision, a pixel of the section the huge-image view draws, and each image load and display with its callers.
`tests-s.ahk` holds the batches (the function is `testEp<name>`; log tags Sb2, Sb3 and Sf2 for the Two and Three ones):

- **S**: panels 74, 10 and 81 on a 200100×300 TIFF opened in huge-image mode (finding 7's second case; `QPV_HUGE=1`).
- **Sb**, **SbTwo**, **SbThree**: panel 10 kept from the conversion, its colours in the view (finding 7). Sb and SbTwo
  probed colours a threshold leaves as they are (see below); SbThree adds «Inverted colours».
- **Sc**: panels 74 and 81 at one press, and `imageLoading` (finding 7).
- **Sd**: «Set centre», the pick, a cancelled pick and a Ctrl+Shift click, through the click handler (finding 9).
- **Sf**, **SfTwo**: the huge-image transform with «Erase», orientations 0° and 270°, a rotated source and a control
  without «Erase»; every pixel byte compared, the selection history logged (finding 6).
- **Sg**: the selection after a huge-image brush Undo in the three selection modes (found correct).
- **St**: the conversion question on the 200100×300 TIFFs, answered «No» and «Yes» (finding 7).
- **Su**: the image loads under panels 74 and 81 after «Yes» (seen in passing B).
- **Sv**: `imageLoading` after a refused question (finding 7).
- **Sw**: finding 6 with the source rotated under «rotateSelBoundsKeepRatio» 0.
- **Sx**: panel 10's other controls one after another on one teleported image; its first change loaded the file again,
  so the rest ran on a GDI+ image, and **Sz** ran each control on a fresh teleported image instead (finding 7).
- **Sy**: the viewport colour depth on a teleported image, through the menu and through panel 10 (seen in passing D).

Logs: C-EN, C-EB, C-EJ and C-EF are the first kit's batches at `c4f1aae`, in its `results/`. In this kit's `results/`:
H-* at `c4f1aae`, B-Sg at `82ec30a`, X7a-* and X7b-* on the two experiment texts, and F6-*, F7-*, F8-* and F9-* on the
staged texts that became `4f5ba9c`, `5dc6290`, `3562078` and `59407d7`, built by an asserted-replacement script; each
committed file has the tested file's sha256. Batch EA on the final text (log F9-EA) differs from A-EA only by the «Apply
tool / Enter» items that `9002b43` removed. Before committing, the four texts were loaded by stock AutoHotkey 1.1.37.02
with `/iLib` and in full. **Wine and kit notes:** GDI+'s threshold works per channel, so pure red, white and black pass
through it unchanged: a probe of the viewport's colours needs another mode as well. `GetPixel()` on `glHDC` reads the
viewport. `prShow(i)` of the image already shown does not load it again.

**Fifth kit (2026-12-09, seen in passing D and finding 7's rotation):** `.claude/scratch/depth-reset-huge-2026-12-09/`,
a copy of the fourth kit with `tests-d.ahk` added (`QPV_HUGE=1`; the runner takes the full function name). The sources it
ran are in its `src/`: `head-3773c1e.ahk`, `new.ahk` (that of `61f1953`) and `reset-only.ahk` (`61f1953` without the
rebuilt reload key). Batches: **D** (`testHugeDepthReset`), 4 bits on a normal image, then each 200100×300 TIFF opened
from disk, inverted, zoomed and redrawn, with the loads counted; **DR** (`testHugeRotationSlider`), 4 bits and a
teleport, then panel 10's rotation slider and `changeImgRotationInVP()` on the teleported 480×320 image; **DS**
(`testHugeRotationDisk`), the same on the 200100×300 TIFF. DR's run was stopped at its third step, which DS then ran on
its own. Logs in its `results/`: head-3773c1e-D, reset-only-D, new-D, new-DS, and new-DR-excerpt (DR's lines, filtered
from its log before the next run replaced it).

**Sixth kit (2026-12-09, findings 12, 18, 19, 20):** `.claude/scratch/live-edit-fixes-12-20-2026-12-09/`, a copy of the
fifth kit with `tests-g.ahk` and `g-patch.py` added; `g-patch.py` logs the per-dab colour of wet strokes (`[kit]
wetDab`), and `ep-patch.py`'s anchors accept the fixed lines. The sources it ran are in its `src/`. Batches (the
function is `testEp<name>`):

- **Ga**: the pattern, texture, old-pattern and gradient sliders, closed and reopened; changes of mode with the panel
  open; panel 70's mask scale (12; seen in passing E).
- **Gb**: panel 74 cancelled over greyscale with 4 bits, over personalised colours, with a brightness moved; an Apply
  with the panel kept open (18).
- **Ge**: an Apply with «Close panel on apply»; the panel's «Dithering» unticked before Cancel; panel 10 opened over
  panel 74 (18).
- **Gc**: single wet dabs on a normal and a teleported image (19). **Gg**: a wet stroke along a colour edge (19).
- **Gd**, **Gf**: symmetry offsets X and Y, preview against Apply (20).
- **Gh**: texture sizes over 200 (seen in passing F).
- **Gi**: the viewport's pixel, read from `glHDC`, after panel 74 is cancelled over «Inverted colours» (18).

Logs in its `results/`: H-* at `3baa27f`; F12-*, F18-*, F19-* and F20-* on the staged texts over `3baa27f`, each batch
on its fix's text and on the text with all four, with the same lines; R12-*, R18-*, R19-* and R20-* on the same fixes
built over Marius's `633fadb`, the files `4005f65`, `2b4f1e4`, `0cdd83c` and `dc3e106` commit (each committed file has
the tested file's sha256), with the same lines as F*; D-Gh at `dc3e106`; H-Gi at `633fadb` and R18-Gi on the committed text. Before committing, the texts were loaded by stock
AutoHotkey 1.1.37.02 with `/iLib` and in full. Noise: a fresh profile's «Error loading INI settings» journal lines come
and go with the timing.

**Seventh kit (2026-12-09, findings 22 to 26):** `.claude/scratch/live-edit-fixes-22-26-2026-12-09/`, a copy of the
sixth kit with `tests-h.ahk` and `h-patch.py` added. `h-patch.py` logs the pattern bitmap that the fill's preview and
Apply get (`[kit] patternBmp`: its size and the mean ARGB of a 16×16 grid of its pixels) and the stored layout (`[kit]
welcomeStore`), and makes the mask brush read the kit's mouse path. The sources it ran are in its `src/`;
`build/mkfix.py` makes the staged texts. Batches (the function is `testEp<name>`):

- **V22**: the ridgelines with the second colour changed, a zoom, Apply; the time of each pattern's redraw at 750×500
  (22).
- **V23**: the frame without a preview, the welcome screen's call, «Amount» and «New layout» with the preview off (23).
  **V23b**: previewed Applies with «Close panel on apply», inverted, and on an auto-expanded canvas (23). **V23c**: the
  welcome screen's frame with «Solid colour» saved; a previewed Apply rotated by 30° (23).
- **V24**: panel 70's «Airbrush mode», one dab each way, the panel opened again; the T key and the panel's next change
  (24, seen in passing G).
- **V25**: panel 68's roundness through its slider's handler (25).
- **V26**: the freehand box and `isFreeHandModus()` for each line generator (26).

Logs in its `results/`: H-* at `48e19e2`; F22-*, F23-*, F25-* and F26-* on the staged text of each fix, and FG-* on the
text with all five, with the same lines as their fix's; the files `86feb8c`, `3ff0d2a`, `02f29b3`, `b9c69b4` and
`3963341` commit have the tested files' sha256. Before committing, the texts were loaded by stock AutoHotkey 1.1.37.02
with `/iLib` and in full. The layout seed is random at each start, so the patterns' pixel means compare within one run
only.

**Eighth kit (2026-12-09, finding 28):** `.claude/scratch/finding-28-recheck-2026-12-09/`, a copy of the seventh kit
with `tests-k.ahk` and `k-patch.py` added. `k-patch.py` logs each redraw of a toolbar slider's panel twin (`[kit]
sibling`), and lets the batch stand in for a held Ctrl and the value box (`epCtrlValue`). Batch **V28** (`testEpV28`):
the toolbar's similarity slider with panel 66 open, moved by key; after each step the log has the variable, the
registry, the panel slider's label, its control's size, two pixels of its picture and the enabled state of four boxes.
Steps: «End» (1); «Close» and reopening (2); «End», then «Follow thin lines», reopening (3); «Home» with «Cartoon mode»
ticked, then «Home» on the panel's slider (4); a Ctrl+click giving 128, reopening (5); the opacity slider's «Home»,
reopening (6). Batch **V28d** (`testEpV28d`): a mouse drag over twelve positions, the kit's `epDrag` standing in for the
button, the cursor and one 60 ms pass each, with counts of the panel slider's redraws and label updates (1); the panel
collapsed, «End», expanded, reopened (2). The kit closes the toolbar slider by calling `destroySoloSliderWidget()`; Esc
and a click elsewhere were not run. Logs in its `results/`: H-V28 (V28 steps 1-4), H-V28b and H-V28d at `09cd33b`,
F-V28 and F-V28d on the text `c07cb4a` commits (sources in `src/`). The fixed text was loaded by stock AutoHotkey 1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`).

**Ninth kit (2026-12-10, findings 29, 34, 35):** `.claude/scratch/alpha-paint-tab-2026-12-10/`, a copy of the eighth
kit with `tests-ap.ahk` added; `run.sh` hides the toolbar with `QPV_TOOLBAR=0` (it rewrites the app's UTF-16 INI). The
batches move a slider as the custom sliders do, setting the variable and calling the panel's handler, and toggle
painting with `toggleAlphaPaintingMode()`, as Ctrl+K does; each log line holds the brush and mask values in memory and
in the registry. Batches (the function is `testAp<letters>`):

- **AB**: panel 74 opened first in the process over seeded settings, size and softness moved in 74, then 70 (AP.1 to
  AP.4); three painting cycles in 70 and in 74 (AP.5); the registry read in the same thread as painting's end (AP.5b);
  `convertColorToGrayscale()` over the 256 greys and four colours (AP.7). AP.5b and AP.7 were added for the fixes and
  first ran at `185b1d2`.
- **C**: in 70, 23 and 32 over seeded brush colours, opacities and greys, painting on, opacity A to 60, off, on, off,
  then panel 64 (AP.6); run with the toolbar shown and hidden.
- **D**: brush opacities 200/120 and mask opacities 60/90 saved; painting on and off in 70 with nothing moved, then 64
  (AP.8).
- **E** (decision 11, run with `run-e.sh`): over seeded brush colours and opacities and mask greys and opacities, in
  70, 74 and 89, painting on, opacity A to 33, off with the values read in the same thread, on, off, then 64 (AP.9);
  in 70, the active colour set to B and painting ended through the close button, `BtnCloseWindow()`, the call
  `TrueCleanup()` makes at exit (AP.10); in 70, an exit with painting on, the registry read by `run-e.sh` after the
  process ended (AP.12). First run at `bab977b`.

Logs in its `results/`: H-APab, H-APc and H-APc-notb at `a4d9864`; H2-APab at `185b1d2`; F1-APab, F2-APab, F3-APab,
F3-APc and F3-APc-notb on the texts `67546fd`, `a8033a0` and `2b02696` commit, built by `build/mkfix.py` (each committed
file has the tested file's sha256); H3-APd at `a8033a0` and F3-APd at `2b02696`. The first and third texts were also
loaded by stock AutoHotkey 1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`); the second, which changes three
numbers, loaded in its runs. Not run: panels 24/31 and 89 (they share the toggle and the writers), the picker and the
colour dialog, a new process reading the saved opacities back, Windows.

Batch E's logs: H4-APe at `bab977b`; F4-APe on the text `ce2a8f3` commits, built by `build/mkfix4.py` (the committed
file has its sha256), with F4-APc, F4-APc-notb, F4-APd and F4-APab on the same text. That text was loaded by stock
AutoHotkey 1.1.37.02 with `/iLib` and in full. Panel 89 first ran in E. In 74 and 89 the «Paint mask» tab was not the
selected one, so the logs show its swatch hidden and its opacity slider still active after painting's end: their
handlers update that tab's controls only while it is the current tab (`CurrentPanelTab`, read at :95397-95400 for 74;
what selecting it then does was not checked). F4-APc's «Error loading INI settings» journal
lines come from its first panel opening inside QPV's 2.5 s start-up window, not from the change. Not run: panels
24/31, a start whose mask bitmap cannot be made, Windows.

**Tenth kit (2026-12-10, findings 30 to 33):** `.claude/scratch/live-edit-fixes-30-33-2026-12-10/`, a copy of the
ninth kit with `tests-z.ahk` and `z-patch.py` added. `z-patch.py` logs each brush stroke's start and end with the time
since the previous end (`[kit] strokeStart`, `strokeEnd`), and lets a batch make a fill fail: `drawFillSelGradient()`
returns nothing (`zFailGradient`) or the fill's copy of the image is not made (`zFailClone`). Batches (the function is
`testZ<letter>`):

- **Za**: two dabs in quick succession and two 800 ms apart, with Undo and Redo, then two quick dabs followed by a fill
  elsewhere (Z30.1 to Z30.3); the mask «Image bitmap» of the current image, blur 100, through Symmetry's and
  Desaturate's Apply (Z31, as EL.5).
- **Zb**: panel 70 with a linear gradient, ten previews each with the selection past the image or inside, «Limit memory
  usage» off or on (Z32.1 to Z32.4); «Desaturate» with a mask, ten previews, the option turned on over filled caches
  (Z32.5); finding 4's blank mode, three Applies (Z33.1); a forced failure inside the image and past its edge with
  «Auto-expand canvas», then Undo, and a fill that works (Z33.2 to Z33.4).
- **Zc**: panels 70 and 55 with «Limit memory usage» on before they open, ten previews (Z32.6); forced failures past
  the edge on a fresh image and after an edit, with the undo levels' sizes, and a fill that works (Z33.5 to Z33.7).
- **Zd**: forced failures with a rotated ellipse past the top-left corner, a rectangle past both sides after an edit,
  a rotated triangle past the bottom-right with the copy failing, and a fill that works past the left edge; before and
  after each, the image's size and a signature of every 8th pixel of every 8th row, the selection, `HasAlpha`,
  `currentImgModified`, the undo levels and the coordinates the expansion shifts (D1 to D4).

Logs in its `results/`: H-Za, H-Zb and H-Zc at `10c397f`; H2-Zd at `1ac80da`; F2-Za, F2-Zb, F2-Zc and F2-Zd on the
text `803917a` commits, which holds the four fixes, built over `1ac80da` by `build/mkfix.py`, one step a commit (each
committed file has the sha256 of the text built for it); F-Za to F-Zd on a first build of that text, which also kept
and put back `currentImgModified`, two lines that changed nothing (the flag is 1 by then). The four texts were loaded
by stock AutoHotkey 1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`). Not run: the masker's crop outside
preview mode (no caller reaches it); with «Limit memory usage» on, masks made from an image or painted (they go through
`realtimePasteInPlaceAlphaMaskRotator()`); the rollback with «Close panel on apply» ticked or «Limit memory usage» on;
the three panels of seen in passing L; Windows.

**Eleventh kit (2026-12-12, small thing h):** `.claude/scratch/small-h-leaks-2026-12-12/`, a copy of the tenth kit
with `tests-l.ahk` and `l-patch.py` added. `l-patch.py` wraps the functions of the scratch `lib/Gdip_All.ahk` that
make and delete paths (the path iterator's subpaths too), brushes and Graphics objects: each live one is recorded with
the two functions above its maker, and a second delete of one is logged. It also logs a bitmap disposed while locked
and the unloading of the FreeImage copy a paste loaded, and lets the batch force failures: either LockBits of
`livePreviewHugeImageFillSelArea()`, the paste's viewport stamp, the DLL's lines mask; and place the flood fill's
click. Batch La (`testLa`):

- **L1**: ten erase-preview frames on a teleported 24-bit image (fade on and off), a teleported 32-bit one and a normal
  one.
- **L2**: ten preview frames and an Apply per parametric generator: 4, 1, 8, 5, 6 and 7 on a normal image, 4, 1 and 7
  on a huge one, 4 and 1 on a huge one with the mask failing.
- **L3**: the huge fill preview, «Linear gradient», three frames with each lock failing or none, inverted or not.
- **L4**: exact flood fills on the fill colour in selection modes 2, 3 and 1, and one in mode 2 on another colour.
- **L5**: a file pasted on a huge image with the stamp failing; one that opens, then closes; a broken file after it.

Each step logs the objects made since its start and still alive, the preview layer's signature after the last frame and
the image's after each Apply. Logs in its `results/`: H-La at `1da5a02` (L5 with older labels), H2-La at `44f0a9b`, F-La
on the text `7a5891d` commits, which holds the five fixes, built over `44f0a9b` by `build/mkfix.py`, one step a commit
(each committed file has the sha256 of the text built for it); `build/compare.py` compares two logs. The five texts were
loaded by stock AutoHotkey 1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`). Up to `efd3053` every huge Apply
in the kit's runs journaled «QPV_PrepareHugeImgSelectionArea() failed via DLL: prepareSelectionArea()» (five in each
log, before and after the five fixes) and still drew the lines. With no points, `QPV_PrepareHugeImgSelectionArea()`
passed the DLL a pointer to an empty list; when the cached mask holds under 2000 entries (after a rectangular
selection), `prepareSelectionArea()` turns the cache off, tries to fill a polygon of 0 points and returns 0, and
`prepareDrawLinesMask()`, called next, sets the mask up itself. Draw shapes with a centred contour did the same. On
Marius's request `efd3053` passes NULL when there are no points; it also puts `drw` for `draw` in
`recordUndoLevelNow()`'s key (his `44f0a9b`). Batch Lb (`testLb`): huge-image parametric lines without a crop and with
an elliptical one, draw shapes centred and inside, two fills. Logs H-Lb at `50d238e`: the error in the first case of
each tool; F6-Lb at `efd3053`: every call returns 1, the image signatures unchanged; F6-La: the lines of F-La, no
journal error. Not run: the wrapper's cache path for a polygon selection (the fills took the rectangle path); as listed
under small thing h.

**Twelfth kit (2026-12-13, seen in passing K, L and N):** `.claude/scratch/seen-k-l-2026-12-13/`, a copy of the
eleventh kit with `tests-kl.ahk` and `kl-patch.py` added. `kl-patch.py` lets a batch force a failure in
`PasteInPlaceSelectedArea()`, `InsertTextSelectedArea()` and `DrawLinesInSelectedArea()`: the image copy
(`klFail=1`), its graphics (2) or the tool's own drawing (3); for the runs at `6959993` it also took the space out of
the pattern's saved name in the scratch copy. Batches:

- **KLa** (`testKLa`): paste in place (a file pasted), insert text and draw shapes (a centred 20 px contour), the
  selection -60,-40 to 200,150, «Auto-expand canvas» on: a control, failures 1 and 2 on a freshly opened image, failure
  1 after an edit; each case logs the image, the selection and the selection history after Apply, as the next Apply
  starts and after Undo.
- **KLc** (`testKLc`): the same with failure 3, on a fresh image and after an edit, between two controls; insert text
  given a text.
- **KLd** (`testKLd`): the three tools and parametric lines with a generator: a selection inside the image with no
  failure, failure 1 and failure 3; the selection past the corner with failure 1 or 3, then a retry with none; the
  paste turned by 20°.
- **KLb** (`testKLb`): the toolbar's colours and opacities, the line tool's opacity 77 and the fill's 180 and 140
  saved: the fill panel opened in «Solid colour» and «Linear gradient», and with the secondary colour active (K.1);
  alpha painting ended in it (K.2); the toolbar hidden and shown (K.3); «Draw shapes» opened (K.4).
- **KLe** (`testKLe`): K.1.4, «Linear gradient» with the secondary colour active; K.5, the swap button pressed twice in
  «Solid colour» and in «Linear gradient», each press followed by the panel's handler and
  `fromCurrentPanelToColorsSwatch()`.
- **KLf** (`testKLf`): the four tools of KLd after an edit, the tool's own drawing failing, then a retry and Undo.

Logs in its `results/`: H-KLa (its text box empty, so its insert-text control failed by itself) and H-KLc at `6959993`
with the name corrected, H-KLb, H-KLd, H-KLe, H-KLf and H-Zd (the tenth kit's fill batch) at `3e4bd4d`, FK-KLe on the
text `578a914` commits; F-* on the text `5e4c895` commits, built over `3e4bd4d` by `build/mkfix.py` (steps K, K2 and L,
one a commit; each committed file has the sha256 of the text built for it); `build/summ.py` prints a line a case. A
log's first line hashes the source file at the run's end: H-KLc's names `3e4bd4d`'s, pulled during the run. The three
texts were loaded by stock AutoHotkey 1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`). Cases open the same
file again, so the guard of seen in passing M refused a record in L.1.3 and L.1.4 of KLa and L.1.3 of KLc, before and
after the fix. F-KLb journals 29 «Error loading INI settings» lines that H-KLb lacks: `INIaction()` logs a missing value
only in the first 2.5 s after the start (:74489 at `5e4c895`), and that run's first `klSeed()`, which reads the fill
panel's settings before K.1.1 opens the panel, fell within them; they are the keys the batch does not set. Not run: as
listed under L; Windows.

**Thirteenth kit (2026-12-14, the mask preview and finding 36):** `.claude/scratch/text-mask-preview-2026-12-14/`, a
copy of the scripts of the image-editing panels audit's kit (`image-editing-panels-2026-12-12/`) with `tests-tm.ahk` and
`tm-patch.py` added; `tm-patch.py` logs a `[kit]` line when the insert-text preview reuses its last render and when the
alpha masker misses its cache. `mkimages.py` also makes three white 480×320 images. The text and its background are the
same green, so the text box is one solid block and a pixel's mask weight reads as 255 minus its red; the mask is a
linear gradient, intensity A 0 and B 255. The grids read the preview layer (`2NDglHDC`) at 5×7 points of the box.
Batches (the function is `testTM<letter>`):

- **TMa**: TM.1 the box in view, the preview against Apply; TM.2 the selection turned by 30°; TM.3 zoomed until the box
  passes the window's edge; TM.4 alpha painting from the gradient and the painted mask after it ends, at fit zoom and
  zoomed in.
- **TMb**: TM.5 the middle line of three MM, MMMM, MM, mask on and off; TM.6 MMMM set within 50 ms of a preview.
- **TMc**: TM.7 two lines of twelve M past both window edges, an 89-pixel pan, then a fresh preview: intensity A 1, then
  0 (the masker keeps one result, and turning the mask off and on comes back to the same ID).
- **TMd**: TM.8 the time of one preview call, mask on and off: steady, after text edits and after 89-pixel moves of the
  view (`prevDestPosX` moved directly: a real pan's redraw runs its own preview first).
- **TMe**: TM.9 one line MM centred in a selection that stays in view while zoomed, ten 89-pixel moves of the view: the
  masker's misses. The selection must stay in view: the ID's `getVPselIDs("saiz-vpos")` part changes whenever its edge
  crosses the window's edge.
- **TMf**: TM.10 a mask chosen in panel 32 on the normal image, then the panel opened again on a huge image.

Logs in its `results/`: H-*, H2-*, H3-TMc and Hb-TMe at `169384b`; F1-*, F1b-TMc and F1c-TMc on the text `201f7f4`
commits; F3-* and F3b-TMe on `a968b74`'s; F4-TMf on `312bfff`'s; F2-*, F2b-* and F2c-TMc on the first version of
`a968b74`, keyed on the window's position. The texts were built over `169384b` by `build/mkfix.py` (steps 1 to 3) and
`build/mkfix4.py`; each committed file has the sha256 of the text built for it, and each was loaded by stock AutoHotkey
1.1.37.02 with `/iLib` and in full (`build/loadcheck.sh`). Under Wine each text line draws as one solid block (GDI+'s
format conversion does nothing there), so text edits were tested by line lengths, not letters: H-TMb, which changed
digits, saw no change at all. Of the TMc logs only H3, F1c, F2c and F3 hold: the earlier ones lack the pan's redraw or
the fresh preview; H-TMe, F2-TMe and F3-TMe moved the selection's edge across the window's. Not run: Windows; Apply
against the preview with the text turned; «Rotate text by 90°» in the ID (read).
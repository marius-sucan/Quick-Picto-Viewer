# Fill selection area: bugs in the preview, `coreFillSelectedArea()`, 2026-12-18

Scope: the live preview of «Fill selection area» (panel 23) on a normal image, that is `coreFillSelectedArea()`
(:19600-19861), read line by line with every helper it calls and probed in the running application. Its `"no"` branch
(:19617-19621) only hands over to `coreImageFillSelectedArea()` (:19863), Apply, which served as the yardstick: what the
preview should show is what Apply writes. Apply was not audited for its own sake, so a defect that Apply has alone, or
that both share, shows here only where reading found it (finding 8). The preview's alpha-mask paths (:19817-19841) were
read but not probed. The huge-image preview, `livePreviewHugeImageFillSelArea()` (:19304), is another function and was
not in scope.

Asked on 2026-12-18: «find bugs in coreFillSelectedArea()». Line numbers are `quick-picto-viewer.ahk` on `development`
at `180957d`. The audit changed no code.

**Status, 2026-12-18, findings 1, 2, 3 and 7.** Fixed the same day on Marius's answers (decisions 1 and 2 are settled
under «Decisions to make before fixing»; finding 3 was added to the three of medium harm on his word): finding 1 in
`52f7f39`, 2 in `f46903d`, 7 in `0c7bb66` and 3 in `994d355`, all in `coreFillSelectedArea()`. The
`quick-picto-viewer.ahk` of `551f089`, this report's commit, is the audited text byte for byte, so the audit's runs
stood as the runs before the fixes. Four new runs at `551f089` (FC.11 to FC.14, in a second kit, under «How this was
checked») widened two findings: an inverted fill with a blend mode or the glass is cut twice as well (finding 1), and
the fix direction of finding 2 would have previewed nothing on a rectangle. The committed text ran the four new runs
and eight of the audit's (all but FC.6 and FC.7), then FC.15, the time a preview frame takes, against `551f089`'s text,
and FC.16, finding 1's fix on an image with alpha; each fixed finding ends with what changed and its runs. Line numbers
in the findings stay those of `180957d`.

**Status, the follow-ups.** On Marius's «do the two follow-ups», finding 5 is fixed in `1c5a71b`, in
`getImgOriginalSelectedAreaEdit()` on his answer to decision 5, and in `4cd0792` the fill preview's checkerboard is kept in
step with the viewport's, flipped views included on his word. Runs FC.17 to FC.21 (second kit) ran on the text before
and after; finding 1 and finding 5 end with them.

Each finding says how it was checked: **run** means the real application did it under headless Wine, on the stock
AutoHotkey 1.1.37.02, and the log is in the kit (under «How this was checked»); **read** means it follows from the code
and was not run. Every finding has a run; the parts that are only read say so. Nothing was run on Windows. Each run
carries a tag such as FC.4: the tags are listed with their logs at the end.

What `text-paste-fill-tools-audit-2026-12-15.md` already holds is not repeated: its small things g (the «multiply /
screen» comment), h (the two `thisObjBlurAmount<0` branches of the preview) and p (the «Protect alpha channel» box in
the glass's test), and its open finding 23. Findings 2, 8 and 9 below touch those, and each says so.

## Terms

- **The preview** is what `coreFillSelectedArea()` draws on the viewport's preview layer; **Apply** is what
  `coreImageFillSelectedArea()` writes into the image. The runs read colours from the preview layer and, after Apply,
  from the image, at the same image points.
- **A cut** makes the part of a bitmap outside the shape transparent (inside it, for an inverted fill). A **hard cut**
  has a sharp edge (`liveCarvePathBitmap()` :58189). A **soft cut** first shrinks the shape by the blur's width, then
  blurs its edge (`carvePathFromBitmap()` :20195, with `doDecalage`).
- **«Object blur»** (`FillAreaBlurAmount`, from -255 to 255) softens the shape's edge. A **negative** value fills the
  selection's box around the shape instead of the shape: Apply inverts its mask (:19944-19945). The preview works with
  `thisObjBlurAmount`, the absolute value times the zoom (:19655), and **drops** it, setting it to 0, in the cases
  listed under finding 2 (:19656-19657); the 12-15 report lists the drop among the preview differences that look
  deliberate.
- **The glass** is the «Glass effect»: the image under a see-through fill, blurred by 15 («Weak»), 50, 120, 180 or 254
  («Extreme») (`blr`, :19602).
- **Fill strength**: how much of the fill colour shows at a pixel, from 0 to 255. For a green fill over white it is 255
  minus the red channel.
- **The window colour**: the colour QPV paints around the picture (`WindowBgrColor`, `141414` in the runs).
- **The kit**: the scripts in `.claude/scratch/fill-core-bugs-2026-12-18/` that start the real application under Wine,
  drive the panel and log what it shows.

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | «Object blur»: the preview cuts the edge twice; the soft edge looks too hard, and where the image's or the window's edge cuts the selection, the fill fades there | medium | run | **fixed**, `52f7f39` |
| 2 | Negative «Object blur»: wherever the preview drops the blur, it fills the shape instead of the box around it | medium | run | **fixed**, `f46903d` |
| 3 | The glass is previewed with a wrong blur: ten times too strong around a small inverted selection | low-medium | run | **fixed**, `994d355` |
| 4 | Inverted fill on an image larger than the window: the soft edge of «Object blur» is three to four times too wide | low | run | open |
| 5 | Image with alpha, zoomed in: everything under the fill is drawn a few pixels off | low | run | **fixed**, `1c5a71b` |
| 6 | «Auto-expand canvas»: a selection out of the window leaves a sliver of fill at the window's edge | low | run | open |
| 7 | «Auto-expand canvas»: past an opaque image's edge the preview blends with the window colour, Apply with transparency | medium | run | **fixed**, `0c7bb66` |
| 8 | A gradient end at opacity 1 switches the glass off, whatever «Protect alpha channel» says | low | run | open, decision 3 |
| 9 | Inverted, with «Auto-expand canvas» greyed but ticked: a selection outside the image is previewed, and Apply refuses it | low | run | open, decision 4 |

In findings 1 to 6 the preview differs from what Apply writes. In 7 to 9 the behaviour is confirmed, but which of the
two is right is Marius's call.

## 1. «Object blur»: the preview cuts the edge twice

**Checked:** run FC.5; FC.9 is the control.

The preview soft-cuts the colour layer (:19677-19693, the cut at :19689), blends it over the image under the selection
(:19766), then soft-cuts the blended result again with the same blur (:19782-19790, the cut at :19786). Apply cuts once:
it builds the mask (:19943) and gives it to the colour layer (:19973). Two harms follow.

- In view, the two soft edges multiply: where Apply shows half the fill, the preview shows a quarter. The edge looks
  harder and its middle sits about 4 pixels further in at a blur of 20.
- The second cut works on the part of the selection the window shows (`imgSelPx`, `imgSelPy`, `imgSelW`, `imgSelH` after
  `getClampedVPselToWindow()`, :19667), and its shrink pulls in every side of that part. Where the image's edge (with
  «Limit selection area to image boundaries» and «Auto-expand canvas» off) or the window's edge cuts the selection, the
  preview fades the fill to nothing over the blur's width, while Apply fills right up to that edge.

It reaches every fill that is not inverted and has an «Object blur» other than 0: the glass block that holds the second
cut runs for every selection that touches the image, since its test ends in `|| thisBlendMode>=1` (:19740) and
`thisBlendMode` is never below 1 (:19654). The second cut is also one more mask and one more blur in every frame (not
measured).

**Run FC.5:** solid `00FF00` over a white image, «Rectangle», «Object blur» 20, zoom 1; fill strength along a row, every
4 pixels.
- FC.5.2, selection 40,60-300,200 inside the image, row 130 from x 40: preview `0 0 0 2 21 57 113 188 255`, Apply `0 0 0
  24 73 121 170 219 255`. The preview's values are Apply's squared: (73/255)² × 255 = 21, (121/255)² × 255 = 57.
- FC.5.1, selection -60,60-200,200, past the image's left edge, row 130 from x 0: preview `0 0 36 85 134 182 231 255 255
  …`, Apply `255` all along.
- FC.5.3, a 4800×3200 image at zoom 1, selection 1800,1400-2100,1600 cut by the window's left edge (window x 0 is image
  x 1925), row 1500 from x 1925: preview `0 0 0 24 73 121 170 219 255 …`, Apply `255` all along.

The control, FC.9: an inverted fill, whose blended result is not cut a second time when there is no blend mode and no
glass (:19800), gave the same values in the preview and after Apply, `219 170 121 73 24 0` across the edge; the way the
runs measure is sound.

**Fix direction:** cut once; decision 1.

**Status: fixed in `52f7f39`**, on Marius's answer to decision 1, «choose the fastest to render on screen option»: (b),
drawn with no cut. The first cut keeps its mask when the glass is chosen (`carvePathFromBitmap()` with `giveAlpha` 1),
the mask is cropped to the part the window shows as the colour layer is, the glass is merged into the image under the
selection by that mask (`QPV_MergeBitmapsWithMask()`, as Apply does), the cut colour layer is blended over it, and the
result is drawn with no second cut; the second cut of an inverted fill (:19800-19807) went too. Outside the fill the
result is the image under the selection, which on an image without alpha is the viewport's own frame
(`getImgSelectedAreaEditMode()`, from `ViewPortBMPcache`), so nothing changes there on screen: every blend mode but
«Replace» leaves the image as it is where the colour layer is transparent (`CalculateNewBlendModes()`), and «Replace»
drops the blur and keeps its hard cut. Per frame, the second cut's mask and blur are gone; the glass adds the mask's crop
and one merge. The three `croppedOBJblurBMP` checks of small thing b went with it.

The fix's cost on an image with alpha: the preview takes the image under the selection from
`getImgOriginalSelectedAreaEdit()` and draws it over the backdrop the viewport paints behind transparent pixels
(`GDIPbrushHatch`, a checkered hatch by default), and that copy is now drawn across the whole box (the whole visible
image when inverted), not only where the fill reaches. Run FC.16 (log `N-testFCo`): an ellipse 230,100-330,200 with
«Object blur» 20 on the image with alpha of FC.10; at image row 105, inside the box and outside the ellipse, the copy's
black/white edge lay at window x 473 at zoom 4.5, two pixels left of the image's own at 475 (finding 5's shift), and at
475 at zoom 1. The soft edge itself, along row 150, gives Apply's values at zoom 1 (`254 214 166 117 69 20 0`) and is
within 6 of them at zoom 4.5. The checkerboard began at the box's corner, so its squares could be out of step with the
viewport's at the box's edges.

Both went in the follow-ups. Finding 5's shift in `1c5a71b` (see finding 5). The checkerboard in `4cd0792`: the viewport
paints its backdrop with a GDI pattern brush of the same 8-pixel checkerboard, aligned to the window's corner, and the
preview's bitmap now takes its rendering origin from the box's place in the window; in a mirrored view, where the
preview layer flips the bitmap but the GDI backdrop stays put, the origin follows the mirrored place and the phase of
the 4-pixel squares. Run FC.17 (logs `N-testFCq` before, `G-testFCq` after): on the image with alpha, ellipse
400,240-480,320 with «Object blur» 5, window row 512 over the transparent block, outside the ellipse; when the
selection moved 4 pixels left the row went from `238 238 238 238 17 17 17 17` to `17 17 17 17 238 238 238 238` before,
and stays `17 238 238 238 238 17 17 17` after, the window's own pattern there. Mirrored horizontally (FC.17) and
vertically (FC.19.c, log `G-testFCs`) the squares also stay put when the selection moves, one pixel out of phase under
Wine. Wine's mirrored drawing is itself a pixel off: FC.19.a drew a 4-pixel bitmap mirrored and Wine dropped its first
column, with the half-pixel offset mode and without. The offset in the code follows GDI+'s documented half-pixel
centres, the mode of the preview layer (read; not run on Windows). FC.4.3's backdrop pixel past the image's edge now
reads the window's phase (`238,238,238` where it read `17,17,17`); the rest of FC.4 is unchanged (log `G-testFCd`).

The speed (run FC.15, logs `H-testFCn` at `551f089` and `N-testFCn` on `994d355`; 20 frames each under Wine, so the
figures are indicative, not Windows ones): on the 4800×3200 image at zoom 1, with a selection of 800×600 window pixels in
view and «Object blur» alternating between 20 and 21, a frame took 287 ms before the fixes and 161 ms after with no
blend mode, 279 and 161 ms with «Multiply», and 291 and 164 ms with the «Weak» glass at opacity 60.

Runs at `551f089`, before the fix: FC.5 as above, and three new ones. FC.11 (log `H-testFCj`): an inverted fill on the
white image, selection 100,60-300,200, «Object blur» 20, with «Multiply» and with the «Weak» glass: across the edge the
preview `188 113 57 21 2`, Apply `219 170 121 73 24`, the same squaring through the inverted fill's own second cut.
FC.13 (log `H-testFCl`): FC.5.2 with an «Image bitmap» alpha mask that lets everything through (the white image's own
grey): the preview `2 21 57 113 188`, Apply `24 73 121 170 219`. FC.14 (log `H-testFCm`): the black-and-white image of
FC.2, selection 300,150-460,250 (its soft top edge crosses row 160), solid `00FF00` at opacity 60, «Weak» glass, «Object
blur» 20; the red channel down column 380 from row 160, every 4, the preview composited over the image from the preview
layer's alpha: `249 231 229 218 207 195`, Apply `237 185 195 195 195 195`.

With the fix (logs `N-testFCe`, `N-testFCj`, `N-testFCh`, `N-testFCl`, `N-testFCm`): FC.5.1 and FC.5.3 `255` all along,
as Apply; FC.5.2 `0 0 0 24 73 121 170 219 255`, as Apply; FC.11, FC.13 and FC.14 give Apply's values exactly; the
control FC.9 is unchanged.

## 2. Negative «Object blur»: the preview fills the shape when it drops the blur

**Checked:** run FC.1.

The preview drops the blur when it rounds to 0 at the zoom (|«Object blur»| × zoom below 0.5), when the zoom is above 2
and the selection is not wholly in the window, and when the selection is larger than the viewport (:19655-19657). It
then makes the hard cut at :19813-19814, which follows «Invert selection area» alone, and the sign is lost: a negative
blur, which fills the box around the shape at Apply, is previewed as a fill of the shape, and with «Invert selection
area», which fills the shape at Apply, as a fill of everything around it. The two branches written for a negative amount
(:19809-19812) test `thisObjBlurAmount<0`, which an absolute value never is (small thing h of the 12-15 report); they
would take the wrong sides too.

**Run FC.1:** white 480×320, an elliptical selection, solid `00FF00`; points at the ellipse's centre and in corners of
its box, outside the ellipse.
- Selection 100,60-300,200, «Object blur» -1. At zoom 1 the preview filled the two corners and left the centre (`0,0,0`,
  nothing drawn), as Apply did. At zoom 0.25, where the blur rounds to 0, it filled the centre and left the corners;
  Apply still filled the corners.
- Selection 10,10-200,150, «Object blur» -20. At zoom 1 the preview filled the corner; at zoom 3, with the selection's
  left part out of the window, the centre. Apply filled the corner.
- Inverted, selection 100,60-300,200, «Object blur» -1. At zoom 1 the preview filled the centre, as Apply did; at zoom
  0.25 it filled the corners and the rest of the image, while Apply filled the centre.

Wine's GDI+ inverts no colour (`Gdip_BitmapApplyInvert()` changes no pixel), so Apply's side of a negative blur was read
through the kit's stand-in, a pixel loop that inverts red, green and blue as the GDI+ effect does on Windows. The
preview's change between zoom 1 and 0.25 needs no stand-in.

**Fix direction:** keep the drop; in the hard cut take the side as Apply does, `!FillAreaInverted` when
`FillAreaBlurAmount<0`, except under «Replace», where Apply drops the blur as well (:19896); remove the two dead
branches.

**Status: fixed in `f46903d`**, on Marius's choice among three ways put to him after FC.12 (log `H-testFCk`, a new run at
`551f089`): on a rectangle, a shape that fills its box, Apply's negative blur fills only a soft frame inside the outline,
since its cut first shrinks the shape by the blur (`carvePathFromBitmap()` with `doDecalage`), so the fix direction
above, the side alone, would preview nothing where the blur is dropped. He chose the side and Apply's inset, for both
signs. Where the preview drops the blur, its hard cut now takes Apply's side (`!FillAreaInverted` for a negative blur,
except with blend mode 25, «Replace», which drops the blur at Apply too, whether picked from the list or set by «Erase
background behind the object»), and for a fill that is not inverted the shape is first scaled in its box, about the
box's centre, by the blur at the zoom, as Apply's shrink scales it: the cut then lies where Apply's soft edge is at half
strength. An inverted fill keeps the outline, where its soft edge, not shrunk, is at half strength. The two dead branches
are gone (small thing h of the 12-15 report, in part).

Runs at `551f089`, before the fix: FC.1 as above, and FC.12 on the white image, rectangle 10,10-200,150, points at the
centre and 5, 15 and 25 pixels inside the right edge. With «Object blur» -20 at zoom 1 the preview filled the frame and
left the centre, as Apply, with finding 1's squared edge (fill strength 148 and 21 at 15 and 25 pixels in, Apply 194
and 73); at zoom 3, the selection partly out of the window, it filled the whole rectangle. With «Object blur» 20 at zoom
2.5 it filled right up to the outline, where Apply fills nothing in the outer 5 pixels and 61 at 15 pixels in. «Replace»
picked from the blend list, -20: the preview and Apply fill the whole rectangle.

With the fix (logs `N-testFCa`, `N-testFCk`): every case of FC.1 is previewed on the side Apply fills, the zoom 0.25
cases included. FC.12 at zoom 3 fills the frame at 5 and 15 pixels in and leaves the centre and 25 pixels in; at zoom
2.5, +20, it leaves the outer 20 pixels and fills inside them (Apply: 61 at 15 pixels in, 182 at 25); at zoom 1 the frame
gives Apply's values exactly; «Replace» is unchanged.

## 3. The glass is previewed with a wrong blur

**Checked:** run FC.2.

The preview scales the glass's blur by `rsize / msize` (:19730-19735). `msize` is the selection's size in image pixels,
`rsize` the size, in window pixels, of what the window shows (the gradient after its crop, :19705). The two measure the
same rectangle, and the ratio is the zoom, only when the whole selection is in view and the fill is not inverted. For an
inverted fill `rsize` is the visible image (:19665), so the glass blurs by the image's size over the selection's; a
selection partly out of the window, or cut at the image's edge, gets too weak a glass (read). The paste preview maps the
same window rectangle back to the image (:16398-16404) and gets the zoom.

**Run FC.2:** an image black above row 160 and white from it, solid `00FF00` at opacity 60, «Weak» glass, zoom 1; the
red channel down one column across the black/white edge, rows 112 to 208, every 8.
- FC.2.1, selection 300,100-460,220 in view, the control: both `0 0 0 0 0 0 104 195 195 195 195 195 195`; the kit's note
  gives a blur of 15 in both.
- FC.2.2, inverted, selection 20,20-60,60: preview `36 47 57 67 77 88 98 109 119 129 139 150 160`, a blur of 150; Apply
  as in FC.2.1, a blur of 15.
- FC.2.3, inverted, selection 20,20-220,120: preview `0 0 0 0 24 62 100 138 176 195 195 195 195`, a blur of 40.

**Fix direction:** scale by `zoomLevel`, or take `msize` from the window rectangle as the paste does.

**Status: fixed in `994d355`**, added to the fixes on Marius's word: the glass's blur is scaled by `zoomLevel`. Where it
grows, the time does not: at zoom 3 with the selection 10,10-200,150 partly out of view the glass now blurs by 45
instead of about 31 (FC.1's note for the same view: `rsize` 343, `msize` 165), and a frame, the selection moved by a
pixel each time so the glass is redone, took 55 ms against 60 ms before (FC.15.4, under Wine).

With the fix (log `N-testFCb`): FC.2.2 and FC.2.3 blur by 15, as Apply, and give its values, `0 0 0 0 0 0 104 195 …`;
the control FC.2.1 is unchanged, and FC.3's four glass cases (log `N-testFCc`) give the audit's values.

## 4. Inverted fill on an image larger than the window: the soft edge is too wide

**Checked:** run FC.6; FC.9 is the control.

`getVPselSize()` keeps the preview's gradient within 1.15 times the window's longer side (:19300-19301,
`capIMGdimensionsFormatlimits("qpv-live")` :16763-16766). For an inverted fill the gradient spans the whole image at the
zoom, so on an image larger than the window it is drawn smaller, then stretched to the window. Its soft cut (:19689)
takes the blur in window pixels, so after the stretch the edge is as many times wider as the gradient was shrunk. The
size limit is for speed and stays; the blur is not scaled with it. A fill that is not inverted meets the same when the
selection, at the zoom, is more than 1.15 times the window (read).

**Run FC.6:** white 4800×3200, inverted selection 2200,1500-2600,1700, «Object blur» 20, zoom 1, so the gradient was
1092×728 (the kit's note); fill strength along row 1600, every 8 pixels from x 2104. Preview: `255` up to x 2152, then
`243 219 194 182 158 134 109 85 73 49 24 0`, about 85 pixels wide; Apply: `255` up to x 2184, then `219 121 24 0`, about
30 pixels wide. The control, FC.9: on the 480×320 image, whose gradient keeps its size, the preview and Apply gave the
same values.

**Fix direction:** scale the blur of that cut by the factor `capIMGdimensionsFormatlimits()` returns, which
`getVPselSize()` now drops.

Since `52f7f39` (finding 1) an inverted fill with a blend mode or the glass is no longer cut a second time; that second
cut, made in window pixels, narrowed this wide edge, so such a fill now shows it as FC.6's plain fill does (read: FC.6
has no blend mode, and FC.6 was not run again).

## 5. Image with alpha, zoomed in: everything under the fill is drawn a few pixels off

**Checked:** run FC.10.

On an image with alpha the preview takes the image under the selection from `getImgOriginalSelectedAreaEdit()`
(:19747-19748). That function copies the visible part of the image from the image point under window pixel (1,1),
rounded to a whole image pixel (:54969; `MouseCoords2Image()` rounds at :88451), then crops the copy as if it began at
window pixel (0,0) whenever the image starts left of or above the window (:54992-54994). Zoomed in, the copy's first
column lies up to half a zoomed pixel, plus one window pixel, away from the window's edge, and everything under the fill
is drawn that much off. It shows wherever the fill lets the image through: an opacity below 255, a blend mode, the
glass. Apply works in image pixels and has no such shift.

`getImgOriginalSelectedAreaEdit()` also serves `corePasteInPlaceActNow()`, `livePreviewInsertTextinArea()`,
`coreDrawLinesStuffTool()`, `livePreviewFillBehindArea()`, `livePreviewSymmetricaImgArea()` and
`livePreviewSimpleColorsAdjustImage()`; those were not run.

**Run FC.10:** an image with alpha, black in columns 0-239 and white in 240-479; selection 200,140-280,180; solid
`00FF00` at opacity 60, «No blend mode»; the red channel along the window row of image row 160. The black/white edge
lies at window x 475 at both zooms (the view's offset plus 240 × the zoom). At zoom 10 the preview's edge was at window
x 471, at zoom 4.5 at x 473; the rounding predicts about 5 and 2.5 pixels.

**Fix direction:** in that function, crop from the window position where the copy's first column really lies (the view's
offset plus `xa` × the zoom; the same for `ya`), or copy from an unrounded origin; decision 5.

**Status: fixed in `1c5a71b`**, on Marius's answer to decision 5: in `getImgOriginalSelectedAreaEdit()`, so the seven
previews that use it line up. When the copy is rebuilt, its source now starts at the image pixel under the window's corner,
rounded down, and ends rounded up, so no window column lacks its pixels; the scaled copy is then cut once to begin
exactly where the visible image begins in the window (`getClampedVPimgBounds()`). The crop of each frame, which assumed
that, is unchanged, and the whole copy the inverted previews take is aligned as well. Nothing changes while the whole
image is in view, and nothing is added per frame.

Runs (second kit; logs `N-*` on the text of `994d355`, before; `G-*` on that of `4cd0792`, after). FC.18 (`testFCr`), the
image with alpha at zoom 4.5: the fill, «Fill behind» and «Fill behind» inverted (which takes the whole copy) put the
image's black/white edge at window x 473 before and 476 after, the image's own being at 475; a second frame, drawn from
the cached copy, gives the same; a fill cut by the window's left edge has no transparent strip there. FC.10: 471 and
473 before at zoom 10 and 4.5, 476 and 476 after; FC.16: 473 before, 476 after. FC.20 (`testFCt`) finds the same columns
in the function's own output, whole and cropped. The pixel left over is Wine's: FC.21 (`testFCu`) takes the copy's steps
one by one, and the clone and the effects keep the edge in place, while the upscale (`trGdip_ResizeBitmap()`,
nearest-neighbour sampling, half-pixel centres) puts it one column late under Wine, 481 for 480 from 96 to 960 pixels
(a 2-pixel probe scaled by 10 came out exact, FC.19.b). The same pixel sat in the old shift (471 where the rounding alone
gives 470). In that mode Windows GDI+ repeats each pixel exactly, so there the copy should lie on the image (read; not
run on Windows).

## 6. «Auto-expand canvas»: a selection out of the window leaves a sliver of fill

**Checked:** run FC.4.5, FC.8; FC.4.6 is the control.

The preview's gate (:19626) skips a selection that lies out of the window only when «Auto-expand canvas» is off. With it
on, the preview draws the fill where `ViewPortSelectionManageCoords()` parks the selection's handles, 16 pixels inside
the window's edge (:86185-86209), and nothing is filled there at Apply.

**Run FC.4.5, FC.8:** zoom 3, selection 420,100-470,200, whose left side lies at window x 1015 in a window 950 pixels
wide; «Auto-expand canvas» on. The preview drew green in window column 934, along the selection's rows (183 to 482). The
rest of that 16-pixel strip did not show: the band at the window's right edge is cleared for the scroll bar after the
preview (:6339-6343), which would explain it (read). With the option off (FC.4.6, at another pan) nothing was drawn.

**Fix direction:** in the gate's test for a selection out of the window (:19626, `FillAreaInverted=0 &&
imgSelOutViewPort=1 && PasteInPlaceAutoExpandIMG=0`) drop the last term: a selection out of the window shows nothing
either way.

## 7. «Auto-expand canvas»: past an opaque image's edge, preview and Apply blend with different things

**Checked:** run FC.4.

The preview takes the image under the selection from the window's last frame (`getImgSelectedAreaEditMode()` :19750,
from `ViewPortBMPcache`), which outside the picture holds the window colour, opaque (:87146, :87174-87176). Apply first
expands the canvas, whose new margin is transparent (`FillSelectedArea()` :18679-18701), and blends into that. A plain
fill looks the same, but every blend mode that weighs the background gives two different results.

**Run FC.4:** white 480×320, «Limit selection area to image boundaries» off, selection 400,100-560,220 (80 pixels past
the right edge), «Auto-expand canvas» on, solid `00FF00`; a point in the image (440,160) and one past its edge
(520,160). After Apply the image is 560×320.
- «No blend mode»: green at both points, in the preview and after Apply.
- «Multiply»: past the edge the preview showed `0,20,0`, the green times the window colour; Apply wrote green.
- «Clip to alpha»: the preview showed green; Apply left the pixel transparent, `0,0,0,0`.
- «Behind»: the preview showed the window colour, `20,20,20`; Apply wrote green.

**Fix direction:** decision 2.

**Status: fixed in `0c7bb66`**, on Marius's answer to decision 2: the preview follows Apply. On an image without alpha,
with «Auto-expand canvas» on and the selection past the image's edge, the part of the image under the selection that
lies outside the image's place in the window is made transparent (`0x00000000`, as the new canvas is) before the glass
and the blend, and the result is drawn over the backdrop for transparent pixels, as on an image with alpha; past the
edge the preview then shows what the viewport shows of the expanded canvas after Apply. The glass's cache key holds the
option. An image with alpha already took that part from `getImgOriginalSelectedAreaEdit()`, transparent past the edge.

With the fix (log `N-testFCd`): past the edge «Multiply» and «Behind» preview green, as Apply writes; «Clip to alpha»
previews the backdrop (`17,17,17`, a dark square of the default hatch) where Apply leaves the pixel transparent; «No
blend mode» and the points in the image are unchanged.

## 8. A gradient end at opacity 1 switches the glass off

**Checked:** run FC.3.

The test that lets the glass run (:19722, the same at Apply :19916) reads, in short, `FillAreaCutGlass=1 && (solid
colour && opacity<2) || (gradient && (either opacity<2))`. The «Protect alpha channel» box (`FillAreaCutGlass`) binds
only the solid colour's half, so a gradient with an end at opacity 1, the slider's lowest, has no glass whether the box
is ticked or not, while a solid colour at opacity 1 keeps its glass unless the box is ticked. The preview and Apply
agree. Small thing p of the 12-15 report is about this test; the precedence is new.

**Run FC.3:** the black-and-white image of FC.2, selection 100,100-380,220 across the edge, «Mild» glass, «Protect alpha
channel» off unless said; the red channel down column 370, rows 136 to 184, every 4.
- Linear gradient from `00FF00` at 255 to `00FF00` at 2: the glass ran, `10 29 48 67 86 106 125 144 163 183 202 221
  240`, in the preview and after Apply.
- The same ending at opacity 1: no glass, `0 0 0 0 0 0 246 246 …`, in both.
- Solid `00FF00` at opacity 1: the glass ran; with the box ticked, no glass.

**Fix direction:** decision 3.

## 9. Inverted, «Auto-expand canvas» greyed but ticked: the preview fills what Apply refuses

**Checked:** run FC.7.

The panel greys «Auto-expand canvas» for an inverted fill but leaves it ticked (:58650-58651). The preview's gate
(:19626) lets a selection that lies wholly outside the image through when the option is on, and fills the whole image:
with the selection outside it, the inverted area is all of the image. Apply first sets the option to 0
(`BtnFillSelectedArea()` :58846-58847), then refuses the selection as outside the image (:58849-58853). It is the
variable of open finding 23 of the 12-15 report.

**Run FC.7:** white 480×320, «Limit selection area to image boundaries» off, selection 520,100-600,200, past the right
edge, inverted, «Auto-expand canvas» on. The preview filled both points in the image (240,160 and 60,60). Apply showed
«WARNING: Invalid image selection area. It seems to be too small or entirely outside the image boundaries.» and changed
nothing; the option was 0 afterwards, as finding 23 says.

**Fix direction:** decision 4.

## Small things

✅ marks a fixed one.

a. **Work done in every frame for nothing** (read). `o_glass` (:19763) is a copy of the glass's whole visible area that
   nothing reads (its one reader, :19773, is commented out); it is disposed at :19792-19793. `invertPath` and
   `whichPath` (:19639-19645) build an inverted path that no line uses; only the deletes at :19711-19712 and :19856
   touch it.

b. **Dead variables and checks** (read). `offX`, `offY`, `offW`, `offH` (:19652-19653, :19663) and `thisQuality`
   (:19742) are never read, and the image's size given to `imgSelPx`, `imgSelPy`, `imgSelW`, `imgSelH` for an inverted
   fill (:19646-19650) is overwritten at :19665. `thisBrush` (:19675) is always 0: «Erase background behind the object»
   forces «Replace», and «Replace» drops the blur that the same test needs. The three `croppedOBJblurBMP` checks
   (:19690, :19787, :19805) test what `carvePathFromBitmap()` returns with `giveAlpha` 0, which is nothing.
   `Gdip_ResetClip(G2)` at :19844-19845 resets a clip that nothing set. The three `croppedOBJblurBMP` checks went with
   finding 1's fix (`52f7f39`).

## Checked and found correct

- The glass of a selection in full view: the same blur and the same values in the preview and after Apply (run FC.2.1).
- The glass's test and its result agree between the preview and Apply in all four cases of FC.3, the faulty one included
  (run FC.3).
- A negative «Object blur» at zoom 1 is previewed on the side Apply fills, plain and inverted (run FC.1).
- An inverted «Object blur» on a gradient of its own size: the preview and Apply the same (run FC.9).
- «Auto-expand canvas» with «No blend mode» and an opaque colour: the margin is green in the preview and after Apply
  (run FC.4.1).
- With «Auto-expand canvas» off, a selection out of the window shows nothing (run FC.4.6).

## Decisions to make before fixing

1. **Finding 1.** How should the preview cut once? (a) Keep both cuts, but make the second a hard cut on the shape's own
   outline, without the shrink: a positive blur then matches Apply in view and at cut edges, but the glass reaches the
   outline, where Apply fades it with the edge, and a negative blur loses the part of its soft edge that lies inside the
   outline. (b) Do as Apply does: merge the glass into the image under the selection by the first cut's mask, blend the
   cut colour layer over that, and draw the result without a second cut; where the mask is empty the result is the image
   itself. (b) is exact and one blur cheaper per frame; (a) is the smaller change.
   **Settled:** (b), drawn with no cut, on Marius's «choose the fastest to render on screen option»; see finding 1.
2. **Finding 7.** Is Apply's result past the image's edge the one wanted, so that the preview should show the fill over
   transparency there (over the hatch, as the viewport shows a transparent margin)? Or should Apply blend there with
   something else?
   **Settled:** the preview follows Apply; see finding 7.
3. **Finding 8.** Should «Protect alpha channel» bind both halves of the test (`FillAreaCutGlass=1 && (… || …)`, at
   :19722 and :19916), so that a gradient with an end at opacity 1 keeps its glass while the box is unticked? Or should
   a solid colour at opacity 1 lose its glass as well, box or not?
4. **Finding 9.** Should the preview refuse such a selection as Apply does (an inverted fill counting «Auto-expand
   canvas» as off in the gate too), or should Apply fill the whole image, as the preview shows? Finding 23's fix
   direction (Apply working on a copy of the option) touches the same lines.
5. **Finding 5.** Fix it in `getImgOriginalSelectedAreaEdit()`, where the six other previews change with it, or for the
   fill alone?
   **Settled:** in `getImgOriginalSelectedAreaEdit()`, for all seven previews; see finding 5.

## How this was checked

The kit is `.claude/scratch/fill-core-bugs-2026-12-18/` (not in the repository's history): a copy of the scripts of
`.claude/scratch/text-paste-fill-fixes-21-27-2026-12-16/` plus `tests-fc.ahk`, `fc-patch.py` and `mkimages-fc.py`.
`./run.sh <tag> <test function>` copies the repository's `quick-picto-viewer.ahk` and `lib/`, appends the test
functions, links the repository's DLLs and starts the real application under headless Wine with the stock AutoHotkey
1.1.37.02; the log lands in `results/<tag>.txt` and starts with the first 16 hex digits of the source's sha256,
`3e1af2906035cc57` for `180957d`. `qpvmain.dll` is the repository's binary (`66fcc7d`, 2026-12-02). The copied kit's
`tm-patch.py` was left out: the text-preview line it patches is gone, and the fill needs none of its notes.

A test opens an image, sets the selection by its coordinates, writes the panel's options to the registry before opening
the panel, sets «Object blur» and the zoom through their variables, presses Apply through `applyIMGeditFunction()`, then
undoes it. It reads the preview from the preview layer (`2NDglHDC`) right after `corelivePreviewsImageEditing()`, and
the image from its GDI+ bitmap after Apply.

`fc-patch.py` changes the scratch copy only: three log lines, shown in the logs as «note:» (the preview's object blur
after the drop, its glass blur after the scaling, Apply's glass blur), and the stand-in for `Gdip_BitmapApplyInvert()`
described under finding 2. `mkimages-fc.py` adds two images: one black above row 160 and white from it (FC.2, FC.3), and
one with alpha, black in columns 0-239 and white in 240-479, with a transparent 20×20 block in a corner (FC.10).

Traps met: with the image larger than the window at that zoom, a second change to the same zoom in one run put the view
at its top-left corner. So FC.6.2, the plain control of FC.6, missed the window (FC.9 replaced it), and FC.1's inverted
case at zoom 3 kept the selection in view, so its blur was not dropped (the zoom-0.25 case covers the inverted side). On
the image with alpha, the viewport's own row (`glHDC`) read as a hatch pattern even over opaque pixels (not explained),
so FC.10 places the edge by the view's geometry.

| Log | Runs |
|-----|------|
| `H-testFCa` | FC.1 (finding 2) |
| `H-testFCb` | FC.2 (finding 3) |
| `H-testFCc` | FC.3 (finding 8) |
| `H-testFCd` | FC.4.1 to FC.4.4 (finding 7), FC.4.5 and FC.4.6 (finding 6) |
| `H-testFCe` | FC.5 (finding 1) |
| `H-testFCf` | FC.6 (finding 4; FC.6.2 missed the window) |
| `H-testFCg` | FC.7 (finding 9) |
| `H-testFCh` | FC.8 (finding 6), FC.9 (the control of findings 1 and 4) |
| `H-testFCi` | FC.10 (finding 5) |

The fixes were checked with a second kit, `.claude/scratch/fill-preview-fixes-1-2-7-2026-12-18/`: the first kit's
scripts with FC.11 to FC.21 added to `tests-fc.ahk` (FC.14 reads the preview layer's pixels, alpha included, from its
DIB section and composites them over the image's own pixel, so a soft edge compares with Apply), `fc-patch.py` taught
the glass line of finding 3's fix, `run-batch.sh <prefix> <source> <tests…>`, and `src/`: `mkfix.py`, which builds the
four commits' texts from `551f089`'s, `mkfix2.py`, which builds the follow-ups' two (`g5.ahk`,
`g5h.ahk`), and the texts. All six load under the stock AutoHotkey 1.1.37.02 (`/iLib`). Logs
`H-*` ran at `551f089` (source `3e1af2906035cc57`), `N-*` on the text of `994d355` (source `5da5383564de6c13`).

| Log (second kit) | Runs |
|-----|------|
| `H-testFCj` | FC.11 (finding 1, an inverted fill with «Multiply» or the glass), at `551f089` |
| `H-testFCk` | FC.12 (finding 2, a rectangle), at `551f089` |
| `H-testFCl` | FC.13 (finding 1 with an alpha mask), at `551f089` |
| `H-testFCm` | FC.14 (finding 1 with the glass), at `551f089` |
| `N-testFCa` to `N-testFCe`, `N-testFCh` to `N-testFCm` | the same tests as their `H-` logs in either kit, on `994d355`; FC.6 and FC.7 (`testFCf`, `testFCg`) were not run again |
| `H-testFCn`, `N-testFCn` | FC.15 (the time a preview frame takes), at `551f089` and on `994d355` |
| `N-testFCo` | FC.16 (finding 1's fix on the image with alpha), on `994d355` |
| `N-testFCq`, `G-testFCq` | FC.17 (the checkerboard, plain and mirrored), on `994d355` and on `4cd0792` |
| `N-testFCr`, `G-testFCr` | FC.18 (finding 5: fill, «Fill behind» plain and inverted, a cut edge, a cached frame), the same |
| `N-testFCt`, `G-testFCt` | FC.20 (finding 5 in the function's own output), the same |
| `G-testFCs` | FC.19 (Wine's mirrored drawing and upscale; the vertical mirror), on `4cd0792` |
| `G-testFCu` | FC.21 (the copy's steps one by one), on `4cd0792` |
| `G-testFCi`, `G-testFCo`, `G-testFCd` | FC.10, FC.16 and FC.4, on `4cd0792` |

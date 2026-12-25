# Undo for brush strokes on huge images

About option C2 of `reports/brush-speed-2026-12-24.md`. **✅ TILES, the first section below, is applied.** The other ways stay here for comparison. Lines are those of commit 5058a32.

**Files, in `reports/brush-undo-2026-12-25/`**

- `undo-bench.ahk`: times today's way, A, B, TILES and VIEW on your machine, on an image of 400 MP. It writes `undo-bench-results-400mp.txt`; `undo-bench-results.txt` holds the earlier run at 552 MP. Run it with AutoHotkey 1.1, 64-bit; it took two and a half minutes here. It uses the DLLs you already have, and paints only on an image made in memory.
- `option-view.patch`, `option-a.patch`, `option-b.patch`: the whole code changes of VIEW, A and B, against commit 5058a32. A and B need a new build of `qpvmain.dll`.

**Words used here**

- **Level**: the saved pixels that undo puts back. Huge images have one level.
- **Tile**: a square of the image; 256 x 256 pixels in the application, 128 x 128 in the comparisons below.
- **Box**: the smallest rectangle of tiles that holds everything the stroke painted.
- **Recorder**: `recordUndoLevelHugeImagesNow()` (:21362), which every tool for huge images uses to make its level.

## ✅ TILES: keep the painted tiles, and let undo swap them back

A and B lose their time after the stroke, when they turn the tiles into one rectangle. Undo does not need a rectangle: `UndoAiderSwapPixelRegions()` swaps any part of the image, so it can be called once for each saved part.

**What it does.** Before each dab, the tiles under it that the stroke has not reached yet are copied. That is the whole undo level. Undo swaps them with the image; a second undo swaps them again, which is the redo. Nothing is copied before or after the stroke, at any zoom level.

### All the ways on the same strokes

Image of 400 MP, 32-bit (1,526 MB), brush of 300 px, `undo-bench.ahk` under Wine, milliseconds. Today and VIEW wait before the stroke, A and B after it.

| Stroke | Today | VIEW | A | B | TILES |
|---|---|---|---|---|---|
| short, zoomed in at 100% | 239 | 0.7 | 2.5 | 7.4 | 0 |
| across a third of the image | 237 | as today | 132 | 161 | 0.1 |
| corner to corner | 239 | as today | 721 | 974 | 0.7 |
| the same again, the other way | 233 | as today | 225 | 1,049 | 3.4 |
| a click with both symmetries | 235 | as today | 202 | 909 | 3.3 |
| 4000 px brush, across two thirds | 239 | as today | 134 | 791 | 15, and 528 spread over the dabs |
| a click after that | 235 | 0.7 to 101 | 0 | 123 | 59 |

- The first stroke on an image takes 894 ms today and 0 with TILES.
- With the 300 px brush, TILES adds at most about 5 ms to a dab.
- The few milliseconds before a stroke are the memory of the previous stroke being freed.

### In the application itself, 400 MP, 24-bit, under Wine

| | Today | TILES |
|---|---|---|
| undo copy before a stroke | about 163 ms, 700 ms the first time | 0 to 2 ms |
| memory of the undo level, 300 px brush across the window | 1,144 MB | 20 MB |
| memory of the undo level, 50 px brush at 100% zoom | 1,144 MB | 0.8 MB |
| one undo | about 265 ms | 45 to 145 ms |
| one step of a 3960 px brush | 109 ms | 124 ms |

### ✅ The code: in `quick-picto-viewer.ahk`, no change in the DLL

1. `saveBrushUndoTiles()`, new: finds the tiles under a dab that the stroke has not reached yet, joins neighbours and copies each group. It copies through a bare header over the image's pixels. `FreeImage_Copy()` on the image itself clones its metadata and colour profile into every copy: with a profile of 4 MB, 200 tiles took 828 ms that way, and 39 ms now.
2. `DrawPaintBrushNowStep`, huge images only: the first dab opens the level, and each dab calls `saveBrushUndoTiles()` with its box before `PaintBrushLarge()`. The box is the one of `brushSetupClone()`, with a margin of 2 px. The padding for the smudge brush is shared with the regular path.
3. `recordUndoLevelHugeImagesNow()`: a new kind of level, "brush-tiles". Its tiles are freed when the next level is recorded. The large block of another tool is kept, so that tool refills it instead of allocating it again.
4. `undoRedoHugeImagesAct()`: works on a list of saved areas, one for the other tools and many for the brush. All of them are checked before the first one is swapped.

**What else changes.** A click that lays no dab, such as one outside the image, keeps the previous undo level; before, it was lost. A dab that the selection hides entirely still replaces the level, as before.

### ✅ Tiles of 256 x 256 px

The size is `tileSize` in `saveBrushUndoTiles()`. Same strokes with both sizes in the application, on a 96 MP image, 24-bit, under Wine. Every undo and redo was exact.

| Stroke | Copies, 128 px | Copies, 256 px | Copying in all, 128 px | 256 px | Memory, 128 px | 256 px |
|---|---|---|---|---|---|---|
| whole image in the window, brush of 50 px | 175 | 87 | 61 ms | 47 ms | 11 MB | 20 MB |
| the same, 300 px | 168 | 87 | 52 ms | 51 ms | 24 MB | 32 MB |
| the same, 1000 px | 60 | 59 | 99 ms | 85 ms | 62 MB | 71 MB |
| the same, 3000 px | 16 | 16 | 145 ms | 143 ms | 136 MB | 141 MB |
| zoomed in at 100%, 50 px | 15 | 8 | 3.8 ms | 5.3 ms | 1.0 MB | 2.1 MB |

### Where it loses

- **Very large brushes.** The copying is spread over the dabs, but in total it takes longer than one copy of the whole image: 528 ms against 239 with the 4000 px brush across two thirds of the image.
- **The first other tool after opening an image.** A whole-image copy by the brush used to leave a block that a fill or a filter of the whole image then refilled in 160 ms. Now the first such tool allocates it: about 700 ms, once per image.
- **Low memory.** `memoryUsageWarning()` is asked each time some 17 million pixels were copied, because it is too slow for each dab. If it refuses, or a copy fails, the stroke goes on, its undo level is dropped and a line is written to the journal.

### What was checked, in the application under Wine

- **288 random strokes**, 24 and 32-bit, one image with rows that need padding bytes: random type, size up to 2800 px, softness, angle, texture, blending mode, symmetry, random position and size, zoom, flips and selection, some right after a level of another tool. Undo, redo and a second undo restored every byte. Two copies of the script, broken on purpose in the size of the box, failed.
- **45 chosen strokes and sequences**: the eight brush types at the window's edges and beyond, and strokes between flips, inversions and rotations.
- **16 special cases**: clicks that lay no dab, the first or a later copy failing, the memory guard refusing, undo levels turned off or purged, a stroke between two whole-image levels, an image with a large colour profile.
- **A 720 MP image opened directly** (24000 x 30000, 2,060 MB): strokes over its whole height, past 2^31 bytes.
- **At 400 MP**, the painted pixels are the same as with the previous code, by checksum. On the regular path, whose padding code was moved, strokes with the eight types also gave the same picture.
- Not run: Windows, a pen.

## What no undo can remove

At 400 MP in the application, a stroke needs about 105 ms more until its first frame is on screen, against about 45 ms for the next ones. Some 20 ms of it clear the info line and 38 ms redraw the overlays, at each start. These are figures from Wine; on Windows they may be quite different.

## Found on the way

1. ✅ **With stepping at NONE, the dabs did not follow the pointer exactly.** `stepu` is 0 then, so the step on the longer axis was 0 and the one on the other axis was blank. A dab got one coordinate of the previous pointer position and, on some moves, the other one of the current position. The last position of a stroke was never painted. Now the step is the whole move, so its only dab lands under the pointer. Checked in the application under Wine on regular and huge images, dab by dab: brush types 1 to 5, the four directions, straight moves, flips, symmetry, Shift. Strokes with stepping on are unchanged.
2. ✅ **The cloner brush copied the metadata and the colour profile of a huge image with each dab**, through `FreeImage_Copy()`. It now copies through a bare header made once per stroke. With a profile of 4 MB, copying the area for one dab of 20 to 90 px went from between 3.2 and 4.9 ms to between 0.02 and 0.03 ms (Wine); the painted pixels are the same, by checksum, on 24 and 32-bit images.
3. ✅ **The alpha mask brush had the same lateness with stepping at NONE:** each dab was laid 1 px away from the previous pointer position. Its only dab now lands under the pointer too. Checked under Wine: 18 strokes at NONE, five with stepping on, which give the same mask byte for byte, and strokes in the fill and transform panels of the application.
4. **The bulge and pinch brushes are late at any stepping, not changed:** their step is fixed at 2 px, one dab per move. Confirmed by a run.

## The regular path: images up to 536 MP

An image of 400 MP is opened as a GDI+ bitmap, not as a huge image, unless it is moved to FreeImage. There, none of the ways above applies. After each stroke, `ActPaintBrushNow()` copies the whole bitmap twice (:85331-85332), once for `UserMemBMP` and once for the undo level.

Under Wine, in the application, this took **1,600 to 1,700 ms after each stroke**, and 890 ms before the first one; 7.8 GB of memory were in use. The benchmark times the two copies alone: 1,442 ms. On Windows, GDI+ may behave differently; the last lines of the benchmark tell.

## VIEW: copy only what the window shows

Marius' idea: when zoomed in, the brush cannot go further than the visible part of the image and its own size.

**What it does.** Before the stroke, the recorder copies the visible part of the image and the brush's reach around it, instead of the whole image. Nothing else changes: same recorder, same undo and redo, nothing to do after the stroke, no change in the DLL.

**The pause before a stroke**, image of 552 MP, window of 1024 x 768, brush of 300 px, under Wine:

| Zoom | Copied, % of the image | First stroke | Next strokes |
|---|---|---|---|
| 400% | 0.1 | 128 ms | 0.1 ms |
| 100% | 0.3 | 128 ms | 0.7 ms |
| 50% | 0.8 | 133 ms | 2.3 ms |
| 25% | 2.8 | 159 ms | 7.5 ms |
| 10% | 15 | 314 ms | 41 ms |
| whole image shown | 100 | 1,218 ms | 263 ms, as today |

*«First» is the worst case: the stroke before it needed the whole image, and freeing that memory takes most of the time. If no such stroke came before, the first one at 100% takes 3 ms. A larger window copies more.*

### The code: script +76 / -5 lines, all in or beside `ActPaintBrushNow()`

1. `getBrushReachableArea()` turns the window's corners into image coordinates with `MouseCoords2Image()`, as the stroke does for the pointer. It adds the brush's radius, the random position and size, and the mirrored places when the symmetry is on.
2. The two calls of the recorder at the start of the stroke (:84963-84965) become one, with that area. «Paint inside selection» still limits it to the selection's box.
3. `widenBrushUndoArea()` is asked before each dab whether the dab stays inside the area. **This is needed, because the limit is not strict:** the pointer can be dragged out of a window that does not fill the screen, and the brush keeps painting there. The level then grows: the recorder takes a wider area from the image as painted so far, and the pixels kept before go back over it.
4. When the area is more than 30% of the image, the whole image is copied as today. A level of another size needs new memory, which is slower to fill than the one already kept.

### Against A and B

- It is the smallest change, and the only one without a DLL build. The recorder, which the other tools share, is not touched.
- Strokes on a zoomed-out image keep today's pause; A and B avoid it for short strokes there.
- With symmetry, the area also holds the mirrored places. If they are far apart, the whole image is copied, as today.
- The first stroke after zooming back out needs new memory for the whole image, like the first stroke on an image today.

### What was checked

36 strokes in the application itself under Wine, on an image of 3000 x 2000 treated as huge, 24 and 32-bit: all eight brush types, the window's edges, out of the window, flips, symmetry, random position and size, a turned texture, the three selection modes. After undo and after redo, every pixel was right. With step 3 switched off, exactly the strokes that leave the window failed. Not run: Windows, a pen, a second monitor.

## 1. What happens today

`ActPaintBrushNow()` calls the recorder before the first dab (:84963-84965). It copies the whole image, or the selection's box with «Paint inside selection». Then the stroke is painted. Undo is `undoRedoHugeImagesAct()` (:21511): it swaps the level's rectangle with the image, so a second call is the redo.

The copy is as large as the image even for a single click.

## 2. What A and B share

Both save a tile just before the first dab that can touch it. This is one line in `PaintBrushLarge()`, after the DLL has worked out the dab's rectangle and before it writes any pixel:

```cpp
    if (!brushSetupClone(s))
       return 0;

    brushUndoSaveTiles(s);
```

It serves every brush type, symmetry, pen pressure and textures, because they all go through that function. It does nothing for normal images and alpha masks: recording runs only between a start and an end call, and only for the image given at the start.

In both, `ActPaintBrushNow()` no longer copies anything before the stroke, and makes the level after the loop (:85316). The level is an ordinary `"img-crop"` level, so **`undoRedoHugeImagesAct()` does not change**.

They differ in where the tiles are kept, and so in how the level is made.

## 3. Option A: one block as large as the image

A tile is copied to the same place in a second block of memory, which has the size of the image. The block stays from one stroke to the next.

**Start of the stroke**, a new mode of the recorder:

```autohotkey
   If (imgSelPx="brush-start")
   {
      Stride := FreeImage_GetStride(viewportQPVimage.imgHandle)
      If (brushBlockSize!=Stride*imgH)
      {
         recordUndoLevelHugeImagesNow("kill", 0, 0, 0)
         If !memoryUsageWarning(imgW, imgH, bpp, 3, 0, 0)
            hFIFbufferA := DllCall("GlobalAlloc", "UInt", 0, "UPtr", Stride*imgH, "UPtr")   ; GMEM_FIXED

         If !hFIFbufferA
         {
            addJournalEntry("WARNING: Undo level not recorded. Memory usage too high.")
            Return
         }
         brushBlockSize := Stride*imgH
      }

      Return DllCall("qpvmain.dll\StartBrushUndo", "UPtr", FreeImage_GetBits(viewportQPVimage.imgHandle), "UPtr", hFIFbufferA, "int", imgW, "int", imgH, "int", Stride, "int", bpp)
   }
```

**End of the stroke**, another new mode. `EndBrushUndo()` copies the tiles of the box that the stroke never touched, then the level is made as a view of that box, without copying it:

```autohotkey
   Else If (imgSelPx="brush-end")
   {
      ; the DLL completes the box of the stroke in the block; the level is a view of that box
      VarSetCapacity(rect, 16, 0)
      If !DllCall("qpvmain.dll\EndBrushUndo", "UPtr", &rect)
         Return 0

      x1 := NumGet(rect, 0, "int")
      y1 := NumGet(rect, 4, "int")
      w := NumGet(rect, 8, "int")
      h := NumGet(rect, 12, "int")
      bpp := FreeImage_GetBPP(viewportQPVimage.imgHandle)
      Stride := FreeImage_GetStride(viewportQPVimage.imgHandle)
      FreeImage_UnLoad(hFIFimgA)
      hFIFimgA := FreeImage_AllocateHeaderForBits(hFIFbufferA + y1*Stride + x1*(bpp//8), Stride, 1, w, h, bpp)
      lastu := [hFIFimgA, "img-crop", x1, y1, w, h, EllipseSelectMode, VPselRotation, innerSelectionCavityX, innerSelectionCavityY]
      Return hFIFimgA ? 1 : 0
   }
```

**What else it touches in the recorder**

- a new static, `brushBlockSize`, which says that the memory held is the brush's block. It must be cleared wherever the recorder frees or gives away its memory (`"kill"` and `"soft-kill"`);
- the test that frees the previous level must leave the block alone when a stroke starts.

**Size:** script +47 / -9 lines, DLL +83 lines, two new exports.

**What to be careful about**

- The recorder serves all the tools for huge images. A mistake in who owns the block could affect the undo of blur, fill, erase and the others.
- Each brush level reserves memory for a whole image, as today, even after one click. If there is not enough, there is no undo for that stroke, as today.
- A click that paints nothing keeps the previous level only if that level came from the brush.

## 4. Option B: tiles kept apart

Each tile gets a small piece of memory of its own in the DLL. After the stroke, the usual recorder copies the box, as for any other tool. At that moment the box holds the painted picture, so the DLL then writes the saved tiles over it.

**Start of the stroke**, in `ActPaintBrushNow()`: one call, `StartBrushUndo()`, with the image's address and size.

**End of the stroke**, one new function:

```autohotkey
recordBrushStrokeHugeImage() {
   VarSetCapacity(rect, 16, 0)
   r := DllCall("qpvmain.dll\GetBrushUndoBox", "UPtr", &rect)
   If (r=0 && preventImgEditUndoLevels!=1)
      Return

   ; the usual recorder copies the box as painted, then the DLL puts back the tiles saved before each was painted
   pBits := Stride := 0
   If (r=1 && recordUndoLevelHugeImagesNow(NumGet(rect, 0, "int"), NumGet(rect, 4, "int"), NumGet(rect, 8, "int"), NumGet(rect, 12, "int"), 0, 0))
   {
      obju := recordUndoLevelHugeImagesNow("get-bmp", 0, 0, 0)
      pBits := FreeImage_GetBits(obju[1])
      Stride := FreeImage_GetStride(obju[1])
   } Else
      recordUndoLevelHugeImagesNow("kill", 0, 0, 0)

   DllCall("qpvmain.dll\EndBrushUndo", "UPtr", pBits, "int", Stride)
}
```

**What else it touches:** nothing. **The recorder does not change.**

**Size:** script +25 / -7 lines, DLL +101 lines, three new exports.

**What to be careful about**

- The pause after the stroke grows with the box, and new memory is slow to fill. Large boxes take longer than today.
- For a moment, the tiles and the level exist together. If you paint over nearly all the image in one stroke, that is twice the image.
- If memory runs out during the stroke, the painting stays and that stroke has no undo.
- A click that paints nothing always keeps the previous level.

## 5. The figures

One image of 24000 x 23000 pixels, 32-bit (2,106 MB), brush of 300 px, the strokes made one after the other in this order.

| Stroke | Box | Today: pause before | A: pause after | B: pause after | Today: MB | A: MB | B: MB |
|---|---|---|---|---|---|---|---|
| a click | 0.0% | 1,226 | 0.1 | 1.2 | 2,106 | 4 | 18 |
| a short stroke, zoomed in | 0.4% | 315 | 3.7 | 10 | 2,106 | 12 | 25 |
| across a third of the image | 11.4% | 310 | 157 | 197 | 2,106 | 271 | 265 |
| across two thirds of it | 44.9% | 308 | 443 | 634 | 2,106 | 1,006 | 993 |
| from corner to corner | 99.7% | 310 | 710 | 1,349 | 2,106 | 2,106 | 2,172 |
| from corner to corner, again | 99.7% | 310 | 302 | 1,420 | 2,106 | 2,106 | 2,172 |
| a click with both symmetries | 84.2% | 312 | 268 | 1,221 | 2,106 | 2,106 | 1,791 |
| a click | 0.0% | 315 | 0.1 | 165 | 2,106 | 2,106 | 17 |

*Milliseconds, median of 3 rounds, by `undo-bench.ahk` under Wine on Linux. MB = memory in use for the undo at the end of the stroke. **These are not your times**: Wine has misled me before, which is why the script is here.*

- Saving tiles adds at most a few milliseconds to a dab, in both.
- A fills its block as you paint. The first time it reaches a large area it is slower; later strokes there are quicker. Its MB therefore grow until they reach a whole image.
- A click after a large stroke costs B more than the first click, because the memory of the large level is freed then.
- The script copies on one processor core. In the DLL, A could use several for the rest of the box.

### On Marius' machine (`undo-bench-results.txt`, Windows 10, 38.5 GB free)

| Stroke | Box | Today: pause before | A: pause after | B: pause after |
|---|---|---|---|---|
| a click | 0% | 412 | 0 | 0.4 |
| a short stroke, zoomed in | 0.4% | 156 | 1.3 | 2.9 |
| across a third of the image | 11% | 154 | 83 | 58 |
| across two thirds of it | 45% | 155 | 270 | 244 |
| from corner to corner | 100% | 155 | 368 | 477 |
| from corner to corner, again | 100% | 155 | 168 | 562 |
| a click with both symmetries | 84% | 153 | 142 | 487 |
| a click | 0% | 156 | 0 | 99 |

## 6. A correction

Before these runs I told you that a stroke over the whole image would cost A 250 to 410 ms. The first such stroke measured well above that, and above today's pause. The advantage of A over B is also smaller than I said for strokes over a third to two thirds of the image; on Windows, B is the quicker one there.

## 7. How to choose between A and B

Read the «end» columns for the strokes you really make on huge images.

| If | Then |
|---|---|
| you mostly paint zoomed in | both remove the pause; B changes less code and uses less memory |
| you often paint across the whole image, or with symmetry far from its axis | A pauses less than B, and only once its block is filled is it about as quick as today |
| the pause at the end bothers you more than the one at the start | change nothing |

Either can be undone by reverting one commit. Going from B to A later would keep the part of the DLL that finds and saves the tiles.

## 8. What was checked, and what was not

- `undo-bench.ahk`, before its timings, makes 70 strokes in each way on random pixels, 24 and 32-bit, at the edges and with symmetry: after undo and after redo, every byte was right. With one tile left out on purpose, the check failed.
- The DLL code of both patches was built with g++ and run on 600 random strokes with the eight brush types: every byte was restored. With one column of tiles left out on purpose, 449 strokes failed.
- Both patched scripts load in AutoHotkey without errors. **They were not run inside the application**, and the DLL code was not built with your compiler.

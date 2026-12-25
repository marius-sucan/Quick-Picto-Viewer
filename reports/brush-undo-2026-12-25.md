# Undo for brush strokes on huge images: options A and B

About option C2 of `reports/brush-speed-2026-12-24.md`. Nothing in the application has changed. Lines are those of commit 5058a32.

**Files, in `reports/brush-undo-2026-12-25/`**

- `undo-bench.ahk`: times today's way, A and B on your machine. Run it with AutoHotkey 1.1, 64-bit. It takes about a minute and writes `undo-bench-results.txt` beside itself. It uses the DLLs you already have, and paints only on an image made in memory.
- `option-a.patch`, `option-b.patch`: the whole code change of each option, to read or to try with `git apply`. Each needs a new build of `qpvmain.dll`.

**Words used here**

- **Level**: the saved pixels that undo puts back. Huge images have one level.
- **Tile**: a square of 128 x 128 pixels of the image.
- **Box**: the smallest rectangle of tiles that holds everything the stroke painted.
- **Recorder**: `recordUndoLevelHugeImagesNow()` (:21362), which every tool for huge images uses to make its level.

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

## 6. A correction

Before these runs I told you that a stroke over the whole image would cost A 250 to 410 ms. The first such stroke measured well above that, and above today's pause. The advantage of A over B is also smaller than I said for strokes over a third to two thirds of the image.

## 7. How to choose

Run the script and read the «end» columns for the strokes you really make on huge images.

| If | Then |
|---|---|
| you mostly paint zoomed in | both remove the pause; B changes less code and uses less memory |
| you often paint across half the image or more, or with symmetry | A pauses less than B, and only once its block is filled is it about as quick as today |
| the pause at the end bothers you more than the one at the start | change nothing |

Either can be undone by reverting one commit. Going from B to A later would keep the part of the DLL that finds and saves the tiles.

## 8. What was checked, and what was not

- `undo-bench.ahk`, before its timings, makes 70 strokes in each way on random pixels, 24 and 32-bit, at the edges and with symmetry: after undo and after redo, every byte was right. With one tile left out on purpose, the check failed.
- The DLL code of both patches was built with g++ and run on 600 random strokes with the eight brush types: every byte was restored. With one column of tiles left out on purpose, 449 strokes failed.
- Both patched scripts load in AutoHotkey without errors. **They were not run inside the application**, and the DLL code was not built with your compiler.

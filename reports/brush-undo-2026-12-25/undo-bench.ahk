; Undo for brush strokes on huge images: today's way against the others of reports/brush-undo-2026-12-25.md.
; Run it with AutoHotkey 1.1 [64-bit, Unicode] from this folder; it writes undo-bench-results-400mp.txt beside itself.
; It paints on an image made in memory. No file of yours is opened or changed.
; Arguments: 'quiet' = no message at the end; two numbers = image width and height; a path = the folder with the DLLs.

#NoEnv
#SingleInstance Force
SetBatchLines, -1
ListLines, Off
Global outText := ""
Global TILE := 128
Global FIM := "FreeImage.dll\FreeImage_"
Global img := {}
Global undoB := {}
Global tileMap := ""
Global mapW := 0
Global mapH := 0
Global box := ""
Global pieces := []

imgW := 20000
imgH := 20000
quiet := 0
fixedSize := 0
repoDir := A_ScriptDir "\..\.."
nums := []
For i, a in A_Args
{
   If (a="quiet")
      quiet := 1
   Else If RegExMatch(a, "^\d+$")
      nums.Push(a)
   Else
      repoDir := a
}

If (nums.Count()=2)
{
   imgW := nums[1]
   imgH := nums[2]
   fixedSize := 1
}

If (A_PtrSize!=8)
{
   MsgBox, 48, Undo bench, Please run this script with the 64-bit AutoHotkey.
   ExitApp, 1
}

DllCall("SetDllDirectory", "Str", repoDir)
hFim := DllCall("LoadLibrary", "Str", repoDir "\FreeImage.dll", "UPtr")
hQpv := DllCall("LoadLibrary", "Str", repoDir "\qpvmain.dll", "UPtr")
If (!hFim || !hQpv)
{
   MsgBox, 48, Undo bench, % "FreeImage.dll or qpvmain.dll could not be loaded from`n" repoDir
   ExitApp, 1
}

DllCall("qpvmain.dll\initWICnow", "UInt", 0, "Int", 0)   ; it also fills the colour tables of the brushes
; today's way needs the image twice, B up to three times when the whole image is painted over
freeRam := availableMemory()
If (fixedSize=0)
{
   While (imgW*imgH*4*2.6>freeRam && imgW>4000)
   {
      imgW := Round(imgW*0.8)
      imgH := Round(imgH*0.8)
   }
}

note("Undo for brush strokes on huge images, " A_YYYY "-" A_MM "-" A_DD " " A_Hour ":" A_Min)
note("AutoHotkey " A_AhkVersion ", Windows " A_OSVersion ", " Round(freeRam/1073741824, 1) " GB of memory free at the start")
note("")
note("TODAY  the whole image is copied before each stroke")
note("A      one block of memory as large as the image, kept between strokes; only the painted tiles, then the rest of the stroke's box, are copied")
note("B      the painted tiles are kept apart; after the stroke, the box is copied into new memory and the tiles are put in it")
note("TILES  the painted tiles are kept apart and stay as they are; undo swaps them with the image")
note("VIEW   the part of the image visible in the window, and the brush around it, is copied before each stroke")
note("")
checkUndo()
timeStrokes(imgW, imgH)
timeViews(imgW, imgH)
timeRegularPath(imgW, imgH)
FileDelete, % A_ScriptDir "\undo-bench-results-400mp.txt"
FileAppend, % outText, % A_ScriptDir "\undo-bench-results-400mp.txt", UTF-8
ToolTip
If !quiet
   MsgBox, 64, Undo bench, % "Done. Results:`n" A_ScriptDir "\undo-bench-results-400mp.txt"
ExitApp

note(t) {
   outText .= t "`r`n"
}

qpc() {
   Static f := 0
   If !f
      DllCall("QueryPerformanceFrequency", "Int64*", f)
   DllCall("QueryPerformanceCounter", "Int64*", c)
   Return c*1000/f
}

median(times) {
   times := RTrim(times, "|")
   Sort, times, N D|
   t := StrSplit(times, "|")
   Return t[t.Count()//2 + 1]
}

availableMemory() {
   VarSetCapacity(m, 64, 0)
   NumPut(64, m, 0, "UInt")
   DllCall("GlobalMemoryStatusEx", "UPtr", &m)
   Return NumGet(m, 16, "UInt64")
}

usedMemory() {
   VarSetCapacity(m, 80, 0)
   NumPut(80, m, 0, "UInt")
   DllCall("K32GetProcessMemoryInfo", "UPtr", DllCall("GetCurrentProcess", "UPtr"), "UPtr", &m, "UInt", 80)
   Return NumGet(m, 16, "UInt64")
}

; === FreeImage ===

fimAllocate(w, h, bpp) {
   Return DllCall(FIM "Allocate", "Int", w, "Int", h, "Int", bpp, "UInt", 0, "UInt", 0, "UInt", 0, "UPtr")
}

fimCopy(dib, x1, y1, x2, y2) {
   Return DllCall(FIM "Copy", "UPtr", dib, "Int", x1, "Int", y1, "Int", x2, "Int", y2, "UPtr")
}

fimPasteArea(dst, src, x1, y1, x2, y2, dX, dY) {
   v := DllCall(FIM "CreateView", "UPtr", src, "Int", x1, "Int", y1, "Int", x2, "Int", y2, "UPtr")
   r := DllCall(FIM "Paste", "UPtr", dst, "UPtr", v, "Int", dX, "Int", dY, "Int", 256)
   DllCall(FIM "Unload", "UPtr", v)
   Return r
}

fimUnload(dib) {
   If dib
      DllCall(FIM "Unload", "UPtr", dib)
}

fimBits(dib) {
   Return DllCall(FIM "GetBits", "UPtr", dib, "UPtr")
}

fimPitch(dib) {
   Return DllCall(FIM "GetPitch", "UPtr", dib, "UInt")
}

useImage(w, h, bpp) {
   dib := fimAllocate(w, h, bpp)
   If !dib
      Return 0

   img := {dib: dib, w: w, h: h, bpp: bpp, bits: fimBits(dib), pitch: fimPitch(dib)}
   mapW := (w + TILE - 1)//TILE
   mapH := (h + TILE - 1)//TILE
   Return 1
}

; === the four ways to keep the pixels ===

dropLevel() {
   freePieces()
   fimUnload(undoB.level)
   fimUnload(undoB.whole)
   If undoB.block
      DllCall("GlobalFree", "UPtr", undoB.block, "UPtr")
   undoB := {}
}

strokeStart(way) {
   VarSetCapacity(tileMap, mapW*mapH, 0)
   box := ""
   freePieces()
   If (way="TODAY")
   {
      If undoB.level
         fimPasteArea(undoB.level, img.dib, 0, 0, img.w, img.h, 0, 0)
      Else
         undoB.level := fimCopy(img.dib, 0, 0, img.w, img.h)
      undoB.x := 0
      undoB.y := 0
      undoB.x2 := img.w
      undoB.y2 := img.h
   } Else If (way="A" && !undoB.block)
   {
      undoB.block := DllCall("GlobalAlloc", "UInt", 0, "UPtr", img.pitch*img.h, "UPtr")   ; GMEM_FIXED
      undoB.whole := headerFor(undoB.block, img.w, img.h)
   }
}

headerFor(bits, w, h) {
   Return DllCall(FIM "AllocateHeaderForBits", "UPtr", bits, "UInt", img.pitch, "Int", 1, "Int", w, "Int", h, "Int", img.bpp, "UInt", 0, "UInt", 0, "UInt", 0, "UPtr")
}

; the tiles under x1, y1 - x2, y2 that this stroke has not reached yet; neighbours of a row go in one copy
saveTiles(way, x1, y1, x2, y2) {
   cX1 := Floor(min(max(x1, 0), img.w - 1))//TILE
   cX2 := Floor(min(max(x2, 0), img.w - 1))//TILE
   cY1 := Floor(min(max(y1, 0), img.h - 1))//TILE
   cY2 := Floor(min(max(y2, 0), img.h - 1))//TILE
   If !IsObject(box)
      box := [cX1, cY1, cX2, cY2]
   box := [min(box[1], cX1), min(box[2], cY1), max(box[3], cX2), max(box[4], cY2)]
   copyMissing(way, cX1, cY1, cX2, cY2, 1)
}

copyMissing(way, cX1, cY1, cX2, cY2, marks) {
   areas := []
   cY := cY1
   While (cY<=cY2)
   {
      cX := cX1
      While (cX<=cX2)
      {
         If NumGet(tileMap, cY*mapW + cX, "UChar")
         {
            cX++
            Continue
         }

         from := cX
         While (cX<=cX2 && !NumGet(tileMap, cY*mapW + cX, "UChar"))
         {
            If marks
               NumPut(1, tileMap, cY*mapW + cX, "UChar")
            cX++
         }

         If (way="TILES")
         {
            last := areas[areas.Count()]
            If (last[1]=from && last[3]=cX && last[4]=cY)
               last[4] := cY + 1
            Else
               areas.Push([from, cY, cX, cY + 1])
            Continue
         }

         x1 := from*TILE
         y1 := cY*TILE
         x2 := min(cX*TILE, img.w)
         y2 := min(y1 + TILE, img.h)
         If (way="A")
            fimPasteArea(undoB.whole, img.dib, x1, y1, x2, y2, x1, y1)
         Else
            pieces.Push([fimCopy(img.dib, x1, y1, x2, y2), x1, y1, x2, y2])
      }
      cY++
   }

   For i, a in areas
   {
      x2 := min(a[3]*TILE, img.w)
      y2 := min(a[4]*TILE, img.h)
      pieces.Push([fimCopy(img.dib, a[1]*TILE, a[2]*TILE, x2, y2), a[1]*TILE, a[2]*TILE, x2, y2])
   }
}

strokeEnd(way) {
   If (way="TODAY" || !IsObject(box))
      Return

   undoB.x := box[1]*TILE
   undoB.y := box[2]*TILE
   undoB.x2 := min((box[3] + 1)*TILE, img.w)
   undoB.y2 := min((box[4] + 1)*TILE, img.h)
   If (way="TILES")
      Return

   fimUnload(undoB.level)
   If (way="A")
   {
      copyMissing(way, box[1], box[2], box[3], box[4], 0)
      undoB.level := headerFor(undoB.block + (img.h - undoB.y2)*img.pitch + undoB.x*(img.bpp//8), undoB.x2 - undoB.x, undoB.y2 - undoB.y)
      Return
   }

   undoB.level := fimCopy(img.dib, undoB.x, undoB.y, undoB.x2, undoB.y2)
   For i, p in pieces
      fimPasteArea(undoB.level, p[1], 0, 0, p[4] - p[2], p[5] - p[3], p[2] - undoB.x, p[3] - undoB.y)
}

freePieces() {
   For i, p in pieces
      fimUnload(p[1])
   pieces := []
}

swapLevel(way) {
   If (way="TILES")
   {
      For i, p in pieces
         DllCall("qpvmain.dll\UndoAiderSwapPixelRegions", "UPtr", img.bits, "Int", img.w, "Int", img.h, "Int64", img.pitch, "UPtr", fimBits(p[1]), "Int64", fimPitch(p[1]), "int", img.bpp, "int", p[2], "int", img.h - p[5], "int", p[4], "int", img.h - p[3])
      Return
   }

   Return DllCall("qpvmain.dll\UndoAiderSwapPixelRegions", "UPtr", img.bits, "Int", img.w, "Int", img.h, "Int64", img.pitch, "UPtr", fimBits(undoB.level), "Int64", fimPitch(undoB.level), "int", img.bpp, "int", undoB.x, "int", img.h - undoB.y2, "int", undoB.x2, "int", img.h - undoB.y)
}

; === the strokes ===

dab(b, x, y, offX, offY) {
   Return DllCall("qpvmain.dll\PaintBrushLarge", "UPtr", img.bits, "int", img.w, "int", img.h, "int", img.pitch, "int", img.bpp, "int", b.typu, "double", x, "double", y, "int", b.size, "int", 60, "double", 30, "double", 20
      , "int", 0xFF2266AA, "int", 128, "int", b.blend, "double", offX, "double", offY, "UPtr", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", b.warp, "int", 0, "int", 0, "int", 0, "int", 0, "int", b.blur
      , "UPtr", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", b.over, "int", 0, "int", 0, "int", 0, "int", 0)
}

stroke(way, b, x1, y1, x2, y2, symmetry) {
   res := {}
   DllCall("qpvmain.dll\ResetBrushOpacityMap")
   t := qpc()
   strokeStart(way)
   res.start := qpc() - t
   res.slowest := 0
   res.sum := 0
   res.paint := 0
   stepu := max(2, b.size*0.25)
   dist := max(Abs(x2 - x1), Abs(y2 - y1))
   steps := Ceil(dist/stepu) + 1
   prevX := x1
   prevY := y1
   Loop, % steps
   {
      f := (steps>1) ? (A_Index - 1)/(steps - 1) : 0
      x := x1 + (x2 - x1)*f
      y := y1 + (y2 - y1)*f
      spots := (symmetry=1) ? [[x, y], [img.w - x, img.h - y], [x, img.h - y], [img.w - x, y]] : [[x, y]]
      For i, p in spots
      {
         offX := (b.typu=6) ? x - prevX : 0
         offY := (b.typu=6) ? y - prevY : 0
         pad := b.size//2 + Abs(b.warp) + 2
         t := qpc()
         If (way!="TODAY")
            saveTiles(way, p[1] - pad - Abs(offX), p[2] - pad - Abs(offY), p[1] + pad + Abs(offX), p[2] + pad + Abs(offY))
         t2 := qpc()
         res.slowest := max(res.slowest, t2 - t)
         res.sum += t2 - t
         dab(b, p[1], p[2], offX, offY)
         res.paint := max(res.paint, qpc() - t2)
      }
      prevX := x
      prevY := y
   }

   t := qpc()
   strokeEnd(way)
   res.end := qpc() - t
   res.ram := usedMemory()
   If (way!="TILES")
      freePieces()
   res.share := (undoB.x2 - undoB.x)*(undoB.y2 - undoB.y)/(img.w*img.h)*100
   Return res
}

compareBits(a, b) {
   size := img.pitch*img.h
   Return (DllCall("ntdll\RtlCompareMemory", "UPtr", a, "UPtr", b, "UPtr", size, "UPtr")=size) ? 1 : 0
}

; small images of random pixels: after undo every byte must be as before the stroke, after redo as painted
checkUndo() {
   ToolTip, Checking undo and redo...
   brushes := [{typu: 1, size: 300, blend: 0, warp: 0, blur: 0, over: 1}, {typu: 2, size: 301, blend: 0, warp: 0, blur: 0, over: 0}, {typu: 2, size: 77, blend: 8, warp: 0, blur: 0, over: 0}
      , {typu: 5, size: 200, blend: 0, warp: 0, blur: 25, over: 1}, {typu: 6, size: 150, blend: 0, warp: 15, blur: 0, over: 1}, {typu: 7, size: 200, blend: 0, warp: -20, blur: 0, over: 1}, {typu: 8, size: 200, blend: 0, warp: 20, blur: 0, over: 1}]
   lines := [[1500, 1000, 1500, 1000, 0], [200, 1700, 2600, 300, 0], [-40, -30, 900, 60, 0], [2900, 1200, 3040, 2030, 0], [500, 300, 700, 450, 1]]
   For w, way in ["TODAY", "A", "B", "TILES"]
   {
      good := 0
      total := 0
      idle := 0
      For i, bpp in [32, 24]
      {
         useImage(3001, 2003, bpp)
         size := img.pitch*img.h
         before := DllCall("GlobalAlloc", "UInt", 0, "UPtr", size, "UPtr")
         after := DllCall("GlobalAlloc", "UInt", 0, "UPtr", size, "UPtr")
         DllCall("advapi32\SystemFunction036", "UPtr", img.bits, "UInt", size)   ; RtlGenRandom
         For j, b in brushes
         {
            For k, l in lines
            {
               DllCall("RtlMoveMemory", "UPtr", before, "UPtr", img.bits, "UPtr", size)
               stroke(way, b, l[1], l[2], l[3], l[4], l[5])
               DllCall("RtlMoveMemory", "UPtr", after, "UPtr", img.bits, "UPtr", size)
               painted := !compareBits(before, after)
               swapLevel(way)
               undone := compareBits(img.bits, before)
               swapLevel(way)
               redone := compareBits(img.bits, after)
               total++
               If !painted
                  idle++
               If (undone && redone)
                  good++
            }
         }
         dropLevel()
         DllCall("GlobalFree", "UPtr", before, "UPtr")
         DllCall("GlobalFree", "UPtr", after, "UPtr")
         fimUnload(img.dib)
      }
      note(Format("Undo and redo, {:-5}", way) ": " good " of " total " strokes restored to the last byte" (idle ? " [" idle " painted nothing]" : ""))
   }
   note("")
}

timeStrokes(w, h) {
   If !useImage(w, h, 32)
   {
      note("Not enough memory for an image of " w "x" h ".")
      Return
   }

   ; every page of the image must be in memory
   y := 0
   While (y<h)
   {
      rows := min(256, h - y)
      DllCall("RtlFillMemory", "UPtr", img.bits + y*img.pitch, "UPtr", rows*img.pitch, "UChar", Mod(y//256*37, 251) + 1)
      y += 256
   }

   strokes := [["a click", 0.4, 0.4, 0.4, 0.4, 0, 300], ["a short stroke, zoomed in", 0.4, 0.4, 0.48, 0.42, 0, 300], ["across a third of the image", 0.3, 0.3, 0.62, 0.62, 0, 300]
      , ["from corner to corner", 0.01, 0.01, 0.99, 0.99, 0, 300], ["again, the other way", 0.01, 0.99, 0.99, 0.01, 0, 300], ["a click with both symmetries", 0.05, 0.05, 0.05, 0.05, 1, 300]
      , ["brush of 4000 px, a click", 0.6, 0.6, 0.6, 0.6, 0, 4000], ["brush of 4000 px, two thirds", 0.15, 0.2, 0.8, 0.85, 0, 4000], ["a click", 0.6, 0.6, 0.6, 0.6, 0, 300]]
   rounds := 3
   sums := {}
   base := usedMemory()
   For r, way in ["TODAY", "A", "B", "TILES"]
   {
      Loop, % rounds
      {
         ToolTip, % "Painting: " way ", round " A_Index " of " rounds
         For i, s in strokes
         {
            b := {typu: 1, size: s[7], blend: 0, warp: 0, blur: 0, over: 1}
            q := stroke(way, b, s[2]*w, s[3]*h, s[4]*w, s[5]*h, s[6])
            q.ram -= base
            For j, k in ["start", "slowest", "sum", "end", "paint"]
               sums[way, i, k] .= q[k] "|"
            t := qpc()
            swapLevel(way)
            sums[way, i, "undo"] .= (qpc() - t) "|"
            swapLevel(way)
            sums[way, i, "ram"] := q.ram
            sums[way, i, "share"] := q.share
         }
         dropLevel()
      }
   }

   note("Image of " w "x" h " = " Round(w*h/1000000) " MP, 32-bit, " Round(img.pitch*h/1048576) " MB. Brush of 300 px where no other size is given. Strokes made one after the other, median of " rounds " rounds, milliseconds.")
   note("start = the wait before the stroke; dab = the longest wait added to a single dab; dabs = all these waits together; end = the wait after the stroke; undo = one undo, without redrawing")
   note("MB = memory in use for the undo at the end of the stroke; brush = the longest time the brush itself needs for a dab, for comparison; box = the rectangle around the stroke, % of the image")
   note("")
   note(Format("{:-31}{:6} |{:-6}{:8}{:8}{:8}{:8}{:8}{:8}{:8}", "stroke", "box", " way", "start", "dab", "dabs", "end", "undo", "MB", "brush"))
   For i, s in strokes
   {
      For j, way in ["TODAY", "A", "B", "TILES"]
      {
         q := sums[way, i]
         note(Format("{:-31}{:6} | {:-6}{:7.1f}{:8.1f}{:8.1f}{:8.1f}{:8.1f}{:8}{:8.1f}", (j=1) ? s[1] : "", (j=1) ? Round(sums["A", i].share, 1) : "", way, median(q.start), median(q.slowest), median(q.sum), median(q.end), median(q.undo), Round(q.ram/1048576), median(q.paint)))
      }
   }
   fimUnload(img.dib)
}

; images up to 536 MP that were not moved to FreeImage: QPV copies the GDI+ bitmap twice after each stroke
timeRegularPath(w, h) {
   If (w*h*4*3.5>availableMemory() || w*h>536000000)
   {
      note("")
      note("REGULAR PATH: not timed, the image is too large for it or the free memory too small.")
      Return
   }

   ToolTip, Copying GDI+ bitmaps...
   hG := DllCall("LoadLibrary", "Str", "gdiplus", "UPtr")
   VarSetCapacity(si, 24, 0)
   NumPut(1, si, 0, "UInt")
   token := bmp := 0
   DllCall("gdiplus\GdiplusStartup", "UPtr*", token, "UPtr", &si, "UPtr", 0)
   DllCall("gdiplus\GdipCreateBitmapFromScan0", "Int", w, "Int", h, "Int", 0, "Int", 0xE200B, "UPtr", 0, "UPtr*", bmp)   ; PixelFormat32bppPARGB
   touchBitmap(bmp, w, h, 1)
   copies := ""
   nextDab := ""
   Loop, 3
   {
      copyA := copyB := 0
      t := qpc()
      DllCall("gdiplus\GdipCloneImage", "UPtr", bmp, "UPtr*", copyA)
      DllCall("gdiplus\GdipCloneImage", "UPtr", bmp, "UPtr*", copyB)
      copies .= (qpc() - t) "|"
      mb := Round(usedMemory()/1048576)
      t := qpc()
      touchBitmap(bmp, w, h, 0)
      nextDab .= (qpc() - t) "|"
      DllCall("gdiplus\GdipDisposeImage", "UPtr", copyA)
      DllCall("gdiplus\GdipDisposeImage", "UPtr", copyB)
   }
   note("")
   note("REGULAR PATH: the same image as a GDI+ bitmap, as QPV keeps images up to 536 MP that were not moved to FreeImage. Milliseconds.")
   note(Format("the two copies made after each stroke: {:.1f}; writing to the bitmap after that, in case the copies are made only then: {:.1f}; memory in use {} MB", median(copies), median(nextDab), mb))
   DllCall("gdiplus\GdipDisposeImage", "UPtr", bmp)
   DllCall("gdiplus\GdiplusShutdown", "UPtr", token)
}

; writes to the whole bitmap, or to 300 x 300 pixels of it
touchBitmap(bmp, w, h, all) {
   VarSetCapacity(r, 16, 0)
   VarSetCapacity(d, 32, 0)
   NumPut(all ? w : 300, r, 8, "Int")
   NumPut(all ? h : 300, r, 12, "Int")
   DllCall("gdiplus\GdipBitmapLockBits", "UPtr", bmp, "UPtr", &r, "UInt", 3, "Int", 0xE200B, "UPtr", &d)   ; ImageLockModeRead | ImageLockModeWrite
   bits := NumGet(d, 16, "UPtr")
   stride := NumGet(d, 8, "Int")
   Loop, % all ? h : 300
      DllCall("RtlFillMemory", "UPtr", bits + (A_Index - 1)*stride, "UPtr", (all ? w : 300)*4, "UChar", Mod(A_Index, 250) + 1)
   DllCall("gdiplus\GdipBitmapUnlockBits", "UPtr", bmp, "UPtr", &d)
}

; the whole image against what a window as large as the screen shows of it, at several zoom levels
timeViews(w, h) {
   If !useImage(w, h, 32)
      Return

   ToolTip, Copying the visible area...
   y := 0
   While (y<h)
   {
      rows := min(256, h - y)
      DllCall("RtlFillMemory", "UPtr", img.bits + y*img.pitch, "UPtr", rows*img.pitch, "UChar", Mod(y//256*37, 251) + 1)
      y += 256
   }

   reach := 180   ; a brush of 300 px and a margin
   note("")
   note("VIEW: the pause before a stroke, in a window of " A_ScreenWidth "x" A_ScreenHeight ", brush of 300 px, milliseconds. There is none during or after the stroke.")
   note("first = the first stroke after one that needed the whole image, whose memory has to be freed; next = the following ones, also after panning, away from the image's edges")
   note("When more than 30% of the image is visible, the whole image is copied, as today.")
   note("")
   note(Format("{:-18}{:16}{:7} |{:9}{:9}{:7}", "zoom", "area copied", "%", "first", "next", "MB"))
   For i, zoom in [4, 2, 1, 0.5, 0.25, 0.1, 0]
   {
      vW := zoom ? min(Round(A_ScreenWidth/zoom) + 2*reach, w) : w
      vH := zoom ? min(Round(A_ScreenHeight/zoom) + 2*reach, h) : h
      x := (w - vW)//2
      y := (h - vH)//2
      If (vW*vH>w*h*0.3)
      {
         vW := w
         vH := h
         x := y := 0
      }

      first := ""
      next := ""
      Loop, 3
      {
         level := (vW=w && vH=h) ? 0 : fimCopy(img.dib, 0, 0, w, h)
         t := qpc()
         fimUnload(level)
         level := fimCopy(img.dib, x, y, x + vW, y + vH)
         first .= (qpc() - t) "|"
         Loop, 3
         {
            pan := min(A_Index*20, x)
            t := qpc()
            fimPasteArea(level, img.dib, x - pan, y, x - pan + vW, y + vH, 0, 0)
            next .= (qpc() - t) "|"
         }
         fimUnload(level)
      }
      note(Format("{:-18}{:16}{:7.1f} |{:9.1f}{:9.1f}{:7}", zoom ? Round(zoom*100) "%" : "whole image shown", vW "x" vH, vW*vH*100/(w*h), median(first), median(next), Round(vW*vH*4/1048576)))
   }
   fimUnload(img.dib)
}

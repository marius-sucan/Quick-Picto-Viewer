; Timings of the building blocks behind reports/brush-speed-2026-12-24.md.
; Run it with AutoHotkey 1.1 [64-bit, Unicode] from this folder; it writes brush-bench-results.txt beside itself.
; The canvas takes the size of the primary screen; a layered window covers the screen for about two seconds.
; Arguments: 'quiet' = no message at the end; two numbers = canvas width and height.

#NoEnv
#SingleInstance Force
SetBatchLines, -1
ListLines, Off
Global outText := ""
Global rounds := 9
Global qpvDll := 0

canvasW := A_ScreenWidth
canvasH := A_ScreenHeight
quiet := 0
nums := []
For i, a in A_Args
{
   If (a="quiet")
      quiet := 1
   Else If RegExMatch(a, "^\d+$")
      nums.Push(a)
}

If (nums.Count()=2)
{
   canvasW := nums[1]
   canvasH := nums[2]
}

VarSetCapacity(si, 24, 0)
NumPut(1, si, 0, "UInt")
DllCall("LoadLibrary", "Str", "gdiplus")
DllCall("gdiplus\GdiplusStartup", "UPtr*", gdipToken, "UPtr", &si, "UPtr", 0)
repoDir := A_ScriptDir "\..\.."
DllCall("SetDllDirectory", "Str", repoDir)
qpvDll := DllCall("LoadLibrary", "Str", repoDir "\qpvmain.dll", "UPtr")
If qpvDll
   DllCall("qpvmain.dll\initWICnow", "UInt", 0, "Int", 0)

note("Brush: building blocks, " A_YYYY "-" A_MM "-" A_DD " " A_Hour ":" A_Min)
note("AutoHotkey " A_AhkVersion ", " (A_PtrSize=8 ? "64" : "32") "-bit, Windows " A_OSVersion ", canvas " canvasW "x" canvasH " = " Round(canvasW*canvasH/1000000, 2) " MP, " A_ScreenDPI " dpi, qpvmain.dll " (qpvDll ? "loaded" : "NOT loaded"))
note("Each line: median of " rounds " runs, in milliseconds.")
timeWindow(canvasW, canvasH)
timeCanvas(canvasW, canvasH)
timeImage(canvasW, canvasH)
timeDabs()
timeClocks()
FileDelete, % A_ScriptDir "\brush-bench-results.txt"
FileAppend, % outText, % A_ScriptDir "\brush-bench-results.txt", UTF-8
If !quiet
   MsgBox, 64, Brush bench, % "Done. Results:`n" A_ScriptDir "\brush-bench-results.txt"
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

report(label, times) {
   times := RTrim(times, "|")
   Sort, times, N D|
   t := StrSplit(times, "|")
   note(Format("{:9.3f}", t[t.Count()//2 + 1]) "  " label)
}

makeBitmap(w, h, fmt) {
   DllCall("gdiplus\GdipCreateBitmapFromScan0", "Int", w, "Int", h, "Int", 0, "Int", fmt, "UPtr", 0, "UPtr*", b)
   Return b
}

graphicsOf(b) {
   DllCall("gdiplus\GdipGetImageGraphicsContext", "UPtr", b, "UPtr*", g)
   DllCall("gdiplus\GdipSetInterpolationMode", "UPtr", g, "Int", 5)   ; InterpolationModeNearestNeighbor
   Return g
}

fillPicture(b, w, h) {
   g := graphicsOf(b)
   VarSetCapacity(r, 16, 0)
   NumPut(w, r, 8, "Float")
   NumPut(h, r, 12, "Float")
   DllCall("gdiplus\GdipCreateLineBrushFromRect", "UPtr", &r, "UInt", 0xFFE04020, "UInt", 0xFF2060E0, "Int", 2, "Int", 0, "UPtr*", br)   ; LinearGradientModeForwardDiagonal, WrapModeTile
   DllCall("gdiplus\GdipFillRectangle", "UPtr", g, "UPtr", br, "Float", 0, "Float", 0, "Float", w, "Float", h)
   DllCall("gdiplus\GdipDeleteBrush", "UPtr", br)
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", g)
}

draw(g, b, dx, dy, dw, dh, sx, sy, sw, sh) {
   Return DllCall("gdiplus\GdipDrawImageRectRect", "UPtr", g, "UPtr", b, "Float", dx, "Float", dy, "Float", dw, "Float", dh, "Float", sx, "Float", sy, "Float", sw, "Float", sh, "Int", 2, "UPtr", 0, "UPtr", 0, "UPtr", 0)   ; UnitPixel
}

makeCanvas(w, h, ByRef hdc, ByRef hbm, ByRef g) {
   VarSetCapacity(bi, 40, 0)
   NumPut(40, bi, 0, "UInt")
   NumPut(w, bi, 4, "Int")
   NumPut(h, bi, 8, "Int")
   NumPut(1, bi, 12, "UShort")
   NumPut(32, bi, 14, "UShort")
   hdc := DllCall("CreateCompatibleDC", "UPtr", 0, "UPtr")
   hbm := DllCall("CreateDIBSection", "UPtr", hdc, "UPtr", &bi, "UInt", 0, "UPtr*", bits, "UPtr", 0, "UInt", 0, "UPtr")
   DllCall("SelectObject", "UPtr", hdc, "UPtr", hbm, "UPtr")
   DllCall("gdiplus\GdipCreateFromHDC", "UPtr", hdc, "UPtr*", g)
   DllCall("gdiplus\GdipSetInterpolationMode", "UPtr", g, "Int", 5)   ; InterpolationModeNearestNeighbor
   DllCall("gdiplus\GdipSetPixelOffsetMode", "UPtr", g, "Int", 2)   ; PixelOffsetModeHighQuality
}

lockBits(b, x, y, w, h, ByRef data, ByRef scan, ByRef stride) {
   VarSetCapacity(rc, 16, 0)
   NumPut(x, rc, 0, "Int")
   NumPut(y, rc, 4, "Int")
   NumPut(w, rc, 8, "Int")
   NumPut(h, rc, 12, "Int")
   VarSetCapacity(data, 32, 0)
   e := DllCall("gdiplus\GdipBitmapLockBits", "UPtr", b, "UPtr", &rc, "UInt", 3, "Int", 0x26200A, "UPtr", &data)   ; ImageLockModeRead | ImageLockModeWrite, PixelFormat32bppARGB
   stride := NumGet(data, 8, "Int")
   scan := NumGet(data, 16, "UPtr")
   Return e
}

push(hWin, hdc, W, H, x, y, rw, rh) {
; the whole layer when rw is 0, otherwise that part of it as a dirty rectangle
   VarSetCapacity(pt, 8, 0)
   VarSetCapacity(sz, 8, 0)
   NumPut(W, sz, 0, "Int")
   NumPut(H, sz, 4, "Int")
   VarSetCapacity(bf, 4, 0)
   NumPut(0x01FF0000, bf, 0, "UInt")   ; BLENDFUNCTION: AC_SRC_OVER, 0, SourceConstantAlpha 255, AC_SRC_ALPHA
   If !rw
      Return DllCall("UpdateLayeredWindow", "UPtr", hWin, "UPtr", 0, "UPtr", &pt, "UPtr", &sz, "UPtr", hdc, "UPtr", &pt, "UInt", 0, "UPtr", &bf, "UInt", 2)   ; ULW_ALPHA
   VarSetCapacity(rc, 16, 0)
   NumPut(x, rc, 0, "Int")
   NumPut(y, rc, 4, "Int")
   NumPut(x + rw, rc, 8, "Int")
   NumPut(y + rh, rc, 12, "Int")
   p := A_PtrSize
   cb := (p=8) ? 80 : 40
   VarSetCapacity(info, cb, 0)   ; UPDATELAYEREDWINDOWINFO
   NumPut(cb, info, 0, "UInt")
   NumPut(&pt, info, p*2, "UPtr")
   NumPut(&sz, info, p*3, "UPtr")
   NumPut(hdc, info, p*4, "UPtr")
   NumPut(&pt, info, p*5, "UPtr")
   NumPut(&bf, info, p*7, "UPtr")
   NumPut(2, info, p*8, "UInt")   ; ULW_ALPHA
   NumPut(&rc, info, p*9, "UPtr")
   Return DllCall("UpdateLayeredWindowIndirect", "UPtr", hWin, "UPtr", &info)
}

timeWindow(W, H) {
   makeCanvas(W, H, hdc, hbm, G)
   DllCall("gdiplus\GdipGraphicsClear", "UPtr", G, "UInt", 0x60406080)
   Loop, 3
   {
      Gui, bench%A_Index%: -Caption +E0x80000 +E0x20 +ToolWindow +AlwaysOnTop +HwndhWin%A_Index%   ; WS_EX_LAYERED, WS_EX_TRANSPARENT
      Gui, bench%A_Index%: Show, NA x0 y0 w%W% h%H%
      push(hWin%A_Index%, hdc, W, H, 0, 0, 0, 0)
   }
   Sleep, 100
   note("")
   note("A. Handing a layer to its window; three layers cover the screen. The call's own time; the compositor works after it")
   For i, v in [[0, "the whole layer [UpdateLayeredWindow]"], [320, "320x320 of it as a dirty rectangle [UpdateLayeredWindowIndirect]"], [Min(H, 1000), "a square of up to 1000 px of it as a dirty rectangle"]]
   {
      times := ""
      Loop, % rounds
      {
         t := qpc()
         r := push(hWin1, hdc, W, H, 40, 0, v[1], v[1])
         times .= (qpc() - t) "|"
         Sleep, 20
      }
      report(v[2] (r ? "" : "  [FAILED, error " A_LastError "]"), times)
   }
   times := ""
   Loop, % rounds
   {
      t := qpc()
      Loop, 3
         push(hWin%A_Index%, hdc, W, H, 0, 0, 0, 0)
      times .= (qpc() - t) "|"
      Sleep, 20
   }
   report("three whole layers one after the other, as a brush step does", times)
   times := ""
   Loop, % rounds
   {
      t := qpc()
      push(hWin1, hdc, W, H, 0, 0, 0, 0)
      DllCall("dwmapi\DwmFlush")
      times .= (qpc() - t) "|"
   }
   report("one whole layer and the wait for the compositor's next frame [DwmFlush]", times)
   Loop, 3
      Gui, bench%A_Index%: Destroy
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", G)
   DllCall("DeleteDC", "UPtr", hdc)
   DllCall("DeleteObject", "UPtr", hbm)
}

timeCanvas(W, H) {
   makeCanvas(W, H, hdc, hbm, G)
   src := makeBitmap(W, H, 0xE200B)   ; PixelFormat32bppPARGB
   fillPicture(src, W, H)
   note("")
   note("B. The canvas of the viewport, " W "x" H)
   For i, side in [0, 320]
   {
      cw := side ? side : W
      ch := side ? side : H
      DllCall("gdiplus\GdipSetClipRectI", "UPtr", G, "Int", 0, "Int", 0, "Int", cw, "Int", ch, "Int", 0)   ; CombineModeReplace
      times := ""
      times2 := ""
      Loop, % rounds
      {
         t := qpc()
         DllCall("gdiplus\GdipGraphicsClear", "UPtr", G, "UInt", 0)
         t2 := qpc()
         draw(G, src, 0, 0, W, H, 0, 0, W, H)
         times .= (t2 - t) "|"
         times2 .= (qpc() - t2) "|"
      }
      label := side ? "clipped to " side "x" side : "whole"
      report("clear, " label " [GdipGraphicsClear]", times)
      report("1:1 draw of the picture, " label, times2)
   }
   times := ""
   Loop, % rounds
   {
      t := qpc()
      DllCall("gdiplus\GdipCreateBitmapFromHBITMAP", "UPtr", hbm, "UPtr", 0, "UPtr*", b)
      times .= (qpc() - t) "|"
      DllCall("gdiplus\GdipDisposeImage", "UPtr", b)
   }
   report("copy of the canvas into a new bitmap [GdipCreateBitmapFromHBITMAP]", times)
   DllCall("gdiplus\GdipDisposeImage", "UPtr", src)
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", G)
   DllCall("DeleteDC", "UPtr", hdc)
   DllCall("DeleteObject", "UPtr", hbm)
}

timeImage(W, H) {
   iw := 6000
   ih := 4000
   note("")
   note("C. A normal image of " iw "x" ih ", as the brush meets it [32-bit ARGB]")
   img := makeBitmap(iw, ih, 0x26200A)   ; PixelFormat32bppARGB
   fillPicture(img, iw, ih)
   box := makeBitmap(300, 200, 0x26200A)
   g := graphicsOf(box)
   times := ""
   Loop, % rounds
   {
      t := qpc()
      draw(g, img, 0, 0, 300, 200, 0, 0, iw, ih)
      times .= (qpc() - t) "|"
   }
   report("the navigation box: the whole image drawn into 300x200 [GDI+, nearest]", times)
   If qpvDll
   {
      times := ""
      Loop, % rounds
      {
         t := qpc()
         b := DllCall("qpvmain.dll\openCVresizeGdipBitmap", "UPtr", img, "Int", 0, "Int", 0, "Int", iw, "Int", ih, "Int", 300, "Int", 200, "Int", 6, "UPtr")   ; cv::INTER_NEAREST_EXACT
         times .= (qpc() - t) "|"
         DllCall("gdiplus\GdipDisposeImage", "UPtr", b)
      }
      report("the same by OpenCV [openCVresizeGdipBitmap, nearest]" (b ? "" : "  [FAILED]"), times)
      times := ""
      Loop, % rounds
      {
         t := qpc()
         b := DllCall("qpvmain.dll\openCVresizeGdipBitmap", "UPtr", img, "Int", 0, "Int", 0, "Int", iw, "Int", ih, "Int", W, "Int", H, "Int", 6, "UPtr")
         times .= (qpc() - t) "|"
         DllCall("gdiplus\GdipDisposeImage", "UPtr", b)
      }
      report("the picture of the viewport: the whole image resized to " W "x" H " by OpenCV, nearest" (b ? "" : "  [FAILED]"), times)
   }
   times := ""
   Loop, 3
   {
      t := qpc()
      DllCall("gdiplus\GdipCloneImage", "UPtr", img, "UPtr*", b)
      times .= (qpc() - t) "|"
      DllCall("gdiplus\GdipDisposeImage", "UPtr", b)
   }
   report("copy of the whole image [the end of a stroke makes two], 3 runs", times)
   For j, side in [54, 304, 994]
   {
      times := ""
      Loop, % rounds
      {
         t := qpc()
         e := lockBits(img, 700, 700, side, side, d, scan, stride)
         If !e
            DllCall("gdiplus\GdipBitmapUnlockBits", "UPtr", img, "UPtr", &d)
         times .= (qpc() - t) "|"
      }
      report("lock and unlock of " side "x" side (e ? "  [FAILED, error " e "]" : ""), times)
   }
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", g)
   DllCall("gdiplus\GdipDisposeImage", "UPtr", box)
   DllCall("gdiplus\GdipDisposeImage", "UPtr", img)
}

dab(pBits, w, h, pitch, typu, x, y, size, soft, opacity, blend, light, gamma, blur, over) {
   Return DllCall("qpvmain.dll\PaintBrushLarge", "UPtr", pBits, "int", w, "int", h, "int", pitch, "int", 32, "int", typu, "double", x, "double", y, "int", size, "int", soft, "double", 0, "double", 0
      , "int", 0xFF2266AA, "int", opacity, "int", blend, "double", 0, "double", 0, "UPtr", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", light, "int", gamma, "int", blur
      , "UPtr", 0, "int", 0, "int", 0, "int", 0, "int", 0, "int", over, "int", 0, "int", 0, "int", 0, "int", 0)
}

timeDabs() {
   If !qpvDll
   {
      note("")
      note("D. Skipped: qpvmain.dll was not found in " A_ScriptDir "\..\..")
      Return
   }
   w := 5000
   h := 3000
   pitch := w*4
   VarSetCapacity(pix, pitch*h, 0)
   DllCall("RtlFillMemory", "UPtr", &pix, "UPtr", pitch*h, "UChar", 200)
   note("")
   note("D. PaintBrushLarge() of the DLL, per dab, along a stroke of 8 dabs in memory, without any lock")
   note("   'after a pause' = 15 ms without any call before each dab, as between two steps")
   For i, v in [[1, 0, 128, 0, 0, 0, 0, 1, "solid, airbrush on, opacity 128"], [2, 60, 255, 0, 0, 0, 0, 0, "soft 60, airbrush off"], [2, 60, 255, 8, 0, 0, 0, 0, "soft 60, airbrush off, Hard light [8]: keeps the original pixels"], [5, 60, 255, 0, 30, 20, 0, 0, "effects, light 30 and contrast 20"], [5, 60, 255, 0, 0, 0, 25, 0, "effects, blur 25"]]
   {
      For j, size in [20, 50, 300, 990]
      {
         times := ""
         times2 := ""
         For k, pause in [0, 15]
         {
            If (pause && size>50)
               Continue
            Loop, % rounds
            {
               DllCall("qpvmain.dll\ResetBrushOpacityMap")
               x := 1000
               y := 1000
               sum := 0
               Loop, 8
               {
                  x += size*0.2 + 1
                  y += size*0.1
                  If pause
                     Sleep, % pause
                  t := qpc()
                  r := dab(&pix, w, h, pitch, v[1], x, y, size, v[2], v[3], v[4], v[5], v[6], v[7], v[8])
                  sum += qpc() - t
               }
               If pause
                  times2 .= sum/8 "|"
               Else
                  times .= sum/8 "|"
            }
         }
         report(v[9] ", " size " px" (r ? "" : "  [FAILED]"), times)
         If times2
            report("   the same after a pause", times2)
      }
   }
   DllCall("qpvmain.dll\ResetBrushOpacityMap")
}

timeClocks() {
   note("")
   note("E. Clocks of the paint loops")
   For i, ms in [1, 2, 15]
   {
      times := ""
      Loop, 30
      {
         t := qpc()
         Sleep, % ms
         times .= (qpc() - t) "|"
      }
      report("Sleep, " ms, times)
   }
   For i, delay in [5, 15]
   {
      z := A_TickCount
      t := qpc()
      n := 0
      While (qpc() - t<1000)
      {
         If (A_TickCount - z>delay)
         {
            z := A_TickCount
            n++
         }
      }
      report("steps a second that 'A_TickCount - last > " delay "' allows when a step costs nothing", n)
   }
}

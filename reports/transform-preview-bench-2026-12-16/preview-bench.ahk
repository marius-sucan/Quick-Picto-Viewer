; Timings of the building blocks behind reports/transform-preview-speed-2026-12-16.md.
; Run it with AutoHotkey 1.1 [64-bit, Unicode] from this folder; it writes preview-bench-results.txt beside itself.
; The canvas takes the size of the primary screen; a layered window covers the screen for about a second.
; Arguments: 'quiet' = no message at the end; two numbers = canvas width and height.

#NoEnv
#SingleInstance Force
SetBatchLines, -1
ListLines, Off
Global outText := ""
Global rounds := 7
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

note("Transform / paste in place preview: building blocks, " A_YYYY "-" A_MM "-" A_DD " " A_Hour ":" A_Min)
note("AutoHotkey " A_AhkVersion ", " (A_PtrSize=8 ? "64" : "32") "-bit, Windows " A_OSVersion ", canvas " canvasW "x" canvasH " = " Round(canvasW*canvasH/1000000, 2) " MP, qpvmain.dll " (qpvDll ? "loaded" : "NOT loaded"))
note("Each line: median of " rounds " runs, in milliseconds.")
runAll(canvasW, canvasH)
FileDelete, % A_ScriptDir "\preview-bench-results.txt"
FileAppend, % outText, % A_ScriptDir "\preview-bench-results.txt", UTF-8
If !quiet
   MsgBox, 64, Preview bench, % "Done. Results:`n" A_ScriptDir "\preview-bench-results.txt"
ExitApp

note(t) {
   outText .= t "`r`n"
}

qpc() {
   Static f := 0
   If !f
      DllCall("QueryPerformanceFrequency", "Int64*", f)
   DllCall("QueryPerformanceCounter", "Int64*", c)
   Return c * 1000 / f
}

report(label, times) {
   Sort, times, N D|
   t := StrSplit(times, "|")
   note(Format("{:8.2f}", t[t.Count()//2 + 1]) "  " label)
}

makeBitmap(w, h, fmt) {
   DllCall("gdiplus\GdipCreateBitmapFromScan0", "Int", w, "Int", h, "Int", 0, "Int", fmt, "UPtr", 0, "UPtr*", b)
   Return b
}

graphicsOf(b) {
   DllCall("gdiplus\GdipGetImageGraphicsContext", "UPtr", b, "UPtr*", g)
   Return g
}

setModes(g, ipol, compMode:=0) {
   DllCall("gdiplus\GdipSetInterpolationMode", "UPtr", g, "Int", ipol)
   DllCall("gdiplus\GdipSetPixelOffsetMode", "UPtr", g, "Int", 2)   ; PixelOffsetModeHighQuality
   DllCall("gdiplus\GdipSetCompositingMode", "UPtr", g, "Int", compMode)   ; 0 = CompositingModeSourceOver, 1 = CompositingModeSourceCopy
}

opacityAttr(opacity) {
   VarSetCapacity(m, 100, 0)
   Loop, 5
      NumPut((A_Index=4) ? opacity : 1.0, m, (A_Index - 1)*24, "Float")
   DllCall("gdiplus\GdipCreateImageAttributes", "UPtr*", attr)
   DllCall("gdiplus\GdipSetImageAttributesColorMatrix", "UPtr", attr, "Int", 1, "Int", 1, "UPtr", &m, "UPtr", 0, "Int", 0)   ; ColorAdjustTypeBitmap
   Return attr
}

draw(g, b, dx, dy, dw, dh, sx, sy, sw, sh, attr:=0) {
   Return DllCall("gdiplus\GdipDrawImageRectRect", "UPtr", g, "UPtr", b, "Float", dx, "Float", dy, "Float", dw, "Float", dh, "Float", sx, "Float", sy, "Float", sw, "Float", sh, "Int", 2, "UPtr", attr, "UPtr", 0, "UPtr", 0)   ; UnitPixel
}

clearLayer(g) {
   DllCall("gdiplus\GdipGraphicsClear", "UPtr", g, "UInt", 0)
}

; a picture with opaque, half-transparent and empty areas
makeStamp(w, h) {
   b := makeBitmap(w, h, 0x26200A)   ; PixelFormat32bppARGB
   g := graphicsOf(b)
   VarSetCapacity(r, 16, 0)
   NumPut(w, r, 8, "Float")
   NumPut(h, r, 12, "Float")
   DllCall("gdiplus\GdipCreateLineBrushFromRect", "UPtr", &r, "UInt", 0xFFE04020, "UInt", 0xFF2060E0, "Int", 2, "Int", 0, "UPtr*", br)   ; LinearGradientModeForwardDiagonal, WrapModeTile
   DllCall("gdiplus\GdipFillRectangle", "UPtr", g, "UPtr", br, "Float", 0, "Float", 0, "Float", w, "Float", h)
   DllCall("gdiplus\GdipDeleteBrush", "UPtr", br)
   DllCall("gdiplus\GdipSetCompositingMode", "UPtr", g, "Int", 1)   ; CompositingModeSourceCopy
   DllCall("gdiplus\GdipCreateSolidFill", "UInt", 0x8030C060, "UPtr*", br)
   DllCall("gdiplus\GdipFillEllipse", "UPtr", g, "UPtr", br, "Float", w*0.1, "Float", h*0.1, "Float", w*0.5, "Float", h*0.5)
   DllCall("gdiplus\GdipDeleteBrush", "UPtr", br)
   DllCall("gdiplus\GdipCreateSolidFill", "UInt", 0x00000000, "UPtr*", br)
   DllCall("gdiplus\GdipFillEllipse", "UPtr", g, "UPtr", br, "Float", w*0.55, "Float", h*0.45, "Float", w*0.3, "Float", h*0.4)
   DllCall("gdiplus\GdipDeleteBrush", "UPtr", br)
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", g)
   Return b
}

cloneAs(b, x, y, w, h, fmt) {
   DllCall("gdiplus\GdipCloneBitmapArea", "Float", x, "Float", y, "Float", w, "Float", h, "Int", fmt, "UPtr", b, "UPtr*", o)
   Return o
}

lockBits(b, w, h, mode, ByRef data, ByRef scan, ByRef stride) {
   VarSetCapacity(rc, 16, 0)
   NumPut(w, rc, 8, "Int")
   NumPut(h, rc, 12, "Int")
   VarSetCapacity(data, 32, 0)
   e := DllCall("gdiplus\GdipBitmapLockBits", "UPtr", b, "UPtr", &rc, "UInt", mode, "Int", 0x26200A, "UPtr", &data)   ; PixelFormat32bppARGB
   stride := NumGet(data, 8, "Int")
   scan := NumGet(data, 16, "UPtr")
   Return e
}

runAll(W, H) {
   stamp := makeStamp(W, H)
   stampP := cloneAs(stamp, 0, 0, W, H, 0xE200B)   ; PixelFormat32bppPARGB
   VarSetCapacity(bi, 40, 0)
   NumPut(40, bi, 0, "UInt")
   NumPut(W, bi, 4, "Int")
   NumPut(H, bi, 8, "Int")
   NumPut(1, bi, 12, "UShort")
   NumPut(32, bi, 14, "UShort")
   hdc := DllCall("CreateCompatibleDC", "UPtr", 0, "UPtr")
   hbm := DllCall("CreateDIBSection", "UPtr", hdc, "UPtr", &bi, "UInt", 0, "UPtr*", bits, "UPtr", 0, "UInt", 0, "UPtr")
   obm := DllCall("SelectObject", "UPtr", hdc, "UPtr", hbm, "UPtr")
   DllCall("gdiplus\GdipCreateFromHDC", "UPtr", hdc, "UPtr*", G)
   DllCall("gdiplus\GdipSetSmoothingMode", "UPtr", G, "Int", 4)   ; SmoothingModeAntiAlias
   DllCall("gdiplus\GdipSetClipRectI", "UPtr", G, "Int", 0, "Int", 0, "Int", W, "Int", H, "Int", 0)   ; CombineModeReplace
   half := opacityAttr(0.5)

   note("")
   note("A. Fixed costs of a frame")
   times := ""
   Loop, % rounds
   {
      t := qpc()
      DllCall("gdiplus\GdipCloneImage", "UPtr", stamp, "UPtr*", c)
      times .= (qpc() - t) "|"
      DllCall("gdiplus\GdipDisposeImage", "UPtr", c)
   }
   report("copy of a canvas-sized bitmap [GdipCloneImage]", RTrim(times, "|"))
   times := ""
   Loop, % rounds
   {
      t := qpc()
      clearLayer(G)
      times .= (qpc() - t) "|"
   }
   report("clearing the layer [GdipGraphicsClear]", RTrim(times, "|"))

   note("")
   note("B. One draw of the object on the layer, GDI+. 'whole' = the destination is the whole object, GDI+ clips it;")
   note("   'visible' = only the visible part is asked for, through the source rectangle")
   For i, z in [1.03, 4, 16]
   {
      dw := W*z
      dh := H*z
      dx := -(dw - W)/2
      dy := -(dh - H)/2
      sw := W/z
      sh := H/z
      sx := (W - sw)/2
      sy := (H - sh)/2
      For j, v in [[5, stamp, 0, 0, 0, "nearest, ARGB source, whole"], [6, stamp, 0, 0, 0, "HQ bilinear, ARGB source, whole"], [6, stampP, 0, 0, 0, "HQ bilinear, PARGB source, whole"], [6, stamp, 1, 0, 0, "HQ bilinear, ARGB source, visible"], [5, stamp, 1, 0, 0, "nearest, ARGB source, visible"], [5, stampP, 1, 0, 0, "nearest, PARGB source, visible"], [6, stamp, 0, half, 0, "HQ bilinear, ARGB source, whole, 50% opacity [colour matrix]"], [6, stamp, 1, half, 0, "HQ bilinear, ARGB source, visible, 50% opacity [colour matrix]"], [6, stamp, 0, 0, 1, "HQ bilinear, ARGB source, whole, source copy"], [7, stamp, 1, 0, 0, "HQ bicubic, ARGB source, visible"]]
      {
         setModes(G, v[1], v[5])
         times := ""
         Loop, % rounds
         {
            clearLayer(G)
            t := qpc()
            If (v[3]=1)
               e := draw(G, v[2], 0, 0, W, H, sx, sy, sw, sh, v[4])
            Else
               e := draw(G, v[2], dx, dy, dw, dh, 0, 0, W, H, v[4])
            times .= (qpc() - t) "|"
         }
         report("zoom x" z ": " v[6] (e ? "  [GDI+ error " e "]" : ""), RTrim(times, "|"))
      }
   }

   setModes(G, 6)
   note("")
   note("C. A turn of 17 degrees")
   bw := Ceil(W*Cos(0.2967) + H*Sin(0.2967))
   bh := Ceil(W*Sin(0.2967) + H*Cos(0.2967))
   times := ""
   Loop, % rounds
   {
      clearLayer(G)
      t := qpc()
      rb := makeBitmap(bw, bh, 0x26200A)   ; PixelFormat32bppARGB
      rg := graphicsOf(rb)
      DllCall("gdiplus\GdipSetInterpolationMode", "UPtr", rg, "Int", 3)   ; InterpolationModeBilinear
      DllCall("gdiplus\GdipTranslateWorldTransform", "UPtr", rg, "Float", bw/2, "Float", bh/2, "Int", 0)
      DllCall("gdiplus\GdipRotateWorldTransform", "UPtr", rg, "Float", 17, "Int", 0)
      draw(rg, stamp, -W/2, -H/2, W, H, 0, 0, W, H)
      DllCall("gdiplus\GdipDeleteGraphics", "UPtr", rg)
      draw(G, rb, -(bw*1.03 - W)/2, -(bh*1.03 - H)/2, bw*1.03, bh*1.03, 0, 0, bw, bh)
      times .= (qpc() - t) "|"
      DllCall("gdiplus\GdipDisposeImage", "UPtr", rb)
   }
   report("as today: turned into a new bitmap, then drawn scaled on the layer [two passes]", RTrim(times, "|"))
   For j, ipol in [6, 5]
   {
      setModes(G, ipol)
      times := ""
      Loop, % rounds
      {
         clearLayer(G)
         t := qpc()
         DllCall("gdiplus\GdipTranslateWorldTransform", "UPtr", G, "Float", W/2, "Float", H/2, "Int", 0)
         DllCall("gdiplus\GdipRotateWorldTransform", "UPtr", G, "Float", 17, "Int", 0)
         draw(G, stamp, -W*1.03/2, -H*1.03/2, W*1.03, H*1.03, 0, 0, W, H)
         DllCall("gdiplus\GdipResetWorldTransform", "UPtr", G)
         times .= (qpc() - t) "|"
      }
      report("one draw on the layer through a world transform, " ((ipol=6) ? "HQ bilinear" : "nearest"), RTrim(times, "|"))
   }

   setModes(G, 5)
   If qpvDll
   {
      note("")
      note("D. The visible part resized by OpenCV [openCVresizeGdipBitmap], then drawn 1:1; zoom x4")
      sw := Round(W/4)
      sh := Round(H/4)
      sx := (W - sw)//2
      sy := (H - sh)//2
      For j, q in [[6, "nearest on pixel centres"], [1, "linear"], [2, "cubic"]]
      {
         times := ""
         times2 := ""
         times3 := ""
         Loop, % rounds
         {
            clearLayer(G)
            t := qpc()
            rb := DllCall("qpvmain.dll\openCVresizeGdipBitmap", "UPtr", stamp, "Int", sx, "Int", sy, "Int", sw, "Int", sh, "Int", W, "Int", H, "Int", q[1], "UPtr")
            t2 := qpc()
            draw(G, rb, 0, 0, W, H, 0, 0, W, H)
            t3 := qpc()
            draw(G, rb, 0, 0, W, H, 0, 0, W, H, half)
            times .= (t2 - t) "|"
            times2 .= (t3 - t2) "|"
            times3 .= (qpc() - t3) "|"
            DllCall("gdiplus\GdipDisposeImage", "UPtr", rb)
         }
         report("resize, " q[2] (rb ? "" : "  [FAILED]"), RTrim(times, "|"))
         report("   its 1:1 draw on the layer", RTrim(times2, "|"))
         report("   its 1:1 draw at 50% opacity [colour matrix]", RTrim(times3, "|"))
      }

      note("")
      note("E. Blend mode: the backdrop's copy plus one pass of BlendBitmaps ['Multiply']")
      For j, k in [[1, "the visible part only"], [2, "the whole object at zoom x2, as the forced preview does"], [4, "the whole object at zoom x4"]]
      {
         kw := W*k[1]
         kh := H*k[1]
         big := (k[1]=1) ? stamp : (kw*kh>100000000) ? 0 : makeBitmap(kw, kh, 0x26200A)   ; PixelFormat32bppARGB
         If !big
         {
            note("          " k[2] ": skipped, " Round(kw*kh/1000000) " MP")
            Continue
         }

         If (k[1]!=1)
         {
            bg := graphicsOf(big)
            setModes(bg, 5, 1)
            draw(bg, stamp, 0, 0, kw, kh, 0, 0, W, H)
            DllCall("gdiplus\GdipDeleteGraphics", "UPtr", bg)
         }

         times := ""
         times2 := ""
         Loop, % rounds
         {
            t := qpc()
            bg := cloneAs(big, 0, 0, kw, kh, 0x26200A)   ; PixelFormat32bppARGB
            t2 := qpc()
            e1 := lockBits(bg, kw, kh, 3, d1, s1, st1)   ; ImageLockModeRead | ImageLockModeWrite
            e2 := lockBits(big, kw, kh, 1, d2, s2, st2)   ; ImageLockModeRead
            If (!e1 && !e2)
               DllCall("qpvmain.dll\BlendBitmaps", "UPtr", s1, "UPtr", s2, "Int", kw, "Int", kh, "Int", st1, "Int", 32, "Int", 2, "Int", 0, "Int", 0, "Int", 0, "Int", 0)
            If !e1
               DllCall("gdiplus\GdipBitmapUnlockBits", "UPtr", bg, "UPtr", &d1)
            If !e2
               DllCall("gdiplus\GdipBitmapUnlockBits", "UPtr", big, "UPtr", &d2)
            times .= (t2 - t) "|"
            times2 .= (qpc() - t2) "|"
            DllCall("gdiplus\GdipDisposeImage", "UPtr", bg)
         }
         report(k[2] ", " Round(kw*kh/1000000, 1) " MP: copy", RTrim(times, "|"))
         report("   blend pass" ((e1 || e2) ? "  [lock FAILED]" : ""), RTrim(times2, "|"))
         If (k[1]!=1)
            DllCall("gdiplus\GdipDisposeImage", "UPtr", big)
      }
   } Else
      note("D, E: skipped, qpvmain.dll was not found in " A_ScriptDir "\..\..")

   note("")
   note("F. Pushing the layer to its window [UpdateLayeredWindow]; the time is the call's own, the compositor works after it")
   clearLayer(G)
   setModes(G, 5)
   draw(G, stampP, 0, 0, W, H, 0, 0, W, H)
   Gui, benchWin: -Caption +E0x80000 +E0x20 +ToolWindow +AlwaysOnTop +HwndhWin   ; WS_EX_LAYERED, WS_EX_TRANSPARENT
   Gui, benchWin: Show, NA x0 y0 w%W% h%H%
   VarSetCapacity(pt, 8, 0)
   VarSetCapacity(sz, 8, 0)
   NumPut(W, sz, 0, "Int")
   NumPut(H, sz, 4, "Int")
   VarSetCapacity(bf, 4, 0)
   NumPut(0x01FF0000, bf, 0, "UInt")   ; BLENDFUNCTION: AC_SRC_OVER, 0, SourceConstantAlpha 255, AC_SRC_ALPHA
   times := ""
   Loop, % rounds
   {
      t := qpc()
      r := DllCall("UpdateLayeredWindow", "UPtr", hWin, "UPtr", 0, "UPtr", &pt, "UPtr", &sz, "UPtr", hdc, "UPtr", &pt, "UInt", 0, "UPtr", &bf, "UInt", 2)   ; ULW_ALPHA
      times .= (qpc() - t) "|"
      Sleep, 30
   }
   report("the whole layer" (r ? "" : "  [FAILED]"), RTrim(times, "|"))
   VarSetCapacity(rc, 16, 0)
   NumPut(W//4, rc, 0, "Int")
   NumPut(H//4, rc, 4, "Int")
   NumPut(W*3//4, rc, 8, "Int")
   NumPut(H*3//4, rc, 12, "Int")
   cb := (A_PtrSize=8) ? 80 : 40
   VarSetCapacity(info, cb, 0)   ; UPDATELAYEREDWINDOWINFO
   NumPut(cb, info, 0, "UInt")
   If (A_PtrSize=8)
   {
      NumPut(&pt, info, 16, "UPtr")
      NumPut(&sz, info, 24, "UPtr")
      NumPut(hdc, info, 32, "UPtr")
      NumPut(&pt, info, 40, "UPtr")
      NumPut(&bf, info, 56, "UPtr")
      NumPut(2, info, 64, "UInt")   ; ULW_ALPHA
      NumPut(&rc, info, 72, "UPtr")
   } Else
   {
      NumPut(&pt, info, 8, "UPtr")
      NumPut(&sz, info, 12, "UPtr")
      NumPut(hdc, info, 16, "UPtr")
      NumPut(&pt, info, 20, "UPtr")
      NumPut(&bf, info, 28, "UPtr")
      NumPut(2, info, 32, "UInt")   ; ULW_ALPHA
      NumPut(&rc, info, 36, "UPtr")
   }
   times := ""
   Loop, % rounds
   {
      t := qpc()
      r := DllCall("UpdateLayeredWindowIndirect", "UPtr", hWin, "UPtr", &info)
      times .= (qpc() - t) "|"
      Sleep, 30
   }
   report("a quarter of it, as a dirty rectangle [UpdateLayeredWindowIndirect]" (r ? "" : "  [FAILED, error " A_LastError "]"), RTrim(times, "|"))
   Gui, benchWin: Destroy

   note("")
   note("G. Plain GDI on the layer, from a premultiplied bitmap kept at its size on screen")
   hdc2 := DllCall("CreateCompatibleDC", "UPtr", 0, "UPtr")
   hbm2 := DllCall("CreateDIBSection", "UPtr", hdc2, "UPtr", &bi, "UInt", 0, "UPtr*", bits2, "UPtr", 0, "UInt", 0, "UPtr")
   obm2 := DllCall("SelectObject", "UPtr", hdc2, "UPtr", hbm2, "UPtr")
   DllCall("gdiplus\GdipCreateFromHDC", "UPtr", hdc2, "UPtr*", G2)
   setModes(G2, 5, 1)
   draw(G2, stampP, 0, 0, W, H, 0, 0, W, H)
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", G2)
   For j, a in [255, 128]
   {
      times := ""
      Loop, % rounds
      {
         clearLayer(G)
         t := qpc()
         r := DllCall("msimg32\AlphaBlend", "UPtr", hdc, "Int", 0, "Int", 0, "Int", W, "Int", H, "UPtr", hdc2, "Int", 0, "Int", 0, "Int", W, "Int", H, "UInt", 0x01000000 | (a<<16))   ; AC_SRC_ALPHA, SourceConstantAlpha
         times .= (qpc() - t) "|"
      }
      report("AlphaBlend 1:1, opacity " Round(a/2.55) "%" (r ? "" : "  [FAILED]"), RTrim(times, "|"))
   }
   times := ""
   Loop, % rounds
   {
      t := qpc()
      DllCall("BitBlt", "UPtr", hdc, "Int", 0, "Int", 0, "Int", W, "Int", H, "UPtr", hdc2, "Int", 0, "Int", 0, "UInt", 0x00CC0020)   ; SRCCOPY
      times .= (qpc() - t) "|"
   }
   report("BitBlt 1:1 [a plain copy, for scale]", RTrim(times, "|"))

   note("")
   note("H. The object's colour adjustments, GDI+ effects on a canvas-sized bitmap")
   For j, fx in [["{8B2DD6C3-EB07-4d87-A5F0-7108E26A9C5F}", [20, 10, 0], "hue, saturation"], ["{D3A1DBE1-8EC4-4c17-9F4C-EA97AD1C343D}", [10, 5], "brightness, contrast"]]
   {
      VarSetCapacity(guid, 16, 0)
      DllCall("ole32\CLSIDFromString", "WStr", fx[1], "UPtr", &guid)
      If (A_PtrSize=4)
         DllCall("gdiplus\GdipCreateEffect", "UInt", NumGet(guid, 0, "UInt"), "UInt", NumGet(guid, 4, "UInt"), "UInt", NumGet(guid, 8, "UInt"), "UInt", NumGet(guid, 12, "UInt"), "UPtr*", effect)
      Else
         DllCall("gdiplus\GdipCreateEffect", "UPtr", &guid, "UPtr*", effect)

      VarSetCapacity(params, 12, 0)
      For k, v in fx[2]
         NumPut(v, params, (k - 1)*4, "Int")
      DllCall("gdiplus\GdipSetEffectParameters", "UPtr", effect, "UPtr", &params, "UInt", fx[2].Count()*4)
      times := ""
      Loop, % rounds
      {
         DllCall("gdiplus\GdipCloneImage", "UPtr", stamp, "UPtr*", c)
         t := qpc()
         e := DllCall("gdiplus\GdipBitmapApplyEffect", "UPtr", c, "UPtr", effect, "UPtr", 0, "Int", 0, "UPtr", 0, "UPtr", 0)
         times .= (qpc() - t) "|"
         DllCall("gdiplus\GdipDisposeImage", "UPtr", c)
      }
      report(fx[3] (e ? "  [GDI+ error " e "]" : ""), RTrim(times, "|"))
      DllCall("gdiplus\GdipDeleteEffect", "UPtr", effect)
   }

   note("")
   note("I. The waits of the drag loop and the slider loop [they sleep 1 ms and test intervals of 25 and 50 ms of A_TickCount]")
   t := qpc()
   Loop, 20
      Sleep, 1
   note(Format("{:8.2f}", (qpc() - t)/20) "  one 'Sleep, 1' [mean of 20]")
   smallest := 1000
   steps := 0
   last := A_TickCount
   Loop
   {
      now := A_TickCount
      If (now=last)
         Continue

      smallest := Min(smallest, now - last)
      last := now
      steps++
      If (steps>=12)
         Break
   }
   note(Format("{:8.2f}", smallest) "  the smallest step of A_TickCount")

   DllCall("SelectObject", "UPtr", hdc2, "UPtr", obm2)
   DllCall("DeleteObject", "UPtr", hbm2)
   DllCall("DeleteDC", "UPtr", hdc2)
   DllCall("gdiplus\GdipDisposeImageAttributes", "UPtr", half)
   DllCall("gdiplus\GdipDeleteGraphics", "UPtr", G)
   DllCall("SelectObject", "UPtr", hdc, "UPtr", obm)
   DllCall("DeleteObject", "UPtr", hbm)
   DllCall("DeleteDC", "UPtr", hdc)
   DllCall("gdiplus\GdipDisposeImage", "UPtr", stamp)
   DllCall("gdiplus\GdipDisposeImage", "UPtr", stampP)
}

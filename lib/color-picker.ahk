; ======================================================================================
;  color-picker.ahk  -  a modeless color picker for AutoHotkey v1.1
;
;  Built from ordinary Win32 controls created with "Gui, Add" (Text, Picture, Edit, Checkbox,
;  Button), the script's own sliders [GuiAddSlider()] and plain GDI for the two bitmaps.
;  The GDI calls go through gdi.ahk (v1.32 or newer); no GDI+, no ActiveX.
;
;    - palette, at the right: a grid with 64 web (CSS) colors and 16 custom colors (kept in
;      an INI file, with their opacity). The "Others" button fills the grid with another list
;      (see ClrPick_ColorLists), or with colors sampled by the script from its current image.
;      The tall button between it and the lightness bar collapses it.
;    - color wheel (hue = angle, saturation = distance from the centre), lightness bar at its
;      right and saturation bar below it.
;      The square in the wheel's bottom-left corner shows the current color over a
;      checkerboard, so the opacity is visible too. The other color of a pair can peek out
;      from behind it; a click on either square swaps them, and with the mouse on them both
;      are shown opaque. The button in the top-right corner picks a color from the viewport.
;    - four sliders, in RGBA or HSLA order (the last one is the opacity), and a hex
;      field. The wide button below the saturation bar collapses this part.
;
;  Every change is reported at once to a callback. The window stays open until the user
;  closes it (Esc or the title bar X) or the script calls ClrPick_Close().
;
;  Usage:
;      hPick := ColorPicker(hMyGui, "Text color", "my.ini", "OnLivePick", "OnPickerClosed")
;      ClrPick_SetColor("1E90FF", 255, "Text color", "FFFFFF", 255)
;      ClrPick_Place(hMyGui)
;      ClrPick_Show(1)
; ======================================================================================

; --------------------------------------------------------------------------------------
;  ColorPicker(hOwner, Title, IniFile, Callback, OnClose, MinAlpha, BkColor, TxColor, OnSwap, OnPipette, OnSample)
;
;  Creates the picker, hidden, and returns its HWND. One picker at a time: while one
;  exists, its HWND is returned.
;
;  hOwner    HWND of the window that owns the picker; it stays enabled. 0 = no owner.
;  IniFile   where the custom colors, the chosen color list, the RGBA/HSLA mode and the
;            collapsed state are kept, in the section [ColorPicker].
;  Callback  function name or object, called as Callback("RRGGBB", alpha) every time the
;            user changes the color or the opacity (0-255).
;  OnClose   function name or object, called without parameters after the user closes it.
;  MinAlpha  the lowest opacity the user can choose, 0-255.
;  BkColor   0xRRGGBB colors of the window and of its texts; "" = the system colors.
;  TxColor
;  OnSwap    function names or objects, called without parameters after a click on the color
;  OnPipette squares and on the pipette button; "" = no reaction to the click, no button.
;  OnSample  function name or object, called without parameters to fill the color list "From
;            current image". It returns up to 64 RRGGBB values, separated by spaces, or "" if
;            it has none. "" = no such list.
; --------------------------------------------------------------------------------------
ColorPicker(hOwner := 0, Title := "Colour picker", IniFile := "", Callback := "", OnClose := "", MinAlpha := 0, BkColor := "", TxColor := "", OnSwap := "", OnPipette := "", OnSample := "") {
    local
    CP := ClrPick_State()
    if (IsObject(CP))
        return CP.hGui

    CP := ClrPick_State(true, {ready: false, shown: false, lock: 0, drag: 0, title: Title, minA: MinAlpha})
    CP.ini     := (IniFile = "") ? A_ScriptDir "\ColorPicker.ini" : IniFile
    CP.cb      := IsObject(Callback) ? Callback : (Callback = "" ? "" : Func(Callback))
    CP.onClose := IsObject(OnClose) ? OnClose : (OnClose = "" ? "" : Func(OnClose))
    CP.onSwap  := IsObject(OnSwap) ? OnSwap : (OnSwap = "" ? "" : Func(OnSwap))
    CP.onPip   := IsObject(OnPipette) ? OnPipette : (OnPipette = "" ? "" : Func(OnPipette))
    CP.onSmpl  := IsObject(OnSample) ? OnSample : (OnSample = "" ? "" : Func(OnSample))
    CP.bk      := (BkColor = "") ? ClrPick_BGR(Gdi_GetSysColor(15)) : BkColor + 0     ; COLOR_BTNFACE
    CP.rgb := 0xFFFFFF, CP.h := 0.0, CP.s := 0.0, CP.l := 1.0, CP.a := 1.0
    CP.rgb2 := "", CP.a2 := 1.0                            ; the color behind; "" = none
    CP.hover := false                                      ; is the mouse on the color squares?
    CP.lastHex := ClrPick_Hex(true)                        ; last color reported to Callback
    IniRead, mode, % CP.ini, ColorPicker, Mode, RGB
    IniRead, showPal, % CP.ini, ColorPicker, ShowPalette, 1
    IniRead, showBot, % CP.ini, ColorPicker, ShowSliders, 1
    CP.mode := (mode = "HSL") ? "HSL" : "RGB"
    CP.showPal := (showPal != "0"), CP.showBot := (showBot != "0")
    IniRead, listName, % CP.ini, ColorPicker, ColorList, %A_Space%
    CP.lists := ClrPick_ColorLists().Clone()
    if (CP.onSmpl)                                         ; no colors = call OnSample
        CP.lists.Push({name: "From current image", label: "Current image", colors: ""})
    CP.list := 1                                           ; default: the first list
    for i, lst in CP.lists
        if (lst.name = listName)
            CP.list := i

    ; ---- window ------------------------------------------------------------------
    Gui, ClrPick:New, +HwndhGui +LabelClrPickGui -MinimizeBox -MaximizeBox +ToolWindow, %Title%
    if (hOwner)
        Gui, ClrPick:+Owner%hOwner%
    if (BkColor != "")
        Gui, ClrPick:Color, %BkColor%, %BkColor%
    if (TxColor != "")
        Gui, ClrPick:Font, c%TxColor%
    CP.hGui := hGui + 0
    CP.palCtl := [], CP.botCtl := []                       ; control groups for ClrPick_Layout

    ; ---- palette (collapsible) -----------------------------------------------------
    hTogP := GuiAddButton("x185 y4 w16 h297 gClrPick_OnToggle", "•", "Toggle colour palettes",, "ClrPick")
    Gui, ClrPick:Add, Text, x207 y6 w93 h16 hwndhLblWeb        ; name of the list in the grid
    Gui, ClrPick:Add, Button, x304 y4 w48 h18 hwndhOth gClrPick_OnOthers, &Others
    Gui, ClrPick:Add, Text, x207 y156 w93 h16 hwndhLblCust, Custom colours
    CP.hTogP := hTogP + 0, CP.hLblWeb := hLblWeb + 0
    CP.palCtl.Push(hLblWeb, hOth, hLblCust)

    ; Swatches are Text controls that show a bitmap (0x20E = SS_BITMAP | SS_CENTERIMAGE); their texts
    ; are only for screen readers. One swatch of each palette is a tab stop.
    CP.sw := {}, CP.hWeb := [], CP.hCust := [], CP.cust := [], CP.webIdx := {}
    CP.webSel := 0, CP.custSel := 0, CP.stops := {}
    Loop 64 {                                              ; colored by ClrPick_SetList, shown by ClrPick_ShowGrid
        Gui, ClrPick:Add, Text, x207 y23 w19 h16 +Border +0x20E hwndhSw gClrPick_OnSwatch
        CP.hWeb[A_Index] := hSw + 0
        ClrPick_NewSwatch(hSw, "web", A_Index, "")
    }

    firstFree := 0
    Loop 16 {
        IniRead, v, % CP.ini, ColorPicker, Custom%A_Index%, %A_Space%
        CP.cust[A_Index] := ClrPick_Parse(v, alpha, false)
        if (CP.cust[A_Index] = "" && !firstFree)
            firstFree := A_Index
        Gui, ClrPick:Add, Text, x207 y174 w19 h16 +Border +0x20E hwndhSw gClrPick_OnSwatch
        CP.hCust[A_Index] := hSw + 0, CP.palCtl.Push(hSw)
        ClrPick_NewSwatch(hSw, "cust", A_Index, CP.cust[A_Index], (alpha = "") ? 255 : alpha)  ; RRGGBB = opaque
    }

    xr := ClrPick_SwatchGrid(CP.hWeb)
    CP.palR := Round(xr * 96 / A_ScreenDPI)
    Gui, ClrPick:Add, Button, x304 y154 w48 h18 hwndhSet gClrPick_OnSetCustom, &Set
    CP.palCtl.Push(hSet)
    for i, hBtn in [hOth, hSet] {                          ; both end exactly at the grid's right edge
        ClrPick_ClientSize(hBtn, w, h), ClrPick_ClientPos(CP.hGui, hBtn, x, y)
        DllCall("SetWindowPos", "UPtr", hBtn, "UPtr", 0, "Int", xr - w, "Int", y, "Int", 0, "Int", 0, "UInt", 0x15)  ; NOSIZE | NOZORDER | NOACTIVATE
    }

    ; ---- wheel, lightness and saturation bars: Picture controls that show a GDI bitmap ----
    ; (the wheel at y2 instead of the usual 4: its bitmap has an empty edge, for the dot;
    ;  the lightness bar goes from the top of the pipette button to the bottom of the color squares)
    if (CP.onPip) {                                        ; created first = above the wheel
        hPip := GuiAddPickerColor("x134 y4 w26 h26 gClrPick_OnPipette", "", "ClrPick")
        CP.hPip := hPip + 0
    }
    Gui, ClrPick:Add, Picture, x4 y2 w160 h160 0xE +0x4000000 hwndhWheel    ; WS_CLIPSIBLINGS
    Gui, ClrPick:Add, Picture, x164 y4 w15 h158 0xE +TabStop hwndhBar
    Gui, ClrPick:Add, Picture, x4 y168 w175 h15 0xE +TabStop hwndhSat
    hTogB := GuiAddButton("x4 y189 w175 h16 gClrPick_OnToggle", "•", "Toggle sliders and hex code",, "ClrPick")
    ClrPick_ClientPos(CP.hGui, hTogB, x, y), ClrPick_ClientSize(hTogB, w, h)
    ClrPick_SwatchGrid(CP.hCust, y + h)                    ; the palette ends level with this button
    for i, hSw in CP.hCust                                 ; final size known
        ClrPick_DrawSwatch(hSw)
    CP.hWheel := hWheel + 0, CP.hBar := hBar + 0, CP.hSat := hSat + 0, CP.hTogB := hTogB + 0

    ; ---- mode, hex field, sliders (collapsible) -------------------------------------
    Gui, ClrPick:Add, Checkbox, x4 y209 w70 h22 hwndhHSL gClrPick_OnMode, &HSLA
    Gui, ClrPick:Add, Text, x81 yp +0x200 hp hwndhLblHex, HEX:
    Gui, ClrPick:Add, Edit, x107 yp w72 hp +0x200 Center Uppercase Limit10 hwndhHex
    CP.hHSL := hHSL + 0, CP.hHex := hHex + 0
    CP.botCtl.Push(hHSL, hLblHex, hHex)
    CP.hSld := []
    Loop 4 {                                               ; 1-3: R G B or H S L (see ClrPick_SetMode), 4: opacity
        ClrPick_SliderVal(A_Index, 255)
        pos := (A_Index = 1) ? "x4 y238 w175 hp" : "xp y+1 wp hp"
        hSld := GuiAddSlider("ClrPickSlider" A_Index, (A_Index = 4) ? CP.minA : 0, 255, 255, "Alpha", "ClrPick_OnSlider", 1, pos, 0, 1, "ClrPick", 15)
        CP.hSld[A_Index] := hSld + 0
        CP.botCtl.Push(hSld)
    }
    ClrPick_ClientPos(CP.hGui, hSld, x, y), ClrPick_ClientSize(hSld, w, h)
    CP.botY := Round((y + h) * 96 / A_ScreenDPI)           ; taller with the large fonts
    Gui, ClrPick:Add, Button, x0 y0 w0 h0 Hidden Default gClrPick_OnEnter     ; Enter = take the hex field

    Menu, ClrPickMenu, Add, &Save current colour here, ClrPick_OnMenu
    Menu, ClrPickMenu, Add, &Clear this slot, ClrPick_OnMenu
    for i, lst in CP.lists
        Menu, ClrPickLists, Add, % lst.name, ClrPick_OnList, +Radio

    ; ---- bitmaps (sized from the real, DPI-scaled control sizes) -------------------
    sc := A_ScreenDPI / 96
    CP.hbrBg := Gdi_CreateSolidBrush(ClrPick_BGR(CP.bk))
    ClrPick_ClientSize(CP.hWheel, w, h)
    CP.pvCell := Round(5 * sc), CP.pvSize := 5 * CP.pvCell + 2     ; color squares: 5 x 5 checks + frame
    CP.pvOff := Round(9 * sc)                              ; how far the one behind sticks out
    pad := Floor(12 * sc)                                  ; room for the dot when it sits on the rim
    CP.wW := w, CP.wH := h, CP.wCX := w / 2, CP.wCY := h / 2
    CP.wR := (w < h ? w : h) / 2 - pad, CP.wKey := ""
    CP.hbmWheel  := ClrPick_MakeWheel(w, h, CP.wR, CP.hbrBg, CP.bk)
    CP.hbmWheelD := ClrPick_MakeBitmap(w, h)                   ; wheel + marker (shown)
    ClrPick_ClientSize(CP.hBar, w, h)
    CP.bW := w, CP.bH := h, CP.barKey := ""
    CP.bTop := w / 2, CP.bBot := h - w / 2                 ; the dot's centre at 100 % and at 0 % lightness
    CP.mkW := Round(sc), CP.mkE := Floor(sc)               ; every dot: white ring 2 x mkW wide, black edges mkE,
    CP.mk := w / 2 - 1 - CP.mkE                            ;   radius
    CP.hbmBar := ClrPick_MakeBitmap(w, h)
    ClrPick_ClientSize(CP.hSat, w, h)
    CP.satW := w, CP.satH := h, CP.satKey := ""
    CP.satLo := h / 2, CP.satHi := w - h / 2               ; the dot's centre at 0 % and at 100 % saturation
    CP.hbmSat := ClrPick_MakeBitmap(w, h)
    DllCall("SendMessage", "UPtr", CP.hWheel, "UInt", 0x172, "UPtr", 0, "UPtr", CP.hbmWheelD, "UPtr")  ; STM_SETIMAGE
    DllCall("SendMessage", "UPtr", CP.hBar,   "UInt", 0x172, "UPtr", 0, "UPtr", CP.hbmBar,    "UPtr")
    DllCall("SendMessage", "UPtr", CP.hSat,   "UInt", 0x172, "UPtr", 0, "UPtr", CP.hbmSat,    "UPtr")

    ; ---- message monitors (function objects, so the host script's own monitors stay) --
    CP.mon := [[0x111, Func("ClrPick_OnCommand")]         ; WM_COMMAND (EN_CHANGE ...)
             , [0x201, Func("ClrPick_OnLButtonDown")]     ; WM_LBUTTONDOWN
             , [0x203, Func("ClrPick_OnLButtonDown")]     ; WM_LBUTTONDBLCLK
             , [0x200, Func("ClrPick_OnMouseMove")]       ; WM_MOUSEMOVE
             , [0x2A3, Func("ClrPick_OnMouseLeave")]      ; WM_MOUSELEAVE
             , [0x202, Func("ClrPick_OnLButtonUp")]       ; WM_LBUTTONUP
             , [0x6,   Func("ClrPick_OnActivate")]        ; WM_ACTIVATE
             , [0x100, Func("ClrPick_OnKeyDown")]         ; WM_KEYDOWN
             , [0x101, Func("ClrPick_OnAppsKeyUp")]       ; WM_KEYUP
             , [0x7B,  Func("ClrPick_OnAppsKeyUp")]       ; WM_CONTEXTMENU
             , [0x215, Func("ClrPick_OnCaptureChanged")]] ; WM_CAPTURECHANGED
    for i, m in CP.mon
        OnMessage(m[1], m[2])

    ; ---- initial state -------------------------------------------------------------
    CP.ready := true
    ClrPick_SelectCustom(firstFree ? firstFree : 1)
    if !ClrPick_SetList(CP.list)
        ClrPick_SetList(1)
    ClrPick_SetMode(CP.mode)
    ClrPick_Layout()                                       ; sizes the (still hidden) window

    return CP.hGui
}

; Take a color ("RRGGBB") and an opacity (0-255) from the script; Callback is not called.
; Color2 and Alpha2 are those of the square behind the current color; "" = no such square.
ClrPick_SetColor(Color, Alpha, Title := "", Color2 := "", Alpha2 := 255) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (Title != "" && Title != CP.title) {
        CP.title := Title
        DllCall("SetWindowText", "UPtr", CP.hGui, "Str", Title)
    }
    CP.rgb2 := ClrPick_Parse(Color2, unused), CP.a2 := Alpha2 / 255
    rgb := ClrPick_Parse(Color, unused)
    if (rgb = "" || (rgb = CP.rgb && Alpha = Round(CP.a * 255))) {
        ClrPick_DrawWheel()
        return
    }
    if (rgb != CP.rgb)
        ClrPick_SetRGB(rgb)
    CP.a := Alpha / 255
    CP.lastHex := ClrPick_Hex(true)
    ClrPick_Apply()
}

ClrPick_Show(on, activate := false) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (on != CP.shown) {
        if (!on && CP.drag)
            ClrPick_EndDrag()
        CP.shown := on
        Gui, % "ClrPick:" (on ? "Show" : "Hide"), % (on && !activate) ? "NoActivate" : ""
    } else if (on && activate)
        WinActivate, % "ahk_id " CP.hGui
}

ClrPick_IsActive() {
    local
    CP := ClrPick_State()
    return (IsObject(CP) && WinActive("ahk_id " CP.hGui)) ? 1 : 0
}

; Move the picker where it was when it last closed. The first time, or if its title bar would
; be off-screen, it goes to the right of hNear, or where there is room: left, under or above.
ClrPick_Place(hNear) {
    local
    CP := ClrPick_State()
    if !IsObject(CP)
        return
    if (last := ClrPick_LastPos()) {
        VarSetCapacity(rc, 16, 0)                                                     ; the part of the title bar to grab
        NumPut(last.x1 + 30, rc, 0, "Int"), NumPut(last.y1, rc, 4, "Int")
        NumPut(last.x2 - 30, rc, 8, "Int"), NumPut(last.y1 + 20, rc, 12, "Int")
        if DllCall("MonitorFromRect", "UPtr", &rc, "UInt", 0, "UPtr") {                 ; MONITOR_DEFAULTTONULL
            DllCall("SetWindowPos", "UPtr", CP.hGui, "UPtr", 0, "Int", last.x1, "Int", last.y1, "Int", 0, "Int", 0, "UInt", 0x15)  ; NOSIZE | NOZORDER | NOACTIVATE
            return
        }
    }
    rcN := Gdi_GetWindowRect(hNear, wN, hN, 0), Gdi_GetWindowRect(CP.hGui, w, h, 0)   ; 0 = as SetWindowPos wants it
    VarSetCapacity(mi, 40, 0), NumPut(40, mi, 0, "UInt")
    hMon := DllCall("MonitorFromWindow", "UPtr", hNear, "UInt", 2, "UPtr")              ; MONITOR_DEFAULTTONEAREST
    if (!wN || !w || !DllCall("GetMonitorInfo", "UPtr", hMon, "UPtr", &mi))
        return
    mL := NumGet(mi, 20, "Int"), mT := NumGet(mi, 24, "Int")                          ; rcWork
    mR := NumGet(mi, 28, "Int"), mB := NumGet(mi, 32, "Int")
    x := (rcN.x2 + w > mR) ? rcN.x1 - w : rcN.x2
    y := rcN.y1
    if (x < mL) {
        x := mR - w
        if (rcN.y2 + h <= mB || rcN.y1 - h >= mT) {
            x := Max(mL, Min(rcN.x1, x))
            y := (rcN.y2 + h <= mB) ? rcN.y2 : rcN.y1 - h
        }
    }
    y := (y + h > mB) ? mB - h : y
    y := (y < mT) ? mT : y
    DllCall("SetWindowPos", "UPtr", CP.hGui, "UPtr", 0, "Int", x, "Int", y, "Int", 0, "Int", 0, "UInt", 0x15)  ; NOSIZE | NOZORDER | NOACTIVATE
}

ClrPick_Close(byUser := false) {
    local
    CP := ClrPick_State()
    if !IsObject(CP)
        return
    ClrPick_LastPos(Gdi_GetWindowRect(CP.hGui, w, h, 0))
    CP.ready := false
    if (CP.drag)
        ClrPick_EndDrag()
    for i, m in CP.mon
        OnMessage(m[1], m[2], 0)
    ClrPick_State(true, "")
    Gui, ClrPick:Destroy
    for hSw, sw in CP.sw
        Gdi_DeleteObject(sw.hbm)
    Gdi_DeleteObject(CP.hbmWheel), Gdi_DeleteObject(CP.hbmWheelD)
    Gdi_DeleteObject(CP.hbmBar), Gdi_DeleteObject(CP.hbmSat), Gdi_DeleteObject(CP.hbrBg)
    if (byUser && CP.onClose)
        CP.onClose.Call()
}

; The color lists offered by the "Others" button: up to 64 RRGGBB values each, 8 per row.
; The first one is the default. Edit freely, or add a list with one more lists.Push(...);
; the name is what the menu and the label above the grid show (and what the INI file keeps).
ClrPick_ColorLists() {
    local
    static lists := ""
    if IsObject(lists)
        return lists
    lists := []
    ; CSS names: greys, reds, oranges, yellows, greens, cyans, blues, purples
    lists.Push({name: "Web colours", colors: "000000 696969 808080 A9A9A9 C0C0C0 D3D3D3 DCDCDC FFFFFF"
        . " 800000 8B0000 B22222 DC143C FF0000 CD5C5C F08080 FA8072"
        . " 8B4513 A0522D D2691E FF4500 FF6347 FF7F50 FF8C00 FFA500"
        . " 808000 B8860B DAA520 FFD700 FFFF00 F0E68C F5DEB3 F5F5DC"
        . " 006400 008000 228B22 2E8B57 32CD32 00FF00 00FF7F 90EE90"
        . " 008080 008B8B 20B2AA 00CED1 40E0D0 00FFFF 7FFFD4 AFEEEE"
        . " 000080 0000CD 0000FF 4169E1 4682B4 1E90FF 00BFFF 87CEFA"
        . " 4B0082 800080 9400D3 8A2BE2 FF00FF DA70D6 FF69B4 FFC0CB"})
    ; based on the 48 basic colors of the Windows color dialog. Changed: the yellow and the two
    ; greens in row 2 are a bit darker, colors 3 and 5 - 8 in row 4 are the mix of rows 3 and 5,
    ; E0E0E0 replaces a second 400040. Added: rows 3 and 6
    lists.Push({name: "Windows basic", colors: "FF8080 FFFF80 80FF80 00FF80 80FFFF 0080FF FF80C0 FF80FF"
        . " FF0000 E8E800 80E020 00D858 00FFFF 0080C0 8080C0 FF00FF"
        . " C00000 C0C000 80C040 00C090 00C0C0 006090 606090 C000C0"
        . " 804040 FF8040 40A020 008080 0060E0 003098 703088 A000E0"
        . " 800000 FF8000 008000 008040 0000FF 0000A0 800080 8000FF"
        . " 600000 C06000 006000 006040 2040C0 404060 600060 6000C0"
        . " 400000 804000 004000 004040 000080 000040 400040 400080"
        . " 000000 808000 808040 808080 408080 C0C0C0 E0E0E0 FFFFFF"})
    ; Google: grey, red, orange, yellow, green, cyan, blue, purple; shades 900 - 200
    lists.Push({name: "Material Design", colors: "212121 424242 616161 757575 9E9E9E BDBDBD E0E0E0 EEEEEE"
        . " B71C1C C62828 D32F2F E53935 F44336 EF5350 E57373 EF9A9A"
        . " E65100 EF6C00 F57C00 FB8C00 FF9800 FFA726 FFB74D FFCC80"
        . " F57F17 F9A825 FBC02D FDD835 FFEB3B FFEE58 FFF176 FFF59D"
        . " 1B5E20 2E7D32 388E3C 43A047 4CAF50 66BB6A 81C784 A5D6A7"
        . " 006064 00838F 0097A7 00ACC1 00BCD4 26C6DA 4DD0E1 80DEEA"
        . " 0D47A1 1565C0 1976D2 1E88E5 2196F3 42A5F5 64B5F6 90CAF9"
        . " 4A148C 6A1B9A 7B1FA2 8E24AA 9C27B0 AB47BC BA68C8 CE93D8"})
    ; v3: the same hues and shades (900 - 200)
    lists.Push({name: "Tailwind CSS", colors: "111827 1F2937 374151 4B5563 6B7280 9CA3AF D1D5DB E5E7EB"
        . " 7F1D1D 991B1B B91C1C DC2626 EF4444 F87171 FCA5A5 FECACA"
        . " 7C2D12 9A3412 C2410C EA580C F97316 FB923C FDBA74 FED7AA"
        . " 713F12 854D0E A16207 CA8A04 EAB308 FACC15 FDE047 FEF08A"
        . " 14532D 166534 15803D 16A34A 22C55E 4ADE80 86EFAC BBF7D0"
        . " 164E63 155E75 0E7490 0891B2 06B6D4 22D3EE 67E8F9 A5F3FC"
        . " 1E3A8A 1E40AF 1D4ED8 2563EB 3B82F6 60A5FA 93C5FD BFDBFE"
        . " 581C87 6B21A8 7E22CE 9333EA A855F7 C084FC D8B4FE E9D5FF"})
    ; every mix of 00 55 AA FF; one 4 x 4 block per red level
    lists.Push({name: "EGA 64 colours", colors: "000000 000055 0000AA 0000FF 550000 550055 5500AA 5500FF"
        . " 005500 005555 0055AA 0055FF 555500 555555 5555AA 5555FF"
        . " 00AA00 00AA55 00AAAA 00AAFF 55AA00 55AA55 55AAAA 55AAFF"
        . " 00FF00 00FF55 00FFAA 00FFFF 55FF00 55FF55 55FFAA 55FFFF"
        . " AA0000 AA0055 AA00AA AA00FF FF0000 FF0055 FF00AA FF00FF"
        . " AA5500 AA5555 AA55AA AA55FF FF5500 FF5555 FF55AA FF55FF"
        . " AAAA00 AAAA55 AAAAAA AAAAFF FFAA00 FFAA55 FFAAAA FFAAFF"
        . " AAFF00 AAFF55 AAFFAA AAFFFF FFFF00 FFFF55 FFFFAA FFFFFF"})
    ; 64 even steps from black to white
    lists.Push({name: "Greys", colors: "000000 040404 080808 0C0C0C 101010 141414 181818 1C1C1C"
        . " 202020 242424 282828 2D2D2D 313131 353535 393939 3D3D3D"
        . " 414141 454545 494949 4D4D4D 515151 555555 595959 5D5D5D"
        . " 616161 656565 696969 6D6D6D 717171 757575 797979 7D7D7D"
        . " 828282 868686 8A8A8A 8E8E8E 929292 969696 9A9A9A 9E9E9E"
        . " A2A2A2 A6A6A6 AAAAAA AEAEAE B2B2B2 B6B6B6 BABABA BEBEBE"
        . " C2C2C2 C6C6C6 CACACA CECECE D2D2D2 D7D7D7 DBDBDB DFDFDF"
        . " E3E3E3 E7E7E7 EBEBEB EFEFEF F3F3F3 F7F7F7 FBFBFB FFFFFF"})
    return lists
}

; Fill the grid with color list n. False if OnSample was asked for the colors and had none.
ClrPick_SetList(n) {
    local
    CP := ClrPick_State()
    lst := CP.lists[n], colors := (lst.colors = "") ? CP.onSmpl.Call() : lst.colors
    if (colors = "")
        return false
    c := StrSplit(colors, " ")
    CP.list := n, CP.webIdx := {}, CP.webSel := 0          ; (ClrPick_Apply frames the current color again)
    GuiControl, ClrPick:, % CP.hLblWeb, % (lst.label = "") ? lst.name : lst.label
    for i, hSw in CP.hWeb {
        rgb := ClrPick_Parse(c[i], alpha, false)           ; "" past the end of a shorter list
        if (rgb != "" && !CP.webIdx.HasKey(rgb))
            CP.webIdx[rgb] := i
        CP.sw[hSw].mark := false
        ClrPick_SwatchColor(hSw, rgb, "")
    }
    ClrPick_SwatchStop(CP.hWeb[1])
    ClrPick_ShowGrid()
    return true
}

; Show the grid's swatches, except the ones a shorter list leaves unused.
ClrPick_ShowGrid() {
    local
    CP := ClrPick_State()
    for i, hSw in CP.hWeb
        GuiControl, % "ClrPick:" ((CP.showPal && CP.sw[hSw].rgb != "") ? "Show" : "Hide"), %hSw%
}

; ======================================================================================
;  State
; ======================================================================================

; The open picker's state object ("" while none is open). Kept in a static rather than
; in a global variable, so the including script's namespace stays untouched.
ClrPick_State(set := false, value := "") {
    local
    static CP := ""
    if (set)
        CP := value
    return CP
}

; Where the picker was when it last closed, in this session.
ClrPick_LastPos(rc := "") {
    local
    static last := ""
    if IsObject(rc)
        last := rc
    return last
}

; Take a new color from an RGB source. Hue and saturation are kept where RGB cannot
; express them (greys have no hue, black and white have neither).
ClrPick_SetRGB(rgb) {
    local
    CP := ClrPick_State()
    CP.rgb := rgb & 0xFFFFFF
    h := CP.h, s := CP.s, l := CP.l
    ClrPick_RGB2HSL(CP.rgb, h, s, l)
    CP.h := h, CP.s := s, CP.l := l
}

; Take a new color from an HSL source (h 0..360, s and l 0..1).
ClrPick_SetHSL(h, s, l) {
    local
    CP := ClrPick_State()
    CP.h := h, CP.s := s, CP.l := l
    CP.rgb := ClrPick_HSL2RGB(h, s, l)
}

; Value of slider i in the current mode. 1-3 are R G B (0-255) or
; H (0-359) S L (0-100); 4 is the opacity (0-255).
ClrPick_Comp(i) {
    local
    CP := ClrPick_State()
    if (i = 4)
        return Round(CP.a * 255)
    if (CP.mode = "RGB")
        return (CP.rgb >> (24 - 8 * i)) & 255
    if (i = 1)
        return Mod(Round(CP.h), 360)
    return Round((i = 2 ? CP.s : CP.l) * 100)
}

ClrPick_SetComp(i, v) {
    local
    CP := ClrPick_State()
    if (i = 4) {
        a := v / 255, lo := CP.minA / 255
        CP.a := (a < lo) ? lo : a
    } else if (CP.mode = "RGB") {
        sh := 24 - 8 * i
        ClrPick_SetRGB((CP.rgb & (0xFFFFFF ^ (255 << sh))) | (v << sh))
    } else if (i = 1)
        ClrPick_SetHSL(v, CP.s, CP.l)
    else if (i = 2)
        ClrPick_SetHSL(CP.h, v / 100, CP.l)
    else
        ClrPick_SetHSL(CP.h, CP.s, v / 100)
}

; GuiAddSlider() keeps a slider's value in a global variable: ClrPickSlider1 to 4.
ClrPick_SliderVal(i, v := "") {
    global
    if (v != "")
        ClrPickSlider%i% := v
    return ClrPickSlider%i%
}

; The texts of the sliders and of the two bars for screen readers.
ClrPick_SliderTexts() {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    for i, hSld in CP.hSld
        GuiUpdateSliderCtrlHiddenLabel(hSld, "ClrPickSlider" i)
    ClrPick_HiddenText(CP.hBar, "Lightness: " Round(CP.l * 100) "%.`nSlider range: 0 to 100.")
    ClrPick_HiddenText(CP.hSat, "Saturation: " Round(CP.s * 100) "%.`nSlider range: 0 to 100.")
}

; A text that is not shown. Controls with SS_BITMAP ignore WM_SETTEXT, their default procedure does not.
ClrPick_HiddenText(hCtrl, text) {
    local
    DllCall("DefWindowProc", "UPtr", hCtrl, "UInt", 0xC, "UPtr", 0, "Str", text, "UPtr")     ; WM_SETTEXT
}

; The color as hex text: "RRGGBB", followed by "AA" when it is not opaque (or always,
; if full is true).
ClrPick_Hex(full := false) {
    local
    CP := ClrPick_State()
    a := Round(CP.a * 255)
    return Format("{:06X}", CP.rgb) . ((full || a < 255) ? Format("{:02X}", a) : "")
}

; Bring every control in line with the state. src is "hex" while the user is typing in
; the hex field, which is then left alone so the caret does not jump, and "mode" when the
; sliders have new ranges.
ClrPick_Apply(src := "") {
    local
    CP := ClrPick_State()
    if !IsObject(CP)
        return
    rgb := CP.rgb

    Loop 4 {
        v := ClrPick_Comp(A_Index)
        if (ClrPick_SliderVal(A_Index) != v || src = "mode") {
            ClrPick_SliderVal(A_Index, v)
            GuiUpdateSliders("ClrPickSlider" A_Index, 0, 1)
        }
    }
    SetTimer, ClrPick_SliderTexts, -200

    if (src != "hex") {
        CP.lock += 1                                       ; our own edits are not user input
        ClrPick_SetText(CP.hHex, ClrPick_Hex())
        CP.lock -= 1
    }

    ClrPick_DrawWheel()
    ClrPick_DrawBar()
    ClrPick_DrawSat()

    idx := CP.webIdx.HasKey(rgb) ? CP.webIdx[rgb] : 0     ; frame the matching color in the grid
    if (idx != CP.webSel) {
        if (CP.webSel)
            ClrPick_SwatchMark(CP.hWeb[CP.webSel], false)
        if (idx)
            ClrPick_SwatchMark(CP.hWeb[idx], true)
        CP.webSel := idx
    }

    hex := ClrPick_Hex(true)
    if (CP.cb && ("x" . hex) != ("x" . CP.lastHex)) {
        CP.lastHex := hex
        CP.cb.Call(SubStr(hex, 1, 6), Round(CP.a * 255))
    }
}

ClrPick_SetText(hCtrl, text) {
    local
    GuiControlGet, cur, ClrPick:, %hCtrl%
    if (("x" . cur) != ("x" . text))                       ; compare as strings, not numbers
        GuiControl, ClrPick:, %hCtrl%, %text%
}

ClrPick_SetMode(mode) {
    local
    ; label, maximum, default (set by a double-click)
    static sld := {RGB: [["Red: $€", 255, 0], ["Green: $€", 255, 0], ["Blue: $€", 255, 0]]
                 , HSL: [["Hue: $€°", 359, 0], ["Saturation", 100, 100], ["Lightness", 100, 50]]}
    CP := ClrPick_State()
    CP.mode := mode
    for i, p in sld[mode]
        GuiSetSliderProperties("ClrPickSlider" i, 0, p[2], p[3], p[1], 0, 1)
    GuiControl, ClrPick:, % CP.hHSL, % (mode = "HSL") ? 1 : 0
    ClrPick_Apply("mode")
}

; Show or hide the two collapsible parts and fit the window to what is left.
ClrPick_Layout() {
    local
    CP := ClrPick_State()
    for i, hCtrl in CP.palCtl
        GuiControl, % "ClrPick:" (CP.showPal ? "Show" : "Hide"), %hCtrl%
    ClrPick_ShowGrid()
    for i, hCtrl in CP.botCtl
        GuiControl, % "ClrPick:" (CP.showBot ? "Show" : "Hide"), %hCtrl%

    w := (CP.showPal ? CP.palR : 201) + 4                  ; same units as the Gui, Add lines
    h := (CP.showBot ? CP.botY : 205) + 4
    hTog := h - 8
    GuiControl, ClrPick:MoveDraw, % CP.hTogP, h%hTog%
    Gui, ClrPick:Show, % (CP.shown ? "" : "Hide ") "w" w " h" h
    Gdi_RedrawWindow(CP.hGui, 0x85)  ; INVALIDATE | ERASE | ALLCHILDREN
}

; ======================================================================================
;  Control events
; ======================================================================================

; The buttons that collapse the palette and the sliders.
ClrPick_OnToggle(hCtrl, ev := "", info := "", err := "") {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (hCtrl + 0 = CP.hTogP) {
        CP.showPal := !CP.showPal
        IniWrite, % CP.showPal, % CP.ini, ColorPicker, ShowPalette
    } else {
        CP.showBot := !CP.showBot
        IniWrite, % CP.showBot, % CP.ini, ColorPicker, ShowSliders
    }
    ClrPick_Layout()
}

; The "Others" button: a menu with the color lists, right below it.
ClrPick_OnOthers(hCtrl, ev := "", info := "", err := "") {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    for i, lst in CP.lists
        Menu, ClrPickLists, % (i = CP.list) ? "Check" : "Uncheck", % lst.name
    rc := Gdi_GetWindowRect(hCtrl, w, h, 0), x := rc.x1, y := rc.y2
    CoordMode, Menu, Screen
    Menu, ClrPickLists, Show, %x%, %y%
}

ClrPick_OnList(itemName, itemPos, menuName) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (itemPos = CP.list && CP.lists[itemPos].colors != "")   ; sampled colors are sampled again
        return
    if !ClrPick_SetList(itemPos)
        return
    ClrPick_Apply()
    IniWrite, %itemName%, % CP.ini, ColorPicker, ColorList
}

ClrPick_OnMode(hCtrl, ev := "", info := "", err := "") {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    GuiControlGet, isOn, ClrPick:, % CP.hHSL
    mode := isOn ? "HSL" : "RGB"
    if (mode = CP.mode)
        return
    ClrPick_SetMode(mode)
    IniWrite, %mode%, % CP.ini, ColorPicker, Mode
}

ClrPick_OnPipette(hCtrl, ev := "", info := "", err := "") {
    local
    CP := ClrPick_State()
    if (IsObject(CP) && CP.ready)
        CP.onPip.Call()
}

; Called by GuiSlidersResponder() after it changed one of the sliders' variables.
ClrPick_OnSlider() {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    Loop 4 {
        v := ClrPick_SliderVal(A_Index)
        if (v != ClrPick_Comp(A_Index)) {
            ClrPick_SetComp(A_Index, v)
            ClrPick_Apply()
            break
        }
    }
}

; EN_CHANGE / EN_KILLFOCUS of the hex field. Watching WM_COMMAND (instead of
; a g-label) means changes the script makes itself can be told apart reliably: they are
; delivered while CP.lock is set.
ClrPick_OnCommand(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready && hwnd = CP.hGui)
        return
    ClrPick_FocusFrames()                                  ; an access key may have moved the focus
    if (CP.lock || lParam != CP.hHex)
        return
    code := (wParam >> 16) & 0xFFFF
    if (code = 0x300)                                      ; EN_CHANGE
        ClrPick_HexChanged()
    else if (code = 0x200) {                               ; EN_KILLFOCUS: tidy the field
        ClrPick_TakeHex(true)
        ClrPick_Apply()
    }
}

; The Apps key opens the script's menu when it goes down; its release must not open another
; one. In the hex field it opens the field's own menu instead.
ClrPick_OnAppsKeyUp(wParam, lParam, msg, hwnd) {
    local
    isKey := (msg = 0x7B) ? ((lParam & 0xFFFFFFFF) = 0xFFFFFFFF) : (wParam = 0x5D)     ; -1 = from the keyboard; VK_APPS
    if (isKey && ClrPick_IsActive() && !ClrPick_InHexField())
        return 0
}

ClrPick_InHexField() {
    local
    CP := ClrPick_State()
    return (IsObject(CP) && DllCall("GetFocus", "UPtr") = CP.hHex) ? 1 : 0
}

ClrPick_HexChanged() {
    local
    Loop 8 {
        if !ClrPick_TakeHex(false)                         ; while typing: full RRGGBB[AA] only
            return
        ClrPick_Apply("hex")
    }
}

; Read the hex field into the state. Six digits set the color and leave the opacity
; alone, eight set both; allowShort also takes "RGB" / "RGBA". True if anything changed.
ClrPick_TakeHex(allowShort) {
    local
    CP := ClrPick_State()
    GuiControlGet, t, ClrPick:, % CP.hHex
    rgb := ClrPick_Parse(t, alpha, allowShort)
    if (alpha != "" && alpha < CP.minA)
        alpha := CP.minA
    if (rgb = "" || (rgb = CP.rgb && (alpha = "" || alpha = Round(CP.a * 255))))
        return false
    if (rgb != CP.rgb)
        ClrPick_SetRGB(rgb)
    if (alpha != "")
        CP.a := alpha / 255
    return true
}

ClrPick_OnSwatch(hCtrl, ev := "", info := "", err := "") {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready && CP.sw.HasKey(hCtrl + 0))
        return
    sw := CP.sw[hCtrl + 0], rgb := sw.rgb
    ClrPick_SwatchStop(hCtrl + 0)
    if (sw.kind = "cust")
        ClrPick_SelectCustom(sw.idx)
    if (rgb = "")                                          ; empty custom slot
        return
    a := (sw.a = "") ? Round(CP.a * 255) : sw.a            ; the grid colors leave the opacity alone
    if (sw.a != "" && a < CP.minA)
        a := CP.minA
    if (sw.kind = "web")                                   ; frame this one, not another of the same color
        CP.webIdx[rgb] := sw.idx
    if (rgb != CP.rgb || a != Round(CP.a * 255) || (sw.kind = "web" && sw.idx != CP.webSel)) {
        if (rgb != CP.rgb)
            ClrPick_SetRGB(rgb)
        CP.a := a / 255
        ClrPick_Apply()
    }
}

; The "Set" button: store the current color and opacity in the selected custom slot.
ClrPick_OnSetCustom(p*) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    ClrPick_StoreCustom(CP.custSel, CP.rgb, Round(CP.a * 255))
}

; Right-click on a custom slot.
ClrPickGuiContextMenu(hGui, hCtrl, info, isRightClick, x, y) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (isRightClick && ClrPick_OnEmptyArea(hCtrl)) {
        invokePrefsPanelsContextMenu("picker")
        return
    }
    if (hCtrl = "" || !CP.sw.HasKey(hCtrl + 0))
        return
    sw := CP.sw[hCtrl + 0]
    if (sw.kind != "cust")
        return
    ClrPick_SelectCustom(sw.idx)
    Menu, ClrPickMenu, % (CP.cust[sw.idx] = "") ? "Disable" : "Enable", &Clear this slot
    Menu, ClrPickMenu, Show
}

ClrPick_OnMenu(itemName, itemPos, menuName) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    ClrPick_StoreCustom(CP.custSel, itemPos = 1 ? CP.rgb : "", Round(CP.a * 255))
}

; a is the opacity, 0-255. rgb = "" clears the slot.
ClrPick_StoreCustom(i, rgb, a) {
    local
    CP := ClrPick_State()
    CP.cust[i] := rgb
    ClrPick_SwatchColor(CP.hCust[i], rgb, a)
    if (rgb = "")
        IniDelete, % CP.ini, ColorPicker, Custom%i%
    else
        IniWrite, % Format("{:06X}{:02X}", rgb, a), % CP.ini, ColorPicker, Custom%i%
}

; The selected custom slot (framed) is where the "Set" button writes.
ClrPick_SelectCustom(i) {
    local
    CP := ClrPick_State()
    if (i = CP.custSel)
        return
    if (CP.custSel)
        ClrPick_SwatchMark(CP.hCust[CP.custSel], false)
    ClrPick_SwatchMark(CP.hCust[i], true)
    ClrPick_SwatchStop(CP.hCust[i])
    CP.custSel := i
}

; Enter (the hidden default button).
ClrPick_OnEnter(p*) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if (ClrPick_InHexField() && ClrPick_TakeHex(true))   ; Enter pressed in the hex field
        ClrPick_Apply()
}

ClrPickGuiClose(hGui) {
    local
    ClrPick_Close(true)
}

ClrPickGuiEscape(hGui) {
    local
    ClrPick_Close(true)
}

; ======================================================================================
;  Swatches
; ======================================================================================

; a is the opacity, 0-255, or "" for a swatch that carries none (the grid colors).
ClrPick_NewSwatch(hSw, kind, idx, rgb, a := "") {
    local
    CP := ClrPick_State()
    CP.sw[hSw + 0] := {kind: kind, idx: idx, mark: false, hbm: 0}
    ClrPick_SwatchColor(hSw + 0, rgb, a)
}

; Arrange swatches in rows of 8 without gaps, from where the first one was created; if bottom
; is given, the last row ends there instead. Done in real pixels, so that neighbours share one
; border line (1 pixel wide) at any DPI. Returns the x position of the grid's right edge.
ClrPick_SwatchGrid(hSws, bottom := "") {
    local
    CP := ClrPick_State()
    ClrPick_ClientPos(CP.hGui, hSws[1], x, y)
    nx := Round(18 * A_ScreenDPI / 96), ny := Round(15 * A_ScreenDPI / 96)     ; from one swatch to the next
    if (bottom != "")
        y := bottom - (hSws.Length() // 8) * ny - 1
    for i, hSw in hSws
        DllCall("SetWindowPos", "UPtr", hSw, "UPtr", 0, "Int", x + Mod(i - 1, 8) * nx, "Int", y + ((i - 1) // 8) * ny, "Int", nx + 1, "Int", ny + 1, "UInt", 0x14)  ; NOZORDER | NOACTIVATE
    return x + 8 * nx + 1
}

; rgb = "" means "empty": drawn in the window's own background color.
ClrPick_SwatchColor(hSw, rgb, a) {
    local
    CP := ClrPick_State()
    sw := CP.sw[hSw]
    sw.rgb := rgb
    sw.a := a
    ClrPick_DrawSwatch(hSw)
    t := ((sw.kind = "web") ? "Colour item " : "Custom colour ") sw.idx ": " ((rgb = "") ? "empty" : Format("{:06X}", rgb))
    if (rgb != "" && a != "" && a < 255)
        t .= ", alpha " Round(a * 100 / 255) "%"
    ClrPick_HiddenText(hSw, t)
}

; Make a swatch the tab stop of its palette. If another swatch has the focus, it moves here.
ClrPick_SwatchStop(hSw) {
    local
    CP := ClrPick_State()
    kind := CP.sw[hSw].kind
    if (CP.stops[kind] != hSw) {
        if (CP.stops[kind])
            GuiControl, ClrPick:-TabStop, % CP.stops[kind]
        GuiControl, ClrPick:+TabStop, %hSw%
        CP.stops[kind] := hSw
    }
    hFoc := DllCall("GetFocus", "UPtr")
    if (hFoc != hSw && CP.sw.HasKey(hFoc))
        GuiControl, ClrPick:Focus, %hSw%
}

ClrPick_OnKeyDown(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if CP.sw.HasKey(hwnd)
        return ClrPick_SwatchKey(hwnd, wParam)
    if (hwnd = CP.hBar || hwnd = CP.hSat)
        return ClrPick_BarKey(hwnd, wParam)
}

; The arrow keys move the focus inside a palette, Up and Down by one row. Space picks the color.
ClrPick_SwatchKey(hSw, vk) {
    local
    static steps := {37: -1, 38: -8, 39: 1, 40: 8}         ; VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN
    CP := ClrPick_State()
    if (vk = 32) {                                         ; VK_SPACE
        ClrPick_OnSwatch(hSw)
        return 0
    }
    if !steps.HasKey(vk)
        return
    sw := CP.sw[hSw]
    i := sw.idx + steps[vk]
    hNext := (sw.kind = "web") ? CP.hWeb[i] : CP.hCust[i]
    if (hNext && (sw.kind = "cust" || CP.sw[hNext].rgb != ""))     ; a shorter list leaves swatches unused
        ClrPick_SwatchStop(hNext)
    return 0
}

ClrPick_SwatchMark(hSw, on) {
    local
    CP := ClrPick_State()
    CP.sw[hSw].mark := on
    ClrPick_DrawSwatch(hSw)
}

; Give a swatch a new bitmap, the size of the control: its color, inside a white and a black
; ring if it is marked, and over a 3 x 3 checkerboard if it is translucent.
ClrPick_DrawSwatch(hSw) {
    local
    CP := ClrPick_State()
    sw := CP.sw[hSw], rgb := sw.rgb
    op := (rgb = "" || sw.a = "") ? 1 : sw.a / 255
    ClrPick_ClientSize(hSw, w, h)
    hbm := ClrPick_MakeBitmap(w, h)
    hdc := Gdi_CreateCompatibleDC()
    ob  := Gdi_SelectObject(hdc, hbm)
    m := 0
    if (sw.mark) {
        t := Round(A_ScreenDPI / 96), m := 2 * t
        Gdi_FillRectangle(hdc, 0, 0, w, h, Gdi_GetStockObject(0))             ; WHITE_BRUSH
        Gdi_FillRectangle(hdc, t, t, w - 2 * t, h - 2 * t, Gdi_GetStockObject(4)) ; BLACK_BRUSH
    }
    hbr := Gdi_CreateSolidBrush(ClrPick_BGR((rgb = "") ? CP.bk : ClrPick_Mix(rgb, 0xFFFFFF, op)))
    Gdi_FillRectangle(hdc, m, m, w - 2 * m, h - 2 * m, hbr)                   ; over the white checks
    Gdi_DeleteObject(hbr)
    if (op < 1) {                                                             ; over the grey checks
        hbr := Gdi_CreateSolidBrush(ClrPick_BGR(ClrPick_Mix(rgb, 0xB0B0B0, op)))
        cw := (w - 2 * m) / 3, ch := (h - 2 * m) / 3
        Loop 9 {
            col := Mod(A_Index - 1, 3), row := (A_Index - 1) // 3
            x := Round(col * cw)
            y := Round(row * ch)
            if ((col + row) & 1)
                Gdi_FillRectangle(hdc, m + x, m + y, Round((col + 1) * cw) - x, Round((row + 1) * ch) - y, hbr)
        }
        Gdi_DeleteObject(hbr)
    }
    Gdi_SelectObject(hdc, ob), Gdi_DeleteDC(hdc)
    DllCall("SendMessage", "UPtr", hSw, "UInt", 0x172, "UPtr", 0, "UPtr", hbm, "UPtr")  ; STM_SETIMAGE
    Gdi_DeleteObject(sw.hbm)
    sw.hbm := hbm
    Gdi_RedrawWindow(hSw, 0x101)                           ; INVALIDATE | UPDATENOW
}

; ======================================================================================
;  Mouse on the wheel, on the color squares and on the two bars
;  (Picture controls without a g-label are transparent to the mouse, so the clicks
;   arrive at the picker window itself.)
; ======================================================================================

ClrPick_OnLButtonDown(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if (!(IsObject(CP) && CP.ready) || hwnd != CP.hGui)
        return
    VarSetCapacity(pt, 8, 0)
    DllCall("GetCursorPos", "UPtr", &pt)
    px := NumGet(pt, 0, "Int"), py := NumGet(pt, 4, "Int")
    rc := Gdi_GetWindowRect(CP.hWheel, w, h, 0)
    if (CP.onSwap && ClrPick_OnSquares(px - rc.x1, py - rc.y1)) {
        fn := CP.onSwap
        SetTimer, % fn, -1
        return 0
    } else if ClrPick_OnDisc(px - rc.x1, py - rc.y1)
        CP.drag := 1
    else if ClrPick_OnBar(CP.hBar, px, py)
        CP.drag := 2
    else if ClrPick_OnBar(CP.hSat, px, py)
        CP.drag := 3
    else
        return
    if (CP.drag > 1) {
        GuiControl, ClrPick:Focus, % (CP.drag = 2) ? CP.hBar : CP.hSat
        GuiUpdateFocusedSliders()
    }
    if (CP.drag != 2)
        ClrPick_LeaveBlackWhite()
    DllCall("SetCapture", "UPtr", CP.hGui)
    ClrPick_DragTo()
    return 0
}

; The keys of the sliders: a step past one end goes to the other end.
ClrPick_BarKey(hBar, vk) {
    local
    static steps := {33: 5, 34: -5, 37: -1, 38: 1, 39: 1, 40: -1}      ; VK_PRIOR, VK_NEXT, VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN
    CP := ClrPick_State()
    isSat := (hBar = CP.hSat)
    step := steps.HasKey(vk) ? steps[vk] : 0
    v := Round((isSat ? CP.s : CP.l) * 100)
    if (step > 0)
        v := (v >= 100) ? 0 : Min(v + step, 100)
    else if (step < 0)
        v := (v <= 0) ? 100 : Max(v + step, 0)
    else if (vk = 35)                                      ; VK_END
        v := 100
    else if (vk = 36)                                      ; VK_HOME
        v := 0
    else if (vk = 8 || vk = 46)                            ; VK_BACK, VK_DELETE: the sliders' defaults
        v := isSat ? 100 : 50
    else
        return
    if isSat {
        ClrPick_LeaveBlackWhite()
        ClrPick_SetHSL(CP.h, v / 100, CP.l)
    } else
        ClrPick_SetHSL(CP.h, CP.s, v / 100)
    ClrPick_Apply()
    return 0
}

; On black and white, the wheel and the saturation bar would seem to do nothing.
ClrPick_LeaveBlackWhite() {
    local
    CP := ClrPick_State()
    if (CP.l < 0.01 || CP.l > 0.99)
        CP.l := 0.5
}

; Is this point of the screen on that bar?
ClrPick_OnBar(hBar, x, y) {
    local
    rc := Gdi_GetWindowRect(hBar, w, h, 0)
    return (x >= rc.x1 && x < rc.x2 && y >= rc.y1 && y < rc.y2)
}

; Is this point of the wheel's bitmap on the wheel itself?
ClrPick_OnDisc(x, y) {
    local
    CP := ClrPick_State()
    dx := x - CP.wCX, dy := y - CP.wCY
    return (dx * dx + dy * dy <= (CP.wR + 3) * (CP.wR + 3))
}

; Is the mouse on no control, or in a free corner of the wheel's bitmap?
ClrPick_OnEmptyArea(hCtrl) {
    local
    CP := ClrPick_State()
    if (hCtrl = "")
        return true
    if (hCtrl + 0 != CP.hWheel)
        return false
    ClrPick_MouseOnWheel(x, y)
    return !(ClrPick_OnDisc(x, y) || ClrPick_OnSquares(x, y))
}

; The mouse position in the wheel's bitmap.
ClrPick_MouseOnWheel(ByRef x, ByRef y) {
    local
    CP := ClrPick_State()
    VarSetCapacity(pt, 8, 0)
    DllCall("GetCursorPos", "UPtr", &pt)
    rc := Gdi_GetWindowRect(CP.hWheel, w, h, 0)
    x := NumGet(pt, 0, "Int") - rc.x1
    y := NumGet(pt, 4, "Int") - rc.y1
}

; Is this point of the wheel's bitmap on one of the two color squares?
ClrPick_OnSquares(x, y) {
    local
    CP := ClrPick_State()
    if (CP.rgb2 = "")
        return false
    n := CP.pvSize, o := CP.pvOff, y -= CP.wH - n - o
    return (x >= 0 && y >= 0 && x < n && y < n) || (x >= o && y >= o && x < n + o && y < n + o)
}

ClrPick_OnMouseMove(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    if !CP.drag {
        if (hwnd = CP.hGui) {
            ClrPick_MouseOnWheel(x, y)
            ClrPick_HoverSquares(ClrPick_OnSquares(x, y))
        }
        return
    }
    if !(wParam & 1) {                                     ; MK_LBUTTON gone: button-up was missed
        ClrPick_EndDrag()
        return
    }
    ClrPick_DragTo()
    return 0
}

ClrPick_OnMouseLeave(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if (IsObject(CP) && CP.ready && hwnd = CP.hGui)
        ClrPick_HoverSquares(false)
}

; With the mouse on them, the color squares show their colors opaque.
ClrPick_HoverSquares(on) {
    local
    CP := ClrPick_State()
    if (on = CP.hover)
        return
    CP.hover := on
    if (on) {
        VarSetCapacity(tme, 24, 0)                         ; TRACKMOUSEEVENT
        NumPut(24, tme, 0, "UInt")
        NumPut(2, tme, 4, "UInt")                          ; TME_LEAVE
        NumPut(CP.hGui, tme, 8, "UPtr")
        DllCall("TrackMouseEvent", "UPtr", &tme)
    }
    ClrPick_DrawWheel()
}

ClrPick_OnLButtonUp(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.drag)
        return
    ClrPick_DragTo()
    ClrPick_EndDrag()
    return 0
}

ClrPick_OnCaptureChanged(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if (IsObject(CP) && CP.drag && lParam != CP.hGui)
        CP.drag := 0
}

ClrPick_EndDrag() {
    local
    CP := ClrPick_State()
    CP.drag := 0
    DllCall("ReleaseCapture")
}

ClrPick_DragTo() {
    local
    CP := ClrPick_State()
    VarSetCapacity(pt, 8, 0)
    DllCall("GetCursorPos", "UPtr", &pt)
    if (CP.drag = 1) {
        rc := Gdi_GetWindowRect(CP.hWheel, rw, rh, 0)
        dx := NumGet(pt, 0, "Int") - rc.x1 - CP.wCX
        dy := NumGet(pt, 4, "Int") - rc.y1 - CP.wCY
        d := Sqrt(dx * dx + dy * dy)
        if (d < 1.5)                                       ; the centre: pure grey, hue kept
            ClrPick_SetHSL(CP.h, 0, CP.l)
        else {
            h := DllCall("msvcrt\atan2", "Double", -dy, "Double", dx, "CDecl Double") * 57.29577951308232
            ClrPick_SetHSL(h < 0 ? h + 360 : h, d > CP.wR ? 1 : d / CP.wR, CP.l)
        }
    } else if (CP.drag = 3) {
        rc := Gdi_GetWindowRect(CP.hSat, rw, rh, 0)
        s := (NumGet(pt, 0, "Int") - rc.x1 - CP.satLo) / (CP.satHi - CP.satLo)
        ClrPick_SetHSL(CP.h, s < 0 ? 0 : s > 1 ? 1 : s, CP.l)
    } else {
        rc := Gdi_GetWindowRect(CP.hBar, rw, rh, 0)
        l := 1 - (NumGet(pt, 4, "Int") - rc.y1 - CP.bTop) / (CP.bBot - CP.bTop)
        ClrPick_SetHSL(CP.h, CP.s, l < 0 ? 0 : l > 1 ? 1 : l)
    }
    ClrPick_Apply()
}

; ======================================================================================
;  Drawing (GDI)
; ======================================================================================

ClrPick_ClientSize(hwnd, ByRef w, ByRef h) {
    local
    VarSetCapacity(rc, 16, 0)
    DllCall("GetClientRect", "UPtr", hwnd, "UPtr", &rc)
    w := NumGet(rc, 8, "Int"), h := NumGet(rc, 12, "Int")
}

; Top-left corner of a control in its parent's client pixels.
ClrPick_ClientPos(hParent, hCtrl, ByRef x, ByRef y) {
    local
    rc := Gdi_GetWindowRect(hCtrl, w, h, 0)
    Gdi_ScreenToClient(hParent, rc.x1, rc.y1, x, y)
}

ClrPick_MakeBitmap(w, h) {
    local
    hdcScr := Gdi_GetDC()
    hbm := Gdi_CreateCompatibleBitmap(hdcScr, w, h)
    Gdi_ReleaseDC(hdcScr)
    return hbm
}

; Write one TRIVERTEX (x, y, 16-bit R G B A) for GradientFill.
ClrPick_Vertex(ByRef buf, i, x, y, rgb) {
    local
    o := i * 16
    NumPut(x, buf, o, "Int"), NumPut(y, buf, o + 4, "Int")
    NumPut(((rgb >> 16) & 255) << 8, buf, o + 8, "UShort"), NumPut(((rgb >> 8) & 255) << 8, buf, o + 10, "UShort")
    NumPut((rgb & 255) << 8, buf, o + 12, "UShort"), NumPut(0, buf, o + 14, "UShort")
}

; The HSL wheel at 50 % lightness: grey in the centre, the pure hues on the rim, red at
; 3 o'clock and the hue running anti-clockwise. The body is a fan of 360 gradient
; triangles drawn by a single GradientFill call (RGB is linear along both hue and
; saturation, so that is exact). GDI cannot anti-alias, so the few pixels on the rim are
; then computed one by one and blended into the background.
ClrPick_MakeWheel(w, h, r, hbrBg, bg) {
    local
    static n := 360
    cx := w / 2, cy := h / 2
    hbm := ClrPick_MakeBitmap(w, h)
    hdc := Gdi_CreateCompatibleDC()
    ob  := Gdi_SelectObject(hdc, hbm)
    Gdi_FillRectangle(hdc, 0, 0, w, h, hbrBg)

    VarSetCapacity(vtx, 16 * (n + 1), 0), VarSetCapacity(tri, 12 * n, 0)
    ClrPick_Vertex(vtx, 0, Round(cx), Round(cy), 0x808080)
    Loop %n% {
        deg := (A_Index - 1) * 360 / n, a := deg * 0.0174532925199433
        ClrPick_Vertex(vtx, A_Index, Round(cx + r * Cos(a)), Round(cy - r * Sin(a)), ClrPick_HSL2RGB(deg, 1, 0.5))
        o := (A_Index - 1) * 12
        NumPut(0, tri, o, "UInt"), NumPut(A_Index, tri, o + 4, "UInt"), NumPut(A_Index = n ? 1 : A_Index + 1, tri, o + 8, "UInt")
    }
    Gdi_GradientFill(hdc, &vtx, n + 1, &tri, n, 2)  ; GRADIENT_FILL_TRIANGLE

    ri := r - 2, ro := r + 2, y := Floor(cy - ro)          ; the rim: a ring 4 pixels wide
    Loop % Ceil(2 * ro) + 1 {
        dy := y + 0.5 - cy
        if (Abs(dy) < ro) {
            xo := Sqrt(ro * ro - dy * dy)
            if (Abs(dy) < ri) {
                xi := Sqrt(ri * ri - dy * dy)
                ClrPick_WheelSpan(hdc, Floor(cx - xo), Ceil(cx - xi), y, cx, cy, r, bg)
                ClrPick_WheelSpan(hdc, Floor(cx + xi), Ceil(cx + xo), y, cx, cy, r, bg)
            } else
                ClrPick_WheelSpan(hdc, Floor(cx - xo), Ceil(cx + xo), y, cx, cy, r, bg)
        }
        y += 1
    }
    Gdi_SelectObject(hdc, ob), Gdi_DeleteDC(hdc)
    return hbm
}

; Pixels xa..xb of row y: the exact wheel color, weighted by how much of the pixel lies
; inside the circle. bg is the background as 0xRRGGBB.
ClrPick_WheelSpan(hdc, xa, xb, y, cx, cy, r, bg) {
    local
    dy := y + 0.5 - cy, x := xa
    Loop % xb - xa + 1 {
        dx := x + 0.5 - cx, d := Sqrt(dx * dx + dy * dy), cov := r - d + 0.5
        if (cov <= 0)
            c := bg
        else {
            deg := DllCall("msvcrt\atan2", "Double", -dy, "Double", dx, "CDecl Double") * 57.29577951308232
            c := ClrPick_HSL2RGB(deg < 0 ? deg + 360 : deg, d < r ? d / r : 1, 0.5)
            if (cov < 1)
                c := ClrPick_Mix(c, bg, cov)
        }
        Gdi_SetPixel(hdc, x, y, ClrPick_BGR(c), 1)       ; 1 = SetPixelV
        x += 1
    }
}

; Copy the wheel into the bitmap the Picture control shows, then add the color squares in
; the bottom-left corner and the dot.
ClrPick_DrawWheel() {
    local
    CP := ClrPick_State()
    rad := CP.h * 0.0174532925199433
    f := Mod(CP.mk, 1)                                     ; 0.5 for a dot of an odd size
    x := Round(CP.wCX + CP.s * CP.wR * Cos(rad) - f) + f, y := Round(CP.wCY - CP.s * CP.wR * Sin(rad) - f) + f
    key := x "|" y "|" CP.rgb "|" Round(CP.a * 255) "|" CP.rgb2 "|" Round(CP.a2 * 255) "|" CP.hover
    if (key == CP.wKey)
        return
    CP.wKey := key
    hdcS := Gdi_CreateCompatibleDC()
    hdcD := Gdi_CreateCompatibleDC()
    obS  := Gdi_SelectObject(hdcS, CP.hbmWheel)
    obD  := Gdi_SelectObject(hdcD, CP.hbmWheelD)
    Gdi_BitBlt(hdcD, 0, 0, CP.wW, CP.wH, hdcS, 0, 0)

    n := CP.pvSize, o := (CP.rgb2 = "") ? 0 : CP.pvOff
    if (o)
        ClrPick_ColorSquare(hdcD, o, CP.wH - n, CP.rgb2, CP.hover ? 1 : CP.a2)
    ClrPick_ColorSquare(hdcD, 0, CP.wH - n - o, CP.rgb, CP.hover ? 1 : CP.a)
    ClrPick_Dot(hdcD, x, y)
    Gdi_SelectObject(hdcS, obS), Gdi_SelectObject(hdcD, obD)
    Gdi_DeleteDC(hdcS), Gdi_DeleteDC(hdcD)
    Gdi_RedrawWindow(CP.hWheel, 0x101)                     ; INVALIDATE | UPDATENOW
}

; A color with opacity a (0..1) over a checkerboard, in a grey frame.
ClrPick_ColorSquare(hdc, x, y, rgb, a) {
    local
    CP := ClrPick_State()
    n := CP.pvSize, c := CP.pvCell
    Gdi_FillRectangle(hdc, x, y, n, n, Gdi_GetStockObject(2))                    ; GRAY_BRUSH frame
    hbr := Gdi_CreateSolidBrush(ClrPick_BGR(ClrPick_Mix(rgb, 0xFFFFFF, a)))
    Gdi_FillRectangle(hdc, x + 1, y + 1, n - 2, n - 2, hbr)                      ; over the white checks
    Gdi_DeleteObject(hbr)
    if (a >= 1)
        return
    hbr := Gdi_CreateSolidBrush(ClrPick_BGR(ClrPick_Mix(rgb, 0xB0B0B0, a)))      ; over the grey checks
    Loop 25 {
        col := Mod(A_Index - 1, 5), row := (A_Index - 1) // 5
        if ((col + row) & 1)
            Gdi_FillRectangle(hdc, x + 1 + col * c, y + 1 + row * c, c, c, hbr)
    }
    Gdi_DeleteObject(hbr)
}

; The dot of the wheel and of the bars: a white ring with a black edge on both sides.
ClrPick_Dot(hdc, x, y) {
    local
    CP := ClrPick_State()
    ro := CP.mk - CP.mkE, ri := ro - 2 * CP.mkW
    ClrPick_Ring(hdc, x, y, CP.mk, ri - CP.mkE, Gdi_GetStockObject(4))       ; BLACK_BRUSH
    ClrPick_Ring(hdc, x, y, ro, ri, Gdi_GetStockObject(0))                   ; WHITE_BRUSH
}

; Fill the ring between the circles of radius ri (kept clear) and ro around x, y.
; Regions give a clean solid ring; wide GDI pens leave ragged circles.
ClrPick_Ring(hdc, x, y, ro, ri, hbr) {
    local
    hOut := Gdi_CreateEllipticRegion(x - ro, y - ro, x + ro + 1, y + ro + 1)
    hIn  := Gdi_CreateEllipticRegion(x - ri, y - ri, x + ri + 1, y + ri + 1)
    Gdi_CombineRegion(hOut, hOut, hIn, 4) ; RGN_DIFF
    Gdi_FillRegion(hdc, hOut, hbr)
    Gdi_DeleteObject(hOut), Gdi_DeleteObject(hIn)
}

; The control with the focus gets or loses it only after this message.
ClrPick_OnActivate(wParam, lParam, msg, hwnd) {
    local
    CP := ClrPick_State()
    if (IsObject(CP) && hwnd = CP.hGui)
        SetTimer, ClrPick_FocusFrames, -50
}

; Frame the bar that has the keyboard focus, if any.
ClrPick_FocusFrames() {
    local
    CP := ClrPick_State()
    if !(IsObject(CP) && CP.ready)
        return
    ClrPick_DrawBar()
    ClrPick_DrawSat()
}

; The border of a focused bar: grey outside, black inside.
ClrPick_FocusFrame(hdc, w, h) {
    local
    t := Round(A_ScreenDPI / 96)
    Loop % 2 * t {
        i := A_Index - 1
        Gdi_FrameRectangle(hdc, i, i, w - 2 * i, h - 2 * i, Gdi_GetStockObject((i < t) ? 2 : 4))     ; GRAY_BRUSH, BLACK_BRUSH
    }
}

; Lightness bar: white -> the current hue/saturation at 50 % -> black. The ends are plain
; white and black, so the dot stays inside and shows its exact shade.
ClrPick_DrawBar() {
    local
    CP := ClrPick_State()
    isFoc := (DllCall("GetFocus", "UPtr") = CP.hBar)
    key := Round(CP.h, 2) "|" Round(CP.s, 4) "|" Round(CP.l, 4) "|" isFoc
    if (key == CP.barKey)
        return
    CP.barKey := key
    w := CP.bW, h := CP.bH, mid := h // 2
    hdc := Gdi_CreateCompatibleDC()
    ob  := Gdi_SelectObject(hdc, CP.hbmBar)
    Gdi_FillRectangle(hdc, 0, 0, w, h, Gdi_GetStockObject(2))                ; GRAY_BRUSH frame
    Gdi_FillRectangle(hdc, 1, 1, w - 2, mid - 1, Gdi_GetStockObject(0))      ; WHITE_BRUSH
    Gdi_FillRectangle(hdc, 1, mid, w - 2, h - 1 - mid, Gdi_GetStockObject(4)) ; BLACK_BRUSH

    rgbMid := ClrPick_HSL2RGB(CP.h, CP.s, 0.5)
    VarSetCapacity(vtx, 64, 0), VarSetCapacity(mesh, 16, 0)
    ClrPick_Vertex(vtx, 0, 1, Floor(CP.bTop), 0xFFFFFF), ClrPick_Vertex(vtx, 1, w - 1, mid, rgbMid)
    ClrPick_Vertex(vtx, 2, 1, mid, rgbMid),              ClrPick_Vertex(vtx, 3, w - 1, Ceil(CP.bBot), 0x000000)
    NumPut(0, mesh, 0, "UInt"), NumPut(1, mesh, 4, "UInt"), NumPut(2, mesh, 8, "UInt"), NumPut(3, mesh, 12, "UInt")
    Gdi_GradientFill(hdc, &vtx, 4, &mesh, 2, 1)  ; GRADIENT_FILL_RECT_V

    if (isFoc)
        ClrPick_FocusFrame(hdc, w, h)
    ClrPick_Dot(hdc, w / 2, CP.bTop + Round((1 - CP.l) * (CP.bBot - CP.bTop)))
    Gdi_SelectObject(hdc, ob), Gdi_DeleteDC(hdc)
    Gdi_RedrawWindow(CP.hBar, 0x101)                       ; INVALIDATE | UPDATENOW
}

; Saturation bar: grey -> the current hue, both at 50 % lightness.
ClrPick_DrawSat() {
    local
    CP := ClrPick_State()
    isFoc := (DllCall("GetFocus", "UPtr") = CP.hSat)
    key := Round(CP.h, 2) "|" Round(CP.s, 4) "|" isFoc
    if (key == CP.satKey)
        return
    CP.satKey := key
    w := CP.satW, h := CP.satH, rgb := ClrPick_HSL2RGB(CP.h, 1, 0.5)
    hdc := Gdi_CreateCompatibleDC()
    ob  := Gdi_SelectObject(hdc, CP.hbmSat)
    Gdi_FillRectangle(hdc, 0, 0, w, h, Gdi_GetStockObject(2))                ; GRAY_BRUSH frame and left end
    hbr := Gdi_CreateSolidBrush(ClrPick_BGR(rgb))
    Gdi_FillRectangle(hdc, w - h, 1, h - 1, h - 2, hbr)
    Gdi_DeleteObject(hbr)

    VarSetCapacity(vtx, 32, 0), VarSetCapacity(mesh, 8, 0)
    ClrPick_Vertex(vtx, 0, Floor(CP.satLo), 1, 0x808080), ClrPick_Vertex(vtx, 1, Ceil(CP.satHi), h - 1, rgb)
    NumPut(1, mesh, 4, "UInt")
    Gdi_GradientFill(hdc, &vtx, 2, &mesh, 1, 0)  ; GRADIENT_FILL_RECT_H

    if (isFoc)
        ClrPick_FocusFrame(hdc, w, h)
    ClrPick_Dot(hdc, CP.satLo + Round(CP.s * (CP.satHi - CP.satLo)), h / 2)
    Gdi_SelectObject(hdc, ob), Gdi_DeleteDC(hdc)
    Gdi_RedrawWindow(CP.hSat, 0x101)                       ; INVALIDATE | UPDATENOW
}

; ======================================================================================
;  Color math and parsing
; ======================================================================================

; 0xRRGGBB <-> COLORREF (0xBBGGRR), the byte order GDI wants.
ClrPick_BGR(rgb) {
    local
    return ((rgb & 255) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 255)
}

; Color c laid over color bg with weight t (0..1); all 0xRRGGBB.
ClrPick_Mix(c, bg, t) {
    local
    return (Round(((c >> 16) & 255) * t + ((bg >> 16) & 255) * (1 - t)) << 16)
         | (Round(((c >> 8) & 255) * t + ((bg >> 8) & 255) * (1 - t)) << 8)
         |  Round((c & 255) * t + (bg & 255) * (1 - t))
}

; h in degrees, s and l in 0..1  ->  0xRRGGBB
ClrPick_HSL2RGB(h, s, l) {
    local
    h := Mod(h, 360)
    if (h < 0)
        h += 360
    c := (1 - Abs(2 * l - 1)) * s, hp := h / 60, x := c * (1 - Abs(Mod(hp, 2) - 1)), m := l - c / 2
    if (hp < 1)
        r := c, g := x, b := 0
    else if (hp < 2)
        r := x, g := c, b := 0
    else if (hp < 3)
        r := 0, g := c, b := x
    else if (hp < 4)
        r := 0, g := x, b := c
    else if (hp < 5)
        r := x, g := 0, b := c
    else
        r := c, g := 0, b := x
    return (Round((r + m) * 255) << 16) | (Round((g + m) * 255) << 8) | Round((b + m) * 255)
}

; 0xRRGGBB -> h (degrees), s, l (0..1). h is left as it was for greys, and s as well for
; black and white, so the caller's previous hue/saturation survive.
ClrPick_RGB2HSL(rgb, ByRef h, ByRef s, ByRef l) {
    local
    r := ((rgb >> 16) & 255) / 255, g := ((rgb >> 8) & 255) / 255, b := (rgb & 255) / 255
    mx := (r > g) ? (r > b ? r : b) : (g > b ? g : b)
    mn := (r < g) ? (r < b ? r : b) : (g < b ? g : b)
    l := (mx + mn) / 2, d := mx - mn
    if (d = 0) {
        if (l > 0 && l < 1)
            s := 0
        return
    }
    s := d / (1 - Abs(2 * l - 1))
    if (mx = r)
        h := 60 * ((g - b) / d)
    else if (mx = g)
        h := 60 * ((b - r) / d + 2)
    else
        h := 60 * ((r - g) / d + 4)
    if (h < 0)
        h += 360
}

; Hex text -> 0xRRGGBB, or "" if it is not a color. Accepts "RRGGBB" and "RRGGBBAA",
; with "#" or "0x" in front if you like, plus "RGB" and "RGBA" when allowShort is true.
; alpha receives 0..255, or "" when the text carries no alpha.
ClrPick_Parse(str, ByRef alpha, allowShort := true) {
    local
    alpha := ""
    str := RegExReplace(Trim(str), "i)^(#|0x)")
    if (allowShort && RegExMatch(str, "i)^[0-9a-f]{3,4}$"))
        str := RegExReplace(str, "(.)", "$1$1")            ; F80 -> FF8800
    if !RegExMatch(str, "i)^[0-9a-f]{6}([0-9a-f]{2})?$")
        return ""
    if (StrLen(str) = 8) {
        alpha := "0x" . SubStr(str, 7)       ; (v1: only a variable holding "0x.." counts as a number)
        alpha += 0
    }
    str := "0x" . SubStr(str, 1, 6)
    return str + 0
}

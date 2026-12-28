; module-interface.ahk - the QPV user-interface module: main window, viewport
; windows, menu bar, input handlers, taskbar integration.
;
; Initializers run at start-up: initInterfaceModule() is called once, before BuildGUI()
; from quick-picto-viewer.ahk

Global PicOnGUI1, PicOnGUI2a, PicOnGUI2b, PicOnGUI2c, PicOnGUI3, ImgAnnoBox, ImgHistoBox, ImgInfoBox, ImgNavBox, OSDmsgsLine
     , picVscroll, picHscroll, hPic0, hPic1, hPic2, hPic3, hPic4, hPic5, hPic6, hPic7, hPic8, hPic9, hPic10, hPic11
     , hFlyOut, hFlyBtn1, hFlyBtn2, hFlyBtn3, menuArray := [], menuTotalIndex := 0
     , menusflyOutVisible := 0, wasMenuFlierCreated := 0, lastContextMenuZeit := 1, defaultTempBtnDisplay := 4000
     , taskBarUI, groppedFiles := [], LbtnDwn := 0, penPressureRaw := 0, hasPenPressureAPI
     , canCancelImageLoad := 0, mustAbandonCurrentOperations := 0, userPendingAbortOperations := 0
     , lastCloseInvoked := -1, lastDoubleClickZeit := 1, lastMouseLeave := 1, lastSwipeZeitGesture := 1
     , lastWinStatus := "", lastZeitPanCursor := 1, lastZeitToolTip := 1, statusBarTooltipVisible := 0, doNormalCursor := 1
     , prevFullIMGload := 1, popupRootSeen, barMenuSession := 0, PrevGuiSizeEvent := 0
     , menuJITmap := {}, menuJITlist := [], hLLmouseHook := 0, menuLoopActive := 0, uiMenuReaderLastMsg := "", slideShowCadence := 9000
     , flyoutAnchorMenu := 0, lastLongOperationStart := 1, menuRButtonEaten := 0, menuReaderOSDdeadline := 0

initInterfaceModule() {
   ; input handlers. Module-only message numbers first:
   OnMessage(0x2a3, "WM_MOUSELEAVE")
   OnMessage(0x205, "WM_RBUTTONUP")
   OnMessage(0x207, "WM_MBUTTONDOWN")
   OnMessage(0x047, "WM_WINDOWPOSCHANGED") ; window moving
   OnMessage(0x06, "activateMainWin")   ; WM_ACTIVATE
   OnMessage(0x08, "activateMainWin")   ; WM_KILLFOCUS
   OnMessage(0x0A1, "uiWM_NCLBUTTONDOWN") ; WM_NCLBUTTONDOWN (title-bar close button)
   OnMessage(0x112, "uiWM_SYSCOMMAND")    ; WM_SYSCOMMAND (SC_CLOSE from sysmenu/taskbar)
   OnMessage(0x010, "uiWM_CLOSE")         ; WM_CLOSE
   OnMessage(0x233, "uiWM_DROPFILES")     ; WM_DROPFILES

   ; pen pressure [requires Windows 8 or newer].
   ; Critical - see pumpPenMessages() / getBrushPenPressure().
   hasPenPressureAPI := DllCall("GetProcAddress", "UPtr", DllCall("GetModuleHandle", "Str", "user32", "UPtr"), "AStr", "GetPointerPenInfo", "UPtr") ? 1 : 0
   If (hasPenPressureAPI=1)
   {
      OnMessage(0x0245, "WM_PENpressure")  ; WM_POINTERUPDATE
      OnMessage(0x0246, "WM_PENpressure")  ; WM_POINTERDOWN
      OnMessage(0x0247, "WM_PENpressure")  ; WM_POINTERUP
      OnMessage(0x024A, "WM_PENpressure")  ; WM_POINTERLEAVE
   }

   ; keystroke-beep suppression for 0x101-0x103 and 0x105-0x108
   Loop, 9
   {
      If (A_Index=1 || A_Index=5)  ; 0x100 WM_KEYDOWN / 0x104 WM_SYSKEYDOWN
         Continue
      OnMessage(255+A_Index, "PreventKeyPressBeep")
   }

   ; permanent WH_CALLWNDPROC hook to handle menus
   uiInstallSentMsgHook()

   ; composed dispatchers
   OnMessage(0x100, "dispatchKeyDown")
   OnMessage(0x104, "dispatchKeyDown")
   OnMessage(0x200, "dispatchMouseMove")
   OnMessage(0x201, "dispatchLButtonDown")
   OnMessage(0x202, "dispatchLButtonUp")
   OnMessage(0x203, "dispatchLButtonDbl")
   OnMessage(0x20A, "dispatchMouseWheel")
   OnMessage(0x20E, "dispatchMouseWheel")
}

; THREAD INPUT ROUTING:
; Before the merge, I was using AHK-H.
; The main AHK thread and another thread for the interface.
; Each thread received messages only for its own windows.
;
; The six dispatchers below preserve that "universe" by routing the messages 
; to their corresponding windows/GUIs as it previously was.

isUIrootWin(hwnd) {
   root := DllCall("user32\GetAncestor", "UPtr", hwnd, "UInt", 2, "UPtr")  ; GA_ROOT
   Return isVarEqualTo(root, PVhwnd, hGDIwin, hGDIthumbsWin, hGDIinfosWin, hGDIselectWin, hGuiTip, hFlyOut)
}

dispatchKeyDown(wP, lP, msg, hwnd) {
   If isUIrootWin(hwnd)
      Return uiWM_KEYDOWN(wP, lP, msg, hwnd)
   Return WM_KEYDOWN(wP, lP, msg, hwnd)
}

dispatchMouseMove(wP, lP, msg, hwnd) {
   If isUIrootWin(hwnd)
      Return uiWM_MOUSEMOVE(wP, lP, msg, hwnd)
   Return WM_MOUSEMOVE(wP, lP, msg, hwnd)
}

dispatchLButtonDown(wP, lP, msg, hwnd) {
   If isUIrootWin(hwnd)
      Return uiWM_LBUTTONDOWN(wP, lP, msg, hwnd)
   Return WM_LBUTTONdown(wP, lP, msg, hwnd)
}

dispatchLButtonUp(wP, lP, msg, hwnd) {
   If isUIrootWin(hwnd)
      Return uiWM_LBUTTONUP(wP, lP, msg, hwnd)
   Return WM_LBUTTONup(wP, lP, msg, hwnd)
}

dispatchLButtonDbl(wP, lP, msg, hwnd) {
   If isUIrootWin(hwnd)
      Return WM_LBUTTON_DBL(wP, lP, msg, hwnd)
   Return OnLButtonDblClk(wP, lP, msg, hwnd)
}

dispatchMouseWheel(wP, lP, msg, hwnd) {
   If (AnyWindowOpen=64 && panelWinCollapsed=1 && msg=0x20A && wheelBrushWidget(wP))   ; WM_MOUSEWHEEL
      Return 0

   If isUIrootWin(hwnd)
      Return WM_MOUSEWHEEL(wP, lP, msg, hwnd)
   Return adjustWheelNumbersEditFields(wP, lP, msg)  ; it declares 3 params [the loader enforces arity on direct calls; monitors never did]
}

uiMenuNameForBuilder(suffix) {
; every InvokeMenuBar<suffix> function builds one named menu
; and then it is displayed using showThisMenu()
; this list mpps InvokeMenuBar* function suffixes to their ahk menu names.
; see also BuildMenuBar() to learn more

   Static mapu := {"File":"pvMenuBarFile", "Edit":"pvMenuBarEdit", "Selection":"pvMenuBarSelection"
      , "Image":"pvMenuBarImage", "Captions":"PVsounds", "Slides":"PVslide", "Find":"pvMenuBarFind"
      , "List":"pvMenuBarList", "Sort":"PVsort", "Navigate":"PVnav", "View":"PVview"
      , "Interface":"PvUIprefs", "Settings":"PVprefs", "Help":"PVhelp"
      , "EditorFile":"pvMenuBarFile", "EditorSelection":"PVselv", "EditorTools":"PVlTools"
      , "AlphaMask":"PValpha", "VectorFile":"pvMenuBarFile", "VectorEdit":"pvMenuBarEdit"
      , "VectorSelection":"pvMenuBarSelection", "VectorView":"pvMenuBarView", "VectorInterface":"PvUIprefs"}
   Return mapu.HasKey(suffix) ? mapu[suffix] : ""
}

uiInstallSentMsgHook() {
; Installs the WH_CALLWNDPROC hook that feeds the menu machinery and picks its
; PROCEDURE: the native one is in qpvmain.dll.
;    WH_CALLWNDPROC hook is registered via qpvHookSentMessages().
;    uiCallWndProcWork() is registered as a callback to the DLL and the function is
;    invoked for the 4 four menu WM messages.
; fallback: all in AHK. registered callback for uiCallWndProc() using SetWindowsHookEx().

   Static cbSentMsg := 0, cbCWP := 0, nativeHook := 0, missingLogged := 0, hCWPhook := 0
   If (nativeHook=1)
      Return

   If qpvMainDll
   {
      fnAddr := DllCall("GetProcAddress", "UPtr", qpvMainDll, "AStr", "qpvHookSentMessages", "UPtr")
      If fnAddr
      {
         If !cbSentMsg
            cbSentMsg := RegisterCallback("uiCallWndProcWork", "F", 4)  ; without the count, the optional hwnd is never passed
         VarSetCapacity(msgList, 20, 0)
         NumPut(0x117, msgList, 0, "UInt")   ; WM_INITMENUPOPUP - JIT dropdown rebuild
         NumPut(0x11F, msgList, 4, "UInt")   ; WM_MENUSELECT - reader tracking, flyout
         NumPut(0x211, msgList, 8, "UInt")   ; WM_ENTERMENULOOP - session start
         NumPut(0x212, msgList, 12, "UInt")  ; WM_EXITMENULOOP - session end
         NumPut(0x85EE, msgList, 16, "UInt") ; install-time probe [WM_APP range, nothing else uses it]
         If hCWPhook
         {
            ; the script procedure carried the menus until now; no message can be
            ; delivered between these two calls [nothing here pumps]
            DllCall("UnhookWindowsHookEx", "UPtr", hCWPhook)
            hCWPhook := 0
         }

         hCWPhook := DllCall("qpvmain.dll\qpvHookSentMessages", "UPtr", cbSentMsg, "UPtr", &msgList, "Int", 5, "UPtr")
         If hCWPhook
         {
            ; the probe carries its own acknowledgement slot as lParam: the native
            ; procedure hands uiCallWndProcWork() the sent message's lParam untouched
            ; and the probe branch writes 1 into it, all inside this SendMessageW
            VarSetCapacity(probeAck, 4, 0)
            DllCall("user32\SendMessageW", "UPtr", A_ScriptHwnd, "UInt", 0x85EE, "UPtr", 0, "UPtr", &probeAck, "UPtr")
            If (NumGet(probeAck, 0, "UInt")=1)
            {
               nativeHook := 1
               OutputDebug, % "QPV: MERGE: native CALLWNDPROC filter installed [qpvmain.dll] hook=" hCWPhook " - probe delivered"
               Return
            }
            OutputDebug, % "QPV: MERGE: native CALLWNDPROC filter did NOT deliver the probe [hook=" hCWPhook "] - removed, script hook procedure re-installed"
            DllCall("qpvmain.dll\qpvUnhookSentMessages")
            hCWPhook := 0
         } Else
            OutputDebug, % "QPV: MERGE: qpvHookSentMessages failed [LastError=" A_LastError "] - script hook procedure re-installed"
      } Else If (missingLogged!=1)
      {
         missingLogged := 1
         OutputDebug, % "QPV: MERGE: qpvmain.dll has no qpvHookSentMessages [rebuild the DLL] - script hook procedure in use"
      }
   }
   If hCWPhook
      Return

   If !cbCWP
      cbCWP := RegisterCallback("uiCallWndProc", "F")

   hCWPhook := DllCall("SetWindowsHookEx", "Int", 4, "UPtr", cbCWP, "UPtr", 0, "UInt", DllCall("GetCurrentThreadId"), "UPtr")
}

uiCallWndProc(nCode, wP, lP) {
; FALLBACK script hook procedure,in place only until qpvmain.dll is
; loaded. EVERY sent message [WM_SETCURSOR, WM_CTLCOLOR*, WM_COMMAND,
; WM_ACTIVATE...] of every window on this thread passes here and
; it is UNDESIRABLED. The fallback exists because I want to delay 
; the DLL init.

   If (nCode >= 0)
   {
      msg := NumGet(lP+0, 2*A_PtrSize, "UInt")
      If (msg=0x11F || msg=0x117 || msg=0x211 || msg=0x212)
         uiCallWndProcWork(msg, NumGet(lP+0, A_PtrSize, "UPtr"), NumGet(lP+0, 0, "UPtr"), NumGet(lP+0, 3*A_PtrSize, "UPtr"))
   }
   Return DllCall("user32\CallNextHookEx", "UPtr", 0, "Int", nCode, "UPtr", wP, "UPtr", lP, "UPtr")
}

uiCallWndProcWork(msg, wP, lP, hwnd:=0) {
; the four menu messages only, with the sent message's own wParam / lParam / hwnd
; [decoded by the native procedure, or by the fallback trampoline from the
; CWPSTRUCT]. Critical is saved and restored HERE, never in the trampoline:
; A_IsCritical is a built-in-variable read [RULE 2 above]. This function must
; return NOTHING - a non-empty string result would be copied back into the
; interrupted command's buffer by the trampoline's call line.
   Static hScript := A_ScriptHwnd + 0
   prevCrit := A_IsCritical
   Critical
   ; trace of every entry [DebugView]: which message, from which procedure, with
   ; which values, against the session state - the menus can only be diagnosed from
   ; here, no OnMessage monitor ever sees these messages [RULE 3]
   ; OutputDebug, % "QPV: MERGE: sent msg 0x" Format("{:X}", msg) " wP=" wP " lP=" lP " hwnd=" hwnd " loop=" menuLoopActive " bar=" barMenuSession
   If (msg=0x85EE)     ; the install-time probe of uiInstallSentMsgHook(): its lParam is the acknowledgement slot
   {
      If lP
         NumPut(1, lP+0, 0, "UInt")
      Critical, %prevCrit%
      Return 0
   }

   If uiFileDialogShown()  ; the menus of an open/save dialog belong to Windows
   {
      Critical, %prevCrit%
      Return 0
   }

   ; a regular panel ends only the menus owned by the main window [bar, system menu]; script
   ; popups are all owned by A_ScriptHwnd, showThisMenu() refuses the main window's ones
   If (whileLoopExec=1 || animGIFplaying=1 || slideShowRunning=1 || AnyWindowOpen && !imgEditPanelOpened && hwnd=PVhwnd || mustCaptureCloneBrush=1 || colorPickerModeNow>=1 || runningLongOperation=1 || imageLoading=1) && (msg!=0x212)
   {
      If (slideShowRunning=1 || animGIFplaying=1 || colorPickerModeNow=1)
         ProcessCriticalKeys("Enter")

      If (msg!=0x11F)
      {
         OutputDebug, % "QPV: MERGE: menu cancelled [busy] msg=0x" Format("{:X}", msg) " runningLongOperation=" runningLongOperation " imageLoading=" imageLoading " whileLoopExec=" whileLoopExec " mustCaptureCloneBrush=" mustCaptureCloneBrush " colorPickerModeNow=" colorPickerModeNow
         DllCall("user32\EndMenu")
      }
      Critical, %prevCrit%
      Return 0
   }

   ; the flyout goes only under the menus QPV raises: its popups are owned by the script's
   ; window, the bar's by PVhwnd; a control's own menu [an edit field's] is owned by the control
   ownMenu := (hwnd=hScript || hwnd=PVhwnd) ? 1 : 0
   If (msg=0x11F)      ; WM_MENUSELECT - sent to the owner during the modal loop
   {
      uiMenuSelectTrack(wP, lP, ownMenu)
   } Else If (msg=0x117) ; WM_INITMENUPOPUP - the message wParam is the HMENU about to display
   {
      hMinit := wP
      isMapped := (IsObject(menuJITmap) && menuJITmap.HasKey(hMinit)) ? 1 : 0
      ; ORDER-PROOFING: menu-BAR tracking can deliver the first INITMENUPOPUP
      ; BEFORE ENTERMENULOOP [TrackPopupMenu sends ENTER first], so when no loop
      ; is active yet the session type is inferred here: a mapped HMENU is a bar
      ; dropdown, anything else is a programmatic popup's root
      If (menuLoopActive!=1)
         barMenuSession := isMapped

      If (barMenuSession=1)
      {
         If isMapped
         {
            flyoutAnchorMenu := hMinit
            menusflyOutVisible := 0
         }
      } Else If (popupRootSeen!=1 && ownMenu=1)
      {
         popupRootSeen := 1
         flyoutAnchorMenu := hMinit
         menusflyOutVisible := 0
      }

      uiMenuBarJITrebuild(hMinit)
      If (ownMenu=1)
         uiStartMenuTimer()
   } Else If (msg=0x211) ; WM_ENTERMENULOOP - its wParam: 0 = menu bar tracking, 1 = TrackPopupMenu popup
      uiMenuLoopEnter(wP)
   Else If (msg=0x212) ; WM_EXITMENULOOP
      uiMenuLoopExit()
   Critical, %prevCrit%
   Return 0
}

uiFileDialogShown(newState:="") {
; set while an open/save dialog is shown: it runs on this thread, so its menus
; reach uiCallWndProcWork(). Returns the state from before the call.
   Static shown := 0
   prevState := shown
   If (newState!="")
      shown := newState
   Return prevState
}

uiMenuBarJITrebuild(hMenu) {
   Static busy := 0
   If (busy=1 || !IsObject(menuJITmap) || !menuJITmap.HasKey(hMenu))
   {
      ; OutputDebug, % "QPV: MERGE: menu JIT not run for hMenu=" hMenu " busy=" busy " mapped=" (IsObject(menuJITmap) ? menuJITmap.HasKey(hMenu) : "no-map")
      Return
   }

   If (barMenuSession!=1)
   {
      ; OutputDebug, % "QPV: MERGE: menu JIT skipped [popup session] " menuJITmap[hMenu]
      Return
   }

   busy := 1
   funcu := menuJITmap[hMenu]
   ; OutputDebug, % "QPV: MERGE: menu JIT rebuild " funcu
   If (VisibleQuickMenuSearchWin=1)
      Try closeQuickSearch()

   mouseTurnOFFtooltip()
   lastOtherWinClose := A_TickCount
   ; justBuild=1: refresh the dropdown content in place, no Menu-Show - the popup
   ; Windows is about to display IS this menu [the builders use DeleteAll, which
   ; keeps the HMENU alive - a whole-menu Delete would orphan the bar attachment]
   Try
   {
      If (funcu="InvokeMenuBarVectorView")
         InvokeMenuBarVectorView(0, 0, 1)   ; its 2nd parameter is modus, not justBuild
      Else
         %funcu%(0, 1)
   } Catch weh
      OutputDebug, % "QPV: MERGE: menu JIT rebuild FAILED for " funcu ": " weh.message
   busy := 0
}

uiMenuSelectTrack(mwParam, hMenuSel, ownMenu) {
   item := mwParam & 0xFFFF
   flags := (mwParam >> 16) & 0xFFFF
   If (flags=0xFFFF && !hMenuSel)  ; the menu was dismissed
      Return

   If (menusflyOutVisible!=1 && ownMenu=1)
      uiTryPlaceFlyout()

   If !hMenuSel
      Return

   VarSetCapacity(bufu, 520, 0)
   If (flags & 0x10)  ; MF_POPUP: the loword is the item POSITION
      DllCall("user32\GetMenuStringW", "UPtr", hMenuSel, "UInt", item, "UPtr", &bufu, "Int", 255, "UInt", 0x400)
   Else               ; otherwise the loword is the command id
      DllCall("user32\GetMenuStringW", "UPtr", hMenuSel, "UInt", item, "UPtr", &bufu, "Int", 255, "UInt", 0x000)

   lastContextMenuZeit := A_TickCount
   txt := StrGet(&bufu, "UTF-16")
   If !txt
      Return

   accel := ""
   If InStr(txt, "`t")
   {
      p := StrSplit(txt, "`t")
      txt := p[1], accel := p[2]
   }
   msgu := StrReplace(txt, "&")
   If (flags & 0x10)
      msgu .= " [submenu]"
   If (flags & 0x3)   ; MF_GRAYED / MF_DISABLED
      msgu .= " [unavailable]"
   If (flags & 0x8)   ; MF_CHECKED
      msgu .= " [checked]"
   If accel
      msgu .= "`nShortcut: " accel
   ; TRACK only - the announcement shows ON DEMAND, on right-click over the item
   ; [the LL hook's RButton branch], exactly like the old RButton reader hotkey;
   ; announcing on every highlight change flooded the OSD
   uiMenuReaderLastMsg := msgu
}

uiMenuLoopEnter(fromPopup:=0) {
   menuLoopActive := 1
   ; native WM_TIMER ticker for the menu session: the modal loop dispatches
   ; TIMERPROC-based timers [AHK's own timers never tick in there - probe p3], so
   ; this is what positions the flyout beside the open menu, the job the old 25ms
   ; AHK timer did from the second interpreter
   Static cbTick := 0
   barMenuSession := fromPopup ? 0 : 1
   menuRButtonEaten := menuReaderOSDdeadline := popupRootSeen := 0
   If !hLLmouseHook
   {
      Static cbLL := 0
      If !cbLL
         cbLL := RegisterCallback("uiMenuMouseLL", "F")
      hLLmouseHook := DllCall("SetWindowsHookEx", "Int", 14, "UPtr", cbLL, "UPtr", DllCall("GetModuleHandle", "UPtr", 0, "UPtr"), "UInt", 0, "UPtr")
   }
}

uiMenuLoopExit() {
   lastContextMenuZeit := A_TickCount
   menuRButtonEaten := menuReaderOSDdeadline := 0
   menuLoopActive := barMenuSession := 0
   uiMenuReaderLastMsg := ""
   flyoutAnchorMenu := 0
   uiStopMenuTimer()
   If hLLmouseHook
   {
      DllCall("user32\UnhookWindowsHookEx", "UPtr", hLLmouseHook)
      hLLmouseHook := 0
   }

   hideMenuFlyOut()
   mouseTurnOFFtooltip()
   ; self-healing pass, deferred until the loop is fully gone [timers work again]:
   ; re-resolve every bar attachment by NAME and repair any whose handle changed
   SetTimer, uiRefreshBarAttachments, -50
}

uiRefreshBarAttachments() {
; safety net for the shared attached menus: if anything recreated one
; of them under a NEW HMENU [historically: a popup parent's whole-delete
; recursively destroying attached submenus - fixed at the source in deleteMenus],
; the bar item would silently point at a dead handle and the JIT map would miss.
; This re-resolves each attachment by name, re-attaches changed ones [Menu-Add on
; an existing item label updates its submenu link] and rebuilds the JIT map.
; Normally a complete no-op; repairs are logged.
   If (!IsObject(menuJITlist) || !menuJITlist.Count() || menuLoopActive=1)
      Return

   newMap := {}
   repaired := 0
   Loop, % menuJITlist.Count()
   {
      builderFn := menuJITlist[A_Index]
      suffix := StrReplace(builderFn, "InvokeMenuBar")
      menaName := uiMenuNameForBuilder(suffix)
      hSub := 0
      Try hSub := MenuGetHandle(menaName)
      If !hSub
      {
         Menu, % menaName, Add, building the menu..., dummy
         Try hSub := MenuGetHandle(menaName)
      }
      If !hSub
         Continue
      If !menuJITmap.HasKey(hSub)
      {
         labelu := menuArray[A_Index, 3]
         If StrLen(labelu)
         {
            Try Menu, PVbar, Add, % labelu, % ":" menaName
            repaired++
         }
      }
      newMap[hSub] := builderFn
   }
   menuJITmap := newMap
   If (repaired)
      OutputDebug, % "QPV: MERGE: bar attachments repaired: " repaired
}

uiStartMenuTimer() {
   Static cb := 0
   If !cb
      cb := RegisterCallback("uiMenuTimerProc", "F")
   DllCall("user32\SetTimer", "UPtr", PVhwnd, "UPtr", 0xF17E, "UInt", 20, "UPtr", cb, "UPtr")
}

uiStopMenuTimer() {
   DllCall("user32\KillTimer", "UPtr", PVhwnd, "UPtr", 0xF17E)
}

uiMenuTimerProc(hwnd:=0, msg:=0, idEvent:=0, tickCount:=0) {
   prevCrit := A_IsCritical
   Critical
   If (menusflyOutVisible!=1)
      uiTryPlaceFlyout()
   If menusflyOutVisible
      uiStopMenuTimer()
   Critical, %prevCrit%
}

uiTryPlaceFlyout(anchor:=0) {
   If (menusflyOutVisible=1)
      Return

   If (AnyWindowOpen && !imgEditPanelOpened || drawingShapeNow=1 || ClrPick_IsActive())
   {
      uiStopMenuTimer()  ; no flyout while a regular panel is open, a vector shape is drawn or the colour picker is active
      Return
   }

   If anchor
      flyoutAnchorMenu := anchor

   a := 0
   If (flyoutAnchorMenu && DllCall("user32\IsWindow", "UPtr", flyoutAnchorMenu))
   {
      If DllCall("user32\IsWindowVisible", "UPtr", flyoutAnchorMenu)
         a := flyoutAnchorMenu
   } Else If flyoutAnchorMenu
   {
      WinGet, menuWins, List, % "ahk_class #32768 ahk_pid " QPVpid
      Loop, % menuWins
      {
         w := menuWins%A_Index%
         If !DllCall("user32\IsWindowVisible", "UPtr", w)
            Continue
         hm := DllCall("user32\SendMessageW", "UPtr", w, "UInt", 0x01E1, "UPtr", 0, "UPtr", 0, "UPtr") ; MN_GETHMENU
         If (hm = flyoutAnchorMenu)
         {
            a := w
            Break
         }
      }
   }
   If (!a && !flyoutAnchorMenu)
      a := uiVisibleMenuWin()
   If !a
      Return

   flyoutAnchorMenu := a
   If (wasMenuFlierCreated!=1)
      guiCreateMenuFlyout()

   WinGetPos, mX, mY, , Height, ahk_id %a%
   If (mX="" || Height="")
      Return

   lastOtherWinClose := A_TickCount
   lastContextMenuZeit := A_TickCount
   menusflyOutVisible := 1
   y := mY + Round(Height) + 2
   ; OutputDebug, % "QPV: MERGE: flyout placed x" mX " y" y " bar=" barMenuSession
   Gui, menuFlier: Show, AutoSize x%mX% y%y% NoActivate
}

autoTurnOffTooltipMenuReader() {
; timers do not work while a menu is invoked.
; this is called by the mouse hook, uiMenuMouseLL()
   If (menuReaderOSDdeadline && A_TickCount >= menuReaderOSDdeadline)
   {
      menuReaderOSDdeadline := 0
      If (mouseToolTipWinCreated=1)
         mouseTurnOFFtooltip()
   }
}

uiMenuMouseLL(nCode, wP, lP) {
; menu-scoped low-level mouse hook [probe p13]: while a menu of this process is
; visible, the wheel moves the highlight [eat the hardware event, post key-downs
; the modal loop consumes - p13 proved menus accept queue-posted key-downs] and
; RButton re-announces for the reader. Installed only between WM_ENTERMENULOOP
; and WM_EXITMENULOOP; the callback must stay minimal [system-wide hook budget].
; See the RULE above: one exit, Critical restored.
   prevCrit := A_IsCritical
   Critical
   r := ""
   If (nCode=0 && menuLoopActive=1)
   {
      autoTurnOffTooltipMenuReader()
      If (wP=0x20A && uiVisibleMenuWin())
      {
         delta := NumGet(lP+0, 8, "Int") >> 16
         vk := (delta > 0) ? 0x26 : 0x28
         DllCall("user32\PostMessageW", "UPtr", PVhwnd, "UInt", 0x100, "UPtr", vk, "UPtr", 1)
         DllCall("user32\PostMessageW", "UPtr", PVhwnd, "UInt", 0x100, "UPtr", vk, "UPtr", 1)
         DllCall("user32\PostMessageW", "UPtr", PVhwnd, "UInt", 0x100, "UPtr", vk, "UPtr", 1)
         r := 1
      } Else If (wP=0x204)
      {
         ptX := NumGet(lP+0, 0, "Int")
         ptY := NumGet(lP+0, 4, "Int")
         If (StrLen(uiMenuReaderLastMsg)>1 && uiVisibleMenuWin(ptX, ptY))
         {
            mouseCreateOSDinfoLine(uiMenuReaderLastMsg, 1)
            showOSDinfoLineNow(1500)
            menuReaderOSDdeadline := A_TickCount + 1500 ; use by autoTurnOffTooltipMenuReader()
            menuRButtonEaten := 1
            r := 1
         } Else
            menuRButtonEaten := 0
      } Else If (wP=0x205)
      {
         If menuRButtonEaten
         {
            menuRButtonEaten := 0
            r := 1
         }
      }
   }
   If (r="")
      r := DllCall("user32\CallNextHookEx", "UPtr", 0, "Int", nCode, "UPtr", wP, "UPtr", lP, "UPtr")
   Critical, %prevCrit%
   Return r
}

pumpPenMessages() {
; Checkpoint for the brush loop, which holds Critical: reads the queued WM_POINTER*
; messages directly for their side effect on penPressureRaw, then hands each one to
; DefWindowProc so Windows keeps promoting the pen input to the legacy mouse
; messages [see the note in WM_PENpressure]. DefWindowProc is the API that performs
; the promotion, so calling it is what the window procedure would have done with
; these numbers anyway. The reader touches no Critical state, so the caller's
; setting survives untouched.
; RULE: never DispatchMessage from a checkpoint inside a Critical loop. Dispatching
; runs the window procedure, and for a monitored number GuiWindowProc launches the
; OnMessage thread even under Critical [MsgMonitor gates on INTERRUPTIBLE_IN_EMERGENCY
; only] - and every launch resets the interpreter's peek clock [mLastPeekTime]. A pen
; streams WM_POINTERUPDATE every few ms, so the loop's 16 ms message check never came
; due, the promoted WM_LBUTTONUP stayed queued and the thread-synchronous
; GetKeyState("LButton") kept reporting the button down: the brush went on painting
; along the hover path for as long as the lifted pen kept moving [2026-09-02].
   If (hasPenPressureAPI!=1)
      Return

   VarSetCapacity(msgu, 48, 0)
   Loop, 20
   {
      If !DllCall("user32\PeekMessageW", "UPtr", &msgu, "UPtr", 0, "UInt", 0x0245, "UInt", 0x024A, "UInt", 1)
         Break
      mhwnd := NumGet(msgu, 0, "UPtr")
      mnum := NumGet(msgu, A_PtrSize, "UInt")
      mwp := NumGet(msgu, 2*A_PtrSize, "UPtr")
      mlp := NumGet(msgu, 3*A_PtrSize, "UPtr")
      readPenPointerMsg(mwp, mnum)
      If mhwnd
         DllCall("user32\DefWindowProcW", "UPtr", mhwnd, "UInt", mnum, "UPtr", mwp, "UPtr", mlp, "UPtr")
   }
}

updateWindowColor() {
  Sleep, 1
  ; WindowBgrColor := WindowBgrColor
  Gui, PVwin: Color, %WindowBgrColor%
}

destroyAllGUIs() {
  Gui, PVwin: Destroy
  Gui, PVgdiPic: Destroy
  Gui, PVgdiThumbs: Destroy
  Gui, PVgdiInfos: Destroy
  Gui, PVgdiSelect: Destroy
  taskBarUI.clearAll()
  Sleep, 50
}

infosUIAbtns(msgu) {
   Static lastu := 0, prevMsg
   If (prevMsg=msgu)
      Return

   lastu := !lastu
   GuiControl, PVwin:, UIAbtn%lastu%, % msgu
   ; Sleep, 1
   If (WinActive("A")=PVhwnd) ; makes narrator announce the text
      GuiControl, PVwin: Focus, UIAbtn%lastu%
   prevMsg := msgu
}

BuildGUI() {
   Critical, on
   calcHUDsize()
   MinGUISize := "+MinSize" A_ScreenWidth//4 "x" A_ScreenHeight//4
   initialWh := "w" A_ScreenWidth//1.7 " h" A_ScreenHeight//1.5
   Global UIAbtn0, UIAbtn1
   Gui, PVwin: Color, %WindowBgrColor%
   Gui, PVwin: Margin, 0, 0
   Gui, PVwin: -DPIScale +Resize %MinGUISize% +hwndPVhwnd +LastFound +OwnDialogs
   Gui, PVwin: Font, s1
   Gui, PVwin: Add, Button, x1 y1 w1 h1 vUIAbtn0, Btn-A
   Gui, PVwin: Add, Button, x1 y1 w1 h1 vUIAbtn1, Btn-B
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vOSDmsgsLine hwndhPic11, OSD messages.
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vPicVscroll hwndhPic5, Vertical scrollbar
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vPicHscroll hwndhPic6, Horizontal scrollbar
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vImgInfoBox hwndhPic9, Image information box.
   Gui, PVwin: Add, Text, x3 y3 w3 h3 BackgroundTrans vImgNavBox hwndhPic7, Image navigation area.
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vImgHistoBox hwndhPic8, Image histogram area.
   Gui, PVwin: Add, Text, x3 y3 w2 h2 BackgroundTrans vImgAnnoBox hwndhPic10, Image annotations box.
   Gui, PVwin: Add, Text, x0 y0 w1 h1 BackgroundTrans vPicOnGui1 hwndhPic0, Previous image
   Gui, PVwin: Add, Text, x2 y2 w2 h2 BackgroundTrans vPicOnGui2a hwndhPic1, Zoom in
   Gui, PVwin: Add, Text, x2 y2 w2 h2 BackgroundTrans vPicOnGui2b hwndhPic2, Image view. Center.
   Gui, PVwin: Add, Text, x2 y2 w2 h2 BackgroundTrans vPicOnGui2c hwndhPic3, Zoom out
   Gui, PVwin: Add, Text, x3 y3 w3 h3 BackgroundTrans vPicOnGui3 hwndhPic4, Next image
   Gui, PVwin: Add, Button, xp-100 yp-100 w1 h1 Default,a
   hPicOnGui1 := hPic0
   If (isTitleBarVisible=1)
      Gui, PVwin: +Caption
   Else
      Gui, PVwin: -Caption

   Gui, PVwin: Show, Maximize Hide Center %initialwh%, %appTitle%

   Try taskBarUI := new taskbarInterface(PVhwnd)
   UnregisterTouchWindow(PVhwnd)
   Loop, 4
       UnregisterTouchWindow(hPic%A_Index%)
   Sleep, 1
   createGDIwinThumbs()
   Sleep, 1
   createGDIwin()
   Sleep, 1
   createGDIselectorWin()
   Sleep, 1
   createGDIinfosWin()
   Sleep, 2
   WinSet, AlwaysOnTop, % isAlwaysOnTop, ahk_id %PVhwnd%
   Sleep, 1
   WinActivate, ahk_id %PVhwnd%
   posu := StrSplit(mainWinPos, "|")
   sizeu := StrSplit(mainWinSize, "|")
   pX := posu[1], pY := posu[2]
   sW := sizeu[1], sH := sizeu[2]
   ; ToolTip, % mainWinPos "==" mainWinSize "==" mainWinMaximized , , , 2
   If (mainWinMaximized=2 || pX="" || pY="" || sW="" || sH="")
   {
      repositionWindowCenter("PVwin", PVhwnd, "mouse", appTitle)
      Sleep, 10
      Gui, PVwin: Show, Maximize
   } Else
   {
      Gui, PVwin: Show ; , x%pX% y%pY% w%sW% h%sH%
      WinMoveZ(PVhwnd, 0, pX, pY, sW, sH)
      Sleep, 2
   }

   uiUpdateUIctrl(1)
   Return (PVhwnd && hGDIinfosWin && hGDIwin && hGDIthumbsWin && hGDIselectWin && hPicOnGui1) ? PVhwnd : 0
}

setMenuBarState(modus, mena:="PVbar") {
  prevCrit := A_IsCritical
  Critical, on
  If (showMainMenuBar!=1)
  {
     Critical, %prevCrit%
     Return
  }

  hBar := DllCall("user32\GetMenu", "UPtr", PVhwnd, "UPtr")
  If (!hBar || MenuGetName(hBar)!=mena)
  {
     ; the bar is not attached: AHK only records the states, nothing is redrawn
     Loop, % menuTotalIndex
     {
        labelu := menuArray[A_Index, 3]
        If (menuArray[A_Index, 4]!=modus)
        {
           Try Menu, % mena, % modus, % labelu
           menuArray[A_Index, 4] := modus
        }
     }
     Critical, %prevCrit%
     Return
  }

  ; on an attached bar, AHK's Menu command repaints the whole window for each item
  flags := (modus="Disable") ? 0x403 : 0x400 ; MF_BYPOSITION|MF_GRAYED|MF_DISABLED or MF_BYPOSITION|MF_ENABLED
  changed := 0
  Loop, % menuTotalIndex
  {
     If (menuArray[A_Index, 4]=modus)
        Continue

     DllCall("user32\EnableMenuItem", "UPtr", hBar, "UInt", A_Index - 1, "UInt", flags)
     menuArray[A_Index, 4] := modus
     changed := 1
  }

  If changed
     DllCall("user32\DrawMenuBar", "UPtr", PVhwnd)
  Critical, %prevCrit%
}

syncMenuBarState() {
  actu := (AnyWindowOpen && !imgEditPanelOpened || runningLongOperation=1 || mustCaptureCloneBrush=1 || colorPickerModeNow>=1) ? "Disable" : "Enable"
  setMenuBarState(actu)
}

initAppBusyMode() {
     mustAbandonCurrentOperations := userPendingAbortOperations := 0
     imageLoading := runningLongOperation := 1
     executingCanceableOperation := A_TickCount
     lastLongOperationStart := A_TickCount
     lastCloseInvoked := 0
     setTaskbarIconState("anim")
     syncMenuBarState()
}

setTaskbarIconState(mode) {
   If (mode="anim")
      taskBarUI.SetProgressType("INDETERMINATE")
   Else If (mode="normal")
      taskBarUI.SetProgressType("off")
   Else If (mode="error" )
      taskBarUI.setTaskbarIconColor("red")
   Else If (mode="exclamation" && runningLongOperation!=1)
      ; taskBarUI.flashTaskbarIcon("yellow", 6, 150, 150)
      taskBarUI.setTaskbarIconColor("yellow")
   Else If (mode="question" && runningLongOperation!=1)
      taskBarUI.flashTaskbarIcon("green", 3, 150, 150)
      ; taskBarUI.setTaskbarIconColor("green")
}

uiUpdateUIctrl(forceThis:=0) {
; Image view: lays out the five screen-reader/hit-test zones [left, top, centre, bottom,
; right] and the two scrollbar strips over the painted viewport. The viewport is the
; client area minus the docked toolbar and the layered GDI windows sit at its origin,
; so every control is placed in PVwin client space as [viewport origin + viewport coords].
   Static prevState
   If (forceThis="kill" || thumbsDisplaying=1 && maxFilesIndex>0)
   {
      prevState := ""
      Return
   }

   vpWinClientSize(GuiW, GuiH)      ; the viewport size, exactly as the painters see it
   uiAccessViewportOrigin(tX, tY)   ; and where it sits inside the PVwin client area
   lastWinStatus := ""
   ctrlW := (editingSelectionNow=1) ? GuiW//8 : GuiW//7
   ctrlH2 := (editingSelectionNow=1) ? GuiH//6 : GuiH//5
   ctrlH3 := GuiH - ctrlH2*2
   ctrlW2 := GuiW - ctrlW*2
   ctrlY1 := tY + ctrlH2
   ctrlY2 := tY + ctrlH2*2
   ctrlY3 := tY + ctrlH2 + ctrlH3
   ctrlX1 := tX + ctrlW
   ctrlX2 := tX + ctrlW + ctrlW2
   calcHUDsize()
   thisState := "a" GuiW "|" GuiH "|" tX "|" tY "|" ctrlW2 "|" ctrlH2 "|" ctrlY3 "|" editingSelectionNow isAlwaysOnTop TouchScreenMode drawingShapeNow IMGresizingMode "|" OSDfontSize "|" imgHUDbaseUnit
   If (thisState!=prevState)
   {
      k := imgHUDbaseUnit//3 ; the thickness of scrollbars
      WinSet, AlwaysOnTop, % isAlwaysOnTop, ahk_id %PVhwnd%   
      GuiControl, PVwin: Move, PicOnGUI1, % "w" ctrlW " h" GuiH " x" tX " y" tY
      GuiControl, PVwin: Move, PicOnGUI2a, % "w" ctrlW2 " h" ctrlH2 " x" ctrlX1 " y" tY
      GuiControl, PVwin: Move, PicOnGUI2b, % "w" ctrlW2 " h" ctrlH3 " x" ctrlX1 " y" ctrlY1
      GuiControl, PVwin: Move, PicOnGUI2c, % "w" ctrlW2 " h" ctrlH2 " x" ctrlX1 " y" ctrlY3
      GuiControl, PVwin: Move, PicOnGUI3, % "w" ctrlW " h" GuiH " x" ctrlX2 " y" tY
      If (IMGresizingMode=4)
      {
         ; the painter keeps both scrollbars at the far edges whatever the mirroring
         GuiControl, PVwin: Move, picVscroll, % "w" k " h" GuiH " x" tX + GuiW - k " y" tY
         GuiControl, PVwin: Move, picHscroll, % "w" GuiW " h" k " x" tX " y" tY + GuiH - k
      } Else
      {
         GuiControl, PVwin: Move, picVscroll, w1 h1 x1 y1
         GuiControl, PVwin: Move, picHscroll, w1 h1 x1 y1
      }
      uiAccessImgViewSetUIlabels()
      prevState := thisState
      uiAccessUpdateUiStatusBar(0, 0, "kill", 0)
   }
}

uiAccessViewportOrigin(ByRef oX, ByRef oY) {
   hasTrans := adjustCanvas2Toolbar()
   oX := (hasTrans=1) ? ToolbarWinW : 0
   oY := (hasTrans=2) ? ToolbarWinH : 0
}

uiAccessUpdateHistoBox(msgu, tW, tH, tX, tY) {
   If (msgu="hide" || !tW || !tH)
   {
      GuiControl, PVwin: Move, ImgHistoBox, x1 y1 w1 h1
      Return
   }

   msgu := StrReplace(msgu, "`n", ".`n")
   msgu := StrReplace(msgu, " | ", ".`n")
   GuiControl, PVwin:, ImgHistoBox, % "Image histogram box:`nGraph focus: " msgu "`nClick to cycle modes. Right-click for histogram options."
   GuiControl, PVwin: Move, ImgHistoBox, % " x" tX " y" tY " w" tW " h" tH 
}

uiAccessUpdateAnnoBox(msgu, tW, tH, tX, tY) {
   If (msgu="hide" || !tW || !tH || msgu="")
   {
      GuiControl, PVwin: Move, ImgAnnoBox, x1 y1 w1 h1
      Return
   }

   GuiControl, PVwin:, ImgAnnoBox, % "Image caption:`n" msgu "`nThis viewport area is click-through. The action performed on click will be that as if this box is not visible."
   GuiControl, PVwin: Move, ImgAnnoBox, % " x" tX " y" tY " w" tW " h" tH 
}

uiAccessUpdateNavBox(msgu, tW, tH, tX, tY) {
   If (msgu="hide" || !tW || !tH)
   {
      GuiControl, PVwin: Move, ImgNavBox, x1 y1 w1 h1
      Return
   }

   GuiControl, PVwin:, ImgNavBox, % msgu
   GuiControl, PVwin: Move, ImgNavBox, % " x" tX " y" tY " w" tW " h" tH 
}

uiAccessUpdateInfoBox(msgu, tW, tH, tX, tY) {
; tX/tY: PVwin client coordinates of the painted box, computed by drawinfoBox() like the
; nav/histogram/caption boxes do [mirroring and the docked toolbar already applied].
   If (msgu="hide" || !tW || !tH)
   {
      GuiControl, PVwin: Move, ImgInfoBox, x1 y1 w1 h1
      Return
   }

   msgu := "Info-box. Image in view:`n" StrReplace(msgu, "`n", ".`n") ".`nThis viewport area is click-through."
   GuiControl, PVwin:, ImgInfoBox, % msgu
   GuiControl, PVwin: Move, ImgInfoBox, % " x" Round(tX) " y" Round(tY) " w" Round(tW) " h" Round(tH)
}

uiAccessWelcomeView() {
   Static msgu := "Random predefined pattern-based image generated in the viewport. No image loaded. No indexed image files. Press O key or Left-Click to open a file or folder. Right-click for the context menu and more options."
        , lastInvoked := 1, runz := 0
   If (thumbsDisplaying=1 && maxFilesIndex>0)
      Return

   If (A_TickCount - lastInvoked<150)
   {
      SetTimer, uiAccessWelcomeView, -300
      Return
   }

   runz++
   ; ToolTip, % runz "=p" , , , 2
   uiUpdateUIctrl()
   uiAccessUpdateHistoBox("hide", 1, 1, 0, 0)
   uiAccessUpdateInfoBox("hide", 1, 1, 0, 0)
   uiAccessUpdateNavBox("hide", 1, 1, 0, 0)
   uiAccessUpdateAnnoBox("hide", 1, 1, 0, 0)
   GuiControl, PVwin:, PicOnGUI1, % msgu
   GuiControl, PVwin:, PicOnGUI2a, % msgu
   GuiControl, PVwin:, PicOnGUI2b, % msgu
   GuiControl, PVwin:, PicOnGUI2c, % msgu
   GuiControl, PVwin:, PicOnGUI3, % msgu
   GuiControl, PVwin: Move, picVscroll, w1 h1 x1 y1
   GuiControl, PVwin: Move, picHscroll, w1 h1 x1 y1
   uiUpdateUIctrl("kill")
   lastInvoked := A_TickCount
}

uiAccessImgViewSetUIlabels() {
   zr := (IMGresizingMode=4) ? " Hold the Space key plus left-click and drag to pan the image. Use the mouse wheel to change the zoom level." : " Use Control + mouse wheel to change the image zoom level."
   If (drawingShapeNow=1 || AnyWindowOpen || slideShowRunning=1)
   {
      If (slideShowRunning=1)
      {
         msgu := "Slideshow is running. Direction: " DefineSlideShowType() ". Speed: " DefineSlidesRate() "."
         If (slidesFXrandomize=1)
            msgu .= "`nViewport colour effects are randomized for each image."
 
         If (skipSeenImageSlides=1)
            msgu .= "`nAlready seen images will be skipped."

         msgu .= "`nPress Escape or click to stop the slideshow."
      } Else
      {
         msgu := AnyWindowOpen ? "Image view. A panel window is opened. " : "Image view. Drawing vector shape mode is activated. " zr " Press Escape to cancel. Press Enter to accept defined path or modifications. Swipe gestures are not allowed."
         If (imgEditPanelOpened=1)
            msgu := "Image view. An image editing live tool is currently in use. " zr " Swipe gestures are not allowed."
      }

      GuiControl, PVwin:, PicOnGUI1, % msgu
      GuiControl, PVwin:, PicOnGUI2a, % msgu
      GuiControl, PVwin:, PicOnGUI2b, % msgu
      GuiControl, PVwin:, PicOnGUI2c, % msgu
      GuiControl, PVwin:, PicOnGUI3, % msgu
      Return
   }

   If (TouchScreenMode=1)
   {
      dr := (editingSelectionNow=1) ? " Double click outside selection area to deactivate it. " : " Press Shift + Left-Click anywhere to create a new selection area. "
      ; gr := " Otherwise, the movement is considered as a zoom in/out swipe gesture."
      fr := " `nIf the image is not larger than the viewport, swipe gestures are allowed."
      msgu := "Image view. Left. Click for previous image. Swipe gestures allowed." zr dr
      If (editingSelectionNow=1)
      {
         msgu := "Image view. " dr zr
         If (IMGresizingMode=4)
            msgu .= fr
      }

      GuiControl, PVwin:, PicOnGUI1, % msgu
      msgu := "Image view. Top. Click to zoom in. Swipe gestures allowed." zr 
      If (editingSelectionNow!=1)
         msgu .= dr

      GuiControl, PVwin:, PicOnGUI2a, % msgu
      msgu := "Image view. Center. Double-click to toggle view mode in this area. " zr dr
      If (editingSelectionNow=1)
         msgu := "Image view. " dr zr
      If (IMGresizingMode=4)
         msgu .= fr

      GuiControl, PVwin:, PicOnGUI2b, % msgu
      msgu := "Image view. Bottom. Click to zoom out. Swipe gestures allowed." zr
      If (editingSelectionNow!=1)
         msgu .= dr

      GuiControl, PVwin:, PicOnGUI2c, % msgu
      msgu := "Image view. Right. Click for next image. Swipe gestures allowed." zr dr
      If (editingSelectionNow=1)
      {
         msgu := "Image view. " dr zr 
         If (IMGresizingMode=4)
            msgu .= fr
      }

      GuiControl, PVwin:, PicOnGUI3, % msgu
   } Else
   {
      zr := (IMGresizingMode=4) ? " Left-click outside selection area and drag to pan the image. Use the mouse wheel to change the zoom level." : " Use Control + mouse wheel to change the image zoom level."
      dr := (editingSelectionNow=1) ? "Double click outside selection area to deactivate it." : "Double-click anywhere to toggle view mode. Press Shift + Left-Click anywhere to create a new selection area. "
      msgu := "Image view. " dr zr
      GuiControl, PVwin:, PicOnGUI1, % msgu
      GuiControl, PVwin:, PicOnGUI2a, % msgu
      GuiControl, PVwin:, PicOnGUI2b, % msgu
      GuiControl, PVwin:, PicOnGUI2c, % msgu
      GuiControl, PVwin:, PicOnGUI3, % msgu
   }
}

uiAccessUpdateOSDmsg(stringu, tW, tH) {
; the OSD message strip: full viewport width along its top edge, tH tall [showTOOLtip() paints the
; message box at the viewport origin, below the optional progress bar]
    If (stringu="-" || !tW || !tH)
    {
       GuiControl, PVwin: Move, OSDmsgsLine, x1 y1 w1 h1
       Return
    }

    vpWinClientSize(GuiW, GuiH)
    uiAccessViewportOrigin(oX, oY)
    GuiControl, PVwin:, OSDmsgsLine, % "OSD: " stringu
    GuiControl, PVwin: Move, OSDmsgsLine, % " x" oX " y" oY " w" GuiW " h" Round(tH)
}

uiAccessUpdateUiStatusBar(stringu:=0, heightu:=0, mustResize:=0, infos:=0, fntSize:="n", itemz:="n") {
   Critical, on
   Static prevState
   If itemz is Number
      maxFilesIndex := itemz

   If fntSize is Number
   {
      OSDfontSize := fntSize
      calcHUDsize()
   }

   lastWinStatus := ""
   If (mustResize="kill")
   {
      prevState := mustResize
   } Else If (mustResize="list")
   {
      thumbsDisplaying := 1
      uiAccessListViewLayout(heightu, prevState)
      GuiControl, PVwin:, PicOnGUI1, Files list container
      GuiControl, PVwin:, PicOnGUI2a, Status bar
      uiAccessUpdateHistoBox("hide", 1, 1, 0, 0)
      uiAccessUpdateAnnoBox("hide", 1, 1, 0, 0)
      uiUpdateUIctrl("kill")
   } Else If (mustResize="image")
   {
      thumbsDisplaying := 0
      prevState := mustResize
      uiUpdateUIctrl()
   } Else If (stringu && heightu)
   {
      uiUpdateUIctrl("kill")
      uiAccessListViewLayout(heightu, prevState)
      stringu := StrReplace(stringu, " | ", "`n")
      GuiControl, PVwin:, PicOnGUI2a, % "Status bar:`n" stringu
      lastWinStatus := stringu
      GuiControl, PVwin:, PicOnGUI1, % infos
   }
}

uiAccessListViewLayout(heightu, ByRef prevState) {
; Thumbnails/list view: the files list container fills the viewport above the status bar,
; the status bar [heightu tall, ThumbsStatusBarH] runs along the bottom edge and the list
; scrollbar down the right edge - the same three regions thumbsListClickResponder() tests
; in viewport coordinates. Everything is shifted by the viewport origin:
; the list view is painted into a layered window that sits next to [or below] the docked toolbar.
   vpWinClientSize(GuiW, GuiH)
   uiAccessViewportOrigin(oX, oY)
   thisState := "list|" GuiW "|" GuiH "|" heightu "|" imgHUDbaseUnit "|" oX "|" oY
   If (thisState=prevState)
      Return

   k := imgHUDbaseUnit//3 ; the thickness of scrollbars
   GuiControl, PVwin: Move, picVscroll, % "w" k " h" GuiH " x" oX + GuiW - k " y" oY
   GuiControl, PVwin: Move, PicOnGUI1, % "w" GuiW " h" GuiH - heightu " x" oX " y" oY
   GuiControl, PVwin: Move, PicOnGUI2a, % "w" GuiW - k " h" heightu " x" oX " y" oY + GuiH - heightu
   GuiControl, PVwin: Move, PicOnGUI2b, w1 h1 x1 y1
   GuiControl, PVwin: Move, PicOnGUI2c, w1 h1 x1 y1
   GuiControl, PVwin: Move, PicOnGUI3, w1 h1 x1 y1
   GuiControl, PVwin: Move, picHscroll, w1 h1 x1 y1
   prevState := thisState
}

createGDIwin() {
   Critical, on
   ; WinGetPos, , , mainW, mainH, ahk_id %PVhwnd%
   Gui, PVgdiPic: -DPIScale +E0x20 +Disabled -Caption +E0x80000 +hwndhGDIwin +OwnerPVwin
   Gui, PVgdiPic: Show, NoActivate, %appTitle%: Picture container
   If (A_OSVersion!="WIN_7")
      SetParentID(PVhwnd, hGDIwin)

   UnregisterTouchWindow(hGDIwin)
}

createGDIwinThumbs() {
   Critical, on

   Gui, PVgdiThumbs: -DPIScale +E0x20 +Disabled -Caption +E0x80000 +hwndhGDIthumbsWin +OwnerPVwin
   Gui, PVgdiThumbs: Show, NoActivate, %appTitle%: Thumbnails container
   If (A_OSVersion!="WIN_7")
      SetParentID(PVhwnd, hGDIthumbsWin)

   UnregisterTouchWindow(hGDIthumbsWin)
}

createGDIinfosWin() {
   Critical, on

   Gui, PVgdiInfos: -DPIScale +E0x20 +Disabled -Caption +E0x80000 +hwndhGDIinfosWin +OwnerPVwin
   Gui, PVgdiInfos: Show, NoActivate, %appTitle%: Infos container
   If (A_OSVersion!="WIN_7")
      SetParentID(PVhwnd, hGDIinfosWin)
   UnregisterTouchWindow(hGDIinfosWin)
}

createGDIselectorWin() {
   Critical, on

   Gui, PVgdiSelect: -DPIScale +E0x20 +Disabled -Caption +E0x80000 +hwndhGDIselectWin +OwnerPVwin
   Gui, PVgdiSelect: Show, NoActivate, %appTitle%: Selector container
   If (A_OSVersion!="WIN_7")
      SetParentID(PVhwnd, hGDIselectWin)
   UnregisterTouchWindow(hGDIselectWin)
}

WM_MOUSEWHEEL(wParam, lParam, msg, hwnd) {
   Static lastInvoked := 1
   isOkay := (whileLoopExec=1 || runningLongOperation=1 || imageLoading=1 && animGIFplaying!=1) ? 0 : 1
   If !isOkay || (A_TickCount - lastInvoked<70)
      Return 0

   If preventSillyGui(A_Gui)
      Return

   If stopGifORslidesPlayback(1)
      Return 0

   prefix := ""
   prefix .= (wParam & 4) ? "+" : "" ; shift
   prefix .= (wParam & 8) ? "^" : "" ; ctrl
   prefix .= GetKeyState("Alt", "P") ? "!" : ""
   ; HI := (Value >> 16) & 0xFFFF
   ; LO := Value & 0xFFFF
   mouseData := (wParam >> 16)      ; return the HIWORD -  high-order word 
   If (msg=526) ; horizontal mouse wheel
      direction := (mouseData>0 && mouseData<51234) ? "Right" : "Left"
   Else
      direction := (mouseData>0 && mouseData<51234) ? "WheelUp" : "WheelDown"

   QPV_post("KeyboardResponder", prefix direction, PVhwnd, 0)
   lastInvoked := A_TickCount
   Return 0
}

preventSillyGui(thisGui) {
  r := (thisGui="mouseToolTipGuia" || thisGui="menuFlier") ? 1 : 0
  Return r
}

mouseCreateOSDinfoLine(msg:=0, largus:=0, unClickable:=0, givenCoords:=0) {
    ; Critical, On
    Static prevMsg, lastInvoked := 1, lastTippyWin
    Global TippyMsg
    If (msg="win" && largus="last")
    {
       rr := lastTippyWin
       lastTippyWin := ""
       Return rr
    }

    ; ToolTip, % givenCoords "===" largus "==" msg , , , 2
    thisHwnd := PVhwnd
    If (StrLen(msg)<3) || (prevMsg=msg && mouseToolTipWinCreated=1) || (A_TickCount - lastInvoked<100) || !thisHwnd
       Return

    lastInvoked := A_TickCount
    Gui, mouseToolTipGuia: Destroy
    thisFntSize := (largus=1) ? Round(LargeUIfontValue*1.55) : LargeUIfontValue
    If (thisFntSize<5)
       thisFntSize := 5
    If (largus>5)
       thisFntSize := largus

    bgrColor := OSDbgrColor
    txtColor := OSDtextColor
    lastTippyWin := WinActive("A")
    Sleep, 25
    Gui, mouseToolTipGuia: -Caption -DPIScale +Owner%thisHwnd% +ToolWindow +hwndhGuiTip
    Gui, mouseToolTipGuia: Margin, % thisFntSize * 1.25, % thisFntSize * 1.25
    Gui, mouseToolTipGuia: Color, c%bgrColor%
    Gui, mouseToolTipGuia: Font, s%thisFntSize% Bold Q5, Arial   ; always Arial Bold, never the OSD font [per Marius]
    Gui, mouseToolTipGuia: Add, Text, c%txtColor% gdestroyMouseGuiTooltipu vTippyMsg, % msg
    Gui, mouseToolTipGuia: Show, NoActivate AutoSize Hide x1 y1, QPV tooltip window
    prevMsg := msg
    If (unClickable=1)
      WinSet, ExStyle, +0x20, ahk_id %hGuiTip%

    mouseToolTipWinCreated := 1
    delayu := StrLen(msg) * 75 + 950
    lastZeitToolTip := A_TickCount
    showOSDinfoLineNow(delayu, givenCoords, msg, txtColor)
}

showOSDinfoLineNow(delayu, givenCoords:=0, msgu:="", txtClr:="") {
    If !mouseToolTipWinCreated
       Return

    If (msgu="")
       GuiControlGet, msgu, mouseToolTipGuia:, TippyMsg
    If (txtClr="")
       txtClr := OSDtextColor

    GetPhysicalCursorPos(mX, mY)
    If IsObject(givenCoords)
    {
       If (givenCoords.x && givenCoords.y)
       {
          forced := 1
          mX := givenCoords.x 
          mY := givenCoords.y + givenCoords.h
       }
    } Else If InStr(givenCoords, "|")
    {
       pk := StrSplit(givenCoords, "|")
       mX := pk[1], mY := pk[2]
    }

    If (!isWinXP && forced!=1)
    {
       GetWinClientSize(Wid, Heig, hGuiTip, 1)
       k := WinMoveZ(hGuiTip, 0, mX + 20, mY + 29, Wid, Heig, 2)
       Final_x := k[1], Final_y := k[2]
    } Else
    {
       tipX := (forced=1) ?  mX : mX + 20
       tipY := (forced=1) ?  mY : mY + 20
       ResWidth := adjustWin2MonLimits(hGuiTip, tipX, tipY, Final_x, Final_y, Wid, Heig)
       MaxWidth := Floor(ResWidth*0.85)
       ; an empty caption means the tooltip was already re-wrapped by an earlier call:
       ; TippyMsg was emptied then, and wrapping it again would only blank it out
       If (MaxWidth<Wid && MaxWidth>10 && msgu!="")
       {
          GuiControl, mouseToolTipGuia: Move, TippyMsg, w1 h1
          GuiControl, mouseToolTipGuia:, TippyMsg,
          Gui, mouseToolTipGuia: Add, Text, xp yp c%txtClr% gdestroyMouseGuiTooltipu w%MaxWidth%, % msgu
          Gui, mouseToolTipGuia: Show, NoActivate AutoSize Hide x1 y1, QPV tooltip window
          ResWidth := adjustWin2MonLimits(hGuiTip, tipX, tipY, Final_x, Final_y, Wid, Heig)
       }
    }

    If (Final_x!="" && Final_y!="")
       Gui, mouseToolTipGuia: Show, NoActivate AutoSize x%Final_x% y%Final_y%, QPV tooltip window

    WinSet, Transparent, 225, ahk_id %hGuiTip%
    If (delayu<msgDisplayTime/2)
       delayu := msgDisplayTime//2 + 1
    WinSet, AlwaysOnTop, On, ahk_id %hGuiTip%
    ; WinSet, ExStyle, +0x20, ahk_id %hGuiTip%
    SetTimer, mouseTurnOFFtooltip, % -delayu
    If (menuLoopActive=1)
       menuReaderOSDdeadline := A_TickCount + delayu
}

adjustWin2MonLimits(winHwnd, winX, winY, ByRef rX, ByRef rY, ByRef Wid, ByRef Heig) {
   GetWinClientSize(Wid, Heig, winHwnd, 1)
   ActiveMon := MWAGetMonitorMouseIsIn(winX, winY)
   If ActiveMon
   {
      SysGet, bCoord, Monitor, %ActiveMon%
      rX := max(bCoordLeft, min(winX, bCoordRight - Wid))
      rY := max(bCoordTop, min(winY, bCoordBottom - Heig*1.2))
      ResWidth := Abs(max(bCoordRight, bCoordLeft) - min(bCoordRight, bCoordLeft))
      ; ResHeight := Abs(max(bCoordTop, bCoordBottom) - min(bCoordTop, bCoordBottom))
   } Else
   {
      rX := winX
      rY := winY
   }

   Return ResWidth
}

destroyMouseGuiTooltipu() {
   mouseTurnOFFtooltip()
   Sleep, 1
   hh := mouseCreateOSDinfoLine("win", "last")
   If (hh!="")
      WinActivate, ahk_id %hh%
}

mouseTurnOFFtooltip() {
   statusBarTooltipVisible := 0
   If (mouseToolTipWinCreated!=1)
      Return

   MouseGetPos, ,, OutputVarWin
   If (OutputVarWin=hGuiTip)
      lastWinDrag := A_TickCount - 125

   Gui, mouseToolTipGuia: Destroy
   mouseToolTipWinCreated := 0
   statusBarTooltipVisible := 0
   lastZeitToolTip := A_TickCount
   SetTimer, mouseTurnOFFtooltip, Off
}

uiGetMouseCoords(lParam, ByRef rawX, ByRef rawY, ByRef adjX, ByRef adjY) {
   adjX := rawX := lastLclickX := lParam & 0xFFFF
   adjY := rawY := lastLclickY := lParam >> 16
   If adjustCanvas2Toolbar()
   {
      whichWin := (thumbsDisplaying=1) ? hGDIthumbsWin : hGDIwin
      JEE_ClientToScreen(PVhwnd, rawX, rawY, mXo, mYo)
      JEE_ScreenToClient(whichWin, mXo, mYo, adjX, adjY)
   }
}

uiWM_LBUTTONDOWN(wP, lP, msg, hwnd) {
    Static lastInvoked := 1
    If TestDraggableWindow()
       Return

    pp := 0
    thisWin := isVarEqualTo(WinActive("A"), PVhwnd, hGDIwin, hGDIthumbsWin, hGDIinfosWin, hGDIselectWin)
    If (preventSillyGui(A_Gui) || !thisWin)
       Return

    isOkay := (whileLoopExec=1 || runningLongOperation=1 || imageLoading=1 && animGIFplaying!=1) ? 0 : 1
    If (A_TickCount - lastSwipeZeitGesture<350)
       pp := 0
    Else If ((drawingShapeNow=1 && doNormalCursor=0 || liveDrawingBrushTool=1 || AnyWindowOpen=66 && FloodFillSelectionAdj=0) && (thisWin=1 && isOkay=1))
       pp := 1

    If ((A_TickCount - lastInvoked<25) || (A_TickCount - lastContextMenuZeit<95) || (A_TickCount - scriptStartTime<500) || (A_TickCount - lastWinDrag<400) || (A_TickCount - lastDoubleClickZeit<400) && pp=1)
       Return 0

    MouseGetPos, ,, OutputVarWin
    If (OutputVarWin=hGuiTip)
       Return 0

    LbtnDwn := 1
    lastInvoked := A_TickCount
    uiGetMouseCoords(lP, rawX, rawY, adjX, adjY)
    If (mouseToolTipWinCreated=1 || statusBarTooltipVisible=1)
       mouseTurnOFFtooltip()

    SetTimer, ResetLbtn, -55
    canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
    isOkay := (whileLoopExec=1 || runningLongOperation=1 || imageLoading=1) ? 0 : 1
    If (runningLongOperation=1 && (A_TickCount - lastLongOperationStart > 900) && slideShowRunning!=1 && animGIFplaying!=1)
       askAboutStoppingOperations()
    Else If stopGifORslidesPlayback(1)
       Return 0
    Else If isOkay
       WinClickAction("normal", IdentifyCtrlUnderMouse(rawX, rawY), adjX, adjY)
    Return 0
}

uiWM_LBUTTONUP(wP, lP, msg, hwnd) {
    If (statusBarTooltipVisible=1)
       mouseTurnOFFtooltip()

    LbtnDwn := 0
    If (colorPickerModeNow>=1)
    {
       colorPickerModeNow := 2
    } Else If (menusflyOutVisible=1)
    {
       MouseGetPos, , , OutputVarWin, hwnd, 2
       If isVarEqualTo(hwnd, hFlyBtn1, hFlyBtn2, hFlyBtn3)
          Gui, MclickH: Destroy

       Static lastFlyBtn := 1
       If (A_TickCount - lastFlyBtn >= 300)
       {
          lastFlyBtn := A_TickCount
          If (hwnd=hFlyBtn1)
          {
             If (VisibleQuickMenuSearchWin=1)
                closeQuickSearch()
             Else
                PanelQuickSearchMenuOptions()
          } Else If (hwnd=hFlyBtn2)
             toggleAppToolbar()
          Else If (hwnd=hFlyBtn3)
             ToggleMenuBaru()
       }
    }
    Return 0
}

WM_MBUTTONDOWN(wP, lP, msg, hwnd) {
    If !isUIrootWin(hwnd)  ; pre-merge this handler saw only the interface windows
       Return
    If (A_TickCount - scriptStartTime<500)
       Return 0

    If (mouseToolTipWinCreated=1 || statusBarTooltipVisible=1)
       mouseTurnOFFtooltip()

    If preventSillyGui(A_Gui)
       Return

    LbtnDwn := 0
    canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
    If (colorPickerModeNow>=1)
    {
       colorPickerModeNow := 3
       Return
    } Else If stopGifORslidesPlayback(1)
       Return 0

    uiGetMouseCoords(lP, rawX, rawY, adjX, adjY)
    isOkay := (whileLoopExec=1 || runningLongOperation=1 || imageLoading=1) ? 0 : 1
    If (drawingShapeNow=1)
       WinClickAction("remClick", "n", adjX, adjY)
    Else If (imgEditPanelOpened=1 && AnyWindowOpen)
       toggleImgEditPanelWindow()
    Else If (runningLongOperation=1 && (A_TickCount - lastLongOperationStart > 900))
       askAboutStoppingOperations()
    Else If (!AnyWindowOpen && isOkay)
       SetTimer, ToggleThumbsMode, -50
    Return 0
}

WM_LBUTTON_DBL(wP, lP, msg, hwnd) {
    Static lastInvoked := 1, thisX, thisY
    LbtnDwn := 0
    isOkay := (whileLoopExec=1 || runningLongOperation=1 || imageLoading=1 && animGIFplaying!=1) ? 0 : 1
    thisWin := isVarEqualTo(WinActive("A"), PVhwnd, hGDIwin, hGDIthumbsWin, hGDIinfosWin, hGDIselectWin)
    uiGetMouseCoords(lP, rawX, rawY, adjX, adjY)
    If (!thisX || !thisY || (A_TickCount - lastInvoked>500))
       mm := 0
    Else
       mm := isDotInRect(adjX, adjY, 15, 15, thisX, thisY, 1)

    thisX := adjX, thisY := adjY
    If (colorPickerModeNow>=1)
    {
       colorPickerModeNow := 2
       Return 0
    } Else If ((drawingShapeNow=1 && doNormalCursor=0 || liveDrawingBrushTool=1 || AnyWindowOpen=66 && FloodFillSelectionAdj=0) && (thisWin=1 && isOkay=1 && mm=1))
    {
       Sleep, 1
       lastDoubleClickZeit := A_TickCount
       InitGuiContextMenu("extern", adjX, adjY, 0, IdentifyCtrlUnderMouse(rawX, rawY))
       Return 0
    }

    zz := (A_TickCount - lastSwipeZeitGesture<350) ? 1 : 0
    If ((A_TickCount - scriptStartTime<500) || !isOkay || (A_TickCount - lastInvoked<350) && zz=0)
       Return 0

    If (preventSillyGui(A_Gui) || liveDrawingBrushTool=1 || AnyWindowOpen=66 && FloodFillSelectionAdj=0)
       Return 0

    lastInvoked := A_TickCount
    lastDoubleClickZeit := A_TickCount
    If stopGifORslidesPlayback(1)
       Return 0

    canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
    If (zz=1)
       WinClickAction("normal", IdentifyCtrlUnderMouse(rawX, rawY), adjX, adjY)
    Else If (A_TickCount - lastMouseLeave>350)
       WinClickAction("DoubleClick", IdentifyCtrlUnderMouse(rawX, rawY), adjX, adjY)

    Return 0
}

uiNativeYesNoPrompt(msg) {
; The Yes/No box behind the two checkpoint dialogs [askAboutStoppingOperations()
; and the force-exit branch of byeByeRoutine()]. It must NOT lift Critical while it
; is on screen. AHK's own MsgBox does [window.cpp MsgBox(): DIALOG_PREP clears
; ThreadIsCritical and sets AllowThreadToBeInterrupted before MessageBox(), DIALOG_END
; restores them after], and while the box pumps, MainWindowProc's WM_TIMER runs
; MsgSleep(-1), whose CheckScriptTimers() bails only on !IsInterruptible(): every
; timer, QPV_post relay, g-label and hotkey a Critical worker loop had queued ran
; INSIDE the abort prompt. A queued ResetImgLoadStatus [263 SetTimer sites, -50 ms,
; armed by nearly every image display] or drawWelcomeImg clears runningLongOperation
; and imageLoading, the gates in front of askAboutStoppingOperations() close, and
; after a "No" no click, Escape or title-bar X reopens the prompt [Marius, 2026-09-03].
; Pre-merge nothing queued ran: the main thread spun Critical while the interface
; thread showed the box. A DllCall'd MessageBoxW under Critical is that on one
; interpreter: its modal loop dispatches window messages [paint, the OnMessage
; monitors - MsgMonitor gates only on INTERRUPTIBLE_IN_EMERGENCY], while AHK's own
; posted events and timers stay queued until the operation unwinds. Critical is set
; here too, because the same handlers also run as fresh, non-critical monitor
; threads [a Critical loop's 16 ms peek dispatches the click as well]. Owned by
; PVhwnd, so the main window is disabled for the box's lifetime and a second
; viewport click cannot nest a prompt; the explicit Enable first is the old
; behaviour [an open panel may have disabled the window].
   prevCrit := A_IsCritical
   Critical
   WinSet, Enable,, ahk_id %PVhwnd%
   ; MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND - the flags AHK's MsgBox used here
   r := DllCall("user32\MessageBoxW", "UPtr", PVhwnd, "WStr", msg, "WStr", appTitle, "UInt", 0x10024, "Int")
   If (prevCrit)
      Critical, %prevCrit%
   ; else: deliberately left ON, breaking the save/restore idiom of the "F" callbacks
   ; on purpose. A zero here means a real, short-lived thread: a monitor launched by
   ; the loop's 16 ms peek [the usual way a viewport click arrives], or a drain from
   ; a loop that does not hold Critical. Turned off, the few lines left before the
   ; thread ends [the answer check, the flag reset, the caller's Return] each run the
   ; per-line peek, and one MsgSleep(-1) in a non-critical thread launches the very
   ; timers the box kept out. Ending Critical costs nothing: ResumeUnderlyingThread
   ; only pops g, so the resumed loop keeps its own flag
   Return (r=6) ? "yes" : "no"   ; IDYES=6; IDNO=7 and a failed call [0] both mean no
}

askAboutStoppingOperations() {
     If (userPendingAbortOperations=1)  ; the prompt is already up [a monitor launched from its own pump]
        Return

     If (mustAbandonCurrentOperations!=1)
     {
        userPendingAbortOperations := 1
        lastCloseInvoked := 0
        msgResult := uiNativeYesNoPrompt("Do you want to stop the currently executing operation ?")
        If (msgResult="yes")
           mustAbandonCurrentOperations := 1

        userPendingAbortOperations := 0
     } Else userPendingAbortOperations := 0
      ; Else SoundBeep , % 250 + 100*lastCloseInvoked, 100

     If qpvMainDll
        DllCall("qpvmain.dll\qpvBusyMonitorClear")
}

WM_RBUTTONUP(wParam, lP, msg, hwnd) {
  If !isUIrootWin(hwnd)  ; pre-merge this handler saw only the interface windows
     Return

  LbtnDwn := 0
  If (colorPickerModeNow>=1)
  {
     colorPickerModeNow := 3
     Return
  }

  If (A_TickCount - scriptStartTime<500)
     Return 0

  If (mouseToolTipWinCreated=1 || statusBarTooltipVisible=1)
     mouseTurnOFFtooltip()

  If preventSillyGui(A_Gui)
     Return

  If stopGifORslidesPlayback(1)
     Return 0

  If !identifyThisWin()
     Return 0

  If (runningLongOperation=1 && (A_TickCount - lastLongOperationStart > 900))
  {
     askAboutStoppingOperations()
     Return 0
  }

  prefix := ""
  ; masked one modifier at a time, see WM_MOUSEWHEEL() for why
  prefix .= (wParam & 4) ? "+" : "" ; shift
  prefix .= (wParam & 8) ? "^" : "" ; ctrl
  If (whileLoopExec!=1 && runningLongOperation!=1)
  {
     uiGetMouseCoords(lP, rawX, rawY, adjX, adjY)
     If (prefix="+" && !AnyWindowOpen && drawingShapeNow!=1 && mustCaptureCloneBrush!=1)
        BuildSecondMenu()
     Else
        InitGuiContextMenu("extern", adjX, adjY, 0, IdentifyCtrlUnderMouse(rawX, rawY))
  }
  Return 0
}

WM_PENpressure(wp, lp, msg, hwnd) {
; OnMessage monitor for WM_POINTERUPDATE/DOWN/UP/LEAVE: records the current pen
; pressure so the painting loop in the main script can poll it. Never returns a
; value: the message must keep flowing to DefWindowProc, otherwise Windows stops
; promoting pen input to the legacy mouse messages the app relies on. The reading
; itself lives in readPenPointerMsg(), which pumpPenMessages() calls directly from
; inside the Critical brush loop - a direct call of THIS function would switch
; Critical off on the calling thread.
   Critical, off
   readPenPointerMsg(wp, msg)
}

readPenPointerMsg(wp, msg) {
; Updates penPressureRaw from one WM_POINTER* message [wp carries the pointer id].
; Touches no Critical state: callable from a monitor thread and from a checkpoint alike.
   Static penInfoBuf, bufReady := 0

   If (msg=0x0247 || msg=0x024A) ; WM_POINTERUP / WM_POINTERLEAVE
   {
      penPressureRaw := 0
      Return
   }

   If (bufReady!=1)
   {
      ; sizeof(POINTER_PEN_INFO): POINTER_INFO (96 on x64, 88 on x86) + 6 x 4 bytes
      VarSetCapacity(penInfoBuf, (A_PtrSize=8) ? 120 : 112, 0)
      bufReady := 1
   }

   ; GetPointerPenInfo() fails for touch and mouse pointers, so only a real pen gets through
   If !DllCall("user32\GetPointerPenInfo", "UInt", wp & 0xFFFF, "UPtr", &penInfoBuf)
      Return

   pointerFlags := NumGet(penInfoBuf, 12, "UInt")
   If !(pointerFlags & 0x4) ; POINTER_FLAG_INCONTACT ; hovering, not touching
   {
      penPressureRaw := 0
      Return
   }

   thisPressure := NumGet(penInfoBuf, (A_PtrSize=8) ? 104 : 96, "UInt")
   If (thisPressure<1) ; the digitizer does not report pressure at all
      Return

   penPressureRaw := thisPressure ; normalized by Windows to the 0-1024 range
}

updateGDIwinPos() {
  JEE_ClientToScreen(hPicOnGui1, 0, 0, GuiX, GuiY)
  vpWinClientSize(mainWidth, mainHeight)
  If (thumbsDisplaying=1)
  {
     WinMove, ahk_id %hGDIthumbsWin%,, %GuiX%, %GuiY% ; , %mainWidth%, %mainHeight%
     WinSet, Region, 0-0 R6-6 w%mainWidth% h%mainHeight% , ahk_id %hGDIthumbsWin%
  }
  WinMove, ahk_id %hGDIWin%,, %GuiX%, %GuiY% ; , %mainWidth%, %mainHeight%
  WinMove, ahk_id %hGDIselectWin%,, %GuiX%, %GuiY% ; , %mainWidth%, %mainHeight%
  WinMove, ahk_id %hGDIinfosWin%,, %GuiX%, %GuiY% ; , %mainWidth%, %mainHeight%
}

IdentifyCtrlUnderMouse(mX, mY) {
  Static ctrlsList := {11:"OSDmsgsLine", 5:"PicVscroll", 6:"PicHscroll", 9:"ImgInfoBox", 7:"ImgNavBox", 8:"ImgHistoBox", 10:"ImgAnnoBox", 0:"PicOnGui1", 1:"PicOnGui2a", 2:"PicOnGui2b", 3:"PicOnGui2c", 4:"PicOnGui3"}

  ctrlName := A_GuiControl
  Loop, 12
  {
      a := A_Index - 1
      r := GetWindowPlacement(hPic%a%)
      ; fnOutputDebug(a "=" mX "|" mY "=" r.x "|" r.y)
      If isDotInRect(mX, mY, r.x, r.x + r.w, r.y, r.y + r.h)
      {
         ctrlName .= "|" ctrlsList[a]
         ; Break
      }
  }
  ; ToolTip, % ctrlName , , , 2
  Return ctrlName "|"
}

ResetLbtn() {
  If GetKeyState("LButton", "P")
     SetTimer, ResetLbtn, -60
  Else
     LbtnDwn := 0
}

WM_WINDOWPOSCHANGED(wP:=0, lP:=0, msg:=0, hwnd:=0) {
   If (hwnd && hwnd!=PVhwnd)  ; post-merge every window's pos-changes arrive; act only for the main window
      Return
   Static b
   WinGet, winStateu, MinMax, ahk_id %PVhwnd%
   If (winStateu=-1)
      Return

   WinGetPos, winX, winY, winWidth, winHeight, ahk_id %PVhwnd%
   a := "a" winX winY winWidth winHeight
   If (a!=b)
   {
      ; Random, z, -900, 900
      ; ToolTip, % z , , , 2
      If (tempBtnVisible!="null")
         SetTimer, RepositionTempBtnGui, -95

      SetTimer, saveMainWinPos, -35
      lastWinDrag := A_TickCount
      If (A_OSVersion="WIN_7" || isWinXP=1)
         SetTimer, updateGDIwinPos, -5

      If (ShowAdvToolbar=1 && lockToolbar2Win=1 && (A_TickCount - scriptStartTime>350))
      {
         If (runningLongOperation=1 || whileLoopExec=1)
            updateTlbrPosition()
         Else
            SetTimer, updateTlbrPosition, -15
      }
      b := a
  }
}

uiChangeMcursor(whichCursor) {
   Static hCursBusy := DllCall("user32\LoadCursorW", "UPtr", NULL, "Int", 32514, "UPtr")  ; IDC_WAIT
        , hCursN := DllCall("user32\LoadCursorW", "UPtr", NULL, "Int", 32512, "UPtr")  ; IDC_ARROW
        , hCursMove := DllCall("user32\LoadCursorW", "UPtr", NULL, "Int", 32646, "UPtr")  ; IDC_Hand
        , hCursCross := DllCall("user32\LoadCursorW", "UPtr", NULL, "Int", 32515, "UPtr")  ; IDC_Cross
        , hCursFinger := DllCall("user32\LoadCursorW", "UPtr", NULL, "Int", 32649, "UPtr")

  If (whichCursor="normal-extra")
  {
     userPendingAbortOperations := imageLoading := mustAbandonCurrentOperations := 0
     runningLongOperation := lastCloseInvoked := whileLoopExec := 0
     If qpvMainDll
        DllCall("qpvmain.dll\qpvBusyMonitorDisarm")
     setTaskbarIconState("normal")
     syncMenuBarState()
     If (slideShowRunning=1 || animGIFplaying=1)
        Return
     thisCursor := hCursN
  } Else If (slideShowRunning=1 || animGIFplaying=1)
     Return
  Else If (whichCursor="busy-img")
  {
     lastCloseInvoked := 0
     If (runningLongOperation=1)
        setTaskbarIconState("anim")
     thisCursor := hCursBusy
  } Else If (whichCursor="busy" && LbtnDwn!=1)
  {
     If (runningLongOperation=1)
        setTaskbarIconState("anim")
     thisCursor := hCursBusy
  } Else If (whichCursor="normal")
  {
     lastCloseInvoked := 0
     setTaskbarIconState("normal")
     thisCursor := hCursN
  } Else If (whichCursor="finger")
  {
     thisCursor := hCursFinger
  } Else If (whichCursor="move")
  {
     lastZeitPanCursor := A_TickCount
     thisCursor := hCursMove
  } Else If (whichCursor="cross")
  {
     thisCursor := hCursCross
     setTaskbarIconState("normal")
  } Else 
  {
     setTaskbarIconState("normal")
     thisCursor := hCursN
  }     

  DllCall("user32\SetCursor", "UPtr", thisCursor)
}

isQPVactive() {
    Static lastInvoked := 1, last := 1
    If ((A_TickCount - lastInvoked<450) && (last=0))
       Return last

    A := WinActive("A")
    lastInvoked := A_TickCount
    ; last := (A=hSetWinGui && AnyWindowOpen || A=PVhwnd || A=hGDIwin || A=hGDIthumbsWin || A=hGDIinfosWin || A=hGuiTip && mouseToolTipWinCreated=1 || A=hquickMenuSearchWin && VisibleQuickMenuSearchWin=1 || A=hQPVtoolbar && ShowAdvToolbar=1 || A=hfdTreeWinGui && folderTreeWinOpen=1) ? 1 : 0
    last := (A=hSetWinGui && AnyWindowOpen || isVarEqualTo(A, PVhwnd, hGDIwin, hGDIthumbsWin, hGDIinfosWin) || A=hGuiTip && mouseToolTipWinCreated=1 || A=hquickMenuSearchWin && VisibleQuickMenuSearchWin=1 || A=hQPVtoolbar && ShowAdvToolbar=1 || A=hfdTreeWinGui && folderTreeWinOpen=1 || A=hFlyOut && menusflyOutVisible=1 || ClrPick_IsActive()) ? 1 : 0
    Return last
}

showMouseTooltipStatusbar() {
    MouseGetPos, ,, OutputVarWin
    If (LbtnDwn=1 || menusflyOutVisible=1 || !lastWinStatus || !thumbsDisplaying) || (A_TickCount - lastZeitToolTip<1000) || (OutputVarWin!=PVhwnd)
       Return

    thisSize := OSDfontSize//3.5 + 2
    statusBarTooltipVisible := 1
    mouseCreateOSDinfoLine(lastWinStatus, thisSize)
    SetTimer, mouseTurnOFFtooltip, -4500
}

uiWM_MOUSEMOVE(wP, lP, msg, hwnd) {
  Static lastInvoked := 1, prevPos, lastTip := 1, prevArrayPos := [], darked := 0
  If ((A_TickCount - lastZeitPanCursor < 300) || !isQPVactive())
     Return

  If (wP&0x1)
  {
     LbtnDwn := 1
     SetTimer, ResetLbtn, -55
  }

  mX := lP & 0xFFFF
  mY := lP >> 16
  If (A_TickCount - prevFullIMGload<150)
     prevArrayPos := [mX, mY]
  ; MouseGetPos, mX, mY, OutputVarWin
  isSamePos := (isInRange(mX, prevArrayPos[1] + 3, prevArrayPos[1] - 3) && isInRange(mY, prevArrayPos[2] + 3, prevArrayPos[2] - 3)) ? 1 : 0
  thisWin := isVarEqualTo(hwnd, PVhwnd, hGDIwin, hGDIthumbsWin, hGDIinfosWin, hGDIselectWin) ? 1 : 0
  If (slideShowRunning=1 && isSamePos=1)
     Try DllCall("user32\SetCursor", "UPtr", 0)
  Else If (drawingShapeNow=1 && doNormalCursor=0 || liveDrawingBrushTool=1 || AnyWindowOpen=66 && FloodFillSelectionAdj=0) && (thisWin=1)
     uiChangeMcursor("cross")
  Else If ((whileLoopExec=1 || runningLongOperation=1 || imageLoading=1) && slideShowRunning!=1)
     uiChangeMcursor("busy")
  Else If (thumbsDisplaying=1 && !AnyWindowOpen && runningLongOperation!=2 && imageLoading!=1 && lastWinStatus)
  {
     ctrlu := IdentifyCtrlUnderMouse(mX, mY) 
     If VarContainsThis(ctrlu, "|PicOnGUI2a|", "|picVscroll|", "|ImgNavBox|")
     {
        pp := (thumbsDisplaying=1 && InStr(ctrlu, "ImgNavBox")) ? 0 : 1
        If pp
           uiChangeMcursor("finger")
        If (isSamePos=0 && (A_TickCount - lastZeitToolTip>1000) && InStr(ctrlu, "|PicOnGUI2a|"))
           SetTimer, showMouseTooltipStatusbar, -500
     } Else If (isSamePos=0)
        SetTimer, showMouseTooltipStatusbar, Off
  }

  If ((A_TickCount - scriptStartTime < 900) || (whileLoopExec=1 || runningLongOperation=1 || slideShowRunning=1))
     Return

  If (menusflyOutVisible=1)
  {
     WinGetPos, xu, yu, ww, hh, ahk_id %hFlyOut%
     If (xu && yu && ww && hh && (A_TickCount - lastTip>250))
     {
        MouseGetPos, , , OutputVarWin, hwnd, 2
        yu += hh + 2
        If (hwnd=hFlyBtn1)
           Tooltip, Search options [ `; ], % xu, % yu
        Else If (hwnd=hFlyBtn2)
           Tooltip, Toolbar [ Shift+F10 ], % xu, % yu
        Else If (hwnd=hFlyBtn3)
           Tooltip, Menu bar [ F10 ], % xu, % yu
        lastTip := A_TickCount
     } Else If (uiUseDarkMode=1)
     {
        HTT := GetWindowFromPos(xu + 5, yu + hh + 5)
        WinGetClass, classu, ahk_id %HTT%
        If (InStr(classu, "tooltips") && HTT!=darked)
        {
           darked := HTT
           DllCall("uxtheme\SetWindowTheme", "uptr", HTT, "str", "DarkMode_Explorer", "Uptr", 0)
        }
        ; ToolTip, % "p=" classu "`n" xu "|" yu "`n" xu2 "|" yu2 , , , 2
     } 
  }

  thisPos := mX "-" mY
  prevArrayPos := [mX, mY]
  If (A_TickCount - lastInvoked > 55) && (thisPos!=prevPos)
  {
     ; isThisWin :=(OutputVarWin=PVhwnd) ? 1 : 0
     thisPrefsWinOpen := (imgEditPanelOpened=1) ? 0 : AnyWindowOpen
     lastInvoked := A_TickCount
     If (slideShowRunning!=1 && !thisPrefsWinOpen && imageLoading!=1 && runningLongOperation!=1 && thumbsDisplaying!=1 && whileLoopExec!=1)
        QPV_post("MouseMoveResponder")
 
     prevPos := mX "-" mY
  }

  ; ToolTip, % title "= " isTitleBarVisible " - " TouchScreenMode " = " OutputVarWin " = " actif
  ; If (isTitleBarVisible=0 && userAllowWindowDrag=1 && TouchScreenMode=0 && (wP&0x1))
  specials := TestDraggableWindow()
  If (specials=1 && (wP&0x1) && (A_TickCount - lastWinDrag>45))
  {
     PostMessage, 0xA1, 2,,, ahk_id %PVhwnd%
     lastWinDrag := A_TickCount
     SetTimer, trackMouseDragging, -55
  } 
}

TestDraggableWindow() {
   If (isTitleBarVisible=0 && slideShowRunning!=1 && imageLoading!=1 && runningLongOperation!=1 && whileLoopExec!=1)
      specials := (GetKeyState("Shift", "T") && GetKeyState("Ctrl", "P")) ? 1 : 0
   Return specials
}

trackMouseDragging() {
    lastWinDrag := A_TickCount
}

WM_MOUSELEAVE(wP, lP, msg, hwnd) {
   hoverTlbrBtn(hwnd, 1)
   If !isUIrootWin(hwnd)  ; pre-merge this handler saw only the interface windows
      Return
    lastMouseLeave := A_TickCount
}

activateMainWin(wP:=0, lP:=0, msg:=0, hwnd:=0) {
   If (A_TickCount - scriptStartTime<2000) || (hwnd && !isUIrootWin(hwnd))  ; pre-merge this handler saw only the interface windows
      Return

   lastMouseLeave := A_TickCount
   LbtnDwn := 0
   Sleep, -1
   MouseGetPos, ,, winu
   ; z := identifyThisWin()
   If (winu!=hQPVtoolbar && editingSelectionNow=1 && slideShowRunning!=1 && imageLoading!=1 && runningLongOperation!=1 && thumbsDisplaying!=1
   && (A_TickCount - lastMenuZeit>300) && (A_TickCount - lastContextMenuZeit>200))
      QPV_post("MouseMoveResponder", "krill")

   If (menusflyOutVisible=1 && !uiVisibleMenuWin())
      SetTimer, hideMenuFlyOut, -50

   ; If (mouseToolTipWinCreated=1 && !z && !identifyParentWind())
   If (mouseToolTipWinCreated=1)
      SetTimer, mouseTurnOFFtooltip, -150
}

PVwinGuiSize(GuiHwnd, EventInfo, Width, Height) {
    PrevGuiSizeEvent := EventInfo
    stopGifORslidesPlayback()
    canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
    If (A_TickCount - scriptStartTime > 350)
       SetTimer, delayedGuiResizeUpdater, -15
}

delayedGuiResizeUpdater() {
    uiUpdateUIctrl(0)
    GuiGDIupdaterResize(PrevGuiSizeEvent)
}

PVwinGuiDropFiles(GuiHwnd, FileArray, CtrlHwnd, X, Y) {
   Static lastInvoked := 1
   If (MsgBox2hwnd || AnyWindowOpen>0 || colorPickerModeNow=1 || mustCaptureCloneBrush=1 || whileLoopExec=1 || drawingShapeNow=1 || runningLongOperation=1 || groppedFiles.Count()>0) || (A_TickCount - lastInvoked<300)
   {
      showDelayedTooltip("WARNING: The main window is busy, files dropped ignored.")
      Return
   }

   stopGifORslidesPlayback()
   canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
   lastInvoked := A_TickCount
   GuiHwnd := Format("{1:#x}", GuiHwnd)
   ToolTip, Please wait - processing dropped files list , , , 2
   ; ToolTip, % GuiHwnd "`n" PVhwnd "`n" hGDIwin "`n" hGDIthumbsWin "`n" hGDIselectWin "`n" hGDIinfosWin, , , 2
   For i, file in FileArray
       groppedFiles[A_Index] := Trimmer(file)

   SetTimer, dummyTimerProcessDroppedFiles, -200
   lastInvoked := A_TickCount
   Return
}

dummyTimerProcessDroppedFiles() {
   Static lastInvoked := 1, waitStart := 0
   totalGroppy := groppedFiles.Count()
   If (totalGroppy && A_TickCount - lastInvoked>=400 && imageLoading=1)
   {
      ; the image is still being drawn, as after the window is restored: the files wait for it, up to 2 s
      If !waitStart
         waitStart := A_TickCount
      If (A_TickCount - waitStart<3000)
      {
         SetTimer, dummyTimerProcessDroppedFiles, -50
         Return
      }
   }

   waitStart := 0
   If (!totalGroppy || (A_TickCount - lastInvoked<400) || imageLoading=1)
   {
      groppedFiles := []   ; a non-empty list is a busy test of PVwinGuiDropFiles()
      ToolTip, , , , 2
      If totalGroppy
         showDelayedTooltip("WARNING: The main window is busy, files dropped ignored.")
      Return
   }

   isCtrlDown := GetKeyState("Ctrl", "P")
   lastInvoked := A_TickCount
   vectorShape := imgFiles := foldersList := sldFile := ""
   countD := countV := countF := countFiles := 0
   ToolTip, Please wait - processing dropped files list , , , 2
   whileLoopExec := 1
   Loop, % totalGroppy
   {
      line := groppedFiles[A_Index]
      If !line
         Continue

      ; MsgBox, % A_LoopField
      If (A_Index>98700)
      {
         Break
      } Else If RegExMatch(line, "i)(.\.sld|.\.sldb)$")
      {
         countD++
         If !sldFile
            sldFile := line
      } Else If RegExMatch(line, "i)(.\.vqpv)$")
      {
         countV++
         vectorShape := line
      } Else If InStr(FileExist(line), "D")
      {
         countF++
         foldersList .= line "`n"
      } Else If RegExMatch(line, RegExFilesPattern)
      {
         countFiles++
         imgFiles .= line "`n"
      }
   }
   whileLoopExec := 0
   ; fnOutputDebug("regex: " RegExFilesPattern)
   If (countFiles>1 || countF>1)
      sldFile := ""

   ToolTip, , , , 2
   If !isCtrlDown
      isCtrlDown := GetKeyState("Ctrl", "P")
   If (!imgFiles && !sldFile && vectorShape)
      sldFile := vectorShape

   groppedFiles := []
   GuiDroppedFiles(imgFiles, foldersList, sldFile, countFiles, isCtrlDown)
   lastInvoked := A_TickCount
}

uiWM_DROPFILES(wParam, lParam, msg, hwnd) {
   ; the drops on the seed folders list; those on the main window go on to PVwinGuiDropFiles()
   If (hwnd!=hLVmainu)
      Return

   If (MsgBox2hwnd || whileLoopExec=1 || runningLongOperation=1 || imageLoading=1)
   {
      DllCall("shell32\DragFinish", "UPtr", wParam)
      Return 0
   }

   droppedList := ""
   ; 0xFFFFFFFF: DragQueryFile() gives the count of dropped items
   Loop, % DllCall("shell32\DragQueryFileW", "UPtr", wParam, "UInt", 0xFFFFFFFF, "UPtr", 0, "UInt", 0, "UInt")
   {
      size := DllCall("shell32\DragQueryFileW", "UPtr", wParam, "UInt", A_Index - 1, "UPtr", 0, "UInt", 0, "UInt") + 1
      VarSetCapacity(pathu, size*2, 0)
      If DllCall("shell32\DragQueryFileW", "UPtr", wParam, "UInt", A_Index - 1, "Str", pathu, "UInt", size, "UInt")
         droppedList .= pathu "`n"
   }

   DllCall("shell32\DragFinish", "UPtr", wParam)
   If (AnyWindowOpen=3)
   {
      fn := Func("addDroppedSeedFolders").Bind(droppedList)
      SetTimer, % fn, -150
   }
   Return 0
}

uiWM_NCLBUTTONDOWN(wParam, lParam, msg, hwnd) {
   If !isUIrootWin(hwnd)
      Return

   If (wParam = 20)  ; HTCLOSE: title-bar close button [X]
   {
      If (runningLongOperation=1 || imageLoading=1 || whileLoopExec=1)
      {
         byeByeRoutine("win-close")
         Return 0
      }
   }
}

uiWM_SYSCOMMAND(wParam, lParam, msg, hwnd) {
   If !isUIrootWin(hwnd)
      Return
   
   If ((wParam & 0xFFF0) = 0xF060)  ; SC_CLOSE
   {
      byeByeRoutine("win-close")
      Return 0
   }
}

uiWM_CLOSE(wParam, lParam, msg, hwnd) {
   If !isUIrootWin(hwnd)
      Return

   byeByeRoutine("win-close")
   Return 0
}

byeByeRoutine(eventu:=0, keyMode:=0) {
   Static lastInvokedThis := 1
   If (WinActive("A")=MsgBox2hwnd)
   {
      Gosub, WinMsgBoxGuiClose
      Gui, PVwin: Show
      Return
   }

   ; fnOutputDebug(A_ThisFunc "(): " eventu " | " keyMode)
   If (keyMode!=1)
   {
      If !ProcessCriticalKeys(eventu, 1)
         Return
   }

   canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
   If (A_TickCount - lastInvokedThis < 250)
      Return

   If (runningLongOperation!=1 && (imageLoading=1 || whileLoopExec=1) && animGIFplaying!=1)
   {
      ; SoundBeep , % 250 + 100*lastCloseInvoked, 100
      canCancelImageLoad := (canCancelImageLoad>=1) ? 4 : 0
      lastInvokedThis := A_TickCount
      ; native box under Critical, like the abort prompt: nothing queued may run in here
      msgResult := uiNativeYesNoPrompt("The main window seems to be busy at the moment. Do you want to force exit this application ?")
      If (msgResult="yes")
      {
         mustAbandonCurrentOperations := 1
         Try Run, %ComSpec% /c ping -n 9 127.0.0.1 >nul 2>&1 && taskkill /PID %QPVpid% /T /F,, Hide
         SetTimer, TimerExit, -8000
         QPV_post("TrueCleanup")
      } Else lastCloseInvoked := -1
      lastCloseInvoked++
   } Else If (runningLongOperation=1)
   {
      If (mustAbandonCurrentOperations!=1)
         askAboutStoppingOperations()
      Else
         lastCloseInvoked++
      Return
   } Else If (drawingShapeNow=1)
   {
       stopDrawingShape("cancel")
       lastInvokedThis := A_TickCount
       lastOtherWinClose := A_TickCount
   } Else If ((AnyWindowOpen || thumbsDisplaying=1 || slideShowRunning=1) && (imageLoading!=1 && runningLongOperation!=1)) || (animGIFplaying=1)
   {
      lastInvokedThis := A_TickCount
      If AnyWindowOpen
      {
         CloseWindow()
      } Else If stopGifORslidesPlayback(1)
      {
         lastOtherWinClose := A_TickCount
      } Else If (thumbsDisplaying=1)
      {
         If (eventu="escape")
         {
            SetTimer, ToggleThumbsMode, -25
            lastOtherWinClose := 1
         } Else
            exitAppu()
      } Else lastCloseInvoked++
   } Else If (StrLen(UserMemBMP)>3 && undoLevelsRecorded>1) || (currentFilesListModified=1)
   {
      exitAppu()
      ;  lastCloseInvoked++
   } Else If (markedSelectFile>50 && maxFilesIndex>100)
   {
      exitAppu("select-external")
      ;  lastCloseInvoked++
   } Else lastCloseInvoked := 5

   If (A_TickCount - lastOtherWinClose < 650)
      Return

   If (lastCloseInvoked>3)
   {
      SetTimer, TimerExit, -8000
      TrueCleanup()
   }
}

TimerExit() {
   ; SoundBeep , 900, 2000
   thisPID := GetCurrentProcessId()
   OutputDebug, QPV: forced exit. Secondary thread. PID=%thisPID%
   Process, Close, % thisPID
   ExitApp
}

PreventKeyPressBeep() {
   IfEqual,A_Gui,PVwin,Return 0 ; prevent keystrokes for the main window [PVwin] only
}

CreateTempGuiButton(btnList, killWin:=0, delayu:=0) {
; btnList: "Label,,Function||Label,,Function" with any number of buttons; the functions are called without parameters
; killWin: 1 destroys the bar, "force" shows it also outside the touch screen mode
; delayu: ms until the bar hides; to keep it, turn off the DestroyTempBtnGui timer after the call
    Critical, On
    Static bgrColor := 112288, txtColor := "ddeeFF", prevBtnList := ""
    If (killWin=1)
    {
       DestroyTempBtnGui("now")
       Return
    }

    If !delayu
       delayu := defaultTempBtnDisplay

    If (prevBtnList=btnList && tempBtnVisible!="null")
    {
       keepTempBtnGui(delayu)
       SetTimer, DestroyTempBtnGui, 250
       Return
    }

    If (TouchScreenMode!=1 && !InStr(killWin, "force") || runningLongOperation=1)
       Return

    btns := []
    btnArray := StrSplit(btnList, "||")
    Loop, % btnArray.Count()
    {
       thisBtn := StrSplit(btnArray[A_Index], ",,")
       If (thisBtn[1]="")
          Continue

       If (IsFunc(thisBtn[2])=1)
          btns.Push(thisBtn)
       Else
          addJournalEntry("ERROR " A_ThisFunc "(): no function to call without parameters: " thisBtn[2] " [" thisBtn[1] "]")
    }

    DestroyTempBtnGui("now")
    If (btns.Count()<1)
       Return

    thisFntSize := Round(OSDfontSize*0.45)
    If (thisFntSize<9)
       thisFntSize := 9

    Sleep, 25
    Gui, TempBtnGui: -DPIScale -Caption +ToolWindow +E0x8000000 +hwndhGuiBtn +Owner%PVhwnd%   ; WS_EX_NOACTIVATE
    Gui, TempBtnGui: Margin, % thisFntSize + 10, % thisFntSize
    Gui, TempBtnGui: Color, c%bgrColor%
    disableWindowPenServices(hGuiBtn)
    Gui, TempBtnGui: Font, s%thisFntSize% Bold Q5, Arial
    Loop, % btns.Count()
    {
       thisLabel := btns[A_Index, 1], thisFunc := btns[A_Index, 2]
       posu := (A_Index>1) ? "x+" OSDfontSize : ""
       Gui, TempBtnGui: Add, Text, %posu% c%txtColor% +hwndhTemp, % thisLabel
       fn := Func("tempBtnGuiClick").Bind(thisFunc)
       GuiControl, TempBtnGui: +g, %hTemp%, % fn
       disableWindowPenServices(hTemp)
    }

    WinGetPos, winPosX, winPosY, , , ahk_id %PVhwnd%
    ; AHK limits the first Show of a window to the work area; the second one fits all the buttons
    Gui, TempBtnGui: Show, NoActivate Hide x%winPosX% y%winPosY%, GuiActionBtn
    Gui, TempBtnGui: Show, NoActivate AutoSize Hide, GuiActionBtn
    WinGetPos, , , gWid, gHeig, ahk_id %hGuiBtn%
    roundedCsize := Round(thisFntSize/1.7) + 15
    WinSet, Transparent, 230, ahk_id %hGuiBtn%
    WinSet, Region, 0-0 R%roundedCsize%-%roundedCsize% w%gWid% h%gHeig%, ahk_id %hGuiBtn%
    tempBtnVisible := hGuiBtn
    tempBtnBuiltAt(1)
    prevBtnList := btnList
    RepositionTempBtnGui()
    keepTempBtnGui(delayu, 1)
    SetTimer, DestroyTempBtnGui, 250
}

RepositionTempBtnGui() {
    Critical, On
    If (tempBtnVisible="null")
       Return

    thisFntSize := Round(OSDfontSize*0.45)
    If (thisFntSize<9)
       thisFntSize := 9

    WinGetPos, winPosX, winPosY, , Heig, ahk_id %PVhwnd%
    WinGetPos, , , , gHeig, ahk_id %tempBtnVisible%
    offsetuY := scrollBarHy ? scrollBarHy : 0
    tlbrBonusX := (adjustCanvas2Toolbar()=1) ? ToolbarWinW : 0
    Final_x := winPosX + thisFntSize * 2 + tlbrBonusX
    Final_y := winPosY + Heig - thisFntSize * 2 - gHeig - offsetuY//2
    Gui, TempBtnGui: Show, NoActivate AutoSize x%Final_x% y%Final_y%, GuiActionBtn
}

tempBtnGuiClick(thisFunc) {
; g-label of each button, bound to its function; the event arguments AHK appends are dropped
; taps in a new bar's first 450 ms are dropped: they belong to the double tap that made the bar
    If ((A_TickCount - tempBtnBuiltAt()<450) || runningLongOperation=1)
       Return

    keepTempBtnGui(defaultTempBtnDisplay)
    If (WinActive("A")!=PVhwnd)
       WinActivate, ahk_id %PVhwnd%

    %thisFunc%()
    keepTempBtnGui(defaultTempBtnDisplay)
}

tempBtnBuiltAt(setNow:=0) {
; A_TickCount when the visible bar was built
    Static builtAt := 0
    If setNow
       builtAt := A_TickCount
    Return builtAt
}

keepTempBtnGui(ms:="", fresh:=0) {
; Keeps the bar for at least ms from now; returns the A_TickCount after which it may hide
    Static hideAt := 0
    If (ms!="")
       hideAt := fresh ? A_TickCount + ms : Max(hideAt, A_TickCount + ms)
    Return hideAt
}

DestroyTempBtnGui(dummy:=0) {
; Every 250 ms: hides the bar once its keepTempBtnGui() time is up; the mouse over the bar adds 4 s.
; dummy="now" hides it at once.
    Critical, On
    If (dummy!="now" && tempBtnVisible!="null" && runningLongOperation=0)
    {
       MouseGetPos, , , OutputVarWin
       thisWin := WinActive("A")
       If (OutputVarWin=tempBtnVisible && (thisWin=PVhwnd || thisWin=hSetWinGui))
          keepTempBtnGui(defaultTempBtnDisplay)
       If (A_TickCount<keepTempBtnGui())
          Return
    }

    SetTimer, DestroyTempBtnGui, Off
    Gui, TempBtnGui: Destroy
    tempBtnVisible := "null"
}

destroyMenuFlyout() {
   wasMenuFlierCreated := 0
   Gui, menuFlier: Destroy
   Tooltip
}

guiCreateMenuFlyout() {
   Critical, on
   Static m := 2
   h := LargeUIfontValue * 2 + 1
   Gui, menuFlier: +AlwaysOnTop -MinimizeBox -SysMenu -Caption +ToolWindow +hwndhFlyOut
   If (uiUseDarkMode=1)
   {
      brd := "+border"
      Gui, menuFlier: Color, 212121
      Gui, menuFlier: Font, s12 Bold cFFffFF
   } Else
   {
      brd := ""
      Gui, menuFlier: Color, EEeeEE
      Gui, menuFlier: Font, s12 Bold c111111
   }

   Gui, menuFlier: Margin, 0, 0
   Gui, menuFlier: Add, Text, %brd% Center +0x200 x0 y0 w%h% h%h% hwndhFlyBtn1 +TabStop, S
   Gui, menuFlier: Add, Text, %brd% Center +0x200 x+%m% wp hp hwndhFlyBtn2 +TabStop, T
   Gui, menuFlier: Add, Text, %brd% Center +0x200 x+%m% wp hp hwndhFlyBtn3 +TabStop, M
   wasMenuFlierCreated := 1
}

hideMenuFlyOut() {
    MouseGetPos,,, OutputVarWin
    If (OutputVarWin!=hFlyOut && !uiVisibleMenuWin())
       coreHideMenuFlyout()
    Else If (menusflyOutVisible=1)
       SetTimer, hideMenuFlyOut, -35
}

coreHideMenuFlyout() {
    Tooltip
    menusflyOutVisible := 0
    flyoutAnchorMenu := 0
    uiStopMenuTimer()
    Gui, menuFlier: Hide
    Gui, MclickH: Hide
    SetTimer, hideMenuFlyOut, Off
}

invokeGivenMenuBarPopup(n) {
   n := clampInRange(n, 1, menuTotalIndex, 1)
   funcu := menuJITlist[n]
   If IsFunc(funcu)
   {
      lastMenuZeit := A_TickCount
      %funcu%(n)
   }
}

BuildMenuBar(modus:=0) {
; the key and value pairs is: menu-name:func-name-suffix
; menu-name is visible to the user, on the menu bar 
; func-name-suffix is added to function names that begin with "InvokeMenuBar"
; each list of pairs describe the menus for each app mode
; also see: uiMenuNameForBuilder() where ahk menu names are listed.
; the menuJITmap and menuJITlist are used by uiMenuBarJITrebuild()
   Static menusListImgView := "File:File|Edit:Edit|Selection:Selection|Image:Image|Captions:Captions|Slides:Slides|Find:Find|List:List|Navigate:Navigate|View:View|Interface:Interface|Settings:Settings|Help:Help"
        , menusListImgEditor := "File:EditorFile|Edit:Edit|Selection:EditorSelection|Image:Image|Live tools:EditorTools|View:View|Interface:Interface"
        , menusListAlphaMasking := "Alpha mask:AlphaMask|View:View|Interface:Interface"
        , menusListVectorEditor := "File:VectorFile|Edit:VectorEdit|Selection:VectorSelection|View:VectorView|Interface:VectorInterface"
        , menusListThumbsMode := "File:File|Edit:Edit|Selection:Selection|Image:Image|Slides:Slides|Find:Find|List:List|Sort:Sort|Navigate:Navigate|View:View|Interface:Interface|Settings:Settings|Help:Help"
        , menusListWelcomeView := "File:File|Edit:Edit|Interface:Interface|Settings:Settings|Help:Help"

   If (modus="welcome")
      menusList := menusListWelcomeView
   Else If (modus="freeform" || drawingShapeNow=1)
      menusList := menusListVectorEditor
   Else If isNowAlphaPainting()
      menusList := menusListAlphaMasking
   Else If (imgEditPanelOpened=1 && AnyWindowOpen)
      menusList := menusListImgEditor
   Else If (thumbsDisplaying=1)
      menusList := menusListThumbsMode
   Else
      menusList := menusListImgView

   menuArray := []
   menuTotalIndex := 0
   menuHotkeys := "|"
   menuJITmap := {}, menuJITlist := []  ; HMENU -> builder map for the WM_INITMENUPOPUP hook
   kbdContext := defineKBDcontexts(-1)
   Loop, Parse, menusList, |
   {
      ; generate the list of hotkeys for the menu bar items: eg. alt + f
      k := StrSplit(A_LoopField, ":")
      n := SubStr(k[1], 1, 1)
      n2 := SubStr(k[1], 2, 1)
      lbl := (forbiddenAltKeys(n, kbdContext) || InStr(menuHotkeys, "!" n "|")) ? k[1] : "&" k[1]
      suffix := k[2]
      menaName := uiMenuNameForBuilder(suffix)
      hSub := 0
      Try hSub := MenuGetHandle(menaName)
      If !hSub
      {
         Menu, % menaName, Add, building the menu..., dummy
         Try hSub := MenuGetHandle(menaName)
      }

      uiKmenu(lbl, ":" menaName)
      If hSub
      {
         menuJITmap[hSub] := "InvokeMenuBar" suffix
         menuJITlist.Push("InvokeMenuBar" suffix)
      }

      If !InStr(lbl, "&")
      {
         lbl := (forbiddenAltKeys(n2, kbdContext) || InStr(menuHotkeys, "!" n2 "|")) ? k[1] : n "&" SubStr(k[1], 2)
         menuHotkeys .= (!InStr(menuHotkeys, "!" n2 "|") && InStr(lbl, "&")) ? "!" n2 "|" : ".|"
      } Else
         menuHotkeys .= (!InStr(menuHotkeys, "!" n "|") && InStr(lbl, "&")) ? "!" n "|" : ".|"
   }
}

uiKmenu(labelu, funcu, mena:="PVbar", actu:="Add") {
   If (actu="add")
   {
      If (funcu="-")
         Menu, % mena, % actu
      Else
         Menu, % mena, % actu, % labelu, % funcu

      menuTotalIndex++
      t := StrReplace(labelu, "&")
      menuArray[menuTotalIndex] := [t, funcu, labelu, "Enable"]
      menuArray[t] := [funcu, menuTotalIndex, labelu]
   }
}

updateTlbrPosition() {
  If (lockToolbar2Win!=1 || ShowAdvToolbar!=1)
     Return

  JEE_ClientToScreen(PVhwnd, 0, 0, UserToolbarX, UserToolbarY)
  ; fnOutputDebug(UserToolbarX "|" UserToolbarY)
  tX := Round(UserToolbarX),    tY := Round(UserToolbarY)
  WinMove, ahk_id %hQPVtoolbar%, , % tX, % tY
  SetTimer, uiUpdateUIctrl, -100
  ; Gui, OSDguiToolbar: Show, NoActivate x%tX% y%tY%, QPV toolbar
}

UpdateMenuBar(modus:=0, tt:=0) {
   Static hasRan := 0, prevState
   If !hasRan
   {
      Menu, PVmanu, Add, MENU, dummy
      hasRan := 1
   }

   thisState := "a" imgEditPanelOpened tt AnyWindowOpen thumbsDisplaying maxFilesIndex drawingShapeNow modus undoLevelsRecorded showMainMenuBar isNowAlphaPainting() openingPanelNow whileLoopExec
   ; ToolTip, % "lol"  isNowAlphaPainting() isAlphaMaskWindow()  , , , 2
   If !showMainMenuBar
      prevState := thisState

   ; ToolTip, % thisState "`n" prevState , , , 2
   If (prevState=thisState)
   {
      syncMenuBarState()
      SetTimer, updateTlbrPosition, -300
      Return
   }

   Gui, PVwin: Menu, PVmanu
   Try Menu, PVbar, Delete
   If (showMainMenuBar!=1)
   {
      Sleep, -1
      Gui, PVwin: Menu
      Return
   }

   ; Sleep, -1
   BuildMenuBar(modus)
   syncMenuBarState()   ; before attaching, so the bar is created already in this state
   Gui, PVwin: Menu, PVbar
   prevState := thisState
   SetTimer, updateTlbrPosition, -300
}

VarContainsThis(value, vals*) {
   yay := 0
   for index, param in vals
   {
       If InStr(value, param)
       {
          yay := 1
          Break
       }
   }
   Return yay
}

ProcessCriticalKeys(keyu, closeMode:=0) {
   Critical, on
   Static lastInvoked := 1, counter := 0, prevKey, prevID
   If (keyu="give-back")
      Return [prevKey, counter, lastInvoked, prevID]

   If (!identifyThisWin() && closeMode=0 || (A_TickCount - lastOtherWinClose<300) || (A_TickCount - lastInvoked<40) || !keyu)
      Return

   If (A_TickCount - lastInvoked>250)
      counter := 0

   callMain := 0
   ; fnOutputDebug(A_ThisFunc "(): " keyu)
   isSpaceOkay := (!AnyWindowOpen || imgEditPanelOpened=1) ? 1 : 0
   isSpaceOkay := (thumbsDisplaying!=1 && isSpaceOkay=1 && maxFilesIndex>0 && IMGresizingMode=4) ? 1 : 0
   imgEdit := isImgEditingNow()
   If ((colorPickerModeNow>=1 || mustCaptureCloneBrush=1) && imgEdit=1)
   {
      If (keyu ~= "i)(Escape|win\-close|\!F4|\^F4|F10|COLON|Enter|Space|Tab|Delete|BackSpace)")
      {
         lastOtherWinClose := A_TickCount
         If (colorPickerModeNow>=1)
            colorPickerModeNow := (keyu="Enter" && colorPickerModeNow>=1) ? 2 : 3
         If (mustCaptureCloneBrush=1)
            StopCaptureClickStuff(keyu)
      } Else If (mustCaptureCloneBrush=1)
      {
         If (keyu ~= "i)(A|.?SLASH|V|H|T|\+T|F|\+F|EQUAL|MINUS|Left|Right|Up|Down)")
            callMain := 1
      }
   } Else If ((slideShowRunning=1 || animGIFplaying=1) && imgEdit=1)
   {
      If (keyu ~= "i)(Escape|win\-close|\!F4|\^F4|.?F..?|COLON|Enter|Space|Tab|Left|Right|Up|Down|PgUp|PgDn|Home|End|BackSpace|Delete)")
      {
         prevID := "a" currentFileIndex resultedFilesList[currentFileIndex, 1]
         stopGifORslidesPlayback(1)
         lastInvoked := A_TickCount ; GIFs stop inside autoChangeDesiredFrame() and slides in theSlideShowCore()
      } Else If (keyu ~= "i)(A|X|.?SLASH|\+BSLASH|G|\+G|I|V|H|T|\+T|F|\+F|EQUAL|MINUS|COMMA|PERIOD|\+COMMA|\+PERIOD|NUMPADMULT)")
         callMain := 1
   } Else If (isVarEqualTo(keyu, "Escape", "win-close", "!F4") || ((keyu="Enter" || keyu="Space") && runningLongOperation=1))
   {
      byeByeRoutine(keyu, 1)
   } Else If (keyu="Space" && isSpaceOkay=1 && imgEdit=1 && runningLongOperation=0)
   {
      uiChangeMcursor("move")
   } Else If (canCancelImageLoad=1 && runningLongOperation=0 && !AnyWindowOpen)
   {
      If (keyu ~= "i)(Left|Right|Up|Down|PgUp|PgDn|Home|End|BackSpace|Delete|Enter)")
         canCancelImageLoad := 4
      Else If (keyu="Escape" || keyu="win-close" || keyu="!F4")
         byeByeRoutine(keyu, 1)
   } Else callMain := 1

   If (runningLongOperation=1 && callMain=1)
      callMain := 0

   ; ToolTip, % keyu "|" counter "|" callMain, , , 2
   lastInvoked := A_TickCount
   If (keyu=prevKey && keyu)
      counter++
   Else 
      counter := 0

   prevKey := keyu
   Return callMain
}

uiWM_KEYDOWN(wParam, lParam, msg, hwnd) {
    Critical, on
    ; WM_SYSKEYDOWN is message 0x104
    vk_shift := DllCall("GetKeyState","Int", 0x10, "short") >> 16
    vk_ctrl := DllCall("GetKeyState","Int", 0x11, "short") >> 16
    If (msg=0x104 && showMainMenuBar=1 && wParam>=0x41 && wParam<=0x5A && !vk_shift && !vk_ctrl)
    {
       ; open menu bar when alt + n is pressed.
       ; the letters the bar may claim are decided when it is built via UpdateMenuBar() and forbiddenAltKeys()
       If InStr(menuHotkeys, "!" Chr(wParam + 32) "|")
       {
          ; send WM_SYSCOMMAND message with SC_KEYMENU
          DllCall("user32\PostMessageW", "UPtr", PVhwnd, "UInt", 0x0112, "UPtr", 0xF100, "UPtr", wParam + 32)
          Return 0
       }
    }

    If (msg=0x104 && wParam=0x20 && !vk_shift && !vk_ctrl)
    {
       ; on Alt+Space: send WM_SYSCOMMAND message with SC_KEYMENU
       DllCall("user32\PostMessageW", "UPtr", PVhwnd, "UInt", 0x0112, "UPtr", 0xF100, "UPtr", 0x20)
       Return 0
    }

    vk_code := Format("{1:x}", wParam)
    If (isInRange(vk_code, 21, 28) || isVarEqualTo(vk_code, "6B", "6D", "BB", "BD", "D"))
       navKeysCounter++

    If (statusBarTooltipVisible=1)
       mouseTurnOFFtooltip()

    If (A_TickCount - lastOtherWinClose<300)
       Return 0

    vk_hwnd := WinActive("A")
    vk_alt := (msg=260) ? -1 : DllCall("GetKeyState","Int", 0x12, "short") >> 16
    keyu := constructKbdKey(vk_shift, vk_ctrl, vk_alt, vk_code)
    If (vk_code!=10 && vk_code!=11 && vk_code!=12 && keyu!="") ; shift, control, alt
    {
       callMain := ProcessCriticalKeys(keyu, 0)
       If (callMain=1)
       {
          hotkate := keyu
          SetTimer, PreProcessKbdKey, -15
       } 
       Return 0
    }
}

uiVisibleMenuWin(ptX:="", ptY:="") {
   WinGet, menuWins, List, % "ahk_class #32768 ahk_pid " QPVpid
   Loop, % menuWins
   {
      w := menuWins%A_Index%
      If !DllCall("user32\IsWindowVisible", "UPtr", w)
         Continue
      If (ptX != "" && ptY != "")
      {
         WinGetPos, mX, mY, mW, mH, ahk_id %w%
         If (ptX >= mX && ptX < mX + mW && ptY >= mY && ptY < mY + mH)
            Return w
      } Else
         Return w
   }
   Return 0
}

ShowClickHalo(mX, mY, BoxW, BoxH, boxMode, msgu:="", stay:=0) {
    Static lastInvoked := 1, wasCreated := 0, hClickHalo

    Critical, On
    If ((A_TickCount - lastInvoked < 100) || !BoxW || !BoxH)
       Return

    lastInvoked := A_TickCount
    If (!mX && !mY)
       GetPhysicalCursorPos(mX, mY)

    If (boxMode=0)
    {
       mX := mX - BoxW//2
       mY := mY - BoxW//2
    }

    If (wasCreated=1)
    {
       displayClickHalo(mX, mY, BoxW, BoxH, boxMode, msgu, hClickHalo, stay)
       Return
    }

    Gui, MclickH: Destroy
    Sleep, 20
    modus := msgu ? "" : "+E0x20 +E0x8000000"
    Gui, MclickH: +AlwaysOnTop -DPIScale -Caption +ToolWindow +Owner %modus% +hwndhClickHalo
    Gui, MclickH: Color, 0099FF
    ; Gui, MclickH: Show, NoActivate Hide x%mX% y%mY% w%BoxW% h%BoxH%, WinMouseClick
    ; WinSet, ExStyle, 0x20, WinMouseClick
    If !msgu
       msgu := "QPV blip"

    ; fnOutputDebug(msgu "|" stay)
    displayClickHalo(mX, mY, BoxW, BoxH, boxMode, msgu, hClickHalo, stay)
    WinSet, Transparent, 128, ahk_id %hClickHalo%
}

displayClickHalo(mX, mY, BoxW, BoxH, boxMode, msgu, hwnd, stay) {
    If (mX!="" && mY!="")
       Gui, MclickH: Show, NoActivate x%mX% y%mY% w%BoxW% h%BoxH%, %msgu% ; ahk_id %hClickHalo%

    If (boxMode=0)
       WinSet, Region, 0-0 W%BoxW% H%BoxH% E, ahk_id %hwnd%
    Else
       WinSet, Region,, ahk_id %hwnd%

    WinSet, AlwaysOnTop, On, ahk_id %hwnd%
    If !stay
       SetTimer, DestroyClickHalo, -300
}

DestroyClickHalo() {
    Gui, MclickH: Hide
}

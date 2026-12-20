// busy-monitor.h
//
// Watches Escape and clicks while the script runs a long operation. Inside one long
// call the script reads no messages, and after 5 s Windows covers its windows with
// ghost windows, so that input never reaches it. This thread reads the input state
// instead and latches a request that determineTerminateOperation() turns into the
// "stop?" prompt. It sends no message to the script's windows and takes no lock.
//
// written by Marius Șucan with Claude Opus 5.5

#ifndef QPV_BUSY_MONITOR_H
#define QPV_BUSY_MONITOR_H

typedef HWND (WINAPI *QPV_HUNGWINDOWFROMGHOST)(HWND);

struct BusyMonitorPoll {
    LONG generation;
    bool escDown;
    bool lDown;
    bool rDown;
    bool mDown;
    bool qpvInFront;
};

static std::atomic<int>        bmArmed(0);
static std::atomic<int>        bmRequested(0);
static std::atomic<LONG>       bmGeneration(0);
static std::atomic<HWND>       bmMainWin(nullptr);
static std::atomic<HWND>       bmPanelWin(nullptr);
static std::atomic<ULONGLONG>  bmArmedAt(0);
static std::atomic<int>        bmGraceMs(0);
static HANDLE                  bmWake = NULL;
static bool                    bmThreadStarted = false;
static QPV_HUNGWINDOWFROMGHOST bmHungWindowFromGhost = NULL;

static HWND bmRealWindow(HWND hwnd) {
// a ghost window maps to the hung window it stands in for
    WCHAR cls[8];
    if (hwnd && bmHungWindowFromGhost && GetClassNameW(hwnd, cls, 8)==5 && wcscmp(cls, L"Ghost")==0)
    {
        HWND hung = bmHungWindowFromGhost(hwnd);
        if (hung)
            return hung;
    }
    return hwnd;
}

static bool bmIsWatched(HWND hwnd, HWND mainWin, HWND panelWin) {
    return hwnd && (hwnd==mainWin || hwnd==panelWin);
}

static bool bmIsOwnWindow(HWND hwnd) {
    DWORD pid = 0;
    return hwnd && GetWindowThreadProcessId(hwnd, &pid) && pid==GetCurrentProcessId();
}

static bool bmClickInWatchedClient(HWND mainWin, HWND panelWin) {
// WindowFromPoint() skips the viewport layers [disabled, WS_EX_TRANSPARENT] and
// returns the main window under them; the toolbar is a window of its own
    POINT pt;
    if (!GetCursorPos(&pt))
        return false;

    HWND root = bmRealWindow(GetAncestor(WindowFromPoint(pt), GA_ROOT));
    if (!bmIsWatched(root, mainWin, panelWin))
        return false;

    RECT rc;
    POINT org = {0, 0};
    if (!GetClientRect(root, &rc) || !ClientToScreen(root, &org))
        return false;

    return pt.x>=org.x && pt.y>=org.y && pt.x<org.x + rc.right && pt.y<org.y + rc.bottom;
}

static void bmPollOnce(BusyMonitorPoll &st, ULONGLONG now) {
// A press counts when its key or button goes down after the grace period. A click
// also needs QPV in front at the previous poll: the click that brings it forward
// does not count.
    const LONG gen = bmGeneration.load();
    const HWND mainWin = bmMainWin.load();
    const HWND panelWin = bmPanelWin.load();
    const ULONGLONG armedAt = bmArmedAt.load();
    const ULONGLONG elapsed = (now>armedAt) ? now - armedAt : 0;
    const bool inGrace = gen!=st.generation || elapsed<(ULONGLONG)bmGraceMs.load();
    const bool escDown = (GetAsyncKeyState(VK_ESCAPE) & 0x8000)!=0;
    const bool lDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000)!=0;
    const bool rDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000)!=0;
    const bool mDown = (GetAsyncKeyState(VK_MBUTTON) & 0x8000)!=0;
    const HWND fg = bmRealWindow(GetForegroundWindow());
    if (!inGrace)
    {
        const bool esc = escDown && !st.escDown && bmIsWatched(fg, mainWin, panelWin);
        const bool pressed = (lDown && !st.lDown) || (rDown && !st.rDown) || (mDown && !st.mDown);
        if (esc || (pressed && st.qpvInFront && bmClickInWatchedClient(mainWin, panelWin)))
            bmRequested.store(1);
    }

    st.generation = gen;
    st.escDown = escDown;
    st.lDown = lDown;
    st.rDown = rDown;
    st.mDown = mDown;
    st.qpvInFront = bmIsOwnWindow(fg);
}

static DWORD WINAPI bmThreadProc(LPVOID) {
    BusyMonitorPoll st = {};
    st.generation = -1;
    for (;;)
    {
        if (bmArmed.load())
        {
            bmPollOnce(st, GetTickCount64());
            WaitForSingleObject(bmWake, 50);
        } else
            WaitForSingleObject(bmWake, INFINITE);
    }
}

static bool bmStartThread() {
    if (bmThreadStarted)
        return true;

    if (!bmWake)
        bmWake = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!bmWake)
        return false;

    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32)
        bmHungWindowFromGhost = reinterpret_cast<QPV_HUNGWINDOWFROMGHOST>(GetProcAddress(hUser32, "HungWindowFromGhostWindow"));

    // the thread never ends, so the DLL must never unload under it
    HMODULE hSelf = NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&bmWake), &hSelf);
    HANDLE hThread = CreateThread(NULL, 0, bmThreadProc, NULL, 0, NULL);
    if (!hThread)
        return false;

    SetThreadPriority(hThread, THREAD_PRIORITY_HIGHEST);
    CloseHandle(hThread);
    bmThreadStarted = true;
    return true;
}

DLL_API void DLL_CALLCONV qpvBusyMonitorDisarm() {
    bmArmed.store(0);
    bmRequested.store(0);
}

DLL_API int DLL_CALLCONV qpvBusyMonitorArm(HWND mainWin, HWND panelWin, int graceMs) {
// Watches the main window and the panel until qpvBusyMonitorDisarm(). Presses in the
// first graceMs are ignored and an unanswered request is dropped. Returns 0 when
// there is no window to watch or the thread could not start.
    mainWin = IsWindow(mainWin) ? mainWin : NULL;
    panelWin = IsWindow(panelWin) ? panelWin : NULL;
    if ((!mainWin && !panelWin) || !bmStartThread())
    {
        qpvBusyMonitorDisarm();
        return 0;
    }

    bmMainWin.store(mainWin);
    bmPanelWin.store(panelWin);
    bmGraceMs.store((graceMs>0) ? graceMs : 0);
    bmArmedAt.store(GetTickCount64());
    bmRequested.store(0);
    bmGeneration.fetch_add(1);
    bmArmed.store(1);
    SetEvent(bmWake);
    return 1;
}

DLL_API int DLL_CALLCONV qpvBusyMonitorRequested() {
// 1 when Escape or a click in a watched window waits for the prompt
    return (bmArmed.load() && bmRequested.load()) ? 1 : 0;
}

DLL_API void DLL_CALLCONV qpvBusyMonitorClear() {
// the prompt answered every press made before it closed
    bmRequested.store(0);
}

#endif // QPV_BUSY_MONITOR_H

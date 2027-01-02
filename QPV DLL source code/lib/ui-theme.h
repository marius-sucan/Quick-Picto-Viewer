// ui-theme.h
//
// Theme painting for the script's panels.
//
// Tab controls, dark theme. With a window background colour set, AutoHotkey owner-draws
// the tabs without a theme, leaves the classic light frame around them and answers the
// colour messages of the Tab3 page [the "ahk_dlg" window property] with the window's own
// brush. A window procedure chained on the tab control paints its whole strip and frame;
// one chained on its page gives the page and its static controls the page colour.
//
// Sliders, both themes. A horizontal trackbar is painted as a bar with a knob at its
// position, filled up to the knob, or from the middle of the range out to it, or not at
// all, with the script's label centred on it. The knob has its own colours for the mouse
// over the slider and for a click or a drag. The script keeps its own mouse, key and wheel
// handling: the trackbar's is switched off, and a click or a double click reaches the
// parent as WM_HSCROLL with QPV_SLIDER_CLICK or QPV_SLIDER_DBLCLICK.
//
// Buttons, both themes. Push buttons, and check boxes or radio buttons drawn as push
// buttons, are painted in the script's palette. The button keeps its own states, keys and
// text; the script can give it a label to show instead, or an icon. In high contrast it
// paints itself, with the label if it has one; an icon button is painted in the system
// colours, its icon in the text colour.
//
// Up/down controls, both themes. Those created with UDS_HORZ are painted as a down and an
// up arrow side by side, in the palette of the buttons, or in the system colours in high
// contrast. The control keeps its own mouse and key handling.
//
// Edit fields, dark theme. They get the dark scroll bars of Windows, and those with a
// border get a background of their own and a border of one line. The border changes colour
// while the field has the focus; both do while it is disabled. The fields of combo boxes get
// only the background, and only while enabled. Read-only fields have a text colour of their
// own. In fields with a border and one row, a margin above the text centres it vertically.
// In high contrast the border is the one of Windows and there is no margin.
//
// List view headers, dark theme. The header cells are painted in the script's colours, with
// a line under the column the rows are sorted by. Nothing tells which one it is: a chained
// list view procedure notes the column whose texts are read for the sort. The line goes
// away when the list is emptied. In high contrast the header is the one of Windows.
//
// Menu bar, dark theme. Windows has no documented way to colour it. It asks the window to
// paint the bar and each of its items through two undocumented messages, answered by a
// procedure chained on the main window. Without them, and in high contrast, the menu bar
// is the one of Windows.
//
// written by Marius Șucan with Claude Opus 5.5

#ifndef QPV_UI_THEME_H
#define QPV_UI_THEME_H

#include <commctrl.h>
#include <uxtheme.h>
#include <vsstyle.h>

#pragma comment(lib, "uxtheme.lib")

#define QPV_DARKTAB_PROP L"qpv_darktab"

struct QpvDarkTab {
    WNDPROC  tabProc;
    WNDPROC  pageProc;
    HWND     page;
    COLORREF window;
    COLORREF pageClr;
    COLORREF line;
    COLORREF accent;
    COLORREF text;
    COLORREF dimText;
    COLORREF hot;
    HBRUSH   pageBrush;
    int      hotItem;
    int      selItem;
    bool     tracking;
    int      refs;
};

static LRESULT CALLBACK qpvDarkTabProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK qpvDarkTabPageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

static COLORREF dtColour(UINT rgb) {
// the script passes 0xRRGGBB
    return RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

static void dtFill(HDC dc, int left, int top, int right, int bottom, COLORREF clr) {
    RECT rc = { left, top, right, bottom };
    SetBkColor(dc, clr);
    ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &rc, NULL, 0, NULL);
}

static void dtRelease(QpvDarkTab *st) {
    if (--st->refs > 0)
       return;

    if (st->pageBrush)
       DeleteObject(st->pageBrush);
    delete st;
}

static int dtBodyTop(HWND tab, int count) {
// the frame's top line: under the row next to the page, and above the page itself
    int top = 0;
    for (int i = 0; i < count; i++)
    {
        RECT r;
        if (SendMessageW(tab, TCM_GETITEMRECT, (WPARAM)i, (LPARAM)&r) && r.bottom > top)
           top = r.bottom;
    }

    RECT d;
    GetClientRect(tab, &d);
    SendMessageW(tab, TCM_ADJUSTRECT, FALSE, (LPARAM)&d);
    if (count > 0 && d.top - 1 < top)
       top = d.top - 1;
    return (top > 0) ? top : 0;
}

static void dtStripRect(HWND tab, RECT *rc) {
// tabs and the frame's top line; the selected tab rises 2 px above its row
    GetClientRect(tab, rc);
    rc->bottom = dtBodyTop(tab, (int)SendMessageW(tab, TCM_GETITEMCOUNT, 0, 0)) + 1;
}

static void dtInvalidateStrip(HWND tab) {
    RECT rc;
    dtStripRect(tab, &rc);
    InvalidateRect(tab, &rc, FALSE);
}

static void dtPaintItem(HWND tab, HDC dc, const QpvDarkTab *st, int i, bool selected, int stripTop, int accentPx, LRESULT uiState, bool enabled) {
    RECT r;
    if (!SendMessageW(tab, TCM_GETITEMRECT, (WPARAM)i, (LPARAM)&r))
       return;

    const bool hot = enabled && i == st->hotItem;
    if (selected)
    {
        r.left -= 2;
        r.right += 2;
        // below another row, a raised tab would carry its accent into that row
        if (r.top <= stripTop)
           r.top -= 2;
    }

    // the right edge shares its column with the next tab's left edge; the selected
    // tab reaches one line lower, over the frame, to join the page
    const int bottom = selected ? r.bottom + 1 : r.bottom;
    const COLORREF fill = selected ? st->pageClr : (hot ? st->hot : st->window);
    dtFill(dc, r.left, r.top, r.right + 1, bottom, st->line);
    dtFill(dc, r.left + 1, r.top + 1, r.right, bottom, fill);
    if (selected)
       dtFill(dc, r.left, r.top, r.right + 1, r.top + accentPx, st->accent);

    WCHAR buf[260];
    buf[0] = 0;
    TCITEMW item = {};
    item.mask = TCIF_TEXT;
    item.pszText = buf;
    item.cchTextMax = 259;
    SendMessageW(tab, TCM_GETITEMW, (WPARAM)i, (LPARAM)&item);

    RECT tr = { r.left + 1, r.top + (selected ? accentPx : 1), r.right, r.bottom };
    UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP;
    if (uiState & UISF_HIDEACCEL)
       fmt |= DT_HIDEPREFIX;

    SetTextColor(dc, (enabled && (selected || hot)) ? st->text : st->dimText);
    if (item.pszText)
       DrawTextW(dc, item.pszText, -1, &tr, fmt);

    if (selected && enabled && GetFocus() == tab && !(uiState & UISF_HIDEFOCUS))
    {
        RECT fr = { r.left + 3, r.top + accentPx + 1, r.right - 2, r.bottom - 1 };
        SetTextColor(dc, st->text);
        SetBkColor(dc, st->pageClr);
        DrawFocusRect(dc, &fr);
    }
}

static void dtPaint(HWND tab, HDC target, const QpvDarkTab *st, bool onScreen) {
    RECT rc;
    GetClientRect(tab, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w < 1 || h < 1)
       return;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = dc ? CreateCompatibleBitmap(target, w, h) : NULL;
    if (!bmp)
    {
        if (dc)
           DeleteDC(dc);
        return;
    }

    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    HFONT font = (HFONT)SendMessageW(tab, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = SelectObject(dc, font ? (HGDIOBJ)font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);

    const int count = (int)SendMessageW(tab, TCM_GETITEMCOUNT, 0, 0);
    const int sel = (int)SendMessageW(tab, TCM_GETCURSEL, 0, 0);
    const int bodyTop = dtBodyTop(tab, count);
    int accentPx = MulDiv(2, GetDeviceCaps(dc, LOGPIXELSY), 96);
    if (accentPx < 2)
       accentPx = 2;

    dtFill(dc, 0, 0, w, h, st->window);
    dtFill(dc, 0, bodyTop, w, h, st->line);
    dtFill(dc, 1, bodyTop + 1, w - 1, h - 1, st->pageClr);

    int stripTop = h;
    for (int i = 0; i < count; i++)
    {
        RECT r;
        if (SendMessageW(tab, TCM_GETITEMRECT, (WPARAM)i, (LPARAM)&r) && r.top < stripTop)
           stripTop = r.top;
    }

    const LRESULT uiState = SendMessageW(tab, WM_QUERYUISTATE, 0, 0);
    const bool enabled = IsWindowEnabled(tab) != FALSE;
    for (int i = 0; i < count; i++)
    {
        if (i != sel)
           dtPaintItem(tab, dc, st, i, false, stripTop, accentPx, uiState, enabled);
    }

    if (sel >= 0 && sel < count)
       dtPaintItem(tab, dc, st, sel, true, stripTop, accentPx, uiState, enabled);

    // the page is a sibling under the tab control in the Z order; on screen, painting
    // over it would wipe its controls
    int saved = 0;
    if (onScreen && st->page && IsWindowVisible(st->page))
    {
        RECT pr;
        GetWindowRect(st->page, &pr);
        MapWindowPoints(NULL, tab, (LPPOINT)&pr, 2);
        saved = SaveDC(target);
        ExcludeClipRect(target, pr.left, pr.top, pr.right, pr.bottom);
    }

    BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    if (saved)
       RestoreDC(target, saved);

    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static bool dtIsColourBrush(HBRUSH brush, COLORREF clr) {
    LOGBRUSH lb;
    if (!brush || GetObjectW(brush, sizeof(lb), &lb) != sizeof(lb))
       return false;
    return lb.lbStyle == BS_SOLID && lb.lbColor == clr;
}

static LRESULT dtDetach(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, QpvDarkTab *st, WNDPROC prev, WNDPROC ours) {
    if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == ours)
       SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

    RemovePropW(hwnd, QPV_DARKTAB_PROP);
    if (hwnd == st->page)
       st->page = NULL;
    dtRelease(st);
    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK qpvDarkTabProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvDarkTab *st = (QpvDarkTab *)GetPropW(hwnd, QPV_DARKTAB_PROP);
    if (!st)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = st->tabProc;
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        if (wParam)
        {
            dtPaint(hwnd, (HDC)wParam, st, true);
        } else
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
               dtPaint(hwnd, dc, st, true);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_PRINTCLIENT:
        dtPaint(hwnd, (HDC)wParam, st, false);
        return 0;

    case WM_MOUSEMOVE:
    {
        TCHITTESTINFO hti = {};
        hti.pt.x = (short)LOWORD(lParam);
        hti.pt.y = (short)HIWORD(lParam);
        const int hit = (int)SendMessageW(hwnd, TCM_HITTEST, 0, (LPARAM)&hti);
        if (hit != st->hotItem)
        {
            st->hotItem = hit;
            dtInvalidateStrip(hwnd);
        }

        if (!st->tracking)
        {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            st->tracking = TrackMouseEvent(&tme) != FALSE;
        }
        break;
    }

    case WM_MOUSELEAVE:
        st->tracking = false;
        if (st->hotItem != -1)
        {
            st->hotItem = -1;
            dtInvalidateStrip(hwnd);
        }
        break;

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE:
    case WM_ENABLE:
    {
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        dtInvalidateStrip(hwnd);
        return r;
    }

    case WM_LBUTTONDOWN:
    case WM_KEYDOWN:
    case TCM_SETCURSEL:
    case TCM_SETCURFOCUS:
    {
        // the selected tab is drawn wider and taller than the area the control
        // invalidates for a new selection
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        const int sel = (int)SendMessageW(hwnd, TCM_GETCURSEL, 0, 0);
        if (sel != st->selItem)
        {
            st->selItem = sel;
            dtInvalidateStrip(hwnd);
        }
        return r;
    }

    case WM_NCDESTROY:
        return dtDetach(hwnd, msg, wParam, lParam, st, prev, qpvDarkTabProc);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK qpvDarkTabPageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvDarkTab *st = (QpvDarkTab *)GetPropW(hwnd, QPV_DARKTAB_PROP);
    if (!st)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = st->pageProc;
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, st->pageBrush);
        return 1;
    }

    case WM_CTLCOLORDLG:
        SetBkColor((HDC)wParam, st->pageClr);
        return (LRESULT)st->pageBrush;

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        // the text colour stays the script's; only the window's own brush is replaced,
        // so transparent and CtlColors backgrounds keep theirs, and disabled or
        // read-only edits stay as dark as the others
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        WCHAR cls[8];
        if (!dtIsColourBrush((HBRUSH)r, st->window) || (GetClassNameW((HWND)lParam, cls, 8) == 4 && lstrcmpiW(cls, L"Edit") == 0))
           return r;

        SetBkColor((HDC)wParam, st->pageClr);
        return (LRESULT)st->pageBrush;
    }

    case WM_NCDESTROY:
        return dtDetach(hwnd, msg, wParam, lParam, st, prev, qpvDarkTabPageProc);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

DLL_API int DLL_CALLCONV qpvDarkTabControl(HWND tab, UINT windowRGB, UINT pageRGB, UINT lineRGB, UINT accentRGB, UINT textRGB, UINT dimTextRGB, UINT hotRGB) {
// Paints a tab control with its tabs on top, and its Tab3 page, in the given 0xRRGGBB
// colours until the windows are destroyed. Returns 1 when attached, 2 when the colours
// of an attached one changed, 0 for another control or style, or on failure.
    WCHAR cls[32];
    if (!IsWindow(tab) || !GetClassNameW(tab, cls, 32) || lstrcmpiW(cls, WC_TABCONTROLW) != 0)
       return 0;

    if (GetWindowLongPtrW(tab, GWL_STYLE) & (TCS_BUTTONS | TCS_VERTICAL | TCS_BOTTOM))
       return 0;

    QpvDarkTab *st = (QpvDarkTab *)GetPropW(tab, QPV_DARKTAB_PROP);
    const bool attached = st != NULL;
    HBRUSH pageBrush = CreateSolidBrush(dtColour(pageRGB));
    if (!pageBrush)
       return 0;

    if (!attached)
    {
        st = new (std::nothrow) QpvDarkTab();
        if (!st)
        {
            DeleteObject(pageBrush);
            return 0;
        }
    }

    if (st->pageBrush)
       DeleteObject(st->pageBrush);

    st->pageBrush = pageBrush;
    st->window = dtColour(windowRGB);
    st->pageClr = dtColour(pageRGB);
    st->line = dtColour(lineRGB);
    st->accent = dtColour(accentRGB);
    st->text = dtColour(textRGB);
    st->dimText = dtColour(dimTextRGB);
    st->hot = dtColour(hotRGB);
    if (attached)
    {
        InvalidateRect(tab, NULL, FALSE);
        if (st->page)
           RedrawWindow(st->page, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        return 2;
    }

    st->hotItem = -1;
    st->selItem = (int)SendMessageW(tab, TCM_GETCURSEL, 0, 0);
    if (!SetPropW(tab, QPV_DARKTAB_PROP, (HANDLE)st))
    {
        DeleteObject(st->pageBrush);
        delete st;
        return 0;
    }

    st->refs = 1;
    st->tabProc = (WNDPROC)SetWindowLongPtrW(tab, GWLP_WNDPROC, (LONG_PTR)qpvDarkTabProc);
    HWND page = (HWND)GetPropW(tab, L"ahk_dlg");
    if (page && IsWindow(page) && !GetPropW(page, QPV_DARKTAB_PROP) && SetPropW(page, QPV_DARKTAB_PROP, (HANDLE)st))
    {
        st->refs++;
        st->page = page;
        st->pageProc = (WNDPROC)SetWindowLongPtrW(page, GWLP_WNDPROC, (LONG_PTR)qpvDarkTabPageProc);
        RedrawWindow(page, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }

    InvalidateRect(tab, NULL, FALSE);
    return 1;
}

#define QPV_SLIDER_PROP     L"qpv_slider"
#define QPV_SLIDER_CLICK    9
#define QPV_SLIDER_DBLCLICK 10

enum { QPV_KNOB_NORMAL, QPV_KNOB_HOT, QPV_KNOB_PRESSED, QPV_KNOB_STATES };

struct QpvSlider {
    WNDPROC  prevProc;
    COLORREF back;
    COLORREF fill;
    COLORREF knob[QPV_KNOB_STATES];
    COLORREF text;
    COLORREF frame;
    int      textAlpha;
    int      fillMode;
    int      knobW;
    int      knobState;
    bool     focused;
    HFONT    font;
    int      fontTenths;
    bool     bold;
    bool     clicked;
    DWORD    clickTime;
    POINT    clickPt;
    WCHAR    label[256];
};

static COLORREF tsBlend(COLORREF fg, COLORREF bg, int alpha) {
    const int b = 255 - alpha;
    return RGB((GetRValue(fg) * alpha + GetRValue(bg) * b + 127) / 255,
               (GetGValue(fg) * alpha + GetGValue(bg) * b + 127) / 255,
               (GetBValue(fg) * alpha + GetBValue(bg) * b + 127) / 255);
}

static HWND tsPressed = NULL;

static int tsKnobState(HWND hwnd) {
// with the button down, only the slider it was pressed on reacts
    if (GetKeyState(VK_LBUTTON) < 0)
       return (hwnd == tsPressed) ? QPV_KNOB_PRESSED : QPV_KNOB_NORMAL;

    tsPressed = NULL;
    POINT pt;
    return (GetCursorPos(&pt) && WindowFromPoint(pt) == hwnd) ? QPV_KNOB_HOT : QPV_KNOB_NORMAL;
}

static void tsUpdateKnob(HWND hwnd, const QpvSlider *st) {
    if (tsKnobState(hwnd) != st->knobState)
       InvalidateRect(hwnd, NULL, FALSE);
}

static void tsPaint(HWND hwnd, HDC target, const QpvSlider *st) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w < 1 || h < 1)
       return;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = dc ? CreateCompatibleBitmap(target, w, h) : NULL;
    if (!bmp)
    {
        if (dc)
           DeleteDC(dc);
        return;
    }

    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    const int minPos = (int)SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
    const int maxPos = (int)SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
    const int pos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
    const double share = (maxPos > minPos) ? (double)(pos - minPos) / (maxPos - minPos) : 0.0;

    // the knob's border has the background colour; the knob stays whole at both ends
    const int edge = (h < 38) ? 1 : h / 19;
    const int knobW = (st->knobW < w) ? st->knobW : w;
    const int k0 = (int)((w - knobW) * share + 0.5);
    const int k1 = k0 + knobW;
    int x0 = 0;
    int x1 = k0;
    if (st->fillMode == 2)
    {
        const int mid = (w + 1) / 2;
        x0 = (k0 > mid) ? mid : k1;
        x1 = (k0 > mid) ? k0 : mid;
    } else if (st->fillMode == 3)
       x1 = 0;

    dtFill(dc, 0, 0, w, h, st->back);
    if (x1 > x0)
       dtFill(dc, x0, 0, x1, h, st->fill);

    dtFill(dc, k0, 0, k1, h, st->back);
    if (knobW > edge * 2 && h > edge * 2)
       dtFill(dc, k0 + edge, edge, k1 - edge, h - edge, st->knob[st->knobState]);

    if (st->label[0])
    {
        HGDIOBJ oldFont = SelectObject(dc, st->font ? (HGDIOBJ)st->font : GetStockObject(DEFAULT_GUI_FONT));
        RECT tr = { 0, -1, w, h - 1 };
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, tsBlend(st->text, st->back, st->textAlpha));
        DrawTextW(dc, st->label, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, oldFont);
    }

    if (st->focused)
    {
        HBRUSH br = CreateSolidBrush(st->frame);
        if (br)
        {
            FrameRect(dc, &rc, br);
            DeleteObject(br);
        }
    }

    BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static void tsClick(HWND hwnd, QpvSlider *st, UINT msg, LPARAM lParam) {
// without CS_DBLCLKS in the class, the second click of a double click comes as WM_LBUTTONDOWN
    const POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    const DWORD now = (DWORD)GetMessageTime();
    const int dx = pt.x - st->clickPt.x;
    const int dy = pt.y - st->clickPt.y;
    bool dbl = (msg == WM_LBUTTONDBLCLK);
    if (!dbl && st->clicked && now - st->clickTime <= GetDoubleClickTime()
    && (dx < 0 ? -dx : dx) * 2 <= GetSystemMetrics(SM_CXDOUBLECLK)
    && (dy < 0 ? -dy : dy) * 2 <= GetSystemMetrics(SM_CYDOUBLECLK))
       dbl = true;

    st->clicked = !dbl;
    st->clickTime = now;
    st->clickPt = pt;
    tsPressed = hwnd;
    tsUpdateKnob(hwnd, st);
    SendMessageW(GetParent(hwnd), WM_HSCROLL, MAKEWPARAM(dbl ? QPV_SLIDER_DBLCLICK : QPV_SLIDER_CLICK, 0), (LPARAM)hwnd);
}

static LRESULT CALLBACK qpvSliderProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvSlider *st = (QpvSlider *)GetPropW(hwnd, QPV_SLIDER_PROP);
    if (!st)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = st->prevProc;
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        st->knobState = tsKnobState(hwnd);
        if (wParam)
        {
            tsPaint(hwnd, (HDC)wParam, st);
        } else
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
               tsPaint(hwnd, dc, st);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_PRINTCLIENT:
        tsPaint(hwnd, (HDC)wParam, st);
        return 0;

    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        tsClick(hwnd, st, msg, lParam);
        return 0;

    case WM_MOUSEMOVE:
    {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        tsUpdateKnob(hwnd, st);
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    case WM_MOUSELEAVE:
        tsUpdateKnob(hwnd, st);
        break;

    case WM_LBUTTONUP:
        tsUpdateKnob(hwnd, st);
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_NCDESTROY:
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvSliderProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        RemovePropW(hwnd, QPV_SLIDER_PROP);
        if (st->font)
           DeleteObject(st->font);
        delete st;
        return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

DLL_API int DLL_CALLCONV qpvSliderControl(HWND hwnd, const WCHAR *label, int pos, int minPos, int maxPos, UINT backRGB, UINT fillRGB, UINT textRGB, int textAlpha, UINT frameRGB, int focused, float fontPoints, int bold, int fillMode, UINT knobRGB, UINT knobHotRGB, int knobWidth, UINT knobPressedRGB) {
// Paints a horizontal trackbar at the given position and range, with the label in the
// given font size, and blends the 0xRRGGBB text colour by textAlpha (0-255). fillMode 2
// fills from the middle of the range to the knob, 3 paints the knob alone, and any other
// value fills from the left. knobHotRGB is the knob's colour under the mouse, knobPressedRGB
// the one while it is clicked or dragged, and knobWidth its width in pixels, border
// included. Returns 1 when attached, 2 when an attached one was updated, 0 for another
// control or on failure.
    WCHAR cls[32];
    if (!IsWindow(hwnd) || !GetClassNameW(hwnd, cls, 32) || lstrcmpiW(cls, TRACKBAR_CLASSW) != 0)
       return 0;

    if (GetWindowLongPtrW(hwnd, GWL_STYLE) & TBS_VERT)
       return 0;

    QpvSlider *st = (QpvSlider *)GetPropW(hwnd, QPV_SLIDER_PROP);
    const bool attached = st != NULL;
    if (!attached)
    {
        st = new (std::nothrow) QpvSlider();
        if (!st)
           return 0;
    }

    const int tenths = (int)(fontPoints * 10.0f + 0.5f);
    if (!st->font || tenths != st->fontTenths || (bold != 0) != st->bold)
    {
        HDC screen = GetDC(NULL);
        const int dpi = screen ? GetDeviceCaps(screen, LOGPIXELSY) : 96;
        if (screen)
           ReleaseDC(NULL, screen);

        // GDI+ «Microsoft Sans Serif» in points, as the script's own sliders
        HFONT font = CreateFontW(-MulDiv(tenths, dpi, 720), 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft Sans Serif");
        if (font)
        {
            if (st->font)
               DeleteObject(st->font);
            st->font = font;
            st->fontTenths = tenths;
            st->bold = bold != 0;
        }
    }

    lstrcpynW(st->label, label ? label : L"", 256);
    st->back = dtColour(backRGB);
    st->fill = dtColour(fillRGB);
    st->knob[QPV_KNOB_NORMAL] = dtColour(knobRGB);
    st->knob[QPV_KNOB_HOT] = dtColour(knobHotRGB);
    st->knob[QPV_KNOB_PRESSED] = dtColour(knobPressedRGB);
    st->text = dtColour(textRGB);
    st->frame = dtColour(frameRGB);
    st->textAlpha = (textAlpha < 0) ? 0 : (textAlpha > 255) ? 255 : textAlpha;
    st->fillMode = fillMode;
    st->focused = focused != 0;
    st->knobW = (knobWidth > 5) ? knobWidth : 5;
    if (!attached)
    {
        if (!SetPropW(hwnd, QPV_SLIDER_PROP, (HANDLE)st))
        {
            if (st->font)
               DeleteObject(st->font);
            delete st;
            return 0;
        }

        st->prevProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvSliderProc);
    }

    SendMessageW(hwnd, TBM_SETRANGEMIN, FALSE, minPos);
    SendMessageW(hwnd, TBM_SETRANGEMAX, FALSE, maxPos);
    SendMessageW(hwnd, TBM_SETPOS, FALSE, pos);
    InvalidateRect(hwnd, NULL, FALSE);
    return attached ? 2 : 1;
}

#define QPV_BUTTON_PROP   L"qpv_button"
#define QPV_BUTTON_STATES 8

enum { QPV_BTN_NORMAL, QPV_BTN_HOT, QPV_BTN_PRESSED, QPV_BTN_CHECKED, QPV_BTN_DISABLED, QPV_BTN_DEFAULT, QPV_BTN_CHECKED_HOT, QPV_BTN_CHECKED_DISABLED };

struct QpvButtonLook {
    COLORREF fill;
    COLORREF text;
    COLORREF border;
    int      width;
};

struct QpvButtonIcon {
    HBITMAP bmp;     // 32 bits, premultiplied, top-down
    int     w;
    int     h;
};

struct QpvButton {
    WNDPROC       prevProc;
    QpvButtonLook look[QPV_BUTTON_STATES];
    std::wstring  label;
    QpvButtonIcon icon;
    QpvButtonIcon scaled[3];
    int           nextScaled;
    int           depth;
};

struct QpvButtonSweep {
    QpvButtonLook look[QPV_BUTTON_STATES];
    int           count;
};

static bool qbPushLike(LONG_PTR style) {
// push buttons, and check boxes or radio buttons drawn as push buttons, without an image
    if (style & (BS_BITMAP | BS_ICON))
       return false;

    switch (style & BS_TYPEMASK)
    {
    case BS_PUSHBUTTON:
    case BS_DEFPUSHBUTTON:
        return true;
    case BS_CHECKBOX:
    case BS_AUTOCHECKBOX:
    case BS_3STATE:
    case BS_AUTO3STATE:
    case BS_RADIOBUTTON:
    case BS_AUTORADIOBUTTON:
        return (style & BS_PUSHLIKE) != 0;
    }

    return false;
}

static bool qbHighContrast() {
    HIGHCONTRASTW hc = {};
    hc.cbSize = sizeof(hc);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

static bool qbStepAside(HWND hwnd, const QpvButton *b) {
// once given an image style, or in high contrast unless it shows an icon, the button paints itself
    if (!qbPushLike(GetWindowLongPtrW(hwnd, GWL_STYLE)))
       return true;

    return !b->icon.bmp && qbHighContrast();
}

static void qbSystemLooks(QpvButtonLook *l) {
    const COLORREF face = GetSysColor(COLOR_BTNFACE);
    const COLORREF text = GetSysColor(COLOR_BTNTEXT);
    const COLORREF hi = GetSysColor(COLOR_HIGHLIGHT);
    const COLORREF hiText = GetSysColor(COLOR_HIGHLIGHTTEXT);
    const COLORREF grey = GetSysColor(COLOR_GRAYTEXT);
    l[QPV_BTN_NORMAL] = { face, text, text, 1 };
    l[QPV_BTN_HOT] = { face, text, hi, 2 };
    l[QPV_BTN_PRESSED] = { hi, hiText, text, 3 };
    l[QPV_BTN_CHECKED] = { hi, hiText, hi, 1 };
    l[QPV_BTN_DISABLED] = { face, grey, grey, 1 };
    l[QPV_BTN_DEFAULT] = { face, text, text, 2 };
    l[QPV_BTN_CHECKED_HOT] = { hi, hiText, text, 2 };
    l[QPV_BTN_CHECKED_DISABLED] = { grey, face, grey, 1 };
}

static int qbState(HWND hwnd, LONG_PTR style) {
    const LRESULT bst = SendMessageW(hwnd, BM_GETSTATE, 0, 0);
    const LONG_PTR type = style & BS_TYPEMASK;
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const bool pushed = (bst & BST_PUSHED) != 0;
    const bool hot = (bst & BST_HOT) != 0;
    if (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON)
    {
        if ((bst & (BST_CHECKED | BST_INDETERMINATE)) == BST_CHECKED)
           return !enabled ? QPV_BTN_CHECKED_DISABLED : pushed ? QPV_BTN_PRESSED : hot ? QPV_BTN_CHECKED_HOT : QPV_BTN_CHECKED;

        return !enabled ? QPV_BTN_DISABLED : pushed ? QPV_BTN_CHECKED : hot ? QPV_BTN_HOT : QPV_BTN_NORMAL;
    }

    if (!enabled)
       return QPV_BTN_DISABLED;
    if (pushed)
       return QPV_BTN_PRESSED;
    if (hot)
       return QPV_BTN_HOT;
    return (type == BS_DEFPUSHBUTTON) ? QPV_BTN_DEFAULT : QPV_BTN_NORMAL;
}

static UINT qbSignature(HWND hwnd) {
    const UINT bst = (UINT)SendMessageW(hwnd, BM_GETSTATE, 0, 0) & (BST_CHECKED | BST_INDETERMINATE | BST_PUSHED | BST_FOCUS | BST_HOT);
    const UINT type = (UINT)(GetWindowLongPtrW(hwnd, GWL_STYLE) & BS_TYPEMASK);
    return bst | (type << 16) | (IsWindowEnabled(hwnd) ? 0x100000u : 0u);
}

static HBITMAP qbCreateDib(int w, int h, void **bits) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    *bits = NULL;
    HBITMAP bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, bits, NULL, 0);
    if (bmp && !*bits)
    {
        DeleteObject(bmp);
        return NULL;
    }
    return bmp;
}

static void qbFreeIcon(QpvButtonIcon *icon) {
    if (icon->bmp)
       DeleteObject(icon->bmp);
    icon->bmp = NULL;
    icon->w = icon->h = 0;
}

static void qbFreeIcons(QpvButton *b) {
    qbFreeIcon(&b->icon);
    for (int i = 0; i < 3; i++)
       qbFreeIcon(&b->scaled[i]);
}

static bool qbLoadIcon(const WCHAR *path, QpvButtonIcon *icon) {
    Gdiplus::GpBitmap *src = NULL;
    if (Gdiplus::DllExports::GdipCreateBitmapFromFile(path, &src) != Gdiplus::Ok || !src)
       return false;

    UINT w = 0;
    UINT h = 0;
    Gdiplus::DllExports::GdipGetImageWidth(src, &w);
    Gdiplus::DllExports::GdipGetImageHeight(src, &h);
    void *bits = NULL;
    HBITMAP bmp = (w > 0 && h > 0 && w <= 8192 && h <= 8192) ? qbCreateDib((int)w, (int)h, &bits) : NULL;
    bool ok = false;
    if (bmp)
    {
        Gdiplus::GpRect rc(0, 0, (INT)w, (INT)h);
        Gdiplus::BitmapData bd = {};
        bd.Width = w;
        bd.Height = h;
        bd.Stride = (INT)w * 4;
        bd.PixelFormat = PixelFormat32bppPARGB;
        bd.Scan0 = bits;
        ok = Gdiplus::DllExports::GdipBitmapLockBits(src, &rc, Gdiplus::ImageLockModeRead | Gdiplus::ImageLockModeUserInputBuf, PixelFormat32bppPARGB, &bd) == Gdiplus::Ok;
        if (ok)
           Gdiplus::DllExports::GdipBitmapUnlockBits(src, &bd);
    }

    Gdiplus::DllExports::GdipDisposeImage(src);
    if (!ok)
    {
        if (bmp)
           DeleteObject(bmp);
        return false;
    }

    icon->bmp = bmp;
    icon->w = (int)w;
    icon->h = (int)h;
    return true;
}

static HBITMAP qbScaleIcon(const QpvButtonIcon *src, int w, int h) {
// the GDI+ settings Class_ImageButton.ahk draws icons with
    DIBSECTION ds = {};
    if (GetObjectW(src->bmp, sizeof(ds), &ds) != sizeof(ds) || !ds.dsBm.bmBits)
       return NULL;

    void *bits = NULL;
    HBITMAP dst = qbCreateDib(w, h, &bits);
    if (!dst)
       return NULL;

    Gdiplus::GpBitmap *gs = NULL;
    Gdiplus::GpBitmap *gd = NULL;
    Gdiplus::GpGraphics *g = NULL;
    bool ok = Gdiplus::DllExports::GdipCreateBitmapFromScan0(src->w, src->h, src->w * 4, PixelFormat32bppPARGB, (BYTE *)ds.dsBm.bmBits, &gs) == Gdiplus::Ok
           && Gdiplus::DllExports::GdipCreateBitmapFromScan0(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)bits, &gd) == Gdiplus::Ok
           && Gdiplus::DllExports::GdipGetImageGraphicsContext(gd, &g) == Gdiplus::Ok;
    if (ok)
    {
        Gdiplus::DllExports::GdipSetSmoothingMode(g, Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::DllExports::GdipSetInterpolationMode(g, Gdiplus::InterpolationModeHighQualityBicubic);
        Gdiplus::DllExports::GdipSetCompositingQuality(g, Gdiplus::CompositingQualityAssumeLinear);
        Gdiplus::DllExports::GdipSetPixelOffsetMode(g, Gdiplus::PixelOffsetModeHalf);
        ok = Gdiplus::DllExports::GdipDrawImageRectI(g, gs, 0, 0, w, h) == Gdiplus::Ok;
    }

    if (g)
       Gdiplus::DllExports::GdipDeleteGraphics(g);
    if (gd)
       Gdiplus::DllExports::GdipDisposeImage(gd);
    if (gs)
       Gdiplus::DllExports::GdipDisposeImage(gs);

    GdiFlush();
    if (!ok)
    {
        DeleteObject(dst);
        return NULL;
    }
    return dst;
}

static HBITMAP qbScaledIcon(QpvButton *b, int w, int h) {
// the border widths differ between states, so three sizes are kept
    for (int i = 0; i < 3; i++)
    {
        if (b->scaled[i].bmp && b->scaled[i].w == w && b->scaled[i].h == h)
           return b->scaled[i].bmp;
    }

    HBITMAP bmp = qbScaleIcon(&b->icon, w, h);
    if (!bmp)
       return NULL;

    QpvButtonIcon *slot = &b->scaled[b->nextScaled];
    b->nextScaled = (b->nextScaled + 1) % 3;
    qbFreeIcon(slot);
    slot->bmp = bmp;
    slot->w = w;
    slot->h = h;
    return bmp;
}

static HBITMAP qbTintIcon(HBITMAP src, int w, int h, COLORREF clr) {
// the icon's shape in one colour, for high contrast
    DIBSECTION ds = {};
    if (GetObjectW(src, sizeof(ds), &ds) != sizeof(ds) || !ds.dsBm.bmBits)
       return NULL;

    void *bits = NULL;
    HBITMAP dst = qbCreateDib(w, h, &bits);
    if (!dst)
       return NULL;

    const BYTE *s = (const BYTE *)ds.dsBm.bmBits;
    BYTE *d = (BYTE *)bits;
    for (int i = 0; i < w * h; i++)
    {
        const UINT a = s[i * 4 + 3];
        d[i * 4] = (BYTE)((GetBValue(clr) * a + 127) / 255);
        d[i * 4 + 1] = (BYTE)((GetGValue(clr) * a + 127) / 255);
        d[i * 4 + 2] = (BYTE)((GetRValue(clr) * a + 127) / 255);
        d[i * 4 + 3] = (BYTE)a;
    }
    return dst;
}

static void qbDrawIcon(HDC dc, QpvButton *b, int w, int h, int bw, bool tint, COLORREF clr, BYTE opacity) {
// centred, fitted inside the border
    const int aw = w - 2 * bw;
    const int ah = h - 2 * bw;
    if (aw < 1 || ah < 1)
       return;

    int nw = aw;
    int nh = ah;
    if ((double)b->icon.w * ah > (double)b->icon.h * aw)
       nh = (int)(aw * (double)b->icon.h / b->icon.w + 0.5);
    else
       nw = (int)(ah * (double)b->icon.w / b->icon.h + 0.5);

    nw = (nw < 1) ? 1 : nw;
    nh = (nh < 1) ? 1 : nh;
    HBITMAP bmp = qbScaledIcon(b, nw, nh);
    HBITMAP tinted = (bmp && tint) ? qbTintIcon(bmp, nw, nh, clr) : NULL;
    if (!bmp || (tint && !tinted))
       return;

    HDC sdc = CreateCompatibleDC(dc);
    if (sdc)
    {
        HGDIOBJ old = SelectObject(sdc, tinted ? tinted : bmp);
        const BLENDFUNCTION bf = { AC_SRC_OVER, 0, opacity, AC_SRC_ALPHA };
        GdiAlphaBlend(dc, (int)(bw + aw / 2.0 - nw / 2), (int)(bw + ah / 2.0 - nh / 2), nw, nh, sdc, 0, 0, nw, nh, bf);
        SelectObject(sdc, old);
        DeleteDC(sdc);
    }

    if (tinted)
       DeleteObject(tinted);
}

static void qbPaint(HWND hwnd, HDC target, QpvButton *b) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w < 1 || h < 1)
       return;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = dc ? CreateCompatibleBitmap(target, w, h) : NULL;
    if (!bmp)
    {
        if (dc)
           DeleteDC(dc);
        return;
    }

    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    QpvButtonLook system[QPV_BUTTON_STATES];
    const QpvButtonLook *looks = b->look;
    if (b->icon.bmp && qbHighContrast())
    {
        qbSystemLooks(system);
        looks = system;
    }

    const int state = qbState(hwnd, style);
    const QpvButtonLook *look = &looks[state];
    const int bw = look->width;
    dtFill(dc, 0, 0, w, h, look->border);
    if (w > 2 * bw && h > 2 * bw)
       dtFill(dc, bw, bw, w - bw, h - bw, look->fill);

    WCHAR own[512];
    const WCHAR *text = b->label.c_str();
    if (b->label.empty())
       text = (GetWindowTextW(hwnd, own, 512) > 0) ? own : NULL;

    if (b->icon.bmp)
    {
        // disabled, the icon fades, unless high contrast greys it already
        const bool faded = looks != system && (state == QPV_BTN_DISABLED || state == QPV_BTN_CHECKED_DISABLED);
        qbDrawIcon(dc, b, w, h, bw, looks == system, look->text, faded ? 102 : 255);
    } else if (text)
    {
        // as the script's image buttons: over the whole button, the access key always underlined
        HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ oldFont = SelectObject(dc, font ? (HGDIOBJ)font : GetStockObject(DEFAULT_GUI_FONT));
        const LONG_PTR align = style & BS_CENTER;
        const LONG_PTR valign = style & BS_VCENTER;
        UINT fmt = (align == BS_LEFT) ? DT_LEFT : (align == BS_RIGHT) ? DT_RIGHT : DT_CENTER;
        RECT tr = { 0, 0, w, h };
        if (style & BS_MULTILINE)
        {
            fmt |= DT_WORDBREAK;
            RECT cr = tr;
            DrawTextW(dc, text, -1, &cr, fmt | DT_CALCRECT);
            if (valign == BS_BOTTOM)
               tr.top = h - (cr.bottom - cr.top);
            else if (valign != BS_TOP)
               tr.top = (h - (cr.bottom - cr.top)) / 2;
        } else
           fmt |= DT_SINGLELINE | ((valign == BS_TOP) ? DT_TOP : (valign == BS_BOTTOM) ? DT_BOTTOM : DT_VCENTER);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, look->text);
        DrawTextW(dc, text, -1, &tr, fmt);
        SelectObject(dc, oldFont);
    }

    if (GetFocus() == hwnd && !(SendMessageW(hwnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
    {
        RECT fr = { 3, 3, w - 3, h - 3 };
        SetTextColor(dc, RGB(0, 0, 0));
        SetBkColor(dc, RGB(255, 255, 255));
        DrawFocusRect(dc, &fr);
    }

    BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static LRESULT qbForward(QpvButton *b, HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
// the depth tells the text requests the button makes while it paints itself
    b->depth++;
    const LRESULT r = CallWindowProcW(b->prevProc, hwnd, msg, wParam, lParam);
    if (GetPropW(hwnd, QPV_BUTTON_PROP) == (HANDLE)b)
       b->depth--;
    return r;
}

static LRESULT CALLBACK qpvButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvButton *b = (QpvButton *)GetPropW(hwnd, QPV_BUTTON_PROP);
    if (!b)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg)
    {
    case WM_GETTEXT:
    case WM_GETTEXTLENGTH:
        // painting itself in high contrast, the button shows the label; anyone else gets its text
        if (b->depth > 0 && !b->label.empty() && !b->icon.bmp && !InSendMessage() && qbHighContrast())
        {
            const size_t len = b->label.size();
            if (msg == WM_GETTEXTLENGTH)
               return (LRESULT)len;
            if (!wParam || !lParam)
               return 0;

            const size_t n = (len < (size_t)wParam - 1) ? len : (size_t)wParam - 1;
            memcpy((WCHAR *)lParam, b->label.c_str(), n * sizeof(WCHAR));
            ((WCHAR *)lParam)[n] = 0;
            return (LRESULT)n;
        }
        break;

    case WM_ERASEBKGND:
        if (qbStepAside(hwnd, b))
           break;
        return 1;

    case WM_PAINT:
        if (qbStepAside(hwnd, b))
           break;

        if (wParam)
        {
            qbPaint(hwnd, (HDC)wParam, b);
        } else
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
               qbPaint(hwnd, dc, b);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_PRINTCLIENT:
        if (qbStepAside(hwnd, b))
           break;

        qbPaint(hwnd, (HDC)wParam, b);
        return 0;

    case WM_ENABLE:
        // the button would repaint itself at once, outside WM_PAINT
        if (qbStepAside(hwnd, b))
           break;

        InvalidateRect(hwnd, NULL, FALSE);
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONUP:
    case WM_MOUSEMOVE:
    case WM_MOUSEHOVER:
    case WM_MOUSELEAVE:
    case WM_CAPTURECHANGED:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SETTEXT:
    case WM_SETFONT:
    case WM_UPDATEUISTATE:
    case BM_SETSTATE:
    case BM_SETCHECK:
    case BM_SETSTYLE:
    case BM_CLICK:
    {
        // without a theme, the button paints these changes at once instead of invalidating
        const UINT before = qbSignature(hwnd);
        const LRESULT r = qbForward(b, hwnd, msg, wParam, lParam);
        if (GetPropW(hwnd, QPV_BUTTON_PROP) != b)
           return r;

        const bool always = (msg == WM_SETTEXT || msg == WM_SETFONT || msg == WM_UPDATEUISTATE);
        if ((always || qbSignature(hwnd) != before) && !qbStepAside(hwnd, b))
        {
            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd);
        }
        return r;
    }

    case WM_NCDESTROY:
    {
        const WNDPROC prev = b->prevProc;
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvButtonProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        RemovePropW(hwnd, QPV_BUTTON_PROP);
        qbFreeIcons(b);
        delete b;
        return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
    }
    }

    return qbForward(b, hwnd, msg, wParam, lParam);
}

static bool qbReadPalette(const UINT *palette, int states, QpvButtonLook *look) {
    if (!palette || states != QPV_BUTTON_STATES)
       return false;

    for (int i = 0; i < QPV_BUTTON_STATES; i++)
    {
        const UINT *p = palette + i * 4;
        look[i].fill = dtColour(p[0]);
        look[i].text = dtColour(p[1]);
        look[i].border = dtColour(p[2]);
        look[i].width = (int)p[3];
    }
    return true;
}

static bool qbIsTarget(HWND hwnd) {
    WCHAR cls[16];
    return GetClassNameW(hwnd, cls, 16) && lstrcmpiW(cls, WC_BUTTONW) == 0 && qbPushLike(GetWindowLongPtrW(hwnd, GWL_STYLE));
}

static QpvButton *qbAttachOne(HWND hwnd, const QpvButtonLook *look) {
    QpvButton *b = (QpvButton *)GetPropW(hwnd, QPV_BUTTON_PROP);
    const bool attached = b != NULL;
    if (!attached)
    {
        b = new (std::nothrow) QpvButton();
        if (!b || !SetPropW(hwnd, QPV_BUTTON_PROP, (HANDLE)b))
        {
            delete b;
            return NULL;
        }
    }

    for (int i = 0; i < QPV_BUTTON_STATES; i++)
       b->look[i] = look[i];

    if (!attached)
       b->prevProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvButtonProc);

    InvalidateRect(hwnd, NULL, FALSE);
    return b;
}

static BOOL CALLBACK qbAttach(HWND hwnd, LPARAM lParam) {
    QpvButtonSweep *sw = (QpvButtonSweep *)lParam;
    if (qbIsTarget(hwnd) && qbAttachOne(hwnd, sw->look))
       sw->count++;
    return TRUE;
}

DLL_API int DLL_CALLCONV qpvButtonControls(HWND window, const UINT *palette, int states) {
// Paints the push buttons inside the window, and its check boxes and radio buttons drawn as
// push buttons, unless they show an image, until they are destroyed. For each of the states
// normal, hot, pressed, checked, disabled, default, checked hot and checked disabled, the
// palette holds a fill, a text and a border colour as 0xRRGGBB, then the border width in
// pixels. Returns how many were attached or updated.
    QpvButtonSweep sw = {};
    if (!IsWindow(window) || !qbReadPalette(palette, states, sw.look))
       return 0;

    EnumChildWindows(window, qbAttach, (LPARAM)&sw);
    return sw.count;
}

DLL_API int DLL_CALLCONV qpvButtonStyle(HWND hwnd, const UINT *palette, int states, const WCHAR *label, int isImage) {
// Paints one such button as qpvButtonControls() does, with the label drawn in place of its
// text, or with isImage, the image file it names, fitted inside the border. In high contrast
// an image button is painted in the system colours, its image in the text colour, and a
// labelled one is painted by Windows, with the label. Returns 1 when attached.
    QpvButtonLook look[QPV_BUTTON_STATES];
    if (!IsWindow(hwnd) || !qbIsTarget(hwnd) || !qbReadPalette(palette, states, look))
       return 0;

    QpvButton *b = qbAttachOne(hwnd, look);
    if (!b)
       return 0;

    qbFreeIcons(b);
    b->label.clear();
    if (label && *label)
    {
        if (isImage)
        {
            qbLoadIcon(label, &b->icon);
        } else
        {
            try {
                b->label = label;
            } catch (...) {
                b->label.clear();
            }
        }
    }

    InvalidateRect(hwnd, NULL, FALSE);
    return 1;
}

#define QPV_UPDOWN_PROP L"qpv_updown"

enum { QPV_UD_NONE = -1, QPV_UD_DOWN, QPV_UD_UP };

struct QpvUpDown {
    WNDPROC       prevProc;
    QpvButtonLook look[QPV_BUTTON_STATES];
    int           hot;
    int           pressed;
    bool          tracking;
};

static int quHitTest(HWND hwnd, LPARAM lParam) {
// as the control does: down left of its middle column, up right of it
    RECT rc;
    GetClientRect(hwnd, &rc);
    const POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    const int mid = rc.right / 2;
    if (!PtInRect(&rc, pt) || pt.x == mid)
       return QPV_UD_NONE;

    return (pt.x < mid) ? QPV_UD_DOWN : QPV_UD_UP;
}

static void quLayout(HWND hwnd, HWND edit) {
// the edit field gives up the width the two arrows need; an odd width makes them equal
    RECT er;
    RECT ur;
    GetWindowRect(edit, &er);
    GetWindowRect(hwnd, &ur);
    MapWindowPoints(NULL, GetParent(hwnd), (POINT *)&er, 2);
    MapWindowPoints(NULL, GetParent(hwnd), (POINT *)&ur, 2);
    const int h = er.bottom - er.top;
    const int w = 2 * ((h * 7 / 10) | 1) - 1;
    const int right = (ur.right > er.right) ? ur.right : er.right;
    if (right - er.left <= w)
       return;

    SetWindowPos(edit, NULL, 0, 0, right - w - er.left, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(hwnd, NULL, right - w, er.top, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

static int quState(HWND hwnd, const QpvUpDown *u, int half) {
    if (!IsWindowEnabled(hwnd))
       return QPV_BTN_DISABLED;
    if (u->hot != half || (u->pressed != QPV_UD_NONE && u->pressed != half))
       return QPV_BTN_NORMAL;
    return (u->pressed == half) ? QPV_BTN_PRESSED : QPV_BTN_HOT;
}

static void quPaintHalf(HDC dc, int left, int right, int h, const QpvButtonLook *look, bool up) {
    const int bw = look->width;
    dtFill(dc, left, 0, right, h, look->border);
    if (right - left > 2 * bw && h > 2 * bw)
       dtFill(dc, left + bw, bw, right - bw, h - bw, look->fill);

    const int rows = (h < 15) ? 3 : h / 5;
    const int top = (h - rows) / 2;
    const int mid = (left + right - 1) / 2;
    for (int i = 0; i < rows; i++)
    {
        const int reach = up ? i : rows - 1 - i;
        dtFill(dc, mid - reach, top + i, mid + reach + 1, top + i + 1, look->text);
    }
}

static void quPaint(HWND hwnd, HDC target, const QpvUpDown *u) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w < 1 || h < 1)
       return;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = dc ? CreateCompatibleBitmap(target, w, h) : NULL;
    if (!bmp)
    {
        if (dc)
           DeleteDC(dc);
        return;
    }

    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    QpvButtonLook sysLooks[QPV_BUTTON_STATES];
    const QpvButtonLook *looks = u->look;
    if (qbHighContrast())
    {
        qbSystemLooks(sysLooks);
        looks = sysLooks;
    }

    // the arrows share the middle column; the one under the mouse is painted last, for its border there
    const int mid = w / 2;
    const QpvButtonLook *down = &looks[quState(hwnd, u, QPV_UD_DOWN)];
    const QpvButtonLook *up = &looks[quState(hwnd, u, QPV_UD_UP)];
    if (u->hot != QPV_UD_DOWN)
       quPaintHalf(dc, 0, mid + 1, h, down, false);

    quPaintHalf(dc, mid, w, h, up, true);
    if (u->hot == QPV_UD_DOWN)
       quPaintHalf(dc, 0, mid + 1, h, down, false);

    BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static void quSetState(HWND hwnd, QpvUpDown *u, int hot, int pressed) {
    if (u->hot == hot && u->pressed == pressed)
       return;

    u->hot = hot;
    u->pressed = pressed;
    InvalidateRect(hwnd, NULL, FALSE);
    UpdateWindow(hwnd);
}

static LRESULT CALLBACK qpvUpDownProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvUpDown *u = (QpvUpDown *)GetPropW(hwnd, QPV_UPDOWN_PROP);
    if (!u)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        if (wParam)
        {
            quPaint(hwnd, (HDC)wParam, u);
        } else
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
               quPaint(hwnd, dc, u);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_PRINTCLIENT:
        quPaint(hwnd, (HDC)wParam, u);
        return 0;

    case WM_MOUSEMOVE:
        if (!u->tracking)
        {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            u->tracking = TrackMouseEvent(&tme) != FALSE;
        }
        quSetState(hwnd, u, quHitTest(hwnd, lParam), u->pressed);
        break;

    case WM_MOUSELEAVE:
        u->tracking = false;
        quSetState(hwnd, u, QPV_UD_NONE, u->pressed);
        break;

    case WM_LBUTTONDOWN:
    {
        // the control captures the mouse when it accepts the click
        const int half = quHitTest(hwnd, lParam);
        const LRESULT r = CallWindowProcW(u->prevProc, hwnd, msg, wParam, lParam);
        if (GetPropW(hwnd, QPV_UPDOWN_PROP) == (HANDLE)u)
           quSetState(hwnd, u, half, (GetCapture() == hwnd) ? half : QPV_UD_NONE);
        return r;
    }

    case WM_CAPTURECHANGED:
        quSetState(hwnd, u, u->hot, QPV_UD_NONE);
        break;

    case WM_NCDESTROY:
    {
        const WNDPROC prev = u->prevProc;
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvUpDownProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        RemovePropW(hwnd, QPV_UPDOWN_PROP);
        delete u;
        return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
    }
    }

    return CallWindowProcW(u->prevProc, hwnd, msg, wParam, lParam);
}

static BOOL CALLBACK quAttach(HWND hwnd, LPARAM lParam) {
    WCHAR cls[20];
    if (!GetClassNameW(hwnd, cls, 20) || lstrcmpiW(cls, UPDOWN_CLASSW) != 0 || !(GetWindowLongPtrW(hwnd, GWL_STYLE) & UDS_HORZ))
       return TRUE;

    QpvButtonSweep *sw = (QpvButtonSweep *)lParam;
    QpvUpDown *u = (QpvUpDown *)GetPropW(hwnd, QPV_UPDOWN_PROP);
    const bool attached = u != NULL;
    if (!attached)
    {
        u = new (std::nothrow) QpvUpDown();
        if (!u || !SetPropW(hwnd, QPV_UPDOWN_PROP, (HANDLE)u))
        {
            delete u;
            return TRUE;
        }

        u->hot = QPV_UD_NONE;
        u->pressed = QPV_UD_NONE;
    }

    for (int i = 0; i < QPV_BUTTON_STATES; i++)
       u->look[i] = sw->look[i];

    if (!attached)
    {
        const HWND edit = (HWND)SendMessageW(hwnd, UDM_GETBUDDY, 0, 0);
        if (edit)
           quLayout(hwnd, edit);

        u->prevProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvUpDownProc);
    }

    InvalidateRect(hwnd, NULL, FALSE);
    sw->count++;
    return TRUE;
}

DLL_API int DLL_CALLCONV qpvUpDownControls(HWND window, const UINT *palette, int states) {
// Paints the up/down controls created with UDS_HORZ inside the window, until they are
// destroyed, and widens their arrows at the expense of the edit fields. The palette is the
// one of qpvButtonControls(). Returns how many were attached or updated.
    QpvButtonSweep sw = {};
    if (!IsWindow(window) || !qbReadPalette(palette, states, sw.look))
       return 0;

    EnumChildWindows(window, quAttach, (LPARAM)&sw);
    return sw.count;
}

#define QPV_EDIT_PROP     L"qpv_edit"
#define QPV_EDITHOST_PROP L"qpv_edithost"

struct QpvEditColours {
    COLORREF field;
    COLORREF border;
    COLORREF focused;
    COLORREF disabled;
    COLORREF disabledField;
    COLORREF readOnlyText;
};

struct QpvEdit {
    WNDPROC        prevProc;
    QpvEditColours clr;
    HBRUSH         brush;
    HBRUSH         disabledBrush;
};

struct QpvEditSweep {
    QpvEditColours clr;
    int            count;
};

static void qeFreeBrushes(QpvEdit *e) {
    if (e->brush)
       DeleteObject(e->brush);
    if (e->disabledBrush)
       DeleteObject(e->disabledBrush);
}

static int qeBorderWidth(HWND hwnd, RECT *rc) {
// measured at the left, away from the scroll bars and the margin
    POINT pt = { 0, 0 };
    ClientToScreen(hwnd, &pt);
    GetWindowRect(hwnd, rc);
    return pt.x - rc->left;
}

static int qeMargin(HWND hwnd) {
    RECT rc;
    POINT pt = { 0, 0 };
    ClientToScreen(hwnd, &pt);
    const int width = qeBorderWidth(hwnd, &rc);
    return pt.y - rc.top - width;
}

static int qeCentringMargin(HWND hwnd, int height) {
// for a field with this height inside the border
    HDC dc = (GetWindowLongPtrW(hwnd, GWL_STYLE) & ES_MULTILINE) ? NULL : GetDC(hwnd);
    if (!dc)
       return 0;

    TEXTMETRICW tm = {};
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    const HGDIOBJ old = SelectObject(dc, font ? font : GetStockObject(SYSTEM_FONT));
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(hwnd, dc);

    // the control leaves a gap of its own above the text
    RECT text = {};
    SendMessageW(hwnd, EM_GETRECT, 0, (LPARAM)&text);
    const int margin = (height - tm.tmHeight) / 2 - text.top;
    return margin > 0 ? margin : 0;
}

static void qePaintBorder(HWND hwnd) {
    const QpvEdit *e = (const QpvEdit *)GetPropW(hwnd, QPV_EDIT_PROP);
    HDC dc = (e && !qbHighContrast()) ? GetWindowDC(hwnd) : NULL;
    if (!dc)
       return;

    RECT rc;
    const int width = qeBorderWidth(hwnd, &rc);
    OffsetRect(&rc, -rc.left, -rc.top);
    COLORREF line = e->clr.border;
    COLORREF field = e->clr.field;
    if (!IsWindowEnabled(hwnd))
    {
        line = e->clr.disabled;
        field = e->clr.disabledField;
    } else if (GetFocus() == hwnd)
    {
        line = e->clr.focused;
    }

    for (int i = 0; i < width; i++)
    {
        SetDCBrushColor(dc, i ? field : line);
        FrameRect(dc, &rc, (HBRUSH)GetStockObject(DC_BRUSH));
        InflateRect(&rc, -1, -1);
    }

    SetDCBrushColor(dc, field);
    rc.bottom = rc.top + qeMargin(hwnd);
    FillRect(dc, &rc, (HBRUSH)GetStockObject(DC_BRUSH));
    ReleaseDC(hwnd, dc);
}

static void qeUpdateFrame(HWND hwnd) {
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static LRESULT CALLBACK qpvEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvEdit *e = (QpvEdit *)GetPropW(hwnd, QPV_EDIT_PROP);
    if (!e)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = e->prevProc;
    switch (msg)
    {
    case WM_NCCALCSIZE:
    {
        RECT *rc = (RECT *)lParam;
        const LONG left = rc->left;
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        if (rc->left > left && !qbHighContrast())
           rc->top += qeCentringMargin(hwnd, rc->bottom - rc->top);
        return r;
    }

    case WM_NCHITTEST:
    {
        // clicks on the margin go to the text
        RECT rc;
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        ScreenToClient(hwnd, &pt);
        GetClientRect(hwnd, &rc);
        if (pt.x >= 0 && pt.x < rc.right && pt.y < 0 && pt.y >= -qeMargin(hwnd))
           return HTCLIENT;
        break;
    }

    case WM_THEMECHANGED:
    {
        // high contrast switched on or off
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        qeUpdateFrame(hwnd);
        return r;
    }

    case WM_NCPAINT:
    {
        if (qbHighContrast())
           break;

        // the control paints only its scroll bars
        RECT rc;
        const int width = qeBorderWidth(hwnd, &rc);
        HRGN inside = CreateRectRgn(rc.left + width, rc.top + width, rc.right - width, rc.bottom - width);
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, (WPARAM)inside, lParam);
        DeleteObject(inside);
        qePaintBorder(hwnd);
        return r;
    }

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
    {
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        qePaintBorder(hwnd);
        if (msg == WM_ENABLE)
           InvalidateRect(hwnd, NULL, TRUE);
        return r;
    }

    case WM_NCDESTROY:
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvEditProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        RemovePropW(hwnd, QPV_EDIT_PROP);
        qeFreeBrushes(e);
        delete e;
        break;
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK qpvEditHostProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
// the window or the tab page that holds the fields, which ask it for their background
    const WNDPROC prev = (WNDPROC)GetPropW(hwnd, QPV_EDITHOST_PROP);
    if (!prev)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg)
    {
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
    {
        // the text colour stays the script's, except in read-only fields
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        const QpvEdit *e = (const QpvEdit *)GetPropW((HWND)lParam, QPV_EDIT_PROP);
        const bool enabled = IsWindowEnabled((HWND)lParam) != FALSE;
        const HBRUSH brush = !e ? NULL : (enabled ? e->brush : e->disabledBrush);
        if (!brush || qbHighContrast())
           return r;

        SetBkColor((HDC)wParam, enabled ? e->clr.field : e->clr.disabledField);
        if (enabled && (GetWindowLongPtrW((HWND)lParam, GWL_STYLE) & ES_READONLY))
           SetTextColor((HDC)wParam, e->clr.readOnlyText);

        return (LRESULT)brush;
    }

    case WM_NCDESTROY:
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvEditHostProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        RemovePropW(hwnd, QPV_EDITHOST_PROP);
        break;
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static BOOL CALLBACK qeAttach(HWND hwnd, LPARAM lParam) {
    WCHAR cls[12];
    if (GetClassNameW(hwnd, cls, 12) != 4 || lstrcmpiW(cls, WC_EDITW) != 0)
       return TRUE;

    const bool inCombo = GetClassNameW(GetParent(hwnd), cls, 12) == 8 && lstrcmpiW(cls, WC_COMBOBOXW) == 0;
    QpvEditSweep *sw = (QpvEditSweep *)lParam;
    QpvEdit *e = (QpvEdit *)GetPropW(hwnd, QPV_EDIT_PROP);
    RECT rc;
    if (!e && (inCombo || qeBorderWidth(hwnd, &rc) > 0))
    {
        e = new (std::nothrow) QpvEdit();
        if (e && SetPropW(hwnd, QPV_EDIT_PROP, (HANDLE)e))
        {
            e->prevProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvEditProc);

            const HWND host = GetParent(hwnd);
            if (!GetPropW(host, QPV_EDITHOST_PROP) && SetPropW(host, QPV_EDITHOST_PROP, (HANDLE)GetWindowLongPtrW(host, GWLP_WNDPROC)))
               SetWindowLongPtrW(host, GWLP_WNDPROC, (LONG_PTR)qpvEditHostProc);
        } else
        {
            delete e;
            e = NULL;
        }
    }

    if (e)
    {
        qeFreeBrushes(e);
        e->clr = sw->clr;
        e->brush = CreateSolidBrush(e->clr.field);
        e->disabledBrush = inCombo ? NULL : CreateSolidBrush(e->clr.disabledField);
    }

    SetWindowTheme(hwnd, L"DarkMode_Explorer", NULL);
    if (e)
       qeUpdateFrame(hwnd);

    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
    sw->count++;
    return TRUE;
}

DLL_API int DLL_CALLCONV qpvEditControls(HWND window, UINT fieldRGB, UINT borderRGB, UINT focusedRGB, UINT disabledRGB, UINT disabledFieldRGB, UINT readOnlyTextRGB) {
// Gives the edit fields inside the window the dark theme of Windows, and those with a
// border also a background, a border and a read-only text colour in the given 0xRRGGBB
// colours, until they are destroyed. Those of combo boxes get no border, and the background
// while enabled. Returns how many edit fields were found.
    if (!IsWindow(window))
       return 0;

    QpvEditSweep sw = { { dtColour(fieldRGB), dtColour(borderRGB), dtColour(focusedRGB), dtColour(disabledRGB), dtColour(disabledFieldRGB), dtColour(readOnlyTextRGB) }, 0 };
    EnumChildWindows(window, qeAttach, (LPARAM)&sw);
    return sw.count;
}

#define QPV_LIST_PROP L"qpv_list"

struct QpvListColours {
    COLORREF fill;
    COLORREF hot;
    COLORREF pressed;
    COLORREF line;
    COLORREF text;
    COLORREF accent;
};

struct QpvList {
    WNDPROC        listProc;
    WNDPROC        headProc;
    HWND           list;
    HWND           head;
    QpvListColours clr;
    int            textCol;
    int            sortCol;
    int            hotCol;
    bool           tracking;
    int            refs;
};

struct QpvListSweep {
    QpvListColours clr;
    int            count;
};

static QpvList *qlCached = NULL;

static QpvList *qlFind(HWND hwnd) {
// filling or sorting a list takes thousands of messages, too many for GetPropW()
    if (!qlCached || (hwnd != qlCached->list && hwnd != qlCached->head))
       qlCached = (QpvList *)GetPropW(hwnd, QPV_LIST_PROP);
    return qlCached;
}

static void qlPaintCell(HWND head, const QpvList *st, const NMCUSTOMDRAW *cd) {
    const HDC dc = cd->hdc;
    const RECT rc = cd->rc;
    const int col = (int)cd->dwItemSpec;
    if (rc.right <= rc.left)
       return;

    COLORREF fill = st->clr.fill;
    if (GetWindowLongPtrW(head, GWL_STYLE) & HDS_BUTTONS)
    {
        if (cd->uItemState & CDIS_SELECTED)
           fill = st->clr.pressed;
        else if (col == st->hotCol)
           fill = st->clr.hot;
    }

    dtFill(dc, rc.left, rc.top, rc.right - 1, rc.bottom, fill);
    dtFill(dc, rc.right - 1, rc.top, rc.right, rc.bottom, st->clr.line);

    WCHAR buf[260];
    buf[0] = 0;
    HDITEMW item = {};
    item.mask = HDI_TEXT | HDI_FORMAT;
    item.pszText = buf;
    item.cchTextMax = 259;
    SendMessageW(head, HDM_GETITEMW, (WPARAM)col, (LPARAM)&item);

    UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX;
    if ((item.fmt & HDF_JUSTIFYMASK) == HDF_CENTER)
       fmt |= DT_CENTER;
    else if ((item.fmt & HDF_JUSTIFYMASK) == HDF_RIGHT)
       fmt |= DT_RIGHT;

    const int margin = 3 * GetSystemMetrics(SM_CXEDGE);
    RECT tr = { rc.left + margin, rc.top, rc.right - margin, rc.bottom };
    if (item.pszText && tr.right > tr.left)
    {
        const HFONT font = (HFONT)SendMessageW(head, WM_GETFONT, 0, 0);
        const HGDIOBJ oldFont = font ? SelectObject(dc, font) : NULL;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, st->clr.text);
        DrawTextW(dc, item.pszText, -1, &tr, fmt);
        if (oldFont)
           SelectObject(dc, oldFont);
    }

    if (col == st->sortCol)
    {
        int accentPx = MulDiv(2, GetDeviceCaps(dc, LOGPIXELSY), 96);
        if (accentPx < 2)
           accentPx = 2;
        dtFill(dc, rc.left, rc.bottom - accentPx, rc.right - 1, rc.bottom, st->clr.accent);
    }
}

static void qlPaintRest(HWND head, const QpvList *st, HDC dc) {
// right of the last column
    RECT rc;
    GetClientRect(head, &rc);
    const int count = (int)SendMessageW(head, HDM_GETITEMCOUNT, 0, 0);
    if (count > 0)
    {
        RECT r;
        const WPARAM last = (WPARAM)SendMessageW(head, HDM_ORDERTOINDEX, (WPARAM)(count - 1), 0);
        if (SendMessageW(head, HDM_GETITEMRECT, last, (LPARAM)&r))
           rc.left = r.right;
    }

    if (rc.left < rc.right)
       dtFill(dc, rc.left, rc.top, rc.right, rc.bottom, st->clr.fill);
}

static void qlSetColumn(const QpvList *st, int *which, int col) {
    if (*which == col)
       return;

    *which = col;
    if (st->head)
       InvalidateRect(st->head, NULL, FALSE);
}

static LRESULT qlDetach(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, QpvList *st, WNDPROC prev, WNDPROC ours) {
    if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == ours)
       SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

    RemovePropW(hwnd, QPV_LIST_PROP);
    qlCached = NULL;
    if (--st->refs < 1)
       delete st;
    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK qpvListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvList *st = qlFind(hwnd);
    if (!st)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = st->listProc;
    switch (msg)
    {
    case WM_NOTIFY:
    {
        const NMCUSTOMDRAW *cd = (const NMCUSTOMDRAW *)lParam;
        if (cd->hdr.hwndFrom != st->head || cd->hdr.code != NM_CUSTOMDRAW || qbHighContrast())
           break;

        if (cd->dwDrawStage == CDDS_PREPAINT)
           return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;

        if (cd->dwDrawStage == CDDS_ITEMPREPAINT)
        {
            qlPaintCell(st->head, st, cd);
            return CDRF_SKIPDEFAULT;
        }

        if (cd->dwDrawStage == CDDS_POSTPAINT)
           qlPaintRest(st->head, st, cd->hdc);
        return CDRF_DODEFAULT;
    }

    case LVM_GETITEMW:
    {
        const LVITEMW *item = (const LVITEMW *)lParam;
        if (item && (item->mask & LVIF_TEXT))
           st->textCol = item->iSubItem;
        break;
    }

    case LVM_SORTITEMS:
    case LVM_SORTITEMSEX:
    case LVM_DELETEALLITEMS:
    {
        // AutoHotkey reads the column just before the first one, or during the second one
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        if (r)
           qlSetColumn(st, &st->sortCol, (msg == LVM_DELETEALLITEMS) ? -1 : st->textCol);
        return r;
    }

    case WM_NCDESTROY:
        st->list = NULL;
        return qlDetach(hwnd, msg, wParam, lParam, st, prev, qpvListProc);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK qpvListHeadProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
// the header does not report which cell is under the mouse when it asks for painting
    QpvList *st = qlFind(hwnd);
    if (!st)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = st->headProc;
    switch (msg)
    {
    case WM_MOUSEMOVE:
    {
        if (!st->tracking)
        {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            st->tracking = TrackMouseEvent(&tme) != FALSE;
        }

        if (GetCapture() == hwnd)
           break;

        HDHITTESTINFO hti = {};
        hti.pt.x = (short)LOWORD(lParam);
        hti.pt.y = (short)HIWORD(lParam);
        qlSetColumn(st, &st->hotCol, (int)SendMessageW(hwnd, HDM_HITTEST, 0, (LPARAM)&hti));
        break;
    }

    case WM_MOUSELEAVE:
        st->tracking = false;
        qlSetColumn(st, &st->hotCol, -1);
        break;

    case WM_NCDESTROY:
        st->head = NULL;
        return qlDetach(hwnd, msg, wParam, lParam, st, prev, qpvListHeadProc);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static BOOL CALLBACK qlAttach(HWND hwnd, LPARAM lParam) {
    WCHAR cls[20];
    if (!GetClassNameW(hwnd, cls, 20) || lstrcmpiW(cls, WC_LISTVIEWW) != 0 || (GetWindowLongPtrW(hwnd, GWL_STYLE) & LVS_TYPEMASK) != LVS_REPORT)
       return TRUE;

    const HWND head = (HWND)SendMessageW(hwnd, LVM_GETHEADER, 0, 0);
    if (!head)
       return TRUE;

    QpvListSweep *sw = (QpvListSweep *)lParam;
    QpvList *st = (QpvList *)GetPropW(hwnd, QPV_LIST_PROP);
    if (!st)
    {
        st = new (std::nothrow) QpvList();
        if (!st)
           return TRUE;

        if (!SetPropW(hwnd, QPV_LIST_PROP, (HANDLE)st) || !SetPropW(head, QPV_LIST_PROP, (HANDLE)st))
        {
            RemovePropW(hwnd, QPV_LIST_PROP);
            delete st;
            return TRUE;
        }

        st->list = hwnd;
        st->head = head;
        st->textCol = -1;
        st->sortCol = -1;
        st->hotCol = -1;
        st->refs = 2;
        st->listProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvListProc);
        st->headProc = (WNDPROC)SetWindowLongPtrW(head, GWLP_WNDPROC, (LONG_PTR)qpvListHeadProc);
    }

    st->clr = sw->clr;
    InvalidateRect(head, NULL, FALSE);
    sw->count++;
    return TRUE;
}

DLL_API int DLL_CALLCONV qpvListHeaders(HWND window, UINT fillRGB, UINT hotRGB, UINT pressedRGB, UINT lineRGB, UINT textRGB, UINT accentRGB) {
// Paints the headers of the list views inside the window in the given 0xRRGGBB colours,
// until they are destroyed, and marks the column each list is sorted by from then on with
// a line in the accent colour. Returns how many were attached or updated.
    if (!IsWindow(window))
       return 0;

    QpvListSweep sw = { { dtColour(fillRGB), dtColour(hotRGB), dtColour(pressedRGB), dtColour(lineRGB), dtColour(textRGB), dtColour(accentRGB) }, 0 };
    EnumChildWindows(window, qlAttach, (LPARAM)&sw);
    return sw.count;
}

// undocumented; lParam is a QpvUahMenu, respectively a QpvUahMenuItem
#define QPV_WM_UAHDRAWMENU     0x0091
#define QPV_WM_UAHDRAWMENUITEM 0x0092

struct QpvUahMenu {
    HMENU menu;
    HDC   dc;
    DWORD flags;
};

struct QpvUahMenuItem {
    DRAWITEMSTRUCT dis;
    QpvUahMenu     um;
    int            pos;
    // the sizes of the item follow
};

struct QpvMenuBar {
    HWND     hwnd;
    WNDPROC  prevProc;
    bool     active;
    COLORREF bar;
    COLORREF hot;
    COLORREF text;
    COLORREF dimText;
    COLORREF accent;
};

static QpvMenuBar qmBar = {};

static void qmPaintBar(HWND hwnd, HDC dc) {
    MENUBARINFO mbi = {};
    mbi.cbSize = sizeof(mbi);
    RECT wr;
    if (!GetMenuBarInfo(hwnd, OBJID_MENU, 0, &mbi) || !GetWindowRect(hwnd, &wr))
       return;

    RECT rc = mbi.rcBar;
    OffsetRect(&rc, -wr.left, -wr.top);
    dtFill(dc, rc.left, rc.top - 1, rc.right, rc.bottom, qmBar.bar);
}

static void qmPaintItem(HWND hwnd, const QpvUahMenuItem *it) {
    const HDC dc = it->dis.hDC;
    const UINT state = it->dis.itemState;
    const bool enabled = !(state & (ODS_GRAYED | ODS_DISABLED));
    const bool lit = enabled && (state & (ODS_SELECTED | ODS_HOTLIGHT));
    RECT rc = it->dis.rcItem;
    dtFill(dc, rc.left, rc.top, rc.right, rc.bottom, lit ? qmBar.hot : qmBar.bar);
    if (lit)
    {
        int accentPx = MulDiv(2, GetDeviceCaps(dc, LOGPIXELSY), 96);
        if (accentPx < 2)
           accentPx = 2;
        dtFill(dc, rc.left, rc.bottom - accentPx, rc.right, rc.bottom, qmBar.accent);
    }

    WCHAR label[256];
    const int len = GetMenuStringW(it->um.menu, (UINT)it->pos, label, 256, MF_BYPOSITION);
    if (len < 1)
       return;

    const DWORD fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | ((state & ODS_NOACCEL) ? DT_HIDEPREFIX : 0);
    const COLORREF clr = (lit || (enabled && !(state & ODS_INACTIVE))) ? qmBar.text : qmBar.dimText;
    HTHEME theme = OpenThemeData(hwnd, VSCLASS_MENU);
    if (theme)
    {
        // the font is the one Windows measured the items with
        DTTOPTS opts = {};
        opts.dwSize = sizeof(opts);
        opts.dwFlags = DTT_TEXTCOLOR;
        opts.crText = clr;
        DrawThemeTextEx(theme, dc, MENU_BARITEM, MBI_NORMAL, label, len, fmt, &rc, &opts);
        CloseThemeData(theme);
    } else
    {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, clr);
        DrawTextW(dc, label, len, &rc, fmt);
    }
}

static void qmPaintEdge(HWND hwnd) {
// the light line of Windows between the menu bar and the client area
    HDC dc = (GetMenu(hwnd) && !IsIconic(hwnd)) ? GetWindowDC(hwnd) : NULL;
    if (!dc)
       return;

    RECT wr, rc;
    GetWindowRect(hwnd, &wr);
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, NULL, (POINT *)&rc, 2);
    OffsetRect(&rc, -wr.left, -wr.top);
    dtFill(dc, rc.left, rc.top - 1, rc.right, rc.top, qmBar.bar);
    ReleaseDC(hwnd, dc);
}

static LRESULT CALLBACK qpvMenuBarProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    const WNDPROC prev = qmBar.prevProc;
    if (hwnd != qmBar.hwnd || !prev)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg)
    {
    case QPV_WM_UAHDRAWMENU:
    {
        const QpvUahMenu *um = (const QpvUahMenu *)lParam;
        if (!qmBar.active || !um || !um->dc || um->menu != GetMenu(hwnd) || qbHighContrast())
           break;

        qmPaintBar(hwnd, um->dc);
        return 0;
    }

    case QPV_WM_UAHDRAWMENUITEM:
    {
        const QpvUahMenuItem *it = (const QpvUahMenuItem *)lParam;
        if (!qmBar.active || !it || !it->dis.hDC || it->um.menu != GetMenu(hwnd) || qbHighContrast())
           break;

        qmPaintItem(hwnd, it);
        return 0;
    }

    case WM_NCPAINT:
    case WM_NCACTIVATE:
    {
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        if (qmBar.active && !qbHighContrast())
           qmPaintEdge(hwnd);
        return r;
    }

    case WM_NCDESTROY:
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvMenuBarProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        qmBar = {};
        break;
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

DLL_API int DLL_CALLCONV qpvMenuBar(HWND window, int dark, UINT barRGB, UINT hotRGB, UINT textRGB, UINT dimTextRGB, UINT accentRGB) {
// Paints the menu bar of the window in the given 0xRRGGBB colours, or leaves it again to
// Windows when «dark» is zero. One window at a time. Returns 1 if the menu bar is painted.
    if (!IsWindow(window) || (!dark && window != qmBar.hwnd))
       return 0;

    if (window != qmBar.hwnd)
    {
        if (qmBar.hwnd)
           return 0;

        qmBar.hwnd = window;
        qmBar.prevProc = (WNDPROC)GetWindowLongPtrW(window, GWLP_WNDPROC);
        SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)qpvMenuBarProc);
    }

    qmBar.active = dark != 0;
    qmBar.bar = dtColour(barRGB);
    qmBar.hot = dtColour(hotRGB);
    qmBar.text = dtColour(textRGB);
    qmBar.dimText = dtColour(dimTextRGB);
    qmBar.accent = dtColour(accentRGB);
    DrawMenuBar(window);
    return dark ? 1 : 0;
}

#endif // QPV_UI_THEME_H

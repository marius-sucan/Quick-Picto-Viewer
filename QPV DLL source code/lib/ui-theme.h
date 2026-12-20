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
// written by Marius Șucan with Claude Opus 5.5

#ifndef QPV_UI_THEME_H
#define QPV_UI_THEME_H

#include <commctrl.h>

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

#endif // QPV_UI_THEME_H

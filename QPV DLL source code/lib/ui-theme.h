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
// Sliders, both themes. A horizontal trackbar is painted as a bar filled up to its
// position, or from the middle of its range out to it, or as a knob at it, with the
// script's label centred on it. The script keeps its own mouse, key and wheel handling:
// the trackbar's is switched off, and a click or a double click reaches the parent as
// WM_HSCROLL with QPV_SLIDER_CLICK or QPV_SLIDER_DBLCLICK.
//
// Buttons, both themes. Push buttons, and check boxes or radio buttons drawn as push
// buttons, are painted in the script's palette, as its image buttons look, and fade from
// one state to the next as the theme's buttons do. The button keeps its own states, keys and
// text; in high contrast it paints itself.
//
// written by Marius Șucan with Claude Opus 5.5

#ifndef QPV_UI_THEME_H
#define QPV_UI_THEME_H

#include <commctrl.h>
#include <uxtheme.h>
#include <vssym32.h>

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

struct QpvSlider {
    WNDPROC  prevProc;
    COLORREF back;
    COLORREF fill;
    COLORREF text;
    COLORREF frame;
    int      textAlpha;
    int      fillMode;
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

static void tsDrawLabel(HDC dc, const QpvSlider *st, RECT *tr, int left, int right, int h, COLORREF under) {
    if (right <= left)
       return;

    const int saved = SaveDC(dc);
    IntersectClipRect(dc, left, 0, right, h);
    SetTextColor(dc, tsBlend(st->text, under, st->textAlpha));
    DrawTextW(dc, st->label, -1, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    RestoreDC(dc, saved);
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
    const bool centred = (st->fillMode == 2);
    const double half = (maxPos - minPos) / 2.0;
    const double off = pos - (minPos + half);
    double share;
    if (centred)
       share = (half > 0.0) ? ((off < 0.0) ? -off : off) / half : 0.0;
    else
       share = (maxPos > minPos) ? (double)(pos - minPos) / (maxPos - minPos) : 0.0;

    // as the script's own sliders: the fill, or the knob's centre, kept between 3 px and w - 1 px
    int fillW = (int)((centred ? w / 2.0 : w) * share + 0.5);
    if (fillW > w - 1)
       fillW = w - 1;
    if (fillW < 3)
       fillW = 3;
    if (fillW > w)
       fillW = w;

    int x0 = 0;
    int x1 = fillW;
    if (centred)
    {
        // a centred bar at the middle of its range fills left of the centre
        x0 = (off > 0.0) ? (w + 1) / 2 : (w + 1) / 2 - fillW;
        x1 = x0 + fillW;
    } else if (st->fillMode == 3)
    {
        // a knob h/2.8 wide, centred on the position and cut at the ends
        const double phw = h / 1.4;
        const double left = fillW - phw / 4;
        x0 = (int)(left + 0.5);
        x1 = (int)(left + phw / 2 + 0.5);
    }

    if (x0 < 0)
       x0 = 0;
    if (x1 > w)
       x1 = w;

    dtFill(dc, 0, 0, w, h, st->back);
    dtFill(dc, x0, 0, x1, h, st->fill);
    if (st->label[0])
    {
        HGDIOBJ oldFont = SelectObject(dc, st->font ? (HGDIOBJ)st->font : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        RECT tr = { 0, -1, w, h - 1 };
        tsDrawLabel(dc, st, &tr, 0, x0, h, st->back);
        tsDrawLabel(dc, st, &tr, x0, x1, h, st->fill);
        tsDrawLabel(dc, st, &tr, x1, w, h, st->back);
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

    case WM_LBUTTONUP:
    case WM_MOUSEMOVE:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_GETDLGCODE:
        // the dialog manager moves the focus with the arrow keys, as for a static control
        return CallWindowProcW(prev, hwnd, msg, wParam, lParam) & ~(LRESULT)DLGC_WANTARROWS;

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

DLL_API int DLL_CALLCONV qpvSliderControl(HWND hwnd, const WCHAR *label, int pos, int minPos, int maxPos, UINT backRGB, UINT fillRGB, UINT textRGB, int textAlpha, UINT frameRGB, int focused, float fontPoints, int bold, int fillMode) {
// Paints a horizontal trackbar at the given position and range, with the label in the
// given font size, and blends the 0xRRGGBB text colour by textAlpha (0-255). fillMode 2
// fills from the middle of the range, as the script's centred sliders, 3 paints a knob at
// the position, and any other value fills from the left. Returns 1 when attached, 2 when
// an attached one was updated, 0 for another control or on failure.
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
    st->text = dtColour(textRGB);
    st->frame = dtColour(frameRGB);
    st->textAlpha = (textAlpha < 0) ? 0 : (textAlpha > 255) ? 255 : textAlpha;
    st->fillMode = fillMode;
    st->focused = focused != 0;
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

#define QPV_BUTTON_PROP       L"qpv_button"
#define QPV_BUTTON_STATES     6
#define QPV_BUTTON_FADE_TIMER 0x51F0

enum { QPV_BTN_NORMAL, QPV_BTN_HOT, QPV_BTN_PRESSED, QPV_BTN_CHECKED, QPV_BTN_DISABLED, QPV_BTN_DEFAULT };

// the default button fades as a normal one
static const int qbThemeStates[QPV_BUTTON_STATES] = { PBS_NORMAL, PBS_HOT, PBS_PRESSED, PBS_PRESSED, PBS_DISABLED, PBS_NORMAL };

struct QpvButtonLook {
    COLORREF fill;
    COLORREF text;
    COLORREF border;
    int      width;
};

struct QpvButton {
    WNDPROC       prevProc;
    QpvButtonLook look[QPV_BUTTON_STATES];
    int           shown = -1;
    HBITMAP       fadeFrom = NULL;
    DWORD         fadeStart = 0;
    DWORD         fadeTime = 0;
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

static bool qbStepAside(HWND hwnd) {
// in high contrast, or once given an image, the button paints itself
    if (!qbPushLike(GetWindowLongPtrW(hwnd, GWL_STYLE)))
       return true;

    HIGHCONTRASTW hc = {};
    hc.cbSize = sizeof(hc);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

static int qbState(HWND hwnd) {
// the image a button with an image list shows in the same state
    const LRESULT bst = SendMessageW(hwnd, BM_GETSTATE, 0, 0);
    const LONG_PTR type = GetWindowLongPtrW(hwnd, GWL_STYLE) & BS_TYPEMASK;
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const bool pushed = (bst & BST_PUSHED) != 0;
    const bool hot = (bst & BST_HOT) != 0;
    if (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON)
    {
        if ((bst & (BST_CHECKED | BST_INDETERMINATE)) == BST_CHECKED)
           return QPV_BTN_CHECKED;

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

static void qbPaint(HWND hwnd, HDC target, const QpvButton *b, int state) {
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
    const QpvButtonLook *look = &b->look[state];
    const int bw = look->width;
    dtFill(dc, 0, 0, w, h, look->border);
    if (w > 2 * bw && h > 2 * bw)
       dtFill(dc, bw, bw, w - bw, h - bw, look->fill);

    WCHAR text[512];
    if (GetWindowTextW(hwnd, text, 512) > 0)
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

static void qbEndFade(HWND hwnd, QpvButton *b) {
    if (b->fadeFrom)
       DeleteObject(b->fadeFrom);

    b->fadeFrom = NULL;
    KillTimer(hwnd, QPV_BUTTON_FADE_TIMER);
}

static DWORD qbFadeTime(HWND hwnd, int from, int to) {
// as long as the theme fades its own buttons between the same states
    HTHEME theme = GetWindowTheme(hwnd);
    BOOL animate = FALSE;
    DWORD ms = 0;
    if (from < 0 || !theme || !SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0) || !animate
        || FAILED(GetThemeTransitionDuration(theme, BP_PUSHBUTTON, qbThemeStates[from], qbThemeStates[to], TMT_TRANSITIONDURATIONS, &ms)))
       return 0;
    return ms;
}

static HBITMAP qbFrame(HWND hwnd, HDC target, const QpvButton *b, int w, int h) {
// the button as it shows now, mid-fade included
    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = dc ? CreateCompatibleBitmap(target, w, h) : NULL;
    if (bmp)
    {
        HGDIOBJ oldBmp = SelectObject(dc, bmp);
        qbPaint(hwnd, dc, b, b->shown);
        const DWORD elapsed = GetTickCount() - b->fadeStart;
        HDC from = b->fadeFrom ? CreateCompatibleDC(target) : NULL;
        if (from && elapsed < b->fadeTime)
        {
            HGDIOBJ oldFrom = SelectObject(from, b->fadeFrom);
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(255 - 255 * elapsed / b->fadeTime), 0 };
            GdiAlphaBlend(dc, 0, 0, w, h, from, 0, 0, w, h, bf);
            SelectObject(from, oldFrom);
        }

        if (from)
           DeleteDC(from);
        SelectObject(dc, oldBmp);
    }

    if (dc)
       DeleteDC(dc);
    return bmp;
}

static void qbDraw(HWND hwnd, HDC target, QpvButton *b) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w < 1 || h < 1)
       return;

    const int state = qbState(hwnd);
    if (state != b->shown)
    {
        // a change during a fade starts the next one from the frame on screen
        const DWORD ms = qbFadeTime(hwnd, b->shown, state);
        HBITMAP from = ms ? qbFrame(hwnd, target, b, w, h) : NULL;
        qbEndFade(hwnd, b);
        b->shown = state;
        if (from)
        {
            b->fadeFrom = from;
            b->fadeStart = GetTickCount();
            b->fadeTime = ms;
            SetTimer(hwnd, QPV_BUTTON_FADE_TIMER, 15, NULL);
        }
    } else if (b->fadeFrom && GetTickCount() - b->fadeStart >= b->fadeTime)
       qbEndFade(hwnd, b);

    if (!b->fadeFrom)
    {
        qbPaint(hwnd, target, b, b->shown);
        return;
    }

    HBITMAP bmp = qbFrame(hwnd, target, b, w, h);
    HDC dc = bmp ? CreateCompatibleDC(target) : NULL;
    if (dc)
    {
        HGDIOBJ oldBmp = SelectObject(dc, bmp);
        BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
        SelectObject(dc, oldBmp);
        DeleteDC(dc);
    }

    if (bmp)
       DeleteObject(bmp);
}

static LRESULT CALLBACK qpvButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    QpvButton *b = (QpvButton *)GetPropW(hwnd, QPV_BUTTON_PROP);
    if (!b)
       return DefWindowProcW(hwnd, msg, wParam, lParam);

    const WNDPROC prev = b->prevProc;
    switch (msg)
    {
    case WM_ERASEBKGND:
        if (qbStepAside(hwnd))
           break;
        return 1;

    case WM_PAINT:
        if (qbStepAside(hwnd))
           break;

        if (wParam)
        {
            qbDraw(hwnd, (HDC)wParam, b);
        } else
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
               qbDraw(hwnd, dc, b);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_PRINTCLIENT:
        if (qbStepAside(hwnd))
           break;

        qbDraw(hwnd, (HDC)wParam, b);
        return 0;

    case WM_TIMER:
        if (wParam != QPV_BUTTON_FADE_TIMER)
           break;

        if (qbStepAside(hwnd))
           qbEndFade(hwnd, b);

        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_SIZE:
        qbEndFade(hwnd, b);
        break;

    case WM_ENABLE:
        // the button would repaint itself at once, outside WM_PAINT
        if (qbStepAside(hwnd))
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
        const LRESULT r = CallWindowProcW(prev, hwnd, msg, wParam, lParam);
        if (GetPropW(hwnd, QPV_BUTTON_PROP) != b)
           return r;

        const bool always = (msg == WM_SETTEXT || msg == WM_SETFONT || msg == WM_UPDATEUISTATE);
        if ((always || qbSignature(hwnd) != before) && !qbStepAside(hwnd))
        {
            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd);
        }
        return r;
    }

    case WM_NCDESTROY:
        if ((WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == qpvButtonProc)
           SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);

        qbEndFade(hwnd, b);
        RemovePropW(hwnd, QPV_BUTTON_PROP);
        delete b;
        return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
    }

    return CallWindowProcW(prev, hwnd, msg, wParam, lParam);
}

static BOOL CALLBACK qbAttach(HWND hwnd, LPARAM lParam) {
    QpvButtonSweep *sw = (QpvButtonSweep *)lParam;
    WCHAR cls[16];
    if (!GetClassNameW(hwnd, cls, 16) || lstrcmpiW(cls, WC_BUTTONW) != 0 || !qbPushLike(GetWindowLongPtrW(hwnd, GWL_STYLE)))
       return TRUE;

    QpvButton *b = (QpvButton *)GetPropW(hwnd, QPV_BUTTON_PROP);
    const bool attached = b != NULL;
    if (!attached)
    {
        b = new (std::nothrow) QpvButton();
        if (!b || !SetPropW(hwnd, QPV_BUTTON_PROP, (HANDLE)b))
        {
            delete b;
            return TRUE;
        }
    }

    for (int i = 0; i < QPV_BUTTON_STATES; i++)
       b->look[i] = sw->look[i];

    if (!attached)
       b->prevProc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)qpvButtonProc);

    InvalidateRect(hwnd, NULL, FALSE);
    sw->count++;
    return TRUE;
}

DLL_API int DLL_CALLCONV qpvButtonControls(HWND window, const UINT *palette, int states) {
// Paints the push buttons inside the window, and its check boxes and radio buttons drawn as
// push buttons, unless they show an image, until they are destroyed. For each of the states
// normal, hot, pressed, checked, disabled and default, the palette holds a fill, a text and a
// border colour as 0xRRGGBB, then the border width in pixels. Returns how many were attached
// or updated.
    if (!IsWindow(window) || !palette || states != QPV_BUTTON_STATES)
       return 0;

    QpvButtonSweep sw = {};
    for (int i = 0; i < QPV_BUTTON_STATES; i++)
    {
        const UINT *p = palette + i * 4;
        sw.look[i].fill = dtColour(p[0]);
        sw.look[i].text = dtColour(p[1]);
        sw.look[i].border = dtColour(p[2]);
        sw.look[i].width = (int)p[3];
    }

    EnumChildWindows(window, qbAttach, (LPARAM)&sw);
    return sw.count;
}

#endif // QPV_UI_THEME_H

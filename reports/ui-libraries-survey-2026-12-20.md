# User interface libraries QPV could use

2026-12-20. A web survey; no application code was changed.

**Asked:** which user interface libraries could be used from AutoHotkey. Midway through, the scope widened: "we can write our own wrapper for a preexisting library; do not limit yourself to pre-existing ahk wrappers".

**What was done:**

- web searches for AutoHotkey GUI libraries and for C and C++ UI libraries that could be wrapped;
- these pages were read directly: the repository pages of Neutron.ahk, WebViewToo, thqby/ahk2_lib, ShinsOverlayClass, cimgui-ahk, winrt.ahk, GuiEnhancerKit, CLR.ahk, webview/webview (README and `api.h`), Nuklear, the Dear ImGui backends folder, RmlUi and litehtml, plus the Sciter prices page;
- everything else comes from search-result summaries only; each entry says which.

**Why QPV's setup matters.** QPV runs on AutoHotkey v1.1 x64, its README still lists Windows 7, and it has its own C++ DLL (`qpvmain.dll`) where a wrapper could live. So the libraries below are grouped by how QPV would reach them, not by name.

## Words used here

| Word | Meaning |
|---|---|
| v1, v2 | AutoHotkey v1.1 and AutoHotkey v2 |
| HWND | a window handle; "takes an HWND" means the library can draw inside a window that QPV already owns |
| message loop | the code that hands Windows events to each window. AutoHotkey already runs one on its thread, so a library whose windows are ordinary Win32 windows needs nothing more. A library that only offers a blocking `run()` needs either a function that processes one step, or its own thread |
| immediate mode | the code rebuilds the whole UI on every frame, instead of creating controls once and changing them |
| wrapper | our code that turns a library's API into functions AutoHotkey can call through DllCall |

## 1. Usable from v1 today

| Library | What it is | Notes | Source |
|---|---|---|---|
| Neutron.ahk | GUIs in HTML, CSS and JavaScript | Uses Trident, the old Internet Explorer engine: old JavaScript and CSS only. Works on Windows 7. MIT. The only HTML route that needs no wrapper work | read directly |
| CLR.ahk (Lexikos) | loads .NET Framework 4.x into the script, so WinForms and WPF can run in the same process | No .NET 5 or later. Its README says the examples are mostly for v1.1. No licence file | read directly |
| ShinsOverlayClass | Direct2D drawing of shapes, text and images | v1 and v2. Draws only; no buttons or other widgets. MIT | read directly |
| "just me" classes | ImageButton, LV_Colors, CtlColors, LV_EX | Restyle native controls; v1 versions exist | search summary only |
| CGUI | object-oriented wrapper around native controls | Old | search summary only |

## 2. v2 only, so they would need porting

| Library | What it is | Notes | Source |
|---|---|---|---|
| thqby/ahk2_lib | wrappers for WebView2, Direct2D, UIAutomation and more | MIT | read directly |
| WebViewToo | WebView2 wrapper | MIT. Its page does not say which AutoHotkey version it targets | read directly |
| GuiEnhancerKit | dark title bars, rounded corners, themes | MIT | read directly |
| ReTheme | theme engine for GUI windows | | search summary only |
| winrt.ahk | Windows Runtime projection | The base needed for XAML Islands from AutoHotkey. Unlicense | read directly |
| cimgui-ahk | Dear ImGui | x64 only; AutoHotkey_H recommended; no licence file | read directly |

## 3. Libraries with a C API, callable through DllCall

| Library | What it is | Notes | Source |
|---|---|---|---|
| webview/webview | WebView2 behind a small C API | `webview_create()` takes an HWND, so it can sit inside an AutoHotkey window. MIT. No prebuilt DLL; it builds with CMake. Its docs only describe `webview_run()`; they do not say whether AutoHotkey's message loop is enough | read directly |
| Sciter.JS | one DLL with its own HTML, CSS and JavaScript engine (not Chromium) | A free tier allows the published binary as is. Paid tiers start at $310 and add static linking and source code. The prices page hints that free users must mention Sciter in the About box. The licence text for the free binary (`license.htm` in the SDK) was not read | prices page read directly |
| IUP | native Win32 controls, a layout engine, extra controls such as a grid | MIT. `IupLoopStep()` processes one step, so it fits AutoHotkey's message loop | search summary only |
| libui-ng | native controls | MIT. `uiMainStep()` processes one step. The project calls itself mid-alpha and has no official binaries | search summary only |
| cfltk | C bindings for FLTK, a small toolkit that draws its own widgets | `Fl_check()` processes one step | search summary only |

## 4. C++ libraries, wrapped inside qpvmain.dll

| Library | What it is | Notes | Source |
|---|---|---|---|
| WebView2 SDK | Microsoft's Edge-based web control, used directly | The same engine webview/webview uses, with full control | not fetched; general knowledge |
| Dear ImGui | fast immediate-mode UI | Renderers: DirectX 9 to 12, OpenGL, Vulkan; no GDI or software renderer. The UI code would have to live in C++, because one DllCall per widget per frame from AutoHotkey is too slow | read directly |
| Nuklear | single-header immediate-mode UI | MIT or public domain. An official GDI renderer exists. The only GDI+ renderer found is in a third-party project (gnwinfo). Same C++-side caveat as Dear ImGui | read directly; GDI+ from a search summary |
| Clay | layout only | zlib. Has a Win32 GDI renderer; one write-up says it does not draw images yet | search summary only |
| RmlUi | HTML/CSS-style UI, no JavaScript | MIT, C++17. Renderers: Win32 with OpenGL 2, Vulkan, DirectX 11 or DirectX 12 | read directly |
| litehtml | HTML/CSS layout only, no JavaScript | BSD-3. We would write the drawing callbacks ourselves; they could use GDI+, which QPV already uses everywhere | read directly |
| XAML Islands / WinUI 3 | real Windows 10/11 controls inside a Win32 window | Windows 10 or later only | Microsoft docs, search summary only |
| Ultralight | WebKit-based HTML renderer with C and C++ APIs | Free for companies under about $100K yearly revenue; closed-source core; its EULA must ship with the app | search summary only |
| Slint | declarative UI with a C++ API | GPLv3, royalty-free with attribution, or paid. Nothing found on drawing inside an existing HWND | search summary only |

**Heavy options:** CEF (full Chromium), Qt, wxWidgets and GTK. All bring large runtimes and their own message loops. How well they would fit was not assessed.

## Windows 7 rules some options out

- **WebView2:** from memory, not checked during this survey: the WebView2 runtime stopped at version 109 on Windows 7 and 8. That affects every WebView2 route above.
- **XAML Islands and WinUI:** Windows 10 or later only.
- **CEF:** as far as I know, it also dropped Windows 7.
- **Fine on Windows 7:** Trident (Neutron), .NET 4.x, Direct2D, DirectX 11, GDI and GDI+.

## Open question

What the new UI would be for picks the route: a restyle or dark theme for the panels, panels built in HTML, overlays drawn on the image view, or a few specific controls.

## Sources

- [Neutron.ahk](https://github.com/G33kDude/Neutron.ahk)
- [WebViewToo](https://github.com/The-CoDingman/WebViewToo)
- [thqby/ahk2_lib](https://github.com/thqby/ahk2_lib)
- [ShinsOverlayClass](https://github.com/Spawnova/ShinsOverlayClass)
- [cimgui-ahk](https://github.com/sxzxs/cimgui-ahk)
- [cimgui-ahk forum thread](https://www.autohotkey.com/boards/viewtopic.php?p=540621)
- [winrt.ahk](https://github.com/thqby/winrt.ahk)
- [GuiEnhancerKit](https://github.com/nperovic/GuiEnhancerKit)
- [ReTheme](https://github.com/owhs/ReTheme)
- [CLR.ahk](https://github.com/Lexikos/CLR.ahk)
- [ImageButton class](https://www.autohotkey.com/boards/viewtopic.php?p=396034)
- [LV_Colors class](https://www.autohotkey.com/boards/viewtopic.php?p=108292)
- [CGUI](https://github.com/Uberi/CGUI)
- [webview/webview](https://github.com/webview/webview)
- [Sciter prices](https://sciter.com/prices/)
- [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear)
- [Nuklear GDI+ in gnwinfo](https://deepwiki.com/a1ive/nwinfo/6.5-nuklear-gui-toolkit)
- [Dear ImGui backends](https://github.com/ocornut/imgui/tree/master/backends)
- [Clay](https://github.com/nicbarker/clay)
- [Clay GDI renderer](https://deepwiki.com/nicbarker/clay/5.10-win32-gdi-renderer)
- [RmlUi](https://github.com/mikke89/RmlUi)
- [litehtml](https://github.com/litehtml/litehtml)
- [IupLoopStep](https://tecgraf.puc-rio.br/iup/en/func/iuploopstep.html)
- [libui-ng](https://libui-ng.github.io/libui-ng/)
- [cfltk](https://github.com/MoAlyousef/cfltk)
- [Slint licence](https://raw.githubusercontent.com/slint-ui/slint/HEAD/LICENSE.md)
- [Ultralight](https://github.com/ultralight-ux/Ultralight)
- [XAML hosting API](https://learn.microsoft.com/windows/uwp/xaml-platform/using-the-xaml-hosting-api)
- [Windows App SDK 1.5 notes](https://learn.microsoft.com/windows/apps/windows-app-sdk/release-notes-archive/stable-channel-1.5)
- [CEF general usage](https://bitbucket.org/chromiumembedded/cef/wiki/GeneralUsage)
- [Toolkit comparison on Habr (Qt size, WinUI packaging)](https://habr.com/en/articles/825916)

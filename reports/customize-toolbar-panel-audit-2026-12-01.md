# «Customize toolbar» panel audit, 2026-12-01

Scope: `PanelCustomizeToolbar()` (:61764), which builds the panel «Customize toolbar» (panel 82), with everything its
controls run and the routes that open it. The audit covers:

- the «Icons list» tab: the lists «Buttons available for this mode» and «Custom list», their double-clicks
  (`BtnMainListToolbarIconsAction()` :61950, `BtnUserListToolbarIconsAction()` :61955), «Add to custom list»
  (`BTNaddCustomTlbrIcon()` :61998), «Remove from custom list» (`BTNremCustomTlbrIcon()` :62020) and «Use custom
  toolbar» (`BTNtglCustoTlbr()` :61941);
- the «General» tab: «Show tooltips on icon hover», «Invert icon colours», «Attached to the main window», «Vertical
  toolbar», «Two-column vertical», the colour pipette (`StartPickingColor()` :50385), the colour button
  (`InvokeStandardDialogColorPicker()` :60436) and the «Icon scale» slider (`GuiSlidersResponder()` :107938);
- «Apply» (`BtnSaveCustomToolbar()` :61960), «Cancel», Enter, Escape and the title bar's «X» (`CloseWindow()` :100762,
  which reads the toolbar settings back from the INI at :100893-100894), and the panel's right-click menu
  (`invokePrefsPanelsContextMenu()` :27667), whose «Dark mode UI» and «Large UI fonts» build the panel again;
- where the lists come from and where they go: `CoreGUItoolbar()` :107466 («getBtnList» :107610, «getCustomList»
  :107590), `readSettingsToolbar()` :108551, `isTlbrViewModus()` :106707, and the toolbar built from a custom list
  (:107723-107736);
- the routes in: the toolbar menu (`invokeTlbrContextMenu()` :60569), the «Customize toolbar» button of the Preferences
  panel (:59835) and the box above it, «Use customized list of toolbar icons» (:59833, `toggleCustomaToolbara()`
  :75486), Quick search, F8 (`openPreviousPanel()` :27909) and a custom key.

Line numbers are `quick-picto-viewer.ahk` on `development` at `be4fcb5`. The audit changed no code.

Six findings, a list of small things and one thing seen in passing. Each one says how it was checked: **run** means the
real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means it follows from the code
and was not run. Nothing was run on Windows. Each run carries a tag such as TB.2 or TD.5.4: the letters name its batch
(listed under «How this was checked»), and the tag marks its lines in the kit's logs.

**Status, 2026-12-02.** Findings 1 to 5 are fixed, on Marius's answers to decisions 1 to 5 and 9: finding 1 in `d21ddf3`,
2 in `36a19b2`, 3 in `d2aaa65`, 4 in `5793306` and 5 in `0e4b3ea`; the code overview gives the new rules in `307b2b3`. Before the
fixes all five were run again at `6ac4b1f` and held as written; one more run there, TH, found finding 2 wider (its
status says how). A defect of `36a19b2`, «Apply» pressed from the «General» tab, was found by run TT and fixed in
`14a0d94`. Each of the five ends with what changed and its runs with the fix. Small things a, b, d to g and i, and
seen in passing A, were fixed the same day in `31440a6`, `60ecd7f`, `d78510b`, `085f006` and `a6ca864`; c and h stay,
on Marius's answers. Finding 6 is open.

## Terms

- **The panel**: «Customize toolbar», panel 82 (`AnyWindowOpen=82`), with the tabs «Icons list» and «General». It is a
  regular panel: while it is open, the main window refuses its clicks, keys, menus and toolbar.
- **The mode**: the image view or the thumbnails (`thumbsDisplaying`). Each mode has its own list of buttons, kept in
  the INI as button names separated by commas: `userImgViewToolbarList` and `userThumbsToolbarList`. One switch,
  `userCustomizedToolbar` («Use custom toolbar»), serves both.
- **The mode flag**: the eighth field of each button's record in `CoreGUItoolbar()` (:107469-107571): 1 for both
  modes, 2 for the thumbnails only, blank for the image view only.
- **The available list**: «Buttons available for this mode», `CoreGUItoolbar("getBtnList")`: every button whose mode
  flag allows the mode shown (:107626).
- **The custom list**: «Custom list», `CoreGUItoolbar("getCustomList", thumbsDisplaying)`: the mode's list from the INI
  or, when that list is empty, **the starting list**: the buttons of the toolbar built at that moment, whatever state
  built it (`tlbrIconzList`, :107593-107597).
- **The custom toolbar**: the toolbar built from the mode's list, with the buttons whose mode flag allows the mode
  (:107723-107736). It is used when the switch is on, the list has two buttons or more, and the state is none of the
  welcome screen, a live editing panel, vector drawing or an alpha mask state (`isTlbrViewModus(1)` :106707).
- **Customizable**: the state the panel tests before it opens (:61765): the thumbnails with two files or more, or an
  image shown in the image view; no panel open; no vector drawing. Otherwise the panel opens with the line «Active
  toolbar mode: not customizable.», and both lists, «Add», «Remove» and «Use custom toolbar» are greyed out. «Apply»
  still works.
- **The viewer mode toolbar**: the simplified toolbar of `toolbarViewerMode=1`, the script's default, 20 buttons in the
  runs. **The full toolbar**: `toolbarViewerMode=0`, 35 buttons in the runs.
- **The toolbar menu**: `invokeTlbrContextMenu()`, raised by a right-click on the toolbar's handle or by a click on it
  without a drag. The same items, without «Search menu options», «Show menu bar», «Hide toolbar» and «Help», form
  «Toolbar options» in the interface menu.
- **The Preferences panel**: panel 14, `PanelPreferencesWindow()` (F12, or «Preferences» in the menus). Its «Others» tab
  holds the box «Use customized list of toolbar icons» and the button «Customize toolbar».

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | The Preferences panel's «Customize toolbar» button always opens the panel «not customizable», its list controls greyed out | medium | run | **fixed**, `d21ddf3` |
| 2 | «Apply» always writes the custom list as shown; with no list of the user's own, that is whatever toolbar was built last: the welcome screen's, or a hidden toolbar's from the other mode | medium | run | **fixed**, `36a19b2` and `14a0d94`; F8 reached the same list in a customizable panel (TH) |
| 3 | In the thumbnails, «Search», the select button and the colours swatch of the default toolbars vanish from a custom toolbar, and cannot be added | medium | run | **fixed**, `d2aaa65`: the three serve both modes |
| 4 | One switch serves both modes: «Apply» with fewer than two buttons turns it off without a word, for the other mode too | low | run | **fixed**, `5793306`: off only when neither mode has a list, with a message |
| 5 | «Use customized list of toolbar icons» in the Preferences panel saves «on» with no list: the toolbar menu then hides «Viewer mode toolbar» | low | run | **fixed**, `0e4b3ea` |
| 6 | «Dark mode UI» and «Large UI fonts» from the panel's right-click menu discard the edits not applied | low | run | open |

---

## 1. The Preferences panel's «Customize toolbar» button always opens the panel «not customizable»

`PanelCustomizeToolbar()` :61765-61766; the button :59835; `createSettingsGUI()` :28342

The panel decides whether the toolbar can be customized in its first line, before the panel exists:

```
pp := ((thumbsDisplaying=1 && maxFilesIndex>1 || isImgEditingNow()=1) && !AnyWindowOpen && drawingShapeNow!=1) ? "" : "disabled"
If !(thisBtnHeight := createSettingsGUI(82, A_ThisFunc, 1))
```

`createSettingsGUI()` closes the open panel before it builds the new one, but the test runs before that, so the panel
open at that moment counts against it. The «Customize toolbar» button lives in the Preferences panel, which is open when
its click runs: `AnyWindowOpen` is 14, and the panel always comes up «not customizable», whatever the mode and the list.

Run, on a list of six images:

- **TA.2**, the image view, the Preferences panel open, «Customize toolbar» clicked: the panel reads «Active toolbar
  mode: not customizable.»; both lists, «Add», «Remove» and «Use custom toolbar» are greyed out.
- **TA.3b**, the thumbnails: the same.
- **The controls, TA.1, TA.1b and TA.3**: the panel called with no panel open, as the toolbar menu calls it, and opened
  again by F8, reads «image view» or «thumbnails / list view», and «Use custom toolbar» can be ticked.

The button sits right under «Use customized list of toolbar icons», as the place to define that list, and it never lets
the list be edited. Only the «General» tab works from there, and «Apply» then writes the greyed list (finding 2). The
other ways in are the toolbar menu, Quick search, F8 and a custom key. With the toolbar hidden, no menu holds «Customize
toolbar» (:60609, :73789-73794), and the button is the only way in besides F8.

**Status: fixed in `d21ddf3`.** The test runs after `createSettingsGUI()`, with panel 82 already open, and leaves out the
panel being replaced. The toolbar menu keeps «Customize toolbar» disabled where the panel would open «not customizable»
(decision 1). Since `14a0d94` the test is `isTlbrCustomizable()`, which «Apply» and the toolbar menu call too (decision 9). Runs with the fix: from the Preferences panel
the panel opens «image view» (TA.2) and «thumbnails / list view» (TA.3b), and «Use custom toolbar» can be ticked; at the
welcome screen it is still «not customizable» (TA.4); TF.1 opens it customizable right after the box above the button
was ticked with no list (finding 5).

---

## 2. «Apply» always writes the custom list as shown

`BtnSaveCustomToolbar()` :61971-61987; `CoreGUItoolbar("getCustomList")` :107590-107609; `PanelCustomizeToolbar()` :61782

When the mode has no list of the user's own, the custom list shows the starting list: the buttons of the toolbar built
last (:107593-107597). «Apply» writes the custom list into the mode's INI key every time (:61971-61987):

- whether «Use custom toolbar» is ticked or not: «Apply» reads the list box, not the switch;
- whether the list is greyed out or not: in a «not customizable» panel only the controls are disabled.

So the first «Apply» makes the starting list the user's own, even one made to change the colour or the scale. In a
customizable panel the starting list is the toolbar of the mode shown, as intended (but see finding 3). In a «not
customizable» panel it can be another state's toolbar:

- **The welcome screen.** Run TW.1: no list in either mode; F12, the «Others» tab, «Customize toolbar» (finding 1 makes
  it «not customizable» anyway). The custom list shows the welcome screen's 8 buttons. «Apply», with nothing changed:
  `userImgViewToolbarList` becomes `BTNsettings,BTNswitchThumbs,BTNopen,BTNpasteImg,BTNnewImg,BTNfaves,BTNrecentOpened,BTNhelp`.
  Later, with an image shown and «Use customized toolbar» chosen in the toolbar menu (TW.1b), the toolbar goes from the
  full toolbar's 35 buttons to those 8: «Recents menu» and «Help» are there; undo, the brushes and the flips are not.
- **A hidden toolbar.** `createGUItoolbar()` returns before it builds anything while the toolbar is hidden
  (:108582-108589), so the last toolbar built stays in `tlbrIconzList`. Run TW.2: the full toolbar built in the image
  view, then hidden; the thumbnails entered; the panel opened from the Preferences panel. The custom list shows the
  image view's 35 buttons, and «Apply» writes them as `userThumbsToolbarList`. With the toolbar shown again and the
  custom toolbar chosen in the toolbar menu (TW.2b), the thumbnails get 16 buttons: those of the image view's that
  the thumbnails accept, and none of their own, such as «Sort files list», «Delete file», «Rename file(s)» or «Cycle
  list view modes».
- **A customizable panel, the box not ticked.** Runs TX.2 and TX.3: only the colour changed, then «Apply». The image
  view's 20 buttons of the viewer mode toolbar are written as `userImgViewToolbarList`, and in the thumbnails their 20
  as `userThumbsToolbarList`. That list holds the two buttons of finding 3: once «Use customized toolbar» is chosen in
  the toolbar menu, the thumbnails show 18 (TX.3).

The panel says nowhere that «Apply» writes the list, and nothing shows whether the custom list is the user's own or the
starting list.

The routes to a «not customizable» panel whose starting list comes from another state:

- at the welcome screen: the Preferences panel's button (TW.1), and no other. The toolbar menu disables the item there
  (TA.4, :60617), and a disabled item leaves the menu index (`kMenu()` :72974-72978), so Quick search does not list it
  and a custom key on it does nothing: `testFuncIsInMenus()`, the custom keys' gate (:43942, used at :939), answers
  blank, and the item is neither among the rows for «customize toolbar» nor in the list of an empty query (TR.2; the
  control, TR.1, finds it in the image view). F8 opens the panel again only after that route: once the list is closed,
  F8 says «No previously opened panel» (TX.1);
- with the toolbar hidden: the Preferences panel's button (TW.2), and F8 when this panel was the last one open. No
  menu holds the item then, neither the toolbar menu (:60609) nor «Toolbar options» (:73789-73794), so Quick search
  and a custom key cannot reach it (read).

**Wider than written (run TH at `6ac4b1f`).** F8 brings the same list into a *customizable* panel, since the panel's
test never looks at the toolbar's visibility. The full toolbar built in the image view and hidden, the thumbnails
entered, F8: the panel reads «thumbnails / list view» and its custom list shows the image view's 35 buttons; ticked and
applied, they become `userThumbsToolbarList`, and with the toolbar shown again the thumbnails get 16 buttons. The fix of
finding 1 opens the same case to the Preferences panel's button (TW.2).

**Status: fixed in `36a19b2`.** On decision 2:

- **The starting list.** At each build, `CoreGUItoolbar()` records in `defaultBuiltFor` the mode and the viewer setting
  of a default toolbar built with no panel open, no vector drawing and outside the welcome screen, and blanks it for any
  other toolbar. With no list of the mode's own, the custom list takes the toolbar built last only when that record
  matches the mode and the current viewer setting; otherwise the mode's list of the viewer mode toolbar, `simpleThumbs`
  or `simpleView` (20 buttons), which moved up to the function's `Static` header. A hidden full toolbar thus starts
  from 20 buttons, not from its 35.
- **«Apply»** reads the switch and writes the list only while the panel is customizable and the box is ticked. Edits
  made and then unticked before «Apply» are dropped, and the saved list stays. `36a19b2` read «customizable» from the
  «Use custom toolbar» box being enabled, but AutoHotkey disables the controls of a tab not shown: pressed from the
  «General» tab, «Apply» dropped a ticked box and an edited list (TT, on `0e4b3ea`'s text). Since `14a0d94`, «Apply» tests
  the state itself, through `isTlbrCustomizable()`.

Runs with the fix: TH, the custom list shows the thumbnails' 20 buttons, and ticked and applied they all stay on the
toolbar; TW.1, at the welcome screen the greyed list shows the image view's 20 buttons, and «Apply» writes nothing;
TW.2, the hidden toolbar's case, now customizable, starts from the thumbnails' 20 and, unticked, writes nothing; TX.2
and TX.3, an «Apply» after a colour change only writes no list; TF.4, «Apply» in a «not customizable» panel with the
switch on leaves the switch and both lists as they were; TT, «Apply» from «General» writes the ticked switch and the
edited list.

A limit: a click on a toolbar box of the Preferences panel rebuilds the toolbar with that panel open (its second button
turns into «go back»), which blanks the record, and the panel then opened by the «Customize toolbar» button starts from
the 20 buttons while the toolbar shows 35 (TP.2). From an untouched Preferences panel it starts from the 35 (TP.1).

---

## 3. In the thumbnails, three buttons of the default toolbars vanish from a custom toolbar

The mode flags: `BTNcolorsSwatch` :107491, `BTNselectShape` :107510, `BTNsearch` :107515. The default thumbnail toolbars:
`simpleThumbs` :107739, the full toolbar :107836, :107858, :107926. The mode filters: the available list :107626, the
custom toolbar :107732; «getCustomList» has none (:107603).

Three buttons have a blank mode flag, «the image view only»:

- «Search» (`BTNsearch`);
- «Create or cycle selection area modes» (`BTNselectShape`);
- «Primary / secondary colours» (`BTNcolorsSwatch`).

Yet the default thumbnail toolbars use them: the viewer mode toolbar the first two, the full toolbar all three. And each
has its own action in the thumbnails (run TS, which lists the functions a click would run without running them):
«Search» opens `PanelSearchIndex()` (right-click: `PanelSearchAndReplaceIndex()`), the select button selects the focused
file (`markThisFileNow()`; right-click: the files selection menu), and the swatch toggles the private mode
(`TogglePrivateMode()`).

In the thumbnails, the custom toolbar drops a button whose flag excludes them (:107732), and the available list leaves it
out (:107626); the custom list does not filter (:107603). So:

- **TB.1**, the thumbnails, the viewer mode toolbar, no list: the custom list shows the 20 buttons, «Search» and the
  select button among them. «Use custom toolbar» ticked, «Apply»: the INI holds the 20, the toolbar shows 18. Gone:
  `BTNselectShape`, `BTNsearch`.
- **TB.2**, the full toolbar: 35 in the custom list and in the INI, 32 on the toolbar. Gone: `BTNselectShape`,
  `BTNsearch`, `BTNcolorsSwatch`.
- **TA.3**: the thumbnails' available list has 50 buttons, none of the three. They cannot be added back, and the custom
  list goes on showing them at each opening.
- **The controls, TB.3 and TB.4**: in the image view the custom toolbar keeps all 20 buttons, and all 35.

Two of the three have a stand-in among the buttons the thumbnails are offered: «Select / deselect file»
(`BTNselectFileu`, the same left click; its right-click drops the selection) and «Toggle private mode» (`BTNprivatModa`).
«Search» has none: no button offered in the thumbnails opens `PanelSearchIndex()` (TS).

TS found no other offered button that runs nothing in its mode: in the image view, «Capture alpha mask», «View alpha
mask» and «Cut image selection or file(s)» need a selection, and run with one; in the thumbnails, «Invert image or file
selection» needs selected files.

**Status: fixed in `d2aaa65`.** The three records carry the mode flag 1 (decision 3): the thumbnails offer them, and a
custom thumbnails toolbar keeps them. Runs with the fix: TB.1 and TB.2 keep all 20 and all 35 buttons in the
thumbnails, TB.3 and TB.4 all of theirs in the image view; the thumbnails' available list has 53 buttons, the three
among them (TA.3, TF.3). As decision 3 said, that list now also offers the select button beside «Select / deselect
file» and the swatch beside «Toggle private mode».

---

## 4. One switch for both modes; «Apply» turns it off without a word

`BtnSaveCustomToolbar()` :61989-61990; compare `toggleCustomaToolbara()` :75492-75498

«Apply» turns the custom toolbar off when the list it writes has fewer than two buttons:

```
If !InStr(listu, ",")
   userCustomizedToolbar := 0
```

- **TD.7**: a custom image view toolbar of two buttons; one removed, «Use custom toolbar» left ticked, «Apply»: the
  switch is off, the full toolbar of 35 buttons is back, and no message is shown. In that case the toolbar menu's «Use
  customized toolbar» says «WARNING: No custom toolbar was defined.» (:75496).
- **TD.8**: lists in both modes, three buttons for the image view and two for the thumbnails. In the thumbnails both
  removed, «Apply»: the switch is off, and back in the image view (TD.8b) its custom toolbar of three is gone too,
  replaced by the full toolbar of 35. Its list is still in the INI.

The switch is one for two lists, so a list emptied in one mode stops the custom toolbar of the other. The toolbar menu's
«Use customized toolbar» likewise tests only the list of the mode shown (:75492-75498, read).

**Status: fixed in `5793306`.** One switch still serves both modes (decision 4). «Apply» turns it off only when neither
mode's list has two buttons or more, and then says «WARNING: No custom toolbar was defined.»; the toolbar menu's «Use
customized toolbar» refuses only in that case. When the switch is on and the mode shown has no list of its own, both
add «No custom list for the thumbnails: the default toolbar remains.» (or «for the image view»; decision 9). The test
is the new `isTlbrListDefined()`. Runs with the fix: TD.7, the image view's list cut to one button with no list for
the thumbnails, turns the switch off with the warning; TD.8, the thumbnails' list emptied, keeps the switch on with the
notice, and the image view keeps its custom toolbar of three (TD.8b); TF.2, «Use customized toolbar» in the thumbnails
with only the image view's list turns the switch on with the notice, and the thumbnails keep their default 20 buttons.

---

## 5. «Use customized list of toolbar icons» in the Preferences panel saves «on» with no list

The box :59833; `toggleCustomaToolbara()` :75486-75504; `updateUIsettings()` :60358-60363; `BtnSavePreferencesClose()`
:60396, :60418; the toolbar menu :60579-60583

Run TE.1: no list in either mode, the viewer mode toolbar. In the Preferences panel the box is ticked, then «Close» is
pressed. Afterwards the INI holds `userCustomizedToolbar=1` with both lists empty. The toolbar stays the viewer mode
toolbar of 20 buttons, since a custom toolbar needs two buttons or more, but the toolbar menu changes:

- «Use customized toolbar» is checked, for a custom toolbar that is not shown;
- «Viewer mode toolbar» is gone, since the menu offers it only while the switch is off (:60579). To change the viewer
  mode from the toolbar menu, the user must first untick «Use customized toolbar».

Read: the box's handler, `toggleCustomaToolbara()`, finds no list and sets the switch to 0 (:75494-75498), but under the
Preferences panel it returns before its warning (:75503-75504) and leaves the box ticked. On «Close»,
`updateUIsettings()` submits every control of the panel (:60363), so the switch takes the box's 1, and :60418 writes it.

**Status: fixed in `0e4b3ea`.** Ticked with no list in either mode, the box unticks itself and shows the warning, so
«Close» and the «Customize toolbar» button below it save the switch off. «Viewer mode toolbar» in the toolbar menu and
«Image editor toolbar» in the image menu are hidden only while the mode shown gets its custom toolbar: the switch on and
that mode's list of two buttons or more (decision 5). Runs with the fix: TE.1, the box unticks itself with the warning,
«Close» writes 0, and the toolbar menu keeps «Viewer mode toolbar»; TF.1, the same through the «Customize toolbar»
button, which then opens the panel with its box unticked; TF.2 and TF.2b, with only the image view's list and the switch
on, the thumbnails show both items and the image view neither.

---

## 6. «Dark mode UI» and «Large UI fonts» discard the edits not applied

`invokePrefsPanelsContextMenu()` :27667; `ToggleDarkModus()` :75173-75182; `ToggleLargeUIfonts()` :75113-75122;
`CloseWindow()` :100893-100894

The panel's right-click menu offers «Dark mode UI» and «Large UI fonts». Each one closes the panel and opens it again
(`BtnCloseWindow()`, then `openPreviousPanel("forced")`). The close reads the toolbar settings back from the INI
(:100893-100894), and the new panel builds its custom list from the INI.

Run TX.4.1 (dark mode) and TX.4.2 (large fonts): a custom list of three buttons, «Zoom in» added and the colour set to
505050, neither applied. After the toggle the panel is open again and customizable, but the custom list has its three
buttons and the colour is 212121 again. The files filter panel keeps its typed fields through the same two toggles
(`PanelEnableFilesFilter("rebuild")`, :75117, :75177).

---

## Small things

✅ marks a fixed one.

a. ✅ **Two pairs of the toolbar menu share an Alt letter** (run TA.1 for the labels; read for the effect): «&Viewer mode
   toolbar» and «&Vertical toolbar» (V, :60581, :60595), «Customi&ze toolbar» and «Use customi&zed toolbar» (Z, :60611,
   :60614). Each pair is in the menu at once: V while the custom toolbar is off, Z whenever the toolbar is customizable.
   In a Windows menu, a letter two items share only moves the highlight between them, and Enter must run the item.
   Windows check owed. **Fixed in `31440a6`** (decision 7): «Vert&ical toolbar» (I) and «&Use customized toolbar» (U).
   The menu's letters are now V, I, T, W, R, Z, U, E and M, none twice (TA.1, TA.3).

b. ✅ **The colour button also writes the colour to the registry** (run TG.1, TG.2): `InvokeStandardDialogColorPicker()`
   stores every colour but the window's with `RegAction()` (:60495-60498), and the pipette does the same
   (:50475-50478), here as `PanelOptions\ToolbarBgrColor`. The toolbar's colour lives in the INI (`readSettingsToolbar()`
   :108557), and nothing reads the registry value. After «Cancel» the registry keeps the colour cancelled (FF0000 in
   TG.1). **Fixed in `60ecd7f`** (decision 10): the colour button and the pipette skip the registry for the three
   colours kept in the INI, the toolbar's and the two OSD colours (seen in passing A). TG.1, TG.2: the registry stays
   empty through the pick, «Cancel» and «Apply», and the INI gets the applied colour. Values written before stay, unread.

c. **The scale slider's default is 1.15** (run TG.3): a double-click on «Icon scale», Delete or Backspace sets 1.15
   («1.15f», :61814). The script's default is 1 (:319), and the toolbar menu offers «1.00x». **Kept** on Marius's
   answer to decision 8: the reset stays 1.15.

d. ✅ **A button added after the last one is not selected** (run TD.1): «Add» marks the new item for selection with a
   double bar, and `Trim(…, "|")` cuts it when the item is last (:62012). The custom list is left with no selection;
   «Remove» then removes nothing and only selects the last button (:62026-62031, read). **Fixed in `d78510b`**: «Add»
   inserts the button after the selected one, or at the end, with `LB_INSERTSTRING`, and selects it (TD.1, TD.6b).

e. ✅ **Removing the first button selects the last one** (run TD.4); otherwise the button before the removed one is
   selected (TD.5.1-TD.5.3). **Fixed in `d78510b`** (decision 10): after «Remove» the button now in the removed one's
   place is selected, or the new last one (TD.4, TD.5.1-TD.5.3, and TK.2 for the double-click).

f. ✅ **Removing the last button leaves a blank row** (run TD.5.4): the list is set to «|||» (:62026-62031), which leaves
   one empty item. The blank row stays first, and selected, when a button is added (TD.6), and goes at the next «Add»
   (TD.6b). «Apply» skips it (TD.6c). **Fixed in `d78510b`**: «Remove» deletes the item with `LB_DELETESTRING`, so an
   emptied list has no row (TD.5.4), and «Add» then gives a list of one (TD.6).

g. ✅ **«Vertical toolbar» unticked while «Two-column vertical» stays ticked is undone without a word** (run TK.5): «Apply»
   makes a two-column toolbar vertical (:61967-61968), on purpose since 2026-07-30. The two boxes do not follow each
   other, though: both are ticked by default, and unticking «Vertical toolbar» alone changes nothing. The toolbar menu's
   «Vertical toolbar» turns two columns off as well (`ToggleToolBarValign()` :109405-109410). **Fixed in `085f006`**
   (decision 10): «Two-column vertical» is greyed out while «Vertical toolbar» is unticked, and «Apply» counts it as
   off, so the toolbar turns horizontal (TM.2, TK.5); a panel opened with a horizontal toolbar shows it greyed (TM.3).
   `readSettingsToolbar()` still turns a two-column INI vertical.

h. **«not customizable» gives no reason** (run TA.2-TA.4): the line names neither the welcome screen, a list of one file,
   an open panel nor vector drawing. **Left** on Marius's choice (decision 10). Since finding 1's fix an open panel is
   no longer a reason.

i. ✅ **Two dead assignments** in `PanelCustomizeToolbar()` (read): `thisW := 200` (:61773), overwritten at :61817 before
   any use, and `EditWid` (:61770, :61774), never used. **Fixed in `a6ca864`**.

---

## Seen in passing

✅ marks a fixed one.

- ✅ **A. The OSD colours of the Preferences panel get registry copies too** (read): its colour buttons and pipettes for
  «OSD text colour» and «OSD background colour» (:59757-59763) run the same `RegAction()` as small thing b, while the
  two colours are kept in the INI (`WriteSettingsUI()` :60385, :60388; read back at :39850, :39853). Run H-TM.1 at
  `5274146`: «OSD text colour» picked, then «Close», leaves 123456 in the registry and the INI. **Fixed in `60ecd7f`**,
  with small thing b: only the INI holds it (TM.1).

---

## Checked and found correct

- **«Cancel» and Escape** put the colour, the scale and the two option boxes back to their INI values (TG.1, TG.3, TK.4,
  TX.5) (run). The title bar's «X» runs the same `CloseWindow()` as Escape (`SettingsGUIAGuiClose` :4380-4384, read).
- **«Apply»** writes the colour, the scale and the five boxes: to the INI, and the tooltips to the registry, where they
  are kept (TG.2, TR.3, TX.5b, TK.5) (run). In TR.3 the scale 5.0 gives buttons of 173 pixels, against 35 at 1.0.
  «Invert icon colours» takes effect: the icon cache is keyed by it (:105842), and «Apply» builds the toolbar again
  (:61995) (read).
- **«Attached to the main window»**: «Apply» pins a detached toolbar, moved away, to the window's client area, and the
  viewport gives it its room (TG.4) (run).
- **The lists**: «Add» inserts after the selected button (TD.1, TD.2) and refuses a button already listed (TD.3); a
  double-click adds or removes (TK.1, TK.2); «Remove» takes the selected button out (TD.4-TD.5.3); Enter applies (TK.3);
  a list of two buttons gives a toolbar of exactly those two (TD.6c) (run).
- **The toolbar menu's route and F8** open the panel customizable in the image view and in the thumbnails (TA.1, TA.1b,
  TA.3). At the welcome screen the toolbar menu disables «Customize toolbar» (TA.4), and Quick search and custom keys
  leave it out with it (TR.2) (run).
- **The rebuilds of finding 6** come back customizable (TX.4) (run).
- **The image view's starting list** keeps all its buttons on the custom toolbar, in both toolbars (TB.3, TB.4) (run).
- **Every offered button** has an action in its mode, but for the four of finding 3's last paragraph, which need a
  selection or selected files (TS) (run: the actions listed, not run).

---

## Decisions to make before fixing

1. Finding 1: should the panel leave the panel being replaced out of its test, since `createSettingsGUI()` closes it
   anyway (for instance by testing after `createSettingsGUI()`, with `AnyWindowOpen=82` accepted)? And should the
   toolbar menu keep «Customize toolbar» disabled where the panel would open «not customizable», given that its
   «General» tab still works there? **Answered** in `d21ddf3`: yes, the test after `createSettingsGUI()`; the menu item
   stays disabled there.
2. Finding 2: with no list of the user's own, what should the custom list start from: the default toolbar of the mode,
   built for that mode whatever is shown, or nothing? Should «Apply» write the list only once it was edited, or only
   while «Use custom toolbar» is ticked? Should a «not customizable» panel write it at all? **Answered** in `36a19b2`: the
   toolbar built last when it was that mode's default with no panel open, otherwise the mode's list of the viewer mode
   toolbar; «Apply» writes the list only while the panel is customizable and the box ticked, so a «not customizable»
   panel writes neither the list nor the switch.
3. Finding 3: should `BTNsearch`, `BTNselectShape` and `BTNcolorsSwatch` take the flag 1 (both modes), or leave the
   default thumbnail toolbars? Should the custom list mark, or leave out, a button the mode cannot show? **Answered** in
   `d2aaa65`: the flag 1 for all three.
4. Finding 4: one switch per mode, or one switch with a message when «Apply» turns it off? Should «Apply» and the toolbar
   menu look at the lists of both modes? **Answered** in `5793306`: one switch, which «Apply» turns off, and the toolbar
   menu refuses, only when neither mode's list has two buttons or more, with a message.
5. Finding 5: should the Preferences panel's box untick itself, and say why, when there is no list? Or should the
   Preferences panel save the switch as the handler leaves it rather than the box? **Answered** in `0e4b3ea`: the box
   unticks itself and says why; «Viewer mode toolbar» and «Image editor toolbar» follow the toolbar shown.
6. Finding 6: should the panel keep its edits through the two toggles, as the files filter panel does?
7. Small thing a: which letters for «Vertical toolbar» and «Use customized toolbar»? **Answered** in `31440a6`:
   «Vert&ical toolbar» and «&Use customized toolbar».
8. Small thing c: should the slider's default be the script's, 1? **Answered** on 2026-12-02: no, 1.15 stays.
9. Asked on 2026-12-02 with the fixes: a helper for the test «the list has two buttons or more», used at five sites, and
   one for the «customizable» test, used at two? **Answered** in `5793306`: a helper for the first, `isTlbrListDefined()`;
   the second stayed inline, then, asked again once «Apply» needed it too, became `isTlbrCustomizable()` in `14a0d94`. And a line when the switch is on but the mode shown has no list of its own? **Answered** in
   `5793306`: yes.
10. Asked on 2026-12-02 with the small things. b: skip the registry for the toolbar's colour and the two OSD colours
    (seen in passing A), the test written at both sites? **Answered** in `60ecd7f`: yes. e: which button after
    «Remove»? **Answered** in `d78510b`: the one now in the removed one's place. g: the two boxes follow each other,
    «Two-column vertical» greyed, or a message? **Answered** in `085f006`: greyed. h: a reason in brackets or as its own
    sentence? **Answered**: neither, h stays.

---

## How this was checked

Kit: `.claude/scratch/customize-toolbar-2026-12-01/`. The real application under headless Wine (the private Wine of the
FreeImage fork), on the stock AutoHotkey 1.1.37.02; the source is `quick-picto-viewer.ahk` at `be4fcb5` (sha256
`ee554a558f4bdcee…`).

- `run.sh <tag> <test function> [source]` copies the source into `app/` (a copy of `../custom-keys-panels-2026-11-30/app`),
  appends `app/test-wrappers-sc.ahk` and `tests-tb.ahk`, applies `app/patch.py`, `app/patch-ff.py` and `patch-tb.py`,
  restores the INIs from `ini-snap/` (custom keys off), and writes `results/<tag>.txt`.
- `patch-tb.py`: while `tbStub=1`, the colour dialog is not shown and answers `tbColorAnswer`.
- Each batch starts on a list of six images, the first one shown, with no list in either mode, the switch off and the
  other toolbar settings at the script's defaults, but for the viewer mode toolbar, which each batch turns on or off.

The batches, in `tests-tb.ahk`:

- **TA**: the ways in and the mode line: the panel called directly (as the toolbar menu calls it), F8, the Preferences
  panel's button; in the image view, the thumbnails and at the welcome screen; the toolbar menu built and read.
- **TB**: «Use custom toolbar» ticked and «Apply» with the list as shown, in the thumbnails and in the image view, each
  with the viewer mode toolbar and with the full toolbar; the toolbar's buttons before and after.
- **TW**: «Apply» in a «not customizable» panel, at the welcome screen and with the toolbar hidden; then the custom
  toolbar chosen in the toolbar menu.
- **TG**: the colour button, then «Cancel»; then «Apply»; the slider's End and Delete keys; «Attached to the main window»
  for a detached toolbar moved away.
- **TD**: «Add» after the last and after the first button, a button already listed, «Remove» down to an empty list and
  «Add» into it; «Apply» with one button; a list emptied in the thumbnails.
- **TE**: the Preferences panel's «Use customized list of toolbar icons» ticked with no list, then «Close».
- **TK**: double-clicks in both lists, Enter, Escape after a slider change, «Vertical toolbar» unticked with two columns
  on.
- **TX**: F8 at the welcome screen; «Apply» after a colour change only, in both modes, then the custom toolbar chosen in
  the toolbar menu; «Dark mode UI» and «Large UI fonts» with edits not applied; the two option boxes with «Cancel», then
  «Apply».
- **TR**: the custom keys' gate (`testFuncIsInMenus()`) and Quick search's rows for «Customize toolbar», in the image
  view and at the welcome screen; «Apply» with the scale moved to 5.0 and «Two-column vertical» unticked.
- **TS**: for each button of the available list, in the image view, in the image view with a selection and in the
  thumbnails, the functions a left and a right click would run (`processToolbarFunctions()`), listed and not run; and
  the three buttons of finding 3 in the thumbnails.

**The fixes of 2026-12-02.** `run.sh` also appends `tests-fix.ahk`, and `loadcheck.sh <source>` loads a text on the
stock AutoHotkey 1.1.37.02, with `/iLib`, then in full. The tags of that day carry a prefix: **H-** for the runs at
`6ac4b1f`, before the fixes (H-TA, H-TW, H-TB, H-TD, H-TE, H-TX, H-TH); **F5-** for the runs of `0e4b3ea`'s text
(sha256 `f6632406c3b769e4…`), where TT found the «General» tab defect; **F-** for the runs of the final text, `14a0d94`'s
(sha256 `f616313f0cc9ebcd…`), all fourteen batches. `66fcc7d`, the fixes' base, differs from `6ac4b1f` only in the
find-duplicates code. `commits/stage.py` builds the five commits' texts from `66fcc7d`'s; each loads on its own. The
batches added, in `tests-fix.ahk`:

- **TH**: the full toolbar built in the image view and hidden, the thumbnails entered, F8; «Use custom toolbar» ticked
  and «Apply»; the toolbar shown again.
- **TF**: the Preferences panel's box ticked with no list, then its «Customize toolbar» button; only the image view's
  list, «Use customized toolbar» in the thumbnails, the toolbar menu and the image menu read in both modes; the
  thumbnails' available list; «Apply» at the welcome screen with the switch on.
- **TT**: «Use custom toolbar» ticked and a button added, then the «General» tab selected (`GuiControl, Choose` with
  its g-label) and «Apply»; the box unticked, then the same.
- **TP**: the full toolbar shown, the panel from an untouched Preferences panel, then after its «Image viewer toolbar
  (simplified mode)» box was ticked and unticked.

**The small things, 2026-12-02.** Runs **S-** of `a6ca864`'s text (sha256 `cb199ad0c3026734…`), all fifteen batches,
and **H-TM** at `5274146`, before the fixes; `5274146`'s script is `14a0d94`'s. `small/stage.py` builds the five
commits' texts from `5274146`'s; each loads on its own. Against the F- runs, the S- runs differ only by the new menu
labels, the registry copies gone, the selections of «Add» and «Remove», and the horizontal toolbar of TK.5. The batch
added, in `tests-fix.ahk`:

- **TM**: the Preferences panel's «OSD text colour» picked, then «Close»; on the «General» tab, «Vertical toolbar»
  unticked, ticked and unticked again, then «Apply»; the panel opened again.

What the kit stood in for: buttons were pressed by a `WM_COMMAND` posted to the panel (BN_CLICKED, or LBN_DBLCLK for the
double-clicks); list selections were set with `GuiControl, Choose` and `ChooseString`; boxes with BM_SETCHECK, then
BN_CLICKED; Enter and Escape were posted to the custom list as key messages; the colour dialog was stubbed; the slider's
keys went to `GuiSlidersResponder()` directly; the Preferences panel, the welcome screen, F8, the toolbar menu's «Use
customized toolbar» and the two toggles of finding 6 were reached by calling their functions; the toolbar menu was built
by `invokeTlbrContextMenu("extern")` and read with `GetMenuString()`, never shown.

Not run: Windows; the pipette, whose loop follows the real mouse; the colour button's Shift, Alt and right-click paths;
the title bar's «X»; a custom key pressed (only its gate was asked, TR); the Alt letters in a menu shown; the layouts
in dark mode and with large fonts.

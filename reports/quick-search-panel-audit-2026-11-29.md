# «Quick search» panel audit, 2026-11-29

Scope: `PanelQuickSearchMenuOptions()` (:42700) and the window it builds, with everything its buttons,
menus and keys run. The window has a search field, a hidden default button «Execute», the «X» button that
clears the field, the results list, the «>» button and a status line. It searches the menus, and with a
typed path it lists folders: that second use is the omnibox. The audit covers:

- the controls' handlers: `UIeditQuickMenuSearchTrigger()` :42695, `BTNquickSearchHidden()` :43002,
  `BtnClearQuickSearchEdit()` :42779, `LVquickSearchMenusResponder()` :42788, `BTNinvokeQuickSearchMenu()`
  :26890, `updateUistatusLineQuickSearch()` :43061;
- the list and the index behind it: `uiPopulateQuickMenuSearch()` :43464, `buildQuickSearchMenus()` :43420,
  `kMenu()` :72122, `fuzzybit()` :43809;
- what a row runs: `GoQuickSearchAction()` :43118, the omnibox rows and the index jump inside it;
- the two menus: `QuickMenuSearchGUIAGuiContextMenu()` :26858, `invokePrefsPanelsContextMenu()` :27337,
  `createOmniBoxFoldersContextMenu()` :27290;
- the keys: the window's branch of `KeyboardResponder()` :739 and :776-826, `decideBlockKbdKeys()` :637,
  `changeOptionQuickSearch()` :43094, the list's key events, Escape and the title bar's «X»;
- the shortcut window opened by F2 or «Customize keyboard shortcut»: `PanelDefineKbdShortcut()` :26454 and
  its four buttons, and the custom keys overview (panel 83), whose double-click opens it through Quick search;
- the routes that open the window: `;` (:1040-1042), Shift+`;` (`invokeOmniBoxCurrentFile()` :32137), the
  folders tree (`fromFolderTreeToOmniBox()` :32142), the menus, the toolbar, the collapsed panel's widget
  (:26444), the Help panel's «Search» and the overview's «Customize».

The drags of omnibox rows and the omnibox's folder actions were audited with the folders tree
(folders-tree-panel-audit-2026-11-18.md) and are not repeated here.

Line numbers are `quick-picto-viewer.ahk` on `development` at `a8ade0d`. The audit changed no code.

Ten findings and a list of small things. Each one says how it was checked: **run** means the real
application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means it follows from
the code and was not run. Nothing was run on Windows. Each run carries a tag such as C2 or F1: the letter
names its batch (listed under «How this was checked»), and the tag marks its lines in the kit's logs.

**Status, 2026-11-30.** Marius's `b71d39c` («bug fixes») changed the code of findings 2, 4, 5 and 10, which
were run again at `b71d39c` (batches RF, RA5, RB and RI). It answers decisions 2 and 10, and 4 and 5 in part.

- Finding 2 is fixed in `b71d39c`, by Marius.
- Finding 4 is fixed in `8046598`. `b71d39c` gave the item a function of its own, but it passed «ouside», so
  the menus applied the effects inside the selection too.
- Finding 5 is fixed in `b71d39c`, by Marius. Small things t and u came with it, and are fixed in `d4689fa`,
  with his choices.
- Finding 10 is fixed in `b71d39c`, by Marius, except for a bar inside a word.

`b71d39c` did not change the code of the other findings and small things, which stand as written. The notes
added on 2026-11-30 cite lines at `b71d39c`, except the «Fixed in» notes of section 4 and of small things t and
u, which cite lines at `d4689fa`; the other line numbers stay those of `a8ade0d`.

**Later on 2026-11-30**, findings 1, 3, 6 and 9 were run again at `212e302` (batches G, C and J, and the new K6
and J3), and all four held. They are fixed with Marius's choices, over his `d6d9811`:

- Finding 1 in `fc4ebd6`: under a regular panel, a row runs only where the default key of its function would run it.
  A «>name» query still runs any function there (G5, decision 12).
- Finding 3 in `816cd3a`: Enter rebuilds a list that does not show the typed text, then runs its row; it still waits
  after a list event. In folder mode, since `f5e0378` (decision 13), Enter only shows a folder list it has not shown
  yet, and waits 350 ms after a rebuild.
- Finding 6 in `cb7029f`: `moveMarkedEntryNow()` takes the focused entry when it gets no index.
- Finding 9 in `4b8c1b9`: a key pressed in a QPV message box leaves Quick search open.

Their «Fixed in» notes cite lines at `816cd3a`.

**Later still on 2026-11-30**, finding 8 was run again at `5ceb8ee` (batches E and E7, and the new E8) and held. It
is fixed in `cb839b9`, over Marius's `d356f6c`, with the recommendations he accepted (decision 8): the overview's
double-click opens the shortcut window on its own key and context, and the window returns to the overview. Small
thing g is fixed with it. Testing the fix found «Seen in passing» C, an older fault of «Apply» that deletes an
unrelated custom key (decision 14). The notes added for them cite lines at `cb839b9`.

**Then**, on Marius's «fix decision 14 too, if valid», «Seen in passing» C was run again at `0727811` (E9 and the new
E14) and held. It is fixed in `9dc6587`. E14 found «Seen in passing» D, the same fault in the other branch of «Apply»
(decision 15). The notes added for them cite lines at `9dc6587`. On his «fix decision 15 too», D was run again at
`283e849` (E14.4 and the new E15) and held. It is fixed in `a75829e`, and its note cites lines at `a75829e`.

## Terms

- **The panel**, or **Quick search**: the window `QuickMenuSearchGUIA`. It is not a regular panel:
  `AnyWindowOpen` does not change when it opens, and closing it only hides it (`closeQuickSearch()` :43267).
- **Menu mode** and **folder mode**: the list shows menu items, or, for a typed path, folders and the rows
  «Open folder», «Import folder into list» and the like (`omniBoxMode=1`).
- **The index**: the menu items Quick search can list. `buildQuickSearchMenus()` builds the menus without
  showing them (`mustPreventMenus=1`), and `kMenu()` records each item with its label, its function and its
  options. Each change in the field rebuilds the index and the list.
- **A row** runs through `GoQuickSearchAction()`. A menu item's row hides the panel, unless the item is one
  of those marked to keep it open, and calls the item's function by name with no argument: `%funcu%()`
  (:43257). The omnibox's rows and the index jump are handled in the same function (:43140-43247).
- **Regular panel**: a settings panel made by `createSettingsGUI()`, with `AnyWindowOpen` set. While one is
  open and no image is edited live, the main window refuses its shortcuts, its custom keys and its menus.
- **Edited image**: an image with unsaved edits. In the runs it is simulated by its state (an edited bitmap,
  five undo levels, «modified»), as in the earlier kits.
- **Save question**: `askAboutFileSave()`'s box «The currently modified image is about to be discarded…
  Would you like to save the current image?» with «Save», «Discard», «Cancel».
- **Rebuild stamp**: `zeitSillyPrevent`, the time of the last list rebuild or list event. `GoQuickSearchAction()`
  does nothing within 350 ms of it; since `816cd3a`, for Enter, only when a list event made it (finding 3).
- **Source pick**: the cloner brush's «Set source», the texture source or the symmetry axis, waiting for a
  click in the image (`mustCaptureCloneBrush=1`).

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | Under an open panel, Quick search runs what the main window refuses: «Select all» under the delete panel, which then deletes 20 files while it shows 9 | high | run | **fixed** for menu rows, `fc4ebd6`; a «>» query still runs any function (decision 12) |
| 2 | «@N» and «Import image into list» discard an edited image without the save question | high | run | **fixed**, `b71d39c`, by Marius |
| 3 | Enter right after typing runs the previous list's top row, or nothing | medium | run | **fixed**, `816cd3a`; it still waits after a list event, as Marius chose; folder mode in `f5e0378` (decision 13) |
| 4 | «… outside the selection» applies the colour effects inside the selection | medium | run | **fixed**, `8046598` |
| 5 | A query that begins with «.», «:» or «\|» cannot run its results; «.\o» raises an AutoHotkey error | medium | run | **fixed**, `b71d39c`, by Marius; small things t and u, new with it, fixed in `d4689fa` |
| 6 | «Mark entry to reorder» and «Move marked entry to focused index» do nothing | low | run | **fixed**, `cb7029f` |
| 7 | Opening Quick search during a source pick abandons the pick | low | run | open |
| 8 | The custom keys overview's double-click opens nothing for a «Menu…» function, and edits the current context instead of the one shown | low | run | **fixed**, `cb839b9`; «Disable» is greyed out in the window the overview opens |
| 9 | A key pressed in the panel's own help box hides the panel | low | run | **fixed**, `4b8c1b9` |
| 10 | The search words are read as regular expressions: «..» lists every item | low | run | **fixed**, `b71d39c`, by Marius, except for a bar inside a word |

---

## 1. Under an open panel, Quick search runs what the main window refuses

`HKifs()` :541-557, `KeyboardResponder()` :941-944, `showThisMenu()` :72332-72338; `processDefaultKbdCombos()`
:1040-1042, `buildQuickSearchMenus()` :43423, `BuildMainMenu()` :71880, `GoQuickSearchAction()` :43248-43257;
the delete panel: `PanelMultiFileDelete()` :40477, `BTNmultiDel()` :40544, :40550

While a regular panel is open, the main window refuses its shortcuts (`HKifs()` answers 0), its custom keys
and its menus. Quick search drops only its folder mode and the index jump then (:43492, :43495); the menu
items it keeps:

- its key `;` has no `HKifs()` test, so it opens beside any panel (:1040-1042);
- its index is the full main menu: `BuildMainMenu("forced")`, where «forced» skips the panel test (:71880);
- `GoQuickSearchAction()` calls the row's function without looking at the open panel.

Most handlers do not test for a panel themselves, as the main window's guards stand in front of them.
`selectAllFiles()` (:85092) is one. The delete panel (16, «Delete files») writes «Selected entries: N.» when
it opens (:40477), and «Proceed» takes the selection again when clicked (:40544). Up to 50 files, or 95 to the
recycle bin, it asks nothing more (:40550).

Run, in the thumbnails with 20 files and 9 selected:

- **G1, the control**: the panel shows «Selected entries: 9.»; «Proceed» says «9 out of 9 selected files
  deleted», and 9 files are in the recycle bin.
- **G2**: the same start. Ctrl+A in the main window does nothing: 9 selected. Quick search, «select all»: the
  top row is «Select all» (Ctrl+A, `selectAllFiles()`). Run under the panel, it selects 20 files, and the
  panel still shows «Selected entries: 9.». «Proceed»: «20 out of 20 selected files deleted»; the folder is
  empty, and the 20 files are in the recycle bin.

Under that panel, Quick search's empty query lists 250 items (G2), and any state a panel relies on can be
changed under it the same way. Two earlier reports met this route in passing: «Found while checking» 4 of
structured-copy-move-audit-2026-11-10.md (the selection dropped under panel 77), and
structured-copy-move-panel-audit-2026-11-14.md (Quick search «can drop the selection under the open panel»).
Two others list «Quick search actions fired while the panel is open» as not run
(files-filter-panel-audit-2026-11-20.md, multi-rename-panel-audit-2026-11-24.md).

Run again at `212e302` (G2): the same, «Proceed» deleting the 20 files. Batch G3 probed the rows of the empty query
as decision 55 of folders-tree-panel-audit-2026-11-18.md probes a custom key, with the default key of each row's
function. Under the delete panel, the default keys of 7 of the 221 rows run their own function there: «Increase
viewport text size», «Decrease viewport text size», «Open omnibox to file location», «Show menu bar», «Show
toolbar», «Search menu options» and «Restart» (G3.1). With no panel, 95 of the 118 rows that have a default key
pass (G3.0).

**Fixed in `fc4ebd6`**, as Marius chose, by decision 55's rule: under a regular panel, a menu row runs only when the
default key of its function would run that very function there (`GoQuickSearchAction()` :43165-43178). The default
key is the one the custom keys file keeps for the function, else the one in the menu item's label; a disabled key
counts as none. The probe is `processDefaultKbdCombos()`'s simulacrum, as for custom keys (:43171). Any other row
shows «WARNING: This option cannot be used while a panel is open», with its label, and Quick search stays open
(:43176). The live image editing panels are not affected. Run with the fix:

- G2: «Select all» shows the warning, 9 files stay selected, and «Proceed» deletes the 9 the panel shows;
- G4, under the delete panel: «Increase viewport text size» and «Decrease viewport text size» run; «Select
  already seen images», which has no default key, and «Select all» show the warning (at `212e302` all four ran,
  and «Proceed» deleted 20 files);
- RA5, under the live viewport colours panel: «... outside the selection» runs as before;
- G5: the rule does not reach the code queries of finding 5, which `BTNquickSearchHidden()` runs before
  `GoQuickSearchAction()`. Under the delete panel, «>selectAllFiles» selected all 20 files, and «Proceed» deleted
  the 20. Decision 12.

Lines at `816cd3a`.

---

## 2. «@N» and «Import image into list» discard an edited image without the save question

`GoQuickSearchAction()` :43146-43149 (`!IndexJump`), :43223-43235 (`!OmniImportImage`);
`ResizeImageGDIwin()` :76619-76622

Another image shown ends the editing with no question: `ResizeImageGDIwin()` calls `terminateIMGediting()`
when the path changes (:76619-76622). The routes around these two rows ask first: «Jump to»
(`PanelJump2index()` :60277), Insert (`addNewFile2list()` :66271), and in the omnibox «Open image» (through
`MenuOpenLastImg()` :66155), «Open folder» (`OpenFolders()` :65448) and the folder imports
(`addNewFolder2list()`). Two rows of Quick search do not:

- **`@N` or `#N`, then Enter** (the help text: «jump to a given index in the list; begin with the symbol @»):
  `!IndexJump` sets `currentFileIndex` and shows the image (:43146-43149).
- **«Import image into list»**, for a typed image path with a list of two files or more: `!OmniImportImage`
  adds the file and shows it, at the end of the list (:43223-43235). It is the top row there: its score is 9,
  «Open image» has 7.

Run, with an edited image, a01.png of 8 files:

- **F1**: `@5`, Enter. No save question; `terminateIMGediting()` runs with the five undo levels.
  Afterwards there is no edited bitmap and no undo level, and a05.png is shown.
- **F2**: the path of new1.png, a file outside the list, typed. The rows: «Import image into list» on top,
  «Open image», «Open image in a new instance of QPV». The top one, run: no question, the edit is gone, and
  new1.png is shown as entry 9.
- **F3, the control**: «Open image» asks the save question; answered «Cancel», the edit is kept.

Run again at `b71d39c`, with the same edited image:

- **RF1**: `@5` asks the save question. «Cancel» keeps the edit on entry 1; «Discard» ends it and shows a05.png.
- **RF2**: «Import image into list» asks «…another image will be imported and opened». «Cancel» imports
  nothing; «Discard» imports new1.png as entry 9 and shows it.
- **RF3**: in the thumbnails, where the edit is kept, `@5` moves the focus with no question, and leaving the
  thumbnails asks it (`ToggleThumbsMode()`).

**Fixed in `b71d39c`**, by Marius. `!IndexJump` asks in the image view (:43158-43164), and `!OmniImportImage`
asks before it adds the file (:43241-43244). Lines at `b71d39c`.

---

## 3. Enter right after typing runs the previous list's top row, or nothing

`UIeditQuickMenuSearchTrigger()` :42695-42698, `uiPopulateQuickMenuSearch()` :43467-43471, :43766,
`GoQuickSearchAction()` :43119-43120, :43128-43136, `LVquickSearchMenusResponder()` :42804, :42998

The list follows the field from a timer. Each change schedules a rebuild 50 ms later, or 250 ms in folder mode
(:42695-42698), and a rebuild that comes within 350 ms of the last one waits again (:43467-43471).

Enter, Space in the list and a double-click run `BTNquickSearchHidden()`, then `GoQuickSearchAction()`. That
function:

- runs the selected row of the list as it is at that moment (:43128-43136);
- returns at once, with no message, within 350 ms of the rebuild stamp (:43119-43120); each rebuild stamps it
  at its end (:43766), and so does each event of the list (:42998); a double-click passes.

Run, in the image view. Characters and Enter were posted to the field, and the list for «zoom out» took
150-200 ms to build:

- **C1.1**: «zoom out» typed over a settled «histogram», Enter at once. The histogram list's top row ran,
  «Histogram panel: None», and Quick search closed; the field showed «zoom out».
- **C1.2**: Enter 150 ms after the last character. Nothing ran (11 ms after the rebuild).
- **C1.3**: Enter 400 ms after it. Nothing ran (148 ms after the rebuild).
- **C1.4 and C1.5**: Enter 800 and 1,500 ms after it. «Zoom out (image)» ran.
- **C2**: «zoom» settled, « out» typed and Enter at once. «Custom zoom level (95%) (image)» ran, the «zoom»
  list's top row; the field showed «zoom out».
- **C3**: Down in the list, then Enter at once. Nothing ran (3 ms after the Down).

In menu mode, Enter does what the field shows only from about half a second after the last key; on Windows the
rebuild may be quicker, while the 50 ms and the 350 ms are fixed. A row that runs too early can be any command:
with the field emptied, the top row is the first menu item, «New image» in the image view (D5).

Run again at `212e302` (C): the same; C1.2 and C1.3 returned 15 and 149 ms after the rebuild, C3 1 ms after the
Down. Batch CF, new: «@3» typed over a settled «histogram», with Enter at once, ran «Histogram panel: None», the
top row of the histogram list, and so did a typed folder path (CF1, CF2).

**Fixed in `816cd3a`**, as Marius chose: Enter rebuilds a list that does not show the text in the field, then acts on
it, and still waits after a list event. `uiPopulateQuickMenuSearch()` keeps the text it listed and the stamp of its
own rebuild (:43515-43517, :43856). When the field holds other text, Enter cancels the pending rebuild, rebuilds the
list at once and runs its selected row, the top one (`GoQuickSearchAction()` :43147-43151); in folder mode, that
scans the typed folder. Within 350 ms of a list event, such as Down or a click, Enter still does nothing, but no
longer within 350 ms of the list's own rebuild (:43138). A double-click runs the row clicked, as before. Run with
the fix:

- C1.1 to C1.5 each ran «Zoom out (image)», C1.1 after a rebuild made by Enter; C2 ran it too, after such a rebuild;
  C3 ran nothing, as chosen;
- CF1: «@3» jumped to entry 3; CF2: the folder path ran «Open folder recursively» on that folder;
- CN: Enter pressed twice on the omnibox row «\q» of a typed folder. At `d6d9811`, the second Enter acted on the row
  still shown, with the path the first Enter had put in the field, and navigated into «\q\q», which does not
  exist. With the fix, it rebuilds the list for that path and runs its top row, «Open folder recursively» (small
  thing s): the folder is opened with its subfolders. Decision 13.

Lines at `816cd3a`.

**Decision 13, in `f5e0378`**, as Marius chose («show first, then wait»): in folder mode, Enter on a list that does
not show the typed path rebuilds it and runs nothing (`GoQuickSearchAction()` :43151-43152), and Enter waits
350 ms after a rebuild of a folder list, as before `816cd3a` (:43138). Menu searches, «@N» and typed image or
list-file paths keep `816cd3a`. Batch CN2 pressed Enter on the row «\q», then Enter again 0, 400 or 1500 ms
later:

- at `d6d9811`: into «\q\q», which does not exist / refused, 74 ms after the new list's rebuild / «Open folder
  recursively»;
- at `816cd3a`: «Open folder recursively» all three times;
- at `f5e0378`: the list of «\q» shown, nothing run / refused, 63 ms after the rebuild / «Open folder recursively».

Run with the change: CN and CF2 show the folder's list and run nothing; in CN3, a typed folder path with Enter at
once shows its rows, and an Enter a second later runs «Open folder recursively», while «...\» with Enter twice
shows the parent list with «\q» selected (at `816cd3a` it went up and back into «\q»); CF1 «@3» still jumps at
once; batch C, in menu mode, ran as at `816cd3a`. Lines at `f5e0378`.

---

## 4. «… outside the selection» applies the colour effects inside the selection

`ApplyVPcolorAdjustSelectedArea()` :17607, :17623-17626; `BuildSecondMenu()` :71697-71698,
`BuildImgLiveEditMenu()` :71480-71481

Two pairs of items share `ApplyVPcolorAdjustSelectedArea()`, both in the live viewport colours panel (10):

- «Apply viewport effects inside selection» and «… outside the selection» (`BuildSecondMenu()` :71697-71698);
- with a selection, «Apply colour effects inside selection» and «… outside the selection»
  (`BuildImgLiveEditMenu()` :71480-71481).

The function tells them apart by the label the menu passes: `If InStr(modus, "outside")` (:17623). With any
other value it applies inside, after selecting the whole image when no selection is shown (:17625-17626).
Quick search lists both items and calls the function with no argument.

Run, with panel 10 open; the kit stops the function once it has chosen its branch:

- **A5**: Quick search, «outside selection». The top row is «... outside the selection». Run, it calls
  `ApplyVPcolorAdjustSelectedArea(0)`, which takes the inside branch.
- **A5, the menu's own call**: `ApplyVPcolorAdjustSelectedArea("&... outside the selection")` takes the
  outside branch.

Small things a and b come from the same cause, a handler that reads the label a menu passes, with milder
effects.

Run again at `b71d39c`:

- **RA5**: the top row runs `MenuApplyVPcolorAdjustSelOutsideArea()`, which calls
  `ApplyVPcolorAdjustSelectedArea("ouside")`: the inside branch.
- **RA5, the menu's own call**: the menu item now calls the same function, with no argument, and takes the
  inside branch too.

`b71d39c` gave both «… outside the selection» items a function of their own,
`MenuApplyVPcolorAdjustSelOutsideArea()` (:17607), but it passed «ouside», in which `InStr(modus, "outside")`
(:17627) found nothing. So the items applied the effects inside the selection from the menus as well as from
Quick search.

**Fixed in `8046598`**: the function passes «outside» (:17608). Run with the fix (RA5): Quick search's row and
the menu item's own call both take the outside branch. Lines at `d4689fa`.

---

## 5. A query that begins with «.», «:» or «|» cannot run its results

`BTNquickSearchHidden()` :43007-43046, :43047-43052; `btnHelpQuickSearchMenus()` :27391

`BTNquickSearchHidden()` takes a query whose first character is «:», «|», «.» or «>» as code: a variable to
show, a function to call, or `set_name=value` (:43007-43046). The help text names only «>» (:27391). The list
does not know this, and searches such a query as any other, so a «.sld» search lists items it can never run.
When the rest is not a valid variable name, `pp := %thisu%` (:43022) raises an AutoHotkey error, which ends the
thread. Three branches below it can never be reached through their «.» spellings: `.\o`, `.\f` and `.\`
(:43047-43052). Their «;» spellings, `;o`, `;f` and `;`, work.

Run, Enter on each query:

- **B1**, «.sld»: the list shows «Save files list as .SLD». Enter shows «Result: (variable) | sld =» and runs
  nothing.
- **B2**, «.\o»: AutoHotkey's error box «The following variable name contains an illegal character: "\o"» at
  `pp := %thisu%`, then «The current thread will exit.».
- **B3**, «:zoom in»: the same error, for «zoom in».
- **B4**, «|zoom»: «Result: (variable) | zoom =». The list for «|zoom» holds all 283 items (finding 10).
- **B5 and B6, the controls**: «>A_AhkVersion» shows «A_AhkVersion = 1.1.37.02», and «;o» lists the folder
  last opened.

Run again at `b71d39c`, Enter on each query (RB):

- «.sld» lists one row, «sld=», of the kind «Variable», and Enter shows «Result: (variable) | sld =»; «|zoom»
  likewise;
- «.\o» and «:zoom in» list nothing, and Enter does nothing, with no error box;
- «>A_AhkVersion» lists «A_AhkVersion=1.1.37.02»; «.set_qsSetProbe=7», on a kit variable, lists
  «qsSetProbe=3» with «Set variable value», and Enter sets it to 7;
- «;o» works as before.

**Fixed in `b71d39c`**, by Marius. A query that begins with «.», «:», «>» or «|» no longer searches the menus:
the list shows one row for the name (`uiPopulateQuickMenuSearch()` :43517, :43540-43568), and Enter reads only
a name that `^[A-Za-z_][A-Za-z0-9_]{0,252}$` accepts (`BTNquickSearchHidden()` :43022, :43031; since `d4689fa` a
name may begin with a digit, small thing u). «.\o», «.\f» and
«.\» still never reach their branches (:43059-43064), and the help text still names only «>». Small things t
and u come with the new rows and the check. Lines at `b71d39c`.

---

## 6. «Mark entry to reorder» and «Move marked entry to focused index» do nothing

`createMenuSoloFile()` :69933, :69935, `moveMarkedEntryNow()` :42410, :42417-42418

In the thumbnails, with files selected, the «Active / focused file» submenu holds «Mark entry to reorder», or,
once an entry is marked, «Move marked entry to focused index» (:69933, :69935). Both call
`moveMarkedEntryNow(indexu, modus:=0)`. The menu passes the item's name as `indexu`, which the function turns
into the focused index (:42417-42418). Quick search passes nothing, and AutoHotkey skips a dynamic call that
lacks a mandatory argument, silently (probe).

No other entry of the index is like it:

- A1: none of the 292 entries of the image view needs an argument;
- A2: one of the 296 in the thumbnails with a selection, this one;
- A5: none of the 141 of panel 10.

The other handlers that need the item's name are kept out of the index on purpose: the recent entries, the
favourites, the zoom and rotation presets and the toolbar scales.

Run, in the thumbnails with 9 of 20 files selected:

- **A3**: «Mark entry to reorder» from Quick search. Quick search closes, and the function's first line never
  logs; `EntryMarkedMoveIndex` stays 0.
- **A3, the menu's call**: `moveMarkedEntryNow("Mar&k entry to reorder`tX", 4)` marks entry 4.
- «Move marked entry to focused index» was not run; it is the same call (read).

Run again at `212e302` (K6, new; 8 files, none selected, entry 4 focused): «Mark entry to reorder» from Quick search
left `EntryMarkedMoveIndex` at 0, the function never having run (K6.1). With entry 2 marked and entry 6 focused,
«Move marked entry to focused index», run for the first time, did nothing either (K6.2), nor did the call a custom
key makes, the function by name with no argument (`KeyboardResponder()` :944) (K6.3). X, the control, swapped
entries 2 and 6 (K6.4).

**Fixed in `cb7029f`**, as Marius chose: the index is optional, `moveMarkedEntryNow(indexu:="", modus:=0)` (:42418),
and without one the function takes the focused entry, as it does for a menu's label. Run with the fix (K6): «Mark
entry to reorder» marks entry 4; «Move marked entry to focused index» swaps entries 2 and 6, as X does; the
no-argument call marks the focused entry, so a custom key on the item works too. «>moveMarkedEntryNow» now reads
«Call function» and runs (RB8, small thing t). Lines at `816cd3a`.

---

## 7. Opening Quick search during a source pick abandons the pick

`BuildMainMenu()` :71869-71872, `StopCaptureClickStuff()` :71850-71856; the picks: :5870, :46645, :46691; the
widget's button :26444, its `;` :755

A source pick collapses the panel and waits for a click in the image (:46645 the cloner's source, :46691 the
texture source, :5870 the symmetry axis). The collapsed panel's widget has a Quick search button (:26444), and
`;` on the widget opens Quick search too (:755), as `;` in the main window does. Building the index runs
`BuildMainMenu("forced")` (:43423). With a pick waiting, that function calls `StopCaptureClickStuff()` and
returns (:71869-71872), which:

- shows «Operation abandoned: define source point»;
- ends the pick;
- opens the panel again.

The index is then left without the main menu's items.

Run, in the brush panel with the cloner:

- **H1**: the source pick waits, the panel collapsed. Quick search opened: «Operation abandoned: define source
  point»; the pick has ended and the panel is open again. Quick search lists 32 items, the index's extras
  only: «Show file header», «Convert active file to PDF» and the like.

«Seen in passing» A is the same route through custom keys.

---

## 8. The custom keys overview's double-click opens nothing for a «Menu…» function, and edits the current context

`BtnLVcustomKBDies()` :61237-61254, `updateUIKeysListManager()` :61268, `kMenu()` :72269,
`PanelDefineKbdShortcut()` :26492

The overview («Customized keyboard shortcuts overview», panel 83) lists the custom keys of the context chosen
in its list (:61268). A double-click on one closes the panel, opens Quick search with the function's name as
the query, and opens the shortcut window on the top row 150 ms later (:61237-61254). Two faults:

- **Function names that begin with «Menu».** The index holds each function name with «menu» taken out
  (`StrReplace(funcu, "menu")`, :72269), so a query such as «MenuChangeImgZoomPlus» does not match its own
  item. The score stays under the threshold, and the item is not listed.
- **The context.** `PanelDefineKbdShortcut()` edits the key of the current context (:26492), whatever context
  the overview showed.

Run, with two custom keys made in the image view: Ctrl+F9 on «Cycle histogram modes» (`ToggleImgHistogram()`)
and Ctrl+F8 on «Zoom in (image)» (`MenuChangeImgZoomPlus()`):

- **E4.1, the control**: the double-click on `ToggleImgHistogram()` opens the window on «Cycle histogram
  modes», with Ctrl+F9.
- **E4.2**: the double-click on `MenuChangeImgZoomPlus()`. The query lists no item, and no window opens, with
  no message beyond the status line's «No results found matching the provided query.».
- **E7**: a Ctrl+F9 made in the thumbnails (context 1) on «Show toolbar tooltips». In the image view, the
  overview set to «Files list/thumbnails mode» lists it. Its double-click opens the window with «The newly
  defined shortcut will apply only to: Image view / welcome screen» and the key «(None)»; the context-1 key is
  not shown.

Run again at `5ceb8ee` (E4, E7, and the new E8, with four keys written to the keys file, in contexts 2, 2, 1 and
4): the same. E8.3: with the overview on context 1, the window showed «Show toolbar tooltips» with «(None)», and
«Apply» with Ctrl+F6 wrote a key of context 2, while the key of context 1 stayed. E8.5: a double-click on the key
of the brush tools (context 4) opened the window on the item's key of the image view, Ctrl+F9.

**Fixed in `cb839b9`**, with the recommendations Marius accepted (decision 8). The double-click finds its row's
entry in the custom keys table, by the context the overview shows and the row's key, and opens the shortcut window
on it over the overview, with no search (`BtnLVcustomKBDies()` :61376-61393). `PanelDefineKbdShortcut()` takes
that entry and its context (:26512-26521). The window keeps the item and the context in hidden fields
(:26600-26603), and «Apply» and «Restore» use that context instead of the current one (:26205-26206, :26095).
Every exit of the window returns to the window that opened it: the overview, with its list rebuilt for the same
context, or Quick search, as before (`returnFromKbdDefinePanel()` :26299-26311).

«Disable» is greyed out in a window the overview opens (:26617). When the custom key is another function's default
key, «Disable» writes a line that keeps the key dead, and it finds that function with `processDefaultKbdCombos()`,
which reads the current state. Marius chose to grey «Disable» out for the keys of the contexts other than the
current one, as that check cannot be made for them. E8P found it cannot be made for any context while the overview
is open: `HKifs()` answers 0 under a regular panel (:550), and E8P found no default function for any of eight keys
(G, =, Ctrl+N, F12, Ctrl+F9, Shift with the tilde key, O, Delete) with the overview open, against seven with no
panel. So «Disable» is greyed out in every window the overview opens, one step beyond his choice, which awaits his
word. From Quick search, «Disable» works as before.

Run with the fix, on the text of `cb839b9`:

- E8.1: the window opens over the overview on «Cycle histogram modes», Ctrl+F9, with «Disable» greyed out, and
  Quick search does not open; «Cancel» returns to the overview, enabled and active.
- E4.2 and E8.2: «Zoom in (image)» opens with Ctrl+F8; Ctrl+F7 takes its place, and the overview lists Ctrl+F7.
- E7 and E8.3: in the image view, with the overview on context 1, the window shows Ctrl+F9 and «The newly defined
  shortcut will apply only to: Files list/thumbnails mode»; Ctrl+F6 takes the place of the key of context 1, and
  the keys of contexts 2 and 4 stay.
- E8.4: «Restore» on that key removes the key of context 1 only.
- E8.5: the key of context 4 opens with Ctrl+F7 and «Paint brush tools».
- E8.8: the call the context menu makes, with the item's label as its argument, opens the window on Quick search's
  row, as before.
- E8K, keys posted to the window over the overview: Tab and G stay in the window; Escape closes it and leaves the
  overview open and active; Enter applies Ctrl+F5 and returns to the overview, and Quick search does not open.
- E1-E3, D and H, the routes from Quick search, the brush panel's included: the same as at `5ceb8ee`.

---

## 9. A key pressed in the panel's own help box hides the panel

`KeyboardResponder()` :739-743, `btnHelpQuickSearchMenus()` :27390-27393, `PanelDefineKbdShortcut()` :26459

In menu mode, a key pressed in any window other than Quick search, the shortcut window and the open panel hides
Quick search, and the key does nothing else (:739-743). QPV's own message boxes are such windows. F1 opens a
help box over Quick search (:27390-27393), and F2 with custom keys off asks «To customize the selected keyboard
shortcut… Would you like to activate it now?» (:26459).

Run:

- **J1**: F1 in the list, then Tab posted to the help box. Quick search is hidden while the box is up, and it
  stays hidden once the box is closed. The `WinActivate` after the box (:27392) cannot show a hidden window.

Escape and Enter close the box first, and their handling then finds another window active (`PreProcessKbdKey()`
:589), so they should not do it; they were not run.

Run again at `212e302` (J1; and J3, new, which logs each key `KeyboardResponder()` gets): the same. With Quick search
hidden, the same Tab in the same box takes the «parentu» branch and does nothing else (J3.1). Escape and Enter, sent
as input rather than posted, close the box through its input hook, never reach `KeyboardResponder()`, and leave
Quick search open (J3.3, J3.4).

**Fixed in `4b8c1b9`**, as Marius chose: QPV's message boxes count with the windows whose keys leave Quick search
open, `MsgBox2hwnd` as in `SettingsToolTips()` (`KeyboardResponder()` :739). Run with the fix (J1, J3.2): the Tab
takes the «parentu» branch, as in J3.1, and Quick search stays visible while the box is up and after it closes.
Escape and Enter behave as before (J3.3, J3.4). Lines at `816cd3a`.

---

## 10. The search words are read as regular expressions

`fuzzybit()` :43836

`fuzzybit()` puts each typed word into a pattern without escaping it: `RegExMatch(master, "i)^(" fuzz ")")`
(:43836). A word of two characters or more that holds «.», «+», «*», «|», «?» or brackets matches whatever the
pattern matches, and scores 15 for each word it matches. A pattern that does not compile matches nothing
(probe: `^(a))`).

Run, in the image view, where the empty query lists 283 items:

- **I3**, «..»: 283 items, the whole index, with scores up to 33,440.
- **I4 and I6**, «c++» and «c+»: 137 items each, every one with a word that begins with «c».
- **B4**, «|zoom»: 283 items, as the empty alternative matches every word.
- **I2 and I5, the controls**: «zq» lists none, «colour» 32.

Run again at `b71d39c` (RI), where the empty query lists 284 items: «..», «c++» and «c+» list none; «zq» none
and «colour» 32, as before. «zoom|» lists all 284, «a*» 101 (words that begin with «a») and «zo?m» 13.

**Fixed in `b71d39c`**, by Marius: `fuzzybit()` passes each word through `JEE_StrRegExLiteral()` (:43893), the
files filter's helper (:32996). It escapes `\.+[{()^$`, turns «*» and «?» into the wildcards `.*` and `.?`, and
leaves «|» alone, so a word with a bar in it still matches every item through its empty alternative: «zoom|»
becomes `^(zoom|)`. Lines at `b71d39c`.

---

## 11. Small things

✅ marks a fixed one.

a. **«Show viewport grid» from Quick search shows no «Grid options» bar.** `toggleViewPortGridu()` shows the
   quick-action bar only when it gets an argument, «turned on from a menu or the toolbar» (:52609-52611). A4:
   the menu's call logs `quickBarLater(<Grid options,,PanelConfigVPgrid>)`, Quick search's does not (run).

b. **«Manage the favourites list» from Quick search stays in the image view.** `retrieveFavesAsList(dummy)`
   switches to the thumbnails when `dummy` is not a number (:39853): the menu's label is not one, and Quick
   search's default 0 is (read).

c. **«Add new point on edge» adds the point where the viewport was last right-clicked**
   (`MenuAddUnorderedVectorPoint()` :7654). The item is in the index while a vector shape is drawn, and from
   Quick search that right-click can be any earlier one (read).

d. **Shift, Ctrl or Alt held at Enter or a double-click runs nothing in menu mode.** `BTNquickSearchHidden()`
   hands those keys to the folder actions (:43053-43056), which find no folder row. D2: nothing ran with each
   key held, and the row ran with none. A menu item that reads Shift itself cannot get it from Quick search
   (run).

e. **The «>» button on a folder row shows only the folder menu** (:26865-26871). The panel's own items,
   «Close panel», «Help» and the two toggles, cannot be reached until another row is selected (run, D3a; D3b
   on «Open folder» shows the panel's menu).

f. **With no results, the menu still offers «Customize keyboard shortcut».** The empty list's row 0 gives the
   column header «Function» (:26881-26883). Picked, it asks to turn custom keys on when they are off, then
   does nothing: «[PanelDefineKbdShortcut() returns: row=0 func=<Function>]» (run, D3c).

g. ✅ **«Restore» and «Disable» act on Quick search's selected row, not on the item the window shows.**
   `MenuRestoreDefaultKBD()` and `MenuDisableKbdShortcut()` read the list again (:26056-26063, :25995-26005),
   while «Apply» uses the window's own record (`txtLine2`). The overview's route rebuilds the list under the
   open window (E4.1: a rebuild logged after the window opened, on the same single row, so no harm there).
   E5, constructed: with the row moved by the kit, «Restore» acted on «Histogram channel: Luminance» and kept
   the Ctrl+F9 of «Cycle histogram modes» (run). **Fixed in `cb839b9`**, with finding 8: the window keeps its
   item in a hidden field, and «Restore» and «Disable» take it from there (`BtnDisableKbdDefine()`,
   `BtnRestoreKbdDefine()` :26279-26291). Run with the fix (E5, E8.6, E8.7): with the list's selection moved,
   «Restore» removed the Ctrl+F9 of «Cycle histogram modes», and «Disable» disabled its default key G.

h. **«Open image» records the image among the recent ones before it asks**: `RecordImagesOpenedManager()`
   comes before `MenuOpenLastImg()` (:43221-43222). F3: answered «Cancel», the image was not opened, yet it
   heads the recent images (run).

i. **«...\» at the root of a drive empties the field** (:43164-43165), and Quick search lists every menu item
   again, «New image» on top (run, D5, on C:\).

j. **The status line of a folder row reads «0 | Change folder | !OmniNavigateFolder()»** (:43083-43091). The 0
   is not a count, and the function name is internal (run, D4).

k. **The Keywords column shows a moved default key in QPV's notation, such as «▪^Z»** (:72193, :72273) (read).

l. **Up and Down in the field are ignored within 250 ms of a rebuild** (`changeOptionQuickSearch()` :43096)
   (read).

m. **A click on «Score» records the opposite of the order it shows.** The list starts sorted by score,
   descending (:42772, :43746). The first click on that header records «SortDesc» again (:42796-42801), while
   the list control sorts it ascending, so the next rebuild undoes the click (read; the kit's posted click on
   the header did not reach the list under Wine, D6).

n. **Backspace in the list, in menu mode, moves the focus to the field and is lost** (:42988-42995) (read).

o. **The help text (F1) names none of the keys** (F2, F3, F5, F7, F8, F12, Insert, Ctrl+X, Ctrl+C, Alt+Up,
   Backspace), nor «;», «;o», «;f» or «#» (:27391) (read).

p. **The comment «GuiControl does not trigger the edit field g-label» (:42785) is wrong.** A GuiControl on a
   single-line Edit runs its g-label (run: probe, and E4.1's second rebuild in the application).

q. **Dead code** (read):
   - `accels` is computed (:43645-43659) and never shown;
   - `StrReplace(kbdu, "○", "Accelerator: ")` (:43082) can never match, as the «○» prefix it looks for is
     commented out (:43723-43724);
   - `lastInvoked` in `QuickMenuSearchGUIAGuiContextMenu()` is set (:26886) and never read.

r. **With a panel open, a typed drive root says «No results found matching the provided query.»** instead of
   «You cannot navigate through folders while a panel is open.». The test reads the field after its trailing
   «\» was cut (:43070) (read).

s. **The default row for a typed folder is «Open folder recursively»** (score 9, :43523), a drive root
   included: Enter on «C:\» opens the whole drive with its sub-folders (run: row 1 in D5 and B6). Decision 11.

t. ✅ **A function's name gets a row of the kind «Variable»**, new in `b71d39c`. The row for «>name» tests
   `IsFunc()` on the variable's value, not on the name (:43557), so a function reads «name=», «Variable», and
   Enter calls it (RB7: «>qsProbeFn» ran the kit's function). «Function», meant for one that needs arguments,
   cannot show: `zpzp.MinParams` (:43560) reads a property of a string. «>moveMarkedEntryNow» reads «Variable»,
   and Enter hides Quick search and runs nothing (RB8). The status line of these rows reads «- | Variable |
   !GoVaradium()» (run). **Fixed in `d4689fa`**, as Marius chose: the row tests the name (:43563) and reads
   `Func(name).MinParams` (:43566), and Enter refuses a function that requires parameters with «WARNING:
   Functions that require parameters cannot be called from here», leaving Quick search open (:43051-43052).
   Run with the fix (RB, RB2): «>qsProbeFn» reads «qsProbeFn()», «Call function», and Enter runs it;
   «>moveMarkedEntryNow» and «>StrLen» read «Function», and Enter shows the warning. The status line still
   names `!GoVaradium()`, as small thing j's folder rows name theirs. Lines at `d4689fa`. Since `cb7029f` (finding 6),
   «>moveMarkedEntryNow» reads «Call function», and Enter runs it (RB8).

u. ✅ **A name that begins with a digit is refused**, new in `b71d39c`: the check (:43031) leaves out QPV's four
   super-globals `2NDglPG`, `2NDglHDC`, `2NDglHbitmap` and `2NDglOBM`. «>2NDglPG» lists nothing, and Enter does
   nothing (run, RB11). **Fixed in `d4689fa`**, as Marius chose: a name may begin with a digit but not be digits
   only, `^(?=[0-9]*[A-Za-z_])[A-Za-z0-9_]{1,253}$` (:43025, :43034, :43551, :43556). Run with the fix (RB,
   RB2): «>2NDglPG» and «>2NDglHDC» list their values, and Enter shows them; «>5» lists nothing. Lines at
   `d4689fa`.

---

## Seen in passing

✅ marks a fixed one.

- **A. A custom key pressed during a source pick abandons the pick.** `KeyboardResponder()` checks a custom
  key with `testFuncIsInMenus()` (:943), which builds the index (:43357-43359), and so reaches finding 7's
  `StopCaptureClickStuff()`. H2: a Ctrl+F9 made for the brush panel's context (4), pressed in the main window
  while the cloner's source was being picked: «Operation abandoned: define source point» (run).
- **B. The omnibox's «Open image» asks «Save image» and «Save files list», but not «Discard selection».**
  «Seen in passing» AJ of folders-tree-panel-audit-2026-11-18.md, still open; not run again.
- ✅ **C. «Apply» on an item whose custom key took the place of its default key also deletes the next key in the
  custom keys file.** Found while testing the fix of finding 8. `BtnApplyNewKbdShortcut()` removes up to two lines
  before it writes the new key: the item's custom key (:26214), and the line of its default key when the table
  marks that key dead, with a function name that begins with «?» (:26221). Both line numbers come from the table
  read before the first removal. For a function whose custom key took its default key's place,
  `loadCustomUserKbds()` marks the default key dead with the custom key's own line number (:39237), so the second
  removal deletes the line that has moved into that place: the next key in the file, of any context. E9, at
  `5ceb8ee` and with the fix, from Quick search: «Zoom in (image)», whose Ctrl+F8 was the first of three lines, was
  given Ctrl+F7. The file then held the third line and the new key; the second line, the Ctrl+F9 of «Show toolbar
  tooltips» in context 1, was gone (run). Since the fix of finding 8, the overview leads to «Apply» directly.
  Decision 14.
  Run again at `0727811` (E9, E14.1, E14.5): the same, from Quick search and from the overview. E14.3 found a second
  form, with two functions that share a default key in one context (the image view's index has five such keys, I
  among them, E14P). «Image information and histogram HUD» was moved from its default key I to Ctrl+F4; giving
  «Show viewport info-box», whose default key is also I, Ctrl+F6 then deleted the HUD's Ctrl+F4, as the dead marker
  of I carried the HUD's line (run). **Fixed in `9dc6587`**, as Marius chose: «Apply» collects both line numbers
  first and removes the two lines in one pass (:26210-26228), and it removes the default key's line only when the
  dead entry is a line of its own, its key field being the default key itself (:26217). Run with the fix: E9, E14.1
  and E14.5 keep the key of context 1, and E14.3 keeps the HUD's Ctrl+F4; E14.2, a default key disabled by a line
  of its own, still loses that line when the item gets a new key; E8, E, E7 and H are the same as at `0727811`.
- ✅ **D. «Apply» with a default key that another function left for a custom key deletes that function's custom
  key.** Found by E14, while testing the fix of decision 14. When the new key's entry is dead, `BtnApplyNewKbdShortcut()`
  replaces that entry's line with the new key (:26238-26241). For a default key whose function moved to a custom
  key, the entry is `loadCustomUserKbds()`'s dead marker (:39240), which carries the line number of that function's
  custom key. E14.4, at `0727811` and with the fix of decision 14: «Image information and histogram HUD» moved from
  I to Ctrl+F4, then «Cycle histogram modes» given I. The new key took the place of the HUD's line, and the HUD lost
  its Ctrl+F4 (run). Decision 15.
  Run again at `283e849` (E14.4, E15.1): the same. **Fixed in `a75829e`**, as Marius chose: the dead entry's line is
  replaced only when the entry is a line of its own, its key field being the new key itself (:26238); a dead marker
  has none, so the new key is added as a line of its own (:26276). Run with the fix: E14.4 and E15.1 keep the HUD's
  Ctrl+F4 beside the new I. E15.2 and E15.3, a default key disabled by a line of its own and a dead key's «?_generic»
  line, still give their line up to the new key. E14's other cases, E9, E8, E, E7 and H are the same as at `283e849`.

---

## Checked and found correct

- **«>» and «;o»** work as intended (B5, B6) (run).
- **The shortcut window** disables the main window and Quick search while open and enables both after
  «Cancel» (E1); «Apply» writes the key and the list shows it (E2, E3) (run).
- **The overview's double-click** opens the right item for a function whose name has no «menu», in the
  current context (E4.1) (run).
- **The omnibox's folder rows ask before they change the list**: «Open folder» and «Open folder recursively»
  through `OpenFolders()` (:65448 and its two questions below), the two imports through `addNewFolder2list()`
  (read). «Open files list file» and «Import files list» ask since the folders tree audit (AC, AK).
- **The index leaves out the handlers that need the item's name**: the recent images, folders and lists
  (:72749), the folder favourites (:72827) and the image favourites (:72863), the zoom presets (:70206), the
  rotation presets (:70060) and the toolbar scales (:59987), all behind `mustPreventMenus!=1` (read; A1, A2 and
  A5 count what is left).
- **Disabled menu items stay out of the list**: `kMenu()` with «Disable» sets the entry's field 4 to 0
  (:72304), and the list takes only entries with field 4 set (:43720) (read).
- **The Menu key in the list shows its menu once** (D1). A second menu, from the system's WM_CONTEXTMENU after
  the list's own key event, did not appear under Wine (run).
- **Ctrl+A in the main window is refused under the delete panel** (G2) (run).
- **The names the panel shares are super-globals**: all 46 checked (read).

---

## Decisions to make before fixing

Decisions 2 and 10 are answered by `b71d39c`, by Marius, and 4 and 5 in part; 1, 3, 6, 8, 9 and 13 by Marius on
2026-11-30. Each answer is noted under its decision; the others are open.

1. Finding 1: under a regular panel, should Quick search refuse the main window's commands as the main window
   does, list only those the panel allows, close the panel before it runs one, or stay as it is?
   **Answered** by Marius: refuse them as custom keys are refused under a regular panel (decision 55 of the folders
   tree panel audit): a row runs only where its default key would run it, and the other rows stay listed and show a
   warning. Fixed in `fc4ebd6`.
2. Finding 2: should «@N» and «Import image into list» ask the save question, as «Jump to» (:60277) and Insert
   (:66271) do? **Answered by `b71d39c`:** both ask; «@N» asks in the image view only, as the thumbnails keep
   the edit and ask when they are left (RF3).
3. Finding 3: should Enter rebuild the list for the text in the field and then act on it, instead of acting on
   the list shown or waiting out the 350 ms?
   **Answered** by Marius: Enter rebuilds a list that does not show the typed text, then acts on it; it still waits
   350 ms after a list event. Fixed in `816cd3a`.
4. Finding 4, and small things a and b: should Quick search call a handler with the item's label, as a menu
   does? Or should «… outside the selection» get a function of its own? **Answered for finding 4 by
   `b71d39c`:** a function of its own, whose «ouside» is corrected in `8046598`. Small things a and b are
   open.
5. Finding 5: should «.», «:» and «|» stop being code prefixes, leaving «>», the documented one? And should
   «.\o», «.\f» and «.\» go, as duplicates of «;o», «;f» and «;»? **Answered in part by `b71d39c`:** the four
   prefixes stay, for the names the check accepts, and the list shows the name's row. «.\o», «.\f» and «.\»
   are still there, unreachable.
6. Finding 6: should the two «Mark entry…» items stay out of the index, or should Quick search call
   `moveMarkedEntryNow(currentFileIndex)`?
   **Answered** by Marius: the index is optional, and with none the function takes the focused entry, so Quick
   search and custom keys both work. Fixed in `cb7029f`.
7. Finding 7: during a source pick, should Quick search refuse to open, or should building its index leave
   the pick alone? The answer settles «Seen in passing» A too.
8. Finding 8: should the overview's double-click open the shortcut window on the function itself, in the
   context chosen in the overview, instead of searching for it?
   **Answered** by Marius: yes, with the window returning to the overview, and «Disable» greyed out for the keys
   of contexts other than the current one, where its default-key check cannot be made. Fixed in `cb839b9`. E8P
   then found that check blind in every context while the overview is open, so `cb839b9` greys «Disable» out in
   every window the overview opens; that extension awaits his word.
9. Finding 9: should keys pressed in QPV's own message boxes leave Quick search open?
   **Answered** by Marius: yes. Fixed in `4b8c1b9`.
10. Finding 10: should the search words be matched as plain text? **Answered by `b71d39c`:** as text, through
    the files filter's `JEE_StrRegExLiteral()`, where «*» and «?» are wildcards and «|» is left as it is.
11. Small thing s: is «Open folder recursively» the intended default for a typed folder, a drive root
    included?
12. Finding 1, after `fc4ebd6`: should the code queries («>», «.», «:» and «|») follow the panel rule too, or stay a
    way to run any function under a panel (G5)?
13. Finding 3, after `816cd3a`: Enter pressed twice on an omnibox folder row opens that folder recursively (CN).
    Should it stay so, should Enter wait for the list after a navigation, or is it settled by decision 11's default
    row?
    **Answered** by Marius: in folder mode, Enter shows a list it has not shown yet, and waits 350 ms after a
    rebuild, as before `816cd3a`; menu mode keeps `816cd3a`. Fixed in `f5e0378`.
14. «Seen in passing» C, found while testing the fix of finding 8: should «Apply» remove the item's custom key and
    its default key's dead line in one pass, with the line numbers of the file it read (`updateCustomUserKbds()`
    takes a second line to skip), so that no other key is lost?
    **Answered** by Marius: yes, if the fault holds; it held at `0727811`. Fixed in `9dc6587`, which also removes the
    default key's line only when the dead entry is a line of its own (E14.3).
15. «Seen in passing» D, found by E14: should «Apply» replace a dead entry's line only when the entry is a line of its
    own (`userCustomKeysDefined[cshortcut, 8]=shortcut`, the test of decision 14's fix), and otherwise add the new
    key as a line of its own, so that the other function keeps its custom key?
    **Answered** by Marius: yes. Fixed in `a75829e`.

---

## How this was checked

- **Static reading** of `development` at `a8ade0d`, and of `b71d39c` for the notes of 2026-11-30: the panel,
  its handlers, the two menus, the keys, the shortcut window and the overview, the routes that open the panel,
  and each helper before a call to it was judged. A scan of every `kMenu()` call (1,722) listed the handlers
  with mandatory parameters or with a first parameter they branch on; the runs of batch A counted the entries of
  the index itself (`Func().MinParams`).
- **The real application under headless Wine**, on the stock AutoHotkey 1.1.37.02, started on one image, with
  test functions appended to a scratch copy of the script. A test builds a folder, opens it as a files list,
  opens Quick search with `PanelQuickSearchMenuOptions()`, puts a query in the field and runs a row as a
  double-click does (`BTNquickSearchHidden("forced")`), or posts characters and keys to the field and the list
  as typing does.
- **The scratch copy differs from the source** in that:
  - messages, tooltips and a dozen calls are logged, `GoQuickSearchAction()` among them, with what it gets,
    what it runs, and its early return;
  - `showThisMenu()` lists a menu's items instead of showing it;
  - `BTNquickSearchHidden()` reads the modifier keys from a kit variable (D2);
  - `ApplyVPcolorAdjustSelectedArea()` returns once it has chosen its branch (A5);
  - `KeyboardResponder()` logs each key it gets and the window it comes from, while a kit flag is set (J3).
- **Aids**, each named where it was used: an edited image simulated by its state (F); the save question
  answered by the kit (F3); a second timer that closes AutoHotkey's error boxes (B); the delete panel's
  «Proceed» clicked by BM_CLICK, with the deleted files going to the kit's own recycle bin (G).
- **A probe outside the application**, in the same Wine: a dynamic call that lacks a mandatory argument is
  skipped silently; a GuiControl on a single-line Edit runs its g-label; `%x%` with an invalid name raises the
  error box of finding 5; the unescaped patterns of finding 10.
- **Batches**:
  - A: the index and the handlers that need an argument;
  - A5: the live viewport colours panel;
  - B: the query prefixes;
  - C: Enter after typing;
  - D: the keys, the «>» button and the two menus;
  - D6: the header click, which did not register;
  - E and E7: the shortcut window and the overview;
  - F: the index jump and the image rows;
  - G: the delete panel;
  - H: the source pick;
  - I: the patterns;
  - J: the help box;
  - RA5, RB, RF and RI, on 2026-11-30: findings 4, 5, 2 and 10 again, at `b71d39c`, with the cases of A5, B, F
    and I and new ones (the menu item's own function, function and object names, `set_`, Cancel and Discard, the
    thumbnails, «zoom|», «a*», «zo?m»);
  - RB2, the same day: «>2NDglHDC», «>5», «>StrLen» and «>0x1F», at `b71d39c` and with the fixes; RA5 and RB
    were run again with the fixes, on the text of `d4689fa`;
  - later that day, at `212e302`: G, C, J and the new K6 (the two «Mark entry…» rows, the call a custom key makes
    and X), G3 (the rows whose default key runs their function, under the delete panel and with no panel), G4 (four
    rows under the delete panel), CF («@3» and a folder path typed, Enter at once) and J3 (Tab in the help box with
    Quick search hidden and shown, Escape and Enter sent as input); then G, G4, C, CF, K6, J3 and RB on the text of
    `816cd3a`, and J, RA5, D and E on the same fixes over `212e302`, a text that differs only by the message
    `d6d9811` reworded; after them, G5 («>selectAllFiles» under the delete panel) on the text of `816cd3a`, and CN
    (Enter twice on an omnibox folder row) at `d6d9811` and on the text of `816cd3a`; for decision 13, CN2 (Enter
    twice, 0, 400 and 1500 ms apart) at `d6d9811`, at `816cd3a` and on the text of `f5e0378`, CN3 (a typed folder
    path, «...\») at `816cd3a` and on the text of `f5e0378`, and CN, CF and C on the text of `f5e0378`;
  - later still, for finding 8: E8 (the overview's double-click on keys of contexts 2, 1 and 4 written to the keys
    file, «Cancel», «Apply», «Restore», Quick search's «Restore» and «Disable» with the list's selection moved, and
    the context menu's call) and E9 («Apply» on a custom key that took a default key's place), at `5ceb8ee` and with
    the fix; E8P (the default functions of eight keys, with and without the overview open) at `5ceb8ee`; E, E7, D
    and H at `5ceb8ee` and with the fix; then E8, E9, E, E7, D, H and PB on the text of `cb839b9`, and E8K (Tab,
    G, Escape and Enter posted to the window the overview opens) on that text;
  - then, for decision 14: E14P (the default keys two functions share in the image view's index), and E14 («Apply»
    from Quick search on a moved default key, on a default key disabled by a line of its own, on a default key two
    functions share and on another function's moved default key, then from the overview), at `0727811` and with the
    fix; E9, E8, E, E7 and H at `0727811` and with the fix;
  - then, for decision 15: E15 (another function's moved default key, a default key disabled by a line of its own
    and a dead key's «?_generic» line, each given to «Cycle histogram modes»), E14, E9, E8, E, E7 and H at `283e849`
    and with the fix.
- **The kit**: `.claude/scratch/quick-search-panel-2026-11-29/` with `setup.sh`, `run.sh <tag> <test
  function>`, `patch-qs.py`, `tests-qs.ahk`, `probes/`, and one log per batch in `results/`; its `README.txt`
  lists the batches. The fixes of 2026-11-30 are built by its `mkfix-qs.py` and load-checked by `loadcheck.sh`;
  the fix of finding 8 by `fix/mkfix8.py`, and `fix/runpair.sh` runs a batch at `5ceb8ee` and with that fix; the
  fix of decision 14 by `fix/mkfix14.py`, and `fix/runpair14.sh` runs a batch at `0727811` and with it; the fix of
  decision 15 by `fix/mkfix15.py`, and `fix/runpair15.sh` runs a batch at `283e849` and with it.
- **Not run on Windows**:
  - the timings of finding 3 are Wine's, where the list took 70-330 ms to build;
  - whether Windows shows a second menu for the Menu key in the list;
  - whether the dialog manager hands Shift+Enter and Ctrl+Enter to the hidden default button.
- **Not run at all**:
  - vector drawing mode (small thing c) and the favourites list (b);
  - the drags of omnibox rows, audited with the folders tree.

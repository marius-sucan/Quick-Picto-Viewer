# «Search index» panel audit, 2026-12-07

Scope: `PanelSearchIndex()` (:48767), which builds the panel «Search index» (panel 29) in its two variants, with
everything its controls run, the actions that carry its search on after it closes, and the routes that open it. The
audit covers:

- the controls: the search box and its list of past searches, «X» (`EraseSearchEdit()` :48751), «Search matching
  mode» (Anywhere, Begins with, Ends with, RegEx), «Limit search to» (Full paths, Folder paths, File names, Parent
  folders), «Highlight matching files in the list view mode», «Search next» and «Select matches»
  (`BtnPerformSearchNow()` :48829), «Filter list» (`OpenFilterPanelBTNaction()` :48895), «Cancel», Enter, Escape, and
  the right-click menu (`invokePrefsPanelsContextMenu()` :27678), whose «Dark mode UI» and «Large UI fonts» build the
  panel again;
- what they run: `searchNextIndex()` :40936, `SearchIndexSelectAll()` :48570, `processSearchIndexString()` :40854 and
  `coreSearchIndex()` :40828;
- the actions that go on with the panel's search: F3 and Shift+F3 (:2075-2082), the Find menu's «Search next»,
  «Search previous» and «Erase search criteria» (`InvokeMenuBarFind()` :69975), and the quick-action bar's «Previous
  match», «Next match», «Search» and «Search again» (:41018, :41027);
- the routes in: Ctrl+F3 (:2083-2086), «Search index» in the Find menu, the files list menu and the main menu
  (:72576), the selection menu's «Select by given string» (`SelectFilesSearchIndex()` :48747), the toolbar's «Search»
  (:108009), the «Search» button of the files filter panel (:33550), F8 (`openPreviousPanel()` :27920) and Quick
  search;
- where the search shows afterwards: the highlight in the list views (:87120-87180), the info box (`drawinfoBox()`
  :77790) and the delete panel's box «Skip the files that match the files list search criteria» (:41090-41123).

Line numbers are `quick-picto-viewer.ahk` on `development` at `4cf1e35`, which was also `origin/development` when the
audit ran. The audit changed no code. The fixes, and Marius's `01befc5` between them, move lines: at `bad2800` a line
cited here up to :41019 keeps its number, from :41020 to :42163 it sits 1 number higher, from :42164 to :48601 3
higher, from :48895 to :68974 79 higher, from :68975 to :68978 85 higher, and from :68979 on 91 higher; in the panel's
own code, from :48604 to :48894, the shift varies, so its functions are named instead. `searchNextIndex()` stays at
:40936; `UIgenericComboAction()` is then at :42153, `SearchIndexSelectAll()` at :48573, `EraseSearchEdit()` at
:48770, `PanelSearchIndex()` at :48782, `BtnPerformSearchNow()` at :48872, `askAboutFileSave()` at :66907,
`MenuSearchNextIndex()` at :69053, `MenuSearchPrevIndex()` at :69063, `InvokeMenuBarFind()` at :70066 and
`drawinfoBox()` at :77734.

Eleven findings, a list of small things, a few things seen in passing, and the decisions they need. Each one says how
it was checked: **run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02;
**read** means it follows from the code and was not run. Nothing was run on Windows. Each run carries a tag such as
SA.3: the letters name its batch (listed under «How this was checked»), and the tag marks its lines in the kit's logs.

**Status, 2026-12-07.** Findings 1 to 5 are fixed, on Marius's answers to decisions 1 to 4 (finding 5 needed none):
finding 1 in `c2c393b`, finding 2 in `2f35e31`, finding 3 in `83a2d25`, finding 4 in `4b728fd`, which fixes small thing
a with it, and finding 5 in `772b52d`. Before the fixes all five were run again at `76c239f`, whose
`quick-picto-viewer.ahk` is the audited text, and held as written. The parts only read before were run then too, in
batches FA, FB and FC of a second kit (under «How this was checked»), and held: the bar's two buttons (1), the message
of a stopped «Select matches» (2) and Enter in the untouched box (4). The same runs found that «Subtract» leaving one
file ends as finding 3 does, with no message at all (FB.3); decision 3's answer covers it. Each of the five ends with
what changed and its runs with the fixes. The fixes change part of what findings 6, 7 and 10 and small thing h describe;
each says how.

**Status of findings 6 to 10, 2026-12-07.** All five are fixed, on Marius's answers to decisions 5 and 6 and to
decision 9, which gathers the questions that came with findings 6 to 9 and with their fixes: finding 6 in `f461674`,
finding 7 in `dd66499`, finding 8 in `86383e0`, finding 9 in `eb504a4`, which fixes seen in passing F with it, and finding 10 in
`bad2800`. Before the fixes all five were run again at `01befc5`, Marius's commit after `ef627fd`, which changes only the
braces of one branch of `SearchIndexSelectAll()`, and held as written. The parts only read were run then too, in
batches GI, GZ, GD, GH, GM, GY and GW of a third kit (under «How this was checked»): they held, and finding 7 is wider
than written. Each of the five ends with what changed, its runs at `01befc5` and its runs with the fixes. What
findings 8 and 9 rely on in the combo box (a row picked, its text written, the row selected) was run under Wine only.

**Status of seen in passing B, E and G, 2026-12-07.** All three are fixed, on Marius's answers to decision 10: B in
`e04e210`, E in `411ed96` and G in `7b0d9a0`. Before the fixes all three were run at `5da0362`, in batches HB, HE and
HG of a fourth kit (under «How this was checked»), and held as written; B and G and three of E's four keys had only been
read. Each of the three ends with what changed, its runs at `5da0362` and its runs with the fixes.

## Terms

- **The panel**: «Search index», panel 29 (`AnyWindowOpen=29`). It is a regular panel: while it is open, the main
  window refuses its clicks, keys, menus and toolbar.
- **The two variants**: the **search variant**, titled «Search indexed files», which every route opens except one; it
  has «Search next» (the default button) and «Select matches». The **select variant**, titled «Select files by a given
  string», opened by «Select by given string» as `PanelSearchIndex("select")`; its only action button is «Select
  matches», and its highlight box is greyed out.
- **The box**: the combo box `UsrEditSearch`. **The history**: the past searches it lists, `SearchedStringz`, one per
  line, kept for the session only. **The refill**: the item the box shows selected when the panel opens: the active
  search, or a single space when there is none (:48802).
- **The active search**: `userSearchString`, the text of the last accepted search with its marker. F3, the highlight,
  the info box and the delete panel all read it.
- **The marker**: the prefix `BtnPerformSearchNow()` puts before the text to record the matching mode (:48858-48863):
  «/» for Begins with, «>» for Ends with, «\\>» for RegEx, none for Anywhere.
- **The compiled pattern**: `thisSearchString`, the regular expression `processSearchIndexString()` makes of the active
  search, such as `i)(b1)` for «b1» or `i)^(a)` for «/a».
- **The engines**: `searchNextIndex()` behind «Search next», F3 and Shift+F3; `SearchIndexSelectAll()` behind «Select
  matches».
- **The question**: «Some files are already selected in the list. You can replace the selection, add to it or subtract
  from it, based on the search criteria.», with «Replace», «Add», «Subtract» and «Cancel» (:48583). It comes up when
  more than two files are selected.
- **The save question**: `askAboutFileSave()` (:66828), «The currently modified image is about to be discarded …
  Would you like to save the current image?». It comes up only when the image is modified and holds more than two
  undo levels (more than one with «Attempt to minimize memory usage», any with undo levels turned off).
- **The bar**: the quick-action bar, `CreateTempGuiButton()` (lib/module-interface.ahk:2193), a row of buttons at the
  bottom of the viewport, shown in the touch screen mode only. After a search it offers «Previous match», «Next match»
  and «Search»; after a search with no match, «Search again».

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | F3, Shift+F3, the Find menu's «Search next» / «Search previous» and the bar's «Next match» / «Previous match» load the next match over unsaved image edits without the save question; the edits and their undo levels are lost | high | run | **fixed**, `c2c393b` |
| 2 | «Select matches» says «The files selection is unchanged.» after it has dropped the selection | medium | run | **fixed**, `2f35e31` |
| 3 | «Select matches» with exactly one match selects nothing, leaves the focus where it was, and says «No files are currently selected» | medium | run | **fixed**, `83a2d25` |
| 4 | The untouched box holds a space: «Search next» and «Select matches» search for it, and every file whose path holds a space gets selected | medium | run | **fixed**, `4b728fd` |
| 5 | A refused search (an invalid RegEx, no criteria) discards the active search, and «Cancel» keeps the changed mode and limit | low | run | **fixed**, `772b52d` |
| 6 | The info box goes on reporting «File matched search criteria» after «X» and «Erase search criteria» (after a refused search too, until `772b52d`), and shows the compiled pattern | low | run | **fixed**, `f461674` |
| 7 | A search whose text reads as the number zero («00»; «0» and «000» by the same rule) counts as no search for the menus, the refill, the highlight and the delete panel, and «Ends with» on such digits finds nothing | low | run | **fixed**, `dd66499` |
| 8 | The history lists entries twice and loses a text that ends an earlier entry | low | run | **fixed**, `86383e0` |
| 9 | Past searches keep their markers, which the panel never explains; under another mode a picked entry changes meaning or finds nothing | low | run | **fixed**, `eb504a4` |
| 10 | «X» on an empty box erases the whole history without asking; the menus' «Erase search criteria» does it after any one-letter search | low | run | **fixed**, `bad2800` |
| 11 | «Large UI fonts», «Dark mode UI» and F8 bring the select variant back as the search variant, and the typed text is lost | low | run | open |

---

## 1. F3, Shift+F3 and the bar load the next match over unsaved edits without the save question

The usual ways to another image in the image view ask first: the Right arrow (`NextPicture()` :12806 →
`coreNextPrevImage()` :12683, which asks at :12687), and the panel's own «Search next» (`BtnPerformSearchNow()` asks
at :48832). `searchNextIndex()` (:40936) never asks. It sets `currentFileIndex` to the match (:41024) and the display
loads it; `ResizeImageGDIwin()` calls `terminateIMGediting()` for any new path (:77434), which disposes of the edited
bitmap and every undo level (:17082-17098). The edits go without a word.

Six routes reach `searchNextIndex()` without the panel: F3 and Shift+F3 (`MenuSearchNextIndex()` :68974,
`MenuSearchPrevIndex()` :68978, from :2075-2082), the Find menu's «Search next» and «Search previous» (:69983-69984),
and the bar's «Next match» and «Previous match», which `tempBtnGuiClick()` (lib/module-interface.ahk:2290) calls the
same two functions for. The bar shows these buttons after every successful search (:41027), right where the user would
tap next.

Run, SA (six files, the image view, three «Invert colours» on a1.png):

- SA.1: `currentImgModified=1 undoLevelsRecorded=4 UserMemBMP valid=1`.
- SA.2, the control: `NextPicture()` raises «Save image: … and another image will be loaded»; answered «Cancel», the
  image stays with its four undo levels.
- SA.3: a search for «b» on file names, then F3's `MenuSearchNextIndex()`: no box (`boxes raised: 0`), the log shows
  `terminateIMGediting(0) currentFileIndex=3 imgIndexEditing=1 currentImgModified=1 undoLevelsRecorded=4`, and then
  `idx=3 <pv\b1.png> currentImgModified=0 undoLevelsRecorded=0 UserMemBMP valid=0`.
- SA.5: the same with Shift+F3's `MenuSearchPrevIndex()` on b1.png, edited again: lost the same way.
- SA.7: the panel's «Search next» on b2.png, edited: «Save image: … and the files index search will be performed»;
  answered «Cancel», the panel stays open and the edits stay.

The bar's two buttons were read, not run: they call the very functions SA.3 and SA.5 ran.

Fix direction: ask as `coreNextPrevImage()` does, when the image view is shown (`thumbsDisplaying!=1`):
`If askAboutFileSave(" and another image will be loaded") Return`. In `MenuSearchNextIndex()` and
`MenuSearchPrevIndex()` that covers F3, Shift+F3, the Find menu and the bar, and leaves the panel's route, which has
asked already (:48832), as it is. Inside `searchNextIndex()` it would also cover any later caller, but the panel's
route and the wrap-around call (:41011) would reach the question a second time; whether `askAboutFileSave()`'s
300 ms reuse of its last answer (:66835) spares the user that is not checked. Decision 1.

**Status: fixed in `c2c393b`**, on Marius's answer to decision 1. `MenuSearchNextIndex()` and `MenuSearchPrevIndex()`
ask «… and another image will be loaded» before the search, as the Right arrow does: in the image view only, and only
while a search is active. That covers F3, Shift+F3 and the bar's two buttons, which were run, and the Find menu's two
items and Quick search, which call the same two functions (read). With no active search F3 opens the panel, whose
«Search next» asks, so there is one question in all. «Save» opens the save panel and the search does not run, as with
every other caller of `askAboutFileSave()`; «Cancel» keeps the image; «Discard» searches.

Runs at `76c239f`, before the fix (FA, with the bar's own buttons pressed): no box on any route, and the edits lost each
time (FA.1, FA.2, FA.4, FA.5); F3 with no active search raised one box in all, the panel's (FA.3). Runs with the fixes:

- SA.3 and SA.5: the box, answered «Cancel»; a1.png keeps its edits.
- FA.1, F3 answered «Discard»: b1.png loads.
- FA.2, Shift+F3 answered «Save»: the save panel opens (`AnyWindowOpen=35`), b1.png keeps its four undo levels, and no
  search runs.
- FA.3, F3 with no active search: one box in all, the panel's.
- FA.4, the bar's «Next match» answered «Cancel»: the image is kept; FA.5, its «Previous match» answered «Discard»:
  c2.png loads.
- In the thumbnails nothing is asked: F3 goes to the next «b» (SI.3, FI.3).

One case asks needlessly (read): in a file's pages list, where `searchNextIndex()` refuses any search
(`warnFramesActionPrevented()`), F3 or Shift+F3 over an edited image with a search still active now asks first, then
refuses; nothing is lost.

---

## 2. «Select matches» says the selection is unchanged after it has dropped it

`SearchIndexSelectAll()` drops the selection before it looks for matches whenever it is to replace it: when the user
answers «Replace» to the question, and when no question was asked (:48597-48604). Two selected files get no question
(:48581, `markedSelectFile>2`), so they are dropped this way too. When nothing matches, the message is built from the
count of matches alone (:48623): «No matches found for: … The files selection is unchanged.» (:48630). A search
stopped after the drop says «User abandoned the search.» followed by the same «unchanged» (:48628) (read).

Run, SB (seven files, the thumbnails):

- SB.1: a1, a2 and b1 selected; «zzz», «Select matches», the question answered «Replace»: «No matches found for: zzz |
  The files selection is unchanged.», and `markedSelectFile=0 selected=[]`.
- SB.2: a1 and a2 selected; «zzz», «Select matches»: no question, the same message, `selected=[]`.

Fix direction: tell the outcome from the selection, not from the matches: count the selected files before and after,
or say «The files selection was dropped.» when the replace emptied it. Decision 2.

**Status: fixed in `2f35e31`**, on Marius's answer to decision 2: the selection is kept. `SearchIndexSelectAll()` drops
it at the first match instead of before the search, so a search with no match, or one stopped before a match, leaves it
as it was, and «The files selection is unchanged.» is true.

Runs at `76c239f`, before the fix: SB.1 and SB.2 as above; FB.1, a1, a2 and b1 selected, «zzz», «Replace», the search
stopped at the first entry: «User abandoned the search. | The files selection is unchanged.», and `selected=[]`. The kit
stops the search with a patch of the loop (`tsForceAbort`), not with Escape. Runs with the fixes: SB.1, SB.2 and FB.1
keep the selection, with the same messages. FB.2, stopped after c1.png matched: «The files selection was altered.» and
`selected=[]`: the drop came with that first match, and a lone c1.png is not kept (finding 3).

---

## 3. «Select matches» with exactly one match selects nothing

QPV keeps no selection of a single file: `getSelectedFiles(0, 1)`, which `updateFilesSelectionInfos()` calls after the
loop (:48625), clears a lone selected entry and counts zero (:40646-40652). With a single match, the match is selected
and then cleared. `SearchIndexSelectAll()` then moves to the next selected file, `navSelectedFiles(1)` (:48631-48632),
which finds none and says «No files are currently selected» (:40793). The focus stays where it was, so the user is not
even shown which file matched.

Run, SB.3: nothing selected, the focus on a1.png, «c1», «Select matches»: «No files are currently selected»,
`markedSelectFile=0 selected=[]`, the focus still on a1.png.

Fix direction: when the selection ends with a single file, focus it and say so («One file matched the search
criteria; it is now the focused file.»). Decision 3.

**Status: fixed in `83a2d25`**, on Marius's answer to decision 3: the file is focused, also when «Subtract» leaves a
single file. With «Replace», or with no question, and one match, the match becomes the focused file (in the image view
it loads), with «One file matched the search criteria. It is now the focused file.» When «Subtract» leaves one file,
that file is focused, with «One file remains. It is now the focused file.» The «E» quick select
(`QuickSelectFilesSameFolder()`), which runs the same code as `SearchIndexSelectAll("quick")`, is left as it was.

Runs at `76c239f`, before the fix: SB.3 as above; FB.3, a1, a2 and b1 selected, «a» on file names, «Subtract»:
`selected=[]`, no message, the focus on a1.png; FB.4, the same three, «c1», «Replace»: «No files are currently
selected»; FB.5, the image view, «d1»: the same, the focus on a1.png. Runs with the fixes: SB.3 and FB.4 focus c1.png,
and FB.5 focuses and shows d1.png, with the first message; FB.3 focuses b1.png, with the second. FQ, the «E» quick
select (the three files of a folder, a «Replace», a folder of one file), logs the same lines before and after.

---

## 4. The untouched box holds a space, and «Search next» and «Select matches» search for it

With no active search the box is filled with `A_Space` (:48802) and its list built as `` SearchedStringz "`n" this
"`n`n" `` (:48807), so the box opens holding one space, selected. `BtnPerformSearchNow()` trims only «|» from the text
(:48845), so the space is a valid search: `userSearchString` becomes « » and the compiled pattern `i)( )`. Every file
whose full path holds a space matches, and in the touch screen mode the bar then offers «Next match».

Run, SC (five files; two of them in «Holiday One», three in «Plain»):

- SC.1: the panel opened with the box `< >` (1 character); «Search next» pressed at once, from p1.png: the focus went
  to `pv\Holiday One\h1.png`, with `userSearchString=< > thisSearchString=<i)( )>`.
- SC.2: «Select matches» at once: both files of «Holiday One» selected, «First selected element index: 1 | 2 total
  images selected».
- SC.3: the select variant, «Select matches» at once: the same two files selected.
- SC.4: the history now holds a space entry.

A space can be a real search: «File names» with « » finds the names that hold a space. What is wrong is the space the
panel puts there itself. Enter in the untouched box does the same as SC.1, since «Search next» is the default button
(read; SJ.6 shows Enter running «Search next»).

Fix direction: refill with an empty text when there is no active search, and drop the extra blank row (small thing a).
Decision 4.

**Status: fixed in `4b728fd`**, on Marius's answer to decision 4: an empty box only. With no active search the box opens
empty and no row of its list is preselected; an empty box gets «WARNING: no valid search criteria were given.», and the
panel stays open. A typed « » still searches. The list is the history alone, with the active search added and
preselected when there is one, so the blank row of small thing a is gone too.

Runs at `76c239f`, before the fix (FC): the box `< >`, its row preselected, with no history (`<>< >`) and with one
(`<a1><b1>< >`); Enter in the untouched box went to `pv\Holiday One\h1.png` (FC.1); the select variant selected the
two files of «Holiday One» (FC.5); with an active search and no history the list was `<><b1>` (FC.4). Runs with the
fixes: the box `<>` with no row preselected, and the list empty (FC.1) or `<a1><b1>` (FC.2, SF.1). Enter (FC.1),
«Search next» (SC.1), «Select matches» (SC.2) and the select variant's «Select matches» (FC.5) give the warning and keep
the panel open, and no space enters the history (SC.4, FC.6). An active search is listed and preselected as before:
`<a1><b1><b1>` (FC.3, finding 8's duplicate), and `<b1>` with no history (FC.4).

---

## 5. A refused search discards the active one, and «Cancel» keeps the changed mode and limit

`BtnPerformSearchNow()` first copies «Search matching mode», «Limit search to» and the highlight box into their
globals (:48836-48838), empties the active search (:48842) and writes the highlight setting to the INI (:48843); only
then does it check the text. An invalid RegEx (:48867-48868) or a text with no criteria leaves the panel open with a
warning (:48892), and the active search is gone. «Cancel» closes the panel without putting anything back.

Run, SI (five files, the thumbnails):

- SI.0: «b» searched, the active search `<b>`.
- SI.1: the panel again, RegEx mode, «File names», «(b», «Search next»: «WARNING: The regular expression you provided
  is invalid.», the panel still open, `userSearchString=<>`, `what=3 pos=4`.
- SI.2: «Cancel»: still `userSearchString=<>`, and `what=3 pos=4`: the next opening shows RegEx and «File names».
- SI.3: F3 opens the panel (`AnyWindowOpen=29`) instead of going to the next «b».

The highlight in the list views and the delete panel's skip box go with it, and the info box keeps the old match line
(finding 6).

Fix direction: read the controls into locals, check them, and assign the globals only when the search is accepted.

**Status: fixed in `772b52d`**, as the fix direction says. `BtnPerformSearchNow()` reads the box, «Search matching
mode», «Limit search to» and the highlight box into local variables; the globals, the highlight's INI value and the
active search change only when the search is accepted. A refused search keeps the active one, and «Cancel» leaves
everything as it was before the panel opened.

Runs at `76c239f`, before the fix: SI as above. FI: «b» active on file names, then «||» (no criteria) with «Begins
with», «Folder paths» and the highlight box unticked: `userSearchString=<>`, `what=2 pos=2`, `markSearchMatches=0` and
the INI at 0 (FI.1), all kept after «Cancel» (FI.2), and F3 opened the panel (FI.3); the select variant's refused RegEx
«(a» left `pos=4` (FI.4). Runs with the fixes: SI.1 and SI.2 keep `userSearchString=<b> what=1 pos=1`, and F3 goes to
b2.png (SI.3); FI.1 and FI.2 keep `<b>`, `what=3 pos=1`, the highlight at 1 and the INI at 1, and F3 goes to b2.png
(FI.3); the select variant keeps them too (FI.4). An accepted search still sets them: FJ.1, «b» with «Begins with»,
«File names» and the highlight box unticked, gives `userSearchString=</b> what=3 pos=2 markSearchMatches=0` and the INI
at 0, and the panel opens again with them (FJ.2), as at `76c239f`.

---

## 6. The info box reports «File matched search criteria» for a search that is gone

The detailed info box (`showInfoBoxHUD=2`) tests the compiled pattern alone (:77790-77791); every other reader also
requires the active search. Three routes empty the active search and keep the compiled pattern: «X» and the menus'
«Erase search criteria» (`EraseSearchEdit()` :48761), and a refused search (finding 5, :48842). After them the info
box goes on saying that the shown file matched. It also prints the compiled pattern, `i)(b1)`, where the user typed
«b1».

Run, SG (the image view, `showInfoBoxHUD=2`, the kit logs the info box line):

- SG.1: after «b1»: `File matched search criteria: i)(b1) [userSearchString=<b1>]`.
- SG.2, after «X»; SG.3, after «Erase search criteria»; SG.4, after an invalid «(b» and «Cancel»: the same line, with
  `userSearchString=<>`.
- SG.5, after a files filter: `thisSearchString` was emptied and the line is gone, so filters are not affected.

The search with no match empties the active search and keeps its pattern too (:41019), but that pattern matches no
file, so it shows nothing (read).

Since `772b52d`, the fix of finding 5, a refused search keeps the active search, so two routes are left. With the fixes,
SG.4 logs the line with `userSearchString=<b1>`, the search still active, while SG.2 and SG.3 log it as above.

Fix direction: empty `thisSearchString` along with `userSearchString` at :48761 and :41019 (the third site, :48842, is
gone since `772b52d`), or test the active search in `drawinfoBox()`; and print the active search, not the pattern.

**Status: fixed in `f461674`**, on Marius's answers (decision 9): the info box tests the active search. `drawinfoBox()`
shows «File matched search criteria» only while a search is active, as the highlight and the delete panel already
require, and prints the active search as the warnings show it («b1», «/a») instead of the compiled pattern. That
covers every route that drops the active search and keeps the pattern: «X», «Erase search criteria», a search with
no match, and the «Already seen» files filter (read: `coreSetFilesFilteru()` drops the active search, and
`retrieveAlreadySeenImageFromCurrentList()` does not empty the pattern). «X», the menu item and a search with no
match also redraw the info box (`SetTimer, dummyRefreshImgSelectionWindow, -50`, as `ToggleInfoBoxu()` does), so the
old line does not stay on screen.

Runs at `01befc5`, before the fix (SG, GI): SG.1 to SG.5 as above; GI.1, a search with no match keeps its pattern,
which matches no file, so nothing shows; after «X» (GI.3), the menu item (GI.4) and a search with no match that
follows a match (GI.5) the info box was not redrawn (`drawinfoBox ran 0x`), so the old line stayed on screen; in the
thumbnails «X» redrew it with the stale line (GI.6). Runs with the fixes: the line reads `File matched search
criteria: b1` (SG.1, GI.2); after «X», the menu item and a search with no match the info box is redrawn at once
(`ran 1x`) without the line (`its search line evaluated 0x`: SG.2, SG.3, GI.3 to GI.5), in the thumbnails too
(GI.6); a refused search keeps the search and its line (SG.4); a files filter as before (SG.5). The redraw after a
search with no match leaves its warning on screen, since it pushes only the info box's layer: GL logs every layered
window push, and with the fixes `CreateOSDinfoLine -> hGDIinfosWin` (the warning) comes first, then
`additionalHUDelements -> hGDIselectWin` (the redraw), and 1.2 s later the warning is still up; at `01befc5` the same
without the redraw.

---

## 7. A search for «00» (or «0», «000») counts as no search

A text that reads as a number is a number to AutoHotkey, so «00» is false in `If userSearchString`. `searchNextIndex()`
and `SearchIndexSelectAll()` work with it, since `processSearchIndexString()` tests `inputu!=""` (:40873), but twelve
sites test the active search for truth:

- the Find menu hides «Search next», «Search previous» and «Erase search criteria» (:69981), and Quick search does not
  list them (:73765);
- the refill shows a space instead (:48802); since `4b728fd` (finding 4) an empty box, the history still listing «00»
  (SH.3 with the fixes: the box `<>`, the list `<00>`);
- the highlight is off in every view of the thumbnails and in their status bar (:87120, :87141, :87176, :88435;
  :87533);
- the delete panel turns off and greys out «Skip the files that match the files list search criteria» (:41090,
  :41122), and its two loops would not skip the matches anyway (:34524, :41405).

Only the Anywhere mode is affected: the other modes put a marker before the digits. Searching «00» or «000» for
numbered files such as IMG_0001 is plausible.

Run, SH (a00.png, b100.png and three others):

- SH.1: «00» found a00.png; `(userSearchString ? 1 : 0)=0`.
- SH.2: the Find menu, built: «Search index», «Search and replace», «Find duplicate images», «Keywords indexer»,
  «Define index filter(s)»: no «Search next».
- SH.3: the panel reopened with the box `< >`.
- SH.4: the delete panel: the skip box disabled.
- SH.5, the control, «a00»: the Find menu has «Search next», «Search previous» and «Erase search criteria».

«0» and «000» were not run; they read as zero by the same rule (read).

Fix direction: test `userSearchString!=""` at those twelve sites. Two tests by length are related: the thumbnails
options panel greys out its «matching search query» box for any one-character search (:45229), and the list view
message mentions the highlight only from two characters (:74323).

**Status: fixed in `dd66499`**, on Marius's answer (decision 9). The twelve sites test for an empty string
(`userSearchString!=""`, `=""`), and so does a thirteenth found while confirming: `processSearchIndexString()` tested
the «Ends with» text with `If thisFilter` (:40866), so «Ends with» on «0» or «00» kept the bare digits as the
pattern, which `coreSearchIndex()` rejects (`If !givenRegEx`), and found nothing at all. «Only the Anywhere mode is
affected» above is wrong in that. The two tests by length go too: the thumbnails options panel enables its
«matching search query» box, and the list view message names the highlight, whenever a search is active, one
character included.

Runs at `01befc5`, before the fix (SH, GZ, GD, GY, GW): «0» and «000» as «00», no «Search next» in the Find menu and
the box reopened empty (GZ.1, GZ.2); Quick search listed no «Search next» for «00» (GZ.6), but did for «a00» (GZ.8);
for «00» no highlight in any of the four list modes nor in the status bar (GZ.7, GW), for «a00» one in each (GZ.8,
GY.1); the delete panel greyed out its skip box (SH.4, GD.1), and its two loops, with the box ticked by the kit,
removed the entries of a00.png and b100.png (GD.1, «Remove file entries from the list») and deleted the files
(GD.3, «Delete selected files»), where «a00» kept a00.png (GD.2); «Ends with» «00» and «0» on folder paths found
nothing, though `pv\x00` and `pv\s0` end with them (GZ.3, GZ.4), where «x00» found f1.png (GZ.5); the options panel
greyed out its box for «0» and for «a» (GY.4, GY.5); the list view message left out the highlight for «a» (GZ.10)
and named it for «00» (GZ.7), whose matches it did not mark. Runs with the fixes: the Find menu, Quick search and the
refill have «00», «0» and «000» (SH.2, SH.3, GZ.1, GZ.2, GZ.6); the three matches of «00» are marked in each list
mode, and the focused one in the status bar (GZ.7, GW); the skip box is enabled, and both loops skip a00.png and
b100.png: «Skipped files: 2 | 1 out of 3 selected files deleted» (SH.4, GD.1, GD.3); «Ends with» «00» and «0» find
f1.png and g1.png (GZ.3, GZ.4); the options panel's box is enabled for «0» and «a» (GY.4, GY.5), and the message
names the highlight for «0» and «a» (GZ.9, GZ.10).

---

## 8. The history lists entries twice and loses a text that ends an earlier one

Two causes, both in the history code (:48784, :48807, :48875-48879):

- The refill is added to the list after the history, which already holds the same text, so the active search is listed
  twice at every opening. And the panel trims the history's last line break at each opening (:48784), while the test
  for a known entry looks for the text followed by a line break (:48875): the newest entry is never found, so searching
  it again adds it again.
- The test looks for the text anywhere in the history, not for a whole line, so «cat» is taken as known when «bobcat»
  is in the history, and never added. The test also ignores case: right for plain text, which the search matches
  without case too, but a RegEx entry that differs from an earlier one only by case, such as «\\>\\d+» after
  «\\>\\D+», counts as known the way «cat» does after «bobcat» (read).

Run, SD:

- SD.1: after «a1», the list `<a1><a1>`.
- SD.2: after «Search next» again with the refilled «a1», `<a1><a1><a1>`.
- SD.4: after «bobcat», «zz» and «cat», the history holds `a1|a1|bobcat|zz`: «cat» is missing.

Fix direction: test for the whole line, `` InStr("`n" SearchedStringz "`n", "`n" userSearchString "`n") ``, and leave the
refill out of the list when the history already holds it.

**Status: fixed in `86383e0`**, on Marius's answers (decision 9): whole lines, case ignored for every entry, and the
active search on its own row. `BtnPerformSearchNow()` adds a search when no whole line of the history equals it
without regard to case, and keeps the history without a leading or trailing line break, so the panel no longer trims
it at each opening. `PanelSearchIndex()` lists the history once, preselects the active search's own row (`Choose`),
and appends the active search only when the history lacks it; the row is found as text, so «0» is not taken for
«00». By Marius's choice a RegEx that differs from an earlier one only by case is still not added (GH.2).

Runs at `01befc5`, before the fix: SD as above; GR.1, «a1», «b1», «c1» and «b1» again: the list `<a1><b1><c1><b1>`,
its last row preselected; GH, «\\>\\D+» after «\\>\\d+» and «zz»: the history `\>\d+|zz`, the list
`<\>\d+><zz><\>\D+>`. Runs with the fixes: SD.1 and SD.2 list «a1» once, and SD.4 ends with the history
`a1|bobcat|zz|cat`; GR.1 lists `<a1><b1><c1>` with «b1» preselected (row 1, counted from 0), and GR.2 keeps «00» and
«0» apart and preselects «0» (row 4); the active search is listed once in SF.2, SI.1, FC.3 (preselected), FI.1 and
FJ.2, and SP.3, with no active search, lists «c» once where the history had taken it twice; GH.2 still `\>\d+|zz`, as
chosen.

---

## 9. Past searches keep their markers, and under another mode they change meaning or find nothing

The refill and the history show the active search with its marker («/a», «>png», «\\>^b\\d»), which the panel's text
never mentions. «Search matching mode» opens on the last mode used, and picking a past entry does not change it
(for panel 29, `UIgenericComboAction()` :42152 only adds Ctrl+Backspace editing). `BtnPerformSearchNow()` then reads the entry under the mode
shown (:48848-48863):

- under Anywhere, Begins with and Ends with, every «\\>», «/» and «>» is removed: a past RegEx is searched as plain
  text, and a past Begins with or Ends with search becomes the mode shown;
- under RegEx, only a leading «\\>» is removed (96f335b), so a past «/a» or «>png» becomes a pattern with a literal
  «/» or «>», which no path holds.

Run, SE (a1, a2, b1, b2 and xa.png):

- SE.1: Begins with, «File names», «a»: the active search `/a`.
- SE.2: reopened (box «/a»), the mode set to RegEx, «Search next»: «No indexed file matched the search criteria:
  \\>/a».
- SE.4: «^b\\d» searched as RegEx; reopened, the mode set to Anywhere: «No indexed file matched the search criteria:
  ^b\\d» (pattern `i)(\^b\\d)`).
- SE.5: «/a» picked under Anywhere: the focus went to xa.png, which does not begin with «a».

The warning shows the marker too: «\\>/a».

Fix direction: decision 5 (follow the marker, or show entries without it).

**Status: fixed in `eb504a4`**, on Marius's answer to decision 5: picking sets the mode. Picking a row of the list
switches «Search matching mode» to the row's mode («Anywhere» for a row without a marker) and leaves the text without
its marker in the box; a mode chosen after that decides the search (`UIsearchIndexEntryPicked()`, run by the box's
`UIgenericComboAction()`). A marker typed at the start of the box sets the mode when searching, in every mode
(`stripSearchIndexMarker()` in `BtnPerformSearchNow()`), so a past RegEx's «\\>» is no longer a case apart. The box
opens with the active search without its marker, beside its mode, with its row highlighted in the list. The list
keeps the markers, and the panel's text explains them in Marius's words: «Prefixes in the list: / begins with, >
ends with, \\> RegEx.» A marker alone («/», «>» or «\\>») is no search criteria; before, «Begins with» took «/» alone
as a search for «/» (read), and RegEx took «\\>» alone as «ends with \\» (SN.1).

AutoHotkey's `GuiControlGet` on a combo box does not return what the box shows: with a row selected it returns that
row, and with none, a row equal to the box's text without regard to case (run under Wine in a probe). So, on Marius's
answer (decision 9), `BtnPerformSearchNow()` reads the box as shown (`GuiControlGet, …, Text`), and a pick counts
only when the selected row equals the box's text: typing while the list is dropped down, which selects the first row
that starts with the text typed, leaves the mode alone (GM.7). The same read fixes seen in passing F.

Runs at `01befc5`, before the fix: SE as above; GM.2, the panel reopens with the box «/a» and the list `<b></a></a>`,
its last row selected, and the row «/a» picked after the mode was set to Anywhere leaves the mode, and «Search next» from b2.png lands on xa.png; GM.4, the row «b» picked under «Begins with»: the mode
stays; GM.5, «>png» typed under Anywhere: `userSearchString=<png>`. Runs with the fixes: SE.2 opens with the box «a»
and «Begins with» (the test then sets RegEx, so the search is RegEx «a»: a2.png); SE.5, «/a» typed under Anywhere, is
a «Begins with» search (a1.png); GM.2, the panel reopens with the box «a», «Begins with» and the list `<b></a>`, its
row «/a» selected (row 1), and the row picked again under Anywhere sets «Begins with», and «Search next» from b2.png
lands on a1.png; GM.3, the mode set to Anywhere after the pick: xa.png; GM.4, the row «b» picked under «Begins
with» sets Anywhere; GM.5, «>png» typed under Anywhere: `userSearchString=<>png>`, «Ends with»; GM.6, Down in the
closed box picks the highlighted row «>png» and sets «Ends with»; GM.7, «/» typed under «Ends with» with the list
dropped down leaves the mode, and the «a» after it, which makes the box equal the row «/a», sets «Begins with»; SN.1,
«\\>» alone under RegEx: «WARNING: no valid search criteria were given.», the panel still open; FJ.2 opens with the
box «b» and «Begins with».

---

## 10. «X» on an empty box erases the whole history; the menu item does it after a one-letter search

`EraseSearchEdit()` (:48751) is both «X» and the Find menu's «Erase search criteria» (:69985). It closes the panel,
empties the active search and, when the box held fewer than two characters, the whole history (:48759-48760), with no
question:

- «X» on a box with no active search: the box holds the refill's single space (finding 4), one character, so the history
  goes. Since `4b728fd` the box is empty, still fewer than two characters, and the history goes the same way (SF.1 with
  the fixes: the box `<>`, then `SearchedStringz=<>`). The «X» sits right of the box, the way every other panel places
  an «X» that only clears its field (:43397, :48055, :92150, :95754, :96255, :97819).
- From the menu the panel is closed, so `UsrEditSearch` still holds whatever the panel last read: the text of the last
  search. After a search of one character the menu item erases the history; after a longer one it keeps it.

Run, SF:

- SF.1: history «a1», «b1», no active search, «X»: the panel closed, `SearchedStringz=<>`.
- SF.2: the same with «b1» active: the panel closed, the history kept, the active search gone.
- SF.3: «a1» then «c» searched, then «Erase search criteria»: `SearchedStringz=<>`.
- SF.4: «a1» then «b1», then «Erase search criteria»: the history kept.

The rule is in the oldest version of `EraseSearchEdit()` that git shows (8687372, v5.6.0); the menu's case came with
the box's own variable in ed7a1a1, before which the test read the files filter's text. Decision 6.

**Status: fixed in `bad2800`**, on Marius's answer to decision 6: «X» keeps its job, and nothing erases the history.
`EraseSearchEdit()` closes the panel and drops the active search; it no longer reads the box nor empties
`SearchedStringz`, so the history lasts until QPV closes. Runs at `01befc5`: SF as above. Runs with the fixes: SF.1
and SF.3 keep the history (`a1|b1`, `a1|c`); SF.2 and SF.4 as before.

---

## 11. The select variant comes back as the search variant

`createSettingsGUI(29, A_ThisFunc)` (:48785) records `PanelSearchIndex` as the panel's function, without the
«select». «Large UI fonts» and «Dark mode UI» close the panel and call it again with no argument
(`openPreviousPanel("forced")` :75213, :75273; `%thisFunc%()` :27925), and so does F8. The select variant comes back
as «Search indexed files», with «Search next» as its default button. The typed text is lost as well: the panel is built
from the globals, and the box is not read first.

Run, SJ (the thumbnails):

- SJ.1: the select variant, «zz1» typed.
- SJ.2: «Large UI fonts»: «Search indexed files», the box `< >`.
- SJ.3: «Dark mode UI»: the same.
- SJ.4: the select variant closed, then F8 (`openPreviousPanel()`): «Search indexed files».

The lost text is the class of finding 6 of customize-toolbar-panel-audit-2026-12-01.md (open); the files filter panel
alone has a rebuild that keeps its fields (`PanelEnableFilesFilter("rebuild")`).

Fix direction: record `SelectFilesSearchIndex` as the function for the select variant.

---

## Small things

✅ marks a fixed one.

a. ✅ **The list shows a blank row.** The list is built from the history with a line break before it (:48807): with an
empty history, the list is a blank row and the refill's space (run, SC.1: `<>< >`); with past searches, the space
comes last as an empty-looking row (SF.1: `<a1><b1>< >`). Fixed in `4b728fd` with finding 4: the list is the history
alone, with the active search added when there is one (with the fixes: FC.2 and SF.1 `<a1><b1>`, FC.4 `<b1>`).

b. **«Select matches» turns the highlight off for the session.** The search variant shows «Highlight matching files in
the list view mode» ticked beside «Select matches», but that button sets `markSearchMatches := 0` (:48888) after the
INI has received the box's state (:48843). The matches are not highlighted, F3 goes on with the same text, and the next
opening reads the INI again (:48783) (run: `markSearchMatches=0` after SB.1 and SC.2; the INI side read).

c. **Enter does nothing in the select variant.** Its «Select matches» is not a default button (:48814; the search
variant's «Search next» is, :48818), and the panel's Enter handler acts on list views only
(`externalinvokedSettingsContextMenu()` :25923). Run: SJ.5, «b» and Enter: the panel stays open, nothing selected;
SJ.6, the same in the search variant: «b» searched.

d. **«Cancel» at the question also drops the active search.** `SearchIndexSelectAll()` empties both search variables
when the question is cancelled (:48587); the search that was active before the panel opened is gone too (run, SB.5:
«b2» active, «d», «Cancel»: the selection kept, `userSearchString=<>`).

e. **«Filter list» with two files leaves no panel.** The panel opens from two files (:48775), the files filter from
three (:33474). «Filter list» closes the search panel first, then the filter panel refuses (run, SK: «WARNING:
Insufficient files are currently indexed.», `AnyWindowOpen=0`).

f. **Three «|» in a row match every file.** `StrReplace(…, "||", "|")` makes one pass (:48844), so «a1|||zz» becomes
«a1||zz», whose empty alternative matches any path (run, SN.2: all six files selected).

g. **«No indexed file matched» when the matches are missing on disk.** With «Skip dead files» on, the image view skips
the matches whose file is gone (:40986-40996), and when all are gone it says that no indexed file matched and drops
the active search (:41017-41019) (run, SP.2: c1.png and c2.png deleted from disk, «c» on file names).

h. **«Select matches» rarely tells how many files it selected.** On success it moves to the next selected file
(:48632) and says nothing; only when that wraps does the count show, through `jumpToFilesSelBorderFirst()` (run: SC.2
«First selected element index: 1 | 2 total images selected»; SP.1 no message). After «Add» or «Subtract» it moves
nowhere and says nothing (:48631). The «Searching the index…» line stays on screen for the message time after the
search ended (:48635) (read). Since `83a2d25` (finding 3), a single match, and a single file left by «Subtract», are
focused, with a message that says so.

i. **A search with no match ends differently by button.** After «Search next» the active search is dropped (:41019);
after «Select matches» it stays (run: SD for the first, SB.1 `userSearchString=<zzz>` for the second), so F3 then
runs the failed search again.

j. **The panel's text speaks of «|» and the wildcards in RegEx mode too.** «Use | as the OR operator. Wildcards ? and
* are supported as well.» (:48805) stays the same under RegEx, where «?» and «*» are quantifiers (read).

k. **Shift+F3 with no search opens a panel that searches forward.** `searchNextIndex(-1)` with no active search opens
the panel (:40941-40945), whose only search button is «Search next» (read).

---

## Seen in passing

✅ marks a fixed one.

- **A. The wildcard «?» is one character or none.** Small thing 16.2 of files-filter-panel-audit-2026-11-20.md (open)
  holds for this panel too, and on both list types: the panel always compiles «?» to `.?` (`JEE_StrRegExLiteral()`
  :33358), also on database lists, where the files filter takes it as exactly one (read).

- ✅ **B. The main menu's «Search index» shows F3.** That key runs «Search next», which opens this panel only while no
  search is active (:72576 against :2075-2078). Listed in custom-keys-panels-audit-2026-11-30.md among the pairs «the
  same, with a difference». Run, HB at `5da0362`: the main menu reads «Searc&h index» with F3 in the image view and in
  the thumbnails (HB.1, HB.4), the Find menu reads it with Ctrl+F3, the key probe gives `F3=MenuSearchNextIndex
  ^F3=PanelSearchIndex`, and F3 with «b» active went to b2.png with no panel (HB.3). Fixed in `e04e210` (decision 10):
  the main menu shows Ctrl+F3 (:72667), as the Find menu and the files list menu do. HB with the fix: Ctrl+F3 in both
  views; F3 unchanged.

- **C. «IMAGE DETAILS» and «THUMBNAILS» mark search matches in a file's pages list.** «COMPACT» and «FILE DETAILS»
  test `listedFrames=0` before the mark; the other two do not (:87176, :88435 against :87120, :87141). A search set
  before the pages list opened marks every page or none, since they share the file's path (read).

- **D. Entries of deleted files are searched with their marker.** An entry deleted in QPV reads «||C:\…»
  (:40242). «Begins with» on full or folder paths never finds it; «Search next» lands on it in the thumbnails, and in
  the image view with «Skip dead files» off, while `navSelectedFiles()` skips such entries (:40805) (read).

- ✅ **E. Ctrl+Left, Ctrl+Right, Ctrl+Home and Ctrl+End move over unsaved edits without the save question too.**
  `navSelectedFiles()` (:40784) and `jumpToFilesSelBorder()` change the focused file the way `searchNextIndex()`
  does, with no `askAboutFileSave()`; outside this panel, the same gap as finding 1. Run for Ctrl+Right, SQ: a1, b1
  and c1 selected, three «Invert colours» on a1, `navSelectedFilesNext()`: no box, b1.png shown, `currentImgModified=0
  undoLevelsRecorded=0`. Run for all four, HE at `5da0362` (the same three selected, three «Invert colours» before each
  step): no box, and the edits gone (`currentImgModified=0 undoLevelsRecorded=0`), for Ctrl+Right on a1 and on a2,
  Ctrl+Left, Ctrl+Home and Ctrl+End on b1, and Ctrl+Right wrapping from c1 to a1 (HE.1-HE.5, HE.7); Ctrl+Home on a1,
  the first selected, keeps the edits (HE.6). The key probe showed that Ctrl+Home and Ctrl+End call
  `jumpToFilesSelBorder(-1)` and `(1)` directly (:2248, :2252), while the menus call `jumpToFilesSelBorderFirst()` and
  `jumpToFilesSelBorderLast()` (HE.0).

  Fixed in `411ed96` (decision 10): Ctrl+Home and Ctrl+End call the menus' two functions. Those two and
  `navSelectedFilesNext()` and `navSelectedFilesPrev()` pass `askSave` to `jumpToFilesSelBorder()` and
  `navSelectedFiles()`, which ask in the image view once the target is known, and only when it is not the shown file,
  as `FirstPicture()` does; the wrap-around passes it on. «Select matches» calls `navSelectedFiles(1)` without it
  (:48651), since the panel asked before the search. «Save» stops the move and opens the save panel, as F3 does since
  finding 1. HE with the fix: the probe gives `^Home=jumpToFilesSelBorderFirst ^End=jumpToFilesSelBorderLast`; one box
  «… and another image will be loaded» for each of the six moves, «Cancel» keeps the image and its undo levels;
  none for Ctrl+Home on a1 (HE.6); «Save» opens the save panel on b1.png (HE.9, `AnyWindowOpen=35`); «Select matches»
  for «c» with nothing selected, answered «Discard», raises the panel's box alone and focuses c1.png (HE.10).

- ✅ **F. A typed text is read as a past search that equals it but for case.** With no row selected, `GuiControlGet`
  on the box returns a row equal to its text without regard to case, so `BtnPerformSearchNow()` searched for that
  row: «A1» typed after «a1» became the active search «a1», and the list then held «a1» twice (run, GR.3 at
  `01befc5`). For a RegEx typed with its marker the swap changes the search: «\\>\\D+» typed after «\\>\\d+» searches
  digits (read). Fixed in `eb504a4` with finding 9: the box is read as shown (GR.3 with the fixes: `userSearchString=<A1>`).

- ✅ **G. The list view message names the highlight while it is off.** `toggleListViewModeThumbs()` says «Files
  matching search criteria are highlighted» whenever a search is active, also with «Highlight matching files in the
  list view mode» unticked, which «Select matches» does for the session (small thing b). Run, HG at `5da0362`: after
  «Select matches» for «b» (HG.2) and after a search for «a» with the box unticked (HG.3), `markSearchMatches=0`, no
  highlight drawn in any of the four list modes nor in the status bar, and each message reads «Files matching search
  criteria are highlighted: …»; with the box ticked the marks are drawn (HG.1). Fixed in `7b0d9a0` (decision 10): the
  message names the highlight only while it is on (:74414). HG with the fix: HG.2 and HG.3 read «List view: COMPACT»
  and so on, alone; HG.1 unchanged.

---

## Decisions for Marius

1. **Finding 1**: should `searchNextIndex()` ask the save question itself (all six routes at once), or should only
   F3, Shift+F3 and the bar ask, through `MenuSearchNextIndex()` and `MenuSearchPrevIndex()`? On «Save», should the
   search go on after the save panel, or stop as the panel's «Search next» does now (`askAboutFileSave()` closes the
   panel and opens the save panel, :66845-66854)? **Answered** in `c2c393b`: only `MenuSearchNextIndex()` and
   `MenuSearchPrevIndex()` ask (F3, Shift+F3, the Find menu, Quick search and the bar), in the image view and while a
   search is active; «Save» stops the search and opens the save panel.
2. **Finding 2**: which wording when the replace dropped files and nothing matched: «No matches found … The previous
   files selection was dropped.», or keep the old selection when nothing matches? **Answered** in `2f35e31`: keep it;
   the selection is dropped at the first match.
3. **Finding 3**: with one match, focus it and say so, or keep the one file selected against the rule of
   `getSelectedFiles()`? **Answered** in `83a2d25`: focus it and say so, also when «Subtract» leaves a single file.
4. **Finding 4**: an empty refill only, or also refuse a box of spaces alone? The second would forbid a search for « »
   on file names. **Answered** in `4b728fd`: an empty refill only.
5. **Finding 9**: when the box starts with a marker, set «Search matching mode» from it; or list past searches without
   markers and keep the mode beside each; or only strip a leading «/» or «>» in RegEx mode, the narrow fix.
   **Answered** in `eb504a4`: set the mode from the marker; a picked row sets it at once and leaves its text without the
   marker, a typed marker sets it when searching, and the list keeps the markers, which the panel's text explains.
6. **Finding 10**: should «X» clear the box and keep the panel open, as in the other panels, with the history erased by
   a separate «Erase history» (as in the files filter panel)? Or keep «X» as it is and drop only the history rule?
   **Answered** in `bad2800`: keep «X» as it is and drop the history rule; nothing erases the history.
7. **Small thing b**: should «Select matches» leave the highlight setting alone?
8. **Not a defect, a question**: two selected files are replaced without the question (`markedSelectFile>2` at
   :48581; SB.2), and so are the inexistent-files selection (:48644) and the range selection (:25683). Should the
   question come from two files, `>1`, as everywhere else a selection is tested?
9. **Asked with findings 6 to 9 and their fixes.** **Answered**: the info box tests the active search, rather than
   each route emptying the pattern, and a search with no match redraws it too (6, `f461674`); the two tests by length,
   :45229 and :74323, follow the active search as well (7, `dd66499`); the history ignores case for every entry, and the
   active search keeps its own row, preselected (8, `86383e0`); the box is read as shown (`GuiControlGet, …, Text`), the
   active search's row stays highlighted when the box shows it without its marker, and the panel's text reads
   «Prefixes in the list: / begins with, > ends with, \\> RegEx.» (9, `eb504a4`).
10. **Seen in passing B, E and G.** **Answered**: the main menu shows Ctrl+F3 (B, `e04e210`); Ctrl+Home and Ctrl+End
   call the menus' functions, the four routes ask through them, and «Save» stops the move and opens the save panel (E,
   `411ed96`); the list view message leaves the highlight out while it is off (G, `7b0d9a0`).

---

## How this was checked

Kit: `.claude/scratch/search-index-panel-2026-12-07/` (README.txt). `run.sh <tag> <test function>` runs the real
application in the kit's `app/` folder under the private Wine of the FreeImage fork, on the stock AutoHotkey
1.1.37.02, with `tests-si.ahk` appended by `patch-si.py`. The patch logs the OSD messages, delayed tooltips, message
boxes, the bar's requests, the calls of `terminateIMGediting()` and the info box's match line; the tests open the
panel, type into its box with `GuiControl`, choose the drop-down items, press the buttons with `BM_CLICK`, post Enter
to the box's edit field, and answer the message boxes from a timer. The INIs are put back before each batch; the kit's
INI has the touch screen mode on and «Skip dead files» off. Source: `4cf1e35` (sha256 `01c9ad7e5cfa56e1…`); logs in
`results/<tag>.txt`.

Fixes kit: `.claude/scratch/search-index-fixes-2026-12-07/`. Its `run.sh <tag> <test function> [revision]` runs the same
application under the same Wine, with the audit kit's `tests-si.ahk` and its own `tests-fx.ahk` appended by
`patch-fx.py`, which adds two things to `patch-si.py`: it logs the bar's taps (`BAR click`), and `tsForceAbort` stops
the loop of «Select matches» at a given entry, in place of Escape. Its batches FA, FB, FC, FI and FQ ran at `76c239f`
(`results/old-*.txt`) and with the five fixes (`results/fix-*.txt`), and so did FJ; the audit kit's batches all ran
again with the fixes except SK and SQ (`results/fix-*.txt` there). Against the audit's logs, SD, SE, SJ, SN and SP
differ only in the box, `<>` for `< >`, and in the rows of its list. Its `loadcheck.sh` loaded the text after each fix
on the stock AutoHotkey, with `/iLib` and in full.

Kit of findings 6 to 10: `.claude/scratch/search-index-fixes-6-10-2026-12-07/` (README.txt). Its `run.sh <tag> <test
function> [revision | source file]` runs the same application under the same Wine, with the audit kit's
`tests-si.ahk`, the fixes kit's `tests-fx.ahk` and its own `tests-gx.ahk` appended by `patch-gx.py`: the two earlier
patches in one, which also logs the info box's match line whatever it prints, counts the highlight's fills in the
list modes, the thumbnails grid and the status bar, reads the box as shown (`GuiControlGet, …, Text`), and, for GL,
logs every layered window push with its caller. Its
batches ran at `01befc5` (`results/h01-*.txt`, the confirmation runs, and `results/h02-*.txt`, with the box read as
shown), and every batch of the three kits ran with the five fixes (`results/fx-*.txt`). Its `compare.sh` lays each of
those against its earlier log: every difference is one the fixes describe, except one timer value in FA. Its
`mkfix.py` built the text after each fix (`steps/s6.ahk` to `steps/s10.ahk`), and its `loadcheck.sh` loaded each on
the stock AutoHotkey, with `/iLib` and in full. A second runner used copies of the Wine prefix and of the app folder
(`app2/`).

Kit of seen in passing B, E and G: `.claude/scratch/search-index-seen-beg-2026-12-07/` (README.txt). Its `run.sh` runs
the third kit's application and patch, with the three earlier test files and its own `tests-hx.ahk` appended. HB reads
the main menu built under `runningLongOperation=1`, so that `showThisMenu()` returns without showing it, and asks
`processDefaultKbdCombos()` which function a key runs. Its batches ran at `5da0362` (`results/h-*.txt`) and with the
three fixes (`results/f-*.txt`), and so did the audit kit's SA and SB, whose logs equal the third kit's `fx-SA` and
`fx-SB` but for the bar's requests. Its `mkfix.py` built the text after each fix (`steps/s1-B.ahk` to
`steps/s3-G.ahk`), and its `loadcheck.sh` loaded the last on the stock AutoHotkey, with `/iLib` and in full.

In the log lines quoted: text between «<» and «>» is a variable's value; `idx` is the focused file's index
(`currentFileIndex`); `what` and `pos` are «Limit search to» and «Search matching mode» by position (`userSearchWhat`,
`userSearchPos`: 3 is «File names», 4 is «RegEx»); `selected=[…]` lists the selected files; `box=<…>` and
`items[n]=<…>` are the box's text and the rows of its list; `boxes raised` counts the message boxes a step opened;
`CB_GETCURSEL` is the row of the list selected, counted from 0; `drawinfoBox ran Nx` counts the info box's redraws in a
step, and `its search line evaluated Nx` the tests of its match line; `highlight fills` counts the marks drawn.

Not checked: database (.SLDB) lists, filtered lists, duplicates lists and a file's pages list; the routes through Quick
search; the panel under a live editing panel; Windows itself. Every run used a plain folder list of a few files, with
the touch screen mode on.

| Batch | Checks | Findings |
|-------|--------|----------|
| SA | F3, Shift+F3, the Right arrow and the panel's «Search next» over three «Invert colours» | 1 |
| SB | «Select matches»: «Replace» with no match, two selected, one match, «Cancel» at the question | 2, 3, small d |
| SC | the untouched box: «Search next», «Select matches», the select variant | 4, small a, h |
| SD | the history: repeats, «bobcat» then «cat» | 8 |
| SE | past searches under another mode | 9 |
| SF | «X» and «Erase search criteria» | 10 |
| SG | the info box after «X», the menu item, a refused search, a files filter | 6 |
| SH | «00»: the Find menu, the refill, the delete panel | 7 |
| SI | an invalid RegEx after an active search | 5 |
| SJ | the select variant after «Large UI fonts», «Dark mode UI», F8; Enter in both variants | 11, small c |
| SK | «Filter list» with two files | small e |
| SN | RegEx «\\>» alone, «a1\|\|\|zz» | small f |
| SP | «Select matches» with two matches on file names; «Skip dead files» with every match gone | small g, h |
| SQ | Ctrl+Right over three «Invert colours» | seen E |
| FA | F3, Shift+F3 and the bar's own buttons over unsaved edits, answered «Discard», «Save» and «Cancel»; F3 with no search | 1 |
| FB | «Select matches» stopped before and after a match; «Subtract» leaving one file; one match with «Replace» and in the image view | 2, 3 |
| FC | the box and its list in five states; Enter in the untouched box; the select variant | 4, small a |
| FI | «\|\|» with no criteria and the highlight's INI value, then «Cancel» and F3; the select variant | 5 |
| FQ | the «E» quick select, which runs the code of «Select matches» | 2, 3 |
| FJ | an accepted «Search next» under «Begins with» and «File names», the highlight box unticked | 5 |
| GI | the info box after a search with no match; after «X», the menu item and a search with no match that follows a match, not forced; «X» in the thumbnails | 6 |
| GZ | «0», «000»; «Ends with» on digits; Quick search; the highlight in the four list modes and the status bar; the list view message | 7 |
| GD | the delete panel's two loops, the skip box ticked by the kit | 7 |
| GY | the highlight in the «COMPACT» list mode; the thumbnails options panel for «0» and «a» | 7 |
| GW | «00» in the «COMPACT» list mode | 7 |
| GH | a RegEx that differs from an earlier one only by case | 8 |
| GR | a past search searched again; «00» and «0»; «A1» typed after «a1» | 8, seen F |
| GM | past searches picked from the list; the mode changed after a pick; a typed marker; Down in the closed box; typing with the list dropped down; the panel's text | 9 |
| GL | the warning of a search with no match and the info box's redraw after it, every layered window push logged | 6 |
| HB | the main menu's «Search index» in the image view and the thumbnails; the Find menu; what F3 and Ctrl+F3 run; F3 with a search active | seen B |
| HE | Ctrl+Right, Ctrl+Left, Ctrl+Home and Ctrl+End over three «Invert colours», with the wrap-around, the shown file as the target and «Save»; «Select matches» answered «Discard» | seen E |
| HG | the list view message in the four modes with the highlight on, after «Select matches» and with the box unticked | seen G |

Two runs were void and are not used: SB.4 and SN.3 searched «c» on full paths, and the kit's own folder path holds a
«c». SP repeats them on file names. SN.1 checked a guess that RegEx «\\>» alone would match every file: it is taken
as «ends with \\» and finds nothing, which is harmless; since `eb504a4` it gets «WARNING: no valid search criteria were
given.» (finding 9). The lines of GZ.9 and GZ.10 on the thumbnails options panel are void too: that panel refuses outside
the «THUMBNAILS» list mode, and GY.4 and GY.5 repeat them there.

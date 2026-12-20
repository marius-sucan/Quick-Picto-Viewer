# «File actions history» panel audit, 2026-12-02

Scope: `PanelFileUndoHistory()` (:96373), which builds the panel «File actions history» (panel 87; «Undo history» in the
menus), with everything its controls run and the routes that open it. The audit covers:

- the list and its handler `uiLVundoFileActsResponder()` (:96515): double-click (the details of a row), Ctrl+double-click
  (undo), F1 (help) and F5 (fill again); how the list is filled: `PopulateFileActsHistory()` (:96556) and
  `friendlyFileUndoInfos()` (:97289);
- the filter box, «Apply» and «X» (`UIstringEditFilterErase()` :97753);
- «Undo selected action» (`BTNundoFileActu()` :96479), which runs `corefileUndoAction()` (:96657) and its clean-up
  `undoFileActUpdateIMGindex()` (:96409);
- «See all as files list» (`BTNhistoFileActsList()` :96430), «Clear history» (`BTNclearFilesUndoHisto()` :96509),
  «Help» (`BtnHelpUndoFiles()` :96501) and «Close»;
- Enter, the AppsKey and the right-click (`externalinvokedSettingsContextMenu()` :25910, `SettingsGUIAGuiContextMenu()`
  :25949, `invokePrefsPanelsContextMenu()` :27672, whose «Dark mode UI» and «Large UI fonts» build the panel again);
- the records the panel lists: `recordUndoFileActs()` (:97257) and the table `fileActsHistoryArray`, a `hashTable` of
  `lib/hashtable.ahk`;
- the routes in: «Undo history» in the menu bar's «Edit» menu in the thumbnails (:69543) and in the main context menu
  (:70542-70543), Quick search, F8 and a custom key.

Line numbers are `quick-picto-viewer.ahk` on `development` at `01aff2b` (sha256 `ea73f191cf7ce5af…`), and
`lib/shell-stuff.ahk` where named. In `7e05077`, which followed the report, the keywords indexer is four lines shorter:
from :95845 on, each line cited here sits four numbers lower (`PanelFileUndoHistory()` is then at :96369). The audit
changed no code. In `e12077d` the keywords panel is four lines longer again, and the undo code is back at the lines cited
here. The fixes add lines: at `cc40606` a line cited here from :96427 to :96657 sits one number higher, from :96658 to :96785
two higher, and from :96786 on 22 higher (`corefileUndoAction()` is then at :96658, `batchUndoFileActs()` at :96903).
At `3219013`, after the fixes of findings 3 and 4, a line cited here up to :96785 sits as at `cc40606`, from :96786 to
:96974 32 numbers higher, from :96975 to :97250 34 to 39 higher, and from :97251 on 41 higher (`batchUndoFileActs()` is
then at :96913, `friendlyFileUndoInfos()` at :97330). At `af7a388`, after the fixes of findings 5 to 7, `BTNundoFileActu()` is
at :96480, `BTNclearFilesUndoHisto()` at :96527, `corefileUndoAction()` at :96692, the new `restoreDeletedFile()` at
:96960, `batchUndoFileActs()` at :97012 and `friendlyFileUndoInfos()` at :97374; `restoreFileFromRecycleBin()` stays at
`lib/shell-stuff.ahk` :2673. At `76e5c04`, after the fixes of findings 8 and 9 and small thing a,
`PopulateFileActsHistory()` stays at :96591 and the code after it sits one number higher (`corefileUndoAction()` at
:96693, `batchUndoFileActs()` at :97013, `friendlyFileUndoInfos()` at :97375). At `06b0c89`, after the fixes of seen in
passing A, B, C and M, the undo code sits six numbers higher than at `76e5c04` up to `PopulateFileActsHistory()`
(:96597); `corefileUndoAction()` is then at :96706, `batchUndoFileActs()` at :97025, the new `newUndoFileActStamp()` at
:97383 and `friendlyFileUndoInfos()` at :97421. The favourites code cited here keeps its numbers up to
`MenuAddThisListAtFaves()` (:27290); `OpenDirsFavedEntry()` is then at :27362 and `addFolderSldATfavorites()` at :27404.
At `3b94de5`, after the fixes of seen in passing E, F, K, L and P, `askAboutFileCollision()` stays at :44924, and the undo
code sits three numbers higher than at `6e80101` up to `PopulateFileActsHistory()` (:96600); `corefileUndoAction()` is
then at :96709, `restoreDeletedFile()` at :96977, `batchUndoFileActs()` at :97048, `newUndoFileActStamp()` at :97421 and
`friendlyFileUndoInfos()` at :97459. At `eb7d34c`, after the fixes of small things c, i, j, k and l,
`PanelFileUndoHistory()` stays at :96382; `undoFileActUpdateIMGindex()` is then at :96416, `BTNundoFileActu()` at
:96495, `uiLVundoFileActsResponder()` at :96565, `PopulateFileActsHistory()` at :96602, `corefileUndoAction()` at
:96707, `restoreDeletedFile()` at :96974, `batchUndoFileActs()` at :97045 and `friendlyFileUndoInfos()` at :97456. At
`a6190b3`, after the fixes of seen in passing N, O, Q, R and S, `undoFileActUpdateIMGindex()` is at :96444, the new
`dropRecordOfBinnedFile()` at :96474, `BTNundoFileActu()` at :96557, `PopulateFileActsHistory()` at :96664,
`corefileUndoAction()` at :96805, `restoreDeletedFile()` at :97094, `batchUndoFileActs()` at :97166 and
`friendlyFileUndoInfos()` at :97638; `askAboutFileCollision()` is then at :44947, the new `restoredFileSQLrow()` at
:35004 and `coreAddNewFiles()` at :67543. At `c1f18a0`, after the fixes of seen in passing T, U and V,
`PopulateFileActsHistory()` is at :96665, `corefileUndoAction()` at :96807, `restoreDeletedFile()` at :97104,
`batchUndoFileActs()` at :97176, the new `fileActsTouchedPaths()` at :97665 and `friendlyFileUndoInfos()` at :97684;
`addSQLdbEntry()` stays at :34655 and `coreAddNewFiles()` at :67543.

Nine findings, a list of small things and twenty-four things seen in passing, B to X found while fixing. Each one says how
it was checked: **run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02;
**read** means it follows from the code and was not run. Nothing was run on Windows. Each run carries a tag such as UA.1
or UK.4: the letters name its batch (listed under «How this was checked»), and the tag marks its lines in the kit's
logs.

**Status, 2026-12-04.** Findings 1 and 2 are fixed, on Marius's answers to decisions 1 and 2: finding 2 in `e70306b`,
finding 1 in `cc40606`. Before the fixes both were run again at `e7970a4` (UA, UK, UL), whose undo code `e12077d` keeps,
and held as written; new runs at `e12077d` found both wider (UM, UN, UQ). Each of the two ends with those runs, what
changed and its runs with the fix. The runs of moves undone in order (UQ, UR), which Marius asked for, found seen in
passing B. Findings 3 and 4 are fixed too: finding 3 in `06bf5c2`, as decision 3 proposed, and finding 4 in `3219013`,
on his answers to decision 4. Both were run before the fixes on the undo code of `cc40606`, which `7a7c1cf` keeps (UB,
UH and the new batch US), held as written and were found wider; each of the two ends in the same way. Findings 5, 6 and
7 are fixed as well, on Marius's answers to decisions 5 to 7: finding 5 in `7061688`, finding 6 in `5a7c35a`, finding 7
in `af7a388`. All three were run at `77c93e5` before the fixes (UW, UW2, UY, UF, UC): 6 and 7 held as written, and 5,
run then for the first time, was found wider. Those runs and the reading of the fix found nine more faults, seen in
passing D to L, in the batch undo's own handling of a taken path and in the list update of the undo of a delete; finding
5's fix mends D, G, H, I and J. Findings 8 and 9 and small thing a are fixed too, on Marius's answers to decisions 8 to
10: finding 8 in `3bff62b`, finding 9 in `9c728ab`, which fixes small thing g with it, and small thing a in `76e5c04`.
All three were run at `f1dad20` before the fixes (UD, UE and the new batches UE2 and UE3) and held as written. Seen in
passing A, B and C are fixed as well, on Marius's answers to decision 11: A in `3c23830`, B in `cbab8cf` and C in
`06b0c89`. All three were run at `ba6f1a5` before the fixes (SPA, SPB, SPC), A and C for the first time, and held as
written. The run of A found a thirteenth fault, seen in passing M: with no favourites file, no favourite could be added;
it is fixed in `e6de1ee`. The reading of C's fix found a fourteenth, seen in passing N: rows the batch undo keeps for
other reasons still stop «Undo last action(s)». Seen in passing E, F, K and L are fixed too, on Marius's answers to
decision 12: E in `4c1b96a`, F in `8756835`, K in `6c20778` and L in `3b94de5`. All four were run at `6e80101` before the
fixes (SPE, SPF, SPK, SPL), K and L for the first time; F, K and L held as written, and E was found wider. Those runs
found four more faults, seen in passing O to R. P, the batch undo missing the restored file's own entry, is fixed with
L, whose batch half needs it. Small things c, i, j, k and l are fixed as well, on Marius's answers to decision 10: i in
`f87a500`, j in `c7f6bc6`, c in `4874ed6`, k in `47df2c6` and l in `eb7d34c`. All five were checked at `7cfcc89` before
the fixes: i, j and k by the new batch SMI, c by UG and the new batch SMC, l by reading; all held as written, and the
menus of i ran for the first time. Checking j found seen in passing S: Quick search does not find the history's items by
«delete». Seen in passing N, O, Q, R and S are fixed as well, on Marius's answers to decision 13: N in `e497519` and
`fdd3795`, O in `8001ae0`, Q in `9cfaca6`, R in `45d6ca6` and S in `a6190b3`. All five were run at `0bfe788` before the
fixes (SPN, SPN2, SPO, SPQ, SPR, SPS), N and S for the first time; all held as written, and N, O and S were found wider.
Those runs, and the runs of the fixes, found three more faults, seen in passing T, U and V: a database list gives each
file it adds the row number of the next one; the panel lists as «Yes» an older rename whose file a later rename moved
on; the batch undo sends to the Recycle Bin the only copies of files whose sources are gone. All three were run at
`8001ae0`, whose code for them is that of `0bfe788` (SPT), and are fixed as well, on Marius's answers to decision 14: T in
`854c0e3`, U in `5619897` and V in `c1f18a0`. Their runs met a fourth, seen in passing W: the check that
`addSQLdbEntry()` makes of a new row can refuse it in a database saved at a list's path again. R's fix went too far for
a listed file the data collection could not read, and for a list opened again; `ee0736d` narrows it to R's case. Reading
for T's other sites found seen in passing X, read only: the folder scans may give their entries the same wrong row
numbers. At his word, `86d34e9` gives the boxes that offer to drop a record one function and one remembered answer
(decision 15). His own `0c5e680` comments out every `markReplacedListEntry()` call, so L's marking no longer runs, drops
`ee0736d`'s narrowing of R, and makes `restoredFileSQLrow()` refuse to run while `CurrentSLD` is empty, which the batch
undo empties: seen in passing Y, which his `5d16f13` fixes. His `30cf0a0` gives the batch's two boxes their own
remembered answer again. The other small things, b (its right-click half), d, e, f and h, and seen in passing W and X
are open.

## Terms

- **The panel**: «File actions history», panel 87 (`AnyWindowOpen=87`). It is a regular panel: while it is open, the
  main window refuses its clicks, keys and menus.
- **A record**: one file action QPV remembers for undo, written by `recordUndoFileActs()` (:97257) as
  `<path>|<time>|<origin>|<sizes and dates>`. The path is where the file is after the action: the new name or folder of
  a rename or a move, and the deleted file's path for a delete. For a copy the path is the source, and the origin field
  holds «?» and the copy's path. A deleted file's origin field reads «Recycle-Bin». A «*» after the origin marks a file
  the action overwrote; the last fields hold the overwritten or deleted file's size and dates. The records live in
  memory for the session only. The time is the action's `A_Now`; since `cbab8cf` it carries «-N», the number of the
  action in the session (seen in passing B), and all the records of one action share it.
- **The record number**: the column «#». A new record takes the number the table's `Count()` gives. The table holds two
  keys per record, the number and the path, so the numbers grow with gaps: 1, 2, 4, 6… when each record has a path of
  its own (UD.1), 1, 2, 3 for three records of one file (UA.1). Since `f87a500` the table starts anew once its last
  record is undone or dropped, as after «Clear history», and the numbers start again at 1 (SMI2.5).
- **The path key**: the record's path, lower-cased, pointing at a record number. Several records can share a path (a file
  copied twice, a file moved back and forth); the key points at one of them. The menus' «Undo file action» (Ctrl+Z in
  the thumbnails) undoes the record the path key points at.
- **Safe to undo**: the sixth column (`friendlyFileUndoInfos()` :97327-97338): «Yes»; «Conflict», a file sits where the
  undo would put one; «Maybe», the file is gone from the record's path but a file of its name sits at its origin;
  «Impossible», neither; «No idea», for the type «None». A copy always reads «Yes». Since `3219013` «Maybe» needs a file
  that is not empty at the origin; a folder or an empty file there reads «Impossible». Since `5619897` a rename, move or
  copy whose file a later action moved away, replaced or deleted reads «No», before any other value, so a copy reads
  «Yes» or «No» (seen in passing U).
- **The single undo**: `corefileUndoAction()` (:96657), behind «Undo selected action», Ctrl+double-click and the menus'
  «Undo file action». **The batch undo**: `batchUndoFileActs()` (:96881), behind «Undo last action(s)» (Ctrl+Shift+Z)
  and the «Undo actions for the selection» option of the multiple undo panel. A batch of one file goes to the single
  undo (:96926-96940).

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | «Undo selected action» on an «Impossible» row says the undo succeeded, though nothing moved, drops the record and creates the file's first folder, empty | high | run | **fixed**, `cc40606`: the undo asks whether to drop the record |
| 2 | Undoing one record of a file clears another record of that file; the path key then points at the oldest record | high | run | **fixed**, `e70306b` |
| 3 | A rename that changed the letter case alone cannot be undone: the panel lists it as «None», «No idea», and the undo does nothing, without a word | medium | run | **fixed**, `06bf5c2` |
| 4 | «Maybe» rows: the undo offers to copy the file from its first place to where the move had put it, and on «Yes» does so and drops the record; the batch undo skips the same rows | medium | run | **fixed**, `3219013`: the undo asks whether to drop the record; the batch undo drops it |
| 5 | A deleted file whose path is taken again («Conflict»): the single undo has no conflict handling and reports the file restored at once | medium | run | **fixed**, `7061688`: the file in the way is set aside and the conflict box decides |
| 6 | «Clear history» empties the history without a question, also by Alt+C, the letter of «Cancel» or «Close» on 35 buttons of other panels | medium | run | **fixed**, `5a7c35a`: it asks first; Alt+R, and Alt+C closes the panel |
| 7 | «Undo selected action» with no row selected says «This action has already been undone.», and the list has no row selected after each undo | low | run | **fixed**, `af7a388`: «No action is selected.»; a record still listed keeps its row |
| 8 | Sorting: «#» and «Date and time» sort as text; «Resulting path» and «Safe to undo» do not sort | low | run | **fixed**, `3bff62b`: «#» sorts as a number, the date reads yyyy-MM-dd |
| 9 | The filter reads the stored record, not the columns: «ends with» never matches, nor do the type or the date as shown; the stored time stamp does | low | run | **fixed**, `9c728ab`: it tests the type, both paths and the date as listed |

---

## 1. «Undo selected action» on an «Impossible» row reports success and drops the record

`corefileUndoAction()` :96782-96872; `friendlyFileUndoInfos()` :97333-97334; the batch undo :96986-96989

An «Impossible» row is a move or a rename whose file is gone from the record's path (moved or renamed again, or
deleted) while nothing sits at its origin either. The batch undo counts such a row as
failed and keeps its record (:96986-96989). The single undo does not look at «Safe to undo». It goes on to the move
branch, which never tests that the file exists:

- it creates the origin's folder when that is missing (:96816-96818);
- it runs `FileMove, % imgPath, % otherFile, 1` (:96828). AutoHotkey leaves ErrorLevel at 0 when the single source of a
  `FileMove` does not exist (documented), so `moveFailed` is 0;
- it says «Undo RENAME succeeded for the selected file» or «Undo MOVE …» (:96848) and clears the record (:96849). Read,
  not run: it also marks the files list modified, points a listed file's entry at the origin path (:96850-96863), and,
  for a record with «File overwritten: Yes», asks the Recycle Bin for the overwritten file (:96840-96845).

Runs:

- **UK.4**: x.png moved from st\a to nb by QPV; then nb\x.png deleted and the folder st\a removed, outside QPV. The row
  reads «Move | …\st\a\x.png | …\nb\x.png | … | No | Impossible». «Undo selected action»: «Undo MOVE succeeded for the
  selected file: x.png» in `…\st\a\`. The disk then has an empty folder st\a and no x.png anywhere; the history is empty.
- **UL.1**: a.png renamed to a2.png, then to a3.png. The panel lists #2 (a2.png → a3.png, «Yes») and #1 (a.png →
  a2.png, «Impossible»). #1 undone first: «Undo RENAME succeeded for the selected file: a.png»; the disk still holds
  a3.png, and record #1 is gone. **UL.2**: #2 undone: a3.png becomes a2.png, and the history is empty. The file can no
  longer get its first name back through undo, and the first message said the undo succeeded when nothing had moved.

The panel lists the newest first, but nothing leads a user to undo in that order, and «Help» says only that one action
at a time can be undone here. The column says «Impossible» correctly; the action ignores it. The batch undo of a single
file hands it to the single undo (:96926-96940), so «Undo last action(s)» (Ctrl+Shift+Z) after a one-file action
behaves the same (read).

Runs at `e12077d`, before the fix, each ending in «Undo MOVE succeeded» and the record dropped:

- **UM.2**: UK.4's state undone by «Undo last action(s)»: the folder st\a made again, empty, and the list's entry
  pointed at the missing st\a\x.png. The «(read)» above holds.
- **UM.3**: an empty x.png at the first place, the row «Maybe»: finding 4's box skips an empty file
  (`FileRexists(…, 0)`), and nothing moved.
- **UM.4**: a folder named x.png at the record's path, the row «Yes»: nothing moved; `FileMove` skips a folder (read).

**Status: fixed in `cc40606`.** The single undo of a move or a rename first looks for the file at the record's path, before
the conflict box, the folder creation and the move. With no file there, or a folder, it asks (decision 1):

> The selected file is missing from: `x.png`, `…\nb\`
>
> The action cannot be undone. Remove it from the history?

with «Yes», «No» (the default) and «Cancel», and the box «Do not ask again in this session». «Yes» clears the record;
«No» and «Cancel» keep it; nothing on disk changes. With the box ticked, «Yes» or «No» holds until QPV closes: the next
such undo does the same and only says so, «ERROR: Undo MOVE failed. The selected file is missing from: …», adding «The
action was removed from the history.» after a «Yes». «Cancel» and a closed box remember nothing. The batch undo of two
files or more still counts such files as failed, with no question. Since `86d34e9`, at Marius's word (decision 15), the
box has «Yes» and «No» alone; Escape or closing it keeps the record and remembers nothing, as «Cancel» did, and its
remembered answer is the one every box that offers to drop a record shares (SOA1, SOA2); since Marius's `30cf0a0` the
single undo's boxes share it, the batch's two boxes keeping one of their own.

Runs with the fix: **UK.4**, «No»: no folder made, the record kept. **UL.1** and **UM.1**, «No», then #2 undone: #1
reads «Yes» and brings a.png back (UM.1's third step). **UM.2**, «Yes»: the record cleared, no folder made, the list's
entry left at nb\x.png. **UM.3**, «Cancel», and **UM.4**, the box closed: nothing changed. **UO**: ticked with
«Cancel», the box comes up again; ticked with «Yes», the next such record is dropped with the message alone. **UP**:
ticked with «No», the next such record, and the menus' «Undo file action», keep their records with the message alone.
Moves undone in order raise no box (UQ, UR). UK.1-UK.3, UB, UC, UG and UH run as before.

---

## 2. Undoing one record of a file clears another record of that file

`undoFileActUpdateIMGindex()` :96409-96428, called by `corefileUndoAction()` at :96709, :96735, :96776 and :96849;
`BTNundoFileActu()` :96497; `uiLVundoFileActsResponder()` :96543

«Undo selected action» passes the row's record number to the single undo, which undoes that record. The clean-up that
follows, `undoFileActUpdateIMGindex(path)`, does not get the number. Two defects meet there:

- it clears the record the path key points at (:96411-96413), not the record undone. The two differ whenever the file has
  more than one record and the row undone is not the one the key points at;
- it then points the key at a remaining record of the path, searching from the highest number down with no `Break`
  (:96415-96427), so the key ends on the lowest number: the oldest record of the path, not the newest left.

Only the panel's two routes pass a record number: the button and Ctrl+double-click. The menus' «Undo file action» undoes
the key's own record, so the first defect cannot hit it, but the second one sets its order.

Runs, each on x.png copied into d1, d2 and d3 (records #1, #2, #3, all with the path st\x.png):

- **UA.1**, from the newest down, as a user goes back in time: #3 undone: d3\x.png deleted, #3 cleared, as it should be;
  the key now points at #1. #2 undone: d2\x.png deleted, and the clean-up logs «the path key points at #1, that record
  is cleared». The history now holds #2, whose copy is gone, and has lost #1, whose copy d1\x.png is still on disk. The
  panel lists #2 again; its undo can only fail («The copy of the selected file is missing or access denied.», as in
  UH.2), and no undo in QPV can remove the copy in d1 any more.
- **UA.2**, two copies, the older undone first: d1\x.png deleted and record #2 cleared; d2\x.png stays with no record,
  and the undone #1 stays listed.
- **UA.3**, three copies, then the menu's «Undo file action» three times: the copies go in the order d3, d1, d2, since
  after the first step the key points at the oldest record.

A user going back from the newest record, as in UA.1, meets the defect at the second step. Any file with several records
can meet it: a file copied twice, a file moved away and back and away again, a file deleted, restored outside QPV and
deleted again (two versions in the Recycle Bin, told apart by their size).

Runs at `e12077d`, before the fix:

- **UN.1**: x.png moved by QPV from st\a to st\b, back, and to st\b again (records #1, #2 and #4); #1 undone from the
  panel: #4 cleared instead, and #1 kept, now «Maybe».
- **UN.2**: three copies undone by «Undo last action(s)» three times: d3, d1, d2, as in UA.3.
- **UQ.5**: x.png, y.png and z.png moved together between st\a and st\b five times, a second apart, then «Undo last
  action(s)» five times (for two files or more it opens the multiple undo panel; «Perform operation»): the third step
  clears the records of the first move instead of the third; the fourth and the fifth say «Skipped files: 3», the files
  stay in st\a, and six records stay in the history.

**Status: fixed in `e70306b`.** `corefileUndoAction()` passes the record number from its four clean-up calls (decision
2), and `undoFileActUpdateIMGindex()` clears that record. Its search for the path key's record, from the highest number
down, stops at the first match, so the key points at the newest record left. Without a number (the menus' «Undo file
action», the batch undo) it clears the key's record, as before.

Runs with the fix, on `e70306b`'s text: **UA.1**, newest first: #3, #2 and #1 cleared in turn with their copies, the
history empty; **UA.2**: #1 cleared, #2 kept with d2\x.png; **UA.3** and **UN.2**: d3, d2, d1; **UN.1**: #1 cleared, #4
kept and the key on it. On `cc40606`'s text the same, and **UQ.5**: each step undoes the newest move, and the files end in
st\a with the history empty. UQ.1-UQ.4 (one file moved st\a → st\b → st\c → st\d, undone from the panel, the menus and
«Undo last action(s)»; three files moved together along the same folders) ran the same before and after.

---

## 3. A rename that changed the letter case alone cannot be undone

`friendlyFileUndoInfos()` :97307; `identifyLastUndoFileAct()` :96238; `corefileUndoAction()` :96671-96675, :96784-96791,
:96820-96822

Since `b0c762b` (2026-08-25) QPV renames a file by its letter case alone, through `renameFileCaseOnly()`, and records the
rename like any other (single rename :49112, multi-rename :42783). The same commit made the single undo's test
case-sensitive (`If !(imgPath==otherFile)`, :96784) and gave it a branch for such a rename (:96789-96791, :96820-96822).
But the type comes earlier, from `friendlyFileUndoInfos()`, whose test `If (o.initialu!=imgPath)` (:97307) ignores the
letter case, as AutoHotkey's `!=` does: a case-only rename reads as type «None», «Safe to undo: No idea», and
`corefileUndoAction()` returns at its first test (:96671-96675), without a word. The case-only branch is never reached.
`identifyLastUndoFileAct()` makes the same test (:96238), so «Undo last action(s)» also takes such a rename for «None»
(read).

Runs:

- **UB.1**: photo.png renamed to Photo.png. The record is right (`…\st\Photo.png|…|…\st\photo.png|`). The panel lists
  «None | …\st\photo.png | …\st\Photo.png | … | No | No idea»; the row's details say «Undo file action: None».
  «Undo selected action» does nothing at all: no message, the file stays Photo.png, the record stays.
- **UB.2**: the menus' «Undo file action» on the file (`MenuFileUndoAction()`; the menus list the item, since
  `hasFileIndexUndo()` finds the record, read): the same silence.
- **UB.3**, for contrast: photo.png renamed to photo2.png reads «Rename», and its undo works.

Runs at `7a7c1cf`, before the fix (US), each leaving the file, the record and the list's entry as they were:

- **US.1-US.3**: the same rename undone from the panel, the menus' «Undo file action» and «Undo last action(s)»
  (Ctrl+Shift+Z): no message. The «(read)» above holds.
- **US.4**: photo.png renamed to Photo.png and zother.png to Zother.png within one second, then «Undo last action(s)»:
  the multiple undo panel opens, and «Perform operation» says «Finished performing undo on 2 files.», with no file
  renamed and none counted as skipped or failed.

**Status: fixed in `06bf5c2`.** `friendlyFileUndoInfos()` and `identifyLastUndoFileAct()` compare the two paths with `==`
(decision 3), so a case-only rename reads «Rename». Two more changes go with it. «Safe to undo» reads «Yes» for it,
not «Conflict»: both spellings name one file, which `FileExist()` finds under either, and `isSameFileOtherCase()` now
tells that apart. The batch undo, kept away from such renames by the type «None» alone, gets the case-only branch of
the multi-rename: no conflict box against the file itself, and `renameFileCaseOnly()` for the move.

Runs with the fix: **UB.1** and **US.1**: the row reads «Rename» and «Yes», and so do its details (UB.1); «Undo
selected action» says «Undo RENAME succeeded for the selected file: photo.png», the file and the list's entry are back
at photo.png, and the record is cleared. **US.2**, **US.3**: the same from the menus and from «Undo last action(s)».
**US.4**, and **UT.1-UT.3** and **UT.5** with «On file name conflicts» set to «Overwrite», «Auto-rename», «Skip» and
«Ask user»: no conflict box, both files and their list entries get their first names back, and the history is empty.
Moves and renames of other names run as before (UK, UQ).

---

## 4. «Maybe» rows: the undo copies the file back to where the move had put it

`corefileUndoAction()` :96723-96745; the batch undo :96990-96993; `friendlyFileUndoInfos()` :97333-97334

A «Maybe» row is a move or a rename whose file is gone from the record's path while a file of its name sits at its
origin, for instance a file moved back by hand. The single undo then asks:

> The selected file was not found, but a possible copy was found at: `x.png`, `…\st\a\`
>
> Do you want to restore it from there? It might not be the file you want. If you choose yes, a copy of the file will be
> made at: `x.png`, `…\st\b\`

On «Yes» it copies the file from its origin to the record's path, says «The selected file was restored as: x.png»
(in `…\st\b\`) and drops the record. The undo of a move thus ends with the file in both folders: the state after the
move, plus the original. The batch undo skips the same rows and keeps their records (:96990-96993).

Runs:

- **UH.1**: x.png moved from st\a to st\b by QPV, moved back by hand. The row reads «Move», «Maybe». «Undo selected
  action», «Yes»: st\a\x.png and st\b\x.png are both on disk; the history is empty.
- **UH.1b**: the same state for two files moved together, then «Undo last action(s)» (the batch undo): «Finished
  performing undo on 2 files. Skipped files: 2»; the disk and the records unchanged.
- **UH.3**: the same branch for a copy whose source is gone: the box offers to make the source again from the copy; on
  «Yes» the source is back, the copy stays, and the record is dropped. The row read «Yes» all along (small thing d).

The box says what it will do, so the copy may be meant, but its words fit the copy case (a missing source rebuilt from
its copy) and the branch catches moves and renames too. Decision 4.

Runs at `7a7c1cf`, before the fix (US):

- **US.5**: photo.png renamed to photo2.png by QPV, then back to photo.png outside QPV: «Rename», «Maybe»; «Undo
  selected action», «Yes»: photo.png and photo2.png both on disk, and the record dropped.
- **US.6**: UH.1's state undone by «Undo last action(s)»: the same box.
- **US.7**: z.png moved from st\a to st\c; a second later x.png and y.png moved together from st\a to st\b, and both
  moved back outside QPV. «Undo last action(s)» twice: «Skipped files: 2» each time and the records kept, so z.png's
  older move is never reached.

**Status: fixed in `3219013`**, on Marius's answers to decision 4. The offer to copy back is left to copies, whose missing
source it rebuilds as before (UH.3). A move or a rename whose file is missing from the record's path, with a file of its
name at its origin, gets finding 1's box, which names that file:

> The selected file is missing from: `x.png`, `…\st\b\`
>
> A file exists at its initial path: `x.png`, `…\st\a\`
>
> The action seems already undone. Remove it from the history?

with the same buttons and the same «Do not ask again in this session»: one remembered answer covers both boxes.
Remembered, the answer here shows «WARNING: Undo MOVE skipped.» and the two paths, where an «Impossible» row shows
«ERROR: Undo MOVE failed.». The batch undo drops such records as already undone and counts them in its closing message:
«Files already at their initial paths: 2». «Maybe» now needs a file that is not empty at the origin, the test the undo
makes (`FileRexists(…, 0)`): a folder or an empty file there reads «Impossible», and the batch counts it as failed. The
list's entries of the dropped records keep the paths the files left, as after finding 1's «Yes».

Runs with the fix: **UH.1** and **US.5**, «Yes»: the record dropped, no copy made. **US.6**, «No»: the record kept.
**UH.1b** and **US.7**: «Undo last action(s)» drops both records with «Files already at their initial paths: 2»; in
US.7 the next one undoes z.png's move. **UT.4**: x.png, y.png and z.png moved together, then x.png moved back outside
QPV, and z.png deleted with a folder of its name made at its origin («Impossible»): one «Undo last action(s)» undoes
y.png's move, drops x.png's record and keeps z.png's («Failed to perform UNDO for 1 files»); the next one asks about
z.png in finding 1's words, with no «initial path» line. **UM.3**: an empty file at the origin reads «Impossible».
**UU**: ticked «Yes» on an «Impossible» row, a «Maybe» row is then dropped with the message alone. **UV**: ticked «No»
on a «Maybe» row, an «Impossible» row and the menus' «Undo file action» keep their records with the message alone.
Copies run as before (UH.2, UH.3).

---

## 5. A deleted file whose path is taken again: the single undo has no conflict handling

`corefileUndoAction()` :96689-96721; `restoreFileFromRecycleBin()` `lib/shell-stuff.ahk` :2673-2767; the batch undo
:96994-97012, :97151-97193

A Delete row reads «Conflict» when a file sits at the deleted file's path again. The batch undo moves that file aside
under a temporary name, restores, then asks with the conflict box and ends with «Overwrite», «Auto-rename», or the file
put back (:96994-97012, :97151-97193). The single undo, behind «Undo selected action», does none of this: it calls
`restoreFileFromRecycleBin()` directly (:96694). That function runs the first verb of the Recycle Bin's item (the
Restore verb, `shell-stuff.ahk` :2741), waits until `FileExist()` finds the path, 3.5 s at most (:2745-2751), and
returns 1 when the path exists (:2763). With a file already at the path the wait ends at once, and QPV says «Undo DELETE
file action. File successfully recovered», clears the record (:96709) and points a listed entry at the path
(:96712-96713), whatever the Restore verb then does with the file in the way. If it asks the user and the user keeps the
existing file, the deleted one stays in the Recycle Bin with no record left.

Read, not run: Wine's Recycle Bin cannot restore, and the kit's stand-in for it is not Explorer. Windows check owed: what
the Restore verb does on Windows when the path is taken. Run UK.1 shows the plain case (no file in the way) working
through the stand-in.

Runs at `77c93e5`, before the fix, the first runs of this finding (UW, UW2, UY). The kit's Recycle Bin is a stand-in that
runs `restoreFileFromRecycleBin()`'s own search, wait and return around a stand-in for the Restore verb; when the path is
taken, the verb leaves the item in the bin («skip») or puts it over the file there («replace»):

- **UW.1**: b.png (861 bytes) deleted by QPV, another b.png (361 bytes) put at its path; the row reads «Conflict».
  «Undo selected action», the verb «skip»: «Undo DELETE file action. File successfully recovered», the record cleared,
  the list's entry pointed at the path; the deleted b.png is still in the Recycle Bin, with no record left.
- **UW.2**: the same, the verb «replace»: the same message; the deleted b.png is back, and the other one is gone, from
  the bin too.
- **UW.3**: UW.1's state undone by «Undo last action(s)» (one file, so the single undo): the same as UW.1.
- **UW.6**, **UW.7**: a folder, then an empty file, at the path: the same message, the record cleared; after UW.6 QPV
  tried to show the folder as the image.
- **UY.2**: UW.1's state in a database list: the same, and the file's row stays marked deleted (seen in passing I).

**Status: fixed in `7061688`**, on Marius's answers to decision 5. `restoreFileFromRecycleBin()` returns -3 when a file
or a folder is at the path, before it searches the bin, so the Restore verb never runs onto a taken path, whatever it
would do there on Windows. The new `restoreDeletedFile()` undoes a delete for the single undo and the batch undo alike,
as the batch undo did: the file at the path is set aside under a temporary name («tmp_QPV_b.png»), the deleted file is
restored, and the conflict box shows both. «Overwrite» sends the file set aside to the Recycle Bin; «Auto-rename» gives
the restored file the first free «b [N].png»; «Cancel», and the batch's «Skip file», put the restored file back in the
bin and the other back at its name, and the record stays. The single undo's box has no «Skip file», as for a move. A
folder at the path is refused: «ERROR: Undo DELETE action failed. A folder has the name of the file», and the record
stays. The single undo now updates the list as the batch undo does (seen in passing I). In the batch undo the helper
mends seen in passing D, G, H and J, and «Cancel» in its box aborts the batch («Undo file operations aborted»), as in
a move's conflict; it counted as a skipped file before (read). Seen in passing E and F stay as they were.

Runs with the fix (UX, UY, UW3): **UX.1**, «Auto-rename»: «File successfully recovered as: b [1].png», the other b.png
kept, the record cleared, the list's entry on b [1].png, the bin empty. **UX.2**, «Overwrite»: b.png (861 bytes) back at
its path, the other one in the bin, and «The file found at its path went to the Recycle Bin.». **UX.3**, «Cancel»: the
disk, the bin and the record as before, and the row selected again. **UX.4**: with an empty «b [1].png» there already,
«b [2].png», the empty file kept. **UX.5**: a folder at the path: refused, no box, nothing changed. **UX.6**: an empty
file at the path: the box, «Auto-rename». **UX.7**: «Undo last action(s)» for one file: the box, «Cancel». **UY.1**,
**UY.2**: in a database list the row comes back live, at «b [1].png» after «Auto-rename». The batch undo of two files:
**UX.8**, «Auto-rename»: «a [1].png» and «b [2].png», the empty «b [1].png» kept (D); **UX.9**: an empty a.png in the way,
«a [1].png» restored and nothing left as «tmp_QPV_…» (G), a folder b.png in the way, counted as failed and its record
kept (H); **UX.10**, «Ask user», «Skip file»: one box and both files skipped, as before (E); **UX.11**, «Overwrite»:
«Files overwritten: 2»; **UX.12**, «Ask user», «Cancel»: «Undo file operations aborted. 0 files processed so far.», all
as before; **UW.9** for J. **UX.13**: «Cancel», then the button again on the row selected again: the deleted file is
found in the bin once more and comes back as «b [1].png». UK.1, a delete undone with its path free, runs as before. Not
run (read): the -5 failure, a file in the way that cannot be moved or recycled, and the single undo's -3 message, which
only a path taken between the setting aside and the restore would raise.

---

## 6. «Clear history» empties the history without a question

`BTNclearFilesUndoHisto()` :96509-96513; the button :96400

The records are the only way back from a move, rename, copy or delete made in QPV, for the whole session. «Clear history»
drops them all with no question and no message, and nothing brings them back. Its Alt letter is C («&Clear history»;
«Close» here is «C&lose»), while 35 buttons that close other panels use Alt+C: «&Cancel» (25) and «&Close» (10). In
QPV, the «Erase history» buttons of the files list filters (:33383) and of the copy and move destinations (:62648) ask
first; the multi-rename panel's «Erase history» and the recent files' «Erase history list» do not.

Runs: **UF.1**, two records, «Clear history» clicked: the history empty, «Entries listed: 0», no box. **UF.2**, Alt+C
posted to the list: the same. Run again at `77c93e5`, before the fix: as written.

**Status: fixed in `5a7c35a`**, on Marius's answer to decision 6. «Clear history» asks first, as the two «Erase history»
buttons do: «Do you want to clear the history of file actions? The actions recorded can no longer be undone in QPV
afterwards.», then «File actions history cleared». With no record left it says «The file actions history is already
empty» and asks nothing; it looks at the records themselves, since `Count()` stays above 0 once they are undone (small
thing i). «Yes» is the box's default button, as in those two boxes. The button is «Clea&r history» (Alt+R), and «C&lose»
is «&Close»: Alt+C closes this panel, as the 13 «&Close» buttons of other panels do.

Runs with the fix (UZ): **UZ.1**, «No»: the records kept. **UZ.2**, «Yes»: cleared, «Entries listed: 0». **UZ.3**, the
button again: the message, no box. **UZ.4**, Alt+R posted to the list: the question, «Yes». **UZ.5**, Alt+C: the panel
closed, the record kept. **UZ.9**: two records both undone, `Count()` 4: the message, no box.

---

## 7. «Undo selected action» with no row selected says the action was already undone

`BTNundoFileActu()` :96482-96494

With no row selected or focused, `RowNumber` is 0, and `LV_GetText(indexu, 0, 7)` reads the header of column 7, «#».
The test `If indexu` passes, the lookup of the record «#» finds nothing, and the button says «WARNING: This action has
already been undone.». A list just filled has no row selected, and the list is filled again after every undo (:96498),
so the click after an undo always gets this answer.

Runs: **UC.1**, two records, nothing selected: `LV_GetText()` of row 0, column 7 gives «#»; the click says «This action
has already been undone.», and nothing changes. **UC.2**: #2 undone, the list filled again with #1 left, the button
clicked again: the same message, though #1 was never undone. Run again at `77c93e5`, before the fix: as written.

**Status: fixed in `af7a388`**, on Marius's answer to decision 7. With no row selected or focused, the button says
«WARNING: No action is selected.». After an undo the list is filled again at once; when the record is still listed (the
undo declined, cancelled or failed) its row is selected and focused again, and after a successful undo nothing is
selected.

Runs with the fix (UZ, UX): **UZ.6**: «No action is selected.». **UZ.7**: #2 undone, nothing selected, and the next
click gives the same message, not «already undone». **UZ.8**: an «Impossible» row, the missing-file box answered «No»,
then «Cancel»: the row selected again each time; UL.1 and UM.1 now log their row selected after «No» too.
**UX.3**, **UX.5**: the conflict box cancelled, a folder at the path: the row selected again.

---

## 8. Sorting by a column header

`PopulateFileActsHistory()` :96573-96574; the date's format, `friendlyFileUndoInfos()` :97325

The list has no «NoSort» option, so a click on a header sorts it. Every column is filled with text, but columns 3 and 6,
«Resulting path» and «Safe to undo», are set to «Integer» (:96573-96574). Runs, on seven renames and on three more
records of other days:

- **«#»** sorts as text: 1, 10, 12, 2, 4, 6, 8 (UD.1).
- **«Date and time»** sorts as text in the form «dd/MM/yyyy, HH:mm», so by the day of the month: 01/12/2026, 02/11/2026,
  02/12/2026 …, 30/11/2026 (UD.2).
- **«Resulting path»** and **«Safe to undo»** do not sort: every value reads as the number 0. Under Wine the rows
  stayed as the last sort had left them: «Resulting path» clicked once in UD.1 and twice in UD.2, «Safe to undo» twice
  in UD.2, the same order each time. On Windows a sort of equal values might shuffle them (not checked).
- **«Initial full path»**, text, sorts, as a control (UD.1).

The header click was sent as the notification a header sends (`LVN_COLUMNCLICK`): column 7 lies past the panel's right
edge, and a mouse click posted to a header in view, column 2, sorted the same way (UD0). UD.2's three records of other
days were written by the kit, through `recordUndoFileActs()` with the times given.

Runs at `f1dad20`, before the fix: **UD** as written.

**Status: fixed in `3bff62b`**, on Marius's answer to decision 8. «#» sorts as a number, «Resulting path» and «Safe to
undo» as text. A record's date reads «yyyy-MM-dd, HH:mm», whose text sorts by time. It reads so wherever it shows: the
list, the row's details and the image information box all take it from `friendlyFileUndoInfos()`. Records of one minute
sort as equal; a sort by «#» gives their exact order. Unlike «dd/MM/yyyy», the date holds no «/», which the filter takes
for «begins with» (finding 9).

Runs with the fix (UD): **UD.1**: «#» 1, 2, 4, 6, 8, 10, 12; «Resulting path» z1 to z7. **UD.2**: the date 2026-11-02,
2026-11-30, 2026-12-01, then the seven of the day, and the other way round on a second click; «Safe to undo» the three
«Impossible», then the seven «Yes», and the other way round on a second click; «Resulting path» q1 to q3, z1 to z7, and
back.

---

## 9. The filter reads the stored record, not the columns

`PopulateFileActsHistory()` :96564-96606; `processSearchIndexString()` :40798

The filter is tested against the record as stored, `<path>|<yyyyMMddHHmmss>|<origin>|<sizes and dates>`, not against
the row as shown. So:

- «ends with» (a leading «>») never matches a path, since the record ends with the size and dates fields (UE.2, «>.png»,
  and UE.3, «>beta-x.png»: «Filtered table: 0 / 3»);
- the types shown in the first column are not stored: «Rename» and «Copy» match nothing (UE.5, UE.6);
- the date as shown matches nothing, and its «/» turns the filter into «begins with» besides (UE.7, «02/12/2026,
  16:00»; UE.8, «02/12/2026»);
- the stored time stamp, shown nowhere, matches: «20261202» keeps all three rows (UE.11);
- plain text and «begins with» on the record's path work (UE.1, UE.4); for a copy that path is the source.

Runs at `f1dad20`, before the fix: **UE** as written, and the new batch **UE3**, on a rename, a copy and a deletion.
«>d1\gamma.png» (the copy's path), «/…\d1», «>bin» (the deletion's «Recycle-Bin»), «/del», «>-x.png|bin», the date's
day and time as shown, and a regular expression on the type match nothing. «alpha|gamma» and a wildcard match on the
record, and the stored stamp keeps every row. In «Private mode UI», «beta» keeps the deletion's row and «\work\» every
row (small thing g), while «Delete» and the date match nothing.

**Status: fixed in `9c728ab`**, on Marius's answers to decision 9. The filter tests four columns as listed, each on its
own: «Type», «Initial full path», «Resulting path» and «Date and time». A row is kept when one of them matches, so «>»
and «/» anchor in each column. «File overwritten», «Safe to undo» and «#» are not tested, nor is the stored record any
more: its time stamp matches nothing. In «Private mode UI» the paths match only as listed, `*:\****\***\`, so a name or
a folder matches nothing there, while the type and the date still filter (small thing g). The test comes after
`friendlyFileUndoInfos()`, which looks at the files for «Safe to undo», so a filtered list costs what the whole list
costs (read).

Runs with the fix: **UE**: «beta» keeps its rename; «>.png» every row; «>beta-x.png» and «/…\st\beta» the rename of
beta; «Rename» two rows, «Copy» one; the date as shown, and its first ten characters, every row; «q» is ignored; the
stamp «20261203» no row. **UE3**: «>d1\gamma.png» and «/…\d1» the copy; «>bin» and «/del» the deletion; «alpha|gamma»
the rename and the copy; «>-x.png|bin» the rename and the deletion; `st\*-x` the rename; the date's day, its time and
«/2026-12» every row; «Yes» and the stamp no row; `\>^(copy|delete)$` the copy and the deletion. In «Private mode UI»,
«beta» and «\work\» no row, «Delete» the deletion, the date's day every row. **UJ.2**: «beta» in private mode, no row.

---

## Small things

✅ marks a fixed one.

a. ✅ **Enter in the filter box does nothing** (run UE.10): «Apply» is not the panel's default button, and the panels'
   Enter handling acts only on a focused list (`externalinvokedSettingsContextMenu()` :25923). With «gamma» typed, Enter
   leaves the list as it was; «Apply» filters it. The «Review selected files» panel makes its «Apply» the default
   (:97378). Fixed in `76e5c04`: «Apply» is the default button, so Enter in the box filters (UE.10, UE2.1). Panel 87
   joins the panels whose Enter on a focused list QPV takes itself, so Enter on a row still does nothing (UE2.2). With
   the default button alone, Enter on a row pressed «Apply», filled the list again with the box's text and dropped the
   selected row (UE2-expdef). Read, not run: the AppsKey now takes the way it takes in panels 39, 48, 59 and 71.

b. **Enter on a row and a right-click on the list do nothing** (run UI.2 for Enter; read for the right-click): panel 87
   is in neither list of `externalinvokedSettingsContextMenu()` (:25910-25947), and `SettingsGUIAGuiContextMenu()`
   returns on a right-click over a control (:25982). Panels 2, 3 and 60 have a row menu on the right-click and act on
   Enter; panels 39, 48, 59 and 71 act on Enter. Since `76e5c04` panel 87 is in its `listu`, and Enter on a row doing
   nothing is Marius's answer for small thing a: only the right-click half is open.

c. ✅ **Ctrl+double-click undoes without filling the list again** (run UG.2, UG.3): the undone row stays listed, since
   the handler (:96538-96545) does not refill the list as the button does (:96498); a double-click on that row then
   shows nothing. In the run a kit variable stood in for the held Ctrl. Run again at `7cfcc89` (UG.2, SMC): as written,
   and a record dropped through the missing-file box stays listed too (SMC.2). Fixed in `4874ed6`, which Marius asked
   for with small thing k: Ctrl+double-click runs the button's own function, `BTNundoFileActu()`; the list is filled
   again, and a record still listed keeps its row selected (SMC.1, SMC.2).

d. **«Safe to undo» reads «Yes» for every copy** (`friendlyFileUndoInfos()` :97329-97330; run UH.2, UH.3): also when the
   copy is gone, where the undo fails («The copy of the selected file is missing or access denied.») and the record
   stays, and when the source is gone, where finding 4's box comes up. Since `e497519` a copy whose copy is gone gets the
   missing-file box (seen in passing N), and since `5619897` a copy whose copy a later action moved reads «No» (seen in
   passing U); the other copies still read «Yes».

e. **«See all as files list» lists in no order, with paths no file has** (run UI.4): the list follows the hash table's
   order (`For … in fileActsHistoryArray`, :96434), e2, c, j2, o2, d2 … for records made in the order a, b, c, d …;
   the table alone gives the keys 1 to 14 as 1, 2, 11, 3, 14, 4 … (ht-test 3). It holds one entry per record path:
   a2.png, a name the file had between two renames, and b.png, a deleted file, both missing. The deleted files are what
   «Undo actions for the selection» needs; the middle names can only fail there.

f. **«See all as files list» counts files, not records** (run UI.5): three copies of x.png give three rows, and the
   button refuses with «Insufficient undo entries recorded.» (:96450-96451).

g. ✅ **In «Private mode UI» the filter matches the hidden paths** (run UJ.2): every path reads `*:\****\***\`, and
   «beta» still keeps only the row of beta.png. Fixed in `9c728ab` with finding 9: the filter tests the paths as listed,
   and «beta» keeps no row (UJ.2, UE3.21).

h. **«Large UI fonts» and «Dark mode UI» drop the typed filter** (run UJ.1 for «Large UI fonts»; read for «Dark mode
   UI»): the panel's right-click menu builds the panel again through `openPreviousPanel("forced")` (:75149, :75209),
   and the panel empties the box (:96389). The files filter panel keeps its typed fields through the same two toggles
   (:75144, :75204).

i. ✅ **The undo items stay in the menus after the last record is undone** (run UK.1 for the count; SMI for the menus):
   an undone record is emptied, not removed, and the path keys stay, so `Count()` stays above 0 (2 in UK.1). «Undo
   history» in the main context menu (:70542) and the «Undo previous…» and «Undo last action(s)…» items (:69416, :69544,
   :71427, :72676) test `Count()>0`. Chosen, the latter find nothing, empty the table (:96268-96272) and say «WARNING:
   No file actions are recorded. Nothing to undo.». Run at `7cfcc89` (SMI.4-SMI.6): with every record undone, `Count()`
   6 and all five items offered, each in the menu its own function builds; then as written. Fixed in `f87a500`: the
   clean-up every undo runs, `undoFileActUpdateIMGindex()`, already walks the records; when it meets none left, it
   starts a new empty table, as «Clear history» does. However the last undo ends, from the panel, by a batch, by a
   record dropped as missing through either box, by the menus' «Undo file action» or by «Undo actions for the
   selection», `Count()` then reads 0 and no menu offers the items (SMI.4, SMI2); a new action is record #1 again
   (SMI2.5).

j. ✅ **The panel's first line names only rename, move and copy** (:96391); deletions are listed too (UG.0, UK.1, SMI.1).
   Fixed in `c7f6bc6`, with the wording Marius chose: «This panel lists the rename, move, copy and delete actions of
   this session.»; it stays on one line, also with «Large UI fonts» (SMI.1).

k. ✅ **«Help» leaves out the row actions** (read, :96502; run SMI.2): nothing on the double-click (details),
   Ctrl+double-click (undo), F5, or the filter's «/» and «>». Fixed in `47df2c6`: a paragraph names the double-click,
   Ctrl+double-click, with c fixed for it, and F5; two more say what the filter tests, the type, both paths and the date
   as listed, and how «|», the wildcards, «/», «>» and «\>» work, worded as the «Auto-select duplicates» box words the
   same filter (SMI.2).

l. ✅ **Dead code** (read): the list's option `"Count" p` (:96392; `p` is never set in the function); `txtWid` (:96379,
   :96385), never used; `imgPath := Format("{:L}", imgPath)` in the list's handler (:96547), never used after; the three
   statics of `PopulateFileActsHistory()` (:96557); the variable `b` at the end of the «restored as» message (:96734),
   never set. None of the names is a super-global. Fixed in `eb7d34c`, with two more found while checking these:
   `abandonAll` in `PopulateFileActsHistory()`, set and never read, and the `zPlitPath()` call of
   `corefileUndoAction()`'s failed copy-restore branch, whose outputs nothing reads. The 36 earlier batches log on its
   text as on that of `3b94de5`, but for the changes of c and i and for timing noise.

---

## Seen in passing

✅ marks a fixed one.

- ✅ **A. The folder favourites take the list of «See all as files list» but cannot open it** (run SPA): «Add/remove
  current files list to favourites» (:73549, `MenuAddThisListAtFaves()` :27290) stores `\QPV\file-acts-history.SLD`.
  `OpenDirsFavedEntry()` (:27356) knows folders, .SLD files, images, the favourite images list and the viewed images
  history, and answers «Failed to open favourited list» (:27395) for this one; «Remove inexistent entries» keeps it, as
  it keeps every `\qpv\` entry (:27303). Run at `ba6f1a5` (SPA): as written. Fixed in `3c23830`, as Marius chose
  (decision 11): the history lasts for the session only, so `MenuAddThisListAtFaves()` refuses the list with «WARNING:
  The file actions history is ephemeral. Its files list cannot be added to favourites.», in the function, since keys and
  Quick search reach it too; «Remove inexistent entries» drops an entry of it stored before and counts it (SPA2.1,
  SPA2.2). The menu item stays enabled and no longer removes such an entry: «Remove inexistent entries» does.

- ✅ **B. «Undo last action(s)» takes the actions of one second for one** (run UQ.3, UR.1, SPB): it groups the records by
  their time stamp, which counts whole seconds (`identifyLastUndoFileAct()` :96255). x.png moved by QPV from st\a to
  st\b and on to st\c within one second, then to st\d: the first «Undo last action(s)» takes it back to st\c; the second
  opens the multiple undo panel, and «Perform operation» takes it back to st\a in one step («Finished performing undo on
  2 files.»). With a second between the moves (UR.1) each step undoes one move. Run again at `ba6f1a5` (SPB): as written
  (SPB.1); x.png and y.png moved one at a time within one second undo together through the multiple undo panel (SPB.2);
  a second apart, one move per step (SPB.3). Fixed in `cbab8cf`, as Marius chose (decision 11): `newUndoFileActStamp()`
  gives each action the time stamp and a number counted in the session, «yyyyMMddHHmmss-N»; the five batch functions
  take one for all their records, the single move or copy, rename and deletion one each. The grouping compares the whole
  value, as text, and the date shown reads its first 14 digits. SPB.1 goes back one move per step, SPB.2 one file per
  step; batch moves of two and three files still undo as one action (US.7, UT.4, SPC2.5).

- ✅ **C. «Undo last action(s)» stops at «Impossible» rows** (run SPC; UT.4 in part): the batch undo counts them as
  failed and keeps their records (:96986-96989), so the next «Undo last action(s)» takes the same files again and never
  reaches older actions, as it did with «Maybe» rows before finding 4's fix (US.7). When one file is left, the single
  undo takes it, and its box can drop the record (UT.4). Run at `ba6f1a5` (SPC): x.png and y.png moved together and both
  deleted outside QPV fail at each of three steps, the records stay, and an older move of z.png is never reached
  (SPC.1); with a third file of the batch still there, it is undone and the two stay (SPC.2). Fixed in `06b0c89`, as
  Marius chose (decision 11): before it starts, the batch undo counts its «Impossible» rows and asks once «N files are
  missing from the paths their actions left them at. Their actions cannot be undone. Remove them from the history?»,
  with «Yes», «No» (the default), «Cancel» and «Do not ask again in this session». «Yes» drops them and «No» keeps them;
  «Cancel», Escape or closing the box stops the undo before any file is touched and remembers nothing (since `91d2ae1`,
  at Marius's word; SPC2.2, SPC2.5c, SPC2.5e, SPC2.5t); since `86d34e9` «Abort» stands in place of «Cancel», with the
  same effect (SOA3.1). The remembered answer is the single undo's, then kept by `undoMissingFileChoice()`, so a ticked
  answer in either box answers both (SPC2.7, SPC3); since `86d34e9` `undoKeptRecordChoice()` keeps it for every box that
  offers to drop a record (decision 15), and since Marius's `30cf0a0` the batch's two boxes keep an answer of their own
  (`undoChoiceKeepRecords(…, "b")`), apart from the single undo's. The summary says «Missing
  files: N», with «, removed from the history» when they were, in place of «Failed to perform UNDO for N files». The
  same box serves «Undo actions for the selection» (SPC2.6). The batch's files are read twice, once to count them. Rows
  kept for other reasons still stop «Undo last action(s)»: seen in passing N.

- ✅ **D. The batch undo's «Auto-rename» of a deleted file replaced a file of the new name** (run UW.4): it took a free
  name for the file set aside, «tmp_QPV_b [1].png», cut the prefix off and moved the restored file to «b [1].png» with
  overwrite on; an empty «b [1].png» there was lost. Fixed in `7061688` with finding 5.

- ✅ **E. One «Skip file» answer skips the batch undo's later deleted files whose paths are taken, with no box** (run UW.5,
  UX.10, SPE): the batch tests the last answer before it asks (`performOverwrite=3`), also when «Do not prompt again» was
  not ticked. Run again at `6e80101` (SPE): as written (SPE.1), and wider: in «Undo actions for the selection» a «Skip
  file» given in a move's conflict box skips the deleted files after it in the same way (SPE.3). Fixed in `4c1b96a`, as
  Marius chose (decision 12): a deleted file whose path is taken is skipped with no box only after a ticked «Skip file»,
  or with «On file name conflicts» set to «Skip files», as moves are; `askAboutFileCollision()` reports the answer «Do not
  prompt again» keeps (`doLastOption` 4), and the batch tests that. SPE.1 and SPE.3 show a box for each file; ticked,
  one box (SPE.2).

- ✅ **F. The temporary name shows** (run UW.5, UX.1, UX.2, UX.11, SPF): in the undo of a delete, the conflict box names the
  file set aside «tmp_QPV_b.png», and «Overwrite» sends it to the Recycle Bin under that name, so a restore from the bin
  brings back «tmp_QPV_b.png». The batch undo did both before the fix as well. Run again at `6e80101` (SPF): as written,
  in the single undo (SPF.1) and in the batch undo, with the box and without (SPF.2, SPF.3). Fixed in `8756835`, as Marius
  chose (decision 12): the box names the file by its own name, «b.png», while its size, date and preview come from the
  file set aside (`askAboutFileCollision()` takes the name to show). On «Overwrite» the restored file steps aside for a
  moment under a free «tmp_QPV_b [N].png», the other file takes its name back and goes to the bin, then the restored file
  takes the path: the bin holds «b.png» from its own folder (SPF.1-SPF.3). A failed step puts the files back as before the
  undo, and should the last rename fail, the file is reported restored under the temporary name (read, not run).

- ✅ **G. An empty file in the way was left as «tmp_QPV_a.png»** (run UW.8): the batch set it aside and restored the
  deleted file, then skipped the question, since its test of the file set aside (`FileRexists(…, 0)`) reads an empty file
  as missing. Fixed in `7061688`.

- ✅ **H. A folder in the way: the batch undo said the file was restored** (run UW.8): `FileMove` skips a folder with
  ErrorLevel 0, the restore returned 1 for the taken path, and the record was dropped while the deleted file stayed in
  the bin. Fixed in `7061688`: the folder is refused, and `restoreFileFromRecycleBin()` refuses a taken path.

- ✅ **I. The single undo of a delete left a database list's row marked deleted** (run UY.1; read for the filter): it
  pointed the list's entry at the path but never cleared the row's `isDeleted`, nor the «||» of the entry in the list
  behind a filter, both of which the batch undo does. Fixed in `7061688`.

- ✅ **J. After an «Auto-rename», the batch undo blanked a list entry** (run UW.9): a.png and b.png deleted together, only
  b.png's path taken: b.png came back as «b [1].png», then a.png's entry was emptied, its path taken from the previous
  file's answer. Fixed in `7061688`.

- ✅ **K. The batch undo of a copy that is not identical** (read; run SPK): with «Delete non-identical copies» off,
  neither `FileDelete` nor `FileRecycle` runs, and ErrorLevel, left at 0 by `GetFileAttributesEx()`, counts the copy as
  undone: the record is dropped though the copy stays, and for «File overwritten: Yes» the overwritten file is restored
  onto the copy's path (since `7061688` refused, -3, and counted in «Failed to recover»). First run at `6e80101` (SPK),
  with the option off, its default: as written. Two files copied together, one copy changed afterwards: «Finished
  performing undo on 2 files.» and the changed copy kept with no record (SPK.1); where that copy had replaced a file,
  «Failed to recover 1 overwritten files», and the replaced file stays in the bin with no record to bring it back
  (SPK.2). Fixed in `6c20778`, as Marius chose (decision 12): the copy and its record stay, and the summary says
  «Non-identical copies kept: N» (SPK.1, SPK.2); with the option on, as before (SPK.3). Such a record stops «Undo last
  action(s)» at its action (seen in passing N) until the option is ticked or the row is undone from the panel, which
  asks.

- ✅ **L. «Overwrite» in the undo of a delete leaves a listed file in the way unmarked** (read; run SPL): when the file at
  the path is itself an entry of the list, its entry keeps the path the restored file now holds, so two entries name one
  file; the move undo marks such an entry as deleted (`markReplacedListEntry()`), the undo of a delete does not. First
  run at `6e80101` (SPL): as written, for a file renamed onto the path by QPV (SPL.1), for one added to the list (SPL.2;
  the kit called `coreAddNewFiles()`, as «Paste» of files and a drop do after their question), and in a database list
  (SPL.4). In the batch undo the restored files' own entries stayed marked deleted, and the entries of the files in the
  way took their place (SPL.3, seen in passing P). Fixed in `3b94de5` with P, as Marius chose (decision 12): both undos
  mark the entry of the file «Overwrite» sends to the bin as deleted, as the move undo does (SPL.1-SPL.4). In a database
  list the rows stay as they were (seen in passing Q). Since Marius's `0c5e680` every `markReplacedListEntry()` call is
  commented out, these two and the move undo's among them: no undo marks the entry of the file in the way, and two
  entries name one file again (SPL.1-SPL.4, SPL.6, SOD.1, SOD.2, SPX.3, SQR.1, SQR.5, STR.1 at `228ec79`).

- ✅ **M. The first favourite cannot be added while no favourites file exists** (run SPA.2, SPA2.3-SPA2.5): adding a
  folder or a list to the folder favourites (`addFolderSldATfavorites()` :27398, from the favourites menu, the omnibox
  and the folders tree) deletes the favourites file before writing it again, and took any failed `FileDelete` for
  «ERROR: Failed to access the folder favourites list file.». With no file there, on a fresh setup or after «Remove all
  these from favourites», which deletes it, the delete fails too, so nothing could be added; on Windows `DeleteFile()`
  fails for a missing file as well (read). Found by the run of A at `ba6f1a5`. Fixed in `e6de1ee`: a missing file counts
  as an empty one; a file that exists and cannot be deleted still gives the error (SPA2.6, a read-only file).

- ✅ **N. Rows the batch undo keeps for other reasons still stop «Undo last action(s)» at their action** (read; run
  SPN, SPN2): seen in passing C's fix covers missing files only. A conflict skipped («Skip files», or «Skip file» in the
  conflict box), a folder at the initial path of a move or rename, a move or a restore that fails, and a copy whose copy
  is gone, which no count shows, keep their records: each «Undo last action(s)» takes the same files again and never
  reaches older actions. The panel's single undo still takes older records one at a time. First run at `0bfe788` (SPN):
  as written for eight causes, two files kept at each press and an older move never reached: «Skip files», «Skip file»
  in the box, folders at the first places, files held open, both copies deleted («Finished performing undo on 2
  files.» with no count), non-identical copies kept, deleted files whose paths are taken, and deleted files gone from
  the Recycle Bin. Wider (SPN2): when one record is left, the press runs the single undo, which keeps it on «Cancel» in
  its conflict box, a folder at the first place, a file gone from the bin or a copy deleted, so each press meets the
  same record again. Fixed in `e497519` and `fdd3795`, as Marius chose (decision 13). The batch drops the record of a
  copy whose copy is gone, as it drops moves already back, and counts «Copies already gone: N»; the single undo asks
  for such a copy with the missing-file box (SGC). After a press that kept records, a box lists their counts and asks
  «Remove them from the history? No file is moved or deleted.», with «Yes», «No» (the default) and «Do not ask again
  in this session», whose answer is remembered apart from the missing-file boxes' (one answer for all since `86d34e9`,
  and since Marius's `30cf0a0` one for the batch's two boxes, apart from the single undo's: a ticked answer in the
  missing-files box answers this box in the same press, SOA3.2); the summary adds «, removed
  from the history» to the lines counted, and an aborted batch asks nothing (SKD.1-SKD.4, SKD2.1, SKD2.2). When the press runs
  the single undo, its conflict box offers «Skip file», without the checkbox, and a record it keeps, by «Skip file», an
  error or «No» to a copy's question, gets the same box, naming the reason; «Cancel» asks nothing, and the panel's own
  undo has no «Skip file» (SKD.5-SKD.10, SKD2.3). In the batch, something other than a file at a copy's path now counts
  as failed.

- ✅ **O. «Overwrite» sends a file to the bin and keeps its record** (run SPX.3, SPO): a record of the file in the way,
  such as the rename that put it there, stays in the panel with «Safe to undo» «Yes», and names the restored file now:
  undone, it renamed the restored «b.png» to «c.png» (SPX.3). The move undo's «Overwrite» and the batch undo's leave
  such records the same way (read). A copy's record is kept under its source: undone, it would take the restored file
  for a non-identical copy and offer to delete it (read). First run in full at `0bfe788` (SPO): as written for the undo
  of a delete, of a rename and «Undo actions for the selection» (SPO.1-SPO.3), and wider for the copy: on «Yes» its
  undo sent the restored file to the Recycle Bin (SPO.4). Fixed in `8001ae0`, as Marius chose (decision 13):
  `dropRecordOfBinnedFile()` drops the record of the action that put the binned file there, a rename or move onto the
  path or the copy made there, wherever an undo's «Overwrite» bins a file (SOD.1-SOD.4). It reads the records newest
  first; one that moved a file away from the path, deleted one there or that the batch already undid ends the search,
  so a file in the way that no record put there, or that a later rename moved on, leaves the history as it is (SOD.5,
  SOD.6).

- ✅ **P. The batch undo of a delete finds the restored file's entry only while it is selected** (run SPX.1, SPL.3, SPY):
  with no entry selected, it looked for the path without the «||» of a deleted file (`detectFileID(imgPath, 1)`), so the
  files came back and their entries stayed marked deleted (SPX.1), and in a database list their rows too (SPY); with a
  listed file at the path, that file's entry took the restored file's place (SPL.3). With the entries still selected, as
  right after a batch delete, they came back (SPX.2). Found by the runs of L at `6e80101`. Fixed in `3b94de5` with L: the
  batch looks for «||» and the path, as the single undo does; the entries come back, and in a database list their rows
  are live again (SPX.1, SPL.3, SPY). At `228ec79` the entries still come back (SPX.1), but L's marking is off (SPL.3),
  and the rows stay marked deleted: seen in passing Y (SPY.1).

- ✅ **Q. In a database list, a restored file can be left with no row** (run SPL.4, SPL.5, SPQ): a QPV rename or move onto
  the path of a deleted file deletes that file's row (`moveSQLdbEntry()`), and the undo of the delete then updates the
  row by its number, which changes nothing and counts as done (`updateSQLdbEntry()`). After «Auto-rename» the entry
  «b [1].png» names a row that no longer exists, and the database holds none for the file (SPL.5), so it drops out of
  the list when the list is opened again (read); after «Overwrite» the row of the file sent to the bin stays live for
  the path, with that file's size (SPL.4). Run again at `0bfe788` with the list opened again (SPQ.1, SPQ.2): as written,
  and «b [1].png» drops out of the list then; after «Overwrite» the list shows b.png with the binned file's row and
  size. Fixed in `9cfaca6`, as Marius chose (decision 13): `restoredFileSQLrow()`, which both undos of a delete use,
  moves the file's own row as before and, when that row is gone, deletes the row another file holds at the path and
  writes a new one with the file's size and dates, numbered above the deleted row, whose number the binned file's entry
  keeps (SQR.1-SQR.3); a restored file whose row is there gets that row back (SQR.4).

- ✅ **R. In a database list, adding a file at a deleted entry's path adds no entry** (run SPL.6, SPQ.3, SPR):
  `coreAddNewFiles()` says «Adding 1 files to the current files list», but the list keeps only the entry marked deleted,
  and the database insert (`ON CONFLICT(fullPath) DO UPDATE SET isDeleted=0`) makes the deleted file's row live again,
  with that file's size. The panel is not involved; found by the runs of L. Traced at `0bfe788` (SPR): the insert takes
  its conflict branch, the last inserted row number does not change, so `addSQLdbEntry()` returns «err» and the file is
  taken for a duplicate; opened again, the list shows the file with the deleted file's size (SPQ.3). Fixed in
  `45d6ca6`, as Marius chose (decision 13): a row marked deleted at the path is deleted before the insert, so the file
  gets a new row and a new entry, as in a plain list, and the entry marked deleted stays for the undo of the delete; a
  listed file added again still adds nothing (SQR.5, SQR.6). The new entry names the wrong row: seen in passing T.
  `45d6ca6` went too far: the same mark stands for a file the data collection could not read, whose entry stays listed,
  and a list opened again loads a deleted file's entry unmarked; adding such a file again, or a file at such a path,
  gave a second entry, and the first named a row that was gone (SRB1, SRB2 on the text of `c1f18a0`). Since `ee0736d`
  the row goes only when the list holds the path as an entry marked deleted, R's case; elsewhere the insert revives the
  row, as before (SRB1, SRB2, STR.1). The database is asked first, so the list is read only for a path whose row is
  marked deleted. Since Marius's `0c5e680` the list test is gone: every row marked deleted at the path goes before the
  insert, as at `45d6ca6`, and SRB1.1 and SRB2.1 give the second entry again, the first naming a row that is gone (at
  `228ec79`).

- ✅ **S. Quick search does not find the history's items by «delete»** (read; run SPS): the keywords of «Undo history» and
  the «Undo previous/last action(s)» items name rename, move and copy, not delete (`kMenu()` at `eb7d34c`: :69426,
  :69552, :69554, :71437, :72686), though the history lists deletions and those items undo them. Offered with small
  thing j and not chosen; found while checking j. First run at `0bfe788` (SPS): as written, in the image view and the
  thumbnails, and wider: the main menu's «Undo history» (:70552), the one Quick search lists, has no action word among
  its keywords, so «rename» misses it too. Fixed in `a6190b3`, as Marius chose (decision 13): the six items have
  «delete», and that «Undo history» has «rename move copy delete», as the menu bar's has; «delete» and «rename» list
  them (SPS).

- ✅ **T. A database list gives each file it adds the row number of the next one** (run SPT.1): `coreAddNewFiles()` puts
  `sqlDBrowID` in the new entry after `addSQLdbEntry()` has counted it up, so the entry names the row the next added
  file gets, or none. c.png and d.png added to a database list got rows 3 and 4 and entries naming 4 and 5; QPV's delete
  of c.png then marked d.png's row deleted and left c.png's live. «Paste» of files, drops, «Add files», Quick search's
  «Import image into list» and the import of a plain-text list add files this way, and R's fix adds its entries so.
  Found by the runs of R's fix. Fixed in `854c0e3`, as Marius chose (decision 14): the entry takes the number of the row
  just written; the delete of c.png marks c.png's row (STU.1); a file added at a deleted file's path names its row, and
  after the undo of that delete with «Overwrite» no two entries name one row, where two did before the fix (STR.1).

- ✅ **U. The panel lists as «Yes» an older rename whose file a later rename moved on** (run SPT.2): «Safe to undo» reads
  each record alone. b.png deleted, x.png renamed b.png and then c.png, the deleted b.png restored: the rename x.png →
  b.png reads «Yes», and undone, it renamed the restored b.png to x.png, though x.png's file is c.png. Found by the
  check of O's fix that keeps such a record (SOD.6). Fixed in `5619897`, as Marius chose (decision 14): «Safe to undo»
  reads «No» for a rename, move or copy whose file a later action moved away, replaced or deleted, and its undo refuses:
  «ERROR: Undo RENAME refused. A later action moved, replaced or deleted the file at: … Undo it first: RENAME, <date>,
  #3.» (STU.3; a copy whose copy a later rename moved, STU.4); «Undo actions for the selection» counts such a record
  failed (STU.5). `fileActsTouchedPaths()` maps each path to the newest record that put a file there, moved one away or
  deleted one there; a later record of the same action does not count, so names swapped in one action undo together
  as before (STU.6). The panel builds the map once for its list, and the batch once for its run.

- ✅ **V. The batch undo bins the only copies of files whose sources are gone** (run SPT.3): with «Delete non-identical
  copies» ticked, it takes a copy whose source is missing for a non-identical copy, sends it to the Recycle Bin and
  drops the record. x.png and y.png copied together, both sources deleted outside QPV: «Finished performing undo on 2
  files.» and both copies in the bin. The single undo offers to make the source again from the copy (finding 4); with
  the option off the batch keeps the copies (seen in passing K). Found while reading N's fix. Fixed in `c1f18a0`, as
  Marius chose (decision 14): the batch keeps such copies and counts «Copies kept, sources missing: N», and their
  records go to N's box (STU.7).

- **W. A database saved again at a list's path can refuse a new row** (run STU.2; read): `addSQLdbEntry()` takes a
  row for a duplicate unless the last inserted row number, with the list's path, differs from the one it noted at its
  previous insert (a `Static`). In STU, STU.1 added rows 3 and 4 to a database list; STU.2 saved another database at
  the same path and added a file, whose row got number 4: the row was written, the file was taken for a duplicate and
  got no entry, so it shows only once the list is opened again. The same could happen when a database list is saved
  over another's file in one session. In its own process the same steps add the entry (STR.1). Found by the runs of
  T.

- **X. A folder added to a database list may give its files the row numbers of the next ones** (read): `GetFilesList()`
  (:90921 at `ee0736d`) and `oldGetFilesList()` (:90560, :90598) put `sqlDBrowID` in the new entry after
  `addSQLdbEntry()` has counted it up, as `coreAddNewFiles()` did before T's fix, in a database list where they add the
  entries themselves (their `factCheck` not 0). Which routes reach that branch was not traced: where a database list
  reads its entries back from the database after the scan, as the folder import of a .SLDB does, the numbers are right.
  `SaveDBfilesList()` gives the number before counting it up. Found while checking that T's site was the only one; not
  run.

- ✅ **Y. In a database list, the batch undo of a delete leaves the restored files' rows marked deleted** (run SPY.1,
  SQR.3 at `228ec79`): Marius's `0c5e680` makes `restoredFileSQLrow()` return 0 when `CurrentSLD` is empty, and
  `batchUndoFileActs()` empties `CurrentSLD` while it runs (:97275 at `30cf0a0`). So the files come back, the summary
  adds «Failed to update the database entries of 2 files», and their rows stay marked deleted (SPY.1, where `c1f18a0`
  made them live); a file whose row a rename had deleted gets none, and drops out when the list is opened again
  (SQR.3). The single undo keeps `CurrentSLD` and writes its row (read). Found by comparing the runs at `228ec79` with
  those at `c1f18a0` and `ee0736d`. Fixed by Marius in `5d16f13`: the guard tests `SLDtypeLoaded` alone (not run).

---

## Checked and found correct

- **The record numbers never collide** (run ht-test 1, 2): assigning an empty value keeps the key, so `Count()` never
  shrinks; five records, two of them on one path, took 1, 2, 3, 5 and 7. Since `f87a500` the table starts anew once its
  last record goes, as after «Clear history»: the numbers start again at 1, with no record left to collide with
  (SMI2.5).
- **«Undo selected action»** on a rename (UB.3, UC.2); on a copy (UA.1, its first step); on a deleted file, through the
  kit's Recycle Bin stand-in (UK.1: the file back, its list entry back); on a move that overwrote a file, the
  overwritten file restored (UK.2); on a move whose first place is taken, through the conflict box's «Auto-rename»
  (UK.3: «x [1].png») (run).
- **The row's details** on a double-click, for a rename, a copy and a delete (UG.1) (run).
- **F5** fills the list again (UI.3) (run); **«X»** empties the box and fills the list again (:97767-97771) (read).
- **The plain filter and «begins with»** (UE.1, UE.4) (run); a single character is ignored (UE.9).
- **«See all as files list»** closes the panel and opens the list as `\QPV\file-acts-history.SLD` (UI.4) (run); F5
  builds it again through `RefreshFilesList()` (:66580-66582) (read).

---

## Decisions to make before fixing

1. Finding 1: should the single undo refuse «Impossible» rows as the batch undo does, keep the record and say why, or
   offer to drop the record? Should it test that the file exists before the move in any case, and create no folder
   then? **Answered** in `cc40606`: it tests for the file before anything else and makes no folder; when the file is
   missing, it asks whether to drop the record («Yes», «No», «Cancel»; «Yes» and «No» alone since `86d34e9`), and «Do
   not ask again in this session» repeats «Yes» or «No» until QPV closes.
2. Finding 2: should the clean-up clear exactly the record undone, and point the path key at the newest record left
   (the search stopping at its first match from the top)? **Answered** in `e70306b`: yes.
3. Finding 3: should `friendlyFileUndoInfos()` and `identifyLastUndoFileAct()` compare with `==`? A case-only rename then
   reads «Rename» (its folders still match), and the undo reaches the branch written for it. **Fixed** in `06bf5c2` as
   proposed; «Safe to undo» reads «Yes» for such a rename, and the batch undo renames it back as the multi-rename does.
4. Finding 4: for a move or a rename whose file is back at its origin, should the undo drop the record as already undone,
   with a message, keep it, or keep the offer to copy? For a copy whose source is gone, keep the offer to make the source
   again? Should «Safe to undo» say more than «Yes» for copies (small thing d)? **Answered** in `3219013`: the undo asks
   whether to drop the record, with finding 1's box and its remembered answer; the batch undo drops such records and
   counts them; a copy whose source is gone keeps the offer; small thing d is left for later.
5. Finding 5: should the single undo handle the file in the way as the batch undo does (move it aside, restore, ask), or
   refuse with a message? Should `restoreFileFromRecycleBin()` tell a restored file from one already there? **Answered**
   in `7061688`: as the batch undo, through one helper both undos use, which mends the batch's faults D, G, H and J; a
   folder at the path is refused; `restoreFileFromRecycleBin()` refuses a taken path (-3).
6. Finding 6: a question before clearing, another Alt letter, or both? **Answered** in `5a7c35a`: both; «Clea&r history»
   (Alt+R), and «&Close» (Alt+C).
7. Finding 7: «Select an action first» when no row is selected? Should the list keep a row selected after an undo?
   **Answered** in `af7a388`: «WARNING: No action is selected.»; a record still listed after the undo keeps its row
   selected, and nothing is selected after a successful undo.
8. Finding 8: «#» as «Integer»; the date as a hidden column that sorts, or shown as yyyy-MM-dd; «Resulting path» and
   «Safe to undo» as text? **Answered** in `3bff62b`: «#» as «Integer», «Resulting path» and «Safe to undo» as text, and
   the date shown as «yyyy-MM-dd, HH:mm» wherever it shows.
9. Finding 9: should the filter test the row as shown (type, both paths, the date as shown), or the paths alone?
   **Answered** in `9c728ab`: the type, both paths and the date as listed, each on its own; in «Private mode UI» the
   paths as listed, masked.
10. The small things: which ones; and for e, should «See all as files list» list in time order and leave out the names
    no file has? **Answered** in part: a, fixed in `76e5c04` («Apply» as the default button; Enter on a row does
    nothing), and g, fixed with finding 9. Then i, j, k and l, with c for k's Ctrl+double-click: i in `f87a500`, a new
    table once the last record goes; j in `c7f6bc6`, «…delete actions of this session»; k in `47df2c6`, a paragraph
    worded as the «Auto-select duplicates» box; c in `4874ed6`, the button's own function; l in `eb7d34c`, the five and
    two more.
11. Seen in passing A, B and C: should the favourites refuse the history list or open it; what should tell one action
    from another; should the batch undo drop its «Impossible» records, ask, or pass over them? And M, found while
    checking A: fix it now? **Answered** in `3c23830`, `cbab8cf`, `06b0c89` and `e6de1ee`: refuse it, and «Remove
    inexistent entries» drops a stored one; the time stamp and a number counted in the session; ask once, sharing the
    single undo's remembered answer (the batch's own since `30cf0a0`), and with «Cancel» since `91d2ae1`, which he asked
    for after the fix («Abort» since `86d34e9`); M fixed.
12. Seen in passing E, F, K and L: should only a ticked «Skip file» skip with no box, or every conflict ask; should the
    box and the bin show the file in the way by its own name; how should the summary count a non-identical copy kept;
    should L's fix cover P, the batch's lookup it needs, and Q? **Answered** in `4c1b96a`, `8756835`, `6c20778` and
    `3b94de5`: a ticked answer only; both the box and the bin; «Non-identical copies kept: N»; L and P, with Q left open.
13. Seen in passing N, O, Q, R and S: should «Undo last action(s)» pass over the records it keeps or ask to drop them,
    which records, with what remembered answer, and how should a one-file action's conflict be skipped; what of a copy
    whose copy is gone; should «Overwrite» drop the record of the file it bins or make it a deletion; should a restored
    file get a row of its own; should a file added at a deleted file's path get a new row and entry or take the deleted
    entry; which keywords? **Answered** in `e497519`, `fdd3795`, `8001ae0`, `9cfaca6`, `45d6ca6` and `a6190b3`: ask to
    drop them (not my recommendation, which was to pass over them), every record kept, with an answer remembered apart
    from the missing-file boxes' (shared since `86d34e9`, with the batch's missing-files box alone since `30cf0a0`,
    decision 15), and «Skip file» in the one-file box; drop the gone copy and count it; drop the record; a row of its
    own; a new row and entry; «delete» on the six items and the action words on the main menu's «Undo history».
14. Seen in passing T, U and V, found while fixing N to S: fix the row number of an added file now; mark a record whose
    file a later action moved on and refuse its undo, or ask; keep a copy whose source is gone, or make the source again
    from it? **Answered** in `854c0e3`, `5619897` and `c1f18a0`: fix it now; «No» and a refusal that names the later
    action; keep such copies and count them.
15. After the fixes, Marius asked for one function in place of `undoAskDropRecord()` and `undoKeptRecord()`, one
    remembered answer in place of `undoMissingFileChoice()` and `undoKeptRecordChoice()`, «Yes» and «No» alone when
    «Undo file action on focused item» asks, and «Abort» in place of «Cancel» in batch mode. Asked: which single undos;
    one box helper for the single box and the batch's two; the box's closing words; which batch boxes. **Answered** in
    `86d34e9`: every single undo; no helper around `msgBoxWrapper()` (the batch's boxes stay written out), and
    `undoKeptRecord()` kept as the one function once he heard of its 12 calls; each box's words as they were, the calls
    passing the whole question; «Abort» in the missing-files box alone, the conflict boxes keeping «Cancel». Then
    Marius's `30cf0a0` renamed them `undoKeepRecordsPrompt()` and `undoChoiceKeepRecords()` and gave the batch's two
    boxes an answer of their own (`undoChoiceKeepRecords(…, "b")`): a ticked answer in the single undo's boxes no
    longer answers the batch's, nor the other way round. At his word the parameters `msgo`, `msgu` and `msgq` became
    `outcome`, `cause` and `question` (`d1296c4`).

---

## How this was checked

Kit: `.claude/scratch/file-undo-history-panel-2026-12-02/` (README.txt). The real application under headless Wine (the
private Wine of the FreeImage fork), on the stock AutoHotkey 1.1.37.02; the source is `quick-picto-viewer.ahk` at
`01aff2b` (sha256 `ea73f191cf7ce5af…`).

- `run-ht.sh` runs `ht-test.ahk`: `lib/hashtable.ahk` alone, for an empty value's key, the record numbering, the order of
  a `For` loop and the letter case of keys.
- `run.sh <tag> <test function> [source]` copies the source into `app/` (a copy of
  `../customize-toolbar-2026-12-01/app`), appends `app/test-wrappers-sc.ahk` and `tests-uh.ahk`, applies `app/patch.py`,
  `app/patch-ff.py` and `patch-uh.py`, restores the INIs from `ini-snap/`, and writes `results/<tag>.txt`.
- `patch-uh.py`: a kit variable stands in for the held Ctrl in the list's handler; log lines for each single undo and
  for the record the clean-up clears.
- Each batch starts from an empty folder `<work>` with the files it needs, opened as the list, the first file shown, and
  an empty history. The records are made by the app's own functions: `QuickMoveFile2Dest()` for copies and moves,
  `BTNrenameSoloFileAct()` for renames (the rename box's own call), `DeletePicture()` for deletes.

The batches, in `tests-uh.ahk`:

- **UA**: three copies of one file undone from the newest down; two copies, the older one first; the menus' «Undo file
  action» three times.
- **UB**: a rename of the letter case alone, through the panel and the menus; a real rename for contrast.
- **UC**: «Undo selected action» with no row selected; again after an undo.
- **UD**: sorting by «Initial full path», «#», «Resulting path», «Date and time» and «Safe to undo»; **UD0**: which way
  of clicking a header sorts headless.
- **UE**: the filter with plain text, «ends with», «begins with», the type words, the date as shown and the stored time
  stamp; Enter in the box.
- **UF**: «Clear history» by a click and by Alt+C.
- **UG**: the row details of a rename, a copy and a delete; Ctrl+double-click.
- **UH**: a move whose file went back by hand, through the panel and through the batch undo (two files); copies whose
  copy or source is gone.
- **UI**: sixteen records, then Enter and F5 on the list and «See all as files list»; three records of one file.
- **UJ**: the filter through «Large UI fonts»; the filter in «Private mode UI».
- **UK**: a deleted file; a move that overwrote a file; a move whose first place is taken; an «Impossible» move whose
  first folder is gone; `Count()` with no record left.
- **UL**: a file renamed twice, the older record undone first.

What the kit stood in for: buttons were pressed by a `WM_COMMAND` (BN_CLICKED) posted to the panel; rows were selected
with `LV_Modify()`; the double-click handler was called directly; Enter, F5 and Alt+C were posted to the list or the box
as key messages; header clicks were sent as `LVN_COLUMNCLICK` notifications (UD0); message boxes were answered by a
timer, the conflict box by a native timer (it waits under `Critical`); the Recycle Bin was the kit's stand-in, which
restores from Wine's trash; files moved or deleted «outside QPV» were moved or deleted by the test; UD.2's three records
of other days were written by the kit. The panel, the single undo and the batch undo ran unchanged but for the kit's
log lines and its stand-in for the held Ctrl.

Not run: Windows; the real Recycle Bin (finding 5); the title bar's «X»; the menus shown; Quick search, F8 and a custom
key as routes in.

**The fixes' runs, 2026-12-03.** The same kit, on the texts of `e7970a4` and `e12077d` (before) and of `e70306b` and
`cc40606` (after); `fix/` holds the texts and the run scripts `run-fix.sh` and `run-fix-b.sh`, and `results/` the logs
(`-head`, `-fix2` for `e70306b`, `-fix`). `patch-uh.py` takes either signature of `undoFileActUpdateIMGindex()` and logs
the record it clears; UK.4 and UL.1 answer the new box «No». New batches:

- **UM**: finding 1: UL with a third step; UK.4's state through «Undo last action(s)»; an empty file at the first place;
  a folder at the record's path; the box answered «No», «Yes», «Cancel» and closed.
- **UN**: finding 2: a file moved a → b → a → b, the oldest record undone from the panel; three copies undone by «Undo
  last action(s)».
- **UO**, **UP**: «Do not ask again in this session» ticked with «Cancel», then «Yes» (UO), and with «No» (UP); then a
  second record, and the menus' «Undo file action».
- **UQ**: moves undone in order, newest first: one file moved st\a → st\b → st\c → st\d, from the panel, the menus and
  «Undo last action(s)»; three files moved together along the same folders, and between st\a and st\b five times, a
  second apart, by «Undo last action(s)» and «Perform operation» in the multiple undo panel.
- **UR**: UQ's one-file moves a second apart, by «Undo last action(s)».

The box was ticked by the kit (`uhAnswerTicked()`); `doUndoFileActsChronos()` stood in for Ctrl+Shift+Z.

**The runs of findings 3 and 4, 2026-12-03.** The same kit, on the text of `7a7c1cf` (before; UB and UH ran on
`cc40606`'s, the same text) and on those of `06bf5c2` (`-fix3`) and `3219013` (`-fix34`); `fix/run-fix34.sh` runs them, and
`fix/loadcheck.sh` loads both texts in stock AutoHotkey 1.1.37.02. UA, UC, UG, UK, UL, UN, UO, UP, UQ and UR log the
same as on `cc40606`, time stamps aside; UB, UH and UM change as findings 3 and 4 say. New batches:

- **US**: finding 3: a case-only rename undone from the panel, the menus and «Undo last action(s)»; two of one second
  undone through the multiple undo panel. Finding 4: a rename whose file got its first name back outside QPV, from the
  panel; a one-file move gone back, by «Undo last action(s)»; two moves gone back, with an older move behind them, by
  «Undo last action(s)» twice.
- **UT**: two case-only renames of one second, «Undo last action(s)» with each «On file name conflicts» choice, set by
  `GuiControl, Choose` and logged («Ask user» last: a conflict box would wait under `Critical`); three files moved
  together, one back outside QPV, one left, one gone with a folder of its name at its origin.
- **UU**, **UV**: the answer the two boxes share: ticked «Yes» on an «Impossible» row, then a «Maybe» row (UU); ticked
  «No» on a «Maybe» row, then an «Impossible» row and the menus' «Undo file action» (UV).

**The runs of findings 5, 6 and 7, 2026-12-03.** The same kit, on the text of `77c93e5` (before) and on the fixed one,
`fix/qpv-fix567.ahk` (`-fix567`), the text of `af7a388`; `fix/run-fix567.sh new|uw3|regress` runs them, and
`fix/loadcheck-wt.sh` loads the texts of `7061688`, `5a7c35a` and `af7a388` in stock AutoHotkey 1.1.37.02. `run.sh` now
takes `lib/` from `QPV_LIB` when it is set: the runs before the fix that changed `lib/shell-stuff.ahk` used the `lib/` of
`77c93e5` (`fix/head-lib`). Wine's Shell.Application lists the Recycle Bin's items but hangs on reading one, so
`restoreFileFromRecycleBin()` cannot run whole under Wine. The kit's stand-in `uhRestoreLikeShell()` (`scRestoreAnswer=3`,
hooked in by `patch-uh.py`) runs the function's search by path and size, its wait for the file and its return, around a
stand-in for the Restore verb (`uhVerbAction`); on the fixed text `patch-uh.py` moves the guard of a taken path above the
kit's hook, so the guard runs as written. New batches:

- **UW**, **UW2**: finding 5 before the fix: a file, a folder or an empty file at the deleted file's path, undone from
  the panel and by «Undo last action(s)»; the batch undo of two such files with «Auto-rename», and with «Ask user»
  answered «Skip file».
- **UW3**: two files deleted together, one path taken, the batch undo with «Auto-rename» (J), at `77c93e5` and fixed.
- **UX**: finding 5 fixed: the conflict box answered «Auto-rename», «Overwrite», «Cancel»; an empty «b [1].png» there
  already; a folder and an empty file at the path; «Undo last action(s)» for one file; the batch undo with
  «Auto-rename», «Overwrite», and «Ask user» answered «Skip file» and «Cancel».
- **UY**: a database list (saved by `SaveDBfilesList()` and opened again): the path free, then taken with
  «Auto-rename»; the rows logged; at `77c93e5` and fixed.
- **UZ**: findings 6 and 7: «Clear history» answered «No», «Yes», then with no record left; Alt+R; Alt+C; «Undo
  selected action» with no row, after a successful undo, and after a declined one.
- **UZ2**: «Clear history» with both records undone (UZ.9); a deleted file's undo cancelled at the conflict box, then
  done with «Auto-rename» (UX.13).

The conflict box was answered by the kit's native timer (`scArmBoxAnswer()`). UF and UW press the changed buttons with no
answer armed, so they serve as the runs before the fixes only. The earlier batches US, UT, UU, UV, UB, UH, UK, UM, UO,
UP, UQ, UR, UA, UN, UL, UC and UG log on the fixed text as on `3219013`'s, time stamps aside, but for finding 7's lines
(UC; the rows selected again in UL.1 and UM.1) and UQ.3, whose moves fell in the seconds differently (seen in passing B).

**The runs of findings 8 and 9 and small thing a, 2026-12-03.** The same kit, on the text of `f1dad20` (before;
`fix/qpv-head-f1dad20.ahk`, whose code is `af7a388`'s) and on the fixed one, `fix/qpv-fix89a.ahk` (`-fix89a`), the text
of `76e5c04`. `fix/run-fix89a.sh new|regress` runs them, and `fix/loadcheck.sh` loads the texts of `3bff62b`, `9c728ab`
and `76e5c04` in stock AutoHotkey 1.1.37.02. `fix/qpv-exp-default.ahk` is the text of `f1dad20` with «Apply» made the
default button and nothing else (`UE2-expdef`). `fix/normdiff.sh` now blanks the dates of both forms. New batches:

- **UE2**: «gamma» typed in the filter box and Enter pressed there; then the box emptied through «Apply», «beta» typed,
  row 2 selected and Enter pressed on the list; at `f1dad20`, with the default button alone, and fixed. The kit cannot
  find the «X» button, which `GuiAddButton()` makes, so it empties the box through «Apply».
- **UE3**: a rename, a copy and a deletion, filtered by «>» and «/» on the copy's and the deletion's columns and on the
  type, by two terms, a wildcard, the date's day and time, «/» on the date, «Yes», the stored stamp and a regular
  expression; then by a name, a folder, the type and the date in «Private mode UI».

UD and UE at `f1dad20` (`-head89a`) log as in the audit, the day aside. The earlier batches log on the fixed text as on
`af7a388`'s (UI and UJ as in the audit), dates and time stamps aside, but for UJ.2 (small thing g); UQ.3, whose moves
fell in the seconds differently (seen in passing B); UX.12, whose conflict box was answered before it showed the image
sizes; UY, whose image changes logged in another order; and the image UI ends on, picked at random.

**The runs of seen in passing A, B, C and M, 2026-12-03.** The same kit, on the text of `ba6f1a5` (before;
`fix/qpv-head-ba6f1a5.ahk`) and on those of the four fixes: `fix/qpv-fixA.ahk` (`3c23830`), `fix/qpv-fixAM.ahk`
(`e6de1ee`), `fix/qpv-fixAMB.ahk` (`cbab8cf`) and `fix/qpv-fixAMBC.ahk` (`06b0c89`); `fix/loadcheck.sh` loads the four
in stock AutoHotkey 1.1.37.02. New batches:

- **SPA**: seen in passing A at `ba6f1a5`: two renames, «See all as files list», «Add/remove current files list to
  favourites» with no favourites file (M) and with an empty one, the favourite chosen from the folder's list, «Remove
  inexistent entries».
- **SPA2**: A and M fixed: the history list refused; four favourites written by the kit, then «Remove inexistent
  entries»; with no favourites file, a folder added, removed by the same item and added again after «Remove all these
  from favourites»; a read-only favourites file. Also at `ba6f1a5`.
- **SPB**: seen in passing B: x.png moved twice within one second and once more a second later, «Undo last action(s)»
  three times; x.png and y.png moved one at a time within one second, after an older move of z.png; the same a second
  apart. At `ba6f1a5` and on `cbab8cf`'s text.
- **SPC**: seen in passing C at `ba6f1a5`: x.png and y.png moved together and deleted outside QPV, after an older move
  of z.png, «Undo last action(s)» three times; w.png, x.png and y.png moved together, x.png and y.png deleted.
- **SPC2**: C fixed: SPC's first state with the box answered «No», closed and «Yes»; the second with «Cancel», Escape, a
  ticked «Cancel» (from `91d2ae1`) and «Yes»; «Undo actions for the selection» with «No», ticked «No», then no box, and
  the panel's single undo with no box.
- **SPC3**: C fixed: the single undo's box ticked «Yes» on one of three missing files of a batch move, then the batch
  undo of the other two, with no box.

The moves «within one second» were made back to back once a new second started (`uhMovesOneSecond()`); «Undo actions for
the selection» ran as `batchUndoFileActs("sel")`, the call «Perform operation» makes for that option. Since `cbab8cf`
two single renames are two actions: US.4 and UT, which need one action of two case-only renames to reach the batch undo,
have the kit give their records one stamp (`uhOneAction()`), as a batch stamps its records; UT runs as `testUhTC`, whose
UT.4 answers the new batch box «No». `fix/run-fixabc.sh regress` runs the earlier batches on the text of `06b0c89`
(`-fixabc`), and `fix/normdiff2.sh` compares their logs with `-fix89a`'s, leaving out the action number after a stamp.
They log the same, but for UT.4 (seen in passing C: the box, and «Missing files: 1» in place of «Failed to perform UNDO
for 1 files»); UQ.3, whose two moves of one second are now undone one per step (seen in passing B); UE3.9, whose filter
types the time of the run; and the image UI ends on, picked at random.

After `91d2ae1` («Cancel» in the batch box) SPC2 ran again with the «Cancel» steps (`-fixCancel`, text
`fix/qpv-fixCancel.ahk`); SPC3 and UT log as on `06b0c89`, but for the box's new button.

**The runs of seen in passing E, F, K and L, 2026-12-03.** The same kit, on the text of `6e80101` (before;
`fix/qpv-head-6e80101.ahk`, `-head`) and on those of the four fixes: `fix/qpv-fixE.ahk` (`4c1b96a`),
`fix/qpv-fixEF.ahk` (`8756835`), `fix/qpv-fixEFK.ahk` (`6c20778`) and `fix/qpv-fixEFKL.ahk` (`3b94de5`, `-fixEFKL`), which
`fix/mkfix-efkl.py` builds; `fix/loadcheck.sh` loads the four in stock AutoHotkey 1.1.37.02, and
`fix/run-fixefkl.sh new|regress` runs them. New batches:

- **SPE**: E: two deleted files whose paths are taken, «Ask user», «Skip file» not ticked, then ticked (the box's
  checkbox ticked by a native timer, `uhArmBoxTicked()`); «Undo actions for the selection» of a move whose initial path
  is taken and of a deleted file whose path is taken, «Skip file» not ticked.
- **SPF**: F: the single undo of a deleted file whose path is taken, «Overwrite»; the batch undo of two, «Ask user» with
  «Overwrite» at each box, and «On file name conflicts» «Overwrite».
- **SPK**: K: two files copied together, three bytes appended to one copy outside QPV, «Undo last action(s)» with
  «Delete non-identical copies» off; the same where that copy had replaced a file; the same with the option on.
- **SPL**: L: b.png deleted, then c.png renamed b.png by QPV, the delete's record undone from the panel with
  «Overwrite»; b.png deleted, another b.png put at its path and added to the list (`coreAddNewFiles()` called by the kit),
  «Overwrite»; two deleted files with files in the way added to the list, «Undo last action(s)» with «Overwrite»; the
  first in a database list with «Overwrite» and «Auto-rename», the second in a database list (R).
- **SPX**: P: two files deleted together, the selection dropped, then kept, «Undo last action(s)»; O: SPL.1's state,
  then the rename's record undone from the panel.
- **SPY**: P in a database list: two files deleted together, the selection dropped, «Undo last action(s)»; the rows
  logged before and after.

The earlier batches log on the text of `3b94de5` (`-fixEFKL`) as on `06b0c89`'s (`-fixabc`), `91d2ae1`'s (`-fixCancel`:
SPC2, SPC3, UT) and `af7a388`'s (`-fix567`: UW3), time stamps aside, but for the conflict box of the undo of a delete,
which names the file in the way «b.png» (UX, UY, UZ2: F); UX.2's and UX.11's Recycle Bin, which holds «b.png» and
«a.png» from their own folders (F); UX.10, which shows a box for each file (E); UE3.9, whose filter types the time of the
run; UY, whose image changes logged in another order; and the image UI ends on, picked at random. SPE ran on the text
of `4c1b96a` as well (`-fixE`), SPF on that of `8756835` (`-fixEF`) and SPK on that of `6c20778` (`-fixEFK`): they log as on
`3b94de5`'s, but for the temporary name in SPE's boxes, which `8756835` mends. Not run: Windows; the real Recycle Bin (the
kit's stand-in restores, as for finding 5); the failure paths of the steps on «Overwrite» (F).

**The runs of small things c, i, j, k and l, 2026-12-03.** The same kit, on the text of `7cfcc89` (before;
`fix/qpv-head-7cfcc89.ahk`, `-head`) and on those of the five fixes, which `fix/mkfix-ijkl.py` builds:
`fix/qpv-fixI.ahk` (`f87a500`), `fix/qpv-fixIJ.ahk` (`c7f6bc6`), `fix/qpv-fixIJC.ahk` (`4874ed6`), `fix/qpv-fixIJCK.ahk`
(`47df2c6`) and `fix/qpv-fixIJCKL.ahk` (`eb7d34c`, `-fixIJCKL`); `fix/loadcheck.sh` loads the five in stock AutoHotkey
1.1.37.02, and `fix/run-fixijkl.sh new|regress` runs them. `patch-uh.py` takes either form of the list handler's Ctrl
branch. New batches:

- **SMI**: small things i, j and k: a rename, a copy and a deletion; the menus built; the panel's first line and its
  height, also with «Large UI fonts»; «Help»; every record undone from the panel; the menus built again; «Undo history»
  and «Undo previous file action(s)» chosen, through their functions. At `7cfcc89` and fixed.
- **SMI2**: i: the last undo ending each way: two files moved together, by «Undo last action(s)»; a missing file dropped
  through the single box; two dropped through the batch box; the menus' «Undo file action»; a new action after it,
  listed and undone; two single moves, by «Undo actions for the selection»; `Count()` after each. At `7cfcc89`, on i's
  own text (`-fixI`) and fixed.
- **SMC**: c: Ctrl+double-click on a rename's row; on an «Impossible» row, the box answered «No», then «Yes». At
  `7cfcc89`, on c's own text (`-fixIJC`) and fixed.

The menus were built as the app builds them, and not shown: the menu bar's «Edit» by `InvokeMenuBarEdit(0, 1)`, the
files menu by `createMenuCurrentFilesActs()`, the part of the main context menu that holds «Undo history» by
`createMenuBonusNoImageOpened()`, and in the thumbnails, which `MenuDummyToggleThumbsMode()` entered, the main context
menu by `BuildMainMenu()` with `mustPreventMenus=1`, Quick search's way, which records the items in `kMenu()`'s lists
without adding them to the menu: the kit read those lists.

`fix/run-fixijkl.sh regress` runs the 36 earlier batches on the text of `eb7d34c` (`-fixIJCKL`). Compared by
`fix/normdiff2.sh` with their logs on the text of `3b94de5` (`-fixEFKL`), whose undo code `7cfcc89` keeps, 25 log the
same, and the other eleven differ only as follows: UG.2 and UG.3 (c: the list filled again, the undone row gone); UK.1
and UZ.9 (i: `Count()` 0 with no record left); UE3.9, whose filter types the time of the run; SPE and UX, whose conflict
box showed the image sizes before its answer in one run and not in the other; SPK, whose Recycle Bin names its item with
a random suffix; SPL, SPY, UI and UY, in the images shown after a random pick or a list opened again.

Not run: Windows; the menus shown; a held Ctrl.

**The runs of seen in passing N to V, 2026-12-04.** The same kit, on the text of `0bfe788` (before; the code of
`eb7d34c`, `fix/qpv-fixIJCKL.ahk`, `-head`) and on those of the fixes: `fix/qpv-fixN1.ahk` (`e497519`),
`fix/qpv-fixN2.ahk` (`fdd3795`), `fix/qpv-fixN2O.ahk` (`8001ae0`), `fix/qpv-fixQ.ahk` (`9cfaca6`), `fix/qpv-fixQR.ahk`
(`45d6ca6`), `fix/qpv-fixQRS.ahk` (`a6190b3`, `-fixNOQRS`), `fix/qpv-fixT.ahk` (`854c0e3`), `fix/qpv-fixTU.ahk`
(`5619897`) and `fix/qpv-fixTUV.ahk` (`c1f18a0`, `-fixTUV`); `fix/loadcheck-wt.sh` loads the nine in stock AutoHotkey
1.1.37.02. `fix/run-fixnoqrs.sh new|regress` runs the batches of N to S and the earlier ones on the text of `a6190b3`,
and `fix/run-fixtuv.sh new|regress` those of T to V and every earlier one on the text of `c1f18a0`. `patch-uh.py` takes
either signature of `corefileUndoAction()`. New batches:

- **SPN**: N at `0bfe788`: z.png moved alone, a second later x.png and y.png moved, copied or deleted together and kept
  by each of eight causes, made outside QPV (files or folders at the first places, the files held open, the copies
  deleted or changed, the Recycle Bin emptied); «Undo last action(s)» twice each.
- **SPN2**: N's single undo at `0bfe788`: three files moved together, one first place taken, «Skip files», then the record
  left, its conflict box «Cancel»; one-file actions kept by «Cancel» in the conflict box, a folder at the first place, a
  file gone from the bin and a copy deleted; «Undo last action(s)» twice each.
- **SPO**: O at `0bfe788`: SPX.3; q.png renamed r.png, x.png renamed y.png and w.png renamed x.png, the second rename
  undone with «Overwrite» from the panel and through «Undo actions for the selection», then the third; a move undone
  with «Overwrite» onto a copy made at its first place, then the copy's record.
- **SPQ**: Q and R at `0bfe788`: SPL.4-SPL.6, the database list opened again after each; R in a plain list.
- **SPR**: R's cause at `0bfe788`: `addSQLdbEntry()` called as `coreAddNewFiles()` calls it, at a deleted file's path and at
  a new path; its return, the row numbers and the rows.
- **SPS**: S: «rename», «history», «undo», «delete», «deleted», «undelete», «restore deleted», «recover deleted» and «undo
  delete» typed into Quick search, in the image view and in the thumbnails; at `0bfe788` and fixed.
- **SGC**: N's gone copies fixed: two copies gone, «Undo last action(s)» twice; one copy gone, its box «Yes», then the
  older move; from the panel, «No» and «Cancel».
- **SKD**, **SKD2**: N's box fixed: after skipped conflicts («No», then «Yes»), kept copies, folders and an aborted batch;
  the one-file conflict box with «Skip file» («No», then «Yes»), «Cancel», the panel's own box, a folder in the way, a
  file gone from the bin and a deleted file whose path is taken; ticked answers in the batch and in the single path, and
  the missing-file box's own answer (SKD2). A native timer read the conflict box's buttons (`uhArmBoxBtns()`).
- **SOD**: O fixed: SPO's four cases; a file in the way that no record put there, with an unrelated rename; an older
  rename whose file a later rename moved on.
- **SQR**: Q and R fixed: SPQ's database cases, opened again; the batch undo of two deleted files, one of whose rows a
  rename had deleted before that rename was undone; a deleted file whose row is there; a listed file added again. On
  Q's own text and with R's fix.
- **SPT**: T, U and V on the text of `8001ae0`, where the code that makes them runs as at `0bfe788`: two files added to a
  database list, then one deleted by QPV; SOD.6's state, then the older rename undone; two copies whose sources are
  gone, «Undo last action(s)» with «Delete non-identical copies» ticked.
- **STU**: T, U and V fixed: SPT's three states; a file added at a deleted file's path in a database list (W met it in
  this batch, STU.2); a copy whose copy a later rename moved, its record from the panel; «Undo actions for the
  selection» of a superseded rename and another; two names swapped through a third in one action, the panel and «Undo
  last action(s)». On the texts of `854c0e3`, `5619897` and `c1f18a0`.
- **STR**: T with R in its own process: a file added at a deleted file's path in a database list, then the delete
  undone with «Overwrite» and the list opened again; on the texts of `a6190b3`, `c1f18a0` and `ee0736d`.
- **SRB1**, **SRB2**: R's limits, each in its own process: a listed file whose row is marked deleted as the data
  collection marks a file it cannot read (`markSQLdbEntryDeleted()`), added again; a file deleted by QPV, the list
  opened again, another file put at its path and added. On the texts of `c1f18a0` and of `ee0736d`
  (`fix/qpv-fixTUVR2.ahk`), on which SQR and SPL log as on `c1f18a0`'s, but for the image shown.

The box of the records kept answers with no question once an answer is remembered, so the earlier batches run with a
remembered «No» (`uhKeptPreset()`), which keeps their records as before; UH.2 answers the new box of the gone copy «No».

On the text of `a6190b3`, compared by `fix/normdiff2.sh` with their logs on that of `eb7d34c` (`-fixIJCKL`), 21 of the 39
earlier batches log the same, and the other eighteen differ only as follows: the kit's log line of the single undo that
«Undo last action(s)» runs names «lastMode=1» (UM, UN, UQ, UR, US, UT, UX, SPC2, SPC3); UH.2 meets the box of the gone
copy where it met a warning (N); SPL.1, SPL.4 and SPX.3 drop the rename's record on «Overwrite», so the rename no longer
renames the restored file away (O); SPL.4 and SPL.5 give the restored file a row of its own (Q); SPL.6 adds the file at
the deleted file's path (R); and timing noise: the date of the run in UE and UE3, the conflict box shown with or without
the image sizes in UX and SPE, the Recycle Bin's random suffix in SPK, and the image shown after a random pick in UI, UY
and SPL. SGC, SKD, SKD2, SOD, SQR and SPS log on it as on their commits' own texts, but for the «lastMode=1» line (SGC)
and the image shown (SQR).

On the text of `c1f18a0`, compared with their logs on that of `a6190b3` (`-fixNOQRS`), 32 of those 45 batches log the
same, and the other thirteen differ only as follows: an older rename or move of a file that later records moved on
reads «No» where it read «Impossible», «Maybe» or «Yes» (UI, UL, UM, UN, UQ, SOD.6), and its undo is refused, naming
the later action, where UL.1 and UM.1 met the missing-file box and UN.1 moved the file back while the newer records
stayed (U); an added file's entry names its own row (SPL.6, SQR.5: T); and timing noise: the time typed in UE3, the
conflict box's image sizes in SPF, the Recycle Bin's suffix in SPK, and the image shown in SPL, SPY and UY.

One remembered answer (decision 15, `86d34e9`): `fix/run-fixone.sh new|regress` runs SOA1-SOA3 and the 50 earlier
batches at `228ec79` (`fix/qpv-head-228ec79.ahk`, `-head228`), where Marius's four commits after `56d9dc9` leave
`markReplacedListEntry()` unused and drop the list test of `ee0736d`, and on the text of `86d34e9`
(`fix/qpv-fixONE.ahk`, `-fixONE`). New batches, each in its own process:

- **SOA1**: «Undo file action on focused item» on a missing file, the box «No»; from the panel, the box closed by
  Escape, ticked and closed by Escape, ticked «Yes»; then, with no box, the other missing record, a one-file «Undo last
  action(s)» kept by a folder at the first place, the batch's missing-files box and its records-kept box («Skip
  files»), each followed by the older move.
- **SOA2**: a one-file «Undo last action(s)» kept by a folder at the first place, the box ticked «No»; then, with no
  box, a one-file move whose file is gone, the panel's undo of a missing file and the batch's missing-files box, every
  record kept.
- **SOA3**: the batch's missing-files box answered «Abort», closed by Escape and ticked «Abort»: no file moved, every
  record kept, and the box asked again; then «No»; then one press with a missing file and a skipped one, the box ticked
  «Yes»: no records-kept box, both records dropped, and the older move next.

At `228ec79` both boxes have «Cancel», and a records-kept box asks after a ticked answer in a missing-file box, and the
other way round (SOA1.5, SOA1.7, SOA2.2-SOA2.4, SOA3.2). On the text of `86d34e9` the kit's records-kept boxes read
its preset (`uhKeptPreset()`, through `patch-uh.py`), as `undoKeptRecordChoice()` did alone before, so the earlier
batches keep their records as at `228ec79` while their missing-file boxes ask. Compared by `fix/normdiff2.sh`, 22 of
the 50 log the same, and the other 28 differ only as follows: the single undo's box has no «Cancel» (SGC, SMC, SMI2,
SPC3, UH, UK, UM, UO, UP, US, UT, UU, UV, UZ); the batch box has «Abort» (SMI2, SPC2, UT); in SKD2.4, SKD2.1's ticked
«Yes» in the records-kept box now answers the missing-file box, which drops the record with the message alone; and
timing noise: the image shown (SGX, SPY, SQR, SRB2, STR, STU, UI, UY), the conflict box's image sizes (SPE, UX), the
Recycle Bin's suffix (SPK) and the time typed in UE3.

Not run: Windows; the real Recycle Bin (the kit's stand-in restores); a file held open on Windows (SPN.4 held it open
under Wine).

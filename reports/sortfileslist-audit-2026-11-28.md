# `SortFilesList()` audit, 2026-11-28

Scope: `SortFilesList()` (:37705-38063), the function that sorts the files list in memory, and what it reaches. Its
routes: the Sort menu (`createMenuFilesSort()`, :70794) and Ctrl+1 to Ctrl+6 (:1759-1769) through `ActSortName()` …
`ActSortCreated()` (:37603-37667); «Resolution» (Ctrl+7) and «Histogram data points» (Ctrl+8) through
`ActSortImageProperties()` and `ActSortHistogram()` (:37669-37695); and the sort that `RegenerateEntireList()`
applies again after it rescans a folder (:88290-88295). On a database list (`.SLDB`) the three name sorts, and with
«Use cached data» ticked every sort, go to `dbSortingCached()` (:37472) instead; that function is read here only to
compare.

The helpers, as far as the function reaches them: `remFilesListFilter()` :4215, `FilterFilesListuIndex()` :33765,
`updateMainUnfilteredList()` :33988, `QPV_FileGetSizeTime()` :29221, `GetCachableImgFileDetails()` :86092,
`GetCachableHistogramFile()` :102521, `calcHistoAvgFile()` :102440, `updateSQLdbEntryImgRes()` :34355,
`updateSQLdbEntryImgHisto()` :34494, `deleteSQLdbEntry()` :34722, `FileRexists()` :32859, `detectFileID()` :67187,
and AutoHotkey's own `Sort` command.

Line numbers are `quick-picto-viewer.ahk` on `development` at `d1b3a4e`. The audit changed no code.

Status on 2026-11-29: Marius's `f8dc6be` fixes finding 1 for an unsaved edit and the Hamming distance half of finding
2; `6d71d61` and `bec166c` fix the rest of both, as he chose (decisions 1 and 2). Sections 1 and 2 end with
those fixes and their runs, and those notes cite lines at `6d71d61`. Findings 6 to 9 and most small things were not
run again. `f8dc6be` also changes the function's first test to `maxFilesIndex<1 || !CurrentSLD`, so a list of one
file is sorted now; not checked. The same day `3a70596` and `c91d5e4` apply decisions 10 and 9, and `f76aa55` fixes
finding 3 as he chose (decision 3); section 3 ends with that fix and its runs, which cite lines at `f76aa55`. His
`a6b8824` makes `retrieveSQLdbEntryImgInfos()` answer its hits (seen in passing F), and `d5f0eef` fixes what that
exposed, as he chose; seen F ends with both and their runs, which cite lines at `d5f0eef`. Then `3602e72` fixes
findings 4 and 5 as he chose (decision 4), and with them 10.2 and seen in passing G; sections 4 and 5 end with that
fix and its runs, which cite lines at `3602e72`. His `e72f002` takes the copies of the filtered list before the
marks and keeps the other values in `backedListDetails`; `f68f71b` reads the filter from there again and puts back the
abort's unmarking, which that commit had dropped (read and load-checked only). Then `701b2ee` fixes findings 6, 7 and
8 as he chose (decisions 5 and 6), with seen in passing H and I; sections 6 to 8 end with that fix and its runs, which
cite lines at `701b2ee`, and «Speed before and after the fix» times it. On his word that QPV supports no UNC paths,
`99d2da3` cuts the paths of the name sorts at their last «\» instead of calling `zPlitPath()` (section 7). On
2026-12-02 `6f313c9` fixes seen in passing E, as he chose; E ends with the runs of the new batch K before and after
that fix.

Nine findings, a list of small things (row 10 of the summary) and seven things seen in passing. Each one says how it
was checked: **run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02;
**read** means it follows from the code and was not run. Nothing was run on Windows. Each run carries a tag such as
C2: the letter names its batch (listed under «How this was checked»), and the tag marks its lines in the kit's logs.
Three batches build part of their state by hand, and say so: E and E0 simulate an unsaved edit by its variables, as
the earlier kits do, and G1 builds a duplicates list the way `changeHdistLevelCached()` leaves it.

## Terms

- **The list**: `resultedFilesList`, the list on screen, with `maxFilesIndex` entries. **An entry** is one of its
  rows; **field N** is element N of an entry: 1 the path, 2 selected, 6 size, 7 modified, 8 created, 9 frames, 10 the
  sort's own mark (below), 11 histogram collected, 12 the database record number, 13 width, 16 aspect ratio, 17
  megapixels, 23 the duplicates group.
- **The main list**: the list behind a filter, `bckpResultedFilesList`. **The map**, `filteredMap2mainList`, gives for
  each entry shown its place in the main list. `updateMainUnfilteredList()` writes through the map: deletes, renames,
  moves, conversions, favourites and undo hand their changes on to the main list this way (about forty call sites).
- **The key**: the line `SortBy "|!\!|" A_Index` that the function builds for each entry (:37907) and hands to `Sort`:
  the value sorted by, a separator, and the entry's place before the sort. The three name sorts compare whole keys
  as text (:37981); all the other sorts compare the number in front (option `N`, :37983). Since `701b2ee` the key is
  the value as text, a tab and the place, and every sort compares whole keys as text (sections 6 to 8).
- **A filtered sort**: the function on a list whose filter is not a database query (`SQL:query:…`). It marks the
  entries the filter shows with field 10 (:37740-37741), removes the filter (:37744), sorts the marked entries, puts
  them first in the main list and shows them again as the filtered list (:38015-38037).
- **The database route**: `dbSortingCached()`, where an SQL `ORDER BY` does the sorting.
- **«Use cached data»**: the Sort menu's toggle for `.SLDB` lists (`useCachedSLDdata`, on by default, :278). With it
  off, the size, date, image-property and histogram sorts of a database list go to `SortFilesList()` as well.
- **Abort**: Escape, then «Yes» at «Do you want to stop the currently executing operation?». The function checks for
  it once per entry while it gathers the keys (:37776), at most every 200 ms (`determineTerminateOperation()`,
  :35752).
- **`prevFolderSortMode`**: the criterion that `RegenerateEntireList()` applies again after it rescans a folder
  (Shift+F5, «Regenerate the entire list»).

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | An edited image keeps its old place as «the image being edited»: «Return to image editing» opens another file and drops the edit; the next save question names that other file and «Save» loses the edit; «Discard» at the sort's own question discards nothing | high | run (E0-E3, the edit simulated) | **fixed**: `f8dc6be` (Marius) ends the edit before the sort; `6d71d61` clears `imgIndexEditing` after it, for the saved and huge-image edits that outlive the end |
| 2 | Duplicates lists with «Use cached data» off: the sort splits the groups, and on a Hamming distance list every entry's map then points at another file, so a delete marks the wrong file in the main list | high | run (G1, the list built by hand) + read | **fixed**: `f8dc6be` (Marius) refuses a Hamming distance list; `bec166c` sends a list grouped by properties to `dbSortingCached()` |
| 3 | Database lists with «Use cached data» off: a histogram sort, then an image-property sort, write an empty size and empty dates over the records | medium | run (F, F2) | **fixed**: `f76aa55`: the histogram branch keeps the size and dates in the entry, and the image-property sort writes those; `d5f0eef`: the image-property branch reads them too when the entry has none |
| 4 | An aborted filtered sort leaves its marks behind: a later filtered sort adds those files to a filter they do not match | medium | run (C2-C4) | **fixed**: `3602e72`: the abort puts back the filtered list as it was shown and clears the marks through the map |
| 5 | An aborted filtered sort leaves the current place where the image stood in the whole list, past the end of the filtered list; a sort right after it lands past the end again | low | run (C2, H1) | **fixed**: `3602e72`, with 4: the place comes back with the list |
| 6 | «Folder path» orders the files inside a folder by their old places read as text («10» before «6»); «File name» does the same with equal names | medium | run (A2, A4, A5) | **fixed**: `701b2ee`: every key ends in the place shown, as a number of fixed width; equal values keep their order, reversed too |
| 7 | Folder order: «Folder path» puts a folder after its subfolders and after every sibling that extends its name; «Path and name» puts «Photos 2», «Photos-old» and «Photos2» before «Photos»; the database route orders them another way | medium | run (A1, A2, G0) | **fixed**: `701b2ee`: tree order on both routes, «\» as a vertical tab in the keys and `SQLorderByClause()` for the database |
| 8 | The numeric sorts lose the order of equal values: files of one size, one date or one width come out shuffled | medium | run (B2, B6, B7) + read | **fixed**: `701b2ee`: the values sort as text of fixed width, in the one text sort of every criterion |
| 9 | Shift+F5 applies again a sort the user aborted, and the last sort of any folder: a folder never sorted gets sorted at its refresh | low | run (D1, D2) | open |
| 10 | Small things: 10.1 to 10.8 | low | run / read | 10.2 fixed (`3602e72`); the others open |

The rows give the status at `701b2ee`.

## 1. An edited image keeps its old place as «the image being edited»

QPV knows the image being edited by its place in the list: `imgIndexEditing` (set by every edit, for instance
:16968). The sort moves the image and leaves `imgIndexEditing` where it was. `SortFilesList()` finds the image on
screen again by its path (:38052) and shows it (:38058); the path has not changed, so the display does not end the
edit (`terminateIMGediting()` runs when the path changes, :76590-76593). The edit lives on, and `imgIndexEditing` now
names the file that sits at the old place. `dbSortingCached()` ends the edit instead, through
`renewCurrentFilesList()` (:37560, :65481).

Whether the sort asks first depends on the undo levels: `askAboutFileSave()` asks only above two (one with
`minimizeMemUsage=1`, :66063-66067).

Three routes then go wrong.

a. **«Return to image editing»** (the Edit menu and the context menu in the thumbnails, :68855, :71959; Ctrl+F4 there,
   :1092-1099; the toolbar's `BtnReturnImgView`, :106738-106739; «Import into currently loaded image», which ends in
   it, :48892-48893, read) goes to `imgIndexEditing` (`MenuReturnIMGedit()`, :16824-16825). Another file opens, and
   since its path differs, `terminateIMGediting()` ends the edit without a question. Run **E1**: «p2» edited with two undo levels at place 2; «File size» asks nothing and moves it to 5, and
   the title still reads «IMAGE EDITING | 5/6 […] | p2.png»; `imgIndexEditing` is still 2, which is now «p3». Thumbnails,
   then «Return to image editing»: «p3» opens and the edit is gone (`UserMemBMP=none`).

b. **Leaving the thumbnails for another image** asks about the edit through `imgIndexEditing` (`ToggleThumbsMode()`,
   :4835-4846; `askAboutFileSave()` names `getIDimage(imgIndexEditing)`, :66072), so the question names the wrong
   file, and «Save» sets `currentFileIndex := imgIndexEditing` before the save panel comes up. The display of that
   other file ends the edit first. Run **E3** (after E2): «p5» picked in the thumbnails; the box reads «The currently
   modified image is about to be discarded and another image will be loaded. Would you like to save the current
   image? p3.png»; «Save»: `terminateIMGediting()` runs at place 2, the edit is gone, and `PanelSaveImg()`, which
   names `getIDimage(currentFileIndex)` (:45972), would open for «p3».

c. **«Discard» at the sort's own question discards nothing.** Run **E2**: five undo levels; the sort asks «The
   currently modified image is about to be discarded and the files list will be sorted. Would you like to save the
   current image? p2.png»; after «Discard» the edit is still there (`UserMemBMP=valid`, five levels, the title
   «IMAGE EDITING»), with the stale place of a and b.

Without a sort the same steps keep the edit. Run **E0**, five undo levels on «p2» at place 2: «Return to image
editing» comes back to «p2» with the edit (E0a); with «p1» picked in the thumbnails, the question names «p2.png», and
«Save» keeps the edit and would open the save panel for «p2» (E0b).

The reorderings that keep the place, `ReverseListNow()` (:90173) and `RandomizeListNow()` (:90200), show another file
at once, which ends the edit; they do not leave this state behind. Read.

**Run again at `f8dc6be`**, Marius's commit that calls `terminateIMGediting()` after `askAboutFileSave()` (:37750):

- **E1**: the sort ends the edit (`imgIndexEditing=0`, no undo levels) and asks nothing, since two undo levels are
  below the threshold of `askAboutFileSave()`, as when another image is opened. **E2**: «Discard» ends the edit.
  **E3**: no question comes up. **E0**: unchanged.
- **E6**, new: an edit through `wrapRecordUndoLevelNow()` itself, which puts the edited bitmap in `gdiBitmap` as well
  as in `UserMemBMP` (a 40×30 bitmap over the 64×64 file). After «File size» and «Discard» the file is loaded again
  (64×64, «IMAGE EDITING» gone from the title); with two undo levels the same, without a question.

Two kinds of edit outlived the end, because `terminateIMGediting()` returns early for them (:17077):

- **A saved edit**: `currentImgModified=2`, more than one undo level, the image on screen. Run **E4**, new, the save
  simulated by its state as E simulates an edit: «p2» saved with five undo levels; «File size» asks nothing, ends
  nothing and leaves `imgIndexEditing` at 2, now «p3»; «Return to image editing» opens «p3» and keeps the edit, which
  the screen shows under that name (the title reads «IMAGE EDITING | 2/6 […] | p3.png»). The same at `6b4f21e`.
- **An edit of a huge image** (`viewportQPVimage`): `setHugeImageActionsCount()` sets `imgIndexEditing`
  (:21277-21281) and records no undo level, so `terminateIMGediting()` returns at its first test. Read.

**Fixed in `6d71d61`**, as Marius chose (decision 1): `SortFilesList()` sets `imgIndexEditing` to 0 once the sorted
list is in place (:38054). An aborted sort leaves it, since the list comes back unchanged. A saved edit stays on
screen at its file's new place, and the next edit or save sets the index again. «Return to image editing» finds no
index and opens the previously displayed image instead (`MenuReturnIMGedit()`, :16823), whose display ends the edit.

Runs with the fix, over `f8dc6be`: **E4**: after «File size» `imgIndexEditing=0`, «p2» still on screen with its edit;
«Return to image editing» opens «p3», the previously displayed place kept as in 10.8, and the edit ends there: no
edit under another file's name. E1 to E3, E0, E6 and batches A to D, G and H: as at `f8dc6be`.

Left by `6d71d61`: an undo or a redo after the sort (`ImgUndoAction()` :17125, `ImgRedoAction()` :17352) marks the image
modified again without setting the index, so `askAboutFileSave()` finds no file (`getIDimage(0)` is empty, :66094)
and asks nothing: leaving the image then drops the undone state without a question (decision 10).

**Fixed in `3a70596`**, as Marius chose (decision 10): `ImgUndoAction()` and `ImgRedoAction()` set
`imgIndexEditing` to the image on screen where they mark it modified (:17159, :17377, lines at `c91d5e4`). Both
reach that line only outside the thumbnails, and the undo of a huge image did so already
(`undoRedoHugeImagesAct()`). Run **E7**, new: a real edit of «p2», saved as the save leaves it, «File size», an
undo, then «p5» picked in the thumbnails. At `fb55413`: `imgIndexEditing=0` after the undo, no question, the
undone state dropped. With the fix: `imgIndexEditing=5`, the new place of «p2», and the question names «p2.png».

## 2. Duplicates lists with «Use cached data» off

A duplicates list is a filtered database list: its filter is `SQL:query:JOIN (GROUP BY …)` (:89334), and the entries
of one group share field 23 and sit together. `dbSortingCached()` handles both kinds: it refuses a Hamming distance
list, whose group IDs hold «_» («WARNING: Files list sorting not allowed. The files list comprises duplicate image
pairs filtered by Hamming distance.», :37475-37476), and it sorts a list grouped by properties inside its groups
(`retrieveDupesByProperties(0, SortCriterion)`, :37504-37507). `SortFilesList()` has neither test. With «Use cached
data» off, Ctrl+4, Ctrl+5, Ctrl+6 and the «Resolution» and «Histogram data points» panels reach it (:37612-37691), and
the Sort menu offers them on a duplicates list (:70804-70846).

- **The groups come apart**: the list is sorted as one. Run **G1**: four entries in groups 1_7, 1_7, 2_7, 2_7 come
  out 1_7, 2_7, 2_7, 1_7 after «File size». A list grouped by properties is sorted the same way (read).
- **A Hamming distance list keeps the list it was cut from as its main list**, with the map
  (`changeHdistLevelCached()`, :88862-88879, `hasHamDistCached=1`). The filter is a query, so the function sorts the
  entries shown in place (`filterBehaviour` stays blank, :37736) and never touches the map; `updateMainUnfilteredList()`
  lets writes through in that state (:33989-33992), so every write through the map lands on another file. Run **G1**:
  the list built by hand as `changeHdistLevelCached()` leaves it, four entries out of six; `dbSortingCached("fsize")`
  refuses as above; `ActSortSize()` sorts; afterwards 4 of the 4 entries map to another file. What `DeletePicture()`
  hands on for a deleted entry (`updateMainUnfilteredList(…, 1, "||" path)`, :40980), done for entry 1, «k2», wrote
  «||» and the path of «k2» over the place of «k5» in the main list: «k5» is gone from it, and «k2» stays live there. The
  next change of the Hamming distance rebuilds the list from the main list (:88793-88798), so «k2» would show again
  and «k5» would not (read).
- The filter box comes up first («The files list is filtered down to 4 files from 6.», G1) and offers «Cancel», but
  says nothing of the groups.

**Run again at `f8dc6be`**, which gives `SortFilesList()` the Hamming distance test of `dbSortingCached()`
(:37730-37731):

- **G1**: refused with «WARNING: Files list sorting not allowed. The files list is comprised of duplicate image pairs
  filtered by Hamming distance.», before the filter box; 0 of 4 entries map to another file, and the hand-on of a
  delete marks the deleted file itself. At `6b4f21e`: sorted, 4 of 4 on another file, and the delete of «k2» marked
  the place of «k5».
- A list grouped by properties has plain group IDs (`grpIDu`, :89252), so the test lets it through. Run **G3**, new:
  an `.SLDB` of six files in two sizes, their dates set so that they alternate between the sizes, and a real search
  by file size (`retrieveDupesByProperties("fsize", 0, 1, 5)`, as «Find duplicates» calls it): two groups of three.
  «Modified date» (Ctrl+5) with «Use cached data» off goes to `SortFilesList()` and gives the groups 2, 1, 2, 1, 2,
  1. The same at `6b4f21e`.

**Fixed in `bec166c`**, as Marius chose (decision 2): «File size», «Modified date», «Created date», «Resolution» and
«Histogram data points» send a duplicates list to `dbSortingCached()` whatever «Use cached data» says
(`ActSortSize()` :37628, `ActSortModified()` :37667, `ActSortCreated()` :37677, `ActSortHistogram()` :37690,
`ActSortImageProperties()` :37704); the name sorts went there already. `dbSortingCached()` refuses a Hamming
distance list and sorts a list grouped by properties inside its groups.

Runs with the fix, over `f8dc6be`:

- **G3**: `dbSortingCached("fmodified")`; the groups stay whole, 1, 1, 1, 2, 2, 2, each in date order. **G1**:
  refused, as at `f8dc6be`.
- **G2**, new: the four entries of G1 with plain group IDs and no Hamming cache, built by hand. At `f8dc6be` and
  `6b4f21e` its groups come apart as in G3; with the fix `dbSortingCached()` answers «ERROR: no image properties were
  left to group the images by.», because no search lies behind the list. It answers the same with «Use cached data»
  on.

Seen in passing C and D follow from the route.

## 3. Database lists: an empty size and empty dates written over the records

On a database list the image-property branch writes each entry's properties back to its record with
`updateSQLdbEntryImgRes(r, 1, 1, …)` (:37845). The third argument `1` takes the size and both dates from the entry's
fields 6 to 8 (`getImgFileValuesSet()`, :34420-34422). An entry of a database list starts with its path, its record
number and a sort value only (`performSQLgetTable()`, :88453-88480). The branch reads the image details when field 9
is empty (:37839-37840), and that read fills fields 6 to 8 too (`recordFilesListImgProps()`, :86147-86150). The
histogram branch, though, fills field 9 without fields 6 to 8 (`GetCachableHistogramFile()`, :102536-102542; it gives
the record file details of its own, :37876-37877, and keeps them out of the entry). So after a histogram sort, an
image-property sort finds field 9 filled, skips the read, and writes `fsize=''`, `fmodified=''`, `fcreated=''`.

Run **F**: four files in an `.SLDB`; «Histogram average», then «Image width», both through `SortFilesList()`: the
records of «h1», «h2» and «h3» now hold `''` for the size and both dates; «h4», the image on screen, whose entry had
its fields, keeps them.

The cost: a sort or a filter by size or date through the database collects the empty values again first
(`collectSQLFileInfosNow()` counts `''` as missing, :36747). «Purge cached data of modified files» skips those records
(`ifnull(fsize, '')!=''`, :91797), so a file changed on the disk afterwards keeps its old hashes and histogram data.
Read.

Run again at `d0a7f79`: the same, with «h1» on screen this time; the records of «h2», «h3» and «h4» hold `''`.

**Fixed in `f76aa55`**, as Marius chose (decision 3, its first choice): on a database list the histogram branch fills
fields 6 to 8 with `QPV_FileGetSizeTime(r, "S", A_Index)`, which reads them from the disk when the entry has none, and
writes the record from the entry (:37899-37901, lines at `f76aa55`). The image-property sort then finds them and
writes them again. Where the entry held a size already, the record gets the entry's values rather than those the disk
gives at the time of the sort, as the image-property branch does. That branch is unchanged: when the decode succeeds
and the histogram fails (`GdipBitmapGetHistogram` returns an error, :102497), `GetCachableHistogramFile()` leaves
fields 9 and 13 filled and field 11 empty (:102574-102583), the histogram branch writes nothing for that file, and a
later image-property sort writes its empty size and dates. Read.

Runs with the fix, over `d0a7f79`:

- **F**: the four records keep their sizes and dates through both sorts, and after «Histogram average» every entry
  holds fields 6 to 8.
- **F2**, new: F with `imgwidth`, `fsize`, `fmodified` and `fcreated` set to NULL in every record between the two
  sorts, so that the image-property sort has to write each of them back. At `d0a7f79` the widths come back, and `''`
  lands in the records of the three entries that held no size and dates («h1», «h3» and «h4»; «h2», on screen, gets
  its own back). With the fix every record gets back its width, its size (861, 361, 861 and 361 bytes) and both
  dates. No run logs a failed database write.

**Closed in `d5f0eef`** (seen in passing F): the image-property branch reads the size and dates with
`QPV_FileGetSizeTime()` before its write as well (:37874-37876, lines at `d5f0eef`), so neither the failed histogram
above nor an entry filled by a read from the record gives the record empty values. Run I7 of seen F.

## 4. An aborted filtered sort leaves its marks behind

The marks of field 10 are cleared only on the entries that a finished sort puts in order (:38003). The abort path
rebuilds the filtered list from them (:37940) and leaves them set. No other code reads or writes field 10. The next
filtered sort marks the entries of its own filter, then takes every marked entry, so the old marks come along: those
files join the sorted part and the filtered list.

Run **C**: twelve files, «cat01-05», «dog01-03», «eel01-04». Filter «cat», «File size» aborted: the five cats keep
field 10 (C2). Filter removed, filter «dog», «File size» to the end: the «dog» list shows eight entries, the three
dogs and the five cats (C4).

Run again at `44fbc14`: the same.

**Fixed in `3602e72`**, as Marius chose (decision 4): the abort puts back the filtered list as it was shown (finding 5)
and clears the marks through the map, with `updateMainUnfilteredList(A_Index, 10, 0)` for each entry it puts back,
the call that set them (:37973-37974, lines at `3602e72`). Runs with the fix, over `44fbc14`: after the aborted sort no
entry of either list holds a mark (C2), and the «dog» list shows the three dogs only, the main list starting with
them (C4).

## 5. An aborted filtered sort leaves the current place where the image stood in the whole list

To unfilter, the function calls `remFilesListFilter("simple")`, which sets `currentFileIndex` to the place the image
had before the filter was applied (`bckpCurrentFileIndex`, :4227). The abort path rebuilds the filtered list
(:37927-37959) and keeps that place. Run **C2**: «cat02» current at 2 in the five-entry «cat» list; after the aborted
sort `currentFileIndex=10`, past the end, while the message reads «Operation aborted. Files list unchanged.»; «Next
image» then goes to «cat01», the first entry, and not to «cat03».

A sort finished after that looks the image up by the path at that place, which is blank (`getIDimage()`,
:90101-90104), and `detectFileID()` matches the empty row after the end of the list (:67189-67191). Run **H1**: after
the aborted «File size», «Modified date» runs to the end, the journal reads «Index entry error: incorrect file path:
[ 6 ]», and `currentFileIndex=6` in the five-entry list.

Run again at `44fbc14`: the same. The rebuild loses more than the place: seen in passing G.

**Fixed in `3602e72`**, as Marius chose (decision 4, «put back the list as shown»): before taking the filter off, the
function keeps the filtered list, its map, its count, the place and the selection count (:37773-37777, lines at
`3602e72`), and the abort puts them back (:37967-37972). Taking the filter off leaves the main list and its count alone
(`FilterFilesListuIndex()` only reads them, :33887-33891), and nothing that gathers the keys writes them while no
filter is on, so the map put back still points into the main list. The rebuild from the marks is gone. The abort
also puts back the «modified» flag it found (10.2).

Runs with the fix, over `44fbc14`:

- **C2**: `currentFileIndex=2`, «cat02», as before the sort; «Next image» goes to «cat03».
- **H1**: back at 2, «cat02»; «Modified date» then runs to the end, finds «cat02» at 1 and logs no «Index entry
  error».
- C6, C7 and C8 of seen in passing G: each list as it was shown, at the place of the image on screen.
- Batches A, B, D, E and G: their tests' lines as at `44fbc14`. G's log differs only in the image that
  `RandomPicture()` picks when the kit opens a saved database again, which varies from run to run.

Left by `3602e72` (read): taking the filter off runs `renewCurrentFilesList()` (:65472), which clears the previously
displayed image (:65484) and the mark to reorder (:65486), drops the image caches (:65493-65499) and stops any media
playing (:65503-65504); an aborted filtered sort does not bring them back. A finished sort still finds the image by
the path at the place it starts from (:38071), and `detectFileID()` matches a blank path to the empty row after the
end (:67207-67209), so a sort that starts past the end still ends past it; the abort no longer leaves such a place.

## 6. «Folder path»: the files inside a folder ordered by their old places read as text

The three name sorts compare whole keys as text (:37981). Under «Folder path» every file of a folder has the same
value, so the old place after the separator decides, and it is compared as text: «10» comes before «6», «100» before
«99». Inside a folder whose files straddle such a step (places 6 to 17, or 95 to 105) the files from the longer
numbers on come first. Run **A2**: the twelve files «a01-a12» of «Photos», at places 6 to 17, come out «a05 … a12
a01 … a04». «File name» does the same with equal names: eleven «same.png» in «f01» to «f11», in that order before,
come out «f01 f10 f11 f02 … f09» (**A4**). Reversed (**A5**): «a04 a03 a02 a01 a12 … a05».

**Fixed in `701b2ee`**, as Marius chose (decision 5, «the files keep their order», and decision 6): every key ends in a
tab and the entry's place written as a number of fixed width, `10000000000 + place` (:37951-37952), so a compare of
whole keys as text orders equal values by their places as numbers; the place is read back from the key's last ten
characters (:38028). In a filtered sort it is the place shown: the marks of field 10 hold it (:37778), and the sorted
entries are taken from the copy of the list as shown, `backFilesList` (:38029), so a filtered list turned round by
«Reverse order» keeps that order too. With «Reversed order on sort» the places count down (`tieBase`, :37797): `Sort`'s
`R` then reverses the values and leaves equal ones in their order, as the database route does (seen in passing H).
Lines at `701b2ee`.

Runs with the fix, over `f68f71b`:

- **A2**: «a01 … a12» inside «Photos»; **A4**: «f01 … f11»; **A5**: the reversed «Folder path» reverses the folders and
  keeps «a01 … a12».
- **J1**, new: sixteen files, a filter that shows the fourteen «jay» ones at places 1 to 14, «Folder path»: «jay01 …
  jay14», every entry mapped to its own file, the main list starting with them, no mark left. At `f68f71b`: «jay01
  jay10 … jay14 jay02 … jay09».
- **J2**, new: that list reversed, then «File size», every key equal: «jay14 … jay01», plain and reversed, the map right
  after each. At `f68f71b` the list comes back in the order of the main list, «jay01 jay10 …».

## 7. Folder order

- **«Folder path»** puts a folder after its subfolders and after every sibling whose name starts with its own: the
  separator's «|» (0x7C) sorts after every ASCII letter, digit and sign but «}» and «~»; letters outside ASCII («ș»,
  «é») sort after it. Run **A2**: «Photos 2», «Photos-old», «Photos2», «Photos\2020», «Photosx», and only then
  «Photos».
- **«Path and name»** compares whole paths, where «\» (0x5C) sorts after the space, «-», «.» and the digits and
  before the letters: «Photos 2», «Photos-old» and «Photos2» come before «Photos», and «Photosx» after it (**A1**).
- **The database route** sorts by folder, then by name (`ORDER BY imgfolder, imgfile`, :37605): a folder before the
  folders whose names extend its own, and its subfolders among those by the character after the name: «photos»,
  «photos 2», «photos-old», «photos2», «photos\2020», «photosx» (**G0**). So «Path and name» orders a folder list
  one way and a database list another.

**Fixed in `701b2ee`**, as Marius chose (decision 5, «tree order on both routes»): a folder's own files come first, then
its subfolders, then the next folder beside it, the order a folder scan gives (A0).

- **The list route**: «Folder path» sorts the folder with every «\» written as a vertical tab (:37866), and «Path and
  name» the folder so written, a tab, then the file name (:37873-37874). The tab and the vertical tab sort below every
  character a Windows path can hold, the tab below the vertical tab. Since `99d2da3` the three name sorts cut each
  path at its last «\», with `InStr()` from the end and `SubStr()` (:37865-37873, lines at `99d2da3`); at `701b2ee`
  they called `zPlitPath()`, which rebuilds the folder from every part of the path and costs about seven times as much.
  Only a UNC path, which QPV does not support, gets another key: `zPlitPath()` dropped its leading «\» (Marius,
  2026-11-29).
- **The database route**: `SQLorderByClause()` (:37495-37501) builds the ORDER BY of `dbSortingCached()`, of the loader
  `OpenSLDBdataBase()` and of `BtnIndexStatsToList()` (:37552, :88425, :28513). It sorts the folder as
  `replace(imgfolder, '\', char(1)) COLLATE NOCASE`: without the `COLLATE` the expression compares in binary, case and
  all (SQLite 3.46.1: «PHOTOS_u» first, «photos» last); the sqlite3.dll of the repository is 3.49.1, and `char()` dates
  from 3.7.16. The stored sort, `prevFilesSortMode`, keeps its column names, so `defineSQLdbSort()` and the loader's
  check on it (:34978, `^[\w, ]*$`) read it as before. Lines at `701b2ee`.
- **Left, the duplicates lists** (read): `dbSortingCached()` hands a duplicates list to `retrieveDupesByProperties()`
  before it builds any ORDER BY (:37535-37538), and that function adds the criterion after its group keys (:89098),
  so the name sorts of a duplicates list keep the plain `imgfolder, imgfile` order inside the groups, with no `DESC`,
  as seen in passing C records for the other sorts (decision 8). Lines at `701b2ee`.

Runs with the fix, over `f68f71b`:

- **A1** and **A2**: «Photos», «Photos\2020», «Photos 2», «Photos-old», «Photos2», «Photosx», as the scan lists them (A0);
  **G0**: the database route the same.
- **J3**, new: the tree of A with «Photos\2020\deep», «Photos (1)», «Photos.bak» and «Photos_u», as a folder list and as
  an `.SLDB`: each name sort, plain and reversed, orders both alike, case aside (the database gives the paths back in
  lower case); «Folder path» by its folders, since inside a folder the list keeps its order and the database its
  stored one. Opened again with the reversed «Path and name» stored, the `.SLDB` comes back in the reversed tree order.
  At `f68f71b` the two routes differ, as above, and the reversed `.SLDB` keeps its folders A to Z (seen in passing H).

`Sort` and SQLite's NOCASE fold letters to lower case, so «_» (0x5F), like «[», «]» and «^», sorts before the letters:
J3's scan, under Wine, lists «Photosx» before «Photos_u», and the sorts put them the other way round. The order of the
scan on Windows was not checked.

## 8. The numeric sorts lose the order of equal values

With `N`, `Sort` compares the numbers in front of the separator only; for equal numbers AutoHotkey's comparator
answers 0 (`SortWithOptions()`, script2.cpp of the v1.1 source) and leaves the order to the C library's `qsort()`
(`PerformSort()`), which does not keep it. AutoHotkeyU64.exe imports no C runtime DLL, so its `qsort()` is
Microsoft's, built in, and the orders below are the Windows ones. Run **B2**: forty files sorted by name, 27 of 361
bytes and 13 of 861; «File size» groups them right, but the 361-byte files come out «x01 x02 x38 x04 x05 x37 x07
…». **B7**: thirty files of two dates: the seven older ones first, as «y16 y24 y20 y04 y28 y12 y08». Reversed
(**B6**), the same. When every value is equal nothing moves (B3-B5: one date, one frame count, one width). This
touches the size, both dates, the image properties and the histogram values; the frames, DPI, width and height have
large groups of equal values in most folders.

**Fixed in `701b2ee`**, as Marius chose (decision 6, «their old order», also when reversed): the numeric sorts write the
value as text of fixed width, `Format("{:021.5f}", …)` (:37947-37948): fifteen digits, the point and five decimals.
That holds the 14-digit dates, sizes below 10^15 bytes and the five decimals of the histogram values
(`calcHistoAvgFile()` rounds to five, the aspect ratio and the megapixels are rounded to two, the DPI to whole numbers);
no value sorted is negative. A blank value or a failed read gives zeros, the 0 that `N` gave it. Every criterion goes
through one text sort (:38012), and with the place in every key no two keys are equal, so no order is left to `qsort()`.
Lines at `701b2ee`.

Runs with the fix, over `f68f71b`:

- **B2**: «x01 x02 x04 …», then «x03 x06 …»: each size in name order; **B6**, reversed, after a reversed «Path and
  name»: the 861-byte files first, each size in the order shown, «x39 … x03», then «x40 … x01»; **B7**: the 2023 files
  first, «y04 y08 … y28», then the others in name order. B3 to B5 as before: nothing moves.
- **J4**, new: a `.png` of text, which cannot be decoded, sorts first by «Image width» (key 0), the other four tied at 64
  in their order; a file deleted from the disk, its size cleared in the entry, sorts first by «File size» (blank, key
  0) and last reversed, the two 861-byte files in the order shown; «Histogram average» keeps five decimals (0.26383)
  and puts first the two files it cannot read. At `f68f71b` the tied files come out shuffled («q0bad q2 q3 q4 q1» by
  «Image width»).
- Batches C, D, E and H differ from `f68f71b` only where equal values met, which keep their order now (C4, C5, D1, D2,
  E1 to E3, H1 to H3); C6, C8 and G3 are unchanged.

## 9. Shift+F5 applies again a sort the user aborted, and the last sort of any folder

`RegenerateEntireList()` sorts a rescanned folder again by `prevFolderSortMode` (:88290-88295). The function sets it to
the criterion of each sort, and to 0 for the image and histogram sorts (:37753-37756); a sort that took longer than
5.6 s sets it to 0 at the end (:38045-38046). The abort path returns before that test and keeps it, so the sort the
user stopped runs again at the next Shift+F5. Nothing else sets it, so it also carries over to the next folder opened.
Run **D1**: folder «d1» sorted by size; folder «d2» opened, in its own order; Shift+F5 on «d2» runs
`SortFilesList(<size>, 0)`. **D2**: «Image width» sets it to 0; «Modified date», aborted, sets it to «modified»;
Shift+F5 runs `SortFilesList(<modified>, 0)`.

## 10. Small things

✅ marks a fixed one.

10.1. **The selection count after a filtered sort.** `remFilesListFilter("simple")` puts the selection count of the
whole list into `markedSelectFile` (`FilterFilesListuIndex()`, :33970); the filtered list comes back, the count does
not. Run **C5**: filter «eel», none of its four entries selected, four hidden ones selected; after «File size»
`markedSelectFile=4`. `getSelectedFiles(0, 1)` counts again (0), so the batch tools get it right; what reads the
number directly does not: `DeletePicture()` takes the many-files route above 1 (:40856-40859), and the menus test it
(for instance :72665). The entries a sort drops (10.6, and those of «Remove inexistent files on sort») stay counted
too, on any list. Read. With the fix of finding 4 C4 shows it as well: after «File size» on the «dog» list
`markedSelectFile=4`, with two of its three entries selected; at `44fbc14` the five cats of finding 4 came along,
two of them selected, and the count matched by chance.

10.2. ✅ **An aborted filtered sort marks the list as modified.** Each mark goes through `updateMainUnfilteredList()`,
which sets `currentFilesListModified := 1` (:33997). Run **C2**: 0 before the aborted sort, 1 after it, though the
message reads «Operation aborted. Files list unchanged.». On an `.SLD` list, the next action that checks for unsaved
changes then asks «The currently open files list has been modified and the changes have not been saved.»
(`askAboutSlidesListSave()`, :66033). Read. **Fixed in `3602e72`**, as Marius chose: the function keeps the flag before
it sets the marks (:37769, lines at `3602e72`), and the abort puts it back once it has cleared them (:37975). With the
fix C2 and C6 read 0 after the aborted sort.

10.3. **The histogram sort of a folder or `.SLD` list leaves out the desaturation that the other collectors apply.**
The function creates the effect (`Gdip_CreateEffect(6, 0, -100, 0)`, saturation -100) only inside the test of the
database transaction (:37760-37765). `collectImageInfosNow()` creates it for every list (:29328), and
`calcHistoAvgFile()` applies it whenever it gets one (:102446-102447). The values are kept in the entries, so on one
list they can come from both. Read: whether the GDI+ gray histogram of the desaturated image differs from that of the
original depends on how GDI+ computes the two; not measured.

10.4. **«Resolution (MPx)» and «Aspect ratio (W/H)» sort values rounded to two decimals** (`recordFilesListImgProps()`,
:86143-86144; `GetCachableHistogramFile()`, :102540-102541): an image of fewer than about 5,000 pixels counts as
0 MPx, and two images 10,000 pixels apart may tie, to be shuffled by finding 8; since `701b2ee` they keep their order.
The database route sorts the five decimals of its generated columns (:76203). Read.

10.5. **«Remove inexistent files on sort» tells how many files it removed only when the sort is aborted, and only on a
database list** (:37924-37925). A finished sort drops the files without a word, and on a database list deletes their
records (:37809-37810). Read.

10.6. **Every sort drops the entries of deleted files (`||`), from the main list too** (:37773, :37937). Undoing such
a delete later brings the file back from the Recycle Bin, but finds no entry to restore (`corefileUndoAction()` looks
for `||path`, :95715-95716, :95740-95744), so the file stays out of the list until the next refresh. Read. Since
`3602e72` an aborted filtered sort keeps them, as an aborted unfiltered one always did (read), and the second line
cited, the abort's rebuild, is gone (seen in passing G, C7).

10.7. **Dead code.** `filterBehaviour=2` is tested (:37782) and never set; `histoObj` (:37991), `entireNotSortedString`
(:38041), `unSortPages` and `unSortedFiles` (:37759) are never used, and the tooltip «Preparing gathered data» prints
`unSortPages`, always 0 (:37968). Read.

10.8. **The mark to reorder and the previously displayed image keep their old places too.** «Mark entry to reorder»
(X in three menus, :68841, :69904, :72929, or Alt+click in the thumbnails, :9914-9916) stores the place in
`EntryMarkedMoveIndex`, and the thumbnails highlight that place (:86616). «Previously displayed image» (Ctrl+Backspace,
:69441) opens `prevLastImg[2, 1]` (:60200), a place, and leaves aside the path kept next to it. The sort changes
neither; `dbSortingCached()` clears both (`renewCurrentFilesList()`, :65466-65468). Run **H2**: «p2» marked at 2;
after «File size» the mark is on «p3»; «Move marked entry to focused index» at 6 swaps «p3» with «p1». Run **H3**:
«p2», then «p4» viewed; after «File size», Ctrl+Backspace opens «p3».

## Seen in passing

✅ marks a fixed one.

- **A. Shift+F5 lands on another image when the rescanned folder comes back in another order.** `RegenerateEntireList()`
  restores the old place after its own sort (:88294), over the place that `SortFilesList()` found for the image
  (:38052). Run **D2**: «q2» on screen at 4; after Shift+F5 place 4 holds «q1».
- **B. The scan and `FileRexists()` disagree at exactly 42 bytes.** The folder scan takes files over 42 bytes (:89722,
  :89964); `FileRexists()` counts a file as missing below 42 (:32862). A file of exactly 42 bytes, added to a list
  another way, survives «Remove inexistent files on sort», and the next rescan drops it. Read.
- **C. A duplicates list ignores «Reversed order on sort».** `dbSortingCached()` hands the criterion to
  `retrieveDupesByProperties()`, which orders by the group keys, then the criterion, with no `DESC` (:89088). Run
  **G3** with the fix: reversed, the same order as not reversed. With «Use cached data» ticked it was so already;
  the route of finding 2 adds the lists sorted with it off, which `SortFilesList()` reversed (G3 at `f8dc6be`:
  «k6» to «k1»). Decision 8.
- ✅ **D. «Remove inexistent files on sort» stays enabled on a duplicates list, where it does nothing now.** The Sort
  menu disables it only when «Use cached data» is ticked (:70844), and only `SortFilesList()` reads
  `OnSortdoFilesCheck`. Decision 9. **Fixed in `c91d5e4`**, as Marius chose: the menu disables it on a duplicates
  list too (:70846). Run **G4**, new, «Use cached data» off: on a duplicates list by file size the item is enabled
  at `fb55413` and disabled with the fix; on a plain `.SLDB` list it stays enabled.
- ✅ **E. «Collect image details» under a filter gives files the size and dates of other files.** Given `isFilter=1`,
  `recordFilesListImgProps()` writes the image's properties into the main list, but reads the size and dates through
  `getIDimage()` (:86172), which reads the list on screen (:90127): the file at the same place in the filtered list,
  or none past its end, where `GetFileAttributesEx("")` answers `""` and the three fields are emptied.
  `collectImageInfosNow()` walks the main list and passes `isFilter=1` whenever a filter is on (:29327, :29366):
  «Collect image details» on a filtered folder or `.SLD` list (`BtnCollectImageInfos()`, :37466), and a filter by
  image properties applied while another filter is on (:33807; the list on screen is still the old filtered list,
  :33707-33714). With no filter on before, the list on screen is the main list and the places agree. The size and
  date sorts then take the wrong values from the entries (`QPV_FileGetSizeTime()`, :29222). The histogram
  collection is spared: it reads the size and dates itself (:29369-29372). Read; on 2026-11-29 Marius chose to record
  it only. Lines at `f76aa55`.

  Runs at `b65f932`, the new batch K: twelve files, «cat01» to «cat05», «dog01» to «dog03» and «eel01» to «eel04»,
  each modified in a year of its own (2001 to 2012), opened as a folder list, whose scan fills every entry's size and
  dates:

  - **K1**: under the «dog» filter, «Collect image details» gives «cat01» to «cat03» the sizes and years of «dog01»
    to «dog03», and empties the other nine entries, «dog01» to «dog03» among them.
  - **K2**: the filter off, «Modified date» puts «cat02» and «cat03» among the dogs, at 2007 and 2008; «cat01» had
    its own values back, read again when it was shown.
  - **K3**: a filter «modified in 2007» shows «cat02» and «dog02».
  - **K4**: the list saved as an `.SLDB` keeps «cat02» as 361 bytes of 2007 and «cat03» as 861 bytes of 2008 (861
    bytes of 2002 and 361 bytes of 2003 on the disk).
  - **K5**: a filter by image width applied over the «dog» filter does as K1.

  **Fixed in `6f313c9`**, as Marius chose: `recordFilesListImgProps()` reads the path from the list it writes
  (:86919-86920, lines at `6f313c9`). Runs with the fix, over `b65f932`: K1 and K5 leave every entry its own size
  and year; K2 orders «cat01» to «eel04»; K3 shows «dog02» only; K4 writes every record right.
- ✅ **F. `retrieveSQLdbEntryImgInfos()` always answers `""`**: `yay` is never set (:34569, :34607). The five sites that
  try it before a decode (:32603, :76902, :86337, :98332, :103101) decode every time, :76902 only when `isOkay`
  allows it. Where the decode fails and the record held a width, fields 9 and 13 stay filled from the record, and
  four sites write the entry's fields 6 to 8, empty on a database list unless something filled them, over the
  record, as in finding 3: `uiPopulateImgInfos()`, the image details mode of the thumbnails
  (`QPV_listThumbnailsGridMode()`, which reads the size only after its write, :86348), `MenuPreviewFramesFilterList()`
  and `GetImgFileDimension()`. `drawinfoBox()` reads them first (`QPV_FileGetSizeTime(…, "R", …)`, :76847). Read;
  recorded only. Lines at `f76aa55`.

  **Fixed in Marius's `a6b8824`**: the function answers 1 when the record holds anything (`yay := 1` after its loop).
  Runs, `a6b8824` against `2e671f5`, on an `.SLDB` of six files whose records hold their width, height and frame
  count (set by SQL), opened again so that the entries hold no image details:

  - **I1**, `GetImgFileDimension()` called directly (the resize panel calls it from a thumbnails list view; read),
    and **I2**, the frames menu from the «no details» list: the call answers from the record, skips the decode and
    writes the entry's empty fields 6 to 8, so `''` lands in the record's size and dates. At `2e671f5` the decode
    fills them and the record keeps its values.
  - **I3**, the thumbnails in the image details list: five of the six records get `''`, all but the image on screen.
  - **I4**, «Aspect ratio» after I3, «Use cached data» off: the read leaves fields 16 and 17 (aspect ratio and
    megapixels) empty, so those five keys are empty and sort as 0, before the 1.00 of the sixth. The megapixels shown
    by the info box, the image information panel and the image details list are empty as well (:76923, :32612,
    :86359, lines at `d5f0eef`; read).
  - **I7**: after a read from the record (I6), that record given 12345 bytes and 202601010000 by SQL: «Image width»
    writes `''` over them from the entry, as in finding 3. At `2e671f5` the sort writes the disk's values.
  - **I5**: a record with histogram values and no width counts as a hit: `GetImgFileDimension()` answers 0 with no
    width or height; at `2e671f5` it decodes, 64 x 64. No writer was found that leaves such a record (read).

  `uiPopulateImgInfos()` was only read; it does as I1. `drawinfoBox()` reads the size and dates first.

  **Fixed in `d5f0eef`**, as Marius chose: the five callers write the record only after their own decode, so a hit
  writes nothing back (:32603, :76911, :86348, :98344, :103114); the sort's image-property branch reads the size and
  dates with `QPV_FileGetSizeTime()` when the entry has none (:37874-37876); only a width and height make a hit
  (:34597), and the hit also fills fields 16 and 17, rounded as `recordFilesListImgProps()` rounds them
  (:34602-34603). Lines at `d5f0eef`. Runs with the fix, over `a6b8824`: I1, I2 and I3 keep every record and fill
  fields 16 and 17; I4 sorts keys of 1.00 only; I7 writes the disk's values over the sentinel; I5 decodes and answers
  64 x 64; F and F2 as with `f76aa55`.
- ✅ **G. The abort of a filtered sort also loses a reversed order and the rows of deleted files.** The rebuild of
  finding 5 takes the marked entries in the order of the main list, from the whole list that taking the filter off
  builds without the rows of deleted files (`||`, `FilterFilesListuIndex()`, :33890). `ReverseListNow()` reverses a
  filtered list and its map (:90228), so the abort gives such a list back in the other order; a deleted entry of the
  filtered list leaves both lists, so an undo of its delete finds no entry, as in 10.6 (read). The message still
  reads «Operation aborted. Files list unchanged.». Runs and lines at `44fbc14`:

  - **C6**: the «cat» list reversed, «cat04» at 2: after the abort the list reads «cat01» to «cat05», its map 1 to 5,
    and `currentFileIndex=10`.
  - **C7**: «cat01» of the «cat» list deleted, its entry set by hand as `DeletePicture()` leaves it (`||` and the
    path, :41013-41014), «cat03» at 3: after the abort the filtered list holds four entries and the main list
    eleven, «cat01» in neither.
  - **C8**: «Remove inexistent files on sort» on, «cat02» deleted from the disk, the abort at the third file, after
    the check has met «cat02» (the kit's new `stAbortSkip`): the filtered list drops it, the main list keeps it.

  **Fixed in `3602e72`** with findings 4 and 5: the abort puts back the list as it was shown. Runs with the fix, over
  `44fbc14`: **C6** keeps the reversed order and its map, 5 to 1, at «cat04»; **C7** keeps the five entries of the
  filtered list and the twelve of the main list, «||cat01» among them, at «cat03»; **C8** keeps the five entries,
  «cat02» among them, at «cat04», as an unfiltered abort keeps such a file in the list. On a database list the
  record of that file is deleted before the abort, and the message says so (:37963, lines at `3602e72`; read). No run
  leaves a mark.
- ✅ **H. On a database list the reversed name sorts reverse the names only.** The three builders of the ORDER BY added
  `DESC` once, after the last column (`dbSortingCached()`, `OpenSLDBdataBase()` and `BtnIndexStatsToList()`; :37546,
  :88409, :28514, lines at `f68f71b`), so the reversed «Path and name» read `ORDER BY imgfolder, imgfile DESC`. Run
  **G5a**, new, at `f68f71b`: the folders stay A to Z and the files inside each are reversed («a12 … a01»); the last
  step of J3 shows the loader doing the same; `BtnIndexStatsToList()` was read. Equal values keep the database's order
  both ways (G5b to G5e: the reversed «File size» puts the 861-byte files first, still «x03, x06 …»). **Fixed in
  `701b2ee`**, as Marius chose: `SQLorderByClause()` puts `DESC` after every column (:37499). G5a with the fix: the
  folders reversed too, in tree order; G5b to G5e unchanged.
- ✅ **I. Joining the pages of keys took time that grows with the square of their length.** The function gathers the
  keys in pages of 3,103 and joins them with `entireString .= filesListu%thisIndex%` (:37987, lines at `f68f71b`); grown
  page by page, the string is copied again at every page. Timed by a script under Wine, stock AutoHotkey 1.1.37.02, not
  on Windows (the kit's `probes/probe4.ahk`): for 1,000,000 keys the join took 4.6 s with keys of the old form and
  16.2 s with keys of the new numeric form, twice as long; sized first, 16 and 32 ms. **Fixed in `701b2ee`**, as Marius
  chose: the function adds up the lengths of the pages and sizes the string once with `VarSetCapacity()`
  (:37996-38003, lines at `701b2ee`). «Speed before and after the fix» times the whole sort.

## Speed before and after the fix

Two runs, each at `f68f71b`, at `701b2ee` and at `99d2da3`, under Wine with stock AutoHotkey 1.1.37.02, not on Windows:
200,000 real files in 1,261 folders, sparse, of random sizes from 100 bytes to 5 MB and random dates from 2015 to 2026,
named `Holidays N\sub folder M\IMG_i.png`, sorted six ways, three rounds in the same order. Each figure is the median
of the three rounds, in milliseconds, and the change is from `f68f71b` to `99d2da3`; every sort ends by showing an
image, which these files are not, and the time of that error message is in every column.

**J6**, the files opened as a folder list. The scan fills the sizes and dates of the entries (:89764, lines at
`701b2ee`), so no sort reads the disk.

| Sort | `f68f71b`, ms | `701b2ee`, ms | `99d2da3`, ms | change |
|---|---:|---:|---:|---:|
| Path and name | 6,020 | 5,720 | 3,390 | -44% |
| Folder path | 7,776 | 5,290 | 2,835 | -64% |
| File name | 4,472 | 4,173 | 1,660 | -63% |
| File size | 3,411 | 2,416 | 2,360 | -31% |
| Modified date | 4,182 | 2,596 | 2,524 | -40% |
| Created date | 3,755 | 2,483 | 2,450 | -35% |
| all six | 29,616 | 22,678 | 15,219 | -49% |

Every sort is faster, by 31 to 64%, and the six together take half the time. The numeric sorts gain at `701b2ee`:
the text sort compares their keys of fixed width faster than `N`, which converts both numbers at each comparison
(0.3 s against 1.2 s for 300,000 keys, in the kit's `probes/probe3.ahk`), and the join no longer copies the string at
every page. The name sorts gain most at `99d2da3`, which cuts the path without `zPlitPath()`: at `701b2ee` that call,
about 8 µs a file under Wine, took back most of what the join saved, and «Path and name», which had not called it
before, took 8% longer than at `f68f71b` with the shorter paths of J5 (about 60 characters, 200,000 entries built in
memory, one run each).

**J7**, the same files as a plain-text `.SLD` list. Its entries hold the paths only (`sldGenerateFilesList()`, :89595,
lines at `701b2ee`), so the first «File size» reads the size and both dates of every file from the disk
(`QPV_FileGetSizeTime()`), and the later sorts find them in the entries.

| Sort | `f68f71b`, ms | `701b2ee`, ms | `99d2da3`, ms | change |
|---|---:|---:|---:|---:|
| Path and name | 6,026 | 5,972 | 3,419 | -43% |
| Folder path | 7,692 | 5,294 | 2,901 | -62% |
| File name | 4,469 | 4,126 | 1,674 | -63% |
| File size | 3,362 | 2,376 | 2,344 | -30% |
| Modified date | 4,214 | 2,600 | 2,549 | -40% |
| Created date | 3,766 | 2,523 | 2,477 | -34% |
| all six | 29,529 | 22,891 | 15,364 | -48% |

The same picture as J6, the first «File size» aside: it reads the 200,000 files from the disk, about 8.5 s of the same
code at every commit, so its round took 11,661, 11,034 and 10,800 ms; the median of «File size» leaves that round
out.

## Checked and found correct

- No name in the function clashes with a super-global: a scan of its identifiers against the 1,229 names of the
  top-level `Global` blocks finds only the globals it means to use.
- The map after a finished filtered sort (`newMappingList[2ndnewIndex] := A_Index`, :38004) is right: `Sort` leaves the
  final delimiter out of the sort and adds it back (`PerformSort()`, v1.1 source), so no empty line lands inside the
  list and `A_Index` keeps step with the count. C4: the main list starts with the eight entries of the «dog» list, in
  their order. With the fix of finding 4 (`3602e72`) that list holds the three dogs, and the main list starts with
  those three, in their order.
- The keys cannot split wrongly: `|` is not allowed in Windows file names, so `|!\!|` never occurs in a value.
  Since `701b2ee` nothing is split: the place is read from the key's last ten characters, and the tab and vertical tab
  the keys hold cannot occur in a Windows path either.
- Every producer stores the dates in the entries as 14 digits (`GetFileAttributesEx()`, `Loop, Files`,
  `DirEntryTimesToLocal`), and a double holds 14 digits exactly: the date sorts compare like with like. The 12 digits
  noted at :33903 are the database's.
- The image and histogram sorts overwrite `mainLoadedIMGdetails` for each file they read; only the loaders read it,
  and the display keeps its own `currIMGdetails` (:77656), so the image on screen keeps its details.
- A failed decode does not inherit the details of the file before it: `LoadBitmapFromFileu()` empties
  `mainLoadedIMGdetails` first (:77765), and `GetCachableImgFileDetails()` then answers 0 (:86108).
- A stale abort request cannot stop the sort: `doStartLongOpDance()` clears it first (`initAppBusyMode()`,
  lib/module-interface.ahk:784).
- The frames list («QPV:PAGES:») is refused (`warnFramesActionPrevented()`, :40842-40848), and the Sort menu offers
  nothing there (:70795-70800).
- The seen images filter builds its map and its main list (:36363-36364), so a filtered sort works on it as on any
  other filter.
- The review panel's list of places (`reviewSelectedIndexes`) cannot go stale: the sort closes any panel first
  (`BtnCloseWindow()`, :37711-37712), and closing the review panel clears that list (:100175-100176). Read.
- `prevLoadedImageIndex`, the place «Import into currently loaded image» starts from, is set again at every paint of
  the main image (`QPV_ShowImgonGui()`, :84451), the sort's own display included. Read.
- «Remove inexistent files on sort» counts files under 42 bytes as missing (`FileRexists()`); a scan never indexes
  them either (seen in passing B aside).
- The tie orders seen under Wine are the Windows ones: AutoHotkeyU64.exe 1.1.37.02 imports no C runtime DLL
  (`objdump -p`), so its `qsort()` is built in.

## Settled earlier, not reported again

- The tail of the sort clears `runningLongOperation` before it raises `whileLoopExec` (:37970-37971), so Escape there
  offers to force-exit the application: B2 of `commit-analysis-2026-09-12-3d828e1.md`. Still so at `d1b3a4e`
  (lib/module-interface.ahk:2116).
- The sort ends without the three cache resets the other database writers end with (`uiPopulateCachesOverview()`,
  `PopulateIndexFilesStatsInfos()` and `PopulateImagesIndexStatsInfos()`, each given «kill»), although on a database
  list it can delete records and write image properties and histogram data: `e3aeb10` (2026-08-23) added them, and
  Marius's `3fc3a2a` (2026-08-24) took them out again.

## Decisions to make before fixing

1. Finding 1: should the edit follow its file through the sort (`imgIndexEditing` set to the file's new place), or
   should the sort end the edit, as `dbSortingCached()` does? And should «Discard» at the sort's question end it? The
   same question for 10.8: should the mark to reorder and the previously displayed image follow their files, or be
   cleared, as `dbSortingCached()` clears them?
   **Marius (2026-11-29):** the sort ends the edit and «Discard» ends it (his `f8dc6be`); `imgIndexEditing` is set
   to 0 after the sort (`6d71d61`). The 10.8 half is open.
2. Finding 2: on a duplicates list, should `SortFilesList()` refuse a Hamming distance list and sort a property list
   inside its groups, as `dbSortingCached()` does, or sort both and move the map along?
   **Marius (2026-11-29):** a Hamming distance list is refused (his `f8dc6be`); a list grouped by properties goes to
   `dbSortingCached()` (`bec166c`).
3. Finding 3: should the histogram branch keep the file details it reads in the entry, or should the image-property
   branch write the file values only when the entry holds them, or both?
   **Marius (2026-11-29):** the histogram branch keeps them (`f76aa55`).
4. Findings 4 and 5: on abort, clear the marks and give back the place of the image on screen?
   **Marius (2026-11-29):** the abort puts back the filtered list as it was shown, with its place and its selection
   count, and clears the marks; it puts back the «modified» flag of 10.2 too (`3602e72`).
5. Findings 6 and 7: inside a folder, should the files keep the order they had, or go by name? Should the folder order
   follow the folder tree (a folder before its subfolders and before the siblings that extend its name), and should
   the list and the database route agree?
   **Marius (2026-11-29):** the files keep their order, and the folders come in tree order on both routes (`701b2ee`).
6. Finding 8: equal values in their old order, or by name?
   **Marius (2026-11-29):** their old order, also with «Reversed order on sort» (`701b2ee`); seen in passing H and I
   fixed with them.
7. Finding 9: should an aborted sort clear `prevFolderSortMode`? And should opening another folder or list clear it,
   or should it stay the session's sort for every refresh?
8. Seen in passing C: should a duplicates list follow «Reversed order on sort» inside its groups?
9. Seen in passing D: should the Sort menu disable «Remove inexistent files on sort» on a duplicates list?
   **Marius (2026-11-29):** yes (`c91d5e4`).
10. Finding 1, after the fix: should an undo or a redo set `imgIndexEditing` again, so that leaving the image asks
    about the undone state? **Marius (2026-11-29):** yes (`3a70596`).

## How this was checked

The kit is `.claude/scratch/sortfileslist-2026-11-28/` (its README lists the batches): `setup.sh` once, then
`run.sh <tag> testSt<letter>`; the logs go to `results/`. It runs the real application, `quick-picto-viewer.ahk` at
`d1b3a4e` with the kit's test functions appended, under the private Wine of the FreeImage fork, with no display, on
stock AutoHotkey 1.1.37.02. In the scratch copy, OSD messages, tooltips, `askAboutFileSave()`,
`terminateIMGediting()`, `SortFilesList()`, `dbSortingCached()` and `RegenerateEntireList()` write log lines; with the
kit's flags set, `determineTerminateOperation()` answers «abort» at its first call (C2, D2), and `PanelSaveImg()` only
writes a log line (E3). The kit answers the message boxes by their button text. On 2026-11-29 it ran again at
`f8dc6be`, at `6b4f21e` for comparison, and on the text of the two fixes over `f8dc6be`; its `patch-sort.py` matches
the function before and after `f8dc6be` took away its outer braces. E7 and G4 ran at `fb55413` and on the text of
decisions 9 and 10 over it. F and F2 ran at `d0a7f79` and on the text of the finding 3 fix over it; for those runs
`patch-sort.py` also logs the journal entries that contain «failed», such as «failed commit in database», which the
kit logged only when they contained «error». Batch I ran at `a6b8824`, at `2e671f5` for comparison, and on the text
of `d5f0eef` over `a6b8824`, together with F and F2. Batches C and H, the new C6 (C7 inside it) and C8 ran at
`44fbc14` and on the fix's text over it, with A, B, D, E and G at both for comparison; C, C6, C8 and H ran again on
the text of `3602e72`, the fix over Marius's `060620d` without its two comments, with the same test lines. For C8
`patch-sort.py` gives the kit's abort a countdown: `stAbortSkip` lets that many checks through before it answers
«abort». On 2026-11-29 batches A, B and G ran again at `f68f71b`, with the new G5; the fix of findings 6 to 8 ran as
its text over `f68f71b`, the text of `701b2ee`: A to E with C6 and C8, F, F2, G, G3, G5, H and the new J, J3 to J7;
the same set ran at `f68f71b` for comparison. `701b2ee` loads under stock AutoHotkey, with `/iLib` and in full.
`99d2da3` ran A, B, G, G5, J, J3 and J4, whose test lines match those of `701b2ee` line for line, and J6 and J7; it
loads as well. On 2026-12-02 the new batch K ran at `b65f932` and on the text of `6f313c9` over it, with C and I3 at
both for comparison: the same test lines, but for the image I3 shows, which `RandomPicture()` picks (i1, i5 and i6
in three runs at `b65f932`). `6f313c9` loads under stock AutoHotkey, with `/iLib` and in full. For `b65f932` the
kit's `patch-ff.py` accepts `RandomPicture()` without its parameter.

- **A** the name sorts: a tree with «Photos» (twelve files), «Photos\2020», «Photos 2», «Photos-old», «Photos2» and
  «Photosx»; eleven «same.png» in eleven folders; reversed.
- **B** the numeric sorts: forty files of two sizes, sorted by name first; size, date, frames, width; reversed; B7
  thirty files of two dates (`FileSetTime`).
- **C** a filtered list of «cat», «dog» and «eel» files, four of them selected: the sort aborted, then the next filtered
  sort; C5 a filter that hides every selected file. C6 the «cat» list reversed, then the sort aborted; C7 an entry of
  that list deleted, set by hand as `DeletePicture()` leaves it, then the sort aborted; C8 «Remove inexistent files
  on sort» on and a file of the filter deleted from the disk, the sort aborted at the third file.
- **D** two folders and Shift+F5 (`RefreshFilesList()`); an aborted sort, then Shift+F5.
- **E** an unsaved edit simulated by its state (a bitmap in `UserMemBMP`, two or five undo levels, `imgIndexEditing`),
  as `scEditedImage()` of the earlier kits does: the sort, the thumbnails, «Return to image editing»; «Discard» at the
  sort's question; another image picked in the thumbnails, then «Save». **E0** the same steps with no sort. **E4**
  a saved edit (`currentImgModified=2`, five undo levels): «Return to image editing» without a sort, then after
  «File size». **E6** an edit through `wrapRecordUndoLevelNow()`, six and two undo levels: «File size», with
  «Discard» at six. **E7** a real edit, saved, «File size», an undo, then another image picked in the thumbnails.
- **F** an `.SLDB` of four files: «Histogram average», then «Image width», through `SortFilesList()`; the records read
  before and after. **F2** the same, with the width, the size and both dates set to NULL in every record between the
  two sorts.
- **I** seen in passing F: an `.SLDB` of six files, its records given their width, height and frame count by SQL,
  the list opened again. I1 `GetImgFileDimension()` called directly; I2 the frames menu from the «no details» list;
  I3 the image details list, then I4 «Aspect ratio»; I5 a record with histogram values and no width; I6 a read from
  the record, then I7 a sentinel size and dates by SQL and «Image width». The first batch's own two later steps
  entered the thumbnails in the image grid, which decodes every visible thumbnail first, and tested nothing.
- **G** G0 the tree of A in an `.SLDB`, Ctrl+1 (`ActSortName()`, then `dbSortingCached()`); G1 a Hamming distance
  duplicates list, four entries out of six, built by hand as `changeHdistLevelCached()` leaves it (the main list, the
  map, group IDs with «_», `hasHamDistCached=1`, the `SQL:query:JOIN` filter): `dbSortingCached("fsize")`,
  `ActSortSize()` with «Use cached data» off, then the hand-on of a delete. The duplicates search itself was not run:
  its pairs come from qpvmain.dll. **G2** the four entries of G1 with plain group IDs and no Hamming cache, built by
  hand: Ctrl+4 with «Use cached data» off. **G3** an `.SLDB` of six files, the real search by file size (the
  qpvmain.dll of the repository), then «Modified date» with «Use cached data» off, plain and reversed. **G4** the
  Sort menu on a plain `.SLDB` list and on a duplicates list by file size, «Use cached data» off.
- **H** places held elsewhere: H1 an aborted filtered sort, then a sort to the end; H2 an entry marked to reorder in
  the thumbnails, a sort, then «Move marked entry to focused index»; H3 two images viewed, a sort, then «Previously
  displayed image».
- **G5** the tree of A as an `.SLDB`: the reversed «Path and name», then «Folder path» reversed and plain; the forty files
  of B as an `.SLDB`: «File size», plain and reversed.
- **J** J1 sixteen files, a filter that shows fourteen, «Folder path», the map; J2 that list reversed, «File size» plain
  and reversed, «File name» reversed and plain; J3 the tree of A with four more folders, each name sort plain and
  reversed as a folder list and as an `.SLDB`, then the `.SLDB` opened again; J4 a `.png` that cannot be decoded, «Image
  width», a file deleted and its size cleared, «File size» plain and reversed, «Histogram average», the keys logged; J5
  200,000 entries built in memory, five sorts timed once; J6 200,000 sparse files opened as a folder list, six sorts
  timed three times; J7 the same files as a plain-text `.SLD` list.
- **K** seen in passing E: twelve files, «cat01» to «cat05», «dog01» to «dog03» and «eel01» to «eel04», each
  modified in a year of its own (`FileSetTime`), a folder list sorted by name. K1 a «dog» filter, then
  `collectImageInfosNow(0, 9, 1)`, called as `BtnCollectImageInfos()` calls it, with fields 9 and 13 of every entry
  cleared first so that each is collected; K2 the filter off, «Modified date»; K3 a filter «modified in 2007»; K4 the
  list saved as an `.SLDB`, its records read; K5 a filter by image width applied over a «dog» filter. Each step
  compares the entries with `GetFileAttributesEx()` of their own paths.

Read, not run: finding 1's routes other than E0-E6, «Import into currently loaded image» among them, and its huge-image
edits; the cost of finding 3 beyond the records; the `.SLD` prompt of 10.2; 10.3 to 10.7; and the ORDER BY of
`BtnIndexStatsToList()` (seen in passing H).

# «Print image» panel audit, 2026-12-07

Scope: `PanelPrintImage()` (:55355), which builds the panel «Print image» (panel 57), with everything its controls run and
the routes that open it. The audit covers:

- the «General» tab: the printer list and «Set as default» (`BtnSetPrinterDefault()` :55486), «Page orientation»,
  «Copies», «Pages to print» with its range box (multi-page documents only, :55420-55425), «Automatically adapt image to
  cover page», the X, Y, W and H sliders, «Stretch to given dimensions», «Flip V», «Flip H», the angle slider, «Print
  with colours» and «Apply viewport colour adjustments»;
- the «Text line» tab: the text box, the font list, the size, the colour button (`InvokeStandardDialogColorPicker()`
  :60507) and the pipette (`StartPickingColor()` :50456), the opacity slider, the two alignment lists and the bold,
  italic and underline buttons;
- the preview box, its clicks (`UIresponderPrintPreview()` :55304) and the preview drawn after every change
  (`updateUIprintPreview()` :55591, `printSettingsObj()` :55497);
- the buttons «Print now» («Print all» and «Active only» when files are selected, `BtnStartPrintingNow()` :55619),
  «More options» (`BtnOpenPrinterOptions()` :55476) and «Cancel»;
- what a print runs: `batchImgPrinting()` :55643, `printImageNow()` :104944 and `lib/sgdiprint.ahk`; the settings,
  `ReadSettingsPrintPanel()` :55283, through `RegAction()` and `INIaction()` :74091-74130;
- the panel's right-click menu (`invokePrefsPanelsContextMenu()` :27678), whose «Dark mode UI» and «Large UI fonts»
  build the panel again;
- the routes in: Ctrl+P (:1035-1038), «Print image(s)» in the File menu (:69377, :69419) and the Edit menu (:72698), the
  toolbar's print button (`BTNprintAcquire` :108172-108173), Quick search and F8 (`openPreviousPanel()`).

Line numbers are `quick-picto-viewer.ahk`, and `lib/` where named, on `development` at `4cf1e35`. The audit changed no
code.

Sixteen findings, a list of small things and two things seen in passing. Each one says how it was checked: **run** means
the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02; **read** means it follows from the
code and was not run. Nothing was run on Windows. Each run carries a tag such as PA.7 or PC.3: the letters name its batch
(listed under «How this was checked»), and the tag marks its lines in the kit's logs.

**No run printed anything.** Wine lists a real printer of this machine, so the kit replaced every Windows call that
starts a print job, opens the printer's dialog or changes the default printer with a stub that logs, and saved each page
that would have gone to the printer as a PNG instead.

**Status, 2026-12-07.** Findings 1 to 4 are fixed, on Marius's answers to decisions 1 to 4: finding 1 in `b0d70cf`, with
small thing i in `07a3214`; finding 2 in `87db84b`; finding 3 in `8dc41c8`, which fixes seen in passing A with it;
finding 4 in `f618ec4`, which fixes small thing f with it. Before the fixes the four were run again at `0b0adf3`, whose
print code and `lib/` are those of `4cf1e35`, and held as written; the batches of a second kit (under «How this was
checked») also ran what had only been read: «More options» after a change of printer and just after a preview (small
thing i), more ranges, and a profile that already holds «|||». Each of the four ends with what changed and its runs at
`0b0adf3` and with the fixes. Findings 5 to 10 are fixed too, on Marius's answers to decisions 5 to 10: finding 5 in
`5764c46`; finding 6 in `e84149c`; finding 9 in `7971a5b`, with seen in passing D, new; finding 7 in `bcaa62b`; finding
8 in `4c08d09`, with seen in passing B; finding 10 in `f98855a`. Small thing a is fixed in `68f9834`, with seen in
passing E, new. Before those fixes each finding was run again at `2a81959` with a third kit (under «How this was
checked»), and held; finding 10 only in its range box, since Marius's `6ec8b4a` had made «Pages to print» open on
«Current» again. Those runs also took up what had only been read: «Save» at finding 8's question, which turned out to
drop the save panel, and the three panels of seen in passing B. Seen in passing F is new and open. **2026-12-08:**
Marius's `756e8a7` fixes finding 13 and changes finding 11 (the spacing taken from the batch's size, no wait after a
failed job; the wait itself still keeps a core busy). Findings 14 and 15 are fixed, on Marius's answers to decisions 14
and 15: finding 14 in `de444f8`, finding 15 in `9b37c52`. Before the fixes, 11, 13, 14 and 15 were run again at
`594a2a8` with a fourth kit (under «How this was checked»), and 14 and 15 held; the pipette of finding 15 was run for
the first time. Seen in passing G is new. Seen in passing C is fixed too, on Marius's answers to decision 18, in
`5fab20f`, `2e5a9e6`, `de4afaa` and `4718618`; each of its places was run first at `e71dc24` with a fifth kit (under «How
this was checked»), and all held; two follow-ups came after a review of those fixes, on Marius's answers to decision 19,
in `780769a` and `d7dede5`. Seen in passing H is new and fixed: its huge-image half in `d7dede5`, its warnings in
`44538a8`, on Marius's answer to decision 20, after each warning was run at `2655cf8`. Open: finding 11's busy wait,
findings 12 and 16, the small things but a, f and i, and seen in passing F and G. Line numbers stay those of `4cf1e35`.

## Terms

- **The panel**: «Print image», panel 57 (`AnyWindowOpen=57`), with the tabs «General» and «Text line». It is a regular
  panel: while it is open, the main window refuses its clicks, keys, menus and toolbar.
- **The preview**: the box at the panel's left. After every change of a control, at most once every 350 ms,
  `printImageNow()` draws the page into it, at up to 496×702 pixels (`previewMode=1`), from a copy of the image of at
  most 450×450 (`viewportStampBMP`, :55371-55374).
- **The printer DC**: the device context `CreateDC()` makes for a printer (`SGDIPrint_GetHDCfromPrinterName()`,
  `lib/sgdiprint.ahk`:183). Its size gives the printable page in printer dots. The preview asks for one each time, to
  learn the page's size.
- **The DEVMODE**: Windows' record of a printer's settings for a job: paper size, orientation, copies, colour, paper
  tray, print quality, two-sided printing and the driver's own options. The panel keeps one in `printerDevModeOptions`
  (:181). «More options» opens the printer's own dialog on it (`SGDIPrint_OpenPrintingOptions()`, sgdiprint :156).
- **A multi-page document**: a PDF or TIFF file, the only types the panel's test accepts (:55420). `totalFramesIndex` is
  the index of its last page, counted from 0: 2 for three pages.
- **The pages list**: «Frames / pages list», made by `MenuPreviewFramesFilterList()` (:99684): one entry for each page of
  one file; the files filter starts with `i)(QPV:PAGES:`.
- **Huge-image mode**: the image held by FreeImage (`viewportQPVimage.imgHandle`) instead of GDI+, for images too large
  for GDI+.
- **A batch**: `batchImgPrinting()`, which sends the selected files, or a document's pages, one print job each.
- **A new profile**: no values under `HKCU\Software\Quick Picto Viewer\PanelOptions`, where the panels keep their
  settings: at the first start, and after «Restore ALL defaults».

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|--------|
| 1 | The settings chosen under «More options» never reach the printer: paper size, tray, quality and two-sided printing are dropped; only the orientation, the copies and the colour survive | high | run (the DEVMODE dropped), read (the effect on Windows) | **fixed**, `b0d70cf` |
| 2 | In huge-image mode the panel previews and prints an empty page | high | run | **fixed**, `87db84b` |
| 3 | On a new profile the image's position and size are blank: with «Automatically adapt» unticked the page prints empty, and the panel saves the blanks, so it stays so | high | run | **fixed**, `8dc41c8` |
| 4 | Multi-page documents: «All» never prints the last page; «Given range» cannot reach it, miscounts, and prints a page outside some ranges; two-page documents offer no choice | high | run | **fixed**, `f618ec4` |
| 5 | In the pages list, «Print all» prints the first page once for each page selected | medium | run | **fixed**, `5764c46` |
| 6 | The text of the «Insert text» panel is printed on the page, from a tab the panel does not show | medium | run | **fixed**, `e84149c` |
| 7 | A print that fails says nothing, a batch counts failed jobs as printed, and with no printer the error speaks of an internal bitmap | medium | run | **fixed**, `bcaa62b` |
| 8 | From the thumbnails with an unsaved edit, «Cancel» at the save question brings the question back until «Save» or «Discard» | medium | run | **fixed**, `4c08d09` |
| 9 | Each preview update leaks a printer DC | medium | run | **fixed**, `7971a5b` |
| 10 | «Pages to print» opens blank once the panel was used on a single-page image | low | run | **fixed**, `f98855a` |
| 11 | A batch keeps a processor core busy while it waits between jobs | low | run | changed by Marius, `756e8a7`; the busy wait open |
| 12 | Landscape is forgotten at the next start | low | run | open |
| 13 | «Flip V» and «Flip H» are never remembered | low | run | **fixed** by Marius, `756e8a7` |
| 14 | The preview stretches the page to its box: a landscape page looks squashed | low | run | **fixed**, `de444f8` |
| 15 | A colour chosen with the colour button or the pipette does not update the preview | low | run (the pipette from 2026-12-08) | **fixed**, `9b37c52` |
| 16 | A focused file that cannot be shown stops the panel, also with other files selected | low | run | open |

---

## 1. The settings chosen under «More options» never reach the printer

`printImageNow()` :104968; `SGDIPrint_GetHDCfromPrinterName()` sgdiprint :183-253; `BtnOpenPrinterOptions()` :55476-55484

Every printer DC, for the preview and for the print, comes from one call (:104968):

```
hdcObj := SGDIPrint_GetHDCfromPrinterName(pPrinterName, paperOrient, Round(colorsMode + 1), copiez, PVhwnd, printerDevModeOptions)
```

The last parameter, `printDevMode` (sgdiprint :183), is passed by value. `printerDevModeOptions` holds a DEVMODE written by
`DllCall` into a buffer made with `VarSetCapacity()`, and AutoHotkey's stored length of such a variable stays 0. A
parameter passed by value copies that length, so the function gets an empty variable, `If (!printDevMode)` (sgdiprint
:201) is true every time, and the DC is made from the driver's default DEVMODE with only the panel's orientation, colour
and copies set on it. The DEVMODE that «More options» edited (`SGDIPrint_OpenPrintingOptions()` takes it ByRef, :55481)
is never handed on. The orientation, the copies and the colour survive because «More options» reads them back into the
panel's own controls (`updateUIprintPreview("extern")` :55599-55611), which the panel passes separately.

- **Probe P1** (a bare script): a 220-byte buffer filled through `DllCall`. The caller reads it (`!dm` is 0, `NumGet` at
  offsets 76 and 78 gives 2 and 9); a function receiving it by value gets an empty variable (capacity 0, `NumGet`
  blank); ByRef, it gets the bytes.
- **PA.7**: «More options», with the printer's dialog replaced by a stub that leaves the panel's DEVMODE as the dialog
  would after choosing A5 and landscape: `printerDevModeOptions` then reads `dmPaperSize=11` (A5), but the preview's DC
  that follows was made with `givenDevMode=0` from paper 1 (Letter), and «Page details» stayed at 10.7 × 8.2 in, the
  printable area of a Letter page. **Probe D4**: the same kind of DEVMODE given straight to `CreateDC()` gives an A5
  page (3292 × 4756 dots at 600 DPI).
- All 80 printer DCs of the runs were made with `givenDevMode=0`.

On Windows (read): `DocumentProperties()` merges a DEVMODE given with `DM_IN_BUFFER` into its answer only, and the
printer's defaults stay as they were. So the paper size, the tray, the print quality, two-sided printing and every option
of the driver's own, chosen under «More options», are dropped without a word. «More options» is the panel's only way to
choose a paper size. Under Wine the real dialog would hide the defect: see the Wine note under «How this was checked».

**Status: fixed in `b0d70cf`**, on Marius's answer to decision 1: ByRef, with the DEVMODE kept as before, one for the
printer last used until QPV exits or the printer changes. `SGDIPrint_GetHDCfromPrinterName()` takes `printDevMode` ByRef
and hands `CreateDC()` its address: a plain copy inside the function, as `pDevModeOutput := printDevMode` made, comes
out empty too (**probe P5**: length 0, capacity 0). `printSettingsObj()` fills the panel's DEVMODE before the first
preview, so every DC is now made from it, and the panel's orientation, copies and colour reach the printer through it
(:55552-55554). Small thing i, fixed in `07a3214`, keeps the dialog's own choice of those three.

Runs at `0b0adf3`, before the fix: PA.7 as written; PM.3, the same with the panel set to landscape, 2 copies and colour;
PM.4, «Print now» after it: the print's DC made from Letter (`givenDevMode=0`) while the DEVMODE said A5. Runs with the
fixes:

- PA.1 to PA.7, PM.1 to PM.6: every DC made from the panel's DEVMODE (`givenDevMode=1`); PM.2: its landscape, 2 copies
  and colour reach the DC.
- PA.7 and PM.3: after «More options» the preview's DC is A5 landscape, 4756 × 3292 dots, «Page details: 7.9 x 5.5 in»;
  PM.4: «Print now» prints on it, 2 copies in colour.

Not run on Windows, nor with a real printer dialog: that the paper size, tray, quality and two-sided printing reach a
real printer is owed a Windows check.

---

## 2. In huge-image mode the panel previews and prints an empty page

`PanelPrintImage()` :55371-55377; `useGdiBitmap()` :14581-14586; `LoadBitmapForScreen()` :78446-78454

In huge-image mode the image lives in FreeImage, and `gdiBitmap`, which `useGdiBitmap()` returns, is a stand-in for the
screen code: a blank bitmap. The panel takes it for the image: its preview copy is made from it (:55373-55374), and
«Print now» prints it (:55637).

- **PE2**: photo-a.png (480×320) shown, then moved to huge-image mode (`MenuPerformTeleportToFIM()`): `gdiBitmap` is
  still 480×320, but every pixel read is transparent (`0x00000000`), where before the move the centre was the black
  arrow and the top-left area red. With the panel open, its preview copy is a transparent 450×450 bitmap.
- **PE**: the same; «Print now» sends a page, and the saved page is blank. No message at any point.

An image opened in huge-image mode from disk gets a blank stand-in of at most 300×300 (`LoadBitmapForScreen()`
:78446-78454, read), so it prints the same empty page. «Print all» on selected files is not affected: the batch loads
each file from disk (read, :55725).

**Status: fixed in `87db84b`**, on Marius's answer to decision 2: print from the FreeImage image. In huge-image mode the
panel makes its preview copy from `viewportQPVimage` at 450 pixels, and «Print now» (or «Active only») passes
`viewportQPVimage` to `printImageNow()`, which makes a copy sized to the larger side of the image's box on the page, so
that a rotation loses nothing, and disposes it after the page. Both copies come from `ImageGetResizedRect()` at high
quality, which for a very large image makes the panel slower to open than the viewport's own copies, made at the
viewport's quality (read, not timed).

Runs at `0b0adf3`, before the fix: PE and PE2 as written; PE.2, the panel again with «Flip H»: a blank page too. Runs
with the fixes:

- PE2.2: the preview copy is 450 × 300, its centre black and its top-left area red, like the photo.
- PE.1: «Print now» prints the photo fitted to the page's width, its red block at the top left; PE.2, with «Flip H», at
  the top right.

Not run: an image opened in huge-image mode from disk (its stand-in is smaller, but both copies take their size from
`viewportQPVimage`), an image held by WIC, Windows.

---

## 3. On a new profile the image's position and size are blank

`ReadSettingsPrintPanel()` :55293; `INIaction()` :74095-74130; `PanelPrintImage()` :55386-55390; `printImageNow()`
:105003-105006

The position and size of the image on the page, as percentages of the page, are kept as one string,
`PrintDimensionsXYWH`, read with `RegAction(act, "PrintDimensionsXYWH",, 5)` (:55293), type 5. `INIaction()` reads a
registry setting with `RegRead, %var%` (:74110), which blanks the variable when the value does not exist. The default
comes back through the type checks of types 1 to 4 (:74121-74123); a type 5 setting gets it back only when it reads
«error» (:74127). So on a new profile `PrintDimensionsXYWH` is blank, and so are X, Y, W and H (:55386-55390). The first
preview update writes «|||» back (:55572, saved by the timer of :55583), which reads blank again, so it never mends.

- **PK.0, PK.1**: no value in the registry; the panel opens with X, Y, W and H blank, and `PrintDimensionsXYWH` is «|||».
- **PK.2, PK.3**: «Automatically adapt image to cover page» unticked; the preview shows no image, and «Print now» prints
  a page whose only ink is one pixel at the top left. The width and height come out 0 (`Round(pageW*(""/100))`,
  :105005-105006). No message.
- **PK.4**: the panel opened again: still «|||», still blank.

With «Automatically adapt» ticked, the default, the position and size are not used and the page is right, so the defect
shows only once the box is unticked. It mends one value at a time, as the user moves each slider; a click in the preview
sets X and Y, a Ctrl+click W and H (`UIresponderPrintPreview()` :55332-55344) (read).

The same gap blanks the font name, `TextInAreaFontName`, also type 5 (:55288; PK.1): the font list starts on an empty
entry, and the text falls back to the generic font (`Gdip_TextToGraphics()` `lib/Gdip_All.ahk`:4676-4679, read). Seen
in passing A lists the other settings it reaches.

**Status: fixed in `8dc41c8`**, on Marius's answer to decision 3: both, and an empty value too. `INIaction()` reads a
registry value that is missing or empty as the default, whatever the type (types 1 to 4 already gave it), and
`ReadSettingsPrintPanel()` takes `PrintDimensionsXYWH` only as four whole numbers, else «0|0|50|50», which mends a
stored «|||». This fixes seen in passing A with it.

Runs at `0b0adf3`, before the fix: PK as written; PN, a profile that holds «|||» and an empty font name, as the panel
saves them: «Insert text» read the font blank, the print panel «|||» and blank X, Y, W and H, and both were saved back
so. Runs with the fixes:

- PK.1: a new profile opens on «0|0|50|50» (X 0, Y 0, W 50, H 50) and Arial; PK.2 and PK.3, «Automatically adapt»
  unticked: the page carries the photo at the top left, at half the page's width; PK.4: the same at the next opening.
- PN.1: «Insert text» reads Arial; PN.2: the print panel «0|0|50|50» and Arial; PN.3: both saved back.

Not run on Windows.

---

## 4. Multi-page documents: the last page cannot be printed, and the ranges go wrong

`PanelPrintImage()` :55420; `BtnStartPrintingNow()` :55628-55633; `batchImgPrinting()` :55647-55681, :55702, :55718;
`isInRange()` :104523

`totalFramesIndex` is the last page's index, counted from 0 (2 for a three-page TIFF, PC.1), but the panel takes it for
the number of pages:

- **Two pages get no choice.** «Pages to print» is added only when `totalFramesIndex>1` (:55420), that is from three
  pages. A two-page document prints its current page only (**PC.6**: two.tif, no «Pages to print», one page sent).
- **«All» drops the last page.** It calls `batchImgPrinting(PrintOptions, 1, imgPath, totalFramesIndex)` (:55631), and
  the loop prints pages 1 to that number (:55702), frames 0 to the count minus 2. **PC.3**: three.tif, «All»:
  «Printing 2 pages», frames 0 and 1 sent, the third (blue) page never; then «2 out of 2 selected pages were processed
  for printing.». «All» with «Active only» does the same (**PD.3**).
- **«Given range» cannot reach the last page either**: the end is cut to the same number (:55674-55675). And the count
  shown is end minus start (:55681), one short. **PC.4**: «1-3»: «Printing 1 pages», frames 0 and 1 sent, then the
  progress line «2 / 1 (200.0%)», «Estimated time left: -1h -1m -3s», and «2 out of 1 selected pages were processed for
  printing.».
- **A range that starts past that end prints a page outside it.** The end is cut but the start is not, and `isInRange()`
  takes its two bounds in either order (:104523-104527), so the range turns around. **PC.5**: «5-9» on three pages:
  «Printing -3 pages», page 2 sent, «1 out of -3 selected pages». **PL.2**: «3-3», the last page alone: page 2 sent,
  «Printing -1 pages», «1 out of -1».

PDFs take the same lines as TIFFs (read; the runs used TIFFs). In the pages list, «All» with «Print all» goes through
the pages list's branch (:55632-55633), which passes the list's count, `maxFilesIndex`, and prints every page (PD.2);
«Active only» there goes through the branch above and drops the last page (PD.3), and so does «Print now» with no page
selected (read, :55629).

**Status: fixed in `f618ec4`**, on Marius's answers to decision 4: both ends clamped to the document's pages, a single
page number, whole numbers only. The panel counts `totalFramesIndex + 1` pages and offers «Pages to print» from two
pages; for «Given range», `batchImgPrinting()` takes «3» as page 3 alone (small thing f), refuses anything but whole
numbers with «Incorrect range provided. Please provide a page number, or two numbers separated by one dash (-).», clamps
both ends to the document's pages and counts end minus start plus one. The pages list's own branch, which passes a
count, is unchanged.

Runs at `0b0adf3`, before the fix: PC, PD and PL as written; PR: «2-9» printed page 2 alone, as «1 out of 0»; «3-1»
pages 1 and 2, as «2 out of 1»; « 2 - 3 » page 2, as «1 out of 0»; «1.5-2» page 2, as «0. 500 000 pages»; two.tif
offered no choice. Runs with the fixes:

- PC.3, «All»: pages 1 to 3, «3 out of 3»; PD.3, «All» with «Active only» in the pages list: the three pages; PD.2, the
  pages list's own branch: unchanged.
- PC.4, «1-3»: the three pages, «3 out of 3»; PR.2, «2-9»: pages 2 and 3; PC.5 and PR.3, «5-9»: page 3; PR.4, «0-1»:
  page 1; PR.5, «3-1»: the three pages; PR.7, « 2 - 3 »: pages 2 and 3; PL.2, «3-3»: page 3, «1 out of 1».
- PL.3 and PR.1, «2»: page 2, with no box; PR.6, «1.5-2»: refused with the message above, the panel open again.
- PR.8: two.tif offers «Pages to print», and «All» prints both pages; PC.6 printed two.tif's page 2 through «Given
  range» «5-9», kept from PC.5.

Not run: a PDF (it takes the same lines), Windows.

---

## 5. In the pages list, «Print all» prints the first page once for each page selected

`BtnStartPrintingNow()` :55634-55635; `batchImgPrinting()` :55705-55725

In the pages list every entry is a page of the same file (`FilterFilesListuIndex()` :34213-34226), and the viewer shows
the page of the entry's number (`desiredFrameIndex := currentFileIndex - 1`, :77414). With pages selected and «Pages to
print» on «Current», «Print all» runs `batchImgPrinting(PrintOptions)` (:55634-55635), which loads each selected entry
as a plain file, frame 0 (:55724).

- **PD.1**: three.tif's pages list, pages 2 and 3 selected, the panel opened from the thumbnails, «Print all»: two jobs,
  both the red first page; «2 out of 2 selected files were processed for printing.».

The rest of the code knows the pages list: where it loads a frame, it takes the entry's number minus one when the
filter is `QPV:PAGES:` (for instance :2873, :49627, :59100).

**Status: fixed in `5764c46`**, on Marius's answer to decision 5: in the pages list, «Print all» prints each selected
entry's page, the page the viewer shows for it, and its messages count pages. Small thing k (multi-page files in an
ordinary list) is unchanged.

Runs at `2a81959`, before the fix: PD.1 as written, two red pages. With the fixes: PD.1 printed the green and the blue
page (frames 1 and 2), with «Printing 2 pages» and «2 out of 2 selected pages were processed for printing.»; PD.2 and
PD.3 are unchanged.

Not run: a PDF, Windows.

---

## 6. The text of the «Insert text» panel is printed on the page

`PanelPrintImage()` :55443; `printSettingsObj()` :55525-55532; `PanelInsertTextArea()` :59443;
`updateUIInsertTextPanel()` :59685

The «Text line» tab's box shows `UserTextArea` (:55443), the variable of the «Insert text» panel's text box (:59443),
and each panel writes it: the print panel at every change (:55525-55532), «Insert text» at every change through `Gui,
Submit` (:59685), whether its text is applied or not. The print panel opens on its «General» tab, where nothing shows the
text.

- **PG.1, PG.2**: in «Insert text», the text set to «Hello from Insert text», then «Cancel». The print panel, opened on
  photo-a.png, has the text in its «Text line» box, the preview draws it, and «Print now», pressed without a visit to
  that tab, prints it at the top of the page (the saved page carries 7271 text-coloured pixels).

The other way round holds too (read): text typed in the print panel comes up in «Insert text».

**Status: fixed in `e84149c`**, on Marius's answer to decision 6: the print panel has its own text, `PrintUserText`,
declared `Global` in `PanelPrintImage()` and `printSettingsObj()` (no new super-global). It keeps its text between
openings until QPV closes and is not saved, as the shared one did.

Runs at `2a81959`, before the fix: PG as written (7271 text-coloured pixels). With the fixes (PG, and PG2 with a
positive control): after «Hello from Insert text» was typed in «Insert text» and cancelled, the print panel's box is
empty and the page carries no text-coloured pixel (PG.2, PG2.2); «Hello from the print panel» typed on «Text line» is
printed (PG2.3: 8679 text-coloured pixels), shows again at the next opening (PG2.4), and «Insert text» still holds its
own text (PG2.5).

Not run: Windows.

---

## 7. A print that fails says nothing; a batch counts failed jobs as printed

`printImageNow()` :104968-104996, :105114-105121; `BtnStartPrintingNow()` :55637; `batchImgPrinting()` :55733-55739

`printImageNow()` returns nothing when the page went to the printer, and nothing too when it did not: the print job
refused (`SGDIPrint_BeginDocument()` 0), the image not resized, or not drawn (:105114-105121). Its error codes (-1 to
-3) cover only the bitmaps it could not make. And it never checks that a printer DC was made (:104968).

- **PF.1**: one image, the job refused: the tooltip «Please wait, preparing to print the image», then nothing.
  `BtnStartPrintingNow()` ignores the result (:55637). Nothing is said when the job is sent either (read).
- **PF.2**: three files, every job refused: «3 out of 3 selected files were processed for printing.».
  `batchImgPrinting()` counts a blank result as printed (:55736-55739).
- **PF.3**: no printer (both printer queries answering blank): the panel opens with an empty printer list and «Page
  details: 0.0 x 0.0 in, 0 x 0 mm, 0 DPI»; «Print now» then shows «Unable to create internal bitmap to apply operations
  on image... Error occurred in Gdip_CreateBitmap() invoked by printImageNow(). GDI+ ERROR: Invalid_Parameter»: no
  printer DC, so a page of no size.

**Status: fixed in `bcaa62b`**, on Marius's answers to decision 7: errors only, and no panel without a printer.
`printImageNow()` returns -4 when no printer DC could be made, -6 when the printer refused the job (`StartDoc()` or
`StartPage()`, whose answer is now tested as above 0; the job is aborted) and -5 when the image could not be resized or
drawn on the page; a page sent still returns blank, which the batch counts as printed. «Print now» reports each with
«ERROR: The printer is unreachable», «ERROR: The printer refused the print job» or «ERROR: Unable to prepare the image
for printing», then «The image was not printed.»; the bitmap box of -2 is not doubled. A preview with no printer DC
writes «the printer is unreachable» in the page details. With no printer found, the panel does not open: «ERROR: No
printer was found. Unable to print the image.».

Runs at `2a81959`, before the fix: PF as written. With the fixes: PF.1 and PF2.1, «ERROR: The printer refused the print
job: Brother_HL_L2350DW_series»; PF.2 and PF2.2, «0 out of 3 selected files were processed for printing. For 3 files,
printing failed»; PF.3 and PF2.3, with no printer, the panel refused with its message; PF2.5, a printer added to the
list that cannot be reached: «the printer is unreachable» in the page details, and «ERROR: The printer is unreachable:
QPV kit ghost printer» at «Print now»; PF2.6, a print after them: the page sent. PF2.4, with no default printer, is seen
in passing E.

The kit's stand-in for `SGDIPrint_BeginDocument()` starts no job, so the abort of a job that `StartDoc()` began was
read, not run. Not run: Windows.

---

## 8. «Cancel» at the save question brings the question back

`PanelPrintImage()` :55362-55368; `ToggleThumbsMode()` :4837-4847; `askAboutFileSave()` :66835, :66844

From the thumbnails, the panel asks `ToggleThumbsMode()` to show the focused file, and calls itself again 300 ms later
(:55362-55368). With an edited image left unsaved and another file focused, `ToggleThumbsMode()` first asks «Would you
like to save the current image?» (`askAboutFileSave()` :66844). «Cancel» returns without leaving the thumbnails
(:4840-4846). The panel's call, 300 ms later, asks again, since `askAboutFileSave()` remembers an answer for 300 ms only
(:66835).

- **PH**: an edited image left unsaved (the state an edit leaves, set by the kit), the thumbnails, another file focused,
  the panel asked for: «Cancel», «Cancel», then «Discard»: three questions in 7.9 s. Only «Discard» ended it, and the
  panel then opened on the other file.

So «Cancel» cannot cancel: the user must save or discard the edit to get out. «Save» fails as well: it sets the save
panel to open 350 ms later (:4844) and lets the switch to the image go on, and the panel's own call, armed just after,
comes 300 ms later. Whichever comes first opens, and the other cannot replace it: `msgBoxWrapper()` makes
`CloseWindow()` refuse for a second after any box (`lastLongOperationAbort`), so `createSettingsGUI()` gives up. **PS**
and **PS2** (at `2a81959`, and with the first text of fixes 5 to 10): in 8 runs of 10 the print panel came first, on the
edited image, and the save panel was dropped. The audit had read this case wrong: it had the save panel replace the
print panel. Seen in passing B lists four more functions with the same retry.

**Status: fixed in `4c08d09`**, on Marius's answer to decision 8 and, after PS2, on his answer about «Save»: the panel
calls itself again only if `ToggleThumbsMode()` left the thumbnails and the image shown is still the one focused before
it; after «Save» the edited image is shown instead, so only the save panel opens, and the panel is asked for again after
saving. The same in the three panels of seen in passing B; `MenuPreviewFramesFilterList()` calls itself again only if it
entered the thumbnails. A request that `ToggleThumbsMode()` turns away for another reason (within 190 ms of a thumbnails
toggle, while a shape is drawn, or with a start folder it cannot open) is dropped instead of retried.

Runs at `2a81959`, before the fix: PH as written (three questions in 7976 ms); PS and PS2 as above. With the fixes:
PH2.1, one «Cancel»: one question, the thumbnails stay, no panel; PH2.2, asked again and answered «Discard»: the panel
opens on the focused file; PH: one question, its second answer found no box, and its third was never given; PS and PS2,
«Save» five times: the save panel each time, and no print panel.

Not run: Windows.

---

## 9. Each preview update leaks a printer DC

`printImageNow()` :104968, :105114-105158; `SGDIPrint_EndDocument()` sgdiprint :398-403

The preview makes a printer DC (:104968) to learn the page's size and never deletes it; only a print deletes its DC,
through `SGDIPrint_EndDocument()` (:105120). Each preview update leaks one: each change of a control, and one every 150
to 350 ms while the preview is dragged in. A print that stops before `SGDIPrint_BeginDocument()`, or whose job is
refused, leaks its DC too (read).

- **PA.9**: six printer DCs made in the batch, five still alive after the panel closed; the one deleted was «Print
  now»'s. **Probe D5**: a DC left undeleted stays alive (`GetObjectType` 3), and `DeleteDC` frees it.

A printer DC holds the printer driver's state for that DC; a long session of previews piles them up until QPV exits.

**Status: fixed in `7971a5b`**, on Marius's answer to decision 9: the preview deletes its DC as soon as the page's sizes
are read; a print deletes it on every exit before the job ends, and aborts the job when the printer refused it
(`SGDIPrint_AbortDocument()`). The same commit fixes seen in passing D.

Runs at `2a81959`, before the fix: PA.9 as written (6 made, 5 alive after the panel closed). With the fixes: PA.9, 6
made, none alive; PF2: none alive after a refused print, a batch of three refused jobs, a printer that cannot be reached
and a page sent (11 made).

Not run: Windows.

---

## 10. «Pages to print» opens blank once the panel was used on a single-page image

`printSettingsObj()` :55508-55509; `PanelPrintImage()` :55420-55425

`printSettingsObj()` reads every control with `GuiControlGet`, the two of «Pages to print» too (:55508-55509), and those
exist only for multi-page documents. `GuiControlGet` on a control that does not exist blanks its output variable
(AutoHotkey's `Line::GuiControlGet`; **probe P2**: a «1-5» left blank), and the two are super-globals
(`PrintPDFpagesRange` :391, `PrintPDFpagesGivenEdit` :392).

- **PC.2**: the panel on photo-a.png, a box ticked: both variables blank; then three.tif's panel: «Pages to print» with
  no item chosen and an empty range box. Against **PC.1**, before: «Current» and «1-5».

The preview is updated as the panel opens (PA.1), so every opening on an ordinary image does it. With no item chosen, a
print sends the current page (read).

**Status: fixed in `f98855a`**, on Marius's answer to decision 10: `printSettingsObj()` reads the two controls, and
greys out the range box, only when the panel has the list (`GuiControlGet` of its handle). Marius's `If
!PrintPDFpagesRange` of `6ec8b4a` stays.

Runs at `2a81959`, before the fix: PC.2, both variables blank after the photo's panel, and three.tif's panel on
«Current» (`6ec8b4a`) with an empty range box. With the fixes: PC.2, the two keep «1» and «1-5», and three.tif's panel
opens on «Current» and «1-5».

Not run: Windows.

---

## 11. A batch keeps a processor core busy while it waits between jobs

`batchImgPrinting()` :55686-55752; `determineTerminateOperation()` :36167-36177

The batch spaces its jobs (3.5 s apart for the first ten, then 1.5, 1 and 0.5 s, :55695-55697) in a loop with no
`Sleep`, around `determineTerminateOperation()`, which returns at once.

- **PL.1**: three files: 17,690 ms of processor time in 17,788 ms. Five seconds idle just before: 110 ms.

A batch of twenty files keeps a core busy for about 50 seconds.

**Status: changed by Marius in `756e8a7`**: the spacing is set once, from the number of jobs the batch will send, where
it followed the count of jobs sent so far, and a job that fails lets the next one start at once. The loop still has no
`Sleep`, so the wait keeps a core busy.

Runs at `594a2a8` (batch PW of the fourth kit): PW.4, three files: 17,590 ms of processor time in 17,668 ms, against
50 ms in five idle seconds before, as PL.1. PW.5, three files, every job refused: no wait between them, 6.7 s in all,
the time taken to draw the three pages.

---

## 12. Landscape is forgotten at the next start

`ReadSettingsPrintPanel()` :55301; `INIsettingsValueChecker()` :74134-74136

The orientation is read as `RegAction(act, "PrintPaperOrient",, 1)` (:55301), type 1, a setting of 0 or 1; landscape is
2. `INIsettingsValueChecker()` refuses 2 and keeps the value in memory instead: in the same session that is the
landscape just saved, after a restart the script's default, portrait.

- **PB.1**: «Landscape» chosen: the registry holds 2. **PB.2**, a new start: the panel shows «Portrait», and its first
  preview update writes 1 back.

---

## 13. «Flip V» and «Flip H» are never remembered

`PanelPrintImage()` :55356-55357, :55432-55433; `printSettingsObj()` :55514-55515; `ReadSettingsPrintPanel()`
:55295-55296

`PrintDoFlipuH` and `PrintDoFlipuV` are declared `Global` inside `PanelPrintImage()` only (:55356), not in the script's
Global block. `printSettingsObj()` reads the two boxes into variables of its own (:55514-55515), which the preview and
the print use, while `WriteSettingsPrintPanel()` saves the globals, unchanged since the panel opened.

- **PA.2**: «Flip V» ticked: the preview flips; the registry keeps 0. **PA.3**: «Print now» prints it flipped.
  **PA.4**: the panel opened again: «Flip V» unticked.

**Status: fixed by Marius in `756e8a7`**: `PrintDoFlipuH` and `PrintDoFlipuV` are in the script's Global block.

Runs at `594a2a8` (batch PW): PW.1, both flips ticked, «Print now»: the page printed flipped both ways, and the registry
holds 1 for both; PW.2, the panel opened again: both ticked; PW.3, «Flip H» unticked, then «Cancel»: the registry holds
0 for it, and the panel opens with it unticked.

---

## 14. The preview stretches the page to its box

`printImageNow()` :105124-105140; `Gdip_SetPbitmapCtrl()` `lib/Gdip_All.ahk`:345-366

`Gdip_SetPbitmapCtrl()` fits the page into the 186×263 box without keeping its proportions (`KeepRatio=0`). The page,
with the margins drawn around it, is 516×670 in portrait (proportion 0.770, against the box's 0.707) and 512×396 in
landscape (1.293).

- **PA.5**: «Landscape»: the landscape page is squeezed into the portrait box, and the image on it looks about 1.8 times
  taller than it is.

Clicks in the preview follow the stretched picture (`UIresponderPrintPreview()` :55330-55331), so the position set
matches what was clicked, but the shapes are wrong, and the margins drawn around the page shift a click by about 2 % of
the page (read).

**Status: fixed in `de444f8`**, on Marius's answers to decision 14: the preview draws a bitmap of the box's own size,
the paper fitted and centred on a mid grey (808080), the printed page inside its margins, which stay white like the
paper. `printImageNow()` hands the printable area's place in the box to `UIresponderPrintPreview()`, which keeps it in
a `Static` and maps clicks to it: 0 to 100 % span the printable area, and a click on the margins or the grey clamps to
its edge. Before the first preview, or if the box's size changed since, clicks map to the whole box, as before.

Runs at `594a2a8`, before the fix (batches PP and PX of the fourth kit, PX with «Large UI fonts», the box captured with
`WM_PRINT`; a 480×320 photo, proportion 1.50): fitted to the page, the photo showed at 1.377 in portrait and 0.818 in
landscape (PX: 1.382 and 0.820); a click on the box's top-left corner put the image's corner 3 to 7 px in, and a click
at a quarter of the box 2 to 5 px off. With the fix: 1.49 to 1.51 in both orientations at both sizes; the image's corner
lands 0 to 2 px from the pixel clicked (1 % of the printable width is about 2 px), and a click on the grey puts it at
the printable area's corner. Batch PT4, 15 preview updates in each orientation: the drawing step (from the preview
branch's start to the page details, the box's bitmap included) takes 7.1 and 5.0 ms (portrait, landscape; medians)
instead of 16.4 and 12.4 ms; the whole update 42 and 36 ms instead of 49 and 50 ms. Batch PY, Ctrl+click at three
quarters of the box after a click at a quarter: W and H become 52 and 96 % in landscape, 51 and 76 % in portrait, of the
printable area, and the photo's right edge lands 0 to 1 px from the pixel clicked. Batches PE (huge-image mode) and PI
(a preview after the panel closed) ran at `594a2a8` and on `9b37c52`'s text: their logs differ only in the size of the
bitmap put in the box.

Not run: Windows.

---

## 15. A colour picked does not update the preview

`InvokeStandardDialogColorPicker()` :60571-60589; `StartPickingColor()` :50555-50564

The colour button and the pipette update only the panels they know (:60571-60589, :50555-50564), and the print panel is
not one of them.

- **PA.6**: «Text colour» set to FF0000 through the button (the dialog stubbed): stored and saved, no preview update.

The preview catches up at the next change of another control. The pipette was not run (read).

**Status: fixed in `9b37c52`**, on Marius's answer to decision 15: the refresh chains of
`InvokeStandardDialogColorPicker()` and `StartPickingColor()` end with a branch for the print panel
(`AnyWindowOpen=57`), which calls `updateUIprintPreview()`. A colour pasted with Alt+click and the right-click pipette
reach the same branches (read).

Runs at `594a2a8`, before the fix (batch PQ of the fourth kit; a text of size 400 on the page; the colour dialog answers
00FFFF; for the pipette the kit counts the main window as active, `PixelGetColor` answers FF00FF, and the loop ends
after 0.7 s, as at a click): the button and the pipette store and save the colour, with no preview update; the previews
hold no text pixels of the new colour until the opacity changes (then 393 magenta). With the fix: one update after
each, with 387 cyan and 387 magenta text pixels; the panel is shown again after the pipette.

Not run: Windows; a pick from the real screen.

---

## 16. A focused file that cannot be shown stops the panel

`PanelPrintImage()` :55362-55377

From the thumbnails the panel needs the focused file shown before it opens (:55373-55377), also when files are selected
and the batch would load them itself.

- **PL.5**: a-photo.png and b-photo.png selected, the focus on a broken file: «ERROR: Unable to display the image», then
  «ERROR: Unable to load or prepare the image. Unable to print the image.»; no panel, and the user is left in the image
  view, the selection kept.

---

## Small things

✅ marks a fixed one.

a. ✅ **The default printer is listed twice** (run PA.1): `SGDIPrint_GetDefaultPrinter() "||" SGDIPrint_EnumPrinters("|")`
   (:55406) puts the default first, chosen, and again among all the printers: «Brother_HL_L2350DW_series» twice, the
   machine's only printer. Fixed in `68f9834` with seen in passing E, on Marius's answer: the list holds each printer
   once, the default chosen, else the first printer (PA.1 with the fix: «Brother_HL_L2350DW_series» once). Run PV, with
   the kit's printer queries answering three names: the default, second of the three, comes first, chosen, and each name
   once; with no default the first is chosen; a default missing from the three comes first, chosen, before them.

b. **«Set as default» says nothing** (run PA.8, the Windows call stubbed) and the list keeps the old default at its top
   (read: the list is not built again). The button changes the default printer of Windows, for every program, with no
   question (:55493, read).

c. **«Dark mode UI» and «Large UI fonts» reset the copies and the flips**: the panel's right-click menu builds the panel
   again (`ToggleLargeUIfonts()` :75181, `ToggleDarkModus()` :75239), and the copies go back to 1 and the flips untick
   (run PJ: copies 3 and «Flip H» before, 1 and unticked after). The copies are never kept between openings either:
   `PrintCopies` is not among the settings saved (:55283-55302, read).

d. **A preview update still waiting when the panel closes runs after it** (run PI.1): two boxes ticked 100 ms apart, the
   panel closed at once; 500 ms later `printImageNow()` ran with no settings (`PrintOptions` blank) and drew a 496×1
   page for a box that no longer exists. The timer set at :55595 is not stopped at closing. Harmless today: with no
   printer named, nothing can print.

e. **The panel raises the shared text opacity to 10 and saves it** (run PL.4: 5 in the registry before, 10 after):
   `PanelPrintImage()` clamps it to 10-255 (:55391); the «Insert text» panel and the thumbnails sheet panel, which share
   it, allow 3 (:59375, :55264).

f. ✅ **One page alone must be written as a range**: «3» is refused with «Incorrect range provided. Please provide two
   numbers separated by one dash (-).», and the panel opens again (run PL.3). «2-2» is counted as 0 pages (read, :55681;
   finding 4 for «3-3»). Fixed in `f618ec4` with finding 4: «2» prints page 2 alone, with no box (PL.3, PR.1), and «2-2»
   counts one page.

g. **«Automatically adapt image to cover page» fits the image to the page; it does not cover it** (run PA.3: the 3:2
   photo fills the page's width, with blank paper above and below).

h. **The «{fname}» hint shows only when several files are selected** (:55460-55461), but a single print replaces
   «{fname}» too (:105099) (read).

i. ✅ **«More options» on an empty DEVMODE gives the printer's dialog a structure of zeros** (read, sgdiprint :170-177):
   after a change of printer, before any preview update. And its read-back, `updateUIprintPreview("extern")`, is lost
   when the 350 ms throttle catches it: the timer the throttle sets calls the function without «extern» (:55593-55596,
   read), and the next update writes the panel's old orientation, copies and colour over the dialog's. Fixed in
   `07a3214`, on Marius's answer to decision 1: `SGDIPrint_OpenPrintingOptions()` fills an empty DEVMODE from the driver
   (`DocumentProperties()`, `DM_OUT_BUFFER`) before the dialog, and `BtnOpenPrinterOptions()` reads the three values
   back itself, before the preview update. Its test is `If (!printerDevModeOptions)`: `If (printerDevModeOptions)` is
   false even for a filled DEVMODE (**probe P6**). Runs at `0b0adf3`: PM.6, the dialog got a DEVMODE of zeros
   (`dmSize=0`, no printer name); PM.5, «More options» pressed within 350 ms of a preview, the dialog's landscape was
   lost. With the fixes: PM.6, the driver's DEVMODE (`dmSize=220`, the printer's name, Letter); PM.5, the landscape
   stays in the panel and the DEVMODE.

j. **A failed resize after a rotation disposes the rotated bitmap twice** (read): `trGdip_DisposeImage(imgToPrint, 1)`
   (:105038) does not clear `imgToPrint`, which the effects, the flips and the drawing then use (:105046-105073), and
   :105157 disposes it again. It takes a resize that fails, for want of memory for instance.

k. **«Print all» prints only the first page of each multi-page document selected**, whatever «Pages to print» says
   (read: frame 0, :55724).

l. **The text size is counted in printer dots** (read): the text is drawn on the page bitmap in pixels (:105102), so the
   same size prints twice as large at 300 DPI as at 600 DPI. The preview follows it (:105075), but another printer or
   resolution changes the size printed.

## Seen in passing

✅ marks a fixed one.

- ✅ **A. `INIaction()` blanks other registry settings too** (read): the gap of finding 3 reaches every setting read from
  the registry with type 5 or with no type: `mainWinPos` and `mainWinSize` (:39952-39953), `TextInAreaFontName` in the
  thumbnails sheet panel (:55265) and the «Insert text» panel (:59373), and `userOCRlanguage` (:58835, no type). It also
  reaches the wallpaper panel's `userMonitorImgPos` and `monitorBgrColor` (`PanelSetWallpaper()` :46608-46609, no type),
  which read blank on a new profile. Fixed in `8dc41c8` with finding 3: such a value now reads as the script's default.
  In effect that changes three settings: the font name (run, PN.1), `PrintDimensionsXYWH` (finding 3) and
  `monitorBgrColor`, which gets the dark window colour (read). The others have no default of their own and read as
  before (read): `mainWinPos` and `mainWinSize` start at 0, which the start-up code takes for none, `userOCRlanguage` is
  blank, and `userMonitorImgPos` has no value at all, so on a new profile the wallpaper panel's «Adapt to desktop mode»
  list still opens with nothing chosen.

- ✅ **B. The thumbnails' retry of finding 8 in four more functions** (run for the first three, read for the fourth):
  `PanelAutoColors()` (:62126), `PanelAdjustColorsSimpleWindow()` (:93488) and `PanelImgAutoCrop()` (:101943) call
  themselves again after 150 ms, `MenuPreviewFramesFilterList()` (:99705) after 300 ms, whether or not
  `ToggleThumbsMode()` left the thumbnails. Run PT at `2a81959`: the three panels, from the thumbnails with an unsaved
  edit and another file focused, asked three times in about 7 s each, ended only by «Discard». With «Save» (PT3, at
  `2a81959`), `PanelAutoColors()` and `PanelImgAutoCrop()` opened their own panel and dropped the save panel, as in
  finding 8; `PanelAdjustColorsSimpleWindow()` opened its own as well, and the save panel replaced it 2.4 s after the
  call, that panel having taken long enough to open for the second in which `CloseWindow()` refuses to pass. Fixed in
  `4c08d09` with finding 8, by the same rule: with the fix, one «Cancel» gives one question and the thumbnails stay, and
  asked again and answered «Discard», the panel opens (PT2); «Save» opens the save panel alone, for each of the three
  (PT3). `MenuPreviewFramesFilterList()` enters the thumbnails, where no save question comes, and calls itself again
  only if it entered them; its usual route ran in PD.0.

- ✅ **C. `totalFramesIndex>1` elsewhere** (read; each place run on 2026-12-08): eleven more tests read the last page's
  index as a count, as finding 4's did, so a two-page document or a two-frame animation is left out: the swipe between
  frames (`winSwipeAction()` :5694), the restart of a GIF's playback (`restartGIFplayback()` :12432), «Skip to frame or
  page number» in the «Jump to index» panel (`PanelJump2index()` :60947, :60949), the multi-page items of three menus
  (`MenuOpenLastImg()` :66935, `InvokeMenuBarImage()` :69904, `BuildMainMenu()` :72724), the viewport's help map
  (`drawViewportHelpMap()` :91536, :91561, :91566) and `drawLiveViewportSection()` (:101670). Not checked one by one:
  some may mean three frames or more on purpose.

  Runs at `e71dc24` (batches CF, CJ and CG, each two-page or two-frame case beside a three-page or three-frame one): all
  eleven held, and none of the routes treats two pages apart on purpose, since Ctrl+Up/Down page from two (`>0`, CF.1):
  - The frame swipe and its zones: on two.tif a swipe in the lower 30% of the viewport opened the next file, where on
    three.tif it turns the page (CF.2c, CF.2a); the touch help map and the swipe's overlay drew no frame zones (CF.3).
  - «Jump to index», three files listed: two.tif's box had no «F: Skip to frame or page number» row and «f2» did nothing
    (CJ.3b; three.tif turned to page 2, CJ.3a). Two files listed: the prompt for a page number alone (:60949) left two.tif
    out (CJ.2, CJ.4b), and was wrong for three.tif (CJ.1, CJ.4a): «Total frames / pages: 2.» for three pages (:60952),
    «2» pre-filled on page 3, and the answer taken as a file number, so the pre-filled «2» opened the second file and «1»
    did nothing. Its test, `msgResult.list=1 && simplex=1` (:60986), reads a list this prompt does not have.
  - Animations: two.gif never played (CG.2): not on load, not from X (`restartGIFplayback()` returned 0), not after
    `MenuOpenLastImg()`, and neither the main menu nor the Image menu offered «Play animation»; three.gif did all of it
    (CG.1). Three places C does not name share the gate: the start on load in `QPV_ShowImgonGui()` (:85296,
    `CountGIFframes>1`, which holds `totalFramesIndex`, :78948), the info box's «Animation speed» line (:77889) and the
    slideshow's test in `autoChangeDesiredFrame()` (:12551, `totalFramesIndex<2`).
  - One more place: Up/Down at the edge of a PDF or TIFF page turns it (`PanIMGonScreen()` :25784); six Down presses
    turned three.tif to page 2 and left two.tif on page 1 (CF.4).
  - Seen with them: the frame tooltip (:12577), the window title (:77630) and the info box (:77656-77657) showed the
    frame's index over the last index, «Image frame: 1 / 2» and «[1/2]» on page 2 of three (CF.1).

  Fixed on Marius's answers to decision 18: `5fab20f`, the swipe, the two maps, Up/Down and the box's «F» row from two
  pages; `2e5a9e6`, the two-file prompt from two pages, with the page count, the current page's number pre-filled and the
  answer taken as a page; `de4afaa`, every playback gate from two frames (`CountGIFframes>0`, `totalFramesIndex>0`, the
  slideshow's `totalFramesIndex<1`); `4718618`, the tooltip, the title and the info box show the page number over the
  page count. The info box's count from huge-image mode stays as it was (seen in passing H). Runs with the fixes: two.tif
  turns to page 2 by the swipe (CF.2c), by Down (CF.4b) and by «f2» (CJ.3b), and its maps show the frame zones (CF.3);
  the two-file prompt reads «Total frames / pages: 3.» with «3» pre-filled on page 3, and «1» turns to page 1 (CJ.1,
  CJ.4a); two.tif gets it, pre-filled «1», and «2» turns to page 2 (CJ.4b); two.gif plays on load, from both menus'
  item, from X and after `MenuOpenLastImg()` (CG.2); the tooltip reads «Image frame: 2 / 3» and the title «[2/3]» on
  page 2 of three (CF.1). The three-page and three-frame cases behave as before. Read, not run: the slideshow's test,
  the info box's line, a PDF, a real touch screen.

  Two follow-ups, found by a review of these fixes and fixed on Marius's answers to decision 19. With «record seen
  images» on, a playing animation is recorded when its third frame shows (:85534), so after `de4afaa` a two-frame GIF
  was never recorded, where at `e71dc24` it was recorded as a still (CS, with `mustRecordSeenImgs=1`); `780769a` records
  it at its last frame when it has two, `Min(2, totalFramesIndex)`, and with it the GIF is recorded at its second frame.
  In huge-image mode `totalFramesIndex` held the page count (seen in passing H), so there `4718618`'s displays read
  «[1/4]» on page 1 of three (CH); with `d7dede5` they read «[1/3]», then «2 / 3» and «3 / 3».

- ✅ **D. `printSettingsObj()` never closed its printer handle** (run): it called `DllCall("ClosePrinter")` without
  «Winspool.drv\», which AutoHotkey looks up only in user32, kernel32, comctl32 and gdi32: the bug `194e287` fixed in
  `lib/sgdiprint.ahk`. Every run at `2a81959` logged ErrorLevel -4 after it, each time the panel built its DEVMODE: the
  first preview after a change of printer, and every preview while no printer could be opened. Fixed in `7971a5b` with
  finding 9: ErrorLevel 0.

- ✅ **E. With no default printer, the panel chose an empty printer** (run PF2.4): with printers installed but no default
  printer, the list was «» + «||» + the printers, so it began with an empty item, chosen. The preview had no printer to
  ask, and with finding 7's fix «Print now» said «The printer is unreachable» with no name. Fixed in `68f9834` with
  small thing a: the first printer is chosen (PF2.4 with the fix: «Brother_HL_L2350DW_series», the page sent).

- **F. `PrintPosX` is two variables in one** (run PR, read for the cause): the print panel's X slider writes the
  super-global `PrintPosX`, which the viewport also uses, as a one-shot hint of how to place the image:
  `ToggleImageSizingMode()`, `ToggleIMGalign()`, `HugeImagesCropResizeRotate()`, `ResizeIMGviewportSelection()` and
  `CropImageInViewPortToSelection()` set it to «X», `toggleFreeIMGpanning()` and `ResizeImageGDIwin()` to «C», and
  `PanIMGonScreen()` to a direction; `ResizeImageGDIwin()` and `calcIMGcoordsInVP()` read it, and `calcIMGcoordsInVP()`
  blanks it at its end, each time the viewport places the image. In PR the preview's X reads blank from the panel's
  second opening on, after a print redrew the viewport, at `2a81959` and with the fixes alike. With «Automatically
  adapt» unticked the image would then be placed at the left edge, and a saved «|0|50|50» reads back as the default, so
  Y, W and H would be lost too (read). The panel's numbers never match the viewport's letters, so the viewport is not
  misled (read). `PrintPosY`, `PrintPosW` and `PrintPosH` are written by the print panel alone; `ResizeImageGDIwin()`
  also tests `PrintPosY="D"`, which a number never matches (read).

- **G. A pipette pick within 350 ms leaves the panel collapsed** (run PG3, with the kit's stand-in; read for the cause):
  `StartPickingColor()` collapses the panel with `toggleImgEditPanelWindow("forced")` and calls it again after the pick
  to show it, but `toggleImgEditPanelWindow()` ignores calls less than 350 ms apart. PG3.1, on `9b37c52`'s text, the
  pick ended right after the first pixel read: the colour FF00FF is taken, and the print panel stays collapsed
  (`panelWinCollapsed=1`), its widget shown, 2 s later still; PG3.2, a pick of 0.7 s: the panel comes back. A real pick
  that quick is rare; it holds for every panel with a pipette (read).

- ✅ **H. Frame counts that are an index, or either** (run): the warnings that
  an edit or a save keeps only the current frame print `currIMGdetails.Frames`, the last frame's index, as the number of
  frames, and leave two-page images out (`currIMGdetails.Frames>1`): `alertReduceColorDepth()` :17399,
  `alertReduceSaveColorDepth()` :17432, `warnHugeImageNotFIM()` :21107 and `saveHugeVPimageFile()` :61041, so a
  three-page TIFF «has 2 frames or pages». In huge-image mode the field, and `totalFramesIndex` with it (:78475), come
  from `viewportQPVimage.Frames`. `LoadFimFile()` handed that object FreeImage's page count (:104332), which
  `lib/Class_screenQPVimage.ahk` kept (:182), while qpvmain.dll's WIC path hands the last page's index (:285). Run CH at
  `e71dc24`, a three-page TIFF 200,100 px wide opened with FreeImage: `totalFramesIndex` 3, and the third Ctrl+Up stayed
  on page 3 instead of wrapping; a two-page one, 2. That half is fixed in `d7dede5`, on Marius's answer to decision 19:
  `LoadFimFile()` hands over the last page's index, the object keeps any index above 0 (it kept only those above 1,
  which would have dropped a two-page image's second page), and the four places that hand over a single edited frame
  pass 0 instead of 1 (:20924, :21172, :21262, :22599). With it, CH: `totalFramesIndex` 2 and 1, «[1/3]», «2 / 3»,
  «3 / 3», the third Ctrl+Up wraps to page 1; a photo moved into huge-image mode has no frames, as before (CH.5). The
  undo, colour-depth and crop/resize/rotate edits of a huge image were read, not run. The object's own FreeImage loader
  still stores the count (:158), but no caller reaches it: every `LoadImage()` call passes `externMode=1`.

  The warnings, run on 2026-12-08 (batch CW: three.tif and two.tif, then wide3.tif and wide2.tif in huge-image mode):
  at `2655cf8` all four read «has 2 frames or pages» for three pages and stayed silent for two, so an edit or a save
  dropped the second page without a word; the two-page huge-image save wrote its file. At `e71dc24` the two huge-image
  ones read «has 3» and «has 2», since there the field held the page count until `d7dede5`, which made them wrong too.
  Fixed in `44538a8`, on Marius's answer to decision 20: all four warn from two pages and give the page count. With it,
  every warning reads «has 3 frames or pages» and «has 2 frames or pages», and the two-page huge-image save stops at its
  question. The edit warning ran through `mergeViewPortEffectsImgEditing()`; the other three were called directly.

---

## Checked and found correct

- **«Flip V» flips upside down and «Flip H» left to right** (run PA.3: the saved page has the photo's red block at the
  bottom left): the variable names are crossed twice, in the boxes (:55432-55433) and in `printSettingsObj()`
  (:55568-55569), which cancel out.
- **The preview is drawn when the panel opens** (run PA.1: one preview within 1.5 s, before any control was touched).
  With «Automatically adapt» ticked, X, Y, W, H and «Stretch to given dimensions» are greyed out from the start, and
  come back once it is unticked (PA.1, PK.2).
- **The range box** is greyed out unless «Given range» is chosen (run PC.1).
- **The copies box starts at 1** (run PA.1): its UpDown, given a blank text, starts at its minimum.
- **«All» in the pages list** prints every page (run PD.2).
- **A page sent**: the image fitted to the printable area and centred (PA.3), the text drawn over it (PG.2), the printer
  DC deleted after the job (PA.3) (run).
- **«Print now» saves the settings** before the panel closes (:55622, read).
- **A text colour with an opacity of 10 to 15**, one hex digit before the colour (:105100), is read right by
  `Gdip_TextToGraphics()` (read).

---

## Decisions to make before fixing

1. Finding 1: pass the DEVMODE by reference (`ByRef printDevMode` in `SGDIPrint_GetHDCfromPrinterName()`, a change in
   `lib/sgdiprint.ahk`), or have `printImageNow()` give its address? Should the panel keep the dialog's DEVMODE for each
   printer, also from one opening to the next? Should «More options» start from the driver's settings when the panel has
   none yet (small thing i)? **Answered** in `b0d70cf` and `07a3214`: ByRef; the DEVMODE kept as before; and yes, from
   the driver's settings, with the dialog's read-back moved out of the throttle (small thing i, both halves).
2. Finding 2: in huge-image mode, refuse with a message, or print from the FreeImage image (a page-sized copy made
   through FreeImage)? **Answered** in `87db84b`: print from the FreeImage image.
3. Finding 3: mend `INIaction()` for every registry setting of type 5 and with no type (seen in passing A), or only
   check `PrintDimensionsXYWH` in `ReadSettingsPrintPanel()` (four numbers, else «0|0|50|50»)? A stored «|||» would then
   read as the default. **Answered** in `8dc41c8`: both, and `INIaction()` reads an empty registry value as the default
   too.
4. Finding 4: count the pages as `totalFramesIndex + 1`, and offer «Pages to print» from two pages. For «Given range»:
   accept a single number (small thing f); refuse, with a message, a range outside the document instead of turning it
   around; count end minus start plus one. **Answered** in `f618ec4`: as written, except that a range past the document
   is clamped at both ends, not refused; whole page numbers only.
5. Finding 5: in the pages list, print the selected pages, each entry's page as the viewer shows it? **Answered** in
   `5764c46`: yes, and the messages say «pages».
6. Finding 6: give the print panel its own text variable (kept or not between openings), keep it shared but show it on
   the «General» tab, or start the print panel with an empty text? **Answered** in `e84149c`: its own text, kept between
   openings until QPV closes, not saved.
7. Finding 7: should `printImageNow()` say whether the page was sent, so that «Print now» can report a failure and the
   batch can count right? Anything after a single print that worked? With no printer: refuse to open with a message, or
   open with a warning line? **Answered** in `bcaa62b`: yes, errors only, nothing after a print that worked; with no
   printer the panel refuses to open, with a message.
8. Finding 8: after `ToggleThumbsMode()`, call again only if the thumbnails were left? The same for the four functions
   of seen in passing B? **Answered** in `4c08d09`: yes, in the four functions too; and, after runs PS and PS2, only if
   the image shown is still the one focused, so that «Save» opens the save panel alone.
9. Finding 9: delete the preview's DC once its sizes are read, or keep one DC for each printer and DEVMODE? **Answered**
   in `7971a5b`: delete it once the sizes are read, and on every exit of a print; with seen in passing D.
10. Finding 10: read the two «Pages to print» controls only when they exist? **Answered** in `f98855a`: yes, by the
    list's handle.
11. Finding 11: a `Sleep` in the batch's wait, keeping the spacing of 3.5, 1.5, 1 and 0.5 s? **Changed** by Marius in
    `756e8a7`: the spacing from the batch's size, no wait after a failed job; no `Sleep`.
12. Finding 12: read the orientation as a range of 1 to 2 (type 2)?
13. Finding 13: declare the two flips `Global` in `printSettingsObj()` too, or add them to the script's Global block
    (two new super-globals)? **Answered** by Marius in `756e8a7`: the script's Global block.
14. Finding 14: keep the page's proportions in the box, and map clicks to the page inside it, margins left out?
    **Answered** in `de444f8`: yes; the paper centred on a mid grey (808080), the margins white, and the printable
    area's place kept in a `Static` of `UIresponderPrintPreview()`.
15. Finding 15: add the print panel to the refresh branches of the colour button and the pipette? **Answered** in
    `9b37c52`: yes, both.
16. Finding 16: from the thumbnails with files selected, open the panel on the first selected file that loads, or
    without leaving the thumbnails?
17. Small things: which to fix, and for g, which label (for instance «Automatically fit image to page»)?
18. Seen in passing C: start its two-page routes, and Up/Down at a page's edge, from two pages? Repair, drop or keep
    the two-file prompt of «Jump to index»? Play two-frame animations, every gate lowered together, or keep three
    frames as the minimum? The frame numbers shown from 0 over the last index: fix them now, or only record them?
    **Answered** in `5fab20f`, `2e5a9e6`, `de4afaa` and `4718618`: all six routes from two pages; the prompt repaired;
    two-frame animations play; the frame numbers fixed now, as the page number over the page count.
19. After decision 18's fixes: at which frame should a playing animation be recorded as seen, now that two-frame ones
    play? In huge-image mode, record the page count in H, or fix it at its root? **Answered** in `780769a` and
    `d7dede5`: at its third frame, or at its last when it has two; the root fixed now.
20. Seen in passing H's warnings: warn from two pages and give the page count, in all four, or only in the two
    huge-image ones that `d7dede5` broke? **Answered** in `44538a8`: all four.

---

## How this was checked

Kit: `.claude/scratch/print-panel-2026-12-07/` (README.txt; `.claude/scratch/` is not in git). The real application
under headless Wine (the private Wine of the FreeImage fork), on the stock AutoHotkey 1.1.37.02; the source is
`quick-picto-viewer.ahk` at `4cf1e35` (sha256 `01c9ad7e5cfa56e1…`), with `lib/` at the same commit. Another session was
running a kit in the shared Wine prefix, so the runs used a private copy of it; `QPV_PREFIX=<prefix>` picks one, and the
kit's scripts default to the shared one.

- `run.sh <tag> <test function> [source]` copies the source into `app/`, links the repository's DLLs, programs and
  resources, restores the INIs from `ini-snap/` (custom keys off), makes the test images (`mkimages.py`), deletes the
  registry key `PanelOptions` (kept with `QPV_KEEPREG=1`), applies `patch-pr.py`, runs one batch, and writes
  `results/<tag>.txt` and the saved pages in `results/<tag>-pages/`. The tags H-… are the runs at `4cf1e35`.
- `patch-pr.py`: log lines for the OSD messages, the tooltips, the journal's errors, each call of `printImageNow()` with
  its settings, the files and frames a batch loads, and each printer DC made with the DEVMODE it used; the colour
  dialog answers FF0000. In the scratch `lib/sgdiprint.ahk`: `SGDIPrint_BeginDocument()` starts no job and answers 1,
  or 0 where a run says the job was refused; the page is saved as a PNG at a fifth of its size instead of being drawn on
  the printer; `SGDIPrint_EndDocument()` deletes the DC; «Set as default», the printer's properties and the print
  dialog only log; `SGDIPrint_OpenPrintingOptions()` shows no dialog and sets the panel's DEVMODE to A5 and landscape,
  as the dialog would. The script stops if any call that could start a job, open a printer dialog or change the default
  printer is left in the scratch application.
- `check-pages.py`: for each saved page, the area inked, the main colour and the white bars of a TIFF page (pages 1, 2
  and 3 are red, green and blue, with one, two and three white bars), where the photo's red and blue blocks lie (a flip
  moves them), and the count of text-coloured pixels.
- `probe1.ahk`, `probe2.ahk` (`runbare.sh`), bare scripts. P1: a buffer filled through `DllCall`, passed by value and
  ByRef; P2: `GuiControlGet` on a control that does not exist; P3: `Round("")`; P4: the printers Wine lists. D1 to D5:
  the printer's default page; a DEVMODE set to A5; that DEVMODE passed as `printImageNow()` passes it, and straight to
  `CreateDC()`; whether a DC left undeleted stays alive. These call only `DocumentProperties()`, `CreateDC()`,
  `GetDeviceCaps()` and `DeleteDC()`: no job.
- The test images: three 480×320 photos, each with a red block at the top left, a blue block at the bottom right and a
  black arrow; TIFFs of two and three pages; a folder with a broken PNG.

The batches, in `tests-pr.ahk`:

- **PA**: the panel on a photo: its controls; «Flip V»; «Print now»; the panel again; «Landscape»; the colour button;
  «More options»; «Set as default»; the printer DCs left alive.
- **PB**: «Landscape» chosen (PB1), then a new start with the registry kept (PB2).
- **PC**: three.tif's panel; the panel on a photo with a box ticked, then three.tif's again; «All»; «Given range» 1-3
  and 5-9; two.tif.
- **PD**: three.tif's pages list, pages 2 and 3 selected, the panel from the thumbnails: «Current» with «Print all»;
  «All» with «Print all»; «All» with «Active only».
- **PE**, **PE2**: a photo moved to huge-image mode (`MenuPerformTeleportToFIM()`): the panel and «Print now»; the
  bitmaps' sizes and pixels.
- **PF**: a single print and a batch of three with every job refused; no printer (both printer queries blank).
- **PG**: «Insert text» with a text, then «Cancel»; the print panel and «Print now».
- **PH**: an edited image left unsaved, the thumbnails, another file focused, the panel; the answers «Cancel», «Cancel»
  and «Discard».
- **PI**: two boxes ticked 100 ms apart, the panel closed at once.
- **PJ**: copies 3 and «Flip H», then «Large UI fonts».
- **PK**: a new profile: the panel, «Automatically adapt» unticked, «Print now», the panel again.
- **PL**: the processor time of a batch of three against five idle seconds; «3-3» and «2» on three.tif; the shared
  opacity; the thumbnails with two files selected and a broken one focused.

What the kit stood in for: buttons and boxes got a `WM_COMMAND` posted to the panel (BN_CLICKED, after BM_SETCHECK for a
box); lists were set with `GuiControl, Choose` and their g-label; edit boxes with `GuiControl` and an EN_CHANGE; the tab
with `GuiControl, Choose` on the tab control. The routes in, the pages list, huge-image mode, the two toggles and «Insert
text» were reached by calling their functions. QPV's own question boxes were answered through `MsgBox2Result`,
AutoHotkey's boxes by pressing their first button. The edited image of PH is the state an edit leaves (an image in
memory, five undo levels, `currentImgModified=1`), set by the kit, as earlier kits do.

Kit of findings 1 to 4: `.claude/scratch/print-fixes-1-4-2026-12-07/` (README.txt), a copy of the audit kit. Its
`run.sh` also takes the lib folder (`QPV_LIB`) and the app folder (`QPV_APP`). Its `patch-pr.py` finds the `CreateDC()`
line by a pattern, so that it patches the text before and after the fix of finding 1, and logs the paper, orientation,
copies and colour of the DEVMODE each DC is made from; it replaces only the dialog's call in
`SGDIPrint_OpenPrintingOptions()` (`AdvancedDocumentProperties()`) by a stand-in that logs the DEVMODE the dialog would
get and leaves A5 and landscape, so the rest of the function runs; and it also refuses a `DocumentProperties()` call
that prompts. New batches, in its `tests-pr.ahk`:

- **PM**: the panel's DEVMODE: «Landscape», 2 copies and colour; «More options»; «Print now»; «More options» pressed
  within 350 ms of a preview, and after a change of printer.
- **PR**: «Given range» «2», «2-9», «5-9», «0-1», «3-1», «1.5-2» and « 2 - 3 » on three.tif; two.tif's «All».
- **PN**: «Insert text», then the print panel, on a profile that holds «|||» and an empty font name.
- **PE.2**: a page printed in huge-image mode with «Flip H».

Its results: `C-*`, the audit kit's batches at `0b0adf3`, before this kit was changed; `B-*`, this kit's new and
changed batches at `0b0adf3`; `F-*`, all ten with the five fixes. `superseded-cfcd2ce5/` holds a first run of a text
whose read-back test was `If (printerDevModeOptions)`, which found the quirk of probe P6. Its `steps/mkfix.py` built
the text after each fix (`steps/out/s1` to `steps/out/s5`), and `steps/loadcheck.sh` loaded each on the stock
AutoHotkey, with `/iLib` and in full. Probes P5 (a ByRef function's plain copy of a DEVMODE) and P6 (`If (dm)`, `If
dm`, `If !dm`, `If (!dm)` and the ternary on such a buffer) are `probe3.ahk` and `probe4.ahk`. A second runner used
copies of the Wine prefix and of the app folder (`app2/`).

The audit kit's other seven batches, PB1, PB2, PF, PG, PH, PI and PJ, ran with the five fixes too (`F-*`): apart from
the timings and the folder in a tooltip, their logs equal the audit's but for the image box, «0|0|50|50» where it read
blank (finding 3). PF.3, with no printer, makes no DC and shows the error of finding 7; PI's late preview makes none
either; PJ's DCs carry its 3 copies until the panel is built again (small thing c).

Kit of findings 5 to 10: `.claude/scratch/print-fixes-5-10-2026-12-07/` (README.txt), a copy of the second. Its
`patch-pr.py` also finds the `CreateDC()` line written with «uptr» (Marius's `6ec8b4a`); logs the ErrorLevel of
`printSettingsObj()`'s `ClosePrinter` call, each call of `PanelSaveImg()` and each panel `createSettingsGUI()` gives up
on; can blank the default-printer query alone; and can have both printer queries answer given names. Its `prState` logs
the print panel's text box under its own name. New batches, in its `tests-pr.ahk`:

- **PS**, **PS2**: as PH, the answer «Save», once and four times: which panels open.
- **PT**: seen in passing B: the three panels from the thumbnails with an unsaved edit; «Cancel», «Cancel», «Discard».
- **PG2**: «Insert text» with a text, then the print panel: its box, a print, a text typed there and printed, both
  panels again.
- **PH2**, **PT2**: one «Cancel», then the request again, answered «Discard».
- **PF2**: a refused print and a batch of three refused jobs, with the printer DCs left alive; no printer; no default
  printer; a printer added to the list that cannot be reached; a print after them.
- **PV**: the printer queries answering three names: the default second of the three; no default; a default missing from
  the three.
- **PT3**: «Save» in the three panels of seen in passing B.

Its results: `R-*`, at `2a81959`; `F6-*`, on the first text of fixes 5 to 10, before the answer about «Save» and small
thing a; `F-*`, on the final text (`steps/out/s7.ahk`, the last code commit). Its `steps/mkfix.py` built the text after
each fix (`steps/out/s1.ahk` to `s7.ahk`), and `steps/loadcheck.sh` loaded each on the stock AutoHotkey, with `/iLib`
and in full. The batches PB1, PB2, PE, PE2, PI, PJ, PK, PL, PM, PN and PR ran at `2a81959` and with the fixes: apart
from timings and paths, their logs differ only where the fixes act: `ClosePrinter`'s ErrorLevel, the default printer
listed once, and PI's late preview, which stops at the DC check (a journal line) instead of drawing a page of 496×1 for
a box that no longer exists; and in two things of the kit's own: its name for the text box (`PrintUserText` where it was
`UserTextArea`, empty in both), and the order in which PR's preview lines and print lines interleave (the same pages and
messages at each step). PT left a queued answer that no question took, so with the fix its next panel's question waited
unanswered until the run was stopped by hand, at 193 s; PT2 replaces it. Copies of the Wine prefix and of the app folder
(`app2/`) ran two batches at once.

**A Wine note for anyone running it again.** Wine's PostScript driver merges a DEVMODE given to `DocumentProperties()`
with `DM_IN_BUFFER` into its own defaults for the rest of the process (probes D2 and D3: after one such call, a DEVMODE
taken from the defaults came out A5). Windows does not. A real «More options» dialog would therefore hide finding 1
under Wine; the kit's stand-in builds its DEVMODE without that flag.

Kit of findings 11, 13, 14 and 15 (2026-12-08): `.claude/scratch/print-fixes-14-15-2026-12-08/` (README.txt), a copy of
the third, run in the shared Wine prefix. `run.sh` takes the test function's full name (`testPrP`, not `P`). Its
`patch-pr.py` also: holds the left button for three polls and puts the cursor at a given pixel of the preview box,
inside `UIresponderPrintPreview()`; in `StartPickingColor()`, counts the main window as active, has `PixelGetColor`
answer a given colour and ends the loop after 0.7 s, as a click does, and logs how the loop ended; times the preview
(the whole `updateUIprintPreview()` call, and its drawing step, from the preview branch's start to the page details).
Its `tests-pr.ahk` captures the preview box with `WM_PRINT` into `preview-NN-<name>.png`. New batches:

- **PP**, **PX**: the preview in portrait and landscape with «adapt» ticked; clicks at the box's centre (which unticks
  «adapt»), its top-left corner, a quarter of it and its bottom-right corner; PX with «Large UI fonts».
- **PQ**: a text on the page; the colour button, then the pipette, then the opacity: preview updates and text pixels.
- **PT4**: 15 preview updates in each orientation, timed.
- **PW**: the two flips ticked, printed, the panel again, one unticked with «Cancel»; the processor time of a batch of
  three, and a batch of three refused jobs.
- **PY**: Ctrl+click for the size, in landscape and portrait.
- **PG3**: seen in passing G: a pipette pick ended right after its first pixel read, then one of 0.7 s.

Its results: `R-*` at `594a2a8`, `F-*` on the fixed text (PP, PX, PT4 on `de444f8`'s; PQ, PY, PG3, PE, PI on
`9b37c52`'s). `measure-previews.py <results dir>` measures the captured previews: the photo's place and proportion, the
paper, the text pixels. The earlier batches PA.7 and PM press «&More options», which Marius's `9c6c131` replaced with
the underlined text «Additional options»: they would now log the button as missing.

Kit of seen in passing C (2026-12-08): `.claude/scratch/seen-c-frames-2026-12-08/` (README.txt), a copy of the fourth,
run in the shared Wine prefix. Its `patch-pr.py` also holds the left button for three polls inside `winSwipeAction()`,
puts the cursor 200 px right and 20 px down of the swipe's start, and logs each poll; its `mkimages.py` adds a two-frame
and a three-frame GIF (two.gif, three.gif) and a folder of three files. New batches:

- **CF**: two.tif and three.tif: Ctrl+Up, with the window title; a swipe to the right at 85% and at 30% of the
  viewport's height, in sequential order; the touch help map and the swipe's overlay saved as PNGs; six Down presses.
- **CJ**: «Jump to index» with two files listed (the prompt for a page number alone) and with three (the files box): its
  text, its pre-filled number and its rows, then an answer.
- **CG**: two.gif and three.gif: the frame shown every 150 ms after the load, «Play animation» in the main menu and the
  Image menu, X (`restartGIFplayback()`), `MenuOpenLastImg()`.

Its results: `H-*` at `e71dc24`, `F-*` on `4718618`'s text (`steps/out/s4.ahk`; `steps/mkfix.py` builds the text after
each of the four fixes, and `steps/loadstages.sh` loads each on the stock AutoHotkey with `/iLib`). For decision 19:

- **CS**: three.gif and two.gif with `mustRecordSeenImgs=1`, each call that records an image as seen logged.
- **CH**: a three-page and a two-page TIFF 200,100 px wide, opened with FreeImage (`alwaysOpenWithFIM=1`, the WIC
  loader off), so they open in huge-image mode: `totalFramesIndex`, the huge-image object's count, the title and three
  Ctrl+Up; then a photo moved into huge-image mode. `H-CHw` and `F-CHw` are a first try with WIC on: it loaded the
  pages without huge-image mode.

`F5-CS` ran on `780769a`'s text, `F6-*` on `d7dede5`'s (`steps/mkfix2.py` builds both, and `lib6/` with its
`Class_screenQPVimage.ahk`); CF, CJ and CG gave the same lines on it as on `4718618`'s, but for window titles that CJ
logged only from its later runs. For decision 20:

- **CW**: three.tif and two.tif: the save warning (`alertReduceSaveColorDepth()`, answered «Cancel») and the start of
  an edit (`mergeViewPortEffectsImgEditing()`); then wide3.tif and wide2.tif in huge-image mode, as in CH:
  `warnHugeImageNotFIM()` («Cancel») and `saveHugeVPimageFile()` («No»). Each box's text is logged.

Its results: `H-CW` at `e71dc24` (with that commit's `lib/`, `steps/e71lib/`), `H2-CW` at `2655cf8`, `F7-CW` on
`44538a8`'s text (`steps/out/s7.ahk`, from `steps/mkfix3.py`).

Not run: Windows; a real print; the printer's own dialog; the pipette on the real screen (run only with the 2026-12-08
kit's stand-ins); Escape during a batch; a PDF (the runs used TIFFs, which take the same lines); an image opened in
huge-image mode from disk (only one moved there); the title bar's «X»; the layouts in dark mode.

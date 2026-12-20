# Custom keyboard shortcuts: the shortcut window and the overview, audit, 2026-11-30

Scope: `PanelDefineKbdShortcut()` (:26500), the window in which a menu item gets its key («Set new keyboard
shortcut»), and `PanelCustomKeysMiniManager()` (:61336), the panel that lists the keys defined so far
(«Customized keyboard shortcuts overview», panel 83). The audit covers what their controls run, what they
write, and everything that reads it:

- the shortcut window's buttons and labels: `BtnApplyNewKbdShortcut()` :26165, `BtnRestoreKbdDefine()` :26289,
  `BtnDisableKbdDefine()` :26282, `BtnCloseKbdDefine()` :26296, `btnHelpKbdContexts()` :27385, Escape, the
  title bar's «X» and the right-click (:49844-49850), `returnFromKbdDefinePanel()` :26302,
  `CloseKbdDefinePanel()` :26316;
- the two functions behind «Disable» and «Restore»: `MenuDisableKbdShortcut()` :25998,
  `MenuRestoreDefaultKBD()` :26070;
- the keys file and the table made from it: `loadCustomUserKbds()` :39214, `updateCustomUserKbds()` :39261,
  `restoreDefaultCustomUserKbds()` :39297, and the key names: `processHumanKkbdName()` :26104,
  `processKkbdNameToHuman()` :26140;
- the overview's handlers: `BtnLVcustomKBDies()` :61379, `updateUIKeysListManager()` :61398;
- the readers of the table: `KeyboardResponder()` :930-945, `processDefaultKbdCombos()` :2303-2305,
  `defineKBDcontexts()` :26336, the menu labels in `kMenu()` :72324-72363;
- the ways into the shortcut window: F2 in Quick search's list (:42883-42890) and in its field (:808-810),
  «Customize keyboard shortcut» in the menu of a row (:27417), a double-click in the overview, and the
  question both windows ask while custom keys are turned off (:26503-26513, :61337-61346).

The shortcut window was first audited with Quick search (quick-search-panel-audit-2026-11-29.md: finding 8,
small things f, g and k, «Seen in passing» A, C and D). Those items are not repeated here.

Line numbers are `quick-picto-viewer.ahk` on `development` at `3c52b81`; the script there is the one of
`a75829e`. Lines of `lib/module-interface.ahk` are marked «lib». The audit changed no code.

Seventeen findings (an eighteenth came with the recheck of 2026-12-01), a list of small things and a list of things
seen in passing. Each one says how it was
checked: **run** means the real application did it under headless Wine, on the stock AutoHotkey 1.1.37.02;
**read** means it follows from the code and was not run. Nothing was run on Windows; an observation that
depends on how Windows moves the focus or handles keys in a dialog is marked «Windows check owed». Each run
carries a tag such as SB.4 or UB.3: the letters name its batch (listed under «How this was checked»), and the
tag marks its lines in the kit's logs.

**Status, 2026-12-01.** `5635f97` («Custom keys: function-centric override store, v2 INI, and canonical key
codec», summed up in custom-keys-pillars-1-2-impl-2026-11-30.md, on the plan of
custom-keys-design-suggestions-2026-11-30.md) rewrote the code this audit covers, and Marius's `2952295` renamed its
functions (`CustomKbdKey_…`, `CustomKbdStore_…`). The keys file and the table that «Terms» describes are gone:

- the keys file has a section `[Format]` with `Version=2`, then a section per context, `[Context.2]`, with one line per
  function: `ToggleImgHistogram=bind|^F9|G|Cycle histogram modes|\Interface\Show histogram`, or `…=disable||G|…`. A file
  of the old format is ignored (read, :39445-39446; decision 4 of the implementation summary);
- the table is `kbdOverrides`, one record per context and function, and `kbdByKey`, the custom keys only, rebuilt from it.
  A record whose function does not exist goes to `kbdOrphans` and gives no key. Disable lines, dead-key lines and dead
  markers no longer exist;
- a default key stops when the function the default dispatcher finds for it has a record: «disable» stops each of its
  default keys, «bind» only the one recorded as its default (`CustomKbdStore_IsDefaultSuppressed()` :39332, called at
  :2302);
- a custom key whose function is not offered falls back to the default dispatcher (:931-948);
- «Apply» asks before it takes a key in use, and names the item that has it (:26333-26364);
- the file is read again before each change and written through a temporary file (`CustomKbdStore_Save()` :39500);
- the key names come from one table (`CustomKbdKey_Table()` :25990), checked after they are spelt out
  (`CustomKbdKey_Validate()` :26141).

The cases each finding and small thing rests on were run again at `2952295`, with the audit's batches moved to the new
keys file (kit `.claude/scratch/custom-keys-recheck-2026-12-01/`, batches under «How this was checked»), except where a
note says read. Not run again: the exploration X, batches HA, SE, SF, SH, UE, VB, M and MC, and UA except UA.6, VA
except VA.3f, SD.3, UB.2, UB.4 and UC.2. The entries of «Checked and found correct» outside its «Run again» bullet stand
as of `3c52b81`.

- Fixed in `5635f97`: findings 1, 2, 8, 10, 11, 12, 13, 14 and 17; small things a, b, c, d, f and g.
- Fixed in part in `5635f97`: findings 5 (except in the overview, for another context), 6 («Apply» is fixed,
  «Restore» is not), 7, 15 and 16, and small things h, i and j. Each note says what remains.
- Unchanged, still open: findings 3, 4 and 9, small thing k and both «Seen in passing» entries.
- Small thing e is now by design (decision 1 of the implementation summary).
- New: finding 18. «Disable» and a change of key no longer stop the default key of 30 menu items, those whose key runs
  a function of another name. Its run on the audited text (RGx) shows that `3c52b81` stopped it. Also new: small
  thing l.
- Corrected: finding 15 said that no key opens the help of the context text. Under Wine, Space opens it, at `3c52b81`
  too (UB5x); Windows check owed.

The notes added on 2026-12-01 cite lines at `2952295`; the other line numbers stay those of `3c52b81`.

**Status, later on 2026-12-01.** Finding 4 is fixed by Marius's `b3cf1ac` and `cde681d`, and finding 3 by `5e243c5`;
both were run again (SG at `cde681d`; MA and the new batch MD on the text of `5e243c5`). Finding 18 and small thing l
were run again at `cde681d` (RG, MA.3) and stand. The notes of this pass cite lines at `5e243c5`.

**Status, a third pass on 2026-12-01.** Finding 6 is fixed: its «Restore» part by `d0114dd`, on Marius's answer to
decision 8. «Restore» now asks the question «Apply» asks when another function holds the item's default key. The new
batch SR and the batches SA, SB, SC, SI, UC and VC ran on `34277ac` and on the fix's text. The notes of this pass cite
lines at `d0114dd`.

**Added later on 2026-12-01.** A section after finding 18, «Menu items whose hint key runs a function of another name»,
lists the 64 pairs of a menu item's function and the function its hint key runs by default, and says which ones do the
same (the new batch FP at `9d4a1ca`, and reading). Finding 9 now lists the seven functions it affects (read at
`0c3ecaf`, with the runs of SD and SF).

**Status, a fourth pass on 2026-12-01.** Finding 9 is fixed by Marius's `3a9b2a4`, `743453d` and `48a4a1e` (read, not
run). They leave G calling a function of another name than «Cycle histogram modes», which makes that item a case of
finding 18. The note of this pass cites lines at `48a4a1e`.

**Status, a fifth pass on 2026-12-01.** Finding 18 is fixed in part by `b8c6a7d`, on Marius's answers to decision 21.
«Disable» no longer keeps a record under the item's function: it blocks the item's default key in the context.

- A block stops every default function of its key in its context, whichever item it came from
  (`CustomKbdStore_IsDefaultSuppressed()` :39409). The dispatcher reads it at :2302, and so do the toolbar's
  tooltips, the menu bar's letters and the question «Apply» asks for a default key. `kMenu()` takes the hint away
  from every item whose hint is that key (:72771).
- The keys file has a section `[Blocked.N]` per context, with one line per key naming the item the block came from:
  `F4=MenuPanelFoldersTree|Show folders tree panel|\Navigation`. A `disable` line of a file written before is read as a
  block of its default key (:39557), and the next save writes it in the new section. The table is `kbdBlocked`, by
  context and key.
- «Apply» asks before it takes a blocked key, naming the item the block came from (:26385). «Disable» asks before
  it blocks a key that another function holds as its custom key (:26464). «Restore», or «Apply» with the item's own
  default key, lifts the block of any item whose default key it is, without a question (:26306).
- The overview lists a row per block, «F4 {Disabled}», and its double-click opens the window of the item the block
  came from (:61757).
- A change of key keeps the rule of `5635f97`, as Marius chose: the old key stops only where it runs the item's own
  function.

The new batches RB and RK ran at `48a4a1e` (the script of `7f3fc92`) and on the fix's text. T0, SA, SB, SC, SI, SR,
UC, VC, MA, MD and RG ran on both. Their differences are the ones the notes of findings 1, 13 and 18, small thing e
and decisions 7 and 15 give, and three more:

- the overview lists the custom keys before the blocks, so the double-click under the last row (VA.3f, decision 18)
  opens another item;
- an item listed in two menus with two hints is disabled by the key of the row chosen, and its other row keeps its
  hint, whose key keeps working. MD disables each function through its first row, so «Search index» keeps F3 in the
  second menu once Ctrl+F3 of the menu bar is blocked;
- a `disable` line kept under the function an item called before `3a9b2a4`, which «Restore» could not remove at
  `48a4a1e`, is now a block that «Restore» lifts (SR.2y).

The notes of this pass cite lines at `b8c6a7d`.

**Status, a sixth pass on 2026-12-01.** `85c3362` closes the edge the fifth pass found under finding 18: «Restore» on a
«{Missing}» row of the overview lifts only the blocks that came from the same item, on Marius's answer. The new batch
RM ran at `b8c6a7d` and on the fix's text; RB, SR and VC ran on the fix's text, alike their runs at `b8c6a7d`.

**Status, an eighth pass on 2026-12-01.** Small thing i is fixed by `723ace0`, on Marius's answer to decision 23:
«Restore» stays enabled and shows a short message when it changes nothing. The new batch RE ran at `6876ba5` and on the
fix's text; SA and SB ran on the fix's text and differ from their runs at `e8b0bdb` only by that message. SR, VC and
UC were stopped on Marius's word and did not run. Since `665aedd`, on Marius's word, the question «Apply» asks names an
item that calls the key's function before one that only shows the key (small thing l; read).

**Status, a seventh pass on 2026-12-01.** Small thing l is fixed by `405d37b` and the rest of small thing j by
`e8b0bdb`, on Marius's answers to decisions 22 and 23. The question «Apply» asks before it takes a default key now names
the menu item that shows the key. The same commit makes the overview ask for keys such as F4, which it took without a
question (finding 5). The new batches RL, RL2 and RP ran at `422cdfb` and on the fix's text. T0, SA, SB, SC, SI, SR,
RB, UC, VC and MA ran on both, and differ only in the names the question gives. The notes of this pass cite lines at
`e8b0bdb`.

## Terms

The keys file, the table, the dead marker and the dispatch below are those of `3c52b81`; the status note above says
what replaced them in `5635f97`.

- **The shortcut window**: the window `PanelDefineKbdShortcut()` builds. It shows the menu item, a list of
  keys, three tick boxes (Ctrl, Alt, Shift), the context the key will belong to, and the buttons «Apply»,
  «Restore», «Disable» and «Cancel».
- **The overview**: panel 83, with a list of contexts, the list of keys of the chosen context, and the
  buttons «Customize» and «Cancel».
- **Context**: the state of the application a custom key belongs to. `defineKBDcontexts()` names five: 1
  «Files list/thumbnails mode», 2 «Image view / welcome screen», 3 «Live image editor tools», 4 «Paint brush
  tools», 5 «Vector shape drawing». A key works only in the context it was made in.
- **Hint**: the key written beside a menu item, such as the G of «Cycle histogram modes». The shortcut window
  takes the hint of an item for its **default key**.
- **Default dispatcher**: `processDefaultKbdCombos()`, the long list of built-in keys and of the function each
  one runs in each state.
- **The keys file**: `quick-picto-viewer-custom-kbd.ini`. Each line has seven fields: the key, the function,
  the menu item, its menu, the context, the item's default key, and the key as shown to the user. There are
  three kinds of line:
  - a **key line** gives a key to a function: `^F9▪ToggleImgHistogram▪Cycle histogram modes▪…▪2▪G▪Ctrl+F9`;
  - a **disable line** carries the function's name behind a question mark, and sits on the function's default
    key: `G▪?ToggleImgHistogram▪…▪2▪G▪G`;
  - a **dead-key line** names no function: `G▪?_generic▪ALL▪\ANYWHERE▪2▪G▪G`. «Disable» writes it when the
    custom key it removes is also a key the default dispatcher runs something for.
- **The table**: `userCustomKeysDefined`, which `loadCustomUserKbds()` builds from the file at each change.
  It holds each line twice, under the context and the key, and under the context and the function's name.
  For both, **the last line in the file wins** (:39231-39234).
- **Dead marker**: an entry the loader adds to the table, not to the file, at the default key of every
  function that has a key line. It makes the old default key do nothing. It is added only when no line holds
  that key (:39235-39241).
- **How a key is dispatched** (`KeyboardResponder()` :930-946): when the table has any entry for the context
  and the key, the dispatch ends there. The entry's function runs if it is a function and if the current
  menus list it; a disable line, a dead-key line and a dead marker run nothing. Only a key with no entry
  reaches the default dispatcher, which then refuses a function that has a disable line (:2303-2305).
- **How a menu item shows its key** (`kMenu()` :72324-72363): an item whose function has an entry shows the
  custom key, or none when the entry is a disable line. An item whose hint key has an entry of another
  function, of whatever kind, loses its hint. Quick search's «Shortcut» column shows the same.
- **«{Disabled}» row**: a row of the overview whose last column reads «{Disabled}». It stands for a disable
  line, a dead-key line or a dead marker.
- **Regular panel** and **tool panel**: a settings panel made by `createSettingsGUI()`, such as the overview;
  while one is open, the main window refuses its keys and menus. A tool panel is the panel of a live image
  tool (brush, fill, transform); the main window stays in use beside it.
- **The exploration**: batch X. Five menu items, six actions on each («Apply» with G, «=», I or Ctrl+F9,
  «Disable», «Restore»), all done through the shortcut window. Every action was run from the state with no
  custom key and from each state one action away, and a sixth of them from each state two actions away:
  1,855 actions, 626 different keys files. After each new file the kit recorded what Quick search shows for
  the five items and what five keys run. It opened the window from Quick search only, never from the
  overview.

## Summary

| # | Finding | Harm | Checked | Status |
|---|---------|------|---------|---------------------|
| 1 | Two items that share a default key: a new key for one, or «Disable» on it, kills the key for the other. In the image view that is Delete, E, I, M and Numpad * | medium | run | **fixed**, `5635f97`; each key's two hints stay (decision 2) |
| 2 | A line written for a function that lost its key takes that key away from the function that got it meanwhile; a later «Restore» brings a stale key back | medium | run | **fixed**, `5635f97` |
| 3 | Under a tool panel, «Top», «Bottom», «Left» and «Right» of the «Align» menu run the outside alignment once their key hint is gone | medium | run | **fixed**, `5e243c5` |
| 4 | While the focused file cannot be decoded, the custom keys of the image view do nothing and the default keys are back; a key made there goes to a context called «Unknown», which no list shows | medium | run | **fixed** by Marius, `b3cf1ac` and `cde681d` |
| 5 | A key in use is taken without a word. The function that had it as a custom key is left with no key at all, even after the item that took the key is restored, and a «Disable» made earlier on that key is forgotten | medium | run | **fixed**, `5635f97`; in the overview, keys such as F4 in `405d37b`; a default key of a context other than the current one is still taken without a question |
| 6 | «Apply» with the item's own default key does nothing and says nothing while another function holds that key, and it removes the item's custom key on the way | medium | run | **fixed**: «Apply» in `5635f97`; «Restore» in `d0114dd`, which asks as «Apply» does |
| 7 | The overview cannot remove a disabled key: nothing acts on a «{Disabled}» row | low | run | **fixed** in part, `5635f97`: a double-click opens the shortcut window, whose «Restore» removes the row |
| 8 | «Disable» on a custom key can leave its key dead for another function. Whether it does depends on the state the user is in, and a key that no menu item shows cannot be revived by any «Restore» | low | run | **fixed**, `5635f97` |
| 9 | A custom key calls its function with no argument: «Cycle colour display modes» and «Cycle simulated colour depths» then cycle backwards | low | run | **fixed** by Marius, `3a9b2a4`, `743453d` and `48a4a1e`; G now calls a function of another name than its item (finding 18) |
| 10 | A custom key wins where its function is not offered: Ctrl+O, given to an image function, does nothing at the welcome screen | low | run | **fixed**, `5635f97` |
| 11 | Shift with a digit is refused, without a message, on an item whose default key is that digit | low | run | **fixed**, `5635f97` |
| 12 | The guard against Escape is bypassed on «Restart», and several combinations that never reach the application are accepted | low | run | **fixed**, `5635f97` |
| 13 | A line whose function no longer exists kills its key and the default key it records | low | run | **fixed**, `5635f97` |
| 14 | The keys file changed by a second QPV: «Apply» then removes another function's key | low | run | **fixed**, `5635f97` |
| 15 | The shortcut window by keyboard: four invisible fields take the focus, and a letter typed while a tick box has the focus presses a button | low | run | **fixed** in part, `5635f97`: the fields are gone; the letters still press the buttons |
| 16 | The overview: its rows of dead keys do not name the function, Enter on a row opens Quick search, and the two interface toggles forget the chosen context | low | run | **fixed** in part, `5635f97`: the rows name their function; the rest stands |
| 17 | A write to the keys file that fails is not reported by «Apply», nor by «Disable» on a default key | low | run | **fixed**, `5635f97` |
| 18 | New in `5635f97`: «Disable» and a change of key no longer stop the default key of 30 menu items, those whose key runs a function of another name, while the menus show no such key | medium | run | **fixed** in part, `b8c6a7d`: «Disable» blocks the key in its context (decision 21); a change of key still leaves the old key working, by design |

---

## 1. Two items that share a default key: changing one kills the key for the other

`loadCustomUserKbds()` :39231-39241, `KeyboardResponder()` :930-945, `kMenu()` :72344-72358,
`BtnApplyNewKbdShortcut()` :26217-26222, :26230-26235, `MenuDisableKbdShortcut()` :26031-26034,
`restoreDefaultCustomUserKbds()` :39306-39307

The table's entries sit under the context and the key, with no regard for the function. A dead marker or a
disable line on a key therefore stops that key for every function, and takes the hint away from every menu
item that carries it.

In the image view, five keys are the hint of two menu items each (HA, the index of the image view with no
custom key; the function the key runs by default is named last):

| Key | Items | The key runs |
|-----|-------|--------------|
| Delete | «Erase file» `DeleteActivePicture()`, «Delete file(s)» `DeletePicture()` | `DeleteActivePicture()` |
| E | «Selection area» `ToggleEditImgSelection()`, «Create selection area» `newImgSelection()` | `ToggleEditImgSelection()` |
| I | «Show viewport info-box» `ToggleInfoBoxu()`, «Image information and histogram HUD» `ToggleHistoInfoBoxu()` | `ToggleInfoBoxu()` |
| M | «Move file(s) to...» `PanelMoveCopyFiles()`, «Define alpha mask» `PanelSoloAlphaMasker()` | `PanelMoveCopyFiles()` |
| Numpad * | «Adapt to window width (image)», «Adapt to window height (image)» | `toggleCustomZLmodes()` |

Under the brush panel Escape and Numpad * are shared; the thumbnails and the welcome screen have no shared key.

Run:

- **SB.1**: «Image information and histogram HUD» gets Ctrl+F9. The key I now does nothing, and «Show
  viewport info-box», which nobody touched, shows no key. In the shortcut window of «Show viewport info-box»:
  «Apply» with I writes nothing and says nothing (SB.1b), «Restore» changes nothing (SB.1c), «Disable»
  answers «WARNING: The keyboard shortcut is already disabled» (SB.1d). Only another key can be given to it
  (SB.1e, Ctrl+F8). The table, read as the overview reads it, holds the cause as «I | generic | anywhere |
  {Disabled}».
- **SB.2**: «Disable» on «Image information and histogram HUD». The key I is dead for «Show viewport
  info-box» too, whose «Disable» says «already disabled» and whose «Restore» changes nothing.
- **SB.3**: «Delete file(s)» gets Ctrl+F9: Delete does nothing in the image view, and «Erase file» shows no
  key. «Define alpha mask» gets Ctrl+F8: M does nothing, and «Move file(s) to...» shows no key.
- **SI.2**, the other direction: «Disable» on «Image information and histogram HUD», then Ctrl+F8 for «Show
  viewport info-box». «Apply» removes the disable line of the first item, as it sits on the default key of
  the second (:26217-26222). When «Show viewport info-box» is restored, I works for both: the «Disable» is
  forgotten.
- **The exploration**, whose five items include this pair: 134 actions on one item of the pair (100 «Apply»,
  34 «Disable») took the key I, or its hint, from the other. After 25 «Restore» the restored item stayed without its key
  under the other item's marker, and after 9 under the other item's disable line.

In each of these runs the key runs, by default, the function of the item that was left alone. So a user who
moves «Delete file(s)» loses the Delete key for the image on screen.

The three ways out fail for these reasons. «Apply» with the lost key returns early, as the key is the item's
own default key (:26230-26235); the dead marker is not a line, so there is nothing to remove (:26217).
«Restore» removes the lines that name the function, and a dead-key line on its default key (:39306-39307);
there is none. «Disable» finds an entry that begins with «?» on the default key (:26031-26034).

**Status at `2952295`: fixed in `5635f97`.** A record stops a default key only for its own function, by name (:2302),
and `kMenu()` takes the hint away from an item without a record only when another function holds that key as its
custom key (:72620-72630). Run:

- SB.1: «Image information and histogram HUD» on Ctrl+F9; I still runs `ToggleInfoBoxu()`, and «Show viewport
  info-box» keeps I. Its «Disable» and a key of its own (SB.1d, SB.1e) work. SB.2: «Disable» on the first item leaves I
  to the second. SB.3: «Delete file(s)» and «Define alpha mask» moved; Delete and M still run their default functions.
- What remains is the hint of the other item of each pair. SB.3c: with «Erase file» moved to Ctrl+F9, Delete does
  nothing, and «Delete file(s)», whose function Delete never ran, still shows Delete (decision 2).

**At `b8c6a7d`** (decision 21): «Disable» on one item of a pair blocks the key for both, and both items lose the hint
(SB.2a, RB.6a). «Disable» on the other warns «already disabled» (SB.2b), and «Restore» on either lifts the block
(SB.2c, RB.6c). A change of key is as at `2952295` (SB.1, SB.3).

---

## 2. A line written for a function that lost its key takes the key from the function that got it meanwhile

`MenuDisableKbdShortcut()` :26039-26049, `BtnApplyNewKbdShortcut()` :26246-26268, `updateCustomUserKbds()`
:39288-39290, `loadCustomUserKbds()` :39233-39234, `PanelDefineKbdShortcut()` :26595,
`updateUIKeysListManager()` :61405-61414

Two actions add a disable line for the default key of a function that loses its custom key: «Disable» on a
custom key (:26044), and «Apply» with a key that is another function's custom key (:26263-26264). The line
goes to the end of the file (:39288-39290). When that default key has meanwhile become the custom key of a
third function, the new line comes after that function's key line, and the last line wins: the key is dead.

Run:

- **SB.4**, «Disable»: «Cycle histogram modes» moves from G to Ctrl+F9; «Zoom in (image)» gets the free G;
  then «Disable» on «Cycle histogram modes». The file holds `G▪MenuChangeImgZoomPlus…` followed by
  `G▪?ToggleImgHistogram…`. G does nothing, while Quick search and the menus still show G beside «Zoom in
  (image)» (SB.4c). The table, read as the overview reads it, lists «G | Cycle histogram modes | {Disabled}»
  and not the key of «Zoom in (image)».
- **SB.4d**: the user gives «Zoom in (image)» another key, Ctrl+F8. Its old line stays in the file, as the
  window found no function on G and so no previous key to remove (:26595, :26210-26215).
- **SB.4e**: «Restore» on «Cycle histogram modes» removes its disable line, and the old line comes back to
  life: G runs «Zoom in (image)» again, beside Ctrl+F8. Its row shows Ctrl+F8 only.
- **SB.5**, «Apply»: «Cycle histogram modes» on Ctrl+F9, «Show toolbar tooltips» on G, then «Zoom in (image)»
  takes Ctrl+F9. The disable line written for «Cycle histogram modes» kills the G of «Show toolbar tooltips»,
  whose row still shows G.
- **The exploration**: 50 of the 626 keys files show a custom key beside an item while that key does nothing,
  each one by a disable line of another item that follows the key line. All 50 are three actions from the
  state with no custom key, and none of their dead key lines is in the table as the overview reads it.

**Status at `2952295`: fixed in `5635f97`.** A disabled function no longer has an entry under a key, and each function
has one record, so no line follows another. Run: SB.4c, G stays with «Zoom in (image)» after «Disable» on «Cycle
histogram modes»; SB.4d, when «Zoom in (image)» moves on to Ctrl+F8, G does nothing, as «Cycle histogram modes» is
disabled; SB.4e, «Restore» gives G back to it, and nothing stale returns. SB.5: the G of «Show toolbar tooltips» survives
when «Zoom in (image)» takes Ctrl+F9 from «Cycle histogram modes».

---

## 3. Under a tool panel, four items of the «Align» menu run the outside alignment once their hint is gone

`createMenuSelectionAlign()` :68212-68241, `kMenu()` :72331-72358, :72433

The selection's «Align» menu has «Top», «Bottom», «Left» and «Right» under «Inside», with the hints
Ctrl+NumPad 8, 2, 4 and 6 (:68217-68224). While the panel of the fill, paste, transform, text, shapes or
colours tool is open (panels 23, 24, 31, 32, 65 and 74), it has a second group under «Outside», whose four
items have the same names and no hint (:68231-68240). The two groups differ by the hint alone. `kMenu()` removes the hint of an item whose function
has a disable line (:72331-72343), or whose hint key belongs to another function (:72344-72358). The inside
item is then added as «&Top», and the outside item, added next under the same name, replaces it: adding an
item that exists changes the function it runs (:72433).

Run (MA, the fill panel open over a selection; each item run by its menu command):

- With no custom key the menu has 15 items; «Top» under «Inside» aligns inside, «Top» under «Outside» aligns
  outside.
- After «Disable» on «Align selection: Top»: 14 items. The «Top» under «Inside» aligns **outside**, and
  «Outside» has no «Top» (MA.2).
- After Ctrl+Numpad 8 was given to «Cycle histogram modes» there: the same (MA.3).
- **MC**: with every hinted item of that state disabled, the menu has 11 items: the four under «Outside»
  are missing. Only «Top» was run by its command (MA); that «Bottom», «Left» and «Right» under «Inside» run
  the outside alignment as well follows from the count and from the code (read). Batch MC built every menu of
  the menu bar and the two main menus in four states (the image view, with a selection, under the fill panel,
  the thumbnails), with no custom key, with every hinted item disabled and with every one moved, and counted
  their items: 54 builds, 181 menus. This menu is the only one whose count changes.

**Status at `2952295`: open.** `createMenuSelectionAlign()` (:68492) is unchanged, and `kMenu()` still takes the hint
away from an item with a record of its own (:72608-72619) or whose key another function holds (:72620-72630). Run again
(MA): after «Disable» on «Align selection: Top» the menu has 14 items, and the «Top» under «Inside» runs
`alignImgSelection(8, 1)`, the outside alignment (MA.2); the same after Ctrl+Numpad 8 went to «Cycle histogram modes»
(MA.3). That «Disable» no longer stops Ctrl+Numpad 8 itself is finding 18.

**Status at `5e243c5`: fixed.** When `kMenu()` takes a hint away, the label keeps its tab (:72616, :72630), and AHK
counts the tab in the item's name, so «&Top<tab>» under «Inside» stays apart from «&Top» under «Outside». Run on the
text of `5e243c5`: after «Disable» on «Align selection: Top» (MA.2), and after Ctrl+Numpad 8 went to «Cycle histogram
modes» (MA.3), the menu has 15 items; the «Top» under «Inside» runs `alignImgSelection(8, 0)`, the one under «Outside»
`alignImgSelection(8, 1)`. MD (under «How this was checked») compared 411 menu builds with their builds with no custom
key: at `cde681d` the «Align» menu under the fill panel is the only one that loses items, from 15 to 11 with every
hinted item disabled and to 13 with every other item on the next one's key; with the fix, none does. Of its 753 menu
listings, 283 differ from those at `cde681d` only by the tab kept after a label, and 2 are that «Align» menu; no build
raised an error box. Ctrl+Numpad 8 still aligns after the «Disable» (finding 18). Windows check owed: the look of an
item whose name ends with a tab.

---

## 4. A file that cannot be decoded: the custom keys stop, and a context called «Unknown» appears

`defineKBDcontexts()` :26345, :26361-26380, `isImgEditingNow()` :105452, `testCustomKBDcontexts()` :26391,
`PanelDefineKbdShortcut()` :26542-26543, `PanelCustomKeysMiniManager()` :61364-61367

`defineKBDcontexts()` names the image view only when a bitmap is on screen, or when no files list is loaded
(:26361-26363, :26377). With a list loaded, the thumbnails off and no valid bitmap, no branch applies and the
context stays 100, labelled «Unknown» (:26345, :26370).

Run (SG, a folder of five files, the second a text file named a02.png; «Next image in index» moved from Page
down to Ctrl+F9 in the image view):

- On image 1: Ctrl+F9 goes to the next image, Page down does nothing.
- On entry 2, with «ERROR: Unable to display the image» on screen: the context is 100. Ctrl+F9 does nothing,
  and Page down works again. Quick search lists the items with their default keys.
- F2 on «Next image in index» there: the window reads «The newly defined shortcut will apply only to:
  Unknown». «Apply» with Ctrl+F8 writes a line of context 100.
- The overview, opened there, has no context selected and an empty list. Its list of contexts has five
  entries (:26350-26355), so a key of context 100 is never listed, in any state (VA.2).
- On image 3 the context is 2 again: Ctrl+F9 works, Ctrl+F8 does nothing.

So a user who has moved the navigation keys finds them dead on the very entry they want to leave.

The states next to it keep context 2 (SH): an entry whose file is gone from the disk shows «ERROR: File not
found or access denied» and keeps the bitmap of the image shown before it (SH.1; a missing file as the first
entry shown was not run); an image handed to FreeImage, as a huge image is, has a valid bitmap too (SH.2).
The time during which an image loads was not checked.

**Status at `2952295`: open.** `defineKBDcontexts()` (:26472) is unchanged. Run again (SG): on the entry that cannot be
decoded the context is 100, Ctrl+F9 does nothing and Page down runs `NextPicture()`; the shortcut window reads «Unknown»,
and «Apply» with Ctrl+F8 writes a section `[Context.100]`. The overview opens with no context chosen and an empty list,
and its list of contexts has five entries. On image 3, Ctrl+F9 works again and Ctrl+F8 does nothing.

**Status at `cde681d`: fixed** by Marius's `b3cf1ac` and `cde681d`. `defineKBDcontexts()` counts as the image view an
entry of a loaded list that has a path, while the thumbnails are off (`laxImgView`, :26498). Run again (SG): on the entry
that cannot be decoded the context is 2; Ctrl+F9 runs `NextPicture()`, and Page down does nothing; the shortcut window
reads «Image view / welcome screen», «Apply» with Ctrl+F8 writes into `[Context.2]`, and the overview opens on that
context, with the row. Context 100 remains for an index with no path (read); a section `[Context.100]` written before
stays in the keys file, and the overview never lists it (read).

---

## 5. A key in use is taken without a word

`BtnApplyNewKbdShortcut()` :26236-26280

«Apply» never tells the user that the chosen key does something already. It looks at the table only to
decide which line to replace. The comment at :26248 reads «ask about keyboard keys conflict ? nah, too lazy».
In the exploration, 532 «Apply» took a key that another of the five items showed or was run by; none showed
a message. Three cases, all run:

- **The key is another function's default key** (SA.4): «Zoom in (image)» gets G. «Cycle histogram modes»
  shows no key from then on, and G zooms. Shift+G still cycles the histogram backwards. «Restore» on «Zoom in
  (image)» gives G back (SA.4b).
- **The key is another function's custom key** (SA.5): «Cycle histogram modes» is on Ctrl+F9, and «Zoom in
  (image)» gets Ctrl+F9. The key line of «Cycle histogram modes» is replaced, and a disable line is added for
  its default key G (:26261-26268). It ends with no key at all: neither Ctrl+F9 nor G. **«Restore» on «Zoom
  in (image)» does not undo it**: the disable line stays, and «Cycle histogram modes» keeps no key (SI.3).
  Only «Restore» on «Cycle histogram modes» itself gives G back (SA.5c).
- **The key is a default key the user has disabled** (SB.9): «Disable» on «Cycle histogram modes», then
  «Zoom in (image)» gets G. The disable line is replaced by the key line (:26238-26245). Shift+G, which
  «Disable» had stopped too, works again at once (SB.9b). When «Zoom in (image)» is later restored, G cycles
  the histogram again (SB.9c): the «Disable» is forgotten.

The test at :26261 that decides whether the disable line of the second case is added reads
`userCustomKeysDefined["." pk, 8]`, where `pk` is an array. An array joins to nothing, so the right-hand side
is always blank and the line is added whenever the function has a default key (read).

**Status at `2952295`: fixed in `5635f97`, except in the overview for another context.** «Apply» asks before it takes a
key in use (:26333-26364): a custom key of another function, naming the item and what becomes of it, or a default key,
naming the item whose default key it is. «No» leaves the file and the keys as they were, and the window open. The function that loses its
custom key goes back to its default key (design decision 2 of the implementation summary). Run (SA):

- SA.4n, SA.4a: G for «Zoom in (image)» asks «The shortcut G is currently the default shortcut for: Cycle histogram
  modes»; after «Yes», G zooms and Shift+G still cycles the histogram backwards. «Restore» gives G back (SA.4b).
- SA.5n, SA.5b: Ctrl+F9, held by «Cycle histogram modes», asks and says it «will revert to its default shortcut (G)»;
  after «Yes» G cycles the histogram again. SB.5: when that default key is held too, the question says so («its default
  key G is currently used by another command»).
- SB.9: a disabled default key given to another function, then given back, stays disabled, Shift+G included (SB.9c).

The question compares the key with the default keys of the current state only (`CustomKbdStore_FindDefaultConflict()`
:39356-39370, :39357). In the overview, for another context, nothing is asked: VC.5e, Ctrl+O given from the overview to
«Show toolbar tooltips» in «Files list/thumbnails mode», where Ctrl+O opens files (HA), is taken without a question. For the
current context it asks (VC.5d).

---

## 6. «Apply» with the item's own default key: nothing, and the custom key is gone

`BtnApplyNewKbdShortcut()` :26210-26235

Choosing the item's own default key is the window's way back to that key: «Apply» removes the item's custom
key and returns (:26230-26235). It does the same when another function holds that key, where the item cannot
get it:

- **SA.7b**: «Zoom in (image)» holds G as its custom key. «Apply» with G on «Cycle histogram modes» writes
  nothing and shows no message. The window closes as after a success.
- **SI.1**: the same with «Cycle histogram modes» on Ctrl+F9. «Apply» with G removes its Ctrl+F9 and gives
  nothing: the item has no key, and no message is shown.
- «Disable» in the state of SA.7b writes nothing and says nothing (SA.7c), and so does «Restore» (SA.7d).
- **SB.1b**: the same for a key dead by another item's marker (finding 1).
- **The exploration**: of 1,235 «Apply», 73 changed nothing and showed nothing (in 58 the item's default key
  was another item's custom key, in 15 it was dead by another item's marker), and 18 more removed the item's
  custom key and gave none. Of 310 «Disable», 56 changed nothing and showed nothing, each on an item whose
  default key another item held. Of 310 «Restore», 66 left the item without its default key, held by another
  item, with no message. The 1,855 actions showed two messages in all: «already disabled» 45 times, «No
  keyboard shortcut is associated…» 39 times.

**At `405d37b`: the overview asks for keys such as F4.** Found on 2026-12-01 (RL.2 at `422cdfb`): from the overview,
«Apply» with F4 took the key without a question. While a panel is open, the default dispatcher finds nothing for F4,
whose branch tests `!AnyWindowOpen` itself (RP.2; G, Delete, M, Right, Ctrl+O, Enter, B and «=» were found, through
the probe mode `5635f97` added for the overview). As Marius chose, `CustomKbdStore_FindDefaultConflict()` now sets
`AnyWindowOpen` to 0 while it asks the dispatcher and names the item, and restores it after (:39445-39464); under a
live tool panel it leaves it as it is, so the tool's context keeps its keys. Run on the fix's text: F4 and G from the
overview ask, «No» leaves the window open with `AnyWindowOpen` back at 83, «Yes» takes the key (RL.2, RL2.3). The
probe mode, «deepSim» 2 in `HKifs()`, had no other caller and is removed. The question about another context than
the current one (VC.5e) stands.

**Status at `2952295`: fixed for «Apply» in `5635f97`; «Restore» stands.** «Apply» with the item's own default key, held
by another function, asks, naming that function (:26333-26352). «No» leaves the item's custom key and the file alone
(SI.1n, SA.7n), and the window stays open; «Yes» gives the key back to the item and the other function its own default
key (SI.1, SA.7b). «Disable» on the item while «Zoom in (image)» holds G records a disable (SA.7e, SA.7c). Run (SA, SI).

«Restore» on an item whose default key another function holds as its custom key still leaves the item with no key, and
says nothing: SA.6c, «Cycle histogram modes» restored from «=» while «Zoom in (image)» holds G; SA.7d, the same after a
«Disable». A second «Restore» changes nothing and says nothing either (SA.7f).

**Status at `d0114dd`: «Restore» fixed** (decision 8). When another function holds the item's default key as its
custom key, «Restore» asks the question «Apply» asks for that key, whether the item has a record or not. «Yes» gives
the key back to the item and the other function its own default key; «No» changes nothing and leaves the window open,
as with «Apply». The question moved from `BtnApplyNewKbdShortcut()` into `CustomKbd_AskTakeKey()` (:26198-26212),
which both buttons call (:26360, :26441-26448). `MenuRestoreDefaultKBD()` reads the file again and removes the other
function's record only if it still holds the key (:26288-26293). Run (SR; on `34277ac` no step of it asks):

- SR.1, SR.2 and SR.3 are the states of SA.6c, SA.7d and SA.7f: the item on «=», disabled, or without a record, while
  «Zoom in (image)» holds G. «No» leaves the file as it was and the window open; a disabled item stays disabled,
  Shift+G included (SR.2n). «Yes» empties the file: G cycles the histogram, Shift+G backwards, «=» zooms.
- SR.4: a third function holds «=», the default key of «Zoom in (image)». The question says that «Zoom in (image)»
  «will revert to default (its default key = is currently used by another command)», and after «Yes» it has no key.
- SR.6, from the overview, the disabled row: «No» leaves the shortcut window open and active; «Yes» closes it, and the
  overview lists no row. Where the focus goes on Windows: Windows check owed.
- Nothing is asked for an item whose default key is free (SR.5), a missing function whose recorded default key is held
  (SR.7), or an item of context 3 whose key is held in context 2 only (SR.8b). Held in context 3, it asks (SR.8a).
- SA.6c and SA.7d now ask, and after the kit's «Yes» both functions are on their default keys, so SA.6d, SA.6e and
  SA.7f, which follow them, find nothing to restore; SR.3 runs the state of SA.7f on its own. The rest of SA, and SB,
  SC, SI, UC and VC, run as on `34277ac`.

---

## 7. The overview cannot remove a disabled key

`BtnLVcustomKBDies()` :61379-61396, `PanelCustomKeysMiniManager()` :61368-61373

The overview lists three kinds of dead key, each with «{Disabled}» in its last column: a disable line («= |
Zoom in (image) | \Image view | {Disabled}»), a dead-key line («Ctrl+F3 | ALL | \ANYWHERE | {Disabled}») and
a dead marker («G | generic | anywhere | {Disabled}»). Its double-click handler skips every entry that begins
with «?» (:61390), and the panel has no button, key or menu item for the selected row.

Run (VC.1 to VC.3, one row of each kind, every action the panel offers; the keys file read after each):

| Action on the row | A disable line | A dead-key line | A dead marker |
|-------------------|----------------|-----------------|---------------|
| Double-click | nothing | nothing | nothing |
| F2, Delete, Backspace, Space | nothing | nothing | nothing |
| Right-click | nothing, no menu | nothing, no menu | nothing, no menu |
| Menu key | the panels' general menu, 12 items, none about keys | the same | the same |
| Enter | the overview closes, Quick search opens with its whole list | the same | the same |
| «Customize», the row selected | the same as Enter: the row is not carried over (VC.4) | the same (read) | the same (read) |

The file was the same after all of it. No message is shown for any of them. «Customize» was run with the
disable line selected; the button takes nothing from the list (:61372), so the other two cells are read.

What does remove them (run, VC.5):

- **A dead marker** goes with the key line of its function. In the overview, a double-click on that
  function's own row opens the shortcut window, and «Restore» there removes both rows (VC.5a). The marker's
  row does not say which function that is (finding 16).
- **A disable line** is removed only from Quick search: the item is searched for by name, F2 opens its window,
  and «Restore» removes the line (VC.5b). From a window opened by the overview «Disable» is greyed out, so a
  disable line can be neither made nor removed there.
- **A dead-key line** is removed by «Restore» on the item whose hint is that key, in Quick search (SB.6e), or
  by giving the key to any item and restoring that item (VC.5c-d). For a key that no item shows, only the
  second way exists (finding 8).

**Status at `2952295`: fixed in part in `5635f97`.** The overview lists two kinds of row besides a custom key: a disabled
function, «= {Disabled} | Zoom in (image) | \Image view | MenuChangeImgZoomPlus()», and a function that does not exist,
«Ctrl+F7 | Old item | \Old menu | NoSuchFunctionQpv() {Missing}» (VC.0). A double-click on either opens the shortcut
window on that function and context, and «Restore» there removes the row (VC.5a, VC.5b). «Disable» works in that window
too, also for another context than the current one (VC.5c). The rest of the table stands (VC.1-VC.4): F2, Delete,
Backspace, Space and a right-click do nothing on a row, the Menu key shows the panels' general menu, and Enter and
«Customize» close the overview and open Quick search with its whole list.

---

## 8. «Disable» on a custom key can leave the key dead for another function

`MenuDisableKbdShortcut()` :26039-26049, `MenuRestoreDefaultKBD()` :26091-26095,
`restoreDefaultCustomUserKbds()` :39306-39307

When «Disable» removes a custom key that the default dispatcher runs something for in the current state, it
writes a dead-key line on it (:26045-26047), so the key keeps doing nothing. «Restore» removes a dead-key
line only for the item whose default key it is, and only when the item's row shows no key (:26091-26093).

Run:

- **SB.6**: «Zoom in (image)» gets G, then «Disable» on it. The file holds a disable line for its default key
  «=» and `G▪?_generic▪ALL▪\ANYWHERE▪2▪G▪G`. «Cycle histogram modes», never touched, has no key. «Restore» on
  «Zoom in (image)» gives «=» back and leaves G dead (SB.6c). On «Cycle histogram modes», «Disable» says
  «already disabled»; its «Restore» removes the line and G works (SB.6e).
- **SB.8**: the same with «Show toolbar tooltips», an item with no default key: G given to it, then
  «Disable». «Restore» on it changes nothing (SB.8f), and G stays dead for «Cycle histogram modes».
- **SB.7**: «Cycle histogram modes» is on Ctrl+F9 while G is dead by such a line. The first «Restore» removes
  Ctrl+F9 and leaves the item with no key (SB.7d); the second removes the dead-key line (SB.7e).
- **SH.4**, the state decides: the same two actions at the welcome screen, G given to «Show toolbar tooltips»
  and then «Disable», write no dead-key line, as G runs nothing there: the file holds no line on G afterwards
  (SH.4b). So G is free again in the image view (read), where the same two actions leave it dead (SB.8e).
- **VC.6**, a key no item shows: the arrow Right runs «Next image» by default, and no menu item has Right as
  its hint. Right given to «Show toolbar tooltips», then «Disable»: the file holds
  `Right▪?_generic▪ALL▪\ANYWHERE▪2▪Right▪Right`, and Right does nothing. «Restore» on «Show toolbar
  tooltips» changes nothing (VC.6c); «Restore» on «Next image in index», whose hint is Page down, changes
  nothing (VC.6d). The overview lists «Right | ALL | \ANYWHERE | {Disabled}» and cannot act on it (finding
  7). Right works again only after it is given to an item once more and that item is restored (VC.6f).

In the exploration, 62 of the 626 keys files hold a dead-key line.

**Status at `2952295`: fixed in `5635f97`.** «Disable» writes no line for a key, so a key it frees goes back to its
default function, whatever the state. Run: SB.6b, «Disable» on «Zoom in (image)», on G, gives G back to «Cycle histogram
modes» and stops «=»; SB.8e, the same through «Show toolbar tooltips», which has no default key: its custom key is
removed, and G cycles the histogram again; VC.6b, Right, given to «Show toolbar tooltips» and disabled there, runs
`NextPicture()` again. SB.7d: one «Restore» suffices.

---

## 9. A custom key calls its function with no argument

`KeyboardResponder()` :944, `processDefaultKbdCombos()` :1524-1539, :1388, :1913, :1181, `ToggleImgFX()`
:11401-11404, `ToggleImgColorDepth()` :11347-11350, `RandomPicture()` :40023

A custom key runs `%thisu%()`. Seven default keys of the image view pass an argument to a function that a
menu item also names (HA): F and Q a direction, G, T and E a word that asks for the quick-action bar,
Backspace and Shift+Backspace the word «key». A custom key behaves as a click on the menu item does, which
passes its label, and not as the default key does.

Run:

- **SD.1**: with F, `imgFxMode` goes 1, 2, 4, 5. «Cycle colour display modes» moved to Ctrl+F9: 5, 4, 2, 1.
  The function steps forwards only for a direction of 1 (:11401-11404). The call a click on the menu item
  makes steps backwards too (1 to 10).
- **SD.2**: with Q, `usrColorDepth` goes 1, 2, 3, 4; with «Cycle simulated colour depths» on Ctrl+F9: 4, 3,
  2, 1 (:11347-11350).
- **SF**: «Next random image» on an edited image. Shift+Backspace does nothing (:40023); the custom key
  reaches the save question («The currently modified image is about to be discarded…»). The run ends at
  that question.
- **SD.3**: G shows the quick-action bar «Histogram options». A custom key on «Cycle histogram modes», on
  «Cycle adapt to window modes» or on «Selection area» does not ask for the bar (read: :74764, :10951,
  :85325).

**Status at `2952295`: open.** The custom key still runs `%thisu%()` (:942), and `ToggleImgFX()` and
`ToggleImgColorDepth()` are unchanged. Run again (SD): with Ctrl+F9 on «Cycle colour display modes», `imgFxMode` goes 5,
4, 2, 1, where F gives 1, 2, 4, 5; on «Cycle simulated colour depths», 4, 3, 2, 1, where Q gives 1, 2, 3, 4.

**The functions it affects** (added later on 2026-12-01; lines at `0c3ecaf`). A function counts when a menu item names
it, so that a custom key can hold it; when the default dispatcher passes it an argument for that item's default key; and
when a call with no argument, as a custom key makes (:942), acts otherwise. The dispatcher passes an argument to 29
functions; menu items name 11 of them, leaving out the menus of the folders tree, the omnibox and the panels, as custom
keys never touch them; 7 are affected. Each row was read; the last column names the runs above.

**Total: 7 functions**, one default key each.

| Function | Menu item (default key) | The default key runs | With no argument | Checked |
|----------|-------------------------|----------------------|------------------|---------|
| `ToggleImgFX()` :11388 | «Cycle colour display modes» (F) | `ToggleImgFX(1)` :1523 | steps backwards, as Shift+F does (:11399) | run (SD.1) |
| `ToggleImgColorDepth()` :11331 | «Cycle simulated colour depths» (Q) | `ToggleImgColorDepth(1)` :1538 | steps backwards, as Shift+Q does (:11345) | run (SD.2) |
| `ToggleImgHistogram()` :75035 | «Cycle histogram modes» (G) | `ToggleImgHistogram(1, "bar")` :1387 | steps forwards too, but shows no quick-action bar «Histogram options» (:75062) | read (SD.3) |
| `ToggleImageSizingMode()` :10854 | «Cycle adapt to window modes» (T) | `ToggleImageSizingMode("bar")` :1912 | in the image view, no quick-action bar «Fit options» (:10949); in the thumbnails both call `ToggleThumbsAratio()` (:10859) | read (SD.3) |
| `ToggleEditImgSelection()` :85550 | «Show selection area», «Show selection», «Selection area» (E) | `ToggleEditImgSelection("key")` :1180, :1186 | no quick-action bar «Cycle shapes», «Select all», «Options» (:85623), and a selection area wholly outside the view is not brought into it (:85626) | read (SD.3) |
| `PrevRandyPicture()` :40321 | «Previous random image» (Backspace) | `PrevRandyPicture("key")` :1940 | on a modified image with two undo levels or more, Backspace does nothing, while this call goes on to the question «The currently modified image is about to be discarded…» (:40322) | read |
| `RandomPicture()` :40305 | «Next random image» (Shift+Backspace) | `RandomPicture("key")` :1944 | as in the row above (:40307), and the slideshow timer is not reset (:40311) | run (SF) |

Checked and not affected (read):

- `NextPicture()` and `PreviousPicture()`, «Next» and «Previous» (Page down, Page up): those keys call them with no
  argument (:2162, :2181). Only Ctrl+wheel and the arrow keys pass one (:2101, :2108, :2123, :2141), and no item shows
  those keys.
- `moveMarkedEntryNow()`, «Mark entry to reorder» and «Move marked entry to focused index» (X): X passes
  `currentFileIndex` (:2041), which the function takes anyway when given nothing (:42769-42770); both calls swap the
  entries. Shift+X passes «move» (:2054), but no item shows Shift+X.
- `OpenQPVfileFolder()`, «Open the containing folder in QPV» (Alt+E, in the thumbnails): Alt+E passes «fromKey»
  (:1199), with which the function does nothing when the file's folder is the list already open (:2835-2836). In that
  state the item is greyed (:70366-70367, :71120-71121), and a custom key runs only a function the menus offer
  (`testFuncIsInMenus()` :43731, which builds the main menu with one such item, :72456-72460, and the second menu with
  none). So the custom key does nothing there either.

The other 18 functions the dispatcher passes an argument to are named by no menu item, so no custom key can hold them.
Shift+F, Shift+Q and Shift+G pass -1 to the functions of the first three rows, but no item shows them; they are not
counted.

**Status at `48a4a1e`: fixed** by Marius's `3a9b2a4`, `743453d` and `48a4a1e` (read; nothing was run). A custom key now
does what the item's default key does:

- four items and their default keys call the same new function, which takes no argument and makes the default key's
  call: «Cycle colour display modes» and F, `MenuToggleImgFX()` :71603, which calls `ToggleImgFX(1)`; «Cycle simulated
  colour depths» and Q, `MenuToggleImgColorDepth()` :71558; «Cycle adapt to window modes» and T,
  `MenuToggleImageSizingMode()` :70623; the selection area's items and E, `MenuToggleEditImgSelection()` :68674 (the
  keys: :1523, :1538, :1912, :1180, :1186);
- «Cycle histogram modes» calls `MenuToggleImgHistogram()` :71510, which makes G's call, `ToggleImgHistogram(1, "bar")`;
  G itself still calls `ToggleImgHistogram()` (:1387);
- `RandomPicture()` :40304 and `PrevRandyPicture()` :40316 take no argument. Their keys, their menu items and their
  other callers stop on an unsaved change in the image view (:40305, :40317), and never in the thumbnails. A click on
  the items used to go on to the question about discarding the changes.

The search above, repeated: the default dispatcher passes an argument to 25 functions, and menu items name 4 of them,
the four checked and not affected.

What else changed (read):

- a click on «Cycle colour display modes» or «Cycle simulated colour depths» steps forwards; a click on «Cycle histogram
  modes», «Cycle adapt to window modes» or a selection area item shows its quick-action bar, as the key does, and so
  does a right-click on the toolbar's selection and loupe buttons (:106638, :106650);
- as G calls a function of another name than its item, «Cycle histogram modes» is now a case of finding 18: «Disable» on
  it, or a new key for it, leaves G working, while the menus show no G. Before `3a9b2a4`, «Disable» stopped G and
  Shift+G, and a new key stopped G;
- «Disable» on «Cycle colour display modes» or «Cycle simulated colour depths» stops F or Q, but no longer Shift+F or
  Shift+Q, which call the old functions (:1527, :1531);
- a record saved before `3a9b2a4` for one of the five items stays under the old function, which no menu item names now:
  its custom key does nothing; F, Q, T and E work again, while G stays stopped and the menu shows it.

---

## 10. A custom key wins where its function is not offered

`KeyboardResponder()` :930-945, `testFuncIsInMenus()` :43447, `defineKBDcontexts()` :26377

The image view and the welcome screen are one context. A key given in the image view to a function that needs
an image has an entry at the welcome screen too. There the function is not in the menus, so nothing runs
(:943), and the dispatch has already ended (:930): the key's default function is not tried.

Run (SC.6): Ctrl+O given to «Cycle histogram modes» in the image view. At the welcome screen Ctrl+O does
nothing, where it opens the file dialog by default (SC.6c, SC.6d).

The other contexts keep their own keys, as the text of the shortcut window says: with Page down moved in the
image view, Page down still pages in the thumbnails and Ctrl+F9 does nothing there (SE.4); a key made under
the brush panel works under it and not in the image view (UC.2).

**Status at `2952295`: fixed in `5635f97`.** A custom key whose function is not offered falls back to the default
dispatcher (:931-948). Run (SC.6): with Ctrl+O on «Cycle histogram modes», Ctrl+O opens the file dialog at the welcome
screen (SC.6c), and still runs the custom key in the image view (SC.6a).

---

## 11. Shift with a digit is refused on an item whose default key is that digit

`BtnApplyNewKbdShortcut()` :26230, `loadCustomUserKbds()` :39235

«Apply» compares the new key with the item's default key by `=`, which AutoHotkey makes a comparison of
numbers when both sides look like numbers. The key names of Shift with a digit are `+9` and `+00.1`, and they
equal `9` and `00.1`.

Run (SC.1): «Rotate by -5° (image)», default key 9, with Shift+9: nothing is written and no message is shown
(SC.1a). «Rotate by +5° (image)», default key 0, with Shift+0: the same (SC.1b). Ctrl+9 is accepted (SC.1c).
The control: Shift+G is accepted on «Cycle histogram modes», whose default key is G (SH.0).

The loader makes the same comparison (:39235): a line that gives Shift+9 to the item whose default key is 9,
written by hand, gets no dead marker, and both keys run the function (SC.1g).

**Status at `2952295`: fixed in `5635f97`.** Keys are compared as text (`CustomKbdKey_Eq()` :26026). Run (SC.1): Shift+9
and Shift+0 are accepted on the two rotations, and 9 and 0 then do nothing (SC.1a, SC.1b); the line written by hand,
in the new format, gives Shift+9 alone (SC.1g).

---

## 12. The guard against Escape is bypassed on «Restart»; combinations that never arrive are accepted

`BtnApplyNewKbdShortcut()` :26179-26188, `processHumanKkbdName()` :26105, :26133,
`ProcessCriticalKeys()` lib :2580, `uiWM_KEYDOWN()` lib :2625-2630

«Apply» refuses Escape alone, with Ctrl, and with all three modifiers («WARNING: Illegal shortcut defined.»,
SC.3b-d). The test reads the text of the key list (:26181). For an item whose hint says «Esc», the list's
first entry is «Esc», and the test for «escape» does not match; the name is turned into «Escape» only after
the test (:26187-26188).

Run (SC.2): the window on «Restart», hint Shift+Esc, opens with «Esc» and Shift ticked. With Shift unticked,
«Apply» is accepted and writes `Escape▪restartAppu▪Restart▪…`. «Restart» then shows Escape, and «Exit» loses
its hint. A real Escape never reaches the custom keys: `ProcessCriticalKeys()` hands it to the closing
routine first (lib :2580, read), so Escape still closes, and «Restart» has no key that works, its Shift+Esc
being dead by its marker.

Accepted by «Apply», written to the file, and never delivered to the dispatcher (the acceptance is run, SC.3;
the rest is read):

- Alt+F4 (SC.3j): taken by `ProcessCriticalKeys()` as a request to close (lib :2580);
- Alt+Space (SC.3k): taken by `uiWM_KEYDOWN()` for the window's menu (lib :2625-2630);
- Alt+Tab, Alt+Escape, Shift+Alt+Escape and Ctrl+Shift+Escape (SC.3g-i, SC.3l): Windows keeps them;
- Shift with «Numpad .» (SC.3m): with Num Lock on, Windows sends Delete for it. Shift with a numpad digit is
  refused for that reason («WARNING: Numpad digits with Shift are not supported.», SC.3e), by the position of
  the digit in the list (:26183). The item's own key stands first in the list, so an item on Ctrl+Numpad 5
  accepts Shift+Ctrl+Numpad 5 (SC.3p).

**Status at `2952295`: fixed in `5635f97`.** `CustomKbdKey_Validate()` (:26141-26162) checks the key after it is spelt
out. Run (SC.2, SC.3): «Restart» with Shift unticked is refused («Illegal shortcut defined»); so are Escape alone, with
Ctrl, with Alt, with Alt and Shift, with Ctrl and Shift, with all three, and Alt+F4, Alt+Space, Alt+Tab; Shift with a
numpad digit or «Numpad .» is refused with its own message, also on an item on Ctrl+Numpad 5 (SC.3p). Shift+Escape and
Ctrl+Alt+Escape are accepted, as the validator means. Ctrl+Alt+Tab, Ctrl+Alt+F4 and Shift+Alt+F4 are accepted as well
(SC.3s-u): `ProcessCriticalKeys()` lets them through (lib :2580); whether Windows delivers them is a Windows check owed.

---

## 13. A line whose function no longer exists kills two keys

`loadCustomUserKbds()` :39230-39241, `KeyboardResponder()` :930-932

The loader does not test whether a line's function exists. Its key gets an entry, which ends the dispatch and
runs nothing; its default key gets a dead marker. Function names change between versions
(interface-merge-renamed-functions-2026-09-01.md lists a number of them), and a keys file outlives them.

Run (SC.4): a line `^F9▪NoSuchFunctionQpv▪Old item▪\Old menu▪2▪G▪Ctrl+F9`. Ctrl+F9 does nothing, G does
nothing, and «Cycle histogram modes» shows no key. The overview lists «Ctrl+F7 | Old item | \Old menu |
NoSuchFunctionQpv()» for such a line (VA.2). A double-click on it opens the shortcut window on «Old item»,
where «Restore» removes the line (VA.3e); the window shows the line's key as the item's default key.

**Status at `2952295`: fixed in `5635f97`.** A record whose function does not exist goes to `kbdOrphans` and gives no key
(:39466-39470). Run: SC.4, Ctrl+F9 for `NoSuchFunctionQpv` does nothing, and G still cycles the histogram; the overview
lists the record as «… NoSuchFunctionQpv() {Missing}», and «Restore» in the window its double-click opens removes it
(VC.5b). «Apply» and «Disable» there refuse with «This function no longer exists. Use Restore to remove it.» (read,
:26301-26302, :26403-26404).

**At `b8c6a7d`** (decision 21): a block is not bound to a function, so a `[Blocked.N]` line whose function no longer
exists blocks its key. F4 then does nothing, and the overview lists «F4 {Disabled} | Old item | \Old menu |
NoSuchFunctionQpv() {Missing}» (RB.9c). An old `disable` line of such a function is read as a block likewise (read,
:39557). «Restore» in the window that row's double-click opens lifts the block (RM.3). A custom key of a missing
function still gives no key, and since `85c3362` its row's «Restore» lifts no block another item made (RM.1, RM.2, finding
18).

---

## 14. The keys file changed by a second QPV: «Apply» removes another function's key

`BtnApplyNewKbdShortcut()` :26210-26228, `MenuDisableKbdShortcut()` :26049, `loadCustomUserKbds()` :39231,
`updateCustomUserKbds()` :39267-39277

«Apply» and «Disable» remove a line by its number, as the table recorded it when the file was last loaded
(:26214, :26221, :26049). `updateCustomUserKbds()` reads the file anew and skips that number (:39269). The
table is not loaded again when the shortcut window opens. A second QPV, opened by «New instance», shares the
keys file; once it has changed the file, the numbers of the first are those of other lines.

Run (SI.4): three keys, on lines 1 to 3. The first line is then removed from the file behind the application,
as a second QPV would do it by «Restore». The first QPV still lists Ctrl+F9 beside «Cycle histogram modes»;
«Apply» with Ctrl+F6 on it removes line 1 of the file as it now is, the Ctrl+F8 of «Zoom in (image)».

**Status at `2952295`: fixed in `5635f97`.** «Apply», «Disable» and «Restore» read the file again before they change it
(:26316-26317, :26206-26207, :26250-26251), and records are found by function, not by line. Run (SI.4, SI.5): after the
key of «Cycle histogram modes» was removed behind the application, «Apply» with Ctrl+F6 keeps the keys of the two other
items; after the other instance moved «Zoom in (image)» to Ctrl+F5, «Disable» on «Show toolbar tooltips» keeps that move.
Until such an action, the first QPV still runs the keys it last read: Ctrl+F9 still cycled the histogram (SI.4).

---

## 15. The shortcut window by keyboard

`PanelDefineKbdShortcut()` :26602-26621, `GuiAddEdit()` :26626

- **Four invisible fields take the focus.** The window keeps its item in four read-only edit fields of one
  pixel (:26603-26606). They are tab stops (UA.1, controls 4 to 7). Tab from «Cancel» goes to the visible
  field with the item's name, then into the hidden ones, which hold text such as
  «ToggleImgHistogram▪Cycle histogram modes▪\Interface\Show histogram▪2» (UB.1, focus 10 to 13), and only
  then back to the key list. A screen reader would read them out (read).
- **The text that names the context takes the focus too** (UB.1, focus 5; `+TabStop`, :26616), and no key
  opens its help: only a click does (UB.5). Windows check owed.
- **A letter typed while a tick box or a button has the focus presses the button of that letter**, as in any
  dialog. With the focus on «Shift»: «d» ran «Disable», «r» ran «Restore» and removed the item's Ctrl+F9,
  «a» ran «Apply», «c» ran «Cancel» (UB.3). In a window made for choosing a key, D, R, A and C are likely
  keys to type, and «Restore» and «Disable» act at once, with no question. In the key list itself a letter
  selects a key (UB.2). Windows check owed.

Tab order, Space on a tick box, Enter, Escape, the title bar's «X», Alt with a button's letter, and the click
on the context text work as expected (UB.1, UB.2, UB.4, UB.5, UA.3, UA.4). The window opens with the same
controls in large fonts and in dark mode (UD.1). A right-click on a control, or on the window's own surface,
runs `SettingsToolTips()`, which describes the control, as in the settings panels; the window stays open and
nothing is written (UE).

**Corrected on 2026-12-01:** «no key opens its help» was read, not run. Space posted to the context text, with the focus
on it, opens the help box, at `3c52b81` (UB5x) as at `2952295` (UB5). No step of QPV's key handling was found that runs a
control's g-label on Space: the branch for Space in the other windows calls `highlightActiveCtrl()` (:875-876), which
only draws a halo (read). It may come from Wine's dialog handling. Windows check owed.

**Status at `2952295`: fixed in part in `5635f97`.** The item is kept in `kbdDefineState` (:26701), and the four hidden
fields are gone: the window has 13 controls, and Tab goes from the key list through the three tick boxes, the context
text, the four buttons and the field with the item's name (UB.0, UB.1). A letter typed while a tick box has the focus
still presses the button of that letter (UB.3): with the focus on «Shift», «d» disabled the item, «r» removed its
Ctrl+F9, «a» applied, «c» cancelled. The buttons still carry `&Apply`, `&Restore`, `&Disable`, `&Cancel`
(:26719-26722). Windows check owed.

---

## 16. The overview: other points

`PanelCustomKeysMiniManager()` :61366-61376, `BtnLVcustomKBDies()` :61379-61396, `updateUIKeysListManager()`
:61405-61414, `ToggleLargeUIfonts()` :74590-74594, `ToggleDarkModus()` :74620, `createSettingsGUI()`
:28120-28123

- **The rows of dead keys do not name the function.** A function moved off G leaves the row «G | generic |
  anywhere | {Disabled}» (SA.1a); a dead-key line reads «G | ALL | \ANYWHERE | {Disabled}» (SB.6b). The last
  column prints «{Disabled}» in place of the name the entry holds (:61412).
- **Enter on a selected row closes the overview and opens Quick search with its whole list** (VB.5, 283
  rows, an empty field), also on the row of a key line. «Customize» is the default button (:61372), and it
  carries nothing from the row (VB.6). F2, Delete and Space do nothing in the list (VB.5); a right-click on a
  row does nothing, and the Menu key shows the panels' general menu (VB.4).
- **A double-click under the last row opens the focused row** (VA.3f).
- **A key line hidden by a later line on the same key is not listed** (finding 2): the list is read from the
  table by key (:61405).
- **The keys of the context «Unknown» are never listed** (VA.2, finding 4).
- **«Large UI fonts» and «Dark mode UI», the two toggles of the panel's menu, forget the chosen context.**
  Each closes the panel and opens it again (:74590-74594). With «Paint brush tools» chosen, the panel comes
  back on «Image view / welcome screen» (UD.1).
- **Opened while a tool panel is open, the overview closes the tool with no question** (UD.2, the brush
  panel), as every regular panel does (:28120-28123), and the tool does not come back when the overview
  closes.

The lists of the five contexts, the sorting by a click on a header, the context list by keyboard, the
double-click on a key line after a sort, «Apply», «Restore» and Escape in the window it opens, «Cancel»,
Escape, the title bar's «X», «Customize» and the question asked while custom keys are off work as expected
(VA.1, VA.2, VA.3a, VA.4, VB.1-VB.3, VB.6, VB.7).

**Status at `2952295`: fixed in part in `5635f97`.** Run (VC, UD, SG):

- Fixed: each row names its function and item, also for a disabled function and a missing one (VC.0); no row stands
  for a key that no function holds, and no key line is hidden by another.
- Still so: Enter on a row closes the overview and opens Quick search with its whole list (VC.1-VC.3); the keys of
  the context «Unknown» are never listed (SG.2, finding 4); after «Large UI fonts» and «Dark mode UI» the overview comes
  back on «Image view / welcome screen» instead of «Paint brush tools» (UD.1; `lp := defineKBDcontexts(0)`, :61621); the
  overview, asked for under the brush panel, closes the tool (UD.2).
- A double-click under the last row still opens the focused row (VA.3f, run again: row 1 focused, nothing selected).
  The handler returns when `A_EventInfo` is 0 (:61636), but for a double-click AutoHotkey sets it to the focused row,
  so the test does not tell the empty space from a row.

---

## 17. A write that fails is not reported by «Apply», nor by «Disable» on a default key

`BtnApplyNewKbdShortcut()` :26226, :26241, :26268, :26276, `MenuDisableKbdShortcut()` :26050-26051, :26062,
`MenuRestoreDefaultKBD()` :26096-26097, `updateCustomUserKbds()` :39279-39294

`updateCustomUserKbds()` returns 0 when the file cannot be written (:39292-39294). «Disable» on a custom key
and «Restore» show «ERROR: Failed to update the custom keyboard settings file» then (:26050-26051,
:26096-26097). «Apply» drops the answer at its three calls and does not test its own `FileAppend` (:26276);
«Disable» on a default key does not test its `FileAppend` either (:26062).

Run (UC.3, the keys file made read-only): «Apply» with a new key, on an item with no custom key and on one
with a custom key, and «Disable» on a default key, each close the window, leave the file as it was and show
no message (UC.3a-c). «Disable» on a custom key and «Restore» show the error (UC.3d-e).

The file is rewritten by deleting it and writing it again (:39279, :39292): a write that fails after the
delete has succeeded loses every key (read).

**Status at `2952295`: fixed in `5635f97`.** `CustomKbdStore_Save()` returns 0 for a read-only file, a file it cannot
open, a short write or a failed rename (:39500-39560), and every caller then shows «ERROR: Failed to update the custom
keyboard settings file» and reads the file again. Run (UC.3, the file read-only): «Apply» on an item with no custom key
and on one with a custom key show the error and keep the shortcut window open (UC.3a, UC.3b); «Disable» on a default
key, «Disable» on a custom key and «Restore» show it too (UC.3c-e); the file and the keys stay as they were. The new
file is written to `quick-picto-viewer-custom-kbd.ini.tmp` and moved over the old one by `MoveFileExW` (:39551), so a
failed write keeps the old file (read).

---

## 18. «Disable» and a change of key leave a default key working when it runs a function of another name

Found on 2026-12-01, new in `5635f97`. `processDefaultKbdCombos()` :2302, `CustomKbdStore_IsDefaultSuppressed()`
:39332-39341, `kMenu()` :72608-72619

A record is kept under the function of the menu item, and a default key stops only when the function the default
dispatcher finds for that key has a record (:2302). Many menu items call a function of another name than the one
their key runs: «Show folders tree panel» calls `MenuPanelFoldersTree()`, while F4 runs `PanelFoldersTree()`. For
them «Disable» stops nothing, and a new key leaves the old one working as well. Meanwhile `kMenu()` takes the hint away
from the item, as it has a record (:72608-72619), and Quick search shows no key for it.

Run (RG, at `2952295`; RGx, the same actions at `3c52b81`):

| Action | `2952295` | `3c52b81` |
|--------|-----------|-----------|
| «Disable» on «Show folders tree panel», then F4 | `PanelFoldersTree()`; the item shows no key (RG.1a) | nothing |
| Ctrl+F9 for «Show folders tree panel», then F4 | `PanelFoldersTree()`, and Ctrl+F9 runs the item (RG.1b) | nothing |
| «Disable» on «Keyboard shortcuts», then F1 | `showQuickHelp()` (RG.2) | nothing |
| «Disable» on «Select file», then Tab | `mainWinTabResponse()` (RG.3) | nothing |
| Thumbnails: «Disable» on «Next page image index», then Page down | `ThumbsNavigator()` (RG.4a) | nothing |
| Thumbnails: Ctrl+F9 for «First image in index», then Home | `ThumbsNavigator()` (RG.4b) | nothing |
| Fill panel: «Disable» on «Align selection: Top», then Ctrl+Numpad 8 | `alignImgSelection()` (RG.5a) | nothing |

The audit's index of items and hints (HA, five states) has 30 such items, leaving out the five shared keys of
finding 1, the three items on Escape, and the hints «Seen in passing» lists as wrong. The seven of the table were
run; for the others it follows from that index and from :2302 (read):

- the six «Align selection» items under the tool panels;
- the thumbnails' navigation: «First image in index», «Last image in index», «Next page image index», «Previous page
  image index», «Select to first in index», «Select to last in index», «Next sibling folder», «Previous sibling
  folder», «Open child folder», «Open parent folder», «Open file in a new QPV instance»;
- «Show folders tree panel», «Keyboard shortcuts», «Select file», «Main menu», «Folders explorer menu for active file»,
  «Add/remove current image to favourites», «Cycle selection types», «Lock aspect ratio to Active selection», «Rotate
  by +1° (image)», «Rotate by -1° (image)», and the three items on Enter that switch the view.

The question «Apply» asks names such a key's function in place of an item for the same reason (small thing l).

**Fixed in part in `b8c6a7d`** (decision 21). «Disable» blocks the item's default key in the context, for every function,
and every item whose hint it is loses the hint. A change of key is left as it was, by Marius's choice: F4 still opens
the tree after «Show folders tree panel» moves to Ctrl+F9 (RB.3), and Home still runs in the thumbnails after «First
image in index» moves (RB.11d). Run (RB):

| Action | `48a4a1e` | The fix |
|--------|-----------|---------|
| «Disable» on «Show folders tree panel», then F4, Shift+F4 and F3 | F4 runs `PanelFoldersTree()` (RB.1a), also when it arrives as a key message (RK.1), while the tooltip of the toolbar's tree button shows no «F4» | F4 does nothing, as a key message too; Shift+F4 and F3 run; the tooltip shows no «F4» |
| «Disable» on «Keyboard shortcuts» and on «Select file», then F1 and Tab | `showQuickHelp()`, `mainWinTabResponse()` (RB.1c) | nothing |
| «Disable» on «Cycle histogram modes», then G and Shift+G | both cycle (RB.2a) | G does nothing; Shift+G cycles backwards (small thing e) |
| Thumbnails: «Disable» on «Next page image index», then Page down, Page up and Home | all three run (RB.11c) | Page down does nothing; Page up and Home run; F4, blocked in the image view only, opens the tree (RB.11b) |
| Fill panel: «Disable» on «Align selection: Top», then Ctrl+Numpad 8 and Ctrl+Numpad 2 | both align (RB.12a) | Ctrl+Numpad 8 does nothing |

The rest of RB, on the fix:

- RB.4: with F4 blocked, «Apply» with F4 on «Keyboard shortcuts» asks «The shortcut F4 is currently disabled in this
  context by: Show folders tree panel … Assign F4 to "Keyboard shortcuts" instead?». «No» changes nothing and leaves
  the window open; «Yes» gives F4 to the item and lifts the block.
- RB.5: with F4 a custom key of «Keyboard shortcuts», «Disable» on «Show folders tree panel» asks «… Disable F4 in
  this context? "Keyboard shortcuts" will revert to its default shortcut (F1).». «No» changes nothing; «Yes» blocks
  F4, and F1 is the other item's key again. At `48a4a1e` no question came, and F4 went on running the custom key.
- RB.6 and RB.7, on the shared key I (finding 1): «Disable» on «Image information and histogram HUD» blocks I for
  «Show viewport info-box» too, and both items lose the hint. «Disable» on the second warns «already disabled».
  «Restore» on it, or «Apply» with I, lifts the block without a question. «Apply» with F4 on «Show folders tree panel»
  lifts its own block in the same way.
- RB.8: a block and a custom key of the same item stand together. After «Disable», Ctrl+F9 given to «Show folders
  tree panel» works while F4 stays blocked; a second «Disable» removes Ctrl+F9 only, with no warning; «Restore»
  removes both.
- RB.9: a `disable` line of the earlier file blocks its key, and the next save writes it under `[Blocked.2]`. A block
  whose function no longer exists still blocks its key, and the overview marks its row «{Missing}». The overview of
  context 2 leaves out a block of context 1.
- RB.10: the overview lists «F4 {Disabled} | Show folders tree panel | \Navigation | MenuPanelFoldersTree()». A
  double-click opens the item's window, whose «Restore» lifts the block and empties the list.

A keys file written by `5635f97` to `48a4a1e` can hold a `disable` line and another function's custom key on the
same key: «Apply» took the key and left the line (SB.9b at `48a4a1e`). Such a file now gives a block under a custom
key: the custom key runs (SR.2n), and the block is back once that key goes (read, :932). The fix makes no such pair
itself.

Left as before (read):

- Keys handled before the default dispatcher are not blocked. Escape goes to `ProcessCriticalKeys()`, so «Disable» on
  «Exit» takes the hint away while Escape still ends the application.
- A blocked Alt+letter key goes to the menu bar, as a disabled one did (`forbiddenAltKeys()` :26603).
- A wrong hint («Seen in passing») blocks the key it names: «Disable» on «Rotate by +5° (image)» under the brush
  panel blocks 0, which sets the brush opacity there.

**Fixed in `85c3362`**: «Restore» on a «{Missing}» custom-key row lifted a block that another item had made on its key. With F4
blocked by «Disable» on «Show folders tree panel», «Restore» on the row of a missing function's custom key F4, whose
record has no default key, lifted the block: the window takes the custom key for the default key, as
`CustomKbd_ResolveDefaultKey()` falls back to the key shown (RM.1 at `b8c6a7d`). A missing function's record that names
F4 as its default key lifted it too (RM.2). On Marius's answer, «Restore» for a function that no longer exists now
lifts only a block that came from the same item (:26308): after RM.1 and RM.2, F4 stays blocked, and the row of a
missing function's own block is still lifted (RM.3).

---

## Menu items whose hint key runs a function of another name

Added on 2026-12-01, at `9d4a1ca`; the line numbers in this section are of that commit.

Each row pairs a menu item of the main window with the key its hint names, where the default dispatcher returns a
function of another name than the item's. The dispatcher is asked as the custom-key code asks it, with
`processDefaultKbdCombos(<key>, PVhwnd, 0, PVhwnd, 1, 1)` (:971), which returns the function without calling it. A
**pair** is one function of an item against one function of a key, with its arguments: an item listed in several menus
or states counts once, and an item whose key runs two functions in two states counts twice («Define alpha mask»). The
menus of the folders tree, the omnibox and the panels are left out, as custom keys never touch them.

**Total: 64 pairs.** 60 have a function in the dispatcher: 27 the same, 12 the same with a difference, 21 different. The
other 4 are on Escape, for which the dispatcher returns `dummy()`: 2 the same, 1 the same with a difference, and «Exit»,
which is the one or the other by view.

Finding 18's 30 items are among them. That count came from HA alone (five states, the main menu), and it left out the
shared keys of finding 1, Escape and the hints «Seen in passing» calls wrong; this section adds those, the menu bar,
six more states and the rows read.

How the rows were found:

- **Run** (batch FP, under headless Wine on the stock AutoHotkey 1.1.37.02): in eleven states the kit built the main
  menu, the second menu and the menus of the menu bar of that state, as Quick search builds them, and asked the dispatcher
  what each hint's key runs: 1,361 rows of an item in a menu and a state, in 217 of which the key runs another function or
  nothing.
- **Read**: every `kMenu()` call whose label, as written in the call, holds a hint was scanned for functions the
  dispatcher never returns (labels built in variables were not). That found the nine
  pairs marked «read» under States: eight in states the run did not build, whose rows name the state from the code that
  adds the item, and «100% (original size)», which only a menu on screen holds. A function the dispatcher returns in a
  state the run built, but not in one it skipped, is not covered.
- **Verdicts**: read, both functions at `9d4a1ca`, the key's function with the arguments the dispatcher gives it in the
  state of the row.

The states, as the tables name them: «image» the image view; «image+sel» with a selection area; «image+files» with the
eight files of the list selected; «thumbs» the thumbnails, in the view «IMAGE DETAILS» of the kit's settings
(`thumbsListViewMode=4`); «thumbs+files» with all eight selected; «welcome» the welcome screen; «fill», «transform» and
«brush» the image with that tool panel open, over a selection area for the first two; «vector» the pen tool;
«vector+points» with four points selected. The dispatcher does not test the view of the thumbnails, but some menu items
depend on it; the other views were not run.

A guard against fast repeats does not count as a difference. In a row of several items the keys follow the order of the
items, and «Key runs» shows the call of the first key of each function; the others differ from it only in an argument.

**The same (27 pairs):**

| Menu item | Key | Item calls | Key runs | States | Pairs | Note |
|-----------|-----|------------|----------|--------|-------|------|
| «Align selection: Top», «Bottom», «Left», «Right», «Centre horizontally», «Centre vertically» | Ctrl+Numpad 8, 2, 4, 6, 5, 0 | `alignImgSelectTop()` :85746, `alignImgSelectBottom()` :85750, `alignImgSelectLeft()` :85754, `alignImgSelectRight()` :85759, `alignImgSelectCenterH()` :85742, `alignImgSelectCenterV()` :85738 | `alignImgSelection("^Numpad8")` :85790 | image+sel, fill, transform | 6 | each item calls `alignImgSelection()` with its digit; the key passes «^Numpad» and the digit, and the function strips «^Numpad» (:85820) |
| «Folders explorer menu for active file» | Shift+F4 | `chainInvokerFoldersListMenu()` :70403 | `invokeFoldersListerMenu()` :74201 | image, image+sel, image+files, thumbs, thumbs+files | 1 | the item runs the key's function by a timer, 60 ms later |
| «First image in index», «Last image in index» | Home, End | `FirstPicture()` :4345, `LastPicture()` :4363 | `ThumbsNavigator("Home", "Home")` :25709 | thumbs, thumbs+files | 2 | `ThumbsNavigator()` calls the item's function; `thumbsSelector()` acts only when the second argument holds «+» |
| «Select to first in index», «Select to last in index» | Shift+Home, Shift+End | `MenuSelectHomeFiles()` :72107, `MenuSelectEndFiles()` :72103 | `ThumbsNavigator("Home", "+Home")` :25709 | thumbs, thumbs+files | 2 | the item makes the key's call |
| «Previous page image index», «Next page image index» | Page up, Page down | `MenuPrevThumbsPage()` :69996, `MenuNextThumbsPage()` :69992 | `ThumbsNavigator("PgUp", "PGUP")` :25709 | thumbs, thumbs+files | 2 | the item makes the key's call with «PgUp» as the second argument, which is only tested for «+» |
| «First selected», «Last selected»; in the menu bar and the files selection menu «First», «Last» | Ctrl+Home, Ctrl+End | `jumpToFilesSelBorderFirst()` :40475, `jumpToFilesSelBorderLast()` :40479 | `jumpToFilesSelBorder(-1)` :40483 | image+files, thumbs+files | 2 | the item makes the key's call |
| «Open child folder», «Open parent folder», «Next sibling folder», «Previous sibling folder» | Ctrl+Page down, Ctrl+Page up, Alt+Page down, Alt+Page up | `MenuFolderExplorerBreadDeeper()` :74363, `MenuFolderExplorerBreadHigher()` :74359, `MenuFolderExplorerNextSiblings()` :74367, `MenuFolderExplorerPrevSiblings()` :74371 | `FileExploreUpDownLevel(1)` :65965, `FileExploreSiblingsNav(1)` :66070 | thumbs, thumbs+files | 4 | the item makes the key's call (±1) |
| «Rotate by +1° (image)», «Rotate by -1° (image)» | Alt+0, Alt+9 | `MenuLIncVProtation()` :70416, `MenuLDecVProtation()` :70420 | `changeLittleImgRotationInVP(1)` :12319 | image, image+sel, image+files, fill, transform, brush | 2 | both call `changeImgRotationInVP(±1, 1)` |
| «List view», «Switch to IMAGE DETAILS list view», «Switch to image view» | Enter | `MenuDummyToggleThumbsMode()` :4565 | `ToggleThumbsMode()` :4808 | image, image+sel, image+files, thumbs, thumbs+files | 1 | the item sets `lastOtherWinClose` to 5, then makes the key's call |
| «Select file»; in the menu bar also «Deselect file» | Tab | `markThisFileNow()` :40442 | `mainWinTabResponse()` :2710 | image, image+sel, image+files, thumbs | 1 | outside a tool panel the key calls `markThisFileNow()`, behind a 200 ms guard |
| «Open file in a new QPV instance» | Ctrl+Enter | `SoloNewQPVinstance()` :2937 | `OpenWithNewQPVinstance()` :2941 | thumbs | 1 | with no file selected both open the focused file; with files selected the menu offers «Open files in new QPV instances», which is the key's function |
| «Cycle selection types» | Shift+E | `toggleEllipseSelection()` :74517 | `MenuCycleSelectionShapes()` :106283 | image+sel | 1 | with a selection area and no panel the key's function calls `toggleEllipseSelection()` |
| «Add/remove current image to favourites» | B | `ToggleImgFavourites()` :39869 | `KbdToggleImgFavourites()` :39865 | image, image+sel, image+files, thumbs, thumbs+files | 1 | the key calls `ToggleImgFavourites(0, 0, 1)`: a 550 ms guard against a repeat on the same image |
| «Cycle aspect ratios» | T | `ToggleThumbsAratio()` :5057 | `ToggleImageSizingMode("bar")` :10854 | the thumbnails as a grid, the view «THUMBNAILS» (`thumbsListViewMode=1`), read | 1 | in the thumbnails `ToggleImageSizingMode()` calls `ToggleThumbsAratio()` |

**The same, with a difference (12 pairs):** the same action, except in the case the note gives.

| Menu item | Key | Item calls | Key runs | States | Pairs | Note |
|-----------|-----|------------|----------|--------|-------|------|
| «Main menu» | AppsKey | `InitGuiContextForcedMenu()` :68325 | `InitGuiContextMenu("AppsKey")` :68329 | image, image+sel, image+files, thumbs, thumbs+files, welcome | 1 | both build the main menu (the item through `InitGuiContextMenu("forced")`); with the pointer on a handle of the selection area, the key opens the selection's menu instead |
| «Show folders tree panel» | F4 | `MenuPanelFoldersTree()` :30786 | `PanelFoldersTree()` :30793 | image, image+sel, image+files, thumbs, thumbs+files, welcome | 1 | while the tree is open the item closes it, and the key shows it again |
| «Select all points» (menu bar) | Ctrl+A | `MenuSelAllVectorPoints()` :7035 | `tlbrSelAllVectorPoints()` :106143 | vector, vector+points | 1 | while points are selected the key deselects them |
| «Lock aspect ratio to: Active selection» | Ctrl+Shift+A | `MenuSetLockSelRatioSelu()` :72876 | `toggleImgSelectLockedRatio()` :74591 | image+sel, fill, transform | 1 | the item always sets the lock to the current ratio (2); the key switches between 2 and none (1), so on a locked ratio it unlocks |
| «Create selection area» | E | `newImgSelection()` :86079 | `ToggleEditImgSelection("key")` :85550 | image | 1 | the item resets the position, rotation and cavity of the selection area first; the key brings back the previous selection area |
| «Search index» | F3 | `PanelSearchIndex()` :48486 | `MenuSearchNextIndex()` :68672 | image, image+files, thumbs, thumbs+files | 1 | the key calls `searchNextIndex(1)`, which opens the item's panel only while no search text is set; after a search it goes to the next match |
| «Display the files list map now» | W | `MenuDrawFilesListMap()` :5425 | `invokeFilesListMapNow()` :5406 | thumbs, thumbs+files; the key's function read | 1 | the item runs the key's function by a timer; the key runs nothing with 10 files or fewer (:987), as in the kit's list of 8 |
| «Undo file action» (main menu and the menu of a file) | Ctrl+Z | `MenuFileUndoAction()` :96143, `BtnUndoSingleFileAct()` :95834 | `ImgUndoAction()` :17123 | after a file action, read | 2 | both items call `corefileUndoAction()`; the key undoes the image's edits when there are some, and opens the panel for several files when files are selected |
| «Change dupes filter threshold» (menu bar), «Change filter threshold» | Ctrl+F | `PanelChangeHamDistThreshold()` :47713 | `PanelEnableFilesFilter()` :33284 | a list of duplicates filtered by distance, read | 1 | in that state the key shows a warning and opens the item's panel 50 ms later |
| «Toggle colours for 2 seconds» | Shift+\ | `MenuToggleColorAdjustments()` :11536 | `toggleColorAdjustments()` :11540 | image with viewport colour effects, read | 1 | the item calls the key's function; while the selection area is rotated or hollow, the key resets it instead (:1322) |
| «Play animation» | X | `restartGIFplayback()` :12426 | `PlayAudioFileAssociatedNow()` :78821 | an animated image, not playing, read | 1 | the key calls `restartGIFplayback()` first, then starts or stops the audio file that goes with the image, if any |

**Different (21 pairs):**

| Menu item | Key | Item calls | Key runs | States | Pairs | Note |
|-----------|-----|------------|----------|--------|-------|------|
| «Close everything»; in the menu bar «Close image and files list» | Ctrl+F4 | `closeDocuments()` :68249 | `MenuReturnIMGedit()` :16821 | thumbs, thumbs+files | 1 | the key goes back to the image view |
| «Delete file(s)» | Delete | `DeletePicture()` :41232 | `DeleteActivePicture()` :40872 | image, image+files | 1 | the key calls `DeletePicture("single")`, which deletes only the focused file and, with no selection area shown, never asks; with several files selected the item opens the panel that deletes them, and it asks when «askDeleteFiles» is set |
| «Delete file» (menu bar) | Delete | `DeleteActivePicture()` :40872 | `PanelEraseSelectedArea()` :53579 | image+sel | 1 | with a selection area the key opens the erase panel |
| «Erase or fade area» (greyed) | Delete | `PanelEraseSelectedArea()` :53579 | `DeleteActivePicture()` :40872 | image, image+files | 1 | without a selection area the key deletes the file |
| «Define alpha mask» | M | `PanelSoloAlphaMasker()` :52792 | `PanelMoveCopyFiles()` :61250 | image, image+files | 1 | the key opens «Move file(s) to...» |
| «Define alpha mask» | M | `PanelSoloAlphaMasker()` :52792 | `ViewAlphaMaskNow()` :3813 | image+sel | 1 | the key shows the alpha mask for a moment; a second press within 350 ms opens the item's panel |
| «Move file(s) to...» (menu bar) | M | `PanelMoveCopyFiles()` :61250 | `ViewAlphaMaskNow()` :3813 | image+sel | 1 | the key shows the alpha mask |
| «Image information and histogram HUD» | I | `ToggleHistoInfoBoxu()` :74088 | `ToggleInfoBoxu()` :74110 | image, image+files | 1 | the key cycles the info box alone; the item switches the histogram and the info box together |
| «Adapt to window width (image)», «Adapt to window height (image)» | Numpad * | `toggleCustomZLadaptW()` :75323, `toggleCustomZLadaptH()` :75319 | `toggleCustomZLmodes()` :75327 | image, image+sel, image+files, fill, transform, brush, vector, vector+points | 2 | the key cycles width, height and 100%, so it matches each item at one step of three |
| «100% (original size)» | Numpad * | `MenuSetImgZoom()` :73100 | `toggleCustomZLmodes()` :75327 | image, read: the item is added only to a menu on screen (`mustPreventMenus!=1`), so the run never listed it | 1 | as above |
| «Keyboard shortcuts» | F1 | `PanelHelpWindow()` :91284 | `showQuickHelp()` :91200 | image, image+sel, image+files, thumbs, thumbs+files, welcome | 1 | the key draws the help map, or in the thumbnails shows the help of the context; a second press within 650 ms opens the item's panel |
| «Open files in new QPV instances» | Ctrl+Enter | `OpenWithNewQPVinstance()` :2941 | `SoloNewQPVinstance()` :2937 | image+files | 1 | the key opens only the focused file; the item opens each selected file |
| «Increase text size», «Decrease text size» | =, - | `MenuChangeOSDZoomPlus()` :72115, `MenuChangeOSDZoomMinus()` :72111 | `MenuChangeImgZoomPlus()` :72123, `MenuChangeImgZoomMinus()` :72119 | thumbs, thumbs+files | 2 | the key changes the size of the thumbnails |
| «Rotate by +5° (image)», «Rotate by -5° (image)» | 0, 9 | `MenuIncVProtation()` :70408, `MenuDecVProtation()` :70412 | `changeBrushOpacity(key, 1)` :80403 | brush | 2 | the key changes the brush opacity |
| «Paint brushes» (greyed: the panel is open) | P | `PanelBrushTool()` :46656 | `toggleBrushDeformers()` :80186 | brush | 1 | the key switches between the pinch and the bulge brush |
| «Adjust image colours» | U | `PanelAdjustColorsSimpleWindow()` :93042 | `togglePasteInPlaceColorsFX()` :49455 | transform | 1 | the key ticks or clears the panel's option to apply the colour effects |
| «Save files list now» (menu bar) | Ctrl+S | `BTNsaveCurrentSlideshow()` :45142 | `PanelSaveImg()` :46401 | a modified list, read | 1 | the key opens the panel that saves the image, or in the thumbnails the panel that saves the list under a name; the item writes the list to its own file |
| «Discard as symmetry reference» | Y | `MenuSetVectorPathNoSymmetryMode()` :7179 | `toggleBrushSymmetryModes()` :79806 | vector, on the reference point of a symmetric path, read | 1 | the key cycles the symmetry modes |

**Escape (4 pairs).** The dispatcher returns `dummy()` for Escape (:1078). Before the dispatcher,
`ProcessCriticalKeys()` (lib :2582) sends the key to `byeByeRoutine()` lib :2096, unless a colour pick, a clone capture,
a slideshow or an animation is under way:

| Menu item | Item calls | States | Escape |
|-----------|------------|--------|--------|
| «Cancel / exit pen tool»; in the menu bar «Exit pen tool mode» | `MenuCancelDrawingShape()` :50391 | vector, vector+points | same: Escape calls `stopDrawingShape("cancel")`, as the item does |
| «Cancel tool» | `CloseWindow()` :100531 | fill, transform, brush | same: Escape calls `CloseWindow()` |
| «Cancel / close panel» (main menu and menu bar) | `BtnCloseWindow()` :32716 | fill, transform, brush | same, with a difference: the item calls `CloseWindow("yes")` until no panel is left open, which skips the one-second wait after an aborted operation |
| «Exit» (main menu and menu bar) | `exitAppu()` :68298 | image, image+sel, image+files, thumbs, thumbs+files, welcome | in the image view and at the welcome screen, same, with a difference: Escape calls `exitAppu()` only when the image or the list was changed or over 50 of more than 100 files are selected, and otherwise ends the application at once; in the thumbnails, different: Escape goes back to the image view |

**Enabled items for whose key the dispatcher returns no function** (not counted as pairs; whether another handler takes
the key was not checked):

- «Copy to clipboard» (menu bar), Ctrl+C, under the three tool panels: the branch serves only the image view and the
  thumbnails (:1125);
- «Blur filters», Shift+B, under the three tool panels (:1446);
- «Desaturate colours», Ctrl+G, under the transform panel (:1441);
- «Erase or fade area» of the «Live tools» menu, Delete, under the brush panel (:1541);
- «New QPV instance», Ctrl+Shift+N, at the welcome screen (:1001).

Greyed items for whose key the dispatcher returns no function (Cut, Paste, Undo and Redo at the welcome screen, JPEG
lossless operations on a PNG file) are left out. So are «Add new point on edge», whose hint «Alt+Click» names a mouse
action, and «Scan files in folder», whose hint «Space/Wheel» names Space and the mouse wheel: the state that shows it, a
start folder not yet scanned, was not run, and what Space does there was not read.

Kit: `.claude/scratch/menu-key-pairs-2026-12-01/` (`run.sh FP testCrFP`, `tests-fp.ahk`; `pairs.py results/FP.txt` groups
the rows into pairs). It runs the application of the recheck kit, with its hooks.

---

## Small things

✅ marks a fixed one.

a. ✅ **The key 0 is shown as «00.1»** in disable lines and dead markers. `processKkbdNameToHuman()` looks the
   name up and tests the result for truth (:26161); the name of the key 0 is «0», which is false, so the
   internal name stays. «Disable» on «Rotate by +5° (image)» writes `00.1▪?MenuIncVProtation▪…▪00.1▪00.1`,
   and the overview's «Key» column reads «00.1» (run, SC.1d-f). Key lines are not affected: «Apply» builds
   their name from the list's text («Ctrl+0», KR). **Fixed in `5635f97`**: `CustomKbdKey_ToHuman()` tests the
   name with `HasKey()` (:26114); the overview reads «0 {Disabled}» (run, SC.1d, SC.1f).

b. ✅ **Blank lines pile up in the keys file.** `restoreDefaultCustomUserKbds()` copies every line, the empty
   one after the last line break included (:39310), so each «Restore» adds one. «Apply» on an item that has
   a key adds two through its first rewrite (:26226, :39288); `updateCustomUserKbds()` drops them at its next
   pass (:39275). Run: three blank lines after three restores (SA.6e). **Fixed in `5635f97`**: each save writes
   the whole file anew from the records (:39504-39535, read).

c. ✅ **A line written by the second case of finding 5 ends with a separator**: `…▪Ctrl+F9▪` (run, SA.5b).
   `updateCustomUserKbds()` joins the array it gets with a separator after each field (:39284-39285). The
   loader reads it as an eighth, empty field. 149 of the exploration's 626 files hold such a line. **Fixed in
   `5635f97`**: the new format has five fields after the function's name, and the files of the runs end none of
   them with a separator (run, SA, SB).

d. ✅ **`newu .= []`** opens `updateCustomUserKbds()` and `restoreDefaultCustomUserKbds()` (:39262, :39298): it
   appends an object to a string, which does nothing (read). **Fixed in `5635f97`**: both functions are gone.

e. **A move stops the hinted key only; «Disable» stops every default key of the function.** With «Cycle
   histogram modes» on Ctrl+F9, Shift+G still cycles backwards (SA.1a); after «Disable», Shift+G is dead too
   (SA.2a), by the name test at :2303-2305 (run). **By design since `5635f97`** (decision 1 of the implementation
   summary): the same at `2952295` (run, SA.1a, SA.2a). **Changed in `b8c6a7d`** (decision 21): «Disable» blocks the
   item's default key only, so Shift+G cycles backwards after «Disable» on «Cycle histogram modes» (SA.2a, RB.2a). At
   `48a4a1e` neither G nor Shift+G stopped, as the item calls `MenuToggleImgHistogram()` since `3a9b2a4` (finding 18).

f. ✅ **The key list has no entry for three hints**: the key of «Session events journal» (Shift with the key
   left of 1), «Esc» as the hint of «Restart» spells it, and AppsKey (run, HA). Such a key stands in the list
   only while it is the item's own key. **Fixed in `5635f97`**: the list has 90 keys, «`» and AppsKey among
   them, and «Esc» is read as Escape (:25990-26024); the windows of the three items choose «`», «Escape» and
   «AppsKey» (run, KR.f). Each of the 90 keys, given with Ctrl (Escape with Shift), runs the item (run, KR).

g. ✅ **«Up » has a trailing space** in the key list (:26501), and the key reads «Ctrl+Up » in the file and in
   the menus (run, KR). **Fixed in `5635f97`**: the list reads «Up» (run, KR).

h. **After a warning from «Disable», the main window is active while Quick search stays shown** (run,
   UC.1e, UC.1f): «already disabled» and «No keyboard shortcut is associated…» return without going back to
   Quick search (:26025, :26034). A key pressed in the main window then hides Quick search (:739-743, read).
   The same after «No» at the question F2 asks while custom keys are off (run, UA.6). After «Apply»,
   «Cancel», Escape, «Restore» and a «Disable» that is carried out, Quick search is active (UC.1a, UC.1c,
   UC.1d, UC.1g, UA.3). Windows check owed. **Fixed in part in `5635f97`**: the two warnings of «Disable» now
   come before the window closes, and the window stays open and active (:26411-26414; run, UC.1e, UC.1f). After
   «No» at the question, the main window is still active while Quick search is shown (run, UA.6; :26627-26634).

i. ✅ **«Restore» is offered, and does nothing, for an item that has no custom key**; it rewrites the file all
   the same (run, SA.6d). **Fixed in part in `5635f97`**: the file is written only when a record goes
   (:26284-26291; run, UC.1i, SA.7f). The button is still enabled, and says nothing. **At `d0114dd`**: an item without
   a record whose default key another function holds gets «Apply»'s question (finding 6; run, SR.3); with the key
   free, «Restore» still says nothing (SR.5b). **Fixed in `723ace0`**, on Marius's answer to decision 23: the button
   stays enabled, and when «Restore» changes nothing it says «WARNING: The keyboard shortcut is already the default
   one» (:26334). Run (RE): at `6876ba5` the button is enabled in every state and silent where nothing changes; on the
   fix's text the message comes for an item with nothing recorded (RE.1), with no default key (RE.6) and with a key
   in another context only (RE.7), and not where «Restore» acts: a custom key, its own block or another item's block
   on its default key, its default key held by another function, a missing function's row (RE.2-RE.5, RE.8a).

j. ✅ **Dead code** (read):
   - `MenuRestoreAnyContextDefaultKBD()` (:25992) has no caller: its menu item is commented out (:27420), as
     are those of «Disable» and «Restore» (:27418-27419); `k := defineKBDcontexts(2)` in it is not used;
   - the branch for `"?2"` in `MenuDisableKbdShortcut()` (:26035-26038): nothing writes that value;
   - `pk := StrSplit(finalu, sillySeparator)` at :26240 is not used;
   - the table of key names is written twice, in `processHumanKkbdName()` (:26105) and in
     `BtnApplyNewKbdShortcut()` (:26166);
   - `PanelCustomKeysMiniManager()` declares `UImainTlbrList` and `UIuserTlbrList` and computes `EditWid`,
     `ml` and a first `thisW` it does not use (:61351-61363);
   - the two `loadCustomUserKbds()` calls of the preferences panel (:59878, :59908): no control of that
     panel changes the custom keys.

   **Fixed in part in `5635f97`**: the function, the `"?2"` branch, `pk`, the second key table and the overview's
   unused variables are gone. Left: the three commented-out menu items (:27519-27521), one of which names the
   removed function; the two calls of the preferences panel (:60137, :60167); and, new, the global `kbdFileStamp`
   (:204), which nothing reads or writes. **Fixed in `e8b0bdb`**, on Marius's answer to decision 23: the three are
   gone. «Save and close» of the preferences panel keeps the custom keys loaded, as at `422cdfb` (run, RL2.4).

k. **«Restore ALL defaults» keeps the keys file.** `DeleteAllSettings()` deletes the settings file and the
   registry's panel options (:25901-25903). Custom keys go off with the settings, and the old keys return
   when they are turned on again (read). **Open at `2952295`**: `DeleteAllSettings()` is unchanged (:25894-25905).

l. ✅ **The question «Apply» asks can name a function instead of an item** (new in `5635f97`). It names the function
   the default dispatcher finds for the key, through the menu label of that function (`CustomKbdStore_MenuLabelForFunc()`
   :39343-39354), and falls back to the function's name. Run: «…the default shortcut for: MenuIncSelAreaSize()» for
   Shift+Numpad + (SC.3n), «ToggleThumbsMode()» for Enter (SC.3o), «alignImgSelection()» for Ctrl+Numpad 8 under the fill
   panel (MA.3). The menu items of those keys call other functions (finding 18). At `422cdfb` G, F4, B, Tab, F1, Enter,
   Shift+Numpad + and Ctrl+Numpad 8 were named by function (RL). **Fixed in `405d37b`**, with Marius's answers to
   decision 22: `CustomKbdStore_MenuLabelForKey()` (:39417-39443) builds the Quick search index and names
   - an item that shows the key, or had it as its default key, and calls the function the key runs;
   - else, since `665aedd`, an item that calls that function;
   - else the first item in the menus that shows the key;
   - else «a built-in action with no menu item (<function>)».

   Run on the fix's text (RL, RL2): G is named «Cycle histogram modes», also once the item has moved to Ctrl+F9 (RL2.2);
   F4 «Show folders tree panel», B «Add/remove current image to favourites», Tab «Select file», F1 «Keyboard shortcuts»,
   Enter «Switch to IMAGE DETAILS list view», Ctrl+Numpad 8 under the fill panel «Align selection: Top»; I, M, Delete,
   Right, Page Down and Ctrl+O keep their names; Shift+G reads «a built-in action with no menu item
   (ToggleImgHistogram)», Shift+Numpad + the same with `MenuIncSelAreaSize`. At `405d37b` Numpad * named «Adapt to
   window width (image)», the first of the two items that show it (RL2.1.2). On Marius's word, the item that calls the
   key's function wins since `665aedd` (:39440), so Numpad * names «Cycle custom zoom modes» again, as at `422cdfb`
   (read; not run again, on his word).

---

## Seen in passing

✅ marks a fixed one.

- **Hints that name a key which does something else in that state**, or nothing (run, HA; the default
  dispatcher was asked what each hinted key runs):
  - under the brush panel, «Rotate by +5° (image)» and «Rotate by -5° (image)» show 0 and 9, which change the
    brush opacity there; «Erase or fade area» shows Delete and «Blur filters» Shift+B, which run nothing;
  - in the thumbnails, «Increase text size» and «Decrease text size» show «=» and «-», which run the zoom
    functions; «Display the files list map now» shows W, which ran nothing in the state of the run; «Close
    everything» shows Ctrl+F4, which runs `MenuReturnIMGedit()`;
  - at the welcome screen, «New QPV instance» shows Ctrl+Shift+N, which runs nothing;
  - in the image view, the second item of each pair of finding 1.

  **Open at `2952295`**: the hints in the `kMenu()` calls are unchanged (read); SB.3c shows the pair of Delete (finding 1).
- **While a slideshow runs or an animation plays, only the keys of two fixed lists pass the keyboard
  filter** (`ProcessCriticalKeys()` lib :2571-2579): the keys of the first stop the playback, those of the
  second go on to the dispatcher. A custom key outside both does nothing there (read). **Open at `2952295`**:
  `lib/module-interface.ahk` is unchanged (read).

---

## Checked and found correct

- **The key list**: each of its 88 keys, given with Ctrl to «Cycle histogram modes» (Escape with Shift), is
  written under the name the keyboard handler builds for that key, runs the function, and reads back from
  the name shown (KR) (run).
- **A new key, a change of key, the same key applied again, and the way back by the default key** (SA.1);
  **«Disable» and «Restore» on a default key and on a custom key** (SA.2, SA.3); **two functions exchanging
  their default keys**, and their restores in either order (SA.6) (run). In the exploration, 1,143 of 1,235
  «Apply» gave the key, and the key then ran the item.
- **Alt with a letter**: the menu bar gives the letter up when a custom key takes it, and takes it back
  after «Restore» (SC.5) (run).
- **A key that arrives as a real key message** runs the custom function, and a dead default key runs nothing
  (T0.3) (run).
- **The keys file is read at start** (UC.0) (run).
- **The shortcut window disables the main window, Quick search, the toolbar, the folders tree and an open
  panel, and enables them again** on every way out (UA.1, UA.3, UA.4, UA.7, VA.3a, UC.2) (run).
- **The ways in**: F2 in the list and in the field, the menu item, the overview's double-click, and «Yes» at
  the question asked while custom keys are off, which opens the window on the same item (UA.1, UA.2, UA.4,
  UA.6, VA.1), in the thumbnails, at the welcome screen and under the brush panel too (SH.3, SH.4, UC.2)
  (run). The rows that are not menu items are refused with a message (UA.5).
- **The guards**: no key chosen, Escape alone, with Ctrl and with all three modifiers, Shift with a numpad
  digit (SC.3a-f) (run).
- **Every menu builds with each hinted item's key disabled, and with each one moved**: the 13 menus of the
  menu bar and the two main menus, in the image view, with a selection and in the thumbnails, raised no
  AutoHotkey error (M). A menu command on a missing item, made on purpose, did raise one and was caught
  (M.control) (run).
- **The fixes of decisions 14 and 15** of the Quick search audit stand: the script is the one they were run
  on.
- **Run again at `2952295`**: the keys file read at start, now in the new format (T0.0); a key that arrives as a
  real key message (T0.3); the key list, now 90 keys, each given with Ctrl (Escape with Shift) and run (KR); Alt
  with a letter and the menu bar (SC.5); a new key, a change of key, the way back by the default key, «Disable» and
  «Restore» on a default key and on a custom key (SA.1-SA.3), two functions exchanging their default keys (SA.6b, SA.6e);
  the windows the shortcut window disables, enabled again on every way out (UC.1). All hold, except that the first of
  the two exchanged functions to be restored has no key until the other is restored too (SA.6c, finding 6). The code
  that decisions 14 and 15 of the Quick search audit fixed is gone with the old keys file.

---

## Decisions to make before fixing

`5635f97` answered decisions 1, 3, 6, 7, 10, 12, 13, 14, 15, 16 and 19, and 8, 9, 17, 18 and 20 in part: each one says how.
The rest, and the new decisions 21 to 23, are open. Decisions 4 and 5 were answered later on 2026-12-01,
decision 8 for «Restore» in a third pass, and decision 21 in a fifth pass.

1. Finding 1: should a moved or disabled item stop its key only for its own function, as the name test of
   the default dispatcher does (:2303-2305), and leave the key to the other function that shares it? Or
   should the key stay dead for both, with the second item told so, and able to take the key back?
   **Answered** in `5635f97`: the key stops for its own function only. That is also the cause of finding 18.
2. Finding 1, the hints: should each of the five keys keep one item, the one whose function the key runs?
   Open.
3. Finding 2: when a disable line is written for a key that another function now holds as its custom key,
   should the line be left out? And should a key line win over a disable line on the same key, whatever
   their order? **Answered** in `5635f97`: a disable is no longer kept under a key.
4. Finding 3: should the four outside items get labels of their own, such as «Top (outside)», so that no
   two items of one menu differ by the hint alone? **Answered** on 2026-12-01: no; `kMenu()` keeps the tab, so the
   labels stay (`5e243c5`).
5. Finding 4: should a list entry that cannot be displayed count as the image view, so that context 100 no
   longer occurs with a list loaded? **Answered** by Marius's `cde681d`: yes, while the thumbnails are off.
6. Finding 5: should «Apply» ask before it takes a key in use, naming the item that has it? And when a
   function loses its custom key to another, should it go back to its default key, or stay with none, as
   now? **Answered** in `5635f97`: it asks, and the function goes back to its default key. Left open: should the
   overview ask for a context other than the current one (finding 5, VC.5e)?
7. Finding 5, the third case: should a disabled default key stay disabled when another function has had the
   key and has given it back? **Answered** in `5635f97`: it stays disabled (SB.9c). **Changed in `b8c6a7d`** (decision
   21): «Apply» asks before it takes a blocked key and lifts the block on «Yes», so the key works again once the
   other function gives it back (SB.9b, SB.9c).
8. Finding 6: should «Apply» with the item's own default key, held by another function, be refused with a
   message and leave the item's custom key alone? Should «Disable» and «Restore» say when they change
   nothing? **Answered in part** in `5635f97`: «Apply» asks, and «No» leaves the custom key alone; «Disable» warns
   when the key is already disabled. **Answered** for «Restore» on 2026-12-01 (`d0114dd`): when another function holds
   the item's default key, «Restore» asks as «Apply» does, and «No» changes nothing. When the key is free and there is
   nothing to restore, it still says nothing: small thing i, decision 23.
9. Finding 7: should the overview let a «{Disabled}» row be removed: by a double-click that opens a window
   with «Restore», by a «Remove» button for the selected row, or by the Delete key? For a disable line the
   function is known; for a dead-key line only the key is. **Answered in part** in `5635f97`: by the double-click.
   Open: a button or the Delete key.
10. Finding 8: should «Disable» on a custom key only remove that key, and leave the key to its default
    function, without a dead-key line? If the line stays, should it be written whatever the state, and should
    «Restore» remove a dead-key line on the item's default key at the first press? **Answered** in `5635f97`:
    no dead-key line; the key goes back to its default function.
11. Finding 9: should a custom key call its function with the arguments its default key passes? The default
    dispatcher can be asked for them, as it is asked under a regular panel (:941-942). Open.
12. Finding 10: when the function of a custom key is not offered in the current state, should the key fall
    back to its default function? **Answered** in `5635f97`: yes.
13. Finding 11: should the two comparisons be made as text? **Answered** in `5635f97`: yes.
14. Finding 12: which combinations should «Apply» refuse: Alt+F4, Alt+Space, Alt+Tab, Alt+Escape,
    Ctrl+Shift+Escape, Shift with «Numpad .»? And should the Escape test read the key after «Esc» is spelt
    out? **Answered** in `5635f97`: all of them, Shift+Alt+Tab too, and the test reads the key after it is spelt
    out. Ctrl+Alt+Tab, Ctrl+Alt+F4 and Shift+Alt+F4 are accepted (SC.3s-u).
15. Finding 13: should a line whose function does not exist be ignored at load, be listed in the overview as
    such, or be removed? **Answered** in `5635f97`: it gives no key, is listed as «{Missing}», and «Restore»
    removes it. **Changed in `b8c6a7d`** for blocks (decision 21): a block whose function no longer exists still
    blocks its key; it is listed as «{Missing}», and «Restore» lifts it (finding 13). Since `85c3362`, «Restore» for a
    missing function lifts only the blocks that came from it.
16. Finding 14: should the table be loaded again when the shortcut window opens, and the lines be found by
    their text instead of their number? **Answered** in `5635f97`: the file is read again before each change, and
    records are found by function.
17. Finding 15: should the window keep its item in variables instead of hidden fields? And should «Restore»
    and «Disable» ask first, or the letters work only with Alt? **Answered in part** in `5635f97`: a variable. Open:
    the letters.
18. Finding 16: should the rows of dead keys show the item or function they belong to? Should Enter on a row
    do what the double-click does? Should the overview list the keys of the context «Unknown» while that
    context exists, and keep the chosen context through the two toggles? **Answered in part** in `5635f97`: the
    rows show both. Open: the rest, and the double-click under the last row (VA.3f).
19. Finding 17: should «Apply» and «Disable» show the error «Restore» shows, and should the file be written
    under another name and then renamed, so that a failed write loses nothing? **Answered** in `5635f97`: yes to both.
20. Small things a, b, c, f, g, h and k: fix as they stand? **Answered in part**: a, b, c, f and g are fixed in
    `5635f97`, and h in part. Open: the rest of h (UA.6), and k.
21. Finding 18: should a record also stop the default keys whose function differs from the item's, such as F4 for
    «Show folders tree panel»? The default dispatcher could be asked which keys run the item, or each such item could
    call the function its key runs. **Answered** on 2026-12-01 (`b8c6a7d`): a block is bound to a context and a key, not to
    a function or a menu item. «Disable» blocks the key, and a change of key keeps its rule. «Apply» asks before it
    takes a blocked key, and «Disable» before it blocks another function's custom key. «Restore» on any item whose
    default key is blocked lifts the block. Blocks have a section of their own in the keys file, and the old
    `disable` lines are read as blocks.
22. Small thing l: should the question name the item whose key it is, as finding 18's answer would give it?
    **Answered** by Marius on 2026-12-01 (`405d37b`, `665aedd`): yes. The item whose function the key runs wins, one
    that shows the key first; else the first item that shows the key; when none, «a built-in action with no menu item
    (<function>)». The index is built when
    the question is asked, with `AnyWindowOpen` at 0 under a regular panel, and so is the dispatcher's probe.
23. Small things i and j: should «Restore» be greyed out for an item with no record, and should the commented-out
    items, the two calls of the preferences panel and `kbdFileStamp` go? **Answered in part** by Marius on 2026-12-01:
    the dead code goes (`e8b0bdb`); «Restore» is not greyed out, and says so when it changes nothing (`723ace0`).

---

## How this was checked

- **Static reading** of `development` at `3c52b81`: the two panel functions, their handlers, the three
  functions that write the keys file, the loader, the custom branch of the dispatcher, the label rewrite of
  `kMenu()`, and each helper before a call to it was judged. Two scans: the default dispatcher's 300
  functions, of which 29 get arguments from a key and 11 of those are named by a menu item; and every
  `kMenu()` call, for items of one menu that differ only by their hint (finding 3 is the one case).
- **The real application under headless Wine**, on the stock AutoHotkey 1.1.37.02, started on one image, with
  test functions appended to a scratch copy of the script. A test builds a folder of test images, opens it
  as a files list, and acts as a user does: Quick search lists every item, the row of an item is selected,
  `PanelDefineKbdShortcut()` opens the shortcut window on it, the key list and the tick boxes are set, and
  the function of the button is called (`BtnApplyNewKbdShortcut()`, `BtnDisableKbdDefine()`,
  `BtnRestoreKbdDefine()`, `BtnCloseKbdDefine()`). After each action the log holds the keys file, the rows of
  the items involved as Quick search lists them, what each key involved runs, and the table's entries as
  `updateUIKeysListManager()` reads them.
- **What a key runs**: the kit calls the real `KeyboardResponder()` with the key's name, the main window
  active. In the scratch copy the two dispatch points name the function instead of calling it while a kit
  flag is set (:944, :2307-2318). This call does not pass through the keyboard handler `uiWM_KEYDOWN()` nor
  through the filter `ProcessCriticalKeys()`: what those two do with a key (Escape, Alt+F4, Alt+Space, the
  keys during a slideshow) is read, not run. Two keys were also sent as real key messages (T0.3). In batches
  SD and SF the flag was off and the functions ran.
- **The scratch copy differs from the source** in that: messages, tooltips and the calls of the shortcut
  window, of «Disable» and of «Restore» are logged; `showThisMenu()` lists a menu's items instead of showing
  it; the dispatch points and `alignImgSelection()` answer the kit's flag as said above.
- **The controls** were driven by posted messages: Tab, Enter, Escape, Space, Down and the function keys as
  key messages to the focused control, letters as characters, Alt with a letter as a system character; clicks,
  double-clicks and right-clicks on the overview's list at the rectangle of a row; right-clicks on the
  shortcut window's controls; a click on a column header; a click on a button. The question boxes were answered by the kit.
- **The batches**, kit `.claude/scratch/custom-keys-panels-2026-11-30/` (README.txt, `run.sh <tag> <test>`,
  logs in `results/`):
  - T0 the kit itself; HA every listed item with its hint and what the default dispatcher runs for that key,
    in five states; KR the 88 entries of the key list;
  - SA a new key, a change, the default key again, disable and restore, keys in use; SB shared default keys
    and lines that outlive their purpose; SC digit keys, the guards, a missing function, the menu bar's
    letters, the welcome screen; SD default key against custom key on one function; SE the thumbnails; SF an
    edited image; SG a file that cannot be decoded; SH a control for the digit keys, a deleted file,
    FreeImage mode, the window in the thumbnails and at the welcome screen; SI four follow-ups;
  - UA the ways into the shortcut window; UB its controls and keys; UC the keys file at start, the active
    window after each way out, the brush panel, a read-only keys file; UD the overview and the two interface
    toggles, the overview under a tool panel; UE a right-click on the window and on five of its controls;
  - VA the overview's lists and double-clicks; VB its keys, buttons and ways out; VC every action on each
    kind of «{Disabled}» row, and the ways that do remove them;
  - M every menu built with each hinted item disabled, then moved, with a control; MA the «Align» menu under
    the fill panel; MC the item counts of every menu in four states;
  - X the exploration, with `analyse-x.py` for its checks.
- **Not run**: Windows; the contexts «Live image editor tools» and «Vector shape drawing», except the fill
  panel's menus (MA, MC); key presses with real modifier keys; the time an image takes to load.
- **The recheck of 2026-12-01**, at `2952295`, kit `.claude/scratch/custom-keys-recheck-2026-12-01/` (README.txt,
  `runall.sh <batches>`, logs in `results/`). It runs the same application copy as the audit's kit, with its
  hooks moved to the new code (`patch-ck2.py`, `patch-qs2.py`). Its helpers write and read the keys file in the new
  format, build the overview's rows from `kbdOverrides` as `updateUIKeysListManager()` does, and answer the question
  «Apply» now asks, «Yes» unless a tag ends in «n». Its batches carry the audit's tags: T0 (the kit, the keys file
  read at start), KR, SA, SB, SC, SD, SG, SI, UB, UB5, UC, UD, VC, MA, and the new RG (finding 18). UB stopped at UB.5,
  where Space opened the help box with no answer queued; UB5 runs that step with an answer. Two batches ran on the
  audited text, through the audit's kit, for comparison: UB5x and RGx (`old-run.sh`, `src-3c52b81.ahk`). The batches
  and steps not run again are listed in the status note at the top.
- **The later pass of 2026-12-01**: SG, RG and MA at `cde681d`; then MA, SA, SB, SC, VC, UD, RG and SG on the text of
  `5e243c5` (the sha256 of the commit's file is the source the runs logged), each compared with its run at `cde681d`:
  all alike but MA. The new batch MD (`testCrMD()` in `tests-ck2.ahk`) moves the audit's batches M and MC to the new
  keys file: in four states (the image view, with a selection, under the fill panel, the thumbnails) every menu of the
  menu bar and the two main menus is built with no custom key, with every hinted item disabled, with every one moved to
  a key of its own, and with every other one given the next one's hint key, from which `kMenu()` takes the hint of the
  latter by its second test (:72630); each menu is logged when its items change, and the error boxes are counted. Logs
  `results/<batch>-cde.txt` and `results/<batch>-tab.txt`.
- **The third pass of 2026-12-01** (finding 6's «Restore»): the kit answers the question «Restore» may now ask, as it
  answers «Apply»'s, and logs it; `patch-qs2.py` takes the new header of `MenuRestoreDefaultKBD()` (the files before,
  in `prev-kit-sr/`; the pass's scripts in `sr-tools/`). SA ran on `34277ac` with the kit before and after that
  change: alike but for a «question: none» line after each «Restore». The new batch SR (`testCrSR()`) restores «Cycle
  histogram modes» while «Zoom in (image)» holds G: with each answer, from Quick search and from the overview, with
  the item moved, disabled and without a record; then a holder whose own default key a third function holds, a missing
  function, and an item of context 3; its controls have the key free. SR, SA, SB, SC, SI, UC and VC ran on `34277ac`
  (`results/<batch>-h2.txt`) and on the fix's text (`results/<batch>-fx.txt`, source `9f21e6d6f7ca048b`, the sha256 of
  the committed file).
- **The fifth pass of 2026-12-01** (finding 18): the new batches RB and RK (`testCrRB()`, `testCrRK()` in
  `tests-ck2.ahk`), with T0, SA, SB, SC, SI, SR, UC, VC, MA, MD and RG, on `48a4a1e` (`results/<batch>-h18.txt`) and on
  the fix's text
  (`results/<batch>-f18.txt`, source `37609eeee706b0b5`, the sha256 of the committed file). The kit now answers the
  question «Disable» may ask and logs it, adds the blocks to the overview's rows it builds, and says in its logs
  whether a block or a record stopped a default key (`ckIsBlocked()`). It names the wrappers of `3a9b2a4` for its
  items «H», «FX» and «CD», which it had still opened through `ToggleImgHistogram()` and the like. `patch-qs2.py` takes
  the new header of `MenuDisableKbdShortcut()`, and the audit kit's `patch-ff.py` the new one of `RandomPicture()`. The
  files before are in `prev-kit-rb/`, and the pass's scripts in `rb-tools/` (`mkfix18.py` builds the fix's text from
  `48a4a1e`'s, `run-pairs18.sh <batches>` runs the pairs). RB presses its keys through `KeyboardResponder()`, as the
  kit's other batches do; RK posts F4 and F3 to the main window as key messages (`WM_KEYDOWN`) instead.
- **The sixth pass of 2026-12-01** (the edge of «Restore» on missing rows): the new batch RM (`testCrRM()`) restores,
  from the overview, a missing function's custom key F4 with no default key (RM.1) and its custom key Ctrl+F7 with
  the default key F4 (RM.2), each while F4 is blocked by «Disable» on «Show folders tree panel», and the row of a
  missing function's own block (RM.3). It ran at `b8c6a7d` (`results/RM-head.txt`) and on the fix's text
  (`results/RM-rm.txt`, source `acee8241197a70a6`, the sha256 of the committed file), with RB, SR and VC on the fix's
  text (`results/<batch>-rm.txt`), alike their `-f18` runs.
- **The eighth pass of 2026-12-01** (small thing i): the new batch RE (`testCrRE()`) opens the shortcut window in eight
  states, logs whether «Restore» is enabled, presses it and logs the keys file and any message or question. It ran at
  `6876ba5` (`results/RE-h1.txt`) and on the fix's text (`results/RE-r0.txt`, source `0de245375b8bf112`, the sha256
  of the file at `723ace0`), with SA and SB on the fix's text (`results/<batch>-r0.txt`).
- **The seventh pass of 2026-12-01** (small things l and j, the overview's F4): the new batches RL (`testCrRL()`: twelve
  keys applied to «Zoom in (image)» and answered «No», two from the overview after a real menu build, Ctrl+Numpad 8
  under the fill panel), RL2 (Shift+G, Numpad *, Page Down, Shift+Escape; an item moved off G; F4 from the overview
  answered «No», then «Yes»; the preferences panel saved and closed) and RP (what the dispatcher finds for 13 keys
  with and without the overview open). `run-pairs-l.sh <batches>` runs each batch at `422cdfb`
  (`src-head-422cdfb.ahk`, `results/<batch>-h0.txt`) and on the fix's text (`results/<batch>-l0.txt`, source
  `4c98dc9ef58acbcf`, the sha256 of the file at `e8b0bdb`); `cmp-l.sh` diffs them. Kit trap: `msgBoxWrapper()` stamps
  `lastLongOperationAbort`, and `CloseWindow()` refuses for 1 s after any answered box, so RL2 waits before it closes
  the overview.
- **The pairs of 2026-12-01** (the section after finding 18): batch FP at `9d4a1ca`, kit
  `.claude/scratch/menu-key-pairs-2026-12-01/`, which runs the recheck kit's application with `tests-fp.ahk` appended;
  the verdicts were read.

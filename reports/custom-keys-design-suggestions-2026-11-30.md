# Custom keyboard shortcuts: holistic design analysis and redesign suggestions, 2026-11-30

Companion to [custom-keys-panels-audit-2026-11-30.md](custom-keys-panels-audit-2026-11-30.md).

Looking across `PanelDefineKbdShortcut()`, `PanelCustomKeysMiniManager()`, their persistence/dispatch plumbing, and the 2026-11-30 audit report, the most important takeaway is that the **17 audit findings, small things `a–k`, and Quick Search findings 8/C/D are not 25 separate bugs**—they are downstream symptoms of **5 root architectural flaws**. Patching findings individually (as already happened with Quick Search decisions 14 and 15) keeps fighting the data model.

---

## 1. Holistic Diagnosis: The 5 Root Causes

### Root Cause A — Key-centric patching instead of function-centric overrides

What a user actually configures is simple: in context `C`, command `F` is either **bound to key `K`** or **disabled**.

Instead, `loadCustomUserKbds()` (`quick-picto-viewer.ahk:39214-39259`) and the keys file cram **4 incompatible record kinds** into one flat associative array (`userCustomKeysDefined`), keyed simultaneously by `ctx "." func` and `ctx key`, where **last line wins**:

1. Active binding (`^F9▪ToggleImgHistogram▪...`)
2. Function disable stored *on a key slot* (`G▪?ToggleImgHistogram▪...`)
3. Generic raw-key block (`G▪?_generic▪ALL▪\ANYWHERE▪...`)
4. Synthesized in-memory **dead marker** (`["?_" funcu, "generic", "anywhere", ...]`) placed onto `ctx . defu` while carrying the *other line's* file line number

Because dead markers and disable lines sit on **key slots** and short-circuit `KeyboardResponder()` (`quick-picto-viewer.ahk:930-946`) before `processDefaultKbdCombos()` (`quick-picto-viewer.ahk:2303-2305`) ever runs, one modeling error directly spawns:

- **Finding 1**: moving/disabling one item on a shared default key (`Delete`, `E`, `I`, `M`, `Numpad *`) kills the other item too.
- **Finding 2**: appending a disable line at EOF overwrites a third function's active custom key in `userCustomKeysDefined[ctx key]`, leaving stale lines that resurrect on Restore.
- **Finding 5 (3rd case)**: binding over a disabled key deletes the disable line, so restoring the new binding forgets the disable.
- **Finding 8 & Quick Search Finding 8**: `?_generic` leaves unrecoverable dead keys (even for un-hinted keys like `Right`), and probing `processDefaultKbdCombos()` to decide whether to write `?_generic` is the *only* reason **Disable** had to be greyed out everywhere from Panel 83.
- **Findings 7 & 16**: Panel 83 iterates key slots and surfaces synthetic `generic / anywhere / {Disabled}` and `ALL / \ANYWHERE / {Disabled}` ghost rows that cannot be acted on.
- **Quick Search C & D**: dead markers carrying another line's line number caused unrelated lines to be deleted.

Notably, `processDefaultKbdCombos()` (`quick-picto-viewer.ahk:2303-2305`) *already* proves the right design: it suppresses defaults **by resolved function name**, after matching the key to the function.

---

### Root Cause B — Fragmented, contradicting sources of truth for commands & contexts

Six subsystems each maintain their own partial view of "what key runs what in what state":

1. `processDefaultKbdCombos()` (`quick-picto-viewer.ahk:972-2331`): holds the real key → `[func, args...]` + `allowLoop` mapping (~1,330 lines of live-state `If/Else If`).
2. `kMenu()` (`quick-picto-viewer.ahk:72324-72363`): stores unverified default-key hints inside menu labels (`"&Top`tCtrl+NumPad 8"`), and AHK's `Menu, Add` uses the full label (including hint) as item identity → stripping hints collides `Inside` and `Outside` in `createMenuSelectionAlign()` (`quick-picto-viewer.ahk:68212-68241`, **Finding 3**). Also smuggles raw default keys into Quick Search's `Keywords` column via `sillySeparator` (**Quick Search small thing k**).
3. `testFuncIsInMenus()` (`quick-picto-viewer.ahk:43447-43462`): rebuilds all menus to check command availability, triggering runtime side effects in `BuildMainMenu()` (`quick-picto-viewer.ahk:72003-72017`) (`StopCaptureClickStuff()`, `RemoveTooltip()`) during source picks (**Quick Search Seen in passing A**).
4. `defineKBDcontexts()` (`quick-picto-viewer.ahk:26336-26389`): does not partition QPV's state space (loaded list + non-thumbnail + undecodable/loading bitmap falls through to `100: Unknown`, **Finding 4**), conflates Welcome Screen with Image View without dispatch fallback (**Finding 10**), and iterates `Loop, % lp.Count()` over a sparse map `{1..5, 100}`.
5. `KeyboardResponder()` (`quick-picto-viewer.ahk:930-948`): invokes `%thisu%()` with **no arguments** (**Finding 9**) and skips `allowLoop` (so custom keys also lose fast key-repeat acceleration when held).
6. `ProcessCriticalKeys()` (`lib/module-interface.ahk:2571-2593`), `uiWM_KEYDOWN()` (`lib/module-interface.ahk:2608-2655`), and `coreprocessTlbrTooltip()` (`quick-picto-viewer.ahk:108725-108765`): hardcode raw key regexes for slideshows/animations/critical keys, and parse tooltip `«...»` strings independently.

---

### Root Cause C — Fragile key encoding, duplicated translation tables, and AHK v1 type traps

- The key-name mapping is duplicated across `constructKbdKey()` (`quick-picto-viewer.ahk:559-583`), `processHumanKkbdName()` (`quick-picto-viewer.ahk:26104-26138`), `processKkbdNameToHuman()` (`quick-picto-viewer.ahk:26140-26163`), `BtnApplyNewKbdShortcut()` (`quick-picto-viewer.ahk:26166`), and `keyzList` in `PanelDefineKbdShortcut()` (`quick-picto-viewer.ahk:26501`).
- They disagree on:
  - **Modifier order**: `processKkbdNameToHuman()` prints `Ctrl+Alt+Shift+X` (`:26143-26159`), while `BtnApplyNewKbdShortcut()` builds `Shift+Ctrl+Alt+X` (`:26198-26201`).
  - **Key spellings**: `"Esc"` vs `"Escape"` (bypasses Escape guard, **Finding 12**), `"Up "` with trailing space (**Small thing g**), missing `` ` `` and `AppsKey` (**Small thing f**).
  - **The `"00.1"` hack** (invented because `"0"` is falsy in AHK v1): leaks `"00.1"` into the UI because `humanlistu["00.1"]` is `"0"` (falsy) (**Small thing a**), and triggers AHK v1's numeric `=` comparison (`"+00.1" = "00.1"` and `"+9" = "9"` are `true`, **Finding 11**).
  - **Validation by UI index**: Numpad+Shift is blocked by dropdown position `79..89` (`:26183`), which shifts when `ComboChoice` is prepended (**Finding 12**).

---

### Root Cause D — Line-number-based, non-atomic file mutation

- Four code paths (`BtnApplyNewKbdShortcut()` `:26210-26279`, `MenuDisableKbdShortcut()` `:26049-26065`, `updateCustomUserKbds()` `:39261-39295`, `restoreDefaultCustomUserKbds()` `:39297-39319`) mutate `quick-picto-viewer-custom-kbd.ini` in ad-hoc passes using **stale file line numbers** cached at load time (**Finding 14**).
- Writes do `FileDelete` followed by `FileAppend` (data loss if write fails after delete), and 4 of 6 call sites discard write failures (**Finding 17**). Blank lines and trailing separators accumulate (**Small things b, c**).
- Loaded lines are never validated with `IsFunc()` (**Finding 13**), and cached UI metadata (`menuName`, `menuLocation`, `defaultKey`) in the file goes stale across QPV upgrades.
- `DeleteAllSettings()` (`quick-picto-viewer.ahk:25896-25907`) forgets `customKbdFile` (**Small thing k**).

---

### Root Cause E — Split, low-discoverability UI with dialog/keyboard traps

- **Shortcut editor (`PanelDefineKbdShortcut`, `quick-picto-viewer.ahk:26500-26624`)**:
  - Uses an 88-item dropdown + 3 checkboxes instead of direct keypress capture, shows neither the command's default key nor whether the chosen key conflicts, and steals keys silently (**Findings 5 & 6**).
  - Smuggles dialog state in four 1×1-pixel Edit controls that capture Tab focus (**Finding 15**), puts `+TabStop` on a click-only text label, and puts `&A`/`&R`/`&D`/`&C` mnemonics on immediate-action buttons so typing `R` or `D` while a checkbox is focused immediately destroys/disables the shortcut (**Finding 15**).
- **Overview (`PanelCustomKeysMiniManager`, `quick-picto-viewer.ahk:61336-61422`)**:
  - Passive viewer rather than a manager: no Edit/Disable/Restore/Reset actions on rows, no context menu, `Enter` on a row triggers `&Customize` (closing the panel and opening Quick Search!), double-click in empty space opens the focused row, toggling dark mode / large fonts resets the chosen context, and opening from a tool panel closes the tool (**Findings 7 & 16**).

---

## 2. Holistic Redesign Suggestions

The design below is structured as **6 clean pillars** that fit QPV's AHK v1 architecture cleanly without requiring a rewrite of all 1,330 lines of `processDefaultKbdCombos()`.

---

### Pillar 1 — Function-Centric Override Model (Kill Dead Markers & `?_generic`)

Replace the single overloaded `userCustomKeysDefined` table with a **canonical override store** plus **pure derived indices**, rebuilt deterministically on every load/save:

```text
Canonical store (source of truth):
  kbdOverrides[ctx][func] := { mode: "bind" | "disable"
                             , key: canonKey        ; "" when mode="disable"
                             , defaultKey: defKey   ; optional hint/fallback
                             , label: menuName      ; display fallback only
                             , menu: menuLocation } ; display fallback only

Derived indices (rebuilt from kbdOverrides, never mutated directly):
  kbdByKey[ctx][canonKey]  -> func                  ; ONLY active mode="bind" entries with IsFunc(func)
  kbdAltKeys[ctx "!" ch]   -> 1 / 0                 ; derived from kbdByKey + disabled default Alt+ch
  kbdOrphans[]             -> [ {ctx, func, ...} ]  ; entries where !IsFunc(func) — never enter kbdByKey!
```

**Hard invariants (enforced by the store, impossible to violate):**

1. At most **one** override record per `(ctx, func)`.
2. At most **one** active binding per `(ctx, canonKey)` in `kbdByKey[ctx]`.
3. **No dead markers. No `?_generic` lines. No key-slot disable records.**

**Clean dispatch rules (`KeyboardResponder` + `processDefaultKbdCombos`):**

1. **Custom key lookup**: Check `func := kbdByKey[ctx][givenKey]`.
   - If found and eligible in the current state (`canRunCustomFunc(func)` — see Pillar 3): invoke `func` (with default args / `allowLoop` — see Pillar 3) and **return handled**.
   - If found but *not* offered in the current state (e.g., an image-only command at the welcome screen, or a selection command with no selection): **fall through** to `processDefaultKbdCombos()` (**fixes Finding 10**).
2. **Default dispatch (`processDefaultKbdCombos()`, `:2300-2323`)**:
   - Resolve `func2Call` normally.
   - Check `ov := kbdOverrides[ctx][func2Call[1]]`.
   - If `ov` exists:
     - When `ov.mode = "disable"`: suppress `func2Call` (do not run).
     - When `ov.mode = "bind"`: suppress `func2Call` (either unconditionally for all default keys of that function, OR only when `KbdKey_Eq(givenKey, ov.defaultKey)` — see **Decision 1** below regarding `G`/`Shift+G` and `=`/`Numpad+`).
   - Otherwise execute `func2Call`.

**Clean UI hint rules (`kMenu()` & `coreprocessTlbrTooltip()`):**

For a menu item `(func, defaultHintKey)` in current context `ctx`:

1. If `ov := kbdOverrides[ctx][func]` exists:
   - `ov.mode = "bind"` → show `KbdKey_ToHuman(ov.key)`.
   - `ov.mode = "disable"` → strip hint (show none).
2. Else (function uses its default):
   - If `defaultHintKey != ""` and `kbdByKey[ctx][defaultHintKey]` is actively bound to a *different* function → strip hint (another custom command owns that key).
   - Otherwise → keep default hint untouched.

**What this single change eliminates automatically:**

- **Finding 1** (shared default key no longer kills the sibling function).
- **Finding 2** (disable never occupies `kbdByKey`, so it cannot shadow another function's custom key; no duplicate/stale lines can exist).
- **Finding 5, case 3** (binding & restoring `G` for `ZoomIn` never touches `kbdOverrides[2]["ToggleImgHistogram"].mode = "disable"`).
- **Finding 8** (`?_generic` ceases to exist — and **Disable** immediately works for *every* context in Panel 83).
- **Finding 13** (missing functions land in `kbdOrphans`, never poisoning `kbdByKey` or default keys).
- **Quick Search C & D** (no dead markers, no line-number collisions).

---

### Pillar 2 — Single Canonical Key Codec & Validator (`KbdKey_*` module)

Consolidate all 5 scattered key tables into **one** small cohesive module backed by one table:

- **One canonical internal key format**:
  - Keep QPV's existing `+^!` modifier order internally to match `constructKbdKey()` and `processDefaultKbdCombos()` without touching 1,330 lines of `If (givenKey=...)`, while standardizing human display to **`Ctrl+Alt+Shift+Key`** everywhere (fixing the mismatch between `processKkbdNameToHuman()` and `BtnApplyNewKbdShortcut()` at zero churn cost).
  - Replace all key comparisons with `KbdKey_Eq(a, b)` (`Return ("k" a) = ("k" b)` — string comparison, never numeric!), making **Finding 11** impossible even for `+9` vs `9` and `+0` vs `0`.
  - In `KbdKey_ToHuman(raw)`, always test `map.HasKey(base)` instead of truthiness (`map[base] ? ...`), permanently fixing **Small thing a** (`"00.1"` → `"0"`), and optionally retire `"00.1"` altogether.
- **Single bidirectional key table**:
  - Maps `VK code` ↔ `internal token` ↔ `human label` ↔ `bindable flag`.
  - Fix `"Up "` → `"Up"`, normalize `"Esc"` → `"Escape"`, include `` ` `` (`TILDA`) and `AppsKey` (**Small things f, g**).
  - Generate the dropdown list directly from this table (no hand-typed duplicate `keyzList` string, and `Choose` the matching item instead of prepending duplicates).
- **Post-normalization validator `KbdKey_Validate(canonKey)`** (**Finding 12**):
  - Runs *after* converting input to canonical form (never on raw UI text or dropdown indices).
  - Explicitly rejects:
    - Empty / `(None)`
    - Uninterceptable / critical keys: `Escape`, `^Escape`, `!Escape`, `+!Escape`, `+^Escape`, `+^!Escape`, `!F4`, `!Space`, `!Tab`, `+!Tab`
    - Shift + Numpad digit or `NumpadDot`: checked via `InStr(mods, "+") && RegExMatch(base, "i)^Numpad([0-9]|Dot)$")`.
  - Returns a clear, specific reason string to display inline in the dialog (e.g., *"Alt+F4 is reserved by Windows / QPV to close the window."*).

---

### Pillar 3 — Total Context Partition, Availability Fallback & Default Invocation Fidelity

1. **Make `defineKBDcontexts()` a total partition (eliminate `100: Unknown`, Finding 4)**:
   - Reorder/simplify the branches:
     1. Vector shape drawing (`5`)
     2. Paint brush / alpha mask painting (`4`)
     3. Live image editor tools (`3`)
     4. Files list / thumbnails mode (`1`) — `thumbsDisplaying=1 && maxFilesIndex>0 && CurrentSLD`
     5. Image view / welcome screen (`2`) — **default catch-all** (covers valid bitmap, undecodable file, loading image, missing file, and welcome screen).
   - Fix `defineKBDcontexts(3)` to iterate an explicit ordered array `[1, 2, 3, 4, 5]` instead of `Loop, % lp.Count()`.
   - Remove or invalidate the 100 ms cache whenever view/panel state changes (those 5 boolean checks cost microseconds, and stale context caching causes subtle race bugs on mode transitions).

2. **Make custom keys honor default arguments & `allowLoop` (Finding 9)**:
   - **Immediate bug fix in the two cycling functions**: In `ToggleImgColorDepth()` (`:11347-11350`) and `ToggleImgFX()` (`:11401-11404`), change `If (dir=1) ... Else ...` to `If (dir=-1) ... Else ...` so calling with no args (menu click, Quick Search, or custom key) cycles **forward**, and only explicit `-1` (`Shift+F`, `Shift+Q`) cycles backward.
   - **Unified invocation helper**: Extend `processDefaultKbdCombos(..., simulacrum=1)` to return `{call: func2Call, allowLoop: allowLoop}` (or a small lookup table for the ~11 menu functions that take keyboard args like `ToggleImgHistogram(1, "bar")`, `RandomPicture("key")`, `ToggleEditImgSelection("bar")`, `ToggleAdaptMode("bar")`, `alignImgSelection(...)`). When dispatching a custom key for `func`, retrieve its canonical keyboard call signature and `allowLoop` so a rebound key behaves identically to its default key—including quick-action bars and fast hold-to-repeat.

3. **De-side-effect `testFuncIsInMenus()` (Quick Search Seen in passing A)**:
   - In `BuildMainMenu()` (`:72005-72017`), guard `RemoveTooltip()` and `StopCaptureClickStuff()` behind `If (!mustPreventMenus && !simulateMenusMode)` so probing command availability never cancels an active cloner/texture/symmetry pick.
   - Longer term, keep `testFuncIsInMenus()` strictly pure/read-only (and invalidate its 200 ms cache on panel/mode change).

4. **Slideshow / animation playback compatibility (Seen in passing)**:
   - In `ProcessCriticalKeys()` (`lib/module-interface.ahk:2571-2579`), check if `keyu` is a custom binding in `kbdByKey[2]` whose target function is in the allowlist of playback-safe functions (e.g., `ToggleImgHistogram`, `ToggleInfoBoxu`, `ToggleImgFX`, `MenuChangeImgZoomPlus`, etc.) or playback-stopping navigation functions (`NextPicture`, `PreviousPicture`, ...), rather than only matching hardcoded default keys.

---

### Pillar 4 — Transactional, Atomic, Versioned Persistence

Replace the 4 scattered file-mutation paths with **one store API**:

- `KbdStore_Load()` — reads file, validates `IsFunc()` (routing unknown functions to `kbdOrphans`), builds `kbdOverrides`, `kbdByKey`, `kbdAltKeys`, updates menu bar if Alt mnemonics changed, records file mtime.
- `KbdStore_SetBinding(ctx, func, canonKey, meta)` / `KbdStore_SetDisabled(ctx, func, meta)` / `KbdStore_Restore(ctx, func)` / `KbdStore_RestoreContext(ctx)` / `KbdStore_RestoreAll()`:
  1. **Reload from disk first** if the file's mtime/size changed since last load (**fixes Finding 14** across multiple QPV instances).
  2. Mutate `kbdOverrides` in memory, preserving invariants (no line numbers anywhere).
  3. **Atomic save (`KbdStore_Save()`)**: write the full canonical file to `customKbdFile ".tmp"` (UTF-8), check `ErrorLevel`, then atomically swap via Win32 `MoveFileExW(tmp, target, 0x1 | 0x8)` (`MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH`). If anything fails, delete `.tmp`, keep the original file intact, and return `0` so **every** caller shows an error and keeps the dialog open (**fixes Finding 17** and **Small things b, c, d**).
  4. Rebuild derived indices & refresh menu bar.

**File format improvement (with seamless migration):**

- Keep `quick-picto-viewer-custom-kbd.ini` readable and future-proof—either a real INI format (`[Context.2]` + `ToggleImgHistogram=bind|^F9|G|Cycle histogram modes|\Interface\Show histogram` or `ToggleImgHistogram=disabled`) or a versioned `# format=2` line format.
- **Auto-migrate legacy `▪` files on first load** (backing up `.bak` once): drop `?_generic` lines, deduplicate last-line-wins per `(ctx, func)`, normalize `"Esc"`/`"Up "`/human keys, and write clean v2 format on next save.
- **Minimal authoritative data**: only `(ctx, func, mode, key)` are authoritative at runtime. Stored `label`/`menu` are display fallbacks for orphaned/unloaded commands only; `humanKey` is always computed on the fly from `canonKey` so formatting never drifts.
- **Reset integration**: Have `DeleteAllSettings()` (`:25896-25907`) also remove `customKbdFile` (or ask/state it clearly in the confirmation box — **Small thing k**).

---

### Pillar 5 — Redesigned UI & Workflow (Both Panels)

#### A. Shortcut Editor (`PanelDefineKbdShortcut`)

1. **Direct key-capture box + fallback dropdown/checkboxes**:
   - Focus lands on a *"Press new shortcut..."* capture control (subclassed edit or `WM_KEYDOWN` hook while focused): pressing `Ctrl+F9` immediately sets Key=`F9`, Ctrl=checked and displays `Ctrl+F9`.
   - Keep the existing Key dropdown + `Ctrl`/`Alt`/`Shift` checkboxes right below (synced bidirectionally with the capture box) for accessibility, mouse-only use, and keys like `Tab`/`Enter`/`Space` that dialog navigation might intercept.
2. **Live status & conflict readout right inside the dialog**:
   - Show the command's **Default shortcut** (e.g., `Default: G` or `Default: (None)`).
   - Whenever the selected combination changes, immediately check:
     - Validation (`KbdKey_Validate`) → show warning in status text and disable **Apply**.
     - Conflict check (against `kbdByKey[ctx]` *and* default bindings in `ctx`) → show live notice:
       - *"Matches this command's default shortcut (applying will restore default)."*
       - *"Already assigned to: Cycle histogram modes (custom / default)."*
   - On **Apply** with a conflict, show a clear confirmation dialog naming the displaced item and what will happen to it (**Fixes Findings 5 & 6**).
3. **Smart button states & safe keyboard navigation (Fixes Finding 15, Small things h, i)**:
   - Store dialog context in a static AHK object (`dlgState := {ctx, func, label, menu, defaultKey, currentMode, currentKey}`)—delete all 4 invisible 1×1 Edit controls (`txtLine2..5`).
   - Remove `+TabStop` from the context text label; place a proper `[?]` help button next to it (responds to both click and Space/Enter).
   - **Remove bare `&` mnemonics from destructive/immediate buttons** (or remove `&` on `Restore`/`Disable` so typing `D`/`R` while a checkbox is focused never fires them; `Enter` = Apply, `Escape` = Cancel).
   - Disable **Restore** when the command has no override in `ctx`; disable **Disable** when the command is already disabled or has no default/custom shortcut.
   - Keep focus restoration unified: on validation warnings or failed saves, stay in the shortcut dialog instead of closing it and stranding Quick Search behind the main window (**Small thing h**).
   - Enable **Disable** regardless of whether the dialog was opened from Quick Search or Panel 83.

#### B. Keyboard Shortcuts Manager (`PanelCustomKeysMiniManager`, Panel 83)

Transform it from a passive "overview" into a complete, keyboard-friendly manager:

1. **Rich, accurate table (no ghost rows)**:
   - Context selector dropdown (`Files list/thumbnails`, `Image view / welcome screen`, `Live image editor tools`, `Paint brush tools`, `Vector shape drawing`, plus an **"All contexts"** option).
   - Preserve selected context across `ToggleDarkModus()` / `ToggleLargeUIfonts()` via a persistent `lastKbdMgrContext` variable (**Finding 16**).
   - Optional filter/search box (filters by action name, shortcut, menu, or function) + toggle/tabs:
     - **Customized & Disabled** (fast overview of user overrides, including `{Orphaned / Missing}` rows highlighted cleanly)
     - *(Optional stretch)* **All commands in current context** — lets users browse and rebind *any* command without leaving the manager, while keeping Quick Search `F2` as the fast power-user shortcut.
   - Columns: `Shortcut` (shows custom key, `{Disabled}`, or `{Missing}`), `Action`, `Default`, `Menu`, `Status` (and `Context` when "All contexts" is selected).
2. **Full row actions (Fixes Findings 7 & 16)**:
   - **Double-click** (only when `A_EventInfo > 0`—fixes empty-space double-click), **`Enter`**, or **`F2`**: opens `PanelDefineKbdShortcut` on the selected row—whether `Custom` **or** `Disabled`.
   - **`Delete` key** or **Restore** button: immediately restores the selected row (Custom, Disabled, or Orphaned) to default.
   - **Disable** button: disables the selected command in its context.
   - **Right-click / `AppsKey` context menu on a row**: `Edit shortcut (Enter / F2)`, `Disable shortcut`, `Restore default (Delete)`, separator, `Restore all in this context...`, `Restore all shortcuts...`.
   - **Action bar buttons**: `Edit`, `Restore`, `Disable`, `Browse all (Quick Search)...`, `Reset...`, `Close` — and wire Panel 83 into `externalinvokedSettingsContextMenu()` (`:25909-25946`) / `decideBlockKbdKeys()` (`:623-670`) so `Enter` edits the focused row instead of firing `C&ustomize`.
3. **Non-destructive opening from tool panels (Finding 16)**:
   - Consider whether Panel 83 should open as its own modal/tool window (like Quick Search and `customKbdGUIA`) rather than via `createSettingsGUI()`, so users can inspect/edit Brush or Live Editor shortcuts *without* `createSettingsGUI()` silently destroying their active Brush/Transform tool panel.

---

### Pillar 6 — Structural Hygiene in Menus & Default Hints

- **Fix menu item identity collision (Finding 3)**: In `createMenuSelectionAlign()` (`:68212-68241`), give the Outside items distinct labels (e.g., `&Top (outside)`, `&Bottom (outside)`, `&Left (outside)`, `&Right (outside)`—or separate `Inside` / `Outside` submenus) so no two items in one menu ever depend on `` `tHint `` to tell them apart.
- **Stop smuggling raw default keys in Quick Search's `Keywords` column**: Store `defaultKeyRaw` as its own field in `objuA[indexu]` (and read it from `objuA[indexu]` by row index) instead of appending `▪^Z` to `Keywords` (**Quick Search small thing k**).
- **Audit duplicate & stale menu hints**: Clean up the 5 duplicate hints in Image View (`Delete`, `E`, `I`, `M`, `Numpad *` — **Finding 1**) and the inaccurate hints under Brush/Thumbs/Welcome (**Seen in passing**), so menu hints match what `processDefaultKbdCombos()` actually dispatches.
- **Delete dead code (Small thing j)**: Remove `MenuRestoreAnyContextDefaultKBD()`, the dead `"?2"` branch, unused `UImainTlbrList`/`UIuserTlbrList`/`EditWid`/`ml` in Panel 83, and the two pointless `loadCustomUserKbds()` calls in the preferences panel (`:59878`, `:59908`).

---

## 3. Suggested Phased Implementation Plan

This decomposes cleanly into 4 incremental, independently testable phases:

1. **Phase 1 — Key Codec + Data Model + Atomic Store** *(solves Findings 1, 2, 4, 8, 11, 12, 13, 14, 17, Small things a–d, f, g, j, k)*
   - Build `KbdKey_*` (single key table, string equality, canonical human formatting, post-normalization validator).
   - Build `KbdStore_*` (function-centric `kbdOverrides` + derived `kbdByKey`/`kbdAltKeys`/`kbdOrphans`, legacy `▪` auto-migration, reload-before-write, atomic `MoveFileExW` save).
   - Fix `defineKBDcontexts()` (no `100: Unknown`), `KeyboardResponder()` fallback (Finding 10), `processDefaultKbdCombos()` function-level suppression, `kMenu()`, `coreprocessTlbrTooltip()`, and `BuildMainMenu()` `simulateMenusMode` guard.
2. **Phase 2 — Command Fidelity & Menu Hygiene** *(solves Findings 3, 9, Small thing e, duplicate hints)*
   - Fix `createMenuSelectionAlign()` labels, `ToggleImgFX()`/`ToggleImgColorDepth()` default direction, default-args + `allowLoop` propagation for custom keys, `Keywords` column leak, and duplicate/inaccurate menu hints.
3. **Phase 3 — Shortcut Editor Upgrade (`PanelDefineKbdShortcut`)** *(solves Findings 5, 6, 15, Small things h, i)*
   - Remove the 4 hidden edits, add live default/conflict readout + confirmation dialog, optional direct key-capture box, fix mnemonics/TabStop/button states/focus return, enable **Disable** from Overview.
4. **Phase 4 — Manager Upgrade (`PanelCustomKeysMiniManager`)** *(solves Findings 7, 16)*
   - Row actions (Edit/Disable/Restore/Reset), keyboard handling (`Enter`/`F2`/`Delete`/`AppsKey`), context menu, preserved context on theme/font toggle, `"All contexts"` filter, orphaned-entry display, and optional non-destructive window mode.

---

## 4. Key Design Decisions to Settle Before Implementing

1. **Multi-key defaults when a command is *rebound* (`G` vs `Shift+G`, `=` vs `Numpad+`)**:
   - When `Cycle histogram modes` is moved from `G` to `Ctrl+F9`, should only `G` stop calling it (keeping `Shift+G` cycling backwards), or should all default keys of `ToggleImgHistogram` stop? (Note: for `Disable`, suppressing all default keys of the function is usually what users expect—or should `Shift+G` become its own distinct menu/function?)
2. **Conflict victim behavior when stealing another command's *custom* key (Finding 5)**:
   - After the user confirms stealing `Ctrl+F9` from `Cycle histogram modes`, should `Cycle histogram modes` **revert to its default key `G`** (if `G` is free—cleanest and reversible) or become explicitly **Disabled** (visible and restorable in the manager)?
3. **Key capture in `PanelDefineKbdShortcut`**:
   - Include a **"Press shortcut key" capture box** alongside the dropdown + checkboxes, or keep dropdown + checkboxes only (with live conflict preview and fixed mnemonics)?
4. **Manager window lifecycle (Panel 83)**:
   - Keep Panel 83 as a standard `createSettingsGUI(83)` panel (consistent with other panels, closes tool panels on open), or make it a standalone owned window (like Quick Search) so users can customize Brush/Editor shortcuts without closing their active tool?
5. **Keys file format & `DeleteAllSettings()`**:
   - Migrate `quick-picto-viewer-custom-kbd.ini` to a clean versioned format (auto-reading legacy `▪` files seamlessly), or keep the file strictly backward-compatible with older QPV binaries?
   - Should **"Restore ALL defaults"** also delete `quick-picto-viewer-custom-kbd.ini` (or leave it unless confirmed)?

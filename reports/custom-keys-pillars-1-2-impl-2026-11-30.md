# Custom keyboard shortcuts: Pillar 1 & Pillar 2 implementation summary, 2026-11-30

Commit: `5635f97` (`development`).  
Companion to [custom-keys-panels-audit-2026-11-30.md](custom-keys-panels-audit-2026-11-30.md) and [custom-keys-design-suggestions-2026-11-30.md](custom-keys-design-suggestions-2026-11-30.md).

Implemented **Pillar 1** (function-centric override store, clean v2 INI format, conflict handling, dispatch/menu/tooltip integration) and **Pillar 2** (canonical key codec and post-normalization validator) in `quick-picto-viewer.ahk`.

## Design decisions applied

1. **Multi-key default suppression**: On rebind (`mode="bind"`), suppress only the command's recorded default key (e.g. `G` stops, `Shift+G` stays; `=` stops, `Numpad+` stays); on Disable (`mode="disable"`), suppress all default keys of that function.
2. **Conflict victim policy**: When a new custom binding takes a key already held as a custom shortcut by another command, revert the displaced command to its default key (remove its override).
3. **Conflict confirmation**: `BtnApplyNewKbdShortcut()` prompts before taking a key that is already in use, naming the displaced command for both custom and default conflicts.
4. **File format**: Switched `quick-picto-viewer-custom-kbd.ini` to a clean UTF-8 v2 INI format (`[Format]` `Version=2`, `[Context.<id>]`), with no legacy v1 backward compatibility.

## What changed

- **Canonical key codec & validator (`KbdKey_*`)** (`quick-picto-viewer.ahk:25993-26163`):
  - Consolidated all duplicated key maps into a single 90-key bidirectional table (`KbdKey_Table`), adding `` ` `` (`TILDA`) and `AppsKey`, removing the trailing space on `"Up"`, and normalizing `"Esc"` → `"Escape"`.
  - Standardized human display order to `Ctrl+Alt+Shift+Key` everywhere, fixed `"00.1"` → `"0"` via `HasKey()` checks instead of truthiness, and replaced numeric `=` key comparisons with text-safe `KbdKey_Eq()` (fixes Finding 11 & Small things `a`, `f`, `g`).
  - Added post-normalization `KbdKey_Validate()` rejecting `Escape` (and Windows-reserved Escape combos, while keeping `Shift+Escape` / `Ctrl+Alt+Escape`), `Alt+F4`, `Alt+Space`, `Alt+Tab`, `Shift+Alt+Tab`, and `Shift` + Numpad `0–9`/`.` (fixes Finding 12).
  - Generated the shortcut dialog's dropdown directly via `KbdKey_DropdownList()` using `Choose` with no duplicate slot-1 entries.

- **Function-centric override store & v2 INI (`KbdStore_*`)** (`quick-picto-viewer.ahk:39318-39579`):
  - Replaced `userCustomKeysDefined`, dead markers, and `?_generic` lines with canonical `kbdOverrides[ctx][func]` plus deterministically rebuilt `kbdByKey[ctx]["k:" rawKey]`, `userCustomAltKeys`, and `kbdOrphans` (`!IsFunc()` entries that never enter active dispatch; fixes Findings 1, 2, 8, 13).
  - Switched `quick-picto-viewer-custom-kbd.ini` to a clean UTF-8 v2 INI (`[Format]` `Version=2`, `[Context.<id>]`, `func=bind|key|defaultKey|label|menu` or `func=disable||defaultKey|label|menu`), reloaded before mutations (fixes Finding 14), and saved atomically via temp file + `MoveFileExW` (`MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH`) with read-only check and in-memory rollback on failure (fixes Finding 17 & Small things `b`, `c`, `d`).
  - Implemented `KbdStore_IsDefaultSuppressed()`: rebind suppresses only the recorded default key (keeping `Shift+G` / `Numpad+` working), while Disable suppresses all default keys of the function.

- **Dispatch, menus, tooltips, shortcut dialog & Panel 83**:
  - `KeyboardResponder()` (`:929-964`) falls through to `processDefaultKbdCombos()` (`:2302-2306`) when a custom binding's function is not offered in the current state (fixes Finding 10).
  - `BtnApplyNewKbdShortcut()` (`:26296-26397`) detects both custom and default conflicts (including from Panel 83 via `simulacrum=2` in `HKifs()` `:542-558`), prompts with the displaced command name, reverts displaced custom bindings to default, and handles own-default conflicts cleanly without losing the current key on cancel (fixes Findings 5 & 6).
  - `PanelDefineKbdShortcut()` (`:26624-26728`) stores dialog state in `kbdDefineState` (removing the 4 invisible 1×1 Edit controls), enables `&Disable` from Panel 83, and keeps the dialog open on validation or write errors (fixes Finding 15's hidden fields & Small thing `h`).
  - `PanelCustomKeysMiniManager()` (`:61596-61702`) lists real bound, `{Disabled}`, and `{Missing}` rows (no `generic`/`ALL` ghosts), ignores empty-space double-clicks, and lets double-click edit/restore any row by function identity even after sorting (fixes Finding 7 & part of Finding 16).
  - Updated `kMenu()` (`:72598-72630`), `coreprocessTlbrTooltip()` (`:108997-109032`), and `testDefaultKbdComboBound()` (`:26528-26541`), and removed dead `MenuRestoreAnyContextDefaultKBD()` / `updateCustomUserKbds()` / `restoreDefaultCustomUserKbds()`.

## Verification

- Syntax check with stock AutoHotkey 1.1.37.02 (`/ErrorStdOut /iLib /dev/null`): exit `0`, zero warnings/errors.
- End-to-end headless Wine + AutoHotkey 1.1.37.02 test suite (`tests-p12.ahk`, 107 assertions covering all 90 key round-trips, validation rules, shared default keys, disable/rebind ordering, conflict confirmation & victim revert, own-default reclaim, `?_generic` elimination, Welcome Screen fallback, `Shift+9`/`0`/`Restart` Esc, orphan handling, multi-instance external edits, read-only INI rollback on Apply/Disable/Restore, `coreprocessTlbrTooltip()`, Panel 83 row actions & cross-context edits, Alt mnemonics, and legacy v1 ignore): **107/107 PASS, 0 FAIL**.

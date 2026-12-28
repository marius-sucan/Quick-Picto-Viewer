# The main toolbar: problems with mouse and keyboard interaction

2026-12-27. An audit; no application code was changed. Sources read at `7d001d6` (branch development).

**Asked:** identify problems with the interaction (mouse and keyboard) of the main application toolbar, created by `CoreGUItoolbar()`, from a deep analysis.

**What was done:**

- everything between a click or a key and the action of a button was read: the message handlers, `tlbrInvokeFunction()`, both branches of `processToolbarFunctions()`, the tooltips, the keyboard navigation, the rebuilds of the toolbar;
- the real application ran under headless Wine (stock AutoHotkey 1.1.37.02), with mouse and keyboard input sent by a second process;
- quick clicks were tested on one icon and alternating between different icons, 120 to 900 ms apart;
- for 13 states of the application (image, thumbnails, welcome screen, selection, seven panels or modes), every button was listed with its left action, its right action and its tooltip, and the three were compared.

Each finding is marked **(run)** when it was seen happening, or **(read)** when it comes from the code only. Line numbers are those of `quick-picto-viewer.ahk` unless a file is named.

**Status, 2026-12-28.** Findings 1, 3, 4 and 5 are fixed, on Marius's answers; ✅ marks them. Each was run again at `94fb197` before any change. Finding 1 is in `f36e52e`, finding 3 in `91e00a5`, finding 4 in `6967834`, finding 5 in `a5dcb2f`. The other findings are untouched. The figures under «Status» come from the same tests, on the fixed text; nothing was run on Windows.

**Status, 2026-12-28, later.** Finding 2 is fixed in `e0ce52b`, on Marius's rule and answers; the choices that go beyond them are listed under the finding. In `2b6434a`, also on Marius's decision, the menus return the keyboard to the toolbar.

**Status, 2026-12-28, evening.** Findings 6 to 11 are fixed, one commit each: 6 in `962a946`, 7 in `c653361`, 8 in `28a9350`, 9 in `aaf102f`, 10 in `1c81d33`, 11 in `87b9251`. Each was run again at `ac17ad4` before any change, and all six were still there. Nothing was run on Windows.

**Status, 2026-12-28, night.** Findings 12, 13, 14, 19, 20, 22 and 23 are fixed, one commit each: 12 in `8002c80`, 13 in `eabba63` and `1a4c31a`, 14 in `977bffa` and `5602444`, 19 in `522c9ee`, 20 in `18ab1d0`, 22 in `22dc01d`, 23 in `af38757`. Each was run again at `55c6883` before any change, and all seven were still there; some rows of finding 22 turned out to be wrong, see its status. Findings 15 to 18 and 21 are untouched. Nothing was run on Windows.

## Words used here

| Word | Meaning |
|---|---|
| instant button | a button that acts when the mouse button goes down, so that it can repeat while held (`btnType=1`): the handle, undo, redo, rotate, loupe, zoom in, zoom out, pan, viewport grid |
| ordinary button | any other button; it acts when the mouse button is released |
| live panel | a panel that leaves the image and the toolbar usable, such as the brush or the transform panel (`imgEditPanelOpened=1`) |
| regular panel | any other panel; the toolbar is dimmed and clicks pass through it |
| keyboard mode | the state after Shift+Tab, when the arrow keys move along the toolbar (`isToolbarKBDnav=1`) |

## The findings at a glance

| No. | Finding | Weight | Seen |
|---|---|---|---|
| 1 | ✅ Quick clicks are lost, on the same icon and between different icons; a quick click on redo after undo can even run undo again | high | run |
| 2 | ✅ After most actions run with Enter, the toolbar loses the keyboard; a second Enter then opens the thumbnails list, and the next click in the viewport is ignored | high | run |
| 3 | ✅ A right-click on the wet brush, with no panel open, leaves the application in painting mode | high | run |
| 4 | ✅ A right-click on the crop button resizes the image while the transform panel is open, and the tooltip does not say so | high | run |
| 5 | ✅ Enter on the colours swatch does one thing or another, depending on where the mouse pointer is | medium | run |
| 6 | ✅ Space does nothing on the rotate button | medium | run |
| 7 | ✅ Digit keys: 0 does nothing, 1 is the handle, the numeric keypad does nothing | medium | run |
| 8 | ✅ With a customized toolbar, the colours swatch can be painted over another button in the thumbnails | medium | run |
| 9 | ✅ Screen readers: button names are raw identifiers, and instant buttons cannot be activated | medium | run |
| 10 | ✅ Tooltips do not come back on the same button, or do not come at all | medium | run |
| 11 | ✅ In the flood fill panel, two buttons mix up the brush and the flood fill | medium | run |
| 12 | ✅ A right-click on the zoom buttons changes the font size and the size of the toolbar, unannounced | medium | run |
| 13 | ✅ The mouse wheel over the toolbar changes a slider of the open panel | medium | run |
| 14 | ✅ Pan: the double-click reset does not work; in other view modes the button is silent | medium | run |
| 15 | Dragging the attached toolbar is undone at once; the place of a detached one is not remembered | medium | run / read |
| 16 | Rotate and the loupe use most of a processor core while held still | low | run |
| 17 | With a slider pop-up open, a click on another button only closes the pop-up | low | run |
| 18 | In keyboard mode, other keys vanish without a word | low | run |
| 19 | ✅ Up and Down skip every second button on the welcome screen | low | run |
| 20 | ✅ The favourites menu opens at the mouse pointer when called from the keyboard | low | run |
| 21 | Buttons that do nothing, silently | low | run |
| 22 | ✅ Right-click actions missing from the tooltips | low | run |
| 23 | ✅ Shift+Tab can go to the dimmed toolbar while a regular panel is open | low | run |

## High weight

### 1. ✅ Quick clicks are lost, or run the wrong action (run)

There are three separate causes. The times below are from one press to the next.

**Clicks on the same icon**

| Test | Result |
|---|---|
| 2 clicks on undo, 180 ms apart | 1 step undone |
| 4 clicks on undo, 180 ms apart | 1 step in one run, 2 in another |
| 2 clicks on zoom in, 180 ms apart | 1 zoom step |
| 2 clicks on zoom in, 900 ms apart | 2 zoom steps |
| 2 clicks on next image (an ordinary button), 180 ms apart | 2 images forward |

**Clicks that alternate between different icons** (clicks that acted, out of the clicks made)

| Icons | 120 ms | 180 ms | 250 ms | 400 ms |
|---|---|---|---|---|
| undo, redo | 5 of 16 | 8 of 16 | 6 of 16 | 13 of 16 |
| zoom in, zoom out | 2 of 4 | 1 of 4 | 3 of 4 | 4 of 4 |
| next image, previous image | 3 of 8 | 3 of 8 | 7 of 8 | 7 of 8 |
| information, flip | 2 of 4 | 2 of 4 | 4 of 4 | 4 of 4 |

#### 1a. The second click on the same instant button

Windows sends the second of two quick clicks on one control as a double-click message (`WM_LBUTTONDBLCLK`), not as a second button-down. The instant buttons are started only by button-down, in `WM_LBUTTONdown()` (108419). `OnLButtonDblClk()` (110498) does nothing for the toolbar, and the click that arrives on release is dropped on purpose for instant buttons (110448). This does not concern different icons: there, Windows sends two ordinary button-downs.

#### 1b. The first button is still at work when the second is pressed

`tlbrUndoAction()` (111212), used by undo and redo, waits 200 ms after each step, then repeats if the mouse button is down. It does not check that it is still *the same* press. So, when another icon is pressed within those 200 ms:

- if that press is over before the wait ends, it is lost;
- if it is still held when the wait ends, **the first action runs again**. Undo followed by redo, 250 ms apart, undid two steps and redid none. This happened at 120, 250 and 300 ms.

The zoom loop (`tlbrZoomINout()`, 111009) has the same flaw: with zoom in, zoom out, zoom in, zoom out at 180 ms, one single call zoomed in three times.

This was checked in the test copy: with the wait of undo and redo ending as soon as the button is let go, undo and redo at 180 and 250 ms went from 14 of 32 clicks to **32 of 32**, with no repeated undo.

#### 1c. A click during the repaint of the image

About 0.4 s after an undo or a zoom, the image is repainted (`dummyTimerDelayiedImageDisplay()`, 17767). During that time `imageLoading` is 1, and `tlbrInvokeFunction()` (110434) refuses every click, without a message. This concerns all buttons. In 18 further undo and redo pairs, 300 to 900 ms apart, every click that arrived with `imageLoading=1` was lost. It explains the losses at 400 ms, and part of those between next and previous image.

**Fix:**

- 1a: in `OnLButtonDblClk()`, treat a double-click on an instant button as a button-down. Small.
- 1b: end the loops of undo, redo and zoom when the button is let go. Small. 1a needs it too, otherwise the second click arrives during the wait.
- 1c: a choice for you, question 1.

**Status: fixed in `f36e52e`**, on Marius's answer to question 1: a click made during the repaint runs once the repaint ends.

- 1a: `OnLButtonDblClk()` passes a double-click on an instant button to `WM_LBUTTONdown()`.
- 1b: `isTlbrBtnHeld()` ends the repeats of undo, redo and zoom as soon as the button is let go, or pressed on another toolbar button. A held button repeats at the same rate as before, also when the pointer slides off the toolbar. The pause of 50 ms after an action, during which clicks are refused, no longer applies to instant buttons.
- 1c: `runLateTlbrClick()` keeps one click, never a queue: a newer click replaces it, and it is dropped after one second, or when the toolbar has been rebuilt without that button. Two buttons still refuse such a click: the colours swatch, because its action depends on where the pointer is by then, and delete, because the file on screen may not be the one that would be deleted. Enter pressed during the repaint is refused as before.

Clicks that acted, out of the clicks made:

| Test | Before | After |
|---|---|---|
| undo and redo, 120 to 400 ms apart | 14 of 24 | 23 of 24 |
| undo and redo, 320 to 700 ms apart | 45 of 64 | 64 of 64 |
| zoom in, zoom out, information, flip, alternating | 30 of 48 | 41 of 48 |
| next and previous image, zoom, flip, alternating | 24 of 40 | 32 of 40 |
| three clicks on the same icon | 46 of 72 | 67 of 72 |

Most of the clicks still lost were 120 or 180 ms apart: with one waiting click only, a second click made during the same repaint replaces the first.

### 2. ✅ The toolbar loses the keyboard after most actions (run)

In keyboard mode, Enter was pressed on eight buttons, one at a time. After next image, zoom in, flip, image sizes and copy, the main window had the keyboard, not the toolbar. Only rotate (by 45°) and the information button kept it. The adjust colours button opens a panel, which rightly takes it.

What follows from it:

- **Enter, Enter on "next image"**: the first goes to the next image, the second is taken by the main window and opens the thumbnails list.
- An arrow key pressed after an action works on the image, not on the toolbar.
- `isToolbarKBDnav` stays 1, so the next click in the viewport is ignored: `WinClickAction()` (10154) only turns keyboard mode off and returns.

The cause is `createGUItoolbar()`, 113213-113214: whenever the toolbar is the active window, it activates the main window or the panel. It runs on a timer after nearly every repaint, even when nothing on the toolbar changed. Because of the timer, the moment of the loss varies.

Closing a slider pop-up with Escape does the same (110808).

**Fix:** in keyboard mode, leave the toolbar active, and after a rebuild put the focus back on the same button. Also clear `isToolbarKBDnav` whenever another window becomes active. Small to medium.

**Status: fixed in `e0ce52b`**, on Marius's rule: the buttons that open menus or panels lose the keyboard; the repeatable ones and the toggles keep it. **Changed in `2b6434a`**, also on Marius's decision: the menus return the keyboard to their button; see «The menus» below.

Every distinct action was run with Enter or Shift+Enter at `acab530`, in thirteen states of the toolbar, then again on the fix:

| What the action does | Before | After |
|---|---|---|
| opens a menu, closed with Escape | 15 of 16 kept the keyboard | all gave it up in `e0ce52b`; all keep it since `2b6434a` |
| opens a panel | all gave it up, but the next click on the image was ignored | all give it up, and the click counts |
| opens nothing | about half lost it | all keep it, except those named below |
| undo, zoom, flip: Enter three times | the first one acted | all three act |

What decided it was whether the toolbar was refreshed after the action, not the button. One more consequence was found: after Enter on "next image", Escape closed the application, when nothing was unsaved, instead of leaving the toolbar.

The same button can open a panel in one state and be a toggle in another, for example "adjust colours", so the rule follows what the action did, not a list of buttons:

- `createGUItoolbar()` leaves the keyboard on the toolbar in keyboard mode, and `restoreTlbrKbdFocus()` puts it back on the same button after a rebuild. The button is looked up by its identifier: some changes of the toolbar reuse the same buttons for other actions.
- The panels end keyboard mode. A click inside a panel does too, so the next click on the image counts.

Marius's answers:

- Delete gives up the keyboard. In image view, without a selection, it asks nothing, even with "always prompt" on, so a second Enter would have deleted a second file.
- A pop-up slider closed with Escape returns the keyboard to its button.
- The thumbnails button keeps it: the focus moves to its counterpart, and a second Enter switches back.
- The actions that open nothing and are no toggles keep the keyboard: copy, cut, paste, crop, invert, first and last image.
- The slideshow gives it up, although it is a toggle: it used to need two presses of Escape to stop, the first one being taken by the hidden toolbar. So do colour picking and the clone source, where the next step is a click on the image.

Choices made while fixing, not covered by the rule or the answers; each is a small change to reverse:

- The file and colour dialogs count as panels.
- Shift+Enter on delete, which removes the entry from the list, gives it up as well.
- When the button is gone after the action (pen, freeform selection, alpha mask painting, apply, close, cancel), the open panel or the main window gets the keyboard.

What to expect:

- A held Enter now repeats the action: next image ran 9 to 14 times in 2 seconds. This also holds for cut, paste and invert, and in the thumbnails list for rotate and flip, which rewrite the image file.
- A click on the image while the toolbar has the keyboard still only leaves the toolbar. That is the guard from `ee0263b`; only the clicks ignored after the toolbar had lost the keyboard are fixed.
- The tooltip shown by the arrow keys is not shown again after an action.

The menus (`2b6434a`):

- After Escape, or after an item that opens nothing, the keyboard is back on the button that opened the menu.
- The items that open something else give it up: `OpenFavesEntry()`, `OpenRecentEntry()`, `OpenDirsFavedEntry()`, `tryOpenGivenFolder()`, `OpenDialogFiles()`, `openFoldersDialogWrapper()`, `openFileDialogWrapper()`.
- So do the items that continue in the image: the slideshow, `MenuGoPlaySlidesNow()`; the vector drawing, `startDrawingShape()`; colour picking, `changeBrushColorPicker()`; the clone source, `BtnSetClonerBrushSource()`; alpha mask painting, `toggleAlphaPaintingMode()`. Without this, the slideshow needed two presses of Escape to stop, and the first click on the image was lost.
- `OpenSLD()` does not give it up, because the refresh button calls it too, when a files list is open.
- The folder tree and the quick search end keyboard mode when they open, because they are not ordinary panels. Hiding the toolbar ends it too, and so does the next refresh of the toolbar when another window is active, for example after a message box.
- After an item was picked, the first click on the image only leaves the toolbar, as after any toggle.
- A recent or favourite entry that no longer exists gives up the keyboard, although nothing opens.

A message box was run for real this time; the file dialogs were stand-ins.

Clicks with the mouse are unchanged. Not covered: in Wine, file dialogs, message boxes and the recycle bin were replaced by stand-ins.

### 3. ✅ A right-click on the wet brush leaves the application in painting mode (run)

`changeBrushWetness()` (84544) sets `liveDrawingBrushTool := 1` without checking that a brush panel is open. The toolbar calls it from everywhere (111367). With a selection on the image and no panel open:

| Action | Before the right-click | After it |
|---|---|---|
| key `]` | image brightness goes up | brush size goes up |
| right-click on undo (undo the selection) | one step back | nothing, no message |
| rotating the selection by its shortcut | rotates | nothing, no message |

It lasts until a panel is opened. The tooltip, "Soft wet brush", does not mention the right-click. The right-click itself works only if the last brush used was the soft, bulge or pinch one; otherwise it does nothing.

**Fix:** set the flag only when panel 64 is open. One line. The same assignment in the other brush functions called by the toolbar deserves the same check.

**Status: fixed in `91e00a5`**, on Marius's answer: the right-click works only while the brush panel (64) is open, and does nothing otherwise. The fault was wider than described above: with the fill, insert text, alpha mask or simple colours panel open, the same right-click turned on alpha mask painting. In the brush panel, the tooltip now announces it («R: Decrease wetness», or «deform intensity» for bulge and pinch), when the brush has that option. No other button of the toolbar reaches such an assignment without the brush panel, alpha mask painting or the flood fill panel.

### 4. ✅ A right-click on crop resizes the image under the transform panel (run)

With the transform panel open (31), the tooltip of the crop button says only "Cycle through shapes to clip the image object". A right-click resized the image itself, from 2400 x 1800 to 632 x 631, with the panel still open. An undo level was recorded.

The button's right branch (111380) does not look at the open panel. The keyboard shortcut for the same command, Alt+R, works only with no panel open (1425).

In the same panel, a right-click on the selection button (111435) turns the selection off, while its tooltip says only "Toggle image object visibility".

**Fix:** no right action in panels 24 and 31, or announce it. See question 3.

**Status: fixed in `6967834`**, on Marius's answers: the right-click on crop works only with no panel open, and its tooltip mentions it only then. This covers both of its actions, the resize and, without a selection, auto-crop. It also resized the image under the alpha mask panel (70) and was offered in the simple colours panel (89). In panels 24 and 31, a right-click on the selection button does nothing; elsewhere it is unchanged.

## Medium weight

### 5. ✅ The colours swatch, from the keyboard (run)

`tlbrActColorsSwatch()` (110554) decides between "choose colour" and "swap colours" from the position of the mouse pointer. From the keyboard, with the pointer over the image, Enter swapped the two colours. With the pointer over the left part of the swatch, Enter opened the colour dialogue. The tooltip announces Enter as "Choose colour".

**Fix:** pass on that the call came from the keyboard, and ignore the pointer then. Small.

**Status: fixed in `a5dcb2f`**: in keyboard mode, Enter always chooses the colour, wherever the pointer is. Shift+Enter still swaps the colours.

### 6. ✅ Space on the rotate button (run)

`KeyboardResponder()` accepts Space and Enter alike, but the loop of `tlbrChangeStuffRotation()` (110668) checks only the Enter key. Enter turned the image by 5° for every 120 ms held; Space did nothing. For this test, the check of the held key was changed in the test copy, because simulated keys do not count as physically held.

**Status: fixed in `962a946`.** Space held for 500 ms now turns the image as far as Enter does.

### 7. ✅ Digit keys (run)

- **0** is meant to go to button 10, but the digit 0 arrives as `00.1` (`constructKbdKey()`, 563), so a button that does not exist is asked for.
- **1** is the handle and **2** the first real button; Home goes to 2.
- The numeric keypad digits do nothing.
- The help shown by H does not mention the digits.

**Status: fixed in `c653361`**, on Marius's answer: 1 to 9 and 0 reach the first ten buttons after the handle, so 1 goes where Home goes. The numeric keypad works too, and the help mentions the digits. A digit without a button does nothing.

### 8. ✅ The colours swatch over another button (run)

When the view changes and the new toolbar has as many buttons as the old one, the buttons are kept and only their icons and actions change (112286). `tlbrIconzList` then still holds the entries of the buttons that are gone, by name, and they lead to the control now used by another button.

`updateTlbrColorsSwatch()` (49331) finds the swatch by name and paints it. It runs each time a panel opens or closes. The test used a customized toolbar with two lists of equal length: settings, open, colours swatch, information for the image view; settings, open, search, list view for the thumbnails. After a panel was opened and closed over the thumbnails, the search button showed the colours swatch. It still searched.

The default toolbar is safe, because the swatch is the last button in both views.

**Fix:** remove the old entries when the buttons are reused. Small.

**Status: fixed in `28a9350`**, as proposed. After four changes between two customized toolbars of equal length, no name led to another button.

### 9. ✅ Screen readers and other assistive programs (run)

- The name of a button is its identifier, such as `BTNnavNextImgu`, until the mouse has been over it. Only `WM_MOUSEMOVE()` sets the name (~113926). Moving along the toolbar with the keyboard never does.
- The name is written once per hover, so it keeps old values, for example of the undo level.
- Assistive programs activate a button with the message `BM_CLICK`. Ordinary buttons then work only if the mouse pointer is not to the left of or above the toolbar (110451-110456). Instant buttons never work (110448).

**Fix:** set the names when the toolbar is built and when the state changes, from `tlbrDecideTooltips()`. Medium.

**Status: fixed in `aaf102f`**, in a simpler way than proposed, on Marius's answer:

- The name is the fixed, readable one from the table of the icons, such as "Next image in the list". It holds no shortcuts and no current values, so it cannot be outdated. The code that wrote names on hover is gone.
- The mouse press of an instant button is no longer passed on to the button. A click that still reaches it therefore comes from an assistive program, and it runs. The position of the mouse pointer no longer matters, except on the first two pixels of the toolbar, where accidental clicks are still refused.
- `BM_CLICK` was tested on six buttons, with the pointer in four places, posted and sent by another process: 24 of 24 ran, once each. Before the fix, 4 of 24 did, all on ordinary buttons.
- On the rotate button, such a click turns the image by 5°, as the tooltip says. The same now happens after a very short press of Enter or Space, and after a mouse click made while the image is loading. An ordinary mouse click without dragging still turns nothing.

### 10. ✅ Tooltips (run)

All in `WM_MOUSEMOVE()` (113866) and `DelayedToolbarTooltips()` (113850):

- **No return.** After a tooltip was shown on a button, leaving the toolbar and coming back to the same button shows nothing. Another button must be visited first. The condition asks for both a new button and a new text (`prevCtrlHover!=ctrlHover && prevMsg!=msgu`).
- **None at all.** Movements within 155 ms of the last one are skipped, with nothing to catch up. When the pointer goes from one button to the next and stops there within that time, no tooltip comes until it moves again.
- **Old state.** The text is made on hover and shown 300 ms later. If the click falls in between, the tooltip shows the state before the click: after an undo to level 6 of 7 it said "7/7", and after switching the paint mode to INSIDE it said "ANYWHERE".

**Fix:** make the text when it is shown, forget the last button when the pointer leaves, and use a timer that restarts instead of a skip. Small to medium.

**Status: fixed in `1c81d33`**, as proposed. On Marius's answer, a click hides the tooltip, and it returns only after the pointer has left the button.

### 11. ✅ The flood fill panel (run)

- **Opacity:** a left-click opens the slider of the flood fill opacity, a right-click the slider of the *brush* opacity (111488).
- **Fill mode icon:** when the panel opens, the icon is drawn from the brush option, not from the flood fill one (112232). With the brush on OUTSIDE and the flood fill on ANYWHERE, the icon said outside and the tooltip said anywhere. The first change of the mode corrects it.

**Status: fixed in `87b9251`.** On Marius's answer, a right-click on opacity opens the flood fill opacity, the same slider as a left-click. The icon matched the mode in all five combinations tested.

**✅ Seen on the way, fixed in `10c16dd`, on Marius's word:** the list of modes inside the panel did not update this icon, in the flood fill panel and in the brush panel. The icon now follows every change made in the list, also one made while the toolbar is hidden.

### 12. ✅ Right-click on zoom in and zoom out (run)

It changes the font size of the texts on the viewport (111514-111517). The buttons are sized from that font, so the whole toolbar changes size as well: two right-clicks made it 86 pixels wide instead of 74, and the buttons moved under the pointer. In the image view, the tooltip says only "Zoom in".

**Status: fixed in `8002c80`**, on Marius's answer: the right-click opens the adapt modes menu, the same as on the image sizes button, and the tooltips say so. The menu opens next to the button; opened with Shift+Enter, it returns the keyboard to it. Over the thumbnails, the right-click does nothing.

### 13. ✅ The mouse wheel over the toolbar (run)

With the brush panel active and one of its sliders focused, three wheel steps over the toolbar changed the brush opacity from 200 to 194. Over the viewport, the same wheel steps go to the image. `dispatchMouseWheel()` (`lib/module-interface.ahk` 108) sends every wheel movement outside the main window to `adjustWheelNumbersEditFields()`, which moves the focused slider of the panel wherever the pointer is.

**Status: fixed in `eabba63` and `1a4c31a`**, on Marius's answer: the wheel over the toolbar is ignored. This also holds when Windows sends the wheel to the focused slider instead of the control under the pointer. One exception: a pop-up slider still follows the wheel in that case, because its button is usually under the pointer.

### 14. ✅ The pan button (run)

- A double-click is meant to put the image back at the origin (111242). It did not, because of finding 1a: the second click never arrives.
- When the image is adapted to the window, the button does nothing and gives no message.

Since finding 1 was fixed, the double-click reset works: two clicks 195 ms apart put the image back at the origin.

**Status: the second point is fixed in `977bffa` and `5602444`**, on Marius's answers. The button is silent whenever the whole image is visible: adapted to the window, or at a small fixed zoom. It now says "Nothing to pan: the entire image is visible", and what to do. In the touch screen mode, a quick-action button, "Pan outside viewport", turns on the panning outside the viewport. That option alone has no effect while the image is adapted to the window, so the button also sets a fixed zoom level, at the size on screen; it then applies to the next images too, as after any zoom in. A stretched image gets its proportions back (950 x 723 became 950 x 713 in the test); in the other modes the picture did not move. In the vector mode only the message is shown, because the quick-action bar belongs to the vector tool there.

### 15. The handle (run / read)

- **Attached toolbar (run):** it follows the mouse, stays where it is dropped for about half a second, then jumps back. The tooltip says "Reposition toolbar", and nothing tells that it must be detached first.
- **Detached toolbar (read):** the new place is kept in `UserToolbarX` and `UserToolbarY` (114013), but neither is ever written to the settings file. At the next start, it is back at the corner of the main window.

## Low weight

### 16. Processor use while a button is held still (run)

| Held still for 3 s | Processor time |
|---|---|
| nothing | 0.1 s |
| handle | 0.2 s |
| rotate | 2.3 s |
| loupe | 2.9 s |

In `tlbrChangeStuffRotation()`, the `Continue` for a still pointer (110674) comes before the `Sleep`. The loupe loop has the same flaw.

### 17. The slider pop-up and the next click (run)

With the slider of the brush angle open, a click on the size button closed the slider and did nothing more; a second click was needed (110438-110442). Clicking the same button again to close its slider makes sense; losing the click on a different button does not.

### 18. Other keys in keyboard mode (run)

`decideBlockKbdKeys()` (634) blocks every key while the toolbar is active, and only some are used. Ctrl+Z, Alt+F4, F10 and Shift+F10 did nothing. The Apps key leaves the toolbar instead of opening the right-click action of the button.

### 19. ✅ Up and Down on the welcome screen (run)

With the two-column option on, Up and Down move by two buttons (114071). The welcome screen always has one column (112257), so there Down went from button 2 to 4 to 6. Left and Right reach the others.

**Status: fixed in `522c9ee`.** Down goes from button 2 to 3 to 4; with an image open, nothing changed in the three layouts.

### 20. ✅ The favourites menu from the keyboard (run)

Shift+Enter on the favourites button opens its menu at the mouse pointer (111480). The other menus of the toolbar open next to their button.

**Status: fixed in `18ab1d0`.** The same call serves the mouse, so after a right-click the menu also opens next to the button, no longer at the pointer.

### 21. Buttons that do nothing, silently (run)

- **Cut**, with no selection: the tooltip still says "L: Cut selected image area".
- **Transform**, in the brush, flood fill, fill and alpha mask panels: the tooltip still says "L: Transform selected image area".
- **Crop**, in the alpha mask panel: the same for "L: Crop image to selection area".

### 22. ✅ Right-click actions missing from the tooltips (run)

| Button | Unannounced right-click |
|---|---|
| zoom in, zoom out | font size (finding 12) |
| ✅ wet brush | less wetness (finding 3); announced in the brush panel, the only place where it works |
| undo, redo, when nothing can be undone | undo or redo of the selection |
| create selection, with none on the image | shows the selection |
| flip, with a selection | flips the view of the whole image |
| brush angle, when automatic | turns the automatic angle off; the tooltip gives this for the left-click, which opens the slider |
| exit vector mode | **cancels** the shape; the left-click applies it |
| adjust colours, in the transform panel | resets the image view (`ResetImageView()`) |
| filter list, in the thumbnails | removes the filter |
| manage folders, in the thumbnails | the static folders panel |
| recent folders, on the welcome screen | the folders list |
| about, on the welcome screen | the help map |

The reverse, a right-click announced that does nothing: "Define cloner source" on the **cloner**, outside the brush panel, and "Configure viewport grid" on the **grid** button, in the transform panel.

**Status: fixed in `22dc01d`.** In the 13 states tested, every right-click that does something else than the left-click is now announced, and the two false announcements are gone. One case remains by design: on the rotate button, "R: Reset rotation" is also shown when nothing is rotated. On Marius's answers, the right-clicks on adjust colours, in the transform panels, and on exit vector mode were kept and announced. The font size button, in the thumbnails, was missing from the table: its right-click makes the font smaller; it is announced too.

Five rows of the table were wrong. Running them showed that there is nothing to announce:

- **undo, redo:** without a selection, the right-click does nothing.
- **create selection:** both clicks do the same.
- **filter list:** without an active filter, the right-click does nothing; with one, it was already announced.
- **recent folders:** on the welcome screen, the right-click does nothing. It works when a customized toolbar shows this button elsewhere, and it is announced there.
- **about:** the help map appears only in the touch screen mode or with a selection, so it is announced only then.

### 23. ✅ Shift+Tab while a regular panel is open (run)

`focusToolbarNavKeys()` (71306) does not check whether the toolbar is available. With the auto-crop panel open and the main window active, Shift+Tab moved to the dimmed toolbar, the arrows moved along it with their tooltips, and Enter did nothing. This is rare: a click in the viewport goes back to the panel, so the main window must be activated by its title bar.

**Status: fixed in `af38757`**, on Marius's answer: Shift+Tab gives the keyboard to the open panel, without a sound. With no panel, or a live one, it still goes to the toolbar. The panels that are message boxes, such as "jump to index", are not concerned: they disable the main window, so the key does not reach it.

### Small things in the code (read)

- `decideIconBTNmainTooler()` (111147) is never called.
- The menu of folder locations, on a right-click on the folder tree and recent folders buttons, opens at the mouse pointer (run): `invokeFoldersListerMenu()` does not take the "tlbr" parameter it is given. Finding 20 said that all the other menus open next to their button; this one does not. Left as it is, on Marius's answer.
- ✅ With a selection and recorded selection levels, the tooltips of undo and redo had a stray bracket (run): "R: Undo selection area: 4 / 4 ] [Ctrl + Shift + Z]". Fixed on 2026-12-28.
- ✅ With an active filter, the tooltip of the filter button lacked a space (run): "L:Filter files list". Fixed on 2026-12-28.
- ✅ `WM_MOUSEMOVE()` (113927) writes the tooltip into field 11 of the button's entry, where the menu mode is kept. No reader of that field was found after this point, so no effect was seen. Removed with finding 9.

## Checked, and in order

- Arrow keys, Home and End, vertical and horizontal, one and two columns: the focus moves to the right button, and the tooltip is the right one.
- No button stays pressed and no mouse capture stays behind, after a click, a long press or two quick clicks (`BM_GETSTATE`, `GetCapture()`).
- The dimming is removed after long operations and after panels close.
- Icons, buttons and actions stay in step with the default toolbar, in the image view, the thumbnails and the brush panel (the exceptions are findings 8 and 11).
- Clicking a button gives the keyboard back to the open panel, to the same control.
- Quick right-clicks are all counted.
- With custom shortcuts on, `processTlbrTooltip()` can return the text of the previous button, but only for two calls within 50 ms (read). Neither the mouse nor the keyboard calls it that fast.

## Already reported elsewhere

- Pen and touch cannot reach the right-click actions: `quick-action-bar-ideas-2026-10-29.md`, item 7. The long press was removed at your request.
- The Customize toolbar panel itself: `customize-toolbar-panel-audit-2026-12-01.md`.

## To check on Windows

Wine is not proof of these:

1. Finding 1, after its fix, with your mouse and your double-click time: quick clicks on undo, redo, zoom and next image, also on a large image, and a held undo. The length of the repaint in 1c depends on the image and the computer.
2. Finding 2, after its fix: Shift+Tab, then Enter on undo several times; a menu button, then Escape, and again with an item picked; an item that shows a message box, then a click on the image; "open", then cancel the dialog; delete with real files. After a change of the font size or of the view, whether the focus mark is visible on the button.
3. An arrow key held down on the toolbar. In Wine, with a key repeat of 33 ms, it moved two buttons at a time.
4. Finding 9, after its fix, with Narrator: the names it reads, and its "activate" command on zoom in, undo and an ordinary button.
5. Finding 16, in the Task Manager.
6. Finding 10, after its fix, with a real mouse: the test moved the pointer in single jumps. Rest on a button, leave and come back; slide quickly over several buttons; click and stay on the button.
7. Finding 13, after its fix: with a slider of the brush panel focused, turn the wheel over the toolbar, with the Windows setting "Scroll inactive windows when I hover over them" on and off; the slider must not move. The collapsed brush toolbar must still follow the wheel: in Wine it did not react to the test, before the fix or after it.
8. Finding 14, after its fix, in the touch screen mode: press pan on an image adapted to the window, tap "Pan outside viewport", then pan. In Wine, a real click on it worked, and the picture stayed in place.

## Questions

1. ✅ *Answered: run it, one click only.* **A click during the repaint (1c):** run it as soon as the repaint ends, or keep refusing it? I recommend running it, for one click only. You had the queue of clicks removed from the sliders (8ac4701), so this is not to be added without your word.
2. ✅ *Answered: "the buttons that open menus or panels, must lose focus, but the buttons that are repeatable, such as undo/redo, or toggles... they must keep focus". Later: the menus return it to the toolbar.* **Keyboard focus (2):** after an action run with Enter, should the toolbar keep the keyboard, on the same button? I recommend yes; Escape and Tab already leave it.
3. ✅ *Answered: only with no panel open.* **Crop button, right-click (4):** in the transform panel, remove "resize image to selection", or only announce it? I recommend removing it. Should the other live panels follow?
4. ✅ *Answered: the adapt modes menu.* **Zoom buttons, right-click (12):** keep the font size and announce it, or give it another action, such as 100% and fit to window?
5. ✅ *Answered: ignore it.* **Mouse wheel over the toolbar (13):** ignore it, or treat it as over the viewport?
6. **Attached toolbar (15):** should dragging it detach it, or should the handle refuse and say why? And should the place of a detached toolbar be saved?

The other findings need no decision; 6, 7, 8, 10, 11, 16, 17, 19, 20 and 23 are small.

The test kit is in `.claude/scratch/toolbar-interaction-2026-12-27/` (`run.sh <name> <batch> "<settings>"`; not part of the repository).

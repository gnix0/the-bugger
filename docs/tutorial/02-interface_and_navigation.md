# 02 — Interface and navigation

[Guide index](README.md) · Previous: [Getting started](01-getting_started.md) · Next: [Native sessions](03-native_sessions.md)

The most useful distinction in the interface is between **moving among controls**, **working inside a view**, and **editing a field**. The same arrow key has a sensible but different job in each situation. Watch the focused control, the pane header and the help bar to tell which context you are in.

**On this page**

- [Read the workspace](#read-the-workspace)
- [Move among buttons and tabs](#move-among-buttons-and-tabs)
- [Work inside a view](#work-inside-a-view)
- [Expand the lower inspectors](#expand-the-lower-inspectors)
- [Change tabs and split panes](#change-tabs-and-split-panes)
- [Resize with mouse or keyboard](#resize-with-mouse-or-keyboard)
- [Use Source fullscreen](#use-source-fullscreen)
- [Menus and dialogs](#menus-and-dialogs)
- [Enter, edit and paste text](#enter-edit-and-paste-text)
- [Recognize feedback](#recognize-feedback)

## Read the workspace

The top toolbar controls execution and includes **Setup**, **Close Session** and **Quit**. The session description identifies the connection. The footer owns execution state and operation results; it remains accessible in menus. The active Source or Disassembly tab carries `[step]` when it owns stepping. If that tab is hidden or too narrow, the session description names the stepping mode instead. The help area describes the current interaction.

The initial six pane groups are:

| Column | Primary pane | Lower group, initially minimized |
|---|---|---|
| Left | Source / Symbols | Memory / Stack |
| Middle | Disassembly / Call Stack | Locals / Watches |
| Right | Registers / Peripherals | Console / Breakpoints |

Threads can be added through a pane's `...` selector. **Symbols** provides [offline artifact discovery](07-source_and_disassembly.md#offline-symbols-and-recorded-source), including during a live session. **Peripherals** remains unavailable; its tab name does not imply a working inspector. A pane may hold several tabs, and the same supported view can appear in more than one pane. Memory locations and many browsing positions are pane-specific.

The active view tab is promoted to the left. Clicking another tab activates it and removes selection styling from the previous one. Source has its own file tabs inside the view; those are separate from pane view tabs.

## Move among buttons and tabs

At **control focus**, arrows choose the nearest control in the corresponding visual direction. Right moves from Continue toward Pause; Down seeks a control below. Directional movement stops at an edge rather than wrapping.

Tab and Shift+Tab cycle accessible controls in a stable order. They skip view bodies, scrollbars, dividers and hidden panes. Press Enter to activate a focused button. Click a visible control to activate it directly. Space also activates ordinary buttons and list choices; inside a text field it is text.

With optional [Vim-like input](17-customization.md#vim-like-input), `h/j/k/l` act as Left/Down/Up/Right outside ordinary typing. Custom assignments may differ.

## Work inside a view

Press **F2** on a pane tab/header control, or click its content body or scrollbar, to give it **CONTENT FOCUS**. Its header shows `*`, and the help bar names this state. Arrows now navigate the listing instead of selecting toolbar controls:

- Up/Down moves through rows or scrolls text, depending on the view.
- Page Up/Page Down moves farther through the current listing.
- Left/Right pans long rows horizontally in views supporting it.
- Enter activates a selected row where the view has an action: for example, selects a Call Stack frame, opens Stack row details, or opens register editing.

The mouse wheel scrolls the view under the pointer without taking keyboard focus. This lets you inspect another pane without redirecting subsequent keys. A scrollbar thumb can be dragged; clicking its track pages the viewport. Bars appear only for overflowing content. Source keeps line numbers fixed while its text pans.

F2, Escape or Tab leaves content focus and returns to the last available control. Clicking a control or empty space outside the pane also leaves it. Escape does not close a debugging session.

Press **Shift+F10** for actions on the selected row, or right-click a content row. The dropdown is anchored to that row, clipped to the terminal and scrollable. It includes relevant actions rather than every pane option. **Pane controls / resize / docking** reaches the existing complete pane controls without leaving the keyboard. Escape returns to the previous row, scroll position and focus. Actions retain that context unless they deliberately open another destination or review.

**F1** or the toolbar **?** opens interaction help. Dropdowns show direct letter shortcuts; those letters apply only in Content Focus or the dropdown, never while typing. Configured bindings take precedence, and conflicting local hints disappear. Temporarily unavailable entries remain dimmed and marked `[unavailable]`; focus one for a reason. The same availability check runs on keyboard, mouse and direct shortcuts, followed by the model's final validation.

### Move directly to a neighboring pane

Ctrl+Left/Down/Up/Right moves to the visible neighboring pane in either focus mode. Control Focus stays on pane controls; Content Focus stays in the content. The neighbor keeps its active tab and browsing position. The transfer follows actual pane geometry, including nested splits, and stops at layout edges.

Optional Vim aliases are Ctrl+H/J/K/L. Terminals can encode Ctrl+H as Backspace and Ctrl+J as line feed, so these aliases apply to pane movement outside text fields; they do not replace field editing. Enter remains separate from Ctrl+J where the terminal preserves CR and LF. If your terminal intercepts Ctrl+arrows, use pane IDs/cycling or the optional aliases; F2 enters the selected pane.

Outside fields, `[` and `]` cycle panes and `1`–`9` select retained pane IDs. These are configurable shortcuts, not a universal row/column numbering scheme after splits. Hidden panes are excluded from spatial transfer. Source fullscreen disables pane switching so you cannot select an invisible pane.

## Expand the lower inspectors

Click a lower dock title or its `^` to expand it beneath that column's primary pane. Click `_`, immediately before `...`, to minimize it again. Each column's split is independent: opening Console reduces Registers' height, not Source's or Disassembly's.

Drag the horizontal separator to adjust the two partners' heights. Both remain accessible. Multiple lower groups can stay open at different heights. Preferred heights survive minor terminal resizing during the session; minimizing gives the space back to the primary pane. Lower expansion and heights are not restored by a saved setup.

For example, expand Locals while stepping in Source. Click Source once to establish source stepping, then inspect a local. The toolbar keeps source stepping even though an inspector now has focus. Use Ctrl+Up from lower-middle content to reach the primary pane above it; the result is based on current geometry.

### Temporarily peek at a dock

**F4** peeks at the selected column's minimized lower partner. **Alt+1/2/3** selects the lower partner by logical column, including hidden columns. Escape or the same peek key restores the previous layout, proportions, pane and focus; menus and text editing handle Escape first. This is a toggle, not a held-key action. Already expanded partners are focused ordinarily. Explicit structural/layout changes or a transfer to another destination end temporary peek rather than undoing that action. Resizing uses the normal cumulative redistribution rules.

Peek preserves drafts and retained view positions and grants no read permission. Model updates still invalidate stale data normally. When space permits, minimized Memory shows pending/error/stale state and Locals/Watches show unread state. These are cached state indicators, not polling. Console severity counts are not inferred from arbitrary log text.

## Change tabs and split panes

Open a pane's **...** menu. A filled circle marks views already included in that pane; a `*` substitutes when the terminal cannot display the circle. This marker is local to the pane, not a global open/closed state.

Choose an absent view to add and activate it. Choose an included view to remove its tab. Every pane retains at least one tab. To manipulate the pane itself, choose **Pane actions >**:

| Action | Result |
|---|---|
| Split right / Split below | Creates a tiled neighbor within the current group. |
| Close selected tab | Removes the active view tab when another remains. |
| Close split pane | Removes a nested pane and expands its sibling. Root groups retain a pane. |
| Resize dividers | Starts keyboard divider adjustment. |
| Fullscreen Source | Available for an active Source view only. |

There are no layout presets or floating debugging panes. Dialogs and menus float over the workspace, but the debugging views remain tiled. The workspace supports up to 32 panes, subject to available space and minimum tiled dimensions of 20×7 cells.

## Resize with mouse or keyboard

Drag the one-cell gutters between columns or nested panes. For keyboard resizing, choose **Pane actions → Resize dividers**, use Tab/Shift+Tab to select a divider, then arrows to move it. Enter or Escape finishes. Vim movement aliases also apply when enabled.

The workspace displays three, two or one columns according to available width. Height independently determines whether each primary/lower pair can fit. In compact rendering, three equal navigation boxes identify the primary column groups, such as **1. Source**. The whole selected box is highlighted, including after keyboard navigation; its padding is clickable. Select a group to reach a hidden column, then use its associated lower dock. Two visible columns have two associated docks; one has one. Lower panes are not repeated in the upper navigation. Additional split panes retain **Prev/Next** and their pane ID/count.

Minor resizing preserves manual proportions. A cumulative width or height change of at least **25%**, measured from the last manual adjustment in that dimension, redistributes the affected proportions equally. A series of small resize events counts too. Split trees, tabs, drafts and expansion states remain; minimum pane sizes and gutters constrain the result. You can resize manually again immediately, and ordinary redraws do not undo it. Enlarging the terminal restores retained trees as space permits. Below 80×20, a resize warning replaces normal interaction while retaining state; the target is not automatically paused or disconnected.

## Use Source fullscreen

Choose **Source → Actions → Fullscreen Source**, or the same action under that Source pane's **... → Pane actions**. Source fills the working area; toolbar and status/help rows remain. Other panes and dividers are hidden.

Choose **Restore** in its header or **Actions → Restore tiled workspace** to return. At control focus, Escape also restores the tiles. If you are in content focus, the first Escape leaves content and the second restores. Menus and fields handle Escape locally first. Your splits and tab membership survive fullscreen; terminal resizing follows the same proportion rules described above. This is session presentation state, not a saved setup or terminal-emulator fullscreen command.

## Menus and dialogs

**Actions**, **Options** and **...** open dropdowns attached to their controls, upward when needed. Use Up/Down, Home/End, Page Up/Down, the wheel or scrollbar; Enter selects, Escape cancels. Clicking outside dismisses the menu and consumes that click, so it does not trigger an underlying button. Immediate actions close the list.

Input, confirmation and review dialogs appear centered over the retained workspace or session form. Outside clicks leave them open. **Cancel**, **Back** or Escape returns to the invoking control. Connection reviews for every session type remain over the configuration form; Start/Connect is a separate deliberate acceptance.

A selected-row menu captures pane identity, row, model revision and debugger generation. If those change, dismiss and reopen it; an action never silently targets replacement content. An open menu is not a pause button. Debugger events continue, and configured execution shortcuts remain available in contextual lists. A target may resume, stop or disconnect while you are reading a menu, changing which actions are valid.

## Enter, edit and paste text

With Vim-like input off, fields accept literal printable text, including `q`, digits and `h/j/k/l`. Left/Right, Home/End, Backspace and Delete edit the current line. Ctrl+A/Ctrl+E moves to its beginning/end; Ctrl+U clears it. Do not assume every shell or Emacs editing shortcut is implemented.

Tab/Shift+Tab changes control focus. Up/Down can move between form rows. Enter invokes the field's operation where one exists: Console sends, Memory Go reads, and a draft editor advances to Review. Filling a connection field is separate from choosing **Review session** and accepting the review.

In a terminal supporting bracketed paste, pasted tabs and newlines become spaces; other control characters are ignored. A paste stays in the focused field, never submits or moves focus, and discards text beyond the 255-character field limit with a truncation notice. Pastes outside fields are ignored. Review the result before submitting. Terminals without bracketed-paste support cannot distinguish pasted shortcut bytes from typed keys.

When Vim-like input is enabled, fields start in **VIM NORMAL**; press `i` to insert. Escape first leaves Insert, then leaves the field/dialog. The [full field-mode reference](17-customization.md#vim-like-input) explains the supported motions.

## Recognize feedback

Selection styling identifies a row/control, not necessarily the target's current execution location. `>` in code identifies stopped execution; `~` identifies an inspected caller. Registers and variables use `*` for changed samples. Memory and other inspectors explicitly label stale observations. Text and symbols preserve these distinctions without color.

Use the row **Complete cached details / safety** action (`i`) for retained values, errors and access/provenance explanations without a debugger request. Page keys, arrows, wheel and Previous/Next scroll details. Critical stale, unread, MMIO and uncertain-write warnings remain visible in their inspection/review context. Read the pane header and bottom status after an action. A pending request is not a successful read; a write acknowledgment is not verification. The [indicator reference](20-controls_and_glossary.md#indicators-and-visible-states) lists these states together.

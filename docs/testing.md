# Testing and validation

## Commands and prerequisites

Run from the repository root on Linux. Required build tools are a C17 compiler,
GNU Make, pkg-config, ncursesw/libelf/json-c development files and usable terminfo.
A C++ compiler builds debug-target fixtures only. Native tests additionally need
GDB 17+ for literal native launch arguments, Linux PTYs/pidfds and ptrace permission;
tmux checks need tmux and a usable
local socket. Tests use C without an external test framework.

For a build and focused development checks:

```sh
make all fixtures
make test
make test-native          # Actual GDB integration
make test-tmux            # Isolated tmux input and rendering
git diff --check
```

Run the relevant focused checks while iterating. Before submitting code, test or
build changes, complete the fresh fortified [host baseline](#hosted-ci). A local
PASS is not a hosted Ubuntu result. Documentation-only edits need link, command
and consistency checks rather than unrelated application suites.

Additional compiler, sanitizer and analyzer checks are available separately:

```sh
make CC=clang CXX=clang++ BUILD_DIR=build/clang test test-native
make sanitize sanitize-native
make analyze
```

Use a fresh `BUILD_DIR` when changing compilers/flags. `make clean` removes ignored
`build/` artifacts. Strict C17 warnings include `-Wall -Wextra -Wpedantic -Werror`,
format, shadow and prototype checks. Project-owned ESP-IDF fixture sources also
explicitly use `-Wall -Wextra -Werror`, with private category overrides for SDK
warning-as-error exceptions; SDK components keep their own policy. See the
[fixture build instructions](../tests/fixtures/embedded/README.md#xtensa-fixture).
Sanitizer targets instrument the frontend
and C harnesses; targets debugged by GDB stay uninstrumented because LeakSanitizer
cannot operate in a deliberately ptraced target. Sanitizers run with leak checking.

`make analyze` enables clang-analyzer and bugprone checks and fails on warnings.
The Annex K replacement recommendation is excluded because Linux libc does not
provide those optional `_s` functions. clang-tidy can also print cumulative
generated/suppressed counts for system headers and NOLINT exclusions; assess
unsuppressed diagnostics and the exit status rather than treating those counts as
project compilation warnings. Record missing tools and ptrace/socket restrictions.

| Layer | Entry points | Evidence boundary |
|---|---|---|
| Deterministic models and PTY UI | `make test`; focused examples: `test-mi`, `test-m15-model` | Authored MI, owned-file/profile and terminal behavior; no real target required |
| Native GDB/API/TUI | `make test-native`; focused examples: `test-m09-native`, `test-register-edit-native` | Actual Linux debugger/fixture behavior, not embedded support |
| Real tmux forwarding | `make test-tmux` | Isolated server, click/drag/keys/resize; physical appearance remains manual |
| Existing remote / OpenOCD | `make test-m15-model test-m15-native`, `test-m16-*` below | Actual server negotiation/ownership plus offline failure cases |
| Physical embedded | M17 and per-feature fixtures | Named board/probe/server/toolchain, capability and recovery evidence |

For editing coverage, see [F03/F04](#f03f04-editing-and-connection-navigation),
[STM32 RAM evidence](#stm32f446re-ordinary-ram-evidence) and
[F05](#cpu-register-editing-f05). Hardware procedures below are opt-in and may
halt, run or modify a target; read each procedure before executing it.

The [suite catalog](../tests/README.md) lists individual binaries; fixture READMEs
specify authored data and target behavior. Record results in the [validation register](validation.md) and raw logs under
ignored `build/`.

## Bounded MI rejection (D04)

```sh
make test-mi test-mi-rejection test-controller
make build/test-code build/fake-mi
build/test-code "$PWD/build/fake-mi"
```

The rejection harness checks ordinary and recovery byte/value ceilings, unchanged
depth limits, arbitrary small-record splits, large fragmented records, string
escapes, malformed containers, EOF and the absolute first-byte deadline. Allocation
injection must fail rather than turn allocation exhaustion into recoverable input.
Controller cases exercise explicit eligibility, one command-specific failure,
continued valid requests, late results, active proof pinning across retention
expiry, saturation by unresolved replies without eviction and normal expiry.
Successful traffic exceeding the history capacity consumes its proof without
blocking further requests; an oversized duplicate gets no recovery permission. The test clock advances
retention time without a minute-long wait; it does not alter production timing.
Unsafe asynchronous, unknown-token, expired-proof, malformed, truncated and
non-opted-in oversized replies still terminate the connection. Code regressions
retain the previous mixed listing and issue no fallback after rejection.

These are authored protocol/fault tests, not backend or physical qualification.
The [recovery contract](native-symbol-engine.md#d04-bounded-mi-rejection-recovery)
defines the fixed limits. Full host verification includes this target through
`test-ci`, complete analysis and fortified compilation of its test sources.

## Stack inspection (F02)

The UI regression cases also cover the v0.1.5 inspection refinements:

- Keybind unit/preferences tests preserve F5/F9/F10/F11/Shift+F11, add F6 Pause,
  and retain saved custom F6 and explicitly unbound Pause slots. The existing
  Keybinds PTY suite uses F7 for its remapping case so it does not collide with
  the new default. Its actual-GDB direct/tmux runs check Command retained in Vim
  Normal, F5 Continue/F6 Pause, Insert protection and Escape recovery.
- Native Console PTYs open/minimize the Console group at widths
  48/80/123/124/160 before exercising existing text-entry, Backspace, draft,
  session-close and terminal-restoration cases. Workspace tests use exposed
  headers/pane selection after removal of expanded dock duplicates.
- The native Context PTY checks compact frame entries, explicit argument values
  in wrapped Details, highlighted-versus-selected frame separation and Escape
  restoration. The VT reader counts full-screen clears, alternate-screen exits,
  synchronized frames and unsynchronized text writes during caller inspection.
- Stack PTYs wheel and drag the scrollbar while comparing untouched Source
  cells, checking no full-screen clear or alternate-screen exit. Direct output
  must keep text writes inside synchronized frames. tmux performs its own outer
  presentation, so its outer stream is checked separately from inner brackets.

Manual appearance review must repeat wheel/drag and caller selection on the
actual terminal/tmux setup. Stream/model assertions do not measure physical
display refresh or prove that every terminal supports synchronized output.

Focused host checks use the same compiler flags and fixtures as the complete
baseline:

```sh
TERM=xterm-256color make BUILD_DIR=build/stack-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-stack test-stack-native test-stack-tui test-stack-tmux
```

`test-stack` exercises an authored MI peer: explicit byte acquisition, exact
boundaries, holes, endian/grouping, unavailable anchors, thread lifetimes,
history, declarations, guarded points, stale replies, cancellation and deadlines.
`test-stack-native` uses actual GDB with recursive C++ debug/optimized/stripped
fixtures and the multithread context fixture. It checks caller/frame-zero SP
separation, references, an overloaded address operator and a macro-name trap.
Direct PTY and isolated tmux checks cover explicit Read, navigation/refollow,
guard disclosure, declaration inputs, paginated provenance/details, 20-column
panes and terminal widths 48/80/123/124/160. These targets are registered in
`test`, `test-native` and `test-tmux`; they do not replace `test-ci`.

The physical runner is opt-in and never dispatched by `test-ci`. It requires
an already-programmed matching STM32 fixture, an explicitly selected probe and
authorization to halt/run/step and sample 32 SRAM bytes. Build the runner with
`make BUILD_DIR=build/stack-focused build/stack-focused/test-stack-board`.
For the NUCLEO-F446RE test setup, start the server in one terminal:

```sh
# Select the authorized probe:
probe_serial=YOUR_PROBE_SERIAL
openocd -c "adapter serial $probe_serial" \
  -f tests/fixtures/embedded/openocd/nucleo-f446re.cfg
```

In another terminal, from the repository root, set `firmware_elf` to the same
matching ELF and run:

```sh
firmware_elf=/absolute/path/to/matching/firmware.elf
TB_STACK_BOARD_LOG="$PWD/build/stack-focused/stm32-session.log" \
  build/stack-focused/test-stack-board arm-none-eabi-gdb 127.0.0.1:3333 \
  "$firmware_elf"
```

Substitute the actual authorized probe and matching ELF. The runner connects with
`extended-remote`, as recommended by OpenOCD. It checks the
frame-zero/caller distinction, exact SRAM sampling, guarded variable address
queries (including explained unsupported locations), manual step/refollow and
declared displacement. It disconnects leaving the target halted; it does not
flash or reset. Stop only the test-owned OpenOCD afterward. This establishes no
Xtensa/RV32 outcome or visual acceptance; those remain separate physical checks.

## Rendering stability stress

The native TUI and localhost-remote harnesses provide an opt-in, bounded stress
mode. `TB_RENDER_STRESS_SECONDS` accepts 1–300 seconds; ordinary `test-ci` runs
remain unchanged. The native fixture's `--render-stress` mode produces sustained
long output lines and hostile control-byte samples while the harness scrolls,
steps, resizes and checks fixed pane/control labels. The remote harness repeatedly
continues/pauses an owned localhost fixture, switches tabs and exercises compact
and tiled rendering. The tmux variant uses its own server and configuration.

Build the application, fixtures and harnesses, then run the three separately:

```sh
make BUILD_DIR=build/render-stress CPPFLAGS=-D_FORTIFY_SOURCE=3 all fixtures \
  build/render-stress/test-native-tui build/render-stress/test-remote-native
TB_RENDER_STRESS_SECONDS=300 TERM=xterm-256color build/render-stress/test-native-tui \
  "$PWD/build/render-stress/the-bugger" "$PWD/build/render-stress/debug-fixture"
TB_RENDER_STRESS_SECONDS=300 TERM=xterm-256color build/render-stress/test-remote-native \
  "$PWD/build/render-stress/remote-fixture" --tui "$PWD/build/render-stress/the-bugger"
TB_RENDER_STRESS_SECONDS=300 TB_CONSOLE_TEST_TMUX=1 TERM=xterm-256color \
  build/render-stress/test-native-tui "$PWD/build/render-stress/the-bugger" \
  "$PWD/build/render-stress/debug-fixture"
```

These are additional stress checks, not substitutes for the fresh fortified
baseline. They need working PTYs, ptrace and local sockets; they do not connect
to physical hardware. Record durations, rounds, results and full logs. The test
VT reader checks ASCII labels and fixed geometry, not every terminal feature or
physical appearance. Renderer unit tests inspect ncurses cells for control-byte,
invalid UTF-8, combining/wide-character and screen-edge clipping. Direct-terminal
and tmux visual review, plus the relevant real-board workflow, remain separate
acceptance evidence.

## Hosted CI

[CI](../.github/workflows/ci.yml) defines **Tests** on Ubuntu 26.04 with GDB 17+
and **Static analysis** on Ubuntu 24.04. They run `make test-ci` and `make analyze`
respectively. `test-ci` shares the complete host target list between local
preflight and CI: `test test-native test-tmux test-m15-native test-m16-server
test-m16-tui test-m16-openocd`.
GDB/ptrace, PTYs and localhost sockets must work on the runner. Preserve failing assertions during diagnosis. Test and
analysis logs are retained as workflow artifacts for seven days. Both jobs compile
test code with `_FORTIFY_SOURCE=3`; the Ubuntu 24.04 job compiles every unit,
integration and support C test source in addition to analysis. Local reproduction
of fortified tests uses `CPPFLAGS=-D_FORTIFY_SOURCE=3` and a fresh `BUILD_DIR`.

Before a code/test/build handoff, use an unused build directory and run the
complete Tests baseline, retaining the full output and exit status:

```sh
set -o pipefail
TERM=xterm-256color make BUILD_DIR=build/ci-preflight CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  2>&1 | tee /tmp/the-bugger-ci-preflight.log
```

Choose another directory if `build/ci-preflight` already exists. This includes
native GDB, localhost servers, tmux and offline OpenOCD checks; it does not program
hardware. Record missing prerequisites or host restrictions as blocked checks.
Repeat the relevant checks after fixes, then complete the baseline; report the
actual local OS/tool versions separately from hosted Ubuntu results. For input
changes, preserve existing Enter, Backspace, field, frame/thread-selection and
terminal-restoration assertions as well as tests of the new shortcut.

The editor unit checks cover line/word boundaries, punctuation, empty fields,
wide-character deletion and Normal `D`. The Keybinds TUI checks exercise the
terminal-style defaults with Vim off, saved-profile results, modal submission,
custom Ctrl precedence, Normal `dd`/`D`, canceled pending deletion and inline
Console/Memory drafts. The same integration harness runs directly and through
an isolated tmux server in `test-native`.

Terminal-capability checks compare installed standard/extended capabilities with
the private direct-color description and verify absent, empty and existing
`TERMINFO` restoration. The color TUI check requires explicit RGB black in Ashen
high-contrast launcher and pane content, including after resizing and through
tmux; an ANSI-black index cannot satisfy it. RGB-disabled and NO_COLOR fallbacks
retain their separate navigation and terminal-restoration checks.

Triggers cover pull requests and manual dispatch. Automatic push runs are
disabled, so each PR update schedules one Tests job and one Static analysis job.
There are no path filters that would leave required checks absent on docs-only
pull requests. Hardware access, sanitizers, slow-recovery cases and artifact
packaging remain separately documented checks. Hosted OpenOCD tests stop before adapter initialization.

## Validation strategy

Use units for parsing/layout/storage, deterministic MI for async races, stale
replies, resource limits and policy denial before dispatch, then actual GDB
fixtures for integration. Repeat with optimized/stripped binaries and literal
paths. Hardware tests add architecture/backend correctness, probe loss, reset and
recovery. A target's readable metadata is not proof of side-effect-free memory.

Test requests before `-var-create`, `-var-update`, evaluation or child expansion;
unknown is not unsafe, but is unauthorized for automatic reads without complete
safe-footprint evidence. Deliberate pointer inspection uses the same policy.
Use only known-safe disposable storage for destructive or MMIO-sensitive tests.
No arbitrary peripheral scanning or implicit flash/reset is a validation step.

Test terminal behavior directly and in tmux with opt-in mouse support. Record
TERM/terminal/tmux versions and intercepted keys. Fixtures never rewrite existing
tmux bindings or security settings. PTY screen parsing is an ASCII-label oracle,
not a general terminal emulator or proof of UTF-8/physical visual fidelity.

## Menu footer context

`make test-themes` includes PTY coverage of launcher, Config, Themes/preview,
Keybinds/capture, Profiles/options/entries/text, all three session forms/review,
and installed OpenOCD script browsing/filtering. It checks that navigation clears
stale notices while current errors and save results remain visible, including
DEMO, compact and NO_COLOR cases. Existing live tests retain operation-result,
field-editing and terminal-restoration coverage through `make test-ci`.

Manual review:

1. Open Config, Themes, Keybinds and Profiles from the launcher. Each footer
   describes the current menu; session-selection guidance appears only at the
   launcher.
2. Start and cancel key capture, then return to Config and open Themes. Capture
   messages must not follow into another menu. Save a theme or binding: its
   result remains visible on Config, then clears when another menu opens.
3. Open a session form, review it, return, and browse profile/script settings.
   Verify the guidance fits each page. Repeat at 80x20 and with NO_COLOR.

The same PTY checks assert right-aligned help and compact centered session forms.
`make test-keybinds` checks the short-terminal scrollbar, track paging, thumb drag
to the final rows and disappearance when all bindings fit. The render unit test
checks footer backgrounds against the workspace color for all 66 palettes;
existing direct/256/8-color/monochrome and real-tmux checks remain in the baseline.
The native Console TUI suite also checks centered close-confirmation controls.

For layout review, compare a tall terminal and 80x20: setup cards should fit their
fields/actions rather than fill unused height; menus and confirmations should be
centered. Status belongs at the left and help at the right, on separate rows when
needed, with no colored text backing. In a short Keybinds menu, page the track,
drag the thumb, and verify the final rows remain reachable. Widen/heighten the
terminal until all rows fit: the scrollbar disappears. Repeat with NO_COLOR and
inside tmux; verify field carets and click targets still match their controls.

## Source fullscreen

```sh
make test-fullscreen
make test-fullscreen-native
```

The first focused PTY test needs no debugger and is included in `make test`. It
checks Source-only content with header/footer, nested split and resized-divider
restoration, hidden hit regions, pane-switch suppression, compact resizing and
mouse/keyboard/Escape exit. The native target is included in `make test-native`;
it needs GDB 17+, ptrace/pidfd support and the ordinary code fixture. It enters
through live Source Actions, checks that toggling preserves the stopped source
line, steps with F10, restores the workspace and closes the owned session.

Manual review:

1. Stop a debug session and resize/split panes. In Source choose **Actions →
   Fullscreen Source**, or **... → Pane actions → Fullscreen Source**. Source
   fills the work area; only its controls and application header/footer remain.
2. Scroll, use arrows (or h/j/k/l with Vim-like input enabled) and step from Source. Normal source/PC markers and toolbar
   actions must remain usable; clicking an old divider position or pressing a
   pane-switch shortcut must not activate hidden panes.
3. Resize small and large. Restore with the visible button, Tab/Enter or Escape:
   the original split/tab structure and proportions return. Repeat directly and
   through tmux; retain existing input and terminal restoration checks.

These shared UI tests do not replace the physical release matrix or imply new
board support.

## Spatial control and content navigation

`make test-navigation` explicitly enables Vim-like input in an isolated personal preference fixture, then compares arrows/hjkl and checks geometry, toolbar edges,
control-only Tab traversal, content entry/exit, fullscreen focus recovery and
identity retention across compact resizing. It also compares Ctrl+arrow and
Ctrl+hjkl pane transfers across the six-pane layout and a nested split, with
edge stopping, viewport retention and fullscreen isolation.
`make test-fullscreen` and the
workspace PTY checks retain layout/restoration coverage. These require no target.
Live per-view checks remain necessary for horizontal scrolling and context rows.

Enable Vim-like input before comparing aliases in these steps; use Insert for
literal field entry.

1. Open a session: Continue is selected. Right/l selects Pause; Left/h returns.
   Down/j moves below the toolbar. At a row edge, focus remains reachable.
2. Traverse controls with Tab/Shift+Tab. Content, scrollbar tracks, dividers and
   hidden panes are never selected. Focus a neighboring tab with arrows and use
   Enter to activate it; verify promotion retains focus on that tab.
3. Click Source content and use arrows/hjkl/Page keys to browse. Expect the header
   `*` and CONTENT FOCUS help. Escape returns to the previous visible control.
   Repeat with Disassembly, Console and selectable context/variable rows.
   While content remains focused, use Ctrl+arrows and Ctrl+h/j/k/l to move to
   neighboring panes. The `*` follows visible geometry; ordinary arrows/hjkl
   still browse the destination. Existing scroll positions and active view tabs
   remain intact. Moving beyond an edge keeps the same pane, and Source versus
   Disassembly focus selects source versus instruction stepping without moving PC.
4. Reenter content, then click a toolbar control or blank space outside the pane.
   Arrow navigation returns to controls; wheel scrolling alone does not acquire
   content focus. Type literal hjkl into configuration and Memory fields.
5. Enter Source fullscreen, navigate past Quit and back, and cycle Tab. Restore
   remains reachable and focus never enters a hidden pane. With content active,
   the first Escape leaves content and the second restores the tiled workspace.
6. Resize compact/large, split panes and repeat in color, NO_COLOR and tmux.
   Focus follows visible control identity; viewports and PC remain independent.
   Repeat Ctrl+direction transfer with nested splits. In fullscreen or compact
   rendering, hidden panes must remain unreachable. Check Backspace and Enter in
   text fields: configured legacy Ctrl+H/J bytes act as pane movement only outside fields.

## Letter-key navigation

```sh
make test-navigation
```

This focused PTY test is included in `make test`; it needs no GDB or hardware.
Two demo sessions compare screen text and inverse selection after real arrow
sequences versus h/j/k/l. Cases cover the launcher, boolean controls, literal
field editing, theme/variant selection, workspace tabs and bodies, divider
resizing, confirmation controls and compact resize. The harness waits through
Escape recognition and drains redraws before comparing; a partial screen is
not a completed frame.

Manual review: enable Vim-like input in Config → Keybinds and Save. Navigate
menus with h/j/k/l, focus a tab with h/l and activate it with Enter; scroll
content with j/k and resize a divider along its axis. In fields, press i and
type `hjkl`: the characters must remain literal in Insert. Escape enters Normal,
and Escape again backs out. Actual arrows, Tab, mouse and function keys remain
available. Full native/tmux and hardware evidence require their respective runs.

## Themes and configuration

Coverage: F19; shared TUI/persistence behavior. No GDB, probe or target is required.

```sh
make test-themes
make test-m13-tui
```

`test-themes` builds the frontend and runs `test-preferences`, `test-render` and
`test-themes-tui`; it is also included in `make test`. Terminfo must provide
`xterm-direct`, `xterm-256color`, `xterm` and `vt100`. The profile regression
additionally builds its ordinary native fixture but does not start GDB unless
using the separate native target.

Automated checks cover all 66 palettes and their identifiers, alphabetical family
order, Ashen high-contrast black surfaces/red borders, RGB text contrast
of at least 4.5:1 and muted/accent contrast of at least 3:1 against catalog
surfaces, direct/256/8-color/monochrome pairs, semantic source/register rendering,
execution-only highlighting and background-filled scrollbar tracks/thumbs on
both axes, including family-specific accents, overflow removal, single-cell
tracks and monochrome. Source content and geometry are compared across all
palettes and between both Ashen variants at several terminal sizes.
Preference tests cover default,
private atomic persistence, stale writers, invalid schema/variants, mismatched
families and preservation of invalid files. PTY checks exercise centered Config,
anchored dropdown placement, upward opening, resize, outside-click dismissal,
dependent variants, every preview, cancellation without writes, save/restart,
mouse/keyboard controls and compact 80×20 monochrome rendering. These numerical
and screen-label checks do not establish physical visual quality or new hardware
compatibility.

Manual review:

1. Start `./build/the-bugger` with no existing appearance preference (use a
   temporary `XDG_CONFIG_HOME` to preserve personal settings). Open **Config →
   Themes**: expect centered menus and Catppuccin / macchiato.
2. Change Theme and Variant with keyboard and mouse. Families appear A–Z in
   both the dropdown and Left/Right cycling; each exposes only its listed variants.
   At 80×20, open the Theme dropdown: it stays attached to the field and shows
   at most eight choices. Scroll with Page keys, wheel, track clicks and thumb
   dragging. Resize while open, choose an item and check that the field updates.
   Select Modus, then open Variant at 80×20: the list opens upward. Escape and
   clicks outside must close it without saving or activating the control beneath.
   Preview Ashen / high-contrast: workspace and panel backgrounds are black,
   with red frames around panels. Check a saved theme in the demo workspace too;
   tabs and compact/large resizing must still work. Compare with Ashen / default
   at the same terminal dimensions: content positions, visible lines and overflow
   must match. Frames occupy the surrounding gutters, without reducing capacity.
   Preview dark and light choices: sample data is labeled simulated; semantic
   highlights and text remain legible.
3. Back out of Preview: the saved colors return and the draft remains in Themes.
   Back to Config, reopen Themes: the unsaved draft is discarded. No preference
   file is created by previewing alone.
4. Save a choice: expect Config and a success message. Restart: the saved choice
   returns. Open **Config → Profiles** and load a configuration for review;
   appearance changes must not launch a session or alter profile contents.
5. Repeat directly and in tmux with mouse forwarding enabled; inspect each
   variant, compact/large resizing, monochrome selection indicators and an
   actual stopped debugging workspace. Record terminal/TERM/tmux details.

Existing native/remote and physical-board evidence remains separate. This gate's
recorded focused checks do not imply a full regression/sanitizer or hardware run.

## Existing remote server sessions

Coverage: M15; FR-05/16, shared context/inspection and external ownership.

```sh
make test-m15-model
make test-m15-native
```

The model suite requires no server or ptrace. It covers TCP endpoint validation,
opaque remote IDs, ARM/big-endian/unknown/non-octet metadata, target-width bounds,
known ordinary RAM/Flash browsing, refusal/timeout/cancellation, incompatible
symbols, dropped debugger transport and disconnect failure. Its peer rejects
unexpected target evaluations, automatic variable requests and unapproved reads.

The actual suite requires `gdb`, `gdbserver`, localhost sockets and ptrace. It
starts a harness-owned fixture/server, attaches explicitly over extended-remote,
reads a bounded known buffer, reconnects in both protocols with/without configured
symbols and checks survival after stopped and running frontend disconnect. It also kills its own
server to exercise loss/revoked reads and refused reconnect. The PTY portion
checks remote configuration/review/live panes, resize, confirmed disconnect and
terminal restoration. Server/fixture cleanup belongs to the test harness; this
is not frontend ownership or physical embedded evidence. The remote suite is
separate from `test-native` so native-only checks do not require gdbserver; model
coverage is included in `make test`.

Manual review with disposable Linux fixtures:

1. Run `make all fixtures`, then in another terminal run
   `gdbserver --once 127.0.0.1:3333 ./build/remote-fixture`. Choose Connect to GDB
   server, endpoint `127.0.0.1:3333`, ELF `./build/remote-fixture` and `gdb`.
   Review must identify an externally owned server and no programming action.
2. Connect. Expect LIVE REMOTE and a stopped target identifier, not a local PID.
   Use source/disassembly, registers, frames and Continue/Pause. No source mapping
   is an explicit fallback when symbols are unavailable. Resize and switch tabs.
3. Enter `&remote_buffer` in Memory and Go. Bytes/ASCII must match
   `REMOTE bounded memory`. Deliberately read another range through Options;
   unknown-region wheel browsing must not silently issue target reads.
4. Close and confirm disconnect. The frontend must never send a local kill to
   the target/server ID. `--once` can itself end the server on disconnect; for a
   persistent-server survival/reconnect check use `gdbserver --multi` and explicit
   Console `attach PID` to a separately started disposable remote fixture.
5. Try a refused port, incorrect GDB path and incompatible symbol ELF; expect
   retained inputs, actionable diagnostics and no local process cleanup against
   remote IDs. Connect without a configured ELF and retain honest symbol limits.
6. Stop the disposable server during the session; request a deliberate read if
   needed for GDB to notice the broken link. Old snapshots must not become fresh,
   and further Memory reads must be blocked until a new target is established.
7. Repeat keyboard/mouse entry and exit in tmux with opt-in mouse support.
   Cross-target RAM/Flash, target endian, real probe loss and server-specific
   halt/resume behavior require M17's named physical setup; no board passes here.

M15 regression commands (separate build directories):

```sh
make test test-native test-tmux test-m15-native
make CC=clang CXX=clang++ BUILD_DIR=build/clang-m15 test test-native test-tmux test-m15-native
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
  make CC=clang CXX=clang++ BUILD_DIR=build/m15-sanitize \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test test-native test-m15-native
make analyze
```

These are required checks, not execution claims. Record actual results in the
[validation register](validation.md#m15--existing-remote-server).

## OpenOCD configuration and lifecycle

Coverage: M16; FR-04/18/30. No hardware support follows from these offline checks.

```sh
make test-m16-model
make test-m16-server test-m16-slow test-m16-tui
make test-m16-openocd
```

The model suite uses authored temporary script metadata and installed catalog
paths, with no Tcl evaluation or server launch. It checks board dependency
exclusion, advanced and explicit ordering, literal arguments/search paths, missing
and duplicate scripts and managed/external configuration. It is included in
`make test`. Catalog results depend on installed files; custom search roots remain
supported when a distribution or installation prefix differs.

Server and terminal tests require localhost sockets, POSIX children and PTYs.
`fake-openocd` and `fake-mi` are authored protocol peers, not actual target/server
implementations. Cases include readiness, early/later exit, cancellation, flood
fairness/escaping, ignored TERM/KILL/reaping, port collision, missing tools, target
operations/errors, fresh stop/PC reconciliation and halted/resume disconnect.
The slow target adds the real five-second startup deadline. The terminal suite
checks browse/filter selection, argument review, explicit start, Reset confirmation,
Halt, close policy, compact resize and signal cleanup. No board is accessed.

`test-m16-openocd` requires an actual installed `openocd`. Two temporary Tcl files
verify ordered processing through a search directory and filename containing
spaces, then deliberately raise an error before adapter initialization. The test
requires failure and cleanup, never listener readiness or a usable target. This
is actual OpenOCD argument/error-path evidence, not hardware validation.

Manual configuration review:

1. Open Embedded target – OpenOCD and Browse boards. Filter for an installed board
   (the reference is `st_nucleo_f4.cfg` where installed). Select it and review:
   exactly that board `-f` must appear, without appended adapter/target scripts.
2. Back out and choose Advanced. Select adapter and target, then review their
   order. Add ordered custom scripts/search paths through Profile options; these
   override board/adapter fields and remain inspectable as literal arguments.
3. Test nonexistent scripts/tools and an occupied local port. Expect retained
   fields and an actionable diagnostic. With no probe connected, inspect actual
   OpenOCD probe failure logs; a listening port must not become target readiness.
4. Choose Start OpenOCD → No. Review must identify an external server and no
   owned process; choosing/loading a profile alone must launch nothing.
5. Repeat keyboard/mouse navigation, filter, review pagination and compact resize
   directly/in tmux. Existing native and remote suites must remain passing.
6. With M17's named physical setup, confirm real Halt/reset-and-halt, fresh PC and
   register display, no unsolicited programming, halt/resume disconnect choices,
   owned cleanup, external-server survival, probe loss and recovery. Record actual
   backend/script behavior; mark unavailable hardware UNVERIFIED.

## Personal keybinds

```sh
make test-keybinds test-themes test-m13-model
make all fixtures build/test-keybinds-tui
build/test-keybinds-tui "$PWD/build/the-bugger" "$PWD/build/debug-fixture"
TB_KEYBINDS_TEST_TMUX=1 build/test-keybinds-tui "$PWD/build/the-bugger" "$PWD/build/debug-fixture"
```

The first command checks parsing/defaults/reserved/conflicting keys, global
persistence, compatibility and editor interactions. The latter two require GDB,
ptrace and (for the second) tmux; they exercise remapped Continue/Pause, literal
Console input and spatial content transfer after loading a connection profile.
They are included in `test`/`test-native` and therefore `test-ci`.
After a keyboard-navigation burst, the harness enters capture through the same
input stream and verifies the requested row's capture border before cancelling
capture and using its coordinates. This waits for observable navigation completion
rather than assuming tmux has rendered the destination within a fixed delay.

Use a temporary `XDG_CONFIG_HOME` for this manual check so saved personal
bindings are preserved and the expected factory keys apply.

1. Open Config → Keybinds. At ≥112 columns expect two Action/Key tables;
   at 111 columns expect one. Scroll or use Tab/Home/End/Page Up/Down to reach
   all 34 actions; repeat at 80×20 without inaccessible bottom controls.
2. Click Continue's Key cell or press Enter on it. Its old value disappears;
   only its border has capture emphasis. Press F11: a conflict keeps capture
   active. Ctrl+Q is reserved during capture, not a quit request. Escape restores
   the previous value. Capture F7: its edited border differs from capture.
3. Undo restores F5. With no history, click Undo: no screen/status/file change.
   Save is inert with no differences; Restore Defaults is inert at factory keys.
   Capture a binding and Delete to clear it; Undo must recover that binding.
4. Edit again. Back/Escape/configured Back and Ctrl+Q ask before discarding;
   Cancel retains the draft, confirmation discards it. Restore Defaults similarly
   asks before changing the draft, remains unsaved and can be undone.
5. Save F7 and restart. Load any connection profile: Continue still shows F7.
   Change theme: bindings remain. Test remapped navigation and content transfer,
   fixed arrows/Ctrl+arrows and literal aliases in Console/Memory fields.
6. Repeat direct capture, inactive buttons, confirmations and resize while
   capturing with NO_COLOR and through tmux. Only Save changes preferences.
   Connection profiles contain no keys, including after saving a legacy store.

The terminal screen reader recognizes single-cell UTF-8 box-drawing borders
forwarded by tmux, retaining their positions and attributes for border assertions.
The terminal harness isolates preferences in a temporary config directory by
default. Tests intentionally exercising persistence opt into their owned fixture
with `TB_TEST_CONFIG_HOME`; they do not use the developer's personal settings.

## Profiles and source settings

Coverage: M13; FR-01/06/14/28 and NFR-03/05/06/09/12.

```sh
make test-m13-model
make test-m13-tui
make test-m13-native
```

Model tests cover all connection kinds, literal ordered argv/scripts/paths,
XDG fallback, strict/corrupt schema, limits, ignored legacy keys, key-free writes, private
atomic writes, lock/write/stale-writer failures, recents/deletion and source
restore sequencing. File-only TUI tests use an isolated XDG directory and start
no target. Native tests require GDB/ptrace: restored relocated sources, duplicate
basenames, breakpoint resolution and execution interlock. Both are in
the full `make test`/`make test-native` path as appropriate.

Manual reproduction (use a temporary XDG directory to avoid personal profiles):

1. `make all fixtures`, then `profile_test_config=$(mktemp -d)` and
   `XDG_CONFIG_HOME="$profile_test_config" ./build/the-bugger` in the same shell.
   Keep that variable for inspecting/removing the test directory later;
   the application does not clean user profile storage. Choose Linux application,
   set `build/code-fixture`, and enter literal quoted arguments with spaces.
2. **Save profile**, name it, then **Profile...**. Add source directories and
   ordered build→local mappings; personal keybinds have no profile editor.
   Save again and verify replacement requires confirmation.
3. Return to launcher, choose **Config → Profiles**, load that name. Configuration is
   shown for review; no GDB or inferior starts on selection. Review/Start native,
   use Console `start`, then Continue or its clickable toolbar action. The
   successful saved session becomes recent. Close normally and reopen the profile.
4. For moved sources use the existing relocated fixture/mapping procedure below;
   save applied Source lookup settings and reopen. Execution waits for source
   restore; intended duplicate-basename source and breakpoint must resolve.
5. Confirm Attach reload does not retain a PID and environment overrides are not
   saved. Remote definitions retain endpoint/protocol and require Review/Connect;
   OpenOCD definitions retain script order and require explicit startup review.
   Loading either definition must not launch servers or connect.
6. Delete a profile: Cancel preserves it; Confirm removes it and its recent entry.
   In a disposable profile file, malformed JSON must show an error and preserve
   that file. Restore valid contents and reload/restart; do not silently overwrite
   corrupt data. Storage/concurrent-writer failures have deterministic model tests.
7. Repeat keyboard/mouse navigation and profile reopen
   directly and in tmux; inspect compact/monochrome controls. Never rewrite user
   tmux bindings. A terminal that intercepts function keys still has clickable actions.

No remote/hardware compatibility follows this checklist. Persisted definitions
are not permissions to perform target operations; M15/M16 must test their actual
application and lifecycle separately. F01 owns workspace/watch/breakpoint restore.

### F01 setup-definition storage

`make test-m13-model` includes definition/store foundation checks: setup-local
identities, Source role/identity selection, tree cycles, round trips, connection
snapshot separation, independent saved duplication, profile replacement/deletion,
schema-3 read-only recovery and stale-writer detection after a setup transaction.
It encodes a maximum 256-breakpoint definition containing escaped long locations,
checks that its actual encoding exceeds 1 MiB, and verifies save failure preserves
both disk bytes and the prior in-memory setup. Legacy schema checks remain in
the same suite. These checks do not establish workspace restoration.

Manual storage recovery review, using a disposable config directory:

1. Start with a temporary `XDG_CONFIG_HOME`, save a native connection profile,
   then close the application. Keep the profile file for recovery testing.
2. In that file, change `version` to `3` and add `"setups": [{}]` at the root,
   preserving `profiles` and `recent`. Start again. Config → Profiles must show
   **READ ONLY** and still list the saved connection. Loading it must reach
   configuration; Save profile must fail without replacing the file.
3. Change `setups` to an empty array and select Reload file. The read-only
   indication must disappear; profile saves work again. Merely loading must not
   downgrade version 3. Repeat at 80×20 and through tmux.

`make test-setup-capture` checks metadata-only capture, stable pane/Watch/Source
identities, explicit removal, reused pane slots, transient exclusions, oversized
drafts, skipped-definition replacement and active connection comparison.
`make test-m13-native` adds live association/save review, pinned Source selection,
profile preservation and independent saved duplication. `make test-setup-tmux`
repeats the profile workflow through an isolated tmux server; `test-tmux` includes
it. Both direct and tmux runs check widths 48, 80, 123, 124, 152 and 160 with long
custom shortcut labels, preserving action names and the former toolbar row count.
`make test-m08-native` verifies configured breakpoint intent across actual hits,
remaining-ignore decline and frontend edits, excluding temporary run-to entries.

Manual capture/save review with a disposable configuration:

1. Start a native session without a saved profile. Change pane splits/tabs, pin a
   Source file, add a Watch and edit Memory settings without reading. Save setup
   must offer Save profile. Save the profile, then review/save the setup. The
   asterisk must clear; no Memory/Watch read is granted.
2. Create a code breakpoint using the frontend. Set a condition and explicit
   ignore count, then run through hits. Saving must retain the original configured
   count and location. Temporary run-to and Console-created breakpoints are excluded.
3. Close/reopen the profile. Expect Restore saved setup selected in the additional
   session review, showing scope/connection differences and any ELF/context change.
   Start and verify split/tab/Source selection, Memory settings and Watch formats;
   lower views must remain minimized, with no Memory/Watch read permission.
   Repeat with restoration unchecked. Cancel Replace setup: saved definitions
   remain. Confirm replacement: hidden old definitions disappear; the connection
   profile remains unchanged. Duplication excludes unsaved edits.
4. Repeat in a direct terminal and tmux at the widths above. Inspect Setup,
   Close Session/Quit, action names, focus, text entry, Escape and shortcut operation.

`make test-setup-restore` uses an actual native fixture to check local split/tab
restoration, selected missing pins without prior contents, stable partial saves,
Memory/Watch definitions without permissions, retained enabled breakpoint intent,
capacity reservation, acknowledgment, an in-flight catalog cancellation and
running-target deferral until explicit Pause. It is included in `test-native`.
The direct/tmux profile workflows also cover default restoration consent, local
ELF metadata renewal, partial saves and explicit unresolved Source removal.
Definition/store checks retain legacy schema-3 records without metadata and reject
malformed metadata into read-only recovery.

Additional manual restoration checks:

1. Save a setup with two Source pins, selecting the second. Move/remove that file
   before reopening. The selected missing pin must remain in order, with `!`, no
   prior contents and explicit Retry/Remove under Setup. Repair its source lookup,
   refresh the source catalog and Retry; the same entry must resolve without a
   duplicate. Remove it and save: reopening must not resurrect it.
2. Save enabled code-breakpoint intent, then reopen. Expect disabled creation,
   attribute verification, then enabled installation. An invalid condition or
   failed ignore/hardware requirement must remain a restoration failure. Execution
   must require acknowledgment for failed enabled definitions. Acknowledging and later stopping again must not
   reprompt for the unchanged set. Partial saving retains its original definition.
3. While restoration is active, try execution, Reset, Console and thread/frame or
   source-setting changes. They must be blocked; local navigation/Pause/close
   remain available. Cancel during in-flight work: expect Cancel requested until
   settlement, then canceled, without rollback or further coordinator dispatch.
4. With an explicitly authorized disposable running target, reopen a saved setup.
   It must stay running and await a stop. Pause explicitly; pending work must run
   before execution/configuration changes become available. Native host tests do
   not establish this behavior on physical ARM/Xtensa/RV32 setups.

`test-setup-breakpoints` (included in `make test`) uses an explicitly synthetic
MI peer for disabled-first intermediate states, condition/ignore-count failures,
retry without duplicate insertion, required-hardware mismatch, one bounded
reconciliation query, incomplete-listing interlocks, cancellation and whole-entry
command-list/thread-restriction exclusion. This is model evidence, not a board
or real-server result. `test-setup-restore` also checks an actual native pending
symbol with its configured count, partial-failure merging without a dirty change,
and current procfs/ELF mapping identity/bias/range comparisons, automatic matching
address reuse, changed-bias refusal and explicit current-session address approval. Schema tests round
trip full-width mapping addresses. Direct/tmux workflows review and import a real
GDB backend-only breakpoint only after explicit hardware/count decisions, save the
unsaved draft and remove it without duplicate inclusion.

Additional manual breakpoint checks:

1. Save/reopen a symbolic and file-line breakpoint with a condition and configured
   ignore count. Verify original definitions, disabled-first progress, eventual
   installation and no dirty change from hits or declining remaining counts.
2. Use an invalid condition in a saved definition. Location creation may succeed,
   but it must stay disabled/unresolved. Acknowledge the failure, then verify no
   repeat for that unchanged set. Retry must reuse its known disabled location.
3. Reopen literal addresses: matching stopped native mapping metadata may reuse;
   changed identity/bias or remote addresses require current-session approval.
   Approval never persists, and no firmware/live-byte verification is claimed.
4. Cancel while a breakpoint operation is in flight. Expect Cancel requested until
   settlement, no rollback and no subsequent mutation. For uncertain results,
   incomplete reconciliation must preserve the interlock; retry queries only.
5. Create a backend-only code breakpoint in Console. Review it, choose hardware
   policy and new count intent, then include/save. Unsupported command lists or
   thread/task restrictions must exclude the entire entry. Change a managed
   breakpoint externally; review or explicitly exclude its full definition.

F01 acceptance and physical ARM/Xtensa/RV32 restoration results are recorded in
the [v0.1.4 evidence](validation.md#v014-release-preparation) and
[publication closeout](validation.md#v014-publication). Repeat applicable checks
on disposable fixtures for each release; those earlier results are not a new run.

## Hardware data watchpoints

Coverage: M12; FR-25 and NFR-03/04/05/06/07/09/10. Native results do not establish
ARM/Xtensa/RISC-V hardware support.

```sh
make test-m12-model
make test-m12-native test-m12-slow
# Terminal-only rerun:
make test-m12-tui
```

The quick C peer covers all three backend types, width/overflow guards, hit
values, scope expiry, fallback/downgrade removal, unsupported hardware, context
changes, malformed tables, ambiguous ownership and cleanup failure without retry
spin. The slow variant adds timeout and late-reply recovery. Native tests cover
actual change/read/access stops, enable/disable/remove, local scope expiry and
forced software fallback. The TUI test covers variable/Memory entry points,
mode/width review, hits, rejected calls, resize and terminal cleanup. These are
test descriptions, not evidence that an unreported run passed. Run full native,
unit and tmux regressions separately; sanitizers/static analysis remain required
at integration/release gates with actual results recorded.

1. Build `make all fixtures`, launch `build/watch-fixture`, then Console `start`.
2. Add `watched_value` in Watches. Actions → Hardware data watchpoint opens an
   editable expression and mode review; Create explicitly permits GDB evaluation.
   Confirm hardware verification before Continue is allowed.
3. Continue: the value-change watch should stop at the write from `17` to `20`.
   Inspect the reported reason/value and the Breakpoints hit count.
4. In Breakpoints → Manage, disable, enable and remove it. Re-enable must verify
   its type again; removing it must preserve unrelated code breakpoints.
5. Read `&watched_value` in Memory. Options → Hardware watchpoint at selected row
   reviews the row's first-group address; choose the width and read/access mode
   explicitly. No watchpoint covers the full displayed range by default.
6. Reject a call such as `watch_checkpoint(0)` without running it. Unsupported
   modes/widths/resources must report backend errors rather than retain software
   fallback. A failed cleanup blocks execution and offers explicit Refresh.
7. Resize, navigate by keyboard, and repeat clicks/keys in mouse-enabled tmux.
   Exit normally and confirm terminal restoration.

M17: repeat supported modes and slot/width/alignment failures on real STM32/ARM
and ESP32/Xtensa/RISC-V targets. Only deliberately chosen safe fixture storage
is used; GDB may sample watched memory on creation/stops. Peripheral side effects
are not ruled out by using hardware watchpoints. Hardware rows remain UNVERIFIED
until real evidence is recorded.

## Locals and Watches

Coverage: M11; FR-10/27 and NFR-03/04/05/07/09/10/11. Name discovery does not grant value reads. Test
authorization before value-producing MI dispatch, not just before rendering.
Unknown and potentially side-effecting storage require explicit inspection;
complete read-free footprint proof and ordinary-region evidence are required
for automatic reads. Explicit pointer inspection follows the same policy.

Commands:

```sh
make test-m11-model
make test-m11-native
# Rerun only the terminal portion when diagnosing its interaction:
make test-m11-tui
```

Model cases cover complete/incomplete access proofs, unknown/side-effect region
overlays, span/byte limits, explicit pointer inspection, lazy bounded trees/pages,
formats/baselines, malformed and obsolete replies, context cleanup and no hidden,
running or unknown-region automatic value reads. Native cases exercise C, C++
and optimized fixtures. TUI coverage includes live launcher entry, add/read/format,
selected-row actions, expansion/pages, rejected calls, resize and cleanup.

C++ cases in `test_variables_native.c` inspect the `ClassValue` object and its
access-group members in `variables-fixture-cpp`. `test_break_native.c` covers
the overloaded `m08_overload` locations in `break-fixture-cpp`; code-location and
Memory grammar cases separately accept simple `::` qualification. Those grammar
checks do not establish every C++ name's runtime resolution. The embedded
fixtures are C; native C++ results are not physical C++ firmware evidence.

The generic tmux suite tests forwarding; live M11 tmux acceptance remains a
separate manual procedure. Synthetic authorization tests are not board evidence.

1. Run `make all fixtures`, launch `build/variables-fixture` from the native
   launcher. In Console, enter `break variables_ready`, then `run`.
2. Open Watches, add `variables_global`. It should say Read required until
   **Read**; then show `17`. Cycle its numeric format and confirm the value agrees.
3. Add/read `variables_sample`, expand it, then expand/page `values`. Inspect
   `count`, `text` and array children; removing a watch removes its tree.
4. Add `variables_ready(0)`: the call/mutation restriction rejects it without
   executing the function. Invalid names give explicit errors on inspection.
5. Select frame 1 in Call Stack. Locals names belong to `variables_checkpoint`;
   explicitly read/expand scalar, aggregate, pointer and array values. Expanding
   a pointer is deliberate; a null/unavailable pointer must not fabricate children.
6. Continue to the second breakpoint. Values become stale and need a new
   deliberate read; `variables_global` is now `20`. Compare changed indicators,
   then Refresh in the same stop and confirm the baseline is not lost.
7. Switch thread/frame, tabs and pane sizes; confirm scope changes reset
   comparisons and old replies do not populate the new context. Close/relaunch
   without retaining old live values or authorization. Repeat keys/clicks/resize
   in mouse-enabled tmux; verify normal terminal restoration on exit.

Native checks do not prove MMIO safety. The M14 [request-policy audit](architecture.md#value-producing-request-audit)
covers automatic value paths and records corrected analyzer findings. M15 validates remote
authorization/unknown metadata before embedded use. M17 checks real target
variables and deliberately inspected RAM/peripherals on the release boards.
No arbitrary peripheral read is part of this native checklist.

## Memory inspector

Contract: persistent Address/expression + Go in the pane; no address-entry page,
fixed target address or mandatory SP default. No automatic reads on opening a
tab/stop. Inspect exact deliberate ranges; browse adjacent bounded blocks only
inside established ordinary-readable regions. Unknown/MMIO boundaries require
explicit Go. Metadata and byte order belong to session adapters.

Automated commands: `make test-m10-model`, `make test-m10-native`, `make test`,
`make test-native`, `make test-tmux`; focused ASan/UBSan model/native/TUI tests in
an isolated build directory. Strict warnings apply. Record actual results and
tool/environment failures. Coverage: M10; FR-09/20/26 and inspection safety.
Run the live Memory workflow in real tmux with
`TB_MEMORY_TEST_TMUX=1 build/test-memory-tui "$PWD/build/the-bugger" "$PWD/build/memory-fixture"`.
This creates and cleans its own mouse-enabled server; it does not change user tmux
configuration.

1. Build `make all fixtures`, run `./build/the-bugger`, launch
   `build/memory-fixture`, then Console `start`.
2. Restore Memory using its lower dock title or `^`; inline controls and the
   empty data area appear. Click the address field, type `&memory_buffer`, press Enter; repeat using Go.
3. Verify `THE BUGGER MEMORY` in ASCII and bytes `54 48 45 20`; horizontal scroll
   reveals long rows without hiding the toolbar. Change grouping/count and Refresh.
4. Wheel/arrow/Page keys reach the cached block edges, then fetch earlier/later
   bounded blocks within the process mapping. No automatic scans; unknown bounds
   give a readable navigation notice and keep the previous data.
5. Add Memory to another pane; inspect `&memory_other`. Addresses, drafts,
   grouping and scroll stay independent through tab switching and resizing.
6. Enter `0x1`, an unresolved symbol and `memory_checkpoint()`: readable errors,
   retained previous bytes labelled stale where appropriate, and no inferior call.
7. Console `break memory_checkpoint`, then Continue: inspect `memory_edge` for
   known prefix/partial-read warning. GDB may report a boundary byte differently;
   never invent missing bytes or claim exact hardware readability from this test.
8. Step/continue/pause: retained memory becomes stale; Refresh fetches explicitly.
   Close/relaunch: no bytes, region authorization or pending replies cross sessions.
9. Verify source/instruction stepping, breakpoints, Registers, Console, splits,
   q/Ctrl+Q, keyboard entry and terminal restoration; repeat mouse/key/resize in tmux.

M17 hardware-only: real STM32 RAM/Flash and safe target-region metadata, ARM
register/context agreement, OpenOCD errors/disconnect and controlled peripheral
behavior; repeat applicable workflows on ESP32 Xtensa/RISC-V. All are
UNVERIFIED until actual recorded evidence, regardless of simulated MI success.

## CPU registers

Coverage: M09; FR-08/20 and selected-context correctness.

1. Launch `build/code-fixture`; Console > Command > `start`. Registers discovers
   actual target names and stopped values. No fabricated Cortex-M sample values
   appear in a native session. All (ungrouped) is the current MI fallback.
2. Focus Disassembly and step F11. Verify changed registers, especially rip,
   have a `*` and changed-value color. Unavailable/bounded values stay explicit.
3. Click the format control through Hex, Decimal, Octal, Binary, Raw and Natural.
   These are read-only display operations; formatting alone must not create
   changes or clear a valid changed marker. Refresh rereads while stopped.
4. Add a code_callee breakpoint, Continue and select main in Call Stack. Registers
   follows the inspected frame and resets comparison baselines. Do not assume
   a caller above main: GDB normally ends its backtrace at main by default.
5. Continue/Pause and verify stale retained values while running, then fresh
   stopped values. Exercise scrollbars, long values, compact resize and a
   Registers-only visible workspace. Hidden/running/idle views must not poll.

Focused commands: `make test-m09-model` for synthetic model coverage,
`make test-m09-native` for actual GDB and PTY. They are also included in `make test`
and `make test-native` respectively; sanitizer targets inherit those suites.

## Disassembly browsing and code breakpoints

Coverage: M08 and pane-tab regression. Open Registers' `...` menu.
Registers and Peripherals alone start marked. Add Threads, reopen and remove it;
add it again and remove Peripherals instead. Threads stays active and Registers
remains available. Another pane's markers reflect only its own tabs. Check
active/inactive removal, keyboard access, compact menus and last-tab protection.
Unselected options have no empty-circle marker. Run `make test` for the added
unit and workspace PTY cases.

Release acceptance and real-board coverage require separate evidence.

1. Run `make fixtures`, then `./build/the-bugger`. Choose Linux Launch and
   `build/break-fixture`. Review/Start native; Console > Command > `start`
   stops at main. The fixture is intentionally silent and runs under GDB.
2. Disassembly > Actions > Go to address/symbol: enter `m08_long`. Scroll
   forward and backward through its long body. PC must not move. Return to
   Stopped restores execution context and the five-row follow margins.
3. Browse `_init`, then forward/backward across its section boundary. The
   five-byte .init/.plt gap in these Linux fixtures is labeled as bytes not
   decoded. Ordinary browsing must not decode that gap as application code.
4. At several scroll positions open/close `...`; addresses, cache and viewport
   must survive. Warnings describe only visible unknown/raw ranges. Columns
   align and horizontal scrolling retains complete bytes/operands.
5. Go to `m08_zeros`: normal inspection identifies data; Actions > Decode bytes
   explicitly exposes raw decoding. Repeated instructions are legitimate raw
   output, not filtered based on their appearance.
6. Toggle Source breakpoints with gutter/F9 and inspect the live Breakpoints
   view. Manage adds/removes/enables/disables entries, edits conditions and ignore
   counts, selects Default/Require hardware for new entries and refreshes state.
7. Add `m08_tick`, condition `value == 3`, Continue and verify the actual stop.
   Invalid conditions/resource errors must be readable and preserve prior state.
   Hardware availability is target-dependent; never infer a silent fallback.
8. Select the function's return line and Actions > Run to Selected. It stops
   there or reports an intervening stop. Existing user breakpoints survive;
   temporary state is cleaned up. Manage > Refresh explicitly retries failed
   cleanup; ambiguous ownership blocks execution rather than deleting guesses.
9. Check resize, narrow panes, tmux with opt-in mouse, and clean session exit.
   Check existing Registers, Memory, Locals/Watches and data-watchpoint controls for regressions.

Focused native command: `make test-m08-native`; broad commands remain
`make test test-native`, `make sanitize sanitize-native`, `make analyze` and
`make test-tmux`.

## Source and instruction stepping

Coverage: M07/M08; source/instruction mapping, navigation and non-mutating browsing.

1. Run `make fixtures` and `./build/the-bugger`. Choose Linux application / Launch,
   executable `./build/code-fixture`, no arguments. Review and Start native:
   expect Loaded. In Source click **Actions → Choose source file**. Filter with
   `code.c` and select its full path. Source is browsable before execution, with
   no invented execution marker. Disassembly explains that no stopped context
   exists. Escape returns from menus; fields accept ordinary text including q.
   Switch between **Current** and the opened file tab: Current is empty before
   execution, while the chosen file remains browsable. Reopening the same file
   selects its existing tab.
2. Console **Command** → type `start` → click **Send** (Enter also submits).
   Loaded / PID not started means GDB has not run the target; empty code panes
   say **Awaiting stop**, not STALE. Expect main's actual GDB line
   (the brace or initialization, depending on compiler), live source, assembly
   addresses/opcodes and matching execution markers. `>` marks actual stopped
   execution; `~` marks an inspected caller. No preloaded breakpoint appears.
3. Click Source, then use **Step over/F10** to reach the `code_callee` call.
   Use **Step into/F11**, then click Disassembly and step instructions with F10
   and F11. The mode indicator changes; Source may remain on one line while PC
   advances several instructions. Check x86 operands use AT&T `%register` / `$`
   syntax. Inspector/toolbar clicks preserve the last code-pane stepping mode.
   **Step out** (or reported Shift+F11) returns from the current function;
   it does not leave a loop inside that function. An infinite-looping function
   may therefore keep running until Pause. Buttons are available if
   the terminal intercepts a key. Let GDB report optimized/inlined mappings.
4. In Disassembly click **Mixed** (or Actions → Toggle mixed source/assembly).
   Expect interleaved source where available and assembly-only fallback elsewhere.
   Wheel/scrollbar and Up/Down/Page keys scroll; Left/Right pans long code lines.
   `<` / `>` in its footer page bounded instruction windows. No browsing action
   resumes execution or changes PC; no secondary execution-line selection appears.
5. In Source Actions, **Find in current file** → `CODE_FIND_MARKER`, then **Go to
   line** → `1`. The viewport moves without moving execution. In Disassembly
   Actions use **Go to address / symbol** → `code_callee` or a displayed `0x...`
   address. Calls such as `code_callee(1)` are rejected. Click **Stopped** to
   restore the original stopped thread/frame and synchronized code context.
6. Stop inside the callee again and activate Call Stack. Select a caller, then
   return to Disassembly: code follows the inspected frame while the real stopped
   PC stays separate. **Stopped** returns to execution. Continue/Pause and check
   stale running code becomes fresh only after the actual new stop.
7. Close the session and launch `./build/code-fixture-relocated`. Console `start`
   reports missing source. Source Actions → **Source lookup settings** → Add
   mapping: build prefix `/the bugger build tree`, local prefix the absolute
   repository path plus `/tests/fixtures/native/relocated`. After refresh expect
   actual source. Choose each `left/duplicate.c` and `right/duplicate.c` in Files:
   LEFT/RIGHT markers must match their full identities. Add directory and Clear
   overrides also report successful GDB application or a useful error. Settings
   can be saved through M13 profiles. Directory order is newest first; mappings show
   GDB's first-match order (replacing a prefix moves that rule to the end).
   With both duplicate files open, switch tabs and verify their distinct markers.
   Continue to a different stopped file: the opened tab stays on its selected
   source, while **Current** follows the new frame. Scroll each tab separately,
   close one with **x**, and check the other and Current remain available. In a
   narrow pane use **<**/**>** to reach a tab that does not fit on the strip.
8. Repeat `start` with `code-fixture-optimized`; mappings may skip/repeat lines.
   For `code-fixture-stripped` use Console `starti`: assembly/instruction steps
   remain usable, with explicit missing-source/symbol states. Resize, split an
   extra code view, and repeat the core clicks/stepping/scrolling inside tmux
   (`set -g mouse on`). Check the approved theme/tabs/layout remain intact.
   Quit and verify terminal restoration.
9. Keep a narrow Source/Disassembly/Console pane. Drag its horizontal thumb to
   reveal clipped text, click the track to page, and use Left/Right with its body
   focused. Source line numbers remain fixed; PC and pane size never change.
   Switch tabs/panes: horizontal positions remain independent. Vertical tracks
   and thumbs use one-cell targets matching the horizontal style. Enlarge a pane until its rows/columns
   fit: the corresponding bar disappears. Shrink it again and verify clamped,
   usable bars without covering content or footer actions. Repeat in tmux.
10. Relaunch without arguments and inspect the startup card:
    centered on both axes, theme-accented title, right-aligned version, subtle separators,
    three described choices and selected-row indicator. Click either a title or
    its description; both open that flow. Check arrows/Tab/Enter, Quit/Ctrl+Q,
    140x44, a larger terminal and 80x20 compact presentation. OpenOCD and existing-server execution require explicit review; recent saved native profiles are available after M13. The workspace
    after launch must retain its existing layout/theme.
11. Step instructions in Disassembly. Earlier instructions must remain browsable,
    with roughly four before the first PC where available. The viewport stays
    still through the middle, then scrolls to keep about five rows above and
    below PC where context permits (reduced in short panes). Browse until PC is
    near the top, then step: the top margin should return. Primary panes use the area above the lower dock. Restore a lower group, drag
    its top grip and confirm its height survives terminal shrink/restore.
    Wheel/Up/Down at a window edge can load a known earlier/next window; `<` / `>`
    footer controls remain available. Browse away and confirm PC never changes;
    stepping/Stopped returns to execution context. Test **Out Shift+F11** inside
    code_callee: the real Shift+F11 key or button returns to main. Terminal
    interception is distinct from a function that never returns.
12. Launch `./build/debug-fixture`, send Console `start`, and focus Disassembly.
    Wheel upward at the initial top boundary several times: the forward listing
    and current-PC marker must remain visible, including when only one earlier
    instruction was missing. Wheel down again: no blank/one-row collapse. Check
    the narrow vertical bar uses a vertical track while the bottom bar keeps its
    horizontal orientation. Known code/data boundaries and explicit raw decoding follow the browsing
    checks above; repeated byte patterns alone do not classify instructions.

Automated coverage: `make test` exercises synthetic code windows, mixed fallback,
caps, escaping, obsolete replies and invisible/running/idle reads. `make test-native`
adds actual -O0/-O2/stripped/C++ GDB code/stepping, caller inspection, safe symbol
lookup, relocated duplicate paths with spaces/quotes/metacharacters, mapping
replacement/clear, and the real TUI browse/find/line/mixed/settings workflow.
Full visual fidelity and physical terminal/tmux input require manual validation.
No remote, board or release acceptance is inferred from native tests.

## Native integration and hardening

M14 is accepted; automated results and evidence limits are recorded in the
[validation register](validation.md#m14--native-integration-acceptance). Commands
and manual checks below are reproducible procedures, not additional execution claims.

```sh
make test-m14-model
make test-m14-native
make test test-native test-tmux test-m12-slow
make analyze
make CC=clang CXX=clang++ BUILD_DIR=build/m14-clang test test-native test-tmux
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make CC=clang CXX=clang++ BUILD_DIR=build/m14-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test test-native
```

`test-m14-model` covers names-only automatic argument requests, both MI argument
name encodings, unsolicited values, selected-frame reads, rejection before ready/
while running/busy, errors and obsolete replies. Native mapping cases include
permissions, unsigned overflow, truncation, device and unknown special mappings.
`test-m14-native` adds repeated C/C++ sessions with simultaneous code, registers,
Memory and Watches; explicit frame values, step invalidation, Save Log and owned
cleanup. It also runs the recursive/optimized/stripped context and terminal tests.
Existing full suites retain attach, output-flood, crash and profile/watchpoint
coverage. Run in a host permitting ptrace; a sandbox denial is not a PASS.

The combined test reports host/kernel/architecture, one-second settled idle wall
and frontend process CPU time, and maximum pump duration with a 10 ms requested
wait. Inspector revisions must remain stable at settled idle. These measurements
do not include GDB CPU or measure terminal input-to-redraw latency. Record CPU,
compiler/instrumentation and terminal details with results; timing values are
observations, not a claim that every platform meets the NFR-02 response target.

Manual acceptance, directly and inside tmux:

1. Launch the context fixture, open Call Stack/Threads, select callers/threads,
   read arguments deliberately, refresh and resume. Names remain available;
   previous values never become fresh in another context.
2. Launch the variables fixture with Source/Disassembly/Registers/Memory/Watches.
   Inspect known globals explicitly, step, navigate Memory independently and
   create/remove a hardware watchpoint. Confirm stale indicators and current PC.
3. Split/resize panes, toggle their tabs, browse long listings and resize the
   terminal. Verify mouse/function keys and roughly 100 ms local interaction
   response while backend work is pending; record method and observed delays.
4. Save Log to a new file, reopen a saved native profile, close/restart sessions,
   then interrupt/terminate the TUI. Check terminal restoration and owned-process
   cleanup. Preserve externally attached processes.

Physical embedded compatibility and managed reset recovery remain
M16–M17 work; native tests do not establish those results.

## Call Stack and Threads

Coverage: M06; FR-10 and context coherence. Native tests are not remote or board evidence.

1. Run `make fixtures`, then `./build/the-bugger` without --demo. Choose Linux
   application / Launch. Set executable to `./build/context-fixture`; clear
   arguments and environment for this run. Review and Start native. Expect
   Loaded. This fixture deliberately raises SIGTRAP under GDB to provide stops
   without needing a configured breakpoint; do not run it standalone.
2. Activate **Call Stack**, the existing tab beside Disassembly. Click Continue
   or press F5. The fixture creates two workers and stops in its main-thread
   recursive call. Expect Stopped, three real threads in the context, and live
   frames including `context_checkpoint`, several `recursive` calls and `main`.
   libc frames may lack symbols/source; their names/addresses follow local GDB.
   Arguments initially show `<read required>`. Select a recursive frame and
   click Read Args: values such as `depth=0, worker=0` come from GDB. Refresh or
   select another frame: argument values require another deliberate read.
3. Click a caller's row. Expect its selection marker `>` and an **inspected
   caller** label. `*` continues to identify frame zero of the original stopped
   thread. Selecting frames never resumes or moves execution. With row focus,
   Up/Down browse and Enter selects; the underline is keyboard navigation, not
   another execution highlight. Scroll with wheel/scrollbar, resize the pane
   if needed, and check readable metadata and stable selected context.
4. In another pane open `...` and select **Threads** (wheel/Down to reach it if
   necessary). Expect three GDB thread IDs, names where reported, stopped state
   and top-frame information. Select a worker: the Call Stack changes to that
   thread and selected frame zero. The original stopped thread/PC remains
   separate from inspected context. Switch back to the original main thread.
   A seventh split view is optional; the six root groups and retained state remain.
5. Click Continue. Workers exit and the main thread stops again after joining
   them. Expect one thread; old workers must disappear. Continue once more:
   expect Running and explicit stale context, with selection unavailable until
   Pause. Pause again; expect fresh stack/thread data. Refresh while running
   must not halt the program or continuously read it.
6. Close the launch through `q` and its confirmation. Repeat with arguments
   `--deep`: use **Frames >** / **< Frames** to inspect 32-frame pages, select a
   caller on another page, then return without changing the selected frame.
   Pages have one lookahead, a 4096-level display cap and bounded work. At most
   128 threads are displayed; a limit notice appears if GDB reports more.
7. Repeat with `./build/context-fixture-optimized`, then
   `./build/context-fixture-stripped`. GDB may report inline/tail frames,
   optimized-out arguments, fewer frames or unknown functions/source. Those
   results must remain honest; do not require the -O0 stack to be reconstructed.
   With missing unwind information, any available thread/selected-frame context
   remains usable and errors are visible with a Refresh action.
8. Repeat the ordinary Call Stack/Threads click, keyboard, scroll, resize and
   quit workflow inside tmux with opt-in mouse support. Check `--demo` still
   shows the simulated reference separately.

Automated scope: a synthetic C peer supplies bounded pages/arguments, nonordinal
thread IDs, missing/malformed unwind data, 128-thread truncation, delayed query
and selection replies, rapid changes, thread exit, reconnect, and idle/running
read checks. Actual GDB runs recursive/multithread -O0, -O2 and stripped C targets,
checks stopped-PC preservation, selected caller/thread consistency, arguments,
worker exit, pause/resume and cleanup. A real TUI PTY test exercises row clicks,
keyboard selection, caller labels, two simultaneous context views and stale
state. The peer is not hardware evidence; the VT reader is not visual acceptance.

## Native launch, attach and cleanup

The native TUI runner includes inline Console command-entry checks with real
GDB. `make test-native` also runs its focused Console checks through an isolated
tmux server. To repeat only that tmux case after building the native runner and
fixture (substitute your build directory if different):

```sh
TB_CONSOLE_TEST_TMUX=1 build/test-native-tui "$PWD/build/the-bugger" "$PWD/build/debug-fixture"
```

Run `make fixtures` and `make test-native` first. These separate real-GDB tests
require native GDB, a C++ compiler for the target fixture, Linux PTYs/pidfds and
ptrace permission. Default `make test` remains deterministic and board/GDB-free.
`make sanitize-native` instruments the frontend and harnesses, keeping target
fixtures uninstrumented so LeakSanitizer does not run inside the ptraced target.
In restricted execution environments, real-GDB tests may need execution outside the
ptrace sandbox. No global permission/sysctl setting is changed.

1. Run `./build/the-bugger` without --demo. Choose Linux application / Launch.
   Use `./build/debug-fixture` as the executable, `/tmp` as working directory,
   `"two words" "" '$HOME;$(false)'` as arguments and
   `THE_BUGGER_TEST="hello world"` as environment. Review session, then Start
   native. Expect Loaded, no program PID yet, live Console and code panes
   awaiting the first stop. Memory controls remain accessible without a location;
   inspectors must not fabricate target values. No Cortex-M sample data,
   simulated registers, instructions or execution PC may appear.
2. Click Continue or press F5. Expect Running and an actual PID. Console should
   show the program's directory, literal arguments/environment and stderr marker.
   To explicitly test control-byte capture, add `--control-bytes` to Launch
   arguments: escape/OSC bytes must appear as text, not terminal commands. Do
   not use that test-only flag for a standalone fixture. Attached stdout is
   deliberately different: it stays with that process's existing terminal.
3. Click Pause. Expect an actual GDB stop and Stopped. In Console focus the inline Command field,
   enter `info program`, Send. Try `this-command-does-not-exist` and verify a
   readable error with a usable session. Then `echo console-ok\n` should work.
   Input uses ordinary arrows/Home/End/Delete/Backspace/Ctrl+U and Tab/Enter.
   Verify that output and the other panes remain visible during entry. Send
   `set mi-async off`: the frontend must reject it and retain the draft. Clear
   with Ctrl+U, send `echo hjklq123[]\n` with Send, and verify literal output and
   an empty field. Type an unsent draft, Escape, switch tabs/open and cancel Save
   Log, then resize to compact and back: the draft must survive. A second Console
   pane must have an independent draft. Tab must reach the field; Home/End should
   keep the visible caret and long draft aligned. Repeat with a live log flood
   and inside tmux; scrolling output must not move the command field.
4. Choose Save Log and enter a new writable path. Expect success, retained
   readable log text and mode 0600. Repeat that existing path and try an invalid
   directory: expect errors with input retained and no overwrite. Pick a new
   path to retry. Logs contain bounded retained history, not all past output.
5. Scroll Console using wheel, scrollbar and keyboard; return to its end to
   follow new output. Resize/split panes and switch views. The established tiled
   workspace remains usable, and unavailable views never display demo values.
   Stepping and breakpoints operate after a stop; Reset remains unavailable in native sessions.
6. Click Close Session or Quit with the native session active. Verify the launch
   termination confirmation; Cancel preserves the session. Confirm closes GDB
   and the frontend-launched program, restoring the terminal. Repeat Ctrl+C,
   SIGTERM or SIGHUP cleanup. A running program must not remain orphaned.
   Also verify `q` closes the current screen outside text fields: from the
   workspace it asks to close the session and returns to the launcher after
   confirmation. In a confirmation, `q` cancels. At the launcher it stays open.
   `Ctrl+Q` quits the application, asking before closing an active session.
   Commands and filenames containing `q` remain editable; Escape leaves inline
   command editing with its draft retained, or cancels a separate input dialog.
   The footer must make the distinction visible.
7. In a second terminal run `./build/debug-fixture --allow-attach` and note its
   printed PID. In the launcher select Attach, enter that PID, optionally choose
   its ELF, review and start. Expect Stopped. Quit now asks to detach/resume;
   after confirmation the fixture should survive and print new ticks. Stop the
   fixture in its own terminal afterward. --allow-attach changes only that
   fixture's ptrace permission; --deny-attach is the real denial fixture.
8. Repeat with a nonexistent GDB path or bad ELF/PID, then correct it. Expect
   actionable errors and retained configuration. Try a legitimate permission
   denial without changing ptrace settings. Repeat the native mouse/keyboard
   workflow directly/in tmux with opt-in mouse support.
9. Run `./build/the-bugger --demo` for the unchanged visual reference. It must
   remain explicitly simulated and separate from live state. OpenOCD and existing-server live flows are tested separately.

Automated scope: actual C/C++ launch, argv/cwd/env fidelity, output/control-byte
isolation, pause/continue, console errors, Save Log open/short-write failures,
normal exit, permitted/denied attach, external survival/resumption, bounded
output floods, GDB crash cleanup, live TUI actions/confirmations, input retention
and signal terminal restoration. Use the code/context/inspector procedures for stepping and optimized/stripped
inspection; the M14 integration procedure exercises the models together.

## MI controller diagnostic harness

This harness exercises transport/controller foundations, not live native debugging.
The standalone harness does not change the TUI and labels its peer/state FAKE.

1. Run `make test-controller`. Expect protocol/lifecycle/pressure checks and
   the interactive PTY harness suite to print PASS. No GDB or board is needed.
2. Run `./build/controller-demo ./build/fake-mi`. Wait for
   `state: ready (no target)`. Type `stop` and Enter, then `run` and Enter.
   Expect FAKE stopped/running states and correlated replies. Type `error`:
   expect a valid `class=error` reply while the session stays usable.
3. Type `hold` and wait two seconds: expect a timeout. Type `release`:
   expect its normal reply and an unmatched/stale late reply for the old token,
   rather than completing the timed-out request again.
4. Type `stop`, then `hold-context`, `context` and `release`, each followed by
   Enter, within ten seconds. Expect a stale completion for the held context.
   `hold-stop` followed by `run` and `release` similarly invalidates stop-scoped
   work. The ordinary release request still succeeds.
5. Type `flood` and then `error`. Expect input to remain usable and the error
   reply to arrive. Only the first four stderr chunks are printed, to keep the
   harness readable; this is not the application log-retention policy.
   Type `quit`. Expect closing, owned-child reaping and
   `cleanup: disconnected, no owned child`, then normal terminal behavior.
6. Run `./build/controller-demo ./build/fake-mi fallback`. Expect one MI2 retry
   before READY; quit. Run `./build/controller-demo ./build/fake-mi stubborn`:
   expect startup timeout and bounded TERM/KILL cleanup, or press Ctrl+C to
   request cleanup immediately (signal exit status 130). Repeat with a missing
   executable path: expect an actionable spawn error and exit 1.
7. Optionally run `make test-gdb-startup` with installed native GDB, then
   `./build/test-gdb-startup arm-none-eabi-gdb` with ARM GDB. Expect actual
   startup/async/all-stop/features/MI-exit PASS; no inferior, server, board or
   hardware connection is made. This optional tool is outside `make test` so
   the deterministic gate does not require external debugger installations.

Coverage: FR-16 lifecycle foundations; NFR-02/03/04/06/08/09/12. Tests exercise
token reordering, escaped arguments, unknown/late replies, queued and in-flight
generation changes, bounded queues, timeouts during backpressure, stderr/stdout
floods, EOF/malformed MI, startup/setup/fallback failures, EINTR, externally
reaped children, missing executables, literal paths with spaces/metacharacters,
closed stdio, partial descriptor exhaustion, repeated cleanup and unrelated
child survival. PTY tests cover harness commands and SIGINT/SIGTERM/SIGHUP
cleanup with unchanged terminal attributes.

The pressure test reports measured maximum pump wall time and checks per-turn
byte bounds and actual idle waiting. These are fake-peer transport observations,
not proof of whole-TUI latency or release performance. M14 adds integrated native
and terminal/tmux coverage; M18 retains the release performance/evidence gate. No new mouse/visual behavior is
introduced by this harness; workspace PTY regressions run separately.

## MI parser diagnostic tools

These tools test protocol parsing only. No GDB connection, process controller or
live TUI data is expected. Coverage is NFR-04 and parser ownership/error-path
foundations for NFR-03/09 and FR-16; complete session cleanup is not claimed.

1. Run `make test-mi`. Expect both corpus/semantic and allocation-failure suites
   to print PASS. Run `make mi-demo`: expect 22 decoded records, exit 0, retained
   token digits, nested frames/lists and byte lengths. Control bytes are printed
   as octal escapes rather than executed by the terminal.
2. Run `./build/mi-dump --chunk 1 tests/fixtures/mi/invalid.mi`, then `echo $?`.
   Expect six diagnostics with record byte offsets, recovered records 7 and 8
   (`20^done` and the prompt), and exit 1. stdout/stderr ordering may differ
   when redirected; each diagnostic identifies its record.
3. Run `printf '7^done' | ./build/mi-dump`, then `echo $?`. Expect an
   unterminated-record-at-EOF diagnostic and exit 1. Add a newline with
   `printf '7^done\n' | ./build/mi-dump`; expect one result record and exit 0.
4. Run `./build/mi-dump --chunk 0`, then `echo $?`. Expect usage and exit 2.
   A nonexistent input path also reports an I/O diagnostic and exits 2.
5. Optionally run the existing `./build/the-bugger --demo` demo: presentation and
   interactions should be unchanged. No board, probe or tmux configuration is
   required for parsing.

The corpus is replayed across every two-chunk split and chunk sizes 1–71.
Unit tests also cover CR/LF/CRLF, malformed and raw-NUL input, unknown classes,
duplicate fields, source paths with spaces, embedded decoded NUL/UTF-8 bytes,
all resource limits, deterministic byte mutations, recovery and EOF.
Link-time malloc/calloc/realloc fault injection walks every allocation on
representative nested/stream records and checks fatal state, cleanup and reuse;
ASan/UBSan/LeakSanitizer exercise those same paths.

For an optional actual-output compatibility probe, without a target:

```sh
printf '1-list-features\n2-not-a-command\n3-gdb-exit\n' |
  gdb --quiet --nx --interpreter=mi3 > build/mi-probe.mi
./build/mi-dump --chunk 1 build/mi-probe.mi
```

Repeat with MI2 or an installed ARM GDB. A GDB `^error` result is valid protocol
and must parse successfully. These probes are grammar evidence only, not native
or hardware debugging acceptance.

## Demo and visual regression

1. Run `make clean && make && make test`. Expect strict compilation and passing
   C unit, CLI and PTY suites. `--help` and `--version` also work without a TTY.
2. In a terminal at least 112x28 (140x44 recommended), run
   `./build/the-bugger --demo`. Expect the three clickable startup choices and a DEMO
   notice. Use arrows/Tab/Enter and clicks to select each session type.
3. Edit paths with spaces and UTF-8 text. Exercise Left/Right, Home/End,
   Backspace/Delete, Ctrl+U, Tab and Shift+Tab. Switch native Launch/Attach and
   embedded Board/Adapter+target using clicks or Left/Right/Enter. Inputs are
   preview configuration only. Installed-script browsing can inspect local metadata,
   but previewing never starts GDB/OpenOCD or connects to a target.
4. Choose Review preview; check that fields retain your edits. Back returns to
   editing. Preview workspace opens the six default panes, with DEMO in each.
   Every preview uses the explicitly identified Cortex-M4F visual sample.
5. Compare palette, borders, tabs, toolbar and status with
   the [interface constraints](requirements.md#interface-constraints). There is no layout selector or named layout.
   Pane menus overlay the workspace; input and confirmation dialogs retain it behind them.
   Connection configuration remains a dedicated workflow. These overlays do not create floating panes.
6. Click Continue/Pause, use F5/F10/F11/F9, and try Shift+F11 if your terminal
   reports it. Visible Out provides the alternative. Expect only sample changes,
   explicit simulated run state, PC markers, `*` breakpoints and `+` changes.
   Reset asks before resetting the sample; cancel preserves it.
7. Click secondary tabs and `...`; choose Watches, Call Stack or Threads and
   return to Source. Use Tab/arrows/Enter for the same changes. Symbols opens
   real offline artifact discovery without simulated results; Peripherals remains
   unavailable rather than inventing values.
   Select source rows or click the gutter to toggle sample breakpoints. Wheel
   scrolls the pane under the pointer; a focused body supports arrows/Page keys.
8. Minimize the lower groups and resize to compact dimensions. Expect a single
   primary view and retained pane navigation. Restore two lower groups and verify
   that focusing an exposed group or its dock title raises it. Keys 1–9 and [/] reach panes. Below 80x20 expect a resize
   notice; expanding restores tab/view state. Test dragging/splitting below.
9. Quit using the visible button or Ctrl+Q. Repeat with Ctrl+C. Expect normal
   shell echo/cursor/mouse behavior afterward. Run `NO_COLOR=1 ./build/the-bugger --demo`
   and verify that text labels, selection and markers remain understandable.
10. Repeat startup, clicks, wheel, tabs, function keys and resize in tmux with
    the user's opt-in `set -g mouse on`. Do not change existing key bindings.
    Record terminal type, tmux version and any intercepted keys for the ledger.

Coverage: startup/demo, FR-13/17 and visual/input foundations. Physical mouse,
UTF-8 and visual fidelity require manual validation; PTY simulation alone does
not establish those experiences.

### Visual inspection checklist

Compare the renderer directly
with the [interface constraints](requirements.md#interface-constraints), using the component checklist in
[the terminal mapping](requirements.md#interface-constraints). Six panes or passing automated
checks alone do not satisfy the visual gate.

1. Run `make` and `./build/the-bugger --demo` at 140x44 or larger. Inspect launcher
   surfaces, descriptions, aligned configuration fields and retained editing.
2. Enter the workspace. Compare toolbar density, panel backgrounds/gutters,
   active/inactive tabs, table headings and panel footers against the HTML.
3. Click tabs and view menus. Check keyboard focus remains distinguishable
   from the active tab and that all controls still work.
4. Step with F10 and toolbar actions. Inspect source token colors, PC row,
   register names/values and yellow `+ changed` markers. All data remains DEMO.
5. Resize to 112x28, then 80x24, then below 80x20 and back. Check clipping,
   focused-pane navigation and retained state. Repeat inside tmux with mouse on.
6. Run `NO_COLOR=1 ./build/the-bugger --demo` and verify labels, underline, focus,
   breakpoints and change markers remain readable.

`tests/unit/test_render.c` inspects ncurses cells and exact direct-color pairs.
It does not substitute for inspecting the rendered interface.

## Lower dock and independent column splits

1. Start a demo or live session at 140x44. Expect three primary groups and three
   minimized lower title bars above the footer. A dock alone does not make its
   inspector visible or authorize values.
2. Expand Memory. Source must shrink vertically while retaining its bottom
   controls. Disassembly and Registers must keep their original sizes. Repeat
   separately with Locals and Console, then leave all three open.
3. Drag each separating grip to a different height. Both partners must remain
   usable; the other columns must not move. Use mouse clicks and Ctrl+Up/Down
   to transfer content focus between each pair, then scroll each independently.
4. Open an upper pane's Actions while its lower partner is expanded. Check
   adaptive dropdown placement, open an input dialog, cancel it, and confirm
   pane sizes, selection, scroll positions and focus are retained.
5. Repeatedly minimize/expand each lower group. Check tabs, drafts, selection and
   preferred heights. Enter/leave Source fullscreen and try nested split/close.
6. Resize to 80x24, 80x20 and back, including with a menu/dialog open. Compact
   navigation shows a column pair when both trees fit, otherwise one retained
   view; other groups remain reachable. No persistent rectangles may overlap.
   Expansion states and trees must return at larger dimensions. Minor resizing
   preserves heights; a cumulative 25% change after manual resizing redistributes
   the affected dimension equally.
7. Compare normal Ashen and high-contrast with only Locals expanded, two different
   lower heights and all three expanded. Check continuous exterior corners,
   shared T/cross junctions, minimized docks, terminal edges and footer spacing.
8. With a native fixture, continue/pause, switch frames, update data and close the
   session with lower panes open. Check that hidden controls never receive input
   and all target-read permissions remain unchanged. A new session starts with
   all lower groups minimized.
9. Repeat directly and through an isolated tmux server. Automated layout tests
   cover non-overlap, per-column minimums and temporary clamping; renderer tests
   cover every expansion combination and drawing-order independence. The native
   popup suite covers simultaneous pairs, independent grips, mouse/keyboard focus,
   dialogs, resizing and backend events. Actual font appearance remains manual.

## Responsive columns, inputs and Memory alignment

Use `make test-navigation`, `make test-popups` and `make test-popups-tmux`
for shared input/navigation and overlay regressions. `test-layout`, `test-render`
and `test-workspace` are also included in `make test`; native Memory and Console
checks are included in their existing native/tmux targets.

1. Compare 140×44, 100×44 and 80×44, then repeat at 20 rows. Expect three,
   two and one columns respectively; vertical space independently determines
   whether an expanded pair fits. Only displayed columns have lower docks.
2. Select each group using keyboard IDs, cycling and the padding of its upper
   navigation box. The active whole-box style must follow actual selection,
   including after docking, resizing and redraw. Repeat in monochrome.
3. Manually adjust both axes. Resize gradually below 25% from the adjustment,
   then beyond it; repeat with a single large resize and in the reverse direction.
   Expect preservation first, then equal redistribution only in the affected
   dimension. Resize manually again and verify repeated redraws preserve it.
4. With a native Memory fixture, cycle 1/2/4/8-byte grouping. Hexadecimal width,
   ASCII and their headers must move together with a constant gap. Pan and resize,
   checking clipping and alignment without additional reads from grouping alone.
5. In Memory and Console, check empty placeholders, typing, Backspace/Ctrl+U,
   Enter, rejected submission, accepted submission and pane-local drafts. No
   placeholder text may appear in a submitted address, command or saved draft.
6. Open/close Options, Actions, pane menus and input dialogs while editing, both
   normally and with Vim enabled. Outside the overlay, field borders, content,
   viewport positions and pane geometry must remain stable. Repeat through tmux;
   quit and check cursor, echo and mouse-mode restoration.

The model tests cover exact width transition boundaries, repeated column changes,
non-overlap, independent axes, two-column divider rounding and cumulative resets.
PTY tests inspect complete active regions and far-edge hit areas in color and
monochrome. These checks do not establish physical font appearance or hardware
read behavior.

## Tiling, tabs and terminal resizing

1. Run `make test`, then `./build/the-bugger --demo` in a 140x44 or larger terminal.
   Choose Linux application, Review preview, Preview workspace. Compare the
   three primary panes and initially minimized lower dock; verify the six root
   groups retain their default tabs. Restore each group with its dock caret.
2. Drag each vertical column gutter and each independent lower top grip with the
   left button held. Expect continuous constrained resizing; release ends it.
   Move beyond a pane's minimum size and verify neighboring panes remain usable.
3. In Source, click `...`, then **Pane actions >**, then **Split right**.
   Expect a seventh visible pane with Disassembly, focused independently.
   Open its menu and choose another view. The original Source tabs/state remain.
4. Split a sufficiently tall pane **below**. Drag that internal horizontal
   divider, then an internal vertical divider. The rest of the grid stays tiled.
   If a split cannot fit, expect a visible diagnostic and unchanged workspace.
5. Add/switch tabs through Show views. Use **Close selected tab** in Pane actions.
   Other tabs retain their per-view scroll/selection. Closing the final tab is
   refused with a diagnostic. **Close split pane** expands its sibling; an
   unsplit root cannot close, preserving six root tiles. A nested original pane
   may close too, matching the HTML behavior.
6. Choose **Resize dividers** from Pane actions. Tab/Shift+Tab selects a gutter;
   Left/Right moves a vertical gutter, Up/Down moves a horizontal one.
   Enter/Escape finishes with the resulting sizes. Repeat without a mouse.
7. With seven or more panes, shrink to 80x24. Expect one focused pane, its ID
   and total pane count, and clickable **Prev/Next** controls. Use `[`/`]` to
   reach every pane; `1`–`9` selects a retained pane ID directly. Below 80x20,
   expect a resize message. Restore the larger terminal: splits, tabs
   and selection remain; substantial resizing redistributes manual proportions. Resize during a drag: it cancels safely.
8. Repeat inside tmux with opt-in `set -g mouse on`, and repeat in
   monochrome. Check wheel/menu navigation and F5/F9/F10/F11 after splitting.
   Quit and verify normal shell echo, cursor and mouse selection afterward.

The tree has a documented 32-pane capacity; each tiled leaf needs 20x7 cells.
Requested ratios survive minor terminal resizing. A cumulative 25% dimension
change from the last manual adjustment redistributes that dimension equally;
actual sizes remain constrained by subtree minimums. Basic profiles are M13; persisted workspace is F01.
No layout selector or presets may appear. All debugger values remain DEMO.

`make test-tmux` is an additional C integration test requiring installed tmux.
It owns a uniquely named local server and temporary config, enables mouse only
there, sends real outer-terminal input through tmux, and cleans up that server.
It verifies tab styling/focus after promotion, clicks, held-button motion, splitting, F10, compact resizing and
terminal restoration. It does not modify an existing server or user config.
Restricted execution environments may prohibit the local socket.
Output goes to `build/m02-tmux-workspace.txt`. Physical visual/input validation
remains manual.

### Scrolling and execution markers

1. Open the default workspace. No breakpoint marker should appear until F9 or
   a gutter click. The current demo execution line is initially line 30
   (`gpio_init();`). F10 moves its highlight and execution marker to line 31;
   line 30 must lose the background highlight.
2. Scroll Source using wheel, body arrows or PageUp/PageDown. The viewport moves
   directly without another highlighted row. Try Memory, Registers and Console.
3. On overflowing panes, click the scrollbar track to page and drag its thumb
   between endpoints. Shrink/restore the terminal while browsing; keep clipping
   and scrollbar bounds valid. Repeat inside tmux and with `NO_COLOR=1`.
4. At 80x18, choose Disassembly and scroll to `0800043A` (the ninth sample
   instruction), then back to the first. Wheel and keyboard must reach both.

The C tests cover empty initial breakpoints, execution-highlight movement,
scrollbar geometry, track/drag interaction and disassembly endpoints. The test
screen reader handles cursor save/restore around ncurses scrolling regions.

### Tab focus and promotion

1. Run `make` and `./build/the-bugger --demo` in a 140x44 terminal. Choose Linux
   application → Review preview → Preview workspace. All values remain DEMO.
2. In the upper-middle pane, click Call Stack while Disassembly is active.
   Call Stack moves left and has normal active styling; Disassembly immediately
   has normal inactive styling, without a gray inverse highlight.
3. Alternate those two tabs repeatedly without clicking outside the pane.
   Each old tab immediately becomes inactive. Click Call Stack, press Enter:
   it must stay active rather than activating Disassembly at the old control index.
4. From that active tab, press Tab to focus the next tab. Keyboard focus is
   visible. Enter activates it; Left/Right focus neighboring controls, with Enter
   activating a tab and keeping focus on the promoted tab. Existing view content/scroll, splits and resizing still work.
5. Repeat with `NO_COLOR=1 ./build/the-bugger --demo` and inside tmux with
   opt-in mouse support. Monochrome active tabs retain their selection marker;
   inactive tabs have no stale marker after mouse activation. Quit cleanly.
C regression checks inspect actual PTY inverse attributes, not just label text,
in direct/256-color and monochrome. It fails against the pre-fix binary at the
old inactive-tab highlight. Additional checks verify leftward promotion, Enter
remaining on the clicked tab and visible keyboard focus. The VT reader skips
extended-color parameters when interpreting inverse attributes. Physical appearance requires manual inspection.

## Physical-board core workflow (M17)

M17 validates ARM/Cortex-M and Xtensa debugging on real hardware, using
NUCLEO-F446RE with ST-LINK and ESP32-S3 with native USB/JTAG respectively.
Task2.1 adds the [RISC-V core workflow](#risc-v-hardware-validation).
 Build instructions and non-destructive defaults are in the
[embedded fixture guide](../tests/fixtures/embedded/README.md).

Build offline without connecting or programming:

```sh
make test-m17-offline
```

The authored firmware provides a counter, SRAM buffer, Flash string, aggregates,
locals and nested calls. The optional STM32 LED image is separate; the default
fixture does not configure GPIO. ESP-IDF builds the S3 platform startup and the
same C workload. Firmware programming is external and deliberate. Record image
hashes; loading ELF symbols in The Bugger must never download firmware.

Start one explicit server per board. Use the matching installed script roots:

```sh
/usr/bin/openocd -f tests/fixtures/embedded/openocd/nucleo-f446re.cfg
# In an activated ESP-IDF environment, use its Espressif OpenOCD:
openocd -f tests/fixtures/embedded/openocd/esp32s3.cfg
```

The Nucleo configuration uses direct ST-LINK DAP/SWD for watchpoint stop reasons.
The installed HLA board script remains useful for connection testing but did not
supply a classified watchpoint stop in the recorded setup. S3 uses hardware-thread
awareness for stable core contexts through reset; RTOS task awareness is a separate
server capability. Never identify a task with a core by inference.

Build `build/test-board` and `build/test-board-tui` with `make test-m17-offline`.
An already-programmed target and an externally running OpenOCD are required:

```sh
TB_BOARD_LOG=build/m17/board-session-new.log build/test-board \
  arm-none-eabi-gdb 127.0.0.1:3333 \
  build/m17/stm32f446re/firmware.elf arm --reset-halt
build/test-board-tui "$PWD/build/the-bugger" arm-none-eabi-gdb \
  127.0.0.1:3333 "$PWD/build/m17/stm32f446re/firmware.elf"
```

For the S3, substitute `xtensa-esp32s3-elf-gdb`, the S3 ELF, and `xtensa` as the
architecture substring. Set `TB_BOARD_TMUX=1` for the terminal runner to use its
own isolated tmux server. Use a fresh `TB_BOARD_LOG` path for each backend run;
Save Log deliberately refuses to overwrite an existing file.

The backend runner explicitly executes halt/continue/step, hardware break/watch
and selected fixture reads. It never programs, guesses broad safe regions or
terminates an external server. `--reset-halt` additionally requests reset. It
checks source/disassembly, discovered PC/SP, explicit locals/aggregate reads,
caller selection without moving execution and independent SRAM/Flash snapshots.
Resume/leave-halted behavior is checked by reconnecting and comparing the actual
fixture counter after a bounded interval. A stopped flag without a current frame
and numeric PC must not complete reset verification.

Manual review on each named board:

1. Program the matching fixture deliberately; select its ELF and compatible GDB
   in the OpenOCD wizard. Review exact scripts, ownership and arguments.
2. Halt and compare source, disassembly, PC/SP and explicit Memory/variable reads
   with the actual fixture. Hex and ASCII must match. Select a caller and return
   without moving execution; exercise source/instruction stepping and Step Out.
3. Set/hit/disable/remove code and data hardware breakpoints. Preserve backend
   slot/width errors; do not silently downgrade to software watchpoints.
4. Inspect two independent Memory panes, then resize/split/switch views directly
   and inside tmux. Target values must become stale on execution transitions.
5. Confirm Reset deliberately. A fresh stopped PC is required; unavailable context
   must produce an error and block value reads, not manufacture a location.
6. Exercise both disconnect choices, profile reopen and externally owned server
   survival. Check logs and terminal restoration. Probe removal/recovery and
   firmware/symbol identity require separately recorded evidence.

Actual execution evidence is in [validation records](validation.md#m17--physical-board-validation).
Unperformed manual steps are not implied by automated terminal checks.

Subject to the explicit v0.1.0 physical RISC-V deferral, exercise the same applicable core workflow on the ESP32 validation/Xtensa and ESP32/RISC-V boards through the appropriate GDB/server. Native x86-64 is always retested. Exact board/probe details are recorded with actual evidence, not required during planning. QEMU ARM/RISC-V guest/native tests are supplementary when available. This is validation coverage, not an in-product simulator or a promise that hardware-specific features work on every target. See the [release matrix](#every-release-regression-matrix).

## F01 physical restoration

These opt-in runners use already-programmed firmware and an external debugger
server. They never flash. Review the exact ELF, source, code location, Watch
expression and bounded RAM expression before connecting. Use a disposable
session without other debugger clients or preexisting breakpoints.

```sh
make all build/test-setup-board build/test-setup-board-tui
TB_SETUP_BOARD_LOG="$PWD/build/m17/setup-session" \
  build/test-setup-board "$GDB" "$ENDPOINT" "$ELF" "$ARCH" \
  "$CODE_LOCATION" "$WATCH_EXPRESSION" "$SOURCE_PATH" "$MEMORY_EXPRESSION"
build/test-setup-board-tui "$PWD/build/the-bugger" "$GDB" "$ENDPOINT" \
  "$ELF" "$CODE_LOCATION" "$WATCH_EXPRESSION" "$MEMORY_EXPRESSION"
TB_BOARD_TMUX=1 build/test-setup-board-tui "$PWD/build/the-bugger" \
  "$GDB" "$ENDPOINT" "$ELF" "$CODE_LOCATION" "$WATCH_EXPRESSION" \
  "$MEMORY_EXPRESSION"
```

For the shared Xtensa/RV32 fixture, use `fixture_checkpoint`, `fixture_counter`,
`tests/fixtures/embedded/workload.c` (absolute path) and `&fixture_buffer`.
`ARCH` is `xtensa` or `riscv`. Give every backend invocation a fresh log prefix.
The backend checks split/tab identity, retained missing Source selection, partial
save fidelity, no restored Memory/Watch permissions, disabled-first breakpoint
configuration, invalid-condition failure, configured ignore count, Require hardware,
unapproved remote addresses, retry without duplication, explicit removal, running
deferral and in-flight cancellation. It leaves the target halted.

For `ARCH=arm`, the existing-image variant also checks decoded PC/registers,
source/instruction steps, an explicit RAM word, hardware data watchpoint, reset
and resume/leave-halted disconnect. Set `TB_SETUP_BOARD_STEP_LOCATION` to a reviewed
source line outside a long single-line loop; the main code location must place
the supplied Watch/RAM object in scope. This variant does not substitute for
aggregate/Flash/caller checks requiring the shared fixture.

The terminal runner uses a private profile store and exercises actual Session
Review, enabled-failure acknowledgment, Save setup and repeated reopening. It
checks Setup/Close Session/Quit at widths 48/80/123/124/160. Native profile checks
also assert one-cell toolbar gaps at widths 80/123/124/152/160, with custom key
bindings and retained pane geometry. Run directly and in isolated tmux; these automated checks do not establish owner visual or unplug acceptance.

## RISC-V hardware validation

Task2.1 validates the shared RISC-V RV32 workflow on physical hardware, using
ESP32-C6FH4 as the test device and the existing board runners.
The [fixture guide](../tests/fixtures/embedded/README.md#risc-v-fixture) covers building
and the UART/native-USB distinction. In the matching activated ESP-IDF environment:

```sh
make all build/test-board build/test-board-tui
mkdir -p build/m17
openocd -f tests/fixtures/embedded/openocd/esp32c6.cfg
# In a second terminal, also with the ESP-IDF environment activated:
TB_BOARD_LOG=build/m17/c6-session-new.log build/test-board \
  riscv32-esp-elf-gdb 127.0.0.1:3333 \
  "$PWD/build/m17/esp32c6/the_bugger_m17.elf" riscv --reset-halt
build/test-board-tui "$PWD/build/the-bugger" riscv32-esp-elf-gdb \
  127.0.0.1:3333 "$PWD/build/m17/esp32c6/the_bugger_m17.elf"
```

Build the host runners as in the core workflow, create the log directory and
use a fresh log path. Set `TB_BOARD_TMUX=1` for the isolated tmux TUI run.
Tests deliberately control execution/reset and read known fixture objects; they
never flash. The checkpoint must have a decoded instruction and opcode bytes at the stopped
PC; the RISC-V fixture checks 2/4-byte instruction alignment. Manually check
profile reopen, visual appearance and physical unplug/recovery.

Known tool issues for this setup:

- OpenOCD `v0.12.0-esp32-20260703` crashes on the C6 `qCRC` path used by
  `compare-sections`. Verify image identity with GDB
  `dump binary memory FILE START END`, then compare each dumped section with
  its ELF bytes. Obtain exact bounds from that ELF.
- RISC-V GDB `17.1_20260402` displays application instructions as `.word` after
  loading `esp32c6_rev0_rom.elf` from ROM package20241011. Application and
  bootloader symbols decode correctly; avoid adding that ROM file for this setup.
- Reset destroys FreeRTOS task contexts. The fixture's `ESP_RTOS hwthread`
  setting keeps a CPU context available for fresh-stop verification.
- If USB/JTAG pipe errors recur, retain the failed captures and retry through a
  direct computer port. Lowering the JTAG clock alone did not resolve the recorded
  hub-connected failure. A dump completed amid transport errors does not establish
  image identity. Application virtual Flash mappings must also be initialized
  before comparing their bytes; a ROM-entry stop can precede that initialization.

[Validation records](validation.md#v014-task-21--risc-v-hardware-validation)
contain the reproductions and results.

## Embedded startup debugging check

Use the [startup walkthrough](tutorial/06-execution_control.md#debugging-embedded-startup-code) with an
already-programmed disposable fixture and matching ELF. Record board/core, reset
wiring, probe, GDB/OpenOCD versions, scripts/arguments and firmware identity.

1. Connect without automatic programming/reset/resume. Deliberately confirm
   Reset-and-halt; record its fresh numeric PC and disassembly. On the STM32
   fixture, compare that PC with `Reset_Handler` in `startup.S`. Record whether
   it stopped before the first instruction or only later in startup. A server
   listening, a reset acknowledgement or a breakpoint later in startup is not
   evidence of first-instruction capture.
2. Where reset catch is supported and configured, step instructions through the
   actual startup code. For the STM32 fixture, follow `.data` copying and `.bss`
   clearing into `main`; check PC progression and explicit safe SRAM reads against
   linker symbols and ELF contents. Do not treat pre-initialization values as
   initialized C objects or read peripheral ranges speculatively.
3. Set a hardware breakpoint at the firmware's application entry, Continue and
   verify the actual stop. Remove the test breakpoint. Repeat reset-and-halt to
   distinguish repeatable early capture from an ordinary attach after startup.
   Cover Source navigation with assembly line information and instruction-only
   stepping when symbols/line information are absent.
4. For ESP32 and other backends, identify the actual ROM/bootloader/application
   boundary and available symbols. Record the earliest verified stop and stages
   already executed; do not apply Cortex-M reset-vector assumptions to them.
   If the backend cannot halt early enough, record that limit explicitly.
5. Close with the intended target disposition, confirm owned-process cleanup and
   external-server survival, and retain the session/server logs. Reset-catch or
   connect-under-reset setup changes need separate reviewed configuration; no
   generic startup-debugging check may silently add flash or reset scripts.

## Release artifacts (M18)

Prepare the Linux x86-64 host distribution from a reviewed checkout:

```sh
make release
release_version=$(sed -n 's/^#define THE_BUGGER_VERSION "\([0-9.]*\)"$/\1/p' include/the_bugger/version.h)
(cd "build/dist/v$release_version" && sha256sum --check SHA256SUMS)
```

The [packaging procedure](maintaining.md#linux-x86-64-release-artifacts) describes
contents, extra packaging tools and dynamic-library boundaries. Verify both
archives outside the development tree:

1. Extract the binary archive into a temporary directory outside the repository.
   Run `./the-bugger --version`, `--help`, and interactive `--demo` there.
   Check launcher/workspace, input, terminal restoration and tmux behavior.
2. Run the existing CLI/PTY/workspace tests against the extracted executable,
   using absolute paths. Native, remote and model matrices remain separate;
   launcher success alone is not a live-debugging test.
3. Extract the source archive elsewhere and follow `make` from its own directory.
   It must build without files or generated objects from the original checkout.
   Compare the source-built and packaged version output.
4. Inspect ELF architecture, PIE, non-executable stack, RELRO/now flags and dynamic
   libraries with binutils/`ldd` on this trusted build. Record actual host and
   GLIBC symbol requirements, without claiming universal Linux compatibility.
5. Verify checksums, GPLv3 license, matching source identity, instructions and
   source completeness. Verify invalid packaging inputs fail. Preserve any
   unperformed hardware/manual acceptance checks as outstanding evidence.

An ESP-IDF shell can export `OPENOCD_SCRIPTS` for Espressif's installation. With
`/usr/bin/openocd`, clear an incompatible override before launching:
`env -u OPENOCD_SCRIPTS ./build/the-bugger`. The executable and scripts must match;
a listening socket does not establish successful target examination.

## Every-release regression matrix

Apply the explicit [version-specific physical RISC-V deferrals](requirements.md#release-acceptance):
v0.1.0 deferred it, and the maintainer separately deferred v0.1.3 RISC-V validation to
v0.1.4. Neither is a hardware support claim or a general waiver for future
releases. Record actual commands, results and release acceptance for the
applicable matrix below. Record the exact ESP/probe setup when conducting the
tests. Tool/server paths stay editable; OpenOCD is not a requirement for every architecture.

| Environment | Minimum evidence | Current live evidence |
|---|---|---|
| Native Linux x86-64 | Launch/attach, stepping both modes, AT&T, code/data breaks, registers, RAM, variables/frames/threads, output/log/profile, cleanup | M05–M14 accepted; GCC/Clang native and tmux regressions plus full default/native sanitizers passed at M14. Per-release evidence and release acceptance remain required |
| ARM / Cortex-M | NUCLEO-F446RE fixture via GDB/OpenOCD; halt/step/break/watch, real code/register/RAM/variables, reset/disconnect/cleanup | M17 physical core/API/TUI/tmux PASS; exact setup and exclusions in validation records |
| Xtensa | Validation board via appropriate GDB/server; applicable core workflow and cleanup | M17 ESP32-S3 physical core/API/TUI/tmux PASS; other boards require evidence |
| RISC-V RV32 | Validation board via appropriate GDB/server; applicable core workflow and cleanup | Accepted ESP32-C6FH4 core/API/TUI evidence in Task2.1. Historical release deferrals remain recorded; other targets need evidence |
| QEMU ARM / RISC-V | Supplementary reproducible native/guest runs where available | UNVERIFIED; not a physical-board substitute |

For each release, capture the actual setup/version, relevant fixture/source
identity, core-workflow results, capability-specific exclusions, new-feature
regression and cleanup. Unavailable hardware remains UNVERIFIED and is brought
for resolution before release acceptance. Tests are not waived because a release
only changes UI. QEMU test infrastructure does not add simulator support to the
product. Do not claim unsupported target-specific features or untested boards.

### Native Symbol Engine and v0.3.0

Before the subsystem merge and the planned v0.3.0 release, run the applicable
matrix above on all three physical architectures: STM32/ARM, ESP32/Xtensa and
ESP32/RISC-V, alongside native x86-64 regression. Use the same coverage and
evidence standard for each. Recheck existing functionality as well as the new
native-symbol consumers; historical feature acceptance does not waive fresh
execution, inspection, deliberate editing, persistence, UI or lifecycle checks.

Record results per function and architecture, including capability-specific
exclusions and failures. A passing board cannot stand in for another board, and
an unsupported capability must be distinguished from a failed supported one.
Hardware results and merge/release acceptance remain pending until performed
and reviewed; host tests and prior releases do not satisfy this gate.

## Post-release embedded validation

Native fixtures remain a required, repeatable regression foundation;
feature acceptance increasingly requires real embedded evidence. No native-only
feature parity goal is imposed. M14's complete native acceptance and M15–M18's
remote/hardware/release criteria are unchanged. The F ordering is in
[the roadmap](roadmap.md#release-progression-and-priority-changes).

Every hardware-dependent gate plans both automation and physical acceptance
before implementation, recording exact board/core, probe, GDB/server versions,
firmware/build identity, configuration/argv, capability limits and logs. Captured
MI is labelled captured with provenance; synthetic exchanges are labelled authored.
Test unsupported capabilities, obsolete replies, disconnect/reset/reconnect,
ownership, responsive cancellation and stale-value invalidation. No corpus,
QEMU run or successful native test substitutes for the named physical check.

| Gates / planning target | Automated validation available without feature hardware | Physical acceptance and required setup |
|---|---|---|
| F01/F02, v0.1.x | Schema/state migration, unknown stack bounds and bounded/partial reads; native stack fixtures. | Release boards for restored definitions and stack context; known bounds from actual firmware metadata where used. No invented usage/high-water result. |
| F03–F05, v0.1.6 | Write authorization before dispatch, widths/endian, partial failures/read-only/context changes, no collateral writes. | Disposable RAM/CPU-register fixtures on STM32 and applicable ESP32 setups via tested GDB/server. MMIO writes remain excluded; Flash programming remains F22. |
| F11/F34/F35, v0.3.x | Register/description variants, malformed SVD/inheritance/arrays/access modes, side-effect-policy denial before reads; fault combinations/corrupt exception frames. | NUCLEO-F446RE/GDB/OpenOCD for safe peripheral inspection and injected Cortex-M faults; check metadata against actual device/firmware. ESP32 metadata only with tested descriptions/backends; Cortex-M fault decoder unavailable there. |
| F07–F09/F12, v0.3.x | Bounded symbol/duplicate-name queries, no automatic unknown reads, relocation/import validation, exclude personal/runtime state. | Reopen/share an actual embedded setup and inspect intended symbols without programming/resetting on load; existing release boards/tools suffice. |
| F13, v0.4.0 | PTY RX/TX, line endings/echo, configuration failures, fragmented/control bytes, queue/history bounds, backpressure, unplug/reconnect and ownership. | Known firmware output and command/response through a named UART/USB-serial endpoint; verify framing/flow control and reset-line behavior actually claimed. See the F13 procedure below. |
| F14–F16/F18, v0.4.x | Stream fragmentation/loss/routing, clocks, bounds, file errors and reconnect/ownership. | Each channel needs suitable firmware plus an RTT-capable backend, semihosting configuration or SWO/ITM-capable core/probe/server. Do not assume every board/probe supports every channel. |
| F22, v0.4.x before text-channel integrations | Programming sequence/confirmation/timeout/cancel/error/reset policy; no dependency on UART/RTT/semihosting/SWO. | Expendable firmware on each claimed programming backend; program/verify and test recovery on approved validation boards using established M16/M17 tools. Preserve independent attach and untouched unrelated memory. |
| F20/F21, v0.5.x | Bounded region-safe search, export and diff identity; no broad unknown/MMIO scan. | Known RAM/Flash fixture ranges on tested release boards; verify exact bytes, gaps and snapshot identity without collateral access. |
| F31/F33/F23/F24/F26, v0.6.x | Kernel version/port layouts, corrupt lists, image overlap/relocation, task-ID lifetime, unsupported stops/logpoint intrusion. | One named RTOS/version/port per supported setup and a bootloader/application fixture where images are claimed. Probe/server must expose valid task/context/stop operations. |
| F29/F41/F32/F27/F28, v0.7.x | No hidden halt/resume, region authorization, rates/gaps/units/overflow, plot bounds, explicit slow-watchpoint/PC-change failures. | Proven non-halting acquisition/counter source for claimed target; suitable text telemetry can feed plots independently. Run disruptive execution overrides only on disposable fixtures; verify actual backend behavior. |
| F10/F30, v0.8.x | Printer absent/error/raw fallback, authorization for complete value footprint before requests and bounded automatic discovery. | Supported embedded C++/debug-info/printer configuration before claiming convenience; native regressions remain useful. No printer availability promise across toolchains. |
| F36–F40, v0.8.x–v0.9.5 | Decoder corpus, timestamps/synchronization/loss, attribution/statistics, coverage completeness and measurement units. | A proven trace/event/sampling source per consumer; F37 needs instruction-trace-capable hardware, F40 an actual measurement device. Current board ownership alone establishes none of these capabilities. |
| F42/F43/F45/F46, late v0.9.x | Hook order/failure/cancel, bounded timers, per-core/inferior context/address-space/ownership isolation. | Supported script/lifecycle target; multicore needs a demonstrated multicore board/backend, multiple inferiors a justified real workflow. No general native process-feature expansion implied. |

F06's organization review is complete and F19's built-in themes are shipped;
their existing geometry/input/state-preservation and palette checks remain
regression coverage. F44 custom themes remains planned. For shared TUI/persistence
changes, automate geometry/input/parse and fallback tests, then manually inspect
directly/in tmux with color and small terminals. These changes need no special
probes, but their releases still need the
every-release hardware regression matrix. F17/F25 are late scope-review native
candidates; do not create new native suites for unapproved implementation.
F47 requires actual supported-workflow evidence and critical-defect resolution,
not unsupported hardware-dependent feature counts. Absent equipment is an
UNVERIFIED dependency for technical rescoping, not PASS or silent feature removal.

### F13 serial-console acceptance (planned)

No serial implementation or pass is implied by this checklist. Apply it to the
[F13 contract](roadmap.md#f13--uartserial-console-planned) at its implementation
gate, preserving F06/F22 ordering and the separate F18 logging scope.

1. **Automated endpoint tests:** use controlled PTY pairs to verify exact RX/TX
   bytes, none/LF/CR/CRLF sending and local echo. Test empty input, long and
   unterminated lines, split encodings, invalid bytes, NUL and terminal escape
   sequences. Navigation, GDB commands and serial sends must remain isolated;
   input focus changes must not send a draft accidentally.
2. **Bounded operation:** force partial writes, interrupted/would-block I/O,
   sustained RX floods and a peer that stops reading TX. Assert finite queues,
   retained history and per-pump work; cancellation, redraw and GDB operations
   remain responsive. Verify visible truncation/drop reporting and distinguish
   host-accepted bytes from firmware acknowledgement. A disconnected peer must
   not cause a retry spin, stale replay or descriptor leak.
3. **Configuration/lifecycle:** cover invalid paths/settings, permissions, busy
   ports, connection cancellation and cleanup. Use controlled transport failures
   for errors a PTY cannot reproduce. Verify supported settings are applied and
   restored where possible, failures remain visible, and reconnect revalidates
   identity without selecting another device or replaying queued commands.
4. **Physical RX and TX:** record board, firmware/build, UART pins/voltage or USB
   CDC interface, adapter/driver, device identity and all connection settings.
   Use sequence-numbered output plus a known echo/command-response fixture to
   compare actual received and sent data. Exercise every advertised framing and
   flow-control mode with suitable wiring; unsupported modes stay explicit.
5. **Physical coexistence/recovery:** capture output before and during ordinary
   debugging, including target running, halted and resumed; halt may stop the
   producer but must not disable host reception. Connect serial before a deliberate
   target reset and verify boot output/history, identifying any USB re-enumeration
   gap instead of claiming complete capture. Observe DTR/RTS/reset/boot effects
   on connect, disconnect and application exit. Unplug/replug during RX and TX,
   test changed device identity and retry deliberately. Verify no implicit reset,
   flash or commands are requested, and document any driver-induced transitions.
6. **Evidence and UI review:** test ordinary/compact navigation and Source
   fullscreen while serial traffic continues, plus
   direct/tmux terminal cleanup under traffic. Retain bounded output samples,
   settings, loss/recovery observations and logs. PTYs cannot prove electrical
   framing, flow-control wiring or reset-line behavior; physical results apply
   only to named configurations, not every MCU/probe or serial adapter.

### Opt-in Vim-like input

`make test-editor test-keybinds test-navigation` checks bounded Normal commands,
factory-off defaults, alias conflicts/preservation, preference migration and
mode-aware navigation. The existing keybind TUI suite additionally exercises the
toggle, Undo, unsaved confirmation, Save/reload, Normal-on-entry, Insert literal
text, cursor edits, focus changes and compact resize. Its native and isolated
real-tmux invocations in `test-ci` cover Console submit, Memory drafts, Save Log
fields and session cleanup. Existing default-off text-entry assertions remain.

1. With fresh preferences, open Config → Keybinds: Vim-like input is Off. Verify
   arrows work and ordinary fields immediately accept literal `hjkl` and Backspace.
2. Turn it On; Undo returns Off without saving. Turn it On, Back and Cancel the
   unsaved warning, then Save. Reopen the app: the option remains On.
3. Focus a configuration field: expect cyan edges and VIM NORMAL. Press i and
   type `alpha beta`; expect green edges and VIM INSERT. Escape, 0, w, x, i, X
   produces `alpha Xeta`. Tab to another field: expect Normal there.
4. In a real session, repeat in Console and Memory. Mode changes alone must not
   send/read. Enter/Send deliberately submits a Console draft. Escape from Insert
   preserves it and enters Normal; another Escape leaves editing. Repeat in tmux
   and monochrome, resize, and verify footer/focus remain consistent.
5. Restore Defaults with confirmation; it remains a draft until Save. Confirm
   the option becomes Off and profiles never carry personal input settings.

### Exact colors through tmux

`make test-terminal-description test-tmux-colors` checks advertised capability
selection and actual RGB escape sequences through an isolated real tmux server.
The tmux check uses `tmux-256color` plus `*:Tc`, compares exact Macchiato workspace,
panel, raised-surface, text and accent RGB values with standalone Alacritty output,
and switches to Rose Pine Dawn to check both channels of a light palette.
It also exercises the 256-color path with COLORTERM removed only in the fixture's
app process, and NO_COLOR. This explicit removal matters because current tmux
sets COLORTERM itself. The new checks are included in `test` and `test-tmux`, so
`test-ci` covers them along with existing input, mouse, resize and cleanup tests.

Manual review: open Config → Themes → Preview both outside and inside your RGB
configured tmux session. Macchiato's panel should retain its blue-gray color in
both; also compare a light palette's background and text. Keep the same terminal
font/settings. Check NO_COLOR and existing mouse/function-key controls. These
checks do not establish RGB forwarding through an unconfigured outer terminal.

### Footer and button visual follow-up

1. Open Config → Keybinds in a short terminal. Wheel through the rows, page by
   clicking the scrollbar track and drag its thumb to both ends. Cell outlines
   must remain clean, including the selected cell, with no extra underline strokes.
2. At a wide size, status and help share the last terminal row with left/right
   alignment. At narrow sizes they occupy the last two rows without overlapping.
3. Inspect launcher Config/Quit, native session Review/Save profile/Profile/Delete,
   and Memory Refresh/Options. Labels must fit with centered padding and separate
   hit regions. Resize the session form to 80×20; profile actions must not overlap.
   Repeat the scrolling and button inspection in tmux and monochrome.

4. Open each session setup: native Linux, Embedded target and GDB server.
   Read the entire explanatory note through its final sentence. At ordinary
   heights, one blank row separates that note from Review/Back and another
   separates the primary row from profile actions. At 80×20, notes still wrap
   completely while field scrolling and all actions remain reachable.

5. Open Config → Profiles. At 78 columns or wider, New native, New OpenOCD,
   New remote and Reload file share the bottom row with visible gaps between
   button backgrounds; Back stays aligned right. Below 78 columns the four left
   actions wrap into two rows without overlapping Back. Activate Reload file
   and each New action; check that they remain separate hit targets.

6. In Native and Embedded setup, check one empty row between the first selector
   and its first text field. In Embedded setup, Browse boards (or adapter/target)
   should have one empty row above and below, centered between the last field and
   the explanatory note. At compact heights the gaps collapse; Tab, Enter and
   text editing must still target the visible fields correctly.

7. In Embedded setup, confirm one empty row between OpenOCD binary and Start
   OpenOCD, matching the initial selector's separation. Keep exactly one empty
   row between Start OpenOCD and Browse boards, as before. Repeat with the
   adapter/target setup; compact rendering should keep all actions reachable.

8. In a live Console pane at least nine rows high, confirm one blank row between
   Command/Send and Save Log. Enter/send commands, retain a draft across resize,
   drag the horizontal scrollbar and open Save Log; the gap must stay empty and
   controls/caret must follow their displayed positions. Small panes collapse
   the gap. Repeat through tmux.

## OpenOCD MMIO protocol gate (Task 1.3)

The opt-in text-only probe uses The Bugger's actual GDB/MI controller:

```sh
make BUILD_DIR=build/mmio-protocol build/mmio-protocol/test-monitor-hardware
build/mmio-protocol/test-monitor-hardware arm-none-eabi-gdb 127.0.0.1:3333
```

Start the reviewed OpenOCD setup separately before running it. Connecting may
halt firmware; disconnect disposition depends on server configuration. The probe
formats constants, checks target association, injects framing errors and an
expected Tcl error, and delays one response to exercise exact late-token
reconciliation. It sends no peripheral read, write, flash, reset or resume.
It is never executed by `test-ci`. Success proves transport behavior on that
setup, not supported hardware access widths.

The captured `tests/fixtures/mi/openocd-monitor.mi` and `openocd-widths.mi` are
actual observations, replayed by `test-monitor`. Replay validates parser behavior;
it does not repeat physical validation. The width capture came from three
separately authorized GPIOA_ODR reads at 0x40020014, count one, widths 8/16/32,
on STM32F446 with ST-LINK V2J48M35 and the recorded OpenOCD configuration.
RM0390 sections 7.4/7.4.6 were reviewed before those reads. Debug logs show
explicit adapter widths 1/2/4 bytes and count one, without frontend fallback.
This is neither an independent bus trace nor proof of exactly-once physical
access. Other firmware/driver paths need their own validation; do not infer
access widths from displayed grouping or a successful generic byte read.

Product-level validation must additionally exercise user-confirmed target,
server-configuration, firmware and width bindings; expiration and revocation;
zero reads during navigation/management; one explicit frontend read; malformed,
failed, timed-out and late responses without automatic retry; and independent
Memory views. These remain separate from the transport gate and parser replay.

The opt-in production-transport width probe is separate from the text-only gate:

```sh
make BUILD_DIR=build/mmio-physical build/mmio-physical/test-mmio-hardware
build/mmio-physical/test-mmio-hardware arm-none-eabi-gdb 127.0.0.1:3333 --stm32f446-gpioa-odr
```

Run only with explicit hardware authorization and the documented STM32F446,
ST-LINK V2J48M35, OpenOCD 0.12.0-01004-g9ea7f3d64-dirty setup using
`openocd -d3 -f board/st_nucleo_f4.cfg`. It sends exactly three frontend
GPIOA_ODR operations at 0x40020014, count one, widths 8/16/32, through the actual
production adapter. No write/flash/reset/resume or retry command is issued.
GDB/OpenOCD connection itself can halt firmware and perform core/debug/flash
metadata or PC accesses; three frontend operations does not mean three total
physical accesses. Preserve client frames and OpenOCD adapter logs. This probe
is never executed by `test-ci`, and does not establish interactive consent/UI
acceptance or support for another target, firmware or server configuration.

Interactive MMIO review on that setup:

1. Stop the remote target. Open Memory Options → Temporary ranges, add a range,
   and set inclusive begin/exclusive end, MMIO policy, supported width and risks.
   Each edit must revoke consent; managing the definition must not access MMIO.
2. Review Setup. Verify the exact target, device, firmware, server configuration,
   endpoint and widths. Confirmation must be labeled a user assertion and cause
   no read. A stale review after a configuration change must fail.
3. Authorize this view's range, then Browse declared MMIO units. Navigation,
   selection, scrolling, resize, focus and cached inspection must cause no reads.
   Alignment must not imply a verified hardware-register identity.
4. Select a known approved unit and choose Read unit. Verify one frontend
   operation at its declared width/count/address. Refresh selected sample is a
   separate explicit hardware operation; there is no whole-window refresh.
5. Submit a Console command. Before transmission, setup confirmation and MMIO
   range consent must both expire; definitions remain. Reconfirming setup alone
   must not restore consent, and granting consent cannot bypass missing setup.
   Rejected Console submissions must preserve both permissions.
6. Verify ordinary stepping preserves setup confirmation but expires range
   consent. Repeat with a second Memory view to prove consent isolation.
7. Exercise timeout, malformed/late responses and close during a request using
   the authored integration fixtures. Uncertainty must remain visible in Console,
   block further MMIO and cause no automatic retry. Reconnection or an exact late
   completion is required as documented; do not inject arbitrary faults on hardware.

## ELF mapping trust and bounded reconstruction

`make test` includes image-model revision/identity checks, authored Code-model
reconstruction checks and `test-image-tui`. The latter creates a local ELF32 ARM
big-endian metadata fixture with a path containing spaces, then connects to an
authored MI peer. It verifies the remote review, 18x48 pagination, user-confirmed
label and Console invalidation. It is not a physical ARM validation.

1. Connect a stopped remote session with its configured ELF. In Disassembly
   Actions, choose Review ELF/load address mapping. Inspect the path, additive
   bias and all allocated-section ranges before confirming. Expect
   USER-CONFIRMED, no debugger request, no movement of PC or selected frame and
   no Memory authorization. At 18x48, page to the final confirmation.
2. Reopen the review; the current trust must be visible. A new confirmed bias
   supersedes the previous declaration for that ELF. Rejected/expired reviews
   cannot restore trust. Replacing the local ELF or accepting a Console command
   makes old declarations unusable for fresh decoding; old listings remain.
3. Use ordinary and optimized/stripped native fixtures. Native mapping evidence
   must match the backing device/inode and executable load segments. A native
   mapping label must not imply that every live code byte has been compared.
4. Browse more than sixteen windows in both directions. Retained windows need
   no request. Under actual cache eviction, a retained fresh boundary may support
   backward reconstruction; absent/stale boundaries must not cause guessed
   decoding. The authored model exercises forty forward expansions and verifies
   that the early full listing was evicted before reconstructing its boundary.
5. Exhaust the 128-decoded-row reconstruction budget and inject a changed code
   epoch while a request is in flight. Expect all previous instructions,
   generation, epoch, next address and gap provenance to remain intact, with no
   automatic replacement request. Close/reuse a split: old rows, annotations,
   anchor history and old request identity must not transfer to the new view.

The shared 4 MiB allocation check includes cached listings, source annotations,
anchor payloads and entry headers. Fixed active views and bounded temporary
reconstruction buffers are separate from that retained-history pool. Actual
terminal appearance, hardware-image correspondence and maintainer acceptance remain
separate checks.

### Inspection UI correction coverage

The Console PTY suite exercises minimize/reopen at widths 48/80/123/124/160 and
224/240/280/320, directly and through isolated tmux, including a fragmented SGR
report and malformed-coordinate rejection. The context suites check same-frame
and same-thread selection without invalidating freshness or argument snapshots.
Stack UI checks cover separated no-call action/navigation rows and centered
complete reviews; profile UI checks assert the one-row workspace top margin.
These cases are included in `test-ci`; coverage describes assertions, not results.

Frame-switch PTY coverage repeats different-frame and same-frame clicks directly
and through isolated tmux. `TB_CONTEXT_DELAY=1` routes actual GDB replies through
a test-owned relay with delayed frame/register metadata. Assertions preserve
Source cells and old frame labels while waiting, then require coherent replacement
and removal of existing-footer feedback. `TB_CONTEXT_TIMEOUT=1` additionally
checks a metadata timeout and rejected late reply. These modes run through
`test-native` and `test-context-tmux`, both included in `test-ci`. The relay does
not synthesize GDB results.

## F03–F04 editing and connection navigation

The normal fortified `test-ci` baseline includes conversion/storage/dispatch
checks in `test-variables` and `test-memory`, real GDB write/read-back in
`test-variables-native` and `test-memory-native`, and direct/tmux review, cancel,
Apply, resize and explicit verification. `test-edit-tmux` runs the two inspection
terminal tests in isolated tmux servers. `test-openocd-tui` exercises a catalog
larger than its viewport, keyboard/wheel navigation, scrollbar track paging
and dragging, minimum size and keyboard Filter/Back access. `test-script-tmux`
repeats this through an isolated tmux server. Both menus are checked for equal
height and centering across terminal sizes, including resize back to a large
window. Scrollbars disappear when the filtered results fit. Wheel, track/drag and
Page Up/Down move the viewport without selecting a different item; Enter still
activates the original selection, revealing it when necessary.

For manual host review, use a freshly built binary and its matching fixtures:

1. Launch the Variables fixture (`build/<directory>/variables-fixture`), enter
   `start` in Console, open Watches and add `variables_global`. Read it explicitly.
   Review an edit to `42`, Cancel, and Read again: the value remains `17`.
2. Repeat and Apply. The old snapshot becomes stale. Read explicitly: the value
   is `42`. Restore `17` through another reviewed edit and explicit Read. Repeat
   with Vim enabled and resize while the draft/review is open.
3. Launch the Memory fixture (`build/<directory>/memory-fixture`) and enter
   `start`. Read `&memory_buffer`, authorize the current ordinary range and open
   Edit selected row. Review the exact address/extent and edit its hexadecimal
   bytes. Cancel preserves bytes; Apply requires explicit Refresh afterward.
   Keep the original hex string, reauthorize the ordinary range, and restore it
   through a second reviewed edit.
4. In each connection form, put focus on the last field/toggle. Down reaches
   Review (native/remote) or Browse boards (OpenOCD). Up returns to the previous
   visual row. Check Tab, literal `q` in fields, and Back outside fields.
5. Open installed OpenOCD scripts. Scroll beyond one screen, resize to 80×20,
   use Filter through Tab/Enter, and return through Back. Check track paging
   and thumb dragging: track and thumb form distinct continuous strips, without
   character gaps. Then filter to one result: the scrollbar disappears.
   Compare the card height with Config → Keybinds at the same terminal size;
   both remain centered when resized or maximized. Repeat through tmux.
   No script executes.

The owner reports F03/F04 accepted and validated across the supported
architectures; see the [validation record](validation.md#f04-owner-acceptance).
Do not substitute host or synthetic results for future physical regression evidence. Use only disposable fixture RAM whose complete
writable region and target capabilities are supplied by the adapter/session.
Read-range consent does not create that evidence. A remote TUI session lacking
writable-region metadata must refuse edits; the current connection forms do not
let a user invent such metadata. The fixed STM32F446RE review below supplies
user-confirmed eligibility; each release still requires its physical regression. Existing
embedded inspection, MMIO read and release regression procedures remain applicable.


## STM32F446RE ordinary-RAM evidence

`test-m15-model` exercises authored session confirmation, stale/tampered tokens,
same-endpoint cross-session rejection, reconnect/reset/Console revocation and
quarantine preservation. Memory/Variables model tests cover atomic rejection,
identical-bounds replacement and revocation before dispatch; the Variables peer
counts assignments to establish that rejected operations send no write.
`test-mmio-tui` includes the separate ordinary-RAM review, cancellation, 80×20
pagination, resize and explicit revocation. `test-ram-tmux` repeats that review
through isolated tmux. These checks are included in `test-ci`.

`make BUILD_DIR=build/<directory> test-m17-fixture` builds the default and LED
STM32 ELF fixtures and inspects them offline; it never flashes or connects.
The symbol check includes `fixture_edit_scalar` and its SRAM extent.

For a separately authorized physical acceptance session:

1. Record board/probe, GDB/server versions, firmware/ELF SHA-256 and current
   connection. Use the matching STM32 fixture with `fixture_edit_scalar`; prepare
   and flash it externally only when replacing firmware is authorized.
2. Break at `fixture_checkpoint` and halt. Record the original 64 buffer bytes
   and scalar. Inspect the device/setup independently, then use **Setup → Review
   STM32F446RE RAM evidence**. Check the complete description and user-confirmed
   provenance before confirming. No access occurs in that review.
3. Explicitly read a 16-byte interior slice, for example `&fixture_buffer[16]`.
   Add/authorize exactly that ordinary range. Review a chosen hex edit and Cancel:
   an explicit Refresh must show unchanged bytes. Repeat with Apply, explicitly
   Refresh, and compare the surrounding bytes inside the buffer. Restore the
   original bytes through a new authorized review and verify deliberately.
4. Explicitly Read `fixture_edit_scalar` in Watches. Review/Cancel and then
   Review/Apply a supported integer. Read to verify and restore its recorded
   original value through another reviewed assignment.
5. Check that boundary-crossing, Flash/MMIO/unknown destinations remain ineligible.
   These refusal checks must send no write; do not attempt speculative target
   reads merely to prepare an unsafe destination. Use authored peers for forced
   timeouts/lost replies; do not induce physical transport faults casually.
6. Revoke evidence, issue a deliberate Console command, reset only when authorized,
   and reconnect. Old confirmation tokens, range grants and drafts must not be
   reused. No write permission follows merely from a successful read or a GDB
   RAM label. Retain logs and distinguish request extent from actual bus width.

Historical pending F03/F04 checks are superseded by the recorded owner acceptance;
new release checks must retain their own actual results.

## CPU-register editing (F05)

Focused host commands (also included in `test-ci`):

```sh
TERM=xterm-256color make BUILD_DIR=build/f05-check CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-register-edit test-register-edit-native test-register-edit-tui test-register-edit-tmux
```

`test-register-edit` uses authored MI to check sparse IDs, exact one-ID/one-value
commands, invalid/oversized hex, unsupported or malformed capability metadata,
permission/editability revocation before dispatch, caller-frame/stale drafts,
cancel, rejected creation/ownership, cleanup failure, ignored stores, backend
errors, running/stale completion,
explicit verification and shared quarantine. A late acknowledgment cannot clear
a timed-out write. No physical hardware is involved.

`test-register-edit-native` changes and restores `rax` in the stopped native
fixture, verifies both values explicitly and checks that PC is unchanged. The PTY
checks exercise mouse selection, literal input/Backspace/Enter, Review/Cancel,
leaving a draft through close-session confirmation, 80×20 pagination/resize, Apply,
explicit Verify, restoration, Vim and isolated tmux/terminal cleanup.

### Physical write/verify/restore

The same native runner accepts an explicit existing server, compatible GDB,
discovered register name and architecture check. It performs real writes; use it
only on an authorized disposable stopped target. No firmware replacement, ELF,
Flash programming, reset, peripheral access or guessed numeric register ID is
needed for this CPU-register check. Stop any competing debugger first. On a
multi-core target it edits only the discovered selected thread's frame zero.

1. Activate the matching tool environment and start the appropriate server in a
   separate terminal. For the existing USB/JTAG ESP setups, from the repository
   root, use **one** of:

   ```sh
   # Espressif OpenOCD and its matching scripts, ESP32-S3 native USB/JTAG:
   openocd -f tests/fixtures/embedded/openocd/esp32s3.cfg
   # Espressif OpenOCD and its matching scripts, ESP32-C6 native USB/JTAG:
   openocd -f tests/fixtures/embedded/openocd/esp32c6.cfg
   # System OpenOCD and its matching scripts, NUCLEO-F446RE/ST-LINK:
   openocd -f board/st_nucleo_f4.cfg
   ```

   Do not mix system OpenOCD with an ESP-IDF `OPENOCD_SCRIPTS` root. Use the
   matching distribution. Existing server ownership remains external to the
   runner. No new firmware fixture is required; retain firmware identity in the
   evidence when available. The [embedded fixture instructions](../tests/fixtures/embedded/README.md)
   describe connector/tool setup and separately authorized flashing if needed.
2. Build the runner without running its host checks:

   ```sh
   make build/test-register-edit-native
   ```

   Record board/probe, firmware identity, GDB/OpenOCD versions and endpoint. Run
   the matching command from the repository root (one connected setup at a time):

   ```sh
   TB_REGISTER_EDIT_LOG="$PWD/build/f05-s3.log" \
     ./build/test-register-edit-native --board \
     xtensa-esp32s3-elf-gdb 127.0.0.1:3333 a4 xtensa

   TB_REGISTER_EDIT_LOG="$PWD/build/f05-c6.log" \
     ./build/test-register-edit-native --board \
     riscv32-esp-elf-gdb 127.0.0.1:3333 t0 riscv

   TB_REGISTER_EDIT_LOG="$PWD/build/f05-stm32.log" \
     ./build/test-register-edit-native --board \
     arm-none-eabi-gdb 127.0.0.1:3333 r4 arm
   ```

   Names are looked up in the actual catalog; missing names or unsupported
   evidence must refuse the edit. The runner captures and prints original bits,
   exercises Review/Cancel and invalid input, changes the lowest bit, explicitly
   verifies the new bits, then deliberately restores and verifies the original.
   Expect two `VERIFIED` lines, `RESTORED`, unchanged PC, final `PASS` and exit 0.
   There is no automatic rollback after a failure. If interrupted or failed,
   retain the printed original value and logs; inspect the target before any
   further mutation. The runner does not issue Continue/reset, and server-specific
   disconnect behavior determines the target's final execution disposition.
3. Review the same flow in `./build/the-bugger`: connect to that server using its
   compatible GDB, select a stopped hardware thread and frame 0, then select the
   same general-purpose register. Record the old bits. **Edit → Review → Cancel**
   followed by explicit Refresh must preserve them. Repeat **Review → Apply →
   Verify**, compare the observed bits, then deliberately restore/Verify the
   original. Resize during review and ensure all pages precede Apply. A fresh
   value and width must be shown; no cached caller-frame write is allowed.
4. Use authored host checks for forced timeouts, unsupported metadata and ignored
   writes; do not induce transport faults or mutate PC/SP/status to manufacture
   a failure on physical hardware. Retain actual results per architecture.

The current F05 record includes native/STM32 results and maintainer-reported
ESP32-S3/Xtensa and ESP32-C6/RISC-V validation. New native/STM32 results do not
substitute for either ESP architecture in later regressions. Existing general
embedded/release regression remains separate from this focused procedure.

## Menu and host-path regression checks

`test-themes` covers family/variant lists, cancellation, direct arrow cycling,
preview and persistence. `test-keybinds` and `test-script-tmux` cover scrolling
without changing the activation target; the two-column binding table also retains
its column. Resize checks use 80×20, with warning coverage below either limit.

`test-m13-model`, `test-m13-native`, `test-m16-model` and native session tests cover
home shorthand, literal special text, source-path restoration and log creation.
The native source test changes GDB's working directory independently of the
frontend to check `.`, relative entries, `$cwd` and `$cdir`. Source restoration
also checks that changing HOME after queuing does not change effective paths.
Save Log retains its refusal to overwrite existing files or follow an existing
symlink as a new destination.


## Contextual menus and dialogs

```sh
make test-popups
make test-popups-tmux
```

Both targets are included in `test-ci` and use the native `code-fixture`. They
check Actions anchored above its footer, modal input over the existing panes,
focus restoration, consumed outside clicks, immediate toggles, backend stop
updates while a menu is open, minimized-dock selectors and terminal resizing.
The tmux target starts an isolated server; it does not change personal settings.
Continue/Pause are also exercised while Actions stays open.
Renderer checks cover common dropdown bounds and lower-half horizontal bars,
including a non-UTF-8 full-cell fallback. Existing inspector suites retain their
read/write, explicit verification and uncertainty assertions.

For visual review, open Source/Disassembly Actions, Locals/Watches Actions,
Memory/Stack Options, Breakpoints management and each pane's `...` selector.
Expect the same border, padding and adaptive placement as Theme/Variant. Use
Up/Down, Home/End, Page Up/Down, wheel, track clicks and thumb dragging; long
lists stay bounded and Back remains reachable. Click outside a dropdown: it
closes without activating the underlying control. Open an input or safety review:
it replaces the dropdown with a centered dialog, and outside clicks leave it
open. Cancel and Escape preserve the original pane and selection.

Repeat at 80×20, with a minimized lower pane and after resizing an open menu.
Underlying panes must not expand or move to make room. In a color UTF-8 terminal,
horizontal bars should appear thinner than their full-cell vertical counterparts;
confirm the appearance directly and through tmux with the actual font. Board,
target and adapter browsing retain their previous interaction flows.


## Scrolling, mixed source and text colors

1. Start the native `code-fixture`, expand Locals and leave Disassembly visible.
   Enable Mixed at the pane footer. Expect source text between instructions,
   without paths or line numbers. Toggle off/on: cached mappings should change
   presentation while preserving the listing.
2. Wheel upward through earlier functions, then downward through the stopped
   function. Retained rows must extend continuously rather than alternate between
   small cached windows. Source mappings must survive a prefix with no line info.
   Continue to the last known code range: ordinary scrolling must stop before
   decoding trailing padding. Explicit Go to/page/raw inspection remains separate.
3. Pan Source and Disassembly horizontally, including stopping partway through
   an address, keyword, number or comment. Compare each visible fragment's color
   with its unscrolled form; selected execution rows must retain their highlight.
   Check that a shorter header notice leaves no trailing characters.
4. Repeat horizontal panning in Registers, Memory, Stack, Locals/Watches, Call
   Stack, Threads, Breakpoints and Console. Preserve existing state colors,
   selected-row styling and Memory's address/ASCII distinction. Plain rows remain
   plain; scrolling must not assign them unrelated colors.
5. Check each overflowing pane's horizontal bar: one blank row separates it from
   the buttons, track/drag hit regions follow the drawn bar, and the blank row is
   not a scrollbar target. Repeat in short panes and after terminal resizing.
6. Repeat through tmux. Font appearance remains a visual check, distinct from
   the renderer's cell/color comparisons and native integration tests.


## Scrollbar insets and Mixed annotation alignment

1. Stop the native `code-fixture` and enable Mixed. Its source annotations should
   begin at one shared left edge, including declarations, braces and comments.
   Compare with Source: indentation there must remain intact. Pan horizontally
   and toggle Mixed off/on; only the annotation presentation should change.
2. Compare horizontal bars in Source, Disassembly, Registers and expanded lower
   inspectors. Their tracks use the pane bounds rather than each row's formatting:
   left and right insets match even though Source keeps a fixed line-number gutter.
   Both ends, track paging and thumb dragging must reach the same content limits.
3. Compare vertical bars in live panes, demo/preview panes, Theme/Variant,
   Keybinds, installed-script browsing and contextual menus. Tracks retain the
   shared side inset, never share a body mouse target, and fill their allocated
   vertical region. In contextual menus the track continues beside the pinned
   Back/section-switch row, ending just inside the bottom border.
4. Resize while dragging or with a menu open, including minimum-sized panes.
   Positions remain bounded; a zero-row body must not draw through controls.
   Repeat through tmux and in monochrome. Thumb length represents the visible
   content fraction even when the track has a different number of cells.

Renderer checks cover unequal track/viewport lengths and both endpoints.
Native popup checks assert equal horizontal insets, full-height popup tracks,
source gutters, color preservation and direct/tmux input. Code-view checks retain
an explicit left-aligned Mixed annotation assertion; source data is not rewritten.


## Paste isolation

1. In a text field, paste more than 255 characters, including tabs, newlines and
   shortcut characters. Only that field changes; overflow produces a truncation
   notice. No focus movement, submission, session action or exit should occur.
2. Paste a short multiline value. Line breaks and tabs become spaces. Backspace
   and Tab typed afterward retain ordinary editing and navigation behavior.
3. Repeat in a floating input dialog, inline Memory/Command field and Vim Normal
   and Insert modes. Pasting in a menu or button does nothing. Command drafts must
   wait for explicit Enter/Send. Resize during a paste and verify normal input
   resumes after completion. Repeat through tmux.

The Keybinds TUI regression checks cover overflow, saved field values, control
isolation, modal fields, Vim Normal mode, resize, fragmented paste delimiters and
terminal-mode cleanup directly and through isolated tmux.


## Disassembly classification and recovery

1. Start the native Code fixture and stop at `main`. Scroll to both ends using
   the wheel and keyboard. Ordinary expansion must stay within known code,
   preserve the stopped PC, and label skipped address gaps. Repeat with Mixed on.
2. Initial display and explicit **>** paging into an unclassified range must not
   produce an unknown-code or boundary banner. `ELF:?` may remain in the footer.
   Scroll to the end and attempt to continue: only that unsuccessful expansion
   produces an End notice. One reverse scroll clears it immediately.
3. Repeat at the beginning: an unsuccessful upward expansion produces a Start
   notice; scrolling downward clears it. Return to Stop and scroll repeatedly.
   Cached unknown inspection rows must not bypass ordinary-scroll bounds. Resize
   with a notice visible: it clears without another stop or session restart.
   Check Mixed mode, explicit inspection and remote sessions without verified
   ELF mapping metadata as well as native mappings.
4. Explicit paging and **Decode bytes** must still permit deliberate inspection.
   Disable raw decoding before checking ordinary bounds. No browsing operation
   may change target execution, the stopped PC or frame selection.

Model regressions check that an unindexed listing cannot queue another ordinary
unknown-range read. Real-GDB regressions cover explicit unknown paging, a gap over
1 KiB, dropped listing/anchor caches, reverse reconstruction, visible-slice
classification, cached re-entry prevention and retained raw inspection. The Code
TUI check repeats warning recovery, ordinary edge scrolling and terminal resize.


## Floating session reviews

For Linux launch/attach, managed or external OpenOCD, and an existing GDB server:

1. Enter a valid draft and activate Review session. Expect a centered bordered
   dialog over the retained configuration, with the appropriate Start/Connect
   action and Back. Configuration field labels must remain visibly exposed beside
   the dialog; a retained page header alone does not establish this. Opening it
   must not launch or connect tools.
2. Use Back and Escape; both restore editing and focus to Review session. Values
   and the configuration field viewport remain intact. Press Enter to reopen.
3. Resize through 80×20 and larger sizes. Read every field or OpenOCD argv page;
   Start/Connect and Back remain reachable. OpenOCD argument paging has a blank
   row separating it from the acceptance controls; unavailable directions are
   hidden. Click outside: it must not activate
   the underlying form. Accept only when ready to start the reviewed session.

The native popup test checks floating placement, retained parent header and exposed configuration labels, Escape
and Enter restoration directly and through tmux. OpenOCD and real remote tests
assert the same review containment and explicit acceptance controls.


## Planned Native Symbol Engine verification

The [Symbol Engine acceptance matrix](native-symbol-engine.md#acceptance-matrix)
and [implementation gates](native-symbol-engine.md#implementation-gates-and-dependencies)
define verification for the complete subsystem. The original planning delivery
introduced no suites or commands. SE01 adds primitive checks; SE02 adds
transport, scheduler, process and helper checks below. SE03–SE04 add the
implemented acquisition and ELF checks; DWARF and consumer tests remain future work. Existing
commands remain in the [suite catalog](../tests/README.md).

D04 will extend the existing `test-mi`/allocation and `test-controller` harnesses.
Consumer gates will extend code, variables, memory, breakpoint, profile/setup
and TUI harnesses, including their native/tmux checks where relevant. Independent
decoder, helper, acquisition, schema/resource and fault-injection coverage must
be implemented in their own gates. Test success for existing models does not
establish these future contracts.

Required observations include physical identity/provenance, complete reachability,
atomic publication, reconstruction, ownership/cleanup, resource peaks, scheduling,
FD framing/close-on-exec, stale generations, no-unsolicited-access MI traces,
Console retirement and inert persistence. The linked matrix owns those details
and the reproducible manual F07 acceptance sequence.

For separately authorized implementation/test/build gates, run focused checks,
then the complete baseline in an unused directory:

```sh
TERM=xterm-256color make \
  BUILD_DIR=build/<fresh-gate-directory> \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

Replace the directory placeholder before execution. Record exact tree,
environment, command and full log. Local success is not hosted Ubuntu success.
The documentation-only planning delivery uses link, command and consistency
checks. Actual production sizing and supported remote/physical profiles remain
future evidence; research timing and MI/RSP envelopes prove no bus transaction
width/count or MMIO safety. The every-release native/physical matrix remains
required independently of subsystem acceptance.


## Symbol Engine primitives (SE01)

```sh
make BUILD_DIR=build/se01-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-primitives test-sha256
```

Both targets are included in `test`, and therefore `test-ci`. The standalone
binaries link only their C primitives and libc, without GDB, libelf, curses or
IPC. Reader checks cover integer widths/byte orders, signed boundaries, each
truncated LEB128 prefix, representable nonminimal encodings, overflow, scan
allowances, subreader limits and unchanged failure outputs. Identity checks
separate record kinds, contents, sections, units and record offsets; invalid
shapes cannot compare equal.

SHA-256 checks include the empty message, `abc`, the standard 56-byte message,
a million `a` bytes, and binary padding/block boundaries. Each short/binary vector
runs with chunk sizes 1–129. Boundary expectations were generated independently
with Python `hashlib.sha256(bytes(range(256))[:length]).hexdigest()`; Python is
not a test or runtime dependency. Algorithm reference:
[NIST FIPS 180-4](https://doi.org/10.6028/NIST.FIPS.180-4);
published example digests: [NIST NSRL test data](https://www.nist.gov/itl/ai/ai-standards-and-guidelines-group/nsrl-test-data).
Passing these vectors is not cryptographic module certification.

Failure checks inject invalid input and the maximum length counter without
allocating that input, reject mismatched final lengths and verify that poisoned,
uninitialized or finalized streams cannot publish a digest. These components
have no allocation sites to fail. They validate neither artifact coherence nor
metadata semantics, admission identity, runtime correspondence or target access.
Fresh fortified host regression remains required for their integration.


## Symbol Engine transport and scheduling (SE02, partial)

```sh
make BUILD_DIR=build/se02-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-wire test-symbol-schedule
```

Both targets are included in `test` and therefore `test-ci`. These standalone
component checks require no debugger or helper process. They do not qualify
startup, blocked-syscall deadlines, cancellation escalation, safe signalling,
reaping or frontend responsiveness; those require subsequent process integration.

The wire suite fragments transfers down to one byte, checks adjacent
descriptor-bearing frames, retains completed messages until consumption and
verifies descriptor ownership/close-on-exec. Rejected cases include malformed
headers/trailers, oversized payloads, descriptors on the wrong receive boundary,
missing/extra descriptors, ancillary truncation, writable files, `O_PATH`, pipes
and nonregular files. Descriptor counts before/after rejection check cleanup.
Every partial EOF prefix, interrupted calls, allocation failure and local/shared
budget exhaustion are exercised. Shared accounts include frame
ownership and roll back failed allocations without changing accepted frames.

The scheduler suite checks independent shared interests, exact cancellation
identity, stale attachment rejection, nonreused request IDs, completion
backpressure, once-only destruction, job/interest saturation and control at full
capacity. Sustained arriving interactive work and retained completions must not
starve construction. Invalid/regressing progress fails the affected operation.
Shared allocation tests cover exact ceilings and release; budget arithmetic
checks the `SIZE_MAX` boundary and rejected underflow.

The wire harness uses GNU linker wrappers for deterministic allocation/transfer
faults. A caller still validates operation schemas, context generations and
metadata before publication; frame acceptance grants no runtime authority.


## Supervised Symbol Engine helper (SE02)

```sh
make BUILD_DIR=build/se02-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-process test-symbol-helper test-symbol-helper-native
```

`test-symbol-process` and `test-symbol-helper` are included in `test`;
`test-symbol-helper-native` is included in `test-native`. All therefore run under
`test-ci`. The helper suite builds the application and exercises its actual
private worker entry, as well as controlled fault peers. The native isolation
suite starts real GDB without loading an inferior or accessing hardware.

Process checks cover isolated inherited descriptors, close-on-exec, closed
standard descriptors, asynchronous exec failure, supervision while exec is
blocked, cooperative shutdown, TERM/KILL and verified reap before restart.
Injected pidfd/isolation failures and interrupted/external reaping exercise the
unavailable-owner boundary. Reap-generation checks distinguish cooperative
shutdown and explicit restart from lost ownership: a controlled SIGCHLD disposition
change causes automatic child reaping and must leave confirmed-reap evidence
unchanged, with restart unavailable. The initial supported helper profile requires Linux
pidfd and `close_range`; no fallback signals a numeric PID after losing ownership.

Helper checks cover independent/shared interests, replacement of a creator's
query, dispatch order differing from admission order, saturation, deferred
publication and allocation rollback. Small control frames are tested with no
remaining allocation capacity. Cleanup notifications retain job capacity until
accepted, follow result delivery, and cannot be replaced by premature or wrongly
identified acknowledgements. Missing acknowledgements preserve the completed
result and require confirmed reap before worker-ownership release. Nested account tests enforce both subsidiary
and aggregate ceilings before mutation. Backpressure in one consumer must not
prevent another completed consumer from receiving its result.

Controlled monotonic clocks and fault peers exercise startup, queue, ready/heavy
absolute deadlines, repeated heartbeat counters, buffered old progress, future
work timestamps, cancellation escalation, failed/stale identities, helper death,
retained completed payloads and explicit restart. The clock fixture is a private
harness file opened after isolated exec, not part of the production protocol.
A process handshake proves that the parent owns and can terminate a child before
exec completes. Native isolation then verifies that helper failure leaves the
same actual GDB process alive and able to answer structured MI.

These checks qualify the execution foundation under the recorded host
configuration. They do not measure actual artifact acquisition, decoder/index
latency, production schema ownership, physical access or live-action consumers.
The current worker supports bounded storage operations; unknown IDs remain
Unsupported. Startup settings and their supported ranges are in the
[authoritative resource policy](native-symbol-engine.md#available-startup-configuration).
A kernel operation that cannot yet be reaped prevents replacement; tests do not
establish a universal filesystem or kernel scheduling guarantee.


## Artifact admission ledger (SE03, partial)

```sh
make BUILD_DIR=build/se03-ledger-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-admission
```

Included in `test` and `test-ci`. These deterministic accounting checks perform
no filesystem acquisition, debugger requests or target access. They cover
per-file/aggregate exact and one-over boundaries, concurrent reservations,
independent charges for shared contexts, cache reactivation, pinned backing,
rejected cross-ledger/size-mismatched sharing and delayed cleanup. Reservations
and evicted backing remain charged until explicit cleanup confirmation.

Allocation fault injection covers both ticket allocations and ledger creation;
failed ancestor-budget reservations roll back without mutation. Commit and
cleanup are tested with allocation disabled. Zero-byte tickets still consume
bounded metadata ownership and prevent premature destruction. Arithmetic covers
the full `UINT64_MAX` logical boundary without allocating corresponding storage.
Unsized ownership cannot commit until the exact offer is assigned, including
zero. Assignment allocates nothing; quota failure leaves the placeholder unchanged
and never permits file growth. These checks qualify ledger transitions, not source coherence, byte equality,
physical cleanup or acquisition behavior; those require the remaining SE03 work.


## Artifact byte acquisition (SE03, partial)

```sh
make BUILD_DIR=build/se03-acquire-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-acquire test-symbol-reflink
```

Included in `test` and `test-ci`. Controlled local filesystem fixtures exercise
empty/binary files, short and interrupted transfers, exact grant boundaries,
source growth/truncation, path replacement, allocation/storage/read failures and
cancellation at every stage. Per-step instrumentation bounds file data inspected;
source growth cannot grow staging beyond its reservation. During frozen-byte
hashing, descriptor inspection verifies that the supported staging writer has
closed. Returned descriptors are read-only, close-on-exec, linked in owned storage and protected;
subsequent source writes leave retained bytes unchanged.

Allocation accounts and descriptor counts return to baseline on failure and
cancellation. Close-error injection includes descriptor-number reuse to detect
unsafe retries. Unsupported storage filesystems fail explicitly. Hash-read
failure leaves result storage untouched and never publishes a prefix digest.
The suite rejects nonregular origins, including FIFOs without waiting for a writer.

The streaming suite explicitly selects streaming so its checkpoint and failure
assertions also run on reflink-capable hosts. The reflink suite emulates kernel
outcomes to exercise fixed nonzero grant extents, short output, source growth,
unsupported fallback/reset, interruptions, resource failures and cancellation.
Those emulations are fault injection, not filesystem qualification. A separate
native `ioctl` probe reports whether the local filesystem supplied an actual
clone; either path verifies complete bytes/hash and isolation from later source
writes. Unsupported native cloning is reported as unavailable, not a positive
reflink result. An empty acquisition never issues the clone ioctl.

These are component checks on actual local files, without GDB or target access.
They do not establish atomic acquisition coherence, qualify other filesystems, validate
ELF/DWARF, or alone qualify the integrated helper offer/grant and cleanup protocol.


## Frozen backing equality (SE03, partial)

```sh
make BUILD_DIR=build/se03-equal-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-equal
```

Included in `test` and `test-ci`. Actual unnamed read-only file fixtures cover
empty/equal backings, first/final-byte differences, buffer boundaries, short and
interrupted reads, changing service slices, allocation failure and per-input
read errors. Instrumented reads and comparisons bound inspection of both inputs;
positive equality requires complete coverage. A controlled length change after
both byte ranges arrive must fail the final evidence check. Unsupported descriptor
modes, wrong lengths and cancellation preserve borrowed descriptor ownership and
release all component allocations. These checks establish a comparison primitive,
not integrated content deduplication or acquisition coherence.


`O_PATH`, writable descriptors, mismatched extents and per-input I/O failures
cannot produce equality proof. The suite checks input-specific failure masks,
unchanged output on failure and ancestor-budget exhaustion.


## Retained storage namespaces (SE03, partial)

```sh
make BUILD_DIR=build/se03-storage-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-storage test-symbol-acquire
```

Included in `test` and `test-ci`. Actual local directories/files verify exclusive
creation, owner-only protection, read-only/close-on-exec readers, helper-state
reconstruction from captured namespace identity, and complete file/namespace
cleanup. Wrong identities or lengths cannot reopen data. Replaced files and
namespaces survive rejected stale cleanup; nonempty directories cannot be removed.
A consumed namespace handle cannot remove a new directory at its old pathname.

Allocation failures and cancellation release local metadata without pretending
that created filesystem objects disappeared. These component checks alone do not
qualify frontend admission, source coherence or deduplication; registry/resource
integration is checked separately below.


## Artifact operation dispatch (SE03, partial)

```sh
make BUILD_DIR=build/se03-operation-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-operation
```

Included in `test` and `test-ci`. Actual local filesystem requests exercise the
helper-side dispatcher independently of IPC. Truncated headers, truncated paths,
embedded or missing terminators fail before namespace creation. One-byte request
slices, paused size offers, exact grants, binary contents, complete digests,
read-only descriptors, backing equality and identity mismatch are checked.
Cancellation at 180 acquisition positions releases local allocations and file
descriptors while retaining explicit slot-cleanup responsibility. Empty-slot
cleanup refuses nonempty files and handles a missing fresh slot idempotently.
Injected filesystem-profile rejection preserves creation/identity diagnostics;
empty-directory cleanup remains possible while wrong-identity cleanup is refused.
Unrepresentable comparison extents fail as malformed requests before filesystem access.
These are dispatcher component checks. Supervised offer/grant delivery, frontend
ownership and sharing have separate integration checks below; component success
alone does not complete SE03 or F07 acceptance.


## Supervised artifact operations (SE03, partial)

```sh
make BUILD_DIR=build/se03-dispatch-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-resource test-symbol-helper test-symbol-wire test-symbol-helper-native
```

`test-symbol-resource` is included in `test`/`test-ci` and exercises actual local
files through the production executable's private helper entry. It reserves the
exact offer before a grant, validates binary contents/digest and read-only received
descriptors, and confirms explicit file cleanup before logical charge release.
Two independent acquisitions retain their full logical charges; sharing follows
complete helper-side byte equality and confirmed candidate cleanup. Quota refusal
keeps staging empty; cancellation preserves the offer and cleanup duty. Worker
restart preserves independently retained bytes, and a killed owned worker leaves
its staging file for explicit cleanup after confirmed reap. Missing origins return
typed operational failure with their system error. A separately executed harness
worker injects result-buffer allocation failure: no partial candidate is returned,
cleanup identity survives, and the channel remains usable.

The helper fault suite additionally rejects wrong-context/duplicate offers,
wrong-context/duplicate/inconsistent diagnostics and success following a failure
diagnostic. Existing descriptor-fragmentation, timing and independent actual-GDB
checks remain separate. These tests compose components through explicit test
ownership; they do not implement the frontend artifact registry, qualify atomic
source coherence, or establish decoder, consumer or physical-target acceptance.


## Frontend artifact ownership (SE03, partial)

```sh
make BUILD_DIR=build/se03-ownership-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-artifact test-symbol-operation test-symbol-resource test-symbol-helper
```

`test-symbol-artifact` is included in `test` and `test-ci`. Allocation failure at
constructor/index stages, 1,024 independently identified contexts, arbitrary
closure order, registry replacement and identifier exhaustion check ownership and
rollback. Real retained-file fixtures verify descriptor admission, including
`O_PATH`, writable or non-close-on-exec rejection and an injected inspection error.
Publication and shared commit allocate nothing. Closed contexts stay unavailable
while leases preserve their bytes; lease pins prevent eviction. Exact cleanup
receipts release logical capacity only after file deletion. Aggregate refusal
preserves existing contexts and leaves new staging empty.

Comparison checks distinguish request identity from artifact context revision,
retain pins across original-context closure, refuse wrong-scope/process receipts,
and prevent publication after construction or comparison failure. Sharing follows
complete byte equality and duplicate cleanup without reactivating old contexts.
The resource integration suite also composes this registry with the production
helper, including restart with an open artifact, scoped comparison, cache
reactivation and final cleanup. These checks establish ownership of raw frozen
bytes, not ELF/DWARF validation, coherent acquisition, UI discovery or runtime
access authorization. Content withdrawal invalidates existing lease eligibility
and late comparison evidence while retaining memory and cleanup charges. Startup
budget parsing covers units, overflow, invalid syntax and consistent per-file/aggregate ceilings.


## Retained-file scratch reads (SE04, partial)

```sh
make BUILD_DIR=build/se04-file CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-file test-symbol-elf-native
```

Included in `test`/`test-ci`. Local-file checks cover exact range boundaries,
changing per-step allowances, partial/interrupted reads, EOF/error injection,
allocation failure, unsupported descriptors, backing protection/identity and
mutation during or between reads. Pending and failed reads expose no prefix;
invalid requests preserve the previous complete view. Cancellation at each stage
releases construction accounting while leaving the borrowed descriptor open.

The fixture deliberately retains a writable descriptor for mutation injection;
this tests detection, not a production ownership profile or proof against all
external writers. The native ELF suite instead uses admitted private backing
with its supported staging writer closed, as described below. These component
checks introduce neither a production helper request nor target access.


## ELF records (SE04, partial)

```sh
make BUILD_DIR=build/se04-records CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-elf test-symbol-elf-native
```

Both targets are included in `test` and `test-ci`. Fixed-record fixtures cover
ELF32 and ELF64 in both byte orders, all truncated prefixes, invalid/unsupported
identification and versions, extended section/program counts, section-name
indexes, table bounds/overflow, stride changes, NOBITS and NULL sections,
address-width boundaries and raw special-symbol preservation. Failure leaves
candidate outputs unchanged. These are authored format fixtures, not physical
architecture or producer-compatibility qualification.

The native-file suite compares decoded header, section, program and symbol fields
with the existing libelf library for its own executable, the native debug fixture
and the breakpoint shared library. Complete section-directory fields and full
section names, complete selected symbol tables and full symbol names are also
compared with libelf. Each file first passes the admission ledger's
explicit size grant and private acquisition, then uses the bounded retained-file
reader. File/reader/ledger ownership is retired and exact backing cleanup confirmed
after comparison; construction accounting returns to baseline. This harness
composition reads local file bytes only; no debugger, inferior or target access
is involved. Agreement on those generated host files does not establish
arbitrary-file validity, source coherence or production acceptance. Scoped
helper integration is tested separately below.

Record decoding is not complete inventory validation. The checks below validate
section/name and symbol dependencies. Compressed payloads, physical record binding
and frontend evidence ownership remain separate work. These checks do not complete
SE04 or F07 acceptance.


## ELF section directories (SE04, partial)

```sh
make BUILD_DIR=build/se04-sections CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-sections test-symbol-file test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored ELF32/64 fixtures in both byte orders cover
complete-only publication, shuffled physical offsets, overlapping sections/header
tables, inactive and NOBITS records, duplicate names, substring references,
empty/missing/malformed name tables and unsupported compressed-name coverage.
Names longer than 64 KiB cross scratch boundaries without a full-name allocation.
A 70,000-section fixture exercises extended counts, complete traversal and explicit
budget refusal. That test's caller budget is not a production cache setting.

Allocation fault injection, cancellation through construction stages, short and
interrupted reads, EOF and read failure check accounting, borrowed descriptors and
absence of candidate prefixes. Read/NUL-scan instrumentation checks per-step byte
allowances. The native ELF suite validates directory records and names against
libelf after admission/acquisition through protected backing, then explicitly
retires ownership and confirms cleanup.

These checks qualify the implemented section/name scope only. They do not validate
all ELF relationships, decompress payloads, establish DWARF absence from missing
names or complete SE04/F07 acceptance.


## ELF symbol dependencies (SE04, partial)

```sh
make BUILD_DIR=build/se04-symbols CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-symbols test-symbol-sections test-symbol-file test-symbol-elf test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored ELF32/64 fixtures in both byte orders cover
selected SYMTAB/DYNSYM scopes, exact table/string dependencies, null/local ordering,
ordinary/special indexes, missing/conflicting/malformed extended-index tables,
unused index words, unsupported compression and full names across scratch reads.
A sparse 70,000-section fixture distinguishes an extended ordinary section index
from the same numeric reserved 16-bit marker. Raw TLS/type/binding/visibility
fields retain their encoding; their interpretation requires separate validation.

Fault injection covers each allocation, budget refusal, cancellation, short and
interrupted reads, EOF and operational failure. Instrumented reads and NUL scans
check service allowances. Failed scopes expose no candidate prefix, accounting
returns to the directory's retained baseline, and borrowed descriptors remain open.
The native ELF suite compares complete selected inventories, raw records and full
name bytes with libelf after admission/acquisition, then confirms exact cleanup.

These checks validate the implemented dependency scope, not language semantics,
object/code footprints, target mappings, runtime access, arbitrary producer
compatibility or SE04/F07 acceptance. Scoped helper integration follows below. Test budgets
do not set production cache limits; use the [measured resource
profile](native-symbol-engine.md#measured-metadata-capacities).


## Supervised ELF validation (SE04, partial)

```sh
make BUILD_DIR=build/se04-helper CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inspect test-symbol-operation test-symbol-wire test-symbol-helper test-symbol-resource
```

Included in `test`/`test-ci`. `test-symbol-inspect` starts the production executable's
private helper entry and admits authored files through the acquisition handshake
and logical ledger. ELF32/64 in both byte orders cover directory-only and separate
SYMTAB/DYNSYM scopes, malformed headers/names, unsupported compressed tables,
out-of-range selection and exact backing mismatch. Complete summaries and failing
section/record ordinals cross the versioned wire protocol; no debugger is started.

The harness changes the origin after acquisition, cancels after decoder progress,
restarts only after confirmed reap and preserves a separately retained descriptor.
An explicit 80 KiB decoder allowance refuses combined construction, then admits a
smaller directory-only scope after cleanup. A 512 KiB allowance exercises complete
selected scopes. These are test configurations, not production defaults. The
ordinary helper configuration now uses the [measured resource
profile](native-symbol-engine.md#measured-metadata-capacities);
an explicitly disabled profile refuses requests before namespace access.

Transport/helper suites retain framing, descriptor, saturation, stale-generation,
deadline and cleanup-acknowledgement coverage. A controlled clock advance during
receipt verifies legitimate intervening progress while the existing future-time
and buffered-progress assertions preserve deadline checks. The breakpoint harness
also exercises a delayed asynchronous stopped event independently of the preceding
command reply, retaining the stopped-state assertion. Physical unlink precedes
logical capacity release. This qualifies scoped helper composition, not frontend
evidence publication, search/index reconstruction, runtime authority, producer/hardware
qualification or F07 acceptance.


## DWARF unit headers (SE05, partial)

```sh
make BUILD_DIR=build/se05-units CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf test-symbol-primitives
```

Included in `test`/`test-ci`. Authored prefixes cover DWARF32/64 and both byte
orders, DWARF 4 info/type headers, DWARF 5 compile/partial/type headers, raw address
sizes independent of offset width and mixed-format contributions in one section.
Every truncated header prefix fails with unchanged outputs. Reserved initial
lengths, exact/overflowing section bounds, shortened declared units, absent bodies,
invalid type offsets, unsupported versions/unit kinds and invalid API arguments
remain distinct from successful header decoding. A bounded stack prefix with an
oversized supplied length checks the fixed inspection ceiling under sanitizers.

These checks establish header/framing behavior only. They do not validate DIEs,
abbreviation dependencies, attributes or cross-unit references, qualify arbitrary
producers/targets or establish SE05/F07 acceptance.


## DWARF header inventories (SE05, partial)

```sh
make BUILD_DIR=build/se05-inventory CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-units test-symbol-dwarf test-symbol-elf-native
```

Included in `test`/`test-ci`. Protected ELF32/64 fixtures in both byte orders cover
mixed-format headers, a large contribution spanning scratch boundaries, distinct
physical offsets, unsupported-unit coverage, type units, empty scopes, malformed
late contributions and unsupported compressed sections. A 5,000-unit scope checks
complete traversal and exact allocation. Every incomplete/cancelled/failed scope
keeps its candidate unavailable. Allocation fault injection, budget refusal,
short/EINTR/EOF/error paths and empty-scope descriptor replacement check ownership
and accounting. Instrumented reads check each service allowance.

The native ELF harness now also constructs header inventories for `.debug_info`
and `.debug_types` after admission/acquisition. It checks ordered extents and
explicit supported/unsupported counts before retiring all borrowed views and
confirming backing cleanup. This is retained-file composition, not a libdw or
independent DWARF parser comparison; the existing ELF-field/name comparisons with
libelf remain separate. Authored prefixes qualify format boundaries, not arbitrary
producer/architecture compatibility or complete unit/DIE validity. No SE05/F07
acceptance follows from these tests.


## DWARF abbreviation tables (SE05, partial)

```sh
make BUILD_DIR=build/se05-abbrev CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-leb test-symbol-abbrev test-symbol-elf-native
```

Included in `test`/`test-ci`. Streaming LEB tests distinguish framing from signed
and unsigned numeric fit, including boundaries, arbitrary chunking, long padding,
wide values, EOF and preservation of the following field. Protected ELF32/64
fixtures in both byte orders validate selected abbreviation offsets, DWARF 4/5
form identifiers, implicit constants, empty tables, lookup, physical order and
513 shuffled declarations. A 70,000-byte signed constant crosses reader windows;
a wider-than-int64 value retains its span without a fabricated numeric value.

Fault injection covers each allocation, budget refusal, cancellation through
construction stages, partial/EINTR/EOF/error reads and backing mutation between
passes. The mutation fixture deliberately retains a writer to violate the backing
invariant; detection is not proof that every acquisition writer was closed.
Failed/unfinished views and lookups remain unavailable, accounting returns to its
prior level and borrowed descriptors survive destruction.

The native retained-file harness selects each supported unit's abbreviation table
and checks complete lookup/physical-order consistency. This is composition with
compiler-produced metadata, not an independent libdw grammar oracle. Its existing
ELF comparisons with libelf remain separate. No DIE payload/reference validity,
production sizing, general producer/target qualification or SE05/F07 acceptance
follows. Unknown forms and numeric identifiers beyond the current 64-bit lookup
profile remain explicit unsupported cases.


## DWARF attribute-form framing (SE05, partial)

```sh
make BUILD_DIR=build/se05-form CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-form test-symbol-leb test-symbol-abbrev
```

Included in `test`/`test-ci`. The allocation-free scanner's tests cover every
standard form in its DWARF version, both byte orders, DWARF32/64 offset widths
and raw address widths 1, 2, 3, 4, 8, 16 and 255. Feed sizes from one byte through
1,024 bytes verify the 256-byte inspection ceiling and no following-field theft.
Nonuniform three-byte values check target byte order. Unit bounds, premature EOF,
unknown forms/selectors and invalid API arguments preserve unavailable views.

Large strings/blocks, 70,000-byte scalar and length encodings, repeated indirect
selectors, indirect strings/empty blocks/implicit constants and zero-footprint
forms check framing independently of numeric fit. Raw spans remain authoritative
when 64-bit bits are unavailable. Direct implicit constants obtain their values
from abbreviation metadata, not a zero-byte DIE read.

These authored cases validate payload framing, not complete DIE trees, reference
targets, string/address tables, expression evaluation or semantic type validity.
Full retained-file composition and cross-unit validation remain separate work;
passing this target does not establish SE05/F07 acceptance or producer/hardware
qualification.


## Complete DIE trees (SE05, partial)

```sh
make BUILD_DIR=build/se05-dies CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dies test-symbol-form test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored retained ELF32/64 files cover both byte
orders, independent DWARF32/64 formats, DWARF 4/5 compilation/type/partial units,
parent links and exact physical record/attribute coordinates. Two identical
units remain separate and independently retained. Deep nesting and broad sibling
scopes each contain more than 10,000 entries; a 70,000-byte string crosses scratch
windows. Zero-byte attributes at the unit end retain their abbreviation values
or present-flag semantics without consuming a following field.

Malformed late records, missing code definitions, unknown root profiles, partial
payloads, missing child terminators, extra roots and type offsets into attribute
bytes preserve unavailable candidates. Allocation failure at every construction
allocation, budget refusal, cancellation, short/EINTR/EOF/error reads and an
intentionally retained writer mutating between passes check cleanup and bounded
progress. Mutation detection does not prove acquisition writer closure.

The retained-file harness composes headers, schemas and DIE trees from native
compiler output, checks exact physical order and parent ranges, then releases
construction before backing cleanup. Its separate libelf comparisons still test
ELF fields/names only. These are not an independent DWARF grammar oracle, complete
reference/type/location validation, general producer/hardware qualification,
production sizing or SE05/F07 acceptance.


## Physical DWARF reference targeting (SE05, partial)

```sh
make BUILD_DIR=build/se05-references CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-references test-symbol-dies test-symbol-elf-native
```

Included in `test`/`test-ci`. Complete-view fixtures check each unit-relative
reference form, indirect effective forms, exact source/target coordinates,
non-reference numeric constants and duplicate attribute names without first-name
selection. Header/end/overflow bounds, offsets inside payloads and changed
backing/unit/section selections retain distinct range, missing-boundary and
dependency outcomes with unchanged failure outputs.

Explicit cross-unit info selection checks unit framing and target boundaries.
Incremental signature lookup checks complete scans, repeated physical views,
distinct matching units/sections, missing types, unsupported coverage, invalid
scopes. Large 100,001-entry
scopes test lookup boundaries and a late signature conflict/coverage limitation;
no candidate becomes available early. Supplementary references remain unsupported.

The native retained-file harness prepares every reference-form attribute and
checks exact boundaries for unit-relative references. Other reference kinds are
counted as dependencies; this harness does not claim their full semantic
validation. Separate ELF comparisons with libelf remain unchanged. Authored
complete-view cases are distinct from parser/container fixtures and native
compiler-output composition. None establishes applicable relocation proof,
semantic type/specification validity, general producer/hardware qualification,
production sizing or SE05/F07 acceptance.


## Retained DWARF strings and offsets (SE05, partial)

```sh
make BUILD_DIR=build/se05-strings CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-strings test-symbol-string-offsets test-symbol-elf-native
```

Included in `test`/`test-ci`. Protected ELF32/64 fixtures in both byte orders check
empty/substrings, raw bytes, exact exclusive scan bounds, terminators across
scratch windows, a 70,000-byte string and unavailable views on failure. Read
instrumentation checks the selected range and per-step allowance. Constructors
perform no I/O. Allocation/budget failure, cancellation, short/EINTR/EOF/error
reads and descriptor replacement check ownership and bounded progress.

Offset-table cases cover mixed DWARF32/64 contributions, exact final entries,
empty tables, invalid indexes, format mismatches, nonzero padding, unsupported
versions and truncated headers. A forged base inside entries has preceding bytes
that resemble a valid header; it is rejected without guessing that header.
A 1,001-contribution section checks complete framing to the selected base.
Unknown unrelated earlier versions may be skipped using established extents;
the selected scope still requires its supported header and complete entry.

Native retained-file composition validates inline, direct and indexed string
attributes using exact metadata coordinates. Indexed paths require the unique
root base and the CU's offset format before reading the selected string. GCC and
Clang fixtures exercise different string forms; recorded coverage distinguishes
them. This is composition with compiler output, not an independent DWARF parser
oracle. Raw strings do not prove UTF-8, semantic names or source correspondence.
Split/headerless tables, broader producer/target qualification, production sizing
and SE05/F07 acceptance remain separate work.


## Selected text attributes (SE05, partial)

```sh
make BUILD_DIR=build/se05-text CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-attributes test-symbol-text test-symbol-elf-native
```

The attribute cursor tests use authored complete-tree views, including duplicate
fields with equal values and a 100,001-attribute scope with a late duplicate.
They check complete-scope uniqueness, physical diagnostics, bounded steps and
unchanged outputs before completion. They do not replace DIE parser fixtures.

The text tests combine protected ELF32/64 backing in both byte orders with
authored unit/tree views. Cases cover DWARF32/64, versions 4–5, inline and empty
strings, direct/indirect effective forms, line strings and every standard indexed
string form. Missing/duplicate fields and bases, explicit absent sections,
unsupported forms, numeric/span errors and malformed dependent strings have
separate outcomes. Constructor I/O, per-step reads/allowances, every allocation
site, budget refusal, cancellation, descriptor mismatch and short/EINTR/EOF/error
paths are instrumented. EINTR without advancement does not count as progress.

Native composition now uses this resolver over actual producer-generated unit,
abbreviation and DIE views, checking source and dependency provenance. GCC and
Clang fixture configurations exercise different direct/indexed encodings; neither
is a universal producer oracle. The inherited 2 MiB harness account remains
unchanged. Semantic naming/inheritance, frontend evidence ownership, production
sizing, hardware qualification and SE05/F07 acceptance remain separate work.


## Direct DWARF entry facts (SE06, partial)

```sh
make BUILD_DIR=build/se06-entities CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-entities test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored complete-tree views check selected-DIE
isolation, exact field coordinates, missing versus false flags, every possible
flag byte and effective indirect `flag_present`. These authored views isolate
selected-DIE lookup scopes; native composition below supplies actual unit-parser
outputs. Known duplicate fields conflict
even when their values agree; raw names, inline codes and references receive no
semantic validation here. Wrong flag classes, unrepresentable/signed values and
invalid implicit flag values fail without exposing a view. A 100,001-attribute
scope checks late conflicts, bounded steps and no early candidate. Invalid
initialization preserves existing state; caller-owned cursors can be discarded
without allocation or file cleanup.

Native composition checks every DIE's selected source fields and parent/kind
facts over real unit/abbreviation/form decoding. It includes the existing C++
code fixture alongside the C executable, DSO and harness itself; this target
requires a C++ compiler for the debug target only. ELF/libelf,
physical reference and retained-string comparisons remain separate checks.
The existing retained-file account remains unchanged. These tests establish
neither canonical semantic identities nor declaration inheritance, complete
qualified names/signatures, usable code/storage locations, production sizing,
SE06/F07 acceptance or physical target qualification.


## Scoped DWARF relationship links (SE06, partial)

```sh
make BUILD_DIR=build/se06-relations CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-relations test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored scoped views check each unit-relative
reference form, effective indirect references, exact target boundaries,
section-relative cross-unit dependencies and unchanged failed outputs. Cases
separate absent fields, duplicate fields, wrong classes, range errors, missing
inventories/trees, unsupported headers/tags/reference profiles, mismatched tags
and self-cycles. The source and target declaration flags can differ in either
direction. A two-record cycle remains two distinct direct edges; the separate
[graph traversal](#bounded-dwarf-relationship-traversal-se06-partial) checks
acyclicity. Direct-link tests do not claim graph acyclicity.
A 100,001-attribute scope checks late conflicts without early publication.

Version-specific cases validate the DWARF 4 variable-to-member specification
pair and its required aggregate parent, including a DWARF 5 source referencing
a DWARF 4 target. Unknown or vendor semantics are unsupported rather than
interpreted through a standard tag rule. Missing dependencies and unsupported
coverage remain separate outcomes.

The maintained C++ fixture under `tests/fixtures/native/symbols/` has out-of-line
methods, static data, inline calls, overloads, duplicate file statics and duplicate
source basenames. The native target builds/runs it in DWARF 4 and 5, then verifies
its specification and origin links through actual retained-file decoding. It
requires all standard links in these fixtures to resolve; unsupported records
must be the specifically identified older GNU call-site profile. The DWARF 4
fixture also requires an actual member-tag target. A C++ compiler builds the debug
targets only; the frontend and harness remain C17.

Namespace extension links have authored-view coverage; these native fixtures do
not promise that a producer emits such a link. Broader graph/name semantics,
production sizing, frontend evidence/publication, SE06/F07 acceptance and physical
qualification remain outstanding. Direct links authorize no target access.


## Bounded DWARF relationship traversal (SE06, partial)

```sh
make BUILD_DIR=build/se06-graph CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-graph test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored scoped views check shared completed targets,
cycles in either branch, mixed specification/origin paths, namespace extensions,
exact storage exhaustion and no successful prefix. A 1,001-record chain uses
single-action steps without recursion. A 1,001-attribute scope rejects a late
conflict before requesting a target. Cross-unit cases verify explicit info/tree
dependencies and reject changed target versions or abbreviation provenance.
Malformed forms, unsupported vendor semantics and missing DIE boundaries retain
separate relationship diagnostics and available source/field provenance.
Invalid initialization, invalid source supplies and unavailable output requests
preserve existing state or output as documented.

Native composition traverses supported function, data, inline and namespace
records over actual unit/abbreviation/form decoding. Both maintained C++ fixtures
require successful graphs with at least one traversed edge and zero graph
coverage/dependency failures. Other native inputs report incomplete graph scopes
explicitly. The harness reserves and releases its 64-node workspace from the
existing retained-file construction account; that capacity is test-specific.

These checks validate only the captured three-kind reachable graph. They do not
establish attribute inheritance, qualified names/signatures, type-graph
acyclicity, relocation correspondence, production capacity or latency,
independent frontend evidence, SE06/F07 acceptance or physical qualification.
All traversal and dependency transfer here perform zero live debugger access.


## Inherited DWARF attribute owners (SE06, partial)

```sh
make BUILD_DIR=build/se06-inherit CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inherit test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored scoped views first construct a completed
relationship graph, then select owners for each supported descriptive field.
Cases cover origin/specification chains, namespace extensions, shared owners,
multiple distinct owners with equal raw values, direct-field precedence,
absence and equal-value duplicate conflicts. A dependency failure after one
candidate blocks the whole result. Invalid initialization/capacity and wrong
source supplies preserve prior state; incomplete graphs expose no candidate.
A 513-record chain advances in single-action slices without recursion.

Cross-unit declaration-file selection retains the actual owner's unit. DWARF 4
compilation and partial roots refine their ambiguous info header, while
incompatible kinds/versions are rejected. Flags, sibling, runtime and other
fields remain explicitly unsupported. Raw value-class validation is separate
from owner selection; tests deliberately preserve unvalidated raw attributes.

Native composition selects all six supported fields over each completed graph.
It checks every owner against actual decoded attribute coordinates and resolves
selected name/linkage fields through retained text dependencies. Both C++
fixtures require actual indirect ownership; earlier graph, physical-reference,
text and ELF/libelf assertions remain. The harness accounts and releases a
64-slot inherited-field workspace alongside its graph workspace within the
existing retained-file construction allowance. Those capacities are specific
to this test, not production defaults.

These checks do not establish agreement between distinct owners, semantic
flag/location inheritance, qualified names/signatures, native line tables,
production capacity/latency, independent frontend evidence, SE06/F07 acceptance
or physical qualification. No debugger operation is introduced.


## Inherited DWARF text agreement (SE06, partial)

```sh
make BUILD_DIR=build/se06-inherited-text CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-graph test-symbol-inherit test-symbol-string-order \
  test-symbol-inherited-text test-symbol-elf-native
```

Included in `test`/`test-ci`. Byte-order tests use protected read-only retained
files and complete section/string providers. They cover equal values, different
lengths, empty strings, unsigned non-UTF-8 bytes and 100,001-byte common prefixes.
Changing slices, interrupted/short reads, EOF, I/O errors, descriptor rejection
and allocation/exact-budget failures retain explicit outcomes and ownership.
The comparison harness checks a maximum of 32 KiB per operand per comparison
and at most one read syscall per step.

Composed tests cover DWARF 4/5, DWARF32/64 and both byte orders, compilation
and partial units, distinct owners with equal full values, disagreement, duplicate
attributes, absent/empty names, malformed value classes and unsupported
supplementary strings. A DWARF32 definition inherits an indexed name from a
DWARF64 unit with a different table base; the
result must retain that owner's root, width, contribution and string offset.
Wrong source supplies and invalid slices preserve pending state. Destruction at
every successive interruption point releases all owned storage; a missing source
or offset-table dependency after an earlier candidate exposes no prefix.
Allocation faults cover the parent, workspaces, facts and nested providers.
Rejected descriptors during direct-string and indexed-table reads must report
operational failure, preserving their nested reader reason and borrowed ownership.

Native composition runs the complete resolver for both name fields over each
completed graph and compares all retained physical owners with the decoded
attributes. Earlier raw owner/reference/text and ELF/libelf checks remain. Both
maintained C++ fixtures require indirect ownership. The native harness's explicit
construction allowance is now 4 MiB because it also inspects the linked decoder
implementation's debug metadata. It remains separately bounded and fully
released; authored exact-budget failure tests are unchanged. This harness limit
is not a production sizing decision or RSS guarantee.

These checks establish neither qualified-name agreement nor definition/signature
semantics, independent frontend evidence, production sizing, native line tables,
SE06/F07 acceptance or physical qualification. No debugger operation is added.


## Declaration-context anchors (SE06, partial)

```sh
make BUILD_DIR=build/se06-context CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-context test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored graphs cover an out-of-line method whose
direct name owner differs from its declaration-context anchor, inline callee
versus caller context, namespace extensions, shared terminals and distinct
terminals with a common parent. Compilation, partial and type-unit boundaries
cover DWARF 4/5, including DWARF 4's ambiguous info header. Cross-unit context
retains a DWARF64 owner's parent/root instead of the DWARF32 selected unit.

Single-action slices traverse a 512-record graph with 256 separate terminal
anchors. Capacity failures and invalid arguments preserve previous state;
incomplete graphs, unknown relationship bits and progress exhaustion fail
explicitly. Wrong source/abbreviation/unit-header supplies preserve the pending
request. A missing dependency after an earlier anchor exposes no completed
prefix. A returning lexical parent demonstrates why pure relationship acyclicity
does not prove recursive qualified-context acyclicity.

Native composition runs the cursor over every completed graph and checks every
terminal, parent and unit boundary against the actual decoded tree. The harness
reserves/releases the cursor and its 64-slot stack workspace within its existing
4 MiB test construction allowance. This does not select a production limit or
establish RSS bounds. Earlier native inheritance, full text, reference and
ELF/libelf assertions remain enforced.

Full qualified-name construction/agreement, definition roles, signatures,
inline interpretation, production sizing and SE06/F07 acceptance remain
outstanding. Mixed dependency-cycle rejection is covered by the separate
[recursive context tests](#recursive-declaration-context-graph-se06-partial).
No debugger request is introduced.


## Recursive declaration-context graph (SE06, partial)

```sh
make BUILD_DIR=build/se06-scope CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-scope-graph test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored cases combine specification/origin links
with lexical parents: direct and multi-hop mixed cycles, a cross-unit
DWARF32/DWARF64 cycle, shared completed parents, inconsistent captures of a
shared parent, missing dependencies and node/edge exhaustion. A 512-parent chain
runs in single-action slices without recursion. Invalid initial capacities and
step arguments preserve state; wrong source captures preserve the pending
request. Reordered anchors, false unit-boundary claims, changed unit roots,
missing headers and inconsistent abbreviation context produce no result view.
Later-anchor rejection reports that exact terminal and anchor ordinal, with
unavailable diagnostic coordinates explicitly distinguished.

Native composition runs recursive construction for every completed relationship
graph, then checks every edge against its exact parent or typed unit boundary.
All retained input workspaces, cursor state and full arena capacities are charged
and released within the existing 4 MiB harness allowance. Prior reference,
inheritance, full-text and ELF assertions remain enforced. This test allowance
is not a production sizing decision or RSS bound.

These checks establish bounded context dependency construction, not complete
qualified names, semantic equivalence, runtime eligibility or SE06/F07 acceptance.


## Language and inline constants (SE06, partial)

```sh
make BUILD_DIR=build/se06-constants CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-constants test-symbol-elf-native
```

Included in `test`/`test-ci`. Authored cases cover supported numeric forms,
zero/maximum/one-over boundaries, negative and inconsistent values, wrong
classes, missing attributes, unknown codes and late equal duplicates. Framing
composition covers DWARF 4/5, both byte orders, indirect fixed-width constants,
unsigned/signed LEB operands and DWARF 5 indirect implicit constants.

Direct implicit constants require exact abbreviation provenance. Tests reject
wrong tables without consuming the request, distinguish explicit dependency
failure, reject mismatched code/tag/children/attribute ownership and preserve
unsupported wider spans. A 512-entry table runs in single-action slices. Equal
zero-footprint attributes sharing a byte offset remain distinct duplicates.
Raw DIE attributes are preserved alongside the separately adopted schema value.
Language-family recognition does not grant a complete semantic profile, and the
four inline codes do not prove emitted locations or definition roles.

Native composition interprets each decoded unit root's language and each
subprogram's direct inline attribute, comparing selection and raw/schema value
coordinates with the original decoded records. New cursor state is charged to
the existing 4 MiB harness construction allowance; retained abbreviation arrays
are already charged by their decoder. Prior entry/reference/text/context/ELF
assertions and both DWARF 4/5 C++ fixtures remain enforced. No target or debugger
operation is introduced, and production sizing/SE06/F07 acceptance remain open.


## Name sequence comparison (SE06, partial)

```sh
make BUILD_DIR=build/se06-name-order CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-name-order test-keybinds
```

Included in `test`/`test-ci`. Protected ELF fixtures use the real section/string
readers to establish retained component spans. Cases compare differently
segmented equal names, template/conversion spellings containing `::`, empty
sequences/components, prefixes, case, high bytes and distinct Unicode byte
spellings. Long names cross the 64 KiB reader boundary. Thirty-two deterministic
reference cases compare independently assembled strings and flattened equivalents.

Instrumentation bounds each comparison to 32 KiB per operand and each step to
at most one `pread`. Failure cases cover every constructor allocation, budget
exhaustion, failed replacement peaks, invalid later components before an early
byte difference, short reads, EINTR, EOF, I/O/resource errors, O_PATH and missing
close-on-exec. Repeated interrupted reads preserve the progress counter. Discard
at every successive construction/read boundary releases owned charges without
closing borrowed descriptors. Synthetic coordinates check derived-length
overflow before file access; no enormous backing file is created or decoded.

The existing keybinding TUI assertion now prints the missing action, selection,
terminal dimensions and screen on failure. Its predicate and input/settling
sequence are preserved. This improves evidence for the earlier intermittent
[snapshot failure](validation.md#language-and-inline-constants--2026-11-21);
it is not a claimed synchronization fix.

These checks establish byte comparison and ownership, not complete qualified
names, semantic equivalence, runtime correspondence or SE06/F07 acceptance.


## Qualified metadata recipes (SE06, partial)

```sh
make BUILD_DIR=build/se06-qualified CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-qualified test-symbol-elf-native
```

Included in `test`/`test-ci`. Protected ELF/string fixtures and authored completed
scope proofs exercise nested C++ names, complete-prefix agreement despite
different component boundaries, conflicting prefixes, shared physical parents,
unnamed selections/ancestors, unsupported languages and local contexts. Every
inherited name owner remains available. An owner in a different unit requests
that unit's language; the selected record's context cannot substitute for it.

Fault cases cover all constructor allocations, transient comparison allocations,
failed replacement peaks, wrong source identities, typed child failures, invalid
later owner facts, EOF, I/O/resource errors and interrupted reads. Repeated EINTR
does not advance the progress counter. Discard at every successive step through
completion returns all owned charges and preserves the borrowed descriptor.
A 512-level parent chain completes without recursive traversal. Instrumentation
bounds each step to at most one read and each byte comparison to 32 KiB per operand.

The native ELF harness composes actual graph/context, inherited-text and direct
language decoders over retained compiler-produced DWARF. It adopts every completed
name-owner fact before destroying child scratch and retains all original sources.
It reports ready, unnamed and unavailable-profile counts separately, requires
successful recipes, checks component counts/lengths/identities, and rejects resource,
malformed or operational failures. Its existing 4 MiB construction budget remains
unchanged. These are host metadata checks, not full SE06/F07 acceptance or proof
of a canonical source expression, runtime address or target-access authority.


## Physical inline ancestry (SE06, partial)

```sh
make BUILD_DIR=build/se06-inline CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inline-scope test-symbol-elf-native
```

Authored completed-unit views cover every standard inline code, absent/zero
attributes, nested abstract roots, multiple concrete-inline markers, ordinary
nested subprograms and a sibling abstract-origin reference that must not change
physical membership. A 512-level chain completes iteratively with every examined
subprogram's direct selection retained. DWARF 4 compilation/partial unit header
compatibility remains distinct from the root's validated kind.

Wrong source/schema requests, missing schema, unknown codes, malformed constants,
duplicates, exhausted fact capacity, invalid parent links and invalid requests
expose no successful prefix. Failure diagnostics preserve exact physical identity
and applicable direct selection. Invalid initialization and step arguments preserve
existing state. The native harness compares the cursor with an independent parent
walk and raw validated attributes/schema values over compiler-produced DWARF 4/5;
its original decoder assertions and construction allowance remain in place.

These checks establish physical metadata ancestry, not definition/nonlocal roles,
source ranges, runtime correspondence, target access or SE06/F07 acceptance.


## Direct roles and logical locality (SE06, partial)

```sh
make BUILD_DIR=build/se06-locality CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-roles test-symbol-locality test-symbol-entities test-symbol-elf-native
```

Role cases cover function/data declarations, absent and explicit-false flags,
specification/origin references, concrete-inline and other tags, malformed flags
and duplicates. Direct flag provenance remains available independently of role.

Locality fixtures supply completed context graphs with every supported parent
kind, anonymous transparent scopes, local classes, unsupported outer contexts
behind local barriers, shared-parent diamonds and conflicting alternatives.
A 512-level chain completes iteratively. Invalid identities, anchors, parents,
cycles, capacity/size boundaries and invalid requests expose no successful result.
Dropping and restarting at each successive step preserves borrowed sources;
progress exhaustion before arena initialization retains safe diagnostics.

The native harness composes actual relationship/context decoders and compares
locality with an independent fixed-point calculation over the completed graph.
It requires both local and nonlocal results, reports unsupported profiles
separately and retains the existing 4 MiB construction allowance and assertions.
These are metadata checks, without location, runtime, target-access or F07 claims.


## Ordered direct parameters (SE06, partial)

```sh
make BUILD_DIR=build/se06-parameters CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-parameters test-symbol-elf-native
```

Authored tree views cover ordered parameters interspersed with types, nested
parameter exclusion, all supported callable tags, empty scopes, repeated
unspecified markers, exact raw fields, duplicates and malformed flags. Capacity,
count arithmetic, invalid requests, invalid parents and progress exhaustion
expose no completed inventory. A 512-level nested scope scans iteratively;
discard/restart is exercised at every successive step.

The native harness independently scans complete decoded trees for each callable's
immediate parameter records, checking order, physical coordinates and raw selected
fields. It reports formal and unspecified-marker counts separately, preserves
existing assertions and accounts the full cursor/arena within its unchanged
4 MiB construction allowance. These tests do not establish inherited signature
reconciliation, C prototype completeness, method qualifiers, runtime access or
SE06/F07 acceptance.


## Inherited flag presence (SE06, partial)

```sh
make BUILD_DIR=build/symbol-inherited-flag CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inherit test-symbol-inherited-flag test-symbol-elf-native
```

Authored views cover all four supported fields, missing versus physically zero
flags, zero-to-true inheritance within and across units, multiple physical owners, shared ancestry,
duplicate attributes and malformed value classes. Wrong source context preserves
the request; missing dependencies, incomplete graphs and inconsistent edges fail
explicitly. Capacity and arithmetic boundaries preserve prior state on rejected
initialization. A 512-node chain and restart at each successive step exercise
bounded traversal without recursion or early result exposure.

The native composition harness independently follows relationships and scans
actual decoded attributes to check semantic owners, raw provenance and absence.
It includes formal-parameter graphs as well as callable/data records, within the
unchanged 4 MiB construction allowance. Existing physical attribute-owner checks
remain separate. These tests do not establish complete signatures, method
qualifiers, runtime authority, production sizing or SE06/F07 acceptance.


## Inherited reference targets (SE06, partial)

```sh
make BUILD_DIR=build/symbol-inherited-reference CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inherit test-symbol-inherited-reference test-symbol-inherited-flag \
  test-symbol-elf-native
```

Authored views cover CU-relative and indirect reference forms, exact foreign-unit
owners, absolute info references, type signatures, shared/equal and distinct
targets, absence and typed failures. They distinguish zero operands from absent
attributes. Wrong context or changed raw source preserves the pending request.
An ambiguous signature after an earlier resolution exposes no result prefix;
rejected replacement initialization preserves the previous result and both arenas.
Capacity/arithmetic boundaries and restart at successive steps remain explicit.

Native composition independently traverses actual decoded relationships and
checks each selected owner's raw reference and physical target. It includes
callable/data and formal-parameter graphs. Fixture object-pointer targets are
checked as children of their exact physical owners; broader implicit-object
semantics remain signature work. Existing flag, name, context and ELF comparisons
remain enabled.

The harness retains completed scope records in charged compact buffers while
keeping its 64-slot construction arenas and 4 MiB aggregate allowance. Scratch and
candidate copies count concurrently until transfer completes. This avoids retaining
unused arena capacity for every ancestor; it does not change production limits or
establish production sizing. Native reference targets alone grant no target access.


The native target also builds and runs `symbol-fixture-type-units` from
`tests/fixtures/native/symbols/type_units.cpp`, using DWARF 4,
`-fdebug-types-section` and `-fno-inline`. It requires non-split type units,
three member declarations under a type-signature container and three exact
specification-linked definitions with their own parameter children. The two
instance definitions retain object pointers; the static definition does not.
GCC and Clang can retain different declaration child inventories. The harness
records reduced empty declarations without requiring every compiler to omit
those children. These checks preserve both physical inventories; they do not
select an authoritative callable signature or infer staticness from an empty
reduced declaration.


## Bounded type recipes (SE06, partial)

```sh
make BUILD_DIR=build/symbol-type-recipe CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-type-recipe test-symbol-elf-native
```

Authored completed-child views exercise a 512-node iterative modifier chain,
explicit unsupported/missing/alternative terminals, cycle rejection, capacity
failure and stale child/context rejection. Known non-type targets fail before or
after a valid prefix; later standard tag assignments are not assumed for DWARF 4
extensions. Rejected initialization preserves the
previous completed recipe and arena. These coordinator models complement actual
encoded DWARF and child-component validation.

Native composition follows actual type references, constructs relationship and
qualified-name evidence, and checks each completed/partial recipe while all child
views remain alive. It discards the recipe before releasing borrowed name/scope
storage. All earlier reference, name, locality, inline and ELF checks remain active
under the unchanged 4 MiB harness allowance. Complete and partial mean the
[documented descriptive profile](native-symbol-engine.md#descriptive-type-recipes-se06-partial),
without proving type equivalence, object layout, complete callable signatures,
frontend publication or target access.


## Exact parameter correspondence (SE06, partial)

```sh
make BUILD_DIR=build/symbol-parameter-links CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-parameter-links test-symbol-elf-native
```

Authored completed-child views cover cross-unit and transitive links, shared
origins, independent parameter lists, omitted concrete children, empty reduced
inventories, unspecified markers and 512 physical parameter records. Negative
cases include an unrelated callable path, unmatched parent context, one-to-many
and many-to-one correspondence, stale child context, exhausted arenas and
progress overflow. Rejected initialization preserves the previous state, arenas
and reachability workspace. These coordinator models complement encoded decoder
fixtures rather than replacing them.

Native composition constructs all direct inventories and parameter relationship
graphs for each supported completed callable graph. Exact-size retained storage
and scratch overlap are accounted under the unchanged 4 MiB harness allowance.
Every link is checked against its physical parameter graph and target's actual
parent. Earlier native assertions remain active. Completion establishes the
[correspondence contract](architecture.md#exact-parameter-correspondence-se06-partial),
not source-list selection, complete signature semantics or runtime authority.


## Callable parameter sources (SE06, partial)

```sh
make BUILD_DIR=build/symbol-parameter-source CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-parameter-source test-symbol-elf-native
```

Authored complete child views and direct inventories exercise specification and
origin chains across separate units, omitted concrete children, potentially
reduced type-unit declarations with and without retained children, shared versus
distinct source alternatives and explicit correspondence coverage. Missing links
in intermediate inventories remain partial even when the concrete root is empty.
Unknown child constructs and version-specific tags retain coverage limitations.
An empty physical list does not establish an empty C prototype.

Negative cases cover repeated/misplaced unspecified markers, duplicate or malformed
class signature attributes, invalid dependency ordering, stale source context,
missing dependencies, capacity rejection and progress overflow. A 517-formal
inventory exercises single-action stepping, and discard is checked at every
suspended prefix of a small selection. Rejected initialization preserves the
previous state and full arena; unavailable getters preserve outputs.

The native harness composes selection after real decoded callable graphs,
inventories and parameter links, retaining all borrowed inputs until discard.
The maintained type-unit fixture covers producer-dependent declaration shapes;
all earlier native assertions and the 4 MiB construction allowance remain in
place. The [selection profile](native-symbol-engine.md#callable-parameter-sources-se06-partial)
does not establish complete signatures, language applicability, implicit objects,
method qualifiers, returns, frontend publication or runtime actions.


## Descriptive callable recipes (SE06)

```sh
make BUILD_DIR=build/symbol-callable CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-callable test-symbol-elf-native
```

Unit models exercise ordinary/static/instance descriptions, explicit object
correspondence through an origin, artificial-argument retention, pointer-object
versus pointee cv, reference-qualifier conflicts, DWARF 4 partial qualification,
opaque aliases, physical class mismatches, missing/alternative types, neutral
return-type absence, C prototypes and variadic markers. A 520-constructor object
type exercises bounded stepping. Pending-context rejection, late resource failure,
state/arena preservation and discard at every small-operation prefix check failure
and lifetime boundaries. Authored completed-child views isolate composition;
they do not replace encoded metadata validation.

The native target composes recipes from decoded C/C++ fixtures, both DWARF
versions, non-split type-unit declarations and the native harness itself. It
retains all child graph/context/name/type dependencies through recipe discard
using the charged support module. Earlier decoder, identity, ordering and budget
assertions remain active, including exact release of concurrent captured storage.
Compiler-dependent and unsupported shapes remain partial or explicitly unavailable
under the [documented grammar](native-symbol-engine.md#descriptive-callable-recipes-se06).
Focused sanitizer runs are appropriate for this retained-closure integration.
Host tests establish neither universal producer compatibility, production sizing,
concrete-inline acceptance nor live/physical target behavior.

## Concrete-inline details and composed SE06 checks

```sh
make BUILD_DIR=build/symbol-inline-details CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-inline-details test-symbol-constants test-symbol-elf-native
```

The unit target checks complete and empty unit inventories, nested physical
instances sharing origins and coordinates, direct call-site versus declaration
metadata, zero/full-width constants, safely unsupported fields and DWARF 4/5
contexts. A 520-instance inventory exercises bounded stepping. Negative cases
include zero/insufficient capacity, late duplicate coordinates, malformed classes,
incomplete child graphs, stale/wrong child identities, explicit graph failures,
implicit-constant schema mismatch/missing dependency, progress overflow and
discard at every suspended prefix of a small operation. Rejected initialization
preserves state and storage; unavailable views preserve their outputs.

The native target compares complete inventories and coordinates with the decoded
trees and abbreviation evidence from real fixtures and self-inspection. Compact
graph copies remain accounted and pinned until discard. Whole-unit inventories
that cannot fit the unchanged harness allowance must report resource exhaustion
and expose no successful prefix. Resource outcomes are counted separately from
unsupported or unavailable dependencies. All preceding decoder assertions and
exact final budget balance remain active. The harness's within-unit provider is
not cross-unit compatibility qualification.

The composed SE06 review uses the existing focused targets together:

| Contract | Maintained checks |
|---|---|
| Distinct physical definitions, roles and locality | `test-symbol-entities`, `test-symbol-roles`, `test-symbol-locality`, native duplicate file-static/basename fixtures |
| Relationship provenance, cycles and inherited agreement | `test-symbol-relations`, `test-symbol-graph`, `test-symbol-inherit`, `test-symbol-inherited-text`, `test-symbol-inherited-flag`, `test-symbol-inherited-reference` |
| Qualified names and context | `test-symbol-context`, `test-symbol-scope-graph`, `test-symbol-constants`, `test-symbol-name-order`, `test-symbol-qualified` |
| Supported signatures and explicit partial coverage | `test-symbol-type-recipe`, `test-symbol-parameters`, `test-symbol-parameter-links`, `test-symbol-parameter-source`, `test-symbol-callable` |
| Inline ancestry, instance identities and direct call sites | `test-symbol-inline-scope`, `test-symbol-inline-details`, native DWARF 4/5 integration |

These checks establish the supported metadata foundation, not a complete C++
semantic analyzer. Unsupported type constructors, reduced producer metadata and
missing correspondence remain partial or unavailable under the authoritative
[callable grammar](native-symbol-engine.md#descriptive-callable-recipes-se06).
Line/file/range interpretation, indexed multi-unit discovery, frontend publication,
production sizing and live actions retain their later gates. Full fortified host
regression, complete static analysis and maintainer acceptance are separate from
focused success. Hardware and F07 acceptance remain outstanding.

## Numeric line-program foundation (SE07, partial)

```sh
make BUILD_DIR=build/symbol-line CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-line test-symbol-line-native
```

Unit cases cover line versions 2–5, DWARF32/DWARF64, both byte orders and numeric
address widths 1/2/4/8. Fragmented feeds, exact contribution ends, incomplete
operands, header boundaries and unknown instructions check framing. Row cases
cover VLIW operation arithmetic, fixed advances, negative line changes, zero
lines, flags/reset behavior, distinct rows at equal addresses and lower-address
restarts in a new sequence. Integer limits include `INT64_MIN`, `UINT64_MAX` and
a VLIW advance whose intermediate operation total exceeds 64 bits while its
final address remains representable.

Capacity failures expose no matrix prefix. Dynamic legacy file records retain
name spans and all three numeric operands without reading source files. Tests
also cover unsupported version/addressing profiles, malformed opcode arities,
long framed extension operands, invalid-init state preservation, incomplete EOF,
suspended-operation discard and a 520-row program crossing multiple feed slices.

The native target decodes the maintained linked C++ fixtures with DWARF 4 and 5.
It checks uniform address width independently against every CU header, traverses
all line contributions, verifies final sequence closure and observes exact ELF
`main` addresses in numeric rows. It also builds complete native unit/tree
inventories, resolves every direct CU line reference against sequentially reached
contribution boundaries, decodes each variable prologue and validates ordinary
row file indexes. Inline and external path strings are checked using explicitly
selected sections and the bounded string reader. Private read-only fixture copies
satisfy the production reader's backing contract; the original build outputs
remain unchanged. This does not establish source correspondence, runtime mapping,
executable ranges or general producer compatibility.

Additional focused targets exercise the prologue and direct-reference components:

```sh
make BUILD_DIR=build/symbol-line-files CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-line-files test-symbol-line-reference test-symbol-line-native
```

Prologue cases span versions 2–5, both offset formats and byte orders, and
fragmented feeds. They preserve duplicate basenames, raw 16-byte MD5 spans,
string dependencies and repeated vendor fields. Unknown safely framed metadata
reports partial coverage; unknown framing, illegal standard pairings, conflicting
schemas, truncated operands and resource failure expose no successful view.
The largest encoded schema, exact/insufficient capacities, oversized counts,
520 entries, long names, empty inventories, incomplete EOF and suspended discard
exercise work and ownership boundaries.

Reference cases scan root scopes larger than one service slice, including an
identical duplicate near the end. Absence, conflict, malformed class/span,
wrong backing/unit/root/abbreviation context, partial/type roots and indirect
section-offset encodings remain distinct. These metadata checks perform no
filesystem discovery, source opening or debugger operations. Composed source
mapping/correspondence, executable-range and Source-preparation checks are
covered by the later focused targets below under the
[line-program contract](native-symbol-engine.md#line-program-foundation-se07-partial).

## Code-range foundation (SE07, partial)

```sh
make BUILD_DIR=build/symbol-ranges CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-indexed-tables test-symbol-ranges \
  test-symbol-line-native test-symbol-ranges-native
```

The table target checks both offset formats, both byte orders and address widths
1/2/4/8 at nonzero contribution offsets. Address and range-offset framing remain
separate. Cases cover index bounds, offsets relative to the offset array,
truncated headers/entries, unsupported versions/widths/selectors, malformed
payload lengths and preserved failure outputs.

Range cases cover both versions/byte orders, all numeric widths and fragmented
feeds. Every standard version-5 kind is exercised, including explicit indexed
address requests, unavailable dependencies and wrong-context supply rejection.
Zero bases differ from missing bases. Base/end records, empty intervals and
physical order remain available after interval sorting. Cases include reversed
bounds, target-width/64-bit overflow, unknown opcodes, wide LEB operands,
resource limits, overlap, EOF, adjacent-list bytes, suspended discard and 520
reverse-ordered intervals requiring multiple bounded sort/finish slices.

The native targets compose line, file and CU metadata from the maintained C++
fixtures with exact root range/base attributes. The disjoint target builds the
same sources with `-ffunction-sections -Wl,--sort-section=name` and requires a
multi-interval CU. All lists are reached by sequential traversal, intervals lie
within file-backed executable ELF segments, and associated ordinary line rows
are covered. GCC DWARF 4/5 fixtures currently use direct section offsets without
indexed address operands; authored cases cover indexed encodings separately.
These checks do not establish every producer profile, source correspondence,
instruction boundaries, standalone entry points, runtime mapping or target access.
The [authoritative range contract](native-symbol-engine.md#code-range-foundation-se07-partial)
retains the remaining Source/consumer gates.

### Direct code attributes

```sh
make BUILD_DIR=build/symbol-code-attributes CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-code-attributes test-symbol-line-native test-symbol-ranges-native
```

Authored checks independently vary unit version, offset format, numeric address
width and bounded step allowance. They cover complete absence, late duplicate
attributes, direct/indirect address forms, supported constant high-PC lengths,
indexed addresses, range offsets/indexes, explicit root table bases and physical
unit/tree mismatches. Implicit constants require the exact abbreviation context
and matching physical owner; wrong supplies preserve the request, unavailable
dependencies fail explicitly, and a 520-entry schema requires multiple steps.
Negative/reversed/overflowing intervals, incompatible attributes, unsupported
constants and failed-output preservation remain distinct observations.

Both native profiles interpret every DIE and check direct intervals against
file-backed executable ELF storage. The range decoder consumes the interpreted
root facts while independent attribute lookups check their physical coordinates
and numeric values. These tests establish neither source correspondence nor
resolved indexed addresses or runtime authority. See the
[authoritative contract](native-symbol-engine.md#direct-code-attributes-se07-partial).

### Indexed-table inventories and association

```sh
make BUILD_DIR=build/symbol-tables CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-tables test-symbol-tables-native test-symbol-indexed-tables
```

Authored retained-file cases vary ELF32/64, byte order, DWARF32/64, address widths
and table kind. A selected section contains mixed-format contributions, an opaque
unknown version, an empty contribution and adjacent headers. Checks cover exact
CU bases, interior-offset rejection, width mismatches, missing bases, unsupported
coverage, complete entry reads and checked range targets. A 520-contribution case
requires several bounded binding steps. Failure injection covers late malformed
headers, allocation/reservation exhaustion, interrupted/short/error/EOF reads,
descriptor properties/replacement, malformed selected entries, unsupported
selectors, cancellation and charge restoration. Empty sections still check the
retained descriptor. Supported short headers remain malformed while safely framed
unknown versions remain unsupported.

The native target composes the maintained ordinary/disjoint DWARF 4 and 5 C++ fixtures with production
sections, units, abbreviations, DIEs, direct code facts, table inventories, CU
bindings and selected entry readers, then boundary indexes, code-location composition
and semantic range decoding. Independent libelf bytes check each numeric
entry. Default GCC fixtures may use direct offsets without address tables; they
do not by themselves qualify indexed code references.

An optional Clang producer profile exercises actual indexed addresses and range
offset arrays, using the same maintained sources and native harness:

```sh
make BUILD_DIR=build/symbol-tables-llvm CXX=clang++ \
  build/symbol-tables-llvm/symbol-fixture-dwarf5 \
  build/symbol-tables-llvm/symbol-fixture-ranges-dwarf5
build/symbol-tables/test-symbol-tables-native \
  build/symbol-tables-llvm/symbol-fixture-dwarf5 --indexed
build/symbol-tables/test-symbol-tables-native \
  build/symbol-tables-llvm/symbol-fixture-ranges-dwarf5 --indexed
```

`--indexed` requires observed indexed code facts. Clang is optional for this
additional producer check and is not required by the default test target. Compare
the recorded tables/entries with `readelf --debug-dump=addr --wide` and
`readelf --debug-dump=Ranges --wide`. Header/entry results alone do not establish list
boundaries, complete code locations, source correspondence or runtime authority;
see the [association contract](native-symbol-engine.md#indexed-table-association-se07-partial).


### Range boundaries and composed code locations

```sh
make BUILD_DIR=build/symbol-locations CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-range-index test-symbol-code-locations test-symbol-tables-native
```

Boundary cases cover every standard range encoding, legacy fixed pairs, all
supported numeric address widths, both byte orders, padding, independently
selected suffixes, operand-interior rejection, arbitrarily wide LEB framing,
segmented/wider structural framing and 600-entry bounded linking. Truncated
operands, missing end markers, unknown opcodes, arena exhaustion, invalid
requests, EOF and cancellation cannot publish a trusted prefix. Numeric semantic
support remains narrower than structural framing.

Location checks cross address widths, byte order and independent offset formats.
They require exact code/root/table/entry identity and distinguish dependency,
invalid context, malformed arithmetic, explicit zero base and absent base.
Complete boundary scopes feed exact semantic requests, including empty suffixes
and missing-base failures. The native target interprets every DIE's supported
PC/range facts in ordinary and disjoint GCC DWARF 4/5 fixtures. Optional Clang
profiles above additionally require indexed addresses/range references. Decoded
intervals must fit executable, file-backed ELF segments; compare exact physical
DIE offsets and intervals against `readelf --debug-dump=info --wide` and
`readelf --debug-dump=Ranges --wide`. These checks establish metadata behavior,
not runtime mapping, source correspondence or instruction/standalone entry proof.
See the [composition contract](native-symbol-engine.md#code-location-composition-se07-partial).


### Source-file provenance, paths and recorded digests

```sh
make BUILD_DIR=build/symbol-source CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-source-file test-symbol-source-path test-symbol-md5 \
  test-symbol-source-native
```

File selection checks versions 2–5, row versus declaration/call zero, exact
initial/dynamic offsets, event visibility, independent directories, string
references, missing sections, unsupported forms, partial optional metadata and
invalid contexts. Path checks preserve lexical bytes, require explicit relative
context, distinguish component-prefix mappings from basename guesses, and retain
ambiguity until a matching rule is selected. Capacity and invalid-byte failures
cannot expose a truncated candidate. Boundary cases include paths longer than
the existing Source limit, without changing that consumer limit.

MD5 checks use published RFC 1321 vectors, fragmented updates, padding/block
boundaries, a million-byte vector and poisoned input/length/finalization failures.
The native target composes retained ELF/DWARF parsing, exact unit references,
file selection, bounded strings and paths over ordinary/disjoint DWARF 4/5
fixtures. Distinct `left/definition.cpp` and `right/definition.cpp` retain their
unit/table/file identities. Compare full paths and indexes against
`readelf --debug-dump=info --wide` and `readelf --debug-dump=rawline --wide`.

An optional Clang producer profile uses the maintained sources to include actual
recorded MD5 fields:

```sh
make BUILD_DIR=build/symbol-source-llvm CXX=clang++ \
  build/symbol-source-llvm/symbol-fixture-dwarf5 \
  build/symbol-source-llvm/symbol-fixture-ranges-dwarf5
build/symbol-source/test-symbol-source-native \
  build/symbol-source-llvm/symbol-fixture-dwarf5 --md5
build/symbol-source/test-symbol-source-native \
  build/symbol-source-llvm/symbol-fixture-ranges-dwarf5 --md5
```

`--md5` requires observed checksum matches and changed-byte mismatches. Only this
explicit fixture harness opens the resolved local fixture paths; the production
components perform no source access. A digest alone supplies no displayed-byte
lifetime, runtime mapping or access authority; the next section covers the
raw-byte lease binding. Clang remains optional. See the
[source-file/path contract](native-symbol-engine.md#source-file-provenance-and-paths-se07-partial).


### Exact Source preparation and displayed-byte correspondence

```sh
make BUILD_DIR=build/symbol-source-preparation CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-source-context test-symbol-source-prepare test-symbol-source-check \
  test-symbol-source-native test-symbol-constants test-symbol-inline-details
```

Context tests compare full recorded/local paths, preserve differing CU and line
contexts, reject wrong physical roots and require explicit ambiguous choices.
Preparation tests compose direct declaration/call constants, exact row selections,
DWARF 4/5 range decoding in both byte orders and bounded 520-row sets. They cover
repeated addresses/operation indexes, end/unattributed rows, missing ranges,
wrong dependencies, consumer limits, capacity failure and cancellation without a
usable prefix. Source-check tests distinguish recorded, match, mismatch and stale
states for exact immutable raw-byte leases; incomplete snapshots never match.

The native harness now composes complete Source contexts and browsing preparation
for every non-end fixture row, plus direct function/row associations where that
producer profile supplies direct PCs. It preserves the exact physical DIE and
row, checking half-open membership rather than inferring an entry point. Its
separate indexed/disjoint native range coverage remains in
`test-symbol-tables-native`; authored Source-preparation tests compose those list
interfaces with semantic decoding. The optional Clang MD5 commands above also
exercise source-revision expiry and a changed-byte mismatch through `source_check`.
No production component opens a local source file or sends debugger traffic.

Compare `PREPARED` unit/DIE/address records with `readelf --debug-dump=info --wide`,
and `SOURCE`/`CHECKSUM` records with raw-line metadata and an independent source
digest. These are host foundation checks. Existing Source UI behavior remains
unchanged; native UI integration and live actions retain SE11/15. See the
[preparation contract](native-symbol-engine.md#source-preparation-and-byte-correspondence-se07).


### Debug companion metadata and CRC32

GNU `objcopy` is required for the maintained native companion fixture:

```sh
make BUILD_DIR=build/symbol-companions CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-crc32 test-symbol-companion-metadata test-symbol-companion-native
```

CRC checks include the IEEE check string, empty and binary inputs, fragmented
updates, a 64 KiB boundary, a million-byte stream, exact final lengths and
poisoned failures. Metadata cases cover both byte orders, note alignment 4/8,
all debuglink padding widths, nonzero opaque padding, invalid/truncated extents,
unsupported basenames, unknown notes, late malformed data, duplicate IDs,
caller-capacity failure and IDs larger than a service slice. Invalid API requests
preserve state. Complete-scope failure cannot expose a usable prefix.

The native fixture uses `objcopy --only-keep-debug` and
`objcopy --strip-debug --add-gnu-debuglink=...` to create a linked pair with spaces
in its directory and debug filename. The harness freezes both files independently
before examining them through the retained-section decoder. It compares complete
companion CRC bytes, checks matching opaque build IDs across all note sections
and requires a changed-copy-byte checksum mismatch. Neither fixture is executed.
All reader allocations and temporary descriptors are released.

Compare the reported ID with `readelf --notes --wide`, the link bytes with
`readelf --hex-dump=.gnu_debuglink --wide`, and the complete debug-file CRC with
an independent implementation. Matching metadata is fixture evidence, not
production discovery, attachment or target access. The authoritative
[scope/profile contract](native-symbol-engine.md#companion-metadata-foundation-se08-partial)
keeps those responsibilities separate.

An optional Linux x86-64 check uses an i386-capable compiler/linker, without
multilib C runtime libraries. It supplies a short opaque ID and renames its note
section to exercise recognition independently of the conventional section name:

```sh
mkdir -p build/companion32
cc -m32 -nostdlib -fno-pie -no-pie -g -O0 -std=c17 -Wall -Wextra -Werror \
  -Wl,-e,main -Wl,--build-id=0x0123456789abcdef \
  tests/fixtures/native/companion.c -o build/companion32/fixture
objcopy --only-keep-debug --rename-section .note.gnu.build-id=.note.custom-id \
  build/companion32/fixture build/companion32/fixture.debug
objcopy --strip-debug --rename-section .note.gnu.build-id=.note.custom-id \
  --add-gnu-debuglink=build/companion32/fixture.debug \
  build/companion32/fixture build/companion32/primary
build/symbol-companions/test-symbol-companion-native \
  build/companion32/primary build/companion32/fixture.debug
```

This inspects ELF32 metadata without running the target and does not qualify a
physical architecture or remote backend.


### Local debug companion candidates and relationship receipts

```sh
make BUILD_DIR=build/symbol-companion-discovery CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-companion-paths test-symbol-companion-scan \
  test-symbol-companion-discovery
```

The path checks cover GNU route order, complete root validation, binary build-ID
hex, duplicate paths with distinct ordinals, basename rejection and exact
capacity failure. The scanner fixtures cover ELF32/64 in both byte orders,
complete section inventories, missing/compressed names, note alignment 4/8,
conflicts across notes/sections, malformed late data and unavailable capacities.
Receipt checks reject truncated/extended or inconsistent framing without changing
the previous output. Allocation failure and destruction at every service boundary
through completion must restore all construction charges and preserve borrowed
descriptors.

The discovery harness starts a real supervised helper, freezes independent copies
of the native `objcopy` pair, grants growth only after logical reservation, and
compares complete CRC/build-ID receipts. It replaces the origin bytes and tries a
missing subsequent candidate; retained metadata remains unchanged. Separate
injections reject decoder receipt allocation, temporary IPC serialization and
wire publication. Each must return one resource failure with no usable prefix;
a subsequent small ELF receipt must still succeed. These injections exist only
in the test executable's private worker entry. Production has no fault switch.
The harness also checks malformed operation arguments, disabled decoder policy,
exact backing keys, complete cleanup and process retirement.

Use the [authoritative supported profile](native-symbol-engine.md#companion-discovery-and-relationship-foundation-se08-partial)
when interpreting these checks. This is explicit local host metadata acquisition,
not automatic frontend loading, attachment lifetime or target qualification.
The existing `test-symbol-operation`, `test-symbol-inspect`, `test-symbol-resource`,
`test-symbol-helper` and `test-symbol-wire` checks cover shared helper behavior.


### Companion attachment and lifetime ownership

```sh
make BUILD_DIR=build/symbol-companion-attachment CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-companion-owner test-symbol-companion-attach test-symbol-artifact
```

The owner harness uses controlled completion frames to test exact request/process
scope, receipt rejection, fact publication, revision fences, direct inventory
captures and origin narrowing. It checks overlapping owners, allocation failure,
count/admission limits, late offers, cancellation, closure/withdrawal and explicit
retry after failed cleanup. Those synthetic frames test ownership, not ELF
validity. The artifact harness also checks that a proven shared backing's actual
slot differs from the independent context and that content evidence survives a
membership revision while strict query eligibility does not.

The attachment harness uses the supervised helper and maintained `objcopy`
primary/debug pair. It exercises independent admission, complete receipt retention,
both relationship routes, missing and CRC-mismatched candidates, cancellation at
an acquisition offer, atomic attachment, fixed captured inventory, helper
replacement, detach, primary closure and exact confirmed backing cleanup. Leases
delay eviction without releasing charges. No GDB session or target is started.

The same executable accepts an independently generated ELF32 pair from the
[companion metadata setup](#debug-companion-metadata-and-crc32):

```sh
build/symbol-companion-attachment/test-symbol-companion-attach \
  "$PWD/build/symbol-companion-attachment/the-bugger" \
  "$PWD/build/companion32/primary" "$PWD/build/companion32/fixture.debug"
```

For focused memory-lifetime checks, build these two harness executables with
Clang `-fsanitize=address,undefined -fno-omit-frame-pointer` in a separate directory.
Pass the instrumented attachment harness itself as its helper executable to cover
both sides of acquisition, inspection and cleanup. Set
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
This does not establish a sanitized application matrix or physical qualification.
The [authoritative ownership profile](native-symbol-engine.md#companion-attachment-and-lifetime-foundation-se08)
retains the production-sizing and consumer-integration boundaries.


### Discovery index and query core

```sh
make BUILD_DIR=build/symbol-search CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-search test-symbol-search-native
```

The unit harness compares streaming exact/prefix/substring results with an
independent brute-force oracle over 1,200 binary/case/chunk combinations. It also
checks complete ordering and filters over 600 records, names with identical first
256 bytes, explicit empty browsing, missing versus empty fields, valid zero versus
missing coordinates, physical-ID duplicates, origin/provenance distinctions,
cancellation, constructor allocation failures, size overflow and exact/one-under
account boundaries. Provider scratch can be discarded after index construction;
full copied text still controls search and ordering.

The native harness copies an explicitly selected linked ELF fixture into protected
read-only local storage, validates its directory and both symbol tables with the
native decoders, and compares full names against libelf. The exported `main`
definition appears separately in `.symtab` and `.dynsym`. Default DWARF provenance
finds neither; explicit table filters find one or both physical entries. The
fixture is never executed and no GDB session is created. The original adapter
remains an independent comparison for the production ELF provider described below;
DWARF multi-unit and helper/publication integration remain incomplete.

For focused memory checks, build these two harnesses in a separate directory with
Clang `-fsanitize=address,undefined -fno-omit-frame-pointer`, then run with
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
Use the [core contract](native-symbol-engine.md#reusable-index-and-query-core-se09-partial)
when interpreting results: window publication, scoped evidence, reconstruction,
production sizing and UI acceptance remain separate gates.


### Bounded discovery windows

```sh
make BUILD_DIR=build/symbol-window CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-window test-symbol-search
```

The window harness checks all 600 matches across three canonical intervals,
identical truncated summaries, exact physical IDs, all name-field match bits,
source/origin provenance, binary bytes, missing/empty fields and zero coordinate
availability. It compares payload bytes after discarding and rebuilding the
index with reversed provider order. Completed windows survive source-query/index
and decoder-input destruction. Separate checks cover empty and 1/255/256/257-row
boundaries, Previous/Next, malformed headers/rows, unknown versions, duplicate IDs,
reserved flags, length/truncation contradictions, large integer boundaries,
truncated/trailing data and 400 deterministic frame mutations.

Allocation-failure injection, exact/one-under account limits, concurrent
old/candidate pressure and cancellation during construction/decoding check that
failure publishes no prefix, preserves the old window and releases all ownership
on discard. For focused memory-lifetime checking, build `test-symbol-window` with
Clang `-fsanitize=address,undefined -fno-omit-frame-pointer` and run with
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
These are core/codec checks, not helper-protocol, native-provider, evidence-owner,
UI, runtime or worker-restart acceptance. See the
[authoritative window contract](native-symbol-engine.md#bounded-display-windows-and-payloads-se09-partial).


### Explicit ELF discovery catalogs

```sh
make BUILD_DIR=build/symbol-elf-catalog CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-elf-catalog test-symbol-search-native
```

The catalog unit harness decodes protected synthetic linked ELF32/ELF64 files in
both byte orders, with raw names up to 70,000 bytes. It checks explicit table
selection, local and unnamed definitions, TLS metadata, undefined/special/untyped/
unsupported entries, absent tables, unavailable formats and a malformed second
table after a valid first one. Exact prefilter entry limits, allocation injection,
construction high-water exact/one-under bounds, exhausted index budgets, invalid
captures, reader errors, missing close-on-exec and partial cancellation all retain
ownership accounting and expose no usable prefix. Unknown reader/protection
failures must not be classified as incomplete format coverage.

The native harness compares the production provider's complete names and physical
IDs against its existing decoder/libelf adapter, then runs explicit ELF and default
DWARF query selections through window construction and codec decoding. Ordinary
and qualified name fields remain absent; raw ELF linkage matches are reported as
such. Provider scratch can be retired before queries, and source queries before
window decoding. This does not establish helper dispatch or frontend publication.

For focused buffer/lifetime checks, build both harness executables with Clang
`-fsanitize=address,undefined -fno-omit-frame-pointer` in a separate directory and
run with `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. Pass the ordinary `search-fixture` path to the
native harness; the fixture is metadata input and is never executed. Consult the
[provider contract](native-symbol-engine.md#explicit-elf-discovery-provider-se09-partial)
for coverage and the remaining evidence, sizing and consumer boundaries.


### Retained DWARF source inventories

```sh
make BUILD_DIR=build/symbol-dwarf-sources CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-sources test-symbol-dwarf-sources-native
```

The unit harness uses protected synthetic ELF32/64 in both byte orders. It covers
mixed DWARF 4/5 and DWARF32/64, partial/type units, exact abbreviation sharing,
physical DIE lookup, explicit INFO association and whole-inventory signature
uniqueness. Unknown headers, unavailable schemas/sections, missing associations,
conflicts and malformed later units retain distinct outcomes. Every count ceiling,
allocation failure, exact/one-under allocation-account peak, construction
cancellation point and descriptor/read failure is checked for complete cleanup
and absence of partial publication.

The native harness reads the maintained DWARF4, DWARF5 and DWARF4 type-unit C++
fixtures without executing them. libelf supplies explicit section-role selections;
native inventories retain every supported unit and DIE. Exact broker results are
compared with the selected native tree and direct unit-reference lookup. Real
signature-reference attributes must resolve to the unique selected type unit.
Fixture-assigned captures are not artifact-admission or runtime evidence.

For focused ownership checks, build the two harness executables with Clang
`-fsanitize=address,undefined -fno-omit-frame-pointer` in a separate directory, then
run with `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The native harness takes the three ordinary
`symbol-fixture-dwarf4`, `symbol-fixture-dwarf5` and `symbol-fixture-type-units`
paths in that order. These checks do not establish semantic DWARF search, helper
integration, production sizing or frontend publication. See the
[source contract](native-symbol-engine.md#retained-dwarf-sources-and-exact-lookup-se09-partial).


### Composed DWARF semantic contexts

```sh
make BUILD_DIR=build/symbol-dwarf-semantics CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-semantics test-symbol-dwarf-semantics-native
```

The synthetic harness decodes protected ELF32/64 in both byte orders with
DWARF 4/5. It exercises cross-unit specification/origin links, direct declaration
roles, local/nonlocal data, inline ancestry, explicit INFO associations and
missing/interior targets. Duplicate attributes, relationship and mixed lexical/
relationship cycles, incompatible tags, unknown parents, unavailable headers,
malformed flags and unsupported inline codes retain their own failures.

Every construction cancellation point, allocation failure through complete
success, child/aggregate allocation high water and exact/one-under budget boundary
must release all charges. Capacity exhaustion must expose no successful prefix.
Very large configured ceilings still allocate only inventory-bounded arenas and
requested proofs. Wrapped `pread` rejects file reads during semantic composition.

The native harness reads the maintained C++ DWARF4, DWARF5 and type-unit fixtures
without executing them. It checks direct roles, both data localities, cross-record
contexts and abstract/concrete inline metadata. Test-assigned captures do not
establish artifact-admission or runtime evidence. For focused borrowed-pointer
and cleanup checks, build the two harnesses with Clang ASan/UBSan in a separate
directory and use `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The native executable takes the three ordinary
fixture paths in DWARF4, DWARF5, type-unit order. Full production sizing, semantic
catalog integration, helper/publication and UI acceptance remain separate; see the
[semantic contract](native-symbol-engine.md#composed-dwarf-semantic-context-se09-partial).


### Composed DWARF names

```sh
make BUILD_DIR=build/symbol-dwarf-names CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-names test-symbol-dwarf-names-native
```

The unit harness composes actual protected ELF32/64 and DWARF4/5 in both byte
orders through source ownership, semantic contexts, inherited text, qualification
and complete byte materialization. It checks cross-unit names, raw non-ASCII
bytes, empty/absent fields, anonymous contexts, unsupported languages, duplicate
fields/languages, conflicting inherited owners and unterminated bounded strings.
A 70,000-byte name must retain its entire ordinary and qualified spelling.

The representative short-name case checks every construction cancellation point,
allocation failure through success, exact/one-under full-text and allocation
ceilings, aggregate exhaustion and complete cleanup. Reader errors expose no
prefix. Persistent EINTR must not advance progress; releasing the interruption
allows the same operation to complete. Wrapped reads enforce the service allowance.

The native harness reads maintained C++ DWARF4/5/type-unit fixtures without
execution. It compares complete ordinary/linkage bytes with independent libelf
section bytes, checks expected namespace/class qualification, and keeps duplicate
static definitions physically distinct. Local/unnamed contexts retain explicit
qualification limitations. Fixture captures are not artifact/runtime evidence.
Use a separate Clang ASan/UBSan build for the two harnesses, with
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
Pass the three ordinary fixture paths in DWARF4, DWARF5, type-unit order to the
native executable. These checks do not establish signature rendering, complete
catalog coverage, helper/frontend publication or F07 acceptance; see the
[name contract](native-symbol-engine.md#composed-dwarf-names-and-complete-bytes-se09-partial).

### Composed DWARF parameter sources

```sh
make test-symbol-dwarf-parameters
make test-symbol-dwarf-parameters-native
```

The synthetic harness exercises linked ELF32/64 in both byte orders and DWARF4/5:
explicit source correspondence, variadic and empty lists, unlinked partial lists,
contradictory one-to-one mappings, duplicate attributes and missing parameter
relationship targets. Successful results retain exact physical records; failed
results expose no view. All owned charges return to the starting account.

The native harness reads the maintained optimized DWARF4/5 C++ and DWARF4 type-unit
fixtures, without executing them or starting GDB. It independently enumerates
physical direct-child records to check each composed inventory. Wrapped reads
reject any file access during parameter-source composition. A representative
linked callable exercises every allocation-failure position, cancellation point,
invalid service arguments, aggregate count limits, exact/one-byte-under byte
budgets and parent-account exhaustion. Results are metadata evidence, not a
complete signature or production-sizing measurement. See the
[parameter-source contract](native-symbol-engine.md#composed-dwarf-parameter-sources-se09-partial).

### Composed DWARF type recipes and references

```sh
make test-symbol-dwarf-types
make test-symbol-dwarf-types-native
```

The synthetic harness covers ELF32/64 in both byte orders, DWARF4/5 and
DWARF32/64. Encoded cases exercise cross-unit references, unique/duplicate/missing
type signatures, unsupported type-unit coverage, supplementary references,
constructor chains, opaque named leaves, missing types, unknown constructors,
cycles, non-type/interior targets, duplicate fields, unnamed/unsupported
qualification and physical alternatives with identical leaf names. Reference-only
service performs zero file reads. Failures expose no view; explicit partial
recipes retain their limitations.

The representative supported chain exercises every allocation-failure position
and cancellation point, exact/one-byte-under construction budgets, parent-account
exhaustion, node/text ceilings, missing INFO bindings, invalid service arguments,
persistent interrupted reads without progress inflation and operational read
failure. All ownership is reclaimed through bounded cleanup.

The native harness reads the maintained optimized DWARF4/5 and DWARF4 type-unit
C++ fixtures without executing them or starting GDB. It checks type/object-pointer
fields, exact target lookup, retained leaf bytes against independent libelf section
bytes, and selected qualified spellings. Those compiler fixtures do not exercise
`ref_sig8` in the selected fields; encoded fixtures provide that coverage. See the
[type/reference contract](native-symbol-engine.md#composed-dwarf-type-recipes-and-references-se09-partial).

### Composed callable signatures

```sh
make test-symbol-dwarf-callable
make test-symbol-dwarf-callable-native
```

The encoded harness combines ELF32/64, both byte orders, DWARF4/5 and DWARF32/64
with ordinary/empty/variadic functions, recorded return absence, missing and
unsupported formal types, C prototype presence/absence, artificial arguments,
implicit objects, pointee-versus-pointer cv, lvalue method qualification, conflicting
ref qualifiers, duplicate type attributes, malformed flag classes and unsupported
or unnamed qualification. It checks complete signature bytes, a 70,000-byte name,
non-ASCII names and implicit language constants. Partial recipes retain both their
structured reasons and descriptive markers.

A representative request exercises every allocation-failure position and service
boundary for cancellation, exact/one-byte-under aggregate and signature budgets,
parent-account exhaustion, invalid service allowances, interrupted reads without
progress inflation, operational read failure and bounded complete cleanup. The
native harness reads the maintained optimized C++ DWARF4/5 and DWARF4 type-unit
fixtures. It checks physical callable identity, retained raw names, object roles,
static/instance classification, partial coverage and complete signature bytes.
It executes no fixture and starts no GDB session. See the
[callable-signature contract](native-symbol-engine.md#composed-callable-signatures-se09-partial).

### Composed declaration provenance

```sh
make test-symbol-dwarf-provenance
make test-symbol-dwarf-provenance-native
```

Encoded fixtures combine ELF32/64, both byte orders, DWARF32/64, DWARF4/5 and
independent line-table versions 2–5. They cover direct and cross-unit declaration
owners, multiple physical owners, mixed-unit coordinates, implicit constants,
missing/zero metadata, duplicate or malformed attributes, interior and malformed
line tables, empty programs, row-arena growth, legacy dynamic files, unsupported
opcodes, complete 70,000-byte paths, empty/invalid paths, relative compilation
context and conflicting DWARF5 derivations. Two requests exercise allocation
failure, cancellation, exact/one-byte-under accounting, parent exhaustion,
individual ceilings, interrupted-read progress and operational read failure.
The native harness reads maintained optimized DWARF4/5 and type-unit fixtures,
checking physical source owners, complete path bytes and full cleanup without
executing a fixture or starting GDB. Source checksum, live action and UI acceptance
remain separate. See the [declaration-provenance contract](native-symbol-engine.md#composed-declaration-provenance-se09-partial).

### DWARF catalogs and source alternatives

```sh
make test-symbol-source-index
make test-symbol-dwarf-catalog
make test-symbol-dwarf-catalog-native
```

The source-index harness checks complete owned path vectors, distinct physical
owners with equal paths, exact/prefix/substring filters over every alternative,
one result per record, matching and ordering beyond display summaries, window
status round trips, representability, allocation failure and exact budgets. The
existing search, window and native ELF harnesses remain relevant regressions.
Window framing uses private version 2; older/unknown versions remain unsupported.

Encoded catalog fixtures combine ELF32/64, both byte orders, DWARF32/64, DWARF4/5
and line versions 2–5 with inherited owners, missing/ambiguous/long paths,
malformed metadata, unsupported coverage and failure after a completed record.
They also check empty/type-only catalogs, missing required abbreviation dependencies,
framed unsupported unit kinds, nonlocal versus local data, declaration opt-in, metadata-origin filtering and excluded inline instances. A representative
request exercises every allocation-failure position and cancellation boundary,
shared construction/index peaks, explicit ceilings, read stalls and read failures.
The native harness preserves duplicate file statics and C++ methods, verifies
source-specific filters, and queries an index after provider/source-cache cleanup.
It reads the maintained fixtures without executing them or starting GDB.
See the [provider contract](native-symbol-engine.md#eligible-dwarf-catalog-and-index-se09-partial).

### Captured query scopes and independent evidence

```sh
make BUILD_DIR=build/symbol-query-scope CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-query-scope test-symbol-companion-owner test-symbol-artifact
```

The query-scope harness checks fixed selected/All Open membership, empty scopes,
origin narrowing, deterministic context ordering, independent duplicate origins,
request identity, registration/revision changes, exact evidence binding and
withdrawal propagation. Evidence cases cover typed scope/coverage, wrong work,
process and backing coordinates, copied claim ownership, allocation failure,
exact/one-byte-under parent and subsidiary budgets, candidate/capture saturation,
transitive dependency limits, cancellation and deferred nonrecursive reclamation.
A 129-group chain exercises the exact 128-ancestor boundary and rejects one more.

The companion-owner harness additionally captures an actual installed relationship
through the query-scope interface. It checks attachment invalidation, both physical
members, companion-only selection, detach invalidation and backing leases through
retirement. These are local authored metadata/ownership tests; no target access or
UI acceptance follows. See the [scope/evidence contract](native-symbol-engine.md#captured-query-scopes-and-owned-evidence-se09-partial).

### Supervised native discovery dispatch

```sh
make BUILD_DIR=build/symbol-discovery CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-discovery test-symbol-discovery-native \
  test-symbol-operation test-symbol-helper test-symbol-resource \
  test-symbol-companion-attach test-symbol-helper-native
```

The schema/ownership harness rejects malformed, truncated and unsupported build/
query frames, impossible capacities and stale handles without accessing an origin.
It covers early allocation failure and cancellation with all ownership released.
The native harness copies maintained DWARF4/5 and type-unit fixtures to protected
private backing, supplies explicit section roles, and uses a real private helper.
It checks shared construction after one consumer cancels, reusable indexes,
source/case filters, scoped coverage receipts, fixed committed-query identity,
cache exhaustion, drop while a query pins its index, process-generation fencing,
restart and unsupported dispatch before filesystem access. A standalone composition
also checks cancellation during construction and complete local account cleanup.

The existing operation/helper/resource/companion suites remain required when
changing retirement or framing. The helper-native check confirms a real GDB
process survives helper failure and answers structured MI without a target. These
checks establish host metadata/ownership behavior, not frontend publication,
physical validation, production sizing or F07 acceptance. See the
[dispatch contract](native-symbol-engine.md#supervised-discovery-dispatch-se09-partial).


### Atomic native result publication

```sh
make BUILD_DIR=build/symbol-publication CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-merged test-symbol-results-native \
  test-symbol-discovery test-symbol-discovery-native \
  test-symbol-query-scope test-symbol-window test-symbol-search test-symbol-source-index
```

The combined core checks full names beyond summary limits, 600 interleaved
physical records, all canonical windows, stable complete sequence witnesses,
invalid frames, cancellation and allocation failure with complete cleanup.
The native frontend harness drives a real private helper over two protected
DWARF fixtures. It checks independent evidence import, combined publication,
helper restart, explicit reconstruction, failed replacements, active cancellation,
resource rejection, superseding searches, inconsistent reconstruction and inert
historical display after closure. No target is attached or accessed.

The merge harness also reconstructs both indexes and compares every canonical
window byte for byte. It injects failure at every allocation in a complete merge
construction and cancels at 24 positions across its measured service sequence.
Malformed cases include duplicate physical rows, overflowing row lengths,
mismatched inner query identities and invalid canonical intervals.

The native harness additionally drives 32 independent result owners, simultaneous
replacement/cancellation, a 65th-job Busy rejection and 64 interests sharing one
BUILD alongside navigation. It exhausts evidence/reply/frontend candidate capacity,
withdraws membership and evidence, kills the owned helper during reconstruction,
waits for confirmed reap and explicitly reconstructs in a new process. Separate
injections distinguish parent Malformed failures, incomplete native diagnostics
and complete native metadata failures. The helper/isolation regressions check
completion provenance for actual worker results and parent failures. It checks
that invalid support cannot become historical display and that all owned accounts
return to zero. Its explicit decoder/cache/scope allowances are fixture settings,
not production sizing results. Distinct Search commits remain independent builds;
shared construction is explicitly attached through the dispatcher.

These are internal metadata/publication checks. See the
[publication contract](native-symbol-engine.md#atomic-combined-publication-and-reconstruction-se09-partial)
and [combined verification boundaries](native-symbol-engine.md#combined-discovery-verification-se09).
Production sizing, Symbols UI, live actions and physical qualification remain
separate gates.


## Native metadata sizing (SE10)

The optional measurement driver uses the production acquisition, decoder, helper,
index, wire and window owners. It never starts GDB or accesses a target. Its
libelf section-selection oracle is harness support, not native decoder logic.
Build and run it against an explicit linked artifact:

```sh
make BUILD_DIR=build/symbol-sizing CPPFLAGS=-D_FORTIFY_SOURCE=3 symbol-measure
build/symbol-sizing/symbol-measure /absolute/path/program.elf dwarf 1
build/symbol-sizing/symbol-measure /absolute/path/program.elf elf 1
```

The final argument selects 1–32 separately retained cache copies. Each successful
run measures frozen acquisition, a cold catalog in a new helper, first/warm/last
windows, retained indexes, concurrent acquisition/construction, cancellation after
first service and exact encoded-window reconstruction after explicit restart.
"Cold" does not mean the operating-system page cache was flushed. Output is JSON
with monotonic nanosecond durations, complete outcome/coverage, content digest,
charged current/peak ownership, payload sizes and parent-pump/frontend-decode step
maxima. Tool JSON/libelf overhead and allocator internals are excluded. The driver
asserts complete cleanup and exact reconstruction for supported successful scopes.
An exit status of zero means the measurement completed: inspect `outcome` and
coverage before classifying the native operation. A compressed unsupported scope
may correctly return zero records with an explicit coverage limitation.

Generate deterministic multi-unit C17 inputs with duplicate file statics and
long names; the output directory must be new:

```sh
python3 tools/symbol-corpus.py build/sizing-corpus --units 4 --records 256 --name-bytes 300
cc -std=c17 -Wall -Wextra -Werror -Wmissing-prototypes -O0 -g -gdwarf-5 \
  -fno-pie -no-pie -nostdlib -Wl,-e,sizing_entry \
  build/sizing-corpus/unit_*.c -o build/sizing-native.elf
build/symbol-sizing/symbol-measure build/sizing-native.elf dwarf 1
```

`corpus.json` records options and source SHA-256 values. `--records` means
function/global pairs per unit. Generation is bounded by unit, pair, name and
estimated source-byte limits; it never invokes a compiler. For an installed
cross-compiler, replace `cc` and host-only `-fno-pie -no-pie` with the appropriate
profile: ARM Cortex-M4 `-mcpu=cortex-m4 -mthumb -gdwarf-4`, Xtensa ESP32-S3
`-mlongcalls -gdwarf-4`, or RV32 `-march=rv32imac -mabi=ilp32 -gdwarf-5`.
Keep `-nostdlib -Wl,-e,sizing_entry`; these are linked decoder inputs, never run
on hardware. ARM `-mbig-endian` adds byte-order coverage. A second small corpus
with `--units 1 --records 8 --name-bytes 4096` stresses complete text beyond summaries.

A controlled resource probe uses a smaller explicitly selected decoder account:

```sh
TB_SYMBOL_DECODER_MIB=1 build/symbol-sizing/symbol-measure build/sizing-native.elf dwarf 1
```

Retain JSON/stderr separately for resource, malformed-section and compressed-section
inputs. Do not turn an operation failure into successful metadata coverage merely
because the measurement process completed. The [SE10 record](validation.md#se10-production-sizing--2026-11-30)
includes exact configurations, tools, measurements and limitations. This optional
benchmark is not added to `test-ci`; its support source participates in fortified
source compilation.

Focused regression checks cover hierarchical peak accounting, generation-bound
usage replies, detached pinned indexes, lazy/inert defaults and existing explicit
zero-decoder profiles. The native callable harness reports the composed
parameter/type/signature peak. The combined publication harness reports actual
frontend/evidence/construction peaks across 32 owners and pressure/failure paths:

```sh
make BUILD_DIR=build/se10-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-policy test-symbol-wire test-symbol-operation \
  test-symbol-discovery-native test-symbol-results-native \
  test-symbol-helper test-symbol-inspect test-symbol-resource \
  test-symbol-companion-discovery test-symbol-companion-attach \
  test-symbol-dwarf-callable-native
```

These checks qualify the bounded metadata profile. Full UI responsiveness,
remote protocols, runtime consumers and physical ARM/Xtensa/RISC-V acceptance
remain separate requirements.

## Keyboard interaction and contextual inspection

```sh
TERM=xterm-256color make BUILD_DIR=build/interaction-check CPPFLAGS=-D_FORTIFY_SOURCE=3 test-interactions
TERM=xterm-256color make BUILD_DIR=build/interaction-check CPPFLAGS=-D_FORTIFY_SOURCE=3 test-interactions-tmux
```

The PTY regressions exercise keyboard content entry, Ctrl+arrow routing from both
focus modes, row menus/dismissal, temporary dock restoration through 3/2/1 column
and short/tall transitions, and a keyboard-only native launch/Watch/Memory path.
Transfers preserve unread intent and literal fields. Existing keybind, navigation,
popup, Memory, variables, registers, context and terminal-cleanup harnesses cover
the shared dispatch and safety contracts. The variables fake-MI test checks that
root-expression extraction changes no revision and issues no read/children calls;
child display names cannot become transferred expressions. Preference tests cover
legacy thirty-entry maps, conflict-preserving extension and new-key round trips.

For interactive review:

1. Use F2, Ctrl+arrows, pane IDs and cycling at wide, intermediate and narrow
   widths, with tall and short heights. Repeat with nested/manual splits and Vim
   mode. Active pane, control/content mode and stepping-owner `[step]` must agree.
2. Open Shift+F10 and right-click on selected content. Dismiss with Escape or run
   a non-navigating action; row/scroll/focus must survive. Change execution context
   while a row menu is open: stale actions must require reopening. Temporarily
   unavailable actions must show a reason and reject every dispatch route.
3. Peek using F4 and Alt+1/2/3, including hidden columns, and dismiss. Proportions,
   focus and drafts must return; explicit layout changes remain intentional.
4. Transfer a root expression or fresh numeric register/instruction/frame address
   to a selected destination, including a minimized/hidden pane and an occupied
   Memory draft. No read/evaluation occurs before explicit destination submission.
5. Use `i` for cached safety details and `a`/Access for Memory range review. Cancel
   and confirm separately; consent must not trigger Read. Keep MMIO and uncertain
   write warnings visible and preserve independent verification.
6. Repeat rapid keyboard/wheel scrolling, stepping, refresh and menu/resize
   transitions in color, monochrome and tmux. Check retained borders/content,
   unchanged unrelated scroll positions and terminal restoration. PTY synchronized
   output counters complement visual inspection; they do not qualify every
   emulator/font or physical target.

The existing every-release native/three-SoC matrix remains required before a
release. Host PTY and fake-MI tests do not establish physical memory-access safety.

## Offline Symbols and Source UI (SE11)

The focused targets use maintained native DWARF/C++ and GNU companion fixtures:

```sh
make test-symbol-catalog-plan test-symbol-inspect
make test-symbol-browser test-symbol-discovery-native
make test-symbol-browser-tui test-symbol-browser-tmux
```

The catalog planner checks native section-role selection, bounded receipts,
unsupported coverage and malformed packet boundaries. Retained-byte reads include
whole-file, nonzero-offset and out-of-range requests. Native discovery tests
cover complete selected-record names, signatures, Source derivations and concrete
inline references without replacing physical identities.

The browser model test composes explicit Open and cancellation, malformed-file
rejection, independent contexts and pane queries, default DWARF/explicit ELF,
companions, exact details and retained Source. It checks binary/empty/long files,
byte and line ceilings, missing-file preservation, raw-byte MD5 match/mismatch,
scoped evidence withdrawal, allocation failure, cancellation, worker loss,
explicit restart/cleanup, historical closure, exact window reconstruction and
pane retirement/reuse. Final destruction requires zero retained frontend charges.
Synthetic MD5 evidence in this harness tests the consumer; it does not establish
that arbitrary real builds contain corresponding checksums.

The PTY test exercises mouse and keyboard/Vim paths with a custom row-menu
binding, literal paths containing spaces, Backspace/Enter, details-section
navigation, offline Source focus restoration, 80×20 and two-column resizing, and
confirmed terminal/shutdown cleanup. A separately configured fake MI peer records
commands after live-session startup; artifact/search/details/Source operations
must issue no value-producing, memory, execution, arbitrary Console or GDB symbol
discovery requests. This is an instrumented backend contract check, not physical
target validation. The same keyboard/Vim Symbols workflow also runs through tmux. Existing
interaction and popup suites cover the shared menu,
input and rendering paths both directly and through tmux.

For interactive review:

1. Open **Offline artifacts**, admit a DWARF fixture and explicitly Search for
   duplicate file statics. Confirm separate physical identities and provenance.
2. Edit matching/filter/scope drafts without Search; verify the previous result
   stays visible. Commit an empty ELF browse with over 256 matches and traverse
   windows in both directions.
3. Inspect full field pages and multiple Source derivations at 80×20. Browse a
   recorded file, then a reviewed mapping; inspect checksum/limited-preview
   status and horizontal scrolling. Close the preview and check the old viewport.
4. Discover/attach and detach a local companion. Check primary survival on a
   missing or mismatched candidate and recommit searches after inventory changes.
5. Use keyboard, mouse, Vim/custom bindings, split panes and repeated three/two/
   one-column transitions. Confirm independent queries and selected-row menus.
6. Cancel and replace pending work, close a selected artifact and explicitly
   restart a failed helper. Check historical non-advanceability, exact eligible
   reconstruction, cleanup retry diagnostics and unrelated live GDB operation.

Recorded automated results do not replace human visual review, full fortified
host validation or the release hardware matrix. Native runtime consumers and
saved intent have independent SE12–SE16 gates below; F07 acceptance remains separate.


## Native runtime preparation (SE12)

Focused preparation checks use the existing native browser fixtures without its
broader self-reconstruction scenarios:

```sh
make test-symbol-location test-symbol-code-locations
make test-symbol-query-scope test-symbol-preparation
make test-controller
```

`test-symbol-location` covers exact standalone addr/addrx framing, byte order and
address widths, truncation/overflow, trailing operations, constx rejection and
ordinary ELF storage versus TLS/special symbols. Code-location checks verify the
exact CU, address contribution and selected entry rather than a numerically
matching address from another unit.

The query-scope harness also exercises prepared-fact accounting, allocation
failure, retained scoped evidence, exact Watch footprints, section-specific
relocation, mapping conflicts and overflow, reviewed/backend provenance,
repeated-load withdrawal and independent authorization. The controller harness
revokes a queued guard before transmission and verifies a stale completion
without a backend reply; ordinary requests retain their existing behavior.

`test-symbol-preparation` composes explicit admission/search with exact DWARF
and ELF data/code preparation, duplicate identities, Source derivations, shared
pane-slot rejection, helper restart and artifact closure/confirmed cleanup. It
creates no debugger connection. The complete browser target includes these cases
alongside its broader discovery, companion, Source and reconstruction regressions.
The real-GDB context harness additionally verifies metadata-only runtime stamps
at stopped thread/frame contexts without selecting or qualifying an instance.

These checks establish the [preparation contracts](native-symbol-engine.md#runtime-preparation-foundation-se12),
not backend correspondence qualification, native Watch/Memory/Source-action
acceptance or physical target safety. The fresh fortified host baseline, complete
analysis and fortified test-source compilation remain separate verification.


## Native Watch consumers (SE13)

```sh
make test-symbol-scalar test-native-watch
make test-symbol-location test-symbol-query-scope test-symbol-preparation
make test-setup-capture test-symbol-browser-tui test-symbol-browser-tmux
```

The scalar harness tests exact endian storage, signed bounds, bool/enum values,
nearest-even float midpoint/subnormal/overflow vectors, finite bit-pattern
round trips and host rounding-mode independence. The preparation harness adds
real GCC DWARF enum, boolean, pointer, float/double and const-type examples.
The wire/evidence harnesses check complete receipts, retained scalar ownership,
malformed padding and publication/accounting failures.

`test-native-watch` uses authored qualified evidence and the existing fake MI
peer. It checks inert transfer/session retention, separation from expression records,
exact reads, zero formatting traffic, malformed/partial replies, resume races,
representation/authorization revocation, Review cancellation, bounds rejection,
write acknowledgement without automatic verification, explicit mismatching-byte
verification and uncertain-write reconciliation. It does not qualify the fake
peer as a production backend or establish physical memory behavior.

The browser terminal harness transfers an exact selected definition through the
existing destination review, displays/removes the unread native row, and checks
that these interactions send no value-producing MI commands. Mouse, keyboard,
Vim/custom bindings, resizing, input editing, confirmed terminal restoration and
tmux use the same harness. Human visual review remains separate.

For manual inspection, open the linked Symbols fixture without GDB, explicitly
search a supported global, select **Options → Selected data to native Watch
intent (no read)** and confirm a Watches destination. Expect an unread native row
and complete identity in Details. Read stays unavailable without a qualified
adapter. Cancel transfer, change selection during preparation and repeat in a
narrow terminal; no stale selection may publish or trigger a target read. Save
review must retain versioned native intent separately from ordinary expression
Watches. Reload must leave it unreassociated and unread. These steps do not
establish live profile acceptance.


## Native Memory drafts (SE14)

```sh
make test-native-memory test-native-watch
make test-m10-model test-setup-capture
make test-symbol-browser-tui test-symbol-browser-tmux
```

The native Memory target reuses the native selection/fake-MI harness in a separate
Memory scenario. It checks draft-only replacement and failure preservation,
independent panes, no default live access, full-range authorization, exact reads
without expression evaluation, queued revocation, malformed/partial replies,
declared-MMIO exclusion, explicit mode changes, running-target transfer and
session retention without restoring an adapter. Shared model, fact and guard
charges must return to zero. The setup scenario verifies native Memory and Watch
omissions while preserving ordinary expressions.

The terminal harness covers Symbols and native Watch transfers to Memory,
destination replacement/reveal, keyboard focus, narrow rendering and tmux. Its
traffic assertions prohibit value-producing operations during transfer and
navigation. Existing Memory and setup harnesses regress ordinary behavior.
Authored mapping receipts do not qualify a production adapter or physical access.

For visual review, transfer a selected data definition from offline Symbols to
Memory. Expect a native placeholder and exact draft identity, with no sample or
read. Cancel a subsequent replacement and verify the draft remains; confirm it
and verify other panes are unchanged. Exercise keyboard/Mouse and compact
layouts. Without a qualified live adapter, Go must remain unavailable. With a
separately qualified test profile, Go must require the complete authorized
ordinary range and reject declared MMIO without generic byte access. Relative
native paging and native byte mutation remain explicitly unsupported.

## Native Source actions and Console (SE15)

```sh
make test-native-break test-controller
make build/test-code build/test-mmio build/fake-mi
build/test-code "$PWD/build/fake-mi"
build/test-mmio "$PWD/build/fake-mi"
```

The native action harness uses authored immutable code/Source facts and a
controlled MI peer. It checks complete managed sets, disabled configuration and
verification before enable, per-member ignore counts, zero-operation unavailable
intent, nearby-line confirmation, exact bounded Disassembly without evaluation,
proof withdrawal and preservation of prior listings. It also exercises resource
failure, pending-work fencing, cancelled retirement, running-state refusal,
run-to cleanup, unknown IDs, conflicting ownership, incomplete inventories and
preservation of unrelated breakpoints. References and prepared-account charges
must return to zero after teardown.

Controller coverage includes generic interpreter rejection, typed frontend CLI,
review without mutation, stale reviews, zero-installation disqualification,
retirement fencing, late installation prevention and final transmission checks.
Authorizing arbitrary transmission is irreversible even if enqueue fails.
Existing Code/MMIO and native Watch/Memory harnesses regress their independent
contracts; typed frontend operations do not acquire arbitrary Console provenance.

The native Console PTY scenario checks first-command review, cancellation without
execution, draft/focus preservation, keyboard approval, 80×20 resizing and real
tmux. Keyboard-only debugging and custom/Vim bindings cover the same review path.
These are automated terminal scenarios, not a maintainer visual acceptance claim.

For visual review, open a native session and enter a Console command. Expect the
permanent-disqualification warning with zero installations. Cancel, verify the
unchanged draft, submit again and approve deliberately. Inspect command byte pages
for a long command. With a separately qualified native action producer, inspect
managed member identities and outcomes in Breakpoints, compare the Console
Locations pages, decline a review, then test confirmed retirement. Attempt approval
while running: it must require an explicit stop/retry without interrupt/resume.
Exercise failed retirement and stale reviews while preserving unrelated breakpoints.

Authored receipts do not qualify a production Source-row provider, loader profile,
GDB version, remote adapter or physical target. No live native profile is enabled
by default. Native setup serialization follows the separate SE16 contract;
release/F07 acceptance still requires the complete consumer, backend and
physical-target matrix.


## Native setup compatibility (SE16)

The [native setup contract](native-symbol-engine.md#inert-native-setup-compatibility-se16)
extends existing profiles without restoring runtime authority. Focused checks:

```sh
make test-setup-native test-setup-capture test-native-break
```

The schema harness covers legacy setups, each native intent kind, full-width
artifact coordinates, maximum entry capacity, unknown versions/fields, malformed
fingerprints, embedded NULs, invalid group references and duplicate identities.
The managed-action harness also captures native Watch/Memory/Source/set intent,
round-trips it, reloads without native consumer activation, rejects changed/stale
review provenance, matches each current selection without target operations and
installs a complete set only on a separate explicit action. Source-derived sets
require a fresh complete producer result; missing, extra, duplicate or nearby
locations reject matching atomically, and a changed set blocks installation.
Per-member ignore counts survive, temporary run-to sets are excluded and all retained references
and charged capacities are released.

The browser preparation scenario checks explicit Source reopening from fresh
prepared evidence and recorded, unverified byte correspondence. The Symbols PTY
workflow saves a real native Memory draft, restarts the frontend, checks that no
artifact was opened automatically, explicitly reopens/searches the artifact,
matches the physical record and applies the draft without target access. Mouse,
custom/Vim keyboard and tmux variants use the same assertions. Existing setup
PTY tests cover saved native entries surviving ordinary setup saves, visible
unreassociated status, compact review, refusal without a selected Symbols result
and terminal cleanup; their tmux variant follows the same assertions. Ordinary
profile, setup and Symbols terminal tests remain applicable.

For manual inspection:

1. Save a setup containing native Watch, Memory and recorded Source intent.
   Review the native count, full origin/fingerprint and destination information.
2. Restart and restore it without opening artifacts. Expect unreassociated
   entries, no native Watch backend creation, no Memory read/Go and no native
   installation or artifact/companion discovery.
3. Explicitly open/search the exact artifact, select the physical record and use
   **Setup → Unresolved setup entries → Review native intent → Match current
   selection**. Wrong records, changed origins/content and stale evidence must
   remain unreassociated.
4. Apply an unread Watch or replace the reviewed Memory draft. Expect no read;
   Read/Go and edits retain their normal policy. Change the destination draft
   after opening review and confirm that stale replacement is refused.
5. Explicitly Open recorded Source, including a reviewed local mapping. Prior
   verified correspondence must not be restored from the saved setup.
6. With a separately qualified live profile, match every breakpoint member and
   Source-support entry before Install. Source matching must reproduce the exact
   complete saved compiled set. Verify changed/missing/additional members block
   installation, exact owned installation preserves per-member ignore counts,
   failed/stale profiles remain unavailable and no run-to state was saved.
7. Repeat keyboard/mouse review, cancellation and pagination at 80×20 and in
   tmux. Remove an unresolved saved set and confirm unrelated breakpoints remain.

No new default live adapter is qualified by persistence tests. Complete fortified
host validation, F07/backend qualification and the STM32/ARM, ESP32/Xtensa and
ESP32/RISC-V release matrix remain separate evidence.

## Local native main-image binding

```sh
make test-symbol-native-maps test-symbol-native-process test-symbol-native-image
make test-symbol-native-binding
make test-symbol-native-source-tui
```

The first three targets exercise complete procfs-record parsing, bounded process
metadata acquisition, exact executable comparison, segment/section reconciliation,
PIE and fixed-address executables, close-on-exec, cancellation, exhaustion and
cleanup. The owned executable fixture also checks kernel execution write denial
without truncating or writing its file. Unknown/remote backing filesystems are
outside the supported profile; they do not gain coherence from a stat/hash match.
The helper rejects non-Linux, pre-6.13, release-candidate and unrecognized kernel
releases. The process harness exercises that gate independently of the host release.

`test-symbol-native-binding` requires local Linux x86-64, GDB, ptrace permission,
a supported local executable filesystem and a C++ compiler for its target fixture.
It runs a real frontend-configured GDB and the actual supervised helper, stopping
through an ordinary `main` breakpoint rather than arbitrary Console execution.
Linker instrumentation records all public request families: artifact binding and
intent transfer must issue no MI requests. Explicit native Watch reads must use
exact object-byte requests without expression lookup. It covers scalar/enum/BSS
and const storage, decimal float rounding, explicit write verification, independent
Memory range consent, bounded Disassembly without PC changes, native breakpoint
ownership through stop/rebind, isolated retirement and Console decline/approval.
It also checks independent opens of identical content, closure retiring only the
affected context's installations, and running-state Console refusal without an
implicit interrupt. A separate explicit Pause and refreshed review permit retirement.
Exact native Source preparation must issue zero MI, publish every compiled row,
retain the old set after cancellation/exhaustion and install/retire only its
managed members. The linked assembly fixture fixes 256 and 257 physical line rows
independently of compiler optimization: 256 must publish under the existing
claim budgets, while 257 must fail without a prefix. Explicit closure revokes
both Source and compiled facts. Versioned request/result checks cover every
truncation and preserve outputs after malformed trailing rows.
Source run-to checks the resulting stop and complete temporary-set retirement.
Saved Source groups reload inert, then require explicit metadata preparation and
complete exact reassociation without MI requests; Install remains separate.
Cancellation, aggregate exhaustion and helper restart preserve independent valid
binding receipts. Complete cleanup must release the frontend allocation account.

`test-symbol-native-source-tui` drives the actual GDB-backed application through
explicit Bind, Details and recorded Source, nearby-line review decline/retry,
verified managed installation, toggling its original requested row, resizing and
terminal exit. Existing Symbols mouse, custom/Vim keyboard and tmux targets remain
the broader offline navigation regressions. Automated terminal assertions do not
replace manual visual review or physical target qualification.

These checks do not qualify remote envelopes, DSOs, physical buses, embedded
representations or complete F07 consumer/UI acceptance. Use the separate
consumer/safety and physical acceptance matrices before release.

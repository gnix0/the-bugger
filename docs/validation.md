# Validation records

Commands, results, revisions and acceptance records for The Bugger.

## Current evidence boundary

Latest published release: **[v0.2.0](https://github.com/gnix0/the-bugger/releases/tag/v0.2.0)**,
published November 10, 2026. It delivers the completed workflow/UI adjustments
and numbered user guide. The uploaded
binary archive, source archive and SHA256SUMS match the approved local artifacts;
see [publication verification](#v020-publication--2026-11-10).

F03/F04 physical validation across the supported architectures is maintainer-reported.
Native and STM32 F05 results are recorded. ESP32-S3/Xtensa and ESP32-C6/RISC-V
validation was reported by the maintainer; supporting evidence and limitations
remain documented below. The [acceptance closeout](#f05-acceptance-closeout--2026-11-04)
supersedes earlier pending-acceptance statements. The maintainer has completed
the v0.2.0 adjustment scope and reports all three physical architecture regressions
completed on the final changes. That report is distinct from locally retained
host logs; no new physical transcripts or tool versions were supplied. See the
[v0.2.0 preparation record](#v020-release-preparation--2026-11-09) and
[publication closeout](#v020-publication--2026-11-10) for release evidence.
F06's workspace organization review was accepted as complete by the maintainer
on November 10; see its [decision closeout](#f06-workspace-organization-closeout--2026-11-10).

Useful starting points:

- [Exact black in direct-color terminals](#direct-color-black--2026-11-10).
- [Terminal and Vim field bindings](#terminal-and-vim-field-bindings--2026-11-10).
- [v0.2.0 publication and artifact verification](#v020-publication--2026-11-10).
- [F06 workspace organization closeout](#f06-workspace-organization-closeout--2026-11-10).
- [v0.2.0 release preparation](#v020-release-preparation--2026-11-09).
- [v0.1.6 release preparation](#v016-release-preparation--2026-11-04).

- [v0.1.4 publication](#v014-publication) and [RISC-V hardware validation](#v014-task-21--risc-v-hardware-validation).
- [v0.1.5 physical manual acceptance](#v015-physical-manual-acceptance--2026-10-30)
  and [publication verification](#v015-publication-verification--2026-11-04).
- [F03/F04 review and corrections](#f03f04-implementation-and-navigation-review--2026-11-01),
  [STM32 RAM evidence](#f04-user-confirmed-stm32f446re-ram-evidence--2026-11-01)
  and [owner acceptance](#f04-owner-acceptance).
- [F05 implementation and validation](#f05-cpu-register-editing--2026-11-03)
  and [acceptance closeout](#f05-acceptance-closeout--2026-11-04).

Earlier exclusions, failures and pending states below describe their original
trees. Later entries close the relevant checks without replacing those records.

Entries are chronological. Raw logs are stored under ignored `build/`; summaries
and references below retain the results, including failures and unrun checks.

## Implementation references and acceptance

| Milestone | Deliverable | State | Commit / release reference |
|---|---|---|---|
| M00 | Repository foundation | accepted | `0f5d05b` |
| M01 | Launcher and DEMO workspace | accepted | `60df655` |
| M02 | Tiled layout engine | accepted | `094fa71` |
| Post-M02 | Navigation/highlight/scrollbar correction | accepted | `a832eef` |
| P00 | Expanded roadmap/specification and tab-focus correction | accepted | `36d5ad6` |
| M03 | Incremental MI parser | accepted | `ee1cfc5` |
| M04 | Nonblocking transport/controller and owned lifecycle | accepted | `f29ce3c` |
| M05 | Native sessions, console/output and Save Log | accepted | `0278b61` |
| M06 | Selected context, Call Stack and Threads | accepted | `1b21504` |
| M07 | Live code, stepping modes, navigation/source recovery | accepted | `8d69475` |
| M08 | Disassembly research/approved changes, then code breakpoints and Run to Selected | accepted | `55ecbd4` |
| Post-M08 | Reversible pane-local tabs | accepted | `0023150` |
| M09 | CPU registers | accepted | Not recorded |
| M10 | Persistent inline Memory and embedded-readiness review | accepted | `2f951fb8dbaa10f490e5abd6eba31d1ced1dc6af` |
| M11 | Scoped read-only Locals/Watches | accepted | `77446434d8e6e1e1a356abaa4d94e028a1098036` |
| M12 | Hardware data watchpoints and cross-view actions | accepted | `f1dbb8a70033821e33e9a5506e23758d0723587d` |
| M13 | Basic profiles and key mappings | accepted | `4030df3fa41da5805cedf1310b8c8ee7694b3112` |
| M14 | Native integration acceptance | accepted | `1dee59f33323d37af9739ce846f1a676ea56d2d5` |
| M15 | Existing remote server | accepted | `75435199e498cc087941cd8a75d7232b65d4c720` |
| M16 | OpenOCD wizard/lifecycle/actions | accepted | `18e460ddd4cbc897409e2879c03ed0fc983212df` |
| M17 | NUCLEO-F446RE and ESP32-S3 validation | accepted | `f568bd2482b2309e3534ebc8e197854ada37bf77` |
| M18 | v0.1.0 release evidence/acceptance | accepted; published | v0.1.0; preparation revision recorded below |
| F19 | Themes, variants and Config | accepted; shipped in v0.1.1 | [Focused checks](#f19--themes-and-configuration); implementation committed per maintainer report |
| F01 | Saved setup restoration | accepted; shipped in v0.1.4 | `a460648`; [publication and verification](#v014-publication) |
| F02 | Stack inspection and inspection UX | accepted; shipped in v0.1.5 | [Published release verification](#v015-publication-verification--2026-11-04) |
| F03–F04 | Variable and ordinary-RAM editing | accepted; shipped in v0.1.6 | [Owner acceptance](#f04-owner-acceptance) |
| F05 | CPU-register editing | accepted; shipped in v0.1.6 | [Acceptance closeout](#f05-acceptance-closeout--2026-11-04) |
| F06 | Workspace information organization | complete; maintainer accepted November 10, 2026 | [Decision closeout](#f06-workspace-organization-closeout--2026-11-10) |

### Full recorded commit identifiers

- `75435199e498cc087941cd8a75d7232b65d4c720`

- `1dee59f33323d37af9739ce846f1a676ea56d2d5`
- `4030df3fa41da5805cedf1310b8c8ee7694b3112`
- `f1dbb8a70033821e33e9a5506e23758d0723587d`
- `77446434d8e6e1e1a356abaa4d94e028a1098036`
- `2f951fb8dbaa10f490e5abd6eba31d1ced1dc6af`
- `55ecbd4f627d0374f81176290189ca5b4808ed5d`
- `60df6550d0434b2c32977ec8179f5eb4ca92f55b`
- `094fa714da9400ae7a40c0357a1552ba38a1ffd7`
- `f29ce3c23e3d818c64cdee44ddd501c73251a5bc`
- `0278b612a8169253810c778607aa3d244a7b0407`
- `1b215048c7e0d94e9515f8e9321215f08ce8cc6e`
- `8d6947570a1d8dc1d904472b01b66e6b54415598`

The UI specification correction additionally records `86820c4`; the table
retains other short identifiers exactly where a full identifier was not recorded.

## M00

Initial sanitizer execution failed because LeakSanitizer cannot run under ptrace; the outside-sandbox rerun passed without disabling leak checks. Static analysis initially enabled no checks; explicit analyzer/bugprone configuration corrected that setup. No debugging or board functionality was validated by the foundation tests.

| Exact command | Outcome | Local log |
|---|---|---|
| `make clean && make all && make test` | PASS; clean GCC/cc build, seven tests | Initial terminal output; subsequent run below retained |
| `make all test` | PASS; rebuilt after Makefile change, seven tests | `build/logs/m00-gcc.log` |
| `make CC=clang BUILD_DIR=build/clang test` | PASS; strict Clang build, seven tests | `build/logs/m00-clang.log` |
| `make sanitize` (sandbox) | FAILED; LeakSanitizer aborts under ptrace | `build/logs/m00-sanitize.log` |
| `make sanitize` (approved outside sandbox) | PASS; final seven tests, ASan/UBSan with leak detection enabled | `build/logs/m00-sanitize-unsandboxed.log` |
| `make analyze` (initial) | FAILED; machine enabled no checks by default | `build/logs/m00-analyze.log` |
| `make analyze` (explicit analyzer/bugprone checks) | PASS; no project diagnostics; one system-header warning suppressed by clang-tidy | `build/logs/m00-analyze-fixed.log` |
| `git diff --check` and `git diff --no-index --check /dev/null <file>` for each new M00 file | PASS; no whitespace errors | Terminal output |

## UI correction

The six-pane/no-presets specification correction was accepted at 86820c4. It changed the documented interface direction and prototype location, not the already recorded foundation test results.

## M01

The initial renderer was rejected on visual fidelity despite interaction tests. Palette, surfaces, source coloring, headings, toolbar density and active-row styling were corrected; acceptance followed the visual correction. PTY and simulated startup/stepping evidence is not live debugging or physical mouse/UTF-8 proof.

| Exact command/check | Outcome | Local evidence |
|---|---|---|
| `make BUILD_DIR=build/m01-clean test` | PASS; fresh strict GCC build, C unit/CLI/PTY suites | `build/m01-clean-build-test.log` |
| `make test` | PASS; default build and all C suites | `build/m01-test-final.log` |
| `make CC=clang BUILD_DIR=build/clang test` | PASS; strict Clang build and all C suites | `build/m01-clang-test.log` |
| `make sanitize` (approved outside sandbox) | PASS; ASan/UBSan/leak detection, all C suites | `build/m01-sanitize.log` |
| `make analyze` | PASS; no unsuppressed project diagnostics | `build/m01-analyze-final.log` |
| `git diff --check` | PASS; no whitespace errors | Terminal output |
| Isolated `tmux -L <unique-name> -f /dev/null new-session -d -s demo -x 140 -y 44 <binary>`, opt-in mouse on, `send-keys` startup/F5/F10, `capture-pane -p` | PASS; launcher, six panes, running state and stepped sample PC; test server cleaned up | `build/m01-tmux-{launcher,workspace,running,step}.txt` |

## M02

Layout evidence covers geometry, minimum sizes, split/collapse, compact restoration, bounded pane-pool reuse and real tmux forwarding. It validates UI behavior, not debugger or board support.

| Command | Result | Evidence |
|---|---|---|
| `make test` | PASS | `build/m02-test.log` |
| `make CC=clang BUILD_DIR=build/m02-clang test` | PASS | `build/m02-clang.log` |
| `make sanitize` | PASS, ASan/UBSan/LeakSanitizer | `build/m02-sanitize.log` |
| `make analyze` | PASS | `build/m02-analyze.log` |
| `make test-tmux` | PASS, real isolated tmux input forwarding | `build/m02-tmux.log`, `build/m02-tmux-workspace.txt` |
| `git diff --check` | PASS | No whitespace diagnostics |

## Post-M02

Navigation corrections were accepted at a832eef: no preloaded demo breakpoint, direct viewport scrolling, reachability of disassembly endpoints and scrollbar paging/dragging. This was presentation evidence, not live target validation.

## P00

Scope was documentation expansion and inactive-tab focus correction, including monochrome/truecolor/tmux cases. The implementation used a combined code/documentation commit; that fact does not alter current contribution procedures.

| Exact command | Result | Local evidence |
|---|---|---|
| `make test` | PASS; strict GCC and all default C suites | `build/p00-test.log` |
| `make CC=clang BUILD_DIR=build/p00-clang test` | PASS; separate strict Clang build and suites | `build/p00-clang.log` |
| `make sanitize` | PASS; ASan/UBSan/LeakSanitizer, outside ptrace sandbox | `build/p00-sanitize.log` |
| `make analyze` | PASS; no unsuppressed project diagnostics; existing system-header/NOLINT suppressions reported | `build/p00-analyze.log` |
| `make test-tmux` | PASS; real isolated tmux, including tab styling/focus | `build/p00-tmux.log`, `build/m02-tmux-workspace.txt` |
| `git diff --check` | PASS before final README update; repeated at final handoff | No whitespace diagnostics |

## M03

Parser records retain tokens/byte lengths, recovery and allocation-failure evidence. Actual native and ARM GDB target-free protocol probes do not establish target execution or hardware compatibility. No transport/process model was included in parser acceptance.

| Exact command | Result | Local evidence |
|---|---|---|
| `make test` | PASS; strict GCC, both MI suites and all existing suites | `build/m03-test.log` |
| `make CC=clang BUILD_DIR=build/m03-clang test` | PASS; separate strict Clang build and all suites | `build/m03-clang.log` |
| `make sanitize` | PASS; ASan/UBSan/LeakSanitizer outside ptrace sandbox | `build/m03-sanitize.log` |
| `make analyze` | PASS; no unsuppressed project diagnostics; existing system-header/NOLINT suppressions reported | `build/m03-analyze.log` |
| `make test-mi` | PASS after final test assertion/fixture edits | `build/m03-mi-final.log` |
| `make CC=clang BUILD_DIR=build/m03-clang test-mi` | PASS after those edits | `build/m03-clang-mi-final.log` |
| `make BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-mi` | PASS after those edits, leak detection enabled outside ptrace sandbox | `build/m03-sanitize-mi-final.log` |
| `make mi-demo` | PASS; 22 decoded records, exit 0 | `build/m03-demo.log` |
| `./build/mi-dump --chunk 1 tests/fixtures/mi/invalid.mi` | Expected exit 1; six diagnostics then two recovered records | `build/m03-invalid.{out,err}` |
| `printf '7^done' \| ./build/mi-dump` | Expected exit 1, truncated EOF | `build/m03-truncated.{out,err}` |
| `printf '7^done\n' \| ./build/mi-dump` | PASS, exit 0 | `build/m03-terminated.out` |
| `./build/mi-dump --chunk 0` | Expected usage exit 2 | `build/m03-usage.err` |
| `./build/mi-dump /nonexistent/the-bugger-m03.mi` | Expected I/O exit 2 | `build/m03-missing.err` |
| `git diff --check` | PASS, repeated at final handoff | No whitespace diagnostics |

## M04

Transport evidence includes deadlines, reordered/obsolete replies, bounded floods, descriptor/lifecycle failures, externally reaped children and cancellation. The harness stderr preview was capped without changing production parsing. Measured pump time belongs to the fake-peer transport case, not whole-TUI or hardware performance.

| Exact command | Result | Local evidence |
|---|---|---|
| `make test` | PASS; strict GCC, ten C suites including existing TUI regressions | `build/m04-test-final.log` |
| `make CC=clang BUILD_DIR=build/m04-clang test` | PASS; separate Clang build and all suites | `build/m04-clang-final.log` |
| `make sanitize` | PASS; ASan/UBSan/LeakSanitizer outside ptrace sandbox | `build/m04-sanitize-final.log` |
| `make analyze` | PASS; no unsuppressed project diagnostics; existing system-header/NOLINT suppressions reported | `build/m04-analyze-final.log` |
| `make test-controller` | PASS after the final harness-only stderr preview cap | `build/m04-controller-delivery.log` |
| `make CC=clang BUILD_DIR=build/m04-clang test-controller` | PASS after that cap | `build/m04-clang-controller-delivery.log` |
| `make BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-controller` | PASS after that cap, leak detection outside ptrace sandbox | `build/m04-sanitize-controller-delivery.log` |
| `make test-gdb-startup` | PASS; actual native GDB 18.1 startup/setup/features/MI exit, no target | `build/m04-gdb-startup-final.log` |
| `./build/test-gdb-startup arm-none-eabi-gdb` | PASS; actual ARM GDB 18.1, same target-free probe | `build/m04-arm-gdb-startup-final.log` |
| `git diff --check` | PASS; repeated at final handoff | No whitespace diagnostics |

## M05

Real GDB tests exposed quoted CLI-derived -gdb-set names returning ^done without applying settings; the encoding was corrected and startup probes verify actual async/all-stop values. Owned launch cleanup uses stable pidfds; attached processes survive detach. A fixture control-byte flag previously erased the standalone printed PID; ordinary fixture output was corrected without suppressing captured-output tests. A sandbox native run failed on ptrace restrictions; the outside-sandbox native rerun passed in build/m05-quit-native.log.

| Exact command | Result | Evidence |
|---|---|---|
| `make test test-native test-gdb-startup test-tmux` | PASS; GCC, deterministic suites, actual native sessions/TUI, actual startup-setting queries, isolated tmux --demo forwarding | `build/m05-gate.log` |
| `make CC=clang BUILD_DIR=build/m05-clang test` | PASS; deterministic Clang suites | `build/m05-clang.log` |
| `make sanitize sanitize-native` | PASS; default and actual-native ASan/UBSan/LeakSanitizer outside ptrace sandbox | `build/m05-sanitize.log` |
| `make test-native` | PASS after final stream/ownership/mode/status fixes; actual native API and TUI | `build/m05-native-delivery.log` |
| `make CC=clang CXX=clang++ BUILD_DIR=build/m05-clang test-native` | PASS after final fixes | `build/m05-clang-native-delivery.log` |
| `make sanitize-native` | PASS after final fixes, ASan/UBSan/LeakSanitizer enabled | `build/m05-sanitize-native-delivery.log` |
| `make analyze` | PASS; no unsuppressed project diagnostics; existing system-header/NOLINT suppressions reported | `build/m05-analyze-delivery.log` |
| `./build/test-gdb-startup arm-none-eabi-gdb` | PASS, actual target-free ARM GDB startup and setting-value queries | `build/m05-arm-startup.log` |
| `git diff --check` | PASS, repeated after README | No whitespace diagnostics |

## M06

Context tests cover recursive/paged, optimized/stripped, multithread and worker-exit cases. A stale-frame guard/header correction was followed by the recorded final runs. Missing or optimized frames follow GDB rather than fabricated source precision. Real board and RTOS inspection were not established.

| Command | Result | Evidence |
|---|---|---|
| `make test test-native` | PASS, deterministic and actual GDB API/TUI | `build/m06-gate.log` |
| `make CC=clang CXX=clang++ BUILD_DIR=build/m06-clang test test-native` | PASS | `build/m06-clang.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m06-sanitize.log` |
| `make test-tmux` | PASS, isolated real tmux forwarding of the preserved demo | `build/m06-tmux.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics | `build/m06-analyze-final.log` |
| `make CC=clang CXX=clang++ BUILD_DIR=build/m06-clang test` | PASS after final stale-frame guard/header correction | `build/m06-clang-final.log` |
| `make sanitize sanitize-native` | PASS after final stale-frame guard/header correction | `build/m06-sanitize-final.log` |
| `./build/test-context "$PWD/build/fake-mi"` | PASS including rejection of stale frame rows and session reset | `build/m06-context-final.log` |

| Command | Result | Evidence |
|---|---|---|
| `make test-native` | PASS, GCC actual GDB API/TUI and standalone PID/control regression | `build/m06-native-delivery.log` |
| `make CC=clang CXX=clang++ BUILD_DIR=build/m06-clang test-native` | PASS | `build/m06-clang-native-delivery.log` |
| `make sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m06-sanitize-native-delivery.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

## M07

Code/TUI corrections covered source identity, startup Awaiting stop versus stale data, horizontal navigation, one-cell vertical bars, persistent assembly context, short backward-read merging, five-row top/bottom margins and the 62% default upper row. The tables distinguish runs before and after those corrections. tmux automation chiefly validates forwarding/demo interaction; live visual/input acceptance is separate. Hardware compatibility and release-wide performance were not established.

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS, all deterministic and actual GDB API/TUI suites | `build/m07-delivery.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-clang-delivery.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m07-sanitize-delivery.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics; 168 non-user and nine NOLINT warnings suppressed | `build/m07-analyze-delivery.log` |
| `make test-tmux` | PASS, isolated real tmux regression of preserved demo tab/mouse/drag/split/F10/resize behavior; live code inside tmux still manual | `build/m07-tmux-final.log` |
| `make -j4 all build/test-cli` then `build/test-cli "$PWD/build/the-bugger"` | PASS after final help-text update | `build/m07-help.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS | `build/m07-scroll-final.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-scroll-clang-final.log` |
| `make test-tmux` | PASS, preserved demo mouse/drag/key/layout forwarding | `build/m07-scroll-tmux.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m07-scroll-sanitize.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics; 169 non-user/11 NOLINT suppressions | `build/m07-scroll-analyze-final.log` |
| Rebuild/run `test-code-tui` with GCC and Clang after additional track-paging assertions | PASS | `build/m07-scroll-paging{,-clang}.log` |

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS | `build/m07-launcher-gate.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-launcher-clang.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics; 173 non-user/11 NOLINT suppressions | `build/m07-launcher-analyze.log` |
| `make test-tmux` | PASS, isolated server and preserved session/workspace forwarding | `build/m07-launcher-tmux.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m07-launcher-sanitize.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS | `build/m07-assembly-final.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-assembly-clang.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m07-assembly-sanitize.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics; 173 non-user/11 NOLINT suppressions | `build/m07-assembly-analyze.log` |
| `make test-tmux` | PASS, isolated real tmux with the narrow bar/explicit key label | `build/m07-padding-tmux.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS, including the original-session wheel regression | `build/m07-wheel-final.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-wheel-clang-final.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan with leak detection | `build/m07-wheel-sanitize-final.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics; 173 non-user/11 NOLINT suppressions | `build/m07-wheel-analyze-final.log` |
| `make test-tmux` | PASS, isolated demo terminal/mouse/layout forwarding | `build/m07-wheel-tmux.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

### M07 review — symmetric navigation margin and default pane height

| Command | Result | Evidence |
|---|---|---|
| `make -j4 test test-native` | PASS | `build/m07-padding-final.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m07-clang test test-native` | PASS | `build/m07-padding-clang.log` |
| `make sanitize sanitize-native` | PASS, ASan/UBSan and leak checks | `build/m07-padding-sanitize.log` |
| `make analyze` | PASS, no unsuppressed project diagnostics | `build/m07-padding-analyze.log` |
| `make test-tmux` | PASS, isolated terminal/mouse/layout checks | `build/m07-padding-tmux.log` |
| `git diff --check` | PASS | No whitespace diagnostics |

## M08

Concurrent sanitizer/build execution first failed the existing controller 35 ms timing assertion without a sanitizer runtime diagnostic; the isolated sanitizer rerun passed. Browser/selector warnings and gap rows were tied to visible ranges, and instruction columns aligned. Pre-implementation GDB 18.1 probes inspected native ELF and a Cortex-M4 Thumb object offline, including zero data and unavailable section-query behavior; these were not physical-board tests. Probe artifacts: build/m08-disassembly-probe.mi, build/m08-zero-bytes-probe.mi and build/m08-arm-disassembly-probe.mi.

| Exact command | Outcome | Local evidence |
|---|---|---|
| `make -j4 test test-native` | PASS | `build/m08-review-all.log` |
| `make -j4 CC=clang CXX=clang++ BUILD_DIR=build/m08-clang test test-native` | PASS | `build/m08-review-clang.log` |
| `make sanitize sanitize-native` alongside other builds | FAILED at the existing controller test's 35 ms deadline assertion, not a sanitizer runtime diagnostic | `build/m08-review-sanitize.log` |
| `make sanitize sanitize-native` isolated rerun | PASS, ASan/UBSan with leak checks | `build/m08-review-sanitize-isolated.log` |
| `make analyze` | PASS | `build/m08-review-analyze.log` |
| `make test-tmux` | PASS, isolated tmux input/layout regression | `build/m08-review-tmux.log` |
| `git diff --check` before code delivery | PASS | Terminal output |

## Post-M08

Pane-local add/remove membership, selected-view promotion and last-tab protection were accepted at 0023150. The corrected menu-targeting workspace tests and native suite were reported passing. No additional standalone transcript is inferred.

## M09

The first native test failed selecting frame 1 because it assumed a caller above main. The corrected fixture stops in code_callee/main before caller selection; the focused native/TUI result was reported passing. Full-suite, sanitizer, analyzer and board passes were not individually supplied for M09. Its implementation hash is not recorded.

| Command / evidence source | Outcome |
|---|---|
| Local: strict `make -j4 all` and focused register/native/TUI executable builds | PASS; `/tmp/the-bugger-m09-build.log` and terminal output |
| Local: `build/test-registers "$PWD/build/fake-mi"` | PASS; synthetic x86/ARM names, sparse IDs, 600-name cap, long/unavailable values, formats, stale replies, frame/thread baselines, errors and bounded idle/running/hidden work |
| Local: `git diff --check` before final code delivery | PASS |
| Maintainer: first `make test-m09-native` | FAILED at caller-frame selection: test assumed a caller above main |
| Maintainer: corrected `make test-m09-native`, reported "All set" | PASS reported; real-GDB and PTY focused acceptance |

## M10

Earlier test assumptions failed on GDB partial-read boundary behavior, transient status text, pane hit regions and a source-only assertion matching unrelated STALE state. The corrected inline viewer and adapter-supplied region/byte-order model passed the listed focused/regression checks. Explicit Go/Refresh and unknown/MMIO boundaries remain deliberate; native results do not prove peripheral safety.

| Local command | Result and evidence |
|---|---|
| `make -s -j4 all build/test-memory build/fake-mi build/test-memory-native build/test-memory-tui` | PASS, strict GCC C17 build |
| `make test-m10-model test-m10-native` | PASS, `/tmp/the-bugger-m10-inline-focused.log`; inline Go/Enter, scalar expressions, hex/ASCII, bounded keyboard/wheel browsing, independent drafts, target-neutral region/byte-order cases and native partial reads |
| `make test test-native test-tmux` | PASS, `/tmp/the-bugger-m10-inline-regression.log`; existing native/parser/controller/context/code/break/register/layout/terminal and tmux forwarding regressions |
| `TB_MEMORY_TEST_TMUX=1 build/test-memory-tui "$PWD/build/the-bugger" "$PWD/build/memory-fixture"` | PASS, `/tmp/the-bugger-m10-inline-tmux.log`; full live Memory workflow in an isolated mouse-enabled tmux server |
| `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make -s -j4 BUILD_DIR=build/m10-sanitize CC=clang CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-m10-model test-m10-native` | PASS, `/tmp/the-bugger-m10-inline-sanitize.log`; strict Clang build and focused ASan/UBSan/leak checks, without an unrelated full sanitizer matrix |
| `git diff --check` | PASS before handoff |

## M11

Recorded acceptance: 2026-10-18.

Failed native assertions exposed change-baseline invalidation and C++ access-group expansion assumptions. TUI failures involved demo startup, redraw waits and raw-output capture exhaustion; the bounded reader and completed-operation checks were corrected. A type-buffer initialization defect and style findings were fixed before final focused runs. Full-project analysis still reports Memory/native-map/older TUI findings assigned to M14; a focused variables-module pass does not clear them.

| Local command | Result and evidence |
|---|---|
| `make test-m11-model test-m11-native` | PASS after the final initialization fix; `build/m11-final.log`. C peer policy/bounds/stale/cleanup cases, actual GDB C/C++/optimized fixtures and live TUI actions. Strict compiler warnings enabled. |
| `make test test-native` | PASS; `build/m11-regression.log`. Full existing unit/PTY/native regressions, before the final variable-type buffer initialization correction; focused tests were repeated afterward. |
| `env ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make -s -j4 BUILD_DIR=build/m11-sanitize CC=clang CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-m11-model test-m11-native` | PASS after final correction; `build/m11-sanitize.log`. Focused ASan/UBSan/leak checks, not a full sanitizer matrix. |
| `make test-tmux` | PASS; `build/m11-tmux.log`. Existing isolated-server forwarding/layout/input regression, not the complete live M11 workflow under tmux. |
| `make analyze` | FAIL; `build/m11-analyze.log`. Found M11 type-buffer initialization and style diagnostics, subsequently fixed; existing findings remain in Memory, native mapping parsing and older TUI register/Memory row calculations. Not counted as PASS. |
| `clang-tidy src/model/variables.c --checks='-*,clang-analyzer-*,bugprone-*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling' --warnings-as-errors='*' -- -Iinclude -Isrc/model -Isrc/gdb -std=c17` | PASS after correction; `build/m11-variables-analyze.log`. Does not clear full-project analyzer findings. |
| `git diff --check` | PASS at implementation delivery; documentation checked separately at handoff. |

## M12

Recorded acceptance: 2026-10-18.

Acceptance preceded individually reported transcripts for some requested suites. Do not infer a slow-suite, full-project analyzer or full sanitizer pass. The later M13 full native run includes passing M12 native/TUI checks after harness targeting corrections. Hardware slot, width, alignment and stop behavior on ARM/Xtensa/RISC-V remain unverified. Creation may read watched storage and does not grant automatic variable inspection.

| Evidence | Result |
|---|---|
| Local: strict `make -s -j4 all test-m12-model build/test-watchpoints-native build/test-watchpoints-tui build/test-break-tui` | PASS; C17 warning-clean build and focused C peer tests. Covers three modes, width/overflow validation, hits/scope expiry, fallback/downgrade removal, resource errors, context races, malformed replies, uncertain ownership and blocked cleanup without retry spin. Native/TUI binaries were compiled, not executed locally. |
| Local: no-inferior GDB/MI syntax probe for `-break-watch --language c missing_symbol` | GDB accepted the command/options and returned the expected missing-symbol-table error; no target ran. Not hardware evidence. |
| Local: `git diff --check` | PASS at implementation delivery; repeated for documentation handoff. |
| Maintainer command supplied: `make test-m12-native test-m12-slow` | Execution/result not individually reported before acceptance. Native hardware/TUI paths and delayed-reply/timeout recovery have tests, but no PASS transcript is claimed here. |
| Maintainer command supplied: `make test test-native test-tmux` | Execution/result not individually reported before acceptance. |

## M13

Initial broad runs passed default/profile-native tests but failed M12 TUI targeting: upper-pane Actions during redraw, the Memory column heading instead of input, and a body hint instead of Manage. The final helper selects the intended controls and waits for live bytes without weakening application safety. The final full regression and focused ASan/UBSan runs passed. The first sandbox native attempt was blocked by ptrace, not counted as PASS. Full-project analysis and physical embedded evidence remain pending.

| Local command | Result / evidence |
|---|---|
| `make test-m13-model` | PASS; strict GCC build, JSON/XDG/atomic failure/CRUD/keys/bounds and fake-MI ordered source restore/error/interlock coverage. |
| `make test-m12-tui` | First sandbox attempt blocked by ptrace; outside sandbox reproduced the Manage misclick. PASS after final helper correction; actual live watchpoint creation, hits, management, Memory and variable actions. |
| `make test test-native test-tmux` | PASS after final corrections; `build/m13-regression.log`. Existing parser/controller/inspection/layout/terminal regressions, actual GDB native/profile tests and real isolated tmux forwarding. |
| `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make -j4 BUILD_DIR=build/m13-sanitize CC=clang CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-m13-model test-m13-native` | PASS; `build/m13-sanitize.log`. Focused ASan/UBSan/leak and strict Clang checks, actual relocated-source/breakpoint and profile TUI flows. Not a full sanitizer matrix. |
| `clang-tidy src/session/profiles.c --checks='-*,clang-analyzer-*,bugprone-*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling' --warnings-as-errors='*' -- -Iinclude -Isrc/session -std=c17` | PASS; `build/m13-profiles-analyze.log`. Focused new module only; remaining full-project findings stay assigned to M14. |
| `git diff --check` | PASS at implementation delivery; repeated for documentation. |

## M14 — native integration acceptance

Accepted through implementation commit `1dee59f33323d37af9739ce846f1a676ea56d2d5`
(`fix: harden native inspection for M14`). Individual manual checklist outcomes
were not separately reported; acceptance does not supply unrecorded measurements
or physical hardware results.

The first maintainer-run integrated test failed because the harness expected Continue
to stop at main. Continue correctly runs until a real stop. The harness now
requests `start` explicitly and includes retained logs in stop-timeout diagnostics;
application stop/read assertions are preserved. A sandbox rerun was blocked by
ptrace and is not a PASS. Outside the sandbox, `make -s test-m14-native` passed:
three integrated C/C++ sessions, recursive/optimized/stripped context, explicit
argument reads and terminal interaction. Maximum observed pump duration was
11 ms with a requested 10 ms wait; frontend idle CPU was 10.84–11.40 ms per
roughly one-second observation on Linux 7.2.9-arch1-1 x86-64.

Names-only automatic Call Stack arguments and deliberate selected-frame Read
Args replace page-wide automatic value evaluation. Native setup suppresses
implicit frame-argument values. Checked native mapping parsing and Memory/TUI
arithmetic corrections address the recorded analyzer findings; profile rendering
also guards a possibly missing profile. The request-policy inventory is in
[architecture](architecture.md#value-producing-request-audit).

| Execution | Result / scope |
|---|---|
| Local: strict `make -s -j4 all build/test-context build/fake-mi build/test-native-words build/test-acceptance-native build/test-context-native build/test-context-tui` | PASS; C17 build. Native/terminal binaries compiled, not executed. |
| Local: `make -s test-m14-model` | PASS; names-only argument encodings, unsolicited values ignored, selected-frame read, overlapping/hidden/running denial, missing/error replies, refresh/resume obsolescence and no idle retries. |
| Local: `build/test-native-words` after adding actual `/proc/self/maps` validation | PASS; real host stack mapping recognized, malformed/overflow/truncated/device/unknown-special mappings rejected. No inferior launched. |
| Local: focused clang-tidy on `context.c`, `memory.c`, `native.c` and `app.c`, using the repository analyzer/bugprone checks and warnings as errors | PASS after corrections; logs `/tmp/the-bugger-m14-analyze.log`, `/tmp/the-bugger-m14-context-analyze.log`, `/tmp/the-bugger-m14-tui-analyze.log`. Initial focused runs found arithmetic conversions, possible null profile access and a nested stream-read error path; these were corrected. This is not a full-project analyzer pass. |
| Local: local documentation link/anchor/fence check and `git diff --check` | PASS; 93 local links/anchors before this evidence/roadmap update. |
| Local: `make -s test test-native test-tmux test-m12-slow analyze` | Default/native/tmux and slow recovery goals PASS; `build/m14-regression.log`. The command then failed on the analyzer's adjacent watchpoint width/mode API warning. Existing validated API retained with a narrowly justified local suppression. |
| Local: `make -s analyze` after that correction | PASS; full project, warnings as errors; `build/m14-analyze.log`. Clears the outstanding full-project analyzer gate for these changes. |
| Local: `make -s CC=clang CXX=clang++ BUILD_DIR=build/m14-clang test test-native test-tmux` | Default tests PASS; initial native run failed on the harness's assumption that optimized recursive frames always retain argument metadata. Direct GDB MI inspection confirmed `args=[]` for Clang's optimized recursive frame and a named depth argument in tail_bridge. Test now selects a frame with reported depth metadata and retains required name/value/invalidation assertions. `build/m14-clang.log`. |
| Local: `make -s CC=clang CXX=clang++ BUILD_DIR=build/m14-clang test-native test-tmux` after that correction | PASS; `build/m14-clang-native.log`. Actual C/C++/optimized/stripped/attach, context/read-policy, native integration and isolated tmux coverage. |
| Local: corrected GCC `build/test-context-native` against recursive/optimized/stripped fixtures | PASS; `build/m14-context-native.log`; verifies the compiler-portable assertion retains GCC coverage. |
| Local: `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make -s CC=clang CXX=clang++ BUILD_DIR=build/m14-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test test-native` | PASS; full default/native ASan/UBSan and leak-detection matrix, including repeated integrated C/C++ sessions and actual terminal interaction; `build/m14-sanitize.log`. |
| Acceptance / physical hardware | Accepted through the implementation commit. Individual manual outcomes were not separately reported. No embedded hardware result claimed. |

The integrated native test participates in `make test-native`. Runtime measurements
above cover frontend pumping/idle CPU, not terminal input-to-redraw latency or
GDB CPU. Test host: Intel Core i5-8265U, Linux 7.2.9-arch1-1 x86-64, GCC 16.2.1,
Clang 23.1.1, GDB 18.1 and tmux 3.8. The direct/tmux manual procedure remains
available for reproduction; individual outcomes and terminal input-to-redraw
measurements were not separately reported. Hardware limitations remain unchanged.

## M15 — existing remote server

Status: **accepted** through implementation commit
`75435199e498cc087941cd8a75d7232b65d4c720` (`feat: connect to existing GDB servers`).
The implementation was committed and pushed. Individual manual checklist outcomes
were not separately reported; acceptance does not invent those results. OpenOCD
management and physical embedded validation remain separate gates.

Implemented shared `TbSession` with source-compatible native aliases, guarded
local process ownership, reviewed remote/extended-remote TUI connections and
explicit capability/unknown-region handling. Server IDs never become local PIDs.
Metadata mismatch/refusal/timeout/uncertain disconnect closes only owned GDB.
Remote inferior loss revokes Memory evidence and stops inspector pumping.

Local focused checks:

| Command | Result and boundary |
|---|---|
| `make -s -j4 all build/test-remote-native build/test-remote build/test-memory build/fake-mi` | PASS strict build of changed application/model and harness paths. |
| `make -s test-m15-model` | PASS endpoint/ID/ARM/big-endian/unknown/non-octet/width bounds, ordinary RAM/Flash browsing, refusal, timeout, cancellation, transport/disconnect failure and symbol-machine mismatch. Synthetic evidence only. |
| `build/test-remote-native /home/gnix/developer/the-bugger/build/remote-fixture --tui /home/gnix/developer/the-bugger/build/the-bugger` | PASS actual localhost gdbserver: extended attach, bounded Memory, both protocol reconnects, optional configured symbols, server/fixture survival after stopped/running frontend close, server loss/revoked reads, refused reconnect, live TUI/review/resize/disconnect and terminal restoration. |
| `build/test-native-words` | PASS actual native maps and structured words through retained source API. |
| `build/test-memory build/fake-mi` | PASS existing bounded Memory policy/partial/stale/session-reset regressions. |
| `clang-tidy src/session/session.c src/session/native.c src/model/memory.c src/gdb/controller.c` with repository analyzer/bugprone checks, warnings-as-errors and normal includes | PASS focused modules; not a full-project analyzer result. Only existing suppressions/system diagnostics excluded. |

A final focused analyzer pass of `src/session/session.c` and `src/tui/app.c`
also passed with the same checks after the running-close corrections.

Corrections during focused validation: socket creation was unavailable in the
restricted environment; actual localhost validation passed with the required
socket/ptrace access. An initial harness context request was replaced with a
visible context consumer because the code model owns the request flag; actual
context assertions were retained. The live UI test exposed an obsolete review
label, corrected in the application. Numeric Memory locations now undergo the
same target-width bounds as expression results. A synthetic RAM/Flash response
initially omitted MI's required end address; its malformed fixture was corrected
without weakening parser validation. Running close initially failed because
GDB rejects disconnect while running: production close now issues one interrupt
and waits for the typed stop, with bounded failure rather than retrying forever.
The strengthened test then exposed a harness process-group issue: isolated GDB
protocol probes showed interrupt was acknowledged without a stop for a fixture
sharing the harness group, while a separate group received the stop. The harness
now launches children in separate process groups; disconnect and survival
assertions remain intact and the final actual run passes.

Quick documentation checks passed: local Markdown link targets, balanced code
fences, retained M00–M18/F01–F47 identifiers and `git diff --check`.

Local regression checks after the final fixes:

| Command | Result / local artifact |
|---|---|
| `make test test-native test-tmux test-m15-native` | PASS, exit 0; `build/m15-gcc-validation.log`. Full default/native, isolated tmux and actual remote API/TUI suites. |
| `make CC=clang CXX=clang++ BUILD_DIR=build/clang-m15 test test-native test-m15-native` | PASS, exit 0; `build/m15-clang-validation.log`. Separate strict Clang build and full default/native/remote regressions. |
| `make CC=clang CXX=clang++ BUILD_DIR=build/clang-m15 test-tmux` | PASS, exit 0; `build/m15-clang-tmux.log`. |
| `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 make CC=clang CXX=clang++ BUILD_DIR=build/m15-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test test-native test-m15-native` | PASS, exit 0; `build/m15-sanitizer-validation.log`. Full default/native/remote frontend and harness instrumentation with leak detection; target fixtures remain uninstrumented. No sanitizer failures reported. |
| `make analyze` | PASS, exit 0; `build/m15-analysis.log`. All 18 application translation units, repository analyzer/bugprone checks and warnings-as-errors; existing NOLINT and non-user-code exclusions retained. |

Test host/tools: Linux 7.2.9-arch1-1 x86-64, glibc 2.44, GCC 16.2.1,
Clang 23.1.1, GDB/gdbserver 18.1 and tmux 3.8. No application/test fixes were
needed during this full matrix. Earlier focused failures and corrections above
remain part of the record. Automated success does not establish manual acceptance.

Physical board evidence remains outstanding. No new physical hardware
compatibility is claimed; actual server evidence is limited to the documented
localhost GDB/gdbserver setup. Configured ELF metadata does not verify runtime firmware identity or
relocation; default remote region evidence is empty. Explicit bounded inspection
remains available while automatic unknown/MMIO reads remain denied.

## M16 — OpenOCD wizard, lifecycle and actions

Status: **accepted** through implementation commit
`18e460ddd4cbc897409e2879c03ed0fc983212df`. Commit/push was reported by the
repository maintainer. Individual manual checklist outcomes were not separately
reported. Physical-board compatibility remains M17.

Implemented bounded installed-script browsing/filtering, reviewed literal argv,
board versus adapter/target selection and ordered explicit scripts/search paths.
The shared session manages only its own OpenOCD child, waits for its listener
before GDB connection and retains logs for startup/USB/script/port failures.
Explicit Reset/Halt flushes GDB register/frame caches and verifies a fresh stopped
PC from structured metadata. Pending operations interlock execution. Errors leave
inspection unavailable and target disposition unverified. Close offers halted or
resume policy, with backend/script limitations and owned-only cleanup.

Local focused checks:

| Check | Result / boundary |
|---|---|
| Strict C17 build and `make test-m16-model` | PASS; `build/m16-build.log`. Metadata catalog, board dependency exclusion, explicit argv/search order, literal paths, missing/duplicate configurations and external-server mode. |
| `make test-m16-server test-m16-slow` | PASS; `build/m16-server-validation.log` records the successful lifecycle/timeout cases before the initial TUI failure. Authored fake server/MI peers, bounded output, process cleanup, startup timeout, action errors and close choices; no hardware evidence. |
| Final `make test-m16-server test-m16-tui` | PASS; `build/m16-final-focused.log`. Final cache-flush/stop-verification failure cases, execution interlocks, unverified close disposition, real PTY filter/review/start/Reset/Halt/close/resize/signal paths. |
| `make test-m16-openocd` | PASS; `build/m16-openocd-validation.log`. Actual installed OpenOCD processes ordered Tcl scripts/search paths containing spaces and deliberately fails before adapter initialization; no hardware or connected target is exercised. |
| Focused clang-tidy on OpenOCD/session/controller/TUI | Initial findings corrected: explicit string comparison, duplicate endpoint branch, signed descriptor flags and guarded session-array indexing. Full-project result is recorded below. |

The initial terminal test clicked filter-summary text instead of the matching
script row. Screen evidence showed the actual row was present; the test now
clicks the row's path, retaining selection and configuration assertions. A later
endpoint-ownership assertion initially ran against a stale session object while
source/tests were being finalized (`build/m16-gcc-validation.log`, assertion at
`test_openocd_server.c:77`). Source/object timestamps confirmed the mismatch.
Fresh rebuilding retained the assertion and passed; the finalized full matrix
uses separate logs. No application assertion or memory-access protection was
removed to obtain these passes.

Known boundaries: generic catalog roots require explicit search paths for custom
installations; managed servers use local IPv4, with arbitrary hosts/IPv6 available
in existing-server mode. No automatic programming/reset/resume commands are added,
but OpenOCD initialization and selected Tcl scripts can affect the target. A
listener is not proof of target readiness. Physical reset/halt/disconnect behavior,
RAM/Flash correctness and probe-loss recovery remain UNVERIFIED until M17's named
board/probe/GDB/server checks. No automatic MMIO authorization is inferred.

Local regression checks on Linux 7.2.9-arch1-1
x86-64, GCC 16.2.1, Clang 23.1.1, GDB/gdbserver 18.1, tmux 3.8 and OpenOCD
0.12.0-01004-g9ea7f3d64-dirty:

| Command / configuration | Result and local artifact |
|---|---|
| `make test test-native test-tmux test-m15-native test-m16-server test-m16-tui test-m16-slow test-m16-openocd` | PASS; `build/m16-gcc-final.log`. Includes native launch/attach, context, code, breakpoints/watchpoints, registers, Memory, variables, profiles and actual external gdbserver regressions. |
| Same targets with `CC=clang CXX=clang++ BUILD_DIR=build/clang-m16` | PASS; `build/m16-clang-validation.log`. |
| `test test-native test-m15-native test-m16-server test-m16-tui test-m16-slow test-m16-openocd` with `CC=clang CXX=clang++ BUILD_DIR=build/m16-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined'`, `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1` | PASS; `build/m16-sanitizer-validation.log`; no sanitizer/leak diagnostics. |
| Final `make test-m16-server test-m16-tui test-m15-native` | PASS; `build/m16-final-correction.log`. Explicit Resume correction and rejected-resume failure/cleanup, with remote regressions retained. |
| Final `test-m16-server test-m16-tui` using the Clang and sanitizer configurations above | PASS; `build/m16-clang-correction.log` and `build/m16-sanitizer-correction.log`. |
| `make test-m12-slow` | PASS; `build/m16-watchpoint-recovery.log`; shared-controller recovery, uncertain ownership and blocked-cleanup regressions. |
| `make analyze` | PASS across all 19 application translation units; `build/m16-final-correction.log`. No unsuppressed diagnostics under the repository analyzer configuration. |

After the full matrices, protocol review of
[OpenOCD's detach handler](https://openocd.org/doc/doxygen/html/gdb__server_8c_source.html)
identified an incorrect assumption in the initial Resume implementation: detach
acknowledgement alone does not request target execution. Resume now explicitly
issues `monitor resume` before disconnect. The authored MI tests require that
command, reject reliance on detach and cover resume errors. The final affected
GCC/Clang/sanitizer suites above were rerun after this correction; the earlier full
matrix logs describe the preceding revision. Physical disposition can still be
affected by scripts and requires M17 verification.

Documentation consistency checks passed: 10 Markdown files, 99 relative links,
balanced fenced blocks, retained roadmap/requirement identifiers and
`git diff --check`. Acceptance is established by the implementation commit;
physical-board results remain UNVERIFIED.

## M17 — Physical-board validation

Status: **accepted** through implementation commit
`f568bd2482b2309e3534ebc8e197854ada37bf77`; implementation commit/push was
reported by the repository maintainer. Final scope covers NUCLEO-F446RE/ARM and
ESP32-S3/Xtensa. The broader manual acceptance session is deferred to M18;
individual manual checklist outcomes are not inferred from this acceptance.
The every-release matrix and v0.1.0 release acceptance remain separate.

### Hardware and fixtures

| Setup | Recorded configuration |
|---|---|
| NUCLEO-F446RE | Cortex-M4 r0p1; onboard ST-LINK/V2.1, serial `066CFF495154787867161137`, firmware V2J48M35; direct DAP/SWD through `tests/fixtures/embedded/openocd/nucleo-f446re.cfg`. OpenOCD `0.12.0-01004-g9ea7f3d64-dirty`, ARM GCC 16.2.0 and ARM GDB 18.1. |
| ESP32-S3 | Chip revision v0.2, dual Xtensa LX7; native USB/JTAG serial `84:FC:E6:64:27:EC`; `tests/fixtures/embedded/openocd/esp32s3.cfg` with hardware-thread awareness. ESP-IDF v6.1, toolchain `esp15.2.0_20251204`, Xtensa GDB `17.1_20260402`, Espressif OpenOCD `v0.12.0-esp32-20260703`. |

The authored fixtures expose nested calls, explicit locals/aggregate reads, a
counter, SRAM ASCII buffer and Flash string. Programming was separately approved
and performed externally with verification. Default fixtures do not configure
GPIO; the separate STM32 LED variant was built/inspected offline only. No frontend
programming feature, security-eFuse modification or automatic MMIO permission is
introduced. Native Linux remains regression-tested.

Recorded SHA-256 identities:

- STM32 loaded symbol ELF: `e05d162fb4fe1a130c25c257e0dbd3435bb7bd4b71448e425b568956d67af1ed`.
  The originally programmed ELF was `66aafe4d81cee4efeb277ab64904b4b5a4c91516efd241402d96e74c0e75cef5`;
  rebuilding changed debug metadata. Actual GDB `compare-sections .vectors`
  and `.text` matched the current ELF to the board; this does not claim that
  the complete rebuilt ELF was programmed. Artifact: `build/m17/stm32-image-identity.log`.
- S3 symbol ELF: `29d12b3bc5c52e5b0435f49c8af9c4dad40610b532021feec59414cabfd35c50`;
  application binary: `f4da1cffca36eb6a675f797363d7d889dc9ff3e36025e477a6cd91d1b4ce7476`.
  Actual GDB comparisons of `.flash.text` and `.flash.rodata` matched;
  artifact: `build/m17/esp32s3-image-identity.log`.

### Executed validation

Local test host: Linux
7.2.9-arch1-1 x86-64, GCC 16.2.1, Clang 23.1.1 and tmux 3.8.
The hardware runner commands and manual procedures are in
[testing](testing.md#physical-board-core-workflow-m17).

| Check | Result / local artifact |
|---|---|
| `make all test-m17-offline` | PASS; strict build, both STM32 ELF variants, reset vectors, SRAM/stack/DWARF and offline ARM GDB source/disassembly. `build/m17/offline-final.log`. |
| `make test test-native test-tmux test-m15-native test-m16-server test-m16-tui test-m12-slow` | PASS; default/native/remote/terminal regressions and monitor-verification failure cases. `build/m17/gcc-regression.log`. |
| `make CC=clang CXX=clang++ BUILD_DIR=build/clang-m17 all test-m17-offline test-m16-server test-m12-slow` | PASS; focused strict Clang build and recovery regressions. `build/m17/clang-focused.log`. |
| `test test-native test-m15-native test-m16-server test-m16-tui test-m12-slow` with `CC=clang CXX=clang++ BUILD_DIR=build/m17-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined'`, `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1` | PASS; full default/native and focused remote/OpenOCD regressions, with leak detection. `build/m17/sanitizer-regression.log`. |
| `make analyze` and focused harness clang-tidy using the repository analyzer/bugprone checks with warnings-as-errors | PASS after harness corrections; no unsuppressed diagnostics. `build/m17/analyze.log`, `analyze-harness-final.log`. |
| Actual `test-board GDB ENDPOINT ELF ARCH --reset-halt` on each named board | PASS; `build/m17/{stm32,esp32s3}-board-reconnected-1.log` and corresponding `-session-reconnected-1.log`. |
| ASan/UBSan/leak-instrumented `test-board` on each board | PASS; `build/m17/{stm32,esp32s3}-board-sanitized-reconnected.log`. |
| Actual `test-board-tui` on each board | PASS; `build/m17/{stm32,esp32s3}-tui-reconnected.log`. |
| Instrumented frontend and terminal harness with `TB_BOARD_TMUX=1` on each board | PASS; `build/m17/{stm32,esp32s3}-tmux-sanitized-reconnected.log`. |

The hardware assertions cover source/disassembly, discovered PC/SP and stopped-PC
agreement, two independent SRAM/Flash snapshots with expected bytes/ASCII, explicit
Locals/aggregate reads, caller selection without moving execution, source and
instruction stepping/Step Out, hardware code breakpoints and classified data
watchpoint hits. Resume-disconnect advances the physical counter; leave-halted
retains it after reconnect. Reset requires a fresh stopped context. PTY/tmux checks
cover review/connect, actual instruction stepping, inline Memory, reset cancellation,
resize and terminal restoration. Repeated sessions retained external servers;
explicit final cleanup verified no OpenOCD/GDB/GDBserver processes remained
(`build/m17/cleanup-reconnected.log`).

### Findings and evidence boundaries

S3 reset with FreeRTOS-aware GDB task contexts exposed a production defect:
stopped threads alone could confirm an action after the selected task vanished,
without a valid current frame/PC. The controller now requires a reported current
thread with a numeric frame address for explicit monitor verification. Fake-MI
regressions retain failure assertions for missing current threads, missing frames
and unavailable addresses. Normal aborted-execution recovery stays state-only.
The tested S3 configuration uses explicit core-thread awareness across reset;
it does not implement an RTOS task inspector.

The installed STM32 HLA configuration produced an unclassified SIGTRAP for a
hardware watchpoint, reproduced with GDB alone. Direct ST-LINK DAP/SWD supplied
classified watchpoint stops and passed the retained hit-count assertions. This is
a configuration boundary, not evidence that every ST-LINK/OpenOCD combination
reports the same reasons.

Harness corrections preserved application assertions: the register wait must
include fresh SP as well as PC; watchpoint checks use the retained typed event and
actual hit count rather than transient status text; TUI clicks target the actual
managed-server toggle. Reusing existing Save Log paths caused two final-run
failures after hardware assertions completed; fresh non-overwriting paths passed.
Initial harness static-analysis findings in feature macros, parameter ordering and
unsigned bit operations were corrected before the final passing checks.

This record does not establish physical probe-removal/recovery, optional LED
behavior, exhaustive manual appearance/usability, or every profile/split workflow
on hardware. Those manual checks remain for M18. Firmware identity was checked
externally; the frontend does not automatically verify flashed-image identity.
No unlisted board, architecture, probe or acquisition feature gains a support
claim from these results. Documentation finalization uses consistency checks;
application suites were not rerun for the documentation-only commit.

## M18 — Release preparation and requirements audit

Status: **awaiting-user**. A Linux x86-64 host distribution and corresponding
source archive are prepared; no release is published or tagged. The integrated
preparation revision on `develop` is
`ad606dc6d7af7a3384401fb97e7c328ea1d8b62b`, including the CI corrections below.
Physical RISC-V
acceptance is explicitly deferred for v0.1.0; the accepted release matrix is
native Linux x86-64, NUCLEO-F446RE and ESP32-S3. This deferral does not establish
RISC-V hardware compatibility or waive future release requirements.

### Executed checks

M18 test host: Linux
7.2.9-arch1-1 x86-64, glibc 2.44, GCC 16.2.1, Clang 23.1.1, GDB/gdbserver 18.1,
tmux 3.8. Instrumented target fixtures remain excluded from sanitizer flags;
frontend and harness leak detection stays enabled.

| Command / check | Result / local artifact |
|---|---|
| `make BUILD_DIR=build/m18-gcc all test test-native test-tmux test-m15-native test-m16-server test-m16-tui test-m16-slow test-m16-openocd test-m12-slow` | PASS, exit 0; `build/m18/gcc.log`. Clean strict GCC build, full default/native/tmux, actual localhost remote and OpenOCD lifecycle/recovery checks. |
| Same targets with `CC=clang CXX=clang++ BUILD_DIR=build/m18-clang` | PASS, exit 0; `build/m18/clang.log`. |
| `test test-native test-m15-native test-m16-server test-m16-tui test-m16-slow test-m16-openocd test-m12-slow` with `CC=clang CXX=clang++ BUILD_DIR=build/m18-sanitize CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined'`, `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1` | PASS, exit 0; `build/m18/sanitizers.log`. No sanitizer/leak failure reported. |
| `make analyze` | PASS, exit 0; all 19 production translation units, no unsuppressed analyzer/bugprone diagnostics. `build/m18/analyze.log`. |
| `make release` | PASS; isolated hardened build, packaged version/help checks outside the source tree. `build/m18/release-build.log`. |
| Extract source archive outside the repository; `make all` and `make fixtures` in that directory | PASS; source build and fixture build require no original objects or Git metadata. `build/m18/source-archive-build.log`, `source-fixtures.log`. |
| Existing `test-cli`, `test-tui`, `test-workspace`, `test-native-tui` and `test-code-tui` against the extracted binary from outside the repository, using source-archive fixtures | PASS, exit 0; actual PTY, native GDB and code-stepping workflows. `build/m18/packaged-smoke.log`. |
| ELF/runtime inspection; archive checksum verification; invalid executable packaging | PASS; x86-64 PIE, non-executable stack, RELRO/BIND_NOW, resolved host libraries and rejected missing executable, wrong version and ARM firmware. `build/m18/elf-inspection.log`, `runtime-libraries.log`, `checksums.log`, `invalid-package.log`. |
| System OpenOCD with an Espressif `OPENOCD_SCRIPTS` override and explicit `-s /usr/share/openocd/scripts` | PASS; resolves the matching system ST-LINK script without hardware access. `build/m18/script-root-check.log`. |

Repeated packaging with unchanged inputs produced identical archive checksums
(`build/m18/repeat-packaging.log`). Final process inspection found no remaining
OpenOCD, GDB, GDBserver or test processes. Documentation link/fence/identifier and
whitespace checks passed; release preparation did not change application code.

The optimized executable uses FORTIFY, stack protection, PIE and full RELRO.
Direct runtime dependencies are ncursesw, libelf, json-c and libc; distribution
transitive dependencies and terminfo are still required. Executable GLIBC symbols
extend through 2.38; the actual tested host is glibc 2.44. No older-distribution
compatibility is inferred from symbol inspection. No third-party runtime, GDB,
OpenOCD, vendor SDK or firmware binary is bundled.

Artifacts are `build/dist/the-bugger-v0.1.0-linux-x86_64.tar.gz`, the corresponding
`the-bugger-v0.1.0-source.tar.gz` and `SHA256SUMS`. The binary archive embeds the
source archive's checksum and the GPLv3 license. Checksums are distributed with
the artifacts rather than embedded in this source record, avoiding a circular
source-archive identity. Rebuild after final source/documentation edits.

### Functional requirement audit

“Covered” identifies actual test evidence, not an unreported manual action or
final release acceptance. Capability-specific hardware limits remain those in M17.

| Requirements | Evidence / assessment |
|---|---|
| FR-01/06/13/17 | Covered by launcher, action keys, six-pane tabs/splits/resizing, monochrome/color and direct/tmux tests; physical appearance remains manual. |
| FR-02/03 | Covered by actual native C/C++ launch, argv/cwd/env, permitted/denied attach and integrated native acceptance. |
| FR-04/05/18/30 | Covered by catalog/filter/ordered-script tests, actual localhost remote API/TUI, managed/external server failure/ownership cases and M17 physical reset/disconnect checks. |
| FR-07/08/10/15/21/22/28 | Covered by actual source/disassembly, discovered registers, frames/threads, both stepping modes, optimized/stripped and relocated sources, plus M17 ARM/Xtensa workflows. |
| FR-09/20/26 | Covered by persistent inline Memory, independent views/drafts/settings, endian/grouping, partial/error reads and bounded region authorization; M17 verifies actual SRAM/Flash bytes. |
| FR-11/23/24/25 | Covered by code/data breakpoint tests, conditions/counts, run-to cleanup and hardware policy. Native tests cover change/read/access; physical checks cover the supported watchpoint workflow, without claiming every mode on every target. |
| FR-12/19/29 | Covered by actual Console, output isolation/flood, retained diagnostics, Save Log and file-write error tests. |
| FR-14 | Covered by profile persistence, literal paths, atomic writes, conflicts/corruption, native reopen and reviewed inert/active connection settings. |
| FR-27 | Covered by C/C++/optimized Locals/Watches, bounded lazy children, explicit reads, safe-footprint authorization before dispatch and stale-context tests. |
| FR-31 | Covered for the approved v0.1.0 matrix by current native checks and accepted M17 physical evidence. Physical RISC-V acceptance remains deferred and UNVERIFIED. |

### Non-functional requirement audit

| Requirements | Assessment / limits |
|---|---|
| NFR-01/12 | Strict GCC/Clang C17 builds and independent source-archive build pass; build, runtime and packaging dependencies are documented. |
| NFR-02 | GCC integrated acceptance measured 1001–1003 ms idle windows with 5.22–5.89 ms frontend CPU and maximum pump waits of 11–14 ms. Inspector revisions remained stable. This measures idle/pump behavior, not terminal input-to-redraw latency; the under-100-ms redraw target is not claimed as measured. |
| NFR-03 | Repeated native lifecycle, timeout/EOF/flood/error, signal terminal restoration, isolated tmux, actual remote and ASan/UBSan/leak checks pass. Physical unplug/recovery remains a distinct unperformed hardware procedure. |
| NFR-04 | MI corpus, splits/chunks, malformed/limit/mutation and allocation-failure tests pass. |
| NFR-05/10/11 | Mouse/key workflows, compact/large resize, color fallbacks, labels/markers and isolated tmux pass automatically. Full visual/usability and physical-keyboard review remain manual acceptance. |
| NFR-06 | Pre-dispatch value authorization, bounded unknown/MMIO behavior, literal argv/paths, no implicit frontend programming and external ownership assertions pass. Backend initialization can affect hardware, as documented. |
| NFR-07 | Synthetic architecture/byte-order/unknown-metadata cases plus actual ARM/Xtensa evidence cover the shared design; no untested hardware compatibility is inferred. |
| NFR-08 | Missing tools, server startup/action errors, disconnect, output bounds and retained diagnostics are covered. The manual STM32 setup exposed mismatched system OpenOCD/Espressif scripts; matching-root remedies are documented. |
| NFR-09 | Existing parser/controller/session/model/TUI boundaries are preserved; packaging is isolated build infrastructure and introduces no application dependency. |

The initial release artifact is host-specific and dynamically linked, not a
universal Linux binary. Runtime firmware identity is not automatically verified
by the frontend. Optional LED behavior, physical probe removal/recovery, exhaustive
manual appearance and other boards remain outside the recorded passing evidence.
Final manual/release acceptance and maintainer-controlled Git/publication remain pending.

### CI and contribution finalization

Added `.github/workflows/ci.yml` with Ubuntu 24.04 **Tests** and **Static analysis**
jobs for pushes to `main`/`develop`, pull requests and manual dispatch. Tests use
actual native GDB, localhost servers and PTY/tmux fixtures; OpenOCD coverage stops
before adapter initialization. Hosted jobs do not replace physical acceptance.
Actions are pinned, repository permissions are read-only, checkout credentials
are not persisted, superseded runs are cancelled and logs are retained seven days.

Local workflow validation passed: YAML parsing with duplicate-key checks,
trigger/permission/action-pin assertions, Bash syntax for all four run blocks,
and a dry run resolving the referenced Make targets. Markdown links/fences and
whitespace checks passed. No hosted GitHub Actions execution is claimed before
the workflow is pushed. Existing M18 suite results above are local results, not
Ubuntu runner evidence; no application suites were rerun for YAML/doc changes.

Contributor guidance now describes `develop` integration, stable `main`, feature,
fix, release and hotfix branches, merge-commit traceability and CI review.
The approved finalization sequence combines pending release preparation, CI,
security policy and documentation in the first commit, followed by a separate
maintainer-created release commit. Final release acceptance/publication is pending.

### CI failure reproduction and toolchain correction

Initial hosted CI exposed three failures missed by workflow-only validation:
the quote parser's promoted conditional assignment triggered clang-tidy 18;
unrelated inherited descriptors reached the debugger child; and fortified GCC
rejected an ignored `freopen` result in Memory's tmux cleanup. The descriptor
failure was reproduced with a deliberately inherited non-CLOEXEC descriptor,
fixed in production spawning and covered by a regression that retains the
parent's descriptor and unrelated-child checks. Memory cleanup now checks the
redirection result. No analyzer checks or application assertions were disabled.

An isolated Ubuntu 24.04 run then exposed a separate native backend limitation:
GDB 15 splits a quoted argument containing spaces into separate literal pieces
when startup-with-shell is off. Upstream GDB 15.1/16.3 source has this whitespace
split; GDB 17.1 uses quote-aware parsing. Native launch therefore requires GDB 17+
to satisfy the existing literal-argument guarantee without enabling a shell.
The original native failure remains a failure, not evidence of compatibility.

The revised runtime job uses Ubuntu 26.04/GDB 17+; analysis remains on Ubuntu
24.04. Fortification is explicit, and the analysis job also compiles every C
test source. The Ubuntu runtime also exposed delayed variable freshness
invalidation: a pending request could leave old rows marked fresh after resume.
The production model now clears freshness before waiting for completion while
retaining object identities for correct stale-create cleanup. A deterministic
resume assertion failed before the correction and passed afterward; the native
freshness assertion remains intact. M11 model/native/TUI checks passed under
ASan/UBSan after the correction.

The optimized context fixture exposed a separate harness assumption. Direct
GDB MI reported no arguments for optimized `recursive` or `tail_bridge`, but
reported `argc`/`argv` for `main`. The explicit argument-read test now uses
reported `argc` only when optimized `depth` is absent; unoptimized deep-stack
validation still requires `depth`, and explicit-read/reset assertions remain.
The code-view test also assumed three scroll batches reached the first ELF gap.
Ubuntu's CET/PLT layout required additional scrolling. Its replacement uses a
bounded search while retaining the mandatory gap marker, menu roundtrip and
viewport assertions; the actual section layout was checked before changing it.

Final local verification:

- Arch/GCC 16: before the freshness correction, the complete configured suite
  with `_FORTIFY_SOURCE=3` passed,
  as did the real Memory/tmux path and compilation of all 56 C test sources.
- Ubuntu 24.04: `make test`, clang-tidy 18 across all 19 production files,
  fortified compilation of all 56 C test sources, Memory/tmux and the remaining
  tmux/remote/OpenOCD targets passed. Full native acceptance on its GDB 15 did not.
  Analysis and all-source compilation passed again on the final code.
- Ubuntu 26.04/GCC 15.2/GDB 17.1, unprivileged runner: the final uninterrupted
  `make test test-native test-tmux test-m15-native test-m16-server test-m16-tui
  test-m16-openocd` run with `CPPFLAGS=-D_FORTIFY_SOURCE=3` passed, followed by
  `TB_MEMORY_TEST_TMUX=1 build/test-memory-tui` with its binary/fixture paths.
  Both commands exited zero: 83 PASS reports, zero failure markers.
- ASan/UBSan with leak detection: M11 model/native/TUI and M14 integrated
  acceptance/context/TUI targets passed after the corrections.
- Workflow shell syntax, package-script syntax, Markdown fences/local targets
  and `git diff --check` passed. Final process inspection found no remaining
  GDB, gdbserver, OpenOCD or checked harness processes.

Local logs are retained under ignored `build/ci-local/`: `ubuntu26-tests.log`,
`ubuntu24-analysis.log`, `variables-sanitizers.log` and `context-sanitizers.log`.
The same directory retains original fortification/native/context/gap failures,
the freshness regression before/after results and direct GDB MI evidence.

Ubuntu environments use official base archives with verified published SHA256
checksums, isolated filesystems and the host kernel; they are not GitHub-hosted
runners or physical-board evidence. Revised hosted confirmation and final release
acceptance remain pending.

### Final distribution preparation

The repository maintainer reported `make release` passing on the integrated `develop`
revision above: the hardened executable built, reported `the-bugger 0.1.0`, and
the packaging command prepared `build/dist/`. These generated archives are
ignored distribution outputs; they are uploaded as release assets rather than
committed to Git. A clean working tree after packaging is expected.

The release documentation identifies v0.1.0 in the changelog and links the actual
preparation revision. Final maintainer release acceptance, hosted confirmation and
tag/publication remain separate from successful packaging. The archives were rebuilt after the release notes and their SHA-256 checksums
verified.
The source archive contains those final tracked notes. Later content changes
require another `make release` before publication.

## F19 — Themes and configuration

Accepted through the maintainer's reported feature commit. This post-v0.1.0 work
is unreleased. Under the updated [revision-recording policy](maintaining.md#commit-organization-and-traceability),
its exact implementation reference is recorded with the next release evidence;
no placeholder hash is assigned here. Acceptance does not imply separately
reported manual visual checks.

Scope: centered Config → Profiles/Themes, seven built-in families and 37 variants,
Catppuccin Macchiato default, dependent variant controls, simulated temporary
preview, Back cancellation and private atomic global preferences. Monokai Pro
remains selectable. Upstream revisions/licenses are retained in
`THIRD_PARTY_NOTICES`, also included in binary packaging. Custom themes and
workspace redesign remain outside F19.

Local implementation checks:

| Check | Recorded result |
|---|---|
| Strict `make -j2 all build/test-preferences build/test-render build/test-themes-tui` builds | PASS |
| `build/test-preferences` | PASS: default, persistence, private atomic writes, stale writers, invalid schema and file preservation |
| `build/test-render` | PASS: 37 palettes, RGB contrast, direct/256/8-color/monochrome, execution highlight and scrollbar |
| `build/test-themes-tui "$PWD/build/the-bugger"` | PASS: centered menus, all variants, dependent selection, mouse/keyboard, Back/Save/restart, no preview persistence and 48×18 monochrome |
| `build/test-profiles-tui "$PWD/build/the-bugger" "$PWD/build/debug-fixture"` | PASS: existing profile-management regression through Config → Profiles; non-native invocation |
| Focused clang-tidy with repository analyzer/bugprone checks and warnings as errors | PASS after correction; `theme.c`, `preferences.c` and `app.c` |
| `_FORTIFY_SOURCE=3`, strict warnings and `-fsyntax-only` for changed production/test C files | PASS |
| `bash -n tools/package-release.sh`; `git diff --check` | PASS |

Checks exposed a real 256-color collision between a Gruvbox light variant's border
and selected surface; the renderer now falls back to contrasting text color.
The analyzer also flagged a nullable catalog lookup; internal access now uses
the module's validated selected index. Two PTY failures were harness assumptions:
vt100 has no mouse support, and resizing resets focus to the first control. The
harness uses actual keyboard navigation and the existing resize-focus behavior;
application assertions and fallback checks remain intact.

Local artifacts: `build/the-bugger`, `build/test-preferences`, `build/test-render`,
`build/test-themes-tui`; temporary logs included `/tmp/tb-theme-final-build.log`,
`/tmp/tb-theme-analysis-final.log` and `/tmp/tb-theme-app-analysis-final.log`.
These are disposable local paths, not durable CI artifacts.

Full default/native/tmux regression suites, sanitizer/compiler matrices,
GitHub-hosted CI, physical hardware and manual all-variant terminal/tmux visual
acceptance were not run or separately reported for F19. Prior release evidence
is not a substitute. The [manual procedure](testing.md#themes-and-configuration)
remains reproducible without treating unreported observations as PASS.

## Always-on h/j/k/l navigation

Accepted through the subsequent implementation commit; unreleased. This shared
UI addition normalizes the
four lowercase letters to Left/Down/Up/Right outside editable fields, retaining
the actual arrow dispatch for controls, scrolling, tab changes and resizing.
Text fields consume literal characters first, including file-filter page reset.
No modes, extra Vim commands, target operations or configuration switch are added.

Local checks:

- Strict `make -j2 all build/test-navigation`: PASS.
- `build/test-navigation "$PWD/build/the-bugger"`: PASS. Paired real demo PTYs
  compare text and inverse selection for launcher, toggles, literal fields,
  themes/variants, workspace tabs/bodies, divider resizing, confirmations and
  compact rendering. A first harness comparison sampled incomplete redraws;
  it now waits through Escape recognition and drains output for a bounded
  interval before comparing. Application assertions were retained.
- `_FORTIFY_SOURCE=3`, strict warnings and `-fsyntax-only` on `src/tui/app.c`
  and `tests/integration/test_navigation.c`: PASS.
- Documentation local-link/code-fence checks and `git diff --check`: PASS.

Artifacts: `build/test-navigation`, `/tmp/tb-navigation-build.log` and
`/tmp/tb-navigation-test-build.log`. Full native/tmux, sanitizer/static-analysis
matrices, physical hardware and manual acceptance were not run for this change.
The [manual steps](testing.md#letter-key-navigation) remain to be reviewed.

## ESP fixture warning policy

Accepted through the subsequent implementation commit; unreleased. The root
Makefile already applies `-Wall`
and `-Werror` to frontend/tests, native C/C++ fixtures, STM32 firmware, release
and sanitizer builds. Only the authored ESP-IDF component needed an explicit
policy: private `-Wall -Wextra -Werror` plus error-category overrides for inherited
unused-function, unused-variable, unused-but-set-variable,
deprecated-declarations and extra-warning exceptions. SDK components are unchanged.

Local focused verification:

- Isolated CMake configure including the actual component file: PASS. Target
  options contain the strict flags; an unrelated target receives none. This
  checks component scoping, not a full ESP-IDF reconfiguration.
- Actual installed Xtensa/ESP32-S3 and RISC-V/ESP32-C6 compilers, using each cached
  ESP-IDF compile command plus the component options: PASS, both `main.c` and
  shared `workload.c` compiled to temporary objects with no emitted warnings.
- Deliberate unused-function, unused-variable, unused-but-set-variable and
  deprecation probes: each compiler accepted the inherited downgraded warning
  but rejected it with the component policy. An enabled extra-warning probe also
  fails under the strict policy; that particular diagnostic was already an error
  under the inherited policy. An initial probe incorrectly assumed otherwise;
  the expectation was corrected without weakening the component policy.
- Documentation local-link/code-fence checks and `git diff --check`: PASS.

Temporary artifacts are under `/tmp/tb-warning-policy-probe/`; configure and
result logs are `/tmp/tb-warning-policy-cmake.log` and
`/tmp/tb-warning-policy-results.log`. These are disposable local checks, not new
tracked test infrastructure. No full SDK rebuild, linking, programming, hardware
connection or application regression suite was run. C6 cross-compilation is not
physical RISC-V acceptance.

## Source fullscreen rendering

Accepted through the subsequent implementation commit; unreleased. Source Actions and the Source pane-actions
menu can temporarily expand Source into the workspace area, retaining the global
header/footer. Restore, workspace Escape/q and keyboard activation return to the
existing split tree and tabs. Hidden pane selectors, tabs and divider hit regions
are inactive. This does not implement saved layouts or expand F06.

Local focused checks:

- Strict `make -j2 all build/test-fullscreen build/code-fixture` build and final
  rebuild: PASS, with the existing `-Wall -Wextra -Wpedantic -Werror` policy.
- `build/test-fullscreen "$PWD/build/the-bugger"`: PASS, including Source-only
  rendering, toolbar/footer retention, resized/nested split restoration,
  keyboard/mouse/Escape restoration, hidden-divider input and compact resize.
- `build/test-fullscreen "$PWD/build/the-bugger" "$PWD/build/code-fixture"`:
  PASS with installed GDB 18.1 outside the sandbox. Live Source Actions entry
  preserves the stopped source line, F10 advances source, restoration retains
  that stopped context and confirmed session close cleans up the owned fixture.
- Fortified strict `-fsyntax-only` checks on `app.c` and `test_fullscreen.c`: PASS.
- Focused clang-tidy on `app.c`, with repository checks/warnings as errors: PASS.
  The analyzer initially flagged padding from the additional state field; placing
  it next to render rectangles in an existing alignment gap resolved it without
  suppressing warnings or rearranging unrelated state.
- Documentation local links/anchors/fences and `git diff --check`: PASS.

The initial native sandbox run could not start the inferior/pidfd path and failed;
it is not a passed native run. The permitted unsandboxed focused rerun passed.
An initial demo harness counted the footer's ellipsis as a pane menu; counting
only the workspace area corrected the oracle without weakening the required
seven-pane restoration or zero-menu fullscreen assertions.

Local artifacts: `/tmp/tb-fullscreen-final-build.log`,
`/tmp/tb-fullscreen-demo.log`, `/tmp/tb-fullscreen-native.log`,
`/tmp/tb-fullscreen-analysis-final.log` and `build/test-fullscreen`.
Full default/native/tmux suites, sanitizer/compiler matrices, physical hardware
and manual visual acceptance were not run for this change. Follow the
[manual fullscreen procedure](testing.md#source-fullscreen); focused native
success does not establish embedded hardware compatibility.

## Spatial control navigation

Accepted through implementation commit `53b1e5a`; included in v0.1.1 preparation.
Arrow/hjkl navigation uses rendered rectangles
and stable control identities. Horizontal movement stays within a visual row;
vertical movement prefers alignment, and directions do not wrap. Tab/Shift+Tab
exclude content, scrollbars, dividers and hidden panes. Tabs activate with Enter.
Body/scrollbar clicks explicitly acquire content navigation; Escape/Tab or an
outside-pane/control click returns to controls. Fullscreen restoration and
per-view navigation retain their existing behavior. No target-read authorization,
layout structure, protocol or dependency changes are included.

Local focused checks:

- Strict build with the repository warning-as-error policy: PASS.
- Paired `build/test-navigation` PTYs: PASS for toolbar directions/edges,
  control-only traversal, deliberate content focus, Escape/outside/control-click
  exit, fullscreen Quit/Restore reachability, compact resize identity and literal
  text entry; hjkl and arrow screens/selection agree.
- `build/test-workspace`, `build/test-tui`, `build/test-fullscreen`: PASS,
  retaining tab promotion, real scrolling, split/divider/compact rendering,
  terminal restoration and fullscreen behavior.
- Focused live `build/test-fullscreen` with `build/code-fixture`, and
  `build/test-memory-tui` with `build/memory-fixture`: PASS outside the sandbox,
  using owned GDB fixtures. Fullscreen source stepping and Memory inline editing,
  explicit scrolling, independent views, errors and cleanup remain functional.
- Focused clang-tidy on app/navigation test and fortified strict syntax checks
  on all five changed C files: PASS.
- Full `make analyze`: PASS with the repository analyzer/bugprone checks and
  warnings as errors. Reported suppressed system-header/existing NOLINT counts
  are not new application warnings.

The first broad run stopped in the Themes PTY test: it assumed resize reset
focus to Theme. Preserving Variant correctly made the old three-Tab sequence
activate Save. The test now asserts retained Variant focus and uses two Tabs to
reach Preview; `make test-themes` passes. Existing tab-switching/body tests were
updated to the explicit Enter/content-click interaction while retaining their
view, scroll and safety assertions. The new paired-click generator initially
sent press/release together; separating them with settled frames, matching the
existing terminal helper, fixed its input simulation. Early directional checks
also exposed a diagonal horizontal focus jump; restricting horizontal movement
to the visual row resolved that application behavior.

Final local regression, explicitly authorized for this task:

```sh
make test test-native test-tmux test-m15-native test-m16-server test-m16-tui test-m16-openocd
make analyze
```

Both commands completed with exit status 0 on the local Linux host. The runtime
command ran outside the sandbox for owned GDB fixtures, localhost servers and
isolated tmux sockets. It covers the default/model/PTY suites, native acceptance
and live inspectors, real tmux workspace, actual localhost GDB-server integration,
authored OpenOCD lifecycle/TUI exchanges and actual OpenOCD script loading stopped
before hardware initialization. Existing safety and cleanup assertions passed.
Fortified syntax, documentation relative file links/code fences and
`git diff --check` also passed. No commit, tag, push or publication was performed.

Final logs: `/tmp/spatial-regression-final.log`,
`/tmp/spatial-analyze-all.log`, `/tmp/spatial-analysis-final2.log`,
`/tmp/spatial-fortify.log` and `/tmp/spatial-themes-fortify.log`.
The initial broad-run failure remains in `/tmp/spatial-regression.log`.
These logs are disposable local artifacts; this section preserves the results.
Hardware and sanitizer/compiler matrices were not run for this task and remain
separate release checks. These host tests do not establish new board compatibility.
Manual review follows the
[spatial navigation procedure](testing.md#spatial-control-and-content-navigation).

## v0.1.1 release preparation

Status: **awaiting-user**. The checkout targets `0.1.1`; the changelog entry is
prepared for 2026-10-24. No v0.1.1 tag, published release or final release acceptance
is recorded. The earlier v0.1.0 publication and physical-validation boundaries
remain historical evidence rather than fresh v0.1.1 hardware results.

Included implementation references, observed in local history:

| Change | Implementation reference |
|---|---|
| F19 themes and variants | `9079203` |
| Theme documentation and routine commit organization | `e21cc36` |
| Always-on h/j/k/l | `079d3f1` |
| Strict authored ESP fixture warnings | `0dcae74` |
| Source fullscreen | `f3eb663` |
| Spatial controls and deliberate content focus | `53b1e5a` |

Release preparation changes only the version, version-dependent tests and
release documentation. CLI and launcher tests now derive their expected version
and label width from the shared version header. The stale version-header link
now points to this register. Previously recorded broad runtime/static-analysis
results for `53b1e5a` remain in the spatial-navigation section above; they are
not relabeled as newly executed release checks.

Local preparation checks:

- `make -j2 all build/test-cli build/test-tui`, CLI and launcher/terminal tests:
  PASS with the existing strict C17 warning-as-error policy; version is `0.1.1`.
- `make release`: PASS. The hardened Linux x86-64 executable and matching source
  archives are prepared under `build/dist/`; nothing is published automatically.
- SHA-256 verification, extracted binary `--version`/`--help`, GPLv3 license,
  adapted-palette notices and matching embedded source-archive hash: PASS.
- Extracted executable CLI, launcher/terminal, navigation and fullscreen PTY
  checks from outside the repository: PASS. A clean `make -j2` from the extracted
  source archive also passed and reported the same version.
- ELF x86-64, PIE, non-executable GNU stack, GNU RELRO and BIND_NOW checks: PASS.
  Host: Linux 7.2.9-arch1-1 x86_64, GCC 16.2.1, glibc 2.44. The executable records
  GLIBC symbol requirements through GLIBC_2.38; dependency compatibility on other
  distributions remains unverified. `BUILD-INFO.txt` retains dependency details.
- Missing-executable, invalid `SOURCE_DATE_EPOCH` and executable/source-version
  mismatch packaging cases: rejected as expected.
- Fortified strict syntax checks on both changed test files: PASS.
- Documentation relative file links/code fences and `git diff --check`: PASS.
  The final source archive matches all 153 tracked files in the checkout.

An additional analyzer invocation on the CLI/TUI test sources flagged the CLI
harness's intentional `execv` of its caller-selected test binary as a taint sink.
The same check reproduced on the unchanged `HEAD` CLI harness. This optional
harness analysis is not a passed check; no suppression or harness behavior change
was introduced. The canonical `make analyze` scope is production sources.

The first hosted v0.1.1 default-suite run failed at
`tests/integration/test_registers.c:83`: the hidden-register baseline check saw
`changed` after a fake stop. The test had treated the stop command's `^done`
reply as completion, although the fake peer emits `*stopped` separately. It could
make Registers visible before the stop event reached the model. The test now
waits for the controller's new stopped generation before revealing Registers;
the fake peer can hold that event after acknowledging the command to exercise
the ordering explicitly. The register model and its change-marker assertion are
unchanged. Local `make -s test-m09-model`, a separate fortified
`make -s BUILD_DIR=build/ci-register CPPFLAGS=-D_FORTIFY_SOURCE=3 test-m09-model`,
and `make -s test-controller` passed. The failed hosted run remains a failure;
broader post-fix CI evidence is pending.

Artifacts to attach after final release acceptance:

- `build/dist/the-bugger-v0.1.1-linux-x86_64.tar.gz`
- `build/dist/the-bugger-v0.1.1-source.tar.gz`
- `build/dist/SHA256SUMS`

The source hash is embedded in the binary archive's `BUILD-INFO.txt`; the external
checksum asset records both final archive hashes. Rebuild after any subsequent
source/documentation edits. Older v0.1.0 archives may coexist in the output directory and are
not v0.1.1 assets.

Current local artifacts include `/tmp/v011-build.log`, `/tmp/v011-package.log`,
`/tmp/v011-artifacts.log`, `/tmp/v011-packaged-ui.log`,
`/tmp/v011-package-negative.log`, `/tmp/v011-fortify.log`,
`/tmp/v011-focused-analysis.log` and `/tmp/v011-analysis-baseline.log`.
The extracted build/check directories are disposable local artifacts.

The fresh host compiler/sanitizer/full-regression matrix is pending explicit run
authorization/results. Fresh physical STM32/ARM, ESP32/Xtensa and ESP32/RISC-V
release validation, manual review and final release acceptance remain pending.
The v0.1.0 RISC-V deferral does not authorize a v0.1.1 waiver. Follow the
[every-release matrix](testing.md#every-release-regression-matrix); do not infer
hardware PASS from the host or packaging checks above.

## Multi-file Source tabs

State: **automated-verified; awaiting-user**. This shared Source UI addition is
unreleased and does not establish new target compatibility. Each Source pane can
retain a Current tab and up to seven GDB-known files. Opened tabs remain pinned
across stops; the active file is read through the existing bounded local source
loader. Full path identity distinguishes duplicate basenames.

Local focused checks on 2026-10-24:

- `make -s all build/test-code` and `build/test-code "$PWD/build/fake-mi"`:
  PASS, including pinned-file stop retention, duplicate-open selection, close,
  reset and invalid-tab handling.
- `build/test-code-native "$PWD/build/code-fixture" "$PWD/build/code-fixture-optimized" "$PWD/build/code-fixture-stripped" "$PWD/build/code-fixture-cpp" "$PWD/build/code-fixture-relocated" "$PWD/tests/fixtures/native/relocated"`:
  PASS outside the sandbox with real GDB, including two duplicate-basename files,
  tab selection, a later stop and closing a tab.
- `build/test-code-tui "$PWD/build/the-bugger" "$PWD/build/code-fixture" "$PWD/build/debug-fixture"`:
  PASS outside the sandbox with real GDB. The Source TUI check also switches,
  closes and reopens Current/file tabs before execution. An earlier sandbox
  invocation could not start its ptraced inferior. An initial outside-sandbox
  run found a TUI helper that selected a disassembly text match before the
  Source marker after the new tab row shifted layout. The helper now checks
  the Source gutter, and
  the rerun passed.
- `build/test-navigation "$PWD/build/the-bugger"`: PASS for shared spatial
  controls and explicit content focus. `make -s all build/test-code-tui
  build/test-navigation`, a final `make -s all build/test-code`, and
  `git diff --check`: PASS with strict warnings.

The broader default/native/tmux and static-analysis matrices were not run for
this gate. Manual multi-file use, compact tab cycling and acceptance remain
pending.

### CI correction — source catalog ordering

The hosted Ubuntu 26.04 / GDB 17.1 run for PR #19, merge revision `e6fcf0a`,
passed the default suite and then failed the native suite at
`test_code_native.c:185`. The preceding assertions verified the correct contents
for each opened file. The new tab assertion incorrectly assumed that GDB listed
`left/duplicate.c` before `right/duplicate.c`, assigning those identities to tab
1 and tab 2. The local run had used that order; the hosted run did not.

The test now finds each source by full path, records its actual tab, and runs
the relocated-source workflow with both explicit opening orders. Content,
full-path identity, stop retention, source mapping, breakpoint and close
assertions remain. Application code is unchanged by this correction.

Local `make -s BUILD_DIR=build/ci-source-order CPPFLAGS=-D_FORTIFY_SOURCE=3
build/ci-source-order/test-code-native` passed with strict warnings. Running that
binary with the six fixture/source arguments recorded above passed outside the
sandbox, including left-first and right-first tab opening. `git diff --check`
also passed. The failed hosted run remains failed; native checks after this
failure, tmux and the remaining integration targets were not reached. A new
hosted run is pending.

## Spatial content-focus transfer

State: **automated-verified; awaiting-user**. Ctrl+arrows and Ctrl+h/j/k/l
transfer existing content focus to a visible neighboring pane using the rendered
layout. The transfer preserves active view tabs, viewports and the last control
identity. Directions stop at edges; compact/fullscreen rendering excludes hidden
panes. Source/Disassembly transfers update stepping mode without moving execution.
Legacy Ctrl+H/J input overlaps Backspace/line feed; those bytes are treated as
pane movement only while workspace content focus is active.

Local focused checks:

- `make -s all build/test-navigation build/test-code-tui build/test-fullscreen`:
  PASS with the existing C17 warning-as-error policy.
- Final `make -s test-navigation`: PASS for Ctrl+arrow/Ctrl+hjkl equivalence,
  decoded Backspace, all four directions, edge stopping, nested split selection,
  retained viewports, Escape recovery, literal field editing and fullscreen/
  compact isolation. Local output: `build/content-focus-navigation.log`.
- `build/test-fullscreen "$PWD/build/the-bugger"`: PASS for demo rendering,
  restoration, splits/resizing and hidden hit regions.
- `build/test-code-tui "$PWD/build/the-bugger" "$PWD/build/code-fixture" "$PWD/build/debug-fixture"`:
  PASS outside the sandbox with real GDB, including Source → Disassembly → Source
  content transfer, corresponding stepping modes and unchanged PC.
- Focused `clang-tidy src/tui/app.c` with the `make analyze` analyzer/bugprone
  checks and warnings-as-errors: PASS; no unsuppressed diagnostics. Local output:
  `build/content-focus-analysis.log`.
- Fortified strict `cc -fsyntax-only` on `src/tui/app.c`,
  `tests/integration/test_navigation.c` and `tests/integration/test_code_tui.c`:
  PASS. `git diff --check`: PASS.

Full default/native/remote/tmux, sanitizer/compiler matrices and fresh physical
checks were not run for this change. Manual terminal/multiplexer key forwarding
and user acceptance remain pending; no new hardware compatibility is implied.

### CI correction — Enter versus Ctrl+J

The Tests log in `logs_108737438474.zip` records hosted merge revision
`6f461b3` failing `test-context-tui` while expecting `LIVE | T1 frame #4`.
After Down+Enter in Call Stack, content focus moved to Locals and the selected
frame remained #3. The same failure reproduced locally with the unchanged
Call Stack test. This was an application regression: curses translated Enter's
carriage return into line feed, which the new content shortcut treated as Ctrl+J.

Startup now explicitly calls `nonl()` after `raw()` to keep those inputs distinct.
The existing Call Stack frame-selection assertion remains unchanged and passed
after the fix. The navigation regression additionally checks that Enter retains
Registers content focus while Ctrl+J transfers it down to Console.

The shared `make test-ci` target contains the exact previous hosted Tests target
list; workflow triggers, job count and the analysis job remain unchanged.
Local code/test/build preflight now requires this complete baseline in a fresh
fortified build directory rather than only selected focused tests.

Local verification of the uncommitted fix based on
`f591e631f2e85dc3c79c4a9a9e0240fbbba1a5ce`:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-content-enter CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-content-enter-tests.log 2>&1
```

Result: **PASS, exit 0**, from a previously nonexistent build directory. The
complete default, native, tmux, real localhost remote, OpenOCD server/TUI and
offline real-OpenOCD target list completed. This includes the original Call Stack
keyboard-selection test, the explicit Enter/Ctrl+J navigation regression, both
duplicate-source opening orders and terminal/signal restoration. No GDB/OpenOCD
processes remained after completion. The full local log is
`build/ci-content-enter-tests.log`.

Local environment: Linux 7.2.9-arch1-1 x86_64, GCC 16.2.1, GDB 18.1, tmux 3.8,
ncursesw 6.6.20251230 and OpenOCD 0.12.0-01004-g9ea7f3d64-dirty. These are local
host results, not a replacement for the pending Ubuntu 26.04 / GDB 17.1 hosted
rerun. Workflow target-list equivalence, relative documentation file links and
`git diff --check` also passed. The archive's analysis log was not inspected;
fresh sanitizer/compiler/hardware matrices were not run for this correction.

## Inline GDB Console command entry

Implemented for maintainer review on 2026-10-24; acceptance and physical-board manual
checks are not implied. The separate command screen is replaced by a bounded
pane-local field below Console output, with Enter/Send, retained rejected drafts,
Escape to leave editing and unchanged deliberate GDB/MI dispatch. Save Log keeps
its destination dialog. Output scrollbars exclude the new input row.

Local focused native and code TUI checks passed with real GDB, including
actual command output/errors, Source/Disassembly PC assertions, horizontal log
scrolling, keyboard-only access, pane-local drafts and compact resizing. The
new focused Console case also passed through an isolated real tmux server using
its default Escape forwarding delay. `make test-native` now includes that case.
Logs: `build/console-inline-focus-native.log`, `build/console-inline-code.log`
and `build/console-inline-tmux-synchronized.log`.

The first complete baseline failed an existing code-stepping assertion because
the test pressed F10 while the new command field still had editing focus. The
test now explicitly selects Source before stepping; its original PC assertion
is preserved and passes. The initial baseline log remains
`build/ci-console-inline-tests.log`. Early focused checks also exposed harness
assumptions: field focus was initially checked through reverse-video styling
instead of the actual caret, and the tmux test used a pre-existing Loaded label
as an Escape acknowledgement. The tests now inspect the caret and await actual
field departure without changing tmux's Escape delay. Initial focused logs are
retained under `build/console-inline-*-initial.log` and
`build/console-inline-tmux-debug.log`. A sandboxed native run could not launch
the inferior; real-GDB verification ran outside that sandbox without changing
host ptrace settings.

All 60 unit/integration/support C sources compiled successfully with
`CPPFLAGS=-D_FORTIFY_SOURCE=3` and the project's warning-as-error flags in
`build/console-inline-compilation`; the complete compiler log is
`build/console-inline-test-compilation.log`. This includes the physical-board
TUI runner's updated inline-entry expectation, but does not execute hardware.

Final complete baseline command (fresh build directory):

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-console-inline-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-console-inline-final-tests.log 2>&1
```

Final baseline outcome: **PASS, exit 0**. Default, native, tmux, localhost remote
and owned-server/TUI/offline OpenOCD checks completed, including both inline
Console modes and the original code-stepping assertions. The exact source/test/Makefile diff and base
revision are retained in `build/ci-console-inline-final-tree.patch` and
`build/ci-console-inline-final-base.txt`. Local environment: Linux
7.2.9-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8 and ncursesw
6.6.20251230. Local results do not establish hosted Ubuntu success. No fresh
physical hardware, sanitizer/compiler matrix or static-analysis run is claimed.
The final host process audit found no remaining GDB, OpenOCD or frontend processes.
The tested source/build snapshot comparison, relative documentation file-link
checks and `git diff --check` passed.

Handoff correction: the isolated test build initially left the usual
`build/the-bugger` executable stale, so the maintainer still saw the old Command page.
Rebuilding with `make all` and rerunning the native TUI runner against that
executable both passed, including inline entry and cleanup.
Logs: `build/console-inline-default-build.log` and
`build/console-inline-default-native.log`. Restart the application to use the
rebuilt executable; an already-running process retains its previous code.

## Terminal-size warning correction

Implemented for maintainer review on 2026-10-25. The warning below 48 columns or
18 rows now says `Terminal too small` in both demo and live sessions, shows
`Current: COLSxROWS`, and retains the existing minimum/state/quit instructions.
No layout threshold or target-control behavior changed.

Local focused TUI and native TUI checks passed against the rebuilt normal
`build/the-bugger`. Coverage includes 15x5, width-only and height-only failures,
recovery at exactly 48x18, retained command drafts and a running native target
remaining running after warning/recovery. Logs:
`build/terminal-size-focused-build.log`, `build/terminal-size-focused-tui.log`
and `build/terminal-size-focused-native.log`. The initial native check assumed
the command field was still focused after returning from the control-free
warning; it now explicitly resumes editing after verifying the draft survived.
The original failed log is `build/terminal-size-focused-native-initial.log`.

The first complete baseline stopped at the workspace runner's remaining
expectation of `DEMO:`. That expectation now matches the deliberately changed
warning; its layout-restoration assertions remain intact. Initial full log:
`build/ci-terminal-size-tests.log`. The updated focused workspace runner passed;
its log is `build/terminal-size-focused-workspace.log`.

Final complete local baseline, with an initially nonexistent build directory:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-terminal-size-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-terminal-size-final-tests.log 2>&1
```

Baseline result: **PASS, exit 0**, including default/native, real tmux,
localhost remote, owned-server/TUI and offline OpenOCD checks. Source/test diff
and base revision are recorded in
`build/ci-terminal-size-final-tree.patch` and `build/ci-terminal-size-final-base.txt`.
Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8 and
ncursesw 6.6.20251230. Real-GDB checks run outside the ptrace sandbox. These are
local results, not hosted Ubuntu or fresh physical-board evidence; no additional
sanitizer/compiler matrix or static-analysis run is claimed.
The final host audit found no remaining GDB, OpenOCD or frontend processes.
The tested source snapshot, relative documentation file links and
`git diff --check` also passed.

## Personal Keybinds configuration

Implemented for maintainer review on 2026-10-25; **AWAITING USER ACCEPTANCE**.
Config → Keybinds edits 30 personal debugger/navigation actions with staged
validation, Back cancellation, Defaults and Save. Bindings share global
`preferences.json` with themes, preserving each other on writes. Connection
profiles contain no bindings and cannot override them. Legacy version-1 profile
keys are ignored; subsequent writes (including recents) use key-free version 2.
Older apps requiring version 1 cannot read those new stores. Terminal interception
still varies; fixed arrows/Ctrl+arrows, Tab/Shift+Tab, Escape and Ctrl+Q remain.

Local focused checks passed: key parsing/matching/defaults; duplicate/reserved
keys; preference persistence, corrupt-file preservation and stale writers;
legacy-profile compatibility and key-free writes; centered editor, draft
save/cancel/defaults, compact/monochrome, literal fields and theme independence;
profile loading with global shortcuts; real GDB Continue/Pause, Console input
and content-pane transfer, directly and through an isolated real tmux server.
Existing Themes, navigation and native profile checks also passed. Artifacts:
`build/keybinds-unit-final.log`, `build/keybinds-themes.log`,
`build/keybinds-native-final.log`, `build/keybinds-tmux-final.log`.

Development failures are retained, not counted as passes. Initial mouse editor
checks exposed press/release queue ordering in the new harness; separating the
events with the existing terminal helper's settling behavior fixed the harness.
The first native run passed its debugger assertions but its later keyboard
traversal overlooked the newly created recent-profile row; the fixture now
accounts for that row. Logs: `build/keybinds-focused.log`,
`build/keybinds-native.log`. An initial attempted tmux run used the older harness
binary because compilation had not finished; only the rebuilt run with the
explicit real-tmux PASS marker in `build/keybinds-tmux-final.log` is tmux evidence.

The authorized static-analysis command initially failed on a parser increment
inside a condition and adjacent action/key parameters. The parser now advances
separately; the domain-validated index/key interface has a documented targeted
analyzer suppression. Final `make BUILD_DIR=build/keybinds-analysis analyze`
passed, exit 0; initial/final logs are `build/keybinds-analysis.log` and
`build/keybinds-analysis-final.log`. All C unit/integration/support sources also
compiled with `_FORTIFY_SOURCE=3` and strict warnings, exit 0, in the fresh
`build/keybinds-test-compilation` directory; log:
`build/keybinds-test-compilation.log`.

The complete ordinary host baseline uses a fresh directory:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-keybinds CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-keybinds-tests.log 2>&1
```

Baseline result: **PASS, exit 0**. The shared CI target includes default,
native, real tmux, localhost remote, owned-server/TUI and offline OpenOCD suites,
plus the new editor/model and direct/tmux native keybind checks. Terminal fixtures
use isolated personal preferences; persistence tests explicitly opt into owned
fixtures through `TB_TEST_CONFIG_HOME`, never developer settings.

The source/test/build SHA-256 manifest is `build/keybinds-tested-tree.json`;
base revision and tracked diff are `build/keybinds-base.txt` and
`build/keybinds-tree.patch`. The manifest includes new untracked source/test
files. Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1,
tmux 3.8, ncursesw 6.6.20251230 and clang-tidy 23.1.3; complete versions:
`build/keybinds-environment.log`. GDB runs outside the ptrace sandbox.
The normal `build/the-bugger` was rebuilt (`build/keybinds-default-build.log`).
Local results do not establish hosted Ubuntu success, physical-board acceptance
or sanitizer/compiler-matrix coverage; none of those additional runs is claimed.

Final process audit found no remaining GDB, OpenOCD or frontend processes
(`build/keybinds-process-audit.log`). The unchanged source/test/build manifest,
relative documentation file links and `git diff --check` passed. Final delivery
file hashes, including documentation, are in `build/keybinds-delivery-tree.json`.
The isolated fortified test-compilation command was:

```sh
sources=(tests/unit/*.c tests/integration/*.c tests/support/*.c)
objects=("${sources[@]/%.c/.o}")
objects=("${objects[@]/#/build/keybinds-test-compilation/}")
make BUILD_DIR=build/keybinds-test-compilation CPPFLAGS=-D_FORTIFY_SOURCE=3 "${objects[@]}"
```

## Keybinds tables and direct capture revision

The initial selector/text-entry design above was not accepted. The maintainer requested
this replacement on 2026-10-25; status remains **AWAITING USER ACCEPTANCE**.
Config → Keybinds now shows Action/Key tables, side by side at ≥112 columns and
one scrollable table below that threshold. Key cells capture actual keypresses,
blank the old value and emphasize only the capture border. Draft differences
retain a distinct border. Undo reverses individual edits or a confirmed restore
of defaults. Restore Defaults and discard/quit with unsaved changes require
confirmation; only Save persists. Inactive buttons have no focus/hit rectangles
or action side effects. Personal preferences and profile separation are unchanged.

The expanded local focused table test passed in
`build/keybinds-table-focused-5.log`. It checks border-only capture emphasis,
Escape cancellation, Delete clearing, reserved/conflicting keys, keyboard Enter
capture, inactive screen/file no-ops, undo, all warning/cancel/confirm paths,
save/reload, theme independence, every binding category and literal fields.
It covers resize while capturing, the 111/112-column transition, all 30 rows,
scroll/navigation and 48×18/monochrome behavior.

Initial focused failures remain in `build/keybinds-table-focused.log` through
`build/keybinds-table-focused-3.log`: the new harness used the wrong application-mode
Home sequence, matched warning prose instead of the bracketed confirmation button,
and needed bounded mouse/input settling. The next run passed. Adding capture-resize
coverage then exposed a partial-frame timing assumption in the test
(`build/keybinds-table-focused-final.log`); the harness now waits for the table
headers and footer after resize, preserving the capture assertions.

Static analysis initially reported possible negative/oversized table indices
(`build/keybinds-table-analysis.log`). Row counts, selected actions and array
accesses now have explicit bounds. The final authorized command
`make BUILD_DIR=build/keybinds-table-analysis analyze` passed, exit 0; log:
`build/keybinds-table-analysis-final.log`. All C unit/integration/support sources
also compiled with `_FORTIFY_SOURCE=3` and strict warnings in the initially fresh
`build/keybinds-table-test-compilation` directory. The final harness edit was
recompiled afterward; logs: `build/keybinds-table-test-compilation.log` and
`build/keybinds-table-test-compilation-final.log`, both exit 0.

Complete ordinary host baseline, using an initially nonexistent directory:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-keybinds-table CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-keybinds-table-tests.log 2>&1
```

This initial baseline passed the direct/native flow but stopped on the tmux
capture-border assertion, exit 2. The diagnostic byte stream in
`build/keybinds-table-tmux-diagnostic.log` proves that tmux forwards UTF-8
box-drawing characters with the reverse attribute present. The ASCII-only test
screen reader dropped those bytes, losing both their positions and attributes.
The reader now decodes single-cell box drawing while retaining border emphasis;
no application assertion was removed. The focused direct and real-tmux/native
checks then passed in `build/keybinds-table-direct-final.log` and
`build/keybinds-table-tmux-final.log`, including the unchanged border assertion.
All C test sources were recompiled after the reader/header change, exit 0;
`build/keybinds-table-reader-compilation.log`.

The last resize-wait harness edit preceded its compilation in that initial run;
the corresponding object timestamp and final source manifest were checked. The source/test/build SHA-256 manifest is
`build/keybinds-table-tested-tree.json`. Environment is unchanged from the
personal-keybind record above; these are local host results, not hosted Ubuntu,
physical-board or sanitizer/compiler-matrix evidence. The normal
`build/the-bugger` was rebuilt; log: `build/keybinds-table-build-5.log`.

Final complete baseline, with another initially nonexistent build directory:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-keybinds-table-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-keybinds-table-final-tests.log 2>&1
```

Final baseline result: **PASS, exit 0**. Its frozen source/test/build hashes
are `build/keybinds-table-final-tested-tree.json`. This run includes the UTF-8
screen-reader correction throughout the shared input/terminal suites.

The final baseline includes default/native, direct and real-tmux keybind capture,
context/source navigation, terminal restoration, localhost remote, owned-server
and offline OpenOCD checks. The final process audit found no remaining GDB,
OpenOCD or frontend processes (`build/keybinds-table-process-audit.log`).
The frozen source manifest, relative documentation file links and
`git diff --check` passed. Final delivery hashes, including documentation and new
files, are `build/keybinds-table-delivery-tree.json`. No hosted Ubuntu,
physical-board or additional sanitizer/compiler-matrix result is claimed.

## Keybind column spacing and header padding

Manual review requested tighter horizontal spacing and a small additional gap
below the instructions. Implemented for review: fixed compact 34-column tables
with a 22-column action area and 12-column key cells, centered within narrower
menu cards. Long additional-key suffixes were removed from row labels without
changing their behavior. The 112-column two-table threshold is unchanged.
One blank line now separates the instructions and table headings; row capacity
accounts for that padding at the 48×18 minimum.

Local focused capture/table tests passed, exit 0, after rebuilding the normal
`build/the-bugger`; logs: `build/keybinds-spacing-padding-build.log` and
`build/keybinds-spacing-padding-focused.log`. This preserves capture, borders,
undo, inactive-button no-ops, confirmations, all rows, responsive transitions,
persistence and literal fields. The earlier column-only focused check also
passed (`build/keybinds-spacing-focused.log`) before the requested padding was
added; it is not the final revision's evidence.

Fresh final ordinary host baseline:

```sh
TERM=xterm-256color make BUILD_DIR=build/ci-keybinds-spacing-padding CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci \
  > build/ci-keybinds-spacing-padding-tests.log 2>&1
```

Baseline result: **PASS, exit 0**. Frozen source/test/build hashes:
`build/keybinds-spacing-padding-tested-tree.json`. The host environment and
local-vs-hosted/hardware limitations are unchanged from the records above.
Status remains **AWAITING USER ACCEPTANCE**; no Git mutations were performed.

The final spacing/padding static-analysis command
`make BUILD_DIR=build/keybinds-spacing-padding-analysis analyze` passed, exit 0;
log: `build/keybinds-spacing-padding-analysis.log`. The earlier column-only
analysis also passed but predates the requested header padding; it is not the
final static-analysis record.

Final audit found no remaining GDB, OpenOCD or frontend processes; log:
`build/keybinds-spacing-padding-process-audit.log`. The tested source manifest,
local documentation links and `git diff --check` passed. Final delivery file
hashes are `build/keybinds-spacing-padding-delivery-tree.json`.

## Opt-in Vim-like input — 2026-10-25

State: implemented, awaiting user acceptance. The maintainer selected Normal on field
entry. Vim-like navigation is now opt-in in Config → Keybinds, with a personal
boolean independent of profiles. New/legacy preferences default off; legacy stock
aliases alone are cleared without rewriting the file. Custom assignments and
appearance are preserved. Toggle/Undo/discard/Restore Defaults/Save share the
existing draft transaction. Normal/Insert field editing adds explicit footer
and edge feedback without target operations on mode changes.

Local development checks compiled with GCC 16.2.1, C17, strict warnings and
`CPPFLAGS=-D_FORTIFY_SOURCE=3` under `build/vim-focused`. `test-editor`, preference
unit checks, `test-keybinds` and `test-navigation` passed after fixes. The first
navigation run exposed a real cursor bug: rendering an unfocused empty field
clamped the shared focused cursor and reversed subsequent typing. Rendering now
uses a separate idle cursor for unfocused fields. An earlier keybind test still
expected factory `k`; it now asserts the deliberately unbound factory value,
while the navigation comparison explicitly enables Vim input. Existing default-off
literal-entry and real custom Ctrl+H dispatch assertions remain covered.

Focused logs: `build/vim-evidence/initial-build.log`,
`focused-initial-failure.log`, `focused-final.log`. A preliminary build invocation
also requested nonexistent `test-preferences`; the actual unit binary was built
and executed explicitly. No application assertion was removed to hide a failure.

Full baseline command (local, outside the sandbox for ptrace, sockets and tmux):

```sh
TERM=xterm-256color make BUILD_DIR=build/vim-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1 (20260810), GDB 18.1,
tmux 3.8; `TERM=xterm-256color`. Fresh build directory; the existing CI workflow's
Tests job uses this same target, on hosted Ubuntu 26.04. Log:
`build/vim-evidence/test-ci.log`. Exact application/test/build inputs are recorded
in `build/vim-evidence/source-manifest.sha256` (manifest SHA-256
`b08a32f8e49d854a07596839578ab8302f8bc688727809b85718ded97aee4c28`).

The first complete baseline stopped in the isolated tmux keybind test while
waiting for Normal feedback after the Console → Memory handoff. Its full log is
`build/vim-evidence/test-ci-initial-tmux-failure.log`. Diagnostic rerun
`tmux-debug.log` located the failure at Memory focus: the harness sent a mouse
sequence while the prior standalone Escape could still be pending in tmux.
The harness now waits for the field-mode indicator to disappear and asserts
that the stopped workspace remains open before sending another click. It also
waits for Insert feedback before submitting `start`. No application assertion
was weakened. `tmux-debug2.log` records the passing real-GDB/tmux rerun.

The final baseline uses `BUILD_DIR=build/vim-ci-final-20261025` with the same
command/flags, in another fresh directory. Log: `build/vim-evidence/test-ci-final.log`.
Final input manifest: `build/vim-evidence/source-manifest-final.sha256`, SHA-256
`99dd6dc5396cc2963cc4a5e29b8a0f1f53833e22030da141f9e37bcb55c3ed38`.
That run reached the existing source-view integration test and exposed another
old default assumption: it sent Ctrl+H without enabling Vim-like input. The test
now uses fixed Ctrl+Left, retaining its source-stepping and unchanged-PC
assertions. Opt-in Ctrl+H coverage remains in navigation and custom keybind tests.
The failure log is `build/vim-evidence/test-ci-default-alias-failure.log`.
A subsequent complete retry was interrupted when the maintainer's desktop session
ended, during the remote test; `test-ci-session-interrupted.log` preserves that
partial run. A read-only host process audit found no surviving test/debugger
processes before restarting. The complete baseline was restarted in the same
freshly created task directory with unchanged flags; no older task's objects were
used. Final baseline result: PASS (exit 0), including default/native tests, direct and
isolated tmux input, real localhost remote sessions, authored managed-server
cases and actual OpenOCD pre-initialization script checks. Native coverage includes
context selection, text-entry/Enter/Backspace, source stepping, terminal restoration
and cleanup. New mode checks passed directly and through real tmux. A final
read-only host process audit found no surviving test/frontend/GDB/gdbserver/
OpenOCD/tmux processes. `git diff --check` passed. Status remains awaiting maintainer
manual review and acceptance; this is local host evidence, not a hosted CI result.

Local
`make BUILD_DIR=build/vim-input-analysis analyze` passed with clang-tidy 23.1.3
(`build/vim-evidence/analysis.log`); project diagnostics were not suppressed to
obtain success. Fortified compilation of every `tests/{unit,integration,support}/*.c`
object under `build/vim-input-analysis` also passed, matching CI's compilation
step (`build/vim-evidence/test-compilation.log`). Local host success does not establish hosted Ubuntu success or
physical-board validation. No hardware, sanitizer or additional compiler matrix
was run. `make all` rebuilt the ordinary review binary at `build/the-bugger`
(`build/vim-evidence/review-build.log`). Final manual review uses the
[opt-in walkthrough](testing.md#opt-in-vim-like-input); no maintainer manual acceptance
is recorded. Full Vim editor emulation remains excluded.

## tmux RGB theme rendering — 2026-10-25

The maintainer reported that Macchiato backgrounds differed inside tmux despite a
working `tmux-256color`/`Tc` configuration. The app selected Alacritty direct
color outside tmux but kept the 256-color description inside it, quantizing
subtle blue-gray surfaces. The maintainer subsequently confirmed that the focused
executable (`build/tmux-color-focused/the-bugger`) corrected the visual issue in
their own tmux setup. This is an maintainer-reported visual check, not a full hardware
or release-matrix result.

Implementation uses ncurses terminfo and conventional RGB advertisements:
COLORTERM truecolor/24bit, RGB/Tc flags, or setrgbf plus setrgbb. It selects a
matching tmux-direct description for tmux/screen names inside tmux, preserves
Alacritty handling, and falls back to the original TERM if no direct description
is available. NO_COLOR remains authoritative. No palette slots, environment,
user tmux configuration or server options are changed. A preliminary subprocess
probe was replaced during development with the smaller existing-library approach
following review of Neovim, Notcurses, tmux and ncurses primary documentation.

Local focused checks passed with GCC 16.2.1 and fortification under
`build/tmux-color-focused`: `test-terminal-description` and `test-tmux-colors`.
The real tmux test uses an isolated server and the reported `*:Tc` override;
it checks exact Macchiato workspace/panel/raised background RGB values and
text/accent foreground RGB values against standalone output, changes to Rose
Pine Dawn, and checks 256-color and NO_COLOR fallback behavior. Existing terminal
restoration checks run on every exit. `focused-final.log` under
`build/tmux-color-evidence` records success. Earlier focused failures are retained:
`focused-theme-selection-failure.log` used the wrong family-cycle count;
`focused-fallback-fixture-failure.log` assumed unsetting the parent's COLORTERM
would remove it from tmux children. Current tmux sets that variable itself, so
the fixture now removes it explicitly only for its app process. Application
assertions and real color comparisons remain intact.

Fresh full host baseline (local outside sandbox for ptrace, sockets and tmux):

```sh
TERM=xterm-256color make BUILD_DIR=build/tmux-color-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1 (20260810), GDB 18.1,
tmux 3.8. Log: `build/tmux-color-evidence/test-ci.log`. Exact application, test,
workflow and build inputs: `build/tmux-color-evidence/source-manifest.sha256`
(manifest SHA-256
`09159c7235d1ddaf278584b065cd4628b747c6393bd30e91135c56fc5e5cb13f`).
Full baseline result: PASS (exit 0). New exact-color/fallback tests, existing
mouse/drag/split/function-key/resize behavior, live keybind/Normal/Insert input,
context selection, native/remote sessions and actual OpenOCD pre-init checks all
passed. The final read-only host process audit found no surviving frontend,
test, GDB, gdbserver, OpenOCD or tmux processes. `git diff --check` passed.
This is automated local host evidence; hosted Ubuntu execution remains unverified.

`make BUILD_DIR=build/tmux-color-analysis analyze`
passed with clang-tidy 23.1.3 (`build/tmux-color-evidence/analysis.log`).
Fortified compilation of every C test/support object passed (exit 0); its log is
`build/tmux-color-evidence/test-compilation.log`. The ordinary review executable
was rebuilt through `make all` at `build/the-bugger`
(`build/tmux-color-evidence/review-build.log`). Local results do not establish
hosted Ubuntu success. No physical targets, sanitizer or additional compiler
matrix were run. Exact rendering still requires RGB forwarding by tmux and a
capable outer terminal; the application cannot supply absent terminal capability.

## v0.1.2 release preparation — 2026-10-25

Status: prepared and locally verified; awaiting maintainer acceptance, not published
or release-approved. The maintainer
confirmed the tmux visual correction and merged the preceding work. Preparation
uses the maintainer's existing `chore/prep_v0.1.2_release` branch, based on
`f2d085e78552b933f792330a1ed07d0bea5c7761`. The version and dated changelog now
identify 0.1.2. A version directory is the default distribution destination;
`RELEASE_DIST_DIR` remains an explicit override. This prevents one release's
checksum file from replacing another version's checksum file. Existing
`build/dist/v0.1.0/` and `v0.1.1/` artifacts are preserved. The maintainer's preliminary
`make release` invocation used the old 0.1.1 version; those root-level outputs
are not v0.1.2 artifacts and were not relabeled.

Included implementation references, read from actual local history at preparation:

| Change | Implementation reference |
|---|---|
| Multi-file Source tabs | `d94ffac72bb467e95c08ec9fefb162cc781c2208` |
| Source catalog-order regression | `9a869d203820bae28d2c575471612ddfcc3fa65a` |
| Spatial content-pane transfer | `4a55838a8e8942954446780b41ade18716fde84b` |
| Preserve Enter during content focus | `84efd848748e0479add02d52f244b31a4005f908` |
| Startup debugging / F13 documentation | `5c31adacc2e10006c7728b2748959da6a0b6e9af` |
| Inline Console command entry | `85bd6fd76f2beab2ca4b2b8a866b0a67d1daf7b5` |
| Terminal-size warning | `77b2d86fb3cedbda4d3729a17e4c44a3df0841e2` |
| Personal keybind tables | `4e857b55a75b3db1b9f85cb8221010ec8a67ed9a` |
| Opt-in Vim-like input | `40894bf8d51b216a77c067555b6111452db9b560` |
| tmux RGB rendering | `f2d085e78552b933f792330a1ed07d0bea5c7761` |

The final release-preparation commit and resulting main/tag commit remain
maintainer-controlled; no hash is invented for an uncreated commit. The preceding
rendering feature's source analysis passed on this production code; preparation
changes the version, distribution destination and release documentation.

Local checks passed (exit 0):

- Fresh fortified baseline:
  `TERM=xterm-256color make BUILD_DIR=build/v0.1.2-ci CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  Log: `build/v0.1.2-evidence/test-ci.log`. Exact application, test, workflow
  and build inputs: `build/v0.1.2-evidence/test-inputs.sha256` (manifest SHA-256
  `e5c85141009278efd122ee6dcf4ac61fd221213f96ca264aaa5d00b17744f03b`).
- Hardened `make release`, extracted binary/checksum/license/source-identity and
  ELF inspection, clean build from extracted source, then packaged CLI, terminal,
  workspace, navigation and exact-color real-tmux checks. Logs:
  `build/v0.1.2-evidence/package-final.log`, `artifact-checks.log`,
  `source-clean-build.log`, `packaged-ui.log`.
- The first source-completeness comparison correctly found that README had
  changed after the preliminary archive was built; the archive is regenerated
  after documentation edits. The initial failure is retained in
  `build/v0.1.2-evidence/artifact-initial-snapshot.log`; the successful final
  comparison supersedes that incomplete snapshot.
- Missing executable, invalid SOURCE_DATE_EPOCH and old-binary/new-source
  version mismatches were rejected as expected (`package-negative.log`). The
  explicit RELEASE_DIST_DIR override produced exactly three matching assets
  (`package-output-override.log`).

Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1 (20260810), GDB 18.1,
tmux 3.8 and glibc 2.44. The packaged executable references GLIBC symbols
through GLIBC_2.38; shared dependencies may impose additional requirements.
The final documentation snapshot is repackaged and the extracted binary, source
identity, independent source build and packaged UI checks are verified again.
The ordinary review executable is rebuilt at `build/the-bugger`.

Prepared distribution files (attach separately after release acceptance):

- `build/dist/v0.1.2/the-bugger-v0.1.2-linux-x86_64.tar.gz`
- `build/dist/v0.1.2/the-bugger-v0.1.2-source.tar.gz`
- `build/dist/v0.1.2/SHA256SUMS`

SHA256SUMS records the final archives' numeric hashes; the binary's BUILD-INFO.txt
also embeds its corresponding source archive's hash. The source archive cannot
contain its own final checksum. A local external release manifest records the
final archive identities without a self-referential documentation/hash cycle.
GitHub's two automatic source snapshots are separate from these three uploads;
filenames in documentation and local preparation do not establish publication.

Release limitations remain explicit: local host tests do not establish hosted
Ubuntu success or fresh physical-board results. Fresh STM32/ARM, ESP32/Xtensa
and ESP32/RISC-V release-matrix evidence, required PR checks and final maintainer
release acceptance remain outstanding. M17 is historical board evidence, and
the v0.1.0 physical RISC-V deferral does not automatically apply to v0.1.2.
No hardware, sanitizer or additional compiler matrix was run during preparation.
The packaged executable is dynamically linked; recorded host/library requirements
do not establish compatibility with older distributions.

## Contextual menu footers — 2026-10-25

Status: automated-verified; awaiting user acceptance. The maintainer supplied an existing fix branch.

The launcher instruction was stored as a global status and leaked into Config,
Themes, Profiles and session forms. Keybinds already cleared that particular
instruction on entry, but navigation could carry other previous-page notices.
Guidance now comes from the current page; ordinary navigation clears transient
notices, and explicit operation-result transitions preserve relevant success/error
feedback. Keybind capture/progress, preview and Vim-mode footers retain their
specialized rendering. Session revisions update workspace status without
replacing menu guidance. The mouse fallback warning no longer says DEMO in
ordinary sessions. This changes presentation only, not input bindings, stored
preferences, session ownership or target operations.

Local evidence:

- The expanded PTY regression fails against the previous ordinary executable:
  Config still shows `Choose native launch/attach` instead of configuration
  guidance (expected nonzero exit; `build/footer-evidence/regression-before-fix.log`).
- The first focused run stopped because the new vt100 case expected launcher
  guidance while the actual mouse-unavailable warning took precedence. This
  exposed its inaccurate DEMO label, now corrected. The NO_COLOR context case
  uses xterm capabilities; existing vt100 coverage remains intact. Failure log:
  `build/footer-evidence/focused.log`.
- Final focused command:
  `TERM=xterm-256color make BUILD_DIR=build/footer-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`.
  PASS (exit 0), `build/footer-evidence/focused-final.log`. Covers launcher,
  Config, Themes/preview/save, Keybinds/capture/cancel, Profiles/options/entries/
  text, all session forms/review and OpenOCD script browsing/filtering. Checks
  actual footer rows, clearing stale notices, visible current errors/save results,
  DEMO, NO_COLOR and 48x18 rendering.
- Full fresh baseline command:
  `TERM=xterm-256color make BUILD_DIR=build/footer-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  PASS (exit 0); full log `build/footer-evidence/test-ci.log`. This includes
  actual native GDB, Console/keybind/Vim input and terminal restoration, real
  tmux, localhost remote and offline OpenOCD checks. No hardware was exercised.
  Exact source/test/build/workflow input manifest:
  `build/footer-evidence/test-inputs.sha256`, SHA-256
  `b01ca65cecfc0c001335e7a7f8182864409e54fa603800a80a6ebcc641606ba6`.

Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1 (20260810), GDB 18.1,
tmux 3.8. These are local host results, not hosted Ubuntu results.
No physical hardware, sanitizer/compiler matrix or new static-analysis run is
claimed. Manual menu/terminal review remains with the maintainer.

The ordinary review executable was rebuilt with `make all`
(`build/footer-evidence/review-build.log`). The test input manifest still matches
the final source; `git diff --check` passed. A read-only host process audit found
no surviving frontend, test, GDB, gdbserver, OpenOCD or tmux processes
(`build/footer-evidence/process-audit.log`). The final tracked tree and patch
are retained in `build/footer-evidence/tracked-tree.sha256` and `final-tree.patch`.

## Footer layout, scrolling and centered screens — 2026-10-25

Status: automated-verified; awaiting user acceptance.
This extends the footer-context fix following the maintainer's screenshots and manual
review. The previous context-only results above remain historical evidence for
that earlier tree, not a substitute for this expanded layout check.

Global footers now share one renderer: status left, help right on one row when
both fit, otherwise on separate reserved rows. Status/hint and Vim Normal/Insert
text use workspace-background semantic roles instead of panel/surface backing.
The render test checks that background equality for all 37 palettes; existing
color fallbacks and monochrome mode indicators remain covered.

Keybinds has an overflow-only track/thumb alongside the table viewport, with
track paging, thumb dragging, capture isolation and resize cancellation. The
card reserves separation above the footer where space permits. Setup, profile,
source, inspector-action, input and script/review screens use bounded centered
cards. Session forms size to their fields/actions instead of terminal height;
short forms retain scrolling. Reset and disconnect dialogs wrap their text and
keep centered controls. Source-catalog paging uses the actual rendered row count.
No debugger command, target-access policy, ownership or persistence format changes.

Local checks and retained logs:

- Strict fortified focused builds initially caught local shadowed/redefined
  width variables during coordinate conversion. Those compile failures are
  preserved in `build/footer-layout-evidence/focused.log`; they were corrected
  rather than bypassing `-Werror`.
- `TERM=xterm-256color make BUILD_DIR=build/footer-layout-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes test-keybinds`:
  PASS (exit 0), log `build/footer-layout-evidence/focused-frozen.log`. Added checks cover
  right alignment, compact form geometry, short-menu scrollbar track/drag/end
  reachability, disappearance without overflow and palette background equality.
- `TERM=xterm-256color build/footer-layout-focused/test-native-tui "$PWD/build/footer-layout-focused/the-bugger" "$PWD/build/footer-layout-focused/debug-fixture"`:
  PASS (exit 0), `build/footer-layout-evidence/native-focused.log`. Includes
  real GDB, centered close controls, inline Console, field editing, errors,
  Save Log, launched/attached ownership and signal/terminal cleanup.
- The first fresh complete baseline used
  `TERM=xterm-256color make BUILD_DIR=build/footer-layout-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  It failed at the existing Watches UI assertion that looked for `17` on fixed
  terminal row 7 (`build/footer-layout-evidence/test-ci.log`). The centered
  dialog places that same selected snapshot on row 22. The harness now locates
  the selected variable summary and checks the exact adjacent value, preserving
  both natural `17` and hexadecimal `0x11` assertions. A focused rerun passed
  and recorded both values at row 22 (`variables-focused.log`). The initial
  input manifest is preserved as `test-inputs-first.sha256` (SHA-256
  `55c36194b83c5d9280f83568c70fa87422e1847fc3de2494cc5f808873a51a82`).
- Final fresh complete baseline:
  `TERM=xterm-256color make BUILD_DIR=build/footer-layout-ci-final-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  PASS (exit 0), log `build/footer-layout-evidence/test-ci-final.log`. Includes
  all default/native suites, source/catalog navigation, real tmux, localhost
  remote and offline OpenOCD checks; no physical hardware was exercised.
  Exact source/test/build/workflow manifest:
  `build/footer-layout-evidence/test-inputs-before-interface.sha256`, SHA-256
  `cd17efb7a050cd0f694e3814a7b80628a814cd97e8a5dbde8ff869a0baa0a3b0`.
- Static analysis initially flagged adjacent line-count/style parameters in the
  paragraph helper (`analysis.log`). Its text argument now separates those
  parameters; matching callers were updated without changing rendering behavior.
  No suppression was added.   `make BUILD_DIR=build/footer-layout-analysis analyze` PASS (exit 0),
  clang-tidy 23.1.3 (`analysis-final.log`).
- After that interface cleanup, the complete fortified `test-ci` command above
  was repeated with unchanged flags in the task build directory; Make rebuilt
  the changed application source. PASS (exit 0), full log
  `build/footer-layout-evidence/test-ci-verified.log`. The
  final source/test/build/workflow input manifest is `test-inputs.sha256`, SHA-256
  `4de214725a79e24f30dcd0a79067679f098033ab0fd43bc3cc84fdbf4769e026`.

Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1 (20260810), GDB 18.1,
tmux 3.8. Local checks do not establish hosted Ubuntu success. No physical
hardware or sanitizer/compiler matrix is claimed.
The ordinary executable is rebuilt through `make all` for manual review;
log `build/footer-layout-evidence/review-build.log`.

Final input-manifest verification and `git diff --check` passed. The ordinary
review executable was rebuilt again after the helper-interface cleanup
(`build/footer-layout-evidence/review-build-final.log`). Final tree/patch
identities are retained in `tracked-tree.sha256` and `final-tree.patch` under the
same evidence directory. Hosted Ubuntu and physical visual acceptance remain
separate from these automated local host results.

The final read-only cleanup audit found no surviving frontend, test, GDB,
gdbserver, OpenOCD or tmux processes (`process-audit-final.log`).

## Footer/button visual follow-up — 2026-10-25

Maintainer feedback identified extra strokes around scrolled Keybinds cells, an empty
row below a combined footer, and uneven/clipped action labels. The selected cell
border no longer applies underline to box-drawing glyphs; bold/color emphasis
and border-only capture remain. The terminal test reader now tracks SGR underline
through erase, scrolling and character insertion/deletion. New assertions inspect
cell borders after wheel and scrollbar dragging. Shared action-label rendering
centers padding, full-row choices stay left aligned, Memory Options fits, and
session profile actions have spacing and separate narrow-screen rows. Wide
footers now occupy the last row; narrow footers retain the last two rows.

Local checks and evidence are retained in `build/button-scroll-evidence/`:

- Development focused check:
  `TERM=xterm-256color make BUILD_DIR=build/button-scroll-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes test-keybinds`:
  PASS, exit 0 (`focused.log`). Final geometry assertions and button adjustments
  were subsequently included in the complete baseline below.
- Authorized static analysis:
  `make BUILD_DIR=build/footer-layout-analysis analyze`: PASS, exit 0
  (`analysis.log`), with no new suppression.
- Complete fresh fortified baseline:
  `TERM=xterm-256color make BUILD_DIR=build/button-scroll-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  PASS, exit 0 (`test-ci.log`). Includes native editing/Console/context selection,
  terminal restoration, live Keybinds and isolated tmux runs, RGB rendering,
  localhost remote sessions and offline/real OpenOCD checks without hardware.
- `make all`: PASS, exit 0 (`review-build.log`); `build/the-bugger` is the ordinary
  executable for maintainer visual review.

Exact source/test/build/workflow inputs: `test-inputs.sha256`, SHA-256
`e620875c83bab8e0f1444796f036f0ce793111491c8c9db981fd248081feea5c`.
Environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8,
clang-tidy 23.1.3 (`environment.log`). These are local host checks; hosted Ubuntu
and maintainer visual acceptance remain separate. No hardware, sanitizer or compiler
matrix is claimed. Status: awaiting maintainer visual acceptance after final checks.

Final input verification and `git diff --check` passed. The read-only process
audit found no surviving processes associated with this task baseline
(`process-audit.log`). Final tracked-tree hashes and patch are retained as
`tracked-tree.sha256` and `final-tree.patch` in the same evidence directory.

## Complete session-form notes and spacing — 2026-10-25

Maintainer review found the primary form actions adjacent to the explanatory note,
plus clipped Embedded/GDB-server instructions. All three setup forms now measure
and wrap the entire note before placing actions. At ordinary terminal heights,
one empty row separates the note from Review/Back and one separates the primary
row from profile actions. Field viewports shrink as needed at compact heights;
notes and actions remain visible. Review warnings use the same wrapping path.

Evidence under `build/form-spacing-evidence/`:

- `TERM=xterm-256color make BUILD_DIR=build/form-spacing-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`:
  initial development PASS (`focused.log`). A new whole-phrase lookup then failed
  in the complete baseline (`test-ci.log`) and diagnostic focused run
  (`focused-notes.log`): the native note correctly wrapped `literal.` onto its
  next row. The new test had assumed `Paths are literal.` remained contiguous.
  The screen/raw terminal capture establishes that harness defect. The assertion
  now locates the final rendered word, retaining exact row-spacing checks for
  all three session types; no application assertion or safety check was removed.
- Final focused command above: PASS, exit 0 (`focused-final.log`).
- A supplementary focused terminal check normalizes all rendered rows and verifies
  each complete note plus Review/Save profile/Profile/Delete at 48×18: PASS,
  exit 0 (`minimum-form.log`, source `check-form-minimum.c`, compiled with C17,
  `-O2 -g -D_FORTIFY_SOURCE=3 -Wall -Wextra -Wpedantic -Werror` against the
  focused terminal-reader object; exact commands in `minimum-form-command.txt`).
  No debugger connection is opened.
- Authorized `make BUILD_DIR=build/footer-layout-analysis analyze`:
  PASS, exit 0 (`analysis.log`).
- Fresh final complete baseline:
  `TERM=xterm-256color make BUILD_DIR=build/form-spacing-ci-final-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  PASS, exit 0 (`test-ci-final.log`), including native, tmux, remote and OpenOCD
  suites. Earlier failed run used
  `BUILD_DIR=build/form-spacing-ci-20261025`; its log/input manifest are retained.
- `make all`: PASS, exit 0 (`review-build.log`); ordinary review executable
  `build/the-bugger` rebuilt.

Final source/test/build/workflow input manifest `test-inputs.sha256` has SHA-256
`ffe6d0576467398f135bab030a847f3bff86ad69434bfb409d1ecb22726b8523`;
the earlier new-test assertion failure is identified by `test-inputs-first.sha256`
(`868a84e70bbacf888958290ae5526f15cdab9636f697dd3fafabb6e7e80b7996`).
The local host remains Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1,
tmux 3.8 and clang-tidy 23.1.3. Local execution does not establish hosted Ubuntu
or physical-target results. Maintainer visual acceptance remains pending.

Final input verification, `git diff --check` and task process cleanup passed
(`input-verification.log`, `process-audit.log`). Final tracked-tree hashes and
patch are retained in `tracked-tree.sha256` and `final-tree.patch`.

## v0.1.3 Task 1.1 — rendering and failed code requests

Status: **accepted** through the maintainer's subsequent manual-check report and
v0.1.3 release-preparation instruction. The original implementation authorization
allowed local commits and continuation with review deferred; it did not itself
establish physical acceptance, hosted-CI evidence or publication. Work is on the local `feature/v0.1.3` branch.

The shared text renderer previously passed a byte count directly to ncurses.
An authored curses-cell regression demonstrated that tab/control expansion
escaped the assigned row/cell rectangle. The fix retains an ASCII fast path,
measures printable multibyte characters by cells, escapes control/invalid bytes
and does not emit a wide glyph that cannot fit. Console/source byte escaping
remains unchanged; no ANSI interpreter or new Unicode Console feature was added.

A separate authored MI regression reproduced a navigation trap: a failed
Disassembly read cleared the old listing, and paging then rejected the empty
view. Retain the previous instructions and restore their browsing origin while
showing the failure. Actual native GDB rejection at address zero verifies retained
listing/stop PC and recovery through Return to stopped context. This does not
implement Task 1.3's broader browsing or Return to Stop semantics.

Evidence directory: `build/rendering-stability-evidence/`. Base revision:
`726cd7128340b99615598e7ee4b0b3abeb5bb383`; exact source/test/workflow/build inputs
are recorded in `test-inputs.sha256` and `test-inputs-final.sha256` for the initial
and final test trees respectively. Environment is Linux 7.2.11-arch1-1 x86-64,
glibc 2.44, GCC 16.2.1, GDB 18.1 and tmux 3.8; complete versions are in
`environment.log`.

| Check | Result and evidence |
|---|---|
| Original renderer regression | FAIL as expected, `render-before.log`; ncurses writes outside the assigned cells |
| Original failed-page regression | FAIL as expected, `code-before.log`; retained instruction count/origin lost |
| Focused renderer | PASS, `render-wide.log`; controls, accented/combining/double-width text, invalid UTF-8 and bottom-right protection, plus existing palette/style assertions |
| Focused authored-MI code model | PASS, `code-after.log`; failed adjacent read retains usable paging |
| Actual GDB code suite | PASS, `native-code.log`; unreadable address preserves listing/stop and recovery, plus existing source/mixed/optimized/stripped/C++/duplicate-file assertions |
| Initial fresh fortified baseline | PASS, `test-ci.log`, exit 0; prior stress-harness test tree |
| Final fresh fortified baseline | PASS, `test-ci-final.log`, exit 0; final harness tree |
| Final 300-second native stress | PASS, 914 rounds, `stress-final-native.log`; flood/wheel/step/resize/fixed controls and terminal restoration |
| Final 300-second localhost remote stress | PASS, 360 rounds, `stress-final-remote.log`; update/tab/resize, external ownership and subsequent server-loss recovery |
| Final 300-second isolated tmux stress | PASS, 911 rounds, `stress-final-tmux.log`; flood/wheel/step/resize, fixed controls and terminal restoration through an isolated real tmux server |
| Static analysis | PASS, `make BUILD_DIR=build/rendering-stability-analysis analyze`, clang-tidy 23.1.3, `analysis.log`, exit 0 |
| CI analysis-job test compilation | PASS, all 65 unit/integration/support C sources with fortification, `test-compilation.log`, exit 0 |
| Documentation consistency | PASS: 77 local file/heading links in the four modified general/technical/testing documents |
| Maintainer STM32/direct-terminal/tmux visual acceptance | NOT RUN; the original reported STM32 corruption has not been reproduced or attributed to these fixes |

The final baseline command was `TERM=xterm-256color make
BUILD_DIR=build/rendering-stability-ci-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
The initial passing command used `BUILD_DIR=build/rendering-stability-ci`;
both directories were previously unused. The opt-in stress commands are documented
in [testing](testing.md#rendering-stability-stress); final exact argv, environment,
elapsed durations and exit codes are retained in `stress-results.json`.
The final input manifest SHA-256 is
`feba3034d519cd37ff6d8ff9891a7cf61dee8c44234882bcdff9328e70dd70dc`.

Preserved harness failures: `stress-remote-smoke.log` expected a tab in a hidden
compact pane; `stress-native.log` expected the full Registers title in compact
rendering. Their captured screens show the documented pane selectors instead.
Corrections select the intended pane and assert the appropriate compact or tiled
labels; application assertions were not removed. The corrected focused harness
checks pass (`stress-remote-smoke-retry.log`, `stress-native-compact-smoke.log`).
An initial new cell-test assertion also incorrectly expected OK instead of the
five-character return from `mvinnstr`; correcting that return-value expectation
did not change its cell-boundary assertions.

Maintainer review remains:

1. Use the tested binary and the native debug fixture with `--render-stress` as
   its arguments. Continue, scroll the log, pause/step and resize between compact
   and tiled sizes. Pane titles, command/Save Log controls and neighboring panes
   must remain intact; target control bytes remain escaped.
2. While stopped on the native fixture, navigate Disassembly to `0x0`. Expect an
   access error with the prior listing retained, and usable subsequent navigation
   and Return to stopped context. Execution must remain unchanged by browsing.
3. After authorizing the exact physical operations, revisit the maintainer's STM32
   blinky/output scenario in Alacritty directly and through tmux. Record the exact
   output producer, firmware and actions; no new MMIO read commands are implied
   by this checklist. Report any surviving corruption before acceptance.

The host test VT reader covers bounded ASCII labels/geometry and selected UTF-8
box drawing, not a complete terminal emulator or visual/hardware proof. New
Task 1.3 MMIO protocol/width capabilities remain unimplemented and unverified.

## Profiles action-row alignment — 2026-10-25

Maintainer review found New remote touching New OpenOCD, with creation and reload
controls on different rows. Config → Profiles now places New native, New OpenOCD,
New remote and Reload file together on the bottom row, with padded labels and
separate hit rectangles. Back remains aligned right. Below 78 columns, the four
left actions wrap into two rows; the card reserves the additional action row
and pages profile entries within the remaining space.

Local evidence is retained in `build/profile-actions-evidence/`:

- `TERM=xterm-256color make BUILD_DIR=build/profile-actions-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`:
  PASS, exit 0 (`focused.log`). New checks inspect the common bottom-row geometry,
  label gaps, 48×18 fallback and Reload file activation, including monochrome.
- Authorized `make BUILD_DIR=build/footer-layout-analysis analyze`:
  PASS, exit 0 (`analysis.log`).
- `TERM=xterm-256color make BUILD_DIR=build/profile-actions-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  started before subsequent first-selector/script-browse spacing changes. Its
  intermediate-tree log is retained as `test-ci.log` (PASS, exit 0); the final
  combined-tree baseline is recorded in the follow-up below.
- `make all`: PASS, exit 0 (`review-build.log`); review executable
  `build/the-bugger` rebuilt.

The source/test/build/workflow input manifest is `test-inputs.sha256`, SHA-256
`1eb97e15f580de5cb875bf1f5a0799ef31ced5be07ef108d8be2ea4ed5e008bd`.
Host: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8,
clang-tidy 23.1.3. These are local results; hosted Ubuntu and maintainer visual
acceptance remain separate. No physical-target validation is claimed.

## Setup selector and script-browse spacing — 2026-10-25

Maintainer feedback additionally requested minimal separation after Mode/OpenOCD setup
and a centered Browse boards row. At ordinary heights Native/Embedded forms add
one blank row after the initial selector. Embedded script-browse controls now
have equal one-row gaps above and below, including adapter/target mode. Compact
rendering collapses those gaps. Visible-field indexing, controls and carets use
the rendered field rows, preserving scrolling and editing.

Evidence under `build/form-field-gaps-evidence/`:

- Initial focused runs failed a new label lookup (`focused.log`,
  `focused-final.log`). `lookup-diagnostic.log` establishes that it selected
  `Board script` from the first-row selector value at (66,15), beside the
  `OpenOCD setup` label at (40,15). The test now finds the next field in the
  label column and still requires its exact two-row separation. No application
  assertion was removed.
- `TERM=xterm-256color make BUILD_DIR=build/form-field-gaps-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`:
  PASS, exit 0 (`focused-verified.log`). Covers selector separation,
  symmetric script-browse spacing, full form notes, Profiles bottom actions,
  compact rendering and monochrome.
- Authorized `make BUILD_DIR=build/footer-layout-analysis analyze`:
  final-tree PASS, exit 0 (`analysis-final.log`). The earlier analysis log
  is retained because the viewport offset expression was simplified afterward.
- The earlier focused minimum-size runner was rerun against the final fortified
  application: `TERM=xterm-256color build/form-spacing-focused/check-form-minimum "$PWD/build/form-field-gaps-focused/the-bugger"`:
  PASS, exit 0 (`minimum-forms.log`), all three complete notes and action controls
  visible at 48×18. Runner source/compilation are retained with the earlier
  form-spacing evidence.
- Final combined-tree complete fortified baseline:
  `TERM=xterm-256color make BUILD_DIR=build/profile-form-final-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  PASS, exit 0 (`test-ci-final.log`), including native, tmux, remote and OpenOCD
  suites.
- `make all`: PASS, exit 0 (`review-build-final.log`), ordinary review executable
  `build/the-bugger` rebuilt.

Exact source/test/build/workflow manifest: `test-inputs.sha256`, SHA-256
`e840f2cda397518a4ce46b349ed501b890bbc27d42d7d32f000e880ce2f99a4a`.
Host remains Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8,
clang-tidy 23.1.3. Local host evidence does not establish hosted Ubuntu or
physical-target success. Maintainer visual acceptance remains pending.

Final manifest verification, `git diff --check` and process cleanup passed
(`input-verification.log`, `process-audit.log`). Final tracked-tree hashes and
patch are retained in `tracked-tree.sha256` and `final-tree.patch`.

## Final Start OpenOCD and Console control gaps — 2026-10-25

Maintainer clarification requested padding above Start OpenOCD, preserving its distance
to Browse boards. The final toggle now has one empty row after OpenOCD binary,
matching the setup selector's separation. Existing script-browse and note gaps
remain unchanged; compact forms collapse all optional gaps.

The maintainer also requested separation between the live Console Command/Send row
and Save Log. Panes at least nine rows high reserve one empty row between those
controls. A shared row reservation positions the command field, log viewport and
horizontal scrollbar together; smaller panes keep their prior compact geometry.

Local evidence:

- `TERM=xterm-256color make BUILD_DIR=build/form-field-gaps-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`:
  PASS, exit 0 before the independent Console adjustment; log
  `build/start-openocd-gap-evidence/focused.log`. Exact new geometry assertions
  require OpenOCD binary → Start OpenOCD → Browse boards → note to retain two-row
  steps. The source/test manifest for that focused state has SHA-256
  `3de54588f163732e94a4f32946e7a554ae499d795097ba6ac49433d51f5abfdc`.
- `TERM=xterm-256color build/form-field-gaps-focused/test-native-tui "$PWD/build/form-field-gaps-focused/the-bugger" "$PWD/build/form-field-gaps-focused/debug-fixture"`:
  PASS, exit 0 (`build/console-final-gap-evidence/native-focused.log`). Checks
  Command/Send alignment, the empty row before Save Log, real GDB Enter/Send,
  draft/caret/resize behavior, log saving, ownership and terminal cleanup.
- Final combined-tree full baseline:
  `TERM=xterm-256color make BUILD_DIR=build/final-console-spacing-ci-20261025 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  PASS, exit 0 (`build/console-final-gap-evidence/test-ci.log`), including native,
  tmux, viewport/scrollbar, remote and OpenOCD coverage.
- Authorized `make BUILD_DIR=build/footer-layout-analysis analyze`:
  final combined-tree PASS, exit 0 (`build/console-final-gap-evidence/analysis.log`).
- `make all`: PASS, exit 0 (`build/console-final-gap-evidence/review-build.log`),
  `build/the-bugger` rebuilt for maintainer review.

Final source/test/build/workflow manifest:
`build/console-final-gap-evidence/test-inputs.sha256`, SHA-256
`428a20ef17873f98f093b81ea7c60105375b597221a64492d2e3ced3b03441bc`.
Environment remains Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1,
tmux 3.8 and clang-tidy 23.1.3. Local host results do not establish hosted Ubuntu
or physical-target validation. Maintainer visual acceptance remains pending.

Final input verification, `git diff --check` and task process cleanup passed
(`input-verification.log`, `process-audit.log`). Final tracked-tree hashes and
patch are retained in `tracked-tree.sha256` and `final-tree.patch`.

## v0.1.3 Task 1.2 — lower dock and independent overlays

State: **accepted** through the maintainer's subsequent manual-check report and
v0.1.3 release-preparation instruction. Initial local commit/continuation
permission alone did not establish acceptance or publication.

The three lower root groups start minimized directly above the footer. Titles
and `^` restore them, `_` minimizes them (the maintainer's later correction to the
original `v` indicator), and separate top grips resize their
session-only heights. Primary rectangles and split trees remain intact. Compact
or oversized lower split groups span the workspace; most recent focus controls
stacking. Pointer/divider hit tests and keyboard navigation use exposed geometry.
Fully covered inspectors do not become visible to value-request scheduling.
Source fullscreen temporarily hides the dock and restores retained state.

Evidence: `build/lower-overlays-evidence/`; parent implementation is Task 1.1's
recorded `3defec4`. `environment.json`, `test-inputs.sha256` and the retained diff
identify the host/input tree. Source changes use the existing C17/curses layout
interfaces, without a new dependency or persistent preference schema.

Executed focused checks:

- Layout model and workspace terminal tests: PASS, independent height changes,
  retained primary geometry/splits, compact stacking, clicks on exposed overlays,
  dock restoration, new-session reset, resizing/scrollbars and monochrome keys.
- Spatial navigation: PASS, Ctrl+arrows/Vim aliases, nested panes, viewport
  retention, fullscreen and compact isolation; `navigation-next.log`.
- Direct and isolated real-tmux Console: PASS, literal entry, Enter/Backspace,
  pane-local drafts, Save Log, resize and terminal restoration;
  `console-focused.log` and `console-tmux.log`.
- Code TUI: PASS, PC preservation, horizontal/vertical scrolling, instruction
  margins, mixed navigation and source lookup; `code-tui-final.log`.
- Static analysis before the final compact-focus correction: PASS,
  `make BUILD_DIR=build/lower-overlays-analysis-final analyze`,
  `analysis-final.log`, exit 0. Final-tree analysis is recorded below. Suppressed system/NOLINT diagnostics are not
  project findings. The first run detected a negative divider-index path;
  retained `analysis.log` records it, and the final code rejects invalid IDs.
- Two bounded 30-second native-output stress phases: PASS, 91 rounds each,
  direct and isolated real tmux; `stress-native.log` and `stress-tmux.log`.
  Each exercises flooding, wheel, stepping, compact/tiled resizing and cleanup.

Final source-tree checks: PASS static analysis with
`make BUILD_DIR=build/lower-overlays-analysis-complete analyze`,
`analysis-complete.log`, exit 0; PASS fortified object compilation of all 65 test
C sources, `test-compilation-complete.log`, exit 0. Two final-tree 30-second
native-output stress runs also passed, 91 rounds each directly and through
isolated tmux; exact argv/environment/results are in `stress-complete.json`.
Full fresh fortified host baseline: PASS, exit 0, exact command:

```sh
TERM=xterm-256color make BUILD_DIR=build/lower-overlays-ci-complete CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

Complete log: `test-ci-complete.log`; exit record: `test-ci-complete.exit`.
Tested-input manifest SHA-256:
`b8840973052dd3e271c105b6683a249228662c82cb1970c8f017f04fe616cb1a`.
The OpenOCD TUI setup was corrected before this fresh build compiled that source;
all other manifest inputs were unchanged. The earlier complete-tree attempt's
hidden-Console completion failure remains in `test-ci-verified.log`. The final
baseline includes actual native GDB, isolated tmux, localhost gdbserver, simulated
MI/OpenOCD cases and the installed OpenOCD's hardware-free startup checks.
This is local Arch Linux success, not hosted Ubuntu CI success.

All 118 local links in the edited documents passed consistency checks. A wider
scan found an already-broken `tests/README.md` anchor to the former Profiles/action
keys heading; it is recorded for Task 1.3's documentation audit, outside this gate.

Preserved development failures include sandbox ptrace EPERM (independently
reproduced by real GDB), old tests assuming visible lower controls, and the
Console draft assertion searching an entire row shared by two fields. Test
setup now explicitly restores groups, excludes persistent dock duplicates when
locating bodies, and inspects the intended field. Value/access assertions remain.
The final compact-focus test first reproduced minimizing Memory incorrectly
selecting Source when Disassembly was underneath. Minimize now preserves the
actual compact underlay; `compact-underlay-before.log` retains the failure.
The workspace mouse driver now waits for a complete refresh between press/release
instead of returning on the first output fragment. Source scrolling uses a short
terminal so the 22-line fixture still overflows the enlarged primary viewport.

Physical STM32 and direct-Alacritty human UX checks were not performed. Native,
local gdbserver, simulated MI/OpenOCD fixtures and isolated tmux do not establish
hardware behavior or hosted Ubuntu success. Task 1.3 MMIO remains unimplemented.
Manual review procedure: [lower overlays](testing.md#lower-dock-and-independent-column-splits).

## v0.1.3 Task 1.3 — documentation consolidation

The [browsing requirements](requirements.md#approved-v013-browsing-work)
were consolidated before implementation. Browsing and physical/monitor validation
were still pending at this checkpoint.

The audit covered tracked Markdown references and `THIRD_PARTY_NOTICES`. Rewrote
the remaining IAR/C-SPY product-definition comparison as dense coordinated
terminal inspection; relabeled a misleading prototype link. Retained genuine
technical terminfo references, palette provenance, licenses, historical evidence,
ST linker-source URLs and the expressly approved optional Vim-like feature.
Corrected the tests README's stale always-on-alias wording and broken Profiles
anchor; clarified dock restoration in the first-session guide. No functionality
or existing M/F identity was removed or inferred from another tool.

Checks: PASS, 173 local links across 15 tracked Markdown files; license/notices
byte-for-byte unchanged; `git diff --check`. Evidence:
`build/browsing-documentation-evidence/review.log`. No application matrix was
rerun for these documentation-only edits. Approved browsing behavior is explicitly
labeled in progress; parser tests, prior text probes and local host results do
not establish MMIO protocol reliability, physical widths or maintainer acceptance.

## Task 1.3 OpenOCD transport and width evidence — in progress

Local, authorized physical observations used STM32F446 (device ID 0x421),
ST-LINK V2J48M35/API v2, `openocd -f board/st_nucleo_f4.cfg`, OpenOCD
0.12.0-01004-g9ea7f3d64-dirty and arm-none-eabi-gdb 18.1 on the Arch Linux host.
Only test-owned OpenOCD instances were stopped. No flash, reset, register-write
or resume command was sent. Connecting halted firmware; server configuration
controls disconnect behavior.

- Actual controller/monitor framing passed target, address, width, count and value
  checks; unrelated output; duplicate/malformed frames; expected Tcl error and
  recovery; and a 20 ms frontend timeout followed by the matching late MI result
  after a 200 ms server delay, without another request. Logs:
  `build/mmio-protocol-evidence/controller-probe.log` and
  `openocd-controller-probe.log`. This probe used constants, not peripheral reads.
- Three explicitly authorized GPIOA_ODR reads at 0x40020014, widths 8/16/32 and
  count one, returned bounded frames and successful MI results. The OpenOCD debug
  log records adapter_read_memory sizes 1/2/4 and count one. Logs and exact input:
  `build/mmio-protocol-evidence/width-probe.log`, `width-probe.mi`,
  `width-probe.sha256` and `openocd-width-probe.log`. RM0390 7.4/7.4.6 was
  reviewed for permitted widths and documented read behavior.
- Tracked MI captures preserve actual transport/width observations for parser
  regression replay. Neither replay nor adapter logging proves exactly-once
  physical access. External-driver retries depend on path and failure conditions;
  older ST-LINK firmware may substitute byte accesses for unsupported 16-bit
  operations. No general probe/firmware compatibility claim follows.

The frontend guarantees no automatic frontend retry, including after timeout or
uncertain outcome. User-confirmed setup metadata is not automatic verification
or proof that a register is safe. Product MMIO integration, full Task 1.3
acceptance, maintainer visual/hardware review and release approval remain outstanding.

### Browsing foundation host checkpoint

The local Arch Linux host baseline passed on the frozen input tree preserved
in `build/browsing-evidence/verified-tree.tar.gz` and
`verified-inputs.sha256` (parent revision 0242eac):

```sh
TERM=xterm-256color make BUILD_DIR=build/browsing-verified-ci CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make BUILD_DIR=build/browsing-verified-analysis analyze
```

Both exited 0; full logs are `verified-test-ci.log` and
`verified-analysis.log` under `build/browsing-evidence/`. This includes direct
and isolated-tmux input/terminal restoration, native source/disassembly, Memory,
watchpoints, localhost GDB server and offline OpenOCD checks. All 68 C test
sources compiled with fortification (`verified-all-test-compilation.log`).
Focused source-model tests also passed AddressSanitizer/UBSan with leak detection
(`source-asan-test.log`). File-link consistency checks found no missing files
across 164 local documentation links. The normal executable was rebuilt.

Earlier failures remain recorded: stale test expectations for explicit following
and historical cached listings; the initially clipped gap label; signed-bitwise
analyzer diagnostics; and the earlier analyzer run during concurrent header
edits. Tests now preserve actual instruction-step/margin assertions, verify
historical provenance followed by a fresh Return to Stop, and require the gap
label in a narrow pane. The renderer puts that label before the address range
and shares row mapping with horizontal-width calculation.

This is local host evidence, not hosted Ubuntu CI or maintainer visual acceptance.
Task 1.3 remains in progress: production MMIO integration and target-bound setup
confirmation UI/session wiring, mapping trust and remaining reconstruction work
are not delivered by this checkpoint. No release is authorized.

## Task 1.3 production MMIO checkpoint

Implemented connection reservation, explicit-width OpenOCD transport, per-view
consent integration, navigation-only unit rows, user-confirmed setup review and
session lifecycle guards. Every accepted Console command invalidates setup AND
MMIO consent before transmission; definitions survive. Rejected submissions
preserve them. Ordinary execution preserves setup confirmation but expires
range consent. Setup/target/connection changes and closure invalidate both.
Queued reads are cancelled on setup invalidation; already outstanding reads can
have reached hardware. Close waits for them within its existing bounded policy.
Timeouts/uncertain frames never retry; exact late-token reconciliation or a new
connection is required. Full transport diagnostics remain in Console.

Local Arch host checks on frozen source inputs, parent 38b6cfe:

```sh
TERM=xterm-256color make BUILD_DIR=build/mmio-verified-ci CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make BUILD_DIR=build/mmio-verified-analysis analyze
```

Both exited 0. Logs: `build/browsing-evidence/mmio-verified-test-ci.log` and
`mmio-verified-analysis.log`. All 72 C test sources compiled fortified
(`mmio-verified-all-test-compilation.log`). The original frozen tree/manifest
are `mmio-verified-tree.tar.gz` / `mmio-verified-inputs.sha256`; documentation was
finalized afterward without changing source/build/test inputs. The final
snapshot is `mmio-verified-final-tree.tar.gz` / `mmio-verified-final-inputs.sha256`.
Focused Memory tests passed ASan/UBSan with leak detection
(`mmio-verified-memory-asan-build.log`, `mmio-verified-memory-asan-test.log`).
The authored remote TUI flow passed direct and isolated real tmux, including
18x48 paged setup review, unit navigation, missing-frame quarantine/diagnostic
and Console revocation (`mmio-tui-final-test.log`, `mmio-tmux-test.log`). These
are host/authored-peer results, not hosted Ubuntu CI or hardware UX acceptance.

Actual production transport was separately run with:

```sh
openocd -d3 -f board/st_nucleo_f4.cfg
build/mmio-lifecycle-dev/test-mmio-hardware arm-none-eabi-gdb 127.0.0.1:3333 --stm32f446-gpioa-odr
```

PASS on the observed STM32F446, device ID 0x10006421, 512 KiB, ST-LINK V2J48M35
(API v2), OpenOCD 0.12.0-01004-g9ea7f3d64-dirty, arm-none-eabi-gdb 18.1.
Exactly three frontend GPIOA_ODR operations at 0x40020014, count one each,
widths 8/16/32; all framed samples returned zero. The actual OpenOCD log shows
matching adapter sizes 1/2/4, count one. RM0390 7.4/7.4.6 permits these widths;
ODR has no documented read-clear effect. No explicit flash/reset/write/resume
command was issued. Connection itself produced additional core/debug/flash
metadata/PC accesses. This is not a bus trace, an exactly-once claim, or proof
that arbitrary adapters/firmware honor these widths. Only the test-owned server
was started/stopped; no external server was replaced or terminated. Evidence:
`build/mmio-protocol-evidence/production-client.log`, `production-openocd.log`
and `production-probe-run.log`. The opt-in physical test is not executed by CI.

Earlier failures remain preserved: `mmio-integration-analysis.log` reported
three integer conversion diagnostics, now corrected; a first sanitizer link
omitted the code-model dependency (`mmio-memory-asan-build.log`), corrected in
subsequent builds; initial authored close tests had not made context visible and
therefore correctly had no ready snapshot (`mmio-close-debug-test.log`); an
initial navigation test incorrectly tried granting consent while running
(`mmio-unit-navigation-test.log`). Tests retain stopped-context protections and
now exercise their intended conditions. An initial UI probe edited begin beyond
end and correctly received invalid bounds; its corrected sequence enlarges end
first. None of those failed runs is counted as a pass.

This completes a production MMIO checkpoint, not Task 1.3. Mapping trust,
remaining bounded reconstruction requirements and maintainer hardware/visual review
remain. No release or complete interactive hardware acceptance is claimed.

## Task 1.3 ELF trust and bounded reconstruction

State: **accepted**. Maintainer subsequently reported that the manual tests performed
passed and resumed ownership. Exact additional device/setup coverage was not
specified; this does not expand the recorded physical matrix. Current follow-up
changes are to remain uncommitted at the maintainer's request. Maintainer previously
authorized implementation, local commits and continued1.x work with review deferred. This record does not grant release
permission.

The implementation adds metadata-only remote configured-ELF/additive-load-bias
review with full escaped paths and paged allocated-section addresses. It
separates UNVERIFIED, USER-CONFIRMED and native BACKEND-VERIFIED mapping evidence;
no declaration proves live-byte equality or authorizes Memory. Native mappings
match device/inode and executable PT_LOAD offsets. File revision/identity,
configuration and code-epoch guards invalidate stale authority while retaining
historical rows. Confirming another bias supersedes the preceding declaration
for that ELF, including overlapping mappings.

Small session/stop/epoch-qualified boundary records share the actual 4 MiB
history allocation pool. Reconstruction starts from a reliable earlier boundary
within 1024 bytes and consumes at most 128 decoded rows, including trimmed prefix
rows. Exhaustion, errors and stale replies preserve prior instructions and
provenance, including internal function/region/follow-anchor state, without
retry. Closed/reused splits clear their Code history and change request identity.
Trusted-mapping feedback uses ELF:native / ELF:user / ELF:? in the pane footer;
selected-frame/file context remains visible. Manual headers use sampled source
attribution or an address-window label, never an unrelated selected caller.

Local focused results on Arch Linux x86-64, kernel 7.2.11-arch1-1, glibc2.44,
GCC16.2.1, GDB18.1, tmux3.8 and clang-tidy23.1.3:

- PASS authored Code/image model cases: forty forward expansions with actual
  shared-cache eviction, fresh-anchor reconstruction, missing/stale-anchor
  refusal, row-budget exhaustion and complete provenance retention, in-flight
  epoch invalidation, no implicit replacement reads and pane-slot cleanup.
- PASS native GDB ordinary/optimized/stripped/C++ and relocated-source fixtures;
  code/data gaps, explicit raw decoding, long-function browsing and breakpoints.
- PASS Code terminal workflow with the existing selected-frame/header assertions
  retained and new footer/manual-header assertions: browsing-header-final-tui.log.
- PASS Code/image AddressSanitizer+UBSan with leak detection, including the final
  boundary/identity changes: browsing-complete-asan-code.log and
  browsing-complete-asan-images.log. These focused checks do not instrument the
  entire application or establish physical behavior.
- PASS complete fresh fortified baseline and final full analysis, both exit0.
  Commands:
  `TERM=xterm-256color make BUILD_DIR=build/browsing-delivery-ci CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`
  and `make BUILD_DIR=build/browsing-delivery-analysis analyze`.
  Logs: build/browsing-evidence/browsing-delivery-test-ci.log and
  browsing-delivery-analysis.log. Local host success is distinct from hosted
  Ubuntu CI.
- PASS remote ELF review on the rebuilt normal build/the-bugger directly and
  through an actual isolated tmux server, including18x48 paging and Console
  invalidation. Logs: browsing-delivery-tui-direct.log and
  browsing-delivery-tui-tmux.log, exit0; owned tmux server stopped afterward.
- All73 C test sources compiled fortified in build/browsing-complete-analysis;
  the final Code TUI assertions were recompiled in the follow-up log. Source and
  object freshness checks found no missing/stale test objects. The runtime,
  build and test inputs remained identical to the frozen delivery manifest
  throughout the successful final baseline. Documentation was finalized afterward.
  Evidence: browsing-delivery-input-check.log, browsing-delivery-inputs.sha256,
  browsing-delivery-tree.tar.gz and final-tree/manifest artifacts in
  build/browsing-evidence. The environment/tool record is
  browsing-delivery-environment.txt. Normal build/the-bugger is rebuilt.

Initial failures remain visible. image-reconstruction-analysis.log failed two
convertible helper-parameter diagnostics and App padding; signatures/field
placement were corrected without disabling checks. One overlapping analysis read
headers during a source rewrite and produced incomplete-header diagnostics; it
is invalid as final-tree evidence. image-reconstruction-test-ci.log failed the
old empty-notice expectation; its replacement explicitly requires the approved
BACKEND-VERIFIED label while retaining/strengthening unknown/raw distinctions.
image-browsing-final-test-ci.log then exposed a real renderer regression: the
new informational notice hid selected-frame/file context. The renderer was fixed
and existing assertions preserved. image-verified-ci and browsing-complete-ci
were interrupted as superseded, with logs marked; neither is a passing baseline.
An environment-only attempt at tmux validation did not launch tmux and is retained
as image-final-tui-env-only.log; the separately recorded isolated-server runs are
the actual tmux evidence.

Scope limitations: one configured remote ELF and additive bias, no inferred
nonuniform relocation or general F33 multi-image controls. No SVD register
identity, Read Span, writes, polling or unvalidated MMIO backend was introduced.
The previously recorded production physical MMIO transport/width evidence remains
specific to that STM32F446/ST-LINK/OpenOCD setup. This phase adds no new physical
claim. Maintainer reports manual workflow checks passed; release acceptance remains
outstanding, including any required matrix evidence not explicitly reported.
Review procedures are in [ELF trust and reconstruction](testing.md#elf-mapping-trust-and-bounded-reconstruction)
and [MMIO](testing.md#openocd-mmio-protocol-gate-task-13).

## v0.1.3 release preparation

Date: 2026-10-28. The maintainer accepted the implemented Tasks 1.1–1.3 and
reported STM32 manual checks passing, then authorized S3 physical validation,
all-document review, artifact preparation and the finishing local commit.
The release-preparation scope covers Tasks 1.1–1.3. Physical ESP/RISC-V validation is explicitly deferred to
v0.1.4, remains UNVERIFIED and confers no hardware support claim.

Implementation references, preserving their existing history:

- `726cd7128340b99615598e7ee4b0b3abeb5bb383`: contextual menus/footer rendering.
- `3defec4892a4472969938ee6c07bf9d44bfc236b`: contained output/retained listings.
- `00586ed8e59a7df3df738775d25c08f16c1cd500`: independent lower overlays.
- `0242eac30486952cdb34695e25b75f6c28812741`: browsing requirements consolidation.
- `38b6cfe8d4f05349dd6438fd370db2470af8e991`: bounded browsing history.
- `7d7b0e2da8e0ecb52ada089858ecc23b2ecc8ded`: explicit MMIO sampling.
- `3c1cc8b69d74010d4d75864e00201b636fc970a3`: image mappings and bounded reconstruction.

The release-preparation changes also fix a real session-destruction use-after-free:
Memory releases its MMIO controller reservation before the controller is freed,
after verifying that the session/controller is inactive, reaped and drained.
An idle-session teardown regression and actual remote/MMIO-close tests cover this
lifecycle. A fixed-size variable baseline copy now uses `memcpy`, avoiding GCC's
fortified sanitizer `snprintf` restrict diagnostic without disabling warnings.

### Final host verification

Evidence directory: `build/v0.1.3-evidence/` (ignored local artifacts, not files
shipped in the source archive). Host: Arch Linux x86-64, kernel7.2.11,
glibc2.44, GCC16.2.1, GDB18.1, tmux3.8, clang-tidy23.1.3.

- PASS, exit0: `TERM=xterm-256color make BUILD_DIR=build/v0.1.3-ci-final
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`, full fresh baseline including native,
  input, terminal restoration, tmux/color, remote and offline OpenOCD checks.
  Full log: `test-ci-final.log`. This is local host evidence, not hosted Ubuntu CI.
- PASS, exit0: `make BUILD_DIR=build/v0.1.3-analysis-final analyze`, log
  `analysis-final.log`; no project diagnostic failure. System-header and existing
  explicitly annotated suppressions retain the normal configured policy.
- PASS: all73 C test sources compiled fortified, `test-compilation-final.log`.
  The subsequent physical Continue/Pause assertion was separately recompiled in
  `test-compilation-followup.log` and physically executed in normal/sanitizer runs;
  it does not change any code executed by the already-passing host baseline.
- PASS: fresh-peer host remote/MMIO-close suite under ASan/UBSan/leak checking,
  `remote-lifecycle-asan-final.log`.

The frozen runtime/build/test-input manifest is `test-inputs.sha256`; the
physical-harness follow-up and documentation-only MI-fixture README update
are the only manifest differences; no executed host-test or runtime input changed.
`environment.log`,
`implementation-references.log` and `implementation.patch` retain environment,
base revisions and implementation evidence. The final tree and artifact records
are retained separately with the release handoff. Earlier failures are preserved:
`s3-asan-build.log` contains the compiler diagnostic; `s3-board-asan.log` exposed
the real lifetime defect. `remote-lifecycle-asan.log` used a stale Oct24 fake peer
missing the newer MMIO protocol; the fresh-peer rerun passes without weakening
application assertions.

### Physical release matrix

| Target | Evidence and boundary |
|---|---|
| STM32 / ARM | PASS, maintainer-reported manual checks for this release. Prior actual production STM32F446/ST-LINK/OpenOCD MMIO framing/8/16/32-bit evidence remains scoped to the recorded setup above; no new scripted STM32 run is claimed here. |
| ESP32-S3 / Xtensa | PASS, local physical backend, direct PTY and isolated tmux, plus ASan/UBSan/leak backend and tmux runs described below. |
| ESP / RISC-V | UNVERIFIED; explicit maintainer deferral to v0.1.4. |
| QEMU | Not run in this release pass; supplementary, not hardware evidence. |

S3 setup: ESP32-S3(QFN56) revision0.2, dual Xtensa LX7, native USB/JTAG
serial84:FC:E6:64:27:EC, ESP-IDF6.1, Xtensa GDB17.1_20260402 and Espressif
OpenOCDv0.12.0-esp32-20260703 with the authored `openocd/esp32s3.cfg`
hardware-thread configuration. The initial flashed image differed from the
acceptance fixture. Under the maintainer's authorized build/flash/test procedure,
flashed only that identified USB device; standard bootloader/partition/application
hash verification passed. Fresh GDB comparisons of `.flash.text` and
`.flash.rodata` matched (`s3-image-identity-final.log`). No eFuse/security change.
The board now contains the acceptance fixture rather than its preceding firmware.

The fixture ELF SHA-256 is
`dd42dab971b4f5ecad0395b1b3e6e01f0abf6a56ec4e293a0f0ee0fd9a41602f`.
`s3-firmware.sha256` also records the exact application/bootloader/partition
binary identities. Build/flash logs: `s3-flash.log` and the S3 build logs.

Normal backend command (after activating the ESP-IDF environment):

```sh
TB_BOARD_LOG="$PWD/build/v0.1.3-evidence/s3-continue-pause-session.log" \
  timeout 180s build/test-board xtensa-esp32s3-elf-gdb 127.0.0.1:3333 \
  "$PWD/build/v0.1.3-s3/the_bugger_m17.elf" xtensa --reset-halt
```

PASS logs: `s3-board-final.log`, `s3-tui-final.log`, `s3-tmux-final.log`,
`s3-board-asan-final.log`, `s3-tmux-asan-final.log`, and final explicit
Continue/Pause runs `s3-continue-pause.log` / `s3-continue-pause-asan.log`.
The sanitizer build uses `-O1 -g -fsanitize=address,undefined
-fno-omit-frame-pointer`, matching sanitizer linker flags, FORTIFY3,
`ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1`.

Actual checks covered source/disassembly, stopped-PC/register agreement,
independent known SRAM/Flash reads, explicit locals/aggregate inspection,
caller selection, source/instruction stepping and Step Out, hardware code/data
breakpoints, explicit Continue/Pause, reset and both disconnect choices.
Resume advanced the fixture counter; leave-halted retained it. TUI checks
covered actual connection review, checkpoint/step, Memory, Reset cancellation,
resize and terminal cleanup directly and in tmux. A reset into ROM without
source is legitimate unknown context, not fabricated application source.
These runs do not assert every manual profile/unplug scenario or arbitrary S3
MMIO support. The STM32-specific MMIO width adapter remains gated to its validated
setup; no S3 MMIO capability is inferred from successful SRAM reads.

Only test-owned OpenOCD instances were stopped. SIGINT was ignored by the first
plain child, which remained during successful flashing; SIGTERM stopped it.
Fresh owned instances served the final tests and were stopped with SIGTERM.
The board was left halted under the tested disconnect policy, with no debugger
or server intentionally left running.

### Documentation and distribution handoff

All tracked Markdown documentation was reviewed for current behavior, version,
status, links, release boundaries and third-party notices. Current guides now
cover v0.1.3; dated validation snapshots remain historical evidence. The maintainer's
updated workspace screenshot is retained; the obsolete v0.1.0 launcher image
is no longer presented as the current README interface. Theme provenance,
GPLv3 and `THIRD_PARTY_NOTICES` remain intact.

Distribution verification and exact final checksum evidence accompany
`build/v0.1.3-evidence/`; the release assets are:

- `the-bugger-v0.1.3-linux-x86_64.tar.gz`
- `the-bugger-v0.1.3-source.tar.gz`
- `SHA256SUMS`

These are separate uploads, in addition to GitHub's two automatic source
snapshots. The latter do not contain the packaged host executable. Final
publication and hosted PR checks remain maintainer actions. Locally prepared files
are not evidence of a published release. The maintainer's push/PR into `develop`,
then GitHub `develop` → `main` release PR, required checks/review, squash merge
and tag/release on the resulting `main` commit remain the release sequence.

Final artifact checks PASS: `make release` produced the three versioned assets
under `build/dist/v0.1.3/`. The extracted executable passed existing CLI, direct
PTY/terminal-restoration, workspace and real tmux suites outside the checkout
(`artifact-cli.log`, `artifact-tui.log`, `artifact-workspace.log`,
`artifact-tmux.log`). Extracted corresponding source built independently with
FORTIFY3 and reported the matching `the-bugger 0.1.3`
(`artifact-source-build.log`). Architecture x86-64, PIE, non-executable stack,
RELRO/BIND_NOW, resolved runtime libraries, matching GPL/third-party notices,
tracked source completeness and the BUILD-INFO corresponding-source checksum
passed (`artifact-structure.log`). Invalid/missing executable inputs failed
without producing archives (`artifact-rejections.log`). The executable requires
GLIBC symbols through2.38; dependency libraries can impose additional requirements.
No older-distribution compatibility is asserted. Final archives were repackaged
after recording these results; checksum and exact-source checks were repeated.
Archive hashes are in the delivered `SHA256SUMS`, avoiding a self-referential
checksum inside the source archive itself. All15 tracked Markdown files passed
183 local-link /119 heading-anchor checks (`documentation-check.log`).

## v0.1.4 Task 2.1 — RISC-V hardware validation

2026-10-28. Automated verification passed; accepted by subsequent continuation
to Task2.2. This status update adds no new physical test results.
The task adds a core-context OpenOCD fixture configuration and a board assertion
requiring a decoded instruction with opcode bytes at the stopped PC. Frontend
runtime code is unchanged.

### Setup and image identity

| Component | Tested configuration |
|---|---|
| Architecture | RISC-V RV32, HP core |
| Test device | ESP32-C6FH4 revision0.0, 160MHz, 4MiB Flash; USB/JTAG serial40:4C:CA:43:5D:FC |
| Host | Arch Linux x86-64, kernel7.2.11, glibc2.44, GCC16.2.1, tmux3.8, clang-tidy23.1.3 |
| Firmware | Shared ESP-IDF6.1 fixture, RISC-V GCC15.2.0_20251204, -Og -g3, isolated build/v0.1.4-c6 |
| Debugger | riscv32-esp-elf-gdb17.1_20260402 |
| Server | Espressif OpenOCDv0.12.0-esp32-20260703, matching scripts, default24MHz clock, hwthread awareness |

The maintainer flashed the fixture through UART, then connected native USB/JTAG.
USB access/udev rules, packages, runtime libraries and tool/script paths checked
successfully; no system changes were required.

ELF SHA-256: `a9a8f4fe66b51d79b061becef89fa818b0b6059ed7fa5510bcd8c8500538b508`.
`build/v0.1.4-evidence/c6-firmware.sha256` records all programmed image identities.
Full `.flash.text` (81,044 bytes) and `.flash.rodata` (35,560 bytes) dumps matched
the ELF sections byte for byte. The captured transfer used ordinary memory reads,
not `qCRC`: `c6-byte-comparison-final.log`, its remote log and
`c6-byte-identity-final-result.log`.

### Diagnosed backend limitations

- **Checksum crash:** `compare-sections .flash.text` sent
  `qCRC:42000020,13c94` and crashed OpenOCD, both in ROM and after the official
  startup reached `app_main` on a direct USB port. The release's
  [RISC-V checksum helper](https://github.com/espressif/openocd-esp32/blob/v0.12.0-esp32-20260703/src/target/riscv/riscv.c)
  passes null algorithm information to the
  [Espressif runner](https://github.com/espressif/openocd-esp32/blob/v0.12.0-esp32-20260703/src/target/espressif/esp_riscv.c),
  which dereferences it. The core dump confirms the null dereference.
  Standard byte dumps matched both sections without that path. The Bugger does
  not issue `qCRC`. Logs: `c6-crc-remote.log`, `openocd-crash-backtrace.log`,
  `openocd-crash-registers.log`. OpenOCD itself was not patched.
- **ROM symbols:** adding `esp32c6_rev0_rom.elf` (ROM package20241011) changed
  application disassembly to `.word`; application and bootloader symbols alone
  decoded correctly. Controlled log: `c6-symbol-decode-control.log`.
  The Bugger does not automatically load this ROM file.
- **Reset context:** default FreeRTOS awareness lost task contexts on reset,
  failing fresh-stop verification. Changing only to `ESP_RTOS hwthread` passed
  the full backend run. Logs: `c6-board-official.log`, `c6-board-hwthread.log`.
  The final fixture configuration retains this setting and the verification guard.
- **Earlier transport failures:** USB serial flashing failed in `c6-flash.log`
  and `c6-flash-rom.log`; earlier hub-connected JTAG logs contain USB pipe errors.
  The final direct-port runs had no transport errors. Their cause was not
  established; the independently reproduced checksum crash is a separate defect.

### Executed checks

Logs below are in `build/v0.1.4-evidence/`.

| Check | Result | Logs |
|---|---|---|
| Physical backend, normal and ASan/UBSan/leak | PASS | c6-board-final.log, c6-board-asan.log |
| Direct TUI, normal and ASan/UBSan/leak | PASS | c6-tui-final.log, c6-tui-asan.log |
| Isolated tmux TUI, normal and ASan/UBSan/leak | PASS | c6-tmux-final.log, c6-tmux-asan.log |
| Fresh full fortified host test-ci | PASS, exit0 | test-ci-final.log |
| Static analysis | PASS, exit0 | analysis.log |
| Fortified compilation, all73 C test sources | PASS, exit0 | test-compilation.log |

Physical checks covered source/disassembly, PC/SP/registers, explicit SRAM/Flash
and local/aggregate inspection, frame selection, source/instruction stepping,
Step Out, hardware break/watchpoints, Continue/Pause, reset and reconnection.
Resume advanced the counter1→9; leave-halted retained it. The checkpoint decoded
as a 2-byte `addi sp,sp,-16`. TUI checks covered connection review, instruction
step, inline SRAM, Reset cancellation, resizing and terminal cleanup.

Commands and sanitizer flags are in the local logs and
[reproduction procedure](testing.md#risc-v-hardware-validation). Host baseline:
`TERM=xterm-256color make BUILD_DIR=build/v0.1.4-ci-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
Analysis: `make BUILD_DIR=build/v0.1.4-analysis analyze`.
The earlier interrupted host run is retained separately. These are local Arch
results; hosted Ubuntu checks await the PR.

The device was left halted and test-owned OpenOCD stopped. Maintainer visual,
profile-reopen and physical-unplug checks remain unreported. LP-core/RTOS
inspection and C6 MMIO sampling are outside this gate; no fresh physical ARM or
Xtensa run was made. Documentation links/anchors and whitespace were checked
before the authorized finishing commit.

The published v0.1.3 binary/source/checksum uploads were also downloaded and
matched the approved artifacts (`v0.1.3-published-assets.log`).

## F01 — setup-definition storage checkpoint

2026-10-28. **Implemented foundation; F01 incomplete.** The working tree adds
bounded setup definitions, schema-3 profile transactions and read-only recovery
indication. Capture/save controls, compatibility consent, restoration coordination,
breakpoint intent/import/reconciliation and physical restoration acceptance are
not implemented. This checkpoint does not establish F01 acceptance.

The definition codec checks the split forest, setup-local identities, selected
view/source identity and existing capacity limits. Setup transactions preserve
separate connection profiles and snapshots, deep-copy saved duplication and
remove associated records atomically. Malformed setup records retain usable
connections in read-only recovery; ambiguous duplicate associations are rejected.
The full encoded store retains its 1 MiB bound.

### Local checks

Environment: Arch Linux x86-64, kernel 7.2.11, GCC 16.2.1, GDB 18.1 and tmux 3.8.
Full versions and the code-tree snapshot are retained in
`build/f01-evidence/tree-and-environment.log` and `final-tree.log`.

- Focused fortified `build/f01-focused/test-profiles`: PASS, including round trips,
  selected identities, invalid forests, duplication independence, replacement,
  deletion, stale writers, malformed/null/duplicate record recovery and oversized
  encoded saves preserving disk bytes and previous definitions. Definition
  equality ignores allocator progress and unused layout fields.
- `TERM=xterm-256color make BUILD_DIR=build/f01-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-m13-tui`:
  PASS. Existing create/edit/reopen/delete coverage remains. New PTY checks confirm
  usable connection review during recovery, blocked saves, a visible READ ONLY
  indication at 48 columns and successful repair/reload.
- The initial fortified baseline in `build/f01-ci-20261028` failed at the existing
  native-register test: the fixture exited during startup with code 127 inside
  the sandbox. The unchanged focused check passed outside the sandbox. Preserve
  the original assertion and logs: `test-ci.log`, `test-ci.exit` and
  `registers-unsandboxed.log` under `build/f01-evidence/`.
- The unsandboxed baseline in `build/f01-ci-host-20261028` passed on the earlier
  storage tree. Subsequent equality, duplicate-recovery and narrow-header fixes
  required a new full baseline on the final code tree.
- Final fortified baseline outside the sandbox: PASS, exit 0. Command:
  `TERM=xterm-256color make BUILD_DIR=build/f01-ci-final-20261028 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  Full output and exit status: `build/f01-evidence/test-ci-final.log` and
  `test-ci-final.exit`.
  A final POSIX-feature lint annotation produced a byte-identical `setup.o`;
  the rebuild/comparison evidence is retained with the logs.
- `git diff --check`: PASS. All 172 local file links in the 15 tracked Markdown
  files resolve.

These are local host checks, not hosted Ubuntu results. Owner manual review of
[storage recovery](testing.md#f01-setup-definition-storage), hosted CI and physical
F01 checks remain unrun. No board operations or Git mutations were performed.


## F01 — definition capture and Save setup checkpoint

2026-10-28. **Implemented; F01 incomplete.** Live metadata capture now saves
pane/split/tab definitions, Source role/pinned identities, Memory drafts/settings,
Watch roots/formats and frontend-managed code-breakpoint intent. Save review
requires a saved profile, displays active connection differences and confirms
replacement of skipped setups without merging hidden definitions. Connection
profiles remain separate; duplication copies only saved connection/setup records.
Toolbar controls retain the prior row count at narrow widths and long key labels.
Restoration/consent, unresolved-entry recovery and explicit breakpoint
import/reconciliation remain pending. No physical restoration result is claimed.

### Local checks

Environment and exact tested source/test/build hashes:
`build/f01-capture-evidence/environment.log` and `tested-tree.sha256`.
The patch and new source copies are retained beside them.

- Focused capture/profile/source-setting tests: PASS (`focused-model.log`).
  Capture grants no permissions and reads no values; lifecycle identities,
  transient exclusions, skipped replacement and parsed active-field comparison
  are exercised.
- Actual native breakpoint model/TUI tests: PASS (`focused-breakpoints.log`).
  Configured ignore counts and identities survive hits and declining remaining
  counts; temporary run-to is excluded and successful frontend edits update intent.
- Direct-terminal native save workflow: PASS
  (`focused-profiles-native-repaired-fixture.log`). An earlier fixture used a
  nonexistent source directory, which the application correctly rejected; the
  expected difference could not appear. The repaired fixture creates a real
  temporary directory with spaces. The failing assertion/log are retained in
  `focused-profiles-native-final.log`.
- Isolated tmux native save workflow: PASS
  (`focused-setup-tmux-bounded-resize.log`, exit 0). Checks cover association,
  saved duplication, connection preservation, Source selected identity, skipped
  replacement and widths 48/80/123/124/152/160 with long custom shortcut labels.
  Initial tmux failures are retained: the harness now waits for deferred Escape
  navigation and for application resize geometry after tmux's outer resize;
  the toolbar row assertion is unchanged.

- Full fresh fortified baseline outside the sandbox: PASS, exit 0.
  `TERM=xterm-256color make BUILD_DIR=build/f01-capture-ci-20261028 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  Full output/status: `build/f01-capture-evidence/test-ci.log` and `test-ci.exit`.
  This includes existing text-entry/Enter/Backspace, context, terminal cleanup,
  native/tmux, actual localhost remote and offline OpenOCD coverage. Final
  source/test/build hashes match the tested snapshot.
- `git diff --check`: PASS. All 173 local Markdown file links resolve.
These are local host results, not hosted Ubuntu results. Owner manual review,
physical ARM/Xtensa/RV32 restoration and full F01 acceptance remain unrun.


## F01 — local/Source restoration and consent checkpoint

2026-10-28. **Accepted checkpoint; F01 incomplete.** The session
review defaults saved-setup restoration on, shows scope/active connection differences
and renews review for local ELF metadata or relative-path launch-context changes.
Local split/tab/Memory/Watch definitions restore before initialization/source
settings and bounded Source reopening. Missing pins keep identity/order/selection
without prior contents; current resolved paths remain separate from saved identities.
Unresolved entries can be inspected/removed; Source Retry uses the current catalog.
Unsupported saved Watch expressions remain inert and removable.

Active work interlocks execution, Console, reset and debugger context/configuration
changes. Running targets await explicit Pause; cancellation distinguishes requested
from settled completion without rollback. Saved code-breakpoint definitions remain
uninstalled/retained, reserve capacity and survive partial saves. Enabled unresolved
intent requires acknowledgment, with no repeat for the unchanged set. Breakpoint
installation/attribute verification, address approval/provenance, explicit import
and uncertain-mutation reconciliation remain pending. No physical restoration
result or full F01 acceptance is claimed.

### Local checks

- Focused definition/store/source-setting checks: PASS (`focused-model.log`).
  Added ELF metadata absence/malformed-field coverage and local file stamp/relative
  path checks pass in `focused-final-tmux.log`.
- Actual native coordinator checks: PASS (`focused-native-final.log`, exit 0).
  Coverage includes seven panes, tab selection, relocated/missing Source identities,
  no duplicate on explicit reopen, Memory/Watch permission exclusions, unsupported
  saved expressions, retained breakpoint capacity, partial saves/removal,
  execution/Console/context/source-setting interlocks, failure acknowledgment,
  cancellation with an actual in-flight catalog query and running-target deferral.
- Direct native UI: PASS (`focused-native-wrapped.log`). Default restoration review,
  ELF renewal, selected missing Source, partial saves retaining breakpoint/Watch
  definitions, explicit removal and unchanged-failure acknowledgment are exercised.
- Isolated real tmux workflow: PASS (`focused-final-tmux.log`, exit 0), including
  restoration controls and the existing 48/80/123/124/152/160 width assertions with
  long custom shortcuts.
- Existing code-model regression plus duplicate-name/relocated-pin cases: PASS
  (`focused-code-final.log`, exit 0), including refusal to infer a unique match from
  an incomplete catalog. This is an explicitly synthetic MI peer; it establishes
  parsing/identity behavior, not physical GDB/server results.
- The first native coordinator run exposed explicit source-catalog requests waiting
  for hidden/stale selected-frame readiness. The application now dispatches explicit
  metadata-only catalog queries independently of frame readiness. Original failure:
  `focused-native.log`; corrected run: `focused-native-catalog.log`.
- The first UI restoration fixture searched for a phrase split across a hard-wrapped
  line (`focused-tui-restore.log`). Setup text now wraps at word boundaries while
  retaining UTF-8 boundaries; corrected native/tmux runs passed.

- The first fresh fortified baseline in `build/f01-restore-ci-20261028` passed,
  exit 0 (`test-ci.log`, `test-ci.exit`). Final startup-focus and Source matching
  fixes required a new baseline rather than treating that earlier run as final.
- Final fresh fortified baseline outside the sandbox: PASS, exit 0.
  `TERM=xterm-256color make BUILD_DIR=build/f01-restore-ci-final-20261028 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  Full output/status: `build/f01-restore-evidence/test-ci-final.log` and
  `test-ci-final.exit`. The complete default/native/tmux/localhost-remote/offline
  OpenOCD baseline includes existing text-entry/Enter/Backspace, context-selection
  and terminal-restoration assertions. The compact saved-setup review is also
  checked at 48×18 in direct/tmux workflows.
- Final code/test/build hashes match `tested-tree-final.sha256`. Environment is
  recorded in `environment.log`; the patch/new source copies are retained beside
  the full logs. Host: Arch Linux x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8.
- `git diff --check`: PASS; all 173 local Markdown file links resolve.

Raw artifacts are under `build/f01-restore-evidence/`.
These are local host checks, not hosted Ubuntu results. The maintainer accepted
this checkpoint on 2026-10-28. No additional manual execution results were reported;
hosted checks and physical ARM/Xtensa/RV32 restoration remain unrun. Full F01
acceptance remains outstanding.

## F01 — verified breakpoint restoration and review

2026-10-28. **Implemented; automated-verified locally; awaiting user acceptance.**
The remaining F01 implementation restores supported code breakpoints disabled,
applies/verifies condition, explicitly configured ignore count and hardware policy,
and verifies enabled intent only after configuration succeeds. Runtime progress
and GDB IDs remain separate from saved definitions. Installed/retained entries
merge by setup identity without changing order or dirty state; deletion releases
runtime ledger capacity. Partial locations retry without duplicate insertion;
confirmed absence permits a new explicit retry.

Native literal-address reuse requires current procfs executable mapping, reliable
backing-file identity, mapped range and matching ELF load bias. Other addresses
require current-session approval. Optional schema-3 mapping provenance preserves
full 64-bit addresses; legacy records remain readable. No image confirmation,
read permission, live-byte/firmware identity or remote checksum is inferred.

Explicit complete-definition import requires new hardware/count decisions and
changes only the unsaved draft. Unsupported command lists/restrictions are excluded
whole. External managed changes require review or whole-definition exclusion.
Uncertain mutations pause the queue for one metadata-only reconciliation query;
incomplete/ambiguous results preserve the execution interlock and offer explicit
query retry or close. No uncertain mutation is repeated. Cancellation waits for
in-flight settlement and retains applied configuration without rollback.

### Focused host evidence

Artifacts are under `build/f01-break-evidence/`; tests use disposable local
fixtures and isolated tmux servers, with no physical target access.

- Definition/store/capture checks: PASS (`f01-break-model.log`). This includes
  actual encoding bounds and full-width mapping-provenance round trips.
- Synthetic MI restoration guards: PASS (`f01-break-bounds.log`), including
  disabled-first intermediate states, condition/ignore errors, hardware mismatch,
  timeout with complete/incomplete reconciliation, cancellation, existing-ID
  rejection, malformed-baseline bounds, absence/retry and duplicate prevention.
  This peer does not establish real-server or physical behavior.
- Actual native restoration: PASS (`f01-break-address.log`), including pending
  symbolic definitions/counts, partial failure and identity merging, no restored
  Memory/Watch permissions, failure acknowledgment, cancellation and running-target
  deferral. Matching native mapping reuse, changed-bias refusal and explicit
  current-session approval all pass without changing the saved definition.
- Actual GDB overload/file-line checks: PASS (`f01-break-native-original.log`).
  Multiple locations preserve their symbolic definition, original file/line and
  disabled intent verify, and existing hardware/resource/hit/ignore/run-to tests
  remain passing. The final full baseline includes runtime-ledger deletion checks.
- Actual backend-only import through isolated tmux: PASS
  (`f01-break-import-tmux.log`), including mandatory decisions, unsaved import,
  duplicate exclusion, save/removal, unchanged-failure acknowledgment and toolbar
  widths 48/80/123/124/152/160 with long shortcuts. The full baseline also runs the
  direct-terminal workflow and existing text-entry/focus/terminal-restoration tests.
- Native metadata inspection found GDB's command-list extension
  `script={"silent"}` (`native-command-list-metadata.log`). The parser now accepts
  only the command-string tuple extension, preserving ordinary strict tuples and
  bounds. The whole unsupported breakpoint is excluded rather than losing the
  complete listing. Parser/allocation checks and matching synthetic exclusion:
  PASS (`f01-script-model.log`, `f01-script-exclusion.log`).
- Earlier native mapping assertions failed because the fixture had not requested
  frame metadata (`f01-break-native.log`, `f01-break-native2.log`,
  `f01-native-debug.log`). The fixture now requests/waits for that metadata;
  assertions were preserved. Corrected native runs pass.

### Complete host baseline

The first fresh fortified baseline passed, exit 0:
`TERM=xterm-256color make BUILD_DIR=build/f01-break-ci-20261028 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
Full log/status: `test-ci.log`, `test-ci.exit`. Subsequent ownership, bounds and
actual-GDB script syntax corrections required a fresh final baseline; this earlier
success is not substituted for verification of the final tree.

The subsequent baseline in `build/f01-break-ci-final-20261028` predates the
command-list parser correction; its log/status are retained as `test-ci-final.*`.
The final-tree baseline uses
`TERM=xterm-256color make BUILD_DIR=build/f01-break-ci-verified-20261028 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
Result: **PASS, exit 0**, including default/native/direct-terminal/tmux, actual
localhost-remote and offline OpenOCD suites (`test-ci-verified.log`,
`test-ci-verified.exit`). The prior post-ownership baseline also passed, exit 0.
`tested-code-final.sha256` identifies the unchanged source/test/build/workflow snapshot (`tested-code-check.log`);
`environment.log` records Arch Linux x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8 and
the flags. Whitespace checks pass, and all 162 local file links in the reviewed
Markdown documents resolve. These are local Arch Linux x86-64 host checks, not hosted Ubuntu results. No additional
owner manual or physical ARM/Xtensa/RV32 restoration result is claimed. Owner
acceptance and physical reopening/restoration remain outstanding; F02–F05 and release preparation have not begun.


## v0.1.4 release preparation

2026-10-28–29. **Release candidate; final acceptance and publication pending.**
F01 implementation was accepted before this release pass. Implementation revisions:
`52bd788` (definition storage), `250cb59` (capture/save), `095bbc9`
(local/Source restoration), `a460648b1a89917cee44d220d1a57f8103b18cf5`
(verified code-breakpoint restoration/import/reconciliation). RISC-V Task2.1:
`9c35c30`. The preparation changes the version to 0.1.4 and adds two explicit
physical setup runners, their build registration and release-specific records.
No F02–F05 implementation or build-system review is included.

### Physical identity and regression

Logs are retained under `build/v0.1.4-release-evidence/`. Commands for the ESP
runs are in `s3-test-commands.json` and `c6-test-commands.json`; server argv and
serials are in `*-openocd-command.json`. The initial pass used retained firmware;
the subsequently authorized ARM fixture programming is recorded below.
Explicit test actions include halt, continue, stepping, break/watch and reset.

| Architecture / test setup | Firmware identity and tools | Results |
|---|---|---|
| ARM/Cortex-M4 / NUCLEO-F446RE, ST-LINK serial 066CFF495154787867161137 | Existing `learning/stm32/ld_startup/ld_startup.elf`; ARM GDB18.1, system OpenOCD0.12.0-01004-g9ea7f3d64-dirty | PASS existing-image core subset and F01 backend/direct/tmux |
| Xtensa / ESP32-S3 rev0.2, USB/JTAG serial 84:FC:E6:64:27:EC | Retained shared ESP-IDF fixture `build/v0.1.3-s3/the_bugger_m17.elf`; Xtensa GDB17.1_20260402, matching Espressif OpenOCD0.12.0-esp32-20260703 | PASS core backend/direct/tmux and F01 backend/direct/tmux |
| RISC-V RV32 / ESP32-C6FH4 rev0.0, USB/JTAG serial 40:4C:CA:43:5D:FC | Retained shared fixture `build/v0.1.4-c6/the_bugger_m17.elf`; RISC-V GDB17.1_20260402, matching Espressif OpenOCD0.12.0-esp32-20260703, default24MHz | PASS all six checks after direct USB reconnection |

ELF SHA-256 values:

- ARM: `83738fefd0f8c9a67c572d05cceb274c0210ffa47b63a19767969facdb13dbf7`.
- Xtensa: `dd42dab971b4f5ecad0395b1b3e6e01f0abf6a56ec4e293a0f0ee0fd9a41602f`.
- RV32: `a9a8f4fe66b51d79b061becef89fa818b0b6059ed7fa5510bcd8c8500538b508`.

Read-only byte dumps matched ARM's entire 628-byte `.text`, Xtensa's 69,222-byte
`.flash.text` and 38,376-byte `.flash.rodata`, and RV32's 81,044-byte `.flash.text`
and 35,560-byte `.flash.rodata`. See `arm-byte-identity-result.log`,
`s3-byte-identity-after-boot.json` and `c6-byte-identity-after-boot.json`.
These are bounded section comparisons, not proof of every firmware byte or runtime
state. No `qCRC`/`compare-sections` was used; the prior C6 backend limitation remains.

ARM used the retained blink firmware, not a newly flashed M17 fixture. Its current
checks cover source/disassembly, decoded stopped instruction, PC/SP agreement,
source/instruction steps, explicit SRAM, actual hardware local watchpoint, reset,
resume advancement and leave-halted retention. At that point, shared-fixture aggregate, Flash
string, nested caller and Step Out checks had not run on ARM; the follow-up below
closes that gap. Its initial F01 backend/direct/tmux checks also passed. No fresh MMIO sampling,
physical unplug recovery or owner visual result is claimed.

F01 checks on each architecture cover actual saved-profile reopening, split/tab
and Source identity, retained unavailable pins, Memory/Watch definitions without
read permission, configured ignore count, verified Require hardware intent,
invalid-condition failure remaining disabled, unapproved remote address retention,
partial-save/dirty fidelity, explicit retry without duplication, removal, running
restoration deferral and in-flight cancellation. Terminal runs cover failure
acknowledgment, actual hardware breakpoint hit, unchanged failure-set behavior,
save/reopen and widths48/80/123/124/160 in direct terminals and isolated tmux.

Passing physical logs/status (all exit0):

- ARM: `arm-setup-corrected.*`, `arm-setup-tui.*`,
  `arm-setup-tmux-corrected.*`; backend session detail under matching prefixes.
- Xtensa: `s3-core.*`, `s3-setup.*`, `s3-setup-tui.*`, `s3-core-tui.*`,
  `s3-setup-tmux.*`, `s3-core-tmux.*`.
- RV32: `c6-core-direct.*`, `c6-setup-direct.*`, `c6-setup-tui-direct.*`,
  `c6-core-tui-direct.*`, `c6-setup-tmux-direct.*`, `c6-core-tmux-direct.*`.

Earlier failures remain retained:

- ARM source stepping started inside the retained firmware's one-line million-
  iteration loop and timed out. Starting at adjacent line26 permits the same
  assertion to complete; `arm-setup.log` retains the failure.
- ARM tmux resize left the test clicking the prior Review geometry. Waiting for
  actual current geometry fixed synchronization; application assertions remain.
  Failure: `arm-setup-tmux.log`; correction: `arm-setup-tmux-corrected.log`.
- Initial ESP dumps while in reset/startup did not reflect application mappings.
  Explicit reset/halt and a temporary hardware stop at `app_main` produced matching
  sections (`*-identity-after-boot.*`). The initially considered ARM CubeIDE ELF
  did not match; it was rejected without executing it or changing firmware.
- Initial C6 core Step Out timed out with OpenOCD reporting an unexpected reset,
  USB pipe errors and invalid mapping/context. A test-owned server restart at
  2MHz still failed transport. After the owner reconnected directly, identity and
  all six checks passed at the original24MHz, without USB errors in that server
  log. The failed `c6-core.*`, `c6-core-restarted.*`, `c6-openocd*.log` remain;
  the cause beyond the observed transport failure is not established.

Targets were left halted; only test-owned servers were stopped. Ownership-checked
PID/argv cleanup is recorded in `server-cleanup.json`. No external server was killed.
Initial physical results precede the release's static-analysis corrections; final
host checks cover those changes. The follow-up ARM fixture checks below also run
the final code; Xtensa/RV32 were not rerun after those corrections.


### ARM shared-fixture follow-up

After the initial existing-image pass, the maintainer explicitly requested the
remaining fixtures and authorized programming ARM and leaving that fixture installed.
The default M17 image does not configure GPIO. Xtensa/RV32 were not programmed.
Before programming, the complete 512KiB ARM Flash was read into
`arm-original-flash.bin`; its first628 bytes matched the previously verified blink
image. Backup SHA-256:
`42f8dcfa92881eca331c48e8e144170a7fd3b05480ca26e9e861b5c251b696de`.

`arm-fixture-program-command.json` records exact argv and the selected ST-LINK
serial. OpenOCD `program … verify reset exit` passed, exit0
(`arm-fixture-program.log/.exit`). Programmed ELF:
`build/v0.1.4-release-host/m17/stm32f446re/firmware.elf`, SHA-256
`280a2227549f11dd7022c6f0d727501c5bb0c471fb52ac1374dd65872e73f23f`.
Default/LED ELF offline checks and actual offline ARM GDB lookup passed
(`arm-fixture-offline.log`); only the default image was programmed/executed.

All six final-code physical runs passed, exit0: `arm-fixture-core.*`,
`arm-fixture-setup.*`, `arm-fixture-setup-tui.*`, `arm-fixture-core-tui.*`,
`arm-fixture-setup-tmux.*`, `arm-fixture-core-tmux.*`. Exact arguments and
per-test environment are in `arm-fixture-test-commands.json`. The full core run
now covers explicit aggregate/local and independent SRAM/Flash reads, caller
selection, source/instruction step and Step Out, real hardware break/watch,
Continue/Pause, reset and reconnect. Resume advanced the counter8→15; leave-halted
retained15. F01 checks also pass against this image. The target was left halted
with the fixture installed, and only its test-owned server was stopped; cleanup
was appended to `server-cleanup.json`. This closes the initial ARM fixture-specific
coverage gap without claiming new MMIO, unplug, timing or owner visual evidence.

### Final host and distribution checks

Local environment: Arch Linux x86-64, kernel7.2.11, glibc2.44, GCC16.2.1,
GDB18.1, tmux3.8 and clang-tidy23.1.3 (`environment.log`). These are local
results, not hosted Ubuntu PR results.

- Focused profile/store/capture and bounded breakpoint checks: PASS, exit0
  (`focused-final.log/.exit`). The first focused invocation used a nonexistent
  target after its earlier checks passed; retained as `focused-corrections.*`.
- Static analysis: PASS, exit0 (`analysis-final.log/.exit`), using
  `make BUILD_DIR=build/v0.1.4-release-analysis analyze`.
  The initial analysis found37 diagnostics. Corrections make string comparisons
  explicit, use unsigned difference flags, preserve typed JSON ownership, combine
  equivalent reconciliation branches and bound setup text wrapping with forward
  progress. Narrow annotations document intentional API parameter roles and the
  single application object's field grouping. No analysis rule was disabled
  globally. An intermediate edit briefly broke compilation and was corrected;
  `analysis-corrected.*` retains that failure.
- All78 C test sources compile fortified: PASS, exit0 (`test-compilation.*`);
  exact objects/command are in `analysis-commands.json`.
- Final fresh full baseline: **PASS, exit0**:
  `TERM=xterm-256color make BUILD_DIR=build/v0.1.4-release-ci-final CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
  Full log/status/command: `test-ci-final.log`, `test-ci-final.exit`,
  `test-ci-final-command.json`. Default/native/direct/tmux, actual localhost
  remote and offline OpenOCD suites all ran. The earlier baseline also passed,
  but predates the static-analysis corrections and is not substituted for this one.
  `tested-final-tree.sha256` identifies the starting snapshot; `final-code-check.log`
  verifies unchanged final code/test/build/workflow files. Final documentation and
  packaged source are identified by `release-tree.sha256` and artifact manifests.
- Hardened optimized binary: PASS (`release-build.*`), with PIE, stack protector,
  FORTIFY3, non-executable stack and full RELRO/now (`artifact-structure.log`).
  Direct libraries are ncursesw6, libelf1, json-c5 and libc6. The executable uses
  GLIBC symbols through2.38; this is not a universal older-distribution guarantee.
- Extracted binary CLI, PTY, workspace and isolated tmux: PASS (`artifact-cli.*`,
  `artifact-tui.*`, `artifact-workspace.*`, `artifact-tmux-corrected.*`). The first
  tmux test could not write its expected `build/` capture in the external working
  directory; creating that output directory fixed the harness precondition without
  changing its assertions. The original failure remains in `artifact-tmux.*`.
- Source archive builds independently outside the checkout and reports0.1.4:
  PASS (`artifact-source-build.*`). Invalid packaging inputs are rejected before
  creating distribution files (`artifact-rejections.log`). Final archives include
  both new physical tests even before their implementation commit.

### Release requirement assessment

| Scope | Current evidence / boundary |
|---|---|
| FR-01–14,16–30 | Full host suites cover startup/configuration, native launch/attach, literal argv, optional server ownership, execution controls, source/disassembly, registers, memory, lazy variables, frames/threads, breaks/watchpoints, layout/input/themes, logs and profiles. Three-board applicable core/TUI checks add physical results; they do not establish every backend capability on every target. |
| FR-15,31 | Current ARM full shared-fixture pass plus Xtensa/RV32 core/F01 backend/direct/tmux passes; exact images/tools/commands above. Prior RISC-V release deferrals are historical, not used for this candidate. |
| NFR-01,12 | Strict fortified C17 build, all test-source compilation, independent source archive build and traceable snapshots/artifacts. Hosted Ubuntu checks remain pending. |
| NFR-02 | Bounded restoration dispatch/cancellation and responsive terminal tests; no fresh latency/CPU benchmark or numerical performance claim. |
| NFR-03,04 | Complete parser/recovery/lifecycle/error and terminal-restoration baseline; no fresh sanitizer/stress matrix or physical unplug claim. Historical sanitizer evidence remains separate. |
| NFR-05,10,11 | Automated mouse/key/focus, direct/tmux, resize, monochrome/color and textual error-state checks; final visual/usability acceptance remains manual. |
| NFR-06,07 | Pre-dispatch value authorization, literal argv, disabled-first verification, hardware-only failure semantics, target-neutral models and three actual architectures. No restored read permission or firmware identity is inferred. Only separately approved ARM programming occurred. |
| NFR-08 | Retained errors, partial/uncertain breakpoint failures, cancellation and recovery tested; raw failures are preserved. |
| NFR-09 | Existing module boundaries retained; only necessary physical-test registration added. The broader maintenance and owner-exclusive build-system reviews remain future gates. |

Final release acceptance, owner visual review and hosted PR checks remain pending.
No release/tag/asset publication is established by local preparation. The three
upload files are the versioned Linux x86-64 archive, matching source archive and
`SHA256SUMS`; final identities are in `build/dist/v0.1.4/SHA256SUMS`. GitHub's two
automatic source snapshots are separate and contain no packaged host binary.


### v0.1.4 PR35 — hosted analyzer compatibility

2026-10-29. The maintainer reported a hosted Ubuntu24.04 Static analysis failure
with clang-tidy18.1.3 on release-preparation revision `b314360`. Its
`bugprone-sizeof-expression` check rejected the pointer-array element size in
profile deletion's `memmove`. Prior local clang-tidy23.1.3 success did not
establish compatibility with the hosted analyzer. The reported diagnostic is
retained as an excerpt in
`build/v014-ci-sizeof-fix-evidence/reported-ci-diagnostic.txt`.

Deletion now shifts setup pointers through typed assignments, transferring the
same retained JSON references and clearing the final slot. No analyzer rule,
workflow requirement or existing assertion is weakened. The profile regression
now deletes a middle profile with a saved setup and verifies that the following
profile retains its independently saved definition both immediately and after
reload; last-profile removal remains covered.

Focused fortified profile/store checks and all78 test-source compilation pass.
Current correction evidence is under `build/v014-ci-sizeof-fix-evidence/`:
`focused.log/.exit`, `test-compilation.log/.exit`, `compile-command.json` and
`environment.log`. Local analysis passes, exit0 (`make analyze`, `analysis.log/.exit`).
The final fresh complete baseline passes, exit0:
`TERM=xterm-256color make BUILD_DIR=build/v014-ci-sizeof-fix CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`.
Full log, exit status and exact invocation are in `test-ci.log`, `test-ci.exit`
and `command.json`. `tested-tree.sha256` identifies the starting tree; final
code and packaged source identities are checked separately in `final-check.log`
and `release-tree.sha256`. These are local results. The installed analyzer is
23.1.3; version18 is not installed, and the hosted PR rerun remains pending.

The hardened release executable was rebuilt. CLI, PTY, workspace and isolated
tmux checks pass outside the checkout (`binary-*.log/.exit`). Regenerated
v0.1.4 archives retain the same three-file distribution layout; checksums and
source completeness are verified in `artifact-check.log`, and an independent
build of the final source archive is logged in `source-build.log/.exit`.
Use the regenerated `build/dist/v0.1.4/` files for publication. No additional
physical check or firmware operation was made for this local persistence correction.


## v0.1.4 publication

2026-10-29. **Accepted, published and verified.** The maintainer reported
publication of [v0.1.4](https://github.com/gnix0/the-bugger/releases/tag/v0.1.4).
Read-only downloads verified all three uploaded distribution files against the
approved regenerated artifacts. Their byte counts and SHA-256 values match;
the uploaded checksum file also validates both archives.

| Uploaded asset | Bytes | SHA-256 |
|---|---:|---|
| `the-bugger-v0.1.4-linux-x86_64.tar.gz` | 314955 | `e688feb17fb5d3d4342624114b3b116d5a277978f752e993b076037393a27a3c` |
| `the-bugger-v0.1.4-source.tar.gz` | 1145377 | `53ad479a415e233cdab4177fb60f1c0aa824f482a9dbb71fbea6049e9fca8cd0` |
| `SHA256SUMS` | 202 | `c334442664c888f0d6ba1bb765540d8b6c30b04654b7466677a75080d62e748c` |

GitHub's automatic source ZIP/tar links are present separately, for five release
assets in total. Those automatic snapshots are not the uploaded distribution
archives. Evidence is retained in `build/v014-publication-verification/`:
`verification.json`, `corrected-release.json`, `corrected-verification.json`,
`tree-verification.json`, downloaded assets and `hosted-pr-results.json`.

Hosted checks were inspected directly, separately from the earlier local runs:

| PR / purpose | Tests | Static analysis |
|---|---|---|
| [35: feature integration](https://github.com/gnix0/the-bugger/pull/35) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40814357617/job/123251843883) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40814357617/job/123251844109) |
| [36: release merge](https://github.com/gnix0/the-bugger/pull/36) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40816107319/job/123257420852) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40816107319/job/123257421119) |
| [37: branch synchronization](https://github.com/gnix0/the-bugger/pull/37) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40817612590/job/123262281581) | [PASS](https://github.com/gnix0/the-bugger/actions/runs/40817612590/job/123262281926) |

The feature PR head is `f1794611d2216c0527b99f120bcd66bdbfefb36b`; its hosted
analysis success closes the earlier clang-tidy18 compatibility failure.
Release tag `v0.1.4` points to
`2248bd7350f618483f8cb9fff9912e44d81d5298`. The release merge into `main` is
`82d05f837554fbb99eb3504f0af745e6604cf8ee`. The release metadata's target is
`main`, but the existing tag remains on the preceding integration commit.
Both commits have the exact tree
`ac6065c99569c9b73b629d0300901fc9a1668487`; there is no released-file difference.
No published tag or asset was changed by verification.

The maintainer completed the `main` to `develop` synchronization through PR37,
merge commit `56d1cedaae60f53706dbec750b5557da4eb63c3a`. Subsequent local
inspection found a clean working tree on `develop`, synchronized local/tracking
branches and identical `main`/`develop`/`v0.1.4` file trees. Local archive checksums
also passed. Publication, uploaded-asset verification and synchronization are
complete; no tag rewrite is required for content correctness.

This closes the F01/v0.1.4 release gate. It does not add unreported owner visual,
physical-unplug, MMIO, sanitizer or timing results to the earlier evidence.
F02 is the next planned feature, targeting v0.1.5; implementation has not begun.

## Additional theme families — 2026-10-29

Twelve semantic palette adaptations add Gruber Darker, Zenburn, Modus
Operandi/Vivendi (standard, tinted, deuteranopia and tritanopia) and Solarized
dark/light. The catalogue has 49 palettes across eleven families. Macchiato,
existing preference identifiers and schema remain unchanged. Exact upstream
revisions, authors, source files, mapping adjustments and MIT/GPL notices are in
`THIRD_PARTY_NOTICES`; distribution packaging already includes that file and
the full GPLv3 `LICENSE` in both source and binary archives.

Local checks ran on Linux x86-64, Arch kernel 7.2.11-arch1-1, GCC 16.2.1,
GDB 18.1 and tmux 3.8, with TERM=xterm-256color:

- `make BUILD_DIR=build/themes-focused-20261029 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-themes`:
  PASS. All identifiers round-trip through preferences; 49 previews including
  narrow rendering, family wrapping, dependent variant selection and canceled
  preview persistence; RGB contrast and direct/256/8-color/monochrome checks.
  Full log: `build/themes-evidence/focused.log`.
- `TERM=xterm-256color make BUILD_DIR=build/themes-ci-20261029 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`:
  PASS, exit 0. Complete local host baseline, including native GDB, isolated
  tmux, localhost remote and non-hardware OpenOCD checks. Full log:
  `build/themes-evidence/test-ci.log`; exact tested base/diff and tool environment:
  `environment.txt` and `tested-tree.patch` in the same directory. The final
  documentation result update is retained in `final-tree.patch`.
- `git diff --check`: PASS. Packaging inspection confirms `LICENSE` and
  `THIRD_PARTY_NOTICES` are installed in the binary archive and included among
  tracked source files. No distribution was prepared or published.

State: automated-verified locally. Hosted Ubuntu checks and manual appearance
review are unrun for this tree.

Numerical contrast and PTY checks do not establish terminal visual quality or
upstream accessibility certification. Manual appearance review follows
[Themes and configuration](testing.md#themes-and-configuration). No physical
target checks or release publication are established by this theme work.

## F02 Stack inspection — 2026-10-29

State: implemented; awaiting-user. The dedicated model, explicit Memory-backed
reads, raw grouped rows/provenance, frame-zero SP following, read-free navigation,
guarded address points and per-view/thread-lifetime declared displacement are
implemented. Verified bounds remain unknown. F01's saved-setup schema is unchanged.
No editing, speculative unwinding, RTOS discovery, automatic halt/resume, flash,
reset or new transport is introduced.

Local host: Linux x86-64, Arch kernel 7.2.11-arch1-1, GCC 16.2.1, GDB 18.1,
tmux 3.8; TERM=xterm-256color and CPPFLAGS=-D_FORTIFY_SOURCE=3.

| Execution | Result and retained evidence |
|---|---|
| Local run: `make BUILD_DIR=build/f02-focused-20261029 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-stack test-stack-native` | PASS, authored MI and actual debug/optimized/stripped/multithread GDB; `build/f02-evidence/model-native-final.log` |
| Local run: focused existing context/Memory checks | PASS; `build/f02-evidence/context-memory.log` |
| Owner: `TERM=xterm-256color make BUILD_DIR=build/f02-focused-20261029 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-stack-tui test-stack-tmux` | Both PASS, reported in CLI; minimum 20-column panes, widths 48/80/123/124/160, paginated guard/details, bounds and cleanup |
| Owner: `TERM=xterm-256color make BUILD_DIR=build/f02-ci-owner-20261029 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci` | Saved log reaches the final passing OpenOCD target, no failure markers; `build/f02-evidence/test-ci-owner.log`. Shell exit status was not separately captured. Includes all registered Stack and existing host suites; not a hosted Ubuntu result |
| Initial local run and maintainer rerun: opt-in STM32 runner | PASS before extended-remote correction; evidence below |
| Extended-remote physical correction | Unrun at first delivery; subsequent owner evidence below records PASS |

Focused development failures remain in `build/f02-evidence/`: `model.log`,
`model-2.log`, `native.log` and `tui*.log`. Investigation corrected test
expectations and asynchronous terminal settling, plus a stale annotation-error
message in the application. The final narrow-pane assertion locates the active
Stack label without requiring the clipped inactive Memory label; clipping,
horizontal pan and complete-details assertions remain. Owner execution confirms
both direct PTY and tmux cases pass after that correction.

Physical setup: ARM/Cortex-M on NUCLEO-F446RE, ST-LINK/V2.1 serial
`066CFF495154787867161137`, ARM GDB 18.1 and OpenOCD
`0.12.0-01004-g9ea7f3d64-dirty`. Matching retained ELF:
`build/v0.1.4-release-host/m17/stm32f446re/firmware.elf`, SHA-256
`280a2227549f11dd7022c6f0d727501c5bb0c471fb52ac1374dd65872e73f23f`.
The owner reported unchanged programmed firmware; these checks do not establish
a fresh byte-for-byte comparison of live Flash and ELF.

Commands: the serial-selected OpenOCD command and opt-in runner invocation in
[Stack procedures](testing.md#stack-inspection-f02), using
`BUILD_DIR=build/f02-focused-20261029`. Initial-run evidence is `stm32-openocd.log`,
`stm32-check.log`, `stm32-session.log`; owner evidence is
`stm32-openocd-final.log`, `stm32-check-final.log`, `stm32-session-final.log`,
all under `build/f02-evidence/`. Owner run: frame-zero SP `0x2001ffe0`, unread
128-byte window `0x2001ffa0`, successful explicit 32-byte SRAM acquisition,
caller SP separation, manual step/refollow, guarded address query and leave-halted
disconnect. `current` was register-only (`r4`), correctly explained rather than
given an invented address. Declared `[0x20000000,0x20020000)` downward yielded
32-byte **SP displacement from declared start**, with verified bounds unknown.
Neither run flashed or reset. The original runner used `remote`; the subsequent
one-line correction selects existing `TB_SESSION_EXTENDED_REMOTE`. Subsequent
owner logs `stm32-openocd-extended.log`, `stm32-check-extended.log` and
`stm32-session-extended.log` record PASS: frame-zero SP `0x2001ffd0`, exact
32-byte SRAM sampling, explained register-only `input` (`r4`), and 48-byte
SP displacement. The owner also completed the fresh baseline in
`build/f02-ci-delivery-20261029`; `test-ci-delivery.log` and
`test-ci-delivery.exit` record PASS, exit 0. These results precede the inspection
UX refinements below; they do not establish their manual visual acceptance.

The delivery snapshot is `build/f02-evidence/delivery-tree.sha256.json` and
`delivery-tree.patch`; it includes the subsequent extended-remote correction,
so it is not presented as an exact snapshot of the earlier owner test run.
Hosted Ubuntu checks, physical Xtensa/RV32 F02 checks, and owner visual acceptance
are unrun. Automated hardware evidence does not establish visual acceptance or
the complete release regression matrix. No F02 release or publication occurred.

## v0.1.5 inspection UX corrections — 2026-10-29

State: implemented; awaiting-user. The UI/CLI target version is 0.1.5; this is
not a publication record. Changes include function-key dispatch with retained
Command focus in ordinary/Vim Normal input, separate F6 Pause/Halt defaults,
distinct Escape/session-close/application-quit handling, aligned Stack columns,
compact Call Stack entries and pane-local cached frame Details. Details wraps
available metadata without selecting a debugger frame or requesting new values.
Shorter fresh stacks clamp absent highlighted rows locally, without selecting GDB.

Expanded lower groups retain their top minimize/menu row and use the old dock
row for content. Primary pane geometry remains unchanged. Whole-row terminal
spacing cannot implement fractional padding: wide tiled/fullscreen workspaces
reuse the old pre-pane blank row between toolbar and status, and single-line
workspace footers leave the last row blank. Compact selectors and other pages
retain their established geometry. Source's reported caller line and Registers'
caller values remain GDB-authoritative; Stack retains frame-zero anchoring.

Presentation brackets compatible terminal frames in synchronized-update mode,
flushes the begin marker before ncurses descriptor output, disables interrupted
or insert/delete optimized refreshes, and sets the cursor once after composition.
A bounded pre-change wheel capture found neither a full-screen clear nor an
alternate-screen exit; it did not establish that the shell was exposed. Stream
checks now verify synchronized text writes and no full clear/alternate exit
during caller inspection, and preserve untouched Source cells during wheel/drag.
Physical terminal appearance remains an owner check.

Local focused-check evidence under `build/ui-polish-evidence/`:

| Check | Result / log |
|---|---|
| Strict build, authored Stack MI, keybinds and navigation | PASS; `focused-3.log`, `focused-build-11.log`, `native-vim-1.log` |
| Stack direct PTY / isolated tmux, wheel/drag, untouched cells, narrow details | PASS; `focused-6.log` |
| Native GDB Command/Enter/Backspace/drafts, Console minimize at 48/80/123/124/160, close/quit and terminal cleanup, direct and tmux | PASS; `console-2.log` |
| Actual GDB custom bindings and Vim Command Normal F5/F6, Insert protection and Escape recovery, direct and tmux | PASS; `native-vim-1.log` |
| Layout, saved custom F6/None preference slots, pane overlays, resize and navigation | PASS; `model-workspace-1.log` (unit results), `workspace-3.log` (complete workspace result) |
| Native cached frame Details / stale contexts / Escape restoration | PASS direct in `details-3.log`; final tmux PASS in `details-tmux-4.log` |
| Existing theme/configuration geometry after workspace-only footer fix | PASS; `footer-scope.log` |
| Profile restoration and toolbar spacing with primary pane geometry assertions | PASS; `profiles-spacing-2.log` |
| Final Stack model/native, tmux frame Details and direct Stack UI checks | PASS; `final-focused.log`, exit 0 |
| All C test sources, strict fortified compilation | PASS, exit 0; `compile-all.log` |
| Rendering stress, direct PTY and isolated tmux | PASS, 30 seconds / 91 rounds each; `render-stress-direct-3.log`, `render-stress-tmux.log` |
| Complete fresh fortified baseline | PASS in the initial run and maintainer rerun, exit 0; commands and artifacts below |

The host environment is Linux x86-64, Arch kernel 7.2.11-arch1-1, GCC 16.2.1,
GDB 18.1 and tmux 3.8; exact versions/TERM/flags are in `environment.txt`.
The final local baseline command was:

```sh
TERM=xterm-256color make BUILD_DIR=build/v015-ui-ci-20261029-6 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

PASS, exit 0. `command-6.txt`, `tested-tree-6.sha256.json`,
`tested-tree-6.patch` and `tested-tree-6.tar.gz` identify the exact input tree,
including untracked feature sources. `test-ci-6.log` retains full output and
`test-ci-6.exit` records the result under `build/ui-polish-evidence/`.

The owner independently ran the complete fresh fortified baseline in
`build/v015-owner-20261029T174801Z`, with the same TERM and CPPFLAGS:
PASS, exit 0. Its full `test-ci.log` and `test-ci.exit` are retained in that
build directory. Source/tests match the final tested snapshot; only documentation
result updates followed. `final-tree.sha256.json` and `final-tree.patch` retain
those result updates. These are local host results, not hosted Ubuntu checks.

Investigation failures are preserved. `focused-1.log` caught a leftover numeric
expectation after moving the custom remapping example from F6 to F7. A sandboxed
native run in `focused-2.log` could not execute the fixture/pidfd workflow;
subsequent native runs used the host's authorized process facilities. Close-test
timeouts exposed ambiguous title/body matches for the Close session label;
button labeling was made distinct and pending close requests are idempotent.
`model-workspace-1.log` / `workspace-2.log` retain old dock assumptions and stale
test coordinates after divider movement; tests now locate the actual expanded
header. `details-2.log` caught an absent highlighted row after a shorter stack;
the application clamps it. The tmux portion of `details-3.log` matched another
pane's stale text before Escape finished; the harness now waits for Details to
close. Existing application assertions remain in place.

The first full baseline (`build/v015-ui-ci-20261029`, `test-ci.log`, exit 2 in
`test-ci.exit`) caught the existing configuration-footer position assertion.
The application change was restricted to workspace footers, preserving that
assertion and all original configuration geometry. No failure log was overwritten.

No additional hardware operation or hosted check was run for these UX changes.
The preceding STM32 evidence remains limited to its recorded tree and core Stack
workflow. Xtensa/RV32 F02, the complete release matrix, manual appearance review
and publication remain outstanding.

The second full baseline (`build/v015-ui-ci-20261029-2`, `test-ci-2.log`,
exit 2) reached the native F01 profile suite. Its toolbar assertion encoded the
old immediate status-row position and conflicted with the requested spacing.
The test now checks the new notice row and additionally asserts the original
Source/Disassembly/Registers header row, preserving the primary geometry
protection. This changes the expected spacing; it does not remove the assertion.

Static analysis with clang-tidy 23.1.3 initially reported adjacent numeric
parameter domains and signed-byte assembly (`analyze.log`, `analyze-2.log`).
Frame-detail geometry now uses the existing rectangle type; deliberate distinct
model indices have local parameter-domain explanations. Grouped bytes use bounded
unsigned multiply/add assembly. No analyzer rule was disabled globally.
The final analysis passed, exit 0 (`analyze-4.log`, `analyze-4.exit`).
Hosted Ubuntu analysis remains unrun for this tree.

The optional 30-second rendering stress check caught a real compact-overlay
paint defect (`render-stress-direct-2.log`, diagnostic screen in
`render-diagnostic-2.log`): collapsed neighboring dock bars overpainted the
expanded Console footer. Covered docks now skip painting, matching input
visibility. The original Save Log geometry assertion is unchanged. The initial
stress invocation preceded runner creation and exited 127
(`render-stress-direct.log`); it is not counted as an application result.
All test sources compile with strict fortified flags, exit 0
(`compile-all-command.txt`, `compile-all.log`, `compile-all.exit`).

The corrected rendering stress checks passed directly and through isolated tmux,
30 seconds and 91 rounds each, exit 0 (`render-stress-direct-3.log/.exit`,
`render-stress-tmux.log/.exit`). They exercise real native output, wheel scrolling,
stepping, repeated resizing, fixed Console controls and terminal cleanup.
The third full baseline completed with exit 0 (`test-ci-3.log/.exit`), before
the final unsigned byte-assembly and covered-dock corrections; it is retained
as intermediate evidence rather than substituted for the final tree baseline.

The fourth baseline also passed, exit 0 (`test-ci-4.log/.exit`), before the
covered-dock correction. The fifth baseline (`test-ci-5.log/.exit`, exit 2)
exposed a helper expectation that minimized docks must remain visible under
another full-width compact overlay. The helper now requires the expanded title
to disappear when the dock is occluded. The subsequent navigation and direct/tmux
Stack checks passed (`covered-dock-focused.log/.exit`, exit 0), followed by both
complete final baselines above. Application assertions remain unchanged.

## F02 manual-review UI corrections — 2026-10-29

State: implemented; unverified. Manual review reported adjacent Stack action and
navigation rows, top-aligned no-call explanation text, missed/misdirected Console
minimize clicks in wide tmux sessions, and brief stale labels on current-frame
reselection. The existing host passes above predate these corrections.

Stack dialogs now reserve separated action/navigation rows and center complete
no-call review groups. The workspace toolbar moves down one terminal row, taking
exactly one row from the top of the debugging area. Fresh current-frame/thread
selection preserves context generation, argument snapshots and inspector data.

Installed tmux terminfo uses legacy `kmous=\E[M`; its coordinate encoding is
limited to 223 columns. The previous UI suite stopped at 160 columns. Compatible
terminals now use bounded incremental SGR coordinates while retaining matching
keyboard/color capabilities. The dedicated decoder follows the existing mouse
action dispatch. Regression cases extend Console minimize/reopen to 320 columns,
with fragmented and malformed reports, plus context stability and dialog geometry.
The underlying protocol distinction is documented in
[ncurses mouse initialization](https://github.com/mirror/ncurses/blob/master/ncurses/base/lib_mouse.c).
This identifies an untested protocol boundary; physical tmux behavior still needs
confirmation against the reported setup.

No build, test, static-analysis, additional stress or hardware run was performed
for this correction. Whitespace review passed. Existing failure logs and earlier
passing evidence remain unchanged. Local and hosted verification and owner
visual acceptance remain outstanding.

The owner-run focused check passed Stack direct/tmux, context tmux and navigation,
then failed at the new fragmented Console minimize assertion
(`build/v015-review-fixes-focused/focused.log`). The assertion followed one
`test_terminal_pump`, which performs a single poll/read rather than waiting for
the resulting screen state. The harness now waits up to five seconds for Command
to disappear, retaining the original assertion and adding a failure screen dump.
The correction and the remaining Console/full-baseline checks are unrun.

The owner fresh baseline in `build/v015-review-ci-20261029T192141Z` failed,
exit 2, at `test_tui.c`'s retained row-zero toolbar expectation. The requested
one-row top margin requires row one; that assertion now checks row one and an
empty row zero. The failure log is preserved; remaining baseline suites were
not reached. Static analysis completed independently with exit 0
(`analyze.log`, `analyze.exit` in the same directory); all 904 reported diagnostics
were suppressed system-header/existing NOLINT diagnostics, with no project error.
Only the test expectation and this evidence update changed afterward. The
corrected test and complete baseline remain unrun.

## Frame-transition presentation repair — 2026-10-29

State: awaiting-user. Repeated current-frame selection remains a no-op. Different
frame selection retains the existing frame list and previous labelled rendered
panes until replacement inspectors settle. Generation invalidation and request
authorization remain active. Slow switches use the existing footer after 150 ms;
context errors discard retained presentation and report the actual failure.

Local focused checks used `TERM=xterm-256color`, fortified C17 objects in
`build/frame-transition-focused`, real native GDB and isolated tmux. Evidence is
in `build/frame-transition-evidence`: `build-5.log`/`.exit`,
`model-final.log`/`.exit`, `registers.log`/`.exit` and `code.log`/`.exit` passed.
`coherent-direct`, `coherent-tmux`, `coherent-delayed-direct`,
`coherent-delayed-tmux`, `timeout-direct` and `timeout-tmux` logs/exit files all
passed. They cover repeated switches, unchanged Source cells and old frame labels
while pending, coherent replacement, existing-footer feedback, same-frame no-op,
actual GDB metadata timeout and rejected late replies. Earlier relay-configuration
failures remain preserved as `delayed-direct.log` and `delayed-tmux.log`; the
harness initially edited the wrong launcher field and was corrected.

`commands.txt`, `environment.txt`, `tree.patch` and `source-sha256.txt` identify
the commands, local environment and final source tree. The relay delays real
replies only; application requests acquire no artificial delay. Delayed/timeout
modes are now included in the normal native/tmux baseline recipes.

The full fresh `test-ci` baseline and static analysis were left for the owner as
requested; neither is claimed passed for this tree. Hosted Ubuntu checks, physical
release validation and owner visual acceptance remain separate and pending.

The subsequent owner-run static analysis failed with 38 ArrayBound errors in
`app.c`: the transition action guard constrained pane indices for its own access
but allowed invalid indices to continue into pane-local dispatch. Dispatch now
rejects out-of-range indices for pane-local control kinds before any such access;
global controls retain their separate action-index semantics. This correction
requires fresh verification; no owner baseline success is inferred from the
analysis excerpt.

Focused `make SOURCES=src/tui/app.c analyze` passed after the bounds guard
(exit 0; `build/frame-transition-evidence/app-bounds-analysis.log`/`.exit`).
The owner baseline `build/frame-switch-owner-20261029T215920Z/test-ci.log`
also failed (exit 2): its 18-row workspace case tried to click instruction
`08000436`, now below the dock after the accepted one-row top margin. The case
now clicks the actual last visible instruction `08000434` and moves three rows
to `0800043A`; endpoint and viewport assertions are retained. That test correction
and the full baseline/analysis reruns remain unrun.

Owner-run `build/frame-final-20261029T220839Z`: full analysis passed (suppressed
system-header/existing NOLINT diagnostics only); `test-ci` failed at
`test_code_native.c:112`. Returning to stopped context reused same-thread
selection, whose no-op correctly preserves an inspected caller. The explicit
return-to-stop operation now requests frame-zero thread selection separately;
ordinary same-thread/frame clicks keep their no-op behavior. The original native
assertion is unchanged. Verification of this correction remains pending.

## v0.1.5 host regression and acceptance — 2026-10-29

The owner completed the fresh fortified baseline in
`build/frame-return-owner-20261029T222103Z`, using `TERM=xterm-256color make
BUILD_DIR=build/frame-return-owner-20261029T222103Z
CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`. `test-ci.log`/`test-ci.exit` record PASS,
exit 0. `make analyze` also passed: `analyze.log`/`analyze.exit`, exit 0, with
only suppressed system-header/existing NOLINT diagnostics. Native return-to-stop,
frame switching with delayed replies and timeout/late-reply rejection, and
isolated tmux coverage all passed. Earlier failure records remain historical.
The owner subsequently approved the delivered correction. F02/inspection UX
acceptance is complete; this does not establish final release acceptance.

Latest physical F02 evidence remains the earlier STM32 record. No fresh Xtensa
or RISC-V results for v0.1.5 are reported. The complete current physical release
matrix, hosted release checks, distribution artifacts/checksums and publication
remain pending. The version header already reports 0.1.5. Release packaging also
requires resolving the existing working-tree deletion of
`docs/assets/dashboard.png`: the current packager enumerates tracked files and
cannot archive that absent path. That owner change has been preserved.

## v0.1.5 physical manual acceptance — 2026-10-30

Owner-reported PASS on all three release targets following the CLI manual
procedure: STM32 NUCLEO-F446RE (ARM/Cortex-M), ESP32-S3 (Xtensa) and ESP32-C6
(RISC-V RV32). The owner reported: “Three targets tested and validated.” This
closes the pending physical/manual acceptance for F02 and the inspection UX
corrections; earlier pending statements describe the evidence at those times.

The procedure covered matching fixture/server connection and checkpoint stop;
Source/Disassembly/Registers, caller selection and cached Call Stack Details;
Stack explicit sampling, frame-zero anchor/caller points, guarded variable
addresses, manual navigation/refollow and step invalidation; hardware watchpoint,
stepping/reset, direct/tmux rendering and Console minimize/reopen, and both
disconnect policies with external-server survival. Existing shared firmware was
sufficient; flashing instructions were conditional. No new automated suite or
application-source change accompanied this report.

Evidence is the owner's CLI report, separate from the logged checks and the
owner-run fortified host baseline/analysis above. No per-target transcripts,
firmware hashes, tool-version captures or reflash choices were supplied for this
manual round; exact new values and commands are not inferred from older records.
Historical board/probe/fixture configurations remain in the earlier entries.
Hosted Ubuntu checks and distribution build/checksum/publication verification
remain outstanding before release completion.

The owner confirmed `docs/assets/dashboard.png` was deliberately deleted after
its README reference was removed. Preserve that deletion in the owner commit;
it is not a missing asset to restore. Package after that commit so the tracked
source inventory excludes the deleted image.

## Hosted profile/tmux resize assertion — 2026-10-30

Hosted Tests failed at `test_profiles_tui.c:181` while checking the Source header
row in the profile toolbar-width case. Earlier native/context/frame-delay checks
in that run passed; the overall hosted baseline did not. The harness waited only
for the notice row before asserting other geometry, allowing a partial outer
tmux redraw to reach the later assertions. It now waits for the entire asserted
geometry together: notice, pane headers, toolbar controls and blank top margin.
Expected rows, widths and the existing bounded wait are unchanged. Failure output
includes the full screen. Application code and physical behavior are unchanged.

Local focused results: original tmux runner passed one local attempt;
corrected direct and isolated-tmux profile runners both passed, exit 0. The
hosted-only timing failure was not reproduced locally. Logs, exit records,
commands and tool environment are in `build/profile-tmux-geometry-evidence/`.
The runner was rebuilt with `CPPFLAGS=-D_FORTIFY_SOURCE=3` against the previously
validated `build/frame-return-owner-20261029T222103Z` application and fixture.
Whitespace review passed. The full baseline was not rerun locally; hosted rerun
is pending and must establish whether this resolves the reported CI failure.

## F03/F04 implementation and navigation review — 2026-11-01

The owner handed over accepted F03 work and an unfinished F04/form-navigation
working tree. This review preserves the requested empty fresh forms, profile
values, literal text entry, spatial row navigation and scrolling script browser.
Current corrections and F04 remain awaiting owner acceptance; F05 is not
implemented. Earlier physical inspection results remain unchanged.

The editing corrections cover target-sized integer/bool conversion, direct
lvalues, dispatch-time writable-region/identity checks, duplicate Apply,
pre-dispatch cancellation, shared write serialization, alias invalidation and
uncertainty across Variables and Memory. A completed backend error requires
explicit verification before reconciliation. A timeout or lost completion
requires a new session; removing a pending token does not prove backend
completion. Native C/C++ write/read-back and direct/tmux review/cancel/Apply
checks supplement the synthetic policy/timeout cases.

Local test environment: Linux 7.2.11-arch1-1 x86-64, GCC 16.2.1, GDB 18.1, tmux 3.8
and OpenOCD 0.12.0-01004-g9ea7f3d64-dirty. This is local host evidence, not a
hosted Ubuntu result. Artifacts are under `build/review-recovery-evidence/`:
initial `before.patch`, final tested source diff `tested.patch`, base revision,
tool environment, source manifest, full logs and exit records. The fresh final
baseline command is:

```sh
TERM=xterm-256color make BUILD_DIR=build/recovery-delivery-20261101 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make analyze
```

The first completed baseline failed the existing MMIO terminal assertion:
reconciliation had reused the Read-unit action ID. The collision was corrected;
the retained MMIO assertion then passed in `mmio-fixed.log`. Initial static
analysis rejected layout/conversion/string-comparison issues; the corrected
four-file analysis passed in `analyze-focused.log`, exit 0. Failed and interrupted
runs remain in the artifact directory and are not successful baselines.

Final local results: complete fresh fortified `test-ci` PASS, exit 0
(`test-ci.log` / `test-ci.exit`), and complete `make analyze` PASS, exit 0
(`analyze.log` / `analyze.exit`). This includes the preserved MMIO assertions,
native C/C++ editing, direct/tmux RAM and variable review/cancel/Apply/read-back,
context delay/timeout, literal input, terminal cleanup, remote lifecycle and
OpenOCD script navigation. No physical hardware was exercised.

The normal launcher was rebuilt with `make -B CPPFLAGS=-D_FORTIFY_SOURCE=3 all`,
exit 0 (`default-build.log`). Its SHA-256 matches the tested fresh-build binary
(`binary.sha256`). `tested-source.sha256` and `source-integrity.log` establish
unchanged source/build inputs; `delivery.patch` includes the final documentation
and evidence updates. Whitespace and changed-document local-link checks passed.

Physical F03/F04 writes and hosted checks remain **UNVERIFIED**. Remote sessions without
explicit writable-region metadata refuse editing; the current connection forms
do not supply that metadata. Existing read consent, ELF mappings and synthetic
results are not substitutes for that proof or physical write validation.

### Centered selection menus and script scrollbar — 2026-11-01

Keybinds and installed OpenOCD scripts share a height limit and center within the
usable terminal area. Large windows retain vertical margins; compact terminals
keep the actions accessible. The script scrollbar appears only on overflow and
supports track paging and thumb dragging. Filter/Back focus, keyboard paging and
mouse-wheel navigation remain available.

Focused local checks passed with fortification:

```sh
TERM=xterm-256color make BUILD_DIR=build/center-menus-focused CPPFLAGS=-D_FORTIFY_SOURCE=3 test-m16-tui test-script-tmux test-keybinds
```

The checks compare both menu heights and centering through 256×60, 160×44,
160×90, 110×28, 48×18 and restored large terminals, directly and through isolated
tmux. They exercise track paging, dragging to both ends, release outside the
track, wheel/keyboard navigation and scrollbar removal after filtering.

Artifacts are in `build/center-menus-evidence/`: tested diff, source manifest,
environment, focused logs and exit records. Early focused failures included
incomplete PTY-output draining, restricted localhost sockets, tmux configuration
reuse and applying a direct-process signal-exit expectation to the tmux client.
The runner was corrected without removing application behavior assertions;
direct OpenOCD signal cleanup remains covered separately. Full `make analyze`
passed, exit 0. This is local host evidence; hosted and physical evidence are
unchanged. Menu appearance and current editing corrections await owner review.

Final follow-up baseline:

```sh
TERM=xterm-256color make BUILD_DIR=build/center-menus-ci-20261101 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

PASS, exit 0 (`test-ci.log` / `test-ci.exit`), including the new isolated tmux
menu target. The workflow's fortified compilation of all unit/integration/support
C sources also passed, exit 0 (`test-compilation.log` / `.exit`). The default
launcher was rebuilt with `make -B CPPFLAGS=-D_FORTIFY_SOURCE=3 all`, exit 0;
`binary.sha256` records its match with the fresh baseline binary.
`source-integrity.log` confirms unchanged source/build inputs during verification.
The full final diff is retained as `delivery.patch`; this follow-up does not
complete F04's embedded authorization or physical write validation.

### Profile, script-list and theme-preview spacing — 2026-11-01

Profiles, profile options and entry lists place their titles/descriptions inside
centered cards. Empty-list text precedes the paging row with a blank separator;
populated lists retain the same separation. Installed scripts reserve a blank
row before Filter/Back. Theme Preview leaves a top margin and separates its two
header rows from the sample panes. Running-session layout is unchanged.

No new tests were added. An initial strict fortified build and existing theme
checks passed, but that command ended on an invalid subsequent target name.
The corrected focused run was stopped at the owner's request to perform checks
personally. The final text adjustment, complete focused run, fresh full baseline
and static analysis remain pending for this follow-up. Earlier successful
baselines above apply to their recorded trees, not these spacing changes.
Logs are in `build/menu-spacing-evidence/` and the initial run's complete log is
retained there as `initial-focused.log`.

The owner reported a `test-m13-native` failure in the profile TUI runner's Back
helper: it required terminal row zero to change after Escape. Centered profile
cards intentionally leave that row blank. The helper now waits for each call's
explicit destination text, including when both source and destination have no
screen-top header. The existing navigation checks are retained. Static review of
the affected profile/theme/script/keybind tests found no other obsolete header
or spacing expectations; running-session geometry assertions remain unchanged.
This correction had not been rerun at this checkpoint; owner reruns were pending.

### Owner verification and acceptance — 2026-11-01

The owner ran the corrected tree with:

```sh
TERM=xterm-256color make BUILD_DIR=build/menu-spacing-final-20261101T182959Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make analyze
```

Both passed, exit 0. Full owner-run logs and exit records are in
`build/menu-spacing-final-20261101T182959Z/`. Analysis suppressed 882 non-user
and 33 NOLINT diagnostics; no unsuppressed diagnostic failed the configured
checks. This is local host evidence, not hosted CI or physical write evidence.
The owner then rebuilt the normal launcher, reviewed the menu appearance and
accepted the host editing corrections, navigation and presentation changes.
This supersedes the pending-review/rerun states above; the earlier failed and
interrupted runs remain historical evidence. Remaining F04 embedded writable-RAM
authorization and physical write validation are deferred, not accepted as complete.

## F04 user-confirmed STM32F446RE RAM evidence — 2026-11-01

The fixed SRAM-description review binds user-confirmed device identity to a unique
connection instance, configuration generation and consumed evidence revision.
It performs no silicon detection. Endpoint, inferior ID, ELF and script selection
are not device proof. Atomic publication supplies the same eligible SRAM extent
to Memory and Variables; malformed, excessive, contradictory and unrepresentable
catalogs are rejected rather than truncated. Replacing evidence, including with
identical bounds, revokes dependent permissions and drafts. Queued mutations use
the existing controller's obsolete-generation pipe guard; both model tests use
peers that fail if a revoked write actually arrives. Started/uncertain operations
retain shared quarantine independently of evidence confirmation or revocation.

Local focused Memory/Variables/session and isolated tmux review checks passed
(`wire-focused.log`, exit 0). Native Memory/Variables write/read-back checks passed
in `native-tmux.log`, exit 0; the final full baseline covers the later pipe-guard
refinement. Direct review, default Back, compact pagination/resize, confirmation,
revoke and Console invalidation passed against authored ARM peers. These are
host/synthetic results, not physical STM32 evidence.

Offline `test-m17-fixture` passed, exit 0 (`fixture-final.log`), for the default
and LED ELF variants. The fixture now contains a built-in `int`
`fixture_edit_scalar`; the existing buffer supplies the F04 interior test slice.
No firmware was flashed and no hardware connection or mutation was performed.

Artifacts are in `build/f04-evidence-logs/`: environment, tested source manifests,
diffs, logs and exit records. Development failures include invalid Make target
invocations, an incorrect new assertion that cached browsing requires a current
region catalog, the fixture check's old five-symbol mask and four explicit
`memcmp` comparison diagnostics. They were corrected without weakening existing
application assertions. Earlier baseline attempts were interrupted when later
refinements superseded their source; they are not passing final baselines.

F04 acceptance remains pending owner review and physical STM32 write/verify.

Final frozen-tree verification:

```sh
TERM=xterm-256color make BUILD_DIR=build/f04-evidence-verified-20261101 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make analyze
```

Both PASS, exit 0 (`test-ci-verified.log` / `.exit`, `analyze-verified.log` /
`.exit`). The complete baseline includes direct/tmux review and editing, preserved
input/context/terminal-restoration assertions, native GDB, remote lifecycle and
offline OpenOCD checks. Fortified compilation of every unit/integration/support C
source also passed, exit 0 (`compilation-verified.log` / `.exit`). Session checks
include a consumer capability mismatch: neither model retains a partial grant.

The normal launcher was rebuilt successfully (`default-verified.log`, exit 0).
`binary-verified.sha256` records its byte-for-byte match with the verified fresh
build. `verified-tested-source.json`, `source-integrity.log` and `delivery.patch`
identify the tested inputs and delivered diff; fixture hashes are in
`fixture.sha256`. Source/build inputs remained unchanged during this final run.
These are local Linux results, not hosted Ubuntu or physical results.
F04 remains awaiting owner review and actual STM32 F03/F04 write/verify evidence.

## F04 owner acceptance

After the 2026-11-01 implementation handoff, the owner reported approval and
physical testing/validation across all supported architectures. This supersedes
F04's historical pending-review and pending-physical-check status above. These
are owner-reported results; no additional hardware logs, versions or
per-device measurements were supplied with that report. It does not establish
F05 CPU-register editing results.

## F05 CPU-register editing — 2026-11-03

Implemented discovered-ID, stopped frame-zero scalar register editing with raw
hexadecimal Review/Apply, GDB command/permission/editability/size evidence,
dispatch-time identity checks and the shared F03–F05 write reservation/quarantine.
The frozen scalar varobj supplies backend editability evidence; it does not prove
physical writability of every bit. Explicit Verify records matching or different
observed bits. No implicit read-back, retry, rollback, caller-frame assignment,
peripheral editor or architecture-specific writable-register list was added.

Local focused authored-MI, native GDB and direct/Vim/isolated-tmux PTY checks
passed, exit 0 (`build/f05-evidence/ownership-pagination-final.log`). Model coverage includes
sparse IDs, exact command extent, unsupported evidence, stale/caller frames,
pre-dispatch permission/editability changes, cancellation/cleanup, ignored writes,
backend errors, stale running completion and unresolved timeout/late reply. The
PTY regression caught and corrected focus retention on Cancel while asynchronous
proof completed; compact review pagination is checked before Apply.

### Physical ARM/Cortex-M result

Scripted checks ran on the owner-identified connected STM32 NUCLEO-F446RE using ST-LINK
V2J48M35 (0483:374B), system OpenOCD
`0.12.0-01004-g9ea7f3d64-dirty (2026-08-27-22:55)` and
`arm-none-eabi-gdb` 18.1. OpenOCD reported Cortex-M4 r0p1, device ID `0x10006421`,
512-KiB Flash and 3.284-V target supply on the initial run. These server reports
are recorded facts, not automatic device-identity authorization.

The runner connected to a separately started OpenOCD process at `127.0.0.1:3337` in the final run, using
`board/st_nucleo_f4.cfg`. Earlier focused runs used port 3333. Existing firmware was retained; no flashing, reset or
ELF load was performed. This focused check concerns live CPU-register behavior,
not firmware-level acceptance. It discovered thread 1, frame 0, `r4`, numeric
ID 4 and 32-bit storage. Review/Cancel preserved `0x00000000`; an explicit Apply
requested `0x00000001`, and explicit Verify observed `0x00000001`. A second
reviewed Apply restored `0x00000000`; explicit Verify observed `0x00000000`.
PC remained `0x08000220`. Final runner exit was 0. Only the server started for
this check was stopped afterward; no explicit Continue was issued.

The physical terminal flow also passed on the final application: keyboard
register selection/Enter, mouse Edit, Review/Cancel, close-confirmation
cancellation, 48×18 complete review pagination, Apply/Verify and a second
reviewed restoration. It observed `r4` restored to `0x00000000` before closing.
`stm32-ui-final.log` / `.exit` record PASS and exit 0; the shared final OpenOCD
log, commands and temporary physical PTY harness source are retained beside them.

Final commands and results are retained in `build/f05-evidence/`:
`stm32-final-commands.txt`, `stm32-register-edit-final.log` / `.exit`,
`stm32-openocd-final.log`, `stm32-session-final.log` and tool-version files.
The physical register/session inputs and final terminal application match the
final host input manifest. Initial development failures remain in earlier focused
logs. Static analysis also caught a missing pane-index guard for the new control;
it was corrected before the final frozen-tree baseline. Superseded runs are not
reported as final passing baselines.

### Owner-reported Xtensa and RISC-V results

During this handoff, the owner reported ESP32-S3/Xtensa and ESP32-C6/RISC-V
validation already completed and authorized marking both validated. These are
owner-run PASS results, distinct from the scripted STM32 evidence. No additional
ESP logs, exact values or tool/firmware versions were supplied with that report;
none are inferred from host or STM32 checks. The F05 physical architecture matrix
is therefore complete. Final implementation acceptance remains pending.

No hosted Ubuntu result is claimed. See the
[focused procedure](testing.md#cpu-register-editing-f05).

### Final host verification

Local Linux x86-64 verification on the frozen final inputs:

```sh
TERM=xterm-256color make BUILD_DIR=build/f05-finalchecked-20261103 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make analyze
```

Both PASS, exit 0 (`build/f05-evidence/test-ci.log` / `.exit`, `analyze.log` /
`.exit`). The complete baseline includes existing input/context/terminal and
remote ownership assertions, plus F05 model/native, ordinary/Vim terminal and
isolated tmux checks. Fortified compilation of all 85 unit/integration/support C
sources also PASS, exit 0 (`test-compilation.log` / `.exit`). Suppressed non-user
and existing NOLINT analysis diagnostics are not actionable project warnings.
No hosted Ubuntu result is claimed.

`tested-final-inputs.json`, `environment.json`, `input-integrity.log` and
`delivery.patch` identify the tested inputs, commands and delivered changes.
Implementation/build/test inputs remained unchanged throughout this final run.
Earlier superseded results and the interrupted baseline retain separate logs;
they do not replace final-tree verification. `default-build.log` / `.exit`
record the normal launcher rebuild. F05 remains awaiting final owner acceptance;
the reported physical checks are complete. Tests alone do not mark acceptance.


## v0.1.5 publication verification — 2026-11-04

A read-only GitHub release/API check confirms that v0.1.5 was published on
2026-10-30 at 13:56:32 UTC, targeting
`d32966073b4bc16edb57fd847f1dc6fe8e504794`. It is neither a draft nor a prerelease.
The release includes F02 and the inspection UX changes previously recorded here.
The tag's changelog still called those changes Unreleased. Their release date
and scope are established by the tagged tree and published release, rather than
by the later editing implementation.

The [hosted workflow](https://github.com/gnix0/the-bugger/actions/runs/41067511976)
for that exact revision reports **Tests: success** and **Static analysis: success**.
Its PR-triggered run completed October 30 at 14:07:27 UTC. These are hosted results
for v0.1.5, not new local tests or evidence for the later v0.1.6 implementation.
They close the earlier pending hosted-profile/resize follow-up for that release.

The release API lists three uploaded files. Each was downloaded and hashed;
the two archives match the published `SHA256SUMS`, and all three file hashes match
the API digests:

| Uploaded file | SHA-256 |
|---|---|
| `the-bugger-v0.1.5-linux-x86_64.tar.gz` | `428928992d71fe43a210e30d7d586cdd1081caff15ff5716c060fa916562eede` |
| `the-bugger-v0.1.5-source.tar.gz` | `ae89e3a423751906be0f4202cbae48ca35160a070eb203f547972c560e7b2804` |
| `SHA256SUMS` | `cd3426f13a3cada9fd767bcc5556bd81ae1c1a1af9e252ffbec52e0d6f8a9d57` |

Both archives contain LICENSE and THIRD_PARTY_NOTICES; the binary archive also
contains BUILD-INFO.txt. No downloaded executable was run. This check establishes
publication and checksum consistency, not a new source rebuild, archive-to-tag
content comparison or physical regression. GitHub's automatic source ZIP and
TAR snapshots are separate from these three uploads.

Evidence: `build/docs-v016-review/latest-release.json`, `release-verification.json`,
`v015-action-runs.json`, `v015-action-jobs.json` and downloaded files under `release/`.
No published assets or tags were modified.

## F05 acceptance closeout — 2026-11-04

After the F05 handoff, the maintainer reported that the implementation was
committed, pushed and merged and that local `develop` was updated. This establishes
maintainer acceptance independently of the passing tests. The reviewed repository
contains `f1ea4e8` (`feat(registers): add reviewed CPU edits`). The earlier F05
pending-acceptance statements remain records of the handoff stage.

The recorded native/STM32 results and maintainer-reported ESP32-S3/ESP32-C6
results retain exactly the evidence boundaries recorded above. No additional
ESP transcripts, versions, write values or firmware identity are supplied by
this closeout.
F03/F04 acceptance and the completed, accepted C style standardization are also
part of the approved v0.1.6 scope. None of these statements constitutes v0.1.6
release acceptance or publication.

## Pre-v0.1.6 documentation checks — 2026-11-04

Documentation reviewed against the implementation at `f1ea4e8`, the v0.1.5 tag,
published release metadata and the existing validation records. No application,
build or test inputs changed.

- PASS: 195 relative links and heading anchors; Markdown parsing with tables,
  paired code fences and the four referenced PNG assets.
- PASS: 180 documented Make target references and 57 source paths checked against
  the repository; current architecture type names match their declarations.
- PASS: syntax-only `bash -n` checks for all 37 shell code blocks. Commands were
  not executed by this check, including hardware and packaging examples.
- PASS: pinned upstream theme notices checked; legal text remains unchanged.
  The original FR/NFR sections and v0.1.4-and-older changelog entries remain
  byte-for-byte unchanged. Historical commands, results, revisions, failures and
  evidence paths are preserved. `docs/usage.md` is unchanged.
- PASS: normal `make`, exit 0, updating `build/the-bugger`; `git diff --check`.

Check results, release/API responses, source notices, rendered Markdown and the
build log/exit status are retained under `build/docs-v016-review/`. This prose-only
review ran no application test suite or hardware operations. It establishes no
new v0.1.6 release-matrix or hosted-CI result.

## v0.1.6 release preparation — 2026-11-04

Prepared on `chore/refine_docs` from documentation revision
`1fd4869101cd521352097d83359e37f9d5af468e`, with the version header set to 0.1.6
and release documentation updated. The source archive contains the tracked
working-tree files, including these preparation changes. The final release
commit/tag must be recorded after publication; none is implied by local packaging.

Relevant implementation revisions:

| Scope | Revision |
|---|---|
| F03 variable editing | `9aceec2bd312bbbb7cdda7536ed4919fa812a429` |
| F04 ordinary-RAM editing and navigation | `41500196b150ce3712986c5f0bdfc7b525d7d6f3` |
| User-confirmed STM32F446RE SRAM evidence | `18917c2b8087fa2c0b28d857f76b14b84be224e0` |
| F05 CPU-register editing | `f1ea4e831f73009d5704159da513f71c358a4925` |

### Host regression and analysis

Environment: Linux 7.2.14-arch1-1 x86-64, glibc 2.44, GCC/G++ 16.2.1,
GDB 18.1, tmux 3.8, clang-tidy 23.1.4 and OpenOCD
0.12.0-01004-g9ea7f3d64-dirty. Exact version output and frozen input hashes are
in `build/v016-release-evidence/environment.json` and `tested-inputs.json`.

```sh
TERM=xterm-256color make BUILD_DIR=build/v016-release-ci-20261104 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make analyze
```

Both PASS, exit 0. Fortified strict compilation of all 85 test/support C sources
in `build/v016-release-compile` also PASS, exit 0. Analysis reported no
unsuppressed project findings. Commands and full logs/exit statuses are retained
under `build/v016-release-evidence/`: `test-ci-command.json`, `test-ci.log` /
`.exit`, `analysis-commands.json`, `analyze.log` / `.exit` and
`test-compilation.log` / `.exit`. These are local host results.

The [hosted documentation workflow](https://github.com/gnix0/the-bugger/actions/runs/41852271707)
for `1fd4869` completed successfully: **Tests** and **Static analysis** both passed.
That run precedes the version/preparation changes; required hosted checks for the
new preparation commit and release PR remain separate.

### Physical evidence boundary

The release includes the accepted F03/F04 and F05 physical results linked in the
[current summary](#current-evidence-boundary). Comparison with the frozen F05
source/build/test manifest checked 164 inputs; only the version header differs
(`build/v016-release-evidence/f05-input-comparison.json`). No firmware programming,
reset, target read or target write was performed during release preparation.
No new physical regression or sanitizer execution is claimed. The recorded
STM32 results and maintainer-reported ESP32-S3/ESP32-C6 validation retain their
original evidence and limitations; no missing transcripts or tool versions are
inferred. Final release acceptance remains the maintainer's decision.

### Distribution checks

```sh
SOURCE_DATE_EPOCH=1793804017 make BUILD_DIR=build/v016-release-host RELEASE_DIST_DIR=build/dist/v0.1.6 release
```

The hardened Linux x86-64 executable and matching source archive are prepared
under `build/dist/v0.1.6/`:

- `the-bugger-v0.1.6-linux-x86_64.tar.gz`
- `the-bugger-v0.1.6-source.tar.gz`
- `SHA256SUMS`

Candidate checks established matching archive checksums, complete tracked source,
private-file exclusion, matching licenses/notices, CLI version/help and an
independent source build outside the repository. ELF inspection confirmed x86-64
PIE, non-executable stack and full RELRO. The executable requires GLIBC symbols
through 2.38 on this host; this is not a guarantee of compatibility with older
distributions or their libraries. `BUILD-INFO.txt` records actual dependencies
and the matching source archive checksum. Invalid packaging arguments, a missing
executable and a mismatched executable version were rejected.

Existing CLI, terminal and workspace harnesses passed against the extracted
packaged executable outside the repository. The initial tmux invocation reached
its final capture step but failed because the temporary working directory lacked
`build/`, where the harness writes its capture. That failure is retained in
`packaged-test-tmux-initial.log` / `.exit`; no source or test was changed.
After creating that capture directory, the same tmux check passed, exit 0.

Final archives include this record. `sealed-package-verification.json` records
checksums, exact source-content comparison and the independent source rebuild;
`packaged-test-*.log` / `.exit` record CLI/terminal/workspace/tmux outcomes.
The final packaged executable is checked byte-for-byte against the executable
used for those passing tests. All evidence is under
`build/v016-release-evidence/`; archives must be rebuilt after any further tracked
content changes. These local checks do not establish upload or publication.
Upload both archives and `SHA256SUMS` separately; GitHub's two automatic source
snapshots do not replace them. Published asset inventory/checksums and the final
release revision remain to be verified after publication.

## v0.1.6 publication

The release was published November 4, 2026. The maintainer reported completed
branch synchronization. The publication check in
`build/v016-publication-verification/verification.json` records these three uploaded
assets matching their approved local counterparts:

- `the-bugger-v0.1.6-linux-x86_64.tar.gz`
- `the-bugger-v0.1.6-source.tar.gz`
- `SHA256SUMS`

Archive checksums passed. GitHub's automatic source ZIP/tar links are separate
from these uploaded assets. This closes the publication state described as
pending in the earlier release-preparation record.

## Menu and host-path corrections — November 5, 2026

The working tree based on `7c672a1d711b1fbcd6e39c0b5aa37793dc32ae23`
passed the fresh fortified host baseline:

```sh
TERM=xterm-256color make BUILD_DIR=build/menu-ux-20261105 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The checks cover the 80×20 minimum, readable connection labels, profile context,
Theme/Variant choice lists, independent menu scrolling and activation of retained
focus. Path checks cover literal saved values, effective home expansion,
absolute HOME validation, account-home fallback, native launch/log destinations,
OpenOCD arguments and GDB source-directory resolution. Real GDB checks preserve
the different meanings of relative directories, `.`, `$cwd` and `$cdir`.

The complete baseline returned 0, including direct-terminal and isolated tmux
checks. Static analysis returned 0, and all 85 existing test source files compiled
with the fortified configuration. `build/menu-ux-20261105/` contains the commands,
environment, input hashes, `test-ci.log`, `analysis.log`, `test-compilation.log`
and their exit records. `verification.json` confirms that tested source, header,
test and build inputs remained unchanged during the final run. The normal
`build/the-bugger` build also passed.

Earlier runs exposed stale theme click-cycling and collapsed resize sequences in
the tmux harnesses. The updated sequences exercise dropdown selection and an
actual 80→96→80-column resize; the RGB and state-preservation assertions remain.
Those failures are retained in `build/refine-menu-20261105/`,
`build/refine-menu-final-20261105/` and
`build/refine-menu-verified-20261105/`.

These are local Linux results, not a hosted Ubuntu CI result. No physical target
operations were performed. Maintainer review of the menu and path changes remains
pending; passing tests do not establish acceptance of this review slice.

## Theme catalog expansion — November 5, 2026

The development catalog adds seventeen palettes across Ashen, Dracula, Kanagawa,
Moonfly, Nord and One Dark, for 66 palettes across seventeen families. Ashen's
high-contrast variant follows ashen-hc-theme with black workspace and panel
backgrounds. All seven Monokai Pro variants were already present and remain
available. The 49 existing palettes, preference identifiers and Macchiato default
are unchanged. Family selection lists and Left/Right cycling now use A–Z order.

Upstream revisions, palette source files, licenses and adaptation notes are in
`THIRD_PARTY_NOTICES`. Nord's colors come directly from the original MIT-licensed
Nord palette; no implementation from the GPLv2 Neovim port is included.

Focused fortified `test-themes` passed in `build/theme-expansion-focused/`.
Coverage includes all 66 previews, preference round-trips, family order, Ashen
high-contrast surfaces, contrast, direct/256/8-color/monochrome rendering,
keyboard/mouse selection, cancel/save/reload and compact rendering. Static
analysis also passed. Logs and exit records are under `build/theme-expansion/`.

The fresh fortified host baseline also passed, exit 0:

```sh
TERM=xterm-256color make BUILD_DIR=build/theme-expansion-ci-20261105 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

This includes native GDB, direct-terminal/tmux, localhost remote and offline
OpenOCD checks. The host was Linux x86-64, kernel 7.2.14-arch1-1, GCC 16.2.1,
GDB 18.1 and tmux 3.8. The command, environment, full log, exit record and frozen
input hashes are under `build/theme-expansion-ci-20261105/`. `verification.json`
confirms unchanged tested inputs and preservation of the original 49 palettes.
These are local results, not a hosted Ubuntu CI result.

These checks do not establish visual acceptance on the maintainer's terminal.
No physical target operations were performed; theme review remains pending.

### Ashen high-contrast panel frames

High-contrast adds red panel frames using the same ncurses line-drawing
characters as menu rules, with connected corners. Other themes retain their
existing presentation. Frames reserve space inside the tile; content, controls
and scrollbars use that inset. Small tiles omit frames to retain usable content,
including the preview's additional title row.

The updated focused theme checks passed (`build/ashen-borders/solid-focused-final.log`
and `.exit`). They check frame edges in Preview and the saved demo workspace,
tab switching, compact/large resizing and the small-preview boundary. The harness
accepts its normalized UTF-8 box glyphs or the equivalent DEC ACS bytes.

A focused native PTY probe passed directly and through an isolated tmux server:
Console input, Continue/Pause, compact/large resizing and owned-session cleanup.
Its source, configuration and logs are under `build/ashen-borders/`, including
`live-probe.c`, `live-probe.log` and `live-probe-tmux.log` with exit records.
An exploratory invocation of the unchanged general native TUI harness with this
palette stopped at its fixed unframed lower-title column assumption; that log is
retained as `live-native.log`. No assertions in that harness were changed.
The initial probe input synchronization and ASCII glyph expectations were also
corrected; their earlier logs are retained in the same directory.

The baselines under `build/ashen-borders-ci-20261105/` and
`build/ashen-borders-final-20261105/` were interrupted, exit 130, while the preview
boundary and solid line drawing were being corrected. They are not passing
baseline evidence. No physical target operations were performed.


### Solid scrollbars and anchored dropdowns

Scrollbar rendering now uses background-filled tracks and proportional thumbs
throughout workspace views, previews, Keybinds, installed scripts and theme
selection. Monochrome retains line-drawing tracks and reverse-video thumbs.
Theme and Variant dropdowns are attached to their fields, show at most eight
choices and open upward when needed. Existing selection, Preview/Save and
independent scrolling semantics remain intact.

The complete fresh fortified host baseline passed, exit 0:

```sh
TERM=xterm-256color make BUILD_DIR=build/tui-controls-ci-20261105 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

This includes native GDB, direct-terminal and isolated tmux coverage, local
remote-server sessions and offline OpenOCD checks. The host/toolchain matches the
theme-expansion run above. The command, environment, full log and exit record are
in `build/tui-controls-ci-20261105/`; `verification.json` confirms that all 187
tested inputs remained unchanged during the run. These are local results, not a
hosted Ubuntu CI result.

Focused checks passed for all 66 previews, ACS edges/corners, both scrollbar
axes, overflow removal, track paging, thumb dragging, anchored placement,
current-item highlighting, upward opening, outside-click dismissal and resize.
Additional PTY probes passed directly and through tmux for dropdown dragging,
undersize recovery and Preview, plus live native Console input, Continue/Pause,
Ashen high-contrast resizing and cleanup. Their sources, configuration, logs and
exit records are under `build/tui-controls/` and `build/ashen-borders/`.

`make analyze` passed, all 85 test sources compiled with fortification, and the
normal build passed. Documentation checks found no broken relative links or
heading anchors. Upstream notice checks matched the added license texts and
confirmed preservation of the original 49 palettes.

Earlier focused failures exposed obsolete glyph assumptions and terminal-harness
synchronization errors; their logs remain under `build/tui-controls/`. The
frame-only baseline in `build/ashen-solid-ci-20261105/` was interrupted, exit 130,
when the rendering review expanded. It is not passing baseline evidence.
No physical target operations were performed. Visual acceptance remains pending.


### Exterior frames and theme-specific scrollbar accents

Ashen high-contrast frames now sit outside the original pane bounds, joining
shared gutters while preserving occupied controls and status text. Switching
themes therefore preserves content capacity and overflow thresholds. Scrollbar
thumbs use family-specific interface accents consistently across views; target
value and status colors are unchanged.

Regression checks compare Source geometry and visible text across all 66 palettes,
and compare both Ashen variants at five terminal sizes. Border checks cover shared
junctions and preservation of control padding. The existing workspace and native
TUI checks also passed with Ashen high-contrast. Focused logs and exit records are
under `build/scrollbar-refinement/`; `make analyze` passed, exit 0, with its result
in `analysis-final.log` and `analysis-final.exit`.

The maintainer completed the fresh fortified host baseline, exit 0:

```sh
TERM=xterm-256color make BUILD_DIR=build/scrollbar-final-20261106T100552Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The full log and exit record are in that build directory. This is local host
evidence, not a hosted CI result. Earlier focused failures and interrupted
baselines remain recorded under `build/scrollbar-refinement/` and
`build/scrollbar-refinement-verified-ci-20261105/`; they are not passing evidence.
No physical target operations were performed. Visual acceptance remains pending.


## Independent column splits and contextual interactions — 2026-11-06

Expanded lower inspectors now share a vertical split with their primary partners.
Each column retains its own preferred height; persistent pane rectangles no longer
overlap. Shared frame junctions derive from visible geometry, and reserved rows
separate pane borders from status and dock controls. Mixed disassembly retains
source text without the repeated path/line prefix; its toolbar owns the Mixed toggle.

Focused layout checks passed, including independent heights, nested trees,
minimum-size clamping, retained preferences, hit testing and non-overlap across
terminal sizes. Renderer checks passed for all eight lower-group combinations,
shared junctions, content preservation and reversed drawing order. Native terminal
checks passed for workspace navigation, both partners' mouse/keyboard focus,
independent height grips, fullscreen restoration, contextual dialogs, backend
updates and mixed-source rendering. Popup and navigation checks also passed
through an isolated tmux server. Logs are under `build/column-splits/`:
`layout-final.log`, `unit.log`, `interaction-0.log`, `interaction-1.log`,
`navigation-tmux.log` and `code-native.log`.

Focused static analysis of `src/layout/layout.c`, `src/tui/render.c` and
`src/tui/app.c` passed; `analysis.log` retains its output. A subsequent layout-only
analysis passed after the narrow-column fallback correction; see
`layout-analysis-final.log` and its exit record.

Earlier full-baseline attempts remain recorded in
`build/column-splits-ci-20261106T160022Z/test-ci.log` and `final-test-ci.log`, both
exit 2. They exposed test assumptions about the former shared status/border row
and startup output remaining visible in the Console tail. The checks now assert
separate frame/status rows and explicitly browse retained Console output; the
original status and process-ID assertions remain. A separate profile check also
exposed the old pane-header offset; its geometry assertions include the reserved
frame row. The interrupted `profiles-final.log` has no completion result and is
not passing evidence.

The final complete fortified host baseline passed, exit 0:

```sh
TERM=xterm-256color make -j1 BUILD_DIR=build/column-splits-ci-20261106T160022Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

This task-specific build directory began empty; subsequent attempts reused the
same fortified flags. The successful run is recorded in `verified-test-ci.log`
and `verified-test-ci.exit` in that directory. `verified-environment.txt` records
Linux x86-64, GCC 16.2.1, GDB 18.1 and tmux 3.8. The input hashes and
`verified-verification.json` confirm that no source, header, test or build inputs
changed during the successful run. It includes native GDB, independent column
interaction, real tmux, local gdbserver and OpenOCD host checks.

These are local host results, not hosted Ubuntu CI or physical-target evidence.
No physical target operations were performed. Visual review with the actual
terminal/font and maintainer acceptance remain pending; see the
[independent column review procedure](testing.md#lower-dock-and-independent-column-splits).


## Mixed disassembly and scrollbar follow-up — 2026-11-06

Terminal reproductions captured a mixed listing losing its source rows after
upward expansion, then decoding zero-filled padding after downward expansion.
A direct GDB comparison also returned a flat instruction list for a mixed request
beginning in `_start`, while a request beginning in `main` returned source wrappers.
The reproduction logs are in `build/disassembly-review/`: `ui-probe.log`,
`gdb-wide-mode5.log` and `gdb-mixed.log`.

Continuous wheel/keyboard scrolling now merges useful cached extensions and
rejects contained windows that cannot extend the requested edge. It stops new
unclassified decoding after an established code boundary unless raw inspection
was explicitly selected; explicit address/page inspection remains available.
Mixed refresh retains the original listing, segments requests at known function
anchors and limits work to 128 decoded instructions. Identical retained
instructions keep their source mappings. Cached Mixed toggles change presentation
without replacing the listing. Header composition and retained column widths
remove stale suffixes and shrinking-field shifts.

Horizontal bars now reserve one blank row before pane controls, with viewport
sizes and mouse hit regions adjusted together. Source coloring classifies whole
tokens before clipping; visible address fragments in Disassembly retain their
color. Rendering paths for Registers, Memory, Stack, Locals/Watches, Call Stack,
Threads, Breakpoints and Console were inspected: uniform row state colors are
independent of horizontal offset, and Memory clips its address/ASCII spans.
This inspection is distinct from visual acceptance of every view.

Focused checks passed under `build/disassembly-review/`:

- `render-verified.log`: source fragments retain exact cell colors, including
  selected rows, keywords, comments, strings and numbers; existing palette,
  scrollbar and frame checks also passed.
- `model-verified.log`: authored MI code-model checks passed.
- `native-verified.log`: real GDB mixed refresh from `_start`, continuous edge
  scrolling, known-code termination and retained instruction identity on toggles;
  existing optimized, stripped, C++ and relocated-source checks also passed.
- `code-tui-verified.log`: real source/disassembly/Console navigation, track
  paging/dragging, blank scrollbar gap, stepping and mixed rows passed.
- `inspectors-final.log`: Memory, Locals/Watches, Stack, context through tmux,
  register editing, and contextual popup checks through tmux passed. Popup checks
  include the color of a partially clipped disassembly address; direct checks
  also passed in `popups-final.log`.

Each final check above has a matching exit record of 0. The earlier
`code-tui-focused.log` failure remains: adding the gap shortened its source
viewport enough to hide the marker the test intended to pan to. Its test terminal
height was increased by one row, preserving the original overflow and marker
assertions; the later complete code-view check passed.

Focused static analysis processed the Code model, renderer and TUI. Its initial
run reported one warning about the adjacent pane-ID and signed-direction
parameters; their distinct roles are now documented at the helper. The corrected
Code-model check passed, exit 0, in `analysis-model-final.log` and its exit record;
`analysis.log` preserves the original diagnostic and the renderer/TUI analysis.

The earlier column-split full baseline applies to the preceding tree. The later
fresh fortified result and maintainer acceptance are recorded in the
[workspace review closeout](#workspace-review-closeout--2026-11-06). No physical
hardware operations were performed by these host checks.


## Workspace closing controls — 2026-11-06

The toolbar now separates Setup, Close Session and Quit with one-cell gaps.
Close Session is the former Session control: its close/confirmation behavior is
unchanged, and Quit remains application-wide. Execution-key hints shorten where
needed to preserve the toolbar row budget. Usage and testing references use the
new label.

Native profile checks passed directly and through isolated tmux, including exact
button coordinates, gap backgrounds and retained pane geometry at widths
80/123/124/152/160 with custom bindings. Navigation and fullscreen checks also
passed. Logs are in `build/toolbar-spacing/focused.log` (direct profile pass,
then an incomplete-redraw timing failure in the new tmux assertion) and
`verified.log` (corrected tmux wait, navigation and fullscreen, exit 0).
The wait now includes the asserted toolbar coordinates and gap colors, preserving
the checks instead of accepting a partially redrawn resized screen.
See the [workspace review closeout](#workspace-review-closeout--2026-11-06) for
the full-baseline result, subsequent toolbar checks and acceptance.


## Workspace review closeout — 2026-11-06

The maintainer accepted the workspace and toolbar corrections. The broader
v0.2.0 workflow review continues; this acceptance does not authorize publication
or extend physical-target validation.

The fresh fortified host baseline passed, exit 0:

```sh
TERM=xterm-256color make -j1 BUILD_DIR=build/ui-final-20261106T202713Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The complete log and exit record are `test-ci.log` and `test-ci.exit` in that
build directory. The log reaches the final real-OpenOCD host check without
hardware access. This covers the contextual menus, independent column layout,
mixed-disassembly and scrollbar corrections preceding the toolbar follow-up.

The Close Session label and toolbar gaps were changed afterward. Their later
native profile, tmux resize, navigation and fullscreen checks passed as recorded
above. The earlier full baseline is not presented as a rerun of that later tree.
These are local host results, not hosted Ubuntu CI results.


## Scrollbar insets and Mixed annotations — 2026-11-08

Mixed source annotations now omit leading spaces and tabs at presentation time;
Source indentation and stored source text remain unchanged. Pane and menu tracks
use a shared one-cell inset. Horizontal track length is independent of the Source
gutter, and popup tracks extend beside pinned footer controls. Thumb geometry and
mouse input use physical track length while paging retains the content viewport.

Focused host checks passed sequentially. Logs and matching `.exit` records are
in `build/scrollbar-insets/`:

- `render-checked.log`: renderer geometry, unequal track/viewport lengths,
  endpoint positions, palette and clipping assertions.
- `code-final.log`: native Code TUI, left-aligned Mixed annotations, source
  navigation, horizontal dragging, colors and resize behavior.
- `pane-menus.log` and `pane-menus-tmux.log`: equal pane-relative horizontal
  insets, popup footer tracks, anchored controls and focus, directly and through
  isolated tmux.
- `workspace-fixed.log`: workspace mouse paging, dragging and layout behavior.
- `other-controls.log`: `test-keybinds`, `test-script-tmux` and `test-stack-tui`.
- `memory.log`: `test-m10-native`, including native Memory TUI behavior.
- `analysis.log`: `make SOURCES='src/tui/app.c src/tui/render.c' analyze`, exit 0.

`workspace.log` preserves an initial failed mouse assertion: after the track
moved inward, the demo body hit region still included its column. Reducing that
region to the actual content width corrected the overlap; the rerun passed.
A prepared zero-row native body also retains its actual height instead of borrowing
a fallback viewport that could draw across controls in a tiny pane.

The complete fresh fortified `test-ci` baseline is left for the maintainer to run.
These focused results do not establish that baseline or hosted Ubuntu CI success.
No hardware operations were performed. Font appearance, final visual review and
acceptance remain pending.


## Shared text-field paste isolation — 2026-11-08

Tabs and newlines in clipboard input previously reached ordinary navigation and
submission handlers. Field capacity was bounded, but the paste could continue in
other fields. Shared bracketed-paste handling now retains the original text-field
identity, converts tabs/line breaks to spaces, ignores other control characters
and discards overflow at the existing field limit. Menu/button pastes are ignored.
Payload decoding bypasses shortcuts and Vim commands; completion restores normal
input. Resize and debugger pumping remain active without per-character redraws.

Focused checks passed, exit 0, with logs and matching exit records under
`build/paste-isolation/`:

- `focused-fixed.log`: `make -j1 test-keybinds`, including the first overflow,
  saved-value, split-delimiter, modal-field and Vim regression checks.
- `tmux.log`: those checks through isolated real tmux.
- `native-final.log`: `./build/test-keybinds-tui` with the normal application and
  `debug-fixture` absolute paths, including the later menu-paste assertion and
  a live Console draft that remains unsubmitted after pasted newlines.
- `native-tmux-final.log`: the same native checks with `TB_KEYBINDS_TEST_TMUX=1`,
  including existing shortcut, context-transfer, editing and terminal cleanup checks.

`focused.log` preserves an initial test-setup failure: the saved-profile assertion
ran with an empty GDB field. The regression now explicitly supplies the required
configuration before testing paste isolation; profile validation was not relaxed.

Focused TUI static analysis passed, exit 0, in `analysis.log`. Documentation
link/anchor checks and the normal build passed in `document-checks-final.log`
and `normal-build.log`.

The complete fortified host baseline remains for the maintainer to run on the
combined scrollbar and paste corrections. No hardware operations were performed;
these local results do not claim hosted CI success or maintainer acceptance.


## Disassembly cache bounds and warning recovery — 2026-11-08

The earlier known-code edge restriction did not cover the complete navigation
lifecycle. Ordinary forward expansion could fall through when the last listing
was unindexed, and cached unknown rows from explicit inspection could bypass the
new-read guard. Reverse recovery also depended on retained listing/anchor state.
After eviction, an unindexed window did not consult available trusted ELF anchors;
reconstruction treated the gap before the retained window as an unfinished scan.
The viewport could therefore remain in unknown rows when navigating upward.

Ordinary expansion now checks current mapping evidence independently of the last
window's indexed flag. Cached extensions must classify their added instructions
as code, including the instruction footprint. Reverse recovery can reconstruct a
bounded known-code prefix from trusted metadata after eviction and join retained
rows across a labeled gap. A long gap does not increase decoding work. Explicit
paging and raw inspection retain their separate behavior.

Classification remains based on the rendered instruction slice. The warning is
not hidden to mask unknown rows: it clears once known instructions fill the
viewport and remains valid where unknown instructions are actually visible.

Regression failures were reproduced before the corresponding corrections:
`regression-before.log` records the unindexed forward-scroll bypass;
`native-recovery-before.log` records failed reverse recovery after dropping cached
listings and anchors; `cached-reentry-before.log` records ordinary expansion
merging unclassified inspection history after returning to known code.
These logs and subsequent results are under `build/code-range-recovery/`.

Final focused checks passed, each with exit 0 and a matching `.exit` record:

- `checked-model.log`: `./build/test-code` with the absolute `fake-mi` path;
  rejected ordinary unknown-range expansion queues no additional request.
- `checked-native.log`: `./build/test-code-native` with the five Code fixtures
  and relocated-source directory. This includes explicit unknown paging, a gap
  exceeding 1 KiB, dropped listing/anchor caches, reverse recovery, visible-slice
  classification, ordinary cached re-entry prevention, raw inspection and an
  unchanged stopped PC, alongside the existing native Code checks.
- `checked-tui.log`: `./build/test-code-tui` with the application, Code and debug
  fixture absolute paths. Both assembly-only and Mixed sequences cover explicit
  unknown paging, ordinary reverse scrolling, warning recovery, repeated edge
  scrolling, return-to-stop and smaller/larger terminal dimensions. Existing
  source, stepping, navigation, colors and popup roundtrip checks also passed.
- `checked-tmux.log`: that complete TUI check through an isolated real tmux
  server, using the recorded `tmux-app` wrapper and `tmux.conf`.
- `analysis.log`: `make SOURCES=src/model/code.c analyze`.

Intermediate TUI setup failures remain in the earlier logs: a narrow pane hid
the expected ELF footer; overlapping cached windows could retain the same first
row; and placing manual browsing before the stepping check changed its starting
state. The final check uses visible headers, preserves classification assertions
and runs the new browsing sequence after the existing stepping check.

The final complete fortified baseline remains for the maintainer to run on this
combined working tree. Earlier full-baseline runs do not cover these corrections.
No hardware operations were performed; local focused results do not establish
hosted CI success, manual acceptance or release authorization.


## Boundary notices and floating session reviews — 2026-11-08

This supersedes the header-warning expectations in the preceding disassembly
entry. Missing verified ELF mapping metadata is not an unsuccessful navigation
attempt. The frontend no longer promotes that classification to an automatic
unknown-code banner on initial display, explicit paging or ordinary browsing.
Mapping evidence remains represented by the existing `ELF:?`/native/user footer.

Start/End notices are now pane-local results of unsuccessful ordinary edge-scroll
attempts on fresh, settled stopped instructions. Reverse scrolling, a changed
viewport, new listing, stale context, page navigation or terminal resize clears
the notice. Mapping classification and its model API remain separate; no mapping
is upgraded, and the earlier cache/reconstruction safeguards remain in place.

Native launch/attach, OpenOCD and existing-server reviews now share centered
floating dialogs over their configuration forms. The compositor retains the
parent field viewport and restores the Review control on Back/Escape. Only the
review's controls receive input. Start/Connect remains explicit; profile editing
stays in configuration. Saved-profile entry receives the same return target.
OpenOCD review warnings wrap at narrow widths, and an empty Symbols field now
explicitly states that source stepping is unavailable.

Focused host checks passed, exit 0, with logs and matching exit records under
`build/session-review-boundaries/`:

- `boundaries-rechecked.log`: complete direct Code TUI, including assembly and
  Mixed notice transitions, explicit paging without an automatic banner, reverse
  dismissal, source navigation and existing stepping checks.
- `boundary-tmux.log`: complete Code TUI through isolated real tmux, including
  both boundary notices, reverse dismissal and resizing with a notice visible.
- `remote-rechecked.log`: `make -j1 test-m15-native`; real gdbserver connection
  review containment, quiet initial display without verified mapping metadata,
  notice after overscroll, reverse dismissal and existing remote lifecycle tests.
- `openocd.log`: `make -j1 test-m16-tui`; floating review, argv paging at 80×20,
  explicit startup and existing host fixture lifecycle/reset-confirmation tests.
  The OpenOCD/MI peers in this check are fixtures, not physical hardware.
- `final-popups.log` and `final-popups-tmux.log`: native review containment,
  outside-click isolation, minimum-size rendering, Escape/Enter focus restoration
  and existing workspace popup behavior directly and through isolated tmux.
- `profile-reviews.log`: `make -j1 test-m13-native`, including actual GDB source
  settings, saved-profile reopening, setup restoration and review workflows.
- `input.log`: `make -j1 test-keybinds`, including paste isolation, Enter/Backspace,
  Vim fields, capture and terminal cleanup.
- `analysis.log`: `make SOURCES=src/tui/app.c analyze`.

Earlier failures remain in the logs. The first new Code TUI setup assumed a
particular opcode prefix after paging; the final test asserts navigation outcomes
instead. The remote notice-dismissal assertion initially used a fixed short pump
interval; it now waits up to a bounded deadline for the same single reverse event
to be rendered, retaining the dismissal assertion. An initial command used a
nonexistent Make target; the recorded passing OpenOCD check uses `test-m16-tui`.

No physical board operations were performed. Final manual acceptance and a fresh
complete fortified host baseline on the combined working tree remain pending;
these focused results do not claim hosted CI success or release authorization.


### Exposed configuration beneath session reviews — 2026-11-08

The previous review compositor retained and painted the configuration, but the
opaque review rectangle completely covered its centered form. The retained page
header and bounded-dialog checks did not detect this presentation failure.
Review width now reserves visible form labels beside the modal through one
shared sizing rule for native launch/attach, OpenOCD and existing-server reviews.
The configuration keeps its position and field viewport; only the review is
constrained. Its paragraphs and OpenOCD arguments wrap to the resulting width.

Focused host evidence is in `build/review-composition/`. The new native exposed-label
assertion fails against the previous implementation (`before.log`). After the fix,
`native.log` and `tmux.log` pass native launch/attach review, retained-label checks,
80×20 resizing, dismissal and the existing workspace popup suite. `openocd.log`
passes `test-m16-tui` with authored offline peers; `remote.log` passes
`test-m15-native` with real GDB/gdbserver. Both assert configuration labels remain
visible outside the review. Builds use `BUILD_DIR=build/session-review-boundaries`
and `CPPFLAGS=-D_FORTIFY_SOURCE=3`, with targets run sequentially using `make -j1`.
Each final test log has a matching zero `.exit` record. No physical target was
exercised. Documentation links/render checks and the normal `make -j1` build
passed. The complete fresh fortified baseline and manual presentation acceptance
remain pending; these focused results do not replace them.


### Session review action spacing — 2026-11-08

OpenOCD review placed its argument paging directly below Start/Back and always
showed Previous on the first page. Paging now occupies a separate row above the
acceptance controls with a blank row between them, and only available directions
are shown. Warning text also has a blank row before paging. Argument capacity is
calculated from these footer positions, retaining at least one readable argument
row at 80×20. Native/remote review action rows retain their horizontal gaps.

Sequential focused host checks passed in `build/review-button-spacing/`:
`test-m16-tui`, `test-popups`, `test-popups-tmux` and `test-m15-native`, using
`make -j1 BUILD_DIR=build/session-review-boundaries CPPFLAGS=-D_FORTIFY_SOURCE=3`.
The OpenOCD check asserts the two-row distance and blank separating cells at
80×20, hides Previous on the first page, and exercises both paging directions.
Its initial test compilation failure from an out-of-scope assertion variable is
retained in `assertion-build-before.log`; the corrected complete check passes.
Final test logs have zero `.exit` records. No hardware was exercised. Normal build
and documentation checks passed. Full fresh baseline and manual acceptance remain
pending.


### Native launch retry after review focus restoration — 2026-11-08

The maintainer-run fortified baseline stopped with exit 2 in `test-native-tui`;
its unchanged full log is
`build/ui-review-final-20261108T161017Z/test-ci.log`. The captured review shows
GDB still set to the deliberately invalid `/nonexistent/gdb` after the retry.
The test used five Tabs after Back, assuming focus returned to Mode. Review
restoration now returns to the invoking Review control, so that sequence never
replaced the GDB field. This was a stale test-navigation assumption, not evidence
that the installed GDB executable was missing.

The retry now selects the invalid GDB field explicitly before replacing its
contents, and additionally asserts that Enter after Back reopens the review.
The spawn-error, retained invalid path, successful real-GDB retry, Console and
terminal-restoration assertions remain intact. No production behavior changed.
The complete `test-native-tui` executable passed directly and with
`TB_CONSOLE_TEST_TMUX=1`, using the fortified baseline binary and fixtures.
Commands, full focused logs and zero exit records are in
`build/native-review-retry/`. The test executable was rebuilt with:

```sh
make -j1 BUILD_DIR=build/ui-review-final-20261108T161017Z \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  build/ui-review-final-20261108T161017Z/test-native-tui
```

Documentation checks, `git diff --check` and normal `make -j1` passed. The failed
baseline remains failed; a complete baseline rerun and acceptance remain pending.


## v0.2.0 release preparation — 2026-11-09

The maintainer reports the workflow/UI adjustments and the numbered user guide
complete, and requests preparation of v0.2.0. The version header is now 0.2.0.
Publication is not implied by local preparation.

Preparation starts from `07bc45807ad2c8dd7953e96fb07fe746d5200b80`, with the
user-guide migration and release metadata in the working tree. Relevant
implementation revisions since v0.1.6 are:

| Scope | Revision |
|---|---|
| Menus and host-local paths | `c3639439db49a1a382c7e39d226a109da9a4b5c0` |
| Themes and controls | `30dca61f5954c083aa35506e6e967467363ed842` |
| Workspace menus and scrolling | `60b8c69cd4e44cc8101fefa338901d6afaddf4c2` |
| Session reviews, disassembly bounds and paste isolation | `07bc45807ad2c8dd7953e96fb07fe746d5200b80` |

### Evidence carried into preparation

The November 8 fortified host baseline in
`build/ui-review-final-20261108T165810Z/test-ci.log` completed with exit 0,
recorded in `test-ci.exit`, after the native review retry correction. It reaches
the final real-OpenOCD host check without hardware initialization. This closes
the earlier failed run at `build/ui-review-final-20261108T161017Z/`; that original
failure and its diagnosis remain preserved above. It is not a run of the later
0.2.0 version header or documentation.

The maintainer reports completion of the final physical regression checks for
STM32/ARM, ESP32-S3/Xtensa and ESP32-C6/RISC-V. No new raw logs, firmware hashes,
probe identifiers, tool versions or capability-specific exclusions accompanied
that report. Earlier board records retain their original provenance and limits;
no hardware operations are performed as part of this local preparation.

### Final local checks and distributions

Environment: Linux 7.2.14-arch1-1 x86-64, glibc 2.44, GCC/G++ 16.2.1,
GDB/gdbserver 18.1, tmux 3.8, clang-tidy 23.1.4 and OpenOCD
0.12.0-01004-g9ea7f3d64-dirty. Exact outputs, commands, input hashes, logs and
exit records are under `build/v020-release-evidence/`.

The fresh complete fortified host baseline passed, exit 0:

```sh
TERM=xterm-256color make -j1 BUILD_DIR=build/v020-release-ci-20261110T003739Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

It covers the current CI Tests target list, including native, tmux, real localhost
remote-server and offline OpenOCD checks. `test-ci-command.json`, `test-ci.log`
and `test-ci.exit` retain the exact run. Frozen hashes in `tested-inputs.json`
and `tested-input-comparison.json` confirm unchanged compiled application/test
inputs; the later packaging-only documentation addition is checked separately.
These are local host results, not hosted Ubuntu CI results.

`make analyze` passed, exit 0, with no unsuppressed project diagnostics. All 86
C test/support sources compiled with strict warnings and `_FORTIFY_SOURCE=3`
in `build/v020-release-compile`, exit 0. The initial compilation command omitted
its alternate BUILD_DIR and failed before compiling; its command/log/exit remain
under `test-compilation-initial*`. The corrected command changed no source/tests.

Documentation checks passed for the twenty numbered tutorial pages and index,
relative links/anchors/images, Markdown fences, Mermaid syntax and shell-example
syntax. The obsolete usage guide is removed; historical evidence retains its
original filename mentions. Public references point to the permanent tutorial
entry point. Checks and migration coverage are in `build/tutorial-doc-check/`.

The hardened package build passed with a separate packaging index enumerating
reviewed working-tree additions/deletion while preserving repository staging.
This includes every tutorial page in the source archive. The Linux archive now
also bundles all public Markdown documentation, screenshots and its linked CI
reference, preserving relative paths for offline reading. Package commands and
SOURCE_DATE_EPOCH are in `packaging-command.json`.

Candidate checks passed for matching checksums, all 229 source files matching the
working tree, all 21 tutorial files in both archives, offline documentation links,
GPLv3/notices, source checksum in BUILD-INFO.txt and version/help execution outside
the repository. An extracted source build passed independently. ELF inspection
confirmed x86-64 PIE, non-executable stack and full RELRO; executable GLIBC symbol
requirements reach 2.38 on this build host. Runtime shared libraries and terminfo
remain external; older-distribution compatibility is not implied.
Missing packaging arguments/executables and a mismatched executable version were
rejected. Existing CLI, terminal, workspace and real-tmux harnesses passed against
the extracted executable outside the repository, each exit 0. Commands/logs/exit
records are `packaged-test-*`; `packaged-tests.json` identifies the tested binary.

The final archives are rebuilt after this record and the documentation changes:

- `build/dist/v0.2.0/the-bugger-v0.2.0-linux-x86_64.tar.gz`
- `build/dist/v0.2.0/the-bugger-v0.2.0-source.tar.gz`
- `build/dist/v0.2.0/SHA256SUMS`

Final source-content, offline-documentation, checksum and independent-build checks
are recorded in `sealed-package-verification.json` and `sealed-source-build*`.
The sealed executable matches the binary used for the passing packaged tests.
Archive checksums are retained in SHA256SUMS rather than embedded in this source
record. The normal build is also updated to 0.2.0. Rebuild the archives if any
packaged file changes after sealing.

Upload all three files separately. GitHub's two automatic source snapshots do not
replace the Linux binary archive, matching source archive or checksum file. Local
files are not publication evidence; the actual five-asset inventory and uploaded
checksums must be verified after release publication.

Hosted PR checks, maintainer release acceptance and upload/publication verification
remain outstanding. No commit, tag or publication is implied by these local files.

## v0.2.0 publication — 2026-11-10

The maintainer reported publication of
[v0.2.0](https://github.com/gnix0/the-bugger/releases/tag/v0.2.0).
GitHub records publication at **2026-11-10 12:45:08 UTC**, with neither draft nor
prerelease status. The tag resolves to release merge commit
`53044302291673d2174169d83e52cc8f434b87b1`.
Preparation commit `dfa7fef1bc6c52e1e3cd5ad6b1690d0f3a486982` contains the final
tutorial and screenshot changes.

[Release PR #49](https://github.com/gnix0/the-bugger/pull/49) merged `develop`
into `main`. Its release commit has successful hosted
[Tests](https://github.com/gnix0/the-bugger/actions/runs/42817944409/job/129835738901)
and [Static analysis](https://github.com/gnix0/the-bugger/actions/runs/42817944409/job/129835739420)
checks. [Synchronization PR #50](https://github.com/gnix0/the-bugger/pull/50)
merged `main` back into `develop` with merge commit
`58aad37f51dea33b95609161636464d8af232c11`.

The three uploaded files were downloaded and compared with the final local
artifacts. All matched byte-for-byte, and the published SHA256SUMS verified both
archives:

| Uploaded file | SHA-256 |
|---|---|
| `the-bugger-v0.2.0-linux-x86_64.tar.gz` | `416651972c5160e6ccf49fc57fbf38c6d7f89eb59fd2597634007d8c09ab43c1` |
| `the-bugger-v0.2.0-source.tar.gz` | `7e5817aebc55b878df124782cf5ede3225c3ea9badaf5cc135f18bec1c8b5be8` |
| `SHA256SUMS` | `136e0983f741e3c3ae01ed7b5b78419bc4b9b513ac356f6f53050d9eb7d03f1c` |

GitHub also exposes its two automatic source downloads, making five release
assets in total. Both uploaded archives contain all **21 tutorial pages** and
**16 theme screenshots**. These are the final repackaged distributions after the
editorial, C++ and screenshot updates; earlier preparation inventories describe
their original candidates.

Release metadata, downloaded files, checksum comparisons and documentation
inventories are retained in `build/v020-publication-verification/`. The tag
commit and hosted checks are in `release-commit-checks.json`; branch synchronization
is recorded in `build/v020-closeout/synchronization.json`.
This closes the earlier pending publication, hosted-check and synchronization
states. The physical-check provenance and limitations in the preparation record
remain unchanged.

The current-status documentation was not updated in the published source tree:
the roadmap and evidence summary still identified v0.1.6 as latest, and the
changelog used the November 9 preparation date. This documentation follow-up
corrects the working tree to the verified November 10 publication. It changes
no published tag, archive or checksum and does not claim those artifacts contain
the correction.

## F06 workspace organization closeout — 2026-11-10

The maintainer explicitly accepted F06, the workspace information-organization
decision gate, as complete on November 10, 2026. The released tiled workspace
remains the baseline: six root groups, pane-local tabs, splits, resizing,
keyboard/mouse access and compact-terminal navigation. No separate workspace
redesign or prototype is required to complete this gate.

The original v0.2.1 planning target is retained as historical scheduling context;
it does not identify a published v0.2.1 release. This acceptance introduces no
application changes or new test/hardware results. Later inspector gates remain
planned, with F06's organization prerequisite satisfied.

## Terminal and Vim field bindings — 2026-11-10

The unreleased changes add Ctrl+B/F/P/N arrow navigation, Ctrl+K deletion through
the end and Meta+B/F word movement without requiring Vim mode, plus Normal
`dd`/`D`. Saved Ctrl assignments retain precedence, directional assignments use
the corresponding arrows, and content-transfer bindings keep their content-focus
scope. Pending `d` cannot cross other input, focus/page changes, paste or resize.
The user guide and current release/F06 records accompany the implementation.
Maintainer acceptance is pending.

Focused editor and real-terminal checks passed directly and through an isolated
tmux server. Coverage includes persisted field contents, modal submission,
custom Ctrl assignments in ordinary and Vim fields, Console execution shortcuts,
inline Memory drafts, cancellation and terminal cleanup. The isolated server
retains tmux's default prefix; forwarding Ctrl+B requires the normal double prefix.

The complete fresh fortified host baseline passed with exit 0:

```sh
TERM=xterm-256color make BUILD_DIR=build/bindings-ci-20261110T165107Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The run includes existing Enter/Backspace, frame/thread selection, native GDB,
tmux, localhost remote and offline OpenOCD coverage. Its log, command, exit status,
tracked-tree hashes, patch and environment are retained in that build directory.
The host used GCC 16.2.1, GDB/gdbserver 18.1, tmux 3.8 and glibc 2.44.
These are local Linux results, not a new hosted Ubuntu result or physical-board
validation.

Earlier focused failures are retained in `build/bindings-native.log` and
`build/bindings-tmux.log`: the extended harness needed to reload preferences after
temporary saves and forward tmux's Ctrl+B prefix explicitly. Existing application
assertions remain. The interrupted run in `build/bindings-ci-20261110T164744Z/`
was superseded by the complete run above after correcting directional remapping
inside fields and adding its regression check; it is not a passing baseline.

## Direct-color black — 2026-11-10

Reproduced Ashen high-contrast's gray background with the normal binary, saved
high-contrast preferences, `TERM=alacritty`, `COLORTERM=truecolor` and NO_COLOR
absent. The installed direct-color description maps RGB index zero to ANSI
`ESC[40m`; the reported Alacritty configuration defines ANSI black as `#121212`.
The palette's `#000000` values were correct, but checking color-pair numbers alone
did not establish the emitted background.

The normal-binary capture contained 88 ANSI-black background sequences and no
explicit RGB-black sequence before the correction. The corrected capture contains
88 explicit `48;2;0;0;0` background sequences and no ANSI-black sequence while
rendering. Shutdown restores terminal settings and emits the default-color reset.
Captures are retained in `build/ashen-diagnosis/`.

Startup now loads a private copy of affected direct-color descriptions with
explicit RGB foreground/background capabilities. Installed capabilities and
terminal palette slots are preserved; temporary TERMINFO is restored before
debugger/server startup. Capability tests cover standard/extended values,
extended keys and absent/empty/existing TERMINFO. The TUI regression checks
launcher and pane-content black, theme switching and compact resizing directly
and through tmux, alongside RGB-disabled and NO_COLOR fallbacks. The same explicit
black assertion fails against the earlier binary; see `regression-before.log`.
An initial compact check sampled the selected tab surface; the final check locates
Source content instead. The earlier focused logs remain in the diagnosis directory.

The combined bindings/color tree passed the complete fresh fortified host baseline
with exit 0:

```sh
TERM=xterm-256color make BUILD_DIR=build/ashen-rgb-ci-20261110T172834Z CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The full log, command, exit status, environment, tracked-file hashes and patch are
retained in that directory. This covers local native GDB, tmux, localhost remote
and offline OpenOCD integration; it is not new hosted Ubuntu or physical-board
evidence. Maintainer visual review and acceptance remain pending.

## CI portability follow-up — 2026-11-10

The reported hosted LLVM 18 failure identified interchangeable value/width
parameters in terminal-entry serialization. Separate 16-bit and 32-bit writers
remove that ambiguity without suppressing the diagnostic. Local LLVM 23.1.4
reproduced the original warning; the complete `make analyze` check passes after
the correction. Fortified compilation of all C test sources also passes.

The reported hosted GDB 17.1 run failed in the tmux keybinding test while expecting
`marker-exec`. The same failure was reproduced locally with Ubuntu's packaged
tmux 3.6, while the original test passed with local tmux 3.8. Input tracing showed
that tmux 3.6 passed the harness's SS3 End sequence through unchanged; the inner
terminal decoded Escape and left the form. The harness now sends CSI `4~` for End
through tmux, matching its advertised terminal, and retains SS3 End directly.
The field-content assertions and application input handling are unchanged.
The complete keybinding test passes with Ubuntu's tmux binary after the correction.

Failure reproductions, input traces and focused results are retained under
`build/terminal-analysis-fix/`. Analysis, fortified compilation, source-tree
hashes, command and environment records are under
`build/terminal-analysis-ci-20261110T181531Z/`. The fresh full host regression
baseline passed with exit 0, using the extracted Ubuntu tmux binary first in PATH:

```sh
PATH="$PWD/build/terminal-analysis-fix/ubuntu-tmux36/usr/bin:$PATH" TERM=xterm-256color make BUILD_DIR=build/terminal-analysis-ci-20261110T181531Z/regression CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

The run includes native GDB, direct and tmux keybindings, terminal restoration,
color rendering, localhost remote sessions and offline OpenOCD. These checks use
the local Linux host and GDB 18.1; using an Ubuntu-packaged tmux binary does not
establish a passing hosted Ubuntu run. Hosted reruns and maintainer acceptance
remain pending; no physical-target operations were performed.

## Native Symbol Engine research and design — 2026-11-12

### Evidence boundary and retained material

The accepted planning direction is **1A / 2A / 3A / 4A / 5A / 6B / 7A**,
including cancellable Console review, centralized command provenance, safe
retirement while running and close-on-exec for received descriptors. The
[design ledger](native-symbol-engine.md#decision-ledger) and detailed contracts
record architectural acceptance. Production implementation, verification,
physical validation and F07 acceptance remain pending. Acceptance of the current
documentation delivery is a separate review gate.

The studies below were retained before this documentation work under ignored
`build/f07-research-20261111T110301Z/`. They were inspected, not rerun for this
planning delivery. Paths below are relative to that evidence directory. They
identify local raw evidence, not distributed fixtures or available test targets.
These durable summaries preserve the conclusions if local build artifacts are
later removed. Missing raw artifacts would prevent exact reproduction from this
summary alone; no production result may be inferred from that gap.

The execution study records Linux 7.2.14-arch1-1 x86-64, Intel i5-8265U, GCC
16.2.1 (20260810), libdw 0.197 and heaptrack 1.5.0. The native Console/DSO studies
record GDB 18.1. Acquisition probes record Python 3.14.9 on that kernel. Tool
versions and limits belong to their individual studies, not every production
configuration. Research use of Python/libdw/reference utilities adds no runtime
dependency to the accepted project-native C17 design.

### Discovery identity and MI bounds

Duplicate-name studies include header statics, duplicate basenames, relocated
sources, C++ and distinct/repeated DSO loads. In the retained native header-static
case, GDB's symbol discovery returned one `counter` record at the header's source
location, while explicit left/right CU expressions resolved different storage
addresses (`0x404010` and `0x404020`). The duplicate-basename case returned separate
file entries. A name/source summary therefore did not reliably enumerate every
physical definition. Matching a linkage name or descriptive signature likewise
cannot establish exact expression selection.

`duplicates/native-header-statics.summary.json`,
`native-minimal-duplicates.summary.json`, `native-dso-twice.summary.json` and
corresponding `*.commands.mi`/output files preserve these cases. Cross-GDB
ELF-backed studies are offline metadata evidence, not physical target access or
universal GDB-version behavior.

The parser probes retain `parser/bytes.log`, `nodes.log`, `depth.log`,
`standalone-framing.log`, `controller-probe.c` and `peer.py`. The nodes probe
reported a value-count limit error, closed the session, cancelled token 3 and
rejected a subsequent request. This is evidence of current fail-closed behavior,
not implementation of recoverable rejection. The separately accepted
[D04 envelope](native-symbol-engine.md#d04-bounded-mi-rejection-recovery) requires
complete non-tree validation and trustworthy correlation; its future tests must
preserve fatal handling outside that envelope.

### Execution and helper feasibility

`execution-benchmark/run.py` records command vectors of the form
`taskset -c 2,3 <bench> <inproc|helper> <artifact> <scenario> <rounds> <quantum>`.
Benchmark processes used RLIMIT_AS 1 GiB, RLIMIT_CPU 30 seconds, core dumps
disabled and seed 7107; both modes inherited the same two-core affinity.
Corpora included native, STM32, Xtensa, RISC-V, larger native debug files and
malformed variants. Fresh handles/processes were process-cold, not filesystem-cold;
no global cache manipulation was performed.

`execution-benchmark/environment.json`, `corpus.json`, `runs.jsonl`, `raw/` and
`summary.json` retain versions, exact inputs, commands and observations. The
summary records 200 zero exits and five signal-11 in-process crash runs; five
synthetic worker-crash records show the helper parent survived, with five
restart/no-op successes. Helper spawn measurements over 105 samples had median
0.796123 ms and p95 1.083194 ms. Five hard-cancel/reap samples had median
0.200808 ms and p95 0.220487 ms. These are prototype observations, not service
guarantees or production supervision acceptance. Malformed-unit-length decoding
also produced explicit first-scan errors; opening alone did not validate units.

The experiment used reference decoding, simplified transport and bounded scan
scenarios. It did not measure the final native decoder, production protocol,
all acquisition stalls, index reconstruction, multi-pane contention or actual
TUI responsiveness. These limitations motivate the helper boundary and later
production measurement rather than selecting benchmark assumptions as limits.

### Acquisition and transport primitives

`acquisition-research/primitive-results.json` records an open descriptor retaining
old bytes after path replacement while still allowing mutation of its inode.
A controlled source transition `AA → BA → BB` produced copied bytes `AB`, which
never existed as a whole source state. Stat checks detected this controlled
mutation; this does not prove all concurrent mutations detectable. An unlinked
private file remained reopenable writable through same-UID `/proc` access.
Read-only transfer alone therefore does not prove all writers relinquished.

Full-file reflink returned ENOTSUP on the examined ext4/tmpfs configurations;
no reflink-capable filesystem was available. Sealed memfd rejected tested writes,
resize and writable shared mapping, but memfd remains deferred. Lease probes
observed break signaling and writer blocking until release, and rejected an
existing writer/writable mapping or foreign ownership in the examined cases.
Filesystem exhaustion and forced lease expiration were not tested. An initial
redundant lease-removal cleanup error was corrected in the probe and preserved
as `pilot_correction`; it is not production validation.

`acquisition-research/copy-reference-results.json` retains complete copy/hash
comparisons against input manifests for private ext4 and memfd. Reported hashes
matched and source stats were unchanged; neither observation proves atomic
source coherence. The accepted design distinguishes frozen bytes from coherent
acquisition and requires project-owned streaming SHA-256 plus byte equality for
backing sharing. No production hash implementation was tested here.

`resource-research/ipc-primitive-results.json` records nonblocking socket probes:
a 262,144-byte stream send transferred only 219,264 bytes with the examined
212,992-byte send buffer; seqpacket rejected that size with EMSGSIZE. Short
seqpacket receive truncated while stream receive did not. Descriptor transfer
with close-on-exec succeeded in the probe. `ancillary-framing-probes.json` retains
additional framing observations. These OS probes did not implement the accepted
header/payload/descriptor-trailer state machine or establish its timing/cleanup
correctness. Fragmentation, strict association and all received-FD hygiene remain
production obligations.

### Bounded representation study

`representation-benchmark/validated-summary.json` records **2,709 validated
cases**, with independent size/peak formula checks across three runs. The
retained `validate-results.py` checks `results-1.jsonl` through `results-3.jsonl`
and SHA-256-identified `inputs.json`/name streams. Allocation-site fault matrices
reported clean failure, unchanged old windows, exact-peak success and rejection
at peak-minus-one/zero budgets.

The experiment assumed **128 opaque metadata bytes per row**; this is not an
accepted production identity/evidence schema. It counted requested payload
allocations but excluded instrumentation headers, allocator internals, retained
fixture inputs and RSS. ELF reference names were raw names; source relationships
and multiple-name/path scenarios were synthetic. Timing covered warm allocation,
materialization, encoding, copying and decoding, not socket latency or the TUI
loop. Whole sender/receiver payloads, helper staging and candidate overlap were
included conservatively. The study supports bounded summaries and transactional
publication; actual decoder/index/cache/evidence/schema sizing remains SE10.

### Scalar metadata and bounded native traffic

`metadata-contract-research/scalar-fixtures/build-results.json` records compiler
argv, versions, input hashes and reference commands such as `readelf -h -A -SW`,
`readelf -sW` and `readelf --debug-dump=info`. `build_study.py` used debug C17/C++17
freestanding fixtures, DWARF 5, ordinary and short enums, and a big-endian ARM
variant. `study-summary.json` records 16 ELF artifacts totaling 175,412 bytes,
1,171 checks and zero failed checks. Profiles include native, ARM, STM32, Xtensa
and RISC-V toolchains; cross-GDB projections were offline ELF-backed only.

Native RSP traces compared explicit `-data-read-memory-bytes` requests with
varobject projection. For example, the retained native-C command stream includes
`-data-read-memory-bytes 0x403064 4` and a typed `-var-create` projection at that
address. These are historical research requests, not an approved native Watch
implementation path. The native-C operation trace counted 96 read packets/
574 requested bytes and zero outside-object requests; baseline traffic was
85 packets/13,082 bytes. Native C++ and short-enum operation traces likewise
reported no outside-object requests. Baseline and operation traffic are distinct.

Known initialized values were examined without runtime floating arithmetic or
broad NaN-payload/signaling coverage. Arbitrary boolean patterns were unsigned
char objects, never read as bool. Float layout evidence combined macros, emitted
bytes and references, not size alone. There is no complete production native
formatter, universal target representation proof, write-envelope validation,
physical embedded access or real-loaded-image correspondence proof. MI/RSP
request envelopes prove no bus width, transaction count or MMIO safety. Direct
local scalar decoding, precision-specific edits and explicit verification still
require their own implementation and acceptance.

### DSO breakpoint lifecycle

`dso-breakpoint-lifecycle-20261111T222941Z/final-summary.json` retains GDB 18.1,
GCC 16.2.1, three compiled ELF artifacts, 56 completed fixture runs, 32
production-configuration research cases and one pilot fixture run. The term
“production configuration” identifies the examined debugger settings, not
production subsystem acceptance. Default observations were async off, non-stop
off, stop-on-solib-events zero and always-inserted off; the matrix also explicitly
set async/all-stop and relevant insertion/event settings.

`*.commands.mi`, `*.mi`, inferior output and `run*.py` preserve reload/address-reuse,
symbolic/numeric and software/hardware cases. At reused addresses an original
numeric hardware breakpoint could hit a replacement DSO. Some numeric software
cases produced insertion warnings without a stop. Explicit event-stop retirement
avoided the examined replacement hits; an unload catchpoint sufficed in examined
hardware cases but not software cases. Ordinary symbolic behavior does not
establish exact-address lifetime safety.

Research retirement deliberately issued Disable then Continue. It does not
select automatic production resume/reinstallation. Global library-event barriers
introduce additional stops and need qualified supported-profile behavior. The
pilot timeout and explicit thread-state query used to interpret warning/prompt
behavior remain limitations. Only native Linux ptrace, a single-threaded loader,
controlled DSOs and GDB 18.1 were tested. CPU debug-register tests prove no
embedded probe/bus behavior. Other GDB versions, multithreaded loaders and remote
profiles remain unverified.

### Console requalification study and subsequent decision

The original `console-requalification-20261112/summary.json` status is
**“bounded research completed; fallback not approved”**. It records 12 bounded
native Linux x86-64 GDB 18.1 MI3 async-on/all-stop sessions with owned,
single-threaded fixture processes and no new ELF artifacts. All recorded GDB
children reaped with zero status and owned inferiors exited without forced kill.
`study.py`, `run_cli_hooks.py`, `results.json`, `cli-hook-extension/results.json`
and command/output streams retain configuration and observations. Session bounds
included 512 KiB captured output and 15 seconds per peer.

The command stream set `-gdb-set mi-async on`, `-gdb-set non-stop off`,
`-gdb-set auto-load off` and `-gdb-set stop-on-solib-events 1` before relevant
operations. Retained callbacks could turn library-stop protection off during
Continue and restore it at stops; preflight setting checks still reported one
without `cmd-param-changed`. Examined software cases reproduced unloaded-address
insertion failure and hardware cases hit replacement DSOs. Explicit Python
callbacks were not listed as auto-loaded scripts; the examined registry exposed
connect/disconnect without complete callback enumeration. Plain CLI hooks could
resume past frontend stop barriers, including without a Python requirement.

Present settings, auto-load checks, breakpoint listings and notification-only
monitoring therefore did not establish generic same-process requalification.
Clearing known hooks cannot prove absence of arbitrary retained execution and
must not damage unrelated user state. Deferred Python threads/post-event behavior
and breakpoint command lists were examined in documentation, not executed in this
study. The hook fixture's auto-continue/hit counts differ from explicit wrong-hit
stops in callback runs. A hook-stop program-not-running error at exit remains
recorded. These are counterexamples to examined mechanisms, not a proof that
every future GDB mechanism is impossible.

Subsequent architectural approval selected **5A**: explicit cancellable review,
proven-owned retirement before transmission, irreversible disqualification for
arbitrary Console authorization even with zero installations, and a fresh
frontend-configured GDB process for renewed eligibility. The final clarifications
require shared provenance-aware command dispatch and confirmed safe running-state
retirement or refusal without implicit target control. This later approval does
not rewrite the study status or establish production implementation/qualification.
Other GDB versions, cross-GDB live sessions, remote and physical targets were not
tested by this Console study.

### Remaining acceptance work

The [implementation gates](native-symbol-engine.md#implementation-gates-and-dependencies)
and [consumer/safety matrix](native-symbol-engine.md#acceptance-matrix) remain
unrun for production code. Actual decoder/index/cache/schema measurements must
set outstanding numeric limits, including replacement/construction peaks.
Supported remote profiles and physical STM32/ARM, ESP32/Xtensa and
ESP32/RISC-V evidence remain separate. No research result changes UNVERIFIED to
PASS for those boundaries or completes F07.

### Documentation delivery checks

On `chore/subsystems_planning`, the planning working tree changes only
`docs/native-symbol-engine.md`, `docs/native-subsystems.md`, `docs/roadmap.md`,
`docs/requirements.md`, `docs/architecture.md`, `docs/testing.md` and this record.
No production code, tracked tests, build configuration, dependency or prototype
was added or changed.

- `python3 build/native-symbol-planning-20261112/check_docs.py`: PASS. All 38
  new/changed local links and anchors resolve; the seven-file scope, preserved
  F IDs, D04/SE01–SE16/F07 gates, key accepted limits and existing Make targets
  were checked. Research counts/status agree with retained JSON summaries.
  Log: `build/native-symbol-planning-20261112/checks.log`.
- `git diff --check`: PASS. New document whitespace was checked separately as
  part of the documentation review because the documents are initially untracked.
- `make`: PASS, exit 0; normal `build/the-bugger` rebuilt with the existing C17
  strict-warning configuration. Log: `build/native-symbol-planning-20261112/make.log`.

Contract review covered identity/ownership, cancellation, failure/invalidation,
configurable policy units/enforcement/exhaustion, gate dependencies and the four
final clarifications. Future subsystem candidates remain research/design tasks.
No application test matrix, research rerun, hosted CI or physical check was
performed for this documentation-only delivery. Production gates remain planned;
documentation acceptance is pending maintainer review.

### Resource-policy clarification and research retention — 2026-11-12

Maintainer review accepted the architectural baseline without reopening the
design, requesting a resource-configuration clarification and preservation of
the raw research for future fixture work. The resource policy now distinguishes
startup-configurable operational budgets, fixed representation maxima, per-pane
operation invariants and limits awaiting SE10. Existing backing-admission
configurability is retained; operational configuration cannot raise fixed
representation maxima. No numerical limit or implementation scope changed.

The original research remains under `build/f07-research-20261111T110301Z/`.
A separate ignored local archive now preserves it outside normal build cleanup:
`.research-archive/f07-research-20261111T110301Z.tar.gz`, with sibling
`.manifest.json` and `.SHA256SUMS` files. All 2,219 regular files were verified
against the source by length and SHA-256 while reading the completed archive.
The archive is 15,981,139 bytes; its SHA-256 is
`0b059e69feee664d679543bd5604f001ac19e0e91cb68f7d197add6899cd6ce5`.
It is neither a distributed test fixture nor an off-device backup. Future
implementation gates still require maintained fixtures and fresh evidence.

The documentation checker and `git diff --check` passed again after clarification;
normal `make` also passed. The seven-document delivery scope is unchanged. No
research, application regression matrix or physical validation was rerun.

## SE01 — bounded symbol primitives — 2026-11-19

Implemented independent C17 checked readers, physical record coordinates and
streaming SHA-256 under `src/symbol/`, with matching internal headers. The readers
borrow immutable bounded input, decode explicit byte order and preserve cursor/
outputs on failure. Record equality compares admitted content handles and exact
kind/section/unit/record coordinates; shape validity is not metadata evidence.
SHA-256 requires the expected complete byte count at finalization and prevents
publication after input/length failure. These components allocate no heap storage
and perform no file, helper or debugger I/O.

`test-symbol-primitives` and `test-sha256` are included in `test`/`test-ci`.
There is no artifact manager, helper, ELF/DWARF decoder, Symbols UI, runtime
binding or live-action implementation in this gate. D04 and SE02 onward remain
separate work; SE01 does not complete F07 or establish physical acceptance.

### Configuration and focused evidence

Host: Linux 7.3.4-arch1-2 x86-64, glibc 2.44, GCC 16.2.1 (20260810),
Clang/clang-tidy 23.1.5, GDB/gdbserver 18.1, tmux 3.8 and OpenOCD
0.12.0-01004-g9ea7f3d64-dirty. Library versions: ncursesw 6.6.20251230,
libelf 0.197 and json-c 0.19. Logs, environment, source hashes and command
records are under `build/se01-evidence-20261119/`.

- `make BUILD_DIR=build/se01-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3
  test-symbol-primitives test-sha256`: PASS, exit 0 (`focused-final.log`).
  Covers checked arithmetic, integer widths/endianness/signed bounds, truncated
  LEB128 prefixes, overflow, nonminimal values, bounded strings/slices, distinct
  coordinates, SHA-256 vectors/fragmentation/padding and poisoned-stream failures.
- `clang-tidy src/symbol/reader.c src/symbol/identity.c src/symbol/sha256.c
  --checks='-*,clang-analyzer-*,bugprone-*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling'
  --warnings-as-errors='*' -- -Iinclude -std=c17 -Wall -Wextra -Wpedantic -Werror`:
  PASS, exit 0 (`analysis-final.log`). The initial `analysis.log` retains unsigned
  operand and multiplication-width diagnostics; explicit unsigned shifts/masks
  and widened multiplication resolved them without suppressing checks.
- `make CC=clang BUILD_DIR=build/se01-sanitize-20261119
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer'
  LDFLAGS='-fsanitize=address,undefined' test-symbol-primitives test-sha256`:
  PASS outside the sandbox, exit 0 (`sanitize-final.log`). The earlier sandbox
  attempt stopped at LeakSanitizer's process-inspection restriction
  (`sanitize.log`); that failure is preserved, not counted as success.

Object-reference inspection found only compiler stack protection and libc copying,
with no allocator, file or debugger dependencies (`symbol-undefined-references.log`).
Algorithm/vector references and reproducible focused commands are in
[primitive testing](testing.md#symbol-engine-primitives-se01). The vectors are
correctness evidence, not cryptographic certification. Source input lifetime,
semantic validation, acquisition coherence, admitted handle allocation and
runtime authority remain responsibilities of later layers.

### Host regression and integration boundary

The initial sandboxed fortified baseline in `build/se01-ci-20261119` stopped
at `test-registers-native`: GDB reported fixture startup exit 127. Its full log
and exit 2 are preserved as `test-ci.log` and `test-ci.exit`. The fresh unrestricted
baseline in `build/se01-ci-unrestricted-20261119` then passed, exit 0
(`test-ci-unrestricted.log`). It included actual native/attach, terminal/tmux,
localhost remote and offline OpenOCD checks, without physical target access.

Supplementary deterministic cross-checks (`check_reference.py`, `reference.log`,
seed 7107) compared 20,512 signed/unsigned LEB128 decodes with an independent
arbitrary-precision reference, and 1,025 binary SHA-256 messages with random
fragmentation against Python `hashlib`: PASS. This local cross-check is additional
evidence; the maintained C vectors and failure tests remain in the host baseline.

The final reviewed source tree passed the complete baseline in another unused
build directory:

```sh
TERM=xterm-256color make BUILD_DIR=build/se01-ci-final-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

Result: PASS, exit 0 (`test-ci-final.log`, `test-ci-final.exit`).
`final-tested-files.json` records source hashes and `baseline-final-command.json`
records the invocation/environment. Production sources, test sources and Makefile
were checked unchanged against that manifest after completion. This is local
Linux host success, not hosted Ubuntu CI or physical ARM/Xtensa/RISC-V evidence.
The earlier successful unrestricted run preceded final formatting/comment review;
the final run covers the reviewed tree. Existing assertions remained intact.

Documentation links, new-source whitespace/line limits and `git diff --check`
passed. Normal `make` also passed and updated `build/the-bugger`
(`normal-make.log`). SE01 is implemented and locally verified; integration review
remains pending. Hosted checks and later subsystem/consumer/physical acceptance
remain separate gates.

## SE02 transport and scheduling components — 2026-11-19

This partial SE02 implementation adds standalone IPC, allocation-accounting and
cooperative-scheduling components. It does not yet connect them to the frontend,
start a production helper, acquire artifacts or issue debugger operations.
Supervision and integration remain pending; these observations do not establish
SE02 completion or F07 acceptance.

The local Linux x86-64 configuration used GCC 16, GDB 18.1, the installed ncurses,
libelf and json-c development libraries, and `TERM=xterm-256color` for terminal
regressions. Exact compiler/debugger versions and the kernel are retained in
`build/se02-evidence-20261119/environment.txt`. Evidence artifacts remain ignored
local files; maintained tests and reproduction commands are in the repository.

### Component observations

```sh
make BUILD_DIR=build/se02-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-wire test-symbol-schedule
```

PASS, exit 0 (`components-focused.log`). Wire tests exercised one-byte transfer
fragmentation, empty and maximum payloads, adjacent descriptor-bearing frames,
borrowed/completed ownership, exact receive boundaries, close-on-exec, malformed
ancillary data, descriptor rejection/cleanup, partial EOF, interrupted calls,
allocation faults and aggregate exhaustion. Scheduler tests exercised separate
consumer interests, stale attachments, cancellation at saturation, retained
completions/backpressure, monotonic progress and construction service during
sustained interactive arrivals. Exact/one-over account limits, `SIZE_MAX`,
underflow and failed-allocation rollback passed. See
[maintained coverage](testing.md#symbol-engine-transport-and-scheduling-se02-partial)
for the boundary of these checks.

```sh
make CC=clang BUILD_DIR=build/se02-sanitize-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-wire test-symbol-schedule
make analyze
```

Focused Clang AddressSanitizer/UndefinedBehaviorSanitizer checks passed, exit 0
(`components-sanitize.log`). The full configured production static-analysis
command passed, exit 0 (`full-analysis.log`, `full-analysis.exit`); focused
analysis also passed (`components-analysis.log`). No existing test assertions or
fixtures were changed.

The earlier baseline log `full-ci.log` records an intentionally interrupted run
(exit 143), stopped while finalizing allocation-failure coverage. It is not a
passing baseline. The final source manifest is `tested-files.json`; process
supervision developed subsequently is outside this component evidence.

### Host regression and remaining integration

```sh
TERM=xterm-256color make BUILD_DIR=build/se02-ci-final-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

PASS, exit 0 (`full-ci-final.log`, `full-ci-final.exit`). This included the new
component suites, existing native GDB and attach checks, terminal/tmux tests,
localhost remote integration and actual offline OpenOCD script/cleanup checks.
It exercised no physical target. This is local host success, not hosted Ubuntu
CI or ARM/Xtensa/RISC-V qualification.

Final review changed only declaration alignment in the scheduler source/header;
`final-alignment.json` records those differences against the tested source
hashes. Focused fortified checks rebuilt those files and passed afterward.
Normal `make` passed and updated `build/the-bugger` (`normal-make.log`).
Documentation checks found 215 local references with no missing targets/anchors
(`document-links.log`); new-source width/whitespace and `git diff --check` passed.

Remaining SE02 work includes the production helper entry point, process
supervisor, parent-enforced startup/queue/operation/progress deadlines,
cancellation escalation, confirmed reaping and frontend event-loop integration.
The standalone process work begun next is not covered by this baseline.
No worker-failure, artifact or consumer acceptance is inferred from these tests.

## SE02 supervised helper integration — 2026-11-19

The execution foundation now connects the bounded transport and scheduler to a
lazy frontend-owned supervisor and private early worker entry. It adds no artifact
acquisition or native discovery; artifact/decoder operation IDs currently produce
Unsupported. D04, acquisition, semantic validation, publication, live actions and
F07 acceptance retain their independent gates.

The local Linux x86-64 host used kernel 7.3.4, glibc 2.44, GCC 16.2.1 and GDB 18.1;
exact compiler/debugger versions are in
`build/se02-evidence-20261119/runtime-environment.txt`. The initial process profile
requires Linux pidfd and `close_range` support, default SIGCHLD disposition and
exclusive child reaping. Unsupported conditions disable helper eligibility while
preserving ordinary GDB workflows. This evidence does not qualify other kernels,
filesystems, remote servers or physical targets.

### Focused process and protocol observations

```sh
make BUILD_DIR=build/se02-runtime-focused-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-wire test-symbol-schedule \
  test-symbol-process test-symbol-helper test-symbol-helper-native
```

PASS, exit 0 (`runtime-focused-final.log`, `runtime-focused-final.exit`).
Maintained [helper coverage](testing.md#supervised-symbol-engine-helper-se02)
includes:

- Descriptor isolation with inherited and closed standard descriptors;
  asynchronous exec failure; parent ownership while exec is deliberately blocked.
- Read-only/close-on-exec descriptor framing and complete cleanup; allocation-free
  small control messages when the shared account has no free capacity.
- Shared interests surviving creator cancellation, replacement queries, dispatch
  order differing from admission order, saturation and independent publication.
- Nested-account ceilings and rollback across frontend/IPC ownership; retained
  capacities and worker/scheduler bookkeeping remain charged.
- Deterministic startup, queue, ready/heavy absolute, no-progress and cancellation
  boundaries. Heartbeats and buffered old progress cannot extend deadlines;
  future timestamps and mismatched context/process generations are rejected.
- TERM/KILL escalation, delayed acknowledgement/reap, unavailable ownership and
  explicit restart; no replacement before confirmed reap.
- Completed payload retention across helper death and allocation failure without
  exposing a partial candidate.

The worker is started through the actual application executable in the focused
suite. Fault peers and the harness clock file exercise failure contracts; they
are neither ELF/DWARF producers nor target emulators. No metadata semantics or
artifact coherence is inferred from their payloads.

The native isolation suite started actual GDB without an inferior, crashed a
separately supervised helper, and confirmed that the same GDB process still
answered `-list-features` through structured MI. Both processes were closed and
reaped. This establishes the tested process boundary, not live symbol binding,
remote traffic envelopes or physical bus behavior.

### Analysis and failure-injection follow-up

```sh
make CC=clang BUILD_DIR=build/se02-runtime-sanitize-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-wire test-symbol-schedule test-symbol-process test-symbol-helper
make analyze
```

Focused AddressSanitizer/UndefinedBehaviorSanitizer checks passed, exit 0
(`runtime-sanitize-final.log`, `runtime-sanitize-final.exit`). Final configured
production static analysis passed, exit 0 (`runtime-full-analysis-final.log`,
`runtime-full-analysis-final.exit`).

Initial full analysis diagnosed intentional pointer-size bookkeeping expressions;
frontend ownership was grouped into one explicitly accounted struct instead
(`runtime-full-analysis-initial.log`, exit 2). A transient identifier substitution
error during that grouping was caught by compilation and corrected before the
final focused run (`runtime-grouping-initial.log`, exit 2). Existing application
assertions and fixtures were preserved.

The transport quota fixture now uses a Request frame to keep its ordinary
allocation-exhaustion assertion. Small Result/control payloads instead use their
already-accounted inline capacity; separate tests prove those control messages
remain available at exhaustion. No quota assertion was waived.

The complete regression command, environment and source hashes are retained in
`runtime-baseline-command.json` and `runtime-tested-files.json`. Final regression
results and the normal build are recorded after completion below.

### Complete host regression

```sh
TERM=xterm-256color make BUILD_DIR=build/se02-runtime-ci-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
```

PASS, exit 0 (`runtime-test-ci.log`, `runtime-test-ci.exit`). This fresh build
included existing native/attach, input/terminal/tmux, localhost remote and offline
OpenOCD suites, plus the new helper/process and actual-GDB isolation checks.
`runtime-tested-files.json` was checked after completion: no implementation,
header, test or Makefile differed from the frozen manifest. This is local host
success, not hosted Ubuntu CI or physical ARM/Xtensa/RISC-V evidence.

Normal `make` passed and updated `build/the-bugger` (`runtime-normal-make.log`,
`runtime-normal-make.exit`). Documentation links and source whitespace/width
checks passed. The helper execution foundation is implemented and locally
verified. Actual artifact operations, decoder behavior, production sizing,
consumer workflows and F07 acceptance remain separate work.


## Symbol Engine admission ledger — 2026-11-19

The first SE03 component implements logical storage admission independently of
filesystem acquisition. Its internal tickets represent reservations, open-context
charges, cached backing and pending cleanup; they do not establish content
identity, byte equality, metadata validity or runtime authority. Acquisition and
helper cleanup integration remain separate work within SE03.

The maintained suite exercises concurrent reservations, exact and one-over file
and aggregate ceilings, independent charges for contexts sharing a backing,
cache reactivation and delayed cleanup. Foreign-ledger and different-size sharing
are rejected. Allocation failure at each ticket allocation and ancestor-budget
exhaustion leave both logical and allocation accounts unchanged. Commit and
cleanup need no new allocation. Zero-byte files still retain counted ownership
and allocation charges; `UINT64_MAX` arithmetic does not wrap.

```sh
make BUILD_DIR=build/se03-ledger-focused-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-admission
make CC=clang BUILD_DIR=build/se03-ledger-sanitize-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-admission
make analyze
```

All passed, exit 0. Logs and exit records are retained under
`build/se03-evidence-20261119/` as `ledger-focused`, `ledger-sanitize` and
`ledger-analysis`; `ledger-environment.txt` records host/tool versions. Configured
analysis covers the production sources including the ledger. These checks do
not exercise acquisition, actual backing deduplication or debugger access.


```sh
TERM=xterm-256color make BUILD_DIR=build/se03-ledger-ci-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make
```

The fresh fortified complete host baseline passed, exit 0 (`ledger-test-ci.log`,
`ledger-test-ci.exit`), including existing native, input/terminal/tmux, localhost
remote and offline OpenOCD coverage. The frozen ledger source manifest
`ledger-tested-files.json` was checked after completion with no differences;
`ledger-commands.json` records the baseline command and environment. The next
acquisition component was developed separately and is not covered by this result.
Normal `make` passed and updated `build/the-bugger` (`ledger-normal-make.log`,
`ledger-normal-make.exit`). Local documentation references and whitespace checks
passed. This is local host verification, not hosted CI, filesystem coherence
qualification, physical validation, SE03 completion or F07 acceptance.


## Symbol Engine byte acquisition component — 2026-11-19

The next SE03 component implements bounded filesystem copying and complete
frozen-byte hashing. It is independently testable and remains disconnected from
the private worker dispatcher and TUI. The worker still returns Unsupported for
artifact operations. This component produces raw retained bytes, with source
coherence unproven; decoder validation and artifact admission remain subsequent
work. Qualified full-file reflink, deduplication and helper cleanup evidence are
not established here.

The maintained local suite uses actual unnamed temporary files on the host's
`/tmp` tmpfs. It verifies exact size grants, copies crossing buffer boundaries,
short/interrupted transfers, source growth/truncation, path replacement,
allocation/storage/read failures and per-stage cancellation. Instrumented reads
check that no supported staging writer remains when frozen-byte hashing begins.
Retained bytes remain unchanged after the source is written. Read-only,
close-on-exec, owner-read protection, descriptor-number reuse after a close error,
resource rollback and descriptor cleanup are checked. Failure while hashing
cannot expose a prefix digest or modify the caller's result.

```sh
make BUILD_DIR=build/se03-acquire-focused-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-acquire test-symbol-admission
make CC=clang BUILD_DIR=build/se03-acquire-sanitize-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-acquire test-symbol-admission
make analyze
```

The focused and sanitizer runs passed, exit 0 (`acquire-focused-final`,
`acquire-sanitize-final` logs/exit records in `build/se03-evidence-20261119/`).
Configured full production analysis passed, exit 0 (`acquire-analysis-initial`).
A preceding component analysis identified swappable parameters and signed flag
operations; these were corrected before the frozen regression source manifest
(`acquire-component-analysis-initial.log`, exit 1). Host/tool versions remain
in `ledger-environment.txt` from this same session.

Unsupported backing filesystem behavior is injected explicitly. Runtime checks
recognize ext4, XFS, Btrfs and tmpfs; recognizing these types is not qualification
of every filesystem/kernel configuration. The separate local feasibility check
`storage-feasibility.json` observed unnamed read-only retention on the build
filesystem and tmpfs. Neither result proves atomic source consistency, persistent
storage durability, reflink behavior or production acquisition performance.


```sh
TERM=xterm-256color make BUILD_DIR=build/se03-acquire-ci-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci
make
```

The fresh fortified complete host baseline passed, exit 0 (`acquire-test-ci.log`,
`acquire-test-ci.exit`). The normal build passed and updated `build/the-bugger`
(`acquire-normal-make.log`, `acquire-normal-make.exit`). The frozen implementation,
header, test-code and Makefile hashes in `acquire-tested-files.json` remained
unchanged. `tests/README.md` received its documentation update afterward; that
non-code difference is recorded in `acquire-manifest-check.json`. Baseline command
and environment are in `acquire-commands.json`. Local documentation references
and whitespace checks passed.

This is local host component/regression evidence, not hosted CI, XFS/Btrfs
qualification, source-coherence proof, supervised acquisition acceptance,
production sizing, physical validation, SE03 completion or F07 acceptance.


## Symbol Engine backing equality component — 2026-11-19

`test-symbol-equal` uses actual unnamed read-only backings to verify complete
positive byte equality, distinct negative results, final-byte differences,
changing service allowances, interrupted/short reads, scoped input failures and
allocation rollback. Instrumentation covers both file reads and comparison work.
A controlled backing-length change after both ranges arrive prevents equality
publication. Cancellation retains the caller's descriptors and releases the
component account. No digest or inode shortcut establishes positive equality.

```sh
make BUILD_DIR=build/se03-equal-focused-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-equal test-symbol-acquire test-symbol-admission
make CC=clang BUILD_DIR=build/se03-equal-sanitize-20261119 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-equal
```

Focused and sanitizer checks passed, exit 0 (`equal-focused-final` and
`equal-sanitize-final` logs/exit records under `build/se03-evidence-20261119/`).
Initial component analysis diagnosed swappable parameters and comparison/flag
expressions; final component analysis passed after correction. Full SE03 host
regression remains pending integration; the preceding acquisition baseline does
not cover this later component. Content ownership, actual deduplication, helper
cleanup and F07 acceptance remain separate work.


## Symbol Engine ownership integration — 2026-11-19

### Helper ownership evidence for acquisition

Separate process-generation and confirmed-reap markers now support pending
acquisition cleanup. Focused helper tests passed, exit 0
(`helper-reap-focused.log`, `helper-reap-focused.exit`), including cooperative
shutdown/restart and a controlled loss of reap ownership after startup. The latter
leaves confirmed-reap evidence unchanged and prevents another start. EOF and
operation failure cannot substitute for owned reap. Frontend result/descriptor
ownership remains independent of this evidence.

The same helper suite passed with Clang AddressSanitizer/UndefinedBehaviorSanitizer
(`helper-reap-sanitize` log/exit, 0); configured component analysis passed
(`helper-reap-analysis`, 0). Commands use `build/se03-helper-focused-20261119` and
`build/se03-helper-sanitize-20261119`, the fortified flags and sanitizer settings
above, with `test-symbol-helper`. Healthy-worker cleanup acknowledgements and
integrated artifact admission remain pending; these markers alone do not complete
SE03 or authorize a charge release while frontend backing remains owned.


### Bounded helper cleanup notifications

A private cleanup acknowledgement now separates operation results from retirement
of worker-owned state and frame descriptors. Notifications retain their job slots
until consumed. Focused checks cover all job slots held by backpressured cleanup,
unsent cancellation, result-before-cleanup delivery, missing acknowledgements and
premature/wrong-context/wrong-revision acknowledgements. Completed result data
survives later channel failure. Invalid or missing acknowledgements require owned
reap before retirement; staged/retained filesystem objects still need their own
cleanup proof and charge release.

`helper-release-focused-final`, `helper-release-sanitize` and
`helper-release-analysis` logs/exit records under `build/se03-evidence-20261119/`
record PASS, exit 0. The focused target is `test-symbol-helper test-symbol-wire`
in `build/se03-release-focused-20261119`; the sanitizer variant uses
`build/se03-release-sanitize-20261119` and the fortified Clang ASan/UBSan flags
above. Component analysis covers helper, worker and wire sources. Actual-GDB
isolation passed, exit 0 (`helper-release-native`, target
`test-symbol-helper-native`), with GDB remaining independently responsive.

The reserved acquisition operation still returns Unsupported; it exercises this
ownership protocol without producing synthetic artifact metadata. Actual helper
acquisition, filesystem-object ownership, deduplication and the complete SE03
regression gate remain pending.

Normal `make` passed and updated `build/the-bugger`
(`helper-release-normal-make`, exit 0). Local documentation references and
whitespace checks passed. Full SE03 regression remains pending integration.


### Retained filesystem namespace component

Named retained storage now has an independently testable helper-side namespace
owner. Local files stay linked until frontend references close, with deletion
performed separately under supervision. Namespace/file identities are storage
ownership guards; they do not replace content identity, byte equality or metadata
validation. The anonymous byte-copy component and frontend admission integration
remain separate work.

`test-symbol-storage` verifies exclusive creation, protected permissions, reader
identity/extent checks, reconstructing helper-local state, replacement refusal,
nonempty-directory refusal, allocation rollback and per-stage cancellation.
Destroying local metadata leaves filesystem cleanup explicit. The same local
backing-type policy is shared with acquisition.

Focused storage, acquisition, admission and equality suites passed, exit 0
(`storage-focused.log`, `storage-focused.exit` under
`build/se03-evidence-20261119/`). Storage/acquisition also passed the fortified
Clang ASan/UBSan checks (`storage-sanitize`, exit 0). Component analysis passed
(`storage-analysis`, exit 0). Commands use `build/se03-storage-focused-20261119`
and `build/se03-storage-sanitize-20261119` with the flags above and targets
`test-symbol-storage test-symbol-acquire`; focused checks additionally include
`test-symbol-admission test-symbol-equal`.

These are actual local filesystem observations, not source-coherence, universal
filesystem, supervised admission or production-performance qualification. Full
SE03 host regression and F07 acceptance remain pending integration.


### Named acquisition and size commitment

The copier now uses an owned named slot instead of anonymous staging. This
integration keeps final potentially blocking deletion in the helper after
frontend descriptors close. Earlier anonymous-file observations above remain
historical component evidence. Acquisition destruction closes only its own
descriptors; the caller retains named-slot ownership and cleanup obligations.

Admission can preallocate unsized ownership before discovery. Such a ticket
cannot commit until assigned the exact offer, including explicit zero. Assignment
reserves the full logical charge without allocating; per-file or aggregate
failure leaves the placeholder unchanged. The helper identifies an empty staging
file before offering its size and writes no data before an exact grant. Reader
identity is checked against that original file before complete frozen-byte hashing.

Focused acquisition/admission/storage/equality checks passed, exit 0
(`retained-acquire-focused` in `build/se03-evidence-20261119/`). They verify empty
staging at the offer, storage identity in the completed result, explicit size
assignment, unchanged quota failures, and unsized/cancelled commitment refusal.
Existing binary-byte, mutation, short/EINTR, failure and descriptor checks remain.
The storage filesystem-profile rejection is now checked at namespace qualification.
Fortified Clang ASan/UBSan passed for acquisition/admission/storage
(`retained-acquire-sanitize`, 0); component analysis passed
(`retained-acquire-analysis`, 0). Build directories are
`build/se03-retain-focused-20261119` and `build/se03-retain-sanitize-20261119`,
using the flags and targets above.

Supervised producer dispatch and the frontend ownership registry remain pending.
This is locally verified component integration, not completed SE03 or F07 acceptance.


### Artifact operation dispatcher component

The helper-side dispatcher now composes namespace, byte-copy, equality and cleanup
components through explicit bounded request schemas. It performs no filesystem
work during creation and validates the complete argument layout before opening a
namespace. Successful acquisition returns the complete extent, storage identity,
digest and a borrowed read-only descriptor; failures expose no candidate payload.

Focused operation/storage/acquisition/admission/equality checks passed, exit 0
(`operation-focused-final` under `build/se03-evidence-20261119/`), using
`build/se03-operation-focused-20261119` with `_FORTIFY_SOURCE=3`. The operation
suite passed fortified Clang ASan/UBSan (`operation-sanitize-final`, 0), using
`build/se03-operation-sanitize-20261119` and the flags above. Component analysis
passed (`operation-analysis-final`, 0). The initial analysis found signed bitwise
flag operations; these were corrected, and the original diagnostic log remains.
Cancellation is checked at 180 acquisition positions, including before a storage
key is available and after a completed descriptor is owned. Cleanup remains an
explicit caller obligation; releasing operation state does not release that duty.

These checks exercise actual local files without GDB or target access. Supervised
producer dispatch, frontend admission integration, full SE03 host regression and
F07 acceptance remain pending.


### Supervised artifact operations

The production helper now dispatches protected storage creation, frozen byte
acquisition, complete backing comparison and explicit cleanup. Acquisition sends
an identified empty-file offer, waits for the exact reserved-size grant, and
reports meaningful bounded progress. Diagnostics preserve operation cause and
storage ownership independently of a usable result. Serialization failure uses
reserved failure framing; no partial candidate is published. All resource jobs
retain cleanup notification ownership until consumed.

Local verification passed, exit 0, with evidence under
`build/se03-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused integration | `make BUILD_DIR=build/se03-dispatch-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-resource test-symbol-helper test-symbol-wire test-symbol-helper-native`; `dispatch-focused-complete-final.log/.exit`. Actual local files, production early helper entry and independent actual GDB. |
| Sanitizers | Fortified Clang ASan/UBSan flags above; `build/se03-dispatch-sanitize-20261119/test-symbol-helper`, then `build/se03-dispatch-sanitize-20261119/test-symbol-resource /home/gnix/developer/the-bugger/build/se03-dispatch-sanitize-20261119/test-symbol-resource`; `dispatch-sanitize-build-final`, `dispatch-sanitize-helper-final`, `dispatch-sanitize-resource-final` log/exit records. The resource harness also executes a controlled worker allocation-failure case. |
| Complete host baseline | `TERM=xterm-256color make BUILD_DIR=build/se03-dispatch-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `dispatch-test-ci.log/.exit`. |
| Static analysis/build | `make analyze` and normal `make`; `dispatch-full-analysis` and `dispatch-normal-make` log/exit records. |

The resource suite checks full logical charges for independent acquisitions,
sharing only after complete comparison and candidate cleanup, quota refusal
without file growth, cancellation with retained cleanup ownership, retained bytes
across worker restart, and staging cleanup after killing and reaping the owned
worker. Publication allocation failure returns no payload or descriptor and keeps
cleanup identity. Fault peers reject duplicate/wrong-context offers and diagnostics,
inconsistent storage identities, and success following a failure diagnostic.

`dispatch-baseline-files.json`, `dispatch-baseline.patch` and the separately
captured new resource test identify the tested tree. The manifest comparison
reported no changes; only this subsequent evidence entry follows those checks.
`dispatch-environment.txt` records host/compiler/GDB versions. Local links and
whitespace checks passed. These are local host results, not hosted Ubuntu CI or
physical validation. Frontend registry/orchestration, complete SE03 acceptance,
qualified reflink/coherence, decoder sizing and F07 consumers remain pending.


### Frontend artifact identities, leases and sharing

The frontend registry now composes admission charges with independently owned
contexts, retained file descriptors and scoped backing comparisons. Identifier
allocation belongs to the frontend across registry replacement; helper restart
neither reissues identities nor invalidates independently retained bytes. Context
closure, storage-capability withdrawal, lease retirement and physical cleanup are
separate transitions. Sharing waits for complete equality and exact duplicate
cleanup; construction/comparison failure cannot publish a candidate.

Local checks passed, exit 0, with logs and exit records under
`build/se03-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused integration | `make BUILD_DIR=build/se03-ownership-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-resource test-symbol-artifact test-symbol-operation test-symbol-helper test-symbol-helper-native`; `ownership-integrated-final`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se03-registry-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `registry-test-ci`. |
| Sanitizers | `make BUILD_DIR=build/se03-registry-sanitize-20261119 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-artifact test-symbol-operation build/se03-registry-sanitize-20261119/test-symbol-resource`, then that resource binary with its own absolute path as argument; `registry-sanitize` and `registry-sanitize-resource`. Both parent and separately executed harness worker are instrumented. |
| Invalid budget, ordinary native debugging | `TB_SYMBOL_FILE_MIB=0 TERM=xterm-256color build/se03-registry-ci-20261119/test-native-tui /home/gnix/developer/the-bugger/build/se03-registry-ci-20261119/the-bugger /home/gnix/developer/the-bugger/build/se03-registry-ci-20261119/debug-fixture`; `registry-invalid-budget-native`. Actual GDB/TUI execution remained usable with the Symbol Engine unavailable. |
| Analysis/build | `make analyze` and normal `make`; `registry-analysis` and `registry-normal-make`. |

Coverage includes 1,024 independent contexts, index-allocation rollback, arbitrary
closure order, registry replacement, identifier exhaustion, descriptor protection,
inspection failure, aggregate refusal without staging growth, and allocation-free
publication. Comparison tests distinguish consumer/request identity from context
revision, retain backing through original-context closure, reject wrong-generation
receipts, and handle cancellation/failure without sharing. Withdrawn storage
correspondence invalidates existing leases and late evidence while preserving
ownership and charges. The production-helper test retains an open artifact across
restart, compares two independent acquisitions, reactivates cached backing only
after duplicate deletion, and cleans the original slot after the last lease.

A rejected storage-filesystem profile can now clean up its identified empty owned
directory; wrong-identity and nonempty cleanup remain refused. Comparison extents
outside the supported signed file-offset range fail as malformed requests.
The original component-analysis diagnostic for an implicit `memcmp` result test
remains in `ownership-analysis-shared`; the comparison was made explicit and the
final complete analysis passed.

`registry-tested-files.json`, `registry-tested.patch` and captured new source/header/
test inputs identify the tested tree; `registry-environment.txt` records versions.
The manifest found no source, test or build changes after the snapshot. Subsequent
architecture/testing wording corrections and this evidence entry are documentation
only. Link and whitespace checks passed. These results are local host evidence,
not hosted Ubuntu CI, physical validation, coherent acquisition qualification or
F07 acceptance. Qualified reflink/coherence profiles, explicit Open workflow,
decoders, sizing and consumers remain unfinished.


### Bounded reflink acquisition — 2026-11-19

Acquisition now attempts a nonzero `FICLONERANGE` covering exactly the granted
extent. Zero-length files bypass cloning. Unsupported cloning resets the owned
staging file before a complete streaming copy; storage exhaustion and other
operational errors fail explicitly. Clone success still requires exact-size and
identity checks, source mutation checks, staging-writer closure and complete
frozen-byte hashing. The retained bytes carry no stronger source-coherence claim.

Local checks passed, exit 0. Logs and exit records are under
`build/se03-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused components/integration | `make BUILD_DIR=build/se03-clone-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-acquire test-symbol-reflink test-symbol-operation test-symbol-artifact test-symbol-resource`; `clone-focused-final`. Helper scheduling and actual GDB isolation also passed in `clone-focused`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se03-clone-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `clone-test-ci`. |
| Sanitizers | `make BUILD_DIR=build/se03-clone-sanitize-20261119 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-acquire test-symbol-reflink test-symbol-operation test-symbol-artifact test-symbol-resource`; `clone-sanitize-final`. The resource binary also passed with its own absolute path as its worker argument, instrumenting the separate harness worker; `clone-sanitize-resource-final`. |
| Analysis/build | `make analyze` and normal `make`; `clone-analysis` and `clone-normal-make`. |

The maintained reflink fixture injects successful, short, interrupted and failed
kernel outcomes, source growth, fallback-reset failure and cancellation. These
emulations test control flow and ownership, not filesystem atomicity. The separate
native probe reported cloning unavailable on this host; complete streaming bytes,
hash and isolation from subsequent source writes passed. No positive reflink
filesystem profile or coherent-source acquisition is qualified by this result.

`clone-final-tested-files.json`, `clone-final-tested.patch` and the captured new
test identify the checked tree; `clone-environment.txt` records tool versions.
Documentation-only changes followed the final snapshot. Link checks covered 229
local references without errors; whitespace checks passed. The preserved original
F07 research archive still matched its recorded SHA-256 checksum.
These are local host results, not hosted CI, physical target validation, SE03
completion or F07 acceptance. Explicit Open workflow, acquisition-profile
qualification, decoders, production sizing and consumers remain outstanding.


### ELF fixed records and table layout — 2026-11-19

The first SE04 component decodes fixed ELF32/64 header, section, program and
symbol records independently of filesystem I/O and IPC. Layout checks resolve
extended counts and section-name indexes without allocating an inventory.
Malformed supported structure and unavailable formats remain distinct; failed
calls leave output unchanged. Raw special-symbol fields confer no storage,
code-location or runtime authority.

Local checks passed, exit 0; logs and exit records are under
`build/se04-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused records and native comparison | `make BUILD_DIR=build/se04-record-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-elf test-symbol-elf-native`; `records-focused-final-tree`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se04-record-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `records-test-ci`. |
| Sanitizers | `make BUILD_DIR=build/se04-record-sanitize-20261119 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-elf test-symbol-elf-native`; `records-sanitize`. |
| Analysis/build | `make analyze` across 47 production source files and normal `make`; `records-analysis` and `records-normal-make`. |

Authored fixtures cover both classes in both byte orders, every truncated record
prefix, extended counts/indexes, overflow, stride changes, NOBITS/NULL behavior
and address-width boundaries. The native comparison agreed with libelf on all
decoded fields in three generated files: 39/37/31 sections, 15/15/11 program
headers and 112/69/31 symbols respectively. The sanitizer executable's larger
symbol table also passed comparison. These are host-file and format observations,
not physical architecture or general compiler/ABI qualification.

Initial strict-compilation and component-analysis diagnostics remain in
`records-focused` and `records-component-analysis`. Test expectation signedness
and extent-argument placement were corrected before the complete baseline;
`records-component-analysis-final` passed as well.
`records-tested-files.json`, `records-tested.patch`, captured new source/header/
test inputs and `records-environment.txt` identify the tested tree and toolchain.
Only documentation changed after that snapshot. Link checks covered 230 local
references without errors; whitespace checks passed.

These results are local host evidence, not hosted CI, physical target validation,
SE04 completion or F07 acceptance. Complete inventories, string/section/symbol
dependencies, extended symbol section-index resolution, helper integration,
DWARF, sizing and consumer acceptance remain outstanding. Existing libelf image
consumers and debugger operations are unchanged.


### Retained-file reads and ELF composition — 2026-11-19

A helper-side scratch reader now borrows exact frozen backing and reserves its
complete owned state against a caller budget. Each step performs one bounded
filesystem operation; partial/interrupted reads cannot expose a prefix. Descriptor
and metadata checks bracket every complete view, retaining the original observed
timestamps across later requests. Destruction releases only scratch ownership;
the descriptor, content lease and physical cleanup remain with their owners.

Local checks passed, exit 0, with logs and exit records under
`build/se04-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused reader/ELF composition | `make BUILD_DIR=build/se04-file-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-file test-symbol-elf test-symbol-elf-native`; `file-focused-final`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se04-file-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `file-test-ci`. |
| Sanitizers | `make BUILD_DIR=build/se04-file-sanitize-20261119 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-file test-symbol-elf test-symbol-elf-native`; `file-sanitize`. |
| Analysis/build | `make analyze` across 48 production source files and normal `make`; `file-analysis` and `file-normal-make`. |

The reader tests cover exact/out-of-range requests, changing read allowances,
allocation failure, partial/EINTR/EOF/error paths, descriptor protection, changed
backing and cancellation. Mutation injection deliberately retains a writer;
these checks do not prove coherence against arbitrary external writers.
The native ELF comparison now obtains each input through logical admission and
private acquisition, then decodes through the retained-file reader. All fields
agreed with libelf for 39/37/31 sections, 15/15/11 program headers and 223/69/31
symbols respectively. The sanitizer executable's 9,554-symbol table also passed.
Reader retirement precedes descriptor close; exact unlink precedes logical
capacity release. Construction accounting returns to baseline after cleanup.

The original signed-bitwise diagnostics remain in `file-component-analysis`;
explicit unsigned flag tests passed in `file-component-analysis-final` before
the complete baseline. `file-tested-files.json`, `file-tested.patch`, captured
new source/header/test inputs and `file-environment.txt` identify the tested tree.
Only documentation changed after that snapshot. Checks covered 231 local links
without errors, and whitespace checks passed.

This is local host and harness-composition evidence, not hosted CI, production
helper integration, coherent-source qualification, hardware validation or F07
acceptance. Section/string/symbol dependency validation, DWARF, sizing and
consumers remain pending. No new startup setting or production cache limit was
introduced; the scratch span is separate from a Symbols result window.


### Complete section directories and names — 2026-11-19

Section-directory construction now validates the implemented section/name scope
before exposing a view. Auxiliary heap sorting yields between bounded actions and
preserves original section order. File-backed overlaps and supported malformed
name dependencies fail explicitly; compressed-name coverage remains unavailable
without interpreting payload bytes. Full name coordinates/lengths survive
scratch boundaries, duplicate strings and substring references.

Local checks passed, exit 0. Logs and exit records are under
`build/se04-evidence-20261119/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused directory/reader/native composition | `make BUILD_DIR=build/se04-sections-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-sections test-symbol-file test-symbol-elf-native`; `sections-focused-final`. Fixed-record checks also passed in `sections-integrated`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se04-sections-ci-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `sections-test-ci`. |
| Sanitizers | `make BUILD_DIR=build/se04-sections-sanitize-20261119 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-sections test-symbol-file test-symbol-elf test-symbol-elf-native`; `sections-sanitize`. |
| Analysis/build | `make analyze` across 49 production source files and normal `make`; `sections-analysis` and `sections-normal-make`. |

Authored fixtures cover both classes and byte orders, long names over 64 KiB,
empty/absent/unsupported/malformed name tables, shuffled offsets, overlaps,
allocation failures, interrupted/short/failed reads and cancellation. A sparse
70,000-section file validates extended counts and complete traversal; a smaller
caller budget refuses construction without a candidate prefix. The fixture's
16 MiB allowance is test configuration, not a production index/cache default.
Read and NUL-scan instrumentation checks each service allowance. Owned allocations
return to baseline, and borrowed descriptors remain valid until owner cleanup.

The admitted native-file comparison now also checks complete directory fields
and full section-name bytes against libelf. Its three generated files contained
39/37/31 sections, 15/15/11 program headers and 244/69/31 symbols; all comparisons
passed. The sanitizer executable's 9,579-symbol table passed as well.
`sections-tested-files.json`, `sections-tested.patch`, captured new source/header/
test inputs and `sections-environment.txt` identify the tested tree. Only
documentation changed after the snapshot. Link checks covered 232 local references
without errors; whitespace checks passed.

These are local host and harness-composition results, not hosted CI, physical
architecture/producer qualification, production helper integration or F07
acceptance. Program semantics, symbol/string dependencies, extended symbol indexes,
other cross-section relationships, DWARF, sizing and consumers remain separate
work. The helper directory owns no independent frontend publication guarantee.


### Complete ELF symbol-table dependencies — 2026-11-20

Selected SYMTAB/DYNSYM construction now checks its string/index dependencies,
reserved null entry, local ordering and ordinary section references before
exposing a complete view. Raw fields, special markers and full name coordinates
remain separate from resolved ordinary section indexes. The directory carries
its captured backing identity into the reader; no pathname is reopened.

Local checks passed, exit 0. Logs and exit records are retained under
`build/se04-evidence-20261120/`, except the earlier focused log noted below:

| Check | Command/configuration and evidence |
|---|---|
| Focused symbols/directory/reader/records/native composition | `make BUILD_DIR=build/se04-symbols-focused-20261119 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-symbols test-symbol-sections test-symbol-file test-symbol-elf test-symbol-elf-native`; `build/se04-evidence-20261119/symbols-focused-final`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se04-symbols-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `symbols-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se04-symbols-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-symbols test-symbol-sections test-symbol-file test-symbol-elf test-symbol-elf-native`; `symbols-sanitize`. |
| Analysis/build | `make analyze` across 50 production source files and normal `make`; `symbols-analysis` and `symbols-normal-make`. |

Authored fixtures cover both classes and byte orders, distinct symbol-table
provenance, empty/long/substring names, malformed dependency links and local/null
ordering, unsupported compression, raw special records and missing/conflicting
extended-index dependencies. A sparse 70,000-section file resolves an extended
ordinary index of `0xfff1` without interpreting it as `SHN_ABS`. Allocation and
budget refusal, cancellation, short/EINTR/EOF/error paths expose no candidate
prefix or leaked ownership. Read/NUL-scan instrumentation checks service allowances.
The 16 MiB fixture budget is not a production cache default.

The native-file comparison checks complete selected inventories and full name
bytes against libelf after admission/acquisition. Its three generated host files
contained 39/37/31 sections, 15/15/11 program headers and 253/69/31 symbols; all
comparisons passed. The sanitizer executable's 9,600 symbols also passed.
The harness retires readers and directory views before closing the descriptor,
then confirms exact backing cleanup and logical capacity release.

Initial component analysis rejected duplicate branches; equivalent failure
conditions were combined before the final checks. Earlier diagnostics remain in
`build/se04-evidence-20261119/`; the corrected component analysis and complete
analysis passed. `symbols-tested-files.json`,
`symbols-tested.patch`, captured source/header/test inputs and
`symbols-environment.txt` identify the tested tree. Only documentation changed
after the snapshot. Link checks covered 233 local references without errors;
whitespace checks passed.

This is local host and harness-composition evidence, not hosted CI, universal
producer/ABI qualification, physical validation, production helper integration or
SE04/F07 acceptance. Remaining program/section semantics, physical record binding,
DWARF, production sizing and consumer integration retain their separate gates.


### Supervised ELF validation and receipt-time progress — 2026-11-20

The helper now validates an explicitly selected retained ELF directory or symbol
table. Complete summaries and dependency diagnostics cross the versioned private
channel; the request acquires no new artifact or target data. Decoder construction
uses a separate shared bounded account. Its production default remains deferred
to SE10; ordinary configuration disables decoder requests before filesystem access.

Local focused checks, sanitizers, static analysis and the complete fresh baseline
passed, exit 0. Logs and exit records are under
`build/se04-helper-evidence-20261120/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused dispatch/transport/helper/ownership | `make BUILD_DIR=build/se04-helper-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-inspect test-symbol-operation test-symbol-helper test-symbol-wire test-symbol-resource`; `focused-final-tree`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se04-helper-verified-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci-verified`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se04-helper-final-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-inspect test-symbol-operation test-symbol-wire test-symbol-helper test-symbol-resource`; `sanitize-final`. |
| Analysis/build | `make analyze` across 50 production source files and normal `make`; `analysis-frozen` and `normal-make`. |

Authored ELF32/64 files in both byte orders exercise directory and distinct
SYMTAB/DYNSYM scopes, malformed headers/names, unsupported compression, selection
bounds and exact backing mismatch. The origin changes after admission without
retargeting frozen content. Cancellation occurs after decoder progress; confirmed
reap permits explicit restart while a parent descriptor remains valid. An 80 KiB
helper decoder allowance refuses combined construction, then admits directory-only
validation after cleanup; 512 KiB exercises full selected scopes. Those allowances
are harness configurations, not production sizing. Exact unlink precedes logical
admission release.

The first analysis rejected adjacent interchangeable budget pointers. A named
budget bundle resolved that interface hazard; the original analysis log remains.
The initial full baseline was stopped for that correction and replaced with the
fresh final directory above. Initial saturation/admission assertions also failed
intermittently; their logs remain, and diagnostic output preserves the helper
state/reason on recurrence. Five helper and ten inspection repetitions passed
before the subsequent timestamp correction; those repetitions alone do not prove
those initial failures resolved.

A controlled receive-time clock test then reproduced a definite protocol rejection:
valid worker progress generated after the pump's initial sample was classified as
future data. `receive-time-repro` records the pre-fix failure. The parent now samples
time after receipt while retaining worker event timestamps for deadline semantics.
The new regression passes alongside existing genuine-future, buffered-progress,
heartbeat and absolute-deadline assertions. The earlier intermittent failures are
consistent with this race, but their logs do not prove that causal attribution.
Five further helper and inspection repetitions passed after the correction.

The next baseline exposed an existing breakpoint-harness race at its stopped-state
assertion. The fixture sends the result before the asynchronous stop; those records
need not arrive in one controller pump. A delayed-stop fixture deterministically
reproduced the failure in `breakpoints-stop-before`. The harness now waits within
a bounded interval for the stop event, preserving the stopped-state assertions.
`breakpoints-stop-after` records the focused pass; production breakpoint behavior
is unchanged. The failed `test-ci-final` log remains; the new verified directory
above supplies the replacement complete baseline. Instrumented breakpoint checks
passed separately in `breakpoints-sanitize`, exit 0.

`verified-tested-files.json`, `verified-tested.patch`, captured source/header/test
inputs and `environment.txt` identify the tested tree. Earlier snapshots remain
with their superseded checks. Only documentation changed afterward. Link checks
covered 234 local references without errors; whitespace checks passed.

This is local host evidence, not hosted CI, physical producer/architecture
qualification, coherent-source proof, frontend evidence publication or F07
acceptance. DWARF, production sizing, discovery and consumer integration remain
separate gates.


### Bounded DWARF unit-header decoding — 2026-11-20

Initial-length and non-split DWARF 4–5 unit-header decoding now uses checked
section-relative extents and fixed prefix bounds. Offset format remains separate
from raw address size. DWARF 4 info headers retain compile-or-partial uncertainty;
unit-body, abbreviation and reference evidence remains unavailable at this layer.

Local focused checks, sanitizers, static analysis and the complete fresh host
baseline passed, exit 0. Logs and exit records are under
`build/se05-evidence-20261120/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused headers/readers | `make BUILD_DIR=build/se05-unit-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-dwarf test-symbol-primitives`; `units-focused`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-unit-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `units-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-unit-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-dwarf test-symbol-primitives`; `units-sanitize`. |
| Analysis/build | `make analyze` across 51 production source files and normal `make`; `units-analysis` and `units-normal-make`. |

Authored prefixes cover both byte orders and offset formats, raw address sizes
1/2/3/4/8/16/255, supported info/type headers and mixed-format contributions.
Every shorter supported-header prefix fails with unchanged outputs. Reserved
length markers, exact and overflowing extents, shortened declarations despite
available following bytes, absent bodies, invalid type offsets and unsupported
versions/unit kinds exercise failure boundaries. A 40-byte stack prefix with an
oversized supplied length passes under sanitizers without inspection beyond the
fixed ceiling. Generic length framing remains distinct from supported unit
validation, including empty or unsupported contributions.

`units-tested-files.json`, `units-tested.patch`, captured source/header/test inputs
and `units-environment.txt` identify the tested tree. Only documentation changed
subsequently. Link checks covered 235 local references without errors; whitespace
checks passed. The primary format references are DWARF 4 and 5, Section 7.5.1,
linked in the architecture; downloaded copies and text extracts remain under
ignored `build/se05-references-20261120/`.

These are local host and authored-format results, not hosted CI, native/embedded
producer qualification, complete unit/DIE validation or SE05/F07 acceptance.
No helper request, discovery, runtime binding or target access was introduced.


### Complete selected DWARF header inventories — 2026-11-20

Selected info/type sections now produce a complete ordered header inventory only
after framing/header checks and exact allocation succeed. A counting pass precedes
reservation and reconstruction. Safely framed unsupported units retain explicit
coverage entries; malformed late contributions expose no prefix. Empty selected
sections still verify their backing descriptor. Unit bodies remain unvalidated.

Local focused checks, sanitizers, static analysis and the complete fresh host
baseline passed, exit 0. Evidence is under
`build/se05-evidence-20261120/`:

| Check | Command/configuration and evidence |
|---|---|
| Focused inventory/headers/native composition | `make BUILD_DIR=build/se05-inventory-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-units test-symbol-dwarf test-symbol-elf-native`; `inventory-composition-initial`. |
| Complete fresh host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-inventory-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `inventory-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-inventory-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-units test-symbol-dwarf test-symbol-elf-native`; `inventory-sanitize`. |
| Analysis/build | `make analyze` across 52 production source files and normal `make`; `inventory-analysis` and `inventory-normal-make`. |

Authored ELF32/64 fixtures in both byte orders cover mixed formats, type headers,
unsupported contributions, empty scopes, malformed framing/headers and compressed
sections. A 70,000-byte contribution skips unvalidated body bytes while retaining
exact next-unit coordinates. A 5,000-unit section exercises complete traversal and
allocation. Fault injection covers all three allocations, budget refusal, cancellation
through construction stages, short/EINTR/EOF/error reads and empty-scope descriptor
replacement. Accounting returns to the retained directory's baseline; borrowed
descriptors remain under their caller's ownership. Read instrumentation checks
each service allowance. The fixture's 2 MiB allowance is not production sizing.

Retained native files produced header inventories of 13/1/1 contributions, all
supported in the tested configurations. ELF comparisons with libelf still passed
for 39/37/31 sections, 15/15/11 program headers and 266/69/31 symbols. Instrumented
composition also produced 13/1/1 units; the sanitizer executable's 9,630 symbols
passed the separate ELF comparison. Unit inventory checks are composition evidence,
not a libdw or independent DWARF grammar comparison.

The initial authored fixture failed because its post-loop ELF width was 12;
resetting it to 8 and bounding the byte writer corrected the fixture before the
complete checks. The original failure and diagnostic log remain.
`inventory-tested-files.json`, `inventory-tested.patch`, captured source/header/test
inputs and `inventory-environment.txt` identify the tested tree. Only documentation
changed subsequently. Link checks covered 236 local references without errors;
whitespace checks passed. These are local host results, not hosted CI, arbitrary
producer/hardware qualification, complete DIE/abbreviation/reference validation
or SE05/F07 acceptance. No new helper opcode or UI consumer was added.


## Selected DWARF abbreviation tables — 2026-11-20

Selected retained abbreviation tables now validate declaration framing, standard
DWARF 4/5 form identifiers and unique code lookup before exposing a complete
view. Physical declaration/attribute order and exact encoded implicit-constant
spans are preserved. Wide constants remain available as metadata coordinates;
identifiers beyond the current 64-bit lookup profile are explicitly unsupported.
DIE payloads and reference targets are outside this step.

Local Linux x86-64 checks use the same host/toolchain configuration as the
preceding SE05 records. Full logs, exit files, environment and captured inputs
are under ignored `build/se05-evidence-20261120/`, with the `abbrev-` prefix.

| Check | Command / evidence |
|---|---|
| Focused schemas, LEB and native composition | `make BUILD_DIR=build/se05-abbrev-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-abbrev test-symbol-leb test-symbol-elf-native`; `abbrev-focused-final`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-abbrev-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `abbrev-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-abbrev-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-abbrev test-symbol-leb test-symbol-elf-native`; `abbrev-sanitize-final`. |
| Static analysis | `make analyze`, 54 production source files; `abbrev-analysis`. |

Authored ELF32/64 fixtures in both byte orders cover selected offsets, versioned
form identifiers, empty tables, code conflicts, malformed terminators and child
markers, truncated fields, unsupported encodings and 513 shuffled declarations.
A 70,000-byte padded signed constant decodes to -1; a constant beyond int64 keeps
its complete span and exposes no truncated number. LEB framing independently
checks fit, chunk boundaries, nonminimal padding and no following-field theft.

Allocation failures at all five construction allocations, insufficient budgets,
cancellation, short/EINTR/EOF/error reads and between-pass mutation preserve
unavailable candidates and restore prior accounting. The mutation fixture retains
a writer deliberately to violate the backing invariant; its detected mutation
does not prove acquisition writer closure. Constructors perform no I/O, each read
respects its allowance and destruction preserves borrowed descriptors.

Native composition validated 15/1/1 units with 782/31/5 abbreviation declarations
summed over the selected unit tables; shared tables may be counted repeatedly.
Sanitizer composition validated 15/1/1 units with 624/18/5 declarations using Clang
fixtures. Both runs had zero unsupported headers. Additional GCC fixtures built with
`cc -std=c17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-4 -O0`, adding
`-fPIC -shared` for the library, from `tests/fixtures/native/session.c` and
`tests/fixtures/native/breakpoints_library.c`, passed the same native harness:
1/1 units and 31/5 declarations (`abbrev-native-dwarf4`). These checks use native
compiler output but no independent DWARF grammar oracle. Separate libelf ELF
comparisons still passed. Production sizing, general producer/target support,
complete DIE/reference validity and SE05/F07 acceptance remain unestablished.

Initial component analysis rejected boolean bitwise updates and an unsuffixed
shift count in LEB framing, then interchangeable comparator indices in lookup
sorting. Logical updates, an unsigned count and physical-entry comparator
parameters resolved those findings; original and corrected logs are retained.
`abbrev-tested-files.json`, `abbrev-tested.patch`, captured inputs and
`abbrev-environment.txt` identify the tested source scope. The new form-framing
component is subsequent work and is not part of this abbreviation-table record.
All checks in the table passed (exit 0); normal `make` also passed
(`abbrev-normal-make`). The final link check covered 237 local references with no
errors and whitespace checks passed. Compiled input hashes match the snapshot;
subsequent changes within that manifest were documentation only. These are local
host results, not hosted CI, physical validation or maintainer acceptance.


## DWARF attribute-form framing — 2026-11-20

The allocation-free form scanner frames standard DWARF 4/5 attribute payloads
inside a caller-supplied remaining unit extent, independently of numeric fit.
Every feed inspects at most 256 bytes and stops before the next field. Complete
views retain encoded footprints, payload spans and optional raw 64-bit bits.
Indirect forms follow the published DWARF 5 errata, including repeated selectors
and implicit constants carried in the DIE. Direct implicit constants remain in
the abbreviation schema. This establishes boundaries, not reference or location
validity, a complete unit tree or frontend/runtime authority.

Local Linux x86-64 logs, exit files, captured inputs and environment are under
ignored `build/se05-evidence-20261120/`, using the `form-` prefix.

| Check | Command / evidence |
|---|---|
| Focused framing and schema regression | `make BUILD_DIR=build/se05-form-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-form test-symbol-leb test-symbol-abbrev`; `form-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-form-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `form-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-form-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-form test-symbol-leb test-symbol-abbrev`; `form-sanitize`. |
| Static analysis | `make analyze`, 55 production source files; `form-analysis`. |

Authored cases cover every standard form in its version, both byte orders,
DWARF32/64 offset widths and raw address widths 1/2/3/4/8/16/255. Chunk sizes
1/2/3/7/64/256/1024 check bounded consumption and following-field preservation.
Nonuniform three-byte values check endianness. Tests distinguish no prefix from
complete views, zero-footprint forms, unit-boundary truncation, premature EOF,
unknown encodings/selectors and invalid API arguments. Large strings, blocks,
70,000-byte scalar/length encodings and indirect chains retain exact footprints.
Wide scalar representations expose no truncated number; zero-length blocks and
indirect strings/constants/present flags terminate at their exact boundaries.

`form-tested-files.json`, `form-tested.patch`, captured inputs and
`form-environment.txt` identify the compiled scope. The subsequent DIE traversal
component is excluded from this form-framing step. These tests do not establish
reference targets, type/location semantics, producer/hardware qualification or
SE05/F07 acceptance.

All checks in the form-framing table passed (exit 0), as did normal `make`
(`form-normal-make`). Frozen compiled-input hashes match. Link checks covered
238 local references without errors and whitespace checks passed. These are local
host observations, not hosted CI, physical validation or maintainer acceptance.


## Complete selected DIE trees — 2026-11-20

Selected supported units now compose complete retained header and abbreviation
views into complete structural DIE trees. Exact section/unit/record/attribute
coordinates, schema dependencies, parent indexes and raw payload spans survive
without name or address-based merging. Root tags refine DWARF 4 compile/partial
classification. Type offsets must identify DIE boundaries; no type semantics or
reference targets follow. Unfinished or failed construction exposes no prefix.

Local Linux x86-64 logs, exits, captured inputs and environment are under ignored
`build/se05-evidence-20261120/`, with the `dies-` prefix.

| Check | Command / evidence |
|---|---|
| Focused traversal, forms and native composition | `make BUILD_DIR=build/se05-dies-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-dies test-symbol-form test-symbol-elf-native`; `dies-focused-final`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-dies-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `dies-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-dies-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-dies test-symbol-form test-symbol-elf-native`; `dies-sanitize`. |
| Static analysis | `make analyze`, 56 production source files; `dies-analysis`. |

Authored protected ELF32/64 fixtures in both byte orders cover independent
DWARF32/64 formats, DWARF 4/5 info/type/partial units and physical parent/attribute
ranges. Two byte-identical units remain distinct and independently retained.
A 70,000-byte string crosses scratch windows. Separate deep and broad trees each
contain 10,001 records; parent-stack storage is explicitly charged. Direct
implicit constants and present flags at the unit end preserve their zero-byte
footprint and exact schema dependency.

Malformed late records, absent abbreviation codes, missing roots/child terminators,
multiple roots, truncated strings/references, unknown root profiles, wider code
identifiers and type offsets into attribute bytes preserve unavailable views.
All five allocation sites, budget refusal, 128 cancellation stages and
short/EINTR/EOF/error reads restore prior accounting and preserve borrowed
file descriptors. A deliberately retained writer changes backing between passes;
reconstruction reports File Changed before publication. This fault injection
validates detection, not the acquisition writer-closure invariant. Each service
read stays within its allowance; EINTR alone does not advance progress.

Native composition produced 17/1/1 units, 9,345/136/5 DIEs and 37,104/572/30
attributes. Instrumented Clang composition produced 17/1/1 units, 7,689/88/5 DIEs
and 25,208/257/26 attributes. All headers were supported in these configurations.
The existing 2 MiB native-harness construction budget remained unchanged; the
8 MiB authored stress-fixture budget is not a production default or measurement
of total process memory. Separate ELF comparisons with libelf passed.

The additional DWARF 4 fixtures from the preceding abbreviation record passed
the extended native harness: 136/5 DIEs and 572/28 attributes
(`dies-native-dwarf4`). Native composition is not an independent DWARF grammar
oracle. Initial component analysis rejected a decrement in a compound condition;
splitting the state update resolved that finding, with original and corrected
logs retained. `dies-tested-files.json`, `dies-tested.patch`, captured inputs and
`dies-environment.txt` identify the compiled scope. Reference/string/address-table
validation, semantic type/location support, general producer/hardware
qualification, production sizing and SE05/F07 acceptance remain outstanding.

All checks in the DIE traversal table passed (exit 0), as did normal `make`
(`dies-normal-make`). Frozen compiled-input hashes match; subsequent changes to
that scope were documentation only. Link checks covered 239 local references
without errors and whitespace checks passed. These are local host results, not
hosted CI, physical validation or maintainer acceptance.


## Physical DWARF reference targeting — 2026-11-20

Reference attributes now retain exact source coordinates and their effective
encoding class. Unit-relative forms require checked contribution bounds and exact
DIE boundaries. Section-relative forms select an explicit same-backing info unit;
signature lookup examines its complete captured scope before exposing a required
target. Different physical matches conflict without semantic merging. Unsupported
headers, missing types and unavailable target trees remain distinct outcomes.
Supplementary reference semantics remain unsupported. These are raw physical
lookup facts, not semantic relationships, relocation proof or live authority.

Local Linux x86-64 logs, exit files, captured inputs and environment use the
`references-` prefix under ignored `build/se05-evidence-20261120/`.

| Check | Command / evidence |
|---|---|
| Focused coordinates, traversal and native composition | `make BUILD_DIR=build/se05-references-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-references test-symbol-dies test-symbol-elf-native`; `references-focused-complete`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-references-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `references-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-references-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-references test-symbol-dies test-symbol-elf-native`; `references-sanitize`. |
| Static analysis | `make analyze`, 57 production source files; `references-analysis`. |

Authored complete-view cases distinguish each unit-relative reference form from
numeric constants, preserve duplicate attribute selections and handle indirect
effective forms. Tests check header/end/overflow bounds, payload-interior offsets,
wrong backing/section/unit selections, explicit cross-unit info selection and
unchanged failure outputs. Signature cases distinguish repeated physical views,
different units/sections, missing types, unsupported coverage and invalid scopes.
A 100,001-record tree checks exact lookup boundaries; a 100,001-unit signature
scope checks late conflict/coverage detection without exposing an early candidate.
These view fixtures are distinct from retained-file parser/container fixtures.

Native composition checked 8,708/124/3 unit-relative references in 18/1/1 units,
containing 9,837/136/5 DIEs and 39,165/572/30 attributes. Instrumented Clang
composition checked 5,724/73/2 references, 8,095/88/5 DIEs and 26,675/257/26
attributes. Both configurations had zero other reference dependencies in these
fixtures. Therefore the native runs do not qualify cross-unit/signature lookup;
those paths have the authored-view coverage above. The existing 2 MiB retained-file
harness budget remained unchanged. Separate ELF comparisons with libelf passed.

Initial component analysis rejected adjacent interchangeable DIE/attribute index
parameters. A named selection bundle resolved that interface hazard; original
and corrected logs are retained. `references-tested-files.json`,
`references-tested.patch`, captured inputs and `references-environment.txt`
identify the compiled scope. Scoped dependency evidence, applicable relocation
correspondence, semantic type/specification validation, broader native/embedded
producer qualification, production sizing and SE05/F07 acceptance remain outstanding.

The additional DWARF 4 executable/library fixtures passed with 124/3 unit-relative
references (`references-native-dwarf4`). All checks in the reference table passed
(exit 0), as did normal `make` (`references-normal-make`). Frozen compiled-input
hashes match. Link checks covered 240 local references with no errors and whitespace
checks passed. These are local host observations, not hosted CI, physical
validation or maintainer acceptance.


## Retained DWARF strings and offsets — 2026-11-20

Bounded retained strings now expose exact terminated spans without allocating
full text or converting bytes. Selected DWARF 5 string-offset entries require a
base proven by walking contribution framing from the section start, a supported
header and the CU's offset format. Indexed metadata then resolves through an
explicit string section and its termination proof. No discovery, source/runtime
correspondence or semantic name claim follows from these facts.

Local Linux x86-64 logs, exit files, captured inputs and environment are under
ignored `build/se05-evidence-20261120/`, using the `strings-` and
`string-offsets-` prefixes.

| Check | Command / evidence |
|---|---|
| Focused strings, contributions and native composition | `make BUILD_DIR=build/se05-strings-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-strings test-symbol-string-offsets test-symbol-elf-native`; `strings-focused-final-tree`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-strings-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `strings-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-strings-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-strings test-symbol-string-offsets test-symbol-elf-native`; `strings-sanitize`. |
| Static analysis | `make analyze`, 59 production source files; `strings-analysis`. |

Protected ELF32/64 fixtures in both byte orders check empty/substrings, raw
non-UTF-8 bytes, exact exclusive bounds and a 70,000-byte string. Mixed-format
offset contributions check exact bases/entries, empty tables, format mismatches,
nonzero padding, unknown versions, malformed framing, truncated headers and
invalid indexes. A forged base inside entries has a preceding valid-looking
header and value; walking actual contribution boundaries rejects it. A
1,001-contribution scope checks bounded traversal to the selected table.
Earlier unrelated versions receive framing examination only, preserving the
selected-scope boundary rather than claiming whole-section semantic validation.

Both constructors perform no I/O. Every allocation site, budget refusal,
cancellation stages and short/EINTR/EOF/error paths preserve unavailable candidates
and restore prior accounting. String descriptor replacement also fails without a
usable span. Read instrumentation checks one read per step, service allowances
and selected section/scan bounds. Read windows follow the service allowance;
no entire string is allocated. Raw spans do not qualify UTF-8 or all invariants
of an ELF string table.

GCC composition validated 4,932/89/6 direct or inline string attributes in 20/1/1
units. Clang sanitizer composition validated 4,797/26/6 strings, all indexed,
thereby exercising native CU-base/contribution/index/string association. GCC
produced no indexed strings in these fixtures. The paths are separate recorded
producer configurations, not universal producer qualification. Existing 2 MiB
retained-file and authored-fixture construction allowances remained unchanged;
they do not establish production cache/index limits or RSS. Separate ELF/libelf
comparisons and unit-relative reference checks still passed.

Initial offset-component analysis rejected adjacent convertible size/phase
parameters. A structured range argument resolved that interface hazard; original
and corrected logs remain. `strings-tested-files.json`, `strings-tested.patch`,
captured inputs and `strings-environment.txt` identify the compiled scope.
Semantic names/types, complete dependency evidence, broader producer/target
qualification, production sizing and SE05/F07 acceptance remain outstanding.

The additional DWARF 4 executable/library fixtures passed with 89/6 validated
strings (`strings-native-dwarf4`). All checks in the string table passed (exit 0),
as did normal `make` (`strings-normal-make`). Frozen compiled-input hashes match.
Link checks covered 241 local references with no errors and whitespace checks
passed. These are local host results, not hosted CI, physical validation or
maintainer acceptance.


## Selected text attributes — 2026-11-20

Complete-scope unique-field selection now composes retained string dependencies
without interpreting semantic names or inheriting attributes. Missing fields,
equal-value duplicates, empty strings, unavailable sections/bases and unsupported
forms retain distinct outcomes. A completed result preserves exact source DIE,
attribute and abbreviation coordinates; indexed results also preserve the CU
base and selected table-entry provenance. Failure exposes no partial text view.

Local Linux x86-64 evidence is retained under ignored
`build/se05-evidence-20261120/` with the `text-` and `attributes-` prefixes.

| Check | Command / evidence |
|---|---|
| Focused field/text/native composition | `make BUILD_DIR=build/se05-text-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-attributes test-symbol-text test-symbol-elf-native`; `text-final-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se05-text-final-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `text-final-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se05-text-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-attributes test-symbol-text test-symbol-elf-native`; `text-final-sanitize`. |
| Static analysis | `make analyze`, 61 production source files; `text-analysis`. |

Authored complete-tree cases check selected-DIE isolation, exact first/second
physical diagnostics and a late duplicate in a 100,001-attribute scope. Retained
ELF32/64 text fixtures in both byte orders use authored unit/tree views to check
DWARF32/64 and version 4–5 source contexts. They cover direct, inline, indirect,
line and all standard indexed forms; missing/duplicate bases and fields; wrong
base forms; malformed values/spans/strings; absent sections and unsupported
forms. These authored views are distinct from independent producer-generated
composition. Every allocation site, budget refusal, cancellation stage and
short/EINTR/EOF/error path preserves unavailable candidates and restores the
original account. Constructors perform no I/O and service steps obey read and
inspection allowances. EINTR without bounded advancement does not count as
meaningful progress.

GCC composition resolved 5,530/89/6 text attributes in 22/1/1 units; these fixtures
had no indexed strings. Clang ASan/UBSan composition resolved 5,375/26/6 text
attributes, all indexed. Native composition now uses the production text resolver
rather than manually composing its children, and checks both source and indexed
dependency provenance. Separate ELF/libelf comparisons and reference-coordinate
checks remain. Additional DWARF 4 executable/library fixtures passed with 89/6
strings (`text-final-native-dwarf4`). The existing 2 MiB retained-file harness allowance
remained unchanged; it does not establish production cache/index sizing or RSS.

`text-final-tested-files.json`, `text-final-tested.patch`, captured inputs and
`text-final-environment.txt` identify the compiled scope. Semantic naming,
inheritance, validated semantic relationships, shared frontend evidence ownership, broader
producer/target qualification, production sizing and F07 acceptance remain
outstanding. Local automated checks do not establish hosted CI, physical
validation or maintainer acceptance.


All checks in the table passed (exit 0). Initial and final full host runs are
retained separately. Final component analysis (`text-final-component-analysis`)
and normal `make` (`text-final-normal-make`) also passed. All 261 final compiled
input hashes match; local link checks covered 244 references with no errors and
whitespace checks passed. No hosted CI or physical result is claimed.


## Direct DWARF entry facts — 2026-11-20

Direct entry inspection now retains selected unique attributes and physical
coordinates from a complete DIE. Declaration, external and artificial flags
receive class/value validation; all byte values other than zero mean true.
Physical absence and explicit false remain distinct. Subprogram, variable and
inline-instance tags remain separate, without proving emitted code, storage,
nonlocality, inherited names or runtime authority.

The maintainer reported that hosted CI passed for the preceding text-attribute
commit before this step resumed. This is a reported hosted result, separate from
the local checks and pending integration/feature acceptance below.

Local Linux x86-64 evidence is retained under ignored
`build/se06-evidence-20261120/` using the `entities-` prefix.

| Check | Command / evidence |
|---|---|
| Focused entry facts and native composition | `make BUILD_DIR=build/se06-entities-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-entities test-symbol-elf-native`; `entities-focused-final`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-entities-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `entities-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-entities-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-entities test-symbol-elf-native`; `entities-sanitize`. |
| Static analysis | `make analyze`, 62 production source files; `entities-analysis`. |

Authored complete-tree views check every possible flag byte, effective indirect
implicit flags, missing/false distinctions, invalid forms/values and duplicate
fields with equal values. Diagnostics retain exact first/second physical
occurrences. Selected-DIE isolation and a 100,001-attribute scope check full-scope
uniqueness, late conflicts, bounded stepping and unavailable partial views.
Failed initialization leaves prior state intact. The allocation/I/O-free cursor
can be discarded at any stage without retaining resource ownership.

Native composition checks each selected field against independently decoded
source coordinates and raw forms. GCC composition inspected 12,853/136/5/13 DIEs
in the harness/C executable/DSO/C++ executable respectively; Clang sanitizer
composition inspected 10,472/88/5/13. The C++ fixture had three subprogram and
three variable records and one true declaration flag in both configurations.
These are tag/flag observations, not counts of validated definitions or storage
locations. Existing reference, string and separate ELF/libelf checks remain.
The native retained-file construction allowance remains 2 MiB; this is not a
production index/cache measurement or RSS bound.

`entities-tested-files.json`, `entities-tested.patch`, captured inputs and
`entities-environment.txt` identify the compiled scope. Validated relationships,
qualified names, the supported signature grammar, semantic inline interpretation,
frontend evidence ownership, production sizing and SE06/F07 acceptance remain
outstanding. These local configurations do not qualify other producers, remote
backends or physical targets.


All checks above passed (exit 0), as did normal `make`
(`entities-normal-make`). All 269 captured compiled inputs remained unchanged.
Local link checks covered 246 references with no errors; whitespace checks
passed. These are local host results for this step. The preceding commit's
reported hosted result does not establish hosted CI for these new changes,
physical validation or maintainer acceptance of SE06/F07.


## Scoped DWARF relationship links — 2026-11-20

Direct relationship preparation now keeps a unique raw specification, origin or
namespace extension reference separate from target-unit selection and exact DIE
binding. Completed links retain independent source/target identities, unit kinds
and versions, source attributes, abbreviation coordinates and target parent
provenance. Missing fields/dependencies, conflicting fields, malformed classes,
range errors, unsupported profiles, tag mismatches and self-cycles remain distinct.
This does not establish graph acyclicity, inheritance, language equivalence,
relocation correspondence or live authority.

Local Linux x86-64 evidence is under ignored `build/se06-evidence-20261120/`,
using the `relations-` prefix. Compiler/tool versions, the 276 captured inputs and
the checked patch are retained with the environment, input hashes and input copies.

| Check | Command / evidence |
|---|---|
| Focused sources, dependencies and native composition | `make BUILD_DIR=build/se06-relations-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-relations test-symbol-elf-native`; `relations-final-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-relations-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `relations-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-relations-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-relations test-symbol-elf-native`; `relations-sanitize`. |
| Static analysis | `make analyze`, 63 production source files; `relations-analysis`. |

Authored scoped views cover each unit-relative reference form, indirect effective
forms, section-relative cross-unit selection, missing and duplicate fields,
empty versus unavailable inventories, unavailable or mismatched trees, malformed
classes/operands, exact boundaries, mismatched tags and self-cycles. They preserve
failed outputs and prior state on invalid initialization. A 100,001-attribute
scope has a late duplicate. A two-record cycle remains two separate direct links;
these cases explicitly leave whole-path acyclicity to the subsequent traversal.
The allocation/I/O-free primitive borrows its complete scopes and outer-job
accounting, cancellation and revisions.

The maintained C++ fixture has out-of-line methods, static data, inline calls,
overloads, duplicate file statics and duplicate source basenames. Both binaries
run successfully before native inspection. Each DWARF version has three units,
82 DIEs, ten specification links and sixteen standard origin links, with zero
unresolved relationship dependencies in the tested GCC configurations. DWARF 4
has one variable-to-member specification inside an aggregate; DWARF 5 uses a
variable-tag declaration. Cross-version authored cases establish that the target's
version, not the source's version, selects the member exception.

The first native relationship check failed on a GNU call-site record in the
DWARF 4 fixture (`relations-focused`, exit 2). The original log is retained.
The standard inline-origin tag rule had been applied to an extension that uses
that attribute for call-origin metadata. GNU's [emission rules](https://gnu.googlesource.com/gcc/+/refs/heads/master/gcc/dwarf2out.cc)
and the retained `readelf --debug-dump=info` outputs identify this reuse.
The corrected profile preserves the raw reference and reports unsupported
semantics. Missing dependencies and unsupported coverage have separate counters;
fixture assertions permit only the specifically identified older GNU call-site
records as unsupported. Four such records occur in the DWARF 4 fixture, and none
in the DWARF 5 fixture. Standard-link target assertions remain enforced.

GCC harness composition additionally bound 2,497 standard origin links;
Clang sanitizer harness composition bound 389. Namespace extension links have
authored-view coverage but zero emitted native examples in these fixtures.
Separate ELF/libelf, physical-reference and string checks remain. The native
retained-file account remains 2 MiB; it is not production index/cache sizing or
an RSS limit. Broader producer/target qualification, inheritance and cycle
traversal, qualified names/signatures, frontend evidence/publication, SE06/F07
acceptance and physical validation remain outstanding.

All checks above passed (exit 0), followed by normal `make`
(`relations-normal-make`). All 276 captured compiled inputs remained unchanged.
Local link checks covered 248 references with no errors; whitespace checks
passed. These are local host results, not hosted CI, physical qualification or
maintainer acceptance of SE06/F07.


## Bounded DWARF relationship traversal — 2026-11-20

Reachable specification, origin and namespace-extension traversal now validates
all selected direct fields and links before exposing a graph. Iterative visits
distinguish active-path cycles from completed shared targets and retain every
physical record and direct edge. Source dependencies are explicit; changed
versions, abbreviation context or parent provenance cannot silently replace a
captured target. Failures retain available raw source/field diagnostics without
a successful graph prefix. This does not yet select inherited fields or names.

Local Linux x86-64 evidence is under ignored `build/se06-evidence-20261120/`,
using the `graph-` prefix. The captured environment, patch, input copies and
`graph-tested-files.json` identify 279 compiled inputs.

| Check | Command / evidence |
|---|---|
| Focused traversal and native composition | `make BUILD_DIR=build/se06-graph-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-graph test-symbol-elf-native`; `graph-final-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-graph-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `graph-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-graph-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-graph test-symbol-elf-native`; `graph-sanitize`. |
| Static analysis | `make analyze`, 64 production source files; `graph-analysis`. |

Authored scoped views exercise shared diamonds, mixed-link cycles of one through
eight records, a cycle after a completed sibling, namespace chains, exact
workspace exhaustion and rejected partial views. Cross-unit source/target
supplies distinguish unavailable dependencies from invalid requests, preserving
pending state when source context disagrees. Unsupported vendor tags, malformed
reference classes and missing target boundaries retain distinct diagnostics.
A 1,001-record chain advances in single-action slices without recursion. A
1,001-attribute scope rejects a late duplicate before requesting any target.

Native composition uses actual retained-file/unit/abbreviation/form outputs.
The maintained DWARF 4 C++ fixture produced 38 rooted graphs with 62 node visits;
DWARF 5 produced 39 with 63. All these scopes completed without missing
dependencies or unsupported relationship semantics. The DWARF 4 member-tag
static declaration participates when reached by its defining variable; it is not
an independent data-tag root. GCC harness composition produced 2,321 rooted
graphs with 3,347 node visits; Clang sanitizer composition produced 1,705 with
1,928. Visits across independent rooted graphs are not distinct-record totals.
Separate direct-link, text and ELF/libelf checks remain enforced.

The harness accounts its 64-node workspace within the unchanged 2 MiB
retained-file construction allowance and releases that reservation. This is a
test configuration, not a production capacity or RSS bound. Linear visited-node
lookup can require quadratic total work; bounded slices do not establish end-to-end
latency. SE10 measurements must include actual graph state, unused capacity,
contention, cancellation and responsiveness. Production sizing, attribute
inheritance, qualified names/signatures, type/lexical graph validation,
relocation correspondence, frontend evidence/publication, SE06/F07 acceptance
and physical target qualification remain outstanding.

All checks above passed (exit 0), as did normal `make` (`graph-normal-make`).
All 279 captured compiled inputs remained unchanged. Local link checks covered
252 references with no errors; whitespace checks passed. These are local host
results for this step, not hosted CI, physical validation or maintainer
acceptance of SE06/F07.


## Inherited DWARF attribute owners — 2026-11-20

Bounded owner selection now walks a completed relationship graph for the six
supported descriptive fields. It keeps direct-field precedence separate from
attribute interpretation, follows every required missing-field path, and retains
the actual owner unit and field coordinates. Shared paths yield one physical
owner; distinct owners remain multiple even if their raw values agree. Missing
dependencies and conflicts expose no completed candidate prefix. Flags, runtime
locations, semantic value agreement and qualified names remain separate work.

Local Linux x86-64 evidence is retained under ignored
`build/se06-evidence-20261120/`, using the `inherit-` prefix. Authored scoped views
construct completed graphs before selecting fields. They cover shared diamonds,
multiple equal-valued owners, direct-field precedence, absence, duplicate fields,
namespace extensions, unchanged invalid requests and missing dependencies after
a candidate. A 513-record chain advances in single-action slices without
recursion. Cross-unit declaration-file selection retains the owner unit rather
than reusing the selected root's file-number context. All other selected fields
remain unsupported; raw value classes are intentionally not interpreted here.

The first native composition run failed on a DWARF 4 info contribution
(`inherit-native-focused`, exit 2). Its header cannot distinguish compilation
from partial units before root decoding. The selector had incorrectly required
an exact header/root kind match. The corrected profile permits that specific
DWARF 4 refinement; authored compilation/partial cases and both actual C++
fixtures pass. Mismatched DWARF 5 and type-unit kinds remain rejected. The
original failure log is retained, and existing native assertions remain enforced.

Initial full static analysis also failed (`inherit-analysis`, exit 2), reporting
a potential out-of-bounds edge index in private traversal state. The normal
end-of-edges equality check did not establish the full array bound. Explicit
edge and scan range guards now reject invalid indices; fault cases inject
one-over and maximum edge indices and a one-over scan index. No analyzer warning
is suppressed. The original compiled scope and logs are retained separately
from the corrected tree's verification.

Native composition selects all six fields over every completed graph, checks
each owner against the exact decoded attribute and resolves selected name/linkage
fields through the retained-text provider. The maintained DWARF 4 fixture has
228 queries, 212 owner selections and 96 selections owned by another record;
DWARF 5 has 234, 218 and 97 respectively. These are selection observations, not
distinct-record totals, runtime indirections or proof of equivalent names.
Namespace extensions have authored coverage but no emitted examples in these
native fixtures. Earlier graph, direct-link, reference, text and ELF/libelf
checks remain enforced.

The harness accounts and releases its 64-slot inherited workspace alongside the
64-node graph workspace within the unchanged 2 MiB construction allowance.
Those capacities are test-specific; they establish neither production sizing
nor RSS limits. Queue and edge lookup can require quadratic total work, despite
bounded slices. SE10 must measure the actual construction, dependency and
publication peaks and responsiveness. Semantic field agreement, definition roles,
qualified names/signatures, inline interpretation, native line tables,
relocation correspondence, independent frontend evidence/publication, SE06/F07
acceptance and physical qualification remain outstanding.

The original fresh fortified baseline passed with all 282 captured inputs
unchanged (`inherit-test-ci`, exit 0). Its sanitizer run also passed
(`inherit-sanitize`, exit 0), while the static-analysis failure above remained
unresolved in that tree. The corrected source changes only `inherit.c` and its
unit test within that captured compiled scope. The final environment, patch,
input copies and `inherit-final-tested-files.json` identify the corrected
282-input tree independently.

| Corrected-tree check | Command / evidence |
|---|---|
| Focused owner selection and native composition | `make BUILD_DIR=build/se06-inherit-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-inherit test-symbol-elf-native`; `inherit-fixed-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-inherit-final-ci-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `inherit-final-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-inherit-final-sanitize-20261120 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-inherit test-symbol-elf-native`; `inherit-final-sanitize`. |
| Static analysis | `make analyze`, 65 production source files; `inherit-final-analysis`. |

All corrected-tree checks above passed (exit 0), as did normal `make`
(`inherit-final-normal-make`). All 282 final captured compiled inputs remained
unchanged. Local link checks covered 255 references with no errors; whitespace
checks passed. These are local host results for this step, not hosted CI,
physical validation or maintainer acceptance of SE06/F07.


## Inherited DWARF text agreement — 2026-11-21

Implemented the [composed inherited-text provider](architecture.md#inherited-dwarf-text-agreement-se06-partial)
and bounded retained-string byte ordering. The provider keeps all physical owners
when their full selected name/linkage values agree. It preserves source-unit,
root, attribute, string and indexed-table dependencies in parent-owned local
facts while the original captured scopes remain pinned. No canonical identity,
qualified context or independent frontend evidence follows from byte agreement.

Authored composition covers both byte orders, DWARF 4/5 and 32/64 formats,
equal-valued distinct owners, disagreement, empty/absent attributes, duplicate
fields, unsupported supplementary values, invalid supplies, missing dependencies
and allocation failures throughout nested construction. A DWARF32 definition's
cross-unit indexed name resolves through a DWARF64 owner's distinct base and
contribution; its retained provenance identifies that owner rather than the
selected root. Destruction at each successive interruption point returns the
construction account to its baseline. Missing dependencies after an earlier
candidate expose no completed prefix.

String ordering checks complete values beyond presentation limits, including
100,001-byte shared prefixes, high bytes, empty strings and alternating slices.
Wrapped comparisons enforce the combined 64 KiB inspection checkpoint. Read
faults cover EINTR, short transfers, EOF and EIO; descriptor checks reject O_PATH
and missing close-on-exec without taking ownership. Allocation and exact-budget
failures release all parent/reader storage. Prior foundational assertions remain.

The first native run failed at an existing text-provider assertion
(`names-native-composition`, exit 2). Added diagnostics confirmed resource
exhaustion (`names-native-diagnostic`, exit 2): the self-inspected harness retained
2,069,256 bytes of its 2,097,152-byte allowance before another text-reader
allocation. Its linked decoder metadata grew with the new components. The
explicit test-only allowance is now 4 MiB; production ceilings are unchanged,
exact-budget unit tests remain, and every operation still releases its charges.
Native composition then passed (`names-complete-focused`, exit 0), retaining the
original assertions and both maintained C++ fixtures. This is harness capacity,
not SE10 production sizing or an RSS guarantee.

Verification artifacts are retained under `build/se06-evidence-20261121/`.
The original frozen tree passed the fresh fortified baseline (`names-test-ci`),
focused ASan/UBSan (`names-sanitize`) and complete static analysis
(`names-analysis`, 67 production files), all exit 0. All 303 captured inputs in
`names-tested-files.json` remained unchanged; `names-inputs/` retains their bytes.
Development logs are also preserved under `build/se06-evidence-20261120/names-*`.

During review, an added descriptor regression exposed a failure-classification
defect: direct-string or indexed-table reader rejection could be reported as
unsupported metadata (`names-reader-regression`, exit 1). The composed provider
now distinguishes that operational failure from unsupported DWARF constructs.
The corrected O_PATH and missing-close-on-exec cases preserve raw nested
reader diagnostics and borrowed ownership. Partial-unit composition now also
covers the DWARF 4 ambiguous-header refinement and DWARF 5 explicit partial kind.

The final focused checks passed (`names-final-focused`, exit 0). The corrected
303-input tree is captured independently in `names-final-tested-files.json` and
`names-final-inputs/`, with environment and patch alongside. All final-tree
checks below passed (exit 0), and all 303 captured inputs remained unchanged.

| Final-tree check | Command / evidence |
|---|---|
| Focused components and native composition | `make BUILD_DIR=build/se06-names-focused-20261120 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-graph test-symbol-inherit test-symbol-string-order test-symbol-inherited-text test-symbol-elf-native`; `names-final-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-names-final-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `names-final-test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-names-final-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-graph test-symbol-inherit test-symbol-string-order test-symbol-inherited-text test-symbol-elf-native`; `names-final-sanitize`. |
| Static analysis | `make analyze`, 67 production source files; `names-final-analysis`. |

Normal `make` also passed (`names-final-normal-make`, exit 0). Final local link
checks covered 209 internal references with no errors, and whitespace checks
passed. These are local host results; hosted CI and physical qualification of
this step have not been performed.

The scope remains partial SE06: definition roles, qualified contexts/names,
signatures, inline interpretation,
frontend evidence/publication, production sizing and SE06/F07 acceptance remain
outstanding. Local host checks do not establish hosted CI or physical validation.


## Declaration-context anchors — 2026-11-21

Implemented the [declaration-context cursor](architecture.md#declaration-context-anchors-se06-partial)
with separate physical anchors for each terminal specification/origin/namespace
path. Direct name ownership does not select declaration context. Parent and
unit-root coordinates, unit format/version and abbreviation context remain
explicit; shared terminals are reused without merging distinct records.

Authored cases cover out-of-line method/specification context, inline callee
versus caller scope, namespace extensions, distinct terminals sharing a parent,
shared diamonds, unit boundaries, cross-unit DWARF32/DWARF64 provenance and a
512-record graph with 256 anchors in single-action slices. Negative cases retain
invalid requests, reject incomplete graphs/unknown relation bits, bound progress
and expose no result after a missing source dependency following an earlier
anchor. A lexical parent returning to an earlier relation record remains visible:
recursive mixed-cycle validation belongs to qualified-context construction.

Native composition checks every completed graph's anchors against actual decoded
DIE parents and unit roots, retaining prior name/reference/ELF assertions and
both maintained DWARF 4/5 C++ fixtures. Cursor and 64-slot workspace storage are
reserved and released within the unchanged 4 MiB test allowance. No production
sizing or runtime eligibility is established.

Preflight static analysis identified adjacent convertible integer parameters and
a signed shift-count operand. The parent-context helper now takes its unit
explicitly, and mask construction uses unsigned operands. The diagnostics remain
in `preflight-analysis` and `typed-analysis`; corrected `unsigned-analysis`
passed (exit 0), without new suppressions. Focused component/native composition
passed (`verified-focused`, exit 0).

Evidence is under `build/se06-context-evidence-20261121/`. The environment,
`tested-files.json`, retained `inputs/` and patch identify 306 frozen
source/header/test/build inputs. All 306 remained unchanged throughout the
complete fortified baseline, sanitizer and production-analysis checks below;
all passed (exit 0). Final review wrapped one expression; preprocessed tokens and
the resulting debug-stripped object match the actual fortified baseline object
(`format-equivalence`). Post-review focused component/native checks also passed.
`final-files.json` identifies that final source tree.

| Check | Command / evidence |
|---|---|
| Focused component and native composition | `make BUILD_DIR=build/se06-context-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-context test-symbol-elf-native`; `verified-focused` and `post-review-focused`. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-context-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-context-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-context test-symbol-elf-native`; `sanitize`. |
| Static analysis | `make analyze`, 68 production source files; `analysis`. |

Normal `make` passed (`normal-make`, exit 0); final checks covered 212 internal
references with no errors, and whitespace checks passed. These host results are
separate from hosted CI, physical validation and SE06/F07 acceptance.

The planned v0.3.0 merge/release gate now requires the same fresh, applicable
functional validation on STM32/ARM, ESP32/Xtensa and ESP32/RISC-V, including
previously validated functionality and native regression. This records the
maintainer's acceptance requirement, not performed hardware evidence. Physical
results, subsystem/consumer acceptance, merge and release remain pending.


## Recursive declaration-context graph — 2026-11-21

Implemented the [recursive context dependency graph](architecture.md#recursive-declaration-context-graph-se06-partial).
It composes retained successful relationship and anchor views, rejects mixed
relationship/lexical cycles and conflicting captures, and reuses completed
physical parents. Each terminal derivation remains present. Unit boundaries are
explicit; failure exposes no completed graph prefix.

Authored cases cover shared parents, direct and multi-hop mixed cycles,
cross-unit DWARF32/DWARF64 cycles, missing dependencies, arena exhaustion,
invalid supplies and a 512-parent chain in single-action slices. False unit
boundaries, inconsistent root coordinates, missing headers and abbreviation
contradictions are rejected. Native composition checks every completed graph's
recursive parent edges and typed boundaries within the unchanged 4 MiB harness
allowance, retaining all earlier inheritance/text/reference/ELF assertions.

Stronger anchor validation changed an early conflict fixture's outcome: its
internally contradictory abbreviation capture is now rejected before shared-node
lookup (`anchor-validation`, exit 2). The corrected conflict fixture supplies two
internally consistent captures of a shared parent's ancestry; the disagreement
is detected during reuse. An intermediate fixture used a namespace tag for a
function reference target and failed the existing relationship assertion
(`anchor-corrections`, exit 2). The corrected fixture and added invalid-anchor
cases passed together with native composition (`anchor-corrections-final`, exit 0).
No assertion or production validation was removed.

Evidence is under `build/se06-scope-evidence-20261121/`. The initial 309-input
snapshot passed the complete fortified baseline, sanitizers and 69-file analysis;
all inputs remained unchanged during those checks. Subsequent review found that
a rejected later anchor could report the first anchor's position. The isolated
`diagnostic-regression` failed on that coordinate assertion (exit 1), while the
corrected draft passed (`diagnostic-corrected`, exit 0). Rejection itself remained
fail-closed. Final source now reports the rejected terminal and anchor ordinal;
unrelated failure coordinates use an explicit unavailable sentinel.

`final/` retains a new environment, `inputs/`, `tested-files.json`, patch and logs
for the corrected 309-input tree. All final-tree checks below passed (exit 0),
and all 309 frozen inputs remained unchanged throughout. The initial baseline is
not substituted for these corrected-tree checks.

| Check | Command / evidence |
|---|---|
| Focused component and native composition | `make BUILD_DIR=build/se06-scope-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-scope-graph test-symbol-elf-native`; `final-focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-scope-final-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `final/test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-scope-final-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-scope-graph test-symbol-elf-native`; `final/sanitize`, exit 0. |
| Static analysis | `make analyze`, 69 production source files; `final/analysis`, exit 0. |

Normal `make` passed (`final/normal-make`, exit 0). Final documentation checks
covered 215 internal references without errors; whitespace checks passed.

These are local host checks, separate from hosted CI, physical qualification and
SE06/F07 acceptance. Qualified-name construction/agreement, definition roles,
signatures, inline interpretation, frontend evidence/publication and production
sizing remain unfinished. No debugger operation is added by this component.


## Language and inline constants — 2026-11-21

Implemented [direct constant interpretation](architecture.md#language-and-inline-constants-se06-partial)
for unit-root language and subprogram inline attributes. Complete uniqueness
precedes value interpretation. Fixed-width/LEB and direct/indirect implicit
constants retain their original provenance, while missing fields, equal
duplicates, malformed classes, unresolved schemas and wider unsupported values
remain distinct outcomes. Language-family and inline-code helpers do not
establish full qualified names, definition roles or emitted locations.

The initial native composition rejected a compiler-generated direct implicit
constant (`focused` and `diagnosed-focused`, exit 2). Its DIE correctly had no
inline numeric payload; the value belonged to the abbreviation table. The new
interpreter now requests the exact retained table and validates the owning code,
tag, children flag and attribute position before adopting the separate value.
The structural decoder and its zero-footprint representation were preserved.
Corrected focused/native checks passed (`schema-focused`,
`schema-negative-focused`, `indirect-focused` and `final-focused`, exit 0).

Maintained cases cover endian/DWARF 4/5 framing, integer boundaries and signedness,
wrong classes, missing/unknown values, late duplicates, direct schema ownership,
wrong-table request preservation, explicit missing dependencies, negative/wider
implicit constants and single-action traversal of 512 abbreviation entries.
Zero-footprint duplicates sharing a byte offset remain distinct physical
attributes. An indirect implicit operand is validated through the form decoder
and remains separate from a direct schema value.

Native composition checks every unit root's language and every subprogram's
inline field against the actual decoded records and retained abbreviation table,
including both DWARF 4/5 C++ fixtures. New cursor state uses the unchanged 4 MiB
harness construction allowance; existing decoded arrays remain charged once.
All earlier entry/reference/text/context/ELF assertions remain enforced.

Language-code recognition was checked against the official
[DWARF language registry](https://dwarfstd.org/languages.html) on November 21,
2026; the inline interpretation follows
[DWARF 5, sections 3.3.8 and 7.16](https://dwarfstd.org/doc/DWARF5.pdf).
These identify a bounded interpretation profile, not general C++ semantics or
universal producer/runtime compatibility.

Evidence is under `build/se06-constants-evidence-20261121/`. Environment,
`tested-files.json`, retained `inputs/`, patch and complete logs identify 312
frozen source/header/test/build inputs. Sanitizers and production analysis passed
(exit 0). The first complete baseline stopped at the existing tmux keybinding
assertion in `tests/integration/test_keybinds_tui.c:70` (`test-ci`, exit 2): an
expected action label was absent from the current terminal snapshot. Direct
keybinding coverage had passed earlier in that run. The unchanged focused tmux
suite passed in isolation (`keybinds-reproduction`, exit 0), as did an isolated
copy adding diagnostics (`keybinds-diagnostic`, exit 0). The original failure is
retained; its cause has not been established. Three further diagnostic runs also
passed (`keybinds-observation-1..3`, exit 0), retaining the original assertion and
adding observation only. No tracked test or application code changed during this
investigation. The subsequent fresh complete baseline passed on the same frozen
tree (`final-test-ci`, exit 0); all 312 inputs remained unchanged. The earlier
intermittent failure remains an unresolved observation, not a diagnosed or fixed
defect. Isolated passes did not substitute for the full rerun.

| Check | Command / evidence |
|---|---|
| Focused components and native composition | `make BUILD_DIR=build/se06-constants-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-constants test-symbol-elf-native`; `final-focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-constants-final-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `final-test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-constants-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-constants test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 70 production source files; `analysis`, exit 0. |

Normal `make` passed (`normal-make`, exit 0), and final checks covered 217
internal references without errors. Whitespace checks passed.

No target/debugger operation is added. These host checks do not establish hosted
CI, physical qualification, production sizing or SE06/F07 acceptance. Full
qualified naming, definition roles, signatures, inline-instance interpretation
and consumer integration remain unfinished.


## Name sequence comparison — 2026-11-21

Implemented [name sequence comparison](architecture.md#name-sequence-comparison-se06-partial)
over complete retained string spans. Ordering considers the entire joined byte
value rather than component boundaries. All component geometry and the derived
length are examined before a result. Physical records, contexts and validation
provenance remain separate from byte equality.

Protected ELF fixtures use the actual section/string readers, retaining their
completed spans before retiring child scratch. Tests cover differently segmented
equal names, embedded separators, template/conversion spellings, empty values,
prefixes, case, high bytes, distinct Unicode byte sequences and names crossing
64 KiB windows. Thirty-two deterministic reference cases compare independently
assembled strings and flattened equivalents. Instrumentation bounds comparison
and reads; repeated EINTR does not advance the progress counter.

Allocation fault injection, one-under budgets and replacement peaks preserve
older valid results and restore owned charges. Discard at successive step
boundaries preserves borrowed descriptors. Invalid later components prevent
early-difference publication. EOF, short reads, I/O/resource errors, O_PATH and
missing close-on-exec remain explicit. Synthetic geometry tests derived-length
overflow before file access; no enormous backing file was created or decoded.
Read resource failures retain their resource class; derived overflow does not
mislabel valid source metadata as malformed.

The keybinding TUI lookup that previously failed intermittently now emits the
action label, selection, dimensions and screen when its original predicate is
false. It uses the same lookup and failure condition, with no added wait or
input/settling change. The earlier observation remains
[unresolved](#language-and-inline-constants--2026-11-21); diagnostic context is not
a claimed root-cause fix.

Focused comparator/keybinding checks passed (`verified-focused`, exit 0).
Evidence is under `build/se06-name-order-evidence-20261121/`: environment,
`tested-files.json`, retained `inputs/`, patch and full logs identify 315 frozen
source/header/test/build inputs. All checks below passed (exit 0), and all 315
frozen inputs remained unchanged throughout.

| Check | Command / evidence |
|---|---|
| Focused components and TUI | `make BUILD_DIR=build/se06-name-order-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-name-order test-keybinds`; `verified-focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-name-order-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-name-order-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-name-order`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 71 production source files; `analysis`, exit 0. |

Normal `make` passed (`normal-make`, exit 0). Documentation checks covered 221
internal references without errors, and whitespace checks passed.

These are local host checks, separate from hosted CI and physical qualification.
The component introduces no debugger/target access. It does not establish a
complete language-specific qualified name, signature, definition role, runtime
binding or SE06/F07 acceptance.

## Qualified metadata recipes — 2026-11-21

Implemented the [bounded qualified-metadata coordinator](architecture.md#qualified-metadata-recipes-se06-partial)
over complete declaration-context graphs, inherited-text proofs and direct
language constants. Every name owner, context derivation and language fact remains
retained. Different component boundaries can establish equal complete bytes;
physical records remain distinct. Supported C unit boundaries and named C++
namespace/class/struct/union contexts yield metadata recipes. Unnamed records,
unknown languages and unsupported/local contexts remain explicit outcomes.
No canonical C++ expression, definition/nonlocal classification or runtime claim
follows from a successful recipe.

Protected ELF/string fixtures and authored completed scope proofs cover nested
names, equal/different prefixes, shared parents, multiple inherited owners,
selected/owner-unit differences, empty names and unsupported profiles. Fault
injection covers constructor and transient comparator allocations, replacement
peaks, wrong source identities, invalid later owner facts, typed child failures,
EOF and I/O/resource errors. Thirty-two interrupted reads preserve the progress
counter while stalled. Discard at every successive step through completion
returns owned charges without closing the borrowed descriptor. A 512-level chain
completes iteratively; each step performs at most one read and each byte comparison
inspects at most 32 KiB per operand.

The native harness composes the actual context, inherited-text and language
interpreters over retained compiler-produced metadata, preserving every original
source through discard. Completed owner facts are adopted before child scratch
is retired. The existing 4 MiB construction allowance is unchanged. The focused
GCC build reported 2,056 ready recipes, no unnamed selections and 1,402 unavailable
profiles; the Clang sanitizer build reported 1,171 ready, 374 unnamed and 1,107
unavailable. The harness inspects its own compiler-produced metadata as well as
fixtures, so these are observations of different inputs, not equivalent-corpus
comparisons or production sizing measurements. Both require successful recipes
and reject malformed, resource or operational outcomes.

Evidence is retained under `build/se06-qualified-evidence-20261121/`, including
environment and preliminary checks. A header-alignment correction followed the
initial passing baseline; `final/` retains the final complete logs/exit statuses,
input patch, copied compiled inputs and their SHA-256 manifest. Each snapshot
contains 318 files: Makefile and all source, header and test inputs. Final checks
use the unchanged final snapshot.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-qualified-final-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-qualified test-symbol-elf-native`; `focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-qualified-final-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-qualified-final-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-qualified test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 72 production source files; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-qualified-final-static-tests-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

Normal `make` passed (`normal-make`, exit 0). Documentation checks covered 223
internal references without errors; whitespace checks passed. All 318 frozen
compiled inputs remained unchanged through the final checks.

These are local host results, distinct from hosted CI, physical qualification,
maintainer acceptance and production sizing. The prior intermittent keybinding
snapshot failure remains [unresolved historical evidence](#language-and-inline-constants--2026-11-21);
subsequent passing runs do not establish its cause or a fix. Definition roles,
signatures, inline interpretation, frontend evidence/publication and the remaining
consumer gates are still required before SE06/F07 acceptance. Fresh comparable
STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional validation remains required
before the subsystem merge and planned v0.3.0 release.

## Physical inline ancestry — 2026-11-21

Implemented the [physical inline-ancestry cursor](architecture.md#physical-inline-ancestry-se06-partial)
over complete retained unit/tree views. It records the nearest physical abstract
root and concrete-inline marker independently, retaining every examined
subprogram's direct selection and constant/abbreviation provenance. Nonzero
standard inline codes, including `declared_not_inlined`, establish abstract roots;
zero or absence does not reset an enclosing root. Specification/origin references
do not replace physical ancestry. These are metadata claims, without executable
ranges, concrete runtime existence, definition/nonlocal roles or action authority.

Authored completed views cover standard/unknown codes, nested roots and markers,
absent/zero values, a sibling abstract-origin reference, a 512-level parent chain,
DWARF 4 compilation/partial root-kind compatibility, malformed/duplicate constants,
missing/wrong schemas, capacity exhaustion, invalid parents and checked count
boundaries. Invalid initialization/step/schema requests preserve existing state.
Failure diagnostics retain exact physical selection and any validated numeric
value without treating an unknown integer as a supported inline code. Failed or
pending operations expose no successful view.

The native harness compares every result with an independent walk of decoded
parent links, attributes and abbreviation values. Existing assertions and its
4 MiB construction allowance remain unchanged. Focused GCC composition checked
21,777 records: 1,155 selections had an abstract root and 5,973 had a concrete-inline
marker. Clang sanitizer composition checked 18,859 records, with 661 and 730
respectively. These are per-query observations, not unique instance counts or
comparisons of equivalent corpora: the harness also inspects its own different
compiler-produced metadata. They do not select production limits or qualify a
runtime backend.

Evidence is retained under `build/se06-inline-evidence-20261121/`, including
environment, logs/exit statuses, input patch, copied inputs and their SHA-256
manifest. The final snapshot contains 321 compiled inputs: Makefile and all
source, header and test files.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-inline-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-inline-scope test-symbol-elf-native`; `final-focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-inline-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-inline-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-inline-scope test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 73 production source files; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-inline-static-tests-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

Normal `make` passed (`normal-make-final`, exit 0). Documentation checks covered
225 internal references without errors; whitespace checks passed. All 321 frozen
compiled inputs remained unchanged through the final checks. The first normal-build
log completed linking, but its shell status recorder used a read-only shell name;
the repeated normal build and corrected status recording passed.

These are local host checks, separate from hosted CI, physical qualification,
maintainer acceptance and production sizing. Direct roles, logical scope
classification, signatures and concrete-inline detail enumeration remain SE06
work. Source/range evidence, frontend publication and consumer safety retain
separate gates. The earlier intermittent keybinding snapshot failure remains
[unresolved historical evidence](#language-and-inline-constants--2026-11-21).
Fresh comparable validation on STM32/ARM, ESP32/Xtensa and ESP32/RISC-V remains
required before the subsystem merge and planned v0.3.0 release.


## Direct roles and logical locality — 2026-11-21

Implemented [direct declaration roles and logical locality](architecture.md#direct-roles-and-logical-locality-se06-partial)
as independent metadata interpretations. The selected function/data record's own
validated declaration flag determines its role; specification/origin references
do not inherit that flag. Concrete-inline and other records remain separate.
Definitions do not establish emitted code or storage.

The locality cursor consumes complete retained context graphs, propagates named
or anonymous namespace/class/structure/union scopes, and stops interpretation at
known local function/inline/lexical/try/catch barriers. Unsupported outer scopes
do not erase a proven local barrier. Required alternative contexts must agree;
all physical graph paths remain available independently of the resulting value.
There is no allocation, I/O, recursion, runtime resolution or target access.
Caller-owned state and full slot capacity require accounting; production sizing
remains an independent gate.

Authored completed views cover every supported parent kind, local classes,
anonymous scopes, shared-parent diamonds, conflicting alternatives, cycles,
wrong identities/anchors/tags, missing completed nodes, count/capacity overflow,
invalid requests and a 512-level chain. Restarting at every successive step
preserves borrowed source records. Progress exhaustion before workspace
initialization produces safe failure diagnostics. Role cases retain direct flags
and references, including absent/explicit-false declarations, malformed values,
duplicates, inline instances and other tags.

Native composition uses actual relationship/context decoders and an independent
fixed-point locality calculation. Focused GCC inspection reported 2,180 nonlocal
and 1,491 local selections; Clang sanitizer inspection reported 1,652 nonlocal
and 1,198 local selections. Neither reported unsupported parents in these inputs.
The harness also inspects its own different compiler-produced metadata; these
are per-query observations of different inputs, not equivalent-corpus comparisons
or production sizing. Original assertions and the 4 MiB construction allowance
remain unchanged.

Evidence under `build/se06-locality-evidence-20261121/` retains environment,
logs/statuses and preliminary checks. After an alignment-only correction,
`final/` retains the repeated checks, tested patch, copied inputs and SHA-256
manifest. The final snapshot contains 325 compiled inputs: Makefile and all source/header/test files.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-locality-final-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-roles test-symbol-locality test-symbol-entities test-symbol-elf-native`; `focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-locality-final-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-locality-final-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-roles test-symbol-locality test-symbol-entities test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 74 production source files; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-locality-final-static-tests-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

Normal `make` passed (`normal-make`, exit 0). Documentation checks covered 227
internal references without errors; whitespace checks passed. All 325 final
compiled inputs remained unchanged through the final checks.

These are local host results, separate from hosted CI, physical qualification,
maintainer acceptance and production sizing. Signatures, concrete-inline detail
enumeration and composed acceptance remain SE06 work. Source/ranges, frontend
publication and consumer safety retain separate gates. The earlier intermittent
keybinding snapshot failure remains [unresolved historical evidence](#language-and-inline-constants--2026-11-21).
Fresh comparable STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional validation
remains required before the subsystem merge and planned v0.3.0 release.


## Ordered direct parameters — 2026-11-21

Implemented the [direct parameter inventory](architecture.md#ordered-direct-parameters-se06-partial)
over complete retained trees. It preserves each immediate formal or unspecified
parameter's physical identity, order and direct field provenance, while excluding
nested parameters. Interspersed unrelated entries do not end the scan. A completed
direct scope is distinct from inherited signature completeness and known C
prototype status. No allocation, I/O, recursion or target access is introduced.

Authored tree views cover all supported callable tags, interspersed/nested
entries, empty and zero-capacity scopes, repeated unspecified markers, direct
type/reference facts, duplicate fields, malformed flags and invalid ancestry.
Boundary cases include count/capacity arithmetic, invalid requests preserving
state, failure getters preserving unavailable output and progress exhaustion
without an active child. A 512-level nested scope scans iteratively. Restart at
each successive step exposes a result only after complete scope capture.

The native harness independently scans complete trees by immediate parent and
checks every returned record's order, coordinates, kind and raw selections.
Full cursor/arena charges are reserved and released within its unchanged 4 MiB
construction allowance. Focused GCC composition reported 2,192 callable queries,
4,505 formal records and 17 unspecified markers; Clang sanitizer composition
reported 1,224 queries, 2,438 formal records and eight unspecified markers. These
are per-query observations of different compiler-produced metadata, including
the self-inspected harness, not equivalent-corpus comparisons or production sizing.

Evidence under `build/se06-parameters-evidence-20261121/` retains environment,
logs/statuses, input patch, copied compiled inputs and their SHA-256 manifest.
The final snapshot contains 328 files: Makefile and all source/header/test inputs.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-parameters-focused-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-parameters test-symbol-elf-native`; `focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-parameters-ci-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-parameters-sanitize-20261121 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-parameters test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 75 production source files; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-parameters-static-tests-20261121 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

Normal `make` passed (`normal-make`, exit 0). Documentation checks covered 229
internal references without errors; whitespace checks passed. All 328 frozen
compiled inputs remained unchanged through the final checks.

These are local host checks, separate from hosted CI, physical qualification,
maintainer acceptance and production sizing. Inherited parameter reconciliation,
callable/type interpretation, supported complete/partial signatures and bounded
concrete-inline details remain SE06 work. Source/ranges, frontend publication
and consumers retain independent gates. The earlier intermittent keybinding
snapshot failure remains [unresolved historical evidence](#language-and-inline-constants--2026-11-21).
Fresh comparable STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional validation
remains required before the subsystem merge and planned v0.3.0 release.


## Inherited flag presence — 2026-11-22

Implemented the [semantic flag traversal](architecture.md#inherited-dwarf-flag-presence-se06-partial)
for artificial, prototyped and lvalue/rvalue-reference attributes over completed
relationship graphs. Missing fields and physical zero flags continue inheritance;
nonzero flags retain each physical owner. Duplicate or malformed fields and
inconsistent dependencies expose typed failure without a result prefix. The
existing physical attribute-owner selector is unchanged.

An earlier uncommitted draft incorrectly treated zero as a false override. It was
rejected after checking DWARF 5 Section 7.5.4, and the corrected tests explicitly
require zero-to-true inheritance. The rejected draft and finding remain under
`build/se06-inherited-flag-draft/rejected-physical-zero-override/`; its earlier
passing expectations are not evidence for the corrected implementation.

Maintained tests cover missing/zero distinction, multiple owners, shared ancestry,
all four fields, invalid effective forms, duplicates, incomplete graphs and
inconsistent target coordinates. Wrong supplied context preserves the source
request. Capacity/arithmetic rejection preserves prior state; progress exhaustion
fails explicitly. A 512-node zero chain and restart at successive steps exercise
bounded traversal. Native composition independently scans decoded attributes and
relationships, including formal parameters, within its unchanged 4 MiB allowance.
A supplementary sanitizer probe exercised a zero flag inheriting a nonzero
foreign-unit owner; this case is now also included in the maintained unit target.

Evidence directory: `build/se06-inherited-flag-evidence-20261122/`. It retains
commands, environment, full logs/statuses, input patch, copied compiled inputs
and SHA-256 manifest for 331 files. The initial analyzer run rejected a signed
bitwise operand in the graph-mask check; explicit unsigned operands corrected it.
The original snapshot and failed log are retained outside `final/`. Focused,
sanitizer, analyzer and test-compilation checks passed on the corrected snapshot.

The corrected full baseline stopped at the existing tmux keybinding assertion
`tests/integration/test_keybinds_tui.c:619` (`final/test-ci`, exit 2). The retained
preferences assign Ctrl+N to Quit (index 27), while Next control (index 28) is
unset. `keybind-investigation/` contains that file, the unchanged focused rerun,
and an isolated diagnostic copy retaining every assertion while recording the
requested action and screens. Both reruns passed (exit 0); the diagnostic run
clicked the expected Next control row and saved Next control=-14, Quit=0. The
cause of the original failure remains unestablished. No tracked application or
keybinding test changed, no assertion was relaxed, and isolated passes do not
substitute for a complete baseline. The fresh complete rerun passed on the same
331 frozen inputs (`final/verified-test-ci`, exit 0), including the unchanged tmux
keybinding suite. This does not establish a cause or fix for the earlier failure.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-inherited-flag-final-focused-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-inherit test-symbol-inherited-flag test-symbol-elf-native`; `final/focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-inherited-flag-verified-ci-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `final/verified-test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 make BUILD_DIR=build/se06-inherited-flag-final-sanitize-20261122 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-inherited-flag test-symbol-elf-native`; `final/sanitize`, exit 0. |
| Static analysis | `make analyze`, 76 production sources; `final/analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-inherited-flag-final-static-tests-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `final/test-compilation`, exit 0. |

GCC native composition reported 34,652 flag queries, 2,680 found, 31,972 absent
and 1,649 indirect owners; Clang sanitizer composition reported 22,328 queries,
1,266 found, 21,062 absent and 245 indirect owners. These are observations of
different compiler-produced metadata, including the self-inspected harness,
not equivalent-corpus comparisons or production sizing.

Normal `make` passed (`final/normal-make`, exit 0). Documentation checks covered
232 internal references without errors; whitespace checks passed. All 331 frozen
compiled inputs remained unchanged through the final checks.

These checks do not establish language/tag applicability, implicit-object
handling, method qualification, complete signatures, production sizing or
SE06/F07 acceptance. Hosted CI and physical target validation remain separate.
Inherited parameter reconciliation, supported signature recipes and bounded
concrete-inline details remain SE06 work. The earlier intermittent keybinding
snapshot failure remains [unresolved historical evidence](#language-and-inline-constants--2026-11-21).
Fresh comparable STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional validation
remains required before the subsystem merge and planned v0.3.0 release.


## Inherited reference targets — 2026-11-22

Implemented [type/object-pointer target resolution](architecture.md#inherited-dwarf-reference-targets-se06-partial)
from exact physical owners. Each fact retains its owner selection, raw attribute,
reference operand and physical target. Equal targets do not merge distinct owners;
completed absence retains the captured graph and examined slots. Type equivalence,
implicit-object semantics and complete signatures remain separate work.

Authored views cover relative/absolute/type-signature references, indirect forms,
foreign owner units, equal and distinct targets, missing dependencies, malformed
classes, unsupported supplementary references and duplicate fields. A later
ambiguous signature withholds the entire result after an earlier target resolved.
Wrong target context or changed raw source preserves the pending request.
Rejected replacement initialization preserves the completed state and both full
arenas. Arithmetic/progress boundaries and restart at successive steps remain
explicit. These models complement encoded decoder fixtures; they do not replace them.

Native composition independently scans decoded attributes and relationships and
checks all returned owner/target identities. It includes formal-parameter graphs
as well as callable/data graphs. Fixture object pointers target formal children
of their exact physical owners. Earlier ELF, context, qualified-name, locality,
inline and flag assertions remain enabled. No target access is introduced.

The first GCC native run exhausted the unchanged 4 MiB construction allowance in
the test harness (`build/se06-inherited-reference-preflight-20261122/focused`, exit 2).
A diagnostic run (`scope-diagnostic`, exit 2) recorded 4,100,208 bytes already
charged, a further 114,264-byte scope buffer requested and nine retained inputs.
Each input unnecessarily retained full 64-entry graph and anchor arenas.
The harness now builds with those same capacities, then copies every completed
record into fully charged compact ownership. Scratch and retained copies remain
charged concurrently until transfer completes; cleanup releases the compact
charge only after freeing its allocations. No fixture, assertion or ceiling was
relaxed. The earlier fixed-buffer source remains in the ignored reference draft;
the failure logs retain the observed allocation boundary.

Focused composition passed after compaction (`compact-scopes` and
`parameter-composition`, exit 0). The observed retained-scope peak was 20,336 owned
bytes for the GCC corpus and 18,960 for the Clang sanitizer corpus, each with up to
ten retained inputs. These are harness observations of different compiler-produced
metadata, including self-inspection, not equivalent-corpus comparisons, RSS
measurements or production sizing. Clang ASan/UBSan also passed with
`ASAN_OPTIONS=detect_stack_use_after_return=1` (`sanitize`, exit 0).
The preflight logs and statuses are under
`build/se06-inherited-reference-preflight-20261122/`.

Final evidence is under `build/se06-inherited-reference-evidence-20261122/`, with
environment, complete logs/statuses, input patch, copied compiled inputs and a
SHA-256 manifest for 334 files. All final checks below passed on that frozen set.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-inherited-reference-final-focused-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-inherit test-symbol-inherited-reference test-symbol-inherited-flag test-symbol-elf-native`; `focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-inherited-reference-ci-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 make BUILD_DIR=build/se06-inherited-reference-sanitize-20261122 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-inherit test-symbol-inherited-reference test-symbol-inherited-flag test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 77 production sources; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-inherited-reference-static-tests-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

Normal `make` passed (`normal-make`, exit 0). Documentation checks covered 233
internal references without errors; whitespace checks passed. All 334 compiled
inputs remained unchanged through the final checks.

These are local host results, separate from hosted CI, physical validation,
production sizing and maintainer acceptance. Supported type recipes, source
parameter-list reconciliation, implicit-object/qualifier handling,
bounded concrete-inline details and composed acceptance remain SE06 work. D04,
frontend evidence/publication, runtime bindings and consumer acceptance retain
independent gates. The earlier keybinding failures remain unresolved observations;
passing reruns do not establish their cause. Fresh comparable STM32/ARM,
ESP32/Xtensa and ESP32/RISC-V validation remains required before subsystem merge
and the planned v0.3.0 release.


## Bounded metadata type recipes — 2026-11-22

Implemented the [descriptive type profile](native-symbol-engine.md#descriptive-type-recipes-se06-partial)
over exact relationship, qualified-name and inherited-reference facts.
The constructor chain preserves modifier order and physical dependencies, ending
at a validated opaque name or an explicit partial terminal. Named aliases and
records do not imply underlying-type or layout validation. No GDB expression,
canonical type, runtime binding or access permission follows from completeness.

Authored completed-child views exercise 512 iterative nodes, cycle rejection,
missing/unsupported constructors, alternative physical targets, stale child
context and exhausted capacity. Wrong context preserves the pending request;
rejected replacement initialization preserves the completed state and arena.
Explicit discard ends the borrowed result lifetime without changing caller-owned
storage. Coordinator models complement actual encoded metadata validation.

Native composition follows actual type references and constructs the required
relationship and qualified-name evidence. It verifies the recipe while every
child view remains alive, then discards it before releasing name/scope evidence.
All earlier native assertions remain active under the unchanged 4 MiB harness
allowance. GCC preflight reported 8,681 queries, 8,479 complete recipes and 202
explicit partials, with depth up to four. Clang prototype composition reported
5,795 queries, 5,107 complete and 688 partial, also with depth up to four. These
are observations of different self-inspected compiler corpora, not equivalent
corpus comparisons or production sizing.

The ignored C++17 edge study at `build/se06-signature-edge-study-20261122/`
retains source, compiler versions, build/run commands and readelf dumps for GCC
and Clang, DWARF 4/5 and O0/O2. All eight binaries built and ran. Adding them to
the Clang type-recipe probe passed: 6,157 queries, 5,413 complete and 744 partial
(`build/se06-type-recipe-draft/native-edge-preflight`, exit 0). Observed GNU
formal-parameter packs remain a separate callable-signature coverage obligation;
a direct empty parameter inventory cannot silently describe such a pack as empty.
These compiler studies are development evidence, not maintained fixture coverage
or physical qualification. Prototype source/logs remain in the ignored draft.

The initial full source snapshot passed focused checks, sanitizers, static analysis,
test compilation and the fortified baseline. A subsequent negative regression
found that a type reference landing on a known non-type DIE was incorrectly
classified as an unsupported partial constructor (`non-type-target`, exit 1).
The corrected classifier rejects recognized non-type targets as malformed and
retains unknown/deferred constructors as partial. Version-5 tag meanings are not
assumed for version-4 extensions. Tests cover initial and later offending targets,
exact failure coordinates and no successful prefix. The corrected regression and
native sanitizer probe passed (`non-type-target-fixed`, `non-type-candidate` and
`non-type-native`, exit 0). These logs are under the preflight directory. The
initial complete snapshot/logs remain retained.

The corrected frozen snapshot passed every final check listed below. Evidence is
under `build/se06-type-recipe-evidence-20261122/final/`: complete logs/statuses,
environment, input patch, copied compiled inputs and verified SHA-256 hashes for
337 files. These checks preceded the later formatting-only source changes; they
are evidence for that recorded snapshot rather than a fresh full run of the
subsequent tree.

| Check | Command and recorded result |
|---|---|
| Focused components/native composition | `make BUILD_DIR=build/se06-type-recipe-verified-focused-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-type-recipe test-symbol-elf-native`; `focused`, exit 0. |
| Fresh fortified host baseline | `TERM=xterm-256color make BUILD_DIR=build/se06-type-recipe-final-ci-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3 test-ci`; `test-ci`, exit 0. |
| Sanitizers | `UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 make BUILD_DIR=build/se06-type-recipe-final-sanitize-20261122 CC=clang CPPFLAGS=-D_FORTIFY_SOURCE=3 CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test-symbol-type-recipe test-symbol-elf-native`; `sanitize`, exit 0. |
| Static analysis | `make analyze`, 78 production sources; `analysis`, exit 0. |
| Fortified test compilation | All `tests/unit/*.c`, `tests/integration/*.c` and `tests/support/*.c` object targets with `BUILD_DIR=build/se06-type-recipe-final-static-tests-20261122 CPPFLAGS=-D_FORTIFY_SOURCE=3`; `test-compilation`, exit 0. |

The subsequent source formatting preserved all C tokens, comments and literals;
normal `make` passed (`build/private-format-20261122/make.log`, exit 0).
No full baseline or static-analysis rerun was performed for formatting alone.
Local host results do not establish hosted CI, physical qualification, production
sizing or SE06/F07 acceptance. Callable parameter reconciliation,
implicit-object/qualifier rules, return interpretation, bounded concrete-inline
details and composed acceptance remain SE06 work. Frontend evidence/publication,
D04, runtime bindings and consumers retain separate gates. Fresh comparable
STM32/ARM, ESP32/Xtensa and ESP32/RISC-V validation remains required before
subsystem merge and the planned v0.3.0 release.


## Non-split type-unit callable fixture — 2026-11-22

Added `tests/fixtures/native/symbols/type_units.cpp` to the maintained native
metadata target. It builds with DWARF 4, `-fdebug-types-section`, optimization
and `-fno-inline`, then runs before metadata inspection. The class has two
ref-qualified instance methods and one static method, each with an explicit
parameter. Exact specification references, rather than names, connect the
three definitions to their declarations in the type-signature container.

The GCC fixture contains three reduced declarations without formal children or
object-pointer attributes. Their definitions retain parameter children, and the
two instance definitions retain object pointers. The Clang fixture retains
formal children in all three declarations instead. Both forms were observed
with the same source. The maintained checks require the three exact links,
type units and definition parameter/object facts while recording the number
of reduced declarations separately. Compiler-specific child omission is not a
universal requirement. No earlier assertion or resource ceiling was relaxed.

The complete focused native metadata target passed with the new fixture:

```sh
make BUILD_DIR=build/se06-type-recipe-verified-focused-20261122 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-elf-native
```

Its final log/status are under
`build/se06-type-unit-fixture-evidence-20261122/` (`focused`, exit 0), with copied
changed inputs, their hashes and tool/environment information. Earlier GCC
composition and the separate Clang build/readelf/native probe are retained in
`build/se06-type-unit-signature-study-20261122/`. The Clang probe used
`clang++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -gdwarf-4 -O2 -fno-inline -fdebug-types-section`
and the maintained harness's `--type-units-dwarf4` mode; build and native probe
both exited 0. GCC reported three reduced declarations; Clang reported zero.
Both reported three exact specification-linked parameter definitions and two
with object pointers. This extends maintained coverage of the earlier
[development study](#bounded-metadata-type-recipes--2026-11-22); it does not
establish callable source selection or complete signature semantics.

Normal `make` passed (`normal-make`, exit 0); whitespace checks and 237 internal
document references passed. The fresh full fortified baseline, complete static
analysis and fortified compilation of all test sources remain pending for this
committed batch.
These local focused observations are separate from hosted CI, production
sizing, SE06/F07 acceptance and physical target qualification.

The subsequent owner-run local verification passed on a clean committed tree:
144 individual test commands returned zero, all 78 production sources completed
static analysis without actionable diagnostics, and all 136 C test sources have
recorded fortified compilation commands. The 396 recorded input hashes remained
unchanged. Complete logs, command records and the aggregate summary are retained
under `build/se06-type-recipes-owner-20261122/`. This closes the pending host
verification for that batch; it does not resolve historical intermittent
keybinding failures or establish hosted CI, physical qualification or SE06
acceptance.


## Exact parameter correspondence — 2026-11-22

Implemented [physical parameter links](architecture.md#exact-parameter-correspondence-se06-partial)
while retaining each callable's independent ordered inventory. Authored models
and native composition initially passed. A negative model then demonstrated that
membership in the captured callable set did not establish a path from the source
callable to the referenced parameter's owner (`parent-path-negative`, nonzero).
The coordinator now validates that path with caller-owned bounded reachability
workspace. It rejects contradictory correspondence within each inventory pair
without publishing a prefix. The initial negative log remains preserved under
`build/se06-parameter-links-20261122/`.

The corrected focused unit and native checks passed (`paths-unit` and
`paths-native`, exit 0). Native composition reported 2,611 queries, 2,932 exact
links and 106 empty inventories. Clang ASan/UBSan unit checks also passed
(`sanitize`, exit 0). These observations precede later whitespace and boundary-test
additions; final focused checks for the completed step are recorded separately.
They are development evidence, not production sizing or a complete signature
claim. No type equality, name matching or positional correspondence is inferred.

Final focused evidence is retained under
`build/se06-parameter-links-evidence-20261122/`, with copied changed compiled
inputs, hashes, tool versions and full logs/statuses:

- `focused`: fortified `test-symbol-parameter-links test-symbol-elf-native`, exit 0.
- `clang-type-units`: the native harness with the retained Clang type-unit fixture,
  exit 0; 46 correspondence queries, eight links and 11 empty inventories.
- `sanitize`: Clang ASan/UBSan unit and native targets, including stack-use-after-return
  detection, exit 0; native composition reported 1,441 queries, 426 links and 63
  empty inventories. This is a different compiler/self-inspection corpus.

These runs cover the copied `inputs/` snapshot. The subsequent
`reviewed/inputs/` snapshot clarifies unavailable graph-cursor diagnostics and
passes parent checks by reference, avoiding whole graph-node copies. Its fortified
unit target passed (`reviewed/unit`, exit 0), and normal `make` passed
(`reviewed/normal-make`, exit 0). Whitespace checks and 239 internal document
references passed. No source-list choice or type comparison was introduced by
those changes. The final full baseline and complete static analysis remain
pending for the committed tree.

Source-list selection and coverage, implicit-object and method-qualifier rules,
return interpretation, complete callable recipes, bounded concrete-inline
details and composed SE06 acceptance remain open. Full host verification for
this step remains pending after its commit; no full baseline or complete static
analysis has been rerun during its development.


## Keybinding navigation completion — 2026-11-22

The owner-run full verification of the parameter-correspondence batch
(`8a48ece4a56c0c6b5fb3ffc56887cc05651a0f4c`) recorded one failure among
145 individual test commands: the real-tmux keybinding harness could not find
Next control (action 28) in its current 60×112 screen. All other test commands,
static analysis of 79 production sources and fortified test-source compilation
completed successfully. The clean-tree record, 399 input hashes and complete
logs remain under `build/se06-parameter-links-owner-20261122/`. The private
aggregate summary correctly identifies the failed command despite the test
stage's zero Make exit status. This run is failed, not an accepted baseline.

The harness sent Home and up to 28 Tabs, then waited 100 ms before locating a
row for its next mouse click. The retained failed screen still showed the first
viewport. An unchanged diagnostic copy passed in isolation; that pass does not
explain away the failure. A controlled probe removing the navigation settle
interval observed missing rows for actions 9, 10 and 14 become visible after
pumping output alone, without additional input. That probe later failed another
capture expectation and remains failed evidence, not a passing regression run.
These observations demonstrate the stale-screen risk; they do not establish the
cause of every historical intermittent keybinding failure.

Navigation now sends Enter after the key burst, waits for capture, verifies the
exact requested row's existing capture-border assertions, then cancels capture
before using its coordinates. Input ordering and an observable response replace
the fixed-delay assumption. No application behavior or assertion was relaxed.
A separate negative copy deliberately omitted the last Tab for Next control;
it failed the exact-row capture assertion as expected (exit 1).

Focused fortified compilation and complete actual-GDB keybinding workflows
passed directly and through isolated tmux (`fixed-direct` and `fixed-tmux`, exit
0). Both used the frontend and fixture from the owner-run fortified build:

```sh
make BUILD_DIR=build/se06-parameter-links-owner-20261122/build \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  build/se06-parameter-links-owner-20261122/build/test-keybinds-tui
build/se06-parameter-links-owner-20261122/build/test-keybinds-tui \
  "$PWD/build/se06-parameter-links-owner-20261122/build/the-bugger" \
  "$PWD/build/se06-parameter-links-owner-20261122/build/debug-fixture"
TB_KEYBINDS_TEST_TMUX=1 \
  build/se06-parameter-links-owner-20261122/build/test-keybinds-tui \
  "$PWD/build/se06-parameter-links-owner-20261122/build/the-bugger" \
  "$PWD/build/se06-parameter-links-owner-20261122/build/debug-fixture"
```

Logs, statuses, diagnostic copies, changed test input, supporting input hashes
and tool versions are retained under `build/keybind-navigation-fix-20261122/`.
Normal `make` and whitespace checks passed. A subsequent fresh full baseline,
static analysis and fortified test compilation remain pending. Local focused
checks do not establish hosted CI, physical qualification or SE06 acceptance.


The subsequent owner-run full verification passed on clean commit
`85b22dfe716486b8e143fdcbeccc7ae6dd2fb0e1`: all 145 individual test commands
returned zero, including the real-tmux keybinding workflow. Analysis completed
for all 79 production sources without actionable diagnostics, and all 137 C test
sources have recorded `_FORTIFY_SOURCE=3` compilation commands and object files.
All 399 recorded input hashes remained unchanged. Logs and the aggregate summary
are retained under `build/se06-keybind-navigation-owner-20261122/`. This closes
the pending local host verification for that batch; it does not establish a cause
for every older intermittent failure, hosted CI, physical qualification or SE06
acceptance.


## Callable parameter-source selection — 2026-11-22

Implemented the [source-inventory profile](native-symbol-engine.md#callable-parameter-sources-se06-partial)
over validated callable graphs, independent direct inventories and exact
parameter correspondence. Selection retains potentially reduced signature-container
declarations, follows abstract origins when concrete children are omitted and
preserves ambiguity without name, position or type matching. Unknown direct-child
constructs and missing explicit parameter links remain partial. Intermediate
inventories are checked even when the concrete root has no formal children.
Implicit-object interpretation, method qualifiers, returns and complete callable
recipes remain open; an empty selected list is not an empty C prototype claim.

Focused verification used:

```sh
make BUILD_DIR=build/se06-parameter-source-focused-20261122 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-parameter-source test-symbol-elf-native
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
  make BUILD_DIR=build/se06-parameter-source-sanitize-20261122 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-parameter-source
```

Both passed (exit 0). The final native target reported 2,689 correspondence
queries and 3,012 links; source selection reported 2,504 READY and 185 PARTIAL
results, with six potentially reduced inventories examined. Counts include
repeated captured scopes and frontend self-inspection, not unique semantic
functions or production sizing. All earlier assertions and the unchanged 4 MiB
construction allowance remained active. The sanitizer run covers the new unit
coordinator and its direct dependencies, not the complete native target or suite.

A supplementary native probe used the retained Clang-built non-split type-unit
fixture, the focused debug fixture and DWARF 4 relationship fixture (exit 0).
It reported 30 READY and 16 PARTIAL selections and six potentially reduced
inventories. Clang retained declaration parameters where GCC omitted them;
both shapes preserve the separate definition inventory. This is bounded native
producer evidence, not qualification of every compiler/version or cross-unit
runtime behavior. Authored unit models cover separate source units.

Complete logs/statuses, exact commands, copied changed compiled inputs, their
hashes and tool versions are retained under
`build/se06-parameter-source-evidence-20261122/`. Normal `make`, whitespace and
internal document-reference checks are recorded with the final snapshot.
The fresh full fortified baseline, complete static analysis and fortified
compilation of all test sources remain pending after this implementation batch.
No hosted CI, physical target validation, SE06 acceptance or F07 acceptance is
claimed.


## Parameter-source analyzer corrections — 2026-11-22

The owner-run full verification of the parameter-source batch on clean commit
`1f3b2006504b15e9e28cdc6d914bd626d075e0f5` passed all 146 individual test
commands and fortified compilation of all 138 C test sources. Its 402 recorded
inputs remained unchanged during the run. Static analysis failed with 11
warnings treated as errors in `parameter_source.c` and its header: signed
operands in bitwise expressions and adjacent numeric helper parameters that
could be swapped. Complete failed-run evidence remains under
`build/se06-parameter-source-owner-20261122/`; this was not a passing baseline.

Reason-mask operations and shift counts now use explicit unsigned operands.
The child classifier receives a const DIE-entry pointer and a version, replacing
the adjacent numeric tag/version arguments. Values, selection rules and ownership
contracts are preserved; no analyzer exclusion or test assertion changed.

The fortified `test-symbol-parameter-source` target and a targeted `clang-tidy`
check of `src/symbol/parameter_source.c` with the existing analyzer/bugprone
policy passed (exit 0). The analyzer reported one suppressed non-user-code
warning and no actionable diagnostic. Normal `make` and whitespace checks passed.
Exact commands, full logs/statuses, copied changed inputs, their hashes and tool
versions are retained under
`build/se06-parameter-source-analysis-fix-20261122/`. Full verification of the
corrected batch remains pending; the targeted analyzer check does not replace
the complete analysis or fortified baseline. SE06 and physical acceptance remain
open.


The subsequent owner-run verification passed on clean commit
`568222af8fd37a0c3ba39f205598dfadaee43760`: all 146 individual test commands
returned zero, all 80 production sources completed analysis without actionable
diagnostics, and all 138 C test sources have recorded fortified compilation
commands and object files. All 402 recorded input hashes remained unchanged.
Complete logs and the aggregate summary are retained under
`build/se06-parameter-source-fixed-owner-20261122/`. This closes the pending
local host verification for parameter-source selection, without establishing
hosted CI, physical qualification or SE06 acceptance.


## Descriptive callable composition — 2026-11-22

Implemented the [callable metadata grammar](native-symbol-engine.md#descriptive-callable-recipes-se06)
as one composed delivery covering source inventories, returns, parameter types,
implicit objects, artificial arguments, C prototypes and supported method
qualifiers. Names, source lists and type descriptions remain separate physical
facts; the resulting structured recipe is not a GDB expression or ABI proof.
Partial reasons preserve unsupported coverage, unresolved object mappings,
alternative types and the DWARF 4 ref-qualifier boundary. Absent return metadata
does not choose C++ void/constructor/destructor syntax.

Unit models cover exact origin-mapped object identity, static/instance/ordinary
contexts, pointer-object versus pointee qualifiers, conflicting ref flags,
missing/alternative types, C prototype absence, variadic markers, stale child
contexts, resource failure after valid work, a 520-constructor object type and
safe discard at every suspended prefix of a small composition.

The native integration retains child metadata before temporary providers end,
then discards the callable before freeing its complete dependency closure. Initial
native runs failed within the unchanged 4 MiB construction allowance. The first
failure requested 115,624 bytes with 4,092,304 already charged; a subsequent
string-reader request needed 65,776 bytes with 4,182,536 charged. Both failures
occurred before retained callable snapshots were constructed. Full logs and
GDB budget/backtrace observations remain under
`build/se06-callable-work-20261122/` (`focused`, `compact-focused` and the two
`budget-investigation` records). These were failed development runs; exact
pre-split working-tree snapshots were not retained, so those observations are
not a reproducible production sizing measurement.

Temporary graph construction now grows within its existing 64-node harness
bound and charges its actual capacity; context scratch uses the completed graph
count. New callable support resides in a separate C source so the harness's
self-inspected debug units stay bounded. The corrected native run passed
(`split-focused`, exit 0) without increasing the construction ceiling, reducing
metadata assertions or dropping self-inspection. Helper balance checks include
exactly the independently retained snapshot charges, and final cleanup restores
the preceding budget.

Focused fortified unit/native checks and Clang ASan/UBSan checks, including
stack-use-after-return detection, use:

```sh
make BUILD_DIR=build/se06-callable-focused-20261122 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-callable test-symbol-elf-native
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
  make BUILD_DIR=build/se06-callable-sanitize-20261122 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-callable test-symbol-elf-native
```

The final fortified run reported 2,495 complete and 388 partial callable recipes;
the Clang sanitizer self-inspection corpus reported 1,212 complete and 386 partial
recipes. Both included seven instance-member observations and zero unavailable
callables. These are different compiler/self-inspection corpora, not comparative
performance or sizing measurements. A supplementary retained Clang type-unit
probe passed with 24 complete, 16 partial and six explicitly unavailable callable
recipes. That within-unit provider does not qualify every producer-specific
context/type dependency; unavailable results remain unavailable.

Final logs/statuses, changed compiled inputs, hashes, commands and tool versions
are retained under `build/se06-callable-evidence-20261122/`. Normal `make` and
internal document consistency checks accompany the completed snapshot. The full
fortified baseline, complete static analysis and fortified compilation of all C
test sources remain pending for this committed batch. No complete-production,
hosted CI, physical qualification or SE06/F07 acceptance is claimed. Concrete-inline
detail inventories and composed SE06 acceptance remain open.

### Callable composition analysis correction — 2026-11-22

The subsequent owner-run verification on clean commit
`55923efa505dcdb2c59a262b8f6eaa2f8e4dcc1c` passed all 147 individual test
commands and fortified compilation of all 140 C test sources. Recorded inputs
remained unchanged during the run. Complete static analysis failed on one
`bugprone-branch-clone` diagnostic in `mapped_object`: missing object mappings
and disagreement between mapped parameters used identical failure branches.
Full logs and statuses remain under `build/se06-callable-owner-20261122/`.

The two failure conditions now share one branch. Initial mapping, agreement,
failure state and subsequent bounded processing retain their existing behavior.
The focused fortified callable unit test and targeted `clang-tidy` check of
`src/symbol/callable.c` with the existing analyzer/bugprone policy passed
(exit 0). The analyzer emitted one suppressed non-user-code warning and no
actionable diagnostic. Normal `make` and whitespace checks passed. Commands,
logs/statuses, copied source, input hash and tool versions are retained under
`build/se06-callable-analysis-fix-20261122/`. Full verification of the corrected
batch remains pending; SE06 acceptance and physical qualification remain open.

Complete `make analyze` subsequently passed (exit 0) on clean commit
`9746bdf`, processing all 81 production sources without actionable diagnostics.
Full output, status, command, compiler version and tree identity remain under
`build/se06-callable-analysis-closeout-20261122/`. Together with the earlier
passing 147-command host regression and fortified test-source compilation, and
the focused post-correction unit test, this closes local verification of the
equivalent-condition mapping correction. It adds no hosted or physical evidence.

## Concrete-inline inventories and composed SE06 review — 2026-11-22

Implemented the [single-unit inline inventory contract](native-symbol-engine.md#concrete-inline-details-se06),
completing the remaining SE06 implementation scope within its supported metadata
grammar. Each physical inline instance retains its direct parent, validated
relationship graph and independent direct call-site selections. Line/file/range
interpretation, multi-unit indexing, frontend details and live actions remain
separate gates. The [composed coverage matrix](testing.md#concrete-inline-details-and-composed-se06-checks)
links existing definition, relationship, name, signature and inline tests.

Focused fortified checks passed for the 21 SE06 unit targets in that matrix and
`test-symbol-elf-native` (exit 0). The new unit models cover shared origins,
nested instances, equal coordinates without identity merging, absent versus
zero/full-width values, unsupported coordinate forms, duplicate/malformed fields,
stale dependencies, late failure with no prefix, bounded 520-instance traversal
and discard at every small-operation prefix. A completed-child model retains an
origin in another unit; that composition check is not encoded cross-unit producer
qualification. Final additional unit cases and focused Clang ASan/UBSan unit
checks also passed.

An initial native integration run failed while reserving a whole-unit arena under
the unchanged 4 MiB construction allowance (`native.log`, exit 2). The integration
now accounts available arena capacity while retaining space for graph copies and
reports explicit resource exhaustion when the complete inventory cannot fit.
Graph-copy reservation failure follows the same typed failure path. Failed
inventories expose no prefix, and all previous decoder assertions and exact
budget restoration remain active. The failed log and partial source/binary
snapshot are retained; they are development evidence, not production sizing.

The corrected composed native run completed 55 unit inventories, 923 physical
instances and 2,769 direct call-site constants, with zero partial/unavailable
inventories and one explicit exhausted inventory. The separate Clang ASan/UBSan
unit/native run, with stack-use-after-return detection enabled, completed 56
inventories, 341 instances and 1,022 constants without partial, unavailable or
exhausted outcomes (exit 0). These self-inspection corpora differ by compiler;
C++ fixtures used the default fixture compiler, not a comprehensive Clang
producer matrix. The bounded native provider remains within one unit and does
not qualify every producer or cross-unit dependency profile.

Commands, logs/statuses, source snapshots/hashes and tool versions remain under
`build/se06-inline-details-evidence-20261122/`. Normal `make`, whitespace/style
review and internal documentation-link checks passed. The supported SE06 code
is implemented; its final complete fortified host baseline, complete analysis
and fortified test-source compilation remain pending. Focused success establishes
neither maintainer acceptance, hosted CI, production sizing nor physical/F07
acceptance. SE07 and later consumer gates remain unimplemented.

## SE06 delivery closeout — 2026-11-22

The final owner-run local host verification passed on clean commit
`b7e579cd46a87ba8e61a5df07260cab20ad5c765`. All 148 individual test commands
returned zero, complete static analysis processed all 82 production sources
without actionable diagnostics, and all 142 C test sources have recorded
fortified compilation commands and object files. All 412 recorded input hashes
remained unchanged. The three stage statuses, individual command results and
complete logs under `build/se06-final-owner-20261122/` were checked against
the tested tree and retained outputs.

The run includes the supported complete/partial callable grammar and concrete
inline inventories. Native integration retained 923 distinct inline instances
and 2,769 direct call-site constants across 55 completed unit inventories;
the larger self-inspection inventory reported its expected explicit resource
exhaustion without publishing a prefix. That outcome does not increase the
construction allowance or establish production sizing.

The maintainer accepted the SE06 delivery and requested its final closeout after
the passing run was reviewed. This completes SE06's supported metadata foundation.
Hosted CI, broader producer/cross-unit qualification, frontend integration,
SE10 production sizing and physical/F07 acceptance are not established by these
local results. SE07 begins the separate native line-table, source-provenance
and executable-range work.

## Numeric line-program foundation — 2026-11-23

Implemented the [initial SE07 decoder](native-symbol-engine.md#line-program-foundation-se07-partial):
fixed header/opcode-table framing and numeric line-program execution, with
independent line version, offset format, byte order and target address width.
Complete variable prologues, CU/file association, checksums, executable ranges
and Source preparation remain subsequent SE07 work. The existing Source workflow
is unchanged.

Focused fortified unit/native checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-line-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-line test-symbol-line-native
```

The unit matrix covers 64 combinations of versions 2–5, DWARF32/DWARF64, both
byte orders and address widths 1/2/4/8, each with nine feed sizes. Additional
cases cover VLIW quotient/remainder arithmetic, line/address limits, zero lines,
flags, sequence resets, dynamic legacy file records, exact contribution ends,
long extension operands, unsupported profiles, capacity failure and suspended
discard. All malformed/unsupported/resource outcomes expose no successful view.
The largest fixed prefix and a 520-row program exercise boundary and feed limits.
These authored programs do not qualify every producer or directory/file encoding.

Review against DWARF 5 Section 7.22 caught an overly restrictive initial boolean
check: any nonzero byte means true. The added `default_is_stmt = 255` case failed
before correction (`nonzero-boolean-negative`, exit 2) and passed afterward;
the preceding source and failed log are retained. The fix removes the 0/1-only
restriction without changing flag interpretation for existing fixture values.

The maintained native DWARF 4 and 5 C++ fixtures each decoded three tables,
62 rows and three terminated sequences, including exact ELF `main` addresses.
Every fixture CU header independently agreed on its address width; production
CU-to-line association is not inferred from that uniform fixture profile.
A separate GDB observation of completed row arrays matched all 62 address/line/
sequence-end tuples for each version against GNU
`readelf --debug-dump=decodedline --wide`. The comparison does not validate unresolved source names or runtime
addresses. Raw decoder observations and both reference dumps are retained.

Focused Clang ASan/UBSan unit/native checks, including stack-use-after-return
detection, passed (exit 0). Final unit checks after the zero-width request guard
also passed with fortification and sanitizers. Native fixtures used GCC 16.2.1;
the instrumented parser used Clang 23.1.5. GDB 18.1 and binutils 2.47 supplied
the supplementary row observations/reference. This is local Linux x86-64 evidence,
not a comprehensive compiler matrix or physical target qualification.

Exact commands, logs/statuses, source snapshots/hashes, comparison script/data and
tool versions remain under `build/se07-line-evidence-20261123/`. Normal `make`,
whitespace/style review and internal documentation-link checks passed. The
complete fortified baseline, full static analysis and fortified compilation of
all C test sources remain pending for this delivery. SE07 and F07 acceptance,
production sizing and physical regression remain separate gates.

### Numeric line-program full verification closeout

The maintainer reported a passing run under `build/se07-line-owner-20261123/`.
Inspection confirmed all three stages exited 0: the fresh fortified host baseline,
complete static analysis of 83 production sources, and fortified compilation of
all 144 C test sources. All 150 individual test-command records exited 0. The
416 recorded inputs remained unchanged throughout the clean-tree run. Compilation
commands and corresponding test objects were checked; analysis contained no
unsuppressed actionable diagnostics. This closes the first SE07 delivery's
pending full host checks, not SE07/F07 acceptance or physical qualification.

## Line file prologues and direct CU references — 2026-11-23

Implemented complete variable-prologue framing and unique direct root line-table
references under the [SE07 contracts](native-symbol-engine.md#line-program-foundation-se07-partial).
The prologue component preserves directory/file identity, encoded schema,
version-specific indexes, raw MD5 spans and unresolved string references. The
reference component retains exact backing, unit, root, attribute and abbreviation
provenance. Neither component opens source files or grants runtime authority.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-line-files-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-line test-symbol-line-files test-symbol-line-reference test-symbol-line-native
```

The prologue matrix covers versions 2–5, both offset formats/byte orders and nine
feed sizes. Authored cases cover duplicate basenames, inline/external strings,
raw 16-byte checksum spans, unsupported supplementary/indexed paths, repeated
vendor fields, the 255-field schema bound, exact/insufficient capacities,
oversized counts, 520 entries, long names, empty inventories, malformed
pairings, unknown framing, conflicting schemas, incomplete EOF and suspended
discard. Direct-reference cases examine 520-attribute scopes, including equal
duplicates separated by service slices, absence, invalid source context,
malformed values/spans, partial/type roots and indirect section-offset encoding.

The native harness now builds complete unit/abbreviation/tree inventories and
matches each direct CU line reference to a contribution reached by sequential
traversal. Each DWARF 4/5 fixture again produced three tables, 62 rows and three
sequences. Complete file prologues, row file indexes and explicit string-section
termination/length dependencies passed; ELF `main` addresses remain represented.
The existing compiled fixtures contain duplicate basenames/CUs. This does not
establish complete source paths, local-file correspondence or executable ranges.
Raw MD5 coverage is authored metadata, not a native checksum-verification result.

The first composed native run failed because its build-output descriptor did
not meet the protected-backing reader contract. The harness now copies each
fixture into a private file, relinquishes its writer, protects it read-only and
uses a close-on-exec read descriptor until cleanup. The corrected run passed;
production reader protections and original fixture files were preserved. The
failed log remains `native-unprotected-input.log` (exit 2); subsequent focused
and instrumented runs use the corrected harness.

Focused Clang ASan/UBSan prologue/reference/native checks passed (exit 0), with
stack-use-after-return detection and immediate undefined-behavior failure:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-line-files-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-line-files test-symbol-line-reference test-symbol-line-native
```

Evidence, command/status records, input snapshots/hashes and tool versions remain
under `build/se07-line-files-evidence-20261123/`. These are local Linux x86-64
checks with GCC 16.2.1 C++ fixtures and Clang 23.1.5 instrumentation. They do not
qualify other producers, compressed/split metadata, remote targets or physical
hardware. Complete fortified host regression, full analysis and compilation of
all C test sources remain pending for this delivery. Composed source provenance,
path mapping/checksum correspondence, executable ranges and Source preparation
remain SE07 work. Existing Source behavior, production sizing, frontend integration
and F07 acceptance retain their separate boundaries. Normal `make`, whitespace
review and all 262 checked internal documentation links passed.

### Full verification and schema-helper correction

Review of `build/se07-line-files-owner-20261123/` confirmed that the fresh
fortified baseline passed all 152 individual test commands and fortified
compilation passed for all 146 C test sources. The clean-tree run recorded
422 unchanged inputs. Complete analysis reached all 85 production sources but
exited 2 with one actionable diagnostic: the private schema-pairing helper's
adjacent `uint64_t` content/form parameters were easily interchangeable.

The helper now accepts the existing immutable schema record. The caller has
already assigned its form before validation, so the same content/form values
reach the unchanged pairing rules. No diagnostic suppression, test changes,
format-policy changes or resource-limit changes were introduced.

Focused fortified `test-symbol-line-files` and `test-symbol-line-native` checks
passed after correction (exit 0), using
`BUILD_DIR=build/se07-line-files-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3`.
The native DWARF 4/5 observations remain three tables, 62 rows and three
sequences per fixture. Logs and corrected input records are retained under
`build/se07-line-files-fix-20261123/`. The full passing test/compilation evidence
remains applicable to this behavior-preserving helper change; complete static
analysis remains pending on the corrected snapshot. SE07 acceptance and the
previously recorded integration/physical limitations remain outstanding.

### Schema-helper analysis closeout

The complete corrected analysis run exited 0 and processed all 85 production
sources. Inspection found no actionable diagnostics; 422 recorded inputs remained
unchanged. The full baseline/test-source compilation evidence above and corrected
focused checks therefore close this delivery's host verification. The original
failed analysis remains preserved, and the successful analysis log/status and
input comparison are under `build/se07-line-files-fix-20261123/`. This does not
establish hosted CI, SE07/F07 acceptance or physical qualification.

## Range lists and indexed tables — 2026-11-23

Implemented the [bounded range foundation](native-symbol-engine.md#code-range-foundation-se07-partial):
DWARF 4 range pairs, all standard DWARF 5 range records, and fixed address/range
contribution headers with checked entry lookup. Exact physical records and
operand spans remain separate from sorted half-open intervals. Indexed operands
request explicit captured dependencies; no section discovery or target access
occurs. Direct DIE low/high-PC interpretation and composed Source preparation
remain subsequent work.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-ranges-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-indexed-tables test-symbol-ranges \
  test-symbol-line-native test-symbol-ranges-native
```

The authored matrix covers both versions, both byte orders, numeric widths
1/2/4/8 and nine feed sizes. Table cases independently vary DWARF32/64 offset
representation. Checks cover every standard range kind, nonzero contribution
coordinates, exact index/offset bounds, wrong dependency supplies, missing versus
zero bases, explicit zero base-selection records, complete physical records,
unordered intervals, empty/adjacent intervals, overlap, reversed/overflowing
bounds, resource failure, incomplete EOF, unknown opcodes, wide LEB operands,
adjacent-list bytes, discard and 520 reverse-ordered intervals. Sorting and EOF
completion remain bounded across multiple service slices. Failed operations
expose no successful prefix.

Ordinary native DWARF 4/5 fixtures each produced two CU lists/two intervals and
retained the existing three line tables, 62 rows and three sequences. New builds
of the same maintained sources using function sections and sorted linking each
produced three CU lists/six intervals, three line tables, 65 rows and six
sequences. The disjoint fixtures exercise native unordered lists. Exact selected
CU range/base attributes, sequential list/contribution traversal, file-backed
executable segment containment and associated line-row coverage all passed.
No existing fixture source or application assertion was weakened.

All decoded begin/end interval multisets matched GNU `readelf
--debug-dump=Ranges --wide` for both versions and both native profiles: two
intervals per ordinary profile and six per disjoint profile. Raw observations,
reference dumps, comparison script and results are retained. This comparison
checks artifact-address intervals, not standalone entry points, instruction
boundaries or runtime addresses. Native GCC fixtures use `sec_offset` with no
address-index dependencies; authored cases separately exercise indexed forms.

Focused Clang ASan/UBSan checks of the table/range targets and disjoint native
composition passed (exit 0), including stack-use-after-return detection:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-ranges-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-indexed-tables test-symbol-ranges test-symbol-ranges-native
```

Commands, logs/statuses, tool versions and corrected input snapshots/hashes remain
under `build/se07-ranges-evidence-20261123/`. This is local Linux x86-64 evidence
with GCC 16.2.1 C++ fixtures, Clang 23.1.5 instrumentation and binutils 2.47, not
other-producer, remote or physical qualification. Complete fortified baseline,
full analysis and fortified compilation of all C test sources remain pending
for this delivery. Source paths/correspondence, complete code-location preparation,
production sizing, frontend publication and native actions retain their gates.

Normal `make`, whitespace/style review and 267 internal documentation-link checks
passed. The normal application binary was rebuilt; no Source UI behavior changed.

### Range-dispatch validation correction

Inspection of `build/se07-ranges-owner-20261123/` confirmed that all 155
individual test commands and fortified compilation of all 148 C test sources
passed. The run used clean commit `4fe0b38`, with 428 unchanged recorded inputs.
Complete analysis reached all 87 production sources but exited 2 with one
null-dereference diagnostic in range-list dispatch: an unrecognized internal
phase could bypass the byte-phase input checks and reach the fallback byte read,
including during zero-byte EOF completion.

Byte decoding now dispatches only for the three checked byte phases; an invalid
phase terminates with `INVALID` and exposes no completed view. Valid decoding,
indexed dependency requests and bounded zero-byte sorting retain their behavior.
Regression checks cover invalid phases with both EOF and available bytes,
including zero consumption and unavailable results. No diagnostic suppression or
existing assertion was weakened.

Focused fortified `test-symbol-ranges`, `test-symbol-line-native` and
`test-symbol-ranges-native` checks passed after correction (exit 0), using
`BUILD_DIR=build/se07-ranges-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3`.
The changed source also passed the complete configured analysis checks in a
focused invocation, and normal `make` passed. Corrected logs, commands and input
records are retained under `build/se07-ranges-fix-20261123/`; the original failed
run remains intact.

The full passing baseline and test-source compilation evidence remains
applicable to valid decoder behavior; the added regression checks passed in the
focused run. Complete analysis on the corrected snapshot remains pending.
SE07/F07 acceptance, hosted CI and physical qualification remain outstanding.

### Range-dispatch analysis closeout

Complete analysis on the corrected snapshot exited 0, processed all 87 production
sources and emitted no actionable diagnostics. All 428 recorded inputs remained
unchanged during the run. The passing full baseline/test-source compilation and
corrected focused checks therefore close this delivery's host verification.
The original failed run and corrected log/status/input comparison remain under
`build/se07-ranges-owner-20261123/` and `build/se07-ranges-fix-20261123/`.
This establishes neither hosted CI nor SE07/F07 or physical acceptance.

## Direct code attributes — 2026-11-23

Implemented the [direct code-attribute interpreter](native-symbol-engine.md#direct-code-attributes-se07-partial)
over complete physical unit/DIE views. Direct addresses, high-PC lengths,
address indexes, range-list offsets/indexes and explicit root table bases remain
distinct. Whole-scope uniqueness precedes interpretation; direct implicit
constants require exact abbreviation ownership. A complete direct numeric pair
produces checked artifact bounds. Indexed references remain unresolved metadata,
not runtime locations or action authority.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-code-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-code-attributes test-symbol-line-native test-symbol-ranges-native
```

Authored cases independently vary versions 4/5, offset formats, address widths
1/2/4/8 and step allowances 1–256. Checks cover complete absence, late equal
duplicates, direct/indirect forms, each supported scalar high-PC form,
`addrx`/`addrx1/2/3/4`, range offsets/indexes, zero indexes, root bases,
non-root selections and context mismatch rejection. A 520-entry abbreviation
table exercises bounded implicit-constant ownership checks. Missing/wrong
dependencies, conflicting ownership, unsupported constants, negative lengths,
reversed bounds, target-width/64-bit overflow, empty intervals, discard and
preserved outputs are covered. No existing fixture or assertion was weakened.

The native pipeline now interprets every DIE in both maintained fixture profiles.
Root facts feed the range decoder and remain cross-checked against independent
direct attribute selections. Direct intervals lie within file-backed executable
ELF segments. GNU `readelf --debug-dump=info --wide` independently matched every
physical DIE offset and both endpoints: 12 intervals per ordinary fixture and
11 per disjoint fixture, for both DWARF 4 and 5 (46 total). Existing line/range
observations remain unchanged. Native GCC fixtures use direct PCs and range
offsets; authored cases exercise indexed metadata separately, without claiming
resolved indexed addresses.

Focused Clang ASan/UBSan checks of the same three targets passed (exit 0), with
stack-use-after-return detection enabled:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-code-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-code-attributes test-symbol-line-native test-symbol-ranges-native
```

Logs/statuses, exact commands, input snapshots, tool versions, reference dumps
and comparison results are retained under `build/se07-code-evidence-20261123/`.
This remains local Linux x86-64 evidence with GCC 16.2.1 fixtures, Clang 23.1.5
instrumentation and binutils 2.47. Full fortified baseline, complete analysis and
fortified compilation of all C test sources remain pending for this delivery.
Source paths/correspondence and composed Source preparation remain SE07 work;
production inventories, indexed dependency composition, sizing, frontend/native
actions and physical qualification retain their separate obligations.

Normal `make` rebuilt the application successfully. Whitespace/style review and
273 internal documentation-link checks passed. No Source UI behavior changed.

### Direct code-attribute host verification

Inspection of `build/se07-code-owner-20261123/` confirmed successful fresh
fortified baseline, complete analysis and fortified test-source compilation.
All 156 individual test commands passed; all 149 C test sources had fortified
compile-command/object evidence. Analysis processed all 88 production sources
with no actionable diagnostics. The clean run recorded 431 unchanged inputs.
Full log/status/input review is retained alongside the focused evidence under
`build/se07-code-evidence-20261123/`. This closes the delivery's local host
verification, not hosted CI, SE07/F07 acceptance or physical qualification.

## Indexed-table association — 2026-11-23

Implemented the [table inventory/binding/entry contract](native-symbol-engine.md#indexed-table-association-se07-partial).
Complete sequential header inventories retain unknown framed versions and their
coverage limits. Explicit CU bases bind only to exact entries-array starts;
selected entries use bounded protected-file reads and preserve binding provenance.
Version classification now precedes version-5 header-shape requirements, so a
safely framed unknown version does not inherit a guessed version-5 layout.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-tables-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-tables test-symbol-tables-native test-symbol-indexed-tables \
  test-symbol-ranges test-symbol-line-native test-symbol-ranges-native
```

Authored retained-file cases cross ELF32/64, both byte orders, DWARF32/64,
address widths 1/2/4/8 and both table kinds. Each mixed-format scope contains
supported, opaque unknown-version, empty and adjacent contributions. Checks
cover exact versus interior bases, width mismatch, missing dependencies, complete
numeric entries, checked range targets and preserved failure state. A
520-contribution lookup requires three bounded steps at allowance 256. Injected
allocation/reservation failures, interrupted/short/error/EOF reads, changed
descriptor properties/replacement, late malformed headers, malformed selected
entries, unsupported selectors and cancellation all retained their expected
failure boundaries and restored owned charges. Empty sections still rejected
invalid descriptor properties. No existing fixture or assertion was weakened.

The maintained native harness composes sections, units, abbreviations, DIEs,
direct root/code facts, inventories, bindings and entry reads. The default GCC 16.2.1
fixture produced two range-table contributions with zero offset entries and no
indexed code facts. Additional builds of the same maintained sources with
Clang 23.1.5 produced three address contributions, 17 bound entries and 13 indexed
code facts. The function-section/sorted-link variant produced five total
contributions, 19 bound entries and 13 indexed code facts, including two range
offset entries. Both additional profiles explicitly required indexed observations;
their compiler/commands and logs are retained. Clang remains optional for these
additional producer checks, not a new default test/runtime dependency.

Independent libelf bytes matched every selected numeric entry. GNU binutils 2.47
`readelf --debug-dump=addr --wide`, CU `addr_base` metadata and
`readelf --debug-dump=Ranges --wide` independently matched exact physical tables,
indexes and values: 17 addresses per Clang profile and both disjoint-profile
range offsets, including their offset-array-relative targets (36 values total).
Those targets remain offsets, not production list-boundary proof.

Focused Clang ASan/UBSan checks passed (exit 0), including stack-use-after-return
detection, for `test-symbol-tables`, `test-symbol-tables-native` and
`test-symbol-indexed-tables`, using:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-tables-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-tables test-symbol-tables-native test-symbol-indexed-tables
```

The instrumented native harness also passed both Clang-produced profiles with
`--indexed`. Logs/statuses, commands, reference dumps, comparison results, tool
versions and exact input snapshots remain under
`build/se07-tables-evidence-20261123/`. Full fortified baseline, complete analysis
and fortified compilation of all C test sources remain pending for this delivery.
These are local Linux x86-64 metadata observations, not remote or physical
qualification. Complete list-boundary inventories, composed code-location
evidence, source provenance/paths and Source preparation remain SE07 work;
production sizing, frontend publication and live actions retain their gates.

Normal `make` rebuilt the application successfully. Whitespace/style review and
279 internal documentation-link checks passed. No Source UI behavior changed.

### Indexed-table host verification

Inspection of `build/se07-tables-owner-20261123-retry/` confirmed successful fresh
fortified baseline, complete analysis and fortified test-source compilation.
All 158 individual test commands passed; all 151 C test sources had fortified
compile-command/object evidence. Analysis processed all 89 production sources
with no actionable diagnostics. The clean run recorded 435 unchanged inputs.
Full log/status/input review is retained under
`build/se07-tables-evidence-20261123/full-review.json`. The original
`build/se07-tables-owner-20261123/` run was interrupted during compilation and
has no completed result; it is preserved separately. This closes local host
verification, not hosted CI, SE07/F07 acceptance or physical qualification.

## Range boundaries and composed code locations — 2026-11-23

Implemented the [boundary/composition contract](native-symbol-engine.md#code-location-composition-se07-partial).
The pure structural index retains exact encoded entry starts/ends and terminating
list ends before exposing a complete scope. The location composer validates
same-unit roots and selected table-entry dependencies, resolves PCs, checks
interval arithmetic and prepares semantic range requests against exact boundaries.
State, arenas and copied metadata remain caller-owned/accounted; no new
production capacity, filesystem discovery or debugger dispatch is introduced.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-range-index-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-range-index test-symbol-code-locations test-symbol-tables-native \
  test-symbol-ranges test-symbol-indexed-tables test-symbol-code-attributes
```

Authored cases cover all standard DWARF 5 range opcodes, legacy pairs, byte
orders, address widths, independent offset formats, suffixes, empty lists/padding,
operand-interior rejection, wide LEB framing and segmented/wider structural
operands. A 600-entry list requires bounded linking slices after byte consumption.
Malformed/truncated scopes, unknown opcodes, exhausted arenas, invalid requests,
EOF and discarded state expose no trusted prefix. Composition checks distinguish
missing indexed dependencies from wrong identities and malformed intervals;
validated zero bases remain distinct from absent bases. The semantic decoder
still rejects missing required bases and checks overlap independently.

The native harness now composes sections, units, abbreviations, DIEs, direct
facts, exact CU/table entries, complete boundary scopes, location preparation and
semantic decoding. Ordinary/disjoint GCC 16.2.1 DWARF 4/5 fixtures produced
14/14/17/17 intervals respectively. The maintained optional Clang 23.1.5 DWARF 5
profiles produced 13 ordinary and 16 disjoint intervals, with actual indexed
addresses and range references. Independent GNU binutils 2.47 `readelf` info/range
dumps matched all 91 intervals by physical DIE offset and both endpoints,
including empty intervals. Every nonempty interval fit file-backed executable
ELF storage. These are metadata observations, not instruction-boundary,
standalone-entry, source-byte or runtime-correspondence proof.

Focused Clang ASan/UBSan checks passed (exit 0), including stack-use-after-return
detection, for both new unit targets and all four default native profiles:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-range-index-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-range-index test-symbol-code-locations test-symbol-tables-native
```

Both optional Clang-produced profiles also passed the instrumented native
harness with `--indexed`. Commands, logs/statuses, reference dumps, comparison
results and input snapshots remain under
`build/se07-range-index-evidence-20261123/`. The first location unit run exposed
a test setup retaining a length value when switching the field to an index;
restoring the intended index fixed that setup without changing assertions or
production behavior. Its failed log is preserved alongside passing results.
Full fortified baseline, complete analysis and fortified compilation of all C
test sources remain pending for this delivery. These results are local Linux
x86-64 evidence, not hosted CI, remote profiles or physical qualification.

Source provenance/paths, correspondence and composed Source preparation remain
SE07 work. Production job/publication ownership, sizing, offline UI, runtime
bindings and live actions retain their separate gates. Existing Source and live
debugger behavior is unchanged.

Normal `make` rebuilt `build/the-bugger` successfully. Whitespace/style review
and 285 internal documentation-link checks passed. No Source UI behavior changed.

### Code-location host verification

Inspection of `build/se07-locations-owner-20261123/` confirmed successful fresh
fortified baseline, complete analysis and fortified test-source compilation.
All 163 individual test commands passed; all 153 C test sources had fortified
compile-command/object evidence. Analysis processed all 91 production sources
with no actionable diagnostics. The clean run recorded 441 unchanged inputs.
The full review is retained under
`build/se07-range-index-evidence-20261123/full-review.json`. This closes local
host verification, not hosted CI, SE07/F07 acceptance or physical qualification.

## Source-file provenance and paths — 2026-11-23

Implemented the [source-file/path contract](native-symbol-engine.md#source-file-provenance-and-paths-se07-partial).
Exact initial/dynamic selections retain unit, line-section, entry and field
provenance. String dependencies reuse protected retained-file reads. POSIX path
composition and explicit mapping selection perform no source-file access.
Streaming MD5 supports comparison with recorded source digests without changing
artifact SHA-256 identity or implying displayed-byte correspondence.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-source-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-source-file test-symbol-source-path test-symbol-md5 \
  test-symbol-source-native test-symbol-line-files test-symbol-line-reference
```

Authored cases cover versions 2–5, row versus declaration/call zero, dynamic
file visibility, exact metadata spans, missing/unsupported string dependencies,
partial numeric metadata, malformed indexes and wrong retained contexts. Path
cases cover explicit compilation/image context, component-prefix rules,
overlapping/duplicate mappings, exact rule selection, lexical byte preservation,
invalid bytes, capacity boundaries and cancellation. A 520-rule case requires
multiple bounded slices. A 4097-byte path fits a sufficient explicit metadata
buffer and fails a 4096-byte consumer buffer without publishing truncation.
Neither case changes the existing Source limit.

MD5 checks passed the seven RFC 1321 examples with fragmented updates, ten
independently calculated binary padding/block-boundary vectors, the million-byte
`a` vector, repeated-finalization rejection and poisoned input/length failures.
These observations qualify the supported digest profile, not a security primitive
or production source-correspondence lifecycle.

The maintained native harness composes retained ELF/DWARF parsing, explicit unit
references, complete line prologues/programs, selected file metadata, bounded
strings and path construction. Ordinary/disjoint GCC 16.2.1 DWARF 4/5 fixtures
each produced 59 non-end rows; optional Clang 23.1.5 DWARF 5 profiles each
produced 35. GNU binutils 2.47 `readelf` info/raw-line dumps independently matched
all 306 row-to-path observations against exact CU, line-table and file indexes.
The two physical `definition.cpp` records retained their distinct directories
and unit identities. Dot/dot-dot spelling was preserved rather than normalized.

The Clang profiles also produced 70 recorded-MD5 match observations. Each
comparison used explicitly opened fixture source bytes retained in the harness;
changing a copied byte produced a mismatch. Python's independent `hashlib` MD5
and the recorded raw-line metadata agreed. These are repeated observations over
the fixture files, not 70 distinct files or production displayed-byte guarantees.
GCC's tested profiles supplied no MD5 fields. Clang remains optional, with no
new default test or runtime dependency.

Focused Clang ASan/UBSan checks passed (exit 0), including stack-use-after-return
detection, for all three new unit targets and the four default native profiles:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-source-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-source-file test-symbol-source-path test-symbol-md5 \
  test-symbol-source-native
```

Both optional Clang-produced profiles also passed the instrumented native harness
with `--md5`. Commands, logs/statuses, tool versions, reference dumps, comparisons
and input snapshots remain under `build/se07-source-evidence-20261123/`.
Full fortified baseline, complete analysis and fortified compilation of all C
test sources remain pending for this delivery. Results are local Linux x86-64
evidence; no hosted CI, remote profile or physical result is claimed.

Composed Source preparation, compilation-context reconciliation and correspondence
bound to exact displayed source bytes remain SE07 work. Production publication,
sizing, offline UI and live actions retain their separate gates. Existing Source
and live-debugger behavior is unchanged.

Normal `make` rebuilt `build/the-bugger` successfully. Whitespace/style review
and 290 internal documentation-link checks passed. No Source UI behavior changed.

## Source-provenance host closeout — 2026-11-23

The fresh fortified run in `build/se07-source-owner-20261123/` passed all 170
individual test commands and fortified compilation of all 157 C test sources.
All 451 captured input hashes matched. Complete analysis processed 94 production
sources and failed on one MD5 byte-offset multiplication whose unsigned index
was implicitly widened to `size_t`. No test failed.

The bounded 16-word index now uses `size_t`, preserving offsets 0–63 and all
algorithm behavior. Focused MD5 and four-profile native-source checks passed.
Complete `make -k analyze` then passed all 94 sources without actionable
diagnostics. The corrected snapshot differed from the passing baseline only in
`src/symbol/md5.c`; all 451 inputs remained unchanged during analysis. The
original failure is retained separately from the successful rerun in
`build/se07-source-fix-20261123/`. Full review records are
`build/se07-source-evidence-20261123/full-review.json` and the correction's
`review.json`. This closes the previous delivery's local host checks, without
claiming hosted CI, physical qualification or SE07/F07 acceptance.

## Composed Source preparation — 2026-11-23

Implemented the [Source preparation and byte-correspondence contract](native-symbol-engine.md#source-preparation-and-byte-correspondence-se07).
Exact file views now retain their line-table version. Complete paths from line
and CU compilation contexts retain independent provenance and require agreement
or an explicit choice. Declaration/call constants keep their physical owners and
unit numbering. Source rows remain distinct across repeated addresses and
operation indexes; direct and disjoint range membership never infers an entry
point or runtime authority.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se07-final-focused-20261123 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-source-file test-symbol-source-prepare test-symbol-source-context \
  test-symbol-source-check test-symbol-source-native test-symbol-constants \
  test-symbol-inline-details
```

Authored cases cover context disagreement despite identical mapped local paths,
explicit alternatives, wrong roots, unavailable context, direct declaration/call
values, cross-unit ambiguity, zero/absent coordinates and exact row selection.
Composed range decoding covers DWARF 4/5 with both byte orders, disjoint intervals,
repeated addresses, operation indexes and excluded endpoints. Consumer path/line
limits, arena arithmetic/exhaustion, missing or mismatched list dependencies,
cancellation and progress exhaustion expose no accepted candidate prefix. A
520-row case requires multiple service calls within the stated step bound.

Raw-source checks distinguish complete match, mismatch, recorded-only browsing
and stale leases. Identity, revision, pointer/length or completeness changes
withdraw correspondence. Partial source never produces a verified-prefix digest;
empty complete source remains hashable. The owner must retain immutable bytes
and advance the revision before mutation; these checks cannot detect a caller
violating that ownership contract.

The native harness composes retained parsing, exact file selections, context
reconciliation and recorded Source preparation. Four GCC 16.2.1 DWARF 4/5
ordinary/disjoint fixtures each produced 59 direct function/row associations.
Independent GNU binutils 2.47 `readelf` info dumps matched every physical CU/DIE
and half-open interval for all 236 associations. Indexed/disjoint native range
coverage remains in the separately recorded table/range harness; the new composed
Source list tests are authored inputs, not additional producer configurations.

Across those four GCC and two optional Clang 23.1.5 DWARF 5 profiles, independent
info/raw-line comparison matched all 306 full-path observations. Both Clang
profiles also supplied 70 recorded MD5 observations, matching Python `hashlib` and
raw metadata. The maintained native harness now exercises these through
`source_check`, including revision expiry and changed-byte mismatch. Counts
include repeated observations of fixture source files, not distinct files.
Clang's indexed function-PC profile remains outside this harness's direct-PC
composition check and retains the separate indexed-table evidence.

Focused Clang ASan/UBSan checks passed, including stack-use-after-return detection:

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se07-final-sanitize-20261123 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-symbol-source-file test-symbol-source-prepare test-symbol-source-context \
  test-symbol-source-check test-symbol-source-native
```

Both optional Clang profiles also passed the instrumented native harness with
`--md5`. Logs, statuses, commands, tool versions, input snapshots, reference dumps
and comparisons are retained under `build/se07-final-evidence-20261123/`.
The only executable-code edit after these focused snapshots wrapped the context
constructor guard without changing tokens or behavior; that distinction is
recorded alongside the snapshots. Subsequent documentation changes do not alter
the tested implementation. A subsequent focused context check also passed for
an explicit unit choice when the default line context is unsupported; its log is
`context-alternate.log` in that evidence directory.

SE07 implementation is complete within the agreed envelope. Fresh complete
fortified baseline, complete analysis, fortified test-source compilation and
maintainer acceptance remain pending for this batch. Native UI, owned frontend
facts/publication and live Source actions retain their later gates. Existing
Source behavior is unchanged. No hosted CI, remote or physical result is claimed.

Normal `make` rebuilt `build/the-bugger` successfully. Review of changed C regions,
whitespace checks and 293 internal documentation links passed. A final fixture
output cleanup passed the four-profile native target again; it changes no
production behavior or emitted selection records.


## SE07 delivery closeout — 2026-11-23

The fresh final fortified run passed all 173 individual test commands, complete
analysis of all 97 production sources and fortified compilation of all 160 C
test sources. Every source had compile-command and object evidence; all 460
captured input hashes matched the clean tested implementation. Full logs contain
no actionable diagnostics or failed test commands. The three stages returned
exit 0.

The run used Linux x86-64 with `TERM=xterm-256color`. The exact fortified test
command, complete `make -k analyze` command, test-source object compilation,
environment and tested tree are retained in `build/se07-final-owner-20261123/`.
The complete log/input review is
`build/se07-final-evidence-20261123/full-review.json`. Earlier failed analysis
and its successful correction remain preserved in the preceding records.

Following the passing run, the maintainer requested delivery closeout. SE07 is
accepted within the documented metadata foundation profile: line tables 2–5,
exact file/path provenance, direct/indexed/disjoint range interpretation, composed
Source preparation and correspondence tied to retained raw-byte revisions.
The supported profiles and authored-versus-producer evidence remain as recorded
above; acceptance does not broaden those claims.

This closes SE07 local host verification and acceptance. Hosted CI for the final
batch is not recorded here. Production sizing, owned publication/facts, native
UI and live actions retain their later gates; F07 remains unfinished. Remote
profiles and physical STM32/ARM, ESP32/Xtensa and ESP32/RISC-V qualification remain
outstanding before the planned v0.3.0 merge/release. Existing Source and debugger
behavior is unchanged. SE08 local debug-companion discovery and attachment is next.

## SE08 companion metadata foundation — 2026-11-24

The maintainer reported the final SE07 hosted CI checks green after the recorded
local closeout. SE08 now has the
[bounded companion metadata foundation](native-symbol-engine.md#companion-metadata-foundation-se08-partial):
independent streaming GNU CRC32, exact debuglink decoding and complete selected
GNU build-ID note scopes. Discovery, admission, relationship publication and
attachment ownership remain unfinished.

Focused fortified checks passed (exit 0):

```sh
make BUILD_DIR=build/se08-metadata-focused-20261124 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-crc32 test-symbol-companion-metadata test-symbol-companion-native
```

CRC vectors cover empty input, `123456789`, `abc`, binary bytes 0–255, a 64 KiB
binary stream and a million-byte `a` stream. Fragmented updates, exact expected
lengths, overflow and poisoned failures passed. Python's independent `zlib.crc32`
confirmed the binary/long vectors and both complete native debug-file CRCs.

Authored metadata checks passed for both byte orders and note alignments 4/8.
They cover every debuglink padding width, nonzero opaque padding, all truncation
points of representative records, invalid extents, unsupported basename profiles,
empty/nonterminated names, duplicate equal IDs, late malformed note framing,
unknown note types, capacity failure and a 513-byte opaque ID spanning service
slices. Invalid requests preserve state; discarding pending state exposes no
usable view. A subsequent focused cancellation check passed in `cancellation.log`.

The default linked ELF64 pair was produced with GCC 16.2.1 and GNU binutils 2.47
`objcopy`, retaining spaces in both the directory and debug filename. The harness
froze primary and companion independently, validated their section inventories,
matched the complete debug-file CRC and preserved their distinct backing keys.
Both files carried the same 20-byte build ID; a changed copied byte produced a
CRC mismatch. No fixture program or debugger was executed.

A supplementary linked ELF32 pair used `cc -m32 -nostdlib` with an explicit
8-byte build ID. Renaming its note section to `.note.custom-id` preserved
recognition through section type, owner and note type. Both pairs passed the
native harness and independent `readelf`/Python comparisons. This is Linux x86-64
inspection of ELF32 metadata, not physical i386 or embedded qualification.
Native producer evidence here is little-endian; big-endian cases are authored.

GNU `readelf --notes --wide` returns exit 0 but reports `Unable to find program
interpreter name` for the ELF64 `--only-keep-debug` output: its interpreter bytes
are absent from the separate debug file. Note records remain available and match.
The comparison retains that exact diagnostic and accepts it only for this known
companion/profile; other diagnostics fail the comparison. The initial comparison
stopped on that diagnostic before this scoped handling was added. No program
interpreter or runtime-executable validity is inferred from these metadata checks.

Focused Clang 23.1.5 ASan/UBSan checks passed, including stack-use-after-return
detection (exit 0):

```sh
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_stack_use_after_return=1 \
make BUILD_DIR=build/se08-metadata-sanitize-20261124 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  test-crc32 test-symbol-companion-metadata test-symbol-companion-native
```

The supplementary ELF32 pair also passed the instrumented native harness. Commands,
input hashes, tool versions, logs/statuses, raw reference dumps and comparisons
are retained under `build/se08-metadata-evidence-20261124/`. The added cancellation
cases were checked separately after the complete focused snapshots; they change
no production code. No broad integration suite or complete analysis was repeated
during this implementation round.

Fresh full fortified baseline, complete analysis, fortified test-source compilation
and maintainer acceptance remain pending. No hosted CI for this batch, companion
attachment, runtime mapping or physical result is claimed. Existing frontend
behavior and runtime dependencies are unchanged.


### SE08 metadata baseline and analyzer correction — 2026-11-24

The fresh fortified baseline in `build/se08-metadata-owner-20261124/` passed all
176 recorded test commands and compilation of all 163 C test/support sources.
Every command returned 0; input hashes remained unchanged during the run. The
logs establish local host results, not hosted CI or physical qualification.

Complete analysis examined 99 production sources and failed on one
`bugprone-suspicious-string-compare` diagnostic in the GNU note owner check.
The correction makes the existing `memcmp` inequality explicit with `!= 0`;
it preserves the four-byte comparison, branching and decoder behavior. No test
expectations or fixtures changed. The original failed analysis log is retained.

After correction, the focused fortified metadata unit and native companion checks
passed, as did the ordinary application build. The passing full baseline and
fortified test-source compilation remain applicable to this equivalent-condition
change. Correction logs, the source diff and input hashes are retained under
`build/se08-metadata-analysis-fix-20261124/`.

Complete `make -k analyze` then passed all 99 production sources (exit 0), with no
reported project diagnostic. Production and test input hashes remained unchanged
through this rerun; only this validation record was updated. No full suite was
repeated. Companion discovery, relationship validation and context attachment
remain subsequent SE08 work; maintainer acceptance and hosted CI for this batch
remain separate.


### SE08 local discovery and relationship receipts — 2026-11-24

Host checks used GCC 16.2.1, Clang 23.1.5 and GNU binutils 2.47 on Linux x86-64.
Tool and host details are retained in `environment.json` alongside the logs.

The local candidate iterator, complete retained-section inventory/CRC scanner,
private helper receipt and conservative linked-ELF relationship checks are
implemented. Attachment and context revision/lifetime management remain pending.
The [supported profile and bounds](native-symbol-engine.md#companion-discovery-and-relationship-foundation-se08-partial)
remain separate from runtime correspondence, target access and F07 acceptance.

The focused fortified targets below passed across the recorded invocations
(exit 0); this combined command reproduces the selection:

```sh
make BUILD_DIR=build/se08-discovery-focused-20261124 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-companion-paths test-symbol-companion-scan \
  test-symbol-companion-discovery test-symbol-operation test-symbol-inspect \
  test-symbol-resource test-symbol-helper test-symbol-wire
```

These targets were selected across the implementation checks, not run as one
combined command. `focused.log`, `final-receipts.log`, `ownership-ipc.log` and
subsequent focused logs preserve the exact invocations and results under
`build/se08-discovery-evidence-20261124/`. Shared operation, resource, helper and
wire checks passed. Later changes added maximum-receipt cases, exact output-byte
preservation checks and one-byte build-ID filename coverage, with relevant
fortified and sanitizer checks repeated separately. No assertion in an existing
test was changed.

Path checks cover all 66 ordinals at the maximum root count, duplicate roots,
spaces, lowercase binary-ID hex, one-byte IDs, invalid late roots, embedded NUL,
unsupported basenames and exact output-capacity failure. The scanner cases cover
linked ELF32/64 in both byte orders, complete-file CRC, 4/8-byte note alignment,
missing/compressed names, compressed notes, duplicate link sections, duplicate
IDs within/across sections, unknown notes, empty note sections, zero-length IDs,
malformed late metadata and exhausted basename/ID buffers. The receipt codec
passed exact 8,287-byte maximum, one-over, truncated and inconsistent-frame checks.
Allocation failure and destruction at every service boundary through completion
restored construction charges while preserving borrowed descriptors.

The first authored scanner run failed because the no-name-table fixture retained
nonzero name offsets, which the existing directory decoder correctly rejected.
After correcting that fixture, allocation checks exposed the fixture's width loop
leaving an invalid width for the next case. The fixture now explicitly restores a
supported width. Those initial failures remain in `scan-first.log`,
`scan-diagnostic.log` and `scan-fixed.log`; later checks passed. Production
protection checks and test expectations were not weakened to accept those inputs.

The native discovery harness started a real supervised helper, acquired two
independent frozen copies with full logical reservations before growth, and
validated complete CRC/build-ID receipts. Replacing both origin files did not
retarget retained bytes. A missing later candidate returned ENOENT; the original
primary remained inspectable and both independent open charges remained present
until explicit retirement/cleanup. Invalid request prefixes, disabled decoding,
insufficient capacity and wrong backing keys returned explicit failure without a
usable result. Three test-only allocation injections covered decoder receipt,
temporary IPC serialization and wire-copy publication failure. Each returned a
resource failure; a subsequent small legacy ELF receipt succeeded on the same
helper channel. The test completed filesystem cleanup and helper reaping.

The default pair uses linked ELF64 with a 20-byte ID; a supplementary linked ELF32
pair uses an 8-byte ID in a renamed note section. The ELF32 producer configuration
is retained in the preceding metadata record and `docs/testing.md`. Both passed
the new supervised harness. Python `zlib.crc32` agreed with complete debug-file
CRCs; GNU `readelf --notes --wide` independently agreed with both primary and
companion IDs. Raw output, commands and `comparison.json` are retained. The known
ELF64 separate-debug-file interpreter diagnostic remains recorded and scoped as
in the preceding study; no program-interpreter validity follows from these checks.
Actual producer evidence is little-endian Linux x86-64 inspection; big-endian
coverage uses authored fixtures, not physical targets.

Clang ASan/UBSan checks passed for the three new harnesses, with
`UBSAN_OPTIONS=halt_on_error=1` and
`ASAN_OPTIONS=detect_stack_use_after_return=1`. The build used:

```sh
make BUILD_DIR=build/se08-discovery-sanitize-20261124 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  build/se08-discovery-sanitize-20261124/test-symbol-companion-paths \
  build/se08-discovery-sanitize-20261124/test-symbol-companion-scan \
  build/se08-discovery-sanitize-20261124/test-symbol-companion-discovery
```

Each harness then ran with those sanitizer options. The discovery invocation used
its own executable as the helper executable, exercising instrumented helper,
scanner and failure paths without building/running a frontend session. Exact
commands and statuses are in `sanitize-commands.json`; subsequent boundary checks
are in `limits-sanitize.log` and `one-byte-id-sanitize.log`. This is focused memory
and protocol evidence, not a complete sanitized application matrix.

No frontend view now discovers companions automatically. Attachment ownership,
query capture, broader backend profiles and physical targets remain unverified.
The fresh full fortified baseline, complete analysis, fortified compilation of all
C test sources and maintainer acceptance remain pending for this batch.


### SE08 discovery baseline and analyzer closeout — 2026-11-24

The fresh fortified run in `build/se08-discovery-owner-20261124/` passed all
179 recorded test commands and fortified compilation of all 166 C test/support
sources. No inputs changed during that run. Complete analysis failed on two
`companion_paths.c` diagnostics: duplicated branch bodies and a signed shift
count. The correction combines the equivalent branches using short-circuit
selection and spells the shift count as `4U`; candidate order, path bytes and
failure behavior are unchanged.

The subsequent `make -k analyze` log,
`build/se08-discovery-analysis-fixed-20261124.log`, completed all 102 production
sources with no reported project diagnostic. Input comparison confirmed that
only the corrected path source differed from the passing baseline snapshot.
No further tests or builds were run after the correction. The passing baseline
remains applicable to this equivalent-condition correction; the original failed
analysis remains preserved. Hosted CI, attachment/lifetime work and physical
qualification remain separate from these local results.


### SE08 attachment and lifetime foundation — 2026-11-28

The final SE08 implementation round adds frontend-owned inspection facts,
independent candidate acquisition/attachment, revisioned direct inventory captures,
detach and bounded invalid-relationship collection. Failure/cancellation cleanup
retains exact storage obligations and charges. It does not activate frontend
Symbols/Search loading or establish SE09/F07 acceptance.

Focused checks used Linux x86-64, GCC 16.2.1, Clang 23.1.5 and GNU Binutils 2.47.
The following fortified targets passed:

```sh
make BUILD_DIR=build/se08-attachment-focused-20261128 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-companion-owner test-symbol-companion-attach test-symbol-artifact
```

The owner harness passed malformed/wrong-backing receipts, wrong work/process
scope, allocation rollback, stale publication, origin narrowing, overlapping
primary owners, count limits, admission rejection before grant, late offers,
cancellation, primary closure/withdrawal, delayed eviction and failed cleanup
with explicit retry. Controlled receipt frames test ownership; they are not
format-decoder or real-ELF evidence. Artifact regression checks also passed exact
backing-slot capture after proven sharing and the distinction between unchanged
content evidence and stale inventory eligibility.

The actual-helper harness passed complete primary/companion acquisition and
inspection, debuglink and build-ID attachment, missing and CRC-mismatched
candidates, cancellation at the offer, atomic publication, fixed old inventories,
helper replacement, detach, primary closure and confirmed deletion/accounting.
It used the maintained native `objcopy` pair with spaces in its names. The same
harness passed the independently produced ELF32 pair retained in
`build/se08-metadata-elf32-20261124/ELF32 pair/`. ELF32 execution/ABI qualification
is not claimed. The producer configuration and independent CRC/note comparisons
remain in the preceding SE08 evidence records; this round did not repeat them.

Clang ASan/UBSan ownership and actual-helper checks passed with:

```sh
make BUILD_DIR=build/se08-attachment-sanitize-20261128 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  build/se08-attachment-sanitize-20261128/test-symbol-companion-owner \
  build/se08-attachment-sanitize-20261128/test-symbol-companion-attach
```

Both executables ran with `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The attachment invocation passed its own
instrumented executable as helper, followed by the absolute native primary/debug
pair paths. Added admission/count-boundary tests subsequently passed the focused
owner target and its rebuilt sanitized executable. Later source changes only
adjust contextual whitespace; they do not change tested behavior. This is focused
lifetime evidence, not an application-wide sanitizer matrix.

Logs and statuses are retained under
`build/se08-attachment-evidence-20261128/`: `native-first.log` and `focused.log`
cover the real-helper and artifact checks; `owner-boundaries.log` and
`owner-limits.log` cover the added failure/capacity cases; `elf32.log`,
`sanitize-native.log` and `sanitize-limits.log` cover the alternate producer and
sanitized paths. Commands remain in compilation logs; companion input paths and
source snapshots are retained alongside them. These ignored local artifacts are
not distributed or a substitute for maintained fixtures.

The normal application build passed. Fresh full fortified verification, complete
static analysis, fortified compilation of all C test/support sources and
maintainer acceptance remain pending. Production sizing is SE10; discovery
publication and UI integration are SE09/11. Hosted CI, runtime consumers and
physical STM32/ARM, ESP32/Xtensa and ESP32/RISC-V qualification are unverified by
this round. No GDB session or target was started by these attachment checks.


### SE08 attachment baseline and analyzer closeout — 2026-11-28

The fresh fortified run in `build/se08-attachment-owner-20261128/` passed all
181 recorded test commands and fortified compilation of all 168 C test/support
sources. No inputs changed during the run. Complete static analysis failed on
five diagnostics: two intentional POSIX feature-test macro definitions and three
internal API signatures whose distinct context, generation, revision or filter
arguments share integer-compatible types.

The correction adds narrowly scoped analyzer annotations explaining those
intentional uses. It changes comments only in `artifact.c`, `companion.c` and
`companion_load.c`; comparison against the passing baseline confirmed unchanged
non-comment C tokens and no other changed inputs before documentation closeout.
No runtime behavior, API order, ownership rule or test expectation changed.

The subsequent `make -k analyze` completed all 104 production sources with exit
status zero and no reported project diagnostic. The full log and status are
`build/se08-attachment-analysis-fixed-20261128.log` and its matching `.exit` file.
The normal application build also passed. The passing fortified baseline remains
applicable to this comment-only correction; no full-suite repeat was needed.
The original failed analysis log remains retained alongside the passing test
and test-source compilation evidence.

This completes local verification of the implemented SE08 profile. Maintainer
acceptance, hosted CI and physical qualification remain separate. SE09 discovery
publication, SE10 production sizing and SE11 UI integration remain future gates.


Maintainer acceptance of the documented SE08 profile and continuation into SE09
were subsequently given on 2026-11-28. Hosted CI and physical qualification are
not established by that continuation.


### SE09 index and query core — 2026-11-28

The first grouped SE09 implementation adds immutable single-inventory indexes,
cooperatively compiled binary-safe patterns and complete filtered query plans.
This is a metadata/query foundation. Native multi-unit provider composition,
captured multi-artifact evidence, shared helper jobs, bounded result transport,
frontend publication, cursors and reconstruction remain unimplemented SE09 work.
No Symbols UI behavior or target access was added.

Focused verification used Linux x86-64, GCC 16.2.1 and Clang 23.1.5. The final
fortified checks passed:

```sh
make BUILD_DIR=build/se09-query-focused-20261128 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-search test-symbol-search-native
```

The unit harness passed 1,200 independent brute-force matching comparisons over
binary bytes, ASCII folding, empty patterns, all three match modes and fragmented
feeds. It also passed 600-record ordering/filtering and full reachability beyond
256 matches; long names with identical summaries; source/kind/role/origin filters;
qualified and linkage matching; absent versus empty fields; valid zero versus
missing coordinates; duplicate physical IDs with different names; cancellation;
provider-scratch lifetime; allocation failures; size overflow; and exact/one-under
account boundaries. Repeated partial-construction discard released all charges.

The native fixture was built from `tests/fixtures/native/companion.c` with
`-O0 -g -rdynamic`. The maintained harness validated both ELF tables using native
decoders and compared complete selected names with libelf. Its local fixture
produced 22 selected records. Explicit `.symtab` selection found one `main`;
selecting both tables found two distinct physical entries. Default DWARF
provenance found neither. Discarding provider scratch did not change the index.
These are explicit fixture capacities and test-assigned scope identities, not
production sizing, artifact-admission or completed DWARF-provider evidence.
No fixture or inferior was executed and no GDB session was started.

Focused Clang ASan/UBSan checks passed for both harnesses:

```sh
make BUILD_DIR=build/se09-query-sanitize-20261128 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  build/se09-query-sanitize-20261128/test-symbol-search \
  build/se09-query-sanitize-20261128/test-symbol-search-native
```

The executables then ran with `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`; the native invocation selected
`build/se09-query-focused-20261128/search-fixture`. These checks target the new
buffers, borrowed spans, sort state and allocation rollback. They are not a full
sanitized application matrix or production performance measurement.

Logs and exit statuses are retained in `build/se09-query-evidence-20261128/`,
including `focused-final.log`, `sanitize-query-final.log` and
`sanitize-native-final.log`. The normal application build passed. Source/fixture
hashes, environment, exact invocations and a source snapshot are retained beside
the logs in ignored local storage. Full fortified baseline, complete static
analysis, fortified compilation of all C test/support sources and maintainer
acceptance remain pending. Hosted CI, runtime profiles, physical hardware and F07
acceptance are not established by this round.


### SE09 query baseline and analyzer closeout — 2026-11-28

The subsequent full fortified run in `build/se09-query-owner-20261128/` passed
all 183 test commands and compilation of all 170 C test/support sources. The
input manifest recorded no changes during the run. Complete analysis examined
107 production sources and failed on two signed-bitwise diagnostics in the
default kind and metadata-origin masks in `src/symbol/search.c`.

The correction explicitly converts each positive enum operand to unsigned before
combining the masks. Both mask values remain 3; filtering and query behavior are
unchanged. Comparison with the original input manifest found only this source
changed, and comparison with its retained snapshot confirmed these two
substitutions. The passing baseline remains applicable to this correction.

The focused fortified `test-symbol-search` check and normal application build
passed. A subsequent complete `make -k analyze` examined all 107 production
sources and passed. Logs and exit statuses are retained in
`build/se09-query-mask-fix-focused-20261128.log`,
`build/se09-query-mask-fix-build-20261128.log` and
`build/se09-query-analysis-fixed-20261128.log`; the manifest comparison is in
`build/se09-query-mask-fix-20261128.json`. The original failed analysis remains
in the baseline directory.

Continuation into the next SE09 batch was authorized. This closes local
verification of the query core; native providers, captured multi-artifact
evidence, helper integration, windows and publication remain separate work.
Hosted CI, physical qualification and F07 acceptance are not established.


### SE09 bounded windows and codec — 2026-11-28

The second grouped SE09 batch adds cooperative single-inventory window
construction, canonical navigation and a private versioned payload codec.
Completed windows own exact physical identity, captured coordinates and binary-safe
display metadata independently of source queries/indexes or incoming frame
storage. They expose no pending prefix and provide no action authority. Native
providers, scoped evidence ownership, shared helper work, protocol dispatch,
frontend publication and supervised reconstruction remain incomplete.

Focused verification used Linux x86-64, GCC 16.2.1 and Clang 23.1.5:

```sh
make BUILD_DIR=build/se09-window-focused-20261128 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-window test-symbol-search
```

Both checks passed. The window harness traversed all 600 records across three
windows, including 295,328-byte maximum-schema windows with identical summaries,
then rebuilt the source index in reversed provider order and reproduced each
payload byte for byte. Empty/1/255/256/257-result boundaries, adjacent cursors,
physical provenance, all matching-field bits, coordinate availability, binary
text, missing/empty fields, decoded-buffer independence, malformed framing/IDs,
unknown versions, 400 deterministic mutations, integer boundaries, allocation
failure, exact/one-under budgets and cancellation passed. Concurrent candidate
exhaustion preserved the old window. Every discarded allocation released its
charge. An initial compilation rejected comparison between two distinct enum
types in a static assertion; explicit unsigned conversions corrected the check.

The focused Clang ASan/UBSan window harness also passed:

```sh
make BUILD_DIR=build/se09-window-sanitize-20261128 CC=clang \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' \
  build/se09-window-sanitize-20261128/test-symbol-window
env ASAN_OPTIONS=detect_stack_use_after_return=1 UBSAN_OPTIONS=halt_on_error=1 \
  build/se09-window-sanitize-20261128/test-symbol-window
```

Logs and exit statuses are retained in `build/se09-window-evidence-20261128/`,
including `focused-delivery.log`, `sanitize-build-delivery.log` and
`sanitize-delivery.log`. The normal application build and 318 internal-link
checks passed. Environment, commands, source snapshot and input hashes are
retained beside the logs. These
checks target bounded wire offsets, copied text and allocation rollback. They
are not a sanitized application matrix or production-sizing evidence. Full
fortified baseline, complete analysis, fortified compilation of all test/support
sources and maintainer acceptance of this batch remain pending. Earlier query
baseline evidence does not verify this new window implementation. Hosted CI,
physical hardware and F07 acceptance remain separate.


### SE09 window baseline and analyzer closeout — 2026-11-28

The full fortified run in `build/se09-window-owner-20261128/` passed all 184
test commands and compilation of all 171 C test/support sources. No inputs
changed during the run. Complete analysis examined 108 production sources and
failed on four codec diagnostics: implicit comparison of `memcmp`, copying a
nonterminated string literal as binary magic, and two narrow offset products.

The correction explicitly compares the result with zero, represents `TBSW` as
four unsigned bytes, and performs the descriptor-offset multiplications in
`size_t`. Wire bytes and all offset values are unchanged. Input-hash comparison
found only `src/symbol/window.c` changed; comparison with its retained snapshot
confirmed precisely these substitutions. The passing baseline remains applicable.
The focused fortified `test-symbol-window` check passed, followed by complete
`make -k analyze` over all 108 production sources with exit status zero.

Logs and exit statuses are retained in
`build/se09-window-analysis-fix-focused-20261128.log` and
`build/se09-window-analysis-fixed-20261128.log`; the input/snapshot comparison is
in `build/se09-window-analysis-fix-20261128.json`. The original failed analysis
remains available in the baseline directory. Continuation was authorized after
correction. This closes local verification of the bounded-window foundation;
native providers, scoped evidence, shared helper work, dispatch, publication and
supervised reconstruction remain unfinished SE09 work. Hosted CI, physical
qualification and F07 acceptance remain separate.


### SE09 explicit ELF catalog provider — 2026-11-28

The next SE09 batch composes the native linked-ELF/table decoders with complete
linkage-name acquisition and immutable index construction. Explicit `.symtab` and
`.dynsym` inventories retain physical identity and report coverage separately
from reader/protection, resource and malformed-input failure. TLS remains metadata
with unsupported runtime actions. This introduces no Symbols UI workflow, helper
operation, target access or frontend publication/evidence owner.

Focused fortified checks passed on Linux x86-64 with GCC 16.2.1:

```sh
make BUILD_DIR=build/se09-elf-catalog-focused-20261128 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-symbol-elf-catalog test-symbol-search-native
```

Synthetic ELF32/ELF64 in both byte orders passed explicit table filters and
70,000-byte full names with changing service allowances. Local, unnamed and TLS
definitions, raw-reference/type coverage partitions, missing tables, compressed
and larger-entry unavailable profiles, malformed second-table rejection, exact
raw-entry limits, allocation failure, exact/one-under construction peaks,
exhausted index capacity, cancellation and input/descriptor failures passed.
Missing close-on-exec and reader errors exposed no catalog and were not treated
as incomplete format coverage. Construction/index child accounts reconciled with
the aggregate; discard released every retained charge. A very large configured
entry ceiling still allocated only actual captured inventory storage.

The maintained native fixture produced 22 supported definitions. The production
provider agreed with the independent native-decoder/libelf adapter on every full
name and physical identity. Raw names appeared only as linkage fields. Default
DWARF selection found no ELF `main`; explicit `.symtab` and combined selection
found one and two distinct entries respectively. Each composed query produced a
complete owned window and decoded payload after its source query retired.
No fixture/inferior was executed and no GDB session was started. Fixture captures
are test-assigned identities, not artifact-admission or runtime evidence.

Focused Clang 23.1.5 ASan/UBSan checks passed for the unit and native harnesses,
built with `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer` and run
with `ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The native invocation used `build/se09-elf-catalog-focused-20261128/search-fixture`.
The normal application build and 319 internal documentation links passed.
Logs, exit statuses, commands and source snapshots are retained under
`build/se09-elf-catalog-evidence-20261128/`, including `focused-delivery.log`,
`sanitize-catalog-delivery.log`, `sanitize-native-delivery.log` and `build.log`.
This is focused ownership/buffer verification, not a sanitized application matrix or SE10 production sizing.
Full fortified baseline, complete analysis, compilation of all test/support C
sources and maintainer acceptance of this new batch remain pending. DWARF
providers, captured scope/evidence ownership, shared helper work, protocol dispatch,
atomic publication and supervised reconstruction remain unfinished. Hosted CI,
physical qualification and F07 acceptance remain separate gates.


### SE09 ELF catalog baseline closeout — 2026-11-28

The completed owner-run baseline in `build/se09-elf-catalog-owner-20261128/`
passed all 185 test commands, complete analysis of 109 production sources and
fortified compilation of all 172 test/support C sources. Every stage returned
zero; no test-command failures or changed inputs were recorded. The complete
logs and input hashes were examined against the delivered snapshot before
continuation. Maintainer acceptance and continuation were reported. The summary
comparison is retained in `build/se09-dwarf-sources-evidence-20261128/prior-baseline.json`.
This closes local verification of the explicit ELF catalog batch. It does not
establish hosted CI, physical qualification, complete SE09 delivery or F07 acceptance.


### SE09 retained DWARF sources and lookup — 2026-11-28

The next SE09 batch retains complete native header, abbreviation and DIE owners
for explicitly selected INFO/TYPES inventories over pinned backing. Exact
physical-record lookup and whole-inventory type-signature lookup share these
owners without semantic equivalence, implicit discovery or runtime authority.
Semantic DWARF index population, combined scopes, frontend evidence/publication,
shared helper work and protocol integration remain unfinished.

Focused fortified checks passed on Linux x86-64 with GCC 16.2.1:

```sh
make BUILD_DIR=build/se09-dwarf-sources-focused-20261128 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-sources test-symbol-dwarf-sources-native
```

The synthetic matrix covers ELF32/64 in both byte orders, mixed DWARF 4/5 and
DWARF32/64, partial/type units and shared abbreviation keys. Every supported DIE
resolves to its exact original unit and entry; explicit INFO association,
missing/interior targets and mismatched backing retain their distinct outcomes.
Duplicate signatures remain conflicts even with unknown-header coverage. Unknown
headers, compressed selected sections, unsupported schemas/roots and missing
abbreviation associations remain coverage/dependency outcomes. Unsupported decoder
diagnostics remain available. A malformed later unit, missing close-on-exec,
reader error or exhausted budget exposes no usable inventory prefix.

All count ceilings, allocation-failure positions through successful construction,
exact/one-under allocation-account high water and every construction cancellation
point passed with complete charge release. Cleanup retires DIE borrowers before
shared schemas/header owners. The protected reader rejected an initially unlinked
synthetic fixture; retaining the required one-link backing until cleanup corrected
the fixture without changing the production protection check. The original
failure and subsequent corrected runs remain in the evidence directory.

The maintained DWARF4 and DWARF5 C++ fixtures each retained three units, 82 DIEs
and 86 unit references. The DWARF4 type-unit fixture retained two units, 50 DIEs,
52 unit references and one real signature reference. Every exact broker result
agreed with its native tree/direct unit-reference target; the signature reference
resolved to the unique physical type-unit target. libelf supplied explicit test
section-role selections. No fixture was executed and no GDB session was started.
Test-assigned captures do not establish artifact-admission or runtime evidence.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses using
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read the ordinary focused-build fixtures. This is
focused decoder-owner and borrowed-pointer verification, not a sanitized
application matrix or SE10 production sizing. Retained native reader capacity
still requires measurement with the production schema and index/cache budgets.

Commands, exit statuses, source snapshots and full logs are retained under
`build/se09-dwarf-sources-evidence-20261128/`, including `focused-delivery.log`,
`sanitize-delivery.log`, `sanitize-unit-delivery.log`, `sanitize-native-delivery.log`
and `build.log`. The normal application build and documentation link/consistency
checks passed. Full fortified baseline, complete static analysis, fortified
compilation of all test/support C sources and maintainer acceptance of this batch
remain pending. Hosted CI, physical qualification and F07 acceptance remain
separate gates.


### SE09 DWARF source baseline closeout — 2026-11-29

The completed owner-run baseline in `build/se09-dwarf-sources-owner-20261128/`
passed all 187 test commands, complete analysis of 110 production sources and
fortified compilation of all 174 test/support C sources. All stage exit statuses
were zero, with no failed test commands or changed inputs. Logs and current input
hashes were examined before continuation; maintainer acceptance and continuation
were reported. The comparison is retained in
`build/se09-dwarf-semantics-evidence-20261129/prior-baseline.json`.
This closes local verification of the retained-source/lookup batch. Hosted CI,
physical qualification, complete SE09 delivery and F07 acceptance remain separate.


### SE09 composed DWARF semantic context — 2026-11-29

The next SE09 batch composes exact source lookup, direct entity roles,
specification/origin/extension graphs, recursive declaration contexts, locality
and physical inline ancestry. Complete borrowed semantic views retain separate
physical identities and explicit cross-unit INFO associations. This establishes
metadata inputs for the name/signature provider, not semantic catalog completion,
helper dispatch, frontend evidence/publication, UI or live actions.

Focused fortified checks passed on Linux x86-64 with GCC 16.2.1:

```sh
make BUILD_DIR=build/se09-dwarf-semantics-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-semantics test-symbol-dwarf-semantics-native
```

The synthetic ELF32/64, little/big-endian, DWARF4/5 matrix passed cross-unit
specification/origin resolution, direct declaration roles, both data localities
and abstract/concrete inline ancestry. Declaration flags remained direct even
when a definition referred to a declaration. Missing, empty-target, duplicate
and invalid INFO associations retained distinct dependency/conflict/invalid
outcomes. Interior targets, incompatible tags, duplicate attributes, relationship
cycles and mixed lexical/relationship cycles exposed no successful prefix.
Unknown parent profiles, unavailable headers, malformed flags and unsupported
inline codes retained primitive diagnostics.

Every construction cancellation point and allocation-failure position through
successful construction released all charges. Exact/one-under construction
high water, independent aggregate exhaustion and scope-node/edge, per-graph and
inline-fact capacity exhaustion passed. Very large configured ceilings still
allocated inventory-bounded arenas and lazily requested proofs. Invalid service
arguments preserved progress/state. Wrapped `pread` rejected any file read during
semantic composition; the checks passed without one. No target was accessed.

The maintained DWARF4 C++ fixture produced 20 function records, 13 declarations,
six nonlocal/four local data records, five concrete inline instances and three
abstract subprograms. The DWARF5 fixture produced 20 function records, 14
declarations, seven nonlocal/four local data records, five instances and three
abstract subprograms. Each had 18 selected records with nontrivial relationship
graphs. The DWARF4 type-unit fixture produced 11 function records, seven
declarations, two local data records and three nontrivial relationship graphs.
These categories overlap where applicable; they are metadata observations, not
emitted-code or storage claims. All selected supported records completed with
exact identity and reconciled ownership. The harness read frozen fixture copies;
no fixture was executed and no GDB session was started. Captures are test-assigned,
not artifact-admission or runtime evidence.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses using
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The native sanitizer harness read the ordinary focused-build fixtures. This
checks nested retained graph/context pointers and cleanup, not a sanitized
application matrix or SE10 production sizing. Proof duplication, retained
capacity and native source-reader costs still require production measurements.

The normal application build and internal documentation link/consistency checks
passed. Commands, exit statuses, environment, source snapshots and full logs are
retained in `build/se09-dwarf-semantics-evidence-20261129/`, including
`focused-diagnostics.log`, `sanitize-build-final.log`, `sanitize-unit-final.log`,
`sanitize-native-final.log` and `build-final.log`. The full fortified baseline,
complete static analysis, compilation of all test/support C sources and
maintainer acceptance of this batch remain pending. Semantic names/signatures,
eligible catalog/index construction, combined scopes/evidence, shared helper
work, dispatch, atomic publication and supervised reconstruction remain SE09
integration work. Hosted CI, physical qualification and F07 acceptance remain
separate gates.


### SE09 semantic-context baseline and analyzer closeout — 2026-11-29

The owner-run baseline in `build/se09-dwarf-semantics-owner-20261129/` passed all
189 test commands and fortified compilation of all 176 test/support C sources,
with no changed inputs or failed test commands. Its analysis stage failed on one
zero-size-allocation diagnostic in `dwarf_semantics`; the original failed log is
preserved. The analyzer could not carry the positive arena-size invariant across
state-machine phases to the allocation boundary.

A local guard now explicitly rejects zero derived node, relationship, edge or
inline-fact capacities before reservation/allocation. Successful root lookup and
positive request limits already exclude these states for valid operations; the
correction preserves valid behavior, bounds, accounting and publication. No tests,
fixtures, expectations or allocation limits were changed.

The focused fortified `test-symbol-dwarf-semantics` and
`test-symbol-dwarf-semantics-native` checks passed after correction. Complete
`make -k analyze` then passed all 111 production sources. The baseline input
comparison confirmed that only this reviewed guard differed from the passing
test/compilation snapshot. Those results remain applicable; no complete test
suite was repeated. The normal application build passed as well.

Logs, exit statuses, the source diff and input comparison are retained in
`build/se09-dwarf-semantics-analysis-fix-20261129/`, including `focused.log`,
`analysis.log`, `analysis.exit`, `build.log` and `correction.json`. Continuation
after the analyzer correction was authorized. This closes local verification of
the composed semantic-context foundation. Names/signatures, eligible catalog
construction, combined evidence/scopes, helper work, frontend publication and
supervised reconstruction remain unfinished. Hosted CI, physical qualification
and F07 acceptance remain separate gates.


### SE09 composed DWARF names — 2026-11-29

This SE09 batch composes inherited ordinary/linkage text, qualified contexts and
complete byte materialization over the retained semantic/source owners. Explicit
shared section-role bindings and exact captures remain required. Adopted text
facts retain original provenance after child scratch retires. No signature,
eligible inventory/index, helper dispatch, frontend evidence/publication, UI or
runtime action is introduced.

Focused fortified checks passed on Linux x86-64 with GCC 16.2.1:

```sh
make BUILD_DIR=build/se09-dwarf-names-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-names test-symbol-dwarf-names-native
```

The synthetic matrix passed ELF32/64 in both byte orders with DWARF4/5. It
validated cross-unit inherited names and namespace qualification, raw non-ASCII
bytes, empty versus absent fields, anonymous contexts and unsupported languages.
Duplicate names/languages, disagreeing inherited owners, missing required section
bindings and unterminated bounded strings exposed no successful prefix. A
70,000-byte name retained its complete ordinary and qualified byte sequences.
Unnamed roots remained explicit; unsupported qualification produced partial
results with independently validated ordinary/linkage fields and diagnostics.

The representative ELF64 little-endian DWARF5 short-name case passed every
construction cancellation point and allocation-failure position through success.
Exact/one-under aggregate text-byte and construction high water, independent
aggregate exhaustion and complete cleanup passed. Wrapped reads enforced each
service allowance. Reader errors remained operational failures; repeated EINTR
produced no progress, and the same operation completed after interruption ceased.
The initial interruption test incorrectly expected retry after EAGAIN; inspection
confirmed the existing regular-file reader retries EINTR and rejects other read
errors. Correcting the new harness to inject EINTR preserved that reader contract.
The first native harness compilation also caught a shadowed local section-name
index; the new harness identifier was corrected. Original logs remain retained.

The maintained C++ DWARF4 fixture produced 35 ordinary, 31 qualified and 25
linkage names, with four explicit partial qualifications. DWARF5 produced 36, 32
and 26 respectively, again with four partial qualifications. Each retained four
physical records named `symbol_fixture::duplicate_counter`; no name-based merge
occurred. The type-unit fixture produced 13 ordinary, 11 qualified and ten linkage
names, with two partial qualifications. Complete ordinary/linkage bytes agreed
with independent libelf section bytes. Method and main qualification matched
expected namespace/class spellings. No fixture was executed and no GDB session
was started. These are metadata observations with test-assigned captures, not
artifact-admission, runtime correspondence or emitted storage/code evidence.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses with
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read the ordinary focused-build fixtures. A focused
clang-tidy pass over `src/symbol/dwarf_names.c`, using the repository's complete
clang-analyzer/bugprone selection and compilation flags, passed with no project
diagnostics. This does not substitute for complete final analysis.

The normal application build and internal documentation link/consistency checks
passed. Commands, exit statuses, source snapshots and full logs are retained in
`build/se09-dwarf-names-evidence-20261129/`, including `focused-final.log`,
`targeted-analysis-final.log`, `sanitize-build-final.log`, `sanitize-unit-final.log`,
`sanitize-native-final.log` and `build.log`. This is focused ownership/buffer
verification, not SE10 production sizing. Full fortified baseline, complete
analysis, compilation of all test/support C sources and maintainer acceptance of
this batch remain pending. Signatures, source provenance, eligible catalogs,
combined evidence/scopes, helper work, publication and supervised reconstruction
remain unfinished SE09 integration work. Hosted CI, physical qualification and
F07 acceptance remain separate gates.

### SE09 DWARF name baseline closeout — 2026-11-29

The maintainer reported a pass for `build/se09-dwarf-names-owner-20261129/`.
Inspection confirmed all three stage exits were zero: 191 recorded test commands,
complete analysis of 112 production translation units with no project diagnostics,
and fortified compilation checks covering all 178 unit/integration/support C
sources. All expected object files were present; individual command records had
no nonzero exits. The recorded commit was `4d2f9ee`; all 510 input hashes matched
the clean working tree before subsequent changes. Complete commands, environment,
logs and input hashes remain in that directory.

This closes the pending host baseline for composed names and records maintainer
acceptance. It establishes neither hosted CI nor SE09/F07 completion, production
sizing, runtime binding or physical-target qualification.

### SE09 composed DWARF parameter sources — 2026-11-29

`dwarf_parameters` now composes physical callable inventories, parameter
relationship proofs, explicit one-to-one correspondence and source-list selection.
Types, callable qualifiers and signature rendering remain separate integration
work. The authoritative [contract](native-symbol-engine.md#composed-dwarf-parameter-sources-se09-partial)
defines the capture/lifetime, resource and failure boundaries.

Focused fortified checks passed:

```sh
make BUILD_DIR=build/se09-dwarf-parameters-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-parameters test-symbol-dwarf-parameters-native
```

The synthetic harness covered 56 combinations of ELF class, byte order,
DWARF4/5 and seven parameter scenarios: linked, variadic, empty, unlinked,
conflicting, missing-target and duplicate-attribute cases. Missing targets and
conflicts failed without a result; unlinked inventories retained partial reasons.
Empty lists did not become missing results. The maintained optimized C++ DWARF4
and DWARF5 fixtures each yielded 25 callable selections, 12 partial source lists,
44 cumulative physical parameter entries and eight explicit links. The type-unit
fixture yielded 11 selections, four partial lists, ten entries and no links.
Counts include inventories reached from multiple selected callables; they are
not artifact-wide unique parameter counts.

Each representative linked callable passed 1,694 cancellation points, every
allocation-failure position through success, exact and one-byte-under construction
budgets, parent-account exhaustion and aggregate parameter/relationship count
limits. The measured construction peak was 2,961,179 owned bytes in this test
configuration; it is neither RSS nor an SE10 production limit. Wrapped reads
confirmed zero file access during composition. Inventories agreed with independent
direct-child enumeration of the native structural trees. No fixture execution,
GDB session or target access occurred.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses with
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read the ordinary focused-build fixtures. Targeted
clang-tidy analysis of `src/symbol/dwarf_parameters.c` used the repository's full
clang-analyzer/bugprone selection and passed without project diagnostics. An
initial pointer-array conversion diagnostic was corrected by using typed ownership
slots; the original log remains retained. Duplicate-attribute conflicts were
confirmed to fail during direct inventory validation, before relationship
composition. Earlier diagnostic and harness-development logs are retained.

The normal application build and documentation link/consistency checks passed.
Full commands, exit statuses, source snapshots and logs remain in
`build/se09-dwarf-parameters-evidence-20261129/`, including `focused-final.log`,
`targeted-analysis-final.log`, `sanitize-build.log`, `sanitize-unit.log`,
`sanitize-native.log` and `build.log`. Complete fortified baseline, full analysis,
compilation of all test/support C sources and maintainer acceptance of this batch
remain pending. Type/callable/signature composition, source provenance, eligible
catalogs, combined evidence/scopes, shared helper work, publication and supervised
reconstruction remain unfinished SE09 work. Hosted CI, physical qualification and
F07 acceptance remain separate gates.

### SE09 parameter-source baseline closeout — 2026-11-29

The maintainer reported a pass for
`build/se09-dwarf-parameters-owner-20261129/`. Inspection confirmed zero exits for
all three stages: 193 recorded test commands, complete analysis of 113 production
translation units without project diagnostics, and fortified compilation checks
covering all 180 unit/integration/support C sources. All expected object files
were present and individual command records had no nonzero exits. The recorded
commit was `41106c9`; all 514 input hashes matched the clean working tree before
subsequent changes. The directory retains full commands, environment and logs.

This closes the pending host baseline and records maintainer acceptance of
parameter-source composition. Hosted CI, complete SE09/F07 acceptance, production
sizing and physical-target qualification remain separate evidence boundaries.

### SE09 composed DWARF type recipes and references — 2026-11-29

`dwarf_references` now composes inherited-owner selection and native physical
reference validation over retained sources. `dwarf_types` composes those results
with semantic contexts, complete named-leaf bytes and the existing type-recipe
validator. The authoritative [contract](native-symbol-engine.md#composed-dwarf-type-recipes-and-references-se09-partial)
defines the grammar, resource ownership and failure boundaries. This adds no
rendered callable signature, member-layout proof, runtime correspondence or access
authority.

Focused fortified checks passed:

```sh
make BUILD_DIR=build/se09-dwarf-types-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-types test-symbol-dwarf-types-native
```

The synthetic harness covered 240 encoded combinations: 14 scenarios across both
ELF classes, both byte orders, DWARF4/5 and DWARF32/64, plus two DWARF5-only
scenarios across class/order/format. The scenarios included complete cross-unit
constructor chains, absent types, cyclic chains, unsupported constructors,
non-type targets, wrong reference forms, interior targets, anonymous names,
unknown languages, duplicate fields, unique/duplicate/missing type signatures,
physical alternatives with identical names, supplementary references and
unsupported type-unit coverage. Mixed DWARF5 INFO/DWARF4 TYPES selections were
included. Signature conflicts were detected before selecting a target; unsupported
type-unit bodies did not become available through a matching header signature.

A representative three-node pointer/const/base chain passed 149 cancellation
points, every allocation-failure position through success, exact/one-byte-under
construction limits, parent-account exhaustion and node/text ceilings. Its
measured peak was 129,888 owned bytes with this test's capped arenas; it is neither
RSS nor an SE10 production limit. The reference broker separately passed ten
cancellation points and all allocation-failure positions, retaining explicit
absence and rejecting unsupported field requests. Wrapped reads confirmed zero
file I/O for reference-only service and the configured byte ceiling during type
service. Persistent EINTR did not inflate type progress; service resumed after
interruption ended. EIO produced an operational failure without a result. All
construction accounts returned to zero after cleanup.

The maintained C++ fixture observations were:

| Fixture | Complete type recipes | Type/object-pointer fields found | Fields absent |
|---|---:|---:|---:|
| Optimized DWARF4 | 12 | 67 | 71 |
| Optimized DWARF5 | 12 | 68 | 72 |
| DWARF4 type units | 13 | 34 | 38 |

Complete leaf ordinary-name bytes agreed with independent libelf section bytes;
selected qualified `int` spellings were checked. These fixture selections had no
`ref_sig8` type/object-pointer fields, so signature-resolution evidence comes from
the encoded tests. No fixture was executed and no GDB session or target access
occurred. These are metadata observations with test-assigned captures, not
artifact-admission or runtime correspondence evidence.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses using
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read the ordinary focused-build fixtures. Targeted
clang-tidy analysis of both new production files used the repository's complete
clang-analyzer/bugprone selection and passed without project diagnostics.

An early encoded cycle exposed incorrect wrapper handling of intermediate and
terminal recipe states; the coordinator now distinguishes pending work, child
requests and terminal results. The cycle and unsupported-constructor checks pass
with the original validators and assertions intact. Earlier logs also retain an
incorrect native-harness assumption that every base type was `int`, and a mixed
version fixture's unsupported abbreviation coverage. The final harness checks
actual leaf bytes and explicitly exercises the unsupported coverage boundary.

The normal application build and internal documentation checks passed. Full
commands, exit statuses, source snapshots and logs remain in
`build/se09-dwarf-types-evidence-20261129/`, including `focused-complete.log`,
`targeted-analysis-final.log`, `sanitize-build.log`,
`sanitize-unit-build-complete.log`, `sanitize-unit-complete.log`,
`sanitize-native.log` and `build.log`. Complete fortified baseline, full analysis,
all test/support-source compilation and maintainer acceptance of this batch remain
pending. Callable composition, rendered signatures, source provenance, eligible
catalogs, combined evidence/scopes, shared helper work, frontend publication and
supervised reconstruction remain unfinished SE09 integration work. Hosted CI,
physical qualification and F07 acceptance remain separate gates.

### SE09 type-recipe baseline closeout — 2026-11-29

The maintainer reported a pass for `build/se09-dwarf-types-owner-20261129/`.
Inspection confirmed zero exits for all three stages: 195 individual test
commands, complete analysis of 115 production translation units without project
diagnostics, and fortified compilation checks covering all 182
unit/integration/support C sources. All expected objects were present and
individual command records had no nonzero exits. The recorded commit was
`5268814`; all 520 input hashes matched the clean working tree before subsequent
changes. Full commands, environment and logs remain in that directory.

This closes the pending host baseline and records maintainer acceptance of the
type/reference batch. It establishes neither hosted CI nor complete SE09/F07
acceptance, production sizing or physical-target qualification.

### SE09 composed callable signatures — 2026-11-29

`dwarf_callable` now composes parameter-source reconciliation, qualified names,
physical language/flag/reference evidence and type recipes, then preflights and
materializes complete descriptive signature bytes. The authoritative
[contract](native-symbol-engine.md#composed-callable-signatures-se09-partial)
defines the supported grammar, resource ownership and failure boundaries.

Focused fortified checks passed:

```sh
make BUILD_DIR=build/se09-callable-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-callable test-symbol-dwarf-callable-native
```

The encoded harness covered 312 combinations: 19 callable scenarios across both
ELF classes, byte orders, DWARF4/5 and DWARF32/64, plus eight DWARF5 implicit-language
constant cases. Ordinary/empty/variadic functions, return absence, missing and
unsupported parameter types, C prototype limitations, artificial arguments,
implicit objects, method qualifiers and physical class correspondence were
observed. Pointer-object const did not become method const; pointee const did.
Conflicting ref qualifiers, duplicate fields and malformed flag classes failed
without a result. Unknown-language and unnamed callable qualification retained
distinct unsupported diagnostics. Complete signature bytes agreed with explicit
expected strings, including missing/partial types and absent return descriptions.
A 70,000-byte name survived complete materialization; non-ASCII bytes were retained.

The representative ordinary callable passed 498 cancellation points through child
construction and both signature passes, every allocation-failure position through
success, exact/one-byte-under construction and signature limits, parent-account
exhaustion and invalid service allowances. Its signature was 40 bytes; the
construction peak was 453,465 owned bytes in this test configuration. That peak
is neither RSS nor an SE10 production limit. Persistent EINTR did not inflate
progress and service resumed after interruption ended; EIO failed operationally
without exposing a candidate. Every construction account returned to zero after
bounded cleanup.

The maintained C++ fixtures produced:

| Fixture | Complete callables | Partial callables | Instance records | Static-member records |
|---|---:|---:|---:|---:|
| Optimized DWARF4 | 12 | 13 | 1 | 0 |
| Optimized DWARF5 | 13 | 12 | 1 | 0 |
| DWARF4 type units | 3 | 8 | 4 | 2 |

These are physical-record counts, including separate declarations/definitions;
identical signatures do not merge records. None of these callable selections was
unavailable. Independent libelf section bytes confirmed retained raw names. The
`main` signatures preserved partial source-list coverage where present. Those
optimized fixtures have no static methods; static-member observations come from
the type-unit fixture. No fixture execution, GDB session or target access occurred.
Metadata evidence does not establish artifact admission, runtime correspondence
or a GDB expression.

Clang 23.1.5 ASan/UBSan checks passed for both harnesses with
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read ordinary focused-build fixtures. Targeted
clang-tidy analysis of `src/symbol/dwarf_callable.c` used the repository's complete
clang-analyzer/bugprone selection and passed without project diagnostics.

Earlier harness logs retain an incorrect assumption of complete `main` coverage
and a static method in the optimized fixture. Final expectations preserve the
actual source limitations and fixture inventories. A malformed-flag test uses a
numeric attribute form: DW_FORM_flag encodes every nonzero byte as true, so a
noncanonical-looking nonzero flag is not itself malformed.

The normal application build and internal documentation checks passed. Full logs,
commands, exit statuses and source snapshots remain in
`build/se09-callable-evidence-20261129/`, including `focused-complete.log`,
`targeted-analysis-final.log`, `sanitize-build-final.log`, `sanitize-unit.log`,
`sanitize-native.log` and `build.log`. Full fortified baseline, complete analysis,
all test/support-source compilation and maintainer acceptance of this batch remain
pending. Source provenance, eligible catalogs, captured scopes/evidence, shared
helper jobs, dispatch/publication and supervised reconstruction remain unfinished
SE09 work. Hosted CI, physical qualification and F07 acceptance remain separate
gates.


## SE09 callable baseline closeout — 2026-11-29

The maintainer-run fresh fortified baseline for callable/signature composition
passed in `build/se09-callable-owner-20261129/`. Examination of `summary.json`,
individual command records and complete stage logs confirmed all three stages
returned zero: 197 test commands, complete clang-analyzer/bugprone analysis across
116 production translation units and fortified test/support-source compilation.
The analysis log contained no project diagnostics. All 524 recorded input hashes
matched the working tree before declaration-provenance changes began. This closes
the previous callable batch's pending local baseline; hosted CI, physical
qualification and F07 acceptance remain separate.

## SE09 composed declaration provenance — 2026-11-29

The helper-local `dwarf_provenance` and `dwarf_line` producers compose the
[recorded source contract](native-symbol-engine.md#composed-declaration-provenance-se09-partial).
Focused fortified checks used:

```sh
make BUILD_DIR=build/se09-source-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-dwarf-provenance test-symbol-dwarf-provenance-native
```

The encoded harness passed 1,360 cases across ELF32/64, both byte orders,
DWARF32/64, DWARF4/5 and line-table versions 2–5. It preserves distinct inherited
file owners and both DWARF5 path derivations. Cross-unit coordinate mixtures stay
ambiguous; missing dependencies and unsupported framed line profiles stay explicit.
Malformed required metadata exposes no candidate prefix. Long paths retain all
70,000 filename bytes; local source files are never opened.

Representative ordinary and growing-row requests exercised every allocation
failure position through success and all 143/159 service boundaries for cancellation.
Exact and one-byte-under owned-allocation peaks were checked, along with parent
exhaustion, per-operation ceilings, persistent EINTR without progress inflation,
resumption and EIO failure. Their measured peaks were 298,176 and 300,096 bytes.
These are fixture-specific allocation measurements, not RSS or SE10 production
limits. Every construction account returned to zero after bounded cleanup.

| Native fixture | Ready provenance | Partial | Absent | Retained path derivations | Inherited file owners |
|---|---:|---:|---:|---:|---:|
| Optimized DWARF4 | 35 | 0 | 0 | 35 | 16 |
| Optimized DWARF5 | 36 | 0 | 0 | 72 | 16 |
| DWARF4 type units | 9 | 3 | 1 | 12 | 3 |

Counts refer to selected physical function/inline/data records, including distinct
declarations and definitions. Equal paths retain their separate derivations.
These fixtures establish neither general compiler compatibility nor source-byte,
runtime or target-access correspondence.

Clang 23.1.5 ASan/UBSan checks passed for both new harnesses with
`-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The sanitized native harness read the ordinary focused-build fixtures. Targeted
clang-analyzer/bugprone checks passed for both new production translation units
without project diagnostics. The normal application build and internal links
also passed. The native harness independently compared filename bytes with
libelf section data before checking their recorded-path suffixes.

Full focused logs, exact commands, source snapshots and retained earlier diagnostic
logs are in `build/se09-source-work-20261129/`, including `focused-delivery.log`,
`analysis-delivery.log`, `sanitize-unit-delivery.log`, `sanitize-native-delivery.log`
and `build.log`. Final baseline, complete project analysis,
fortified test/support-source compilation and maintainer acceptance of this batch
remain pending. Eligible DWARF catalogs, captured scopes/evidence, shared helper
jobs, dispatch/publication and supervised reconstruction remain SE09 integration
work. Hosted CI, physical qualification and F07 acceptance remain separate gates.


## SE09 source-provenance baseline closeout — 2026-11-29

The maintainer-run fresh fortified baseline in
`build/se09-source-owner-20261129/` passed all three stages. Examination of complete
logs, `summary.json` and all individual command records confirmed 199 test commands
returned zero, complete clang-analyzer/bugprone analysis passed across 118 production
translation units without project diagnostics, and fortified test/support-source
compilation passed. All 530 recorded input hashes matched before catalog changes
began. This closes the previous declaration-provenance batch's pending local
baseline. Hosted CI, physical qualification and F07 acceptance remain separate.

## SE09 eligible DWARF catalogs and source alternatives — 2026-11-29

The helper-local [DWARF provider](native-symbol-engine.md#eligible-dwarf-catalog-and-index-se09-partial)
now composes complete eligible inventories into the existing index/search/window
core, retaining all recorded source derivations. Focused fortified commands were:

```sh
make BUILD_DIR=build/se09-catalog-focused-20261129 \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-source-index test-symbol-dwarf-catalog \
  test-symbol-dwarf-catalog-native test-symbol-search test-symbol-window \
  test-symbol-search-native test-symbol-dwarf-provenance \
  test-symbol-dwarf-provenance-native
```

The encoded catalog harness passed 1,648 cases over ELF classes, byte orders,
DWARF4/5, DWARF32/64 and independent line versions 2–5. It checks empty/type-only
catalogs, direct and inherited owners, multiple physical source candidates,
nonlocal/local data, declarations, origin filtering, unsupported coverage and
malformed late records without prefix publication. Missing required abbreviation
dependencies fail explicitly; framed unsupported unit kinds retain coverage.
The fault request passed all
allocation-failure positions through success, 288 service-boundary cancellations,
exact/one-byte-under shared ownership budgets, separate index exhaustion,
entry-ceiling boundaries, invalid service sizes, persistent EINTR without progress
inflation, resumption and EIO failure. Its construction/index peak was 393,609
owned bytes, excluding borrowed retained source inventories and backing. This
fixture measurement is neither RSS nor an SE10 production limit. All accounts
returned to zero after cleanup.

The source-index harness verifies alternative-path matching without concatenation,
physical-owner preservation, deep ownership after input mutation, 70,000-byte
alternative ordering/matching beyond summaries, result-window counts/status,
allocation failure, exact budgets and mandatory count representability. Existing
search, window and native ELF discovery checks remain passing regressions. The
window payload is version 2, preserving the 128-byte row prefix and existing fixed
representation ceilings. Version 1 is rejected as unsupported.

| Native fixture | Definitions | Declarations | Functions | Nonlocal data | Excluded locals | Inline metadata | Path derivations |
|---|---:|---:|---:|---:|---:|---:|---:|
| Optimized DWARF4 | 13 | 13 | 20 | 6 | 4 | 5 | 26 |
| Optimized DWARF5 | 13 | 14 | 20 | 7 | 4 | 5 | 54 |
| DWARF4 type units | 4 | 7 | 11 | 0 | 2 | 0 | 10 |

The native harness confirms distinct duplicate counters in the left/right files,
source-specific filtering, overloads, method discovery and continued owned-index
queries after provider and disposable source-cache cleanup. These observations
establish metadata ownership, not continuing eligibility after artifact closure,
source-byte correspondence or runtime authority. No fixture execution, GDB session
or target access occurred.

A new late-failure case exposed an incorrect diagnostic in source composition:
an out-of-range declaration-file number was classified as an invalid API request.
It now reports malformed metadata and rejects the entire catalog. Required parser
assertions and malformed-frame checks remain intact; window golden bytes and
unknown-bit/version cases follow the explicit version-2 schema.

Clang 23.1.5 ASan/UBSan checks passed for the source-index, encoded catalog,
native catalog and window harnesses using `-O1 -g -fsanitize=address,undefined` and
`-fno-omit-frame-pointer`, `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The native sanitizer check read the ordinary
focused-build fixtures. Targeted clang-analyzer/bugprone checks passed for all
five changed production translation units without project diagnostics. The
normal application build and internal documentation links passed.

Full logs, exact commands, source snapshots and retained earlier diagnostic logs
are in `build/se09-catalog-work-20261129/`, including `focused-delivery.log`,
`analysis-delivery.log`, `sanitize-catalog-final.log`, `sanitize-source-index-final.log`,
`sanitize-native-final.log`, `sanitize-window-final.log` and `build.log`.
Full fortified baseline, complete project
analysis, fortified test/support-source compilation and maintainer acceptance of
this batch remain pending. Captured scopes/evidence, shared helper jobs/dispatch,
frontend publication and supervised reconstruction remain SE09 work. Hosted CI,
physical qualification and F07 acceptance remain separate gates.


## SE09 catalog baseline closeout — 2026-11-29

The maintainer reported the catalog baseline passing. Retained records in
`build/se09-catalog-owner-20261129/` confirm all 202 individual test commands
returned zero, complete analysis of 119 production translation units passed,
and fortified test/support-source compilation passed. All 535 recorded input
hashes matched the worktree before subsequent implementation; the tested tree
had no local changes. No project analyzer diagnostic was emitted; the reported
generated/suppressed counts cover system headers and existing exclusions.
This accepts the eligible DWARF catalog/source-index batch within its recorded
scope. It does not complete SE09, F07, hosted CI or physical qualification.

## SE09 captured scopes and independent evidence — 2026-11-29

Implemented fixed selected/All Open query membership over registered primary
contexts and existing direct companion inventories, plus independently owned
scoped validation groups. Scope captures retain request identity, exact context
and membership revisions, relationships and independently bound evidence.
New registrations cannot enter completed queries; invalidating required membership
or evidence makes them unavailable. Claim groups preserve complete/absent/partial/
unsupported coverage, physical scopes, original work/process provenance and
transitive dependencies without assigning runtime or access authority.

Typed claims are imported from an already validated producer, not established
by this ownership layer's shape checks. Actual helper receipt encoding/import,
shared dispatch, frontend publication/reconstruction and combined integration
fault verification remain separate SE09 work. No Symbols UI, decoder-cache
integration or target request is introduced by this batch.

Focused verification passed with:

```sh
make BUILD_DIR=build/se09-evidence-focused-20261129 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-query-scope test-symbol-companion-owner test-symbol-artifact
```

The new ownership harness covers empty/selected/All Open membership, duplicate
origin spellings without identity merging, primary ordering, exact evidence
binding, stale construction and closure, invalid scope/record coordinates,
complete/absent/partial/unsupported claims, wrong work/process/backing completion,
12 evidence cancellation checkpoints and four scope cancellation checkpoints.
A 129-group chain retains exactly 128 ancestors and rejects a further dependency;
withdrawal reaches dependent groups without invalidating unrelated evidence.
Release and collection return all allocation accounts to zero without recursive
reclamation. Allocation-failure positions through success preserve prior facts.
Eight admitted builds/captures reject a ninth explicitly. A representative
single-claim request passed exact/one-byte-under frontend/evidence/construction
ownership peaks of 496/288/168 bytes respectively; this excludes pre-existing
registry/context ownership and is not RSS or a production-sizing result.

The companion-owner regression checks query capture around a real authored
relationship commit/detach, both physical members, companion-only narrowing and
leases delaying backing eviction. It also verifies a companion attached between
query commitment and first inventory service cannot enter that pending query.
Membership revisions are retained before inventory service.

Clang ASan/UBSan checks passed for the new query-scope harness and the extended
companion-owner harness, with `-O1 -g -fsanitize=address,undefined`,
`-fno-omit-frame-pointer`, `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. Targeted clang-analyzer/bugprone checks passed
for both new production translation units, without project diagnostics or new
suppressions. The preflight also prompted typed request/completion structures
instead of adjacent convertible identity/enum parameters.

Exact commands, source snapshots, initial diagnostic logs and final focused,
sanitizer and analysis logs are retained in `build/se09-evidence-work-20261129/`.
The ordinary application build and documentation link checks are recorded there.
Full fortified baseline, complete project analysis, fortified test/support-source
compilation and maintainer acceptance remain pending for this batch. Hosted CI,
physical qualification and F07 acceptance remain separate gates.


## SE09 scopes and evidence baseline closeout — 2026-11-29

The maintainer reported the captured-scope/evidence baseline passing. Retained
records in `build/se09-evidence-owner-20261129/` confirm all 203 individual test
commands returned zero, complete analysis of 121 production translation units
passed, and fortified test/support-source compilation passed. All 540 recorded
input hashes matched the worktree before subsequent implementation; the tested
tree had no local changes. No project analyzer diagnostic was emitted.
This accepts the captured-scope/evidence batch within its recorded scope. It does
not complete SE09, F07, hosted CI or physical qualification.

## SE09 supervised discovery dispatch — 2026-11-29

Implemented private native BUILD, QUERY and DROP operations over one captured
inventory, reusable worker-owned indexes, generation-bound handles, complete
coverage receipts and independently cancellable shared construction interests.
Worker retirement retains arguments and backing ownership until borrowers have
retired; release acknowledgement follows cleanup and outgoing-frame completion.
Cache removal prevents new lookups while an already pinned query can finish.
Helper restart loses disposable indexes without implicitly rebuilding them or
retargeting old generation-bound requests.

The native harness supplies explicit section roles and authored capture identities
for protected copies of the maintained DWARF4, DWARF5 and DWARF4 type-unit
fixtures. Native discovery produced 26, 27 and 11 records respectively; explicitly
selected ELF tables produced 27 records for the DWARF5 fixture. These counts
characterize the recorded host/toolchain fixtures, not universal compiler output.
No target was attached or accessed. The existing helper-isolation regression also
confirmed a real GDB process survived helper failure and answered structured MI.

Focused verification used:

```sh
make BUILD_DIR=build/se09-dispatch-focused-20261129 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-discovery test-symbol-discovery-native \
  test-symbol-operation test-symbol-helper test-symbol-resource \
  test-symbol-companion-attach test-symbol-helper-native
```

The new checks cover malformed/truncated/unsupported schemas, empty build input,
binary patterns, reserved bytes, invalid capacities and early allocation failure.
They exercise independent shared-consumer cancellation, scoped receipt decoding,
source and ASCII-case filters, repeated asynchronous operations retaining one
committed query identity, cache saturation, dropped-but-pinned indexes and
process-generation fencing even when numeric handles are reused after restart.
Construction cancellation at multiple service positions and bounded retirement
return local allocation accounts to zero. Invalid composed-producer checkpoint
profiles are rejected; unset discovery capacity reports Unsupported before
filesystem access. Existing resource and companion ownership regressions pass.

Clang 23.1.5 ASan/UBSan checks passed for both new schema/ownership and native
helper harnesses, using `-O1 -g -fsanitize=address,undefined`,
`-fno-omit-frame-pointer`, `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The native sanitizer check used ordinary focused
fixture binaries, with the harness and helper instrumented. Focused
clang-analyzer/bugprone checks passed for discovery, its codec, operation dispatch,
worker retirement and parent supervision: five production translation units,
without project diagnostics.

Exact commands, retained diagnostic logs and source snapshots are in
`build/se09-dispatch-work-20261129/`, including `focused-final.log`,
`analysis-final.log`, `sanitize-unit.log` and `sanitize-native.log`.
The ordinary application build, 420 internal documentation links and
`git diff --check` passed. Full fortified baseline, complete project analysis,
fortified test/support-source compilation and maintainer acceptance of this batch
remain pending.

Frontend receipt import, atomic combined-scope publication and supervised
reconstruction remain the next integration work. Complete combined cancellation,
resource and failure verification also remains open. No Symbols UI, runtime
binding, new target operation or production sizing result is claimed here.


## SE09 dispatch baseline closeout — 2026-11-30

The maintainer reported the shared-helper dispatch baseline passing. Retained
records in `build/se09-dispatch-owner-20261129/` confirm all 205 individual test
commands returned zero, complete analysis of 123 production translation units
passed, and fortified test/support-source compilation passed. All 546 recorded
input hashes matched before subsequent implementation; the tested tree had no
local changes. No project analyzer diagnostic was emitted. This accepts the
shared-helper dispatch batch within its recorded scope, not SE09 completion,
F07, hosted CI or physical qualification.


## SE09 combined publication and reconstruction — 2026-11-30

Implemented complete full-field merging across captured native inventories,
private combined query/window transport, pane-local immutable frontend result
publication, scoped native receipt import after exact helper release and explicit
supervised reconstruction over retained frozen recipes. Index sorting and merge
comparison share one implementation; summaries never determine order.

Focused verification passed with:

```sh
make BUILD_DIR=build/se09-publication-focused-20261130 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-merged test-symbol-results-native \
  test-symbol-discovery test-symbol-discovery-native \
  test-symbol-query-scope test-symbol-window test-symbol-search
```

Additional focused checks passed for combined request framing and the existing
`test-symbol-source-index` provenance/filter/order regression.

The combined-core fixture uses two 300-record inventories with 306-byte names
whose 256-byte display summaries are identical. All 600 records remain reachable
in three canonical windows, with exact interleaving by the complete names and the
same complete-sequence witness on every page. Known-invalid framing, unsupported
versions, cancellation at multiple service positions and selected allocation
failures expose no prefix and return allocation accounts to their prior usage.
Empty captured scopes produce explicit empty results.

The native frontend harness uses protected frozen copies of the maintained
DWARF4/5 fixtures, real artifact/scope/evidence owners and a real private helper.
A search for `duplicate_counter` returns four physical records across the two
contexts. Exact coverage receipts are imported only after matching helper release;
helper shutdown preserves independently owned displayed results and evidence.
Navigation after restart rejects stale handles. Explicit reconstruction reproduces
the original complete sequence, total and displayed bytes. It does not reopen an
origin or automatically rescan after failure.

Injected failure in the second required catalog, a malformed receipt, cancellation
during active construction, rejection at the frontend allocation ceiling and a
superseding Search preserve the prior valid snapshot. A structurally valid reply
with an inconsistent reconstruction witness makes the affected established plan
unavailable rather than silently changing its sequence. A fresh explicit Search
can establish a new result. Direct destruction of an open result, explicit closure,
historical display, subsequent withdrawal and final cleanup return all frontend,
evidence, construction and fixture-storage accounts to zero. The checks attach no
target and issue no runtime evaluation, target read, write or execution request.

Clang 23.1.5 ASan/UBSan checks passed for both new harnesses with
`-O1 -g -fsanitize=address,undefined`, `-fno-omit-frame-pointer`,
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.
The native sanitizer check instruments the frontend/helper and uses ordinary
focused-build fixture binaries. Focused clang-analyzer/bugprone checks passed for
nine affected production translation units without project diagnostics. An initial native composition failure exposed a single-inventory ownership guard
that incorrectly rejected combined queries; the guard now checks the relevant
ownership profile. Initial preflight findings concerned binary magic representation and explicit typed
pointer-array conversions; they were corrected without suppressing those checks.

Exact commands, earlier diagnostic logs, source snapshots and final focused,
sanitizer and analyzer logs are retained in
`build/se09-publication-work-20261130/`, including `focused-delivery.log`,
`analysis-final.log`, `analysis-results-final.log`, `results-final.log`,
`focused-framing-source.log`, `sanitize-merged.log`, `sanitize-framing.log` and
`sanitize-native-final.log`.
The ordinary application build, 422 internal documentation links and
`git diff --check` passed. Full fortified baseline, complete project analysis,
fortified test/support-source compilation and maintainer acceptance of this batch
remain pending. The final SE09 combined cancellation/resource/failure matrix, SE10 production measurements,
Symbols UI/live consumer integration, hosted CI, physical qualification and F07
acceptance remain separate work.


## SE09 publication baseline closeout — 2026-11-30

The maintainer reported the combined-publication baseline passing. Retained
records in `build/se09-publication-owner-20261130/` confirm all 207 individual test
commands returned zero, complete analysis of 126 production translation units
passed without project diagnostics, and fortified test/support-source compilation
passed. All 554 recorded input hashes matched before subsequent changes; the
tested tree had no local changes. This accepts the publication/reconstruction
batch within its recorded metadata profile. The final combined verification
below completes the remaining implementation work; its fresh baseline and
foundation acceptance remain separate.


## SE09 combined fault verification — 2026-11-30

Extended the maintained native publication harness to compose 32 independently
owned result consumers with the real artifact, captured-scope, evidence and helper
owners. DWARF4/5 protected fixture copies remain the only inputs; no target is
attached. Simultaneous replacements, bounded retirement rejection and cancellation
of half the pending replacements preserve each affected consumer's old valid
window without interfering with siblings. Primary membership revision makes only
dependent captures unavailable; a new explicit Search supplies the revised exact
capture rather than retargeting an old plan.

The same helper rejects admission beyond 64 underlying jobs while retaining
cancellation/control service. One native BUILD serves 64 explicitly attached
interests alongside the result owners' navigation. Cancelling its root and half
its consumers leaves the survivors successful; the root's release notification
follows all interest retirement. Separate Search commits remain independent
builds; no equivalence or automatic sharing is inferred from names or paths.

Evidence-account exhaustion, rejected temporary reply ownership and rejected
frontend candidate allocation preserve the previous valid snapshot. Closing during
navigation cancels that operation and retains inert historical display. Withdrawn
evidence cannot become history. SIGKILL after the replacement BUILD's first
service fails unfinished reconstruction, confirms reap and preserves independently
owned valid results. Old handles fail in a fresh explicitly started helper;
explicit reconstruction reproduces the original query. Reported backing-integrity
loss withdraws eligibility immediately. All frontend, evidence, construction and
fixture-storage allocation accounts return to zero after cleanup.

The combined checks exposed a reconstruction bug: a parent-reported Malformed
channel failure also marked independently valid metadata invalid. A deterministic
regression reproduced that loss of the previous result. The helper now reports
whether an outcome came from a complete validated worker result; publication
requires that provenance before treating native failure diagnostics as metadata
or backing-integrity invalidation. Incomplete diagnostics remain insufficient.
Tests retain both preservation for channel failure and withdrawal for completed
native metadata failure. Interrupted framing remains fail-closed; no unsafe
channel recovery is introduced.

The 600-record merge harness now injects failure at all 518 allocations in one
complete construction, cancels at 24 positions distributed across its measured
service sequence and checks duplicate rows, overflowing lengths, mismatched inner
query identities and invalid intervals. Reconstructing both disposable indexes
reproduces all three canonical encoded windows byte for byte, despite identical
256-byte name summaries.

Focused commands and diagnostic logs are retained under
`build/se09-final-work-20261130/`. Fixture allowances include a 64 MiB decoder
account and 96 cache entries, not new production defaults or RSS guarantees.
The ordinary focused build uses:

```sh
make BUILD_DIR=build/se09-final-focused-20261130 CPPFLAGS=-D_FORTIFY_SOURCE=3 \
  test-symbol-results-native test-symbol-merged test-symbol-helper test-symbol-helper-native
```

The focused publication, merge, helper and real-GDB isolation checks passed.
Clang 23.1.5 ASan/UBSan checks passed for the extended merge and native publication
harnesses with `-O1 -g -fsanitize=address,undefined`,
`-fno-omit-frame-pointer`, `ASAN_OPTIONS=detect_stack_use_after_return=1` and
`UBSAN_OPTIONS=halt_on_error=1`. The native harness/helper were instrumented;
fixture binaries came from the ordinary fortified focused build. Focused
clang-analyzer/bugprone checks passed for both changed production translation
units without project diagnostics. The ordinary application build,
424 internal documentation links and `git diff --check` passed.

Retained evidence includes `focused-delivery.log`, `focused-verified.log`,
`sanitize-merged.log`, `sanitize-verified.log`, `analysis-focused.log`,
`analysis-results-final.log` and `build-final.log`. Earlier diagnostic logs and
the failing deterministic regression remain alongside these passing records.

The combined checks extend the previously passing component coverage for native
producer failures, companion membership, transitive evidence, framing/descriptor
hygiene, fairness, watchdogs, cleanup and GDB isolation. They establish neither
production sizing/performance nor a functional Symbols UI. SE10 measurements,
SE11 offline integration, live/runtime consumers, hosted CI, physical ARM/Xtensa/
RISC-V qualification and F07 acceptance remain separate. The final fresh
fortified baseline, complete static analysis, fortified test-source compilation
and maintainer acceptance of SE09 remain pending.


## SE09 delivery closeout — 2026-11-30

The maintainer reported the final SE09 baseline passing. Retained records in
`build/se09-final-owner-20261130/` confirm all 207 individual test commands returned
zero, complete analysis of 126 production translation units passed without project
diagnostics, and fortified test/support-source compilation passed. All 554
recorded input hashes matched before subsequent implementation; the tested tree
had no local changes. This accepts SE09 within its documented native metadata
profile, including combined cancellation/resource/failure verification.
Production sizing, offline UI, runtime consumers, hosted CI, physical qualification
and F07 acceptance remain separate gates.


## SE10 production sizing — 2026-11-30

The implemented metadata pipeline was measured with real charged allocations,
actual serialized windows and independently retained frontend results. This
replaces the earlier representation study's assumed metadata allowance for the
measured profile; it does not turn that historical study into production evidence.
The [resource policy](native-symbol-engine.md#measured-metadata-capacities)
records the selected operational defaults. Fixed representation constraints,
admission ceilings, frontend subsidiary budgets and deadlines are unchanged.

The host was Linux 7.3.4-arch1-2, x86-64. Host fixtures used GCC 16.2.1 (20260810)
and Clang 23.1.5; ARM used arm-none-eabi-gcc 16.2.0; Xtensa and RV32 used
Espressif GCC 15.2.0, crosstool-NG `esp-15.2.0_20251204`. The engine/driver used
`-O2 -g`, C17 strict warnings and `_FORTIFY_SOURCE=3`. No GDB or physical target
participated in the sizing runs.

### Inputs and reproduction

`tools/symbol-corpus.py` generated four compilation units, each with 256
function/global pairs, a 300-byte shared identifier prefix and a duplicate file
static. Native GCC/Clang DWARF 5, Cortex-M4 Thumb DWARF 4, ESP32-S3 Xtensa DWARF 4,
RV32IMAC/ILP32 DWARF 5 and big-endian ARM DWARF 4 linked images each yielded 2,053
catalog records. The wide-name input used one unit, eight pairs and a 4,096-byte
prefix. Images were linked without a runtime and never executed.

Commands from the repository root, with the Espressif toolchain directories on
`PATH`:

```sh
python3 tools/symbol-corpus.py build/se10-work-20261130/corpus \
  --units 4 --records 256 --name-bytes 300
cc -std=c17 -Wall -Wextra -Werror -Wmissing-prototypes -O0 -g -gdwarf-5 \
  -fno-pie -no-pie -nostdlib -Wl,-e,sizing_entry \
  build/se10-work-20261130/corpus/unit_*.c -o build/se10-work-20261130/native-long.elf
arm-none-eabi-gcc -std=c17 -Wall -Wextra -Werror -Wmissing-prototypes \
  -mcpu=cortex-m4 -mthumb -O0 -g -gdwarf-4 -nostdlib -Wl,-e,sizing_entry \
  build/se10-work-20261130/corpus/unit_*.c -o build/se10-work-20261130/arm-long.elf
xtensa-esp32s3-elf-gcc -std=c17 -Wall -Wextra -Werror -Wmissing-prototypes \
  -mlongcalls -O0 -g -gdwarf-4 -nostdlib -Wl,-e,sizing_entry \
  build/se10-work-20261130/corpus/unit_*.c -o build/se10-work-20261130/xtensa-long.elf
riscv32-esp-elf-gcc -std=c17 -Wall -Wextra -Werror -Wmissing-prototypes \
  -march=rv32imac -mabi=ilp32 -O0 -g -gdwarf-5 -nostdlib -Wl,-e,sizing_entry \
  build/se10-work-20261130/corpus/unit_*.c -o build/se10-work-20261130/riscv-long.elf
make BUILD_DIR=build/se10-focused-20261130 CPPFLAGS=-D_FORTIFY_SOURCE=3 symbol-measure
build/se10-focused-20261130/symbol-measure build/se10-work-20261130/native-long.elf dwarf 1
```

The Clang input used the native command with `clang`; the big-endian ARM input
added `-mbig-endian`. The wide input used the native command over the separately
generated `wide-corpus` (`--units 1 --records 8 --name-bytes 4096`). The malformed
input replaced `.debug_info` with its first 16 bytes using `objcopy --dump-section`
and `--update-section`; the compressed input used
`objcopy --compress-debug-sections=zlib-gabi` on the native long-name image.
A retained pre-SE10 application executable supplied the larger real-world input:
4,451,928 bytes, SHA-256
`f1bba26220420538e7a75d0994dfa9f3fdde9754e2399c9f261b55e2e59e8ba2`.
Compiler/debug-path changes can change generated ELF hashes; manifests retain the
exact source hashes. The application measurement requires that retained executable
to reproduce the same bytes, rather than rebuilding a later tree.

### Recorded observations

The following serial runs used the selected discovery profile. Byte peaks are
successful charged-reservation high-water marks, excluding allocator internals,
libelf/JSON tool overhead and RSS. Cold means an empty helper/index, not flushed
kernel caches. Windows include actual wire completion; separate frontend decode
steps were measured too. Timings are observations on this host, not latency
promises or universal corpus coverage.

| Input / provenance | Records | Decoder peak, bytes | Retained index, bytes | Cold build, s | Warm window, ms |
|---|---:|---:|---:|---:|---:|
| x86-64 GCC / DWARF | 2,053 | 12,510,956 | 2,395,214 | 6.820 | 48.461 |
| x86-64 Clang / DWARF | 2,053 | 10,984,228 | 1,725,935 | 4.337 | 48.748 |
| ARM little-endian / DWARF | 2,053 | 12,175,264 | 2,060,572 | 6.817 | 51.063 |
| ARM big-endian / DWARF | 2,053 | 12,175,264 | 2,060,578 | 7.715 | 53.127 |
| Xtensa / DWARF | 2,053 | 12,175,264 | 2,060,575 | 7.899 | 47.870 |
| RV32 / DWARF | 2,053 | 12,510,860 | 2,395,213 | 8.259 | 48.816 |
| Application / DWARF | 5,706 | 127,731,730 | 2,870,073 | 83.908 | 6.803 |
| Application / ELF | 1,905 | 1,093,663 | 418,590 | 1.065 | 4.827 |
| Wide names / DWARF | 18 | 901,747 | 141,803 | 0.042 | 4.250 |

The application catalog contained 5,706 physical records and 2,918 definition
matches, with **147 partial source-provenance records** and no partial names.
This is qualified metadata coverage, not an artifact-wide completeness claim.
Its first/last/reconstructed windows took 7.074/5.248/8.439 ms; explicit rebuild
took 85.689 s. Concurrent acquisition completed in 30.763 ms while construction
took 84.108 s. The slow catalog remains inside the existing absolute heavy-job
deadline on this host, with limited margin; slower or larger inputs may time out.
There is no silent deadline extension or claim that every admitted file indexes.

Across successful serial cases, encoded windows stayed below 181 KiB and frontend
accounting below 574 KiB, including retained old/candidate windows and received
payloads. Maximum observed parent helper-pump service was below 0.257 ms;
frontend decode-step service stayed below 0.041 ms. These maxima describe the
standalone harness, excluding polling waits; actual Symbols UI responsiveness
requires SE11 integration and acceptance. Cancellation after observed first
service completed with release proof in less than 0.101 ms in these runs. It
does not qualify cancellation during every possible blocked filesystem operation.

Thirty-two independently retained small DWARF inventories consumed 523,392 bytes
of index accounting, 539,080 bytes of total retained decoder ownership and
2,096,425 bytes at decoder peak. All successful cases reproduced the original
encoded first window exactly after explicit helper stop, confirmed reap and
rebuild; cleanup returned frontend/staging usage to zero. The existing 32-owner
publication harness separately observed frontend/evidence/construction/staging
peaks of 872,317/23,904/13,027/128 bytes during combined pressure and failure paths.

The selected callable/type/parameter profile was exercised against the maintained
DWARF 4/5 and type-unit native fixtures. Charged peaks were
10,336,357/10,337,269/4,643,694 bytes respectively. Existing ready/partial counts,
physical selection, instance/static member assertions and cleanup checks passed;
partial signatures remained explicitly partial. These small C++ fixtures do not
prove performance for all template or deeply connected type graphs.

The controlled 1 MiB decoder run returned Resource Failure with no index, at a
977,312-byte peak. The truncated `.debug_info` run returned Malformed with no
index. The compressed input returned an explicitly unsupported section scope,
zero records and one unsupported scope, rather than a false complete empty catalog.
All 13 measurement processes completed with zero exit status; their operation
outcomes remain distinct. Finite byte/count limits reject larger or pathological
cases without raising ceilings, shrinking canonical windows or discarding valid
independent facts.

### Ownership and limitations

The selected shared decoder allowance accommodates the observed large construction
peak alongside bounded retained indexes. A separate per-build construction account
owns decoded sources, relationships, text and line arenas; completed indexes have
their own byte bound. Existing root accounting still limits their sum. Count
maxima are independent constraints, not a promise that all maxima fit together.

The allocation review covered decoder inventories/graphs/text, cache entries and
pins, helper jobs/interests and completed replies, control/wire storage, frontend
old/candidate windows and recipes, scope captures, companion iterators/relationships
and flattened evidence dependencies. Each remains under an existing charged
owner plus finite byte/count limits. Usage snapshots add fixed accounted counters;
they do not enumerate metadata, trigger discovery or authorize actions. Prepared
live-action ownership and consumer-specific buffers remain their later gates.

Evidence is retained under `build/se10-work-20261130/`: source manifests,
`artifact-hashes.json`, the ten ELF inputs, `tool-versions.json`, exploratory
probe logs and final `measurements/` JSON/stderr plus `commands.jsonl`. The
maintained generator and measurement driver preserve reproduction logic even
if ignored working files are lost. Exact historical application bytes, build
paths, tool versions and host timings still require those retained inputs;
this record alone cannot reproduce identical timings. Serial discovery measurements
preceded additive callable-default and equivalent checked-argument/type corrections;
the discovery capacities and successful measured paths are unchanged.

These measurements do not establish RSS bounds, all-producer compatibility,
remote MI/RSP envelopes, physical transaction behavior, target access safety or
F07 acceptance. Offline cross-compiled ARM/Xtensa/RISC-V inputs are not physical
STM32/ESP32 validation. The existing hardware regression and consumer gates remain.


### Focused verification and delivery boundary

The focused fortified checks in [the testing guide](testing.md#native-metadata-sizing-se10)
passed, including helper/companion compatibility, scoped discovery/publication,
usage generation/schema/service boundaries, peak accounting and inert policy
construction. The callable assertions used the selected production profile.
Clang 23.1.5 ASan/UBSan checks passed for wire, operation and policy ownership;
an instrumented driver/helper retained 32 indexes, cancelled, restarted,
reconstructed exact windows and returned accounting to zero without sanitizer
diagnostics. Instrumentation used `-O1 -g -fsanitize=address,undefined` and
`-fno-omit-frame-pointer`; the reconstruction run also used
`ASAN_OPTIONS=detect_stack_use_after_return=1` and `UBSAN_OPTIONS=halt_on_error=1`.

Focused clang-analyzer/bugprone review covered the five changed production units
(`budget`, `discovery`, `helper`, `operation`, `policy`) and the measurement driver.
Initial findings in new constant arithmetic and driver argument construction were
corrected without suppressions; the corrected scopes passed without project
diagnostics. Production decoder algorithms and measured successful paths were
unchanged by those corrections. Deterministic generator checks reproduced source
manifests and rejected existing destinations and five invalid/oversized profiles.
Logs include `focused-final.log`, `focused-corrected.log`, `usage-boundaries.log`,
`analysis-focused.log`, `analysis-corrected.log`, `analysis-final.log`,
`sanitize-focused.log`, `sanitize-corrected.log` and `sanitize-measure.*` in the
retained SE10 evidence directory. Initial failures remain alongside corrected
results. The normal application build, 395 internal documentation links and
`git diff --check` passed. Full fortified baseline, complete project analysis, fortified test-source
compilation and maintainer acceptance of SE10 remain pending. SE11 is the next
offline consumer gate; live consumers and physical qualification remain separate.

## Responsive workspace and input rendering — 2026-11-30

The correction retains the six root groups and existing split trees. The previous
layout coupled horizontal and vertical fallback, admitted only one or three
columns and rendered all three lower docks even when their columns were hidden.
Compact selectors used label-dependent content inside fixed hit regions, with
selection inherited from control focus. The corrected layout admits three, two
or one columns independently of height, renders only associated visible docks
and uses equal, fully clickable selectors styled from actual pane selection.

Automatic column admission uses 42 usable cells per primary subtree, or its
larger minimum, plus one-cell gutters. Deliberate divider resizing retains the
20-cell leaf minimum. Manual adjustments capture independent width/height
references. A cumulative 25% change resets only the affected proportions equally;
minor resizing retains them. Clearing the adjustment flag after redistribution
prevents repeated redraws from overwriting new user choices.

Memory headers and rows now share the actual grouping width and horizontal
viewport. The fixed hexadecimal padding previously kept ASCII at the same column
for every grouping. Memory and Console instead share inline input geometry with
inert placeholders. The disappearing field border under menus was a shared
painting-order defect: Vim field decoration ran after popup controls had replaced
underlying controls. Base fields are now fully painted before overlays, while
dialog fields retain their own final rendering and Vim status.

Focused checks used GCC 16.2.1, GDB 18.1, clang-tidy 23.1.5 and tmux 3.8 on Linux
7.3.4 x86-64. Builds used `BUILD_DIR=build/ui-focused-20261130` and
`CPPFLAGS=-D_FORTIFY_SOURCE=3`. The [responsive verification procedure](testing.md#responsive-columns-inputs-and-memory-alignment)
covers the manual matrix. Recorded focused passes include:

- `test-layout`: exact automatic boundaries, repeated one/two/three-column
  transitions, independent vertical fallback, hidden-group ownership, two-column
  divider rounding and cumulative per-axis redistribution.
- `test-render` and `test-workspace`: frame composition, full selector styling
  and padding hit areas in color/monochrome, nested panes, docking, mouse/keyboard
  resizing, tab focus, scrolling and compact restoration.
- `test-navigation`, `test-tui` and `test-keybinds-tui`: spatial transfer, literal
  entry, Backspace/Enter, custom bindings, Vim editing, bracketed paste, resize
  and terminal restoration. Keybind checks also passed through isolated tmux.
- `test-memory` and `test-memory-tui`: grouping/header alignment, existing read
  policies, drafts, explicit Go, partial/error behavior and pane independence.
  The terminal suite also passed through isolated tmux.
- `test-native-tui`: ordinary Console editing, accepted/rejected drafts,
  keyboard access, caret and cleanup; isolated tmux additionally covered empty,
  populated and cleared placeholders. `test-popups-tui` passed directly and
  through tmux, retaining adaptive menus, dialogs and focus.
- Focused clang-analyzer/bugprone checks passed for `src/layout/layout.c`,
  `src/model/memory.c` and `src/tui/app.c`, without project diagnostics.

Logs remain under `build/ui-layout-work-20261130/`. Initial failures are retained:
legacy assertions expected manual ratios after substantial resizing or fixed
input labels; new assertions also exposed incomplete-frame waits and misplaced
placeholder checks in the terminal harness. Corrected checks wait for the
relevant rendered state and retain editing, safety and geometry assertions.
The Vim regression found during iteration required distinguishing base painting
from the dialog's final field/status pass; both normal and Vim dialog paths
subsequently passed.

This is host UI evidence. Complete fresh fortified baseline, full project
analysis, fortified test-source compilation, maintainer visual acceptance and
new physical regressions remain separate requirements. No hardware read-width,
MMIO behavior, SE11 consumer implementation or release acceptance is established.


## SE10 baseline review — 2026-11-30

The maintainer's run in `build/se10-owner-20261130/` started from the clean SE10
implementation tree. The complete logs and per-command results record 208 test
commands with zero failures, successful analysis of all 127 production units,
and successful fortified compilation of the test sources. All three stage exit
statuses are zero. The 281 Symbol Engine source/header/unit-test hashes checked
against the run's initial manifest remain unchanged.

The aggregate result is nevertheless **FAIL / BLOCKED**: 28 UI source/header/test
inputs changed during execution. This is a source-consistency failure, not a
recorded failing test or analyzer finding. The stage results are retained as
observations, but do not establish a successful full baseline for an unchanged
combined tree. No SE10 production correction follows from these logs.

The responsive workspace correction has separate focused evidence above.
A fresh fortified `test-ci` run, full analysis and test-source compilation on the
unchanged combined tree are still required before final acceptance. SE10
implementation is delivered; coherent full verification and maintainer acceptance
remain pending. SE11 has not started.


## Keyboard interaction and presentation refinements — 2026-11-30

This update builds on the responsive workspace correction. Ctrl+arrow movement
was limited to Content Focus, while pane bodies were omitted from ordinary
control traversal without a keyboard entry action. F2 now enters/returns from
contents and directional pane movement uses visible geometry in either mode.
F1 exposes interaction help, Shift+F10/right-click opens selected-row actions,
and F4/Alt+1/2/3 temporarily peeks at lower partners. Existing execution and field
bindings remain; thirty-entry saved maps preserve their assignments and acquire
only nonconflicting new defaults. The complete map has 34 entries.

Rendering investigation identified implicit curses input refresh of `stdscr`
and repeated presentation during input bursts. Input now uses a separate
nonvisual window; composition rebuilds controls between events and presents once
per bounded burst. Dropdown restoration happens before base painting. Menu
selection retains action identity, row anchors retain their geometry, and changed
row/model/context evidence disables stale actions. A newly revealed code column
also invalidated an already-current frame snapshot, expiring register edit
reviews during responsive resizing. Fresh context is now reused; actual execution
and selection changes retain their invalidation behavior.

The [interaction contract](architecture.md#shared-interaction-and-presentation-contracts)
records the information audit, availability policy, peek restoration and draft
transfers. Connection kind stays in the session description; execution state
stays in the footer; `[step]` identifies the execution-owner code pane, with a
hidden/narrow fallback. Cached Details retains longer safety explanations.
Unread/stale, MMIO and uncertain-write warnings remain in their relevant context;
compact variable panes retain verification feedback even when Value is clipped.
Memory access review remains separate from reading. Transfers prepare reviewed
expression/address drafts without evaluation, reads, consent or PC mutation.
Child display names and incomplete register samples cannot become expressions.

### Focused host evidence

Configuration: Linux x86-64, GCC 16.2.1, GDB 18.1, clang-tidy 23.1.5,
tmux 3.8, GNU Make 4.4.1 and ncursesw 6.6.20251230. Focused objects used
`BUILD_DIR=build/ux-focused-20261130`, `CPPFLAGS=-D_FORTIFY_SOURCE=3` and
`TERM=xterm-256color`. Logs and configuration remain under
`build/ux-refinements-work-20261130/`.

| Check | Recorded result and logs |
|---|---|
| New `test-interactions-tui <frontend> <debug-fixture>`, directly and with `TB_INTERACTIONS_TMUX=1` | PASS: keyboard-only launch/review/Console, focus modes, row-menu dismissal, responsive peek restoration, unread Watches, inert Memory drafts, literal input, cached details, stale menus and explicit access review. `verified-interactions.log`, `verified-interactions-tmux.log`. |
| Existing keymap, preferences, navigation and popup checks | PASS: legacy settings, custom bindings, Vim/text editing, Enter/Backspace, paste, spatial movement, menus and restoration. `preferences.log`, `navigation-updated.log`, `popups-updated.log`, `final-bindings-native.log`. |
| Existing rendering/workspace/fullscreen/profile checks | PASS: pane membership, docking/splits, terminal cleanup, Source fullscreen stepping/restoration and long custom toolbar keys. `related-render.log`, `reviewed-{tui,workspace}.log`, `verified-fullscreen-{demo,native}.log`, `final-profiles-native.log`. |
| Variables/context/Memory/MMIO and edit regressions | PASS: pure root extraction without reads/revision changes, code-visibility context reuse, explicit value/register Review/Apply/Verify, retained context, Memory input/grouping and exact MMIO consent readiness. `variables.log`, `corrected-context.log`, `corrected-{variables,register-edit}-tui.log`, `related-{memory,context,native}-tui.log`, `reviewed-{code-tui,mmio-tui,mmio-memory}.log`. |
| Native output/scroll/step/resize stress | PASS: ten seconds and 31 rounds each, directly and through isolated tmux. `TB_RENDER_STRESS_SECONDS=10`, additionally `TB_CONSOLE_TEST_TMUX=1` for tmux; `corrected-final-render-stress{,-tmux}.log`. |
| Focused clang-analyzer/bugprone checks | PASS for changed `app.c`, `keybinds.c`, `preferences.c`, `variables.c`, `context.c` and `memory.c` after corrections. `analysis-focused.log`, `analysis-corrected.log`, `analysis-final.log` retain the progression. |

Earlier failures remain in these logs. Analyzer findings required local bounds,
clear typed arguments and bounded text handling; no new suppressions were added.
Native edit tests exposed the context-invalidation and clipped-feedback defects
above. Other terminal assertions depended on removed duplicate headers, old tab
counts, old input geometry or a fixed Console footer gap; revised checks retain
the same editing, safety and geometry guarantees under the responsive layout.
The final fullscreen test locates Restore through keyboard traversal rather than
a fixed number of Tab presses.

The normal `make` build also passed and updated `build/the-bugger`; its log is
`normal-build.log` in the same evidence directory. Documentation checks found no
broken targets or anchors among 517 internal links, and `git diff --check` passed.

Automated PTY/tmux interaction is distinct from human visual acceptance. No new
physical ARM, Xtensa or RISC-V checks, universal terminal appearance guarantee,
hosted CI result or SE11 implementation is established here. Full unchanged-tree
fortified baseline, complete analysis, test-source compilation and maintainer
acceptance remain pending, including SE10's combined-tree verification boundary
above. The [post-Symbols follow-up](roadmap.md#native-workflow-follow-up-after-symbols-explorer)
documents native refresh, batches, RAM profiles, maps, lifecycle, threads/events
and module integration as future investigations; none of those policies or
capabilities is implemented by this update.


## Register edit cleanup readiness — 2026-12-01

The complete combined UX/SE10 run in `build/ux-se10-owner-20261201/` used
`5de622100fe9b18d2bbf64dc7c0e3e62e267b896` with no changed inputs. Of 210 test
commands, 209 passed and one failed: the Vim-mode register edit workflow through
tmux. All 127 production units passed full analysis, and fortified test-source
compilation passed. The failed command prevents full acceptance despite zero
stage exits from the failure-collecting test driver.

The failure occurred while opening another register edit after cancellation.
A bounded diagnostic reproduction recorded an outstanding probe object, its
cleanup request and one pending controller token, while the selected register
sample remained fresh. The model correctly refused the edit. The UI had checked
sample freshness without the same idle/cleanup condition, and the PTY test
assumed a fixed delay was sufficient. This is distinct from the earlier
selected-frame invalidation correction.

A pure model admission query now feeds both UI availability and edit preparation.
The unchanged safety conditions still reject pending cleanup, controller work,
invalid context and incomplete samples. The PTY waits, with a six-second deadline,
for the row menu's actual availability before invoking the existing keyboard or
Edit-button path. It does not retry a probe or write. The model regression checks
that readiness inspection changes no revision or request state and remains false
through cancellation cleanup.

Focused correction evidence is retained under `build/ux-register-fix-20261201/`.
The original failure and full passing analysis/test-compilation evidence remain
unchanged. Correction verification and the next complete baseline are recorded
separately; no hosted CI, physical validation, SE11 continuation or release
acceptance is established by this record.

The focused fortified model and native register-edit tests passed, as did the
normal and Vim PTY workflows. The failed Vim/tmux path passed three consecutive
runs after the correction (`verify-tmux-vim.log`, `tmux-race-1.log` and
`tmux-race-2.log`). The unchanged Review/Apply, cancellation, compact pagination,
explicit Verify, quarantine and terminal-cleanup assertions remain in place.
`make analyze SOURCES="src/model/registers.c src/tui/app.c"` passed without
project diagnostics (`analysis-focused.log`). The normal `make` build passed and
updated `build/the-bugger` (`normal-build.log`). Complete corrected-tree
validation and maintainer acceptance remain pending.


## UX and SE10 host closeout — 2026-12-01

The maintainer reported PASS for the corrected combined tree at
`507c18ce8439dd83e18f2ca3ae120b2610192e0d`. Review of
`build/ux-se10-fixed-owner-20261201/` confirms:

- All 210 test commands passed, including the previously failing Vim/tmux
  register-edit workflow.
- Complete clang-analyzer/bugprone analysis of all 127 production units passed
  without project diagnostics.
- Fortified compilation of all C test sources passed.
- The aggregate result is PASS, with no failed commands or changed inputs.
  The input hashes still matched the tested tree at review.

The run started from a clean tree with `TERM=xterm-256color`,
`CPPFLAGS=-D_FORTIFY_SOURCE=3` and a fresh build directory. Its `tests.log`,
`analysis.log`, `test-compilation.log`, command exit records, input manifest and
`summary.json` retain the full evidence. Earlier failures and blocked runs remain
historical records; this result closes their combined-tree host verification gap.

The maintainer's acceptance closes the current interaction implementation and
SE10 production-sizing delivery. It does not establish new human visual checks,
hosted CI, physical ARM/Xtensa/RISC-V validation, F07 consumer acceptance or
release readiness. Those boundaries remain unchanged. SE11 has not started.

## SE11 offline discovery UI — 2026-12-01

The SE11 implementation connects explicit artifact/companion management,
captured per-pane searches, exact-record details and retained offline Source to
the tiled workspace. The launcher can enter this workflow without starting GDB;
live and demo sessions keep native metadata separate from debugger values.
Native runtime bindings/actions, saved native intent and F07 acceptance remain
SE12–SE16 and consumer gates. Complete fortified host validation and maintainer
acceptance of SE11 are pending.

Focused checks used the SE11 working tree on Linux x86-64, GCC 16.2.1,
clang-tidy 23.1.5, GDB 18.1 and tmux 3.8. Normal compilation used the project's
strict C17 warnings and `-O2 -g`. Logs are retained under
`build/se11-work-20261201/`:

- `make test-symbol-catalog-plan test-symbol-inspect` passed in
  `final-focused-tests.log`. These cover native section-role/recipe bounds and
  complete/nonzero-offset/out-of-range retained reads.
- `make test-symbol-discovery-native test-symbol-browser test-symbol-browser-tui`
  passed in `final-focused-remainder.log`. Maintained DWARF 4/5/type-unit fixtures
  exercise full names, signatures and Source/inline metadata. Mutated detail
  lengths, truncation, relationship kinds and inline flags fail without advancing
  decoder offsets. The browser composes cancellation, malformed admission,
  independent queries/contexts, companions, evidence withdrawal, allocation
  pressure, worker loss/restart, exact reconstruction and confirmed cleanup.
- `test-symbol-browser-tui` passed both mouse and keyboard/Vim/custom-binding
  modes, including 80×20/two-column resizing, literal paths with spaces, field
  editing, Source focus restoration and live fake-MI traffic assertions.
  The keyboard/Vim Symbols workflow also passed through tmux in
  `symbol-tmux-tests.log`.
- `make test-interactions test-interactions-tmux test-popups test-popups-tmux`
  passed alongside the retained-read check in `shared-ui-regression.log`.
  These preserve existing native keyboard-only launch, inert transfers,
  authorization/editing boundaries, anchored menus and terminal restoration.
- Focused clang-analyzer/bugprone analysis of `symbol_browser`, `source_preview`,
  `catalog_plan`, `record_details`, `detail_results`, `operation`, `discovery` and
  `tui/app` passed without project diagnostics in `final-focused-analysis.log`.
  System-header and existing suppression counts are not project findings.
- The browser ownership/parser workflow passed AddressSanitizer,
  UndefinedBehaviorSanitizer and leak detection in `sanitizer-tests.log`.
  Its separate `build/se11-sanitize-20261201/` build used
  `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie`,
  `LDFLAGS='-fsanitize=address,undefined -no-pie'`,
  `ASAN_OPTIONS=detect_leaks=1:abort_on_error=1` and
  `UBSAN_OPTIONS=halt_on_error=1`. Native target fixtures remained uninstrumented.
  Subsequent production edits were confined to UI presentation/exit budgeting,
  artifact failure/cleanup diagnostics and token-equivalent formatting; their
  focused compilation/analysis is separate.

Source cases include empty and binary files, tabs/NUL escaping, long lines,
byte-limited snapshots, the line ceiling, failed mappings preserving valid old
previews, cancellation, resource exhaustion, helper restart and cleanup recovery.
The MD5 match/mismatch consumer cases use explicitly synthetic evidence with an
isolated helper request domain; maintained native line fixtures separately cover
MD5 metadata decoding. They do not qualify every producer or source build.

Corrections found during this work include reversed retained-read range
arguments that whole-file reads did not expose, staged-versus-retained identity
cleanup, resource-failure classification, expired-fact withdrawal and shared menu
selection repeatedly returning to the first informational row. Focused analyzer
findings were corrected through explicit bounds/unsigned operations and distinct
selection coordinates, without weakening protections or adding suppressions.
An added packet test initially failed strict compilation because a local name
shadowed another; the renamed test and remaining checks passed. Earlier logs
remain historical evidence.

The initial sanitizer attempt exceeded the new harness's 20-second query wait,
without a sanitizer diagnostic. The harness now permits the existing 120-second
heavy-operation plus 30-second queue envelope; production limits were unchanged.
The direct PTY harness initially failed to recognize the launcher's selection
marker. The tmux harness initially waited for inner synchronized-update markers
that tmux does not forward; it now waits for completed, quiet client output.
Both corrections retain the interaction and no-unsolicited-access assertions.

The final artifact diagnostic correction passed `diagnostic-tests.log` and
`browser-final-analysis.log`. Existing demo/input/signal-restoration and nested
workspace regressions passed in `tui-compatibility.log` and
`workspace-compatibility.log`; the demo Symbols assertion now expects the real
empty draft rather than the superseded placeholder. Final UI analysis passed in
`ui-final-analysis.log`; the final keyboard/Vim Source-row-menu workflow passed
in `ui-final-workflow.log`. Normal `make` updated `build/the-bugger` in
`final-build.log`. Documentation checks resolved 563 local links and anchors,
and `git diff --check` passed.

These are focused local results, not the complete fortified baseline, hosted CI,
human visual acceptance, physical ARM/Xtensa/RISC-V qualification or release
acceptance. The full host run, all-test fortified compilation and complete
analysis remain pending, together with the interactive review in the
[testing guide](testing.md#offline-symbols-and-source-ui-se11).


## SE11 host delivery closeout — 2026-12-01

The maintainer reported PASS for the complete SE11 host run. Inspection of
`build/se11-offline-owner-20261201/` confirms:

- All 215 test commands returned zero, including native discovery, browser
  ownership/recovery, mouse and keyboard/Vim/custom-binding workflows, the
  Symbols workflow through tmux, existing interaction/popup checks and nested
  workspace/terminal-restoration regressions.
- Complete clang-analyzer/bugprone analysis of all 132 production units passed
  without project diagnostics. Generated/suppressed system-header and existing
  NOLINT counts do not represent project findings.
- All 200 C test/support sources have strict `_FORTIFY_SOURCE=3` compilation
  evidence across the fresh baseline and subsequent all-test compilation stage.
- The three stage exit statuses are zero. No failed test commands or changed
  inputs were recorded. Rechecking all 573 recorded input hashes against the
  working tree before closeout found no changes.

The run began from the clean committed SE11 implementation with
`TERM=xterm-256color`, a fresh build directory and `CPPFLAGS=-D_FORTIFY_SOURCE=3`.
Its `tree-commit.txt`, empty `tree-status.txt`/`tree-diff.txt`, `inputs.json`,
`environment.json`, complete tests/analysis/test-compilation logs, per-command
exit records and `summary.json` identify the tested configuration and results.
The hosted-CI-equivalent command was the fresh fortified `make test-ci` baseline,
followed by complete `make analyze` and compilation of every C test source.
No additional application run or implementation correction was needed after
reviewing the passing evidence.

The native fixed-extent reflink profile was unavailable on this filesystem;
its streaming fallback passed. This does not establish reflink/coherence support
on other filesystems. Authored transport/target fixtures and pre-initialization
OpenOCD checks remain distinct from physical hardware validation.

This closes SE11 implementation and host delivery within the documented offline
profile. The earlier pending-baseline entry remains historical evidence. Human
visual review has not been reported, and no new hosted CI or physical
ARM/Xtensa/RISC-V result is claimed. Runtime preparation, live native actions,
native setup persistence, F07 consumer acceptance and release qualification
remain their separate gates. The release matrix still requires all three
physical target architectures.


## SE12 runtime preparation — 2026-12-01

The runtime-preparation foundation is implemented. Explicit selected-record
requests prepare exact ELF/DWARF locations and frontend-owned action facts;
runtime mapping and dispatch remain conditional on separately supplied qualified
evidence and consumer authorization. This does not qualify a backend or complete
the SE13–SE16 live consumers.

Focused verification used Linux x86-64, GCC 16.2.1, Clang/clang-tidy 23.1.5 and
GDB 18.1. Logs are retained locally under `build/se12-work-20261201/`:

- `make test-symbol-location test-symbol-code-locations` passed exact direct and
  indexed expressions, endian/width boundaries, malformed/trailing operations,
  unsupported storage, CU/address-table dependencies and strict 192-byte receipt
  validation. Failed decoding leaves the destination unchanged.
- `make test-symbol-query-scope` passed allocation-failure preservation, retained
  evidence withdrawal, exact object footprints, independent section relocation,
  conflicting/repeated instances, separate authorization and balanced ownership.
  Guards retain the proof owner and a nonreused receipt identity: withdrawal and
  identical republication cannot revive a previously prepared dispatch.
- `make test-symbol-preparation` passed actual admitted ELF/DWARF duplicate-record
  preparation, exact Source derivations, shared-slot Busy rejection, cancellation,
  helper restart and artifact closure/confirmed backing cleanup. The final
  combined focused run is in `retained-provenance.log`.
- `make test-controller` passed in `owners-controller.log`, including revocation
  of a queued dispatch guard before its first transmitted byte and ordinary
  request compatibility. No backend reply was observed for the rejected request.
- The freshly compiled native context harness passed against recursive,
  optimized and stripped fixtures in `context-build.log` and
  `context-native.log`. Metadata-only session stamps track current context
  without selecting or qualifying a runtime instance.

The ownership harness additionally passed AddressSanitizer, UndefinedBehaviorSanitizer
and leak detection in `ownership-sanitize.log`, using:

```sh
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1 \
make BUILD_DIR=build/se12-ownership-sanitize-20261201 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined' test-symbol-query-scope
```

Focused clang-analyzer/bugprone analysis passed all 15 affected production
translation units in `analysis-delivery.log`; `analysis-delivery.json` records
zero exit statuses and source/header hashes. Those hashes were rechecked without
changes before delivery. Normal `make` updated `build/the-bugger` successfully;
`git diff --check` passed. All 420 local links and anchors checked across the
seven subsystem documents resolved.

A Clang-built DWARF 5 fixture supplied real `DW_OP_addrx` data, independently
confirmed by `readelf --debug-dump=info`. The focused indexed-location run passed
in `clang-preparation-fixed.log`, including retained physical address-table-entry
evidence. The preceding `clang-preparation.log` records a Source assertion
failure: this fixture uses declaration-file zero, which the existing SE07 profile
explicitly treats as absent. The indexed-location variant expects that documented
Source limitation; the ordinary GCC fixture still requires successful Source
preparation. The accepted Source profile was not broadened by this check.

These are focused implementation results. The fresh fortified full host baseline,
complete project analysis and fortified test-source compilation remain pending.
No new hosted CI, human visual review, remote/backend qualification or physical
ARM/Xtensa/RISC-V validation is claimed. Native Watch reads/edits, Memory drafts,
managed live Source actions, guarded DSO/Console behavior and saved native intent
remain their separately planned gates. F07 and release acceptance remain open.


## SE12 host failures and corrections — 2026-12-02

The complete host run in `build/se12-runtime-owner-20261201/` failed one of
216 test commands: `test-symbol-browser` stopped at its initial empty-details
assertion. The other 215 commands passed; complete local LLVM 23 analysis and
fortified test-source compilation returned zero. The runner correctly reports
the command failure despite the continuing test recipe stage returning zero.
All 587 recorded input hashes matched the tested tree before corrections.

The new preparation scenario had run before an existing browser scenario that
requires a fresh details state. Prepared Source inspection leaves retained
historical details, so the later assertion no longer had its required initial
state. Preparation now runs after the existing scenarios. The assertion and
historical-details behavior are preserved.

The maintainer also supplied a hosted SE11 analysis failure from Ubuntu
LLVM 18.1.3. Its four `bugprone-sizeof-expression` diagnostics concern combined
pointer-array size accounting in `src/symbol/discovery.c`; this check did not
report them under local LLVM 23. The member stride now explicitly uses the two
pointer element types and is shared by the overflow guard and allocation-size
calculation. Element sizes, accounting, allocation layout and failure behavior
are unchanged. No diagnostic suppression was added.

Correction artifacts are retained in `build/se12-corrections-20261202/`.
`make test-symbol-preparation` passed in `preparation.log`, and focused local
LLVM 23 analysis of discovery passed in `analysis23-discovery.log`. A private
diagnostic build ran the unchanged browser assertions for admission, search,
details, Source, companions and preparation with only the lengthy self-
reconstruction invocation excluded; it passed in `browser-subset.log`. This
subset does not establish the complete browser target result.

Complete `make analyze` additionally passed all 139 current production units
with Ubuntu LLVM 18.1.3 in `analysis18.log` (`analysis18.exit`: zero), using
locally extracted tool libraries and matching Clang resource headers on the
Arch Linux host. This checks the CI analyzer version; it is not a new hosted
Ubuntu CI result. Focused analysis of the corrected discovery unit passed with
both LLVM 18.1.3 and LLVM 23.1.5. Normal `make` and `git diff --check` passed.

Rechecking the original source/test input manifest found changes only to discovery
size accounting and browser scenario order. The other passing test and compilation
evidence remains applicable. Full browser reconstruction after the correction,
hosted CI, human visual acceptance and physical release qualification remain
pending; the original failure record is retained.


## SE12 host delivery closeout — 2026-12-02

The maintainer completed the corrected fortified browser target. Inspection of
`build/se12-corrections-20261202/owner-browser.log` confirms recompilation of
both changed translation units with `_FORTIFY_SOURCE=3`, execution of the complete
browser target, and its final preparation/ownership cleanup PASS markers without
failure diagnostics. This run includes the self-reconstruction case omitted from
the earlier diagnostic subset.

Together with the other 215 passing commands from the original 216-command host
run, complete fortified test-source compilation, complete LLVM 23 analysis and
the corrected tree's complete LLVM 18.1.3 analysis of 139 production units, this
closes SE12 host verification. The original failed summary remains historical
evidence; it has not been rewritten as a passing run.

The original 587-input manifest differs only in the documented discovery sizing
correction, browser scenario order and subsequent validation documentation.
The two corrected source hashes still match those recorded before focused and
LLVM 18 verification. No application correction or broad test rerun was needed
after reviewing the completed browser log.

This completes delivery of the runtime-preparation foundation within its stated
profile. It does not qualify a live backend, complete native consumers, establish
new hosted CI or human visual results, or replace physical ARM/Xtensa/RISC-V
release validation. SE13–SE16 and F07 acceptance remain separate work.


## SE13 native Watch implementation — 2026-12-02

This batch adds exact native Watch intent, scalar metadata preparation and local
scalar conversion, plus an explicit byte read/edit consumer behind qualified
runtime/representation callbacks. It does not install a default live adapter.
The authored mapping/representation receipts used by tests are fixture evidence,
not proof of correspondence or safe access on a production backend.

The host was Linux x86-64 with GCC 16.2.1, GDB 18.1, Clang/clang-tidy 23.1.5,
Ubuntu clang-tidy 18.1.3 and tmux 3.8. Focused evidence is retained locally under
`build/se13-work-20261202/`; the sanitizer build is
`build/se13-sanitize-20261202/`. These ignored logs are not distribution assets.
Maintained tests and fixtures are committed with the consumer.

Recorded focused checks:

- `make test-symbol-scalar`: exact endian integer bounds, named/unnamed enums,
  complete binary-safe name presentation, noncanonical bool storage, NaN raw-bit
  preservation, IEEE midpoint/subnormal/overflow vectors and 4,096 generated
  bit patterns per precision, round-tripping the finite cases. Rounding-mode checks used upward,
  downward and nearest host modes; the codec uses no host floating conversion.
- `make test-native-watch`: exact retained definitions and inert transfer,
  explicit complete-byte reads, local formats with unchanged MI traffic,
  authorization/representation revocation, seven malformed/partial reply modes,
  resume during read, Review cancellation, out-of-range edits, guarded writes,
  acknowledgement without automatic read, explicit mismatching-byte verification,
  uncertain-write reconciliation and session reset without adapter restoration.
  The fixture also confirms native setup omissions while preserving an ordinary
  expression, and releases all owned frontend storage.
- `make test-symbol-location test-symbol-query-scope test-symbol-preparation`:
  strict scalar receipt framing/padding, independent prepared ownership and
  evidence accounting, duplicate definitions, helper restart/closure and real
  GCC DWARF signed, bool, enum, pointer, float/double and const-qualified metadata.
- `make test-setup-capture`, the ordinary `test-variables` fake-MI harness and
  `make test-m11-tui`: existing setup identities, expression authorization,
  expansion/paging, formats, text input, rejected calls, resize and terminal
  restoration passed independently of the native path.
- `make test-symbol-browser-tui test-symbol-browser-tmux`: the automated terminal
  harness passed mouse, keyboard/Vim/custom-binding and tmux scenarios, including
  exact native transfer, destination Content Focus, unread-row removal, narrow
  rendering, input editing and confirmed exit cleanup. The trace checks prohibit
  value-producing traffic during metadata interaction. This is automated terminal
  coverage, not human visual acceptance.

The new native Watch and scalar harnesses also passed ASan/UBSan with Clang:

```sh
make CC=clang BUILD_DIR=build/se13-sanitize-20261202 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS=-fsanitize=address,undefined test-native-watch test-symbol-scalar
```

Focused development failures were corrected before delivery: native destination
focus restoration, scoped menu hit testing, complete setup-fixture initialization
and the distinction between the mutation reservation's stale marker and actual
thread/frame invalidation. Analyzer diagnostics led to locally explicit size/shift
bounds, typed constant/decimal results and exact constructor cleanup. Failed logs
remain alongside subsequent corrected runs rather than being relabelled PASS.

The 15 affected production translation units passed the repository's analyzer
and bugprone checks with warnings treated as errors under both LLVM 18.1.3 and
LLVM 23.1.5. Subsequent session-reset and shared-model accounting corrections
received their own affected-unit reruns; source hashes identify each tested
snapshot. Final normal `make`, `git diff --check` and 464 local documentation
reference checks passed. The normal `build/the-bugger` binary includes the batch.

Full fresh fortified host verification, whole-project analysis, fortified
compilation of all test sources, hosted CI and maintainer acceptance remain
pending. No production live-adapter qualification, new hardware result, SE14
Memory draft, SE15 action/Console integration, SE16 persistence or F07 acceptance
is established by these checks. Existing physical ARM/Xtensa/RISC-V results do
not establish native scalar write behavior on those targets.


## SE13 host delivery closeout — 2026-12-02

The maintainer completed the fresh fortified host run for the native Watch
consumer batch. Inspection of `build/se13-watches-owner-20261202/` confirms
218 test commands passed with no failed commands, all three stages returned
zero, and no input changed during the run. The test log reaches the final
OpenOCD pre-initialization check; complete analysis processed all 143 production
units without unsuppressed diagnostics; fortified compilation covers every C
unit, integration and support test source.

All 596 recorded source, test, configuration and documentation hashes still
match the delivered tree. The full baseline supplements the focused LLVM 18/23,
scalar, ownership, terminal and sanitizer evidence recorded above. The original
development failures remain historical records.

SE13 host verification is complete. This does not qualify the default frontend
for live native Watch access, establish new hosted CI or human visual results,
or replace physical ARM/Xtensa/RISC-V release validation. Live backend proof
production, remaining consumers and F07 acceptance retain their separate gates.


## SE14 native Memory implementation — 2026-12-02

Implemented separate native/expression Memory drafts, exact Symbols/Watch
transfers, reviewed destination replacement and a guarded explicit native Go
consumer. The frontend charges shared Memory storage once; native facts and
runtime ownership remain within their existing accounts. No default live adapter
is qualified, and neither transfer nor navigation grants access permission.

Focused evidence is retained locally in `build/se14-work-20261202/`. The host and
tools match the preceding SE13 record. Maintained regression checks cover:

- `make test-native-memory test-native-watch`: independent pane drafts, failed
  replacement preserving prior intent, exhausted prepared capacity, transfer
  without configuration/evaluation/read, current complete ordinary-range consent,
  exact byte reads, queued revocation, target-unit capability loss, seven
  malformed/partial reply modes, declared-MMIO exclusion, mode transitions and running-target transfer. Session
  reset retains exact native intent without restoring an adapter or authority.
  Setup capture omits native Memory/Watch intent while preserving ordinary
  expressions. Owned model/fact/guard storage returns to zero.
- `make test-m10-model test-setup-capture`: ordinary Memory parsing, authorization,
  cache, partial/error/stale behavior, independent views and setup compatibility.
- `make test-m10-native`: real-GDB ordinary Memory behavior, target-endian
  presentation, paging/unmapped ranges, explicit refresh, input editing,
  independent drafts, resize and terminal cleanup.
- `make test-symbol-browser-tui test-symbol-browser-tmux`: exact Symbols and
  native Watch transfers, reviewed destination replacement/reveal, keyboard,
  mouse, Vim/custom bindings, narrow layouts and tmux. Outgoing traffic checks
  reject expression evaluation, target reads/writes and execution during these
  metadata interactions. This is automated terminal coverage, not human visual
  acceptance.

The native Memory and Watch harnesses passed ASan/UBSan with Clang:

```sh
make CC=clang BUILD_DIR=build/se14-sanitize-20261202 \
  CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS=-fsanitize=address,undefined test-native-memory test-native-watch
```

Development checks exposed an active-tab versus keyboard-focus ambiguity in the
terminal harness. Focused tab selection now requires the actual focus styling,
rather than treating an active tab underline as focus. Native preparation also
selects its explicit source pane before awaiting completion. Failed logs remain
alongside corrected runs. The existing ordinary Memory/Stack paths retain their
behavior; native relative paging and native byte mutation are explicitly
unsupported rather than routed through an unguarded legacy path.

All six affected production units passed the repository's analyzer and bugprone
checks with warnings treated as errors under Ubuntu LLVM 18.1.3 and LLVM 23.1.5.
The final analyzer run recorded unchanged source/header manifests throughout both
versions. Normal `make`, `git diff --check` and 474 local documentation reference
checks passed. The updated normal binary is `build/the-bugger`.

The authored runtime receipts establish test conditions only. They do not qualify
a production correspondence producer, ordinary memory on a device, RSP transport
behavior or physical bus transactions. Full fresh fortified host verification,
complete analysis/test-source compilation, hosted CI and maintainer acceptance
remain pending. Human visual review, live-profile qualification, SE15/SE16, F07
acceptance and the native/physical ARM/Xtensa/RISC-V release matrix remain separate.


## SE14 host delivery closeout — 2026-12-02

The maintainer reported PASS for `build/se14-memory-owner-20261202/`. Inspection
confirmed all 219 test commands passed, complete static analysis and fortified
test-source compilation returned zero, and no failed commands or changed inputs
were recorded. All 596 retained input hashes matched the delivered working tree.
The analysis log completed all 143 production translation units.

SE14 host verification is complete and maintainer continuation was authorized.
Default live-adapter qualification, human appearance review, hosted CI and the
physical release matrix remain separate. This does not establish F07 acceptance.


## D04 bounded MI rejection recovery — 2026-12-02

Implemented explicitly eligible Source catalog/disassembly rejection through the
shared controller and a separate non-tree grammar validator. Ordinary parser
limits and fail-closed asynchronous handling remain unchanged. Exact correlation
is reserved at admission, pinned during an eligible record and retained after
completion; no history entry is evicted to admit another request.

Focused logs are retained under `build/d04-work-20261202/`:

- `make test-mi test-mi-rejection test-controller`: existing grammar/corpus and
  allocation-failure checks, byte/value/depth boundaries, fragmented records,
  EOF, exact first-byte deadline, valid subsequent records and fatal unsafe input.
  Controller checks cover live and timed-out requests, pinned proof across
  retention expiry, full history, explicit admission failure and expiry reuse.
  Retention tests advance a wrapped monotonic clock rather than waiting a minute.
- `make build/test-code build/fake-mi` followed by
  `build/test-code "$PWD/build/fake-mi"`: previous mixed disassembly survives
  oversized rejection, no fallback/retry is sent, and existing Source, paging,
  cache, stale-context and hidden/running request assertions remain enforced.
- Parser corpus, allocation and rejection tests passed Clang ASan/UBSan using
  `BUILD_DIR=build/d04-sanitize-20261202`, `CC=clang`,
  `CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer'` and
  `LDFLAGS=-fsanitize=address,undefined`.

The three changed production units passed the repository analyzer/bugprone checks
with warnings treated as errors under Ubuntu LLVM 18.1.3 and LLVM 23.1.5. Source
hashes and stable input manifests are retained with the analyzer logs. Normal
`make`, `git diff --check` and 399 local documentation-reference checks passed.
Development failures remain in the same directory; corrected focused logs identify the final
checks. Full fresh fortified host verification, complete project analysis,
fortified test-source compilation and maintainer acceptance remain pending.

These authored MI and local parser tests establish no new GDB-version, remote or
hardware qualification. The full bounded grammar walk runs in one parser call;
recovery limits do not promise a particular UI latency. SE15 Source actions and
guarded DSO/Console integration have not started. F07 acceptance and release
validation remain independent gates.


### D04 host failure and correlation-lifetime correction — 2026-12-02

The maintainer's `build/d04-rejection-owner-20261202/` run completed 220 commands
with one failure: `test-break-native` could not obtain a new disassembly window.
The other 219 commands, complete static analysis and fortified test-source
compilation passed. No inputs changed during that run. The failed log reports
`Code request unavailable; retry while stopped`; the existing native browsing
assertion remains unchanged.

Successful replies incorrectly retained consumed correlation entries, filling
the fixed history during normal browsing. A complete valid normal or rejected
frame now consumes its proof immediately. Timeout/cancellation still retains
proof for unresolved replies, and active rejection remains pinned through expiry.
The capacity, retention interval and failure contracts are unchanged. An oversized
duplicate of a consumed reply receives no recovery permission.

Focused verification is retained under `build/d04-fix-work-20261202/`:

- `make test-controller` passed, including more than 128 consecutive successful
  eligible requests, fatal oversized replay after proof consumption, saturation
  by unresolved replies, retention expiry and active-proof pinning. Existing
  controller lifecycle, transport and interactive harness checks also passed.
- The unchanged failing `test-break-native` command passed against rebuilt
  production code and the same maintained fixture sources, including sustained
  code browsing, breakpoint CRUD, conditions, ignore counts, pending locations,
  hardware policy and run-to cleanup.
- The changed controller passed analyzer/bugprone checks with warnings as errors
  under Ubuntu LLVM 18.1.3 and LLVM 23.1.5. Earlier passing full analysis and
  test-source compilation apply to the preceding snapshot; fresh final host
  verification of this behavioral correction remains pending.

The original failure and prior passing results are preserved; they are not full
acceptance of the corrected tree. No SE15, hardware or release qualification is
established by this correction.


## D04 host delivery closeout — 2026-12-02

The maintainer reported PASS for `build/d04-rejection-fixed-owner-20261202/`.
Inspection confirmed all 220 commands, complete static analysis and fortified
test-source compilation passed, with no failed commands or changed inputs. All
597 retained input hashes matched the delivered tree; analysis completed all
143 production units. This closes host verification of the correlation-lifetime
correction while preserving the preceding failure record.

D04 is accepted for continuation into SE15. It establishes no additional backend,
remote or physical qualification and does not establish F07 acceptance.

## SE15 Source/actions and Console — 2026-12-02

The consumer implementation separates exact retained intent from owned backend
installations and centralizes provenance-aware Console authorization. Full host
baseline, maintainer acceptance, backend qualification and F07 acceptance remain
pending. No default native Source-row, breakpoint or code-read profile is enabled.

Focused host checks cover the new `test-native-break` controlled-peer harness,
controller, Code, MMIO, ordinary breakpoint, and native Watch/Memory consumers.
The native action scenarios passed managed sets, explicit compiled-line proposals,
per-member ignore updates, exact bounded Disassembly, malformed/out-of-range
instruction reply rejection with prior listing retention, queued withdrawal, resource
failure, pending-work fencing, cancellation during retirement, running refusal,
run-to cleanup and unknown/conflicting ownership. The ordinary regression
harnesses passed their existing assertions.

Automated PTY checks passed native Console review/cancellation/keyboard approval,
compact resizing and terminal cleanup; the same inline workflow passed through an
isolated real tmux session. The keyboard-only debugging scenario and saved custom
bindings/Vim-input scenarios passed. Final Symbols browser PTY checks also passed
mouse and custom/Vim keyboard paths after shared consumer accounting changes.
No manual visual or hardware result is
inferred from these terminal harnesses.

LLVM 18.1.3 and system LLVM 23 preflight examined the twelve changed production
units. Both reported two easily swapped parameter lists in the private CLI
submission and native ignore-count interfaces. Typed request structures replaced
those scalar lists; the corrected controller, breakpoint, UI and Code scopes
passed both analyzer versions without suppressions. Other examined units had no
reported user-code findings. The final Code, breakpoint and UI scopes passed both
versions again after bounded reply validation and shared consumer accounting
changes. Complete final project analysis remains separate.

Commands use the documented `test-native-break`, controller, Code/MMIO and native
consumer targets, plus the native Console, interactions and keybinding PTY
binaries. Full command/output logs, compiler output and analyzer traces are in
`build/se15-work-20261202/`. Its authored metadata and peer responses verify
contracts, not production loader behavior, real compiled-row acquisition,
remote RSP envelopes or physical access. Other GDB versions, multithreaded
loaders and the STM32, Xtensa and RISC-V matrix remain unverified by this work.
Native intent serialization and reassociation remain SE16.


### SE15 host failure and Console harness correction — 2026-12-03

The maintainer's `build/se15-owner-20261202/` run recorded 221 test commands:
213 passed and eight failed. Complete static analysis and fortified test-source
compilation passed. No recorded inputs changed during the run; the retained
commit is `b752f34`.

All eight terminal failures stopped at the first arbitrary Console command's
required authorization review. Five harnesses still expected immediate execution:
RAM/MMIO, image mapping, native setup import, fullscreen Source and Stack.
The setup, Stack and RAM scenarios also failed through tmux. These harnesses now
explicitly approve the displayed review through the existing terminal helper.
Their subsequent assertions remain unchanged, including authorization revocation,
image invalidation, imported breakpoint intent, stepping and Stack rendering.
Production behavior and the Console consent boundary are unchanged.

The corrected harnesses compile with `_FORTIFY_SOURCE=3`. Input comparison against
all 598 retained hashes initially identified only these five changed test files;
production sources, fixtures and shared test support match the original run.
All eight previously failing commands passed on focused rerun, including the
three tmux variants, against the original fortified production binary. Complete
output, command exit statuses and compilation logs are retained separately under
`build/se15-fix-work-20261203/`; the original failed baseline remains evidence of
the preceding snapshot. The unchanged production tree retains its passing full
analysis evidence. Final verification and maintainer acceptance of the corrected
tree remain pending. This work establishes no additional backend,
remote or physical qualification.


## SE15 host delivery closeout — 2026-12-03

The maintainer reported PASS for `build/se15-fixed-owner-20261203/` at
`501cd89`. Inspection confirmed all 221 command records passed, complete static
analysis covered all 143 production units, and fortified test-source compilation
passed. There were no failed commands or changed inputs; all 598 retained input
hashes matched the delivered tree. This resolves the preceding Console harness
failures without changing production consent behavior.

SE15 is accepted within its documented consumer profile. No default live
Source-row, breakpoint or Disassembly adapter is qualified. Production backend,
remote and physical-target qualification, human visual review, F07 acceptance
and release acceptance remain separate. Native-intent setup compatibility and
explicit reassociation remain SE16.


## SE16 native setup compatibility — 2026-12-03

The implementation adds separately versioned native setup definitions, bounded
capture, visible unreassociated intent and explicit matching/apply workflows.
Full host validation and maintainer acceptance remain pending; no additional
live-profile, backend, remote or physical qualification is established.

Focused schema and setup-capture checks passed legacy and native roundtrips,
full-width coordinates, strict malformed/unknown-schema rejection and bounded
entry capacity. The controlled-peer managed-action harness passed capture,
roundtrip, inert reload, exact reassociation, per-member ignore preservation and
separate guarded installation. Reload/matching emitted no variable-object,
expression-evaluation or target-memory requests. Its reference/accounting checks
completed without retained charges. Source-set checks rejected incomplete,
nearby and duplicate compiled locations without partially publishing associations
or sending installation commands. A complete match succeeded; changing the
producer's set before Install blocked mutation. The browser preparation scenario passed
explicit Source opening from current prepared facts with recorded correspondence.

The native profile PTY scenario passed retained native intent, visible
unreassociated review and refusal to match without a current selected Symbols
result, together with its existing ordinary setup/profile assertions. An initial
new assertion expected an artifact-opening prompt; the observed refusal correctly
required a current Symbols result because the pane's metadata state already
existed. Only that expected status was corrected. Existing Symbols PTY mouse
and custom/Vim keyboard scenarios passed.

The complete native Memory save/restart/reassociation/apply workflow also passed
Symbols PTY mouse, custom/Vim keyboard and tmux variants. No artifact was opened
by reload, and explicit matching/draft application issued no target operations.
The fake peer retained its exclusive trace-file invariant; separate process
lifetimes use separate trace-file creation. These are automated terminal results,
not manual visual or physical acceptance.

Initial LLVM 18.1.3 and LLVM 23 preflight identified a condition assignment and
interchangeable saved/model ID parameters; LLVM 23 additionally identified signed
promotion during digest encoding. The corrections separate lookup from the
condition, use a typed adoption request and make digest arithmetic explicitly
unsigned. Additional pointer bookkeeping uses an explicit pointer type for
combined size accounting. All ten changed production units were covered by both
analyzer versions, with corrected affected scopes passing without new
suppressions. Final capture/UI preflight retained unchanged source/header hashes
during each run. No production consent boundary is weakened.

On this Linux x86-64 host with GCC 16.2.1, a native entry occupies 12,800 bytes,
a setup snapshot 14,462,536 bytes, and native capture capacity/replacement-peak
accounting reserves 57,372,472 bytes plus the UI's pointer/review-revision fields.
These are owned-capacity measurements within the existing frontend ceiling,
not RSS guarantees or reservations of the entire ceiling. Schema/capture tests
passed at the native entry boundary and preserved old intent on saturation.
A native profile payload exceeding the existing 1 MiB file limit was rejected
without changing the saved file or published profile. Skipping restoration did
not merge hidden native entries into replacement setups. Unread Watch format
preferences, including unsupported scalar intent, restored without reads; stale
support made associations unavailable and cleanup returned charges to zero.

Commands, compiler output, initial diagnostics and focused logs are retained under
`build/se16-work-20261203/`. Authored metadata and controlled responses verify
contracts; they do not prove producer/loader qualification, remote access
properties or physical transactions. Three-board functional regression and F07
acceptance follow the foundation gates, before merge/release.


## SE16 host delivery closeout — 2026-12-03

The maintainer reported PASS for `build/se16-owner-20261203/` at
`bcf7bb7`. Inspection confirmed all 222 command records passed, complete static
analysis covered all 143 production units, and fortified test-source compilation
passed. All 599 retained input hashes match the delivered tree, with no changed
inputs, failed commands or local modifications in the recorded snapshot.

SE16 is accepted within its documented host scope. This does not establish F07
consumer acceptance, qualify a default live adapter, remove earlier foundation
profile limitations or provide physical-target evidence. Live-profile and F07
qualification, the STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional regression
matrix, and release acceptance remain outstanding before merge/release.

The temporary local research archive recorded on 2026-11-12 was removed after
SE16 acceptance. No build, production source, test or fixture depends on it.
Its earlier inventory and digest remain historical evidence; the archive is no
longer available at that path. Maintained fixtures and the documented research
summaries remain, including their reproducibility limitations. New qualification
must use fresh evidence rather than assume the removed archive can be reproduced.


## F07 local main-image integration — 2026-12-04

The production integration connects explicit Symbols Bind to helper-side process
metadata acquisition, complete retained/executable byte comparison and full
section-map publication. The supported runtime profile is the local Linux x86-64
main executable under frontend-configured all-stop GDB. Source preparation now
reconstructs complete exact compiled-location sets through the supervised decoder.
This record covers focused host verification; final fresh fortified validation,
hosted CI, manual visual review, F07 acceptance and the three-board matrix remain
pending. No external board was connected for these checks.

The recorded host uses Linux 7.3.6-arch1-2, GCC 16.2.1, GDB 18.1 and local
clang-tidy 23.1.5. Focused analysis also used Ubuntu LLVM 18.1.3, matching the CI
checker generation. Earlier development logs used Linux 7.3.4; the process/image
checks were repeated on the current kernel. Actual native ELF fixtures include
PIE and fixed-address executables. The linked assembly Source fixture supplies
exactly 256 and 257 physical rows independently of compiler optimization; it is
never executed.

Reproduce the focused coverage with:

```sh
make test-symbol-native-maps test-symbol-native-process test-symbol-native-image
make test-symbol-dwarf-provenance-native test-symbol-discovery-native
make test-symbol-native-binding test-symbol-native-source-tui
make test-symbol-browser-tui test-symbol-helper-native test-setup-restore
```

The recorded results under `build/f07-live-work-20261203/` include:

| Coverage | Result and retained log |
|---|---|
| Process identity, bounded maps/auxv, complete executable comparison, real code/BSS mappings, PIE/ET_EXEC and cleanup | PASS; `kernel-profile-tests.log`, including rejection of unsupported kernel releases |
| Source metadata and strict versioned request/result decoding | PASS; `source-locations-tests-steps.log` and `source-wire-tests.log`, including every truncation and unchanged outputs after malformed trailing rows |
| Supervised Source discovery and existing shared search/reconstruction behavior | PASS; `source-discovery-tests.log` |
| Actual native consumer and safety composition | PASS; `native-running-tests.log` and the kernel-gated repeat `native-final-profile-tests.log` |
| Actual GDB Source UI: Bind, Details/Source, nearby review decline/retry, verified installation, original-row toggle, resize and exit | PASS; `source-current-ui.log` |
| Existing Symbols mouse/custom-Vim keyboard workflows, helper fault isolation and setup restoration | PASS; `source-final-offline-ui.log`, `source-final-helper.log` and `source-restore-regression.log` |

The native consumer harness instruments every public MI/CLI request family.
Binding and inert transfers issue no target requests. Explicit Watch operations
read exact object bytes and preserve separate Review/Apply/Verify; Memory retains
independent range consent. Code reads are bounded and do not change PC. Source
preparation publishes all 256 supported rows, rejects 257 without a prefix and
preserves independent prior facts on cancellation or exhaustion. Source run-to
reaches a new stop and retires its complete temporary set. Saved Source intent
reloads inert and explicit complete-set reassociation issues zero MI. Independent
opens of identical content retain distinct contexts; closing one retires only
its owned installations. Console decline preserves ownership; approval retires
only owned installations and irreversibly disqualifies the process. While running,
unsafe retirement refuses transmission without interrupting; an explicit Pause
and refreshed review permit retirement. Cleanup returns owned allocation charges
to zero.

Composition exposed three production defects: native Watch correlation cookies
collided with Stack metadata; an open-ended restoration-job range classified native
breakpoint work as setup restoration; and toggling an approved nearby Source line
lost the original requested-row association. Separate cookie ranges, an exact
restoration-job interval and retained original-row association corrected the causes
without bypassing dispatch guards. Initial failing logs remain available. A new
Source test initially passed a byte budget to a bounded semantic-step API; the
producer now respects both limits. Source evidence uses shared program support
and per-row dependencies rather than increasing the existing claim ceiling.

Final review also identified kernels that temporarily removed executable write
denial. The helper now rejects pre-6.13, release-candidate and unrecognized kernel
releases, in addition to unsupported filesystems. A version string does not qualify
a downstream kernel that changes the required protection contract. Actual owned
PIE/ET_EXEC tests confirm ETXTBSY on an attempted write-only open, without truncation
or writes; production never probes an application's executable for writing.

All 18 affected production translation units passed the repository's analyzer and
bugprone checks with LLVM 18 and 23. Subsequent App-only and kernel-gate changes
passed both versions in their affected scopes. Each recorded run retained unchanged
input hashes during analysis. Later differences are limited to those separately
checked changes, comment-only header clarification, whitespace-only wrapping and test-target dependencies.
Logs are `preflight-f07-integrated-18/23.log`,
`preflight-f07-ui-final-18/23.log` and `preflight-kernel-profile-18/23.log`, with
corresponding input manifests. No new suppressions were introduced. Normal `make`
passed. Complete fortified tests, whole-project analysis and fortified test-source
compilation are still required for the delivered snapshot.

These are automated model, process, GDB and terminal assertions, not manual visual
acceptance. The Source setup UI's asynchronous matching is covered by its model
roundtrip and current UI/build checks; a complete interactive saved-Source workflow
still merits manual review. DSOs/repeated loads, companion runtime association,
remote/embedded binding profiles, other ABIs/backends and physical transactions
remain unsupported or separately unverified. Offline metadata support is independent
of those runtime limits. The STM32/ARM, ESP32/Xtensa and ESP32/RISC-V functional
matrix remains required before merge and the planned v0.3.0 release.


### F07 hosted Source-toggle regression correction — 2026-12-04

Hosted run 47316258963 at `ea4040f` passed static analysis and fortified test-source
compilation, but Tests stopped in `test-native-break`. The maintainer-provided
excerpt shows the old assertion rejecting a set lookup at requested line 7 after
explicit approval of compiled line 8. The production integration intentionally
retains both associations so toggling the original Source row retires the same
owned set; the newer actual-GDB model and terminal tests already exercise that
behavior. The older controlled-peer test had not been updated with that change.

The corrected test requires both lines to identify the same set after approval,
requires neither line to identify an installation before approval, and rejects
unrelated adjacent lines. Production code and authorization checks are unchanged.
The complete focused managed-breakpoint harness passed in a fresh fortified build:

```sh
TERM=xterm-256color make BUILD_DIR=build/f07-ci-fix-20261204/fortified \
  CPPFLAGS=-D_FORTIFY_SOURCE=3 test-native-break
```

The build/test output is retained in
`build/f07-ci-fix-20261204/native-break-fortified.log`; the supplied failure excerpt
and read-only hosted job metadata are retained alongside it. Passing production
analysis remains applicable to this test-only correction. A full fresh host run
and a new hosted Tests result remain pending; the failed hosted recipe did not
execute later tests. No physical target was connected.


## RISC-V RV32 regression — ESP32-C6 setup, 2026-12-06

The historical records already include accepted C6 core/setup validation and
maintainer-reported F03–F05 and v0.2.0 physical results. They do not establish
fresh subsystem acceptance. This run adds recorded current RV32 evidence rather
than relabeling earlier reports as newly executed checks.

The connected device is the recorded ESP32-C6FH4 rev0.0, USB/JTAG serial
`40:4C:CA:43:5D:FC`. The host uses Linux 7.3.6-arch1-2, Espressif GDB
17.1_20260402 and Espressif OpenOCD 0.12.0-esp32-20260703 with its matching
scripts. The existing `esp32c6.cfg` retains `ESP_RTOS hwthread`; no extra ROM
symbols are loaded and no `qCRC`/`compare-sections` request is used. The server
binds only localhost, GDB port 3337, with Tcl/telnet disabled and the exact probe
serial selected. Firmware was retained throughout these checks.

Initial hub-connected reads reproduced `LIBUSB_ERROR_PIPE` and later OVERFLOW,
including a failed reconnection at 1 MHz with 256-byte GDB read packets. Those
captures cannot establish image identity. An initial command also continued into
the core runner after a failed comparison; that result remains provisional and
is excluded from the final passing evidence. After direct USB reconnection,
OpenOCD ran at its normal 24 MHz without those errors. At reset ROM entry the
application mappings were not initialized; ordinary virtual Flash dumps did not
match. Deliberately allowing the existing application to boot, then halting it,
produced exact matches for all 81,044 `.flash.text` bytes and 35,560
`.flash.rodata` bytes. Both complete comparisons matched again after the tests.
This is an observed recovery, not proof of the hub failure's underlying cause.

The verified retained ELF is `build/v0.1.4-c6/the_bugger_m17.elf`, SHA-256
`a9a8f4fe66b51d79b061becef89fa818b0b6059ed7fa5510bcd8c8500538b508`.
Checks used the current application based on `36465b0`, with test-harness
corrections described below. Logs, exact physical helper sources, comparison
manifests, commands and tested input hashes are in
`build/c6-catchup-20261206/`.

| Check | Recorded outcome |
|---|---|
| Core backend, including reset/halt | PASS; `core-direct.log` / `.exit`: decoded RV32 PC/opcodes, PC/register agreement, explicit SRAM/Flash, locals/aggregate, caller selection, source/instruction stepping, Step Out, hardware break/watch, Continue/Pause and resume/leave-halted reconnect. Counter advanced 7→15 under resume and stayed unchanged under leave-halted. |
| Setup backend | PASS; `setup.log` / `.exit`: saved definitions, no restored read permissions, breakpoint restoration/failure/retry, running deferral and cancellation. |
| Setup UI, direct and isolated tmux | PASS; `setup-tui-current.log` and `setup-tmux.log`, with exit records: review, acknowledgment, save/reopen and narrow/wide controls. |
| Core UI, direct and isolated tmux | PASS; `core-tui-current.log` and `core-tmux.log`, with exit records: reviewed connection, explicit Console consent, hardware breakpoint, instruction step, RAM, reset cancellation, resize and terminal exit. |
| CPU-register edit | PASS; `register-edit.log` / `.exit`: discovered T1 `t0`, ID5, 32 bits; Cancel preserved zero, Apply/Verify observed one, restoration/Verify observed zero, PC unchanged at `0x40804184`. |
| Stack | PASS; `stack-memory-fixed.log`: explicit 32-byte sample, frame-zero anchor across caller selection, caller marker, declared-not-verified bounds, inert navigation/refollow and stale resampling. |
| Ordinary-RAM edit | PASS; same log: reviewed four-byte interior of `fixture_buffer` at `0x40809bb0`, Cancel, Apply `12345678`, separate Verify, explicit restoration to `00000000`, and all 64 buffer bytes matching the original afterward. Neighboring bytes stayed unchanged. |

The private Stack/RAM harness uses the matched fixture and its generated SRAM
linker interval `0x40800000..0x4086e610`; this is a reviewed setup precondition,
not automatic region detection, verified thread-stack ownership or MMIO consent.
The original tracked Stack physical runner remains STM32-specific and was not
misrepresented as a generic RV32 check. Its private adaptation initially checked
a caller marker before its asynchronous completion; the corrected harness waits
for the result. Writes use the existing application APIs, exact range consent,
Review/Apply and separate verification, with no automatic rollback.

The physical UI runners needed updates for changes since their earlier hardware
runs. The setup test assumed left-aligned compact reviews and an obsolete toolbar
row/offset. It now checks the complete button inside the actual dialog, and
visible ordered toolbar controls. A background Source explanation also contained
"Unresolved setup entries"; the test clicked that text instead of the open menu.
The shared terminal helper now examines title candidates with actual dialog
borders, and setup selection uses that bounded helper. The core UI test now
explicitly approves the existing first-Console-command review. Production rendering,
authorization and dispatch code were not changed. Fresh fortified compilation
of the three affected test/support sources passed. Earlier failing test captures
remain beside the passing runs.

A private instrumented Symbols check opened the matched RV32 ELF without a GDB
session. Explicit ELF searches found `fixture_counter` and `fixture_checkpoint`;
data preparation retained exact four-byte storage at `0x4080c51c`, with zero
MI/expression/target-read requests. Native breakpoint preparation returned
Unsupported for this artifact/profile, and local-native binding was unavailable.
The complete SDK DWARF query returned ResourceFailure with no new result window;
the diagnostic continuation below identifies the exhausted account. The artifact has
219 compilation units and 129,777 DIEs. No limit was raised and no partial catalog
was claimed. Logs: `symbols-offline-detailed.log` and `symbols-elf-final.log`.
These limitations are separate from the passing classic GDB physical workflows.

At the initial checkpoint, fresh F03 variable editing was pending: the October fixture lacks
`fixture_edit_scalar`. Its source is also older than the current checkout, so
recorded Source display is not checksum-verified against current source bytes.
A separate current ESP-IDF v6.1 RV32 fixture built successfully under
`build/c6-catchup-20261206/current-fixture/`; its ELF contains the plain integer
at `0x408096e8` and has SHA-256
`2eaa2f6cf91ef7858c18c48f556d7d42eb03419354b13476ee727493f6a31ef1`.
The binary/bootloader/partition identities are in `prepared-firmware.json`.
The subsequent application-only update and F03 checks are recorded below.
No security/eFuse changes, physical unplug acceptance, C6 MMIO sampling,
RTOS/LP-core qualification or complete F07/three-board release acceptance is claimed.

The focused authored ARM image-review terminal check and existing Symbols mouse
and custom/Vim terminal checks also passed after the shared helper correction
(`host-image-regression.log`, `host-browser-regressions.log`). Final complete
fortified host validation remains pending for these test changes. The direct
server log contains no transport errors. The last confirmed target state was
halted at PC `0x4200a796`, SP `0x4080f830`; test-owned debugger/server processes
were stopped. The prepared and existing partition tables are identical, permitting
an application-only update at `0x10000` while retaining the existing bootloader and
partition table. The following continuation records that update.


### Current-fixture continuation

The current fixture application was programmed at `0x10000` over the board's
native USB serial/JTAG interface using esptool 5.5.0 at 115200 baud. The existing
bootloader and partition table were not programmed. All 163,488 application bytes
were written and esptool reported a matching verification hash
(`flash-application.log`, exit zero). The application binary SHA-256 is
`a20d9a076fb9e5d80b58e6c3e804f4e4cac1d250b62420624e0a7e9561482fa8`.

After programming, OpenOCD twice failed examination with an abstract-command
busy timeout and aborted when GDB connected to the unexamined target. A serial
reset alone did not resolve it. Resetting the RISC-V debug module's `dmactive`
state through the existing OpenOCD DMI interface, then repeating examination,
recovered access. These failed captures remain in `openocd-current.log` and
`openocd-current-recovered.log`; recovery is in `openocd-current-dmreset.log`.
The recovery also reported a main-watchdog core reset. A subsequently started
normal server examined the core successfully, and its test log contains no
`Error:` diagnostics (`openocd-current-tests.log`). This does not establish a
universal recovery procedure or a cause for the earlier USB hub failures.

Both complete application Flash sections matched the new ELF before and after
the checks: 81,050 `.flash.text` bytes and 35,560 `.flash.rodata` bytes.
Comparison manifests are `identity-current-comparison.json` and
`identity-current-final-comparison.json`. As before, these are ordinary complete
byte reads and local comparisons, without `qCRC`. The final comparison explicitly
allowed the application to boot before halting it to initialize its Flash mappings.

| Current-image check | Recorded outcome |
|---|---|
| F03 scalar editing | PASS; `current-editing.log` / `.exit`: exact four-byte ordinary writable `fixture_edit_scalar` at `0x408096e8`, initial integer 17; Review/Cancel unchanged; expression and signed-overflow inputs refused; single Apply and separate Read verification for 42, then explicit restoration and verification of 17. PC stayed `0x4200a794`. |
| Stack and ordinary-RAM editing | PASS; same log: frame-zero anchor, explicit 32-byte Stack sample, caller marker, declared-not-verified bounds and stale resampling; four-byte buffer change/verification/restoration, with all 64 bytes restored and neighbors unchanged. |
| Core backend, including reset/halt | PASS; `core-current.log` / `.exit`: repeated the core procedure against the current ELF/source, including decoded compressed instructions, locals, stepping, hardware break/watch and reconnect policy. Resume advanced the counter 95→103; leave-halted retained it. |
| F05 CPU-register editing | PASS; `register-current.log` / `.exit`: T1 `t0`, 32 bits, Cancel, Apply/Verify zero→one, restoration/Verify one→zero; PC unchanged at reset entry `0x40000000`. |

The scalar and RAM profiles are exact reviewed fixture preconditions, not inferred
RAM authority or MMIO access. Every modified scalar, register and buffer value was
explicitly verified restored. These runs close the fresh C6 F03 fixture gap; they
do not qualify the unsupported native runtime-binding profile or establish
complete three-board F07 acceptance.


A private link-time instrumented repetition of the retained SDK DWARF query
identified a failed temporary-construction reservation during semantic proof
(`resource-probe.log`, `resource-trace.log`). The account had 131,144,669 bytes
charged against its 134,217,728-byte ceiling; the next proof requested 7,307,384
bytes. The captured call stack resolves to `proof` in `dwarf_semantics.c`.
This diagnoses the observed resource rejection without attributing it to CU
count, relaxing a limit or treating an incomplete inventory as complete.
The diagnostic wrapper did not alter allocation decisions. SDK-wide DWARF
capacity remains a limitation requiring separate sizing/optimization work.

Final fresh debugger state was halted at PC `0x40804184`, SP `0x4080fed0`;
a separate explicit read confirmed `fixture_edit_scalar` still held 17
(`final-state.log`). The test-owned server was terminated and reaped.


## Xtensa regression — ESP32-S3 setup, 2026-12-06

This run exercises the shared debugging and inspection contracts on physical
Xtensa LX7 hardware. The test setup is the previously recorded dual-core
ESP32-S3 QFN56 rev0.2, native USB/JTAG serial `84:FC:E6:64:27:EC`.
Results qualify this architecture/backend/firmware configuration; they do not
establish every Xtensa implementation or device-specific peripheral behavior.
Historical core/setup results and maintainer-reported editing results remain
historical evidence, separate from the fresh checks below.

The host uses Linux 7.3.6-arch1-2, Xtensa GDB 17.1_20260402 and Espressif
OpenOCD 0.12.0-esp32-20260703 with its matching scripts. The existing
`esp32s3.cfg` retains hardware-thread awareness. GDB exposes both CPU cores;
these contexts are not identified as FreeRTOS tasks. The test-owned server
binds localhost port 3337 with Tcl/telnet disabled and the exact probe selected.
The frontend is based on `36465b0`, with the terminal-harness corrections recorded
in the preceding RV32 section. No production code was changed for this run.

The current shared fixture built with ESP-IDF v6.1. The programmed partition
table was first read over USB and matched the new build exactly. Esptool 5.5.0
then programmed only the 170,160-byte application at `0x10000` and verified its
hash; the bootloader and partition table were not rewritten. ELF SHA-256:
`294aac63d2b9c70f7d551fd69c8541454231db675abc7ba7fd63695d64767868`;
application binary SHA-256:
`4808dd92e8d3127f5aef3b0a62257fbb55629ad5e345d0ab88664bd7761f50b2`.
Build, readback, programming and identity manifests are retained under
`build/xtensa-validation-20261206/`.

An initial stop at ROM entry (`0x40000400`, zero SP) preceded initialized Flash
mappings, so its virtual dumps did not match and no regression test proceeded
on that evidence. After deliberate boot and halt, all 69,230 `.flash.text` bytes
and 38,376 `.flash.rodata` bytes matched the ELF. Both complete sections matched
again after the tests (`identity-booted.json`, `identity-final.json`). These use
ordinary byte dumps and local comparisons, without `qCRC`/`compare-sections`.
The server log contains no `Error:` diagnostics.

| Shared functionality on Xtensa | Recorded outcome |
|---|---|
| Core backend | PASS; `core.log` / `.exit`: source/disassembly, PC/register agreement, SRAM/Flash, explicit locals/aggregate reads, caller selection, source/instruction stepping, Step Out, hardware breakpoint/watchpoint, Continue/Pause, reset and both disconnect policies. Resume advanced the counter 10→18; leave-halted retained it. |
| Setup restoration | PASS; `setup.log` / `.exit`: retained definitions, split/tab/Source identity, unresolved entries, no restored read authority, disabled-first restoration, hardware policy, retry/removal, running deferral and cancellation. |
| Core UI, direct and isolated tmux | PASS; `core-tui.log`, `core-tmux.log` and exit records: connection review, Console consent, hardware breakpoint, instruction stepping, Memory, reset cancellation, resize and terminal cleanup. |
| Setup UI, direct and isolated tmux | PASS; `setup-tui.log`, `setup-tmux.log` and exit records: review, acknowledgment, save/reopen and narrow/wide controls. |
| Scalar editing | PASS; `editing.log` / `.exit`: four-byte integer `fixture_edit_scalar` at `0x3fc906ec`, Review/Cancel, expression/overflow rejection, single Apply and separate Read verification 17→42→17; PC unchanged at `0x42009260`. |
| Stack inspection | PASS; same log: explicit 32-byte sample, frame-zero anchor across caller selection, caller marker, declared-not-verified bounds, inert navigation/refollow and stale resampling. |
| Ordinary-RAM editing | PASS; same log: four-byte interior of the 64-byte buffer at `0x3fc90720`, Cancel, Apply/Verify `12345678`, explicit restoration/Verify `00000000`, all 64 bytes restored and neighboring bytes unchanged. |
| CPU-register editing | PASS; `register.log` / `.exit`: discovered T1 `a4`, ID216, 32 bits; Cancel, Apply/Verify zero→one, restoration/Verify one→zero; PC unchanged at `0x40000400`. |
| Offline ELF discovery/preparation | PASS; `symbols-elf.log` / `.exit`: exact counter and checkpoint searches, data and code prepared facts, zero MI/expression/target-read requests. The local Linux native runtime-binding profile remains unavailable on this setup. |

The private inspection harness invokes existing production APIs with exact
fixture-object profiles and the generated SRAM interval `0x3fc88000..0x3fcdb700`.
The interval is a reviewed fixture precondition, not verified thread-stack bounds
or automatic RAM authorization. Commands, environment, harness sources, identities
and full logs are retained with the evidence. Writes retain explicit review,
application and independent verification; no automatic rollback is used.

Final fresh GDB inspection confirmed both cores halted at `0x40378e3a`,
selected T1 SP `0x3fc96e20`, scalar value 17 and the edited buffer slice restored
to zero (`final-state.log`). The owned server was terminated and reaped.
No MMIO, RTOS task-awareness, LP-core or physical probe-removal qualification is
claimed. These passing shared workflows do not establish complete F07 acceptance,
an embedded native live-action profile or the outstanding ARM release matrix.
The final fortified host baseline for the terminal-harness changes remains pending.


The complete SDK DWARF discovery query returned `ResourceFailure`, separately
from the successful ELF queries (`symbols-dwarf.log`). Its private diagnostic
wrapper recorded a refused 7,307,384-byte semantic-proof reservation with
129,091,791 bytes already charged to the 134,217,728-byte temporary-construction
account (`resource-trace.log`). Thus the configured SDK-wide discovery capacity
limitation also occurs with this Xtensa artifact; no limit was raised. The probe
reported zero MI, expression or target-read requests and completed cleanup.
Its successful diagnostic exit records an observed resource rejection, not a
successful DWARF search or production-sizing acceptance.


## ARM Cortex-M regression — STM32 setup, 2026-12-06

The same shared debugging and inspection contracts were exercised on ARM
Cortex-M4 using the NUCLEO-F446RE setup, onboard ST-LINK/V2.1 serial
`066CFF495154787867161137`. Tools were ARM GCC 16.2.0, ARM GDB 18.1 and system
OpenOCD 0.12.0-01004-g9ea7f3d64-dirty with matching scripts and the existing
direct DAP/SWD configuration. Results qualify this tested architecture/backend
configuration, not all Cortex-M implementations or STM32 peripherals.

The current non-LED shared fixture built successfully and OpenOCD programmed,
verified and reset it. ELF SHA-256:
`63671158846406cff6f370e5898d2b3199d622e68e67994b537435b53b06ec47`.
Complete readbacks of both file-backed LOAD segments matched the ELF before and
after testing: 744 bytes at `0x08000000` and 112 initialized-data bytes at Flash
load address `0x080002e8`. The fixture does not enable its optional PA5 LED path.
Logs, exact commands, harness sources and identities are retained in
`build/arm-validation-20261206/`; the frontend/test tree is the same as in the
preceding RV32 and Xtensa runs.

The first server command used the newer Espressif port-option spelling, which
the system OpenOCD rejected before initialization. Its failed connection capture
is retained; the corrected server uses `gdb_port 3337`, binds localhost, disables
Tcl/telnet and selects the exact ST-LINK serial. No test proceeded before the
subsequent complete image comparison passed. The test server log contains no
`Error:` diagnostics.

| Shared functionality on ARM Cortex-M | Recorded outcome |
|---|---|
| Core backend | PASS; `core.log` / `.exit`: source/disassembly, PC/register agreement, SRAM/Flash, explicit locals/aggregate reads, caller selection, source/instruction stepping, Step Out, hardware breakpoint/watchpoint, Continue/Pause, reset and both disconnect policies. Resume advanced the counter 691→699; leave-halted retained it. |
| Setup backend | PASS; `setup-current.log` / `.exit`, including the ARM stepping/watchpoint/reconnect extension. The initial `setup.log` failed because the invocation omitted the documented `TB_SETUP_BOARD_STEP_LOCATION`; the corrected command supplies `fixture_cycle` and uses `&fixture_counter` for the changing RAM comparison. No assertion was weakened. |
| Core UI, direct and isolated tmux | PASS; `core-tui.log`, `core-tmux.log` and exit records: reviewed connection, Console consent, hardware breakpoint, instruction step, Memory, reset cancellation, resize and terminal cleanup. |
| Setup UI, direct and isolated tmux | PASS; `setup-tui.log`, `setup-tmux.log` and exit records: review, acknowledgment, save/reopen and compact/wide controls. |
| Scalar editing | PASS; `editing.log` / `.exit`: four-byte integer at `0x2000002c`, Review/Cancel, invalid-expression/overflow rejection, single Apply and separate verification 17→42→17; PC unchanged at `0x08000234`. |
| Stack inspection | PASS; same log: explicit 32-byte sample, frame-zero anchor across caller selection, caller marker, declared-not-verified bounds, inert navigation/refollow and stale resampling. |
| Ordinary-RAM editing | PASS; same log: four-byte slice at `0x20000060`, Cancel, Apply/Verify `12345678`, explicit restoration/Verify `00000000`, complete 64-byte buffer restored and neighbors unchanged. |
| CPU-register editing | PASS; `register.log` / `.exit`: discovered T1 `r4`, ID4, 32 bits; Cancel, Apply/Verify zero→one, restoration/Verify one→zero; PC unchanged at `0x080001c0`. |
| Offline discovery/preparation | PASS; `symbols-elf.log`, `symbols-dwarf.log` and exit records: ELF counter/checkpoint searches and data/code prepared facts; DWARF discovery completed successfully on this small shared fixture. Zero MI/expression/target-read requests; no embedded native runtime binding was granted. |

The private inspection harness uses the exact fixture object locations and
linker SRAM interval `0x20000000..0x20020000`. This is reviewed fixture evidence,
not verified thread-stack ownership or general RAM/MMIO authority. All tested
writes were independently verified and restored. Final explicit reads confirmed
scalar 17 and the buffer slice zero. Following deliberate boot/halt, OpenOCD
reported PC `0x0800022a`, MSP `0x2001fff0`; GDB's cached registers after the monitor
resume were not used as fresh execution evidence. The owned server was stopped
and reaped. No new peripheral-width, physical unplug or fault-decoder acceptance
is claimed by these shared regression checks.

This completes the recorded shared physical regression pass on ARM Cortex-M,
Xtensa and RV32 for this batch. It does not remove the large ESP-IDF DWARF
construction-budget limitation, qualify embedded native live actions or establish
complete F07/release acceptance. The final fortified host baseline and full
analysis for the terminal-harness corrections remain pending.


## Embedded DWARF discovery correction — 2026-12-06

The preceding architecture regressions exposed real discovery failures in the
retained Xtensa and RV32 ESP-IDF artifacts. Their earlier `ResourceFailure`
results were not accepted as successful searches. The failure was excessive
retained capacity: each scope kept a maximum-sized relationship/context workspace,
even when its completed proof contained only a few records.

Semantic construction now reuses one bounded graph/context workspace. Before a
scope borrows a completed proof, its exact graph nodes and context anchors are
copied into separately owned, compact storage. Copying remains bounded by 256
steps and 64 KiB per service call. Scratch, retained proofs and concurrent copies
are charged together; allocation failure or cancellation exposes no completed
prefix and releases ownership through the existing bounded cleanup. Physical
identities, relationships and validation requirements are unchanged.

Removing that exhaustion exposed a second bottleneck: the worker sent a progress
frame after nearly every metadata transition. Large inventories then reached the
unchanged operation deadline. Intermediate advancement reports are now coalesced
to the configured service cadence, capped at 5 ms. Start evidence still flushes
before work begins; only advancing counters generate progress, and the parent
continues enforcing queue, absolute-operation, stalled-progress and cancellation
deadlines. Short custom watchdogs also cap the worker service slice at half the
watchdog interval (minimum one nanosecond), keeping reporting within that bound.
The default worker slice remains 5 ms. No resource ceiling or operation deadline
was increased.

The same retained, physically matched artifacts were searched offline through the
production helper/browser pipeline with the default policies. Each exact DWARF
query found `fixture_counter`, published a non-historical window with one match,
and completed cleanup. All reported zero MI, expression and target-byte requests.
These checks did not connect to a board or require one.

| Architecture / retained test artifact | Recorded successful discovery | Instrumented construction peak |
|---|---|---|
| Xtensa / current ESP32-S3 shared SDK fixture | 6,489 catalog records; exact query completed in 49.60 s, then 33.99 s during measurement | 102,294,279 bytes, below the unchanged 134,217,728-byte ceiling |
| RV32 / current ESP32-C6 shared SDK fixture | 6,612 catalog records; exact query completed in 50.89 s, then 35.19 s during measurement | 104,356,903 bytes, below the same ceiling |
| ARM Cortex-M / current STM32 shared fixture | Exact DWARF query completed in 0.064 s | No separate peak measurement in this pass |

These are observations on the recorded host, not latency guarantees, RSS limits
or proof of adequate capacity for every SDK. Measurement instrumented the catalog
without changing allocation decisions. Cache state and host load were not held
constant between runs. The later short-watchdog safeguard leaves the default
handshake slice unchanged; its added configurations were verified separately by
the helper tests. Artifact SHA-256 identities are in the preceding physical
sections; full logs, measured states and private diagnostic sources are retained
under `build/dwarf-capacity-fix-20261206/`.

Focused verification passed:

- Semantic and native semantic tests, including cross-unit relationships,
  physical distinctions, exact resource boundaries, allocation-failure injection,
  cancellation at each transition and complete cleanup.
- A maintained capacity regression adds 512 unrelated DIEs. It fails the previous
  implementation's one-MiB peak assertion and passes with the correction at
  936,416 owned bytes. Existing exact-boundary and cancellation checks also run
  against the enlarged inventory.
- ASan/UBSan with leak detection and fortified compilation for the semantic
  ownership/copying paths.
- DWARF catalog tests and native DWARF 4/5/type-unit catalogs.
- Helper state/protocol/deadline/fault tests, including serialized service-slice
  bounds for default and short watchdogs, real-GDB helper-failure isolation
  and operation-dispatch tests.
- Browser/model and mouse/custom/Vim terminal tests; native multi-consumer
  publication, replacement/cancellation, resource exhaustion, helper death,
  confirmed reap and exact reconstruction tests.
- Focused clang-analyzer/bugprone analysis of all three changed production units with
  LLVM 18.1.3, matching hosted CI, and local LLVM 23.1.5.

The earlier failed resource and deadline captures remain historical evidence;
the successful reruns close those observed SDK discovery failures. The physical
shared-workflow results remain applicable: the correction changes offline metadata
ownership and progress reporting, not target access, execution or editing policy.
It grants no embedded native runtime-binding capability or new MMIO authority.
Final fortified full-host tests, complete analysis and test-source compilation
remain pending for the combined corrected tree, followed by maintainer acceptance.

### ELF inspection cancellation regression — 2026-12-07

The fortified host run at `6528f5a`, retained under
`build/embedded-discovery-owner-20261206/`, completed 228 test commands: 227
passed and `test-symbol-inspect` failed. Complete static analysis and fortified
test-source compilation passed; recorded input hashes did not change during the
run. This was an overall failure despite the three make-stage exit codes being
zero: the individual inspection command exited with status 1.

The failed assertion waited for an intermediate progress count of at least 40
before cancelling validation of a tiny ELF file. Coalesced progress reporting can
legitimately finish that validation before publishing the requested intermediate
count. That scheduling assumption did not establish a decoding or cancellation
failure.

The inspection regression now interrupts the production validation operation at
every successive 64-byte processing boundary through completion. Each unfinished
operation must expose no payload or descriptor; retirement must release both
control and decoder accounting while preserving the independently retained backing
descriptor. The test separately cancels an admitted helper request before pumping
it, requiring a cancelled result, complete retirement and no published prefix.
Both paths run for ELF32/64 and both byte orders. Existing malformed/unsupported
scope, restart, resource failure and retained-byte checks remain in place.

Focused fortified compilation and the corrected inspection test passed; repeated
runs and build logs are retained under
`build/inspect-cancellation-fix-20261207/`. Only the test and this evidence record
changed after the original run; production code and its passing analysis evidence
remain unchanged.

The fresh fortified host run at `5418d6a` subsequently passed all 228 test
commands, complete static analysis and fortified compilation of all test sources.
The recorded command was:

```sh
python3 build/private-validation/run.py --run build/embedded-discovery-owner-20261207
```

The run retains separate stage logs, command exit records and input hashes under
that directory. All three stage exits were zero, no individual command failed,
and input hashes remained unchanged during the run and subsequent review. The
maintainer reported PASS; inspection of the retained records confirmed it. This
closes the host regression failure above without replacing its original evidence.
No connected board was required for these offline checks. Hosted CI and release
acceptance remain separate from this local result.

## v0.3.0 release preparation — 2026-12-07

This minor release prepares the Native Symbol Engine, its offline workspace and
qualified native consumers, together with the responsive layout and keyboard
interaction corrections accumulated since v0.2.0. The version header identifies
0.3.0; the changelog describes the cumulative release. Preparation does not imply
publication or final release acceptance.

### Revisions and carried verification

| Scope | Relevant revision / evidence |
|---|---|
| Native main-image consumer integration | `ea4040f`; the F07 integration record above covers exact binding, native byte consumers, Source sets and guarded Console transitions |
| Hosted Source-toggle regression correction | `36465b0`; the earlier failure and corrected original-row association remain recorded above; subsequent hosted success was maintainer-reported |
| Shared physical regression harness corrections | `765c835`; fresh ARM/Cortex-M, Xtensa and RV32 records above retain firmware identities, versions, commands, failures, recovery and cleanup |
| Large SDK metadata construction and progress reporting | `6528f5a`; measured successful retained SDK searches and focused ownership/failure verification above |
| Deterministic ELF inspection cancellation regression | `5418d6a`; complete fresh fortified host run passed 228 commands, full analysis and test-source compilation |
| Host evidence closeout | `8ea5012`; confirms unchanged inputs and preserves the preceding failed baseline |

The full baseline predates only subsequent evidence/release documentation and the
0.3.0 version identifier. It is not represented as a full rerun of release
metadata. Package-specific build, CLI and terminal checks are recorded separately.

### Requirements and release boundaries

The fresh host baseline covers the existing native launch/attach, MI/parser,
execution, code/data breakpoint, register, memory, variable, frame/thread,
profile/setup, logging, remote-server, OpenOCD ownership and terminal suites.
The physical records exercise the same applicable core, editing, persistence,
reset/reconnect, direct-terminal and tmux workflows on all three architectures.
Offline SDK discovery was repeated after its resource failure was corrected.
These supply regression evidence for FR-01–31 within their documented capability
profiles; they do not upgrade unsupported operations or replace human review.

NFR-01/04/06/07/08/12 are supported by the fresh strict fortified build,
protocol/failure/access-policy tests, recorded architecture results and retained
reproduction inputs. NFR-02 remains a measured operating envelope, not a universal
latency guarantee: SDK search timings and owned allocation peaks are recorded
above. NFR-03 has lifecycle/fault-injection and focused sanitizer evidence;
NFR-09 retains the documented ownership and subsystem boundaries. Automated
terminal coverage supports NFR-05/10/11, while final human visual, accessibility
and interaction acceptance remains outstanding. No unperformed visual check is
reported as manual PASS.

Supported native runtime binding is limited to the documented local Linux x86-64
main executable, frontend-configured all-stop GDB and qualified kernel/storage
contract. Offline ELF/DWARF support is independent of live binding. DSO/repeated
load targeting, remote/embedded native binding, companion runtime association,
TLS runtime actions, general expression evaluation, compressed/split DWARF and
other deferred format/runtime profiles remain unsupported. Existing embedded GDB
workflows remain available. Hardware results do not establish physical bus width,
transaction counts, automatic MMIO permission, RTOS awareness or universal target
support. See the individual architecture records for exact exclusions.

### Distribution and acceptance

The distribution consists of three separately uploaded files:

- `the-bugger-v0.3.0-linux-x86_64.tar.gz`
- `the-bugger-v0.3.0-source.tar.gz`
- `SHA256SUMS`

Build and archive checks, host/library details and final checksums are retained
under `build/v030-release-evidence/`; distribution output is
`build/dist/v0.3.0/`. Packaging verification and its outcomes are recorded below.
The source archive and binary metadata identify corresponding sources; prepared
local files are not published assets. GitHub's automatic source ZIP/tar snapshots
are additional downloads and do not contain the packaged host executable.

Current hosted CI for the complete release branch, final human visual review,
maintainer merge/release acceptance and publication remain separate gates. No
remote branch, tag, release or published asset is changed by local preparation.

### Release artifact verification

`make release` passed with a separate optimized C17 build using PIE, strong stack
protection, `_FORTIFY_SOURCE=3`, full RELRO and immediate binding. The recorded
host is Linux 7.3.6-arch1-2 x86-64, glibc 2.44 and GCC 16.2.1. The executable's
highest required GLIBC symbol version is 2.38; direct runtime dependencies are
`libncursesw.so.6`, `libelf.so.1`, `libjson-c.so.5` and `libc.so.6`. This is a build
host and ABI record, not a compatibility claim for every Linux distribution.

Archive inspection passed checksums, exact corresponding source contents,
matching GPLv3/third-party notices, all 21 tutorial pages and their local links,
binary/source version agreement and the corresponding source hash embedded in
`BUILD-INFO.txt`. Private instructions, local evidence and generated build files
are excluded. ELF inspection confirmed x86-64 PIE, non-executable stack and
RELRO/now. Invalid executable paths, mismatched executable versions and invalid
archive epochs were rejected.

The source archive was extracted outside the repository and built with `make
-j1`, exit 0; its executable reports `the-bugger 0.3.0`. Existing CLI, terminal,
workspace and isolated real-tmux tests passed against the extracted packaged
executable. These include launcher and keyboard flows, responsive layouts,
mouse/drag/split controls, color/monochrome fallback, resize and signal/exit
terminal restoration. They are automated PTY assertions, not human visual review.
An initial terminal invocation used an old harness compiled for version 0.2.0;
recompilation for 0.3.0 passed. Initial external tmux invocations lacked the
harness's `build/` capture-output directory and failed when saving the capture;
creating that directory allowed the unchanged test to pass. The failed logs
remain retained alongside the corrected runs.

Final archive regeneration includes this evidence record. Source content and
archive integrity are rechecked afterward; the clean source build and packaged
terminal results apply to unchanged code, with only release documentation added.
The normal development executable is also rebuilt for 0.3.0. Full checksums,
archive inventories, command arguments, environment and results are retained in
`build/v030-release-evidence/`. Final hosted CI and maintainer visual/release
acceptance remain outstanding; no publication is claimed.


## Concurrent BUILD registration correction — 2026-12-07

The maintainer supplied a failed Tests excerpt from the develop-to-main release
PR after the earlier feature PR passed. `test-symbol-results-native` stopped at
its 32-consumer outcome assertion. The local `develop` merge `01fde39` has the
same tree as release preparation `bf95bad`; a source difference between those
revisions does not explain the differing results. The supplied excerpt does not
establish the complete hosted run's revision, environment or later test results.

Repeated focused execution reproduced the failure locally. Added phase/pane
correlation identified revised-scope pane 28 returning Stale instead of Success
while the helper remained Ready. Private worker tracing then captured BUILD
handle 81 registering before handle 80. The decoder correctly rejects reused or
older handles; the parent had incorrectly allowed scheduling and transport timing
to reorder two new registrations. This is a production dispatch defect, not a
reason to accept stale results in the test.

The parent now fences only the registration of successive root BUILD requests.
A later BUILD waits for earlier builds' first advancing report, completed outcome,
or confirmed retirement without dispatch. The first advancing BUILD step follows
header validation and handle registration before filesystem access. Start-only
reports do not release the fence. Remaining decoding can interleave, independent
interactive operations remain runnable, and failure/cancellation cannot strand
later registrations. Queue capacity, deadlines, process generation checks,
nonreuse rules and publication validation remain unchanged. There is no retry.

A maintained controlled-peer regression holds the first registration while an
independent interactive operation completes, then requires the second build to
start before the first successful build completes. Separate cases exercise a
failed first registration and cancellation before progress. The regression fails
against the previous helper and passes with the correction. The 32-pane test
retains every assertion and adds phase, pane, actual/expected outcome and helper
state diagnostics. Private traces, negative controls, focused builds, analyzer
logs and scheduling repetitions are retained under
`build/results-ci-fix-20261207/`.

Focused fortified helper, native discovery and retained ELF inspection tests
passed. The corrected native multi-consumer publication test passed twelve
repetitions, six under normal scheduling and six restricted to one CPU; individual
exits are retained in `fixed-repeats.json`. Focused clang-analyzer/bugprone checks passed for the changed
production unit with CI LLVM 18.1.3 and local LLVM 23.1.5. Normal build and
reference/diff checks accompany delivery. No physical target was accessed; the
recorded architecture regression remains applicable to the unchanged target
access and mutation paths.

The earlier complete baseline and release-archive checks predate this production
correction. A fresh full fortified baseline, complete analysis and test-source
compilation remain required, followed by hosted CI. Previously prepared v0.3.0
archives must be regenerated and checked from the corrected release tree before
publication; their earlier checksums do not identify this fix. Final human visual
and release acceptance remain separate gates.

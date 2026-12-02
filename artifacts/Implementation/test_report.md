# Unit Test Report

## 1. Environment

| Item | Value |
|---|---|
| Compiler | GCC 16.2.0 (MSYS2 UCRT64): `gcc` for C11 production code, `g++` for tests |
| Build | CMake 4.4.4 + Ninja |
| Test framework | GoogleTest v1.17.0 (FetchContent), executed by CTest |
| Coverage | `--coverage -fcondition-coverage` on `rvc_core`; gcov JSON (`--branch-probabilities --conditions`) parsed by `tools/coverage_report.py` |
| Command | `sh scripts/run_tests.sh` (configure, clear counters, build, CTest, coverage with a 90% gate) |

GCC 14 or newer is required for MC/DC (`-fcondition-coverage`). The older MinGW GCC 11.2 also on PATH cannot measure it, so the script selects `/c/msys64/ucrt64/bin`.

## 2. Results

**97 / 97 tests passed.** The full log is in `test_execution_results.txt`.

| Test executable | Module(s) | Tests | Result |
|---|---|---|---|
| sensor_store_test | UpdateFront/Left/Right/DustSensor, ReadLatestSensorValues | 8 | Pass |
| capture_sensor_values_test | CaptureSensorValues | 8 | Pass |
| generate_tick_test | GenerateTick | 3 | Pass |
| command_direction_test | CommandDirection | 6 | Pass |
| command_cleaner_mode_test | CommandCleanerMode | 4 | Pass |
| issue_actuator_commands_test | IssueActuatorCommands | 15 | Pass |
| issue_actuator_commands_order_test | IssueActuatorCommands call order (link-time fakes) | 1 | Pass |
| controller_test | Controller (Level 4 FSM) | 39 | Pass |
| rvc_main_test | Main (`RvcMain_Run`) | 12 | Pass |
| RvcCli.BackwardDustScenario | `rvc` executable end to end | 1 | Pass |

### Coverage (threshold 90%, per file and total)

| File | Statement | Branch | MC/DC |
|---|---|---|---|
| src/capture_sensor_values.c | 100% (11/11) | 100% (10/10) | 100% (10/10) |
| src/command_cleaner_mode.c | 100% (5/5) | n/a (0) | n/a (0) |
| src/command_direction.c | 100% (5/5) | n/a (0) | n/a (0) |
| src/controller.c | 100% (112/112) | 98.0% (49/50) | 100% (44/44) |
| src/generate_tick.c | 100% (8/8) | n/a (0) | n/a (0) |
| src/issue_actuator_commands.c | 100% (4/4) | n/a (0) | n/a (0) |
| src/rvc_main.c | 100% (53/53) | 100% (38/38) | 100% (38/38) |
| src/sensor_store.c | 100% (20/20) | n/a (0) | n/a (0) |
| **Total** | **100% (218/218)** | **99.0% (97/98)** | **100% (92/92)** |

The one unexecuted branch is `src/controller.c` line 176. It is the implicit "no case matched" exit of `switch (state)`. It is infeasible: `state` is file-local and is only ever assigned one of the seven enumerators. No defensive code was added for it, because that code would also be unreachable.

`src/main.c` (the one-line C entry point) is outside the instrumented library. It is exercised by the CLI test.

MC/DC is GCC's masking MC/DC. Each condition's true and false outcomes count separately, and an outcome is covered when a test shows it independently changing the decision.

## 3. Requirement → test traceability

Test IDs appear as comments above each test in `tests/*.cpp`.

| Requirement | Verified by |
|---|---|
| PR-2 Forward while cleaning | TC-C-01, TC-C-03, TC-M-02 |
| PR-3 Front obstacle → stop cleaning, turn, forward | TC-C-05, 07, 08, 12, 13, 32, 33; TC-M-03 |
| PR-4 All blocked → backward, turn, forward | TC-C-09, 21, 23, 34, 38; CLI scenario |
| PR-5 Dust → clean_up | TC-C-10, 28 |
| PR-6 No hardware detail; commands delivered unchanged | TC-CD-01..06, TC-CC-01..04, TC-IAC-01..16 |
| PR-8 Interrupt/periodic boolean inputs, latest value used | TC-SS-01..08, TC-CSV-01..08, TC-M-04, TC-M-05 |
| PR-9 Left-turn priority | TC-C-06, 07, 22 |
| PR-10 Internal tick; a turn lasts 3 ticks | TC-GT-01..03, TC-C-12, 13, 14, 39 |
| PR-11 clean_up ≤ 3 ticks, ends sooner without dust | TC-C-26, 27, 28, 29, 31, 35, 39 |
| PR-12 Cleaner modes off/on/up | TC-CC-01..03 |
| PR-13 clean_off only while backing up or turning; stop exists | TC-C-39 (invariant over 5000 ticks), TC-C-26, 30 |
| PR-14 Backward until a side is clear, then turn (left priority) | TC-C-20, 21, 22, 23 |
| PR-15 Front obstacle during clean_up → stop, keep cleaning, new activation if dust remains | TC-C-30, 31, 35, 36, 37, 38 |
| PR-16 Dust while backward → stop, one activation, backward | TC-C-26, 27; CLI scenario |
| PR-17 Dust during a turn → finish turn, forward in clean_up | TC-C-15, 16, 17, 18, 24, 25 |

### FSM transition-table rows

| Current state | Rows covered by |
|---|---|
| (initial) | TC-C-01, TC-C-02 |
| Forward (5 rows) | TC-C-03..11 |
| TurnLeft (3 rows) | TC-C-12, 14, 15, 16, 17, 19 |
| TurnRight (3 rows) | TC-C-13, 18 |
| Backward (4 rows) | TC-C-20..25 |
| CleanUpBackwardPause (2 rows) | TC-C-26, 27 |
| CleanUpForward (8 rows) | TC-C-28..34 |
| CleanUpStopped (6 rows) | TC-C-35..38 |

## 4. TDD evidence

Each module was developed Red → Green, with the test and the implementation in separate commits:

| Module | RED (test commit; build failed with undefined references to the module's functions) | GREEN (implementation commit) |
|---|---|---|
| sensor_store | dcfabc0 | 6919bf3 |
| capture_sensor_values | 7605d7f | 35e4501 |
| generate_tick | 6b1c085 | ccd794d |
| command_direction | 0560256 | ca84c0a |
| command_cleaner_mode | 35a18ba | 90fc866 |
| issue_actuator_commands | d5f3b4a | 20dbb9c |
| controller | f574131 | 3aa7046 |
| rvc_main | 607be7f | bd688ce |

A follow-up test commit for `rvc_main` added invalid-token cases in the right and dust positions. It raised that file's branch and MC/DC coverage from 94.7% to 100%.

The controller tests passed on the first GREEN build. One test-side defect was fixed before the controller RED commit (run-length bookkeeping in TC-C-39), and one before the rvc_main RED commit (a helper named `Run` clashed with `testing::Test::Run`). Neither affected production code.

## 5. Decisions and scope

- The FSM recorded interpretations (dfd_level_4_fsm.md, items 1–16) are implemented as written and were accepted as written by the project owner on 2026-12-02. Design deviations D-1 to D-5 were approved on the same date.
- Tick length and sensor periods remain TBD. The host program advances one tick per input line.
- System testing is out of scope for this assignment, which requires unit tests only. No web simulator or system test scenarios were produced.

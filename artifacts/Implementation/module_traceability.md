# Module Traceability (SD → Implementation)

Source design: `artifacts/SD/structure_chart.md`, `artifacts/SD/transform_analysis.md`, `artifacts/SA/DFD/dfd_level_4_fsm.md`, `artifacts/SA/process_specification.md`.

Production code is C11 (`-std=c11`, no extensions), built with GCC through CMake.

## 1. Structure Chart module → C function

| Structure Chart module | SA process | C function | Header | Source |
|---|---|---|---|---|
| Main | 0, 2 (tick cycle) | `RvcMain_Run`; C entry point `main` | `include/rvc_main.h` | `src/rvc_main.c`, `src/main.c` |
| GenerateTick | 2.1 | `GenerateTick` | `include/generate_tick.h` | `src/generate_tick.c` |
| CaptureSensorValues | 1 | `CaptureSensorValues` | `include/capture_sensor_values.h` | `src/capture_sensor_values.c` |
| UpdateFrontSensor | 1.1 | `UpdateFrontSensor` | `include/sensor_store.h` | `src/sensor_store.c` |
| UpdateLeftSensor | 1.2 | `UpdateLeftSensor` | `include/sensor_store.h` | `src/sensor_store.c` |
| UpdateRightSensor | 1.3 | `UpdateRightSensor` | `include/sensor_store.h` | `src/sensor_store.c` |
| UpdateDustSensor | 1.4 | `UpdateDustSensor` | `include/sensor_store.h` | `src/sensor_store.c` |
| ReadLatestSensorValues | 2.2.1 | `ReadLatestSensorValues` | `include/sensor_store.h` | `src/sensor_store.c` |
| Controller | 2.2.2 / Level 4 FSM | `Controller` | `include/controller.h` | `src/controller.c` |
| IssueActuatorCommands | 3 | `IssueActuatorCommands` | `include/issue_actuator_commands.h` | `src/issue_actuator_commands.c` |
| CommandDirection | 3.1 | `CommandDirection` | `include/command_direction.h` | `src/command_direction.c` |
| CommandCleanerMode | 3.2 | `CommandCleanerMode` | `include/command_cleaner_mode.h` | `src/command_cleaner_mode.c` |
| (hidden store D1) | D1 | `static SensorValues latest_sensor_values` | — | `src/sensor_store.c` |

The five modules that access D1 share one translation unit, so the store can be `static` (file-local). No other file can reach it, which is the information hiding the chart asks for. FSM state, `turn_count`, `cleanup_count` and `dust_during_turn` are `static` inside `src/controller.c`.

## 2. Interfaces

| Caller → Callee | Chart interface | Implemented signature |
|---|---|---|
| Main → GenerateTick | none / none | `void GenerateTick(void)` |
| Main → CaptureSensorValues | none / none (services arrived input) | `void CaptureSensorValues(const SensorSamples *samples)` (see D-2) |
| CaptureSensorValues → UpdateXSensor | X Sensor Input | `void UpdateXSensor(bool x_sensor_input)` |
| Main → Controller | none / none | `void Controller(void)` |
| Controller → ReadLatestSensorValues | out: four booleans | `SensorValues ReadLatestSensorValues(void)` |
| Controller → IssueActuatorCommands | Direction Command, Clean Command | `void IssueActuatorCommands(Direction, Clean)` |
| IssueActuatorCommands → CommandDirection | Direction Command | `void CommandDirection(Direction)` |
| IssueActuatorCommands → CommandCleanerMode | Clean Command | `void CommandCleanerMode(Clean)` |

Types come from the Data Dictionary (`include/rvc_types.h`). `Direction` is {forward, backward, turn_left, turn_right, stop}, `Clean` is {clean_off, clean_on, clean_up}, and `SensorValues` holds the four D1 booleans.

## 3. Call relationships verified

Undefined (imported) symbols of each production object file, taken from `nm` on the built objects:

| Object | Calls |
|---|---|
| `rvc_main.c` | GenerateTick, CaptureSensorValues, Controller, plus init/observation functions (D-1, D-3) |
| `capture_sensor_values.c` | UpdateFrontSensor, UpdateLeftSensor, UpdateRightSensor, UpdateDustSensor |
| `controller.c` | ReadLatestSensorValues, IssueActuatorCommands |
| `issue_actuator_commands.c` | CommandDirection, CommandCleanerMode |
| `sensor_store.c`, `generate_tick.c`, `command_direction.c`, `command_cleaner_mode.c` | none |

These match the solid arrows of the Structure Chart. The ordering rules are also verified:
- Main runs GenerateTick → CaptureSensorValues (only if a sample arrived) → Controller (`src/rvc_main.c`, TC-M-03..05).
- Controller calls ReadLatestSensorValues before IssueActuatorCommands on every tick (`src/controller.c`).
- IssueActuatorCommands calls CommandDirection once and then CommandCleanerMode once (TC-IAC-16, which uses link-time fakes).

Sensor modules do not call the Controller or the actuators. Actuator modules call nothing.

## 4. Design deviations (approved)

Status: D-1 to D-5 approved by the project owner on 2026-12-02.

None of these adds control behaviour. They are initialization, input-source, and observation details that the Structure Chart leaves implicit.

| ID | Deviation | Reason |
|---|---|---|
| D-1 | `SensorStore_Init`, `GenerateTick_Init` and `Controller_Init` were added and are called by Main at start-up. | The FSM's initial transition ("begin automatic cleaning / forward, clean_on") and D1's initial value (all false) need an explicit start. `Controller_Init` issues forward/clean_on through IssueActuatorCommands, as the FSM requires. |
| D-2 | `CaptureSensorValues` takes a `SensorSamples` struct (an arrival flag plus a value per sensor). | The chart lists no input data but makes each update call conditional on arrival. The struct carries exactly the arrival conditions and the Sensor Inputs of SA Process 1. |
| D-3 | Observation functions were added: `GenerateTick_Count`, `Controller_GetState`, `CommandDirection_LastSent` and `CommandCleanerMode_LastSent`. Main reads them only to print each tick. | Hardware is out of scope (PR-6), so the value "sent to the motor/cleaner" is held by the actuator module and read back. These are read-only and never feed back into control. They also give the planned simulator tick-by-tick state. |
| D-4 | The host Main reads sensor arrivals from a text stream (one line per tick, tokens `1`/`0`/`-`) and writes delivered commands to a text stream. | There is no hardware interface (PR-6). This is the host stand-in for interrupts and periodic samples. Tick pacing stays TBD (data dictionary). |
| D-5 | The C `main` (`src/main.c`) is a one-line wrapper around `RvcMain_Run(stdin, stdout)`. | Keeps the Main module's logic in the unit-tested library. |

## 5. FSM conformance

`src/controller.c` implements the decision order of the Process 2.2.2 pseudocode:
- Forward: front before dust.
- Backward: clear side before dust.
- Left before right whenever both turns are possible.
- CleanUpForward and CleanUpStopped share one handler: a continuing activation first, then a new activation when dust remains at the limit, then avoidance or Forward.

Every row of the Level 4 transition table has a test (see `test_report.md` §3). Recorded interpretations 1–16 are implemented as written; 1–12 affect controller behaviour. The project owner accepted all 16 as written on 2026-12-02.

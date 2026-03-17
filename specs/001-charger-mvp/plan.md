# Implementation Plan: Autonomous 12V Lead-Acid Battery Charger MVP

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/001-charger-mvp/spec.md`

## Summary

Bare-metal firmware for an autonomous 12 V lead-acid battery charger and winter storage maintainer, running on an STM32F103 (Cortex-M3). The firmware implements a deterministic finite state machine (BOOT → SELF_TEST → IDLE → DETECT → PRECHECK → RECOVERY → BULK_CC → ABSORPTION_CV → FLOAT → MAINTENANCE_MONITOR → MAINTENANCE_TOPUP → FAULT → SHUTDOWN) driving a CC/CV DC-DC converter at up to 2 A. Three chemistry profiles (flooded, AGM, GEL) define per-stage voltage/current thresholds. Safety protections (reverse polarity, short circuit, overtemperature, internal undervoltage, sensor fault) execute every main-loop iteration. Internal lithium pack energy management derates or terminates charging as energy depletes. Configuration, session records, and fault history persist to EEPROM with CRC integrity and wear-bounded writes. An optional GSM module provides remote status/control via AT commands over UART, fully isolated from the safety core.

## Technical Context

**Language/Version**: C23 (`-std=c23`, `-Wall -Werror`)
**Primary Dependencies**: CMSIS headers (Cortex-M3 core), STM32F1xx register definitions (direct register access or thin HAL), arm-none-eabi-gcc toolchain
**Storage**: External EEPROM via I2C or SPI — raw addressed records with CRC-16 or CRC-32 integrity; no filesystem
**Testing**: Host-side unit tests (x86/x64) using a test framework (Unity or similar C test framework); integration tests on target hardware for ADC calibration, DC-DC control loop, and GSM module communication
**Target Platform**: STM32F103 (ARM Cortex-M3, 72 MHz, 64–128 KB Flash, 20 KB SRAM), bare-metal (no RTOS)
**Project Type**: Embedded firmware (bare-metal)
**Performance Goals**: Main loop bounded within watchdog timeout window; protection checks every iteration; UART/GSM operations non-blocking with bounded timeouts
**Constraints**: No dynamic memory allocation; all buffers statically allocated; 64–128 KB Flash budget; 20 KB SRAM budget; EEPROM endurance ≥100k write cycles per cell; max 2 A output (hardware + software enforced)
**Scale/Scope**: Single-target embedded product; ~50 functional requirements; 13 named states; 3 chemistry profiles; 8 isolated modules

## Constitution Check (Pre-Design)

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| # | Principle | Status | Evidence |
|---|-----------|--------|----------|
| I | Safety First | ✅ PASS | FR-019–FR-028 cover all safety protections; FR-026 requires disable-before-record; FR-037 prohibits GSM safety override; spec edge cases cover simultaneous faults, rapid temp rise |
| II | Explicit States Only | ✅ PASS | FR-048–FR-050 mandate explicit FSM with named states, documented transitions, guard conditions; FR-004 enumerates all charging stages; 12 named states defined in Key Entities |
| III | No Hidden Magic | ✅ PASS | NFR-005 requires all thresholds in named config structures; FR-003 defines distinct named profiles per chemistry; FR-040/FR-041 cover EEPROM-persisted config with validation |
| IV | Protection Before Performance | ✅ PASS | NFR-008 mandates protection checks every main-loop iteration; FR-020 specifies protection response time; FR-026 enforces disable-first ordering |
| V | Measurable Behavior | ✅ PASS | FR-024 validates ADC against plausible ranges; FR-025 requires filtering; FR-041 mandates calibration constants from EEPROM with fallback |
| VI | Persistent Observability | ✅ PASS | FR-042–FR-044 cover session records, fault ring buffer, charging counters; FR-047 restricts writes to defined checkpoints |
| VII | EEPROM Endurance Awareness | ✅ PASS | FR-046 mandates bounded/documented write frequency; FR-047 prohibits tight-loop writes; FR-045 requires CRC validation; spec assumptions state ≥100k cycles |
| VIII | Testability | ✅ PASS | NFR-007 requires host-side compilation of logic modules; SC-007 mandates unit tests covering all state transitions and faults; spec assumes HAL seam for simulated inputs |
| IX | Separation of Concerns | ✅ PASS | NFR-006 lists 8 isolated modules; FR-031 UI isolation; FR-038 GSM isolation; no shared mutable global state per NFR-006 |
| X | No Jump-Start Scope Creep | ✅ PASS | FR-005 hard-limits output to 2 A; spec Constraints section enforces hardware+software current limit; no engine-starting modes defined |
| XI | Graceful Degradation | ✅ PASS | FR-016–FR-018 define derating curve and shutdown thresholds; FR-006 timeout guards on every state; FR-031/FR-038 ensure continued operation when UI/GSM fail |

**Gate result: PASS** — All 11 constitutional principles are satisfied by the feature specification. No violations require justification. Proceeding to Phase 0.

## Project Structure

### Documentation (this feature)

```text
specs/[###-feature]/
├── plan.md              # This file (/speckit.plan command output)
├── research.md          # Phase 0 output (/speckit.plan command)
├── data-model.md        # Phase 1 output (/speckit.plan command)
├── quickstart.md        # Phase 1 output (/speckit.plan command)
├── contracts/           # Phase 1 output (/speckit.plan command)
└── tasks.md             # Phase 2 output (/speckit.tasks command - NOT created by /speckit.plan)
```

### Source Code (repository root)

```text
firmware/
├── src/
│   ├── main.c                  # Main loop, initialization sequence
│   ├── app/
│   │   ├── charger_sm.c/.h     # Charger state machine (FSM engine, transitions)
│   │   ├── charging_profile.c/.h  # Chemistry profiles (flooded, AGM, GEL thresholds)
│   │   ├── safety.c/.h         # Protection logic (polarity, OCP, OTP, sensor fault)
│   │   ├── energy_mgmt.c/.h    # Internal battery monitoring, derating, shutdown
│   │   ├── maintenance.c/.h    # Maintenance monitor/top-up logic
│   │   └── session.c/.h        # Charge session tracking, Ah accounting
│   ├── drivers/
│   │   ├── adc.c/.h            # ADC driver (voltage, current, temperature channels)
│   │   ├── dcdc.c/.h           # DC-DC converter setpoint control
│   │   ├── eeprom.c/.h         # EEPROM I2C/SPI driver (raw read/write)
│   │   ├── gpio.c/.h           # GPIO (output stage enable, polarity sense, buttons)
│   │   ├── uart.c/.h           # UART driver (GSM module interface)
│   │   ├── timer.c/.h          # System tick, timeouts, watchdog servicing
│   │   └── display.c/.h        # Display driver (LCD segments or characters)
│   ├── hal/
│   │   ├── hal_adc.h           # HAL interface: ADC (target + host-sim seam)
│   │   ├── hal_gpio.h          # HAL interface: GPIO
│   │   ├── hal_i2c.h           # HAL interface: I2C (EEPROM bus)
│   │   ├── hal_uart.h          # HAL interface: UART
│   │   ├── hal_timer.h         # HAL interface: Timer/tick
│   │   ├── hal_watchdog.h      # HAL interface: Watchdog
│   │   ├── hal_display.h       # HAL interface: Display
│   │   └── hal_target.c        # Target-specific HAL implementation (STM32F103)
│   ├── persist/
│   │   ├── eeprom_store.c/.h   # EEPROM record layout, CRC, read/write with validation
│   │   ├── config_store.c/.h   # Configuration persistence (profile, calibration, overrides)
│   │   ├── session_store.c/.h  # Session record persistence
│   │   └── fault_store.c/.h    # Fault ring buffer persistence
│   ├── gsm/
│   │   ├── gsm_driver.c/.h     # AT-command protocol, UART framing, timeouts
│   │   ├── gsm_commands.c/.h   # Remote command dispatch (start, stop, query)
│   │   └── gsm_report.c/.h     # Periodic status reporting, fault notifications
│   ├── ui/
│   │   ├── ui_display.c/.h     # Display rendering (stage, voltage, current, faults)
│   │   └── ui_input.c/.h       # Button/selector input handling
│   ├── measurement/
│   │   ├── adc_filter.c/.h     # ADC filtering (median/averaging), plausibility checks
│   │   └── calibration.c/.h    # Calibration constant application
│   └── config/
│       ├── charger_config.h    # All named thresholds, limits, timing constants
│       ├── profiles.h          # Chemistry profile default values with rationale
│       └── board_config.h      # Pin assignments, peripheral mapping, clock config
├── startup/
│   └── startup_stm32f103.s    # Vector table, reset handler
├── linker/
│   └── stm32f103.ld           # Linker script (Flash/SRAM layout)
├── Makefile                    # Build: target (arm-none-eabi-gcc) + host (gcc)
└── CMakeLists.txt              # Alternative CMake build

tests/
├── unit/
│   ├── test_charger_sm.c       # State machine transition tests (all states/edges)
│   ├── test_safety.c           # Protection logic tests (each fault type)
│   ├── test_energy_mgmt.c      # Derating curve, shutdown threshold tests
│   ├── test_charging_profile.c # Profile selection, threshold validation
│   ├── test_eeprom_store.c     # CRC validation, corruption fallback, ring buffer
│   ├── test_adc_filter.c       # Filter behavior, plausibility rejection
│   ├── test_maintenance.c      # Maintenance monitor/top-up cycle tests
│   ├── test_session.c          # Ah accounting, session record encoding
│   └── test_gsm_commands.c     # Command parsing, safety rejection tests
├── integration/
│   ├── test_adc_calibration.c  # On-target ADC accuracy verification
│   ├── test_dcdc_control.c     # On-target DC-DC control loop behavior
│   └── test_gsm_module.c       # On-target GSM AT-command communication
├── hal_sim/
│   ├── hal_sim_adc.c           # Simulated ADC for host-side testing
│   ├── hal_sim_gpio.c          # Simulated GPIO
│   ├── hal_sim_i2c.c           # Simulated I2C (EEPROM memory array)
│   ├── hal_sim_uart.c          # Simulated UART (GSM response stubs)
│   └── hal_sim_timer.c         # Simulated tick/timer
└── Makefile                    # Host-side test build (gcc, Unity framework)
```

**Structure Decision**: Single embedded firmware project. Application logic (`app/`), hardware drivers (`drivers/`), HAL abstraction (`hal/`), persistence (`persist/`), GSM subsystem (`gsm/`), UI (`ui/`), and measurement (`measurement/`) are separated into distinct modules per Constitution Principle IX. The `hal/` layer provides the testability seam per Principle VIII — target-specific code lives only in `hal_target.c` and `drivers/`, while `hal_sim/` provides host-side substitutes for unit testing. All named thresholds and profiles live in `config/` per Principle III.

## Complexity Tracking

> No constitution violations detected. Table left empty.

## Constitution Check (Post-Design)

*Re-evaluation after Phase 1 design artifacts (data-model.md, contracts/, quickstart.md) are complete.*

| # | Principle | Status | Post-Design Evidence |
|---|-----------|--------|---------------------|
| I | Safety First | ✅ PASS | `safety_check()` contract mandates call every iteration before output decisions; `dcdc_enable()` checks `safety_output_permitted()` as defense-in-depth; FSM transition table validates `active_fault_mask == 0` before output; GSM commands dispatched through same validation as local UI |
| II | Explicit States Only | ✅ PASS | 13 named states enumerated in data-model.md with entry conditions, permitted actions, exit conditions, and timeouts; full transition table documented; no implicit states |
| III | No Hidden Magic | ✅ PASS | All thresholds in `charging_profile` struct with per-field compiled defaults and documented rationale; `config/charger_config.h` and `config/profiles.h` designated for named constants; EEPROM-loaded overrides range-checked |
| IV | Protection Before Performance | ✅ PASS | Module interface contract: `safety_check()` called before `charger_sm_step()`; raw ADC transient override bypasses filter for immediate OCP (research §4); protection response not delayed by filter lag |
| V | Measurable Behavior | ✅ PASS | `measurements_t` struct carries calibrated, filtered, plausibility-checked values; `measurement_get_raw()` available for transient detection; calibration constants loaded from EEPROM with fallback |
| VI | Persistent Observability | ✅ PASS | EEPROM memory map allocates 384 B for session ring (16 records), 320 B for fault ring (32 records); `persist_increment_counters()` tracks lifetime sessions + Ah; writes at defined checkpoints only |
| VII | EEPROM Endurance Awareness | ✅ PASS | Wear budget computed in research.md §3: all components show >400× margin above 100k endurance over 10-year lifetime; address rotation (8-slot counter, 4-slot accumulator), ring buffers, double-buffered config; CRC-16 on all records |
| VIII | Testability | ✅ PASS | HAL interface contract defines 7 testable interfaces; `hal_sim/` provides injection + spy functions; all app logic compiles on x86/x64; Unity + CMock selected; quickstart.md documents test build commands |
| IX | Separation of Concerns | ✅ PASS | 8 module interfaces defined in contracts/module-interfaces.md with explicit function signatures; no module accesses another's hardware; GSM returns commands via `gsm_get_pending_command()` — never modifies state directly; no shared mutable globals (all data passed by parameter or read-only pointer) |
| X | No Jump-Start Scope Creep | ✅ PASS | `max_charge_ma` field in profile capped at 2000; `dcdc_set_target()` accepts max current parameter; no high-current modes in FSM state enum |
| XI | Graceful Degradation | ✅ PASS | `energy_mgmt` module provides derating curve (5 tiers in data-model.md); `energy_mgmt_can_start()` gates session start; timeout on every FSM state; UI and GSM contracts specify no-op behavior when hardware absent |

**Post-design gate result: PASS** — All 11 constitutional principles remain satisfied after Phase 1 design. Design artifacts are consistent with the feature specification and constitution.

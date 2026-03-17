<!--
  Sync Impact Report
  ==================
  Version change: 3.0.0 → 4.0.0 (MAJOR)
  Bump rationale: GSM subsystem restored to product scope;
    EEPROM-specific principles (Persistent Observability,
    EEPROM Endurance Awareness) restored; Conservative
    Portability principle removed; language reverted to C23;
    principles restructured from 10 to 11. Backward-
    incompatible governance redefinition.
  Restored principles (removed in v3, now back):
    - VI. Persistent Observability
    - VII. EEPROM Endurance Awareness
  Removed principles:
    - VIII. Conservative Portability (v3-only; not in v2 or
      user's principle list)
  Modified principles:
    - I. Safety First: GSM override prohibition restored
    - III. No Hidden Magic: "persistent storage" → "EEPROM"
    - V. Measurable Behavior: "persistent storage" → "EEPROM"
    - VIII. Testability (was VI in v3): EEPROM contents in
      HAL seam; GSM module in integration tests
    - IX. Separation of Concerns (was VII in v3): GSM and
      Telemetry modules restored to concern list; GSM
      isolation rules restored
    - XI. Graceful Degradation (was X in v3): GSM restored
      in degraded-mode examples
  Modified sections:
    - Technical Constraints: GSM interface restored; language
      reverted to C23; EEPROM specified; build toolchain
      updated to -std=c23
    - Non-Goals: GSM/cloud and OTA-over-GSM items restored
    - Fault Tolerance: GSM isolation restored
    - Mandatory Safety Requirements: #10 GSM safety isolation
      restored (10 requirements total)
  Templates requiring updates:
    - .specify/templates/plan-template.md ✅ no changes needed
    - .specify/templates/spec-template.md ✅ no changes needed
    - .specify/templates/tasks-template.md ✅ no changes needed
    - .specify/templates/checklist-template.md ✅ no changes needed
  Follow-up TODOs: none
-->

# BikeCharger Constitution

Autonomous 12 V Lead-Acid Battery Charger and Winter Storage
Maintainer with Optional GSM Control.

This constitution defines the non-negotiable engineering
principles, constraints, safety requirements, and architectural
qualities that govern all firmware design, specification, and
implementation for the BikeCharger product. Every specification,
plan, and task MUST be validated against these rules before work
begins.

## Core Principles

### I. Safety First (NON-NEGOTIABLE)

All charge behavior MUST default to non-destructive, conservative
action when any input is uncertain, missing, or contradictory.

- Any unresolvable ambiguity in sensor data, configuration, or
  state MUST cause the system to disable outputs and enter a
  safe-off state.
- Every state transition MUST be validated against safe operating
  conditions before execution. If validation fails, the
  transition MUST NOT occur.
- Safety checks MUST NOT be bypassed, deferred, weakened, or
  made conditional by any feature, operating mode, user command,
  or remote instruction.
- The GSM subsystem, UI, persistence layer, or any other
  non-safety module MUST NOT be capable of overriding or
  suppressing a safety decision.

### II. Explicit States Only

All charger behavior MUST be modeled as a finite state machine
with named states, documented transitions, and explicit guard
conditions.

- No implicit, unnamed, or undocumented states are permitted.
- Every operational mode (idle, charging stages, maintenance,
  fault, shutdown) MUST correspond to exactly one named state.
- Every state MUST define: entry conditions, permitted actions,
  exit conditions, and timeout behavior.
- Every transition MUST be traceable to a specific trigger:
  a sensor reading crossing a threshold, a timer expiry, a user
  command, or a fault condition.
- State machine definitions MUST be reviewable as a standalone
  artifact (table or diagram) independent of implementation code.

### III. No Hidden Magic

Voltage thresholds, current limits, timeouts, derating curves,
temperature limits, and charging profile constants MUST be
explicit, named, documented, and configurable.

- No threshold, limit, or timing constant may exist only as a
  literal in source code. All MUST be defined in a named
  configuration structure or header.
- Default values MUST be documented with their rationale and
  the battery chemistry or condition they apply to.
- Configurable parameters stored in EEPROM MUST have defined
  valid ranges and MUST be validated on load. Out-of-range
  values MUST cause fallback to compiled defaults, not
  undefined behavior.
- Charging profiles for flooded, AGM, and GEL chemistries MUST
  be defined as distinct, named parameter sets.

### IV. Protection Before Performance

Reverse polarity detection, short-circuit protection,
overtemperature handling, internal battery undervoltage
protection, and sensor fault detection MUST be implemented and
verified before any charging feature is considered functional.

- Protection logic MUST execute on every main-loop iteration
  or at the highest-priority interrupt level, as appropriate.
- No charging output may be enabled until all protection checks
  have passed.
- Protection response times MUST be specified and verified for
  each fault type.
- A fault condition MUST immediately disable outputs first,
  then record the event — never the reverse.

### V. Measurable Behavior

Every firmware decision that affects charging output, state
transitions, or safety actions MUST be based on observable,
measured values or validated persisted configuration.

- Decisions MUST NOT depend on assumed or inferred conditions
  that are not directly measured or reliably derived from
  measurements.
- All ADC readings (voltage, current, temperature) MUST be
  validated against plausible physical ranges before use.
  Out-of-range values MUST be treated as sensor faults.
- Critical measurements MUST use filtering (averaging, median,
  or equivalent) to reject transient noise before acting.
- Calibration constants MUST be stored in EEPROM and applied
  at startup. If calibration data is absent or corrupt, the
  system MUST use conservative compiled defaults and flag a
  calibration fault.

### VI. Persistent Observability

Key telemetry summaries, session outcomes, charging counters,
configuration snapshots, and fault events MUST be stored in
EEPROM so that device history is recoverable after power loss.

- The system MUST persist: total charge sessions completed,
  total Ah delivered (accumulated), last session outcome,
  fault history (ring buffer with timestamps or counters),
  and active configuration checksum.
- Telemetry writes MUST occur at defined checkpoints (session
  start, session end, fault event, periodic interval) — not
  continuously.
- Persisted records MUST include enough context to diagnose
  a fault or understand a session outcome without requiring
  a live debugger.

### VII. EEPROM Endurance Awareness

All EEPROM writes MUST be bounded, deliberate, integrity-
protected, and designed with wear limits in mind.

- EEPROM write frequency MUST be explicitly calculated and
  documented for each data structure, demonstrating that the
  rated endurance (typically 100 k–1 M cycles per cell) is
  not exceeded over the product's expected lifetime.
- Data written to EEPROM MUST be protected by CRC or checksum.
  Reads MUST validate integrity; corrupt data MUST trigger
  fallback to defaults rather than use of invalid values.
- Write operations MUST be coalesced where possible: batch
  updates at session boundaries rather than on every
  measurement cycle.
- Wear-leveling or address rotation SHOULD be used for
  frequently-updated counters and ring buffers.
- The firmware MUST NOT write to EEPROM in a tight loop or as
  a side effect of a periodic measurement interrupt.

### VIII. Testability

All functional modules MUST be testable with simulated inputs
on a host (x86/x64) build without requiring target hardware.

- The HAL (hardware abstraction layer) MUST provide a seam
  that allows substitution of simulated ADC values, GPIO
  states, UART streams, timer ticks, and EEPROM contents.
- State machine logic, threshold comparisons, profile
  selection, fault detection, and EEPROM record encoding
  MUST be testable as pure functions or with injected
  dependencies.
- Integration tests on target hardware are required for ADC
  calibration accuracy, DC-DC control loop behavior, and
  real GSM module communication. These are separate from
  host-side unit tests.

### IX. Separation of Concerns

The firmware MUST be organized into isolated modules with
well-defined boundaries. The following concerns MUST be
separated:

- Internal lithium battery management (monitoring, charge
  control for the internal pack)
- External lead-acid battery charging (state machine, CC/CV
  control, profiles)
- Measurement and ADC management
- Safety and protection logic
- Persistence (EEPROM read/write, record encoding, integrity)
- Telemetry and session accounting
- User interface (display, buttons, mode selection)
- GSM communication (UART driver, AT-command protocol,
  remote command dispatch)

Rules:
- No module may directly access hardware registers belonging
  to another module's domain. All cross-module interaction
  MUST go through defined interfaces.
- The GSM module's absence or failure MUST NOT affect any
  other module's operation.
- The UI module's absence or failure MUST NOT affect charging
  safety or state machine correctness.
- Shared mutable global state is prohibited. Data exchange
  between modules MUST use explicit function calls, message
  passing, or shared read-only structures with defined
  ownership.

### X. No Jump-Start Scope Creep

This product is a battery charger and long-term maintainer.
It is NOT an engine starter, booster pack, or high-current
emergency device.

- The firmware MUST NOT include modes, states, or current
  profiles designed to deliver engine-cranking current.
- Maximum output current MUST be hard-limited to the design
  value (2 A) in both software and hardware. The firmware
  MUST NOT attempt to exceed this limit under any condition.
- Feature requests that require starter-class current delivery
  MUST be rejected at the specification stage.

### XI. Graceful Degradation

When the internal lithium battery energy is insufficient for
full-rate charging, the system MUST reduce charge current or
refuse to charge rather than fail unpredictably.

- The firmware MUST monitor internal battery voltage and
  estimate remaining usable energy.
- When energy is low, charging current MUST be derated
  proportionally according to a defined derating curve or
  threshold table.
- When energy is critically low, the system MUST refuse to
  start a new charge session and MUST terminate any active
  session safely.
- If a non-critical subsystem fails (GSM, display, EEPROM
  read), the charger MUST continue safe operation in a
  degraded mode with appropriate fault indication on
  whatever output channels remain available.
- Timeout guards MUST be present on every state that could
  block indefinitely; timeout expiry MUST transition to a
  safe fallback state.

## Technical Constraints

- **MCU**: STM32F103 (ARM Cortex-M3, 72 MHz, 64–128 KB
  Flash, 20 KB SRAM).
- **Firmware language**: C23. Assembly only where required by
  startup code or cycle-critical timing.
- **Memory model**: No dynamic memory allocation (`malloc`,
  `calloc`, `realloc`, `free`) anywhere in production code.
  All buffers and data structures MUST be statically
  allocated with bounded sizes.
- **Execution model**: Deterministic main loop with explicit
  scheduling. No hidden threads. Interrupt handlers MUST be
  minimal (set flags / enqueue data) with processing
  deferred to the main loop.
- **Persistent storage**: EEPROM accessed via I2C or SPI
  (interface TBD by hardware design). No filesystem.
  Raw addressed records with CRC integrity.
- **Internal power source**: Lithium battery pack with
  dedicated BMS/protection circuit. The firmware monitors
  pack voltage and temperature but does NOT manage
  individual cell balancing (BMS responsibility).
- **DC-DC charging stage**: Controlled CC/CV converter.
  Firmware controls the setpoint; hardware current limiting
  provides a secondary safety layer.
- **External battery targets**: 12 V lead-acid (flooded, AGM,
  GEL), primary capacity target up to 18 Ah.
- **Maximum charging current**: 2 A (hardware-enforced limit).
- **GSM interface**: UART to optional plug-in GSM module.
  AT-command protocol assumed. Module may be physically
  absent.
- **Watchdog**: Hardware watchdog MUST be enabled. Failure to
  service the watchdog MUST result in a safe reset with
  outputs disabled by hardware default.
- **Power-up and reset behavior**: All output-stage switching
  MUST default to OFF on MCU reset, power-on, or watchdog
  recovery. The firmware MUST NOT enable outputs until the
  full initialization sequence and safety pre-checks have
  completed.
- **Build toolchain**: arm-none-eabi-gcc with -std=c23.
  Makefile or CMake. All warnings treated as errors
  (-Wall -Werror).

## Non-Goals

The following are explicitly outside the scope of this product
and MUST NOT be implemented or planned for:

- **Engine jump-starting or starter-booster operation.**
  The device is a charger/maintainer only.
- **High-current output exceeding 2 A.** The hardware and
  firmware are designed for a 2 A maximum.
- **24 V battery support.** Only 12 V lead-acid is supported.
- **Support for lithium-based external batteries** (LiFePO4,
  Li-ion). Only lead-acid chemistries (flooded, AGM, GEL).
- **Cloud platform, mobile app, or internet connectivity.**
  GSM provides SMS/data reporting only; no cloud backend
  is required or assumed.
- **Individual cell balancing of the internal lithium pack.**
  This is the BMS hardware's responsibility.
- **AC mains charging of external batteries.** The device
  operates exclusively from its internal lithium pack.
- **Firmware OTA updates over GSM.** Firmware updates require
  physical access (SWD/JTAG or bootloader via UART).

## Required Architectural Qualities

### Determinism

- The main loop MUST execute with bounded, predictable timing.
  No blocking waits on I/O. All peripheral access MUST be
  non-blocking or interrupt-driven with bounded latency.
- Worst-case loop execution time MUST be measurable and MUST
  remain within the watchdog timeout window.

### Fault Tolerance

- Single-point sensor failures MUST be detected and MUST NOT
  cause uncontrolled output.
- EEPROM corruption MUST be detected via CRC and MUST cause
  fallback to compiled defaults.
- GSM communication failure MUST be isolated; the charger
  MUST continue autonomous operation.

### Traceability

- Every functional requirement in a specification MUST map to
  one or more states, transitions, or protection checks in
  the state machine definition.
- Every configurable parameter MUST be traceable to a named
  constant in the firmware configuration structure.

### Portability of Logic

- Charging logic, state machine, threshold evaluation, and
  EEPROM record encoding MUST compile and execute on a host
  (x86/x64) platform for unit testing without modification.
- Only the HAL layer may contain target-specific code.

## Mandatory Safety Requirements

These requirements are non-negotiable and MUST be satisfied by
every firmware build that enables the charging output stage.

1. **Reverse polarity detection**: The firmware MUST detect
   reversed external battery connections and MUST NOT enable
   the output stage when polarity is incorrect.
2. **Short-circuit protection**: The firmware MUST detect
   output short-circuit conditions (abnormally high current
   or abnormally low voltage under load) and MUST disable
   outputs within a defined response time.
3. **Overtemperature protection**: The firmware MUST monitor
   relevant temperature sensors and MUST disable or derate
   charging when any temperature exceeds the defined safe
   operating limit.
4. **Internal battery undervoltage protection**: The firmware
   MUST refuse to enable charging outputs when the internal
   lithium pack voltage is below the minimum safe operating
   threshold.
5. **Sensor fault detection**: Open-circuit, short-circuit,
   and out-of-range conditions on voltage, current, and
   temperature measurement channels MUST be detected. The
   system MUST NOT act on invalid sensor data.
6. **Timeout guards**: Every charging state MUST have a
   maximum duration. Exceeding the timeout MUST trigger a
   transition to a safe state (abort or fault).
7. **Invalid battery voltage handling**: If the measured
   external battery voltage is outside the plausible range
   for a 12 V lead-acid battery (e.g., <2 V or >16 V with
   exact thresholds defined per profile), the charger MUST
   refuse to start or MUST abort an active session.
8. **Safe shutdown**: On commanded stop, fault, or internal
   energy depletion, the firmware MUST disable all outputs,
   persist the session record, and enter a low-power idle
   or off state without leaving outputs in an indeterminate
   condition.
9. **Watchdog recovery**: After a watchdog reset, all outputs
   MUST be hardware-defaulted to OFF. The firmware MUST
   perform a full safety pre-check before re-enabling any
   output.
10. **GSM safety isolation**: No command received over the GSM
    interface may override a safety decision, bypass a
    protection check, or force an output state that violates
    any other safety requirement listed here.

## Governance

- This constitution supersedes ad-hoc decisions and informal
  conventions. Any deviation MUST be documented with
  justification and approved before implementation.
- Amendments require: (1) written proposal describing the
  change and rationale, (2) impact review against existing
  specifications and tasks, (3) version bump per the
  semantic versioning rules below.
- **Versioning policy**:
  - MAJOR: Removal or incompatible redefinition of a
    principle, safety requirement, or technical constraint.
  - MINOR: Addition of a new principle, section, or
    materially expanded guidance.
  - PATCH: Clarifications, wording, or non-semantic
    refinements.
- **Compliance gate**: Every specification and implementation
  plan MUST include a Constitution Check section verifying
  alignment with all principles and safety requirements
  defined in this document.

**Version**: 4.0.0 | **Ratified**: 2026-03-17 | **Last Amended**: 2026-03-17

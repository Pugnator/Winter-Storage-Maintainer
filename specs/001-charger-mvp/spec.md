# Feature Specification: Autonomous 12V Lead-Acid Battery Charger MVP

**Feature Branch**: `001-charger-mvp`
**Created**: 2026-03-17
**Status**: Draft
**Input**: User description: "Autonomous 12V Lead-Acid Battery Charger & Winter Maintainer — MVP feature specification for embedded hardware+firmware product"

## User Scenarios & Testing *(mandatory)*

### User Story 1 — Safe Charge of a Stored Motorcycle Battery (Priority: P1)

A motorcycle owner connects the charger to a 12 V lead-acid battery
(flooded, AGM, or GEL) that has been sitting for weeks and has
partially self-discharged. The user selects the correct battery type,
presses Start, and the charger autonomously progresses through
detection, pre-check, recovery (if needed), bulk CC, absorption CV,
and then transitions to float. The user monitors progress on the local
display. When the session completes or the user presses Stop, the
charger safely disables its output.

**Why this priority**: This is the core product function. Without a
safe, multi-stage charge cycle the device has no value.

**Independent Test**: Connect a partially discharged 12 V battery
(any supported type). Verify the charger detects connection, validates
polarity, selects the correct profile, progresses through all
applicable charge stages, reaches float, and can be stopped at any
point with outputs safely disabled.

**Acceptance Scenarios**:

1. **Given** a partially discharged 12 V flooded battery is connected
   with correct polarity, **When** the user selects "Flooded" mode and
   presses Start, **Then** the charger detects the battery, validates
   voltage is in the plausible 12 V range, and begins recovery or bulk
   charging as appropriate.
2. **Given** the charger is in the bulk (CC) stage and the external
   battery voltage reaches the absorption threshold for the selected
   profile, **When** the threshold is crossed, **Then** the charger
   transitions to absorption (CV) and limits voltage to the profile's
   absorption setpoint while current tapers.
3. **Given** the charger is in the absorption stage and the current has
   tapered below the absorption-end threshold or the absorption timeout
   has elapsed, **When** the exit condition is met, **Then** the charger
   transitions to float and holds the float voltage.
4. **Given** the charger is in any active charging state, **When** the
   user presses Stop, **Then** the charger disables output within one
   main-loop cycle, records the session outcome, and transitions to
   idle.

---

### User Story 2 — Fault Detection and Safe Shutdown (Priority: P1)

A user connects a battery with reversed polarity, or a short circuit
develops during charging, or the device overheats. The charger
immediately detects the fault, disables all outputs, displays the fault
condition, and refuses to re-enable output until the fault is cleared.

**Why this priority**: Safety is non-negotiable. The device must
protect the user, itself, and the connected battery in every fault
scenario — this is a hard prerequisite for any charging operation.

**Independent Test**: Deliberately introduce each fault condition
(reversed leads, shorted output, elevated temperature, low internal
battery) and verify that the charger disables output, displays the
specific fault, and does not re-enable output until the condition is
resolved.

**Acceptance Scenarios**:

1. **Given** the charger is idle and the external battery is connected
   with reversed polarity, **When** a charge session is initiated,
   **Then** the charger detects reverse polarity during the detection
   stage, refuses to enable the output stage, displays a polarity fault,
   and remains in fault state.
2. **Given** the charger is actively charging, **When** the measured
   output current exceeds the overcurrent threshold or output voltage
   drops below the short-circuit threshold, **Then** the charger
   disables output within the specified protection response time,
   records a short-circuit fault, and transitions to fault state.
3. **Given** the charger is in any state, **When** any temperature
   sensor reading exceeds the safe operating limit, **Then** the charger
   disables output (if active), records an overtemperature fault, and
   transitions to fault state.
4. **Given** the charger is in any state, **When** the internal lithium
   battery voltage drops below the minimum safe operating threshold,
   **Then** the charger disables output (if active), records an
   undervoltage fault, and transitions to a safe low-power state.
5. **Given** the charger is in any state, **When** an ADC reading
   (voltage, current, or temperature) returns a value outside the
   plausible physical range, **Then** the charger treats it as a sensor
   fault, disables output if active, and transitions to fault state.

---

### User Story 3 — Internal Energy Management and Derating (Priority: P1)

The user is charging a battery in a location without mains power. The
internal lithium pack is the sole energy source. As the internal pack
discharges, the charger automatically reduces charge current to stay
within safe operating limits, and eventually terminates the session
gracefully rather than deep-discharging the internal pack.

**Why this priority**: The device has no external power source during
use. Energy management is a safety and reliability prerequisite; without
it the internal pack could be damaged or the charger could fail
unpredictably mid-session.

**Independent Test**: Start a charge session with the internal battery
at varying states of charge. Verify that at each defined energy
threshold the charge current is derated according to the profile. Verify
that below the critical threshold the charger refuses to start or
terminates an active session.

**Acceptance Scenarios**:

1. **Given** the internal battery voltage is above the full-rate
   threshold, **When** a charge session is active, **Then** the charger
   delivers the full rated current (up to 2 A) as determined by the
   charging stage.
2. **Given** the internal battery voltage drops below the derating
   threshold during an active session, **When** the voltage reading is
   confirmed by filtering, **Then** the charger reduces the maximum
   charge current proportionally according to the defined derating
   curve.
3. **Given** the internal battery voltage drops below the critical
   shutdown threshold, **When** the voltage reading is confirmed,
   **Then** the charger terminates the active session, disables output,
   persists the session record, and enters low-power idle.
4. **Given** the internal battery voltage is below the minimum
   start threshold, **When** the user attempts to start a charge
   session, **Then** the charger refuses to start and displays an
   insufficient-energy indication.

---

### User Story 4 — Winter Storage Maintenance (Priority: P2)

A motorcycle owner connects the charger to a fully charged battery
before winter storage. The charger enters maintenance mode and monitors
the battery voltage over weeks or months. When voltage drifts below the
maintenance threshold, the charger delivers a brief top-up pulse to
restore voltage, then returns to monitoring. The average current over
long periods is equivalent to 5–10 mA.

**Why this priority**: Winter maintenance is the secondary core use
case. It differentiates the product from a simple charger, but it
depends on the P1 charging infrastructure being functional first.

**Independent Test**: Connect a fully charged battery, enter
maintenance mode, and artificially load the battery to cause voltage
droop. Verify the charger detects the droop, delivers a bounded top-up,
returns to monitoring, and that average current over a test cycle is
within the 5–10 mA equivalent range.

**Acceptance Scenarios**:

1. **Given** a charge session has completed and the external battery
   voltage is at the float level, **When** the user selects maintenance
   mode (or the charger auto-transitions after float), **Then** the
   charger enters maintenance monitoring with output disabled, checking
   voltage at a defined periodic interval.
2. **Given** the charger is in maintenance monitoring, **When** the
   measured battery voltage drops below the maintenance top-up threshold,
   **Then** the charger enables output and delivers current until
   voltage is restored to the float level or a top-up time limit is
   reached, then returns to monitoring.
3. **Given** the charger is in maintenance mode over an extended period,
   **When** cumulative behavior is measured, **Then** the average
   current delivered is equivalent to 5–10 mA (achieved through periodic
   top-up, not continuous regulation).
4. **Given** the charger is in maintenance mode, **When** the internal
   lithium battery drops below the critical threshold, **Then** the
   charger terminates maintenance, disables output, and enters low-power
   idle.

---

### User Story 5 — Recovery of a Moderately Discharged Battery (Priority: P2)

A user connects a battery that has been discharged to a low but
recoverable voltage (e.g., 10.5–12.0 V as defined by the charging
profile’s `min_recover_mv` and `recovery_exit_mv` fields in the data
model). The charger detects the low voltage
condition, enters the recovery/precharge stage at reduced current, and
only transitions to full bulk charging once the battery voltage has
risen above the recovery exit threshold.

**Why this priority**: Battery recovery extends the device's usefulness
beyond simple top-up charging. It depends on P1 charging but adds
significant value for the rescue-charging use case.

**Independent Test**: Connect a battery discharged to a voltage within
the recovery range. Verify the charger enters recovery at reduced
current, monitors voltage rise, and transitions to bulk only after the
recovery exit threshold is reached. Verify that batteries below the
minimum recoverable voltage are rejected.

**Acceptance Scenarios**:

1. **Given** a battery is connected with voltage between the minimum
   recovery voltage and the normal bulk-start threshold, **When** a
   charge session starts, **Then** the charger enters the recovery
   stage and delivers current at the reduced recovery rate.
2. **Given** the charger is in recovery, **When** the battery voltage
   rises above the recovery exit threshold, **Then** the charger
   transitions to bulk charging at the full rated current.
3. **Given** a battery is connected with voltage below the minimum
   recovery voltage, **When** a charge session is attempted, **Then**
   the charger rejects the battery as unrecoverable, displays an
   invalid-voltage fault, and does not enable output.
4. **Given** the charger is in recovery, **When** the recovery timeout
   elapses without the battery reaching the exit threshold, **Then** the
   charger aborts the session, records a recovery-timeout fault, and
   transitions to fault state.

---

### User Story 6 — Local User Interface Feedback (Priority: P2)

The user views the local display during a charge session and sees
real-time information: the current charging stage, external battery
voltage, charge current, any active fault conditions, and the internal
battery status (voltage or energy estimate). The user selects the
battery type and starts/stops charging via local controls.

**Why this priority**: The UI is essential for practical use but is not
part of the safety or charging logic. It depends on data produced by the
P1 charging infrastructure.

**Independent Test**: During each charging stage and fault condition,
verify that the display correctly reflects the current state, measured
values, and any active fault. Test mode selection and Start/Stop
controls.

**Acceptance Scenarios**:

1. **Given** the charger is in any charging state, **When** the display
   is updated, **Then** it shows the current stage name, external
   battery voltage, charge current, and internal battery status.
2. **Given** the charger has entered a fault state, **When** the display
   is updated, **Then** it shows the specific fault identifier and any
   relevant measured value.
3. **Given** the charger is idle, **When** the user cycles through
   battery type options and selects one, **Then** the selected type is
   shown on the display and the corresponding profile is loaded.
4. **Given** a battery type is selected, **When** the user presses
   Start, **Then** the charger begins the detection/pre-check sequence
   for the selected profile.

---

### User Story 7 — EEPROM Persistence of Configuration, Session Records, and Faults (Priority: P2)

Configuration (selected profile, calibration data, threshold
overrides), session summaries (start/end, Ah delivered, outcome), and
fault history are persisted to EEPROM. On power-up the charger loads
and validates persisted configuration. Corrupt data is detected and
replaced with compiled defaults.

**Why this priority**: Persistence enables calibration retention, fault
diagnosis, and session accounting. It supports all charging operations
but is not on the critical safety path.

**Independent Test**: Write known configuration and session records to
EEPROM, power-cycle the device, and verify data is restored and
validated. Deliberately corrupt EEPROM data and verify fallback to
defaults with a fault flag.

**Acceptance Scenarios**:

1. **Given** the user has selected a battery profile and calibration
   data has been written, **When** the device is power-cycled, **Then**
   the charger loads the persisted profile and calibration, validates
   CRC, and resumes with the saved configuration.
2. **Given** a charge session has completed or been aborted, **When**
   the session ends, **Then** a session summary record (start condition,
   Ah delivered, outcome, fault code if any) is written to EEPROM.
3. **Given** a fault event occurs, **When** the fault is recorded,
   **Then** a fault record is appended to the fault history ring buffer
   in EEPROM with the fault type and a timestamp or monotonic counter.
4. **Given** EEPROM data is corrupt (CRC mismatch), **When** the data
   is loaded at startup, **Then** the charger falls back to compiled
   defaults, flags a persistence fault, and continues normal operation.
5. **Given** the EEPROM write budget has been documented per data
   structure, **When** writes occur at defined checkpoints only,
   **Then** the projected write count over the product lifetime remains
   within the rated endurance.

---

### User Story 8 — GSM Remote Status and Fault Notification (Priority: P3)

An optional GSM module is installed. The charger periodically sends
status reports (stage, voltage, current, internal battery) and
immediately sends fault notifications via the GSM link. A remote user
can query status on demand.

**Why this priority**: GSM is an optional enhancement. The charger must
function identically with or without the GSM module.

**Independent Test**: With the GSM module installed, verify that status
reports are sent at the configured interval, fault notifications are
sent on fault entry, and on-demand status queries return correct data.
Remove the GSM module and verify the charger operates identically
without errors.

**Acceptance Scenarios**:

1. **Given** the GSM module is installed and initialized, **When** the
   configured reporting interval elapses, **Then** a status message
   containing the current stage, external voltage, charge current, and
   internal battery status is sent via GSM.
2. **Given** the GSM module is installed, **When** a fault event occurs,
   **Then** a fault notification is sent via GSM immediately after the
   fault is recorded.
3. **Given** the GSM module is installed, **When** a remote status
   query is received, **Then** the charger responds with the current
   status within one reporting interval.
4. **Given** the GSM module is not installed or fails to initialize,
   **When** the charger starts, **Then** it operates normally with all
   charging and safety functions unaffected; GSM-related faults are
   logged but do not affect charging behavior.

---

### User Story 9 — GSM Remote Start/Stop Permission (Priority: P3)

A remote user sends a start or stop command via GSM. The charger
validates the command against its safety state and acts accordingly.
Remote commands cannot override safety protections.

**Why this priority**: Remote control is a convenience feature layered
on top of the optional GSM subsystem. It must never compromise safety.

**Independent Test**: Send remote start/stop commands in various device
states (idle, charging, fault). Verify that start commands are honored
only when safety pre-checks pass, stop commands safely terminate active
sessions, and no remote command can override a fault state.

**Acceptance Scenarios**:

1. **Given** the charger is idle with a valid battery connected and all
   safety checks passing, **When** a remote start command is received,
   **Then** the charger begins the detection/pre-check sequence as if
   the local Start button were pressed.
2. **Given** the charger is actively charging, **When** a remote stop
   command is received, **Then** the charger terminates the session
   safely (identical to local Stop).
3. **Given** the charger is in a fault state, **When** a remote start
   command is received, **Then** the charger rejects the command and
   responds with the active fault information.
4. **Given** any safety condition is active (reverse polarity, over-
   temperature, undervoltage), **When** a remote start command is
   received, **Then** the command is rejected and the safety state is
   not affected.

---

### Edge Cases

- **Deeply discharged battery (below minimum recovery voltage)**: The
  charger must reject the battery and display an invalid-voltage fault.
  It must not attempt to force current into a battery below the
  recoverable range.
- **Battery disconnected mid-charge**: The charger detects the open-
  circuit condition (voltage jumps to unloaded level, current drops to
  zero) and transitions to a safe idle or fault state.
- **Internal battery exactly at derating threshold**: The charger must
  apply derating consistently — no oscillation between full-rate and
  derated modes due to noise on the internal voltage reading.
- **Rapid temperature rise**: The charger must respond within one
  main-loop cycle to temperature readings crossing the limit; response
  must not be delayed by averaging filter lag. Protection-temperature
  checks MUST use raw (unfiltered) ADC readings in addition to filtered
  values, analogous to the current transient override, to ensure
  immediate detection of rapid thermal events.
- **EEPROM full (ring buffer wrap)**: The oldest fault record is
  overwritten according to ring buffer policy; the charger must not
  stall or fail because the buffer is full.
- **Multiple simultaneous faults**: The charger must handle concurrent
  faults (e.g., overtemperature + undervoltage). The most critical
  fault (outputs disabled) takes precedence; all faults are recorded.
- **Power loss during EEPROM write**: Data in EEPROM must be protected
  by CRC. On next startup, partial writes are detected as corrupt and
  the affected record falls back to defaults.
- **GSM module removed during operation**: The charger must not hang
  waiting for UART responses. UART operations must have bounded
  timeouts. Charging continues unaffected.
- **User holds Start during fault state**: The charger must not clear a
  fault state by user action alone unless the underlying fault condition
  has been physically resolved.
- **External battery voltage above the maximum plausible range
  (e.g., >16 V)**: The charger must reject the battery as invalid and
  not enable output. This may indicate a non-12 V battery or a charger
  still connected.

## Requirements *(mandatory)*

### Functional Requirements

#### Charging Core

- **FR-001**: The system MUST detect the presence of an external battery
  by measuring terminal voltage before enabling any output.
- **FR-002**: The system MUST validate external battery polarity before
  enabling the output stage and MUST refuse to charge if polarity is
  reversed.
- **FR-003**: The system MUST support three battery chemistry profiles:
  flooded lead-acid, AGM, and GEL, each with distinct voltage
  thresholds for recovery, bulk, absorption, float, and maintenance.
- **FR-004**: The system MUST implement the following charging stages as
  distinct states in the charger state machine: detection, polarity
  check, pre-check, recovery/precharge, bulk (CC), absorption (CV),
  float/storage, maintenance monitoring, maintenance top-up, and fault.
- **FR-005**: The system MUST limit the maximum charging current to 2 A
  under all operating conditions.
- **FR-006**: Each charging stage MUST have a configurable maximum
  duration (timeout). Exceeding the timeout MUST trigger a transition
  to the fault state.
- **FR-007**: The transition from bulk to absorption MUST occur when the
  external battery voltage reaches the absorption voltage threshold for
  the selected profile.
- **FR-008**: The transition from absorption to float MUST occur when
  the charge current tapers below the absorption-end current threshold
  or the absorption timeout elapses.
- **FR-009**: The system MUST support a recovery/precharge stage for
  batteries with voltage below the normal bulk-start threshold but
  above the minimum recoverable voltage, delivering current at a
  reduced recovery rate.
- **FR-010**: The system MUST reject batteries with measured voltage
  outside the plausible range (below minimum recoverable voltage or
  above maximum valid voltage) and refuse to enable output.

#### Maintenance

- **FR-011**: The system MUST support a maintenance monitoring mode in
  which the output is disabled and external battery voltage is
  periodically sampled.
- **FR-012**: When in maintenance monitoring, if the measured external
  battery voltage drops below the maintenance top-up threshold, the
  system MUST enable output and deliver current until voltage is
  restored to the float level or a top-up time limit is reached.
- **FR-013**: The maintenance behavior MUST achieve an average current
  equivalent to 5–10 mA over long-term operation, implemented through
  periodic threshold-based top-up rather than continuous current
  regulation.

#### Internal Energy Management

- **FR-014**: The system MUST continuously monitor the internal lithium
  battery voltage and temperature.
- **FR-015**: The system MUST estimate remaining usable energy from the
  internal battery and expose this estimate to the UI and GSM modules.
- **FR-016**: When the internal battery voltage drops below the derating
  threshold, the system MUST reduce the maximum charge current according
  to a defined derating curve or threshold table.
- **FR-017**: When the internal battery voltage drops below the critical
  shutdown threshold, the system MUST terminate any active charge
  session, disable output, persist the session record, and enter
  low-power idle.
- **FR-018**: When the internal battery voltage is below the minimum
  start threshold, the system MUST refuse to begin a new charge session.

#### Safety and Protection

- **FR-019**: The system MUST detect reversed external battery polarity
  and MUST NOT enable the output stage when polarity is incorrect.
- **FR-020**: The system MUST detect short-circuit conditions (abnormally
  high current or abnormally low voltage under load) and disable output
  within one main-loop iteration (bounded by NFR-002 worst-case loop
  time). For all fault types, the protection response time is defined as
  one main-loop iteration maximum.
- **FR-021**: The system MUST monitor all relevant temperature sensors
  and disable or derate charging when any temperature exceeds the
  defined safe operating limit.
- **FR-022**: The system MUST refuse to enable charging output when the
  internal lithium battery voltage is below the minimum safe operating
  threshold.
- **FR-023**: The system MUST detect sensor faults (open-circuit,
  short-circuit, out-of-range on voltage, current, and temperature
  channels) and MUST NOT act on invalid sensor data.
- **FR-024**: The system MUST validate all ADC readings against
  plausible physical ranges before use. Out-of-range values MUST be
  treated as sensor faults.
- **FR-025**: The system MUST apply filtering (averaging, median, or
  equivalent) to critical measurements before making decisions.
- **FR-026**: On any fault condition, the system MUST disable outputs
  first, then record the fault event — never the reverse.
- **FR-027**: Safe shutdown MUST disable all outputs and enter low-power
  idle without leaving outputs in an indeterminate state.
- **FR-028**: The hardware watchdog MUST be enabled. Watchdog reset
  MUST result in all outputs hardware-defaulted to OFF; the firmware
  MUST perform a full safety pre-check before re-enabling any output.

#### User Interface

- **FR-029**: The system MUST provide local controls for battery type
  selection and charge session start/stop.
- **FR-030**: The system MUST display the current charging stage,
  external battery voltage, charge current, active fault conditions,
  and internal battery status on a local display.
- **FR-031**: The UI module's absence or failure MUST NOT affect
  charging safety or state machine correctness.

#### GSM Subsystem

- **FR-032**: The system MUST support an optional GSM module connected
  via UART, controlled using AT commands.
- **FR-033**: When the GSM module is installed, the system MUST send
  periodic status reports containing the current stage, external battery
  voltage, charge current, and internal battery status.
- **FR-034**: When the GSM module is installed, the system MUST send
  immediate fault notifications on fault events.
- **FR-035**: The system MUST support remote status queries via GSM.
- **FR-036**: The system MUST support remote start and stop commands via
  GSM, subject to the same safety pre-checks as local commands.
- **FR-037**: No GSM command may override a safety decision, bypass a
  protection check, or force an output state that violates any safety
  requirement.
- **FR-038**: The GSM module's absence or failure MUST NOT affect any
  other module's operation. The charger MUST operate identically with
  or without the GSM module.
- **FR-039**: All UART operations to the GSM module MUST have bounded
  timeouts; the charger MUST NOT block waiting for GSM responses.

#### Persistence

- **FR-040**: The system MUST store configuration (selected profile,
  threshold overrides) in EEPROM with CRC integrity protection.
- **FR-041**: The system MUST store calibration constants in EEPROM and
  apply them at startup. If absent or corrupt, the system MUST use
  conservative compiled defaults and flag a calibration fault.
- **FR-042**: The system MUST record charge session summaries (start
  condition, Ah delivered, outcome, fault code) in EEPROM at session
  end.
- **FR-043**: The system MUST maintain a fault history ring buffer in
  EEPROM with fault type and timestamp or monotonic counter.
- **FR-044**: The system MUST maintain charging counters (total sessions,
  total Ah delivered) in EEPROM, updated at session boundaries.
- **FR-045**: All EEPROM reads MUST validate CRC/checksum. Corrupt data
  MUST trigger fallback to compiled defaults.
- **FR-046**: EEPROM write frequency MUST be bounded and documented per
  data structure, demonstrating that rated endurance is not exceeded
  over the product's expected lifetime.
- **FR-047**: The system MUST NOT write to EEPROM in a tight loop or as
  a side effect of a periodic measurement interrupt. Writes MUST occur
  at defined checkpoints only.

#### State Machine

- **FR-048**: All charger behavior MUST be implemented as an explicit
  finite state machine with named states, documented transitions, and
  guard conditions.
- **FR-049**: No implicit or undocumented states are permitted. Every
  operational mode MUST map to exactly one named state.
- **FR-050**: Every state transition MUST be traceable to a specific
  trigger: sensor reading crossing a threshold, timer expiry, user
  command, or fault condition.
- **FR-051**: The SELF_TEST state MUST execute the following diagnostics
  before transitioning to IDLE: (a) ADC plausibility check on all
  channels (verify readings within physical ranges with no battery
  connected or with known idle-state values), (b) EEPROM configuration
  CRC validation (load and verify, fallback to defaults if corrupt),
  (c) watchdog-reset detection (log FAULT_WATCHDOG_RESET if
  `hal_watchdog_was_reset()` returns true), (d) GPIO output-default
  verification (confirm OUTPUT_ENABLE is OFF). Any diagnostic failure
  MUST transition to FAULT with the appropriate fault code.

### Non-Functional Requirements

- **NFR-001**: No dynamic memory allocation (`malloc`, `calloc`,
  `realloc`, `free`) anywhere in production firmware. All buffers and
  data structures MUST be statically allocated.
- **NFR-002**: The main loop MUST execute with bounded, predictable
  timing. Worst-case loop execution time MUST remain within the
  watchdog timeout window.
- **NFR-003**: Interrupt handlers MUST be minimal (set flags, enqueue
  data). Processing MUST be deferred to the main loop.
- **NFR-004**: All output-stage switching MUST default to OFF on MCU
  reset, power-on, or watchdog recovery.
- **NFR-005**: All voltage, current, and timing thresholds MUST be
  defined in named configuration structures or headers — no magic
  literals in application code.
- **NFR-006**: The firmware MUST be organized into isolated modules:
  internal battery management, external battery charging, measurement,
  safety, persistence, telemetry, UI, and GSM — with no shared mutable
  global state.
- **NFR-007**: Charging logic, state machine, threshold evaluation, and
  EEPROM record encoding MUST compile and execute on a host (x86/x64)
  platform for unit testing.
- **NFR-008**: The protection subsystem MUST execute its checks on every
  main-loop iteration.

### Key Entities

- **Charging Profile**: A named parameter set defining voltage and
  current thresholds for each charging stage — recovery entry/exit
  voltage, bulk-to-absorption voltage, absorption end current,
  absorption timeout, float voltage, maintenance threshold, top-up
  limit. One profile per supported chemistry (flooded, AGM, GEL).
- **Charge Session**: A record of one complete charge attempt — start
  condition (battery voltage, selected profile), Ah delivered, charging
  stages traversed, outcome (completed, user-stopped, fault-aborted),
  and fault code if any.
- **Fault Record**: A timestamped (or counter-indexed) entry in the
  fault history ring buffer — fault type, measured value that triggered
  the fault, charging state at time of fault.
- **Internal Battery State**: A continuously updated estimate of the
  internal lithium pack — voltage, temperature, estimated remaining
  energy, derating status.
- **Device Configuration**: Persisted settings — selected battery
  profile, calibration constants, threshold overrides, GSM reporting
  interval. Protected by CRC in EEPROM.
- **Charger State**: The current named state in the finite state machine
  — boot, self-test, idle, detection, pre-check, recovery, bulk,
  absorption, float, maintenance-monitor, maintenance-topup, fault,
  shutdown.

## Assumptions

- The internal lithium battery pack has a dedicated BMS/protection
  circuit that handles cell balancing and cell-level over-discharge
  protection. The firmware monitors pack-level voltage and temperature
  but does not manage individual cells.
- The DC-DC charging stage hardware provides a secondary current limit
  (hardware fuse or current sense) as a backup to firmware-controlled
  limiting. Firmware controls the setpoint; hardware prevents runaway.
- EEPROM is accessed via I2C or SPI (interface determined by hardware
  design). Rated endurance is assumed to be at least 100,000 write
  cycles per cell.
- Temperature sensors are NTC thermistors or equivalent analog sensors
  readable via ADC. The number and placement of sensors is determined
  by hardware design.
- The local display is a simple character or segment LCD sufficient to
  show stage, voltage, current, fault codes, and internal battery level.
  Display technology is TBD by hardware design.
- Local controls consist of at minimum a battery-type selector and a
  Start/Stop button. The exact control interface is TBD by hardware
  design.
- The optional GSM module communicates via standard AT commands over
  UART at a baud rate configured at build time.
- "Average current equivalent to 5–10 mA" for maintenance mode is
  measured as the total charge delivered divided by the elapsed
  maintenance time, not as a continuous regulated current.
- Battery voltage thresholds per chemistry will be defined in the
  implementation plan based on manufacturer datasheets and industry
  standards (e.g., ~14.4 V absorption for flooded, ~14.7 V for AGM).

## Constraints

- MCU: STM32F103 (ARM Cortex-M3, 72 MHz, 64–128 KB Flash, 20 KB SRAM).
- Firmware language: C23.
- No dynamic memory allocation in production code.
- No operating system or RTOS assumed; bare-metal with deterministic
  main loop.
- Maximum output current: 2 A (enforced in both firmware and hardware).
- EEPROM: bounded endurance; all write strategies must be documented
  against wear budget.
- The device operates exclusively from its internal lithium battery
  pack — no AC mains connection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The charger safely charges a 12 V flooded, AGM, or GEL
  battery from a partially discharged state to full charge, correctly
  traversing all applicable stages, with no user intervention required
  after pressing Start.
- **SC-002**: Every fault condition (reverse polarity, short circuit,
  overtemperature, internal undervoltage, sensor fault, invalid battery
  voltage) results in output disabled within the specified protection
  response time, with no damage to the charger or battery.
- **SC-003**: The charger maintains a stored battery for at least 30
  days with an average current equivalent to 5–10 mA, keeping the
  battery within the manufacturer's recommended storage voltage range.
- **SC-004**: When the internal battery is at the derating threshold,
  the charger reduces output current and completes (or gracefully
  terminates) the session without damaging the internal pack.
- **SC-005**: After a power cycle, persisted configuration and
  calibration are correctly restored from EEPROM, and session/fault
  history is intact.
- **SC-006**: The charger operates identically with or without the
  optional GSM module — no functional regression or error when the
  module is absent.
- **SC-007**: All charging logic, state machine transitions, and
  protection checks pass host-side unit tests with simulated inputs
  covering every documented state transition and fault scenario.
- **SC-008**: EEPROM write frequency for every data structure is
  documented and demonstrated to be within the rated endurance over
  10 years of expected use.

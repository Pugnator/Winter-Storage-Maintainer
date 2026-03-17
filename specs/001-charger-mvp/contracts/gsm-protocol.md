# Contract: GSM Remote Command Protocol

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

Defines the SMS/data message protocol between the charger and a remote user via the optional GSM module. All messages are plain-text, human-readable, newline-delimited fields.

---

## Inbound Commands (Remote → Charger)

All inbound commands are single-line SMS messages. The charger parses the first word as the command verb (case-insensitive). Unknown commands are silently ignored (no error response to prevent SMS storms from spam).

| Command | Format | Description | Safety Constraint |
|---------|--------|-------------|-------------------|
| STATUS | `STATUS` | Request current status report | None — read-only |
| START | `START` | Begin charge session | Rejected if fault active, battery invalid, or internal energy insufficient |
| STOP | `STOP` | Terminate active session | Safe shutdown identical to local Stop button |

### Command Processing Rules

1. Commands are processed in the GSM module's main-loop handler — never in an ISR.
2. Each command triggers the same validation path as the equivalent local UI action.
3. `START` is rejected with a fault-info response if any safety pre-check fails (FR-037).
4. `STOP` is always honored if a session is active; no-op if already idle.
5. Maximum one command processed per main-loop iteration.

---

## Outbound Messages (Charger → Remote)

### Periodic Status Report

Sent at the interval configured in `Device Configuration.gsm_report_interval_s`. Format:

```
BIKECHARGER STATUS
STATE: <state_name>
VBAT: <external_voltage_mV> mV
IBAT: <charge_current_mA> mA
VINT: <internal_voltage_mV> mV
ENERGY: <energy_estimate_pct>%
PROFILE: <chemistry_name>
FAULTS: <fault_mask_hex>
UPTIME: <seconds_since_boot> s
```

### Fault Notification

Sent immediately on fault event entry (after outputs disabled, after fault recorded). Format:

```
BIKECHARGER FAULT
TYPE: <fault_type_name>
VALUE: <trigger_value>
STATE: <state_at_fault>
VBAT: <external_voltage_mV> mV
IBAT: <charge_current_mA> mA
VINT: <internal_voltage_mV> mV
```

### Command Response

Sent after processing an inbound command. Format:

```
BIKECHARGER ACK <command_verb>
RESULT: <OK|REJECTED>
REASON: <reason_string>        (only if REJECTED)
STATE: <current_state_name>
```

---

## Error Handling

- If SMS send fails (no network, module offline), the message is dropped — not queued for retry. The charger does not stall waiting for delivery confirmation.
- If the GSM module goes offline (detected by AT probe timeout), all outbound messaging stops until the next successful probe. No fault is raised in the charging state machine.
- Malformed inbound messages (no recognized command verb) are silently discarded.

# Quickstart: Autonomous 12V Lead-Acid Battery Charger MVP

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

## Prerequisites

- **Toolchain**: `arm-none-eabi-gcc` ≥ 13.0 (C23 support via `-std=c23`)
- **Host compiler**: `gcc` or `clang` ≥ 15.0 (for host-side unit tests)
- **Build system**: GNU Make or CMake ≥ 3.20
- **Test framework**: Unity (ThrowTheSwitch.org) — vendored or fetched via CMake
- **Debugger**: OpenOCD + ST-Link V2 (for on-target debugging)
- **Flash tool**: `st-flash` or OpenOCD

## Repository Layout

```
firmware/
├── src/                  # Production source code
│   ├── main.c            # Entry point, main loop
│   ├── app/              # Application logic (FSM, safety, profiles)
│   ├── drivers/          # Target-specific peripheral drivers
│   ├── hal/              # HAL interface headers + target implementation
│   ├── persist/          # EEPROM storage layer
│   ├── gsm/              # Optional GSM module driver
│   ├── ui/               # Display + input handling
│   ├── measurement/      # ADC filtering + calibration
│   └── config/           # Named constants, profiles, board config
├── startup/              # ARM startup assembly
├── linker/               # Linker scripts
├── Makefile              # Primary build
└── CMakeLists.txt        # Alternative CMake build

tests/
├── unit/                 # Host-side unit tests (Unity)
├── integration/          # On-target integration tests
├── hal_sim/              # Simulated HAL for host-side testing
└── Makefile              # Test build
```

## Build Commands

### Target firmware (STM32F103)

```bash
# Using Make
make TARGET=stm32f103 all

# Using CMake
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build
```

Output: `build/charger.elf`, `build/charger.bin`

### Host-side unit tests

```bash
# Using Make
make test

# Using CMake
cmake -B build-test -DBUILD_TESTS=ON
cmake --build build-test
ctest --test-dir build-test --output-on-failure
```

### Flash to target

```bash
st-flash write build/charger.bin 0x08000000
# or
openocd -f interface/stlink-v2.cfg -f target/stm32f1x.cfg \
  -c "program build/charger.elf verify reset exit"
```

## Development Workflow

1. **Edit application logic** in `firmware/src/app/` — no HAL calls, only interface types.
2. **Run unit tests** on host (`make test`) — validates state machine, safety logic, profiles, EEPROM encoding.
3. **Build target firmware** (`make TARGET=stm32f103 all`).
4. **Flash and test on hardware** — verify ADC calibration, DC-DC control, real GSM module.

## Key Design Decisions

| Decision | Reference |
|----------|-----------|
| Three-stage charging (CC→CV→Float) with temp compensation | [research.md](research.md) §1 |
| CRC-16 for EEPROM integrity | [research.md](research.md) §2 |
| Address rotation + ring buffers for wear leveling | [research.md](research.md) §3 |
| Median filter (voltage/current) + EMA (temperature) | [research.md](research.md) §4 |
| Non-blocking AT command queue for GSM | [research.md](research.md) §5 |
| Unity + CMock for host-side testing | [research.md](research.md) §6 |

## Module Dependency Order (suggested implementation sequence)

1. **HAL interfaces** (`hal/`) — define the seam first
2. **HAL simulation** (`tests/hal_sim/`) — enable testing from the start
3. **Config** (`config/`) — named constants, profiles, board mapping
4. **Measurement** (`measurement/`) — ADC filtering, plausibility, calibration
5. **Safety** (`app/safety`) — protection logic (depends on measurement)
6. **Charger state machine** (`app/charger_sm`) — core FSM (depends on safety, measurement)
7. **Charging profiles** (`app/charging_profile`) — chemistry parameter sets
8. **Energy management** (`app/energy_mgmt`) — internal battery derating
9. **DC-DC control** (`drivers/dcdc`) — output stage control
10. **Persistence** (`persist/`) — EEPROM storage, CRC, wear leveling
11. **Session tracking** (`app/session`) — Ah accounting, record encoding
12. **UI** (`ui/`) — display rendering, button input
13. **GSM** (`gsm/`) — AT command driver, remote commands
14. **Main loop** (`main.c`) — orchestration, watchdog

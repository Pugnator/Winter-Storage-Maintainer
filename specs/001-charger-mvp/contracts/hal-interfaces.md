# Contract: HAL (Hardware Abstraction Layer) Interfaces

**Branch**: `001-charger-mvp` | **Date**: 2026-03-17

Defines the HAL interface boundary that separates portable application logic from target-specific hardware access. All host-side unit tests substitute these interfaces with simulated implementations (`hal_sim/`).

---

## Design Principles

1. Each HAL function is a thin wrapper — no business logic in the HAL.
2. HAL functions return raw values; scaling/calibration happens in the application layer.
3. All HAL functions are non-blocking. No function may wait on hardware indefinitely.
4. HAL headers contain **only** function declarations and necessary type definitions — no STM32-specific registers or macros leak into application code.

---

## Interface: hal_adc

Analog-to-digital conversion for voltage, current, and temperature channels.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_adc_init` | `void hal_adc_init(void)` | Initialize ADC peripheral and channels |
| `hal_adc_read_raw` | `uint16_t hal_adc_read_raw(adc_channel_t ch)` | Read latest converted value (12-bit) for the given channel |
| `hal_adc_start_conversion` | `void hal_adc_start_conversion(void)` | Trigger a new conversion cycle (all configured channels) |
| `hal_adc_conversion_ready` | `bool hal_adc_conversion_ready(void)` | Returns true if latest conversion cycle is complete |

**Channels** (`adc_channel_t` enum):
- `ADC_CH_VEXT` — External battery voltage (via resistor divider)
- `ADC_CH_IOUT` — Output charge current (via shunt amplifier)
- `ADC_CH_VINT` — Internal battery voltage (via resistor divider)
- `ADC_CH_TEMP_BOARD` — Board temperature (NTC)
- `ADC_CH_TEMP_EXT` — External/battery temperature (NTC, if present)

---

## Interface: hal_gpio

General-purpose I/O for output stage control, polarity sensing, and user input.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_gpio_init` | `void hal_gpio_init(void)` | Initialize all GPIO pins to safe defaults (outputs OFF) |
| `hal_gpio_write` | `void hal_gpio_write(gpio_pin_t pin, bool state)` | Set output pin high (true) or low (false) |
| `hal_gpio_read` | `bool hal_gpio_read(gpio_pin_t pin)` | Read input pin state |

**Pins** (`gpio_pin_t` enum):
- `GPIO_OUTPUT_ENABLE` — DC-DC output stage enable (active-high; OFF on reset)
- `GPIO_POLARITY_SENSE` — External battery polarity detection input
- `GPIO_BTN_START_STOP` — Start/Stop button input
- `GPIO_BTN_MODE` — Battery type selector input
- `GPIO_LED_FAULT` — Fault indicator LED
- `GPIO_LED_CHARGING` — Charging indicator LED

---

## Interface: hal_i2c

I2C bus for EEPROM access.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_i2c_init` | `void hal_i2c_init(void)` | Initialize I2C peripheral |
| `hal_i2c_write` | `hal_status_t hal_i2c_write(uint8_t dev_addr, uint16_t mem_addr, const uint8_t *data, uint16_t len)` | Write `len` bytes to device at `mem_addr` |
| `hal_i2c_read` | `hal_status_t hal_i2c_read(uint8_t dev_addr, uint16_t mem_addr, uint8_t *data, uint16_t len)` | Read `len` bytes from device at `mem_addr` |
| `hal_i2c_busy` | `bool hal_i2c_busy(void)` | Returns true if a transfer is in progress |

**Return type** (`hal_status_t`): `HAL_OK`, `HAL_ERROR`, `HAL_BUSY`, `HAL_TIMEOUT`.

---

## Interface: hal_uart

UART for GSM module communication.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_uart_init` | `void hal_uart_init(uint32_t baud)` | Initialize UART at specified baud rate |
| `hal_uart_send` | `hal_status_t hal_uart_send(const uint8_t *data, uint16_t len)` | Enqueue data for transmission (non-blocking) |
| `hal_uart_receive_line` | `bool hal_uart_receive_line(char *buf, uint16_t buf_size, uint16_t *out_len)` | Check if a complete line is available in RX buffer; copy to `buf` if so |
| `hal_uart_rx_available` | `uint16_t hal_uart_rx_available(void)` | Return number of bytes in RX buffer |
| `hal_uart_flush_rx` | `void hal_uart_flush_rx(void)` | Discard all data in RX buffer |

---

## Interface: hal_timer

System tick and timing services.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_timer_init` | `void hal_timer_init(void)` | Initialize system tick (1 ms resolution) |
| `hal_timer_get_tick` | `uint32_t hal_timer_get_tick(void)` | Return current tick count (ms, wraps at ~49 days) |
| `hal_timer_delay_ms` | `void hal_timer_delay_ms(uint32_t ms)` | Blocking delay — **only used during init sequence, never in main loop** |

---

## Interface: hal_watchdog

Hardware watchdog timer.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_watchdog_init` | `void hal_watchdog_init(uint32_t timeout_ms)` | Initialize watchdog with given timeout |
| `hal_watchdog_kick` | `void hal_watchdog_kick(void)` | Service the watchdog (reset countdown) |
| `hal_watchdog_was_reset` | `bool hal_watchdog_was_reset(void)` | Returns true if the last reset was caused by watchdog timeout |

---

## Interface: hal_display

Display driver abstraction for the local UI.

| Function | Signature | Description |
|----------|-----------|-------------|
| `hal_display_init` | `void hal_display_init(void)` | Initialize display hardware |
| `hal_display_clear` | `void hal_display_clear(void)` | Clear display contents |
| `hal_display_write_line` | `void hal_display_write_line(uint8_t line, const char *text)` | Write text to the specified display line (0-indexed) |
| `hal_display_present` | `bool hal_display_present(void)` | Returns true if display hardware responds |

---

## Test Double Strategy

For each `hal_*.h` interface, a corresponding `hal_sim_*.c` file in `tests/hal_sim/` provides:

1. **State arrays**: Simulated GPIO pin states, ADC channel values, EEPROM memory array, UART TX/RX buffers.
2. **Injection functions**: `hal_sim_adc_set_raw(ch, value)`, `hal_sim_gpio_set_input(pin, state)`, etc. — called by test setup to configure simulated hardware state.
3. **Spy functions**: `hal_sim_gpio_get_output(pin)`, `hal_sim_uart_get_sent()`, etc. — called by test assertions to verify what the application code did.
4. **No hardware dependencies**: All `hal_sim_*` files compile on x86/x64 with standard `gcc`/`clang`.

# Board Configuration Guide

`BoardConfig.toml` is the single source of truth for per-board pin mappings,
peripheral configuration, and keypad layout. It is read at build time by
`scripts/generate_config.py` and compiled into C `#define` macros
(`BoardConfig.h`) and CMake variables (`board_config.cmake`).

- **Location**: `configs/<TARGET>/BoardConfig.toml`
- **Format**: [TOML](https://toml.io)
- **Generator**: `scripts/generate_config.py` (Python 3.11+, stdlib `tomllib`)

## Quick Reference

```toml
[board_info]
identifier     = "MyBoard"
name           = "MyBoard Rev.A"
mcu            = "STM32H743xx"
mcu_series     = "STM32H7"
chip           = "STM32H743VI"

[led.run0]
pin        = "PC0"
active_low = false

[keypad]
drive_mode  = "scan_matrix"
active_mode = "low"
drive_pins  = ["PD8", "PD9"]
sense_pins  = ["PC4", "PC5"]
key_map = [
    [0, 1],
    [2, 3],
]
button_map = [
    [0, "B1"],
    [1, "B2"],
    [2, "B3"],
    [3, "B4"],
]

[usb]
hw_periph = "USB2"
speed     = "full_speed"

[[bus.uart]]
bind       = "logger"
peripheral = "UART1"
tx         = "PA9"
rx         = "PA10"

[[bus.spi]]
bind       = "flash"
peripheral = "SPI2"
sclk       = "PB13"
mosi       = "PB15"
miso       = "PB14"
ncs        = "PB12"

[flash]
chip = "w25qxx"
```

## Sections

### `[board_info]` — required

| Field | Type | Description |
|-------|------|-------------|
| `identifier` | string | Alphanumeric + underscores. Feeds a compile definition; no source reads it today, so renaming it is safe once the whole tree is grepped. |
| `name` | string | Human-readable board name. Reaches the host: it is the USB product string, the HID serial hash and the `board` field of `sys.get_fw_version`. |
| `mcu` | string | MCU part number, e.g. `STM32H743xx`. |
| `mcu_series` | string | One of: `STM32H7`, `STM32F4`, `STM32F1`. |
| `chip` | string | probe-rs target name for flashing, emitted as `BOARD_CHIP` — e.g. `STM32H743VI`. This is the probe-rs target, not ST's orderable part number: `STM32H743VITx` is rejected by probe-rs. Required, and a board with no chip of its own states this one and declares `[flash] chip = "none"`. |

### `[led.<name>]` — optional

Each table under `led` is one LED, and its name is the binding the firmware
looks the macros up by: `run0` is the run LED, `rgb_strip` is the strip.

A table with a `source` is a strip — a timer channel carrying a bit stream, and
the number of pixels it drives:

```toml
[led.rgb_strip]
pin    = "PE14"
source = "TIM1_CH4"
number = 6
```

Generates:

```c
#define BDCFG_LED_RGB_STRIP_PIN      {Port::PortE, Pin::Pin14}
#define BDCFG_LED_RGB_STRIP_SOURCE   TimerChannel::Tim1Ch4
#define BDCFG_LED_RGB_STRIP_NUMBER   6
```

`source` is one of the timer channels the platform brings up, which is
`TIM1_CH4` today. `number` is 1–64 pixels.

A table without one is a single LED on its own GPIO, which may also declare
`active_low`:

```toml
[led.run0]
pin        = "PC0"
active_low = true
```

Generates:

```c
#define BDCFG_LED_RUN0_PIN           {Port::PortC, Pin::Pin0}
#define BDCFG_LED_RUN0_ACTIVE_LOW    true
```

The strip's presence is a switch, `BDCFG_HAS_RGB_STRIP`, which the firmware
reads as `THETAGP_CFG_HAS_RGB_STRIP`: a board that declares no `rgb_strip`
table states 0, and the build drops the whole chain — the strip's device and
the effect behind it.

Pin strings use `P<port><pin>` format: `PA0`–`PI15`. Port letters are A–I.

### `[keypad]` — required

| Field | Type | Description |
|-------|------|-------------|
| `drive_mode` | string | `scan_matrix`, `io_direct`, or `spi_74hc165` |
| `active_mode` | string | `none`, `low`, or `high` (default: `none`) |
| `drive_pins` | string[] | Drive pin list (scan_matrix). 1–8 pins. |
| `sense_pins` | string[] | Sense pin list (scan_matrix). 1–8 pins. |
| `direct_pins` | string[] | Direct pin list (io_direct). 1–8 pins. |
| `spi_chips` | int | Number of 74HC165 chips (spi_74hc165). 1–4. |
| `pl` | string | Parallel-load GPIO pin (spi_74hc165), required. |
| `key_map` | array | Drive × sense matrix (scan_matrix), or a one-dimensional array of `spi_chips * 8` key indices in serial read order (spi_74hc165). |
| `button_map` | 2-D array | `[index, button_name]` pairs. Max 32 entries. |

**Key map** — each row corresponds to a drive pin, each column to a sense pin.
Use `0xFF` (or the integer `255`) for empty positions:

```toml
key_map = [
    [0, 0xff, 2],
    [3,    4, 5],
]
```

Valid key indices: 0–63. `0xFF` means "no key."

In `spi_74hc165` mode, the first entry maps the first bit read from the
chain. Each index is 0–31, or `0xFF` for an unconnected input. Four chips
carry 32 entries in one array.

```toml
spi_chips = 4
pl = "PD6"
key_map = [
     0,  1,  2,  3,  4,  5,  6,  7,
     8,  9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31,
]
```

**Button names** — valid values:

```
UP, DOWN, LEFT, RIGHT,
B1, B2, B3, B4,
L1, R1, L2, R2,
S1, S2, L3, R3,
A1, A2, A3, A4,
DU, DD, DL, DR,
E1, E2, E3, E4, E5, E6, E7, E8
```

### `[usb]` — optional

| Field | Type | Description |
|-------|------|-------------|
| `hw_periph` | string | `USB1`, `USB2`, or `ULPI` |
| `speed` | string | `high_speed` or `full_speed` |
| `wired_report_hz` | int | Ceiling on the wired report rate in Hz — the gamepad task tick rate, not a constant packet stream: a report goes out only when the state differs from the last one. Optional; the firmware default is 1000. The link caps it (at most 1000 on `full_speed`, 8000 on `high_speed`), and it must divide 1000000 so the tick period is a whole number of microseconds. |

### `[usb.ulpi]` — required when `hw_periph = "ULPI"`

The twelve lines the external PHY is wired with, each by the name the ULPI port
drives it by. A board that selects `ULPI` declares this table and
`speed = "high_speed"`: the PHY is the high-speed path on this MCU.

| Field | Type | Description |
|-------|------|-------------|
| `clk` | pin | The 60 MHz clock the PHY drives |
| `stp` | pin | Strobe, from the MCU to the PHY |
| `dir` | pin | Direction, from the PHY to the MCU |
| `nxt` | pin | Next, throttling the data lines |
| `d0`–`d7` | pin | The eight data lines, low bit first |

### `[[bus.uart]]` — optional, repeatable

| Field | Type | Description |
|-------|------|-------------|
| `bind` | string | Logical name (e.g. `logger`). Required for BDCFG_USE_UART_COUNT. |
| `peripheral` | string | `UART1`–`UART8` — the instances the firmware defines (`UartInstance`). The MCU's `LPUART1` is not one of them. |
| `tx` | string | TX pin (`PA0` format) |
| `rx` | string | RX pin (`PA0` format), optional |
| `baud` | int | Baud rate (default: 115200) |

### `[[bus.spi]]` — optional, repeatable

| Field | Type | Description |
|-------|------|-------------|
| `bind` | string | Logical name (e.g. `flash`). |
| `peripheral` | string | `SPI1`–`SPI6` |
| `sclk` | string | Clock pin |
| `mosi` | string | MOSI pin |
| `miso` | string | MISO pin |
| `ncs` | string | Chip select pin |

### `[flash]` — optional

| Field | Type | Description |
|-------|------|-------------|
| `chip` | string | Flash chip driver: `w25qxx`, or `none` for a board without one. Default: `none`. |

A board without a flash chip states it explicitly — `chip = "none"`, or by
leaving the section out entirely; the generator treats the two as the same
input. The build then drops the whole chain: the `w25qxx` driver, the profile
store and the `profile.*` command domain. The device boots on the compiled
defaults and nothing the user changes survives a power cycle; the settings
live on the host.

Declaring a chip requires a `[[bus.spi]]` entry that binds it:

```toml
[[bus.spi]]
bind       = "flash"
peripheral = "SPI2"
sclk       = "PB13"
mosi       = "PB15"
miso       = "PB14"
ncs        = "PB12"

[flash]
chip = "w25qxx"
```

A declared chip with no bus binding fails at configure time — without it the
driver references a macro nothing provides.

## Regenerating Config

After editing `BoardConfig.toml`, regenerate the C header and CMake file:

```bash
# Directly
python3 scripts/generate_config.py --target <TARGET>

# Or via the build system
lua tool.lua config --target <TARGET>
```

CMake also invokes the generator automatically during configuration.

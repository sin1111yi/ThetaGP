"""
The lines a board's declaration becomes where they are not one per field.

A key matrix is read as a whole, a bus carries a descriptor table every
driver indexes, a report rate is held to the link it travels on: each of those
names its checks and its lines here, and the schema's row points at them.
"""

from .engine import emit_fields, flag_line, macro_line
from .tables import (
    BUTTON_SUFFIXES,
    FLASH_CHIP_MAP,
    MAX_BUTTON_INDEX,
    MAX_KEY_INDEX,
    MAX_KEYPAD_BUTTONS,
    MAX_KEYPAD_KEYS,
    NO_KEY,
    USB_SPEED_CEILING_HZ,
    VALID_FLASH_CHIPS,
)

LICENSE = (
    "/*\n"
    " * This file is a part of ThetaGP.\n"
    " *\n"
    " * ThetaGP is free software: you can redistribute it and/or modify\n"
    " * it under the terms of the GNU General Public License as published by\n"
    " * the Free Software Foundation, either version 3 of the License, or\n"
    " * (at your option) any later version.\n"
    " *\n"
    " * ThetaGP is distributed in the hope that it will be useful,\n"
    " * but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
    " * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the\n"
    " * GNU General Public License for more details.\n"
    " *\n"
    " * You should have received a copy of the GNU General Public License\n"
    " * along with this program.\n"
    " *\n"
    " * If not, see <https://www.gnu.org/licenses/>.\n"
    " */\n"
)


# ── Keypad ───────────────────────────────────────────────────────────────────

def check_keypad_spi_map(value, path, entry) -> list[str]:
    """One physical key index per bit read from the 74HC165 chain."""
    if not isinstance(value, list):
        return [f"{path} must be a one-dimensional array"]

    errors = []
    chips = entry.get("spi_chips")
    if isinstance(chips, int) and not isinstance(chips, bool):
        if len(value) != chips * 8:
            errors.append(
                f"{path} has {len(value)} entries, expected {chips * 8} "
                "(spi_chips * 8)"
            )
    for index, key in enumerate(value):
        if (isinstance(key, bool) or not isinstance(key, int)
                or (key != NO_KEY and not 0 <= key < MAX_KEYPAD_BUTTONS)):
            errors.append(
                f"{path}[{index}] must be 0-{MAX_KEYPAD_BUTTONS - 1} "
                f"or 0xFF (got {key})"
            )
    return errors


def lines_keypad_spi_map(out, value, macro, entry) -> None:
    """The serial-bit key map and the highest physical key index it carries."""
    out.line("")
    out.line(f"#define {macro} \\")
    for start in range(0, len(value), 8):
        cells = ", ".join(f"{key:3d}" for key in value[start:start + 8])
        suffix = ", \\" if start + 8 < len(value) else ""
        out.line(f"    {cells}{suffix}")
    highest = max((key for key in value if key != NO_KEY), default=0)
    out.line("")
    out.line(macro_line("BDCFG_KEYPAD_MAX_KEY_INDEX", highest))
    out.line(macro_line("BDCFG_KEYPAD_MASK_ARRAY_SIZE", 1))


def check_keypad(cfg: dict, errors: list[str]) -> None:
    """A 74HC165 keypad uses exactly one bound SPI bus."""
    keypad = cfg.get("keypad") or {}
    mode = keypad.get("drive_mode")
    if not isinstance(mode, str) or mode.lower() != "spi_74hc165":
        return

    buses = (cfg.get("bus") or {}).get("spi", [])
    if not isinstance(buses, list):
        return
    bindings = sum(isinstance(bus, dict) and bus.get("bind") == "keypad"
                   for bus in buses)
    if bindings != 1:
        errors.append(
            "keypad.drive_mode is 'spi_74hc165' and requires exactly one "
            'bus.spi entry with bind = "keypad" '
            f"(found {bindings})"
        )


def lines_keypad(out, held, table) -> None:
    """The keypad fields and its SPI index, PL pin and chip-count descriptor."""
    if held is None:
        return
    emit_fields(out, table.items, held, {})
    if held["drive_mode"].lower() == "spi_74hc165":
        out.line("")
        out.line(macro_line(
            "BDCFG_KEYPAD_SPI_DESC_DATA",
            "{BDCFG_KEYPAD_SPI, BDCFG_KEYPAD_PL, BDCFG_KEYPAD_SR8_CHIP_NUM}"
        ))


# ── USB ──────────────────────────────────────────────────────────────────────

def check_usb(cfg: dict, errors: list[str]) -> None:
    """A board on the ULPI PHY says so in full: the speed the PHY is there for,
    and the table that names the twelve lines it is wired with."""
    usb = cfg.get("usb") or {}
    if usb.get("hw_periph") != "ULPI":
        return

    speed = usb.get("speed")
    if speed != "high_speed":
        errors.append(
            f"usb.hw_periph is 'ULPI' but usb.speed is '{speed}': the external "
            "PHY is the high-speed path, so a board that declares it declares "
            "speed = \"high_speed\""
        )

    if not isinstance(usb.get("ulpi"), dict):
        errors.append(
            "usb.hw_periph is 'ULPI' but there is no [usb.ulpi] table: a board "
            "on the PHY names the twelve lines it is wired with — clk, stp, "
            "dir, nxt and d0..d7"
        )


# ── Buses ────────────────────────────────────────────────────────────────────


# ── Flash ────────────────────────────────────────────────────────────────────

def check_flash(cfg: dict, errors: list[str]) -> None:
    """A declared flash chip needs an SPI bus to sit on."""
    chip = (cfg.get("flash") or {}).get("chip", "none")

    # A chip the table does not name is the chip's own row to report.
    if chip not in VALID_FLASH_CHIPS or chip == "none":
        return

    if not any(s.get("bind") == "flash" for s in (cfg.get("bus") or {}).get("spi", [])):
        errors.append(
            f"flash.chip is '{chip}' but no bus.spi entry binds it. "
            f"Add a [[bus.spi]] entry with bind = \"flash\", or declare "
            f"chip = \"none\" on a board without a flash chip"
        )


def lines_flash(out, held, table) -> None:
    """The chip selection: whether the board carries one, and which."""
    chip = (held or {}).get("chip", "none")
    out.line(f"#define BDCFG_HAS_FLASH {0 if chip == 'none' else 1}")
    if chip != "none":
        out.line(flag_line(f"BDCFG_FLASH_CHIP_{FLASH_CHIP_MAP[chip]}"))


# ── Assembly ─────────────────────────────────────────────────────────────────

def assemble_header(em) -> str:
    """The header: its MCU include, then a group per table, blank-separated."""
    content = LICENSE + "\n#pragma once\n"
    content += f"\n{em.include}\n\n"

    first = True
    for group in em.groups:
        if not group:
            continue
        if not first:
            content += "\n"
        for line in group:
            content += line + "\n"
        first = False

    return content


def assemble_cmake(em, target: str) -> str:
    """board_config.cmake: the board's variables in the declaration's order."""
    lines = [f'set({name} "{value}")' for name, value in em.cmake.items()]
    lines.append(f'set(TARGET "{target}")')
    return "\n".join(lines)

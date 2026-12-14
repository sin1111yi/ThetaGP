/**
 * This file is a part of ThetaGP.
 *
 * ThetaGP is free software: you can redistribute it
 * and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * ThetaGP is distributed in the hope that it will be
 * useful, but WITHOUT ANY WARRANTY; without even the
 * implied warranty of MERCHANTABILITY or FITNESS FOR A
 * PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program.
 *
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "gamepad/gamepad_processing.h"
#include "drivers/device/analog/analog_input.h"

#include <algorithm>
#include <utility>

namespace ThetaGP::Gamepad {

namespace {

constexpr int32_t kMid = GAMEPAD_JOYSTICK_MID;

// Each configured radius is the distance to the deadzone on that axis.
bool insideDeadzone(int32_t x, int32_t y, uint16_t dx, uint16_t dy) {
  if (x < -dx || x > dx || y < -dy || y > dy) {
    return false;
  }
  if (x == 0 || y == 0) {
    return true;
  }
  const float nx = static_cast<float>(x) / dx;
  const float ny = static_cast<float>(y) / dy;
  return nx * nx + ny * ny <= 1.0f;
}

void applyStick(uint16_t &x, uint16_t &y, uint16_t dx, uint16_t dy,
                uint8_t gainX, uint8_t gainY) {
  const int32_t centeredX = x - kMid;
  const int32_t centeredY = y - kMid;
  if (insideDeadzone(centeredX, centeredY, dx, dy)) {
    x = y = kMid;
    return;
  }
  x = std::clamp<int32_t>(kMid + centeredX * gainX / 128, 0, GAMEPAD_JOYSTICK_MAX);
  y = std::clamp<int32_t>(kMid + centeredY * gainY / 128, 0, GAMEPAD_JOYSTICK_MAX);
}

uint16_t invertAxis(uint16_t value, bool invert) {
  return invert && value != kMid ? GAMEPAD_JOYSTICK_MAX - value : value;
}

} // namespace

void readAnalogInputs(GamepadRawInput &raw, const uint16_t *counts,
                      uint8_t count, const AnalogChannels &axes,
                      const Config::ConfigStore &cfg) {
  using Drivers::Device::AnalogInput;
  const auto present = [&](uint8_t index) {
    return counts && index < count && index < AnalogInput::kChannelMax &&
           counts[index] != AnalogInput::kAbsent;
  };
  const auto axis = [&](uint8_t index, int16_t offset) -> uint16_t {
    if (!present(index)) {
      return kMid;
    }
    return std::clamp<int32_t>(counts[index] + offset, 0, GAMEPAD_JOYSTICK_MAX);
  };
  raw.lx = axis(axes.lx, cfg.cal.lx_c);
  raw.ly = axis(axes.ly, cfg.cal.ly_c);
  raw.rx = axis(axes.rx, cfg.cal.rx_c);
  raw.ry = axis(axes.ry, cfg.cal.ry_c);
  raw.lt = present(axes.lt) ? counts[axes.lt] >> 8 : 0;
  raw.rt = present(axes.rt) ? counts[axes.rt] >> 8 : 0;
}

void processState(ProcessingState &state, const Config::ConfigStore &cfg) {
  auto &raw = state.raw;
  const auto &map = cfg.map;
  raw.dpad = processDpad(raw.dpad, state.memory.dpad, cfg);
  const auto mode = static_cast<Enums::DpadMode>(map.dpad);
  if (mode == Enums::DpadMode::DPAD_MODE_LEFT_ANALOG) {
    raw.lx = dpadToAnalogX(raw.dpad);
    raw.ly = dpadToAnalogY(raw.dpad);
    raw.dpad = 0;
  } else if (mode == Enums::DpadMode::DPAD_MODE_RIGHT_ANALOG) {
    raw.rx = dpadToAnalogX(raw.dpad);
    raw.ry = dpadToAnalogY(raw.dpad);
    raw.dpad = 0;
  }
  raw.buttons = (raw.buttons & ~GAMEPAD_MASK_DPAD) | raw.dpad;

  const auto &stick = cfg.stick;
  applyStick(raw.lx, raw.ly, stick.lx_dz, stick.ly_dz, stick.lx_sens, stick.ly_sens);
  applyStick(raw.rx, raw.ry, stick.rx_dz, stick.ry_dz, stick.rx_sens, stick.ry_sens);
  raw.lx = invertAxis(raw.lx, map.inv_x);
  raw.ly = invertAxis(raw.ly, map.inv_y);
  raw.rx = invertAxis(raw.rx, map.inv_rx);
  raw.ry = invertAxis(raw.ry, map.inv_ry);
  if (map.swap) {
    std::swap(raw.lx, raw.rx);
    std::swap(raw.ly, raw.ry);
  }
  if (raw.lt <= cfg.trig.lt_dz) raw.lt = 0;
  if (raw.rt <= cfg.trig.rt_dz) raw.rt = 0;
}

uint8_t processDpad(uint8_t dpad, DpadState &dpadState,
                    const Config::ConfigStore &cfg) {
  uint8_t processed =
      runSOCDCleaner(dpadState, static_cast<Enums::SOCDMode>(cfg.map.socd), dpad);
  if (cfg.map.four_way != 0) {
    processed = filterToFourWayMode(dpadState, processed);
  }

  return processed;
}

} // namespace ThetaGP::Gamepad

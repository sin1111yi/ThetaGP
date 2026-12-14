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

#include "gamepad/gamepad.h"

#include "build_info.h"
#include "gamepad/config/config_manager.h"
#include "gamepad/gamepad_processing.h"
#include "utils/log/log.h"

#include "drivers/device/keypad.h"
#include "drivers/gp_emulator/gp_emulator_manager.h"
#include <cstdint>
#include <cstring>

namespace ThetaGP::Gamepad {

using Keypad = ThetaGP::Drivers::Device::Keypad;

Gamepad::Gamepad() { setup(); }

void Gamepad::setup() {
  _processing.raw = GamepadRawInput{};
  _inputDevice = nullptr;
  _initialized = true;
  _ready = false;

  _cfg = &Config::ConfigManager::getInstance().config();
  _emulatorMgr = &Drivers::GPEmulator::GPEmulatorManager::getInstance();
}

void Gamepad::reinit() {
  _processing.memory = ProcessingMemory{};
  setup();
}

// Registers the keypad the gamepad reads.
void Gamepad::registerKeypadDevice(Device *device) {
  if (std::strcmp(device->getName(), "keypad") == 0) {
    _inputDevice = device;
    _ready = true;
  }
}

// Registers the board's analog channels.
void Gamepad::registerAnalogInput(Drivers::Device::AnalogInput *device,
                                  AnalogChannels axes) {
  _analogDevice = device;
  _axes = axes;
}

// Registers the motor that turns the wheel.
void Gamepad::registerServoMotor(Drivers::Device::ServoMotor *motor) {
  _servoMotor = motor;
}

// Reads the registered keypad into this tick's raw input.
void Gamepad::read() {
  _processing.raw = GamepadRawInput{};
  _analogChannels = 0;
  if (_analogDevice != nullptr && _analogDevice->isInitialized()) {
    const uint8_t channels = _analogDevice->channelCount();
    _analogChannels =
        channels < Drivers::Device::AnalogInput::kChannelMax
            ? channels
            : Drivers::Device::AnalogInput::kChannelMax;
    _analogDevice->read(_analogCounts);
    readAnalogInputs(_processing.raw, _analogCounts, _analogChannels, _axes,
                     *_cfg);
  }

  if (!_inputDevice || !_inputDevice->isInitialized()) {
    return;
  }

  Keypad &keypad = static_cast<Keypad &>(*_inputDevice);

  uint32_t keypadMask = keypad.getPressed();

  // Process all 32 physical keys
  for (uint8_t i = 0; i < 32; i++) {
    if (keypadMask & (1U << i)) {
      uint8_t buttonIndex = _cfg->map.btn_map[i];
      if (buttonIndex != 0xFF) {
        _processing.raw.buttons |= (1U << buttonIndex);

        // Handle D-pad (buttons 0-3) - set dpad bits directly
        if (buttonIndex < 4) {
          _processing.raw.dpad |= (1U << buttonIndex);
        }
      }
    }
  }
}

// Runs one report tick: raw input, transforms, output state.
void Gamepad::process() {
  if (!_initialized || !_ready) {
    return;
  }
  Drivers::GPEmulator::GPEmulator *driver = _emulatorMgr->getEmulator();
  if (driver == nullptr) {
    return;
  }
  read();
  processState(_processing, *_cfg);

  driver->process(this);
}

} // namespace ThetaGP::Gamepad

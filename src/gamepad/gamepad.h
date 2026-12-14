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

#pragma once

#include "BoardConfig.h"

#include "utils/time.h"
#include "utils/types.h"

#include "drivers/device/analog/analog_input.h"
#include "drivers/device/motor/servomotor.h"
#include "drivers/device/device_manager.h"
#include "drivers/gp_emulator/gp_emulator.h"
#include "drivers/gp_emulator/gp_emulator_manager.h"

#include "gamepad/config/config_store.h"
#include "gamepad/gamepad_processing.h"
#include "gamepad/gamepad_state.h"

namespace ThetaGP::Gamepad {

using Device = ThetaGP::Drivers::Device::Device;
using GPEmulatorManager = ThetaGP::Drivers::GPEmulator::GPEmulatorManager;

// Input mapping and state management. `process()` is called by the scheduler on
// every report tick.
class Gamepad {
private:
  // This tick's raw input plus the memory the configured transforms keep
  // between ticks; reinit() clears the latter.
  ProcessingState _processing{};
  // Taken in setup() and used on every tick. Points into a singleton that
  // lives as long as the firmware does, so it cannot be null while a tick
  // runs.
  const Config::ConfigStore *_cfg = nullptr;
  Device *_inputDevice = nullptr;
  // The board's analog channels, the counts they were last read into, and how
  // many of them the board wires.
  Drivers::Device::AnalogInput *_analogDevice = nullptr;
  AnalogChannels _axes{};
  uint16_t _analogCounts[Drivers::Device::AnalogInput::kChannelMax] = {};
  uint8_t _analogChannels = 0;
  // The motor that turns the wheel, absent on a board that wires none.
  Drivers::Device::ServoMotor *_servoMotor = nullptr;
  bool _initialized = false;
  bool _ready = false;
  GPEmulatorManager *_emulatorMgr = nullptr;

  void read();

  // Helper methods (GP2040-CE style)
  [[nodiscard]] inline bool __attribute__((always_inline))
  pressedButton(const uint32_t mask) const {
    return (_processing.raw.buttons & mask) == mask;
  }

  [[nodiscard]] inline bool __attribute__((always_inline))
  pressedDpad(const uint8_t mask) const {
    return (_processing.raw.dpad & mask) == mask;
  }

public:
  Gamepad();

  void setup();
  void reinit();
  void process();

  static Gamepad &getInstance() {
    static Gamepad instance;
    return instance;
  }

  // Register a keypad device
  void registerKeypadDevice(Device *device);

  // Registers the board's analog channels; a board without a sensor registers
  // none and every channel reads as absent.
  void registerAnalogInput(Drivers::Device::AnalogInput *device,
                           AnalogChannels axes = {});

  // Registers the motor that turns the wheel; a board without one registers
  // none and force feedback has nowhere to go.
  void registerServoMotor(Drivers::Device::ServoMotor *motor);
  [[nodiscard]] Drivers::Device::ServoMotor *servoMotor() const {
    return _servoMotor;
  }

  // The counts of the last report tick, in the board's wiring order and how many
  // the board wires.
  [[nodiscard]] const uint16_t *analogCounts() const { return _analogCounts; }
  [[nodiscard]] uint8_t analogChannelCount() const { return _analogChannels; }

  /* clang-format off */
  // GP2040-CE style button query methods (forced inline for performance)
  #define PRESS_FUNC_ATTR [[nodiscard]] __attribute__((always_inline)) inline

  PRESS_FUNC_ATTR bool pressedUp() const { return pressedDpad(GAMEPAD_MASK_UP); }
  PRESS_FUNC_ATTR bool pressedDown() const { return pressedDpad(GAMEPAD_MASK_DOWN); }
  PRESS_FUNC_ATTR bool pressedLeft() const { return pressedDpad(GAMEPAD_MASK_LEFT); }
  PRESS_FUNC_ATTR bool pressedRight() const { return pressedDpad(GAMEPAD_MASK_RIGHT); }
  PRESS_FUNC_ATTR bool pressedB1() const { return pressedButton(GAMEPAD_MASK_B1); }
  PRESS_FUNC_ATTR bool pressedB2() const { return pressedButton(GAMEPAD_MASK_B2); }
  PRESS_FUNC_ATTR bool pressedB3() const { return pressedButton(GAMEPAD_MASK_B3); }
  PRESS_FUNC_ATTR bool pressedB4() const { return pressedButton(GAMEPAD_MASK_B4); }
  PRESS_FUNC_ATTR bool pressedL1() const { return pressedButton(GAMEPAD_MASK_L1); }
  PRESS_FUNC_ATTR bool pressedR1() const { return pressedButton(GAMEPAD_MASK_R1); }
  PRESS_FUNC_ATTR bool pressedL2() const { return pressedButton(GAMEPAD_MASK_L2); }
  PRESS_FUNC_ATTR bool pressedR2() const { return pressedButton(GAMEPAD_MASK_R2); }
  PRESS_FUNC_ATTR bool pressedS1() const { return pressedButton(GAMEPAD_MASK_S1); }
  PRESS_FUNC_ATTR bool pressedS2() const { return pressedButton(GAMEPAD_MASK_S2); }
  PRESS_FUNC_ATTR bool pressedL3() const { return pressedButton(GAMEPAD_MASK_L3); }
  PRESS_FUNC_ATTR bool pressedR3() const { return pressedButton(GAMEPAD_MASK_R3); }
  PRESS_FUNC_ATTR bool pressedA1() const { return pressedButton(GAMEPAD_MASK_A1); }
  PRESS_FUNC_ATTR bool pressedA2() const { return pressedButton(GAMEPAD_MASK_A2); }
  PRESS_FUNC_ATTR bool pressedA3() const { return pressedButton(GAMEPAD_MASK_A3); }
  PRESS_FUNC_ATTR bool pressedA4() const { return pressedButton(GAMEPAD_MASK_A4); }
  PRESS_FUNC_ATTR bool pressedE1() const { return pressedButton(GAMEPAD_MASK_E1); }
  PRESS_FUNC_ATTR bool pressedE2() const { return pressedButton(GAMEPAD_MASK_E2); }
  PRESS_FUNC_ATTR bool pressedE3() const { return pressedButton(GAMEPAD_MASK_E3); }
  PRESS_FUNC_ATTR bool pressedE4() const { return pressedButton(GAMEPAD_MASK_E4); }
  PRESS_FUNC_ATTR bool pressedE5() const { return pressedButton(GAMEPAD_MASK_E5); }
  PRESS_FUNC_ATTR bool pressedE6() const { return pressedButton(GAMEPAD_MASK_E6); }
  PRESS_FUNC_ATTR bool pressedE7() const { return pressedButton(GAMEPAD_MASK_E7); }
  PRESS_FUNC_ATTR bool pressedE8() const { return pressedButton(GAMEPAD_MASK_E8); }
  #undef PRESS_FUNC_ATTR
  /* clang-format on */

  // Get state. The report block is read-only outside this class, so the driver
  // layer reads it through a const reference and cannot write what it reads.
  [[nodiscard]] const GamepadRawInput &getState() const {
    return _processing.raw;
  }

  // Check if ready
  [[nodiscard]] bool isReady() const { return _ready && _initialized; }
};

} // namespace ThetaGP::Gamepad

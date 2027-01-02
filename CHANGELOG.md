# Changelog

## 3.3.2 — 2027-01-02

- Fixed: destroying a connected `Hub` or `SimpleHub` could crash. The connection
  ends a little later, and a message that arrived until then was still given to
  the destroyed object.
- A `Hub` may be destroyed after `NimBLEDevice::deinit()`.

## 3.3.1 — 2027-01-02

- Fixed: remote ports selected mode 4 on every motor, also on motors with fewer
  modes. The hub rejected that (`Hub error: errorType: 6, msgType: 65`). They now
  select mode 0 on these.
- `Hub` waits 500 ms instead of 200 ms for an answer: hubs can be slower than
  that after connecting (`Request timed out`).
- `Hub` asks for the mode combinations of a port only if the port reports that it
  has any.

## 3.3.0 — 2027-01-01

- New `Lpf2::SimpleHub` (`Lpf2/SimpleHub.hpp`): high-level access to a hub or
  Powered Up remote. It connects and reconnects, finds motors, lights and
  sensors by itself and reports input through callbacks. See
  `docs/simple-hub.md`. Interface idea:
  [esp32_PoweredUp](https://github.com/lemio/esp32_PoweredUp) by Geert Roumen.
- New `Lpf2::PowerFunctions` (`Lpf2/PowerFunctions.hpp`): controls LEGO Power
  Functions IR receivers. Based on
  [Arduino-PowerFunctions](https://github.com/jurriaan/Arduino-PowerFunctions) by
  Jurriaan Pruis and its version in Legoino (MIT License, notice in the files).
  See `docs/power-functions.md`.
  `pause()` can be overridden to do something between the messages.
- Fixed: `Remote::Port::startSpeedForTime()`, `startSpeedForDegrees()` and
  `gotoAbsPosition()` left the end state out of the message, so `endState` had
  no effect and `useProfile` was sent in its place.
- Fixed: the getters of `ColorDistanceSensor` and `TechnicColorSensor` selected
  the mode again on every call, except for the color. They now do so only if the
  port does not already send that mode. `TechnicColorSensor::getAmbientLight()`
  also selects its mode again after another getter was used.
- Fixed: `Hub::setPortMode()` sent every byte of `delta` as 0 or 1, so remote
  ports ignored other deltas than 0 and 1.
- Fixed: `Remote::Port::presetEncoder()` sent a wrong highest byte for
  positions beyond about +/- 16000.
- New examples, adapted from [Legoino](https://github.com/corneliusmunz/legoino)
  (MIT License, see `examples/LEGOINO_LICENSE`): train, Technic, Boost, Duplo and
  Mario hubs, sensors, Powered Up remotes, several hubs at once, and Power
  Functions IR. The list is in `docs/getting-started.md`.
- New examples `Simple*` for `SimpleHub`, after those of esp32_PoweredUp.

## 3.2.0 — 2026-12-30

- Renamed `HubAlertType::OVER_POWER_CONITION` to `OVER_POWER_CONDITION`. The old
  spelling is gone.
- `LWPConst.hpp`: documented the values of the hub, device, property, alert,
  battery, button, colour and port number enums. The MicroPython bindings make
  their modules and documentation from these enums.

## 3.1.0 — 2026-12-06

### `Port::getActiveModes()`

New `virtual uint16_t Port::getActiveModes() const`: a bitmask of the modes
the device currently sends data for — the mode selected with `setMode()`
(or the device's default mode), or every mode of the combo selected with
`setModeCombo()`; 0 while not known. Hosts that mirror port values (the
B2OP hub's live stream) use it to know which modes' `getValue()` is current.

Every port kind implements it:

- `Local::Port` — from its own mode / combo state (the default mode picked
  after enumeration included).
- `Remote::Port`, `Virtual::Port` — recorded by successful `setMode()` /
  `setModeCombo()` calls; cleared when the device changes. A remote port
  starts at the device's default mode (selected on plug-in); a virtual port
  at its emulated device's default mode when attached.
- Subclasses use the new protected helpers `noteActiveMode()`,
  `noteActiveCombo()` and `clearActiveModes()`, whose state the base
  `getActiveModes()` returns.

## 3.0.1 — 2026-12-04

### Logging on chips without USB-Serial-JTAG

`log.cpp` no longer needs the USB-Serial-JTAG driver: on chips without it
(ESP32, ESP32-S2, ESP32-C2) `lpf2_log_printf()` falls back to `vprintf`
(the ESP-IDF console) when no `lpf2_log_set_vprintf()` hook is set, and
`lpf2_log_init()` does nothing. Chips with USB-Serial-JTAG behave as before.

## 3.0.0 — 2026-11-29

### Shared device ownership (`Port::device()`)

`Port::device()` now returns `std::shared_ptr<Device>`. The port and its
callers share ownership, so a handle can never dangle, and the handle
tracks the physical port across unplug / re-plug:

- **Unplug** → the port keeps the device, detached: `Device::_exists()`
  is `false` and every member fails silently (no-op, neutral default
  return value). `device()` returns an empty pointer meanwhile.
- **Re-plug** of a device the same factory handles (the same motor, or
  e.g. another encoder motor) → the port re-attaches the **same object**
  and re-runs its `init()`. Held handles work again without refreshing.
  Happens in `update()`, so no `device()` call is needed.
- **Another kind of device**, or the port destroyed → the device is
  removed for good (`Device::_removed()`), the protected
  `Device::_onRemoved()` hook fires once (port still alive), and
  `device()` builds a new one.

- New `Device::_exists()` / `Device::_removed()` and the
  `_onRemoved()` hook. Undo port registrations in `_onRemoved()`, not in
  the destructor (the port may be gone by then).
- Every member of `PortDevice` and all built-in devices (`BasicMotor`,
  `EncoderMotor`, `TechnicColorSensor`, `TechnicDistanceSensor`,
  `ColorDistanceSensor`, `HubLED`, `HubAccelerometer`, `HubGyroscope`)
  checks `_exists()` first. `init()` must be idempotent (re-run on each
  re-plug).
- `Port::update()` now tracks the kept device (detach / re-attach /
  remove) but still never constructs new ones; `device()` does that and
  leaves a kept device alone, so tracking (and `init()`) runs on the
  polling task only. A device-type change seen without a disconnect in
  between is handled like a re-plug.
- New protected `Port::notifyUnplugged()`: ports call it when they learn
  of an unplug / link loss. The next sync detaches the device and re-runs
  `init()` if the same kind is already back, so an unplug + re-plug
  between two `update()` calls is not missed.
- New protected `Device::_onDetached()` hook, fired on each attached →
  detached transition (not on removal).
- `Device` derives from `std::enable_shared_from_this<Device>`; a new
  device is owned by a `shared_ptr` before its first `init()`, so
  `weak_from_this()` works there.
- `Port::~Port()` removes the attached device.
- `syncDevice()` (tracking logic) is serialised by `m_syncMutex`; the
  device pointer itself by `m_deviceMutex`. Removal and release of the
  old device happen outside the pointer lock.

### Shared ports and emulated devices

Every API that hands out or stores a port or emulated device another
party also holds now uses `std::shared_ptr`, so nothing has to outlive
anything else:

- `Hub::getPort()` returns `std::shared_ptr<Port>`. A `Remote::Port` may
  outlive its `Hub`; it is then inert (members no-op, devices detached).
- `PortExpanderControl::getPort()` / `PortExpander::getPort()` (Lpf2-ext)
  return `std::shared_ptr<Port>`. Sub-ports keep only a weak reference to
  the expander and are inert once it is gone.
- `HubEmulation::attachPort()` takes `std::shared_ptr<Port>`; the built-in
  ports / devices are shared too.
- `Virtual::Port::attachDevice()` and `Local::EmulatedPort::attachDevice()`
  take `std::shared_ptr<Virtual::Device>`. Ports unhook their value
  callback from the device on detach / destruction.
- `Virtual::PortExpanderDevice::attachPort()` (Lpf2-ext) takes
  `std::shared_ptr<Port>`.

`Virtual::Port::attachDevice()` used to put the caller's `Virtual::Device`
into the port's owning device slot, so it was deleted by the port **and**
by its real owner (`HubEmulation`, MicroPython wrapper) — a double free on
detach. `device()` now returns a typed device (`HubLED`, `EncoderMotor`,
`PortExpander`, ...) resolved through the factories, like on every other
port. `attachDevice()` / `detachDevice()` act as plug / unplug for it
(attach always counts as a re-plug: same kind → same object, fresh
`init()`). `Virtual::Port::_update()` forwards to the emulated device's
`update()`.

### Devices follow BLE reconnects and port expander re-plugs

- **Remote hub**: on BLE disconnect every `Remote::Port` reports no
  device (the hub forgets its setup), so held devices detach.
  `Hub::update()` now polls the ports also while disconnected. On
  reconnect `ATTACHED_IO` re-attaches the same objects with a fresh
  `init()` and the default mode is selected again. A re-reported port
  without `DETACHED_IO` (implicit detach) also re-runs `init()`.
- **Port expander** (Lpf2-ext): unplugging the expander detaches the
  devices on its sub-ports (`_onDetached()`); re-plugging re-attaches
  them. Removing the expander for good leaves its sub-ports inert.

### Breaking changes

- `Port::device()` and `DeviceManager::device()` return
  `std::shared_ptr<Device>` instead of `Device *`.
- `Lpf2::DeviceSlot` and `Port::deviceHandle()` are removed. Hold the
  `shared_ptr` from `device()` instead and check `_exists()` /
  `_removed()` if needed.
- Unplug no longer destroys the device; re-plugging the same kind
  reuses the object. Devices must tolerate `init()` being called again.
- On a `Virtual::Port`, `device()` returns the typed device built by the
  factories, not the attached `Virtual::Device`.
- Custom `PortDevice` subclasses should start every member that touches
  `m_port` with `if (!_exists()) return ...;` and move port cleanup from
  the destructor to `_onRemoved()`.
- `Hub::getPort()` returns `std::shared_ptr<Port>` instead of `Port *`.
- `HubEmulation::attachPort()` takes `std::shared_ptr<Port>`.
- `Virtual::Port::attachDevice()` takes `std::shared_ptr<Virtual::Device>`
  instead of `Virtual::Device *`; `Local::EmulatedPort::attachDevice()`
  takes it instead of `Virtual::Device &`.
- Lpf2-ext: `PortExpander::getPort()` returns `std::shared_ptr<Port>`;
  `Virtual::PortExpanderDevice::attachPort()` takes `std::shared_ptr<Port>`;
  `PortExpander::Port`'s constructor takes `std::weak_ptr<Device>`.
- `Port::device()` no longer detaches / re-attaches a kept device; only
  `update()` (and plug-style calls like `Virtual::Port::attachDevice()`)
  do.
- `Port::swapDevice()` (protected) takes `std::shared_ptr<Device>`.

```cpp
// before
if (auto *dev = portA.device()) { ... }
auto *m = dynamic_cast<Lpf2::Devices::BasicMotorControl *>(dev);
Lpf2::Virtual::GenericDevice led(Lpf2::DeviceDescriptors::HUB_LED);
ledPort.attachDevice(&led);
emu.attachPort(Lpf2::PortNum(0), &localPort);

// after
if (auto dev = portA.device()) { ... }
auto *m = dynamic_cast<Lpf2::Devices::BasicMotorControl *>(dev.get());
auto led = std::make_shared<Lpf2::Virtual::GenericDevice>(Lpf2::DeviceDescriptors::HUB_LED);
ledPort.attachDevice(led);
emu.attachPort(Lpf2::PortNum(0), localPort); // std::shared_ptr<Lpf2::Port>
```

## 2.8.1 — 2026-10-03

### Thread-safe value-change callback (`Port`)

`setValueChangeCallback` and `fireValueChangeCallback` now hold
`m_callbackMutex` around the callback pointer access, preventing a
data race when the callback is replaced from one thread while the port
fires it from another.

- `m_callbackMutex` is a `Lpf2::Utils::Mutex` (FreeRTOS `SemaphoreHandle_t`
  or no-op on bare-metal); initialised with `LPF2_MUTEX_CREATE()` under
  `LPF2_USE_FREERTOS`.
- Null-check moved inside the lock in `fireValueChangeCallback` so the
  guard and the call are atomic.
- `setValueChangeCallback` moved out of the header into `Port.cpp` to
  keep the lock scope out of inline code.

## 2.8.0 — 2026-10-01

### `Local::Port::getIO()` — expose IO reference

`Local::Port` gains a public accessor:

```cpp
IO& getIO();
```

Returns the `IO` object that owns the port's UART and PWM. Needed by
bindings that borrow the UART for a slave (`EmulatedPort`) after
disabling the port's own scanning.

### UART protocol fixes

- **Master break-condition detection:** `PortAnalog` now tries UART
  fast-init first when `ch0 ≥ 3V + ch1 ≈ 0V` (break condition).
  Falls back to `TRAIN_MOTOR` only after the 300 ms fast-init window
  expires. Analog cycles reduced to 5 samples (25 ms) for faster
  response.
- **Universal 300 ms UART timeout:** `STATUS_SPEED_CHANGE` now falls
  back to analog scan after 300 ms regardless of how it was entered,
  not only from the break-condition path.
- **Correct ACK after speed change:** `STATUS_SPEED` now sends ACK
  (0x04) instead of NACK (0x02) when confirming the host's speed
  change.
- **Early ACK from descriptor registry:** When a matching
  `DeviceDescriptor` is found in `CMD_TYPE`, the hub skips the full
  INFO sequence and jumps straight to `STATUS_ACK_SENDING`, cutting
  enumeration time for known device types to near-zero.

### `EmulatedPort` protocol fixes

- `reset()` now starts in `DETECTING_HOST` (holds TX low) instead of
  jumping directly to `SENDING_INFO`, so a real LPF2 hub can perform
  the `CMD_SPEED` handshake.
- `CMD_SPEED` handler resets all info-sequence counters
  (`m_infoNum`, `m_infoSubNum`, `m_infoState`) so the device always
  starts from `CMD_TYPE` after a speed negotiation.
- Mode info is now sent in descending order (N-1 … 0) as required by
  the LPF2 spec.
- `INFO_FORMAT` is now the final per-mode message; `INFO_MODE_COMBOS`
  follows FORMAT on mode 0 only.

### `EmulatedPort` slow-enumeration helper

- Default detection baud is **115200** (was always the runtime default;
  the doc note "starts at 2400" was wrong).
- `WAITING_FOR_HOST` no longer times out — waits indefinitely for
  `CMD_SPEED`. Use `setSlowEnumeration(true)` for EV3 hosts.
- New `setSlowEnumeration(bool slow)` — call before `init()` to go
  directly to 2400 baud EV3 mode without waiting.
- New `isSlowEnumeration() const`.

### `EmulatedPort`: fix premature `SENDING_DATA` on baud-change ACK

- `parseMessage` no longer transitions to `SENDING_DATA` when a
  `BYTE_ACK` arrives during `SENDING_INFO`. The master's ACK confirming
  the `CMD_SPEED` baud negotiation was being mishandled, causing the
  INFO exchange to abort early and triggering a ~1 s re-enumeration
  loop when a port expander device was attached.

## 2.7.0 — 2026-09-06

### Optional BLE stack ownership in `HubEmulation`

`HubEmulation` now accepts an optional `ownsBleStack` constructor parameter:

```cpp
HubEmulation(std::string hubName, HubType hubType, bool ownsBleStack = true);
```

Pass `false` when the NimBLE stack is managed externally (e.g. shared with a
MicroPython `bluetooth` module). When `ownsBleStack` is `false`, `start()` skips
NimBLE init and `stop()` skips `nimble_port_stop` / `nimble_port_deinit`, so the
two users coexist without double-init or early teardown.

The hub device name is now set in the BLE advertisement at init time rather than
being left to the default.

### Weak BLE chain hooks

Three `extern "C" __attribute__((weak))` hooks let an external BLE module observe
NimBLE server events without patching `HubEmulation`:

- `lpf2_chain_on_connect(conn_handle, addr_type, addr[6])`
- `lpf2_chain_on_disconnect(conn_handle, addr_type, addr[6])`
- `lpf2_chain_on_mtu_change(conn_handle, mtu)`

If absent the linker resolves them as no-ops.

### Port disable API

`Port` now has a pause/resume mechanism that stops `update()` polling without
destroying the device wrapper:

- `port.disable(bool disable = true)` — pause or resume; fires `_onDisable(bool)` only on transition.
- `port.isDisabled() const` — query current state.
- `Port::_onDisable(bool)` — virtual hook for subclasses to release / reacquire transport resources (e.g. UART deinit/init).

### EV3 motor support via `forceDeviceType`

`Local::Port` gains two new methods for devices that skip the LPF2 handshake
(EV3 motors, bare PWM outputs):

- `port.forceDeviceType(DeviceType type)` — disables UART detection and fixes the
  reported device type. If a descriptor is registered for `type`, mode/combo data
  is populated via `setFromDesc()` so motor commands (`setPower`, `startPower`,
  etc.) work immediately.
- `port.enable()` — convenience wrapper for `disable(false)`; restores normal UART
  detection.

New `DeviceType` constants for EV3 motors added to `LWPConst.hpp`.

### BLE characteristic discovery cleanup

SPIKE Prime hub handling removed from the BLE characteristic discovery path.
Discovery now targets Control+/Technic hub characteristics only.

### Logging output redirect

`lpf2_log_set_vprintf(vprintf_like_fn)` added to `include/Lpf2/log/log.h`.
Pass a custom `vprintf`-compatible function to redirect log output (e.g. into
MicroPython's USB CDC path). Pass `nullptr` to restore the default `vprintf`.

---

## 2.6.1 — 2026-07-13

### New device: `Lpf2::Devices::ColorDistanceSensor`

Full driver for the LEGO Color & Distance Sensor (device type 37):

- `getColorIdx()` — detected color as `ColorIDX`.
- `getDistance()` — proximity reading (0.0–1.0).
- `getReflectedLight()` — reflected light percentage.
- `getAmbientLight()` — ambient light percentage.
- `getRgb(r, g, b)` — raw RGB channels.
- `setIrTx(value)` — write IR TX pattern.
- `setLedColor(color)` — set the sensor's built-in LED.
- `setMode(modeNum, delta)` — switch single mode; returns the mode number set.
- Mode constants: `MODE_COLOR`, `MODE_DIST`, `MODE_REFLT`, `MODE_AMBI`,
  `MODE_LED`, `MODE_RGB`, `MODE_IR`.

### Extended `Lpf2::Devices::ColorSensor`

- `getAmbientLight()` — ambient light reading.
- `getReflectivity()` — reflected light percentage.
- `getRGB(r, g, b)` — raw RGB channels.
- `setMode(modeNum, delta)` — single-mode selection.

### `setMode` / `setModeCombo` return values

`setMode()` and `setModeCombo()` on both `ColorDistanceSensor` and `ColorSensor`
now return the mode number that was applied (`int`), matching the pattern
established by `TechnicColorSensor`.

### Remote port timing fix

`Hub::writeValue` now forces an immediate flush on remote ports so commands
reach the connected hub without waiting for the next scheduled update cycle.

### BLE null-pointer safety

`BLEAddress` and `BLERemoteCharacteristic` member pointers in `Hub` are now
initialised to `nullptr`, preventing potential use-before-init crashes during
early disconnect handling.

---

## 2.6.0 — 2026-07-09

Added new devices under `Lpf2::Devices` namespace:

- `Lpf2::Devices::HubLed` — a device that controls the hub's LED, allowing users to set the LED color.
- `Lpf2::Devices::HubAccelerometer` — a device that provides access to the hub's accelerometer, allowing users to read acceleration data.
- `Lpf2::Devices::HubGyroscope` — a device that provides access to the hub's gyroscope, allowing users to read angular velocity data.

Updated `Lpf2::Devices::TechnicColorSensor` with new methods:

- `getReflectivity()` — get reflected light percentage (mode 1 = REFLT, 0-100 PCT).
- `getRGB(uint16_t &r, uint16_t &g, uint16_t &b, uint16_t &i)` — get raw RGB channels and intensity (mode 5 = RGB I).
- `getHSV(uint16_t &h, uint16_t &s, uint16_t &v)` — get HSV readings (mode 6 = HSV; H 0-360, S 0-100, V 0-360).
- `setLight(uint8_t l1, uint8_t l2, uint8_t l3)` — set the on-board light channels (mode 3 = LIGHT; 0-100 PCT each).

## 2.5.3 — 2026-07-06

Fixed the `CMD_EXT_MODE` bug in `Local::PortParser`

## 2.5.2 — 2026-07-06

Fixed the `CMD_EXT_MODE` bug in `Local::EmulatedPort` and
`Local::PortWriter` where the flag was not being reset after sending the
extended mode message, causing the next mode to always be treated as
extended.

## 2.5.1 — 2026-07-06

Fix mode selection: Do not send `CMD_EXT_MODE`, just send the mode number
as is. The `CMD_EXT_MODE` is only used in data messages.

## 2.5.0 — 2026-06-28

Added a new `getSpeed()` and `getAbsPosition()` method to the
`EncoderMotorControl` interface, allowing users to retrieve the speed and
position measured by the encoder.

## 2.4.3 — 2026-06-26

Fixed LWP commands to use the correct subcommand byte in `Remote::Port`.

## 2.4.2 — 2026-06-26

Added default arguments to the motor control methods in `Port`.

## 2.4.1 — 2026-06-26

Fixed build errors in Battery.cpp when building with the Arduino framework
by adding an arduino framewrk variant of the implementation.

Also fixed Utils::map() to include the implementation.

## 2.4.0 — 2026-06-26

- Motor PID for local encoder motors rewritten as pct-domain control
  with per-motor tuning. Replaces the single shared `kp/ki/kd` set with
  a `MotorSettings` table in `lib/Lpf2/src/Lpf2/Local/PortPID.cpp`,
  one entry per `DeviceType`.
- SPEED mode uses the motor's self-reported speed (mode 1, `% of rated`)
  as feedback, eliminating the rated-max-speed scaling mismatch that
  caused oscillation around setpoint.
- POSITION/HOLD share a trapezoidal-decel ramp + pct-domain PD with
  stiction-kick + kinetic-floor friction compensation, so the motor
  clears static friction cleanly without integrator wind-up.
- `startSpeed(0)` now routes to `BrakingStyle::HOLD` instead of running
  an active 0-target speed loop.
- New top-level `Lpf2::Battery` API
  (`lib/Lpf2/include/Lpf2/Battery.hpp`) — single source of truth for
  battery voltage. Defaults to 9000 mV. Supports manual updates via
  `setCurrentVoltage()` or an optional ESP-IDF ADC reader with
  voltage-divider config (`setupAdcDivider` + periodic
  `readBatteryVoltage()`). Percent mapping pluggable; default is linear
  with V_min cutoff.
- `PortPID` applies an over-voltage cap derived from
  `Battery::getCurrentVoltage()` so the motor never sees above its
  nameplate `max_voltage_mv` on an over-spec supply.

### New files

- `lib/Lpf2/include/Lpf2/Battery.hpp`,
  `lib/Lpf2/src/Lpf2/Battery.cpp` — battery API + ADC reader.
- `lib/Lpf2/docs/motor-tuning.md` — per-motor calibration procedure,
  field reference, and battery-integration guide.

### Migration

Battery integration is optional; existing code keeps working with the
default 9000 mV. To enable live tracking:

```cpp
#include "Lpf2/Battery.hpp"

// Manual updates from your own ADC code:
Lpf2::Battery::setCurrentVoltage(read_mv());

// Or use the built-in ADC + divider reader:
Lpf2::Battery::AdcConfig cfg{
    .adc_channel    = ADC_CHANNEL_0,
    .adc_unit       = 1,
    .r_top_ohms     = 10000.0f,
    .r_bottom_ohms  = 4700.0f,
};
Lpf2::Battery::setupAdcDivider(cfg);
// then periodically:
Lpf2::Battery::readBatteryVoltage();
```

## 2.3.0 — 2026-06-23

- `Port` now owns and manages its attached `Device` directly. Call
  `port.init()` once, then `port.update()` in your loop, then
  `port.device()` to get the current device — no more separate
  `DeviceManager`.
- Handed-out `Device*` pointers are now safely invalidated when the
  port swaps devices (e.g. unplug + plug different type). The old
  device is freed and any stale handle stored by the caller is reported
  via a generation counter on the new `DeviceSlot`, rather than
  dangling.

### Breaking changes

Despite the minor version bump, this release changes behavior that
existing callers may rely on:

- `Lpf2::DeviceManager` no longer owns the device. It is now a
  `[[deprecated]]` thin wrapper that forwards `init/update/device` to
  the underlying `Port`. Existing code keeps compiling and working but
  the class will be removed in a future release.
- `DeviceManager::device()` previously returned a raw pointer that
  could dangle after `update()`. It now returns the slot-managed
  pointer — callers that stored the old raw pointer across an
  `update()` should re-fetch via `port.device()`.

```cpp
// before
Lpf2::DeviceManager dm(portA);
dm.init();
dm.update();
auto* dev = dm.device();

// after
portA.init();
portA.update();
auto* dev = portA.device();
```

### Internal

- New `Lpf2::DeviceSlot { Device* ptr; uint32_t gen; }` handle, shared
  between port and device consumers. Underlying device storage is
  `std::unique_ptr<Device>` on the port. `Port::swapDevice()` nulls the
  current ptr, deletes the old device, installs the new one, and bumps
  `gen` so consumers caching the previous generation can detect the
  change.
- `Port::manageDevice()` carries the factory-resolution loop that used
  to live in `DeviceManager::attachViaFactory()`.

## 2.2.0 — 2026-06-16

- Combined-mode support across Hub and Port: combo pairs setup,
  `sendCombinedModeFormat`, `CMD_WRITE` with combined-mode flag and
  pair count, active combo selection logic.
- `Hub::combinedMode` setup API and `Hub::waitPending` for handling
  request timeouts.
- Logging: explicit `log` init in setup paths; safer serial writes;
  mutex hardening in `lpf2_log_printf`.
- Motor: position handling and PID parameters tuned for accuracy;
  speed/position commands deduplicated to avoid redundant updates.
- Bit-pointer handling added for mode/dataset pairs when building
  messages.
- Arduino serial preprocessor guard corrected.

## 2.1.9 — 2026-06-02

- Fix payload index usage in `PortParser` and `HubEmulation`.
- Remove leftover `setPower` from `Virtual::Device`.

## 2.1.8 — 2026-05-10

- Remove unused/leftover method from `Virtual::Device`.

## 2.1.7 — 2026-05-10

- Trivial fixes to data writing path (follow-up to 2.1.6).

## 2.1.6 — 2026-05-10

- `Local::Port` now uses the `Writer` class to send data messages.

## 2.1.5 — 2026-05-10

- Fix binding for value-change callback in `EmulatedPort` and `Port`.

## 2.1.4 — 2026-05-10

- Rename `poll` → `update` across device classes.

## 2.1.3 — 2026-05-10

- Add value-change callback functionality to devices.

## 2.1.2 — 2026-05-09

- Fix encoder-motor factory name.

## 2.1.1 — 2026-05-09

- Split README into focused `docs/` files; update architecture docs.
- Local emulated devices feature merged.
- Example updated to current API.

## 2.1.0 — 2026-05-09

- New `EmulatedPort` class with host-connection check, message
  handling, `discardRxFiFo` / `clearBuf` helpers, device version
  handling.
- Major device-architecture refactor; motor control enhancements;
  built-in PID implementation; updated motor control parameters and
  logging.
- Descriptor library updated: new fields, corrected values, missing
  descriptors added, correct flags.
- More robust UART detection.

## 2.0.13 — 2026-05-06

- Arduino-core compatibility via `LPF2_USE_ARDUINO_SERIAL` flag.

## 2.0.12 — 2026-04-08

- Basic port class exposes its members to `HubEmulation`.

## 2.0.11 — 2026-04-07

- Add default initializers to `Lpf2::Version`.

## 2.0.10 — 2026-04-07

- HubEmulation: add disconnect support; `stop()` deinits NimBLE stack;
  `end` → `stop` rename; non-blocking message loop; null check and
  task cleanup in `msgTask`; consistent member naming across
  `HubEmulation` and `Port`; `m_modes` → `m_modeCount`; built-in
  devices default off; `update` called in message loop.
- Spelling fix: `capabilities` (was misspelled in multiple places).
- Rename functions to more meaningful names.
- Runtime log-level support.
- UART interface: add `read` method; improved serial data handling
  and logging; adjusted message length in port input format handling.
- Remove `Arduino.h` dependency.
- Consistent data types; default initializations.

## 2.0.9 — 2026-03-31

- Rename `writeValue` → `writeResponse`; add 10 ms delay to avoid
  overloading the client.
- README: PlatformIO registry badge.

## 2.0.8 — 2026-03-29

- Fix output command feedback.
- Map raw speed 127 to 0.
- Add missing include.
- Copyright and licensing notices added to source files.
- README: note on local port requirements.

## 2.0.7 — 2026-03-07

- Version bump only (release/packaging).

## 2.0.6 — 2026-03-05

- HubEmulation: non-blocking message callback; refactor to use
  `LPF2_GET_TIME()` for time measurements; consistent device
  descriptor names; improved logging.

## 2.0.5 — 2026-02-22

- Version bump only (release/packaging).

## 2.0.4 — 2026-02-22

- Fix info phase.
- `deviceDataReceived` flag added; updated handling in `Port` classes.
- README clarifications.

## 2.0.3 — 2026-02-21

- Refactor `Port` and `Parser` initialization.

## 2.0.2 — 2026-02-21

- `Local::Port` / `Remote::Port`: Ctrl+C restart feature.
- `HubEmulation` MAC address handling improvements.
- Switch metadata from `library.json` to `library.properties` for
  PlatformIO + Arduino compatibility.

## 2.0.1 — 2026-02-15

- Finish file moves from the library-restructure.
- Add `CODEOWNERS`.
- README disclaimers.

## 2.0.0 — 2026-02-15

- **Breaking:** code moved into namespaces (`Lpf2::…`) — public API
  symbols change, hence the major bump.
- Library structure reorganised; includes updated.

## 1.0.2 — 2026-02-15

- Description update; metadata-only release.

## 1.0.1 — 2026-02-15

- New `EmulatedHub` example; improved advertisement-data logging.
- Fix `onDisconnect`; example sets hub LED green after connect.
- Motor control refactor with new functionality.
- Header rename `.h` → `.hpp`.
- Credit fixes; `.gitignore` updated to exclude `Lpf2*.tar.gz`.
- `library.json` keywords enhanced.

## 1.0.0 — 2026-02-07

- Initial release: first tagged version with examples.

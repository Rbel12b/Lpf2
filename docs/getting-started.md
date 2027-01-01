# Getting Started

## Installation

Install from the PlatformIO registry:

```ini
lib_deps = rbel12b/Lpf2
```

Or add the git URL directly:

```ini
lib_deps = https://github.com/Rbel12b/Lpf2.git
```

## Recommended Build Flags (ESP32-S3)

```ini
; Tested platform commit — stable at time of writing
platform = https://github.com/platformio/platform-espressif32.git#3c076807e1f55b90799b50b946e76a0508e97778
board = esp32-s3-devkitc-1

build_flags =
    -std=gnu++2a

    ; Silence ESP-IDF core logs so UART0 is usable for LPF2 without interference
    -DCORE_DEBUG_LEVEL=0

    ; Library log level: 0=none 1=error 2=warn 3=info 4=debug
    -DLPF2_LOG_LEVEL=4

    ; Route logs to USB CDC instead of UART0
    -DARDUINO_USB_CDC_ON_BOOT=1
    -DCONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=1
    -DCONFIG_ARDUHAL_LOG_COLORS=1

    -DBOARD_HAS_PSRAM=1
    -DCONFIG_SPIRAM_USE=1
    -mfix-esp32-psram-cache-issue

build_unflags = -std=gnu++11

board_build.arduino.memory_type = qio_opi
board_build.psram_type = opi
```

Adjust `board_build.arduino.memory_type` and `board_build.psram_type` for your specific board variant.

## Required Startup Calls

Call these once before using any port or device:

```cpp
// Cache built-in device descriptors — skips slow UART enumeration for known devices
Lpf2::DeviceDescRegistry::registerDefault();

// Register built-in device factories — required for Port::device() to construct devices
Lpf2::DeviceRegistry::registerDefault();
```

## Examples

| Example | Description |
| --- | --- |
| `LocalPort` | Read a sensor / drive a motor over a physical UART port |
| `RemotePort` | Control a device attached to a LEGO Hub over BLE |
| `RemotePortRtti` | Control a device attached to a LEGO Hub over BLE (Uses `dynamic_cast` instead of capability interface) |
| `EmulatedHub` | Emulate a LEGO Hub that another controller connects to |

Adapted from the examples of [Legoino](https://github.com/corneliusmunz/legoino)
(MIT, see `examples/LEGOINO_LICENSE`):

| Example | Description |
| --- | --- |
| `TrainHub` | Powered Up hub: drive a train motor, set the LED and the hub name |
| `ControlPlusHub` | Technic hub: run a motor with regulated speed |
| `ControlPlusHubAbsolute` | Technic hub: steering with calibration and absolute positions |
| `Boost` | Move Hub: drive a model around the Boost map, switch the hub off |
| `ColorSensor` | Show the color seen by a Boost color & distance sensor on the hub LED |
| `DistanceSensor` | Show the distance measured by the same sensor on the hub LED |
| `RotationSensor` | Read the position of a motor, reset it with the hub button |
| `TrainColor` | Train that reacts to colored tiles and the hub button |
| `MoveHubDeviceInfo` | Read hub properties, voltage, current and tilt |
| `Mario` | Read the sensors of LEGO Super Mario |
| `DuploTrainBase` | Duplo train: speedometer, color sensor, sounds |
| `PoweredUpRemote` | Control a train with a Powered Up remote |
| `PoweredUpRemoteBoost` | Control the Boost model Vernie with a Powered Up remote |
| `TwoTrainHubs` | Two trains, chosen by Bluetooth address, and one remote |
| `MultipleTrainHubs` | Four connections at once (needs `-DCONFIG_BT_NIMBLE_MAX_CONNECTIONS=4`) |
| `EmulatedTrainHub` | Emulate a train hub that controls Power Functions motors over IR |
| `PowerFunctions` | Send Power Functions IR commands with `Lpf2::PowerFunctions` |

With the high-level class [`SimpleHub`](simple-hub.md), after the examples of
[esp32_PoweredUp](https://github.com/lemio/esp32_PoweredUp):

| Example | Description |
| --- | --- |
| `SimpleButtonMotor` | Run a motor with the button of the ESP32 board |
| `SimpleSensorMotor` | Distance sensor sets motor speed and LED color |
| `SimpleTrainHub` | Drive a train back and forth, print the tilt angles |
| `SimpleMultiSensor` | Several sensors on one hub |
| `SimpleTrainRemote` | Control a train with a remote, with a NeoPixel speed gauge |
| `SimpleWifiControl` | Control a motor from a web page |
| `SimpleAnalogThrottle` | Potentiometer as throttle of a train |

Open the library in VS Code and select the example's PlatformIO environment to build.

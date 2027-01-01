# Remote Port (Hub-connected Device)

For simple programs, see the high-level class [`SimpleHub`](simple-hub.md).

`Remote::Port` proxies a device attached to a LEGO Hub over BLE.

## Connecting to a hub

```cpp
#include "Lpf2/Hub.hpp"

Lpf2::Hub hub;

void loop()
{
    vTaskDelay(1);

    if (!hub.isConnected() && !hub.isConnecting())
    {
        hub.init();
        vTaskDelay(500);
    }

    if (hub.isConnecting())
    {
        hub.connectHub();
        if (hub.isConnected())
            Serial.println("Connected");
    }

    if (hub.isConnected())
    {
        // use hub ports here
    }
}
```

### Several hubs

All `Hub` objects share one BLE scan, and `init()` redirects it: let one hub
search at a time, and compare `getHubType()` before `connectHub()` (or pass an
address to `init()`). See `examples/PoweredUpRemote/` and
`examples/TwoTrainHubs/`. NimBLE allows 3 connections unless
`CONFIG_BT_NIMBLE_MAX_CONNECTIONS` is raised.

## Using a port

```cpp
// Get port A from a Technic Hub (shared: keep the handle as long as you like)
std::shared_ptr<Lpf2::Port> portA = hub.getPort(Lpf2::PortNum(Lpf2::ControlPlusHubPort::A));

if (portA->getDeviceType() == Lpf2::DeviceType::TECHNIC_COLOR_SENSOR)
{
    portA->setMode(0);                        // call once after device connects
    Serial.println(portA->getValue(0, 0));    // color index
}

if (portA->getDeviceType() == Lpf2::DeviceType::TECHNIC_LARGE_LINEAR_MOTOR)
{
    portA->startSpeed(50, 100);
}
```

## Typed device access on a remote port

```cpp
if (auto dev = portA->device())
{
    if (auto *sensor = static_cast<Lpf2::Devices::TechnicColorSensorControl *>(
            dev->getCapability(Lpf2::Devices::TechnicColorSensor::CAP)))
    {
        Serial.println(sensor->getColorIdx());
    }
}
```

See [device-manager.md](device-manager.md) for the capability API and the
Port-owned device lifetime model.

## Disconnect, reconnect and lifetime

`Hub::update()` polls every remote port, also while the BLE link is down.

- **BLE disconnect**: the hub forgets its port setup, so every port reports
  no device and the devices held from `device()` detach (`_exists()` false,
  members no-op).
- **Reconnect**: when the hub re-reports a device of the same kind
  (`ATTACHED_IO`), the port re-attaches the **same** device object and
  re-runs its `init()` (e.g. sensor modes are selected again). A held
  handle needs no refresh. The same happens on a `DETACHED_IO` /
  `ATTACHED_IO` pair, and when the hub re-reports a port without a
  `DETACHED_IO` in between.
- **Hub destroyed**: `getPort()` hands out `std::shared_ptr`s, so a port
  may outlive its `Hub`. It is then inert: every member no-ops, it reports
  no device, and its devices stay detached.

### Alternative: RTTI / `dynamic_cast`

If your build enables RTTI (`-frtti`), you can skip the capability lookup and
cast directly to a control interface. See
[device-manager.md](device-manager.md#alternative-typed-access-via-rtti) for the
build setup and tradeoffs.

```cpp
portA.update();

if (auto dev = portA.device())
{
    if (auto *sensor = dynamic_cast<Lpf2::Devices::TechnicColorSensorControl *>(dev.get()))
    {
        Serial.println(sensor->getColorIdx());
    }
    else if (auto *motor = dynamic_cast<Lpf2::Devices::EncoderMotorControl *>(dev.get()))
    {
        motor->startSpeed(50);
    }
    else if (auto *motor = dynamic_cast<Lpf2::Devices::BasicMotorControl *>(dev.get()))
    {
        motor->setSpeed(50);
    }
}
```

Full example: `examples/RemotePortRtti/`. PlatformIO env
`esp32_remote_port_rtti` already sets the required build flags.

## Hub emulation

See `HubEmulation.hpp` and the `EmulatedHub` example. Emulation uses `Virtual::Port` internally.

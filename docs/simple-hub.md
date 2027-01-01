# Simple Hub

`Lpf2::SimpleHub` wraps a [`Hub`](remote-port.md) for programs that only want to
run motors and react to sensors and buttons:

```cpp
#include <Arduino.h>
#include "Lpf2/SimpleHub.hpp"

Lpf2::SimpleHub hub;
Lpf2::SimpleHub remote(Lpf2::HubType::POWERED_UP_REMOTE);

void setup()
{
    auto &buttons = remote.remoteButtons(Lpf2::PoweredUpRemoteHubPort::LEFT);
    buttons.up.onPressed([]() { hub.setMotor(50); });
    buttons.stop.onPressed([]() { hub.setMotor(0); });
}

void loop()
{
    hub.update();
    remote.update();
    vTaskDelay(1);
}
```

No `registerDefault()` calls are needed.

## Connection

The constructor takes the type of the hub (default: any hub, but no remote) and
optionally its Bluetooth address. `update()` searches for the hub, connects, and
reconnects after a lost connection. Several `SimpleHub`s take turns with the
BLE scan, so the hubs can be switched on in any order. NimBLE allows 3
connections unless `CONFIG_BT_NIMBLE_MAX_CONNECTIONS` is raised.

`connect(timeoutMs)` waits for the connection; `wait(ms)` is a delay that keeps
calling `update()`. Both service only their own hub.

## Outputs

`setMotor(power)`, `setLight(brightness)`, `setLedColor(color)` and
`setLedRgb(r, g, b)` set a state: it is sent when it changes, and again when the
device is plugged in or the hub reconnects. They may be called in every loop,
and before the hub is connected.

**A motor therefore starts again after a reconnect** if its last power was not 0.
To prevent that, call `setMotor(0)` while `isConnected()` is false.

Without a port, the first matching device on the ports A to D is used.
`setMotor(port, power)` names one. Use one or the other form for a motor, not both.

## Inputs

| Member | Called |
| --- | --- |
| `onButtonPressed` / `onButtonReleased` | button on the hub |
| `onDistanceChanged` | WeDo 2.0 motion sensor, Boost color & distance sensor: 0 to 10 |
| `onTiltChanged` | WeDo 2.0 tilt sensor, tilt sensor in the Move Hub: degrees |
| `remoteButtons(side).up / .stop / .down` | `onPressed(callback, repeatMs)`, `onReleased(callback)` |

`update()` makes the callbacks, never the Bluetooth task. Sensors report their
first value after they were plugged in, then every change.

## Limits

- WeDo 2.0 *hubs* use another protocol and are not supported. WeDo 2.0 sensors
  and motors work on Powered Up hubs.
- For speed regulation, positions and other sensors use `hub.hub()`, the wrapped
  `Hub`. Do not select other modes on ports this class uses.

Examples: the `Simple*` folders in `examples/`.

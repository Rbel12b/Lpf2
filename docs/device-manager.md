# Devices on a Port

> Since **v2.3.0**, `Port` owns and manages its connected `Device` directly.
> The previous `Lpf2::DeviceManager` class is now a deprecated thin wrapper
> that forwards to the underlying port.
>
> Since **v3.0.0**, `Port::device()` returns `std::shared_ptr<Device>` that
> keeps tracking the port across unplug / re-plug, and turns into a silent
> no-op instead of a dangling pointer while nothing (or another kind of
> device) is plugged in (see [Device lifetime](#device-lifetime--invalidation)).

A `Port` automatically constructs the right typed `Device` when one is
connected, using the registered `DeviceFactory` instances.

## Setup

```cpp
Lpf2::DeviceRegistry::registerDefault(); // once at startup
port.init();                              // once per port, before update() loop
```

## Basic usage

```cpp
void loop()
{
    port.update(); // polls transport; updates the attached device if present

    if (auto dev = port.device()) // std::shared_ptr<Device>; attaches via factory on first call after connect
    {
        // a device is connected and constructed
    }
}
```

`port.update()` polls the underlying transport and forwards `update()` to
the currently attached device. `port.device()` lazily attaches a typed
device the first time it is called after a connect — subsequent calls
return the same instance until the device is unplugged or replaced.

## Pausing a port

`port.disable()` makes `update()` a no-op until `port.disable(false)` is
called. Use this to hand the underlying transport to another task
(e.g. reprogramming a device over the same UART) without destroying the
port or its device wrapper:

```cpp
port.disable();          // update() loops become no-ops
// ... do other work with the transport ...
port.disable(false);     // resume polling
```

`port.isDisabled()` returns the current state.

Subclasses can override the protected `_onDisable(bool disabled)` hook
to release or reacquire transport resources on the transition (e.g. a
`Local::Port` deinit-ing its UART while paused). The hook fires only on
state changes.

## Device lifetime & invalidation

The port and its callers share ownership of the device:
`Port::device()` returns a `std::shared_ptr<Device>`. You may keep it as
long as you like — the object never dangles, and it follows the physical
port:

| Event | Device object | `_exists()` | `_removed()` |
| --- | --- | --- | --- |
| Unplug (`isDeviceConnected()` false, or type unknown) | kept by the port, detached | `false` | `false` |
| Re-plug, same factory matches (same motor, another encoder motor, ...) | **same object** re-attached, `init()` re-run | `true` | `false` |
| Type change without unplug, same factory | same object, `init()` re-run | `true` | `false` |
| Unplug reported by the port (`notifyUnplugged()`: remote `DETACHED_IO` / BLE disconnect, expander sub-port detach, virtual attach / detach), even if the device is back before the next `update()` | detached, then re-attached with `init()` re-run if a device of the same kind is back | — | `false` |
| Parent unplugged (port expander unplugged, BLE link to a remote hub lost) | devices on its ports detach | `false` | `false` |
| Another kind of device plugged in | removed; `device()` builds a new one | `false` | `true` |
| Port destroyed | removed | `false` | `true` |

`update()` performs the detach / re-attach / remove steps on every tick,
so a held handle comes back to life on re-plug without calling `device()`
again. `update()` never constructs a new device; `device()` does that
lazily and leaves a kept device alone (tracking runs on the polling task
only, so `init()` and the hooks never race with the port's data
handling). While detached, `device()` returns an empty pointer.

Devices are always owned through `std::shared_ptr` and derive from
`std::enable_shared_from_this<Device>`, so `weak_from_this()` /
`shared_from_this()` work from `init()` on (a port expander gives its
sub-ports a weak reference to itself this way).

On removal the port drops its own reference, fires the protected
`Device::_onRemoved()` hook once (the port is still alive at that point),
and the object is freed once the last caller lets go of it. A removed
device never becomes live again. On a plain unplug the port fires the
protected `Device::_onDetached()` hook instead (once per attached →
detached transition).

Every member of a port-backed device starts with an `_exists()` check and
**fails silently** while it is `false`: setters/commands do nothing,
getters return a neutral default (`0`, `UNKNOWNDEVICE`, empty mode list,
`ColorIDX::NONE`, error code `1` from `writeData`/`setMode`). A handle
therefore never touches an empty port or a device of another kind.

```cpp
auto motor = port.device();      // keep it around
// ... motor unplugged ...
motor->startPower(50);           // no-op: motor->_exists() == false
// ... same motor (or another encoder motor) plugged back in, port.update() runs ...
motor->startPower(50);           // runs again — same object
// ... colour sensor plugged in instead ...
motor->_removed();               // true: get the sensor with port.device()
```

`syncDevice()` (the tracking logic behind `update()` / `device()`) is
serialised by a per-port mutex, and the device pointer by another, so the
handle can be fetched from one task while another task polls the port.

### Rules for port implementations

- Call the protected `notifyUnplugged()` wherever the port learns of an
  unplug or link loss. The next `syncDevice()` then detaches the kept
  device, and re-runs its `init()` if a device of the same kind is
  already back — so an unplug and re-plug that both land between two
  `update()` calls are not missed.
- Ports handed out by a parent object (`Hub::getPort()`,
  `PortExpander::getPort()`) are `std::shared_ptr`s and may outlive the
  parent: hold only a weak / nullable reference to it and no-op once it
  is gone.

### Rules for device implementations

- Start every member that touches `m_port` (or anything else owned by the
  port) with `if (!_exists()) return <default>;`. `PortDevice`'s own
  forwarders already do this.
- Undo anything registered on the port (e.g. a value-change callback that
  captures `this`) in `_onRemoved()`, **not** in the destructor: the
  destructor may run long after removal, when the port is already gone.
- Make `init()` idempotent: it runs again on every re-plug of the same
  object. Keep sub-objects that callers may hold (e.g. `PortExpander`
  keeps its sub-ports and only resets their connection state).
- If the device owns ports of its own, propagate an unplug in
  `_onDetached()` and a removal in `_onRemoved()` (e.g. `PortExpander`
  reports its sub-ports unplugged so their devices detach). Both hooks run
  on the polling task and must not block.

## Capabilities

Devices expose typed interfaces via capability IDs. IDs are compile-time
FNV-1a hashes — no runtime table required.

```cpp
if (auto *motor = static_cast<Lpf2::Devices::BasicMotorControl *>(
        port.device()->getCapability(Lpf2::Devices::BasicMotor::CAP)))
{
    motor->setSpeed(50);
}

if (auto *sensor = static_cast<Lpf2::Devices::TechnicColorSensorControl *>(
        port.device()->getCapability(Lpf2::Devices::TechnicColorSensor::CAP)))
{
    Serial.println(sensor->getColorIdx());
}
```

`getCapability()` returns `nullptr` if the connected device does not
implement that capability.

## Built-in capabilities

| Capability class | CAP constant | Devices |
| --- | --- | --- |
| `BasicMotorControl` | `BasicMotor::CAP` | All motors |
| `EncoderMotorControl` | `EncoderMotor::CAP` | Technic motors with encoder |
| `TechnicColorSensorControl` | `TechnicColorSensor::CAP` | Technic color sensor; also `ColorDistanceSensor` |
| `ColorDistanceSensorControl` | `ColorDistanceSensor::CAP` | Color & Distance sensor (type 37) |
| `DistanceSensorControl` | `DistanceSensor::CAP` | Technic distance sensor |
| `HubLEDControl` | `HubLED::CAP` | Hub internal LED |
| `HubAccelerometerControl` | `HubAccelerometer::CAP` | Hub internal accelerometer |
| `HubGyroscopeControl` | `HubGyroscope::CAP` | Hub internal gyroscope |

`EncoderMotor` also implements `BasicMotorControl` — all motors share that
capability. `ColorDistanceSensor` implements both `ColorDistanceSensorControl`
and `TechnicColorSensorControl`, so either CAP resolves to it.

## Alternative: typed access via RTTI

When the build has RTTI enabled, you can replace the capability lookup with a
`dynamic_cast` to the control interface — every built-in device class inherits
from its `*Control` interface, so the cast hits directly:

```cpp
if (auto dev = port.device())
{
    if (auto *motor = dynamic_cast<Lpf2::Devices::BasicMotorControl *>(dev.get()))
    {
        motor->setSpeed(50);
    }
    else if (auto *sensor = dynamic_cast<Lpf2::Devices::TechnicColorSensorControl *>(dev.get()))
    {
        Serial.println(sensor->getColorIdx());
    }
}
```

Build setup (PlatformIO): `-frtti` must apply to C++ only — applying it to C
sources produces a warning. Use an `extra_scripts` hook that appends to
`CXXFLAGS`:

```python
# scripts/add_cxx_flags.py
Import("env")
env.Append(CXXFLAGS=["-frtti"])
```

```ini
[env:esp32_remote_port_rtti]
build_unflags =
    ${env.build_unflags}
    -fno-rtti
extra_scripts = pre:scripts/add_cxx_flags.py
```

See env `esp32_remote_port_rtti` in `platformio.ini` and the
`examples/RemotePortRtti/` sketch for a complete working configuration.

Tradeoffs vs the capability API:

- **Pros:** at the call site, the cast goes straight to the interface — easier
  to read than a `getCapability(CAP)` + `static_cast`. The `*Control` interface
  classes themselves are still required (devices inherit from them, and they
  are what `dynamic_cast` targets).
- **Cons:** requires RTTI globally, which enlarges binary size and adds a
  small runtime cost; capability IDs are compile-time `constexpr` and need no
  type info.

The two paths coexist — pick whichever fits a given firmware build. Devices
in the library expose both.

## Custom device factory

```cpp
class MyFactory : public Lpf2::DeviceFactory
{
public:
    bool matches(const Lpf2::Port &port) const override
    {
        return port.getDeviceType() == Lpf2::DeviceType::MY_TYPE;
    }

    Lpf2::PortDevice *create(Lpf2::Port &port) const override
    {
        return new MyDevice(port);
    }

    const char *name() const override { return "My Device Factory"; }
};

namespace { MyFactory factory; }

// Call once at startup, before any port.device() call.
Lpf2::DeviceRegistry::instance().registerFactory(&factory);
```

See [custom-device.md](custom-device.md) for a full example with capability
interfaces.

## Legacy `DeviceManager`

The class still exists in `Lpf2/DeviceManager.hpp` for backwards
compatibility but is marked `[[deprecated]]`. Migration is mechanical:

```cpp
// before
Lpf2::DeviceManager dm(portA);
dm.init();
dm.update();
auto dev = dm.device();   // std::shared_ptr<Device> since v3.0.0

// after
portA.init();
portA.update();
auto dev = portA.device();
```

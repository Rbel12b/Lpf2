/**
 *  Show the distance measured by a Boost color & distance sensor on the hub LED:
 *  red = near, orange = medium, green = far. The sensor may be on any port.
 *
 *  Adapted from the Legoino example "DistanceSensor",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/Devices/ColorDistanceSensor.hpp"

using Lpf2::Devices::ColorDistanceSensor;
using Lpf2::Devices::ColorDistanceSensorControl;

Lpf2::Hub hub;

// Scan for a hub for half a second and connect to it if one was found.
bool connectHub()
{
    hub.init();
    vTaskDelay(pdMS_TO_TICKS(500));
    if (hub.isConnecting())
        hub.connectHub();
    return hub.isConnected();
}

// The external port (A to D) a device of this type is plugged into, or nullptr.
std::shared_ptr<Lpf2::Port> findPort(Lpf2::DeviceType type)
{
    for (Lpf2::PortNum num = 0; num < 4; num++)
    {
        auto port = hub.getPort(num);
        if (port->getDeviceType() == type)
            return port;
    }
    return nullptr;
}

void setLed(Lpf2::ColorIDX color)
{
    hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED))->setRgbColorIdx(color);
}

void setup()
{
    Serial.begin(981200);
    lpf2_log_init();
    lpf2_set_runtime_log_level(LPF2_LOG_LEVEL_INFO);
    Lpf2::DeviceRegistry::registerDefault();
    Lpf2::DeviceDescRegistry::registerDefault();
}

void loop()
{
    static float lastDistance = -1.0f;

    vTaskDelay(1);
    hub.update();

    if (!hub.isConnected())
    {
        if (connectHub())
            Serial.println("Connected to hub");
        return;
    }

    auto port = findPort(Lpf2::DeviceType::COLOR_DISTANCE_SENSOR);
    if (!port)
        return;
    auto device = port->device();
    if (!device)
        return;
    auto *sensor = static_cast<ColorDistanceSensorControl *>(device->getCapability(ColorDistanceSensor::CAP));

    // The sensor reports whole inches (0 to 10), with an offset of about 20 mm
    const float distance = max(0.0f, sensor->getDistance() * 25.4f - 20.0f);
    if (distance == lastDistance)
        return;
    lastDistance = distance;

    Serial.printf("Distance: %.0f mm\n", distance);
    if (distance < 40.0f)
        setLed(Lpf2::ColorIDX::RED);
    else if (distance < 80.0f)
        setLed(Lpf2::ColorIDX::ORANGE);
    else
        setLed(Lpf2::ColorIDX::GREEN);
}

/**
 *  Show the color seen by a Boost color & distance sensor on the hub LED.
 *  The sensor may be on any port and may be plugged in later.
 *
 *  Adapted from the Legoino example "ColorSensor",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/Devices/ColorDistanceSensor.hpp"

using Lpf2::Devices::ColorDistanceSensor;
using Lpf2::Devices::ColorDistanceSensorControl;

Lpf2::Hub hub;

const char *const COLOR_NAMES[Lpf2::ColorIDX::NUM_COLORS] = {
    "black", "pink", "purple", "blue", "light blue", "cyan",
    "green", "yellow", "orange", "red", "white"};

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
    static Lpf2::ColorIDX lastColor = Lpf2::ColorIDX::NONE;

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

    Lpf2::ColorIDX color = sensor->getColorIdx();
    // The sensor's numbers for purple and green are one below those of the LED
    if (color == Lpf2::ColorIDX::PINK || color == Lpf2::ColorIDX::CYAN)
        color = Lpf2::ColorIDX(color + 1);

    if (color == lastColor)
        return;
    lastColor = color;

    if (color >= Lpf2::ColorIDX::NUM_COLORS)
    {
        Serial.println("No color");
        return;
    }
    Serial.printf("Color: %s\n", COLOR_NAMES[color]);
    setLed(color);
}

/**
 *  A train that reacts to colored tiles: red stops it, yellow is slow, blue is
 *  fast. The hub button starts it again.
 *
 *  Train motor on port A, Boost color & distance sensor on port B.
 *
 *  Adapted from the Legoino example "TrainColor",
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

bool hubButtonPressed()
{
    return hub.getHubPropStr(Lpf2::HubPropertyType::BUTTON) == "Up"; // "Up" = pressed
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
    static bool lastPressed = false;

    vTaskDelay(1);
    hub.update();

    if (!hub.isConnected())
    {
        if (connectHub())
            Serial.println("Connected to hub");
        return;
    }

    auto motor = hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::A));
    auto device = hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::B))->device();
    if (!device)
        return;
    auto *sensor = static_cast<ColorDistanceSensorControl *>(device->getCapability(ColorDistanceSensor::CAP));
    if (!sensor)
        return; // another device

    const bool pressed = hubButtonPressed();
    if (pressed && !lastPressed)
        motor->startPower(15);
    lastPressed = pressed;

    const Lpf2::ColorIDX color = sensor->getColorIdx();
    if (color == lastColor)
        return;
    lastColor = color;

    switch (color)
    {
    case Lpf2::ColorIDX::RED:
        motor->startPower(0);
        break;
    case Lpf2::ColorIDX::YELLOW:
        motor->startPower(25);
        break;
    case Lpf2::ColorIDX::BLUE:
        motor->startPower(35);
        break;
    default:
        return;
    }
    Serial.printf("Color: %d\n", (int)color);
    setLed(color);
}

/**
 *  Turn a motor with encoder by hand to change the color of the hub LED.
 *  The motor may be on any port. The hub button sets its position to 0.
 *
 *  Adapted from the Legoino example "RotationSensor",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/Devices/EncoderMotor.hpp"

using Lpf2::Devices::EncoderMotor;
using Lpf2::Devices::EncoderMotorControl;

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

// Full saturation and brightness; hue in degrees (0 to 359).
void setLedHue(int hue)
{
    const uint8_t rise = (hue % 60) * 255 / 60;
    const uint8_t fall = 255 - rise;
    uint8_t r = 0, g = 0, b = 0;
    switch (hue / 60)
    {
    case 0: r = 255; g = rise; break;
    case 1: r = fall; g = 255; break;
    case 2: g = 255; b = rise; break;
    case 3: g = fall; b = 255; break;
    case 4: r = rise; b = 255; break;
    default: r = 255; b = fall; break;
    }

    auto led = hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED));
    if (led->getActiveModes() != (1 << 1))
        led->setMode(1); // RGB values instead of color numbers
    led->setRgbColor(r, g, b);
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
    static int lastRotation = 0;
    static bool lastPressed = false;

    vTaskDelay(pdMS_TO_TICKS(20)); // also limits how often the LED is set
    hub.update();

    if (!hub.isConnected())
    {
        if (connectHub())
            Serial.println("Connected to hub");
        return;
    }

    for (Lpf2::PortNum num = 0; num < 4; num++)
    {
        auto device = hub.getPort(num)->device();
        if (!device)
            continue;
        auto *motor = static_cast<EncoderMotorControl *>(device->getCapability(EncoderMotor::CAP));
        if (!motor)
            continue;

        const bool pressed = hubButtonPressed();
        if (pressed && !lastPressed)
            motor->presetEncoder(0);
        lastPressed = pressed;

        const int rotation = (int)motor->getAbsPosition();
        if (rotation != lastRotation)
        {
            lastRotation = rotation;
            Serial.printf("Rotation: %d degrees\n", rotation);
            setLedHue(abs(rotation) % 360);
        }
        return; // only the first motor
    }
}

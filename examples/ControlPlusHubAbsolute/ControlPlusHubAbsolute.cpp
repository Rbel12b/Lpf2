/**
 *  Steering with absolute positions: a motor with encoder on port B of a
 *  Technic (Control+) hub.
 *
 *  The steering must have end stops at about +/- 90 degrees: the motor is driven
 *  against one of them to find the center.
 *
 *  Adapted from the Legoino example "ControlPlusHubAbsolute",
 *  (c) Copyright 2020 - Carl Alldis, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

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

// Like delay(), but keeps the hub connection serviced.
void wait(uint32_t ms)
{
    const uint32_t start = millis();
    while (millis() - start < ms)
    {
        hub.update();
        vTaskDelay(1);
    }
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

void calibrate(Lpf2::Port &motor)
{
    setLed(Lpf2::ColorIDX::ORANGE);
    // Drive against the end stop, which is at -90 degrees
    motor.startSpeedForDegrees(180, -100, 100, Lpf2::BrakingStyle::BRAKE);
    wait(2000);
    motor.presetEncoder(-90);
    wait(1000);
    setLed(Lpf2::ColorIDX::YELLOW);
    motor.gotoAbsPosition(0, 100, 100, Lpf2::BrakingStyle::BRAKE);
    wait(5000);
}

void loop()
{
    auto motor = hub.getPort(Lpf2::PortNum(Lpf2::ControlPlusHubPort::B));

    if (!hub.isConnected())
    {
        if (!connectHub())
            return;
        Serial.println("Connected to hub");

        // Wait until the motor is known, then find the center
        while (hub.isConnected() && !motor->isDeviceConnected())
            wait(10);
        calibrate(*motor);
    }

    setLed(Lpf2::ColorIDX::GREEN);
    for (int32_t position : {-90, -45, 45, 90, 0})
    {
        motor->gotoAbsPosition(position, 100, 100, Lpf2::BrakingStyle::BRAKE);
        wait(1000);
    }
    setLed(Lpf2::ColorIDX::RED);
    wait(1000);
}

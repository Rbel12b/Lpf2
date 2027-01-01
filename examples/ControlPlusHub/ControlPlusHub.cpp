/**
 *  Run a motor with encoder on port D of a Technic (Control+) hub with
 *  regulated speed, back and forth.
 *
 *  Adapted from the Legoino example "ControlPlusHub",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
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

void loop()
{
    if (!hub.isConnected())
    {
        if (!connectHub())
            return;
        Serial.println("Connected to hub");

        // The hub is asked for its properties and devices first
        while (hub.isConnected() && !hub.infoReady())
            wait(10);
        hub.setName("myTechnicHub"); // at most 14 characters
    }

    auto motor = hub.getPort(Lpf2::PortNum(Lpf2::ControlPlusHubPort::D));

    setLed(Lpf2::ColorIDX::GREEN);
    wait(1000);
    setLed(Lpf2::ColorIDX::RED);
    wait(1000);
    motor->startSpeed(35, 100);
    wait(1000);
    motor->startSpeed(0, 100);
    wait(1000);
    motor->startSpeed(-35, 100);
    wait(1000);
    motor->startSpeed(0, 100);
    wait(1000);
}

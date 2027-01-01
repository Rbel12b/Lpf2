/**
 *  Drive a Boost Move Hub model around the Boost map, then switch the hub off.
 *
 *  Adapted from the Legoino example "Boost",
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

// Turn the two built-in motors of the Move Hub, each by its own angle.
void drive(int8_t speedA, uint32_t degreesA, int8_t speedB, uint32_t degreesB)
{
    hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::A))->startSpeedForDegrees(degreesA, speedA, 100, Lpf2::BrakingStyle::BRAKE);
    hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::B))->startSpeedForDegrees(degreesB, speedB, 100, Lpf2::BrakingStyle::BRAKE);
}

// One step is one field of the Boost map.
void moveForward(uint32_t steps) { drive(50, steps * 720, 50, steps * 720); }
void moveBack(uint32_t steps) { drive(-50, steps * 720, -50, steps * 720); }
void rotateLeft(uint32_t degrees) { drive(50, degrees * 9 / 2, -50, degrees * 9 / 2); }
void rotateRight(uint32_t degrees) { drive(-50, degrees * 9 / 2, 50, degrees * 9 / 2); }

// The outer motor turns three times as fast and as far as the inner one.
void moveArcLeft(uint32_t degrees) { drive(20, degrees * 4, 60, degrees * 12); }
void moveArcRight(uint32_t degrees) { drive(60, degrees * 12, 20, degrees * 4); }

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
    if (!connectHub())
        return;
    Serial.println("Connected to hub");

    // Wait until the motors are known
    while (hub.isConnected() && !hub.infoReady())
        wait(10);

    hub.setName("myMoveHub");
    setLed(Lpf2::ColorIDX::GREEN);
    wait(1000);
    setLed(Lpf2::ColorIDX::RED);
    wait(1000);

    moveForward(1);
    wait(2000);
    rotateLeft(90);
    wait(2000);
    moveForward(1);
    wait(2000);
    rotateRight(90);
    wait(2000);
    moveBack(1);
    wait(2000);
    moveArcLeft(90);
    wait(2000);
    moveArcRight(90);
    wait(2000);

    // Motor on the external port C: two turns
    hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::C))->startSpeedForDegrees(720, 50, 100, Lpf2::BrakingStyle::BRAKE);
    wait(2000);

    hub.shutDownHub();
    wait(5000);
}

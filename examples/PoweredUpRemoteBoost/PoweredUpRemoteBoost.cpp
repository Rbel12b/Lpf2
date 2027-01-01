/**
 *  Control the Boost model Vernie with a Powered Up remote. Hub and remote can be
 *  switched on in any order. Turn the right button pair so that + points right.
 *
 *  Left + / -      one step forward / back
 *  Right + / -     turn right / left
 *  Right red       fire the arrow (motor on port D)
 *
 *  Adapted from the Legoino example "PoweredUpRemoteBoost",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

Lpf2::Hub remote;
Lpf2::Hub hub; // Move Hub

// Scan for a hub for half a second and connect to it if it has the wanted type.
// All hubs share one BLE scan, so only one of them can search at a time.
bool connectHub(Lpf2::Hub &hub, Lpf2::HubType type)
{
    if (hub.isConnected())
        return true;
    hub.init();
    vTaskDelay(pdMS_TO_TICKS(500));
    if (hub.isConnecting() && hub.getHubType() == type)
        hub.connectHub();
    return hub.isConnected();
}

Lpf2::ButtonState readButtons(Lpf2::PoweredUpRemoteHubPort port)
{
    return Lpf2::ButtonState((uint8_t)(int8_t)remote.getPort(Lpf2::PortNum(port))->getValue(0, 0));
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

void fire()
{
    auto motor = hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::D));
    motor->startSpeedForDegrees(20, -80, 100, Lpf2::BrakingStyle::BRAKE);
    vTaskDelay(pdMS_TO_TICKS(500));
    motor->startSpeedForDegrees(180, 100, 100, Lpf2::BrakingStyle::BRAKE);
    vTaskDelay(pdMS_TO_TICKS(800));
    motor->startSpeedForDegrees(120, -80, 100, Lpf2::BrakingStyle::BRAKE);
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
    static bool ready = false;
    static Lpf2::ButtonState lastLeft = Lpf2::ButtonState::RELEASED;
    static Lpf2::ButtonState lastRight = Lpf2::ButtonState::RELEASED;

    vTaskDelay(1);
    remote.update();
    hub.update();

    const bool remoteConnected = connectHub(remote, Lpf2::HubType::POWERED_UP_REMOTE);
    const bool hubConnected = connectHub(hub, Lpf2::HubType::BOOST_MOVE_HUB);
    if (!remoteConnected || !hubConnected)
    {
        ready = false;
        return;
    }

    if (!ready)
    {
        ready = true;
        Serial.println("Remote and Move Hub connected");
        remote.getPort(Lpf2::PortNum(Lpf2::PoweredUpRemoteHubPort::LED))->setRgbColorIdx(Lpf2::ColorIDX::WHITE);
        hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::LED))->setRgbColorIdx(Lpf2::ColorIDX::WHITE);
    }

    const Lpf2::ButtonState left = readButtons(Lpf2::PoweredUpRemoteHubPort::LEFT);
    if (left != lastLeft)
    {
        lastLeft = left;
        if (left == Lpf2::ButtonState::UP)
            moveForward(1);
        else if (left == Lpf2::ButtonState::DOWN)
            moveBack(1);
    }

    const Lpf2::ButtonState right = readButtons(Lpf2::PoweredUpRemoteHubPort::RIGHT);
    if (right != lastRight)
    {
        lastRight = right;
        if (right == Lpf2::ButtonState::UP)
            rotateRight(30);
        else if (right == Lpf2::ButtonState::DOWN)
            rotateLeft(30);
        else if (right == Lpf2::ButtonState::STOP)
            fire();
    }
}

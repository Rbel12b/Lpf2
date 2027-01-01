/**
 *  Control a train motor on port A of a Powered Up hub with the left buttons of a
 *  Powered Up remote. Hub and remote can be switched on in any order.
 *
 *  Adapted from the Legoino example "PoweredUpRemote" and "PoweredUpRemoteAutoDetection",
 *  (c) Copyright 2020 - Cornelius Munz, Nicolas HILAIRE, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

Lpf2::Hub remote;
Lpf2::Hub train;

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

// New train speed after a button event: + / - change it by 10, red stops.
int8_t nextSpeed(int8_t speed, Lpf2::ButtonState button)
{
    switch (button)
    {
    case Lpf2::ButtonState::UP:
        return min(100, speed + 10);
    case Lpf2::ButtonState::DOWN:
        return max(-100, speed - 10);
    case Lpf2::ButtonState::STOP:
        return 0;
    default:
        return speed; // released
    }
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
    static Lpf2::ButtonState lastButton = Lpf2::ButtonState::RELEASED;
    static int8_t speed = 0;

    vTaskDelay(1);
    remote.update();
    train.update();

    const bool remoteConnected = connectHub(remote, Lpf2::HubType::POWERED_UP_REMOTE);
    const bool trainConnected = connectHub(train, Lpf2::HubType::POWERED_UP_HUB);
    if (!remoteConnected || !trainConnected)
    {
        ready = false;
        return;
    }

    if (!ready)
    {
        ready = true;
        speed = 0;
        Serial.println("Remote and train connected");
        remote.getPort(Lpf2::PortNum(Lpf2::PoweredUpRemoteHubPort::LED))->setRgbColorIdx(Lpf2::ColorIDX::WHITE);
        train.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED))->setRgbColorIdx(Lpf2::ColorIDX::WHITE);
    }

    const Lpf2::ButtonState button = readButtons(Lpf2::PoweredUpRemoteHubPort::LEFT);
    if (button == lastButton)
        return;
    lastButton = button;

    const int8_t newSpeed = nextSpeed(speed, button);
    if (newSpeed != speed)
    {
        speed = newSpeed;
        Serial.printf("Speed: %d\n", speed);
        train.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::A))->startPower(speed);
    }
}

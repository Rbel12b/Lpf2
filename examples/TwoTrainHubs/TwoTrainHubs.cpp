/**
 *  Control two trains with one Powered Up remote: the left buttons control train
 *  1, the right buttons train 2 (motor on port A of each hub).
 *
 *  The trains are told apart by their Bluetooth addresses: enter yours below. The
 *  TrainHub example prints the address of a hub.
 *
 *  Adapted from the Legoino example "TwoTrainHubs",
 *  (c) Copyright 2020 - the Legoino contributors, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

#define TRAIN_1_ADDRESS "90:84:2b:03:19:7f"
#define TRAIN_2_ADDRESS "90:84:2b:06:76:a6"

Lpf2::Hub remote;

struct Train
{
    Lpf2::Hub hub;
    Lpf2::PoweredUpRemoteHubPort buttons;
    Lpf2::ColorIDX color;
    Lpf2::ButtonState lastButton = Lpf2::ButtonState::RELEASED;
    int8_t speed = 0;
};

Train train1{.buttons = Lpf2::PoweredUpRemoteHubPort::LEFT, .color = Lpf2::ColorIDX::BLUE};
Train train2{.buttons = Lpf2::PoweredUpRemoteHubPort::RIGHT, .color = Lpf2::ColorIDX::YELLOW};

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

void controlTrain(Train &train)
{
    const Lpf2::ButtonState button = readButtons(train.buttons);
    if (button == train.lastButton)
        return;
    train.lastButton = button;

    const int8_t newSpeed = nextSpeed(train.speed, button);
    if (newSpeed != train.speed)
    {
        train.speed = newSpeed;
        Serial.printf("Train %d speed: %d\n", &train == &train1 ? 1 : 2, train.speed);
        train.hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::A))->startPower(train.speed);
    }
}

void setup()
{
    Serial.begin(981200);
    lpf2_log_init();
    lpf2_set_runtime_log_level(LPF2_LOG_LEVEL_INFO);
    Lpf2::DeviceRegistry::registerDefault();
    Lpf2::DeviceDescRegistry::registerDefault();

    // The hubs keep these addresses for the scans in connectHub()
    train1.hub.init(TRAIN_1_ADDRESS);
    train2.hub.init(TRAIN_2_ADDRESS);
}

void loop()
{
    static bool ready = false;

    vTaskDelay(1);
    remote.update();
    train1.hub.update();
    train2.hub.update();

    const bool remoteConnected = connectHub(remote, Lpf2::HubType::POWERED_UP_REMOTE);
    const bool train1Connected = connectHub(train1.hub, Lpf2::HubType::POWERED_UP_HUB);
    const bool train2Connected = connectHub(train2.hub, Lpf2::HubType::POWERED_UP_HUB);
    if (!remoteConnected || !train1Connected || !train2Connected)
    {
        ready = false;
        return;
    }

    if (!ready)
    {
        ready = true;
        Serial.println("Remote and both trains connected");
        remote.getPort(Lpf2::PortNum(Lpf2::PoweredUpRemoteHubPort::LED))->setRgbColorIdx(Lpf2::ColorIDX::WHITE);
        for (Train *train : {&train1, &train2})
        {
            train->speed = 0;
            train->hub.getPort(Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED))->setRgbColorIdx(train->color);
        }
    }

    controlTrain(train1);
    controlTrain(train2);
}

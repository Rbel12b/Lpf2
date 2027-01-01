/**
 *  Duplo train: push it to make it drive, hold it to stop it. Colored tiles
 *  change the color of its light, and some of them play a sound.
 *
 *  Adapted from the Legoino example "DuploTrainBase",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

using Lpf2::DuploTrainBaseSound;
using Lpf2::DuploTrainHubPort;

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

std::shared_ptr<Lpf2::Port> getPort(DuploTrainHubPort port)
{
    return hub.getPort(Lpf2::PortNum(port));
}

void playSound(DuploTrainBaseSound sound)
{
    auto speaker = getPort(DuploTrainHubPort::SPEAKER);
    speaker->setMode(1); // sounds
    speaker->writeData(1, {(uint8_t)sound});
}

void handleSpeed()
{
    static int8_t lastPower = 0;

    const float speed = getPort(DuploTrainHubPort::SPEEDOMETER)->getValue(0, 0);
    const int8_t power = speed > 10 ? 50 : speed < -10 ? -50 : 0;
    if (power == lastPower)
        return;
    lastPower = power;

    Serial.println(power > 0 ? "Forward" : power < 0 ? "Back" : "Stop");
    getPort(DuploTrainHubPort::MOTOR)->startPower(power);
}

void handleColor()
{
    static int lastColor = -1;

    int color = (int)getPort(DuploTrainHubPort::COLOR)->getValue(0, 0); // -1 = no color
    // The sensor's numbers for purple and green are one below those of the LED
    if (color == Lpf2::ColorIDX::PINK || color == Lpf2::ColorIDX::CYAN)
        color++;
    if (color == lastColor)
        return;
    lastColor = color;
    if (color < 0)
        return;

    Serial.printf("Color: %d\n", color);
    getPort(DuploTrainHubPort::LED)->setRgbColorIdx(Lpf2::ColorIDX(color));

    if (color == Lpf2::ColorIDX::RED)
        playSound(DuploTrainBaseSound::BRAKE);
    else if (color == Lpf2::ColorIDX::BLUE)
        playSound(DuploTrainBaseSound::WATER_REFILL);
    else if (color == Lpf2::ColorIDX::YELLOW)
        playSound(DuploTrainBaseSound::HORN);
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

    vTaskDelay(1);
    hub.update();

    if (!hub.isConnected())
    {
        ready = false;
        if (connectHub())
            Serial.println("Connected to Duplo train");
        return;
    }

    // Wait until all built-in devices are known
    if (!ready)
    {
        ready = hub.infoReady();
        return;
    }

    handleSpeed();
    handleColor();
}

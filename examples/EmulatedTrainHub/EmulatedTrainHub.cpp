/**
 *  Emulate a Powered Up train hub that passes its motor commands on to a LEGO
 *  Power Functions IR receiver (channel 1). This way the Powered Up app or a
 *  Powered Up remote can control Power Functions models.
 *
 *  IR LED on GPIO 12. Port A controls the red output, port B the blue one.
 *
 *  Example video: https://www.youtube.com/watch?v=RTNexxT4-yQ&t=16s
 *
 *  Adapted from the Legoino example "HubEmulation",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include <atomic>

#include "Lpf2/HubEmulation.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/PowerFunctions.hpp"
#include "Lpf2/Virtual/Device.hpp"
#include "Lpf2/Virtual/Port.hpp"

Lpf2::HubEmulation hub("TrainHub", Lpf2::HubType::POWERED_UP_HUB);
Lpf2::PowerFunctions powerFunctions(12);

// Written by the hub's message task, sent by loop(): an IR command takes about
// half a second, which would hold up the Bluetooth messages.
std::atomic<int8_t> speedA{0};
std::atomic<int8_t> speedB{0};

using WriteCallback = Lpf2::Virtual::GenericDevice::WriteDataCallback;

void attach(Lpf2::PoweredUpHubPort portNum, const Lpf2::DeviceDescriptor &desc, WriteCallback callback)
{
    auto device = std::make_shared<Lpf2::Virtual::GenericDevice>(desc);
    device->setWriteDataCallback(callback);
    auto port = std::make_shared<Lpf2::Virtual::Port>();
    port->attachDevice(device);
    hub.attachPort(Lpf2::PortNum(portNum), port);
}

// Stores the power written to a train motor (mode 0).
WriteCallback motorCallback(std::atomic<int8_t> &speed)
{
    return [&speed](uint8_t mode, const std::vector<uint8_t> &data, void *)
    {
        if (mode == 0 && !data.empty())
            speed = (int8_t)data[0];
        return 0;
    };
}

int ledCallback(uint8_t mode, const std::vector<uint8_t> &data, void *)
{
    if (mode == 0 && !data.empty())
        Serial.printf("Hub LED color: %d\n", data[0]);
    return 0;
}

void setup()
{
    Serial.begin(981200);
    lpf2_log_init();
    lpf2_set_runtime_log_level(LPF2_LOG_LEVEL_INFO);
    powerFunctions.init();

    attach(Lpf2::PoweredUpHubPort::A, Lpf2::DeviceDescriptors::TRAIN_MOTOR, motorCallback(speedA));
    attach(Lpf2::PoweredUpHubPort::B, Lpf2::DeviceDescriptors::TRAIN_MOTOR, motorCallback(speedB));
    attach(Lpf2::PoweredUpHubPort::LED, Lpf2::DeviceDescriptors::HUB_LED, ledCallback);
    hub.start();
}

void loop()
{
    static int8_t sentA = 0, sentB = 0;

    vTaskDelay(1);

    const int8_t newA = speedA, newB = speedB;
    if (newA != sentA)
    {
        sentA = newA;
        Serial.printf("Red: speed %d\n", newA);
        powerFunctions.setSpeed(Lpf2::PowerFunctions::Output::RED, newA);
    }
    if (newB != sentB)
    {
        sentB = newB;
        Serial.printf("Blue: speed %d\n", newB);
        powerFunctions.setSpeed(Lpf2::PowerFunctions::Output::BLUE, newB);
    }
}

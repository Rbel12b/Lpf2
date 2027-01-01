/**
 *  Connect to two Powered Up hubs and two remotes at the same time and give each
 *  pair its own LED color.
 *
 *  NimBLE allows 3 connections by default. This example needs the build flag
 *  -DCONFIG_BT_NIMBLE_MAX_CONNECTIONS=4 (set in platformio.ini).
 *
 *  Adapted from the Legoino example "MultipleTrainHubs",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

struct Entry
{
    const char *name;
    Lpf2::HubType type;
    Lpf2::PortNum ledPort;
    Lpf2::ColorIDX color;
    Lpf2::Hub hub;
};

Entry entries[] = {
    {"Train 1", Lpf2::HubType::POWERED_UP_HUB, Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED), Lpf2::ColorIDX::BLUE},
    {"Train 2", Lpf2::HubType::POWERED_UP_HUB, Lpf2::PortNum(Lpf2::PoweredUpHubPort::LED), Lpf2::ColorIDX::YELLOW},
    {"Remote 1", Lpf2::HubType::POWERED_UP_REMOTE, Lpf2::PortNum(Lpf2::PoweredUpRemoteHubPort::LED), Lpf2::ColorIDX::BLUE},
    {"Remote 2", Lpf2::HubType::POWERED_UP_REMOTE, Lpf2::PortNum(Lpf2::PoweredUpRemoteHubPort::LED), Lpf2::ColorIDX::YELLOW},
};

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
    vTaskDelay(1);

    for (Entry &entry : entries)
    {
        entry.hub.update();
        if (!entry.hub.isConnected() && connectHub(entry.hub, entry.type))
        {
            Serial.printf("%s connected\n", entry.name);
            entry.hub.getPort(entry.ledPort)->setRgbColorIdx(entry.color);
        }
    }
}

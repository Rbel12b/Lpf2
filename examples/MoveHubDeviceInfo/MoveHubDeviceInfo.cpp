/**
 *  Read the properties (name, versions, battery, button) and the built-in
 *  sensors (voltage, current, tilt) of a Boost Move Hub.
 *
 *  Adapted from the Legoino example "MoveHubDeviceInfo",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/Hub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"

using Lpf2::HubPropertyType;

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

void printProperty(const char *label, HubPropertyType property)
{
    Serial.printf("%s: %s\n", label, hub.getHubPropStr(property).c_str());
}

// Value of mode 0, converted from the raw to the SI range of the mode.
float readSI(Lpf2::MoveHubPort portNum)
{
    auto port = hub.getPort(Lpf2::PortNum(portNum));
    if (port->getModeCount() == 0)
        return 0.0f;
    const Lpf2::Mode &mode = port->getModes()[0];
    return port->getValue(0, 0) * mode.SImax / mode.max;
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
    static bool infoPrinted = false;
    static uint32_t lastPrint = 0;
    static std::string lastButton;

    vTaskDelay(1);
    hub.update();

    if (!hub.isConnected())
    {
        infoPrinted = false;
        if (connectHub())
            Serial.println("Connected to hub");
        return;
    }

    // hub.update() asks for all properties and devices after connecting
    if (!infoPrinted)
    {
        if (!hub.infoReady())
            return;
        infoPrinted = true;
        printProperty("Name", HubPropertyType::ADVERTISING_NAME);
        printProperty("Firmware", HubPropertyType::FW_VERSION);
        printProperty("Hardware", HubPropertyType::HW_VERSION);
        printProperty("Battery type", HubPropertyType::BATTERY_TYPE);
        printProperty("RSSI (dBm)", HubPropertyType::RSSI);
    }

    // The hub reports changes of the button and the battery level by itself
    const std::string button = hub.getHubPropStr(HubPropertyType::BUTTON);
    if (button != lastButton)
    {
        lastButton = button;
        Serial.printf("Button: %s\n", button == "Up" ? "pressed" : "released");
    }

    if (millis() - lastPrint >= 1000)
    {
        lastPrint = millis();
        auto tilt = hub.getPort(Lpf2::PortNum(Lpf2::MoveHubPort::TILT));
        printProperty("Battery (%)", HubPropertyType::BATTERY_VOLTAGE);
        Serial.printf("Voltage: %.2f V, current: %.0f mA, tilt X: %.0f, Y: %.0f\n",
                      readSI(Lpf2::MoveHubPort::VOLTAGE) / 1000.0f,
                      readSI(Lpf2::MoveHubPort::CURRENT),
                      tilt->getValue(0, 0), tilt->getValue(0, 1));
    }
}

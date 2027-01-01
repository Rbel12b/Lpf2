/**
 *  Read the pants, gesture and barcode / color sensors of LEGO Super Mario.
 *
 *  The volume setting of the Legoino example is missing: Lpf2 has no API for it.
 *
 *  Adapted from the Legoino example "Mario",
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
    static int lastPants = -1, lastGesture = -1, lastBarcode = -1, lastColor = -1;

    vTaskDelay(1);
    hub.update();

    if (!hub.isConnected())
    {
        if (connectHub())
            Serial.println("Connected to Mario");
        return;
    }

    auto pantsPort = hub.getPort(Lpf2::PortNum(Lpf2::MarioHubPort::PANTS));
    auto gesturePort = hub.getPort(Lpf2::PortNum(Lpf2::MarioHubPort::GESTURE));
    auto barcodePort = hub.getPort(Lpf2::PortNum(Lpf2::MarioHubPort::BARCODE));

    // The gestures are in mode 1; the other sensors use their default mode 0
    if (gesturePort->getActiveModes() == (1 << 0))
        gesturePort->setMode(1);

    // Values are signed, the codes are not
    const int pants = (uint8_t)(int8_t)pantsPort->getValue(0, 0);
    const int gesture = (uint16_t)(int16_t)gesturePort->getValue(1, 0);
    const int barcode = (uint16_t)(int16_t)barcodePort->getValue(0, 0);
    const int color = (uint16_t)(int16_t)barcodePort->getValue(0, 1);

    if (pants != lastPants)
        Serial.printf("Pants: 0x%02X\n", pants);
    if (gesture != lastGesture && gesture != (int)Lpf2::MarioGesture::NONE)
        Serial.printf("Gesture: 0x%04X\n", gesture);
    if (barcode != lastBarcode || color != lastColor)
        Serial.printf("Barcode: 0x%04X, color: 0x%04X\n", barcode, color);

    lastPants = pants;
    lastGesture = gesture;
    lastBarcode = barcode;
    lastColor = color;
}

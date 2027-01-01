/**
 *  Drive a train back and forth: the hub LED is green forward and red backward. If
 *  a tilt sensor is plugged in, its angles are printed.
 *
 *  Lpf2::SimpleHub version of the example "train_hub" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include "Lpf2/SimpleHub.hpp"

Lpf2::SimpleHub hub(Lpf2::HubType::POWERED_UP_HUB);

void setup()
{
    Serial.begin(981200);
    hub.onTiltChanged([](int x, int y) {
        Serial.printf("Tilt: x = %d, y = %d\n", x, y);
    });

    Serial.println("Connecting...");
    while (!hub.connect())
        Serial.println("No hub found, still searching...");
    Serial.println("Connected");
}

void loop()
{
    hub.setLedRgb(0, 255, 0);
    hub.setMotor(60);
    hub.wait(2000);

    hub.setLedRgb(255, 0, 0);
    hub.setMotor(-60);
    hub.wait(2000);
}

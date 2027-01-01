/**
 *  Hold the BOOT button of the ESP32 board to run the motor on any port of any hub.
 *  The hub LED is green while it runs, else red.
 *
 *  Lpf2::SimpleHub version of the example "button_motor" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include "Lpf2/SimpleHub.hpp"

#define BUTTON_PIN 0

Lpf2::SimpleHub hub;

void setup()
{
    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop()
{
    const bool pressed = digitalRead(BUTTON_PIN) == LOW;
    hub.setLedColor(pressed ? Lpf2::ColorIDX::GREEN : Lpf2::ColorIDX::RED);
    hub.setMotor(pressed ? 100 : 0);
    hub.wait(10);
}

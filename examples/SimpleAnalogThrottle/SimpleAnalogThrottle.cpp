/**
 *  A potentiometer as throttle of a train: center = stop, left / right = backward /
 *  forward. The button on the hub changes the color of its LED.
 *
 *  Wiring: wiper to GPIO 8 (must be an ADC pin), outer legs to 3.3V and GND.
 *
 *  Lpf2::SimpleHub version of the example "analog_throttle" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include "Lpf2/SimpleHub.hpp"

#define POT_PIN 8

Lpf2::SimpleHub hub;
int color = Lpf2::ColorIDX::PINK;

void setup()
{
    hub.setLedColor(Lpf2::ColorIDX(color));
    hub.onButtonPressed([]() {
        color = color % Lpf2::ColorIDX::RED + 1; // 1 (pink) to 9 (red)
        hub.setLedColor(Lpf2::ColorIDX(color));
    });
}

void loop()
{
    // Steps of 10, so that noise of the ADC does not change the speed all the time
    hub.setMotor(map(analogRead(POT_PIN), 0, 4095, -10, 10) * 10);
    hub.wait(20);
}

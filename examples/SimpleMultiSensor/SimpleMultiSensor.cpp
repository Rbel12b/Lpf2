/**
 *  Several sensors on one hub: tilt sensors on the ports A and B, and a distance
 *  sensor on any port. They can be plugged in and out at any time.
 *
 *  Lpf2::SimpleHub version of the example "multi_sensor" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include "Lpf2/SimpleHub.hpp"

Lpf2::SimpleHub hub;

void setup()
{
    Serial.begin(981200);
    hub.onTiltChanged(Lpf2::PortNum(Lpf2::PoweredUpHubPort::A), [](int x, int y) {
        Serial.printf("Tilt A: x = %d, y = %d\n", x, y);
    });
    hub.onTiltChanged(Lpf2::PortNum(Lpf2::PoweredUpHubPort::B), [](int x, int y) {
        Serial.printf("Tilt B: x = %d, y = %d\n", x, y);
    });
    hub.onDistanceChanged([](int distance) {
        Serial.printf("Distance: %d\n", distance);
    });
}

void loop()
{
    hub.update();
    vTaskDelay(1);
}

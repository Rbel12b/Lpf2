/**
 *  A distance sensor sets the speed of a motor and the color of the hub LED: the
 *  closer your hand, the faster. Sensor (WeDo 2.0 motion sensor or Boost color &
 *  distance sensor) and motor may be on any port.
 *
 *  Lpf2::SimpleHub version of the example "sensor_motor" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include "Lpf2/SimpleHub.hpp"

Lpf2::SimpleHub hub;

void setup()
{
    hub.onDistanceChanged([](int distance) { // 0 to 10
        hub.setLedColor(Lpf2::ColorIDX(constrain(distance, 0, 10)));
        hub.setMotor(100 - distance * 10);
    });
}

void loop()
{
    hub.update();
    vTaskDelay(1);
}

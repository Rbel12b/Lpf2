/**
 *  Control a LEGO Power Functions IR receiver (channel 1) with an IR LED on
 *  GPIO 12.
 *
 *  Adapted from the Legoino example "PowerFunctions",
 *  (c) Copyright 2020 - Cornelius Munz, MIT License (see examples/LEGOINO_LICENSE).
 */

#include <Arduino.h>

#include "Lpf2/PowerFunctions.hpp"

Lpf2::PowerFunctions powerFunctions(12);

void setup()
{
    Serial.begin(981200);
    powerFunctions.init();
}

void loop()
{
    for (int speed = 0; speed <= 100; speed += 10)
    {
        Serial.printf("Red: speed %d\n", speed);
        powerFunctions.setSpeed(Lpf2::PowerFunctions::Output::RED, speed);
        delay(1000);
    }

    for (int i = 0; i < 7; i++)
    {
        Serial.println("Red: decrement");
        powerFunctions.decrement(Lpf2::PowerFunctions::Output::RED);
        delay(1000);
    }

    for (int i = 0; i < 3; i++)
    {
        Serial.println("Red: increment");
        powerFunctions.increment(Lpf2::PowerFunctions::Output::RED);
        delay(1000);
    }

    Serial.println("Red: speed -40, blue: speed 30");
    powerFunctions.setSpeeds(-40, 30);
    delay(1000);

    Serial.println("Brake");
    powerFunctions.setSpeed(Lpf2::PowerFunctions::Output::RED, Lpf2::PowerFunctions::BRAKE);
    powerFunctions.setSpeed(Lpf2::PowerFunctions::Output::BLUE, Lpf2::PowerFunctions::BRAKE);
    delay(1000);
}

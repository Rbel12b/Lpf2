/**
 *  Control a train with a Powered Up remote, with a speed gauge of 5 NeoPixels.
 *  Hub and remote can be switched on in any order.
 *
 *  Left + / -      10 % faster / slower, repeats while held
 *  Left red        stop
 *  Button on hub   next color for the LEDs of hub, remote and gauge
 *
 *  A light on the hub is on while the train drives. NeoPixel data pin: GPIO 4.
 *  Needs the library adafruit/Adafruit NeoPixel.
 *
 *  Lpf2::SimpleHub version of the example "train_remote" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include <Adafruit_NeoPixel.h>

#include "Lpf2/SimpleHub.hpp"

#define PIXEL_PIN 4
#define PIXEL_COUNT 5

Lpf2::SimpleHub hub;
Lpf2::SimpleHub remote(Lpf2::HubType::POWERED_UP_REMOTE);
Adafruit_NeoPixel gauge(PIXEL_COUNT, PIXEL_PIN, NEO_GRB + NEO_KHZ800);

// Dim RGB values (0xRRGGBB) for the LEGO color numbers
const uint32_t PIXEL_COLORS[Lpf2::ColorIDX::NUM_COLORS] = {
    0x000000, 0x400818, 0x200040, 0x000040, 0x001840, 0x004020,
    0x004000, 0x402800, 0x401000, 0x400000, 0x303030};

int speed = 0;
int color = Lpf2::ColorIDX::PINK;

void showGauge()
{
    const int lit = abs(speed) * PIXEL_COUNT / 100;
    for (int i = 0; i < PIXEL_COUNT; i++)
        gauge.setPixelColor(i, i < lit ? PIXEL_COLORS[color] : 0);
    gauge.show();
}

void setSpeed(int newSpeed)
{
    speed = constrain(newSpeed, -100, 100);
    hub.setMotor(speed);
    hub.setLight(speed != 0 ? 100 : 0);
    showGauge();
}

void setColor(int newColor)
{
    color = newColor;
    hub.setLedColor(Lpf2::ColorIDX(color));
    remote.setLedColor(Lpf2::ColorIDX(color));
    showGauge();
}

void setup()
{
    gauge.begin();

    auto &buttons = remote.remoteButtons(Lpf2::PoweredUpRemoteHubPort::LEFT);
    buttons.up.onPressed([]() { setSpeed(speed + 10); }, 200);
    buttons.down.onPressed([]() { setSpeed(speed - 10); }, 200);
    buttons.stop.onPressed([]() { setSpeed(0); });

    hub.onButtonPressed([]() { setColor(color % Lpf2::ColorIDX::RED + 1); }); // 1 (pink) to 9 (red)

    setSpeed(0);
    setColor(color);
}

void loop()
{
    hub.update();
    remote.update();
    vTaskDelay(1);
}

/**
 *  LEGO Power Functions infrared remote control (sender)
 *
 *  Based on Arduino-PowerFunctions by Jurriaan Pruis
 *  (https://github.com/jurriaan/Arduino-PowerFunctions), which is based on
 *  SuperCow's code (http://forum.arduino.cc/index.php?topic=38142.0), and on the
 *  version of it in Legoino by Cornelius Munz
 *  (https://github.com/corneliusmunz/legoino).
 *
 *  Copyright (c) 2013 Jurriaan Pruis
 *  Copyright (c) 2020 Cornelius Munz
 *  Copyright (C) 2027 - Rbel12b (changes)
 *
 *  MIT License
 *
 *  Permission is hereby granted, free of charge, to any person obtaining
 *  a copy of this software and associated documentation files (the
 *  "Software"), to deal in the Software without restriction, including
 *  without limitation the rights to use, copy, modify, merge, publish,
 *  distribute, sublicense, and/or sell copies of the Software, and to
 *  permit persons to whom the Software is furnished to do so, subject to
 *  the following conditions:
 *
 *  The above copyright notice and this permission notice shall be
 *  included in all copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *  EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *  MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 *  NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 *  LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 *  OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 *  WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "Lpf2/PowerFunctions.hpp"

#include <algorithm>
#include <cstdlib>
#include <driver/gpio.h>
#include <esp_rom_sys.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace Lpf2
{
    namespace
    {
        constexpr uint8_t COMBO_PWM = 0x4;          // nibble 1
        constexpr uint8_t SINGLE_OUTPUT_PWM = 0x4;  // nibble 2
        constexpr uint8_t SINGLE_OUTPUT_STEP = 0x6; // nibble 2
        constexpr uint8_t STEP_UP = 0x4;
        constexpr uint8_t STEP_DOWN = 0x5;

        // Times in us; one cycle of the 38 kHz carrier is 26 us
        constexpr uint32_t HALF_CYCLE = 13;
        constexpr uint32_t PAUSE_LOW = 263;         // 10 cycles
        constexpr uint32_t PAUSE_HIGH = 552;        // 21 cycles
        constexpr uint32_t PAUSE_START_STOP = 1026; // 39 cycles

        constexpr uint32_t MAX_MESSAGE_MS = 16;
        constexpr int REPEATS = 5;
    } // namespace

    PowerFunctions::PowerFunctions(int pin, uint8_t channel)
        : m_pin(pin), m_channel(channel & 0x3)
    {
    }

    void PowerFunctions::init()
    {
        gpio_reset_pin((gpio_num_t)m_pin);
        gpio_set_level((gpio_num_t)m_pin, 0);
        gpio_set_direction((gpio_num_t)m_pin, GPIO_MODE_OUTPUT);
    }

    void PowerFunctions::setSpeed(Output output, int8_t speed)
    {
        sendToggled(SINGLE_OUTPUT_PWM | (uint8_t)output, speedToPwm(speed));
    }

    void PowerFunctions::setSpeeds(int8_t red, int8_t blue)
    {
        send(COMBO_PWM | m_channel, speedToPwm(blue), speedToPwm(red));
    }

    void PowerFunctions::increment(Output output)
    {
        sendToggled(SINGLE_OUTPUT_STEP | (uint8_t)output, STEP_UP);
    }

    void PowerFunctions::decrement(Output output)
    {
        sendToggled(SINGLE_OUTPUT_STEP | (uint8_t)output, STEP_DOWN);
    }

    /// 0 = float, 1 to 7 = forward, 8 = brake, 9 to 15 = backward (fast to slow)
    uint8_t PowerFunctions::speedToPwm(int8_t speed)
    {
        if (speed == 0)
            return 0x0;
        if (speed == BRAKE)
            return 0x8;
        const int step = (std::min(std::abs((int)speed), 100) * 7 + 99) / 100;
        return speed > 0 ? step : 16 - step;
    }

    /// The toggle bit tells the receiver a new command from a repeated one.
    void PowerFunctions::sendToggled(uint8_t nibble2, uint8_t nibble3)
    {
        send(m_toggle | m_channel, nibble2, nibble3);
        m_toggle ^= 0x8;
    }

    void PowerFunctions::pause(uint32_t ms)
    {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }

    void PowerFunctions::send(uint8_t nibble1, uint8_t nibble2, uint8_t nibble3)
    {
        const uint8_t checksum = 0xF ^ nibble1 ^ nibble2 ^ nibble3;
        const uint16_t message = nibble1 << 12 | nibble2 << 8 | nibble3 << 4 | checksum;

        for (int i = 0; i < REPEATS; i++)
        {
            // The pauses depend on the channel, so that the messages of
            // several senders do not collide every time
            uint32_t messages;
            if (i == 0)
                messages = 3 - m_channel;
            else if (i < 3)
                messages = 5;
            else
                messages = 5 + (m_channel + 1) * 2;
            pause(messages * MAX_MESSAGE_MS);

            sendBit(PAUSE_START_STOP);
            for (int bit = 15; bit >= 0; bit--)
                sendBit(message & (1 << bit) ? PAUSE_HIGH : PAUSE_LOW);
            sendBit(PAUSE_START_STOP);
        }
    }

    /// Six carrier cycles; the length of the pause after them is the value.
    void PowerFunctions::sendBit(uint32_t pauseUs)
    {
        for (int i = 0; i < 6; i++)
        {
            gpio_set_level((gpio_num_t)m_pin, 1);
            esp_rom_delay_us(HALF_CYCLE);
            gpio_set_level((gpio_num_t)m_pin, 0);
            esp_rom_delay_us(HALF_CYCLE);
        }
        esp_rom_delay_us(pauseUs);
    }
}; // namespace Lpf2

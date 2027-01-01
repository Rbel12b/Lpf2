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

#pragma once

#include <cstdint>

namespace Lpf2
{
    /**
     * @brief Controls a LEGO Power Functions IR receiver with an IR LED on a GPIO.
     *
     * Protocol: http://www.philohome.com/pf/LEGO_Power_Functions_RC_v120.pdf
     *
     * Every command is sent five times, as the protocol demands, and blocks the
     * calling task for about half a second.
     */
    class PowerFunctions
    {
    public:
        enum class Output : uint8_t
        {
            RED = 0,
            BLUE = 1,
        };

        static constexpr int8_t BRAKE = 127; ///< Speed that brakes (0 lets the motor coast).

        /**
         * @param pin GPIO of the IR LED
         * @param channel 0 to 3 (the switch of the receiver is labelled 1 to 4)
         */
        explicit PowerFunctions(int pin, uint8_t channel = 0);
        virtual ~PowerFunctions() = default;

        /**
         * @brief Configure the GPIO. Call once before the first command.
         */
        void init();

        /**
         * @brief Set the speed of one output. It stays until the next command.
         * @param speed -100 to 100 (the receiver has 7 steps per direction), or BRAKE
         */
        void setSpeed(Output output, int8_t speed);

        /**
         * @brief Set the speed of both outputs at once.
         *
         * The receiver stops both outputs when this command is not repeated
         * for about a second.
         */
        void setSpeeds(int8_t red, int8_t blue);

        /**
         * @brief Increase the speed of an output by one step.
         */
        void increment(Output output);

        /**
         * @brief Decrease the speed of an output by one step.
         */
        void decrement(Output output);

    protected:
        /**
         * @brief Wait between two messages. Override it to do so in another way.
         */
        virtual void pause(uint32_t ms);

    private:
        static uint8_t speedToPwm(int8_t speed);
        void sendToggled(uint8_t nibble2, uint8_t nibble3);
        void send(uint8_t nibble1, uint8_t nibble2, uint8_t nibble3);
        void sendBit(uint32_t pauseUs);

        int m_pin;
        uint8_t m_channel;
        uint8_t m_toggle = 0;
    };
}; // namespace Lpf2

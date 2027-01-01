/**
 *  Copyright (C) 2026 - Rbel12b
 * 
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Affero General Public License for more details.
 *
 *  You should have received a copy of the GNU Affero General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *  */

#pragma once

#include "Lpf2/config.hpp"
#include "Lpf2/Port.hpp"
#include "Lpf2/Virtual/Device.hpp"
#include "Lpf2/Local/Serial.hpp"
#include "Lpf2/Local/SerialDef.hpp"
#include "Lpf2/Util/mutex.hpp"
#include <memory>

namespace Lpf2::Local
{
    /**
     * @brief Lpf2::Local::EmulatedPort is the "opposite" of Lpf2::Local::Port,
     * meaning its still a phisical port, but instead of being the master, it's
     * a slave (This is for creating a custom Lpf2 device).
     */
    class EmulatedPort
    {
    public:
        EmulatedPort() = delete;
        EmulatedPort(Uart &uart) : m_serial(&uart) {};
        /// Unhooks the device's value callback (the device may outlive the port).
        ~EmulatedPort();

        /**
         * @brief Emulate @p device on this port. The port shares ownership of
         * it; the caller may drop its own reference.
         */
        void attachDevice(std::shared_ptr<Lpf2::Virtual::Device> device);
        void detachDevice();

        void init();

        void update();

        bool isHostConnected();

        void setSlowEnumeration(bool slow);
        bool isSlowEnumeration() const;

        enum class STATUS
        {
            DETECTING_HOST,
            WAITING_FOR_HOST,
            HOST_DETECTED,
            SENDING_INFO,
            WAITING_FOR_ACK,
            WAITING_FOR_ACK_SEND,
            SENDING_DATA,
        };

    private:
        void deviceValueChangeCallback(uint8_t modeNum);

        void changeBaud(uint32_t baud);
        void sendACK(bool NACK = false);

        void parseMessage(const Message &msg);
        void sendUpdate(uint8_t modeNum = 0xFF);
        void handleSendingInfo();

        void reset();
        
    private:
        STATUS m_status = STATUS::SENDING_INFO;
        uint32_t m_baud = 2400;
        Uart *m_serial;
        Writer m_writer;
        Parser m_parser;

        std::shared_ptr<Lpf2::Virtual::Device> m_device;

        enum class InfoState
        {
            CMD,
            MODE,
        } m_infoState = InfoState::CMD;
        uint8_t m_infoNum = 0; // infoState == MODE -> modeNum
        uint8_t m_infoSubNum = 0;
        size_t m_start = 0;
        uint8_t m_mode = 0;
        // std::vector<uint8_t> m_lastModeData;
        uint8_t m_nextModeExt = 0;
        std::vector<uint8_t> m_comboPairs; // empty = single mode; populated by CMD_WRITE
        enum class HostType
        {
            NONE,
            EV3,
            LPF2,
        } m_hostType;

        bool m_slowEnumeration = false;
        int8_t m_lastExtMode = -1; // -1=unknown, 0=modes<8, 8=modes>=8
    };
}; // namespace Lpf2::Local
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
#include <memory>
#include <atomic>

namespace Lpf2
{
    class Hub;
};

namespace Lpf2::Remote
{
    /**
     * @brief A port of a remote (BLE) hub, created and shared by `Lpf2::Hub`.
     *
     * Shared ownership: `Hub::getPort()` hands out `std::shared_ptr`s and the
     * object may outlive its Hub. On BLE disconnect the port reports no
     * device (held devices detach) and re-attaches them when the hub
     * reconnects with the same devices. Once the Hub is destroyed the port is
     * inert: every member no-ops and devices stay detached.
     */
    class Port : public Lpf2::Port
    {
        friend class Lpf2::Hub;
    public:
        Port(Hub *remote) : m_remote(remote) {};

        void _update() override;

        int writeData(uint8_t modeNum, const std::vector<uint8_t> &data) override;
        bool isDeviceConnected() override;
        int setMode(uint8_t mode, float delta = 1.0f) override;
        int setModeCombo(uint8_t idx, const std::vector<float>& deltas = {}) override;

        void startPower(int8_t pw) override;
        void setAccTime(uint16_t accTime, AccelerationProfile accProfile = 1) override;
        void setDecTime(uint16_t decTime, AccelerationProfile decProfile = 1) override;
        void startSpeed(int8_t speed, uint8_t maxPower = 100, uint8_t useProfile = 0) override;
        void startSpeedForTime(uint16_t time, int8_t speed = 100, uint8_t maxPower = 100, BrakingStyle endState = BrakingStyle::HOLD, uint8_t useProfile = 0) override;
        void startSpeedForDegrees(uint32_t degrees, int8_t speed = 100, uint8_t maxPower = 100, BrakingStyle endState = BrakingStyle::HOLD, uint8_t useProfile = 0) override;
        void gotoAbsPosition(int32_t absPos, uint8_t speed = 100, uint8_t maxPower = 100, BrakingStyle endState = BrakingStyle::HOLD, uint8_t useProfile = 0) override;
        void presetEncoder(int32_t pos) override;

        PortNum getPortNum() const { return m_portNum; }

    protected:
        std::atomic<Hub *> m_remote; // nulled by ~Hub
        DeviceType m_lastDevType = DeviceType::UNKNOWNDEVICE;
        PortNum m_portNum = 0;

        static inline const uint8_t startupAndCompletion = 0x10;
    };
}; // namespace Lpf2::Remote
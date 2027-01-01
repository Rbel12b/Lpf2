/**
 *  Copyright (C) 2027 - Rbel12b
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

#include <functional>
#include <list>
#include <string>

#include "Lpf2/Hub.hpp"

namespace Lpf2
{
    /**
     * @brief High-level access to a LEGO hub or Powered Up remote over BLE.
     *
     * Wraps a `Hub`: finds it, reconnects to it, finds the motors, lights and
     * sensors on its ports and reports input through callbacks.
     *
     * Call `update()` all the time. It makes all callbacks, so they run in the
     * task that calls it, and may use every member of this class except
     * `connect()`, `update()` and `wait()`. Use all SimpleHubs from one task.
     *
     * Outputs are states, not commands: a value is sent when it changes, and sent
     * again when its device is plugged in (again) or the hub reconnects.
     *
     * Interface idea: esp32_PoweredUp by Geert Roumen
     * (https://github.com/lemio/esp32_PoweredUp).
     */
    class SimpleHub
    {
    public:
        /**
         * @brief Press and release events of one button of a remote.
         */
        class Button
        {
            friend class SimpleHub;

        public:
            /**
             * @param repeatMs also call it every repeatMs while held (0 = once per press)
             */
            void onPressed(std::function<void()> callback, uint32_t repeatMs = 0);
            void onReleased(std::function<void()> callback);
            bool isPressed() const { return m_pressed; }

        private:
            void update(bool pressed);

            std::function<void()> m_onPressed, m_onReleased;
            uint32_t m_repeatMs = 0;
            size_t m_lastCall = 0;
            bool m_pressed = false;
        };

        /**
         * @brief One side of a remote. It reports one button at a time.
         */
        struct RemoteButtons
        {
            Button up, stop, down;
        };

        /**
         * @param type kind of hub to connect to; UNKNOWNHUB = any, but no remote
         * @param address Bluetooth address of the hub; empty = any
         */
        explicit SimpleHub(HubType type = HubType::UNKNOWNHUB, const std::string &address = "");
        ~SimpleHub();

        SimpleHub(const SimpleHub &) = delete;
        SimpleHub &operator=(const SimpleHub &) = delete;

        /**
         * @brief Search for the hub and wait until it is connected.
         *
         * Optional: `update()` searches too, without waiting.
         * @returns false if it was not found in time
         */
        bool connect(uint32_t timeoutMs = 30000);

        /**
         * @brief Service the connection and make the callbacks. Blocks for up
         * to a few seconds while it connects to a hub it has found.
         */
        void update();

        /**
         * @brief Like a delay, but calls `update()` meanwhile.
         */
        void wait(uint32_t ms);

        bool isConnected() { return m_hub.isConnected(); }

        /**
         * @brief The wrapped hub, for everything this class has no member for.
         */
        Hub &hub() { return m_hub; }

        /**
         * @brief Power of the first motor found on the ports A to D, -100 to 100.
         */
        void setMotor(int power);

        /**
         * @brief Power of the motor on a port, -100 to 100.
         */
        void setMotor(PortNum port, int power);

        /**
         * @brief Brightness of the first light found on the ports A to D, 0 to 100.
         */
        void setLight(int brightness);

        void setLedColor(ColorIDX color);
        void setLedRgb(uint8_t r, uint8_t g, uint8_t b);

        /**
         * @brief The button on the hub.
         */
        void onButtonPressed(std::function<void()> callback) { m_button.onPressed(callback); }
        void onButtonReleased(std::function<void()> callback) { m_button.onReleased(callback); }

        using DistanceCallback = std::function<void(int distance)>;
        using TiltCallback = std::function<void(int x, int y)>;

        /**
         * @brief Distance (0 to 10) seen by a WeDo 2.0 motion sensor or a Boost
         * color & distance sensor: the first one found, or the one on @p port.
         */
        void onDistanceChanged(DistanceCallback callback);
        void onDistanceChanged(PortNum port, DistanceCallback callback);

        /**
         * @brief Angles (degrees) of a WeDo 2.0 tilt sensor or of the tilt
         * sensor in a Move Hub: the first one found, or the one on @p port.
         */
        void onTiltChanged(TiltCallback callback);
        void onTiltChanged(PortNum port, TiltCallback callback);

        /**
         * @brief The buttons on one side of a Powered Up remote.
         */
        RemoteButtons &remoteButtons(PoweredUpRemoteHubPort side)
        {
            return side == PoweredUpRemoteHubPort::RIGHT ? m_right : m_left;
        }

    private:
        static constexpr int ANY_PORT = -1;

        enum class Kind
        {
            MOTOR,
            LIGHT,
            DISTANCE,
            TILT,
        };

        struct Output
        {
            Kind kind;
            int port;
            int value;
            const Port *sentTo = nullptr; // port that has the value
        };

        struct Sensor
        {
            Kind kind;
            int port;
            std::function<void(int, int)> callback;
            bool valid = false; // x and y were reported
            int x = 0, y = 0;
        };

        static bool matches(Kind kind, DeviceType type);

        void search();
        void endSearch();
        std::shared_ptr<Port> findPort(Kind kind, int port);
        void setOutput(Kind kind, int port, int value);
        void updateOutput(Output &output);
        void updateLed();
        void updateSensor(Sensor &sensor);
        void updateRemoteButtons(RemoteButtons &buttons, PoweredUpRemoteHubPort side);

        // The hub that uses the BLE scan, which all hubs share
        static SimpleHub *s_searching;
        static size_t s_searchStart;

        Hub m_hub;
        HubType m_type;
        std::string m_address;

        std::list<Output> m_outputs; // lists: callbacks may add entries
        std::list<Sensor> m_sensors;

        uint8_t m_ledMode = 0; // 0 = color number, 1 = RGB
        std::vector<uint8_t> m_ledData; // empty = never set
        bool m_ledSent = false;

        bool m_infoReady = false; // since the connection was made
        Button m_button;
        RemoteButtons m_left, m_right;
    };
}; // namespace Lpf2

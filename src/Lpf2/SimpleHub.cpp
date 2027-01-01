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

#include "Lpf2/SimpleHub.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/log/log.h"

#include <algorithm>

namespace Lpf2
{
    namespace
    {
        constexpr size_t SEARCH_TIME_MS = 2000; // then another hub may search

        /// Plugged in, described, and its default mode was selected: a mode
        /// selected earlier would be overwritten by that.
        bool isReady(Port &port)
        {
            return port.isDeviceConnected() && port.getActiveModes() != 0;
        }

        void selectMode(Port &port, uint8_t mode)
        {
            if (port.getActiveModes() != (1u << mode))
                port.setMode(mode);
        }
    } // namespace

    SimpleHub *SimpleHub::s_searching = nullptr;
    size_t SimpleHub::s_searchStart = 0;

    // ---- Button ------------------------------------------------------------

    void SimpleHub::Button::onPressed(std::function<void()> callback, uint32_t repeatMs)
    {
        m_onPressed = callback;
        m_repeatMs = repeatMs;
    }

    void SimpleHub::Button::onReleased(std::function<void()> callback)
    {
        m_onReleased = callback;
    }

    void SimpleHub::Button::update(bool pressed)
    {
        const size_t now = LPF2_GET_TIME();
        const bool changed = pressed != m_pressed;
        m_pressed = pressed;

        // Copies: a callback may replace itself
        if (pressed && (changed || (m_repeatMs && now - m_lastCall >= m_repeatMs)))
        {
            m_lastCall = now;
            if (auto callback = m_onPressed)
                callback();
        }
        else if (!pressed && changed)
        {
            if (auto callback = m_onReleased)
                callback();
        }
    }

    // ---- Connection --------------------------------------------------------

    SimpleHub::SimpleHub(HubType type, const std::string &address)
        : m_type(type), m_address(address)
    {
    }

    SimpleHub::~SimpleHub()
    {
        endSearch();
    }

    bool SimpleHub::connect(uint32_t timeoutMs)
    {
        const size_t start = LPF2_GET_TIME();
        while (!isConnected())
        {
            if (LPF2_GET_TIME() - start >= timeoutMs)
                return false;
            update();
            vTaskDelay(1);
        }
        return true;
    }

    void SimpleHub::wait(uint32_t ms)
    {
        const size_t start = LPF2_GET_TIME();
        do
        {
            update();
            vTaskDelay(1);
        } while (LPF2_GET_TIME() - start < ms);
    }

    void SimpleHub::endSearch()
    {
        if (s_searching == this)
            s_searching = nullptr;
    }

    void SimpleHub::search()
    {
        const size_t now = LPF2_GET_TIME();

        if (s_searching != this)
        {
            if (s_searching && now - s_searchStart < SEARCH_TIME_MS)
                return; // another hub's turn

            // Known devices need no description from the hub
            if (DeviceDescRegistry::instance().count() == 0)
                DeviceDescRegistry::registerDefault();

            s_searching = this;
            s_searchStart = now;
            if (m_address.empty())
            {
                m_hub.init();
            }
            else
            {
                m_hub.init(m_address);
                m_address.clear(); // m_hub keeps it
            }
            return;
        }

        if (m_hub.isConnecting())
        {
            const HubType type = m_hub.getHubType();
            const bool wanted = m_type == HubType::UNKNOWNHUB
                                    ? type != HubType::POWERED_UP_REMOTE
                                    : type == m_type;
            if (wanted && m_hub.connectHub())
                LPF2_LOG_I("Connected to %s", m_hub.getName().c_str());
            endSearch();
        }
        else if (now - s_searchStart >= SEARCH_TIME_MS)
        {
            endSearch(); // search again unless another hub is waiting
        }
    }

    void SimpleHub::update()
    {
        m_hub.update(); // also while disconnected: the ports drop their devices

        if (!m_hub.isConnected())
            search();

        updateLed();
        for (auto &output : m_outputs)
            updateOutput(output);

        const bool connected = m_hub.isConnected();
        // Until the hub has reported its button, the state is that of the last connection
        m_infoReady = connected && (m_infoReady || m_hub.infoReady());
        m_button.update(m_infoReady && m_hub.getHubPropStr(HubPropertyType::BUTTON) == "Up");
        if (connected && m_hub.getHubType() == HubType::POWERED_UP_REMOTE)
        {
            updateRemoteButtons(m_left, PoweredUpRemoteHubPort::LEFT);
            updateRemoteButtons(m_right, PoweredUpRemoteHubPort::RIGHT);
        }
        else
        {
            for (auto *side : {&m_left, &m_right})
                for (auto *button : {&side->up, &side->stop, &side->down})
                    button->update(false);
        }
        for (auto &sensor : m_sensors)
            updateSensor(sensor);
    }

    // ---- Devices -----------------------------------------------------------

    bool SimpleHub::matches(Kind kind, DeviceType type)
    {
        switch (type)
        {
        case DeviceType::SIMPLE_MEDIUM_LINEAR_MOTOR:
        case DeviceType::TRAIN_MOTOR:
        case DeviceType::MEDIUM_LINEAR_MOTOR:
        case DeviceType::MOVE_HUB_MEDIUM_LINEAR_MOTOR:
        case DeviceType::DUPLO_TRAIN_BASE_MOTOR:
        case DeviceType::TECHNIC_LARGE_LINEAR_MOTOR:
        case DeviceType::TECHNIC_XLARGE_LINEAR_MOTOR:
        case DeviceType::TECHNIC_MEDIUM_ANGULAR_MOTOR:
        case DeviceType::TECHNIC_LARGE_ANGULAR_MOTOR:
        case DeviceType::TECHNIC_MEDIUM_ANGULAR_MOTOR_GREY:
        case DeviceType::TECHNIC_LARGE_ANGULAR_MOTOR_GREY:
            return kind == Kind::MOTOR;
        case DeviceType::LIGHT:
            return kind == Kind::LIGHT;
        case DeviceType::MOTION_SENSOR:
        case DeviceType::COLOR_DISTANCE_SENSOR:
            return kind == Kind::DISTANCE;
        case DeviceType::TILT_SENSOR:
        case DeviceType::MOVE_HUB_TILT_SENSOR:
            return kind == Kind::TILT;
        default:
            return false;
        }
    }

    /// The ready device of this kind on the port, or on the first port that has one.
    std::shared_ptr<Port> SimpleHub::findPort(Kind kind, int port)
    {
        if (!m_hub.isConnected())
            return nullptr;
        if (port != ANY_PORT)
        {
            auto found = m_hub.getPort((PortNum)port);
            return matches(kind, found->getDeviceType()) && isReady(*found) ? found : nullptr;
        }
        for (int num : {0, 1, 2, 3, (int)MoveHubPort::TILT})
        {
            if (auto found = findPort(kind, num))
                return found;
        }
        return nullptr;
    }

    void SimpleHub::setOutput(Kind kind, int port, int value)
    {
        for (auto &output : m_outputs)
        {
            if (output.kind != kind || output.port != port)
                continue;
            if (output.value != value)
            {
                output.value = value;
                output.sentTo = nullptr;
            }
            updateOutput(output);
            return;
        }
        m_outputs.push_back({kind, port, value});
        updateOutput(m_outputs.back());
    }

    void SimpleHub::updateOutput(Output &output)
    {
        auto port = findPort(output.kind, output.port);
        if (port.get() == output.sentTo)
            return;
        output.sentTo = port.get();
        if (!port)
            return; // sent when the device is back
        if (output.kind == Kind::LIGHT)
            port->writeData(0, {(uint8_t)(output.value / 10)}); // raw range: 0 to 10
        else
            port->startPower(output.value);
    }

    void SimpleHub::setMotor(int power)
    {
        setOutput(Kind::MOTOR, ANY_PORT, std::clamp(power, -100, 100));
    }

    void SimpleHub::setMotor(PortNum port, int power)
    {
        setOutput(Kind::MOTOR, port, std::clamp(power, -100, 100));
    }

    void SimpleHub::setLight(int brightness)
    {
        setOutput(Kind::LIGHT, ANY_PORT, std::clamp(brightness, 0, 100));
    }

    void SimpleHub::setLedColor(ColorIDX color)
    {
        const std::vector<uint8_t> data = {(uint8_t)color};
        if (m_ledMode != 0 || m_ledData != data)
        {
            m_ledMode = 0;
            m_ledData = data;
            m_ledSent = false;
        }
        updateLed();
    }

    void SimpleHub::setLedRgb(uint8_t r, uint8_t g, uint8_t b)
    {
        const std::vector<uint8_t> data = {r, g, b};
        if (m_ledMode != 1 || m_ledData != data)
        {
            m_ledMode = 1;
            m_ledData = data;
            m_ledSent = false;
        }
        updateLed();
    }

    void SimpleHub::updateLed()
    {
        if (m_ledData.empty())
            return;
        if (!m_hub.isConnected())
        {
            m_ledSent = false;
            return;
        }

        PortNum portNum = (PortNum)PoweredUpHubPort::LED; // the same on most hubs
        if (m_hub.getHubType() == HubType::POWERED_UP_REMOTE)
            portNum = (PortNum)PoweredUpRemoteHubPort::LED;
        else if (m_hub.getHubType() == HubType::DUPLO_TRAIN_HUB)
            portNum = (PortNum)DuploTrainHubPort::LED;

        auto port = m_hub.getPort(portNum);
        if (!port || !isReady(*port))
        {
            m_ledSent = false;
            return;
        }
        if (m_ledSent)
            return;
        selectMode(*port, m_ledMode);
        port->writeData(m_ledMode, m_ledData);
        m_ledSent = true;
    }

    void SimpleHub::onDistanceChanged(DistanceCallback callback)
    {
        m_sensors.push_back({Kind::DISTANCE, ANY_PORT, [callback](int x, int) { callback(x); }});
    }

    void SimpleHub::onDistanceChanged(PortNum port, DistanceCallback callback)
    {
        m_sensors.push_back({Kind::DISTANCE, port, [callback](int x, int) { callback(x); }});
    }

    void SimpleHub::onTiltChanged(TiltCallback callback)
    {
        m_sensors.push_back({Kind::TILT, ANY_PORT, callback});
    }

    void SimpleHub::onTiltChanged(PortNum port, TiltCallback callback)
    {
        m_sensors.push_back({Kind::TILT, port, callback});
    }

    void SimpleHub::updateSensor(Sensor &sensor)
    {
        auto port = findPort(sensor.kind, sensor.port);
        if (!port)
        {
            sensor.valid = false;
            return;
        }

        // Motion sensor: DETECT, tilt sensors: ANGLE, color & distance sensor: DIST
        const uint8_t mode = port->getDeviceType() == DeviceType::COLOR_DISTANCE_SENSOR ? 1 : 0;
        selectMode(*port, mode);
        if (mode >= port->getModeCount() || port->getModes()[mode].rawData.empty())
            return; // no value yet

        const int x = (int)port->getValue(mode, 0);
        const int y = sensor.kind == Kind::TILT ? (int)port->getValue(mode, 1) : 0;
        if (sensor.valid && x == sensor.x && y == sensor.y)
            return;
        sensor.valid = true;
        sensor.x = x;
        sensor.y = y;
        if (sensor.callback)
            sensor.callback(x, y);
    }

    void SimpleHub::updateRemoteButtons(RemoteButtons &buttons, PoweredUpRemoteHubPort side)
    {
        auto port = m_hub.getPort((PortNum)side);
        const ButtonState state = port ? (ButtonState)(uint8_t)(int8_t)port->getValue(0, 0) : ButtonState::RELEASED;
        buttons.up.update(state == ButtonState::UP);
        buttons.stop.update(state == ButtonState::STOP);
        buttons.down.update(state == ButtonState::DOWN);
    }
}; // namespace Lpf2

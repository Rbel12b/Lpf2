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

#include "Lpf2/Virtual/Port.hpp"
#include <memory>
#include <utility>

namespace Lpf2::Virtual
{
    Port::~Port()
    {
        if (auto dev = emulated())
            dev->setValueChangeCallback(nullptr);
    }

    std::shared_ptr<Virtual::Device> Port::emulated() const
    {
        Lpf2::Utils::MutexLock lock(m_emulatedMutex);
        return m_emulatedDevice;
    }

    void Port::_update()
    {
        if (auto dev = emulated())
            dev->update();
    }

    int Port::writeData(uint8_t modeNum, const std::vector<uint8_t> &data)
    {
        auto dev = emulated();
        if (!dev)
            return 0;
        return dev->writeData(modeNum, data);
    }

    bool Port::isDeviceConnected()
    {
        return (bool)emulated();
    }

    int Port::setMode(uint8_t mode, float delta)
    {
        auto dev = emulated();
        if (!dev)
            return 1;
        storeModeDelta(mode, delta);
        const int ret = dev->setMode(mode);
        if (ret == 0)
            noteActiveMode(mode);
        return ret;
    }

    int Port::setModeCombo(uint8_t idx, const std::vector<float>& deltas)
    {
        auto dev = emulated();
        if (!dev)
            return 1;
        storeComboDeltas(idx, deltas);
        const int ret = dev->setModeCombo(idx);
        if (ret == 0)
            noteActiveCombo(idx);
        return ret;
    }

    void Port::startPower(int8_t pw)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->startPower(pw);
    }

    void Port::setAccTime(uint16_t accTime, AccelerationProfile accProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->setAccTime(accTime, accProfile);
    }

    void Port::setDecTime(uint16_t decTime, AccelerationProfile decProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->setDecTime(decTime, decProfile);
    }

    void Port::startSpeed(int8_t speed, uint8_t maxPower, uint8_t useProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->startSpeed(speed, maxPower, useProfile);
    }

    void Port::startSpeedForTime(uint16_t time, int8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->startSpeedForTime(time, speed, maxPower, endState, useProfile);
    }

    void Port::startSpeedForDegrees(uint32_t degrees, int8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->startSpeedForDegrees(degrees, speed, maxPower, endState, useProfile);
    }

    void Port::gotoAbsPosition(int32_t absPos, uint8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->gotoAbsPosition(absPos, speed, maxPower, endState, useProfile);
    }

    void Port::presetEncoder(int32_t pos)
    {
        auto dev = emulated();
        if (!dev)
            return;
        dev->presetEncoder(pos);
    }

    void Port::attachDevice(std::shared_ptr<Virtual::Device> device)
    {
        if (!device)
        {
            detachDevice(); // like an unplug: typed device kept, detached
            return;
        }

        std::shared_ptr<Virtual::Device> old;
        {
            Lpf2::Utils::MutexLock lock(m_emulatedMutex);
            old = std::exchange(m_emulatedDevice, device);
        }
        if (old && old != device)
            old->setValueChangeCallback(nullptr);

        m_deviceType = device->getDeviceType();
        m_modeData = device->getModes();
        m_modeCombos = device->getModeCombos();
        m_capabilities = device->getCapabilities();
        m_inModesMask = device->getInputModes();
        m_outModesMask = device->getOutputModes();
        m_fwVersion = device->getFwVersion();
        m_hwVersion = device->getHwVersion();
        // An emulated device holds data for every mode; until a program
        // selects one, its default mode is the one in use.
        noteActiveMode((uint8_t)getDefaultMode(m_deviceType));

        device->setValueChangeCallback(std::bind(&Port::deviceValueChangeCallback, this, std::placeholders::_1));

        // Like a (re-)plug: re-attach the kept typed device if the same
        // factory handles the new emulated device, otherwise drop it (the
        // next device() call builds a new one).
        notifyUnplugged();
        syncDevice(false);
    }

    void Port::detachDevice()
    {
        std::shared_ptr<Virtual::Device> old;
        {
            Lpf2::Utils::MutexLock lock(m_emulatedMutex);
            old = std::move(m_emulatedDevice);
            m_emulatedDevice = nullptr;
        }
        // The device may outlive this port: drop the callback capturing `this`.
        if (old)
            old->setValueChangeCallback(nullptr);

        m_deviceType = DeviceType::UNKNOWNDEVICE;
        m_modeData.clear();
        m_modeCombos.clear();
        clearActiveModes();
        m_capabilities = 0;
        m_inModesMask = 0;
        m_outModesMask = 0;

        notifyUnplugged();
        syncDevice(false); // like an unplug: typed device kept, detached
    }

    void Port::deviceValueChangeCallback(uint8_t modeNum)
    {
        if (auto dev = emulated())
            m_modeData = dev->getModes();
        fireValueChangeCallback(modeNum);
    }
}; // namespace Lpf2::Virtual
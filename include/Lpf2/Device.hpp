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
#include "Lpf2/LWPConst.hpp"
#include <atomic>
#include <memory>

using DeviceCapabilityId = uint32_t;

namespace Lpf2
{
    class Port;

    /**
     * Devices are always owned through `std::shared_ptr` (the Port and every
     * consumer share them), so `shared_from_this()` / `weak_from_this()` are
     * available from `init()` on.
     */
    class Device : public std::enable_shared_from_this<Device>
    {
        friend class Port;

    public:
        Device() {};
        virtual ~Device() = default;

        virtual bool init() = 0;
        virtual void update() = 0;
        virtual const char *name() const = 0;

        virtual bool hasCapability(DeviceCapabilityId id) const = 0;
        virtual void *getCapability(DeviceCapabilityId id) = 0;

        virtual DeviceType getDeviceType() const = 0;
        virtual const std::vector<Mode> &getModes() const = 0;
        virtual std::vector<uint16_t> getModeCombos() const = 0;
        virtual uint8_t getModeCount() const = 0;
        virtual Version getFwVersion() const = 0;
        virtual Version getHwVersion() const = 0;

        /**
         * @returns mode bitmask
         */
        virtual uint16_t getInputModes() const = 0;

        /**
         * @returns mode bitmask
         */
        virtual uint16_t getOutputModes() const = 0;

        virtual uint8_t getCapabilities() const = 0;
        virtual int writeData(uint8_t modeNum, const std::vector<uint8_t> &data) = 0;
        virtual int setMode(uint8_t mode, float delta = 1.0f) = 0;
        virtual int setModeCombo(uint8_t idx, const std::vector<float>& deltas = {}) = 0;

        /**
         * @brief Whether this device is live: attached to its port and plugged in.
         *
         * Starts `true`. The owning Port keeps the device across an unplug:
         * - unplug → `false`; the Port keeps the device (detached).
         * - re-plug of a device the same factory handles (e.g. the same
         *   motor, or another encoder motor) → the Port re-attaches this
         *   same object, re-runs `init()`, and this is `true` again.
         * - different kind of device plugged in, or the Port destroyed →
         *   removed: `false` for good (see `_removed()`).
         *
         * Consumers may hold the `std::shared_ptr<Device>` from
         * `Port::device()` across all of this. Every member of a port-backed
         * device calls `_exists()` first and fails silently (no-op / default
         * return value) while it is `false`, so a handle never touches an
         * empty port or a device of another kind.
         */
        bool _exists() const { return m_exists.load(); }

        /**
         * @brief Whether the Port has permanently dropped this device.
         *
         * Once `true`, the device never becomes live again; get the current
         * one with `Port::device()`.
         */
        bool _removed() const { return m_removed.load(); }

    protected:
        /**
         * @brief Hook fired once by the Port when it permanently drops this
         * device (not on a plain unplug).
         *
         * Runs while the Port is still alive, possibly long before the
         * destructor (consumers may still hold a shared_ptr). Override to
         * undo anything registered on the port (e.g. a value-change callback
         * capturing `this`). The destructor must not touch the port: it may
         * already be gone. Default: no-op.
         */
        virtual void _onRemoved() {}

        /**
         * @brief Hook fired by the Port when this device goes from attached to
         * detached (unplug), right after `_exists()` turned `false`.
         *
         * Not fired on permanent removal (`_onRemoved()` covers that). Override
         * to propagate the unplug to anything the device owns (e.g. a port
         * expander detaches the devices on its sub-ports). Must not block;
         * runs on the task that polls the port. Default: no-op.
         */
        virtual void _onDetached() {}

    private:
        /// Called by Port on unplug: device kept, members no-op.
        void _detach()
        {
            if (m_exists.exchange(false) && !m_removed.load())
                _onDetached();
        }

        /// Called by Port on re-plug, before init(). No-op once removed.
        bool _attach()
        {
            if (m_removed.load())
                return false;
            m_exists = true;
            return true;
        }

        /// Called by Port: drop for good, then fire _onRemoved() once.
        void _remove()
        {
            m_exists = false;
            if (!m_removed.exchange(true))
                _onRemoved();
        }

        std::atomic<bool> m_exists{true};
        std::atomic<bool> m_removed{false};
    };
}; // namespace Lpf2
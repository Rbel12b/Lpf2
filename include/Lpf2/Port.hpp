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
#include "Lpf2/Device.hpp"
#include "Lpf2/DeviceDesc.hpp"
#include "Lpf2/Util/mutex.hpp"
#include <memory>
#include <atomic>

namespace Lpf2
{
    class DeviceFactory;

    class Port
    {
    public:
        /**
         * @brief Drops the attached device (marks it removed, see
         * `Device::_exists()`). Consumers still holding its shared_ptr keep
         * a valid object whose members no-op.
         */
        virtual ~Port();

        /**
         * @brief Poll the port.
         *
         * Non-virtual. Calls the subclass-implemented `_update()` (hardware /
         * transport poll), then tracks the port's existing device: detaches
         * it on unplug, re-attaches the same object when a device of the
         * same kind is plugged back in, removes it when another kind is
         * plugged in, and forwards `update()` to it while attached. Does not
         * construct new devices — `device()` does that lazily.
         */
        void update();

        /**
         * @brief Optional one-shot initialisation hook.
         * Default no-op; overridden by ports that need setup before first update().
         */
        virtual void init() {}

        /**
         * @brief Enable/disable the port.
         *
         * When disabled, `update()` returns immediately without polling the
         * transport or forwarding to the attached device. Use this to pause a
         * port temporarily (e.g. while another task drives the same hardware)
         * without tearing down the device wrapper. Call `disable(false)` to
         * resume normal polling.
         *
         * @param disable true to disable, false to re-enable
         */
        void disable(bool disable = true)
        {
            if (m_disabled == disable)
                return;
            m_disabled = disable;
            _onDisable(disable);
        }

        /**
         * @brief Re-enable a previously disabled port.
         *
         * Convenience helper equivalent to `disable(false)`.
         */
        void enable() { disable(false); }

        /**
         * @brief Query the port's disabled state.
         */
        bool isDisabled() const { return m_disabled; }

        /**
         * @brief Run device-factory resolution.
         * Constructs a typed Device via DeviceRegistry when none is kept and
         * a handled device is plugged in. Tracking of a kept device (detach,
         * re-attach, removal) is left to `update()`. Called from device();
         * rarely needs to be called directly.
         */
        void manageDevice() { syncDevice(true); }

        /**
         * @brief Current device, attaching one via factory if needed.
         *
         * If the port reports a connected device but no Device has been
         * constructed yet, this runs `manageDevice()` to resolve a factory
         * and attach the typed wrapper, then returns it. Returns an empty
         * shared_ptr when nothing is connected.
         *
         * The port and every caller share ownership of the returned device,
         * and the handle tracks the physical port:
         * - unplugged: the port keeps the device, `Device::_exists()` is
         *   `false` and its members fail silently (no-op / default value);
         * - re-plugged with a device the same factory handles: the same
         *   object is re-attached (`init()` re-run) and works again — the
         *   held handle needs no refresh;
         * - another kind of device plugged in, or the port destroyed: the
         *   device is removed for good (`Device::_removed()`); call
         *   `device()` again for the new one.
         */
        std::shared_ptr<Device> device();

        virtual int writeData(uint8_t modeNum, const std::vector<uint8_t> &data) = 0;

        /**
         * @brief set motor power
         * @param pw motor power:
         * -100 - 0 -> CCW, 0 - 100 -> CW
         */
        virtual void startPower(int8_t pw) = 0;

        /**
         * @brief set acceleration time/profile for a motor
         * @param accTime acceleration time in ms
         * @param accProfile acceleration profile to use, ???, use 1
         */
        virtual void setAccTime(uint16_t accTime, AccelerationProfile accProfile = 1) = 0;

        /**
         * @brief set deceleration time/profile for a motor
         * @param decTime acceleration time in ms
         * @param decProfile deceleration profile to use, ???, use 1
         */
        virtual void setDecTime(uint16_t decTime, AccelerationProfile decProfile = 1) = 0;

        /**
         * @brief start motor with speed
         * @param speed speed:
         * -100 - 0 -> CCW, 0 - 100 -> CW
         * @param maxPower max motor power, absolute value, 0-100%
         * @param useProfile
            0x0000000? -> Acc.- profile
            0x000000?0 -> Decc.- profile
         */
        virtual void startSpeed(int8_t speed, uint8_t maxPower, uint8_t useProfile = 0) = 0;

        /**
         * @brief start motor with speed for [time] ms
         * @param time time in ms
         * @param speed speed: -100 - 0 -> CCW, 0 - 100 -> CW
         * @param maxPower max motor power
         * @param endState what happens after command is finished
         * @param useProfile
            0x0000000? -> Acc.- profile
            0x000000?0 -> Decc.- profile
         */
        virtual void startSpeedForTime(uint16_t time, int8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile = 0) = 0;

        /**
         * @brief start motor with speed for [degrees]°
         * @param degrees degrees to move (positive value, use speed for CCW movement)
         * @param speed speed: -100 - 0 -> CCW, 0 - 100 -> CW
         * @param maxPower max motor power
         * @param endState what happens after command is finished
         * @param useProfile
            0x0000000? -> Acc.- profile
            0x000000?0 -> Decc.- profile
         */
        virtual void startSpeedForDegrees(uint32_t degrees, int8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile = 0) = 0;

        /**
         * @brief got to absolute position (motor)
         * @param absPos absolute position
         * @param speed speed: 0 - 100
         * @param maxPower max motor power
         * @param endState what happens after command is finished
         * @param useProfile
            0x0000000? -> Acc.- profile
            0x000000?0 -> Decc.- profile
         */
        virtual void gotoAbsPosition(int32_t absPos, uint8_t speed, uint8_t maxPower, BrakingStyle endState, uint8_t useProfile = 0) = 0;

        /**
         * @brief preset encoder, also stops motors
         * @param pos position to set the encoder to
         */
        virtual void presetEncoder(int32_t pos) = 0;

        /**
         * @brief uses writeData with mode 0 to set the color idx
         * (works with an rgb led - hub led)
         */
        void setRgbColorIdx(ColorIDX idx);

        /**
         * @brief uses writeData with mode 1 to set the color
         * (works with an rgb led - hub led)
         */
        void setRgbColor(uint8_t r, uint8_t g, uint8_t b);

        /**
         * @brief Select the mode of the connected device,
         * has no effect when isDeviceConnected() == false
         * @param mode mode number
         * @param delta minimum change threshold for the value-change callback (1 = fire on any int-unit change)
         * @returns 0 if succesful
         */
        virtual int setMode(uint8_t mode, float delta = 1.0f) = 0;

        /**
         * @brief Set the mode combination of the connected device,
         * has no effect when isDeviceConnected() == false
         * @param idx the mode combo index (from getModeCombos())
         * @param deltas per-mode delta thresholds (indexed by position in combo bitmask); empty uses default of 1
         * @returns 0 if succesful
         */
        virtual int setModeCombo(uint8_t idx, const std::vector<float>& deltas = {}) = 0;

        virtual bool isDeviceConnected() = 0;

        /**
         * @brief Modes the device currently sends data for, as a bitmask
         * (bit n = mode n): the selected mode, or every mode of the active
         * combo. 0 while not known (no device, nothing selected yet).
         *
         * The default returns what the subclass recorded with
         * noteActiveMode() / noteActiveCombo() / clearActiveModes().
         */
        virtual uint16_t getActiveModes() const { return m_activeModes.load(); }

        static float getValue(const Mode &modeData, const std::vector<uint8_t> &raw, uint8_t dataSet);
        static float getValue(const Mode &modeData, uint8_t dataSet);
        float getValue(uint8_t modeNum, const std::vector<uint8_t> &raw, uint8_t dataSet) const;
        float getValue(uint8_t modeNum, uint8_t dataSet) const;
        static std::string formatValue(float value, const Mode &modeData);
        static std::string getValueStr(const Mode &modeData);
        std::string getValueStr(uint8_t modeNum) const;

        DeviceType getDeviceType() const { return m_deviceType; }
        uint8_t getModeCount() const { return m_modeData.size(); }
        uint8_t getViewCount() const { return m_viewCount; }
        const std::vector<Mode> &getModes() const { return m_modeData; }
        uint8_t getModeComboCount() const { return m_comboNum; }
        const std::vector<uint16_t> &getModeCombos() const { return m_modeCombos; }

        uint16_t getModeCombo(uint8_t combo) const
        {
            if (combo >= m_comboNum || combo >= 16)
                return 0;
            return m_modeCombos[combo];
        }

        /**
         * @returns mode bitmask
         */
        uint16_t getInputModes() const { return m_inModesMask; }
        /**
         * @returns mode bitmask
         */
        uint16_t getOutputModes() const { return m_outModesMask; }
        uint8_t getCapabilities() const
        {
            // Always reflect combinable bit from actual combo count, regardless of descriptor.
            return m_comboNum > 0 ? (m_capabilities | 0x04) : m_capabilities;
        }

        Version getFwVersion() const { return m_fwVersion; }
        Version getHwVersion() const { return m_hwVersion; }

        std::string getInfoStr();

        /**
         * @brief Set the port data from a device descriptor,
         * the function will check if the device type matches before setting the data
         * @param desc Device descriptor to set from
         */
        void setFromDesc(const DeviceDescriptor *desc)
        {
            if (!desc || desc->type != m_deviceType)
                return;
            m_rawDataSizeEnsured = false;
            m_modeData = desc->modes;
            m_modeCount = m_modeData.size();
            m_viewCount = 0; // TODO: add to desc
            m_modeCombos = desc->combos;
            m_comboNum = 0;
            for (auto c : m_modeCombos)
            {
                if (c == 0) break;
                m_comboNum++;
            }
            m_capabilities = desc->caps;
            m_inModesMask = desc->inModesMask;
            m_outModesMask = desc->outModesMask;
            m_fwVersion = desc->fwVersion;
            m_hwVersion = desc->hwVersion;
        }

        /**
         * @brief convert speed to a 8 bit raw value
         * @param speed -100..100
         */
        static uint8_t speedToRaw(int8_t speed)
        {
            uint8_t raw;
            if (speed == 0)
            {
                raw = 127;
            }
            else if (speed > 0)
            {
                raw = Utils::map(speed, 0, 100, 0, 126);
            }
            else
            {
                raw = Utils::map(-speed, 0, 100, 255, 128);
            }
            return raw;
        }

        /**
         * @brief convert 8 bit raw value to speed
         * @param raw raw value
         * @returns speed -100..100
         */
        static int8_t rawToSpeed(uint8_t raw)
        {
            int8_t speed;
            if (raw == 127)
            {
                speed = 0;
            }
            else if (raw < 127)
            {
                speed = Utils::map(raw, 0, 126, 0, 100);
            }
            else
            {
                speed = Utils::map(raw, 255, 128, -100, 0);
            }
            return speed;
        }

        /**
         * @brief populates mode data with zeroes (according to format)
         */
        void ensureRawDataSize();

        /**
         * @brief set the calbback that will be called on incoming mode data from the port
         */
        void setValueChangeCallback(ValueChangeCallback callback);

    public:
        static uint8_t getDataSize(uint8_t format);
    protected:
        /**
         * @brief Subclass hook implementing one tick of the underlying
         * transport (UART poll, remote message pump, etc.). Called from the
         * non-virtual `update()`.
         */
        virtual void _update() = 0;

        /**
         * @brief Subclass hook fired when the enable/disable state changes.
         *
         * Called from `disable()` only on transition. Override to release or
         * reacquire transport resources (e.g. deinit/init a UART) while the
         * port is paused. Default: no-op.
         *
         * @param disabled new state — true = just disabled, false = just re-enabled
         */
        virtual void _onDisable(bool disabled) { (void)disabled; }

        static ModeNum getDefaultMode(DeviceType id);
        static bool deviceIsMotor(DeviceType id);

        /**
         * @brief Store the delta threshold for a single mode.
         * Clears the previous-raw snapshot for that mode so the next update
         * starts a fresh comparison.
         */
        void storeModeDelta(uint8_t modeNum, float delta);

        /**
         * @brief Store per-mode deltas for a combo.
         * @param comboIdx combo index (used to resolve bitmask → mode numbers)
         * @param deltas one entry per set bit in the combo bitmask (ascending mode order)
         */
        void storeComboDeltas(uint8_t comboIdx, const std::vector<float>& deltas);

        /**
         * @brief Call m_valueChangeCallback only when the mode's value changed by >= its stored delta.
         * Falls through unconditionally when delta == 0.
         */
        void fireValueChangeCallback(uint8_t modeNum);

        /// Parse a signed 8-bit integer from raw bytes
        static float parseData8(const uint8_t *ptr);

        /// Parse a signed 16-bit little-endian integer from raw bytes
        static float parseData16(const uint8_t *ptr);

        /// Parse a signed 32-bit little-endian integer from raw bytes
        static float parseData32(const uint8_t *ptr);

        /// Parse a 32-bit IEEE-754 little-endian float
        static float parseDataF(const uint8_t *ptr);

        bool m_rawDataSizeEnsured = false;

        /**
         * @brief Set the port data from a device descriptor if available
         */
        void setFromDesc();

    protected:
        /// Record that the device now sends data for `mode` only (a successful setMode()).
        void noteActiveMode(uint8_t mode) { m_activeModes = mode < 16 ? (uint16_t)(1u << mode) : (uint16_t)0; }
        /// Record that the device now sends data for the modes of combo `idx` (a successful setModeCombo()).
        void noteActiveCombo(uint8_t idx) { m_activeModes = idx < m_modeCombos.size() ? m_modeCombos[idx] : (uint16_t)0; }
        /// No device, or its mode is not known (unplug, new device).
        void clearActiveModes() { m_activeModes = 0; }

        /// See getActiveModes(); written by subclasses through the note*() helpers.
        std::atomic<uint16_t> m_activeModes{0};

        DeviceType m_deviceType = DeviceType::UNKNOWNDEVICE;
        uint8_t m_modeCount = 0, m_viewCount = 0;
        std::vector<uint16_t> m_modeCombos;
        uint8_t m_capabilities = 0;
        uint16_t m_inModesMask = 0, m_outModesMask = 0;
        uint8_t m_comboNum = 0;
        Version m_fwVersion = {}, m_hwVersion = {};

        std::vector<Mode> m_modeData;

        ValueChangeCallback m_valueChangeCallback = nullptr;
#if defined(LPF2_USE_FREERTOS)
        mutable Lpf2::Utils::Mutex m_callbackMutex = LPF2_MUTEX_CREATE();
#else
        mutable Lpf2::Utils::Mutex m_callbackMutex;
#endif

        /**
         * @brief Replace the current device.
         *
         * Installs @p newDev (can be nullptr; the port takes shared
         * ownership), created by @p factory, then marks the previous device
         * removed (`Device::_removed()` → true, `_onRemoved()` fired) and
         * drops the port's reference to it. The old object is freed once no
         * consumer holds a shared_ptr to it any more.
         */
        void swapDevice(std::shared_ptr<Device> newDev, const DeviceFactory *factory = nullptr);

        /**
         * @brief Bring the kept device in line with what is plugged in.
         *
         * Unplugged (or type still unknown) → detach. Plugged in and the
         * kept device's factory still matches → re-attach the same object
         * and re-run `init()`. Otherwise → remove it, and if @p create,
         * construct a new one through the factories. With @p create
         * (from `device()`) a kept device is left alone — only `update()`
         * and plug/unplug-style calls track it. An unplug reported by
         * `notifyUnplugged()` since the last call counts as unplug + re-plug
         * even if the device type never read as unknown here.
         * Ports that change device without polling (e.g. Virtual::Port
         * attach/detach) call this with `create = false`.
         */
        void syncDevice(bool create);

        /// First registered factory matching the port's current device.
        const DeviceFactory *findFactory() const;

        /**
         * @brief Record that the physical device went away.
         *
         * Call wherever the subclass learns of an unplug / link loss (remote
         * DETACHED_IO, BLE disconnect, expander sub-port detach). The next
         * `syncDevice()` then detaches the kept device and, if a device of
         * the same kind is already back, re-attaches it with a fresh
         * `init()` — so a disconnect and reconnect that both land between
         * two `update()` calls are not missed. Thread-safe.
         */
        void notifyUnplugged() { m_unplugCount.fetch_add(1); }

        std::shared_ptr<Device> m_device;
        const DeviceFactory *m_deviceFactory = nullptr; // factory that built m_device
        DeviceType m_attachedType = DeviceType::UNKNOWNDEVICE; // port type when m_device was last attached
        std::atomic<uint32_t> m_unplugCount{0}; // bumped by notifyUnplugged()
        uint32_t m_seenUnplugCount = 0;         // m_unplugCount at the last syncDevice(); guarded by m_syncMutex
#if defined(LPF2_USE_FREERTOS)
        mutable Lpf2::Utils::Mutex m_deviceMutex = LPF2_MUTEX_CREATE();
        Lpf2::Utils::Mutex m_syncMutex = LPF2_MUTEX_CREATE(); // serialises syncDevice()
#else
        mutable Lpf2::Utils::Mutex m_deviceMutex;
        Lpf2::Utils::Mutex m_syncMutex; // serialises syncDevice()
#endif

        bool m_disabled = false;

        /// Per-mode delta thresholds (indexed by mode number). 0 = fire on every update.
        std::vector<float> m_deltas;
        /// Per-mode previous raw snapshot used by fireValueChangeCallback for delta comparison.
        std::vector<std::vector<uint8_t>> m_prevRaw;
    };

    /**
     * @brief Base for typed devices backed by a Port (motors, sensors, ...).
     *
     * Every member forwards to the port only while `_exists()` is true; while
     * unplugged or after the port removed this device they fail silently and
     * return a neutral default. Derived classes must do the same: start every
     * member that touches `m_port` with an `_exists()` check. `init()` is
     * re-run on every re-plug of the same object, so it must be idempotent.
     */
    class PortDevice : public Lpf2::Device
    {
    public:
        PortDevice(Port &port) : m_port(port) {}

        DeviceType getDeviceType() const override
        {
            if (!_exists())
                return DeviceType::UNKNOWNDEVICE;
            return m_port.getDeviceType();
        }

        const std::vector<Mode> &getModes() const override
        {
            static const std::vector<Mode> empty;
            if (!_exists())
                return empty;
            return m_port.getModes();
        }

        std::vector<uint16_t> getModeCombos() const override
        {
            if (!_exists())
                return {};
            return m_port.getModeCombos();
        }

        uint8_t getModeCount() const override
        {
            if (!_exists())
                return 0;
            return m_port.getModeCount();
        }

        Version getFwVersion() const override
        {
            if (!_exists())
                return {};
            return m_port.getFwVersion();
        }

        Version getHwVersion() const override
        {
            if (!_exists())
                return {};
            return m_port.getHwVersion();
        }

        /**
         * @returns mode bitmask
         */
        uint16_t getInputModes() const override
        {
            if (!_exists())
                return 0;
            return m_port.getInputModes();
        }

        /**
         * @returns mode bitmask
         */
        uint16_t getOutputModes() const override
        {
            if (!_exists())
                return 0;
            return m_port.getOutputModes();
        }

        uint8_t getCapabilities() const override
        {
            if (!_exists())
                return 0;
            return m_port.getCapabilities();
        }

        virtual int writeData(uint8_t modeNum, const std::vector<uint8_t> &data) override
        {
            if (!_exists())
                return 1;
            return m_port.writeData(modeNum, data);
        }

        virtual int setMode(uint8_t modeNum, float delta = 1.0f) override
        {
            if (!_exists())
                return 1;
            return m_port.setMode(modeNum, delta);
        }

        virtual int setModeCombo(uint8_t idx, const std::vector<float>& deltas = {}) override
        {
            if (!_exists())
                return 1;
            return m_port.setModeCombo(idx, deltas);
        }

    protected:
        Port &m_port;
    };
}; // namespace Lpf2
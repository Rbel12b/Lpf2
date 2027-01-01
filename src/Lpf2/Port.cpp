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

#include "Lpf2/Port.hpp"
#include "Lpf2/LWPConst.hpp"
#include "Lpf2/DeviceDescLib.hpp"
#include "Lpf2/DeviceFactory.hpp"
#include <string>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace Lpf2
{
    std::string Port::getInfoStr()
    {
        std::ostringstream oss;
        oss << std::hex << std::uppercase;

        oss << "Device: 0x" << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(getDeviceType()) << "\n";
        oss << std::dec << "InModes: 0x" << std::hex << std::setw(4) << std::setfill('0') << getInputModes() << "\n";
        oss << "OutModes: 0x" << std::hex << std::setw(4) << std::setfill('0') << getOutputModes() << "\n";
        oss << "Caps: 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(getCapabilities()) << "\n";
        oss << "Combos:";
        for (uint8_t i = 0; i < getModeComboCount(); i++)
        {
            oss << "\t0x" << std::hex << std::setw(4) << std::setfill('0') << getModeCombo(i);
        }
        auto fw = getFwVersion();
        oss << std::dec << "\n" << "FW Version: " << fw.Major << "." << fw.Minor << "." << fw.Bugfix << "." << fw.Build << "\n";
        auto hw = getHwVersion();
        oss << "HW Version: " << hw.Major << "." << hw.Minor << "." << hw.Bugfix << "." << hw.Build << "\n";
        for (size_t i = 0; i < getModes().size(); i++)
        {
            auto &mode = getModes()[i];
            oss << std::dec << "Mode " << i << ":\n";
            oss << "\tname: " << mode.name << "\n";
            oss << "\tunit: " << mode.unit << "\n";
            oss << std::fixed << std::setprecision(6) << "\tmin: " << static_cast<double>(mode.min) << "\n";
            oss << "\tmax: " << static_cast<double>(mode.max) << "\n";
            oss << "\tPCT min: " << mode.PCTmin << "\n";
            oss << "\tPCT max: " << mode.PCTmax << "\n";
            oss << "\tSI min: " << static_cast<double>(mode.SImin) << "\n";
            oss << "\tSI max: " << static_cast<double>(mode.SImax) << "\n";
            oss << std::dec << "\tData sets: " << static_cast<int>(mode.data_sets) << "\n";
            oss << "\tformat: 0x" << std::hex << std::setw(2) << std::setfill('0')
                << static_cast<unsigned int>(mode.format) << "\n";
            oss << std::dec << "\tFigures: " << static_cast<int>(mode.figures) << "\n";
            oss << "\tDecimals: " << static_cast<int>(mode.decimals) << "\n";
            auto in = mode.in;
            oss << "\tin: 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(in.val)
                << " (null: " << in.nullSupport() << ", mapping 2.0: " << in.mapping2() << ", m_abs: " << in.m_abs()
                << ", m_rel: " << in.m_rel() << ", m_dis: " << in.m_dis() << ")\n";
            auto out = mode.out;
            oss << "\tout: 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(out.val)
                << " (null: " << out.nullSupport() << ", mapping 2.0: " << out.mapping2() << ", m_abs: " << out.m_abs()
                << ", m_rel: " << out.m_rel() << ", m_dis: " << out.m_dis() << ")\n";
            auto flags = mode.flags;
            oss << std::hex << std::setw(2) << std::setfill('0') << "\tFlags: 0x" << (int)flags.bytes[0] << ", 0x" << (int)flags.bytes[1] << ", 0x" << (int)flags.bytes[2] << ", 0x" << (int)flags.bytes[3] << ", 0x" << (int)flags.bytes[4] << ", 0x" << (int)flags.bytes[5]
                << " (speed: " << flags.speed()
                << ", apos: " << flags.apos() << ", power: " << flags.power() << ", motor: " << flags.motor()
                << ", pin1: " << flags.pin1() << ", pin2: " << flags.pin2() << ", calib: " << flags.calib()
                << ", power12: " << flags.power12() << ")\n";
            oss << "\tRaw:";
            for (int n = 0; n < mode.rawData.size(); n++)
            {
                oss << " 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(mode.rawData[n]);
            }
            oss << "\n";
        }
        return oss.str();
    }

    uint8_t Port::getDataSize(uint8_t format)
    {
        switch (format)
        {
        case DATA8:
            return 1;

        case DATA16:
            return 2;

        case DATA32:
            return 4;

        case DATAF:
            return 4;
        default:
            break;
        }
        return 0;
    }

    float Port::getValue(const Mode &modeData, const std::vector<uint8_t> &raw, uint8_t dataSet)
    {
        if (dataSet >= modeData.data_sets)
            return 0.0f;

        std::string result;

        const size_t bytesPerDataset = getDataSize(modeData.format);
        if (!bytesPerDataset)
            return 0.0f;

        // Check that rawData contains enough bytes
        size_t offset = bytesPerDataset * dataSet;

        if (raw.size() < offset + bytesPerDataset)
            return 0.0f;

        const uint8_t *ptr = raw.data() + offset;
        float value = 0.0f;

        static constexpr float pow10lut[] = {
            1.f, 10.f, 100.f, 1000.f,
            10000.f, 100000.f, 1000000.f
        };

        const float scale =
            (modeData.decimals < std::size(pow10lut))
                ? pow10lut[modeData.decimals]
                : std::pow<uint64_t, uint64_t>(10, modeData.decimals);

        // Parse based on format
        switch (modeData.format)
        {
        case DATA8:
            value = parseData8(ptr) / scale;
            break;
        case DATA16:
            value = parseData16(ptr) / scale;
            break;
        case DATA32:
            value = parseData32(ptr) / scale;
            break;
        case DATAF:
            value = parseDataF(ptr);
            break;
        }
        return value;
    }

    float Lpf2::Port::getValue(const Mode &modeData, uint8_t dataSet)
    {
        return getValue(modeData, modeData.rawData, dataSet);
    }

    float Port::getValue(uint8_t modeNum, const std::vector<uint8_t> &raw, uint8_t dataSet) const
    {
        if (modeNum >= m_modeData.size())
            return 0.0f;
        return getValue(m_modeData[modeNum], raw, dataSet);
    }

    float Port::getValue(uint8_t modeNum, uint8_t dataSet) const
    {
        if (modeNum >= m_modeData.size())
            return 0.0f;
        return getValue(m_modeData[modeNum], dataSet);
    }

    std::string Port::formatValue(float value, const Mode &modeData)
    {
        std::string str;

        str += std::to_string(value);

        // Append unit if present
        if (!modeData.unit.empty())
        {
            str += " " + modeData.unit;
        }

        return str;
    }

    std::string Port::getValueStr(const Mode& modeData)
    {
        std::string result;

        for (uint8_t i = 0; i < modeData.data_sets; ++i)
        {
            // Format to string
            std::string part = formatValue(getValue(modeData, i), modeData);

            // Append with separator
            if (result.length())
            {
                result += "; ";
            }
            result += part;
        }

        return result;
    }

    std::string Port::getValueStr(uint8_t modeNum) const
    {
        if (modeNum >= m_modeData.size())
        {
            return "<mode not found>";
        }
        return getValueStr(m_modeData[modeNum]);
    }

    float Port::parseData8(const uint8_t *ptr)
    {
        int8_t val = static_cast<int8_t>(*ptr);
        return static_cast<float>(val);
    }

    float Port::parseData16(const uint8_t *ptr)
    {
        int16_t val;
        std::memcpy(&val, ptr, sizeof(int16_t));
        return static_cast<float>(val);
    }

    float Port::parseData32(const uint8_t *ptr)
    {
        int32_t val;
        std::memcpy(&val, ptr, sizeof(int32_t));
        return static_cast<float>(val);
    }

    float Port::parseDataF(const uint8_t *ptr)
    {
        float val;
        std::memcpy(&val, ptr, sizeof(float));
        return val;
    }

    ModeNum Port::getDefaultMode(DeviceType id)
    {
        if (deviceIsMotor(id))
        {
            return ModeNum::MOTOR__CALIB;
        }

        switch (id)
        {
        case DeviceType::COLOR_DISTANCE_SENSOR:
            return ModeNum::COLOR_DISTANCE_SENSOR__RGB_I;
        default:
            return ModeNum::_DEFAULT;
        }
    }

    bool Port::deviceIsMotor(DeviceType id)
    {
        switch (id)
        {
        case DeviceType::TECHNIC_LARGE_LINEAR_MOTOR:
        case DeviceType::TECHNIC_XLARGE_LINEAR_MOTOR:
        case DeviceType::TECHNIC_LARGE_ANGULAR_MOTOR:
        case DeviceType::TECHNIC_LARGE_ANGULAR_MOTOR_GREY:
        case DeviceType::TECHNIC_MEDIUM_ANGULAR_MOTOR:
        case DeviceType::TECHNIC_MEDIUM_ANGULAR_MOTOR_GREY:
        case DeviceType::MEDIUM_LINEAR_MOTOR:
        case DeviceType::SIMPLE_MEDIUM_LINEAR_MOTOR:
        case DeviceType::TRAIN_MOTOR:
        case DeviceType::EV3_MEDIUM_MOTOR:
        case DeviceType::EV3_LARGE_MOTOR:
            return true;
        default:
            return false;
        }
    }

    void Port::setRgbColorIdx(ColorIDX idx)
    {
        writeData(0, {idx});
    }

    void Port::setRgbColor(uint8_t r, uint8_t g, uint8_t b)
    {
        writeData(1, {r, g, b});
    }

    void Port::storeModeDelta(uint8_t modeNum, float delta)
    {
        if (modeNum >= m_deltas.size())
            m_deltas.resize(modeNum + 1, 1.0f);
        m_deltas[modeNum] = delta;
        if (modeNum < m_prevRaw.size())
            m_prevRaw[modeNum].clear();
    }

    void Port::storeComboDeltas(uint8_t comboIdx, const std::vector<float>& deltas)
    {
        if (comboIdx >= m_modeCombos.size())
            return;
        uint16_t bitmask = m_modeCombos[comboIdx];
        size_t pos = 0;
        for (int m = 0; m < 16 && pos < deltas.size(); m++)
        {
            if (bitmask & (1u << m))
                storeModeDelta((uint8_t)m, deltas[pos++]);
        }
    }

    void Port::setValueChangeCallback(ValueChangeCallback callback)
    {
        Lpf2::Utils::MutexLock lock(m_callbackMutex);
        m_valueChangeCallback = callback;
    }

    void Port::fireValueChangeCallback(uint8_t modeNum)
    {
        if (modeNum < m_modeData.size())
        {
            float delta = (modeNum < m_deltas.size()) ? m_deltas[modeNum] : 1.0f;
            if (delta > 0.0f)
            {
                if (m_prevRaw.size() <= modeNum)
                    m_prevRaw.resize(modeNum + 1);
                auto& prev = m_prevRaw[modeNum];
                const auto& curr = m_modeData[modeNum].rawData;
                bool changed = false;
                for (uint8_t ds = 0; ds < m_modeData[modeNum].data_sets; ds++)
                {
                    if (std::abs(getValue(modeNum, ds) - getValue(modeNum, prev, ds)) >= delta)
                    {
                        changed = true;
                        break;
                    }
                }
                if (!changed)
                    return;
                prev = curr;
            }
        }
        {
            Lpf2::Utils::MutexLock lock(m_callbackMutex);
            if (!m_valueChangeCallback)
                return;
            m_valueChangeCallback(modeNum);
        }
    }

    void Lpf2::Port::ensureRawDataSize()
    {
        if (m_rawDataSizeEnsured)
            return;
        m_rawDataSizeEnsured = true;
        for (auto &mode : m_modeData)
        {
            const size_t expectedSize = getDataSize(mode.format) * mode.data_sets;
            if (mode.rawData.size() < expectedSize)
            {
                mode.rawData.resize(expectedSize, 0);
            }
        }
    }
};

void Lpf2::Port::setFromDesc()
{
    auto desc = DeviceDescRegistry::instance().getDescriptor(m_deviceType);
    if (desc)
    {
        setFromDesc(desc);
    }
}

Lpf2::Port::~Port()
{
    swapDevice(nullptr);
}

void Lpf2::Port::update()
{
    if (m_disabled)
        return;
    _update();
    syncDevice(false);
    std::shared_ptr<Device> dev;
    {
        Utils::MutexLock lock(m_deviceMutex);
        dev = m_device;
    }
    if (dev && dev->_exists())
    {
        dev->update();
    }
}

std::shared_ptr<Lpf2::Device> Lpf2::Port::device()
{
    manageDevice();
    Utils::MutexLock lock(m_deviceMutex);
    if (!m_device || !m_device->_exists())
        return nullptr;
    return m_device;
}

void Lpf2::Port::swapDevice(std::shared_ptr<Device> newDev, const DeviceFactory *factory)
{
    std::shared_ptr<Device> old;
    {
        Utils::MutexLock lock(m_deviceMutex);
        if (!m_device && !newDev)
            return;
        old = std::move(m_device);
        m_device = std::move(newDev);
        m_deviceFactory = m_device ? factory : nullptr;
        m_attachedType = m_device ? getDeviceType() : DeviceType::UNKNOWNDEVICE;
    }
    // Outside the lock: _onRemoved() may call back into the port, and the
    // destructor (if we held the last reference) may be arbitrarily heavy.
    if (old)
        old->_remove();
}

const Lpf2::DeviceFactory *Lpf2::Port::findFactory() const
{
    auto &reg = DeviceRegistry::instance();
    for (size_t i = 0; i < reg.count(); ++i)
    {
        const DeviceFactory *factory = reg.factories()[i];
        if (factory->matches(*this))
            return factory;
    }
    return nullptr;
}

void Lpf2::Port::syncDevice(bool create)
{
    Utils::MutexLock syncLock(m_syncMutex);

    std::shared_ptr<Device> cur;
    const DeviceFactory *curFactory;
    DeviceType curType;
    {
        Utils::MutexLock lock(m_deviceMutex);
        cur = m_device;
        curFactory = m_deviceFactory;
        curType = m_attachedType;
    }

    // device() only constructs; detach / re-attach / removal of a kept
    // device happen in update() on the polling task, so init() and the
    // devices' hooks never race with the port's own data handling.
    if (create && cur)
        return;

    // An unplug reported since the last sync (notifyUnplugged()) — even one
    // already followed by a re-plug — must detach and re-init the device.
    const uint32_t unplugs = m_unplugCount.load();
    const bool unplugged = unplugs != m_seenUnplugCount;
    m_seenUnplugCount = unplugs;
    if (cur && unplugged)
        cur->_detach();

    const DeviceType type = getDeviceType();
    if (!isDeviceConnected() || type == DeviceType::UNKNOWNDEVICE)
    {
        // Unplugged (or not identified yet): keep the device, detached.
        if (cur)
            cur->_detach();
        return;
    }

    if (cur && cur->_exists() && curType == type)
        return; // fast path: attached and unchanged

    if (!cur && !create)
        return; // nothing to track; device() constructs lazily

    const DeviceFactory *factory = findFactory();
    if (cur && factory && factory == curFactory)
    {
        // Same kind of device (re-)plugged: re-attach the same object.
        {
            Utils::MutexLock lock(m_deviceMutex);
            m_attachedType = type;
        }
        if (cur->_attach())
            cur->init();
        return;
    }

    // Another kind of device (or none we can handle): drop the old one.
    swapDevice(nullptr);
    if (!create || !factory)
        return;

    // Own it before init() so the device can use shared_from_this() there.
    std::shared_ptr<Device> created(factory->create(*this));
    if (created)
    {
        created->init();
        swapDevice(std::move(created), factory);
    }
}

/**
 *  Copyright (C) 2026 - Rbel12b
 *  Copyright (C) 2020 - Cornelius Munz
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

#include <memory>
#include <mutex>

#include "Lpf2/config.hpp"
#include "Lpf2/LWPConst.hpp"
#include "Lpf2/Util/RateLimiter.hpp"
#include "Lpf2/Remote/Port.hpp"

#include "NimBLEDevice.h"
#include "unordered_map"

namespace Lpf2
{
    class Hub
    {
        friend class HubClientCallback;
        friend class Lpf2HubAdvertisedDeviceCallbacks;
        friend class Remote::Port;
    private:
        void updateHubProperty(HubPropertyType propId, std::vector<uint8_t> data, bool sendUpdate);
        void sendHubPropertyUpdate(HubPropertyType propId);
        void enableHubProperty(HubPropertyType propId);
        void disableHubProperty(HubPropertyType propId);
        void resetHubProperty(HubPropertyType propId);
        void requestHubPropertyUpdate(HubPropertyType propId);

        void setHubNameProp(std::string name);

        void handleHubPropertyMessage(const std::vector<uint8_t> &message);
        void handleGenericErrorMessage(const std::vector<uint8_t> &message);
        void handleAttachedIOMessage(const std::vector<uint8_t> &message);
        void handlePortInfoMessage(const std::vector<uint8_t> &message);
        void handlePortModeInfoMessage(const std::vector<uint8_t> &message);
        void handlePortInputFormatSingleMessage(const std::vector<uint8_t> &message);
        void handlePortValueSingleMessage(const std::vector<uint8_t> &message);
        void handlePortInputFormatCombinedModeMessage(const std::vector<uint8_t> &message);
        void handlePortValueCombinedModeMessage(const std::vector<uint8_t> &message);

        void requestInfos();

        /**
         * @biref returns true if another request is still pending, and writes a warning message to the log.
         */
        bool isPending_warn();

        void pending(MessageType msgType);
        bool waitPending(uint32_t timeoutMs = 500);

        Remote::Port *_getPort(PortNum portNum);

        /// Forget the device on @p port (detach / link loss) and report the unplug.
        static void resetPort(Remote::Port &port);

        /**
         * @brief check the lenght of a message, and prints an error to the log
         * @returns true if the message is smaller than the given length
         */
        bool checkLenght(const std::vector<uint8_t> &message, size_t lenght);

        void onDisconnect();
        void writeValue(MessageType type, const std::vector<uint8_t> &data);
        void notifyCallback(NimBLERemoteCharacteristic *pBLERemoteCharacteristic, uint8_t *pData, size_t length, bool isNotify);

    public:
        Hub();
        ~Hub();

        void init();
        void init(uint32_t scanDuration);
        void init(std::string deviceAddress);
        void init(std::string deviceAddress, uint32_t scanDuration);

        void update();

        bool connectHub();
        bool isConnected();
        bool isConnecting();
        bool isScanning();

        void shutDownHub();

        /**
         * @brief Port @p portNum of the remote hub (created on first use).
         *
         * Shared ownership: the port may outlive this Hub. Across a BLE
         * disconnect / reconnect the port keeps tracking its device like a
         * local port across unplug / re-plug; after the Hub is destroyed it
         * is inert (members no-op, devices detached).
         */
        std::shared_ptr<Port> getPort(PortNum portNum);
        int setPortMode(PortNum portNum, uint8_t mode, uint32_t delta, bool notify = true);
        int setPortModeCombo(PortNum portNum, uint8_t comboIdx, const std::vector<uint8_t> &nibblePairs, const std::vector<uint32_t> &deltasPerMode);

        /**
         * @brief returns true if all infomation requests were sent, and answered (or timed out).
         */
        bool infoReady();

        /**
         * @brief returns all available information sent by the hub (Hub properties, port modes ...)
         */
        std::string getAllInfoStr();
        std::string getHubPropStr(HubPropertyType propId);
        static std::string getHubPropStr(HubPropertyType propId, std::vector<uint8_t> prop);

        std::string getName();
        BatteryType getBatteryType();
        NimBLEAddress getHubAddress();
        HubType getHubType();
        void setName(std::string name);

    private:
        /// Way from the BLE client to this Hub. A connection ends some time after
        /// the Hub was destroyed: until then its callbacks find `hub` empty.
        struct Link
        {
            std::recursive_mutex mutex; // held during a callback
            Hub *hub;
        };
        std::shared_ptr<Link> m_link;

        std::unordered_map<PortNum, std::shared_ptr<Remote::Port>> m_remotePorts;
        std::unordered_map<PortNum, DeviceType> m_attachedPortsDevice; // Ports with attached devices

        std::vector<uint8_t> m_hubProperty[(unsigned int)HubPropertyType::END];

        enum class DataRequestingState
        {
            HUB_ALERTS,
            HUB_PROP,
            PORT_INFO,
            PORT_MODE
        };

        class PendingRequest
        {
        public:
            bool valid = false;
            size_t sentTime = 0;
            MessageType msgType;
        } m_pendingRequest;

        BLEUUID m_bleHubServiceUuid;
        BLEUUID m_bleHubCharachteristicUuid;
        BLEAddress *m_bleServerAddress = nullptr;
        BLEAddress *m_bleRequestedDeviceAddress = nullptr;
        BLERemoteCharacteristic *m_bleHubCharacteristic = nullptr;
        BLEScan *m_bleScan = nullptr;
        NimBLEScanCallbacks *m_bleAdvertiseDeviceCallback = nullptr;
    
        uint32_t m_bleScanDuration = 10000; // 10 seconds
        bool m_connecting = false;
        bool m_connected = false;

        HubType m_hubType;

        struct PortInputFormatSingle
        {
            PortNum portNum;
            uint8_t mode;
            uint32_t delta;
            bool notify;
        };

        std::unordered_map<PortNum, PortInputFormatSingle> m_portInputFormatMap;

        struct PortCombinedFormat {
            uint8_t comboIndex;
            std::vector<uint8_t> nibblePairs;
        };
        std::unordered_map<PortNum, PortCombinedFormat> m_portCombinedFormatMap;

        struct
        {
            union
            {
                HubPropertyType propId;
                PortNum portNum;
            };
            uint8_t mode;
            uint8_t info;
            DataRequestingState state;
            bool finishedRequests = false;
        } m_dataRequestState;

        Utils::RateLimiter m_rateLimiter;
    };
}; // namespace Lpf2
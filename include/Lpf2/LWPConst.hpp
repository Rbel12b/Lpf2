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

/**
 * Values from the Lego Wireless Protocol - https://lego.github.io/lego-ble-wireless-protocol-docs
 */
#pragma once

#include "Lpf2/config.hpp"
#include <functional>

#define LPF2_UUID "00001623-1212-efde-1623-785feabcd123"
#define LPF2_CHARACHTERISTIC "00001624-1212-efde-1623-785feabcd123"

#define LPF2_VOLTAGE_MAX 9.6
#define LPF2_VOLTAGE_MAX_RAW 3893

#define LPF2_CURRENT_MAX 2444
#define LPF2_CURRENT_MAX_RAW 4095
namespace Lpf2
{
    class Version
    {
    public:
        int Major = 0;
        int Minor = 0;
        int Bugfix = 0;
        int Build = 0;
    };

    enum class HubType
    {
        UNKNOWNHUB = 0,        ///< Unknown or unset hub type.
        BOOST_MOVE_HUB = 2,    ///< LEGO Boost Move Hub.
        POWERED_UP_HUB = 3,    ///< LEGO Powered-Up 2-port hub.
        POWERED_UP_REMOTE = 4, ///< LEGO Powered-Up remote control.
        DUPLO_TRAIN_HUB = 5,   ///< LEGO Duplo train hub.
        CONTROL_PLUS_HUB = 6,  ///< LEGO Technic Control+ hub.
        MARIO_HUB = 7,         ///< LEGO Super Mario hub.
        INVENTOR_HUB = 8,      ///< LEGO SPIKE Prime / MINDSTORMS Robot Inventor hub.
    };

    enum BLEManufacturerData
    {
        DUPLO_TRAIN_HUB_ID = 32,   // 0x20
        BOOST_MOVE_HUB_ID = 64,    // 0x40
        POWERED_UP_HUB_ID = 65,    // 0x41
        POWERED_UP_REMOTE_ID = 66, // 0x42
        MARIO_HUB_ID = 67,         // 0x32
        CONTROL_PLUS_HUB_ID = 128, // 0x80
        INVENTOR_HUB_ID = 129,     // 0x81
    };

    enum class MessageHeader
    {
        LENGTH = 0x00,
        HUB_ID = 0x01,
        MESSAGE_TYPE = 0x02,
    };

    enum class MessageByte
    {
        PROPERTY = 0x03,
        PORT_ID = 0x03,
        OPERATION = 0x04,
        STARTUP_AND_COMPLETION = 0x04,
        PAYLOAD = 0x05,
        SUB_COMMAND = 0x05,
    };

    enum class DeviceType
    {
        UNKNOWNDEVICE = 0,                          ///< No device / unrecognised type.
        SIMPLE_MEDIUM_LINEAR_MOTOR = 1,             ///< WeDo 2.0 medium motor, without an encoder.
        TRAIN_MOTOR = 2,                            ///< Powered-Up train motor.
        LIGHT = 8,                                  ///< Powered-Up light.
        VOLTAGE_SENSOR = 20,                        ///< Hub voltage sensor.
        CURRENT_SENSOR = 21,                        ///< Hub current sensor.
        PIEZO_BUZZER = 22,                          ///< Piezo buzzer.
        HUB_LED = 23,                               ///< Hub built-in RGB LED.
        TILT_SENSOR = 34,                           ///< WeDo tilt sensor.
        MOTION_SENSOR = 35,                         ///< WeDo motion sensor.
        COLOR_DISTANCE_SENSOR = 37,                 ///< Boost color & distance sensor.
        MEDIUM_LINEAR_MOTOR = 38,                   ///< Boost medium linear motor.
        MOVE_HUB_MEDIUM_LINEAR_MOTOR = 39,          ///< Boost Move Hub built-in medium linear motor.
        MOVE_HUB_TILT_SENSOR = 40,                  ///< Boost Move Hub built-in tilt sensor.
        DUPLO_TRAIN_BASE_MOTOR = 41,                ///< Duplo train base motor.
        DUPLO_TRAIN_BASE_SPEAKER = 42,              ///< Duplo train base speaker.
        DUPLO_TRAIN_BASE_COLOR_SENSOR = 43,         ///< Duplo train base colour sensor.
        DUPLO_TRAIN_BASE_SPEEDOMETER = 44,          ///< Duplo train base speedometer.
        TECHNIC_LARGE_LINEAR_MOTOR = 46,            ///< Technic Control+ large linear motor.
        TECHNIC_XLARGE_LINEAR_MOTOR = 47,           ///< Technic Control+ XL linear motor.
        TECHNIC_MEDIUM_ANGULAR_MOTOR = 48,          ///< SPIKE Prime medium angular motor.
        TECHNIC_LARGE_ANGULAR_MOTOR = 49,           ///< SPIKE Prime large angular motor.
        TECHNIC_MEDIUM_HUB_GEST_SENSOR = 54,        ///< Technic medium hub built-in gesture sensor.
        REMOTE_CONTROL_BUTTON = 55,                 ///< Powered-Up remote control button pair.
        REMOTE_CONTROL_RSSI = 56,                   ///< Powered-Up remote control RSSI sensor.
        TECHNIC_MEDIUM_HUB_ACCELEROMETER = 57,      ///< Technic medium hub built-in accelerometer.
        TECHNIC_MEDIUM_HUB_GYRO_SENSOR = 58,        ///< Technic medium hub built-in gyroscope.
        TECHNIC_MEDIUM_HUB_TILT_SENSOR = 59,        ///< Technic medium hub built-in tilt sensor.
        TECHNIC_MEDIUM_HUB_TEMPERATURE_SENSOR = 60, ///< Technic medium hub built-in temperature sensor.
        TECHNIC_COLOR_SENSOR = 61,                  ///< Technic colour sensor.
        TECHNIC_DISTANCE_SENSOR = 62,               ///< Technic distance sensor.
        TECHNIC_FORCE_SENSOR = 63,                  ///< Technic force sensor.
        // Mario: https://github.com/bricklife/LEGO-Mario-Reveng
        MARIO_HUB_GESTURE_SENSOR = 71,          ///< Mario hub gesture sensor.
        MARIO_HUB_BARCODE_SENSOR = 73,          ///< Mario hub barcode sensor.
        MARIO_HUB_PANT_SENSOR = 74,             ///< Mario hub pants sensor.
        TECHNIC_MEDIUM_ANGULAR_MOTOR_GREY = 75, ///< Technic grey medium angular motor.
        TECHNIC_LARGE_ANGULAR_MOTOR_GREY = 76,  ///< Technic grey large angular motor.
        // EV3 motors have no official LPF2 ID (they predate LPF2 and use the
        // EV3 UART protocol). These values are picked in an unused range so
        // scripts can force the type via Lpf2::Local::Port::forceDeviceType()
        // and drive them as raw PWM motors.
        EV3_MEDIUM_MOTOR = 100, ///< Mindstorms EV3 medium motor. No official LPF2 ID; assigned locally.
        EV3_LARGE_MOTOR = 101,  ///< Mindstorms EV3 large motor. No official LPF2 ID; assigned locally.
    };

    enum ModeNum
    {
        _DEFAULT = 0,
        MOTOR__CALIB = 4,
        COLOR_DISTANCE_SENSOR__RGB_I = 5,
    };

    enum class MessageType
    {
        HUB_PROPERTIES = 0x01,
        HUB_ACTIONS = 0x02,
        HUB_ALERTS = 0x03,
        HUB_ATTACHED_IO = 0x04,        // up
        GENERIC_ERROR_MESSAGES = 0x05, // up
        HW_NETWORK_COMMANDS = 0x08,
        FW_UPDATE_GO_INTO_BOOT_MODE = 0x10,
        FW_UPDATE_LOCK_MEMORY = 0x11,
        FW_UPDATE_LOCK_STATUS_REQUEST = 0x12,
        FW_LOCK_STATUS = 0x13, // up
        PORT_INFORMATION_REQUEST = 0x21,
        PORT_MODE_INFORMATION_REQUEST = 0x22,
        PORT_INPUT_FORMAT_SETUP_SINGLE = 0x41,
        PORT_INPUT_FORMAT_SETUP_COMBINEDMODE = 0x42,
        PORT_INFORMATION = 0x43,               // up
        PORT_MODE_INFORMATION = 0x44,          // up
        PORT_VALUE_SINGLE = 0x45,              // up
        PORT_VALUE_COMBINEDMODE = 0x46,        // up
        PORT_INPUT_FORMAT_SINGLE = 0x47,       // up
        PORT_INPUT_FORMAT_COMBINEDMODE = 0x48, // up
        VIRTUAL_PORT_SETUP = 0x61,
        PORT_OUTPUT_COMMAND = 0x81,
        PORT_OUTPUT_COMMAND_FEEDBACK = 0x82, // up
    };

    enum class HubPropertyType
    {
        ADVERTISING_NAME = 0x01,               ///< Advertised hub name (UTF-8, up to 14 bytes).
        BUTTON = 0x02,                         ///< Power-button state.
        FW_VERSION = 0x03,                     ///< Firmware version.
        HW_VERSION = 0x04,                     ///< Hardware version.
        RSSI = 0x05,                           ///< BLE RSSI (dBm, signed).
        BATTERY_VOLTAGE = 0x06,                ///< Battery level percentage (0..100).
        BATTERY_TYPE = 0x07,                   ///< Battery type.
        MANUFACTURER_NAME = 0x08,              ///< Manufacturer name string.
        RADIO_FIRMWARE_VERSION = 0x09,         ///< Radio firmware version string.
        LEGO_WIRELESS_PROTOCOL_VERSION = 0x0A, ///< LWP version reported by the hub.
        SYSTEM_TYPE_ID = 0x0B,                 ///< System/hub type id byte.
        HW_NETWORK_ID = 0x0C,                  ///< Hardware network id.
        PRIMARY_MAC_ADDRESS = 0x0D,            ///< Primary BLE MAC.
        SECONDARY_MAC_ADDRESS = 0x0E,          ///< Secondary BLE MAC (for hubs with two radios).
        HARDWARE_NETWORK_FAMILY = 0x0F,        ///< Hardware network family byte.
        END,
    };

    enum class HubActionType
    {
        SWITCH_OFF_HUB = 0x01,
        DISCONNECT = 0x02,
        VCC_PORT_CONTROL_ON = 0x02,
        VCC_PORT_CONTROL_OFF = 0x03,
        ACTIVATE_BUSY_INDICATION = 0x05,
        RESET_BUSY_INDICATION = 0x05,
        FAST_POWER_DOWN = 0x2F, // Not recommended!
        HUB_WILL_SWITCH_OFF = 0x30,
        HUB_WILL_DISCONNECT = 0x31,
        HUB_WILL_REBOOT_TO_BOOT_MODE = 0x32,
    };

    enum class HubAlertType
    {
        LOW_BATTERY = 0x01,          ///< Battery voltage below the configured minimum.
        HIGH_CURRENT = 0x02,         ///< Motor / port current above safe limit.
        LOW_SIGNAL_STRENGTH = 0x03,  ///< BLE RSSI below acceptable threshold.
        OVER_POWER_CONDITION = 0x04, ///< Sustained over-power condition on one or more ports.
        END,
    };

    enum class HubAlertOperation
    {
        ENABLE_UPDATES_DOWNSTREAM = 0x01,
        DISABLE_UPDATES_DOWNSTREAM = 0x02,
        REQUEST_UPDATE_DOWNSTREAM = 0x03,
        UPDATE_UPSTREAM = 0x04,
    };

    enum class BatteryType
    {
        NORMAL = 0x00,       ///< Non-rechargeable (AA / AAA).
        RECHARGEABLE = 0x01, ///< Rechargeable pack.
    };

    enum class ButtonState
    {
        PRESSED = 0x01,  ///< Hub power button pressed.
        RELEASED = 0x00, ///< Hub power button released.
        UP = 0x01,       ///< Remote button: ``+`` (up).
        DOWN = 0xff,     ///< Remote button: ``-`` (down).
        STOP = 0x7f,     ///< Remote button: red (stop).
    };

    enum class HubPropertyOperation
    {
        SET_DOWNSTREAM = 0x01,
        ENABLE_UPDATES_DOWNSTREAM = 0x02,
        DISABLE_UPDATES_DOWNSTREAM = 0x03,
        RESET_DOWNSTREAM = 0x04,
        REQUEST_UPDATE_DOWNSTREAM = 0x05,
        UPDATE_UPSTREAM = 0x06,
    };

    enum class ActionType
    {
        SWITCH_OFF_HUB = 0x01,
        DISCONNECT = 0x02,
        VCC_PORT_CONTROL_ON = 0x03,
        VCC_PORT_CONTROL_OFF = 0x04,
        ACTIVATE_BUSY_INDICATION = 0x05,
        RESET_BUSY_INDICATION = 0x06,
        SHUTDOWN = 0x2F,
        HUB_WILL_SWITCH_OFF = 0x30,
        HUB_WILL_DISCONNECT = 0x31,
        HUB_WILL_GO_INTO_BOOT_MODE = 0x32,
    };

    enum class IOEvent
    {
        DETACHED_IO = 0x00,
        ATTACHED_IO = 0x01,
        ATTACHED_VIRTUAL_IO = 0x02,
    };

    enum ColorIDX : uint8_t
    {
        BLACK = 0,     ///< Black / off.
        PINK = 1,      ///< Pink.
        PURPLE = 2,    ///< Purple.
        BLUE = 3,      ///< Blue.
        LIGHTBLUE = 4, ///< Light blue.
        CYAN = 5,      ///< Cyan.
        GREEN = 6,     ///< Green.
        YELLOW = 7,    ///< Yellow.
        ORANGE = 8,    ///< Orange.
        RED = 9,       ///< Red.
        WHITE = 10,    ///< White.
        NUM_COLORS,    ///< How many colors there are (BLACK to WHITE).
        NONE = 255,    ///< Sentinel: no colour / unknown.
    };

    enum class ModeInfoType
    {
        NAME = 0x00,
        RAW = 0x01,
        PCT = 0x02,
        SI = 0x03,
        SYMBOL = 0x04,
        MAPPING = 0x005,
        MOTOR_BIAS = 0x07,
        CAPS = 0x08,
        VALUE = 0x80
    };

    enum class GenericErrorType
    {
        ACK = 0x01,
        NACK = 0x02, // https://lego.github.io/lego-ble-wireless-protocol-docs/#error-codes - MACK ???
        BUFFER_OVERFLOW = 0x03,
        TIMEOUT = 0x04,
        CMD_NOT_RECOGNIZED = 0x05,
        INVALID_USE = 0x06, // parameters
        OVERCURRENT = 0x07,
        INTERNAL_ERROR = 0x08,
    };

    enum class PortOutputSubCommand
    {
        START_POWER_SYNC = 0x02,
        SET_ACC_TIME = 0x05,
        SET_DEC_TIME = 0x06,
        START_SPEED_SINGLE = 0x07,
        START_SPEED_SYNC = 0x08,
        START_SPEED_FOR_TIME_SINGLE = 0x09,
        START_SPEED_FOR_TIME_SYNC = 0x0A,
        START_SPEED_FOR_DEG_SINGLE = 0x0B,
        START_SPEED_FOR_DEG_SYNC = 0x0C,
        GOTO_ABS_POS_SINGLE = 0x0D,
        GOTO_ABS_POS_SYNC = 0x0E,
        PRESET_ENCODER_SYNC = 0x14,
        WRITE_DIRECT = 0x50,
        WRITE_DIRECT_MODE = 0x51
    };

    enum class DuploTrainBaseSound
    {
        BRAKE = 3,
        STATION_DEPARTURE = 5,
        WATER_REFILL = 7,
        HORN = 9,
        STEAM = 10,
    };

    // https://github.com/bricklife/LEGO-Mario-Reveng/blob/master/IOType-0x4a.md
    enum class MarioPant
    {
        NONE = 0x00,
        PROPELLER = 0x0A,
        TANOOKI = 0x0C,
        CAT = 0x11,
        FIRE = 0x12,
        PENGUIN = 0x14,
        NORMAL = 0x21,
        BUILDER = 0x22,
    };

    // https://github.com/bricklife/LEGO-Mario-Reveng/blob/master/IOType-0x49.md
    enum class MarioBarcode
    {
        NONE = 0xFF00,
        GOOMBA = 0x0200,
        REFRESH = 0x1400,
        QUESTION = 0x2900,
        CLOUD = 0x2E00,
        BAT = 0x7900,
        STAR = 0x7B00,
        KINGBOO = 0x8800,
        BOWSERJR = 0x9900,
        BOWSERGOAL = 0xB700,
        START = 0xB800,
    };

    // https://github.com/bricklife/LEGO-Mario-Reveng/blob/master/IOType-0x49.md
    enum class MarioColor
    {
        NONE = 0xFFFF,
        WHITE = 0x1300,
        RED = 0x1500,
        BLUE = 0x1700,
        YELLOW = 0x1800,
        BLACK = 0x1A00,
        GREEN = 0x2500,
        BROWN = 0x6A00,
        PURPLE = 0x0C01,
        UNKNOWN = 0x3801,
        CYAN = 0x4201,
    };

    // https://github.com/sharpbrick/powered-up
    enum class MarioGesture
    {
        NONE = 0x0000,
        BUMP = 0x0001,
        SHAKE = 0x0010,
        TURNING = 0x0100,
        FASTMOVE = 0x0200,
        TRANSLATION = 0x0400,
        HIGHFALLCRASH = 0x0800,
        DIRECTIONCHANGE = 0x1000,
        REVERSE = 0x2000,
        JUMP = 0x8000,
    };

    enum class BrakingStyle
    {
        FLOAT = 0,
        HOLD = 126,
        BRAKE = 127,
    };

    using PortNum = uint8_t;

    enum class ControlPlusHubPort : PortNum
    {
        A = 0x00,             ///< External port A.
        B = 0x01,             ///< External port B.
        C = 0x02,             ///< External port C.
        D = 0x03,             ///< External port D.
        LED = 0x32,           ///< Built-in hub RGB LED.
        CURRENT = 0x3B,       ///< Built-in current sensor.
        VOLTAGE = 0x3C,       ///< Built-in voltage sensor.
        TEMP = 0x3D,          ///< Built-in primary temperature sensor.
        TEMP2 = 0x60,         ///< Built-in secondary temperature sensor.
        ACCELEROMETER = 0x61, ///< Built-in accelerometer.
        GYRO = 0x62,          ///< Built-in gyroscope.
        TILT = 0x63,          ///< Built-in tilt sensor.
        GESTURE = 0x64,       ///< Built-in gesture sensor.
    };

    enum class DuploTrainHubPort : PortNum
    {
        MOTOR = 0x00,       ///< Built-in train motor.
        LED = 0x11,         ///< Built-in hub LED.
        SPEAKER = 0x01,     ///< Built-in speaker.
        COLOR = 0x12,       ///< Built-in colour sensor.
        SPEEDOMETER = 0x13, ///< Built-in speedometer.
        VOLTAGE = 0x14,     ///< Built-in voltage sensor.
    };

    enum class MoveHubPort : PortNum
    {
        A = 0x00,       ///< Built-in motor A.
        B = 0x01,       ///< Built-in motor B.
        AB = 0x10,      ///< Virtual A+B synchronised motor pair.
        C = 0x02,       ///< External port C.
        D = 0x03,       ///< External port D.
        LED = 0x32,     ///< Built-in hub LED.
        TILT = 0x3A,    ///< Built-in tilt sensor.
        CURRENT = 0x3B, ///< Built-in current sensor.
        VOLTAGE = 0x3C, ///< Built-in voltage sensor.
    };

    enum class PoweredUpHubPort : PortNum
    {
        A = 0x00,       ///< External port A.
        B = 0x01,       ///< External port B.
        LED = 0x32,     ///< Built-in hub LED.
        CURRENT = 0x3B, ///< Built-in current sensor.
        VOLTAGE = 0x3C, ///< Built-in voltage sensor.
    };

    enum class PoweredUpRemoteHubPort : PortNum
    {
        LEFT = 0x00,    ///< Left button-pair port.
        RIGHT = 0x01,   ///< Right button-pair port.
        LED = 0x34,     ///< Built-in remote LED.
        VOLTAGE = 0x3B, ///< Built-in voltage sensor.
        RSSI = 0x3C,    ///< BLE RSSI reporter.
    };

    // https://github.com/bricklife/LEGO-Mario-Reveng/blob/master/IOType-0x4a.md
    enum class MarioHubPort : PortNum
    {
        GESTURE = 0x00, ///< Gesture sensor.
        BARCODE = 0x01, ///< Barcode/tag reader.
        PANTS = 0x02,   ///< Pants (character costume) sensor.
        VOLTAGE = 0x06, ///< Battery voltage sensor.
    };

    // Data formats
    #define DATA8 0x00  // 8-bit signed integer
    #define DATA16 0x01 // 16-bit little-endian signed integer
    #define DATA32 0x02 // 32-bit little-endian signed integer
    #define DATAF 0x03  // 32-bit little-endian IEEE 754 floating point

    class Mode
    {
    public:
        std::string name;
        float min = 0.0f, max = 1023.0f;
        float PCTmin = 0.0f, PCTmax = 100.0f;
        float SImin = 0.0f, SImax = 1023.0f;
        std::string unit;
        struct Mapping
        {
            uint8_t val;

            bool nullSupport() const { return val & (1 << 7); }
            bool mapping2() const { return val & (1 << 6); }
            bool m_abs() const { return val & (1 << 4); }
            bool m_rel() const { return val & (1 << 3); }
            bool m_dis() const { return val & (1 << 2); }
        };
        Mapping in, out;
        uint8_t data_sets = 0, format = 0, figures = 0, decimals = 0;
        std::vector<uint8_t> rawData;
        uint8_t motor_bias;
        struct Flags
        {
            uint8_t bytes[8] = {0}; // allocate 8 byte so it's safe to use it as an uint64_t

            bool speed() const { return bytes[0] & (1 << 0); }
            bool apos() const { return bytes[0] & (1 << 1); }
            bool pos() const { return bytes[0] & (1 << 2); }
            bool power() const { return bytes[0] & (1 << 4); }
            bool motor() const { return bytes[0] & (1 << 5); }
            bool pin1() const { return bytes[0] & (1 << 6); }
            bool pin2() const { return bytes[0] & (1 << 7); }

            bool calib() const { return bytes[1] & (1 << 6); }

            bool power12() const { return bytes[4] & (1 << 0); }
        };
        Flags flags;
    };

    #define LPF2_POWER_FLOAT 0
    #define LPF2_POWER_BRAKE 127

    /**
     * @brief ???
     */
    using AccelerationProfile = uint8_t;

    using ValueChangeCallback = std::function<void(uint8_t modeNum)>;
}; // namespace Lpf2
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

#include "Lpf2/log/log.h"
#include "soc/soc_caps.h"
#if SOC_USB_SERIAL_JTAG_SUPPORTED
#include "driver/usb_serial_jtag.h"
#endif
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdarg.h>
#include <stdio.h>
#include <cstring>

extern "C" const char *lpf2_pathToFileName(const char *path)
{
    int i = 0;
    for (i = strlen(path) - 1; i >= 0; i--)
    {
        if (path[i] == '/' || path[i] == '\\')
        {
            break;
        }
    }
    return path + i + 1;
}

static uint16_t lpf2_log_runtime_level = LPF2_LOG_LEVEL_ERROR;
static lpf2_log_vprintf_t s_log_fn = NULL;

void lpf2_log_set_vprintf(lpf2_log_vprintf_t fn) {
    s_log_fn = fn;
}

uint16_t lpf2_get_runtime_log_level()
{
    return lpf2_log_runtime_level;
}

void lpf2_set_runtime_log_level(uint16_t level)
{
    if (level > 5)
    {
        lpf2_log_runtime_level = 5;
        return;
    }
    lpf2_log_runtime_level = level;
}

QueueHandle_t logMutex = xSemaphoreCreateMutex();

#if LPF2_USE_ARDUINO_SERIAL == 0 && SOC_USB_SERIAL_JTAG_SUPPORTED

static usb_serial_jtag_driver_config_t usb_jtag_cfg;

esp_err_t lpf2_log_init(void)
{
    usb_jtag_cfg.rx_buffer_size = 1024;
    usb_jtag_cfg.tx_buffer_size = 1024;
    esp_err_t ret = usb_serial_jtag_driver_install(&usb_jtag_cfg);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}

extern "C" int lpf2_log_printf(const char *fmt, ...)
{
    if (!fmt || strlen(fmt) == 0) {
        return 0;
    }
    xSemaphoreTake(logMutex, portMAX_DELAY);
    va_list args;
    va_start(args, fmt);
    int len = 0;
    if (s_log_fn) {
        len = s_log_fn(fmt, args);
    } else {
#if ESP_IDF_VERSION_MAJOR > 4
        if (usb_serial_jtag_is_connected())
#endif
        {
            char buffer[512];
            len = vsnprintf(buffer, sizeof(buffer), fmt, args);
            usb_serial_jtag_write_bytes((const uint8_t *)buffer, len, 10);
        }
    }
    va_end(args);
    xSemaphoreGive(logMutex);
    return len;
}

#elif LPF2_USE_ARDUINO_SERIAL == 0

// No USB-Serial-JTAG on this chip (ESP32, ESP32-S2, ESP32-C2): without a
// vprintf hook, logs go to stdout (the ESP-IDF console).
esp_err_t lpf2_log_init(void)
{
    return ESP_OK;
}

extern "C" int lpf2_log_printf(const char *fmt, ...)
{
    if (!fmt || strlen(fmt) == 0) {
        return 0;
    }
    xSemaphoreTake(logMutex, portMAX_DELAY);
    va_list args;
    va_start(args, fmt);
    int len = s_log_fn ? s_log_fn(fmt, args) : vprintf(fmt, args);
    va_end(args);
    xSemaphoreGive(logMutex);
    return len;
}

#else

#include "Arduino.h"

esp_err_t lpf2_log_init(void)
{
    esp_log_set_vprintf([](const char *fmt, va_list args) -> int {
        char buf[256];
        int len = vsnprintf(buf, sizeof(buf), fmt, args);
        if (len > 0) {
            int to_write = len < (int)sizeof(buf) ? len : (int)sizeof(buf) - 1;
            xSemaphoreTake(logMutex, portMAX_DELAY);
            const uint8_t *p = (const uint8_t *)buf;
            int remaining = to_write;
            while (remaining > 0) {
                int w = Serial.write(p, remaining);
                p += w;
                remaining -= w;
                if (w == 0) taskYIELD();
            }
            Serial.flush();
            xSemaphoreGive(logMutex);
        }
        return len;
    });
    return ESP_OK;
}

extern "C" int lpf2_log_printf(const char *fmt, ...)
{
    static char *buffer = nullptr;
    volatile static size_t bufSize = 0;

    xSemaphoreTake(logMutex, portMAX_DELAY);

    va_list args, args_copy;
    va_start(args, fmt);
    va_copy(args_copy, args);
    int len = vsnprintf(nullptr, 0, fmt, args);
    va_end(args);

    if (len < 0) {
        va_end(args_copy);
        xSemaphoreGive(logMutex);
        return -1;
    }

    if ((size_t)(len + 1) > bufSize) {
        char *newBuf = (char *)realloc((void *)buffer, len + 1);
        if (!newBuf) {
            va_end(args_copy);
            xSemaphoreGive(logMutex);
            return -1;
        }
        buffer = newBuf;
        bufSize = len + 1;
    }

    vsnprintf(buffer, bufSize, fmt, args_copy);
    va_end(args_copy);

    const uint8_t *p = (const uint8_t *)buffer;
    int remaining = len;
    while (remaining > 0) {
        int w = Serial.write(p, remaining);
        p += w;
        remaining -= w;
        if (w == 0) taskYIELD();
    }
    Serial.flush();
    xSemaphoreGive(logMutex);

    return len;
}

#endif
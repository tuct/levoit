#include "neoclassic650s_status.h"
#include "levoit_log.h"
#include <cmath>
#include <cstdio>
#include <string>

namespace levoit
{
    static const char *const TAG_NEO = "levoit.neoclassic650s";

    static uint32_t read_le_(const uint8_t *p, uint8_t len)
    {
        uint32_t v = 0;
        for (uint8_t i = 0; i < len && i < 4; i++)
            v |= static_cast<uint32_t>(p[i]) << (8 * i);
        return v;
    }

    // True when the payload is a whole number of tag-length-value fields; the
    // stock ESP drops a report that is not (klv check integrity).
    static bool tlv_whole_(const uint8_t *payload, size_t len)
    {
        size_t i = 0;
        while (i + 2 <= len)
            i += 2 + payload[i + 1];
        return i == len;
    }

    // Tags from the stock firmware, devices/levoit-neoclassic-650s/PROTOCOL.md;
    // every 02 30 55 frame in uart/esphome-capture.txt there has these fields
    void decode_neoclassic650s_status(LevoitDevice *self, const uint8_t *payload, size_t payload_len)
    {
        if (self == nullptr || payload == nullptr || payload_len == 0)
            return;
        if (!tlv_whole_(payload, payload_len))
        {
            ESP_LOGW(TAG_NEO, "Status fields do not add up (%u bytes), ignored", (unsigned)payload_len);
            return;
        }

        int power = -1, mode = -1, misting = -1, lifted = -1, empty = -1;
        int running_level = -1, manual_level = -1;
        int errors = -1, exception = -1;

        for (size_t i = 0; i < payload_len; i += 2 + payload[i + 1])
        {
            const uint8_t tag = payload[i];
            const uint8_t len = payload[i + 1];
            const uint8_t *val = payload + i + 2;
            const uint32_t v = read_le_(val, len);
            if (len == 0)
                continue;

            switch (tag)
            {
            case 0x01:
                // Order of the three bytes as the stock ESP formats them: %d.%d.%02d
                if (len >= 3)
                {
                    char version[16];
                    snprintf(version, sizeof(version), "%u.%u.%02u", val[2], val[1], val[0]);
                    self->publish_text_sensor(TextSensorType::MCU_VERSION, version);
                }
                break;
            case 0x02:
                power = v != 0;
                break;
            case 0x03: // the app's waterTankLifted
                lifted = v != 0;
                self->publish_binary_sensor(BinarySensorType::TANK_REMOVED, lifted == 1);
                break;
            case 0x04: // the app's waterLacksState
                empty = v != 0;
                self->publish_binary_sensor(BinarySensorType::WATER_TANK_EMPTY, empty == 1);
                break;
            case 0x05: // setting, then what the panel shows now
                self->publish_switch(SwitchType::DISPLAY, val[0] != 0);
                break;
            case 0x07:
                misting = v != 0;
                break;
            case 0x08:
                if (v >= 20 && v <= 90)
                    self->publish_number(NumberType::HUMIDITY_TARGET, static_cast<float>(v));
                break;
            case 0x09:
                self->publish_sensor(SensorType::HUMIDITY, v == 0 ? NAN : static_cast<float>(v));
                break;
            case 0x0B:
                mode = static_cast<int>(v);
                break;
            case 0x0C:
                running_level = static_cast<int>(v);
                break;
            case 0x13:
                // 3 Smart, 5 Turbo, 6 Moderate, 7 Gentle; 4 is accepted by the
                // stock ESP but has no name in the app
                if (v == 3)
                    self->publish_select(SelectType::AUTO_MODE, 0);
                else if (v >= 5 && v <= 7)
                    self->publish_select(SelectType::AUTO_MODE, v - 4);
                else
                    ESP_LOGD(TAG_NEO, "Auto preference %u has no option", (unsigned)v);
                break;
            case 0x15:
                manual_level = static_cast<int>(v);
                break;
            case 0x1E: // Fahrenheit x 10 (the stock log calls it temprature_x10_F)
                if (len >= 2 && v != 0)
                    self->publish_sensor(SensorType::TEMPERATURE,
                                         std::round((v / 10.0f - 32.0f) / 1.8f * 10.0f) / 10.0f);
                break;
            case 0x22:
            {
                // on, kind (1-3: the light of a scene), brightness, unused, kelvin high, kelvin low, and on
                // newer MCUs level, low brightness, high brightness
                if (len < 6)
                    break;
                LevoitDevice::WhiteLight light;
                light.on = val[0] != 0;
                light.kelvin = static_cast<uint16_t>(val[4] << 8 | val[5]);
                light.level = len >= 8 && (val[6] == 1 || val[6] == 2) ? val[6] : 1;
                light.low = len >= 8 && val[7] != 0 ? val[7] : val[2];
                light.high = len >= 9 && val[8] != 0 ? val[8] : light.low;
                // The brightness now is that of the level in use, as the stock ESP reads it
                light.brightness = light.level == 2 ? light.high : light.low;
                self->publish_white_light(light, val[1]);
                break;
            }
            case 0x29:
                self->publish_binary_sensor(BinarySensorType::CLEAN_REMINDER, v != 0);
                break;
            case 0x2A:
                if (v <= 100)
                    self->publish_sensor(SensorType::CLEAN_PROGRESS, static_cast<float>(v));
                break;
            case 0x2B:
                errors = static_cast<int>(v & 0xFF);
                break;
            case 0x11:
                exception = static_cast<int>(v & 0xFF);
                break;
            default: // 00, 06 auto stop, 0A whole degrees, 0E, and unknown ones
                ESP_LOGV(TAG_NEO, "Tag 0x%02X len=%u val=%u", tag, len, (unsigned)v);
                break;
            }
        }

        if (misting != -1)
        {
            const bool running = misting == 1 && power != 0;
            self->publish_binary_sensor(BinarySensorType::HUMIDIFYING, running);
            if (!running)
                self->publish_sensor(SensorType::MIST_LEVEL, 0.0f);
            else if (running_level >= 0 && running_level <= 5)
                self->publish_sensor(SensorType::MIST_LEVEL, static_cast<float>(running_level));
        }

        // The stock ESP's autoStopState: on, in Sleep or Auto, tank in place and
        // not misting. Not with an empty tank either, which it leaves in.
        if (power != -1 && mode != -1 && misting != -1)
            self->publish_binary_sensor(BinarySensorType::TARGET_REACHED,
                                        power == 1 && mode >= 2 && mode <= 4 && misting == 0 && lifted != 1 &&
                                            empty != 1);

        // Error bits, with the codes the stock ESP gives the app: 01 = 11605000 no
        // water and 08 = 11606000 tank lifted, which have sensors of their own;
        // 02 = 11601000 dry burning, 04 = 11014000 device fault. The rest, and
        // tag 11, reach the app as a bare number.
        if (errors != -1 || exception != -1)
        {
            const int faults = (errors == -1 ? 0 : errors) & ~0x09;
            const int other = exception == -1 ? 0 : exception;
            char text[48] = "Ok";
            if (faults & 0x02)
                snprintf(text, sizeof(text), "Dry burning");
            else if (faults != 0 || other != 0)
                snprintf(text, sizeof(text), "Fault (bits %02X, code %u)", (unsigned)faults, (unsigned)other);
            self->publish_binary_sensor(BinarySensorType::MCU_FAULT, faults != 0 || other != 0);
            self->publish_text_sensor(TextSensorType::ERROR_MESSAGE, text);
        }

        // MCU: 1 Manual, 2 Sleep, 4 Auto. Fan entity: 0 Manual, 1 Sleep, 2 Auto
        int fan_mode = -1;
        if (mode == 1)
            fan_mode = 0;
        else if (mode == 2)
            fan_mode = 1;
        else if (mode == 4)
            fan_mode = 2;
        else if (mode != -1)
            ESP_LOGW(TAG_NEO, "Unexpected mode %d", mode);

        // The fan speed is the Manual level, not what Auto or Sleep runs at
        int speed = -1;
        if (manual_level >= 1 && manual_level <= 5)
            speed = manual_level;
        else if (mode == 1 && running_level >= 1 && running_level <= 5)
            speed = running_level;
        self->apply_fan_status(power, speed, fan_mode);
        self->check_scene();
    }

    void decode_neoclassic650s_timer(LevoitDevice *self, const uint8_t *payload, size_t payload_len)
    {
        if (self == nullptr || payload == nullptr || !tlv_whole_(payload, payload_len))
            return;
        bool have_total = false, have_remaining = false;
        uint32_t total = 0, remaining = 0;
        for (size_t i = 0; i < payload_len; i += 2 + payload[i + 1])
        {
            if (payload[i + 1] != 4)
                continue;
            if (payload[i] == 0x01)
            {
                total = read_le_(payload + i + 2, 4);
                have_total = true;
            }
            else if (payload[i] == 0x02)
            {
                remaining = read_le_(payload + i + 2, 4);
                have_remaining = true;
            }
        }
        // The stock ESP needs both, and takes a total of 0 as cancelled
        if (have_total && have_remaining)
            self->apply_timer_report(total == 0 ? 0 : (remaining != 0 ? remaining : total));
    }

} // namespace levoit

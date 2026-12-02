#include "classic300s_status.h"
#include "levoit_log.h"
#include <cmath>
#include <string>

namespace levoit
{

    static const char *const TAG_CLASSIC = "levoit.classic300s";

    // Fixed offsets from devices/levoit-classic-300s/PROTOCOL.md (payload
    // offset n is frame byte n + 10 there), each seen changing in the
    // captures in devices/levoit-classic-300s/uart/.
    void decode_classic300s_status(LevoitDevice *self, const uint8_t *payload, size_t payload_len)
    {
        if (self == nullptr || payload == nullptr)
            return;
        if (payload_len < 16)
        {
            ESP_LOGW(TAG_CLASSIC, "Status too short (%u bytes), ignored", (unsigned)payload_len);
            return;
        }

        const bool power = payload[3] != 0;
        const bool misting = payload[8] != 0;
        const uint8_t target = payload[9];
        const uint8_t humidity = payload[10];
        const uint8_t mode = payload[12];
        const uint8_t level = payload[13];
        const uint8_t nightlight = payload[14];
        const uint8_t error = payload[15];

        // Offsets 0-2: the MCU firmware, last byte first (19 00 01 = 1.0.25,
        // the version the app shows)
        self->publish_text_sensor(TextSensorType::MCU_VERSION,
                                  std::to_string(payload[2]) + "." + std::to_string(payload[1]) + "." +
                                      std::to_string(payload[0]));
        self->publish_binary_sensor(BinarySensorType::TANK_REMOVED, payload[4] != 0);     // session11
        self->publish_binary_sensor(BinarySensorType::WATER_TANK_EMPTY, payload[5] != 0); // session3
        self->publish_binary_sensor(BinarySensorType::HUMIDIFYING, power && misting);     // session3-5
        // Offset 6: misting stopped because the humidity is above the target
        // with auto-off on; 0 at once when auto-off goes off (session5,
        // session7). So a 1 also proves auto-off is on; a 0 proves nothing.
        self->publish_binary_sensor(BinarySensorType::TARGET_REACHED, power && payload[6] != 0);
        if (payload[6] != 0)
            self->publish_switch(SwitchType::AUTO_OFF, true);
        self->publish_switch(SwitchType::DISPLAY, payload[7] != 0); // 64 on, 00 off (session6)
        // Targets captured: 45, 50, 66 %; Taxom's notes have 30-71 %
        if (target >= 30 && target <= 80)
            self->publish_number(NumberType::HUMIDITY_TARGET, target);
        // The first reports after mains power carry 0 until the sensor has read
        // (session1 14.087)
        self->publish_sensor(SensorType::HUMIDITY, humidity == 0 ? NAN : float(humidity));
        self->publish_sensor(SensorType::TEMPERATURE, payload[11]);
        // Offset 13 is the selected level in Manual and the level Auto or
        // Sleep runs at; it keeps the Manual level while the tank is out
        // (session11), so the running level needs offset 8 too
        self->publish_sensor(SensorType::MIST_LEVEL, power && misting && level <= 9 ? float(level) : 0.0f);
        // Night light 0 / 50 / 100 % (session8, session13)
        if (nightlight == 0x00 || nightlight == 0x32 || nightlight == 0x64)
            self->publish_select(SelectType::NIGHTLIGHT, nightlight == 0x32 ? 1 : nightlight == 0x64 ? 2 : 0);
        // Offset 15: error code, E1 on the panel for 01 (not captured here;
        // Taxom's protocol notes, PROTOCOL.md "Other work")
        self->publish_binary_sensor(BinarySensorType::MCU_FAULT, error != 0);
        self->publish_text_sensor(TextSensorType::ERROR_MESSAGE, error ? "E" + std::to_string(error) : "Ok");

        // Fan entity: 0 = Manual, 1 = Sleep, 2 = Auto in the fan's numbering.
        // MCU: 00 Auto, 01 Manual, 02 Sleep (session4, session5, session7).
        int fan_mode = -1;
        if (mode == 0)
            fan_mode = 2;
        else if (mode == 1)
            fan_mode = 0;
        else if (mode == 2)
            fan_mode = 1;
        // The speed is the Manual level; outside Manual offset 13 is what Auto
        // or Sleep runs at and must not replace it
        const int speed = mode == 1 && level >= 1 && level <= 9 ? level : -1;
        self->apply_fan_status(power ? 1 : 0, speed, fan_mode);
    }

} // namespace levoit

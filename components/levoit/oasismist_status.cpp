#include "oasismist_status.h"
#include "levoit_log.h"
#include <cmath>
#include <string>

namespace levoit
{

    static const char *const TAG_OASIS = "levoit.oasismist";

    // Fixed offsets from devices/levoit-oasismist-450s/uart/README.md, each
    // seen changing in session1..5.txt. Offsets 1-15 are the LV600S offsets
    // 0-14 moved by one byte; the night light follows.
    void decode_oasismist_status(LevoitDevice *self, const uint8_t *payload, size_t payload_len)
    {
        if (self == nullptr || payload == nullptr)
            return;
        if (payload_len < 24)
        {
            ESP_LOGW(TAG_OASIS, "Status too short (%u bytes), ignored", (unsigned)payload_len);
            return;
        }

        const bool power = payload[4] != 0;
        const uint8_t target = payload[9];
        const uint8_t humidity = payload[10];
        const uint8_t mode = payload[12];
        const uint8_t mist = payload[13];
        const uint8_t warm = payload[14];
        const uint8_t running = payload[23];

        self->publish_text_sensor(TextSensorType::MCU_VERSION,
                                  std::to_string(payload[3]) + "." + std::to_string(payload[2]) + "." +
                                      std::to_string(payload[1]));
        self->publish_binary_sensor(BinarySensorType::TANK_REMOVED, payload[5] != 0);
        self->publish_binary_sensor(BinarySensorType::WATER_TANK_EMPTY, payload[6] != 0);
        // Offset 8 is 1 while off, with the tank out and with an empty tank
        self->publish_binary_sensor(BinarySensorType::HUMIDIFYING, power && payload[8] == 0);
        // Offset 22: with auto-off on, Auto reached its target and stopped
        // misting, power on. With auto-off off it stays 0 and the unit keeps
        // misting (session9; session6, session7). So a 1 also proves auto-off
        // is on; a 0 proves nothing about it.
        self->publish_binary_sensor(BinarySensorType::TARGET_REACHED, power && payload[22] != 0);
        if (payload[22] != 0)
            self->publish_switch(SwitchType::AUTO_OFF, true);
        self->publish_switch(SwitchType::DISPLAY, payload[7] != 0);
        if (target >= 40 && target <= 80)
            self->publish_number(NumberType::HUMIDITY_TARGET, target);
        // The first reports after mains power carry 0 until the sensor has read
        self->publish_sensor(SensorType::HUMIDITY, humidity == 0 ? NAN : float(humidity));
        self->publish_sensor(SensorType::TEMPERATURE, payload[11]);
        if (warm <= 3)
            self->publish_number(NumberType::WARM_LEVEL, warm);
        // The level the mister runs at: 0 while off, chosen by the MCU in Auto
        self->publish_sensor(SensorType::MIST_LEVEL, running <= 9 ? float(running) : NAN);
        self->publish_nightlight_color(payload[16] != 0, payload[18], payload[19], payload[20]);

        // Fan entity: 0 = Manual, 2 = Auto in the fan's numbering
        int fan_mode = -1;
        if (mode == 0)
            fan_mode = 2;
        else if (mode == 1)
            fan_mode = 0;
        self->apply_fan_status(power ? 1 : 0, mist >= 1 && mist <= 9 ? mist : -1, fan_mode);
    }

} // namespace levoit

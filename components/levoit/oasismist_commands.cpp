#include "oasismist_commands.h"
#include "levoit_message.h"
#include "levoit_device.h"
#include "levoit_log.h"

namespace levoit
{
    static const char *const TAG_OASIS_CMD = "levoit.oasismist_cmd";

    // The MCU took 40, 60, 67 and 80 % (uart/session1.txt, session5.txt); the
    // app offers nothing outside 40-80.
    static uint8_t target_humidity_(LevoitDevice *self)
    {
        float target;
        if (!self->try_get_number_state(NumberType::HUMIDITY_TARGET, target) || !(target >= 40.0f))
            return 60;
        return target > 80.0f ? 80 : static_cast<uint8_t>(target + 0.5f);
    }

    // OasisMist 450S, MCU 1.0.21. Every frame below is one the stock ESP sent,
    // in devices/levoit-oasismist-450s/uart/; the sections are named per case.
    std::vector<uint8_t> build_oasismist_command(LevoitDevice *self, CommandType cmd)
    {
        std::vector<uint8_t> msg_type;
        std::vector<uint8_t> payload;

        switch (cmd)
        {
        // session1: power-off, power-on
        case CommandType::setDeviceON:
            msg_type = {0x01, 0x00, 0xA0};
            payload = {0x01};
            break;

        case CommandType::setDeviceOFF:
            msg_type = {0x01, 0x00, 0xA0};
            payload = {0x00};
            break;

        // session1: manual-mist-1-9. One command selects Manual and the level;
        // the first byte is 00 in every capture (warm is set on its own).
        case CommandType::setDeviceFanLvl1:
        case CommandType::setDeviceFanLvl2:
        case CommandType::setDeviceFanLvl3:
        case CommandType::setDeviceFanLvl4:
        case CommandType::setDeviceFanLvl5:
        case CommandType::setDeviceFanLvl6:
        case CommandType::setDeviceFanLvl7:
        case CommandType::setDeviceFanLvl8:
        case CommandType::setDeviceFanLvl9:
        {
            uint8_t level;
            if (cmd >= CommandType::setDeviceFanLvl5)
                level = static_cast<uint8_t>(5 + (cmd - CommandType::setDeviceFanLvl5));
            else
                level = static_cast<uint8_t>(1 + (cmd - CommandType::setDeviceFanLvl1));
            msg_type = {0x01, 0x60, 0xA2};
            payload = {0x00, 0x01, level};
            break;
        }

        // session2: app Manual is the same command at the current level
        case CommandType::setFanModeManual:
        {
            const int speed = self->state().fan.speed;
            msg_type = {0x01, 0x60, 0xA2};
            payload = {0x00, 0x01, static_cast<uint8_t>(speed >= 1 && speed <= 9 ? speed : 1)};
            break;
        }

        // session1, session5, session8: auto. The first byte is the target; the
        // other five are fixed, the same in all five captured commands (targets
        // 50-80 %, auto-off on and off, warm 0 and 2, two days).
        case CommandType::setFanModeAuto:
            msg_type = {0x01, 0x80, 0x40};
            payload = {target_humidity_(self), 0x04, 0xFE, 0x3F, 0x54, 0x04};
            break;

        // session1: auto-target. The MCU confirms only in the ACK to a status
        // request, which the device sends after this (on_number_command).
        case CommandType::setHumidityTarget:
            msg_type = {0x01, 0xE8, 0xA2};
            payload = {0x00, target_humidity_(self)};
            break;

        case CommandType::requestHumidifierStatus:
            msg_type = {0x01, 0x10, 0x41};
            payload = {};
            break;

        // session1: warm-1-3
        case CommandType::setWarmLevel:
        {
            float level;
            if (!self->try_get_number_state(NumberType::WARM_LEVEL, level) || !(level >= 0.0f) || level > 3.0f)
                return {};
            msg_type = {0x01, 0x12, 0x41};
            payload = {static_cast<uint8_t>(level + 0.5f), 0x00, 0x00, 0x00, 0x00};
            break;
        }

        // session1: display
        case CommandType::setDisplayOn:
            msg_type = {0x01, 0x05, 0xA1};
            payload = {0x64};
            break;

        case CommandType::setDisplayOff:
            msg_type = {0x01, 0x05, 0xA1};
            payload = {0x00};
            break;

        // session1: night-light. Off keeps the colour, as the app sends it.
        case CommandType::setNightlightColor:
        {
            const auto &light = self->get_pending_nightlight();
            msg_type = {0x01, 0xC2, 0x40};
            payload = {static_cast<uint8_t>(light.on ? 0x01 : 0x00), 0x01, light.red, light.green, light.blue};
            break;
        }

        // session1: auto-off, toggled 00 then 01
        case CommandType::setAutoOffOn:
            msg_type = {0x01, 0xE5, 0xA5};
            payload = {0x01};
            break;

        case CommandType::setAutoOffOff:
            msg_type = {0x01, 0xE5, 0xA5};
            payload = {0x00};
            break;

        // session2: boot sent pattern 00 while connecting and 01 once online,
        // the frames used here. The stock ESP never sent an "off", so none
        // is sent: the LED keeps its last pattern.
        case CommandType::setWifiLedOn:
            msg_type = {0x01, 0x29, 0xA1};
            payload = {0x01, 0x7D, 0x00, 0x7D, 0x00, 0x00};
            break;

        case CommandType::setWifiLedBlinking:
            msg_type = {0x01, 0x29, 0xA1};
            payload = {0x00, 0x7D, 0x00, 0x7D, 0x00, 0x00};
            break;

        case CommandType::setWifiLedOff:
            return {};

        default:
            ESP_LOGW(TAG_OASIS_CMD, "Command not implemented: %s", command_type_to_string(cmd));
            return {};
        }

        return build_levoit_message(msg_type, payload, messageUpCounter);
    }

} // namespace levoit

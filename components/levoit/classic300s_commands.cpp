#include "classic300s_commands.h"
#include "levoit_message.h"
#include "levoit_device.h"
#include "levoit_log.h"

namespace levoit
{
    static const char *const TAG_CLASSIC_CMD = "levoit.classic300s_cmd";

    // Targets captured: 45, 50 and 66 % (uart/session5.txt, session7.txt);
    // Taxom's notes have the MCU taking 30-71 %. 45 % is what the MCU falls
    // back to after a reset (session14).
    static uint8_t target_humidity_(LevoitDevice *self)
    {
        float target;
        if (!self->try_get_number_state(NumberType::HUMIDITY_TARGET, target) || !(target >= 30.0f))
            return 45;
        return target > 80.0f ? 80 : static_cast<uint8_t>(target + 0.5f);
    }

    // Auto and Sleep carry the target with a band of 5 % either side, then
    // 09 05 01, the same in every captured command (session5, session7)
    static std::vector<uint8_t> target_band_(LevoitDevice *self)
    {
        const uint8_t target = target_humidity_(self);
        return {target, static_cast<uint8_t>(target - 5), static_cast<uint8_t>(target + 5), 0x09, 0x05, 0x01};
    }

    // Classic 300S, MCU 1.0.25. Every frame below is one the stock ESP sent,
    // in devices/levoit-classic-300s/uart/; the sections are named per case.
    std::vector<uint8_t> build_classic300s_command(LevoitDevice *self, CommandType cmd)
    {
        std::vector<uint8_t> msg_type;
        std::vector<uint8_t> payload;

        switch (cmd)
        {
        // session3: power-on-empty; session8: power-off
        case CommandType::setDeviceON:
            msg_type = {0x01, 0x00, 0xA0};
            payload = {0x01};
            break;

        case CommandType::setDeviceOFF:
            msg_type = {0x01, 0x00, 0xA0};
            payload = {0x00};
            break;

        // session4: manual-mist-1-9. One command selects Manual and the level.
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

        // Manual is the same command at the current level
        case CommandType::setFanModeManual:
        {
            const int speed = self->state().fan.speed;
            msg_type = {0x01, 0x60, 0xA2};
            payload = {0x00, 0x01, static_cast<uint8_t>(speed >= 1 && speed <= 9 ? speed : 1)};
            break;
        }

        // session5: auto-target-45, auto-target-66
        case CommandType::setFanModeAuto:
            msg_type = {0x01, 0x80, 0x40};
            payload = target_band_(self);
            break;

        // session7: sleep-target-66, sleep-target-50
        case CommandType::setFanModeSleep:
            msg_type = {0x01, 0x82, 0x40};
            payload = target_band_(self);
            break;

        // The MCU has no command for the target alone: the app sends Auto or
        // Sleep again with the new target (session5 41.746, session7 40.652).
        // Manual and off are refused before this (on_number_command).
        case CommandType::setHumidityTarget:
            msg_type = {0x01, static_cast<uint8_t>(self->state().fan.mode == 1 ? 0x82 : 0x80), 0x40};
            payload = target_band_(self);
            break;

        // session1: start-up; the MCU answers with the status in its ACK
        case CommandType::requestHumidifierStatus:
            msg_type = {0x01, 0x84, 0x40};
            payload = {};
            break;

        // session6: display-off, display-on
        case CommandType::setDisplayOn:
            msg_type = {0x01, 0x05, 0xA1};
            payload = {0x64};
            break;

        case CommandType::setDisplayOff:
            msg_type = {0x01, 0x05, 0xA1};
            payload = {0x00};
            break;

        // session8: night-light 50 %, 100 %, off
        case CommandType::setNightlightOff:
            msg_type = {0x01, 0x03, 0xA0};
            payload = {0x01, 0x00};
            break;

        case CommandType::setNightlightMid:
            msg_type = {0x01, 0x03, 0xA0};
            payload = {0x01, 0x32};
            break;

        case CommandType::setNightlightFull:
            msg_type = {0x01, 0x03, 0xA0};
            payload = {0x01, 0x64};
            break;

        // session5, session7: auto-off off, then on
        case CommandType::setAutoOffOn:
            msg_type = {0x01, 0xE5, 0xA5};
            payload = {0x01};
            break;

        case CommandType::setAutoOffOff:
            msg_type = {0x01, 0xE5, 0xA5};
            payload = {0x00};
            break;

        // session9, session12: the timer icon; the ESP keeps the timer
        case CommandType::setTimerIndicatorOn:
            msg_type = {0x01, 0x6A, 0xA2};
            payload = {0x01};
            break;

        case CommandType::setTimerIndicatorOff:
            msg_type = {0x01, 0x6A, 0xA2};
            payload = {0x00};
            break;

        // Wi-Fi LED: state (00 off, 01 on, 02 blink), on and off time in ms.
        // session1 13.965: off at start-up; session2 46.282: blinking while
        // the app sets up Wi-Fi; session2 59.497: on once connected.
        case CommandType::setWifiLedOn:
            msg_type = {0x01, 0x29, 0xA1};
            payload = {0x01, 0x7D, 0x00, 0x7D, 0x00, 0x00};
            break;

        case CommandType::setWifiLedBlinking:
            msg_type = {0x01, 0x29, 0xA1};
            payload = {0x02, 0x7D, 0x00, 0x7D, 0x00, 0x00};
            break;

        case CommandType::setWifiLedOff:
            msg_type = {0x01, 0x29, 0xA1};
            payload = {0x00, 0x4B, 0x00, 0x4B, 0x00, 0x00};
            break;

        default:
            ESP_LOGW(TAG_CLASSIC_CMD, "Command not implemented: %s", command_type_to_string(cmd));
            return {};
        }

        return build_levoit_message(msg_type, payload, messageUpCounter);
    }

} // namespace levoit

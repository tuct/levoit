#include "neoclassic650s_commands.h"
#include "levoit_message.h"
#include "levoit_device.h"
#include "levoit_log.h"

namespace levoit
{
    static const char *const TAG_NEO_CMD = "levoit.neoclassic650s_cmd";

    // NeoClassic 650S. Opcodes and tags read from the stock ESP firmware built
    // 2026-08-17 (devices/levoit-neoclassic-650s/PROTOCOL.md), not from a
    // capture.
    std::vector<uint8_t> build_neoclassic650s_command(LevoitDevice *self, CommandType cmd)
    {
        std::vector<uint8_t> msg_type;
        std::vector<uint8_t> payload;

        switch (cmd)
        {
        case CommandType::setDeviceON:
            msg_type = {0x02, 0x00, 0x50};
            payload = {0x01, 0x01, 0x01};
            break;

        case CommandType::setDeviceOFF:
            msg_type = {0x02, 0x00, 0x50};
            payload = {0x01, 0x01, 0x00};
            break;

        case CommandType::setDeviceFanLvl1:
        case CommandType::setDeviceFanLvl2:
        case CommandType::setDeviceFanLvl3:
        case CommandType::setDeviceFanLvl4:
        case CommandType::setDeviceFanLvl5:
        {
            const uint8_t level = cmd == CommandType::setDeviceFanLvl5
                                      ? 5
                                      : static_cast<uint8_t>(1 + (cmd - CommandType::setDeviceFanLvl1));
            msg_type = {0x02, 0x33, 0x55};
            payload = {0x01, 0x01, level};
            break;
        }

        case CommandType::setFanModeManual:
            msg_type = {0x02, 0x32, 0x55};
            payload = {0x01, 0x01, 0x01};
            break;

        case CommandType::setFanModeSleep:
            msg_type = {0x02, 0x32, 0x55};
            payload = {0x01, 0x01, 0x02};
            break;

        // The app's Auto is autoPro, mode 4; 0 (the older auto) is refused by
        // the stock ESP as unsupported on this model
        case CommandType::setFanModeAuto:
            msg_type = {0x02, 0x32, 0x55};
            payload = {0x01, 0x01, 0x04};
            break;

        // The stock ESP refuses anything outside 20-90 %
        case CommandType::setHumidityTarget:
        {
            float target;
            if (!self->try_get_number_state(NumberType::HUMIDITY_TARGET, target) || !(target >= 20.0f) ||
                target > 90.0f)
            {
                ESP_LOGW(TAG_NEO_CMD, "No valid target humidity, nothing sent");
                return {};
            }
            msg_type = {0x02, 0x36, 0x55};
            payload = {0x01, 0x01, static_cast<uint8_t>(target + 0.5f)};
            break;
        }

        // Auto preference: option 0-3 = Smart 3, Turbo 5, Moderate 6, Gentle 7
        case CommandType::setAutoPreference:
        {
            static const uint8_t RAW[] = {3, 5, 6, 7};
            size_t option;
            if (!self->try_get_select_index(SelectType::AUTO_MODE, option) || option >= sizeof(RAW))
                return {};
            msg_type = {0x02, 0x37, 0x55};
            payload = {0x01, 0x01, RAW[option]};
            break;
        }

        case CommandType::setDisplayOn:
            msg_type = {0x02, 0x0F, 0x50};
            payload = {0x01, 0x01, 0x01};
            break;

        case CommandType::setDisplayOff:
            msg_type = {0x02, 0x0F, 0x50};
            payload = {0x01, 0x01, 0x00};
            break;

        case CommandType::setNightlightOff:
            msg_type = {0x02, 0x0D, 0x55};
            payload = {0x01, 0x01, 0x00};
            break;

        // On or off, the panel's level (1 low, 2 high), the brightness kept for each
        // level, the brightness now, and the colour temperature in K
        case CommandType::setNightlightWhite:
        {
            const auto &light = self->get_pending_white_light();
            msg_type = {0x02, 0x0B, 0x55};
            payload = {0x01, 0x01, static_cast<uint8_t>(light.on ? 1 : 0),
                       0x05, 0x01, light.level,
                       0x06, 0x01, light.low,
                       0x07, 0x01, light.high,
                       0x02, 0x01, light.brightness,
                       0x03, 0x02, static_cast<uint8_t>(light.kelvin & 0xFF), static_cast<uint8_t>(light.kelvin >> 8)};
            break;
        }

        // The MCU answers with the status in its ACK
        case CommandType::requestHumidifierStatus:
            msg_type = {0x02, 0x31, 0x55};
            payload = {};
            break;

        case CommandType::resetCleanReminder:
            msg_type = {0x02, 0x65, 0x55};
            payload = {0x00, 0x01, 0x00};
            break;

        // What the scene does with the mist (01-05) and the light (06 on, 07
        // type). Sleep aid fades as the stock ESP's defaults: 100 to 1 %, 3400 to
        // 2100 K. Only the fields that the mode and the type need, as it does.
        case CommandType::setSceneConfig:
        {
            const auto &scene = self->get_scene();
            const uint8_t low = static_cast<uint8_t>(scene.seconds & 0xFF), high = static_cast<uint8_t>(scene.seconds >> 8);
            msg_type = {0x02, 0x60, 0x55};
            payload = {0x01, 0x01, static_cast<uint8_t>(scene.power ? 1 : 0)};
            if (scene.power)
            {
                payload.insert(payload.end(), {0x02, 0x01, scene.mode});
                if (scene.mode == 1)
                    payload.insert(payload.end(), {0x03, 0x01, scene.level});
                if (scene.mode == 4)
                    payload.insert(payload.end(), {0x04, 0x01, scene.preference});
                if (scene.mode != 1)
                    payload.insert(payload.end(), {0x05, 0x01, scene.target});
            }
            payload.insert(payload.end(), {0x06, 0x01, 0x01, 0x07, 0x01, scene.type});
            if (scene.type == 1)
                payload.insert(payload.end(), {0x0D, 0x02, low, high});
            if (scene.type == 2)
                payload.insert(payload.end(), {0x0A, 0x02, low, high, 0x0B, 0x01, 0x64, 0x0C, 0x01, 0x01,
                                               0x0E, 0x02, 0x48, 0x0D, 0x0F, 0x02, 0x34, 0x08});
            break;
        }

        case CommandType::setSceneStart:
            msg_type = {0x02, 0x66, 0x55};
            payload = {0x01, 0x01, 0x00};
            break;

        case CommandType::setSceneEnd:
            msg_type = {0x02, 0x66, 0x55};
            payload = {0x01, 0x01, 0x01};
            break;

        // What ran before the scene, in the stock ESP's order
        case CommandType::setSceneRestore:
        {
            const auto &scene = self->get_scene();
            msg_type = {0x02, 0x61, 0x55};
            payload = {0x01, 0x01, static_cast<uint8_t>(scene.power ? 1 : 0),
                       0x02, 0x01, scene.mode,
                       0x03, 0x01, scene.level,
                       0x04, 0x01, scene.preference,
                       0x05, 0x01, scene.target,
                       0x06, 0x01, static_cast<uint8_t>(scene.light.on ? 1 : 0),
                       0x08, 0x01, scene.light.brightness,
                       0x07, 0x02, static_cast<uint8_t>(scene.light.kelvin & 0xFF), static_cast<uint8_t>(scene.light.kelvin >> 8)};
            break;
        }

        // Mode, on ms, off ms, count
        case CommandType::setWifiLedOn:
            msg_type = {0x02, 0x18, 0x50};
            payload = {0x01, 0x01, 0x01, 0x02, 0x02, 0x7D, 0x00, 0x03, 0x02, 0x7D, 0x00, 0x04, 0x01, 0x00};
            break;

        case CommandType::setWifiLedBlinking:
            msg_type = {0x02, 0x18, 0x50};
            payload = {0x01, 0x01, 0x02, 0x02, 0x02, 0xF4, 0x01, 0x03, 0x02, 0xF4, 0x01, 0x04, 0x01, 0x00};
            break;

        case CommandType::setWifiLedOff:
            msg_type = {0x02, 0x18, 0x50};
            payload = {0x01, 0x01, 0x00, 0x02, 0x02, 0x4B, 0x00, 0x03, 0x02, 0x4B, 0x00, 0x04, 0x01, 0x00};
            break;

        default:
            ESP_LOGW(TAG_NEO_CMD, "Command not implemented: %s", command_type_to_string(cmd));
            return {};
        }

        return build_levoit_message(msg_type, payload, messageUpCounter);
    }

} // namespace levoit

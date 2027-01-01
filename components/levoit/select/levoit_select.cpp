#include "levoit_select.h"
#include "../levoit.h"
#include "../types.h"
#include "../esphome_ns.h"
#include "../fan_modes.h"
#include "esphome/core/log.h"
#include "esphome/components/select/select_traits.h"

namespace esphome
{
  namespace levoit_component
  {

    static const char *const TAG = "levoit.select";

    void LevoitSelect::setup() {
      switch (this->type_) {
        case SelectType::DRY_LEVEL:
          this->traits.set_options({"Low", "High"});
          break;
        case SelectType::AUTO_PROFILE:
          // Superior 6000S Auto: 02 37 55 key 01 / status 0x13, 1 = 50 % target, 2 = 55 %
          this->traits.set_options({"50%", "55%"});
          break;
        case SelectType::HUMIDITY_SUBTYPE:
          // Superior 6000S Humidity mode: 02 37 55 key 02 / status 0x21, 1 = Smart, 2 = Fan
          this->traits.set_options({"Smart", "Fan"});
          break;
        case SelectType::AUTO_MODE:
          if (parent_ && parent_->get_model() == ModelType::EVERESTAIR)
            this->traits.set_options({"Default", "Eco"});  // EverestAir: only Default(0) and Eco(3)
          else if (parent_ && parent_->get_model() == ModelType::CORE600S)
            this->traits.set_options({"Default", "Quiet", "Room Size", "ECO"});
          else if (parent_ && parent_->get_model() == ModelType::VITALPETPRO)
            this->traits.set_options({"Quiet", "Balanced", "Performance"});  // fan modes 08, 09, 0A
          else if (parent_ && parent_->get_model() == ModelType::NEOCLASSIC650S)
            this->traits.set_options({"Smart", "Turbo", "Moderate", "Gentle"});  // 02 37 55: 3, 5, 6, 7
          else
            this->traits.set_options({"Default", "Quiet", "Room Size"});
          break;
        case SelectType::SLEEP_MODE:
          this->traits.set_options({"Default","Custom"});
          break;
        // SelectType::QUICK_CLEAN_FAN_LEVEL case removed — see types.h note.
        case SelectType::WHITE_NOISE_FAN_LEVEL:
          this->traits.set_options({"Low","Medium","High","Highest","Minimum"});
          break;
        case SelectType::SLEEP_MODE_FAN_MODE_LEVEL:
          this->traits.set_options({"Low","Medium","High","Highest","Minimum"});
          break;
        case SelectType::DAYTIME_FAN_MODE:
          // Vital TLV 0x22: daytime preset fan-mode enum byte:
          // 0x00=Manual, 0x01=Sleep, 0x02=Auto, 0x05=Pet (parallels TLV 0x03).
          this->traits.set_options({"Manual", "Sleep", "Auto", "Pet"});
          break;
        case SelectType::NIGHTLIGHT:
          this->traits.set_options({"Off","Mid","Full"});
          break;
        case SelectType::LIGHT_MODE:
          this->traits.set_options({"Off", "Nightlight", "Breathing"});
          break;
        case SelectType::WHITE_NOISE_SOUND:
          this->traits.set_options({
              "Sound 01", "Sound 02", "Sound 03", "Sound 04", "Sound 05",
              "Sound 06", "Sound 07", "Sound 08", "Sound 09", "Sound 10",
              "Sound 11", "Sound 12", "Sound 13", "Sound 14", "Sound 15"});
          break;
        case SelectType::SLEEP_PREFERENCE:
          // TLV 0x18 byte values, empirically verified on MCU 2.0.0 via
          // on-device probing (Probe 3 + recovery steps): 0x00=Default,
          // 0x01=Custom1, 0x02=Custom2. The byte is also the "gate" for
          // the bulk-prefs SET path — when it's 0x00, writes to the other
          // 11 cluster TLVs (0x05..0x0F local tags on CMD 02 02 55) are
          // silently dropped by the MCU. See docs/STOCK_FIRMWARE_FINDINGS.md
          // ("Gate behavior") and docs/MCU_2.0.0_baseline.md ("Sleep / QC /
          // WN / DT bulk write") for the full protocol.
          this->traits.set_options({"Default", "Custom1", "Custom2"});
          break;
        case SelectType::QUICK_CLEAN_FAN_SPEED:
        case SelectType::WHITE_NOISE_FAN_SPEED:
          // Index = the MCU byte (TLV 0x1B, 0x1E)
          this->traits.set_options({"Minimum", "1", "2", "3", "4"});
          break;
        case SelectType::SLEEP_FAN_SPEED:
          // Index = the MCU byte (TLV 0x1F)
          this->traits.set_options({"Minimum", "1", "2", "3", "4", "Auto"});
          break;
        case SelectType::DAYTIME_WORK_MODE:
          // TLV 0x22 (mode) and 0x23 (speed) together, see LevoitDevice
          this->traits.set_options({"Auto", "1", "2", "3", "4", "Pet"});
          break;
        case SelectType::QUIET_TRIGGER:
          // Eleva 300X CMD 02 21 55 key 06: index = byte (0 = light sensor, 1 = time window)
          this->traits.set_options({"Light", "Timer"});
          break;
        case SelectType::AUTO_CLEAN_MODE:
          // Vital Pet Pro, run by the ESP: index 0 off, 1 every day at the set
          // time, 2 at the set time once the filter wore by the set %
          this->traits.set_options({"Off", "Schedule", "Auto"});
          break;
        case SelectType::SCENE:
          // NeoClassic 650S CMD 02 60 55 tag 07: index = value, 0 = no scene
          this->traits.set_options({"Off", "Wake Up", "Sleep Aid", "Rhythm"});
          break;
        case SelectType::FAN_OPERATING_MODE_SELECT:
          if (parent_ && parent_->get_model() == ModelType::CORE200S)
            this->traits.set_options({"Manual", "Sleep"});
          else if (parent_ && (parent_->get_model() == ModelType::CORE300S || parent_->get_model() == ModelType::CORE400S || parent_->get_model() == ModelType::CORE600S))
            this->traits.set_options({"Manual", "Sleep", "Auto"});
          else if (parent_ && (parent_->get_model() == ModelType::VITAL100S || parent_->get_model() == ModelType::VITAL200S))
            this->traits.set_options({"Manual", "Sleep", "Auto", "Pet"});
          else if (parent_ && (parent_->get_model() == ModelType::SPROUT || parent_->get_model() == ModelType::OASISMIST450S))
            this->traits.set_options({"Manual", "Auto"});
          else if (parent_ && parent_->get_model() == ModelType::EVERESTAIR)
            this->traits.set_options({"Manual", "Sleep", "Auto", "Turbo"});
          else if (parent_ && (parent_->get_model() == ModelType::ELEVA300X || parent_->get_model() == ModelType::CLASSIC300S ||
                               parent_->get_model() == ModelType::VITALPETPRO || parent_->get_model() == ModelType::NEOCLASSIC650S))
            this->traits.set_options({"Manual", "Sleep", "Auto"});
          else
            this->traits.set_options({"Manual"});
          break;
        default:
          break;
      }
    }
    void LevoitSelect::dump_config() { LOG_SELECT("", "Levoit Select", this); }

    void LevoitSelect::control(const std::string &value)
    {
      // Find index of the selected option
      const auto &options = this->traits.get_options();
      auto it = std::find(options.begin(), options.end(), value);

      if (it == options.end()) {
        ESP_LOGW(TAG, "Unknown select option: %s", value.c_str());
        return;
      }

      uint32_t index = it - options.begin();
      if (this->type_ == SelectType::FAN_OPERATING_MODE_SELECT ||
          this->type_ == SelectType::DAYTIME_FAN_MODE) {
        int mode = fan_operating_mode_to_raw(value);
        if (mode < 0) {
          ESP_LOGW(TAG, "Unknown fan operating mode option: %s", value.c_str());
          return;
        }
        index = static_cast<uint32_t>(mode);
      }

      // Optimistic update for HA UI (string!)
      this->publish_state(value);

      if (!parent_) {
        ESP_LOGW(TAG, "No parent set for select");
        return;
      }

      // Send numeric command to device
      parent_->on_select_command(this->type_, index);
    }

  } // namespace levoit_component
} // namespace esphome

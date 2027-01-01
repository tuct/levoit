#include "levoit_device.h"
#include "levoit_log.h"
#include "levoit_message.h"

#include <stdio.h>
#include <string.h>
#include <cinttypes>
#include <cstdint>
#include <vector>
#include <functional>
#include <algorithm>
#include "decoder.h"
#include "lv600s_status.h"
#include "lv600s_presets.h"
#include "fan_modes.h"
#include "tlv.h"
#include "vital_status.h"
#include "core_status.h"
#include "core_commands.h"
#include "vital_commands.h"
#include "sprout_commands.h"
#include "superior_commands.h"
#include "oasismist_commands.h"
#include "classic300s_commands.h"
#include "neoclassic650s_commands.h"
#include "decoder_helpers.h"   // format_duration_minutes
#include "sprout_status.h"

namespace levoit
{

        static const char *const TAG = "levoit";

        // Up to 64 bytes as "A5.22.4D ..." for the TX logs
        static constexpr size_t HEX_DUMP_SIZE = 64 * 3 + 4;
        static const char *hex_dump_(char *buf, const uint8_t *data, size_t len)
        {
            size_t pos = 0;
            for (size_t i = 0; i < len && i < 64; i++)
                pos += snprintf(buf + pos, HEX_DUMP_SIZE - pos, i ? ".%02X" : "%02X", data[i]);
            if (len > 64)
                snprintf(buf + pos, HEX_DUMP_SIZE - pos, "...");
            return buf;
        }

        // publish_*: the decoders' view. Record the slot; the LevoitHost
        // method below runs only when it changed. The entity dedup in those
        // methods stays, so what reaches Home Assistant is what reached it
        // before the state moved here.
        void LevoitDevice::publish_switch(SwitchType type, bool state)
        {
            if (this->state_.set_switch(type, state))
                host_->switch_changed(type, state);
        }

        void LevoitDevice::publish_sensor(SensorType type, float value)
        {
            if (this->state_.set_sensor(type, value))
                host_->sensor_changed(type, value);
        }

        void LevoitDevice::apply_mcu_timer(uint32_t remaining_sec, uint32_t initial_sec)
        {
            // The last report still has the time as set, with 0 s left: the
            // timer is over, so the number goes to 0 too.
            if (remaining_sec == 0)
                initial_sec = 0;
            const uint16_t remaining_min = static_cast<uint16_t>((remaining_sec + 59) / 60);
            const uint16_t initial_min = static_cast<uint16_t>((initial_sec + 59) / 60);

            this->publish_number(NumberType::TIMER, initial_min);
            this->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL, format_duration_minutes(initial_min));
            this->publish_sensor(SensorType::TIMER_CURRENT, remaining_min);
            this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(remaining_min));

            if (remaining_sec > 0)
            {
                this->start_timer();
                return;
            }
            this->stop_timer();
            this->set_timer_stop_pending(false); // MCU confirmed timer off
        }

        void LevoitDevice::publish_number(NumberType type, float value)
        {
            if (this->state_.set_number(type, value))
                host_->number_changed(type, value);
        }

        void LevoitDevice::publish_select(SelectType type, uint32_t value)
        {
            if (this->state_.set_select(type, value))
                host_->select_changed(type, value);
        }

        void LevoitDevice::publish_text_sensor(TextSensorType type, const std::string &value)
        {
            if (this->state_.set_text(type, value))
                host_->text_changed(type, value);
        }

        void LevoitDevice::publish_binary_sensor(BinarySensorType type, bool state)
        {
            if (this->state_.set_binary(type, state))
                host_->binary_changed(type, state);
        }

        void LevoitDevice::update_bulk_pref(uint8_t tlv_id, uint32_t value)
        {
            // Maps status TLV id (0x18..0x23) to BulkPrefsCache field +
            // seen_mask bit. The seen_mask uses (tlv_id - 0x18) as bit
            // position so the 12 TLVs map linearly to bits 0..11.
            if (tlv_id < 0x18 || tlv_id > 0x23) {
                ESP_LOGW("levoit.bulk_prefs", "update_bulk_pref: out-of-range tlv_id=0x%02X", tlv_id);
                return;
            }
            const bool was_valid = bulk_prefs_.valid();
            switch (tlv_id) {
                case 0x18: bulk_prefs_.sleep_type = (uint8_t)value; break;
                case 0x19: bulk_prefs_.qc_enabled = (uint8_t)value; break;
                case 0x1A: bulk_prefs_.qc_min    = (uint16_t)value; break;
                case 0x1B: bulk_prefs_.qc_fan    = (uint8_t)value; break;
                case 0x1C: bulk_prefs_.wn_enabled= (uint8_t)value; break;
                case 0x1D: bulk_prefs_.wn_min    = (uint16_t)value; break;
                case 0x1E: bulk_prefs_.wn_fan    = (uint8_t)value; break;
                case 0x1F: bulk_prefs_.sleep_fan = (uint8_t)value; break;
                case 0x20: bulk_prefs_.sleep_min = (uint16_t)value; break;
                case 0x21: bulk_prefs_.dt_enabled= (uint8_t)value; break;
                case 0x22: bulk_prefs_.dt_mode   = (uint8_t)value; break;
                case 0x23: bulk_prefs_.dt_level  = (uint8_t)value; break;
            }
            bulk_prefs_.seen_mask |= (uint16_t)(1u << (tlv_id - 0x18));
            ESP_LOGD("levoit.bulk_prefs",
                     "update tlv=0x%02X val=%u seen_mask=0x%03X",
                     tlv_id, (unsigned)value, (unsigned)bulk_prefs_.seen_mask);
            if (!was_valid && bulk_prefs_.valid()) {
                ESP_LOGI("levoit.bulk_prefs",
                         "cache now VALID — sleep[type=%u fan=%u min=%u] "
                         "QC[en=%u fan=%u min=%u] WN[en=%u fan=%u min=%u] "
                         "DT[en=%u mode=%u lvl=%u]",
                         bulk_prefs_.sleep_type, bulk_prefs_.sleep_fan, bulk_prefs_.sleep_min,
                         bulk_prefs_.qc_enabled, bulk_prefs_.qc_fan, bulk_prefs_.qc_min,
                         bulk_prefs_.wn_enabled, bulk_prefs_.wn_fan, bulk_prefs_.wn_min,
                         bulk_prefs_.dt_enabled, bulk_prefs_.dt_mode, bulk_prefs_.dt_level);
            }
        }
        void LevoitDevice::publish_sprout_light(bool on, float brightness, float color_temp, bool breathing)
        {
            host_->sprout_light_changed(on, brightness, color_temp, breathing);
        }

        void LevoitDevice::sendSproutLightDirect(bool on, bool breathing, uint8_t bri_pct, uint16_t ct_k)
        {
            // Store values so build_sprout_command reads them instead of number states
            this->pending_led_bri_ = bri_pct;
            this->pending_led_ct_ = ct_k;
            if (!on) {
                this->sendCommand(setSproutLedOff);
            } else if (breathing) {
                this->sendCommand(setSproutLightBreathing);
            } else {
                this->sendCommand(setSproutLightNightlight);
            }
        }

        void LevoitDevice::send_nightlight_color(bool on, uint8_t red, uint8_t green, uint8_t blue)
        {
            NightlightColor wanted{on, red, green, blue};
            // Off keeps the last colour, as the app's off frame does
            if (!on)
            {
                const NightlightColor &last = nightlight_reported_ ? reported_nightlight_ : pending_nightlight_;
                wanted.red = last.red;
                wanted.green = last.green;
                wanted.blue = last.blue;
            }
            this->pending_nightlight_ = wanted;
            this->sendCommand(setNightlightColor);
        }

        void LevoitDevice::publish_nightlight_color(bool on, uint8_t red, uint8_t green, uint8_t blue)
        {
            const NightlightColor reported{on, red, green, blue};
            if (nightlight_reported_ && reported == reported_nightlight_)
                return;
            nightlight_reported_ = true;
            reported_nightlight_ = reported;
            host_->nightlight_color_changed(on, red, green, blue);
        }

        void LevoitDevice::send_white_light(bool on, uint8_t brightness, uint16_t kelvin)
        {
            this->end_scene_(true);
            WhiteLight wanted = white_light_reported_ ? reported_white_light_ : pending_white_light_;
            const bool levels_differ = light_low_ != 0 && (wanted.low != light_low_ || wanted.high != light_high_);
            if (light_low_ != 0)
            {
                wanted.low = light_low_;
                wanted.high = light_high_;
            }
            wanted.on = on;
            if (on)
            {
                wanted.brightness = brightness < 1 ? 1 : (brightness > 100 ? 100 : brightness);
                wanted.kelvin = kelvin < 1700 ? 1700 : (kelvin > 5500 ? 5500 : kelvin);
                // A brightness that is one of the two steps selects that step
                if (wanted.brightness == wanted.low)
                    wanted.level = 1;
                else if (wanted.brightness == wanted.high)
                    wanted.level = 2;
                uint8_t &step = wanted.level == 2 ? wanted.high : wanted.low;
                light_override_ = light_low_ != 0 && step != wanted.brightness;
                step = wanted.brightness;
            }
            else
                wanted.brightness = wanted.level == 2 ? wanted.high : wanted.low;
            this->pending_white_light_ = wanted;
            // Off: the steps go back while the light is still on, the stock ESP
            // never sends them with the light off
            if (on || levels_differ)
                this->sendCommand(setNightlightWhite);
            if (!on)
                this->sendCommand(setNightlightOff);
            this->request_status_soon_();
        }

        void LevoitDevice::publish_white_light(const WhiteLight &light, uint8_t course)
        {
            light_course_ = course;
            if (white_light_reported_ && light == reported_white_light_)
                return;
            // On at the first report with another step than ours: the host had
            // set that brightness before this ESP restarted, so leave it alone
            if (!white_light_reported_ && light.on && light_low_ != 0)
                light_override_ = light.low != light_low_ || light.high != light_high_;
            white_light_reported_ = true;
            reported_white_light_ = light;
            host_->white_light_changed(light.on, light.brightness, light.kelvin);
            if (light_low_ == 0)
            {
                // First start: the steps are what the MCU has. Without a high
                // step above the low one (an MCU can hold 20 % for both, and
                // then the button's second step changes nothing) it is 100 %.
                light_low_ = light.low < 1 || light.low > 100 ? 20 : light.low;
                light_high_ = light.high <= light_low_ || light.high > 100 ? 100 : light.high;
                platform_->save_u32(PREF_NIGHTLIGHT_LOW, light_low_);
                platform_->save_u32(PREF_NIGHTLIGHT_HIGH, light_high_);
            }
            this->publish_number(NumberType::NIGHTLIGHT_LOW, light_low_);
            this->publish_number(NumberType::NIGHTLIGHT_HIGH, light_high_);
            if (!light.on)
                light_override_ = false;
            this->sync_light_levels_();
        }

        // Brings the MCU's two night light steps back to the wanted ones, unless
        // a brightness from the host is showing. Runs on a changed report, so a
        // step the MCU does not take is not sent over and over; if it ignores
        // them while the light is off, the next tap's report corrects it.
        void LevoitDevice::sync_light_levels_()
        {
            // Not in a scene: the MCU is changing the brightness itself
            if (light_low_ == 0 || !white_light_reported_ || light_override_ || scene_.type != 0)
                return;
            WhiteLight wanted = reported_white_light_;
            if (wanted.low == light_low_ && wanted.high == light_high_)
                return;
            wanted.low = light_low_;
            wanted.high = light_high_;
            wanted.brightness = wanted.level == 2 ? wanted.high : wanted.low;
            ESP_LOGI(TAG, "Night light steps back to %u %% and %u %%", light_low_, light_high_);
            this->pending_white_light_ = wanted;
            this->sendCommand(setNightlightWhite);
            this->request_status_soon_();
        }

        // ---- NeoClassic 650S scenes ----
        // As humidifier_start_scene_mode in the stock ESP: configuration, then
        // start. The mist goes on as it is, and stays off when the unit is off.
        void LevoitDevice::start_scene_(uint8_t type)
        {
            // The stock ESP refuses a scene without tank (11606000) or water
            // (11605000), and with an error
            if (type > 3 || !this->fan_status_seen_ || this->mist_blocked_(false))
            {
                ESP_LOGW(TAG, "No scene without water and tank, or with a fault");
                this->publish_select(SelectType::SCENE, scene_.type);
                return;
            }
            if (scene_.type == 0)
            {
                // Kept for the end; a scene that replaces another one keeps what
                // ran before the first
                static const uint8_t MODES[] = {1, 2, 4};
                static const uint8_t PREFERENCES[] = {3, 5, 6, 7};
                const int mode = this->state_.fan.mode, level = this->state_.fan.manual_speed();
                float target;
                uint32_t preference;
                scene_ = Scene{};
                scene_.power = this->state_.fan.power == 1;
                if (mode >= 0 && mode <= 2)
                    scene_.mode = MODES[mode];
                if (level >= 1 && level <= 5)
                    scene_.level = static_cast<uint8_t>(level);
                if (this->state_.get_select(SelectType::AUTO_MODE, preference) && preference < sizeof(PREFERENCES))
                    scene_.preference = PREFERENCES[preference];
                if (this->state_.get_number(NumberType::HUMIDITY_TARGET, target) && target >= 20.0f && target <= 90.0f)
                    scene_.target = static_cast<uint8_t>(std::lround(target));
                scene_.light = reported_white_light_;
            }
            float minutes = 15.0f;
            this->state_.get_number(NumberType::SCENE_MINUTES, minutes);
            scene_.seconds = static_cast<uint16_t>(std::lround(minutes) * 60);
            scene_.type = type;
            this->sendCommand(setSceneConfig);
            this->sendCommand(setSceneStart);
            this->publish_select(SelectType::SCENE, type);
            platform_->set_timeout("neoclassic650s_scene", scene_.seconds * 1000u, [this]() { this->end_scene_(true); });
            this->request_status_soon_();
        }

        // As humdifier_stop_cur_scene_mode, which restores first
        void LevoitDevice::end_scene_(bool restore)
        {
            if (scene_.type == 0)
                return;
            platform_->cancel_timeout("neoclassic650s_scene");
            if (restore)
                this->sendCommand(setSceneRestore);
            this->sendCommand(setSceneEnd);
            scene_.type = 0;
            this->publish_select(SelectType::SCENE, 0);
            this->request_status_soon_();
        }

        void LevoitDevice::scene_stopped_on_panel()
        {
            // The stock ESP restores with the power and the light off
            scene_.power = false;
            scene_.light.on = false;
            this->end_scene_(true);
        }

        void LevoitDevice::check_scene()
        {
            if (scene_.type == 0)
                return;
            if (scene_.power && this->state_.fan.power == 0)
                this->end_scene_(false);
            else if (this->mist_blocked_(false))
                this->end_scene_(true);
        }

        void LevoitDevice::apply_timer_report(uint32_t seconds)
        {
            const uint16_t mins = static_cast<uint16_t>((seconds + 59) / 60);
            if (seconds > 0)
                this->start_esp_timer(seconds);
            else
                this->stop_esp_timer();
            this->publish_number(NumberType::TIMER, mins);
            this->publish_sensor(SensorType::TIMER_CURRENT, mins);
            this->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL, format_duration_minutes(mins));
            this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(mins));
        }

        void LevoitDevice::request_status_soon_()
        {
            platform_->set_timeout("neoclassic650s_status", 300, [this]() {
                this->sendCommand(CommandType::requestHumidifierStatus);
            });
        }

        // NeoClassic 650S frames that a power off makes pointless: power, display,
        // mode, level, target, Auto preference, and a scene that has not started
        static bool moot_when_off_(const std::vector<uint8_t> &frame)
        {
            switch (frame[8] << 8 | frame[7])
            {
            case 0x5000:
            case 0x500F:
            case 0x5532:
            case 0x5533:
            case 0x5536:
            case 0x5537:
            case 0x5560:
                return true;
            case 0x5566:
                return frame[12] == 0x00; // start; 01 is the end
            default:
                return false;
            }
        }

        void LevoitDevice::transmit_(const std::vector<uint8_t> &message)
        {
            if (this->model_ != ModelType::NEOCLASSIC650S)
            {
                platform_->write(message.data(), message.size());
                return;
            }
            // Off always gets a place. It drops what means nothing once the unit
            // is off; the end of a scene, the light and the rest still go first.
            if (message.size() == 13 && message[7] == 0x00 && message[8] == 0x50 && message[12] == 0x00)
            {
                tx_queue_.erase(std::remove_if(tx_queue_.begin() + (tx_waiting_ ? 1 : 0), tx_queue_.end(), moot_when_off_),
                                tx_queue_.end());
            }
            else if (tx_queue_.size() >= 16)
            {
                ESP_LOGW(TAG, "Command queue full, dropped %02X %02X", message[7], message[8]);
                return;
            }
            tx_queue_.push_back(message);
            if (!tx_waiting_)
                this->transmit_next_();
        }

        void LevoitDevice::transmit_next_()
        {
            tx_waiting_ = !tx_queue_.empty();
            if (!tx_waiting_)
                return;
            tx_repeats_ = 0;
            tx_sent_ms_ = platform_->millis();
            platform_->write(tx_queue_.front().data(), tx_queue_.front().size());
        }

        void LevoitDevice::transmit_tick_(uint32_t now)
        {
            if (!tx_waiting_ || now - tx_sent_ms_ < 2000)
                return;
            const std::vector<uint8_t> &frame = tx_queue_.front();
            if (tx_repeats_ >= 3)
            {
                ESP_LOGW(TAG, "No answer to command %02X %02X, dropped", frame[7], frame[8]);
                tx_queue_.pop_front();
                this->transmit_next_();
                return;
            }
            tx_repeats_++;
            tx_sent_ms_ = now;
            platform_->write(frame.data(), frame.size());
        }

        void LevoitDevice::send_aqi_to_mcu(uint16_t aqi)
        {
            bool display_on = false;
            this->state_.get_switch(SwitchType::DISPLAY, display_on);
            if (!display_on)
                return;
            this->pending_aqi_ = aqi;
            this->sendCommand(setSproutAqiScale);
        }

        // Single entry point for publishing the ESP-side filter estimate. Every
        // caller goes through here so the MCU-owned guard cannot be forgotten in one
        // of them - which is exactly what happened when the periodic CADR path kept
        // overwriting the Core200S value once a minute.

        // try_get_*: the builders' view of the same slots. A slot is known
        // once the MCU reported it or a command requested it, whether or not
        // the matching entity is configured.
        bool LevoitDevice::try_get_number_state(NumberType type, float &out) const
        {
            return this->state_.get_number(type, out);
        }

        bool LevoitDevice::try_get_select_index(SelectType type, size_t &out) const
        {
            // The slot holds what publish_select / on_select_command carry:
            // the raw MCU mode for the fan mode selects, the option index for
            // the others, which is what the builders expect here.
            uint32_t value;
            if (!this->state_.get_select(type, value))
                return false;
            out = static_cast<size_t>(value);
            return true;
        }

        bool LevoitDevice::try_get_switch_state(SwitchType type, bool &out) const
        {
            return this->state_.get_switch(type, out);
        }

        void LevoitDevice::apply_fan_status(int power, int speed, int mode)
        {
            this->fan_status_seen_ = true;
            if (speed != -1)
                this->fan_sleep_speed_ = (speed == 0);
            // Every report goes to the fan entity, as before: it merges the
            // -1 sentinels itself and knows which of its fields moved.
            this->state_.set_fan(power, speed, mode);
            host_->fan_changed(power, speed, mode);
        }

        void LevoitDevice::publish_filter_stats_now()
        {
            float filter_left = this->calculate_filter_life_left_percent();
            this->publish_sensor(SensorType::FILTER_LIFE_LEFT, filter_left);
            if (this->model_ != ModelType::SUPERIOR6000S)
                this->publish_binary_sensor(BinarySensorType::FILTER_LOW, filter_left < 5.0f);
            this->push_filter_pct_if_changed(filter_left);
            this->sync_filter_led_(filter_left);
            if (this->model_ == ModelType::VITALPETPRO)
                this->publish_sensor(SensorType::AUTO_CLEAN_FILTER_USED,
                                     std::round(this->petpro_filter_used_since_clean() * 10.0f) / 10.0f);
        }

        // ---- Vital Pet Pro auto clean ----
        float LevoitDevice::petpro_filter_used_since_clean() const
        {
            float months;
            if (!this->state_.get_number(NumberType::FILTER_LIFETIME_MONTHS, months) || months <= 0.0f)
                return 0.0f;
            const float capacity_seconds = months * 30.0f * 24.0f * 3600.0f;
            const uint32_t used = filter_seconds_ >= autoclean_base_ ? filter_seconds_ - autoclean_base_ : filter_seconds_;
            return (float)used / capacity_seconds * 100.0f;
        }

        void LevoitDevice::petpro_self_clean_running(bool running)
        {
            if (running && !petpro_clean_running_)
            {
                // A clean started, from anywhere: count the wear from here
                autoclean_base_ = filter_seconds_;
                platform_->save_u32(PREF_AUTO_CLEAN_BASE, autoclean_base_);
                this->publish_sensor(SensorType::AUTO_CLEAN_FILTER_USED, 0.0f);
            }
            petpro_clean_running_ = running;
        }

        void LevoitDevice::petpro_auto_clean_restore_()
        {
            uint32_t v = 0;
            if (platform_->load_u32(PREF_AUTO_CLEAN_MODE, v) && v <= 2)
                autoclean_mode_ = static_cast<uint8_t>(v);
            if (platform_->load_u32(PREF_AUTO_CLEAN_TIME, v) && v < 1440)
                autoclean_minute_ = static_cast<uint16_t>(v);
            if (platform_->load_u32(PREF_AUTO_CLEAN_AFTER, v) && v >= 1 && v <= 100)
                autoclean_after_ = static_cast<uint8_t>(v);
            if (platform_->load_u32(PREF_AUTO_CLEAN_BASE, v))
                autoclean_base_ = v <= filter_seconds_ ? v : filter_seconds_;
            if (platform_->load_u32(PREF_AUTO_CLEAN_LAST, v))
                autoclean_last_run_ = v;
            ESP_LOGI(TAG, "Auto clean: mode %u, %02u:%02u, after %u %% of the filter",
                     (unsigned)autoclean_mode_, (unsigned)(autoclean_minute_ / 60),
                     (unsigned)(autoclean_minute_ % 60), (unsigned)autoclean_after_);
        }

        void LevoitDevice::petpro_auto_clean_publish_()
        {
            // Through the host directly: the state slots would skip a value
            // that did not change, and a refused one must go back to the entity.
            this->state_.set_select(SelectType::AUTO_CLEAN_MODE, autoclean_mode_);
            host_->select_changed(SelectType::AUTO_CLEAN_MODE, autoclean_mode_);
            this->state_.set_number(NumberType::AUTO_CLEAN_TIME, autoclean_minute_);
            host_->number_changed(NumberType::AUTO_CLEAN_TIME, autoclean_minute_);
            this->state_.set_number(NumberType::AUTO_CLEAN_AFTER, autoclean_after_);
            host_->number_changed(NumberType::AUTO_CLEAN_AFTER, autoclean_after_);
        }

        // Every 10 s. Fires once per day, in the AUTO_CLEAN_WINDOW_MIN minutes
        // from the set time, so a clock that syncs late or a reboot at that
        // minute still runs it, and a run the window spans midnight for
        // counts once.
        void LevoitDevice::petpro_auto_clean_tick_()
        {
            if (autoclean_mode_ == 0)
                return;
            uint32_t epoch_local = 0;
            if (!platform_->local_time(epoch_local))
                return;
            const uint32_t minutes = epoch_local / 60;
            if (minutes < autoclean_minute_)
                return;
            const uint32_t since_set = minutes - autoclean_minute_;
            if (since_set % 1440 >= AUTO_CLEAN_WINDOW_MIN)
                return;
            const uint32_t run = since_set / 1440;  // days since the epoch, at the set time
            if (run == autoclean_last_run_)
                return;
            autoclean_last_run_ = run;
            platform_->save_u32(PREF_AUTO_CLEAN_LAST, autoclean_last_run_);
            if (petpro_clean_running_)
            {
                ESP_LOGI(TAG, "Auto clean: a clean is already running");
                return;
            }
            if (autoclean_mode_ == 2)
            {
                const float used = this->petpro_filter_used_since_clean();
                if (used < (float)autoclean_after_)
                {
                    ESP_LOGI(TAG, "Auto clean: %.1f %% of the filter used since the last clean, waits for %u %%",
                             used, (unsigned)autoclean_after_);
                    return;
                }
            }
            ESP_LOGI(TAG, "Auto clean: starting the self clean");
            this->sendCommand(CommandType::setSelfCleanStart);
        }

        // Core models: the filter LED shows FILTER_LOW, as the panel's
        // check-filter light. Not on the Core 200S, whose MCU keeps a filter
        // counter of its own (has_mcu_filter_reset).
        void LevoitDevice::sync_filter_led_(float filter_left)
        {
            if (!this->is_core_model() || this->has_mcu_filter_reset())
                return;
            const bool wanted = filter_left < 5.0f;
            if (wanted == filter_led_on_)
                return;
            filter_led_on_ = wanted;
            this->sendCommand(wanted ? CommandType::setFilterLedOn : CommandType::setFilterLedOff);
        }

        // EverestAir, Vital Pet Pro: mirror the ESP-computed filter % onto the
        // MCU's panel indicator via CMD=02 05 55. Only sends when the rounded
        // integer % changes, so the periodic recompute doesn't spam the MCU.
        // (The Pet Pro's stock ESP repeats it once a minute; the MCU keeps no
        // filter count of its own, devices/levoit-vital-pet-pro/uart/session20.txt.)
        void LevoitDevice::push_filter_pct_if_changed(float filter_left)
        {
            if (this->model_ != ModelType::EVERESTAIR && this->model_ != ModelType::VITALPETPRO)
                return;
            int pct = static_cast<int>(filter_left + 0.5f);
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
            if (pct == this->last_sent_filter_pct_)
                return;
            this->last_sent_filter_pct_ = pct;
            this->set_pending_filter_pct(static_cast<uint8_t>(pct));
            this->sendCommand(CommandType::setFilterPercent);
            ESP_LOGD(TAG, "Pushed filter %% to MCU panel: %d%%", pct);
        }
        void LevoitDevice::on_switch_command(SwitchType type, bool state)
        {
            if (lv600s_)
            {
                if (type == SwitchType::DISPLAY)
                    lv600s_->set_display(state);
                return;
            }
            // OasisMist 450S: auto-off is an Auto setting. The app offers it only
            // in Auto and every captured command was sent there (uart/session1,
            // session8); outside Auto nothing is sent and the switch goes back.
            // Classic 300S: the app sent it in Auto (uart/session5) and in Sleep
            // (session7); Manual has no target to stop at.
            const bool auto_off_refused =
                type == SwitchType::AUTO_OFF &&
                ((this->model_ == ModelType::OASISMIST450S && this->state_.fan.mode != 2) ||
                 (this->model_ == ModelType::CLASSIC300S && this->state_.fan.mode != 2 && this->state_.fan.mode != 1));
            if (auto_off_refused)
            {
                ESP_LOGW(TAG, "Auto off can only be set in %s", this->model_ == ModelType::CLASSIC300S ? "Auto or Sleep" : "Auto mode");
                bool last = false;
                this->state_.get_switch(type, last);
                host_->switch_changed(type, last);
                return;
            }
            // NeoClassic 650S: the stock ESP refuses the display while the unit is off
            // (11005000) and in Sleep (11018000), where the panel is dark
            if (type == SwitchType::DISPLAY && this->model_ == ModelType::NEOCLASSIC650S &&
                (this->state_.fan.power == 0 || this->state_.fan.mode == 1))
            {
                ESP_LOGW(TAG, "The display can only be switched with the unit on and not in Sleep");
                bool last = false;
                this->state_.get_switch(type, last);
                host_->switch_changed(type, last);
                return;
            }
            // The requested value is the state until the MCU reports back,
            // which is what the builders read through try_get_switch_state.
            this->state_.set_switch(type, state);
            this->note_command();
            // Optional: restrict by model
            // if (model_ != ModelType::VITAL200S && type == SwitchType::QUICK_CLEAN) return;

            switch (type)
            {
            case SwitchType::DISPLAY:
                this->sendCommand(state ? setDisplayOn : setDisplayOff);
                // NeoClassic 650S: the stock ESP sets the Wi-Fi light again after
                // the display comes on
                if (this->model_ == ModelType::NEOCLASSIC650S && state && wifi_led_state_ == WifiLedState::SOLID)
                    this->sendCommand(setWifiLedOn);
                // Vital Pet Pro: the display setting follows, as from the stock
                // ESP (devices/levoit-vital-pet-pro/uart/session4.txt)
                if (this->model_ == ModelType::VITALPETPRO)
                    this->sendCommand(setDisplaySetting);
                break;

            case SwitchType::SELF_CLEAN:
                this->sendCommand(state ? setSelfCleanStart : setSelfCleanPause);
                break;

            case SwitchType::CHILD_LOCK:
                this->sendCommand(state ? setDisplayLockOn : setDisplayLockOff);
                break;

            case SwitchType::LIGHT_DETECT:
                this->sendCommand(state ? setLightDetectOn : setLightDetectOff);
                break;

            case SwitchType::QUICK_CLEAN:
            case SwitchType::DAYTIME_ENABLED:
                // Part of the 12-TLV bulk write — see setBulkPrefs. The new
                // switch state has already been optimistically published by
                // LevoitSwitch::write_state before this handler runs (and
                // set_has_state(true) is now called explicitly there — see
                // e567c31), so the builder reads it via get_switch(...)->state.
                this->sendCommand(setBulkPrefs);
                break;

            case SwitchType::WHITE_NOISE:
                // Vital 200S: a stage of the custom sleep mode, in the bulk write
                if (this->model_ == ModelType::VITAL200S)
                {
                    this->sendCommand(setBulkPrefs);
                    break;
                }
                this->sendCommand(state ? setSproutWhiteNoiseOn : setSproutWhiteNoiseOff);
                break;

            case SwitchType::LED_RING:
                this->sendCommand(state ? setSproutLightNightlight : setSproutLedOff);
                break;

            case SwitchType::AUTO_DRY_POWER_OFF:
                this->sendCommand(state ? setAutoDryPowerOffOn : setAutoDryPowerOffOff);
                break;

            case SwitchType::AUTO_DRY_WATER_EMPTY:
                this->sendCommand(state ? setAutoDryWaterEmptyOn : setAutoDryWaterEmptyOff);
                break;

            case SwitchType::MUTE:
                this->sendCommand(state ? setMuteOn : setMuteOff);
                break;

            case SwitchType::AQI_RING_DIM:
                this->sendCommand(state ? setAqiRingDim : setAqiRingBright);
                break;

            case SwitchType::QUIET_PERIOD:
                // Builder reads the switch, the trigger select and both window numbers
                this->sendCommand(setElevaQuietConfig);
                break;

            case SwitchType::ADAPTIVE_START:
            case SwitchType::DYNAMIC_MANUAL:
            case SwitchType::DYNAMIC_SLEEP:
                // Keys 01..04 are always written as one group
                this->sendCommand(setElevaAutoFlags);
                break;

            case SwitchType::AUTO_OFF:
                this->sendCommand(state ? setAutoOffOn : setAutoOffOff);
                break;

            default:
                break;
            }
        }

        void LevoitDevice::on_number_command(NumberType type, float value)
        {
            if (lv600s_)
            {
                if (type == NumberType::WARM_LEVEL && value >= 0 && value <= 3)
                    lv600s_->set_warm_level(static_cast<uint8_t>(std::lround(value)));
                else if (type == NumberType::HUMIDITY_TARGET && value >= 40 && value <= 80)
                    lv600s_->set_target_humidity(static_cast<uint8_t>(std::lround(value)));
                else if (type == NumberType::TIMER && value >= 0 && value <= 720)
                    lv600s_->set_timer_seconds(static_cast<uint32_t>(std::lround(value)) * 60);
                return;
            }
            // Classic 300S: the target travels inside the Auto and Sleep commands,
            // so sending it in Manual or while off would change the mode. No
            // capture shows the app doing that; nothing is sent and the number
            // goes back.
            if (type == NumberType::HUMIDITY_TARGET && this->model_ == ModelType::CLASSIC300S &&
                (this->state_.fan.power != 1 || (this->state_.fan.mode != 1 && this->state_.fan.mode != 2)))
            {
                ESP_LOGW(TAG, "Target humidity can only be set in Auto or Sleep, with the unit on");
                float last = 0.0f;
                if (this->state_.get_number(type, last))
                    host_->number_changed(type, last);
                return;
            }
            // NeoClassic 650S scene length: kept here, for the next scene
            if (type == NumberType::SCENE_MINUTES)
            {
                if (value >= 1.0f && value <= 720.0f)
                {
                    this->state_.set_number(type, value);
                    platform_->save_u32(PREF_SCENE_MINUTES, static_cast<uint32_t>(std::lround(value)));
                }
                float minutes = 15.0f;
                this->state_.get_number(type, minutes);
                host_->number_changed(type, minutes);
                return;
            }
            // NeoClassic 650S night light steps: saved here, and sent when they differ
            if (this->model_ == ModelType::NEOCLASSIC650S &&
                (type == NumberType::NIGHTLIGHT_LOW || type == NumberType::NIGHTLIGHT_HIGH))
            {
                const bool low = type == NumberType::NIGHTLIGHT_LOW;
                uint8_t &step = low ? light_low_ : light_high_;
                if (light_low_ != 0 && value >= 1.0f && value <= 100.0f)
                {
                    step = static_cast<uint8_t>(std::lround(value));
                    platform_->save_u32(low ? PREF_NIGHTLIGHT_LOW : PREF_NIGHTLIGHT_HIGH, step);
                }
                this->state_.set_number(type, step);
                host_->number_changed(type, step);
                this->sync_light_levels_();
                return;
            }
            // NeoClassic 650S: the stock ESP refuses a target in Manual (11016000),
            // while the unit is off, and without water or tank
            if (type == NumberType::HUMIDITY_TARGET && this->model_ == ModelType::NEOCLASSIC650S &&
                (this->state_.fan.power != 1 || (this->state_.fan.mode != 1 && this->state_.fan.mode != 2) ||
                 this->get_binary_sensor_state(BinarySensorType::TANK_REMOVED) ||
                 this->get_binary_sensor_state(BinarySensorType::WATER_TANK_EMPTY)))
            {
                ESP_LOGW(TAG, "Target humidity can only be set in Auto or Sleep, with the unit on and water in it");
                float last = 0.0f;
                if (this->state_.get_number(type, last))
                    host_->number_changed(type, last);
                return;
            }
            // Vital Pet Pro auto clean: ESP settings, saved, nothing to send
            if (this->model_ == ModelType::VITALPETPRO &&
                (type == NumberType::AUTO_CLEAN_TIME || type == NumberType::AUTO_CLEAN_AFTER))
            {
                if (type == NumberType::AUTO_CLEAN_TIME && value >= 0.0f && value < 1440.0f)
                {
                    autoclean_minute_ = static_cast<uint16_t>(std::lround(value) % 1440);
                    platform_->save_u32(PREF_AUTO_CLEAN_TIME, autoclean_minute_);
                }
                else if (type == NumberType::AUTO_CLEAN_AFTER && value >= 1.0f && value <= 100.0f)
                {
                    autoclean_after_ = static_cast<uint8_t>(std::lround(value));
                    platform_->save_u32(PREF_AUTO_CLEAN_AFTER, autoclean_after_);
                }
                this->petpro_auto_clean_publish_();
                return;
            }
            if (type == NumberType::HUMIDITY_TARGET && this->model_ == ModelType::NEOCLASSIC650S)
                this->end_scene_(true);
            // Requested value first: the builders below read it back.
            this->state_.set_number(type, value);
            this->note_command();
            // Optional: restrict by model
            // if (model_ != ModelType::VITAL200S && type == NumberType::EFFICIENCY_ROOM_SIZE) return;

            switch (type)
            {
            case NumberType::TIMER:
                if (this->model_ == ModelType::SUPERIOR6000S) {
                    // Superior 6000S: the number is in HOURS and the ESP runs the
                    // countdown - the MCU only stores the remaining value we push.
                    uint32_t secs = static_cast<uint32_t>(value * 3600);
                    this->sendCommand(setTimerMinutes);
                    if (secs > 0) {
                        this->start_esp_timer(secs);
                        uint16_t mins = secs / 60;
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL,
                                                  format_duration_minutes(mins));
                        this->publish_sensor(SensorType::TIMER_CURRENT, value);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                                  format_duration_minutes(mins));
                    } else {
                        this->stop_esp_timer();
                        this->publish_sensor(SensorType::TIMER_CURRENT, 0.0f);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                                  format_duration_minutes(0));
                    }
                } else if (this->model_ == ModelType::OASISMIST450S || this->model_ == ModelType::CLASSIC300S ||
                           this->model_ == ModelType::VITALPETPRO || this->model_ == ModelType::NEOCLASSIC650S) {
                    // OasisMist 450S, Classic 300S, Vital Pet Pro: the MCU keeps
                    // no timer. Like the stock ESP (devices/levoit-oasismist-450s/uart/session6.txt,
                    // devices/levoit-classic-300s/uart/session12.txt,
                    // devices/levoit-vital-pet-pro/uart/session11.txt), count down
                    // here and send a plain power off at the end. Minutes. The
                    // Classic 300S MCU only shows the timer icon (session9).
                    const uint32_t secs = static_cast<uint32_t>(value) * 60;
                    const uint16_t mins = static_cast<uint16_t>(secs / 60);
                    // NeoClassic 650S: the MCU gets the seconds once, and 0 when
                    // the timer ends or is replaced
                    if (this->model_ == ModelType::NEOCLASSIC650S)
                    {
                        if (secs == 0 || this->esp_timer_active_)
                            this->send_timer_update(0);
                        if (secs > 0)
                            this->send_timer_update(secs);
                    }
                    if (secs > 0)
                        this->start_esp_timer(secs);
                    else
                        this->stop_esp_timer();
                    if (this->model_ == ModelType::CLASSIC300S)
                        this->sendCommand(secs > 0 ? setTimerIndicatorOn : setTimerIndicatorOff);
                    this->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL, format_duration_minutes(mins));
                    this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(mins));
                    this->publish_sensor(SensorType::TIMER_CURRENT, mins);
                } else if (this->model_ == ModelType::CORE200S) {
                    // Core200S: MCU requires stop before accepting new timer value;
                    // after stop, poll requestTimerStatus until MCU confirms remaining=0
                    if (value == 0) {
                        this->sendCommand(setTimerStop);
                        this->set_timer_stop_pending(true);
                    } else if (this->is_timer_active()) {
                        this->sendCommand(setTimerStop);
                        platform_->set_timeout("core200s_timer_set", 500, [this]() {
                            this->sendCommand(setTimerMinutes);
                        });
                    } else {
                        this->sendCommand(setTimerMinutes);
                    }
                } else {
                    // Other models: direct stop or set
                    this->sendCommand(value == 0 ? setTimerStop : setTimerMinutes);
                    // The Vital 200S does not push a new timer. Ask for it every
                    // 10 s, first after 10 s, as the stock ESP does
                    // (timer_and_reset.txt 1746.1692-1756.2303).
                    if (value > 0 && this->model_ == ModelType::VITAL200S)
                    {
                        this->start_timer();
                        last_check_ = platform_->millis();
                    }
                }
                break;

            case NumberType::EFFICIENCY_ROOM_SIZE:
                this->sendCommand(setAutoModeEfficient); // takes value from number: Room Size
                if (this->has_auto())
                    this->sendCommand(setFanModeAuto);
                break;

            case NumberType::AUTO_PROFILE_ROOM_SIZE_INPUT:
            {
                // Saved on the ESP (by the number), and sent when Room Size /
                // Efficient is picked in the Auto Mode select. When Room Size is
                // already the active auto mode, send it now too: otherwise the
                // change would only reach the MCU the next time Room Size is
                // picked. The fan mode stays as it is.
                size_t auto_mode;
                if (this->model_ != ModelType::EVERESTAIR &&
                    this->try_get_select_index(SelectType::AUTO_MODE, auto_mode) && auto_mode == 2)
                {
                    this->publish_number(NumberType::EFFICIENCY_ROOM_SIZE, value);
                    this->sendCommand(setAutoModeEfficient); // takes value from number: Room Size
                }
                break;
            }

            case NumberType::QUIET_START:
            case NumberType::QUIET_END:
                this->sendCommand(setElevaQuietConfig);
                break;

            case NumberType::SLEEP_MODE_MIN:
            case NumberType::SLEEP_FAN_LEVEL:
            case NumberType::QUICK_CLEAN_MIN:
            case NumberType::QUICK_CLEAN_FAN_LEVEL:
            case NumberType::DAYTIME_FAN_LEVEL:
                // Bulk-prefs cluster fields — all route through the same 12-TLV
                // write at CMD 02 02 55 tags 0x04..0x0F. The builder reads the
                // new value via get_number(...)->state (optimistically published
                // by LevoitNumber::control before this handler fires) and the
                // rest from bulk_prefs_ cache. Sleep_type byte must be non-zero
                // (Custom1/Custom2) for writes to non-type fields to apply —
                // see docs/STOCK_FIRMWARE_FINDINGS.md "Gate behavior".
                this->sendCommand(setBulkPrefs);
                break;

            case NumberType::WHITE_NOISE_MIN:
                if (this->model_ == ModelType::VITAL200S)
                    this->sendCommand(setBulkPrefs);
                break;

            case NumberType::LED_BRIGHTNESS_MIN:
            case NumberType::LED_SPEED:
                this->sendCommand(setSproutLightBreathing);
                break;

            case NumberType::WHITE_NOISE_VOLUME:
                this->sendCommand(setSproutWhiteNoiseOn);
                break;

            case NumberType::AQI_SCALE:
                this->sendCommand(setSproutAqiScale);
                break;

            case NumberType::VENT_ANGLE:
                this->sendCommand(setVentAngle);
                break;

            case NumberType::HUMIDITY_TARGET:
                this->sendCommand(setHumidityTarget);
                // The stock ESP asks for the status after every target change
                if (this->model_ == ModelType::NEOCLASSIC650S)
                    this->request_status_soon_();
                if (this->model_ == ModelType::OASISMIST450S)
                {
                    // The MCU pushes no status after a target change; the stock
                    // ESP asks for it 25 ms after the ACK (uart/session1.txt).
                    platform_->set_timeout("oasismist_target_status", 100, [this]() {
                        this->sendCommand(requestHumidifierStatus);
                    });
                }
                break;

            case NumberType::WARM_LEVEL:
                if (this->model_ == ModelType::OASISMIST450S)
                    this->sendCommand(setWarmLevel);
                break;

            case NumberType::FILTER_LIFETIME_MONTHS:
                this->publish_filter_stats_now();
                break;

            default:
                // USED_CADR, TOTAL_RUNTIME:
                // ESP-side values, nothing to send to the MCU
                break;
            }
        }
        void LevoitDevice::on_select_command(SelectType type, uint32_t value)
        {
            if (lv600s_)
            {
                if (type == SelectType::FAN_OPERATING_MODE_SELECT)
                    lv600s_->fan_command(-1, -1, value);
                return;
            }
            // Vital Pet Pro auto clean: an ESP setting, saved, nothing to send
            if (type == SelectType::AUTO_CLEAN_MODE)
            {
                if (this->model_ == ModelType::VITALPETPRO && value <= 2)
                {
                    autoclean_mode_ = static_cast<uint8_t>(value);
                    platform_->save_u32(PREF_AUTO_CLEAN_MODE, autoclean_mode_);
                    ESP_LOGI(TAG, "Auto clean: %s", value == 0 ? "off" : (value == 1 ? "every day" : "by filter use"));
                }
                this->petpro_auto_clean_publish_();
                return;
            }
            // Requested value first: the builders below read it back.
            this->state_.set_select(type, value);
            this->note_command();
            // Optional: restrict by model
            // if (model_ != ModelType::VITAL200S && type == SwitchType::QUICK_CLEAN) return;

            switch (type)
            {
            case SelectType::SCENE:
                if (this->model_ != ModelType::NEOCLASSIC650S)
                    break;
                if (value != 0)
                    this->start_scene_(static_cast<uint8_t>(value));
                else if (scene_.type != 0)
                    this->end_scene_(true);
                else if (light_course_ != 0)
                {
                    // Left over from before a restart of this ESP
                    this->sendCommand(setSceneEnd);
                    this->request_status_soon_();
                }
                break;

            case SelectType::AUTO_PROFILE:
                this->sendCommand(value == 1 ? setAutoProfileAway : setAutoProfileHome);
                break;

            case SelectType::HUMIDITY_SUBTYPE:
                this->sendCommand(value == 1 ? setHumiditySubtypeFan : setHumiditySubtypeSmart);
                break;

            case SelectType::QUIET_TRIGGER:
                this->sendCommand(setElevaQuietConfig);
                break;

            case SelectType::DRY_LEVEL:
                if (this->model_ != ModelType::SUPERIOR6000S || value > 1)
                    break;
                this->set_dry_level_preference((uint8_t) value);
                // MCU 1.0.9: this command also starts drying (uart/dry_controls.txt).
                // While inactive, retain the choice for the next explicit Dry request.
                if (this->get_binary_sensor_state(BinarySensorType::DRY_ACTIVE))
                    this->sendCommand(value == 1 ? setDryLevelHigh : setDryLevelLow);
                break;

            case SelectType::FAN_OPERATING_MODE_SELECT:
                this->on_fan_command(-1, -1, value);
                break;

            case SelectType::AUTO_MODE:
            {
                bool sent_auto_profile = false;
                if (this->model_ == ModelType::NEOCLASSIC650S)
                {
                    // The stock ESP's setAutoModeType: the preference alone, the
                    // mode stays, and refused while the unit is off (11005000)
                    this->end_scene_(true);
                    if (this->state_.fan.power == 1)
                        this->sendCommand(setAutoPreference);
                    else
                        ESP_LOGW(TAG, "The Auto preference can only be set with the unit on");
                    // Refused, the select goes back with this status
                    this->request_status_soon_();
                    break;
                }
                if (this->model_ == ModelType::VITALPETPRO)
                {
                    // Options {"Quiet"(08), "Balanced"(09), "Performance"(0A)}:
                    // each is a fan mode of its own, sent by setFanModeAuto
                    // below (devices/levoit-vital-pet-pro/uart/session5.txt)
                    if (value <= 2)
                    {
                        this->set_petpro_auto_mode(static_cast<uint8_t>(0x08 + value));
                        sent_auto_profile = true;
                    }
                }
                else if (this->model_ == ModelType::EVERESTAIR)
                {
                    // EverestAir options are {"Default"(idx0→mode0), "Eco"(idx1→mode3)}
                    this->sendCommand(value == 1 ? setAutoModeEco : setAutoModeDefault);
                    sent_auto_profile = true;
                }
                else
                {
                    switch (value)
                    {
                    case 0:
                        this->sendCommand(setAutoModeDefault);
                        sent_auto_profile = true;
                        break;
                    case 1:
                        this->sendCommand(setAutoModeQuiet);
                        sent_auto_profile = true;
                        break;
                    case 2:
                        // Inject the remembered room size target so the command
                        // builder sends the right value, not the last MCU-echoed one.
                        {
                            float room_size;
                            if (this->try_get_number_state(NumberType::AUTO_PROFILE_ROOM_SIZE_INPUT, room_size))
                                this->publish_number(NumberType::EFFICIENCY_ROOM_SIZE, room_size);
                        }
                        this->sendCommand(setAutoModeEfficient);
                        sent_auto_profile = true;
                        break;
                    case 3:
                        this->sendCommand(setAutoModeEco);
                        sent_auto_profile = true;
                        break;
                    default:
                        break;
                    }
                }
                if (sent_auto_profile && this->has_auto())
                    this->sendCommand(setFanModeAuto);
                break;
            }

            case SelectType::SLEEP_MODE:
                switch (value)
                {
                case 0:
                    this->sendCommand(setSleepModeDefault);
                    break;
                case 1:
                    // this->sendCommand(setSleepModeCustom);
                    break;
                default:
                    break;
                }
                break;

            case SelectType::SLEEP_PREFERENCE:
            case SelectType::DAYTIME_FAN_MODE:
                // Bulk-prefs SET: SLEEP_PREFERENCE is the gate byte (TLV 0x18);
                // DAYTIME_FAN_MODE is the daytime preset's fan-mode enum
                // (TLV 0x22). The builder reads the new option index via
                // active_index() on the optimistically-published select. For
                // SLEEP_PREFERENCE, value 0 (Default) locks tags 0x05..0x0F;
                // values 1/2 (Custom1/Custom2) unlock writes to the rest of
                // the cluster (see docs/STOCK_FIRMWARE_FINDINGS.md "Gate
                // behavior"). DAYTIME_FAN_MODE is a non-gate field that
                // requires sleep_type ≠ 0 to apply.
                this->sendCommand(setBulkPrefs);
                break;

            // Vital 200S custom sleep mode, with the options of the app. The
            // builder reads the quick clean, sleep and daytime bytes from the
            // number and mode slots, which older configs use; keep them equal.
            case SelectType::QUICK_CLEAN_FAN_SPEED:
            case SelectType::SLEEP_FAN_SPEED:
            case SelectType::WHITE_NOISE_FAN_SPEED:
            case SelectType::DAYTIME_WORK_MODE:
                if (this->model_ != ModelType::VITAL200S)
                    break;
                if (type == SelectType::QUICK_CLEAN_FAN_SPEED)
                    this->publish_number(NumberType::QUICK_CLEAN_FAN_LEVEL, value);
                else if (type == SelectType::SLEEP_FAN_SPEED)
                    this->publish_number(NumberType::SLEEP_FAN_LEVEL, value);
                else if (type == SelectType::DAYTIME_WORK_MODE)
                {
                    // Auto (0) = mode 02, Pet (5) = mode 05, else mode 00 and the
                    // speed; the app leaves the speed alone for Auto and Pet
                    // (cmd_from_app_2.txt 578.7045, 584.1344)
                    this->publish_select(SelectType::DAYTIME_FAN_MODE, value == 0 ? 0x02 : (value == 5 ? 0x05 : 0x00));
                    if (value >= 1 && value <= 4)
                        this->publish_number(NumberType::DAYTIME_FAN_LEVEL, value);
                }
                this->sendCommand(setBulkPrefs);
                break;

            case SelectType::NIGHTLIGHT:
                switch (value)
                {
                case 0:
                    this->sendCommand(setNightlightOff);
                    break;
                case 1:
                    this->sendCommand(setNightlightMid);
                    break;
                case 2:
                    this->sendCommand(setNightlightFull);
                    break;
                default:
                    break;
                }
                break;

            case SelectType::LIGHT_MODE:
                // 0=Off, 1=Nightlight, 2=Breathing
                switch (value)
                {
                case 0:
                    this->sendCommand(setSproutLedOff);
                    break;
                case 1:
                    this->sendCommand(setSproutLightNightlight);
                    break;
                case 2:
                    this->sendCommand(setSproutLightBreathing);
                    break;
                default:
                    break;
                }
                break;

            case SelectType::WHITE_NOISE_SOUND:
                // Sound changed — re-send WN on with new sound index
                this->sendCommand(setSproutWhiteNoiseOn);
                break;

            default:
                break;
            }
        }
        void LevoitDevice::on_fan_command(int power, int speed_level, int mode)
        {
            if (lv600s_)
            {
                lv600s_->fan_command(power, speed_level, mode);
                return;
            }
            ESP_LOGD(TAG, "on_fan_command: power=%d speed_level=%d mode=%d", power, speed_level, mode);
            if (this->model_ == ModelType::NEOCLASSIC650S)
            {
                // A command ends a running scene; off needs nothing restored
                this->end_scene_(power != 0);
                // As the stock ESP: a mode or level switches the unit on first, and
                // a level is a Manual setting (it refuses one in Sleep or Auto)
                // It refuses both without tank (11606000), all but Auto without water
                // (11605000), and modes with a fault. Power always goes through.
                if ((speed_level != -1 || mode != -1) && this->mist_blocked_(speed_level == -1 && mode == 2))
                {
                    ESP_LOGW(TAG, "No mode or mist level without water and tank, or with a fault");
                    speed_level = -1;
                    mode = -1;
                    host_->fan_changed(this->state_.fan.power, this->state_.fan.speed, this->state_.fan.mode);
                    if (power == -1)
                        return;
                }
                if (this->state_.fan.power == 0 && power == -1 && (speed_level != -1 || mode != -1))
                    power = 1;
                if (speed_level != -1 && mode == -1 && this->state_.fan.mode != 0)
                    mode = 0;
            }
            // Superior power follows MCU feedback, including off requests that start drying.
            this->state_.set_fan(this->model_ == ModelType::SUPERIOR6000S ? -1 : power, speed_level, mode);
            this->note_command();
            if (speed_level != -1 && this->state_.fan.selected_speed != -1)
                this->state_.fan.selected_speed = speed_level;
            // Optional: restrict by model
            // if (model_ != ModelType::VITAL200S && type == SwitchType::QUICK_CLEAN) return;

            auto send_mode = [this](int m)
            {
                switch (m)
                {
                case 0:
                    this->sendCommand(setFanModeManual);
                    break;
                case 1:
                    this->fan_sleep_speed_ = true;
                    this->sendCommand(setFanModeSleep);
                    break;
                case 2:
                    this->sendCommand(setFanModeAuto);
                    break;
                case 4:
                    this->sendCommand(setFanModeTurbo);
                    break;
                case 3:
                    this->sendCommand(setFanModeHumidity);
                    break;
                case 5:
                    this->sendCommand(setFanModePet);
                    break;
                case 6:
                    // Superior 6000S Dry mode - level comes from the DRY_LEVEL select
                    this->sendCommand(this->dry_level_preference_ == 1 ? setDryLevelHigh : setDryLevelLow);
                    break;
                default:
                    break;
                }
            };

            // EverestAir: a speed call made in Auto/Sleep/Turbo sends a fan level
            // plus "Manual" (see LevoitFan::control). Sent level-then-Manual, the
            // Everest does not end up in Manual at the requested level (#92);
            // Manual-then-level is the sequence that works on the unit (preset
            // first, then speed). Superior MCU 1.0.9 also restores its remembered
            // speed on entering Manual, so the explicit level must follow it.
            // Other models keep level-then-mode.
            // Vital Pet Pro: the stock ESP sends Manual, then the speed
            // (devices/levoit-vital-pet-pro/uart/session25.txt 95.733).
            const bool mode_before_speed = this->model_ == ModelType::EVERESTAIR ||
                                           this->model_ == ModelType::SUPERIOR6000S ||
                                           this->model_ == ModelType::NEOCLASSIC650S ||
                                           this->model_ == ModelType::VITALPETPRO;

            if (power != -1)
            {
                this->sendCommand(power == 1 ? setDeviceON : setDeviceOFF);
            }
            if (mode != -1 && mode_before_speed)
            {
                send_mode(mode);
            }
            if (speed_level != -1)
            {
                this->fan_sleep_speed_ = false;
                switch (speed_level)
                {
                case 1:
                    this->sendCommand(setDeviceFanLvl1);
                    break;
                case 2:
                    this->sendCommand(setDeviceFanLvl2);
                    break;
                case 3:
                    this->sendCommand(setDeviceFanLvl3);
                    break;
                case 4:
                    this->sendCommand(setDeviceFanLvl4);
                    break;
                case 5:
                    this->sendCommand(setDeviceFanLvl5);
                    break;
                case 6:
                    this->sendCommand(setDeviceFanLvl6);
                    break;
                case 7:
                    this->sendCommand(setDeviceFanLvl7);
                    break;
                case 8:
                    this->sendCommand(setDeviceFanLvl8);
                    break;
                case 9:
                    this->sendCommand(setDeviceFanLvl9);
                    break;
                default:
                    break;
                }
            }
            if (mode != -1 && !mode_before_speed)
            {
                send_mode(mode);
            }
        }

        void LevoitDevice::set_device_model(std::string model)
        {
            this->model_name_ = model;
            if (model == "VITAL200S")
                model_ = ModelType::VITAL200S;
            else if (model == "VITAL100S")
                model_ = ModelType::VITAL100S;
            else if (model == "CORE200S")
                model_ = ModelType::CORE200S;
            else if (model == "CORE300S")
                model_ = ModelType::CORE300S;
            else if (model == "CORE400S")
                model_ = ModelType::CORE400S;
            else if (model == "CORE600S")
                model_ = ModelType::CORE600S;
            else if (model == "SPROUT")
                model_ = ModelType::SPROUT;
            else if (model == "EVERESTAIR")
                model_ = ModelType::EVERESTAIR;
            else if (model == "SUPERIOR6000S")
                model_ = ModelType::SUPERIOR6000S;
            else if (model == "ELEVA300X")
                model_ = ModelType::ELEVA300X;
            else if (model == "LV600S")
                model_ = ModelType::LV600S;
            else if (model == "OASISMIST450S")
                model_ = ModelType::OASISMIST450S;
            else if (model == "CLASSIC300S")
                model_ = ModelType::CLASSIC300S;
            else if (model == "NEOCLASSIC650S")
                model_ = ModelType::NEOCLASSIC650S;
            else if (model == "VITALPETPRO")
                model_ = ModelType::VITALPETPRO;

            if (model_ == ModelType::LV600S)
            {
                lv600s_ = std::make_unique<lv600s::Controls>([this] { return platform_->millis(); });
                lv600s_->protocol().transmit = [this](const lv600s::Bytes &frame) {
                    platform_->write(frame.data(), frame.size());
                };
            }
            else
                lv600s_.reset();

            ESP_LOGI(TAG, "Model set to: %s (ModelType=%d)", model.c_str(), (int)model_);
        }
        void LevoitDevice::begin()
        {
            ESP_LOGI(TAG, "Starting Levoit %s", model_name_.c_str());
            if (lv600s_)
            {
                lv600s_poll_at_ = platform_->millis();
                lv600s_->query_status();
                lv600s_->protocol().query_timer();
                return;
            }
            //https://docs.google.com/spreadsheets/d/17j6FZwvqHRFkGoH5996u5JdR7tk4_7fNuTxAK7kc4Fk/edit?gid=1612245341#gid=1612245341
            cadr = this->rated_cadr();
            
            // Restore the counters. Firmware before #162 saved the wear in
            // cubic metres; seed the seconds from that once, so no filter jumps
            // back to 100 %.
            uint32_t used_cadr = 0;
            if (platform_->load_u32(PREF_FILTER_SECONDS, filter_seconds_)) {
                ESP_LOGI(TAG, "Restored filter wear: %u s at full CADR (%u m³)",
                         (unsigned)filter_seconds_, (unsigned)this->get_used_cadr());
            } else if (platform_->load_u32(PREF_USED_CADR, used_cadr)) {
                filter_seconds_ = (uint32_t)(((uint64_t) used_cadr * 3600 + cadr / 2) / cadr);
                platform_->save_u32(PREF_FILTER_SECONDS, filter_seconds_);
                ESP_LOGI(TAG, "Migrated filter wear: %u m³ -> %u s at full CADR",
                         (unsigned)used_cadr, (unsigned)filter_seconds_);
            } else {
                filter_seconds_ = 0;
                ESP_LOGI(TAG, "Initialized filter wear to 0");
            }
            if (platform_->load_u32(PREF_TOTAL_RUNTIME, total_runtime_)) {
                ESP_LOGI(TAG, "Restored total_runtime: %u min", (unsigned)total_runtime_);
            } else {
                total_runtime_ = 0;
                ESP_LOGI(TAG, "Initialized total_runtime to 0");
            }
            // The use time (#272). Firmware before it kept none: seed it from
            // the wear, so the shown percentage does not move at the update.
            if (platform_->load_u32(PREF_FILTER_USE, filter_use_seconds_)) {
                ESP_LOGI(TAG, "Restored filter use time: %u s", (unsigned)filter_use_seconds_);
            } else {
                filter_use_seconds_ = filter_seconds_;
                platform_->save_u32(PREF_FILTER_USE, filter_use_seconds_);
                ESP_LOGI(TAG, "Seeded filter use time from the wear: %u s", (unsigned)filter_use_seconds_);
            }
            saved_filter_hours_ = filter_seconds_ / 3600;
            saved_use_hours_ = filter_use_seconds_ / 3600;
            saved_runtime_hours_ = total_runtime_ / 60;
                               
            // Core models: the filter LED starts off, as the stock firmware
            // sends it once after boot (devices/levoit-core200s/README.md), and
            // then shows FILTER_LOW (sync_filter_led_). The other protocols have
            // no filter LED command (on Vital the same code is tag 0x06
            // DisplayIlluminated, which toggled the display).
            if (this->is_core_model())
            {
                this->sendCommand(CommandType::setFilterLedOff);
                filter_led_on_ = false;
            }

            // EverestAir: push the computed filter % to the MCU panel on boot
            // (delay so the MCU has finished booting), then keep it in sync
            // whenever the value changes (see push_filter_pct_if_changed).
            if (this->model_ == ModelType::EVERESTAIR) {
                platform_->set_timeout("everest_filter_init", 3000, [this]() {
                    this->push_filter_pct_if_changed(this->calculate_filter_life_left_percent());
                });
            }

            // Vital Pet Pro: the MCU keeps no timer (the stock ESP counts down
            // and sends power off, devices/levoit-vital-pet-pro/uart/session11.txt),
            // so no timer is polled. The filter % goes to the panel as on the
            // EverestAir, as the stock ESP does at boot (session1 8.080).
            // The timer entities start idle (0) rather than unknown: a boot
            // ends any ESP countdown, so none is running unless set since.
            if (this->model_ == ModelType::VITALPETPRO) {
                this->stop_timer();
                this->petpro_auto_clean_restore_();
                platform_->set_timeout("petpro_filter_init", 3000, [this]() {
                    this->push_filter_pct_if_changed(this->calculate_filter_life_left_percent());
                    this->petpro_auto_clean_publish_();
                    if (!this->esp_timer_active_) {
                        this->publish_number(NumberType::TIMER, 0.0f);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL, format_duration_minutes(0));
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(0));
                    }
                });
            }

            // Eleva 300X: read the auto-mode config block once so the quiet /
            // adaptive-start entities have a state (the MCU only pushes it on
            // change). The platform calls on_time_synced() for the local time.
            if (this->model_ == ModelType::ELEVA300X) {
                platform_->set_timeout("eleva_auto_cfg", 3000, [this]() {
                    // The stock ESP reports the app's genuine-filter state at
                    // every boot (02 05 55 + 04 01 <0/1>). ESPHome cannot verify
                    // a filter, so it states "not genuine", like a stock boot
                    // with an unlinked filter. No visible effect on the unit.
                    this->sendCommand(CommandType::setElevaFilterNotGenuine);
                    this->sendCommand(CommandType::requestElevaAutoConfig);
                });
            }

            // Core 300S: an MCU on the 19-byte status (01 32 40) pushes it only on
            // a change and once a minute, so after a boot every entity can sit
            // unknown for up to a minute. Ask once if nothing has arrived. MCUs
            // on 01 30 40 / 01 B0 40 push several times a second, so they have
            // reported long before this fires and are never sent the request.
            // Up to three tries, 3 s apart, in case the MCU is still starting.
            if (this->model_ == ModelType::CORE300S) {
                static const char *const STATUS_REQUESTS[] = {
                    "core300s_status_req1", "core300s_status_req2", "core300s_status_req3"};
                for (uint32_t i = 0; i < 3; i++) {
                    platform_->set_timeout(STATUS_REQUESTS[i], 3000 * (i + 1), [this]() {
                        if (!this->fan_status_seen_)
                            this->sendCommand(CommandType::requestCore300sStatus);
                    });
                }
            }

            // OasisMist 450S: the MCU pushes status on a change and about once a
            // minute, and keeps no timer (the stock ESP does; uart/session1.txt,
            // timer). Ask for the status once, as the stock ESP does at boot
            // (session2.txt), and do not poll a timer.
            if (this->model_ == ModelType::OASISMIST450S) {
                this->stop_timer();
                platform_->set_timeout("oasismist_boot_status", 1000, [this]() {
                    this->sendCommand(CommandType::requestHumidifierStatus);
                });
            }

            // Classic 300S: the MCU pushes status on every change and keeps no
            // timer. At boot the stock ESP clears the timer icon and asks for the
            // status once (devices/levoit-classic-300s/uart/session1.txt).
            if (this->model_ == ModelType::CLASSIC300S) {
                this->stop_timer();
                platform_->set_timeout("classic300s_boot_status", 1000, [this]() {
                    this->sendCommand(CommandType::setTimerIndicatorOff);
                    this->sendCommand(CommandType::requestHumidifierStatus);
                });
            }

            // NeoClassic 650S: the MCU keeps no timer. The stock ESP asks for the
            // status once at start-up; the queue repeats it until it is answered.
            if (this->model_ == ModelType::NEOCLASSIC650S) {
                this->stop_timer();
                uint32_t low = 0, high = 0;
                if (platform_->load_u32(PREF_NIGHTLIGHT_LOW, low) && platform_->load_u32(PREF_NIGHTLIGHT_HIGH, high) &&
                    low >= 1 && low <= 100 && high >= 1 && high <= 100)
                {
                    light_low_ = static_cast<uint8_t>(low);
                    light_high_ = static_cast<uint8_t>(high);
                }
                uint32_t minutes = 15;
                if (!platform_->load_u32(PREF_SCENE_MINUTES, minutes) || minutes < 1 || minutes > 720)
                    minutes = 15;
                platform_->set_timeout("neoclassic650s_boot_status", 1000, [this, minutes]() {
                    this->publish_number(NumberType::SCENE_MINUTES, static_cast<float>(minutes));
                    this->publish_select(SelectType::SCENE, 0);
                    // A countdown ends with a restart of the ESP; take it off the panel
                    if (!this->esp_timer_active_)
                    {
                        this->send_timer_update(0);
                        this->publish_number(NumberType::TIMER, 0.0f);
                        this->publish_sensor(SensorType::TIMER_CURRENT, 0.0f);
                    }
                    this->sendCommand(CommandType::requestHumidifierStatus);
                });
                platform_->set_timeout("neoclassic650s_boot_retry", 15000, [this]() {
                    if (!this->fan_status_seen_)
                        this->sendCommand(CommandType::requestHumidifierStatus);
                });
            }

            // Track CADR on initial setup
            track_cadr_usage();
        }
        
        // Once a minute: the runtime counter and the filter sensors. The wear
        // itself accrues on every tick (accrue_filter_).
        void LevoitDevice::track_cadr_usage()
        {
            // The fan's power and speed come from the device state: what the
            // MCU last reported, or what was last asked of it.
            if (this->state_.fan.power == 1) {
                total_runtime_++;
                ESP_LOGD(TAG, "Filter wear: %u s at full CADR (%u m³), runtime %u min",
                         (unsigned)filter_seconds_, (unsigned)this->get_used_cadr(),
                         (unsigned)total_runtime_);
                this->publish_filter_stats_now();
                this->save_counters_();
            }
        }

        // The time since the last tick: as use time while the unit is on, and
        // as wear weighted by the CADR at the current speed over the model's
        // full CADR and by the PM2.5 weight, in whole seconds with a carry.
        // calculate_current_cadr_per_hour() is 0 while the fan is off or the
        // speed is out of range, so no wear accrues then.
        void LevoitDevice::accrue_filter_(uint32_t now)
        {
            if (!accrue_started_)
            {
                accrue_started_ = true;
                accrue_ms_ = now;
                return;
            }
            const uint32_t elapsed_ms = now - accrue_ms_;
            accrue_ms_ = now;
            bool changed = false;
            if (this->state_.fan.power == 1)
            {
                const uint64_t use_ms = (uint64_t) use_carry_ms_ + elapsed_ms;
                if (use_ms >= 1000)
                {
                    filter_use_seconds_ += (uint32_t)(use_ms / 1000);
                    changed = true;
                }
                use_carry_ms_ = (uint32_t)(use_ms % 1000);
            }
            const uint32_t cadr_per_hour = this->calculate_current_cadr_per_hour();
            if (cadr_per_hour != 0 && cadr != 0)
            {
                filter_carry_ += (uint64_t) elapsed_ms * cadr_per_hour * this->filter_pm_weight_x8();
                const uint64_t per_second = (uint64_t) cadr * 1000 * 8;
                const uint64_t whole = filter_carry_ / per_second;
                if (whole != 0)
                {
                    filter_carry_ -= whole * per_second;
                    filter_seconds_ += (uint32_t) whole;
                    changed = true;
                }
            }
            if (changed)
                this->save_counters_();
        }

        uint32_t LevoitDevice::filter_pm_weight_x8() const
        {
            float pm25;
            if (!this->has_air_quality() || !this->state_.get_sensor(SensorType::PM25, pm25))
                return 8;
            if (pm25 <= 10.0f)
                return 5;
            if (pm25 <= 50.0f)
                return 30;
            if (pm25 <= 100.0f)
                return 75;
            if (pm25 <= 150.0f)
                return 125;
            return 200;
        }

        // Saves once per completed hour of wear or of runtime, or at once when
        // forced: a reset, a set, shutdown().
        void LevoitDevice::save_counters_(bool force)
        {
            const uint32_t filter_hours = filter_seconds_ / 3600;
            const uint32_t use_hours = filter_use_seconds_ / 3600;
            const uint32_t runtime_hours = total_runtime_ / 60;
            if (!force && filter_hours == saved_filter_hours_ && use_hours == saved_use_hours_ &&
                runtime_hours == saved_runtime_hours_)
                return;
            saved_filter_hours_ = filter_hours;
            saved_use_hours_ = use_hours;
            saved_runtime_hours_ = runtime_hours;
            platform_->save_u32(PREF_FILTER_SECONDS, filter_seconds_);
            platform_->save_u32(PREF_FILTER_USE, filter_use_seconds_);
            platform_->save_u32(PREF_TOTAL_RUNTIME, total_runtime_);
        }

        uint32_t LevoitDevice::calculate_current_cadr_per_hour() const
        {
            // Fan mode as the MCU numbers it (fan_modes.h): 1 Sleep, 4 Turbo.
            const FanState &fan = this->state_.fan;
            if (fan.power != 1)
                return 0;
            int speed = fan.speed;

            // EverestAir: 3 manual levels at 1/4, 1/2, 3/4 of full CADR + Turbo = full.
            // Turbo reports FanLevel 4, which the fan entity clamps to its 3
            // speeds; the mode tells it apart.
            if (this->model_ == ModelType::EVERESTAIR)
            {
                if (fan.mode == 4)
                    return cadr;  // full CADR
                if (speed >= 1 && speed <= 3)
                    return (cadr * (uint32_t)speed) / 4u;  // 1/4, 1/2, 3/4
                return 0;
            }

            // Vital Pet Pro: the fan's speed is the Manual pick, kept through
            // Auto and Sleep, so the CADR follows the running level (TLV 04)
            // instead: 01..03; 06 in Sleep (session7) and 0F in Auto balanced
            // at AQI 2 (session8, meaning open) counted as the lowest level,
            // derated as Sleep is below.
            if (this->model_ == ModelType::VITALPETPRO)
            {
                const uint8_t level = this->petpro_running_level_;
                if (level >= 1 && level <= 3)
                    return (cadr * (uint32_t)level) / 3u;
                if (level == 0x06 || level == 0x0F)
                    return (uint32_t)(((uint32_t)cadr / 3u) * 0.63f);
                return 0;
            }

            // Vital 100S / 200S: the stock ESP's airflow for the running level
            // (TLV 04: 0 in Sleep and Auto idle, 1..4), from the decompile in
            // #272. Above 4 counts as 4; FF is no level.
            if (this->model_ == ModelType::VITAL100S || this->model_ == ModelType::VITAL200S)
            {
                static const uint16_t AIR_100S[5] = {50, 94, 148, 194, 246};
                static const uint16_t AIR_200S[5] = {98, 150, 212, 292, 421};
                const uint16_t *air = this->model_ == ModelType::VITAL100S ? AIR_100S : AIR_200S;
                if (speed < 0 || speed == 0xFF)
                    return 0;
                const int level = speed > 4 ? 4 : speed;
                return ((uint32_t)cadr * air[level] + air[4] / 2) / air[4];
            }

            // Max speed per model (speed_count). Core200S/300S have 3; using 4
            // here once undercounted their CADR by 25% at every level.
            uint32_t max_speed = this->speed_count();
            if (speed <= 0 || (uint32_t)speed > max_speed)
                return 0;
            uint32_t result = (cadr * (uint32_t)speed) / max_speed;

            // Sleep mode (or Auto mode idling at FanLevel 0) derates level 1 to 63%
            if (speed == 1 && (this->fan_sleep_speed_ || fan.mode == 1))
            {
                result = (uint32_t)(result * 0.63f);
            }

            return result;
        }

        float LevoitDevice::calculate_filter_life_left_percent() const
        {
            // The number entity restores the saved months into the state at
            // boot (note_number_state) and on every change (on_number_command).
            float filter_lifetime_months;
            if (!this->state_.get_number(NumberType::FILTER_LIFETIME_MONTHS, filter_lifetime_months))
                return 100.0f;

            // Seconds at full CADR the filter is good for: months of 30 days
            const float capacity_seconds = filter_lifetime_months * 30.0f * 24.0f * 3600.0f;
            if (capacity_seconds <= 0.0f)
                return 100.0f;

            float life_left_percent = 100.0f - ((float)filter_seconds_ / capacity_seconds * 100.0f);

            // Purifiers: the stock band (#272). By use time the filter lasts
            // at most the lifetime and at least 2/3 of it; the wear moves the
            // value inside that band.
            if (!this->is_humidifier())
            {
                const float use = (float)filter_use_seconds_;
                const float highest = 100.0f - use / capacity_seconds * 100.0f;
                const float lowest = 100.0f - use / (capacity_seconds * 2.0f / 3.0f) * 100.0f;
                if (life_left_percent > highest)
                    life_left_percent = highest;
                if (life_left_percent < lowest)
                    life_left_percent = lowest;
            }
            if (life_left_percent < 0.0f)
                life_left_percent = 0.0f;
            if (life_left_percent > 100.0f)
                life_left_percent = 100.0f;

            return life_left_percent;
        }

        /// @brief Once per main loop pass: LEDs, timers, CADR, filter life
        void LevoitDevice::tick(uint32_t now)
        {
            if (lv600s_)
            {
                lv600s_->tick(now);
                if (uint32_t(now - lv600s_poll_at_) >= 5000)
                {
                    lv600s_poll_at_ = now;
                    lv600s_->query_status();
                    lv600s_->protocol().query_timer();
                }
                const bool online = lv600s_->has_status();
                if (!online && get_binary_sensor_state(BinarySensorType::MCU_CONNECTION))
                {
                    publish_sensor(SensorType::HUMIDITY, NAN);
                    publish_sensor(SensorType::TEMPERATURE, NAN);
                    publish_sensor(SensorType::MIST_LEVEL, NAN);
                    publish_number(NumberType::WARM_LEVEL, NAN);
                    publish_number(NumberType::HUMIDITY_TARGET, NAN);
                    publish_text_sensor(TextSensorType::REPORTED_MODE, "Unknown");
                    publish_text_sensor(TextSensorType::ERROR_MESSAGE, "Unknown");
                }
                publish_binary_sensor(BinarySensorType::MCU_CONNECTION, online);
                if (uint32_t(now - last_check_sec_) >= 1000)
                {
                    last_check_sec_ = now;
                    const float remaining = lv600s_startup::timer_remaining(*lv600s_);
                    const float duration = lv600s_startup::timer_duration(*lv600s_, lv600s_startup::unset);
                    publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                        lv600s::Controls::format_timer_duration(remaining));
                    publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL,
                                        lv600s::Controls::format_timer_duration(duration));
                    if (std::isfinite(remaining))
                        publish_number(NumberType::TIMER, std::ceil(remaining / 60.0f));
                    else if (float previous; try_get_number_state(NumberType::TIMER, previous) && std::isfinite(previous))
                        publish_number(NumberType::TIMER, NAN);
                }
                return;
            }
            this->transmit_tick_(now);
            this->accrue_filter_(now);

            // Every minute: the runtime counter and the filter sensors
            if (now - last_check_min_ >= 60000)
            {
                last_check_min_ = now;
                track_cadr_usage();
            }
            
            if (now - last_check_sec_ >= 1000)
            {
                // every second
                last_check_sec_ = now;
                // Check network status (Wi-Fi or Ethernet) and update the Wi-Fi LED accordingly
                {
                    const NetworkState network = platform_->network_state();
                    WifiLedState desired = network == NetworkState::CONNECTED
                                               ? WifiLedState::SOLID
                                               : (network == NetworkState::CONNECTING ? WifiLedState::BLINKING : WifiLedState::OFF);

                    if (desired != wifi_led_state_)
                    {
                        WifiLedState prev = wifi_led_state_;
                        wifi_led_state_ = desired;
                        platform_->cancel_timeout("wifi_led_on");
                        platform_->cancel_timeout("wifi_led_on_retry");

                        if (desired == WifiLedState::SOLID)
                        {
                            ESP_LOGD(TAG, "WiFi connected - setting LED solid");
                            if (prev == WifiLedState::OFF)
                            {
                                this->sendCommand(CommandType::setWifiLedOn);
                            }
                            else
                            {
                                // Clear blinking first, then wait before setting solid so back-to-back
                                // UART frames aren't dropped while the MCU processes the first command.
                                this->sendCommand(CommandType::setWifiLedOff);
                                platform_->set_timeout("wifi_led_on", 500, [this]() {
                                    if (this->wifi_led_state_ != WifiLedState::SOLID)
                                        return;
                                    this->sendCommand(CommandType::setWifiLedOn);
                                    if (this->model_ == ModelType::CORE200S)
                                    {
                                        platform_->set_timeout("wifi_led_on_retry", 500, [this]() {
                                            if (this->wifi_led_state_ == WifiLedState::SOLID)
                                                this->sendCommand(CommandType::setWifiLedOn);
                                        });
                                    }
                                });
                            }
                        }
                        else if (desired == WifiLedState::BLINKING)
                        {
                            ESP_LOGD(TAG, "WiFi connecting - setting LED blinking");
                            this->sendCommand(CommandType::setWifiLedBlinking);
                        }
                        else
                        {
                            ESP_LOGD(TAG, "WiFi disabled - setting LED off");
                            this->sendCommand(CommandType::setWifiLedOff);
                        }
                    }
                }
            }

            // Every 5 seconds: compute and publish current CADR/hour
            if (now - last_cadr_check_ >= 5000)
            {
                last_cadr_check_ = now;
                uint32_t current_cadr_hour = this->calculate_current_cadr_per_hour();
                this->publish_sensor(SensorType::CURRENT_CADR, current_cadr_hour);
            }

            // Every 10 seconds: publish filter life left.
            if (now - last_filter_check_ >= 10000)
            {
                last_filter_check_ = now;
                this->publish_filter_stats_now();
            }

            if (this->model_ == ModelType::VITALPETPRO && now - last_autoclean_check_ >= 10000)
            {
                last_autoclean_check_ = now;
                this->petpro_auto_clean_tick_();
            }

            if (this->model_ == ModelType::SUPERIOR6000S)
            {
                // Superior 6000S: the MCU does not count down on its own - it only
                // accepts a 'remaining' value pushed to it - so the ESP owns the
                // timer and refreshes the MCU once a minute.
                if (this->esp_timer_active_)
                {
                    uint32_t elapsed_secs = (now - esp_timer_start_millis_) / 1000;
                    uint32_t remaining = (elapsed_secs >= esp_timer_duration_secs_)
                                             ? 0
                                             : (esp_timer_duration_secs_ - elapsed_secs);

                    if (remaining > 0)
                    {
                        if (now - esp_timer_last_update_ >= 60000)
                        {
                            esp_timer_last_update_ = now;
                            uint16_t remaining_min = remaining / 60;
                            float remaining_hours = remaining / 3600.0f;
                            ESP_LOGD(TAG, "ESP timer update: %" PRIu32 " sec remaining", remaining);
                            this->send_timer_update(remaining);
                            this->publish_sensor(SensorType::TIMER_CURRENT, remaining_hours);
                            this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                                      format_duration_minutes(remaining_min));
                        }
                    }
                    else if (esp_timer_zero_count_ < 5)
                    {
                        // Repeat the zero a few times at 1-second intervals: a single
                        // one is sometimes missed and the panel would keep showing a
                        // running timer.
                        if (esp_timer_zero_count_ == 0 || now - esp_timer_last_update_ >= 1000)
                        {
                            esp_timer_last_update_ = now;
                            ESP_LOGD(TAG, "ESP timer expired, sending zero command %u/5",
                                     esp_timer_zero_count_ + 1);
                            this->send_timer_update(0);
                            esp_timer_zero_count_++;
                        }
                    }
                    else if (now - esp_timer_last_update_ >= 1000)
                    {
                        ESP_LOGI(TAG, "ESP timer finished, turning off device");
                        this->stop_esp_timer();
                        this->publish_number(NumberType::TIMER, 0.0f);
                        this->publish_sensor(SensorType::TIMER_CURRENT, 0.0f);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                                  format_duration_minutes(0));
                        this->sendCommand(setDeviceOFF);
                    }
                }
            }
            else if (this->model_ == ModelType::OASISMIST450S || this->model_ == ModelType::CLASSIC300S ||
                     this->model_ == ModelType::VITALPETPRO || this->model_ == ModelType::NEOCLASSIC650S)
            {
                // OasisMist 450S, Classic 300S, Vital Pet Pro: the ESP-side timer
                // (on_number_command). It ends when the unit is switched off
                // before it runs out.
                if (this->esp_timer_active_)
                {
                    const uint32_t elapsed_secs = (now - esp_timer_start_millis_) / 1000;
                    const bool expired = elapsed_secs >= esp_timer_duration_secs_;
                    if (expired || this->state_.fan.power == 0)
                    {
                        ESP_LOGI(TAG, "%s", expired ? "ESP timer finished, turning off device" : "Device off, timer cleared");
                        this->stop_esp_timer();
                        this->publish_number(NumberType::TIMER, 0.0f);
                        this->publish_sensor(SensorType::TIMER_CURRENT, 0.0f);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(0));
                        if (expired)
                        {
                            this->end_scene_(false);
                            this->sendCommand(setDeviceOFF);
                        }
                        // Classic 300S: power off, then the icon off (session12)
                        if (this->model_ == ModelType::CLASSIC300S)
                            this->sendCommand(setTimerIndicatorOff);
                        if (this->model_ == ModelType::NEOCLASSIC650S)
                            this->send_timer_update(0);
                    }
                    else if (now - esp_timer_last_update_ >= 60000)
                    {
                        esp_timer_last_update_ = now;
                        const uint32_t remaining = esp_timer_duration_secs_ - elapsed_secs;
                        const uint16_t remaining_min = static_cast<uint16_t>((remaining + 59) / 60);
                        this->publish_sensor(SensorType::TIMER_CURRENT, remaining_min);
                        this->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT,
                                                  format_duration_minutes(remaining_min));
                    }
                }
            }
            else if (this->timer_active_ && now - last_check_ >= 10000)
            { // 10 seconds
                // timer active?
                last_check_ = now;
                ESP_LOGD(TAG, "Request status - timer");
                this->sendCommand(requestTimerStatus);
            }

            // Poll timer status every 1s after sending stop, until MCU confirms remaining=0
            if (this->timer_stop_pending_ && now - this->timer_stop_sent_at_ >= 1000)
            {
                this->timer_stop_sent_at_ = now;
                ESP_LOGD(TAG, "Polling timer status (stop pending)");
                this->sendCommand(requestTimerStatus);
            }
        }

        void LevoitDevice::receive(const uint8_t *data, size_t len, uint32_t now)
        {
            // Abandon an interrupted frame before consuming a new burst, so a
            // corrupt length cannot hold the next status reports hostage until
            // the whole buffer fills.
            if (buf_len_ && uint32_t(now - last_rx_byte_ms_) > 250)
                buf_len_ = 0;
            for (size_t i = 0; i < len; i++)
            {
                // Drain one buffer at a time so a burst of valid frames larger
                // than the buffer does not discard frames that were already
                // complete. A full buffer always parses or drops at least one
                // byte; the guard below is for the case it somehow does not.
                if (buf_len_ >= sizeof(buffer_))
                {
                    this->parse_rx_();
                    if (buf_len_ >= sizeof(buffer_))
                    {
                        ESP_LOGW(TAG, "RX buffer stuck full -> reset");
                        buf_len_ = 0;
                    }
                }
                last_rx_byte_ms_ = now;
                buffer_[buf_len_++] = data[i];
            }
            this->parse_rx_();
        }

        void LevoitDevice::parse_rx_()
        {
            // Parse as many frames as possible from the buffer
                while (true)
                {
                    if (buf_len_ < 1)
                        break;

                    // Find 0xA5
                    size_t start = 0;
                    while (start < buf_len_ && buffer_[start] != 0xA5)
                        start++;

                    if (start == buf_len_)
                    { // no start
                        buf_len_ = 0;
                        break;
                    }

                    // Drop junk before start
                    if (start > 0)
                    {
                        memmove(buffer_, buffer_ + start, buf_len_ - start);
                        buf_len_ -= start;
                    }

                    // Need at least 6 bytes (up to checksum byte)
                    if (buf_len_ < 6)
                        break;

                    const uint16_t size_after_checksum = uint16_t(buffer_[3]) | (uint16_t(buffer_[4]) << 8);
                    const size_t expected_len = 6 + size_after_checksum;

                    // sanity guard (avoid insane lengths)
                    if (size_after_checksum < 4 || expected_len > sizeof(buffer_))
                    {
                        ESP_LOGW(TAG, "Invalid RX frame length (%u) -> resync", (unsigned)expected_len);
                        memmove(buffer_, buffer_ + 1, buf_len_ - 1);
                        buf_len_ -= 1;
                        continue;
                    }

                    if (buf_len_ < expected_len)
                        break; // wait more bytes

                    // Validate checksum over the WHOLE frame length, excluding byte[5]
                    const uint8_t expected_chk = levoit_checksum(buffer_, expected_len);
                    const uint8_t got_chk = buffer_[5];

                    if (got_chk != expected_chk)
                    {
                        ESP_LOGW(TAG, "Bad checksum: got=0x%02X expected=0x%02X; resync", got_chk, expected_chk);
                        // resync: drop start byte and try again
                        memmove(buffer_, buffer_ + 1, buf_len_ - 1);
                        buf_len_ -= 1;
                        continue;
                    }

                    // Good frame: bytes 0..9 are the header, the payload follows
                    const uint8_t *frame = buffer_;
                    const size_t frame_len = expected_len;

                    // Debug log frame
                    char hexbuf[1024];
                    size_t pos = 0;
                    for (size_t i = 0; i < frame_len && pos < sizeof(hexbuf) - 6; i++)
                    {
                        pos += snprintf(hexbuf + pos, sizeof(hexbuf) - pos, "0x%02X ", frame[i]);
                    }

                    ESP_LOGV(TAG, "<<< RX packet (%u bytes): %s", (unsigned)frame_len, hexbuf);

                    // Example: log key header bytes if present
                    if (frame_len >= 10)
                    {
                        ESP_LOGD(TAG,
                                 "<<< HEADER: ptype=0x%02X 0x%02X | type=0x%02X ",
                                 frame[7], frame[8], frame[1]);
                    }
                    if (frame_len > 10)
                    {
                        const uint8_t *payload = frame + 10;
                        size_t payload_len = frame_len - 10;

                        char phex[512];
                        size_t pos = 0;

                        for (size_t i = 0; i < payload_len && pos < sizeof(phex) - 6; i++)
                        {
                            pos += snprintf(phex + pos, sizeof(phex) - pos, "0x%02X ", payload[i]);
                        }

                        ESP_LOGD(TAG, "<<< PAYLOAD Size: %u bytes", (unsigned)payload_len);
                        ESP_LOGV(TAG, "<<< PAYLOAD: %s", phex);
                    }
                    else
                    {
                        ESP_LOGD(TAG, "<<< PAYLOAD Size: 0 bytes");
                    }

                    // Process
                    process_message((uint8_t *)frame, (int)frame_len);

                    // Remove processed packet
                    memmove(buffer_, buffer_ + frame_len, buf_len_ - frame_len);
                    buf_len_ -= frame_len;
                }
        }

        /// @brief Processes all messages that are coming from the air purifier secondary chip on UART1
        /// @param msg
        /// @param len
        void LevoitDevice::process_message(std::uint8_t *msg, int len)
        {
            if (len < 10)
                return;
            if (msg[0] != 0xA5)
                return;

            if (lv600s_)
            {
                if (lv600s_->receive_frame(msg, len, last_rx_byte_ms_))
                    decode_lv600s_status(this, lv600s_->protocol().status);
                return;
            }

            // Byte 6 is the model's protocol version, byte 9 the result code.
            // A checksum alone does not make an error response valid status.
            if ((this->model_ == ModelType::CORE600S && msg[6] != 0x01) ||
                (this->model_ == ModelType::VITAL100S && msg[6] != 0x02) ||
                ((this->model_ == ModelType::CORE600S || this->model_ == ModelType::VITAL100S) && msg[9] != 0))
                return;
            // Classic 300S: A5 52 is the MCU refusing a command, the code in byte 9
            // (Taxom's protocol notes: 34 a display value other than 00 / 64)
            if (this->model_ == ModelType::CLASSIC300S && msg[1] == 0x52)
            {
                ESP_LOGW(TAG, "MCU refused command %02X %02X, code %02X", msg[7], msg[8], msg[9]);
                return;
            }
            if ((this->model_ == ModelType::OASISMIST450S || this->model_ == ModelType::CLASSIC300S) &&
                (msg[6] != 0x01 || msg[9] != 0))
                return;
            if (this->model_ == ModelType::NEOCLASSIC650S)
            {
                // The answer to the command in flight: send the next one
                if ((msg[1] & 0x10) && tx_waiting_ && tx_queue_.front()[2] == msg[2])
                {
                    tx_queue_.pop_front();
                    this->transmit_next_();
                }
                if (msg[1] == 0x52 || ((msg[1] & 0x10) && msg[9] != 0))
                {
                    ESP_LOGW(TAG, "MCU refused command %02X %02X, code %02X", msg[7], msg[8], msg[9]);
                    return;
                }
                if (msg[6] != 0x02)
                    return;
            }

            const uint8_t msg_type = msg[1];
            const uint8_t seq = msg[2];
            const uint16_t size_af = uint16_t(msg[3]) | (uint16_t(msg[4]) << 8);
            const uint8_t cmd_sz = msg[6];
            const uint8_t ptype0 = msg[7];
            const uint8_t ptype1 = msg[8];

            if (!this->mcu_seen_)
            {
                this->mcu_seen_ = true;
                bool is_wifi_led_ack = (msg_type == 0x12) &&
                                       ((ptype0 == 0x18 && ptype1 == 0x50) ||
                                        (ptype0 == 0x29 && ptype1 == 0xA1));
                if (!is_wifi_led_ack && this->wifi_led_state_ != WifiLedState::UNKNOWN)
                {
                    // Re-sync Wi-Fi LED once we hear from the MCU in case an earlier
                    // boot-time LED command was sent before the MCU finished starting up.
                    platform_->cancel_timeout("wifi_led_on");
                    platform_->cancel_timeout("wifi_led_on_retry");
                    this->wifi_led_state_ = WifiLedState::UNKNOWN;
                }
            }

            // Frame sanity
            ESP_LOGD(TAG,
                     "RX: type=0x%02X seq=%u size_after_chk=%u cmdSz=%u ptype=%02X%02X model=%d",
                     msg_type, seq, size_af, cmd_sz, ptype0, ptype1, (int)model_);

            // Payload starts after the 10-byte header
            const uint8_t *payload = nullptr;
            size_t payload_len = 0;

            if (len > 10)
            {
                payload = msg + 10;
                payload_len = len - 10;
            }

            ESP_LOGD(TAG, ">>> Calling dispatch_decoder with model=%d ptype=%02X%02X", (int)model_, ptype0, ptype1);
            dispatch_decoder(this, model_, msg_type, seq, cmd_sz, ptype0, ptype1, payload, payload_len);
        }

        /// @brief Sends the commands depending on its type. Delegates to model-specific command builders.
        /// @param commandType
        void LevoitDevice::sendCommand(CommandType commandType)
        {
            ESP_LOGD(TAG, "Command triggered: %s", command_type_to_string(commandType));
            std::vector<uint8_t> message;

            if (this->model_ == ModelType::SUPERIOR6000S)
            {
                message = build_superior_command(this, commandType);
            }
            else if (this->model_ == ModelType::OASISMIST450S)
            {
                message = build_oasismist_command(this, commandType);
            }
            else if (this->model_ == ModelType::CLASSIC300S)
            {
                message = build_classic300s_command(this, commandType);
            }
            else if (this->model_ == ModelType::NEOCLASSIC650S)
            {
                message = build_neoclassic650s_command(this, commandType);
            }
            else if (this->model_ == ModelType::CORE200S || this->model_ == ModelType::CORE300S || this->model_ == ModelType::CORE400S || this->model_ == ModelType::CORE600S)
            {
                message = build_core_command(this, commandType);
            }
            else if (this->model_ == ModelType::VITAL100S || this->model_ == ModelType::VITAL200S || this->model_ == ModelType::EVERESTAIR || this->model_ == ModelType::ELEVA300X ||
                     this->model_ == ModelType::VITALPETPRO)
            {
                message = build_vital_command(this, commandType);
            }
            else if (this->model_ == ModelType::SPROUT)
            {
                // Try Sprout-specific commands first, fall back to Vital for shared commands
                message = build_sprout_command(this, commandType);
                if (message.empty())
                    message = build_vital_command(this, commandType);
            }

            if (message.size() > 0)
            {
                ESP_LOGI(TAG, ">>> Sending command %s", command_type_to_string(commandType));
                char hex_buf[HEX_DUMP_SIZE];
                ESP_LOGD(TAG, ">>> TX: %s", hex_dump_(hex_buf, message.data(), message.size()));
                this->transmit_(message);
                // update the message counter
                if (messageUpCounter == 255)
                    messageUpCounter = 16;
                else
                    messageUpCounter++;
            }
        }
        /**
         * @brief Sends an acknowledgement message for the received ptype0/1, based on model type
         */

        // Superior 6000S: the panel's own filter-reset button expects a different
        // ack frame from the generic one.
        void LevoitDevice::ackFilterReset(uint8_t ptype0, uint8_t ptype1)
        {
            uint8_t pv = 0x02; // Vital/Superior protocol version
            std::vector<uint8_t> message = {0xA5, 0x52, 0xFF, 0x04, 0x00, 0x00, pv, ptype0, ptype1, 0x16};
            levoit_finalize_message(message, messageUpCounter);

            if (message.size() > 0)
            {
                ESP_LOGI(TAG, ">>> Sending filter reset ack for: 0x%02X 0x%02X", ptype0, ptype1);
                platform_->write(message.data(), message.size());
                if (messageUpCounter == 255)
                    messageUpCounter = 16;
                else
                    messageUpCounter++;
            }
        }

        // --- Superior 6000S ESP-managed timer ---
        void LevoitDevice::start_esp_timer(uint32_t duration_secs)
        {
            esp_timer_active_ = true;
            esp_timer_start_millis_ = platform_->millis();
            esp_timer_duration_secs_ = duration_secs;
            esp_timer_last_update_ = esp_timer_start_millis_;
            esp_timer_zero_count_ = 0;
            ESP_LOGI(TAG, "ESP timer started: %" PRIu32 " seconds", duration_secs);
        }

        void LevoitDevice::stop_esp_timer()
        {
            esp_timer_active_ = false;
            esp_timer_zero_count_ = 0;
            ESP_LOGI(TAG, "ESP timer stopped");
        }

        // feature_id 0x19, payload 01 04 <LE32 seconds remaining>
        void LevoitDevice::send_timer_update(uint32_t remaining_secs)
        {
            std::vector<uint8_t> msg_type = {0x02, 0x19, 0x50};
            std::vector<uint8_t> payload = {0x01, 0x04,
                                            (uint8_t)(remaining_secs & 0xFF),
                                            (uint8_t)((remaining_secs >> 8) & 0xFF),
                                            (uint8_t)((remaining_secs >> 16) & 0xFF),
                                            (uint8_t)((remaining_secs >> 24) & 0xFF)};

            auto message = build_levoit_message(msg_type, payload, messageUpCounter);
            if (message.size() > 0)
            {
                ESP_LOGD(TAG, ">>> TX timer update: %" PRIu32 " sec remaining", remaining_secs);
                this->transmit_(message);
                if (messageUpCounter == 255)
                    messageUpCounter = 16;
                else
                    messageUpCounter++;
            }
        }

        // Eleva 300X: the stock ESP answers every MCU sensor REPORT (CMD 02 23 55:
        // 01 PM1, 02 PM2.5, 03 PM10, 0B AQI, 0C level) with a SEND of the same
        // values, filling keys 04..0A (temperature/humidity/VOC/NOx slots this
        // model has no sensor for) with 0xFFFF. Mirrored here so the MCU keeps
        // getting the frame it expects.
        void LevoitDevice::mirror_eleva_sensor_report(const uint8_t *payload, size_t payload_len)
        {
            if (payload == nullptr || payload_len == 0)
                return;

            std::vector<uint8_t> head; // keys 0x01..0x03
            std::vector<uint8_t> tail; // keys 0x0B and up
            size_t i = 0;
            while (i + 2 <= payload_len)
            {
                const uint8_t key = payload[i];
                const uint8_t len = payload[i + 1];
                if (i + 2 + len > payload_len)
                    break;
                auto &dst = (key < 0x04) ? head : tail;
                if (key < 0x04 || key > 0x0A)
                    dst.insert(dst.end(), payload + i, payload + i + 2 + len);
                i += 2 + len;
            }

            std::vector<uint8_t> out = head;
            for (uint8_t key = 0x04; key <= 0x0A; key++)
            {
                out.insert(out.end(), {key, 0x02, 0xFF, 0xFF});
            }
            out.insert(out.end(), tail.begin(), tail.end());

            auto message = build_levoit_message({0x02, 0x23, 0x55}, out, messageUpCounter);
            // The mirrored frame is 62 bytes (10 header + 52 TLV)
            char hex_buf[HEX_DUMP_SIZE];
            ESP_LOGV(TAG, ">>> TX Eleva sensor mirror: %s", hex_dump_(hex_buf, message.data(), message.size()));
            platform_->write(message.data(), message.size());
            if (messageUpCounter == 255)
                messageUpCounter = 16;
            else
                messageUpCounter++;
        }

        // Eleva 300X: the auto-mode config block (CMD 02 21 55) arrives in the
        // MCU's ACK to our 0C query and as a REPORT after every change. A REPORT
        // can also carry a lone key 09 (meaning TBD), so only a frame with the
        // full block (keys 01 and 05) marks the cache as known.
        void LevoitDevice::apply_eleva_auto_config(const uint8_t *payload, size_t payload_len)
        {
            if (payload == nullptr || payload_len == 0)
                return;
            ElevaAutoConfig &c = this->eleva_auto_config_;
            bool saw_01 = false, saw_05 = false;
            size_t i = 0;
            while (i + 2 <= payload_len)
            {
                const uint8_t key = payload[i];
                const uint8_t len = payload[i + 1];
                if (len == 0 || i + 2 + len > payload_len)
                    break;
                uint32_t v = 0;
                for (uint8_t b = 0; b < len && b < 4; b++)
                    v |= (uint32_t)payload[i + 2 + b] << (8 * b);
                switch (key)
                {
                case 0x01: c.profile = v; saw_01 = true; break;
                case 0x02: c.adaptive_start = v; break;
                case 0x03: c.dynamic_manual = v; break;
                case 0x04: c.dynamic_sleep = v; break;
                case 0x05: c.quiet_enabled = v; saw_05 = true; break;
                case 0x06: c.quiet_trigger = v; break;
                case 0x07: c.quiet_start = v; break;
                case 0x08: c.quiet_end = v; break;
                case 0x09:
                    // Sent alone by the MCU when the quiet period starts (7) or
                    // ends (8), whether triggered by darkness or the time window.
                    if (v == 7 || v == 8)
                    {
                        this->publish_binary_sensor(BinarySensorType::QUIET_ACTIVE, v == 7);
                    }
                    else
                    {
                        // Empty when the logger level is above DEBUG, hence the braces.
                        ESP_LOGD(TAG, "Eleva auto config: event 09 = %u", (unsigned)v);
                    }
                    break;
                default:
                    ESP_LOGV(TAG, "Eleva auto config: key 0x%02X = %u", key, (unsigned)v);
                    break;
                }
                i += 2 + len;
            }
            if (!(saw_01 && saw_05))
                return;
            c.known = true;
            ESP_LOGD(TAG, "Eleva auto config: profile=%u adaptive=%u dyn_manual=%u dyn_sleep=%u quiet=%u trigger=%s window=%u-%u s",
                     c.profile, c.adaptive_start, c.dynamic_manual, c.dynamic_sleep, c.quiet_enabled,
                     c.quiet_trigger == 1 ? "timer" : "light", (unsigned)c.quiet_start, (unsigned)c.quiet_end);
            this->publish_switch(SwitchType::ADAPTIVE_START, c.adaptive_start == 1);
            this->publish_switch(SwitchType::DYNAMIC_MANUAL, c.dynamic_manual == 1);
            this->publish_switch(SwitchType::DYNAMIC_SLEEP, c.dynamic_sleep == 1);
            this->publish_switch(SwitchType::QUIET_PERIOD, c.quiet_enabled == 1);
            if (c.quiet_trigger <= 1)
                this->publish_select(SelectType::QUIET_TRIGGER, c.quiet_trigger);
            this->publish_number(NumberType::QUIET_START, c.quiet_start / 3600.0f);
            this->publish_number(NumberType::QUIET_END, c.quiet_end / 3600.0f);
        }

        // Eleva 300X: the MCU evaluates the quiet window itself and asks for
        // the time at boot (CMD 02 22 55, empty). The stock ESP answers once it
        // has network time with 02 22 55 + 01 04 <epoch LE32>, where the epoch
        // is LOCAL time (UTC + zone offset), not UTC.
        void LevoitDevice::send_eleva_local_time()
        {
            if (!platform_->has_clock())
            {
                ESP_LOGW(TAG, "MCU asked for the time, but no time_id is configured; the quiet timer cannot work");
                return;
            }
            uint32_t local;
            if (!platform_->local_time(local))
            {
                ESP_LOGD(TAG, "Eleva time request: clock not synced yet, will send on sync");
                return;
            }
            this->pending_local_time_ = local;
            ESP_LOGI(TAG, "Sending local time to MCU: %" PRIu32 " (local epoch)", local);
            this->sendCommand(CommandType::setElevaLocalTime);
        }

        void LevoitDevice::ackMessage(uint8_t ptype0, uint8_t ptype1, uint8_t sequence)
        {

            // Superior MCU 1.0.9 rejects pv=01; see uart/status_acks.txt.
            uint8_t pv = 0x01;
            if (this->model_ == ModelType::VITAL100S || this->model_ == ModelType::VITAL200S || this->model_ == ModelType::SPROUT || this->model_ == ModelType::EVERESTAIR || this->model_ == ModelType::ELEVA300X || this->model_ == ModelType::SUPERIOR6000S ||
                this->model_ == ModelType::VITALPETPRO || this->model_ == ModelType::NEOCLASSIC650S)
            {
                pv = 0x02;
                ESP_LOGI("TAG", ">>> Sending VITAL ack for: 0x%02X 0x%02X", ptype0, ptype1);
            }

            // Core600S state push (ptype 0x40/0x41) uses 0x52 with trailing 0x01, not a standard ACK.
            // The stock Core200S ESP answers every MCU push this way, with the MCU's sequence
            // (devices/levoit-core200s/uart/startup.txt 10.630 for 01 60 40,
            // filter_from_device.txt 12.761 for 01 E4 A5).
            if ((this->model_ == ModelType::CORE600S && ptype0 == 0x40 && ptype1 == 0x41) ||
                this->model_ == ModelType::CORE200S)
            {
                std::vector<uint8_t> message = {0xA5, 0x52, 0xFF, 0x04, 0x00, 0x00, 0x01, ptype0, ptype1, 0x01};
                levoit_finalize_message(message, sequence);
                if (message.size() > 0)
                {
                    ESP_LOGI(TAG, ">>> Sending 0x52 recv for: 0x%02X 0x%02X", ptype0, ptype1);
                    platform_->write(message.data(), message.size());
                }
                return;
            }

            // Vital Pet Pro: the stock ESP's ACK carries the MCU's sequence
            // (devices/levoit-vital-pet-pro/uart/session1.txt 6.776 / 6.788).
            // Eleva 300X: the same, 04 00 and the MCU's sequence in all 349
            // stock ACKs of devices/levoit-eleva-300x/uart/saleae/filter_reset.txt.
            // Vital 200S: the same, 04 00 and the MCU's sequence in all 37 stock
            // ACKs of devices/levoit-vital200s/uart/listener/boot.txt (90.2615 for
            // 02 00 55, 141.8056 for 02 42 51).
            const bool echo_sequence = this->model_ == ModelType::CORE600S ||
                                       this->model_ == ModelType::VITAL100S ||
                                       this->model_ == ModelType::VITAL200S ||
                                       this->model_ == ModelType::VITALPETPRO ||
                                       this->model_ == ModelType::ELEVA300X ||
                                       this->model_ == ModelType::NEOCLASSIC650S;
            const uint8_t length_high = echo_sequence ? 0x00 : 0xFF;
            std::vector<uint8_t> message = {0xA5, 0x12, 0xFF, 0x04, length_high, 0x00, pv, ptype0, ptype1, 0x00};

            levoit_finalize_message(message, echo_sequence ? sequence : messageUpCounter);

            if (message.size() > 0)
            {
                ESP_LOGI(TAG, ">>> Sending ack  for: 0x%02X 0x%02X", ptype0, ptype1);

                platform_->write(message.data(), message.size());
                if (!echo_sequence)
                    messageUpCounter = messageUpCounter == 255 ? 16 : messageUpCounter + 1;
            }
        }

} // namespace levoit

#include "vital_status.h"
#include "levoit_log.h"
#include "tlv.h" // <- TLV extraction
#include "types.h"
#include "decoder_helpers.h"
#include <vector>
#include <string>

namespace levoit
{

    static const char *const TAG_VITAL = "levoit.vital"; 


    static inline uint8_t b_(const LevoitTLV &t, size_t idx)
    {
      return (t.value_ptr && idx < t.value_len) ? t.value_ptr[idx] : 0;
    }
    void decode_vital_timer(LevoitDevice *self,
                            ModelType model,
                            const uint8_t *payload,
                            size_t payload_len)
    {
      if (!payload || payload_len == 0)
      {
        if (self != nullptr)
        {
          if (self->is_timer_active())
          {
            self->stop_timer();
            self->publish_number(NumberType::TIMER, 0);
            self->publish_sensor(SensorType::TIMER_CURRENT, 0);
            self->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(0));
          }
          self->set_timer_stop_pending(false);
        }
        return;
      }

      std::vector<LevoitTLV> tlvs;
      bool ok = extract_tlvs_from_payload(model, payload, payload_len, tlvs, 0);
      if (!ok)
      {
        ESP_LOGW(TAG_VITAL, "TLV extraction failed (payload_len=%u)", (unsigned)payload_len);
        return;
      }
      // Map Vital response to compoenent state
      for (const auto &t : tlvs)
      {
        switch (t.tag)
        {
        case 0x01:
        {
          uint16_t initial_min = (uint16_t)t.value_u32 / 60;
          ESP_LOGV(TAG_VITAL, "Initial=%u (0x%04X), min = %u", (unsigned)t.value_u32, (unsigned)t.value_u32, initial_min);
          if (self != nullptr){
            self->publish_number(NumberType::TIMER, initial_min);
            self->publish_text_sensor(TextSensorType::TIMER_DURATION_INITIAL, format_duration_minutes(initial_min));
          }
            

          break;
        }
        case 0x02:
        {
          uint16_t remaining_min = (uint16_t)t.value_u32 / 60;

          if (self != nullptr)
          {
            self->publish_sensor(SensorType::TIMER_CURRENT, remaining_min);
            self->publish_text_sensor(TextSensorType::TIMER_DURATION_CURRENT, format_duration_minutes(remaining_min));
            if (remaining_min > 0)
            {
              self->start_timer();
            }
            else
            {
              if (self->is_timer_active()){
                self->stop_timer();
                self->publish_number(NumberType::TIMER, 0); // set to 0 when timer ends
              }
              self->set_timer_stop_pending(false);  // MCU confirmed timer off
            }
          }

          ESP_LOGV(TAG_VITAL, "remaining=%u (0x%04X), min = %u", (unsigned)t.value_u32, (unsigned)t.value_u32, remaining_min);
          break;
        }
        default:
          break;
        }
      }
    }
    void decode_vital_status(LevoitDevice *self,
                             ModelType model,
                             const uint8_t *payload,
                             size_t payload_len)
    {
      (void)self;
      if (!payload || payload_len == 0)
        return;

      std::vector<LevoitTLV> tlvs;
      bool ok = extract_tlvs_from_payload(model, payload, payload_len, tlvs, 0);
      if (!ok)
      {
        ESP_LOGW(TAG_VITAL, "TLV extraction failed (payload_len=%u)", (unsigned)payload_len);
        return;
      }

      ESP_LOGV(TAG_VITAL, "decode_vital_status: tlvs=%u", (unsigned)tlvs.size());

      bool have_power = false;
      bool have_mode = false;
      bool have_speed = false;

      bool power = false;
      uint32_t mode = 0;
      uint32_t speed = 0; // choose FanLevel or FanSpeed, see notes below

      // Sprout LED ring state — collected across tag24/tag25/tag26, applied after loop
      bool sprout_nightlight_on = false;
      bool sprout_breathing_on = false;
      uint16_t sprout_nightlight_ct = 0;   // Kelvin
      uint8_t sprout_nightlight_bri = 0;   // 0–100 pct
      bool sprout_breathing_params_known = false;
      uint8_t sprout_breathing_speed = 0;
      uint8_t sprout_breathing_max = 0;    // 0–100 pct
      uint8_t sprout_breathing_min = 0;    // 0–100 pct
      uint16_t sprout_breathing_ct = 0;    // Kelvin

      // Map Vital response to compoenent state
      for (const auto &t : tlvs)
      {
        switch (t.tag)
        {
        case 0x00:
          ESP_LOGV(TAG_VITAL, "ID=%u (0x%02X)", (unsigned)t.value_u32, (unsigned)t.value_u32);
          // TODO
          break;

        case 0x01:
        {
          uint8_t patch = b_(t, 0);
          uint8_t minor = b_(t, 1);
          uint8_t major = b_(t, 2);
          ESP_LOGV(TAG_VITAL, "MCU_Version=%u.%u.%u (major.minor.patch)", major, minor, patch);
          if (self != nullptr)
            self->publish_text_sensor(TextSensorType::MCU_VERSION, std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch));

          break;
        }
        case 0x02:
          ESP_LOGV(TAG_VITAL, "Power=%u", (unsigned)t.value_u32);
          have_power = true;
          power = (t.value_u32 == 1);
          break;
        case 0x03:
          ESP_LOGV(TAG_VITAL, "FanMode=%u", (unsigned)t.value_u32);
          have_mode = true;
          mode = t.value_u32;
          // Vital Pet Pro: Auto is 08 quiet, 09 balanced, 0A performance
          // (devices/levoit-vital-pet-pro/uart/session5.txt); the fan shows
          // Auto, the Auto Mode select which one
          if (model == ModelType::VITALPETPRO && mode >= 0x08 && mode <= 0x0A)
          {
            if (self != nullptr)
            {
              self->set_petpro_auto_mode(static_cast<uint8_t>(mode));
              self->publish_select(SelectType::AUTO_MODE, mode - 0x08);
            }
            mode = 2;
          }
          else if (model == ModelType::VITALPETPRO && self != nullptr)
          {
            // Manual and Sleep carry no Auto level: show the one Auto will
            // use (last seen, else balanced) instead of leaving it unknown
            size_t shown;
            if (!self->try_get_select_index(SelectType::AUTO_MODE, shown))
              self->publish_select(SelectType::AUTO_MODE, self->petpro_auto_mode() - 0x08);
          }
          break;
        case 0x04:
          ESP_LOGV(TAG_VITAL, "FanLevel=%u", (unsigned)t.value_u32);
          // Vital Pet Pro: the level the fan runs at, also in Auto (01..03,
          // 0F) and Sleep (06), FF while off; the speed comes from 0x05
          if (model == ModelType::VITALPETPRO)
          {
            if (self != nullptr)
              self->set_petpro_running_level(static_cast<uint8_t>(t.value_u32));
            break;
          }
          // Eleva 300X reports 0 in sleep and 255 while powered off; treat those
          // as "no level" so the fan keeps its last manual speed, like the
          // other Vital-protocol models that omit the level in those states.
          if (model == ModelType::ELEVA300X && (t.value_u32 == 0 || t.value_u32 == 0xFF))
            break;
          // EverestAir reports 0xFF while powered off. Clamped, it read as speed 3,
          // so "set speed 100%" on an off unit was taken as "no change" and only
          // the power-on frame was sent.
          if (model == ModelType::EVERESTAIR && t.value_u32 == 0xFF)
            break;
          have_speed = true;
          speed = t.value_u32;
          break;
        case 0x05:
          ESP_LOGV(TAG_VITAL, "FanSpeed=%u", (unsigned)t.value_u32);
          // Vital Pet Pro: the Manual speed 1..3, kept through Auto, Sleep and off
          // (session3, session5)
          if (model == ModelType::VITALPETPRO && t.value_u32 >= 1 && t.value_u32 <= 3)
          {
            have_speed = true;
            speed = t.value_u32;
          }
          break;
        case 0x06:
        {
          ESP_LOGV(TAG_VITAL, "DisplayIlluminated=%u", (unsigned)t.value_u32);
          // Vital Pet Pro: whether the display is lit right now; it goes dark
          // in Sleep and lights on a key press, so the switch follows 0x07.
          // Vital 200S: the same; Sleep turns 0x06 off and leaves 0x07 on
          // (docs/MCU_2.0.0_baseline.md, "fan.set_preset_mode preset_mode=Sleep").
          if (self != nullptr && model != ModelType::VITALPETPRO && model != ModelType::VITAL200S)
            self->publish_switch(SwitchType::DISPLAY, t.value_u32 == 1);
          break;
        }
        case 0x07:
        {
          ESP_LOGV(TAG_VITAL, "DisplayState=%u", (unsigned)t.value_u32);
          // Vital Pet Pro: the display setting (session4, session12, session19).
          // Vital 200S: the display toggle sets 0x06 and 0x07 together
          // (docs/MCU_2.0.0_baseline.md, "switch.toggle on display").
          if (self != nullptr && (model == ModelType::VITALPETPRO || model == ModelType::VITAL200S))
            self->publish_switch(SwitchType::DISPLAY, t.value_u32 == 1);
          break;
        }
        case 0x08:
          ESP_LOGV(TAG_VITAL, "Unknown_08=%u", (unsigned)t.value_u32);
          break;
        case 0x09:
          ESP_LOGV(TAG_VITAL, "AirQualityLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr)
            self->publish_sensor(SensorType::AQI, (unsigned)t.value_u32);
          break;
        case 0x0A:
          ESP_LOGV(TAG_VITAL, "AirQualityDetail=%u", (unsigned)t.value_u32);
          // Vital 200S, Eleva 300X: an air quality percent, 100 in clean air,
          // falling as PM2.5 rises (Levoit Uart Communication.xlsx, "Vital 200s"
          // rows 76-143: PM2.5 1 -> 100, 29 -> 83, 55 -> 70, 122 -> 65; the stock
          // 200S names it aq_percent, #272; the Eleva curve is the same in the
          // devices/levoit-eleva-300x/uart/saleae captures, decoded in #272).
          // Not a sensor error at 0.
          if (model == ModelType::VITAL200S || model == ModelType::ELEVA300X)
          {
            if (self != nullptr && t.value_u32 <= 100)
              self->publish_sensor(SensorType::AIR_QUALITY_PERCENT, (unsigned)t.value_u32);
            break;
          }
          if( self != nullptr){
            if((unsigned)t.value_u32 == 0){
              self->publish_text_sensor(TextSensorType::ERROR_MESSAGE, "Sensor Error");
            }else{
              self->publish_text_sensor(TextSensorType::ERROR_MESSAGE, "Ok");
            }
          }
            
          break;
        case 0x0B:
          ESP_LOGV(TAG_VITAL, "PM2.5=%u", (unsigned)t.value_u32);
          // Vital 100S / 200S: 0xFFFF is no reading (#272: the stock ESP keeps
          // the last value while the sensor warms up), never 65535 ug/m3.
          if ((model == ModelType::VITAL100S || model == ModelType::VITAL200S) && t.value_u32 == 0xFFFF)
            break;
          if (self != nullptr)
            self->publish_sensor(SensorType::PM25, (unsigned)t.value_u32);
          break;
        case 0x0E:
        {
          ESP_LOGV(TAG_VITAL, "ChildLock=%u", (unsigned)t.value_u32);
          if (self != nullptr)
            self->publish_switch(SwitchType::CHILD_LOCK, t.value_u32 == 1);
          break;
        }
        case 0x0F:
          ESP_LOGV(TAG_VITAL, "AutoMode=%u", (unsigned)t.value_u32);
          // TODO!
          if (self != nullptr)
          {
            // map AutoMode to Select index, in this case both are identical
            uint8_t auto_mode = static_cast<uint8_t>(t.value_u32);
            uint8_t select_idx;
            if (model == ModelType::EVERESTAIR)
            {
              // EverestAir options {"Default"(0), "Eco"(1)}; device value 3 = Eco
              select_idx = (auto_mode == 3) ? 1 : 0;
            }
            else if (auto_mode < 3)
            {
              select_idx = auto_mode;
            }
            else
            {
              ESP_LOGW(TAG_VITAL, "AUTO_MODE_MAP: index out of range: %u", auto_mode);
              select_idx = 0; // fallback to "Default"
            }

            /*
            static constexpr uint8_t AUTO_MODE_MAP[] = {0, 1, 2};


            if (auto_mode < sizeof(AUTO_MODE_MAP)) {
              ESP_LOGV(TAG_VITAL, "AUTO_MODE_MAP: mapping %u to %u", (unsigned)auto_mode, (unsigned)AUTO_MODE_MAP[auto_mode]);
              select_idx = AUTO_MODE_MAP[auto_mode];
            } else {
              ESP_LOGW(TAG_VITAL, "AUTO_MODE_MAP: index out of range: %u", auto_mode);
              select_idx = AUTO_MODE_MAP[0];  // fallback to "Default"
            }
            */
            self->publish_select(SelectType::AUTO_MODE, select_idx);
          }

          break;
        case 0x10:
        {
          // raw = sq_ft × 1.3, convert back to m²: m² = raw / (10.764 × 1.3)
          float efficency_area_m2 = static_cast<float>(t.value_u32) / (10.764f * 1.3f);
          ESP_LOGV(TAG_VITAL, "EfficientValue=%u (0x%04X) -> %.1f m²", (unsigned)t.value_u32, (unsigned)t.value_u32, efficency_area_m2);
          if (self != nullptr)
            self->publish_number(NumberType::EFFICIENCY_ROOM_SIZE, efficency_area_m2);
          break;
        }
        case 0x11:
          ESP_LOGV(TAG_VITAL, "EfficientCounter=%u (0x%04X)", (unsigned)t.value_u32, (unsigned)t.value_u32);
          if (self != nullptr){
            self->publish_text_sensor(TextSensorType::AUTO_MODE_ROOM_SIZE_HIGH_FAN, format_duration_seconds((unsigned)t.value_u32) );
            self->publish_sensor(SensorType::EFFICIENCY_COUNTER, (unsigned)t.value_u32);
          }
           
          break;
        case 0x12:
          ESP_LOGV(TAG_VITAL, "AutoModeProfile=%u", (unsigned)t.value_u32);
          // TODO!
          break;
        case 0x13:
        {
          ESP_LOGV(TAG_VITAL, "LightDetect=%u", (unsigned)t.value_u32);
          if (self != nullptr)
            self->publish_switch(SwitchType::LIGHT_DETECT, t.value_u32 == 1);
          break;
        }
        case 0x14:
          // EverestAir: vent louver angle (45–90°), echoes CMD=02 12 55.
          // Reads 0 when the unit is off; only meaningful while running.
          ESP_LOGV(TAG_VITAL, "VentAngle=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::EVERESTAIR && t.value_u32 != 0)
            self->publish_number(NumberType::VENT_ANGLE, (float)t.value_u32);
          break;
        case 0x15:
          // EverestAir: back/cover door sensor. 0x01 = open, 0x00 = closed.
          // Opening the back powers the unit off (tag 0x02 Power -> 0).
          ESP_LOGV(TAG_VITAL, "CoverOpen=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::EVERESTAIR)
            self->publish_binary_sensor(BinarySensorType::COVER_OPEN, t.value_u32 == 1);
          break;
        case 0x16:
          ESP_LOGV(TAG_VITAL, "WifiLight=%u", (unsigned)t.value_u32);
          // Vital Pet Pro: 0x80 while a paused self clean can still be resumed;
          // it clears once the time the run had left has passed (session2,
          // session16, session24)
          if (self != nullptr && model == ModelType::VITALPETPRO)
            self->publish_binary_sensor(BinarySensorType::SELF_CLEAN_PAUSED, (t.value_u32 & 0x80) != 0);
          break;
        case 0x17:
          ESP_LOGV(TAG_VITAL, "Dark Detected=%u", (unsigned)t.value_u32);
          if (self != nullptr)
            self->publish_binary_sensor(BinarySensorType::DARK_DETECTED, t.value_u32 == 1);
          break;
        case 0x18:
          ESP_LOGV(TAG_VITAL, "SleepModeType=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_select(SelectType::SLEEP_PREFERENCE, t.value_u32);
            self->update_bulk_pref(0x18, t.value_u32);
          }
          break;
        case 0x19:
          ESP_LOGV(TAG_VITAL, "QuickCleanEnabled=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_switch(SwitchType::QUICK_CLEAN, t.value_u32 == 1);
            self->update_bulk_pref(0x19, t.value_u32);
          }
          break;
        case 0x1A:
          ESP_LOGV(TAG_VITAL, "QuickCleanMinutes=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_number(NumberType::QUICK_CLEAN_MIN, t.value_u32);
            self->update_bulk_pref(0x1A, t.value_u32);
          }
          break;
        case 0x1B:
          ESP_LOGV(TAG_VITAL, "QuickCleanFanLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_number(NumberType::QUICK_CLEAN_FAN_LEVEL, t.value_u32);
            if (model == ModelType::VITAL200S)
              self->publish_select(SelectType::QUICK_CLEAN_FAN_SPEED, t.value_u32);
            self->update_bulk_pref(0x1B, t.value_u32);
          }
          break;
        case 0x1C:
          ESP_LOGV(TAG_VITAL, "WhiteNoiseEnabled=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            if (model == ModelType::VITAL200S)
              self->publish_switch(SwitchType::WHITE_NOISE, t.value_u32 == 1);
            self->update_bulk_pref(0x1C, t.value_u32);
          }
          break;
        case 0x1D:
          ESP_LOGV(TAG_VITAL, "WhiteNoiseMinutes=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            if (model == ModelType::VITAL200S)
              self->publish_number(NumberType::WHITE_NOISE_MIN, t.value_u32);
            self->update_bulk_pref(0x1D, t.value_u32);
          }
          break;
        case 0x1E:
          ESP_LOGV(TAG_VITAL, "WhiteNoiseFanLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            if (model == ModelType::VITAL200S)
              self->publish_select(SelectType::WHITE_NOISE_FAN_SPEED, t.value_u32);
            self->update_bulk_pref(0x1E, t.value_u32);
          }
          break;
        case 0x1F:
          ESP_LOGV(TAG_VITAL, "SleepFanLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_number(NumberType::SLEEP_FAN_LEVEL, t.value_u32);
            if (model == ModelType::VITAL200S)
              self->publish_select(SelectType::SLEEP_FAN_SPEED, t.value_u32);
            self->update_bulk_pref(0x1F, t.value_u32);
          }
          break;
        case 0x20:
          ESP_LOGV(TAG_VITAL, "SleepModeMinutes=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_number(NumberType::SLEEP_MODE_MIN, t.value_u32);
            self->update_bulk_pref(0x20, t.value_u32);
          }
          break;
        case 0x21:
          ESP_LOGV(TAG_VITAL, "DaytimeEnabled=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_switch(SwitchType::DAYTIME_ENABLED, t.value_u32 == 1);
            self->update_bulk_pref(0x21, t.value_u32);
          }
          break;
        case 0x22:
          ESP_LOGV(TAG_VITAL, "DaytimeFanMode=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_select(SelectType::DAYTIME_FAN_MODE, t.value_u32);
            self->update_bulk_pref(0x22, t.value_u32);
          }
          break;
        case 0x23:
          ESP_LOGV(TAG_VITAL, "DaytimeFanLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr) {
            self->publish_number(NumberType::DAYTIME_FAN_LEVEL, t.value_u32);
            self->update_bulk_pref(0x23, t.value_u32);
            // The app shows 0x22 (mode, just before this tag) and 0x23 (speed)
            // as one setting: Auto, 1-4 or Pet
            if (model == ModelType::VITAL200S) {
              const auto &prefs = self->get_bulk_prefs();
              if (prefs.dt_mode == 0x02)
                self->publish_select(SelectType::DAYTIME_WORK_MODE, 0);
              else if (prefs.dt_mode == 0x05)
                self->publish_select(SelectType::DAYTIME_WORK_MODE, 5);
              else if (prefs.dt_mode == 0x00 && prefs.dt_level >= 1 && prefs.dt_level <= 4)
                self->publish_select(SelectType::DAYTIME_WORK_MODE, prefs.dt_level);
            }
          }
          break;

        // PM1.0 / PM10 channels — present on Sprout and EverestAir (3-channel
        // PM monitor). Same flat-TLV format as PM2.5 (tag 0x0B).
        case 0x0C:
          ESP_LOGV(TAG_VITAL, "PM1.0=%u", (unsigned)t.value_u32);
          if (self != nullptr && (model == ModelType::SPROUT || model == ModelType::EVERESTAIR || model == ModelType::ELEVA300X))
            self->publish_sensor(SensorType::PM1_0, (unsigned)t.value_u32);
          break;
        case 0x0D:
          ESP_LOGV(TAG_VITAL, "PM10=%u", (unsigned)t.value_u32);
          if (self != nullptr && (model == ModelType::SPROUT || model == ModelType::EVERESTAIR || model == ModelType::ELEVA300X))
            self->publish_sensor(SensorType::PM10, (unsigned)t.value_u32);
          break;
        case 0x24:
          // Sprout: 4-byte nightlight state: {on, brightness_pct, ct_lo, ct_hi}
          //   byte0: 0x01=nightlight active, 0x00=off
          //   byte1: brightness 0–100 (uint8 percentage)
          //   bytes 2-3: color temperature Kelvin LE16 (e.g. 0x07D0=2000K, 0x0DAC=3500K)
          // Confirmed from captures: changes with CMD=02 0B 55 nightlight commands
          if (t.value_len == 4 && t.value_ptr != nullptr && model == ModelType::SPROUT)
          {
            sprout_nightlight_on  = (t.value_ptr[0] != 0);
            sprout_nightlight_bri = t.value_ptr[1];  // 0–100 pct
            sprout_nightlight_ct  = (uint16_t)t.value_ptr[2] | ((uint16_t)t.value_ptr[3] << 8);  // Kelvin
            ESP_LOGV(TAG_VITAL, "Sprout Nightlight: on=%u bri_pct=%u ct_k=%u",
                     sprout_nightlight_on, sprout_nightlight_bri, sprout_nightlight_ct);
          }
          break;
        case 0x25:
          // Sprout: 6-byte breathing state: {mode, speed_sec, ct_lo, ct_hi, min_pct, max_pct}
          //   mode=0x01 → breathing active; mode=0x00 → breathing inactive (off or nightlight)
          //   speed_sec: breathing cycle time in seconds (1–10)
          //   ct_lo/ct_hi: color temperature Kelvin LE16
          //   min_pct: minimum brightness 0–100
          //   max_pct: maximum brightness 0–100
          // LIGHT_MODE requires combining tag24+tag25+tag26 — applied after loop
          if (t.value_len == 6 && t.value_ptr != nullptr && model == ModelType::SPROUT)
          {
            sprout_breathing_on    = (t.value_ptr[0] == 0x01);
            sprout_breathing_speed = t.value_ptr[1];
            sprout_breathing_ct    = (uint16_t)t.value_ptr[2] | ((uint16_t)t.value_ptr[3] << 8);  // Kelvin
            sprout_breathing_min   = t.value_ptr[4];  // 0–100 pct
            sprout_breathing_max   = t.value_ptr[5];  // 0–100 pct
            sprout_breathing_params_known = true;
            ESP_LOGV(TAG_VITAL, "Sprout Breathing: on=%u speed=%u ct_k=%u min_pct=%u max_pct=%u",
                     sprout_breathing_on, sprout_breathing_speed,
                     sprout_breathing_ct, sprout_breathing_min, sprout_breathing_max);
          }
          break;
        case 0x26:
          // Sprout: breathing-active indicator (mirrors tag25 mode byte)
          // 0x01 = breathing currently running; 0x00 = nightlight or off
          ESP_LOGV(TAG_VITAL, "Sprout BreathingActive=%u", (unsigned)t.value_u32);
          // (state is derived from tag25 above; this tag is informational only)
          break;
        case 0x27:
          ESP_LOGV(TAG_VITAL, "FanRPM=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::SPROUT)
            self->publish_sensor(SensorType::FAN_RPM, (unsigned)t.value_u32);
          break;

        // Eleva 300X only. 0x2A/0x2B/0x2E–0x31 are sensor slots this model
        // lacks (always 0xFFFF) and fall through to default.
        case 0x2C:
          ESP_LOGV(TAG_VITAL, "AQI index=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::ELEVA300X && t.value_u32 != 0xFFFF)
            self->publish_sensor(SensorType::AQI_INDEX, (unsigned)t.value_u32);
          break;
        case 0x2D:
          ESP_LOGV(TAG_VITAL, "Mute=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::ELEVA300X)
            self->publish_switch(SwitchType::MUTE, t.value_u32 == 1);
          break;
        case 0x34:
          // Eleva 300X: raw ambient light reading (falls with the sensor covered;
          // the MCU derives dark-detected 0x17 from it)
          // Vital Pet Pro: TVOC, 1..500 as the app shows it (session10)
          ESP_LOGV(TAG_VITAL, "AmbientLight/TVOC=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::ELEVA300X)
            self->publish_sensor(SensorType::AMBIENT_LIGHT, (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO)
            self->publish_sensor(SensorType::TVOC, (unsigned)t.value_u32);
          break;

        // Vital Pet Pro only (devices/levoit-vital-pet-pro/uart). On the Eleva
        // 300X 0x2E..0x31 are empty sensor slots (0xFFFF), left to default.
        case 0x28:
          ESP_LOGV(TAG_VITAL, "Mute=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO)
            self->publish_switch(SwitchType::MUTE, t.value_u32 == 1);
          break;
        case 0x2E:
          ESP_LOGV(TAG_VITAL, "SelfCleanRunning=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO)
          {
            self->publish_switch(SwitchType::SELF_CLEAN, t.value_u32 == 1);
            self->petpro_self_clean_running(t.value_u32 == 1);  // auto clean counts from each start
          }
          break;
        case 0x2F:
          // Seconds left, down by 5 every status (about 5 s apart); 0 when idle
          ESP_LOGV(TAG_VITAL, "SelfCleanLeft=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO)
            self->publish_sensor(SensorType::SELF_CLEAN_REMAINING, (unsigned)t.value_u32);
          break;
        case 0x31:
          ESP_LOGV(TAG_VITAL, "TvocLevel=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO)
            self->publish_sensor(SensorType::TVOC_LEVEL, (unsigned)t.value_u32);
          break;
        case 0x35:
          ESP_LOGV(TAG_VITAL, "DisplayMode=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO && (t.value_u32 == 1 || t.value_u32 == 2))
            self->petpro_display().mode = static_cast<uint8_t>(t.value_u32);
          break;
        case 0x36:
          ESP_LOGV(TAG_VITAL, "DisplayOnFrom=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO && t.value_u32 < 86400)
            self->petpro_display().start = t.value_u32;
          break;
        case 0x37:
          ESP_LOGV(TAG_VITAL, "DisplayOnUntil=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::VITALPETPRO && t.value_u32 < 86400)
            self->petpro_display().end = t.value_u32;
          break;
        case 0x32:
          ESP_LOGV(TAG_VITAL, "AqiRingDim=%u", (unsigned)t.value_u32);
          if (self != nullptr && model == ModelType::ELEVA300X)
            self->publish_switch(SwitchType::AQI_RING_DIM, t.value_u32 == 1);
          break;

        default:
          ESP_LOGV(TAG_VITAL, "UnknownTag=0x%02X len=%u val=%u (0x%08X)",
                   t.tag, t.value_len, (unsigned)t.value_u32, (unsigned)t.value_u32);
          break;
        }
      }
      // Sprout: apply LED ring state from combined tag24/tag25/tag26 readings
      if (self != nullptr && model == ModelType::SPROUT)
      {
        bool led_on = sprout_nightlight_on || sprout_breathing_on;
        self->publish_switch(SwitchType::LED_RING, led_on);

        float brightness = 0.0f;
        if (sprout_breathing_on && sprout_breathing_params_known)
        {
          brightness = sprout_breathing_max / 100.0f;
          self->publish_number(NumberType::LED_BRIGHTNESS_MIN, sprout_breathing_min);
          self->publish_number(NumberType::LED_SPEED, sprout_breathing_speed);
        }
        else if (sprout_nightlight_on)
        {
          brightness = sprout_nightlight_bri / 100.0f;
        }

        // Update light entity (also keeps LIGHT_MODE select in sync if still registered)
        self->publish_sprout_light(led_on, brightness, 0.0f, sprout_breathing_on);
        self->publish_select(SelectType::LIGHT_MODE,
                             sprout_breathing_on ? 2 : (sprout_nightlight_on ? 1 : 0));
      }

      // Apply to ESPHome fan once, with consistent values
              // Use sentinels: power_known, speed_known, mode_known
        // - power: pass 0/1 only if have_power, otherwise pass -1
        // - speed: pass >0 only if have_speed, otherwise -1
        // - mode : pass >=0 only if have_mode, otherwise -1

        int pwr = have_power ? (power ? 1 : 0) : -1;
        int spd = have_speed ? (int)speed : -1;
        int mod = have_mode ? (int)mode : -1;
        ESP_LOGV(TAG_VITAL, "Applying to fan: power=%d speed=%d mode=%d", pwr, spd, mod);
      if (self != nullptr)
        self->apply_fan_status(pwr, spd, mod);
    }

} // namespace levoit

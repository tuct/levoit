#include "decoder.h"
#include "vital_status.h"
#include "core_status.h"
#include "sprout_status.h"
#include "superior_status.h"
#include "oasismist_status.h"
#include "classic300s_status.h"
#include "neoclassic650s_status.h"
#include "levoit_log.h"
#include "types.h"

namespace levoit
{

    static const char *const TAG_DEC = "levoit.decoder";
    // FNV-1a, 32 bits. The 8-bit XOR/rotate fingerprint it replaces matched
    // about 1 in 256 changed payloads (Core 300S: AQI 1 -> 2 together with
    // PM2.5 5 -> 3 left the hash unchanged), and the change was skipped.
    static uint32_t compute_payload_hash_(const uint8_t *payload, size_t len)
    {
      uint32_t h = 2166136261u;
      for (size_t i = 0; i < len; i++)
      {
        h ^= payload[i];
        h *= 16777619u;
      }
      return h;
    }

    // The cache lives in the device (one per device, not one per process),
    // so two devices in one firmware, or two in one test, do not share it.
    static bool payload_changed_(LevoitDevice *self,
                                 uint8_t ptype0,
                                 uint8_t ptype1,
                                 const uint8_t *payload,
                                 size_t payload_len)
    {
      if (!payload || payload_len == 0)
        return true;

      const uint32_t hash = compute_payload_hash_(payload, payload_len);
      auto &cache = self->payload_hash_cache();

      // Find existing entry
      for (auto &e : cache)
      {
        if (e.valid &&
            e.ptype0 == ptype0 &&
            e.ptype1 == ptype1)
        {

          if (e.hash == hash)
          {
            // identical payload → skip, unless it is the first one past the
            // grace window after a command (LevoitDevice::note_command)
            return self->decode_unchanged_push();
          }

          e.hash = hash;
          return true; // changed → decode
        }
      }

      // New entry
      for (auto &e : cache)
      {
        if (!e.valid)
        {
          e.valid = true;
          e.ptype0 = ptype0;
          e.ptype1 = ptype1;
          e.hash = hash;
          return true;
        }
      }

      // Cache full → always decode
      return true;
    }
    static bool is_status_push_(ModelType model, uint8_t msg_type, uint8_t ptype0, uint8_t ptype1)
    {
      if (model == ModelType::ELEVA300X && msg_type == 0x02)
        return ptype0 == 0x00 && ptype1 == 0x55;
      if (model == ModelType::NEOCLASSIC650S)
        return (msg_type & 0x10) == 0 && ptype0 == 0x30 && ptype1 == 0x55;
      if (msg_type != 0x22)
        return false;
      return (ptype0 == 0x00 && ptype1 == 0x55) || // Vital / Sprout / EverestAir / Eleva
             (ptype0 == 0x30 && ptype1 == 0x55) || // Superior 6000S
             (ptype0 == 0x30 && ptype1 == 0x40) || // Core 300S / 400S
             (ptype0 == 0xB0 && ptype1 == 0x40) || // Core 300S / 400S alt
             (ptype0 == 0x32 && ptype1 == 0x40) || // Core 300S, 19-byte status
             (ptype0 == 0x60 && ptype1 == 0x40) || // Core 200S
             (ptype0 == 0x40 && ptype1 == 0x41);   // Core 600S
    }

    void dispatch_decoder(LevoitDevice *self,
                          ModelType model,
                          uint8_t msg_type,
                          uint8_t seq,
                          uint8_t cmd_size_code,
                          uint8_t ptype0,
                          uint8_t ptype1,
                          const uint8_t *payload,
                          size_t payload_len)
    {
      (void)msg_type;
      (void)cmd_size_code;

      ESP_LOGD(TAG_DEC, "dispatch: model=%d ptype=%02X%02X payload_len=%u",
               (int)model, ptype0, ptype1, (unsigned)payload_len);
      // ack all messages!
      //only if (0x22)
      // Eleva 300X: the MCU pushes status (02 00 55), sensor (02 23 55) and
      // auto-config (02 21 55) frames as REPORT (0x02); the stock ESP ACKs those too.
      // NeoClassic 650S: the stock ESP ACKs every message that is not itself an ACK
      // Eleva 300X: a REPORT's ACK carries the sequence of the last SEND, as the stock
      // ESP's (devices/levoit-eleva-300x/uart/saleae/filter_reset.txt: the
      // REPORT ACKs carry 40 after the SEND at 14.777, 56 before it while the
      // ESP's own counter runs 54..70).
      if (msg_type == 0x22)
        self->note_mcu_send_seq(seq);
      if (msg_type == 0x22 || ((model == ModelType::ELEVA300X || model == ModelType::NEOCLASSIC650S) && msg_type == 0x02))
      {
        if (model == ModelType::SUPERIOR6000S && ptype0 == 0x44 && ptype1 == 0x55)
          self->ackFilterReset(ptype0, ptype1);
        else
          self->ackMessage(ptype0, ptype1, model == ModelType::ELEVA300X && msg_type == 0x02 ? self->last_mcu_send_seq() : seq);
      }

      // Eleva 300X: echo every sensor REPORT back, like the stock firmware.
      // Ahead of the dedup gate: identical readings must still be mirrored.
      if (model == ModelType::ELEVA300X && msg_type == 0x02 && ptype0 == 0x23 && ptype1 == 0x55)
      {
        self->mirror_eleva_sensor_report(payload, payload_len);
      }

      // Eleva 300X: filter reset on the panel. The MCU sends SEND 02 05 55 with
      // key 03 (captured: 03 01 00); filter life lives on the ESP, so reset
      // our counters. Ahead of the dedup gate: two panel resets in a row carry
      // the same payload.
      // Vital Pet Pro: the same frame from its panel (devices/levoit-vital-pet-pro/uart/session20.txt).
      // Vital 200S: the same frame, and its status keeps no filter count
      // (devices/levoit-vital200s/uart/listener/filter_reset_from_device.txt 755.4065).
      if ((model == ModelType::ELEVA300X || model == ModelType::VITALPETPRO || model == ModelType::VITAL200S) &&
          msg_type == 0x22 && ptype0 == 0x05 && ptype1 == 0x55 &&
          payload_len >= 2 && payload[0] == 0x03)
      {
        ESP_LOGI(TAG_DEC, "Filter reset from the unit's panel");
        self->set_used_cadr(0);
        self->set_total_runtime(0);
        self->publish_filter_stats_now();
      }

      // Eleva 300X auto-mode config block: in the MCU's ACK to our 0C query
      // and as a REPORT after every change (app, panel or our own write).
      if (model == ModelType::ELEVA300X && (msg_type == 0x02 || msg_type == 0x12) &&
          ptype0 == 0x21 && ptype1 == 0x55)
      {
        self->apply_eleva_auto_config(payload, payload_len);
      }

      // Eleva 300X: MCU asks for the local time at boot (SEND 02 22 55, no
      // payload). Already ACKed above; answer with the time if we have it.
      if (model == ModelType::ELEVA300X && msg_type == 0x22 && ptype0 == 0x22 && ptype1 == 0x55)
      {
        self->send_eleva_local_time();
      }

      // Core200S / Core300S: the MCU pushes 01 E4 A5 when the filter is reset
      // with the button on the unit itself (captured in
      // devices/levoit-core200s/uart/filter_from_device.txt; on a Core 300S,
      // holding Sleep for 3 s sends the same frame with payload 0x00). The same
      // message travels the other way with payload 0x00 as the reset command.
      //
      // The payload is NOT a reliable marker: MCU 2.0.11 pushes 0x01, while
      // 4.0.34 on the Core 200S Plus pushes 0x00 (issue #60). Any inbound 0x22
      // of this type is MCU-originated - our own reset goes out as 0x22 and
      // comes back as a 0x12 response - so the direction alone identifies it.
      //
      // Handled ahead of the dedup gate below, because two panel resets in a
      // row carry an identical payload and the second would otherwise be
      // skipped.
      if ((model == ModelType::CORE200S || model == ModelType::CORE300S) &&
          msg_type == 0x22 && ptype0 == 0xE4 && ptype1 == 0xA5)
      {
        ESP_LOGI(TAG_DEC, "Filter reset from the unit's button");
        self->set_used_cadr(0);
        self->set_total_runtime(0);
        self->publish_filter_stats_now();
      }

      uint32_t h = compute_payload_hash_(payload, payload_len);
      ESP_LOGD("levoit.dedup", "model=%d ptype=%02X%02X payload_len=%u hash=0x%08X last=0x%02X",
               (int)model, ptype0, ptype1, (unsigned)payload_len, (unsigned)h,
               payload_len ? payload[payload_len - 1] : 0);

      // Deduplicate only periodic status pushes; timer responses, button resets,
      // and async event notifications must always be processed even when two
      // consecutive frames carry identical payloads.
      if (is_status_push_(model, msg_type, ptype0, ptype1) &&
          !payload_changed_(self, ptype0, ptype1, payload, payload_len))
      {
        ESP_LOGV(TAG_DEC,
                 "skip decode (unchanged payload): model=%d ptype=%02X%02X",
                 (int)model, ptype0, ptype1);
      }
      else
      {

        if (model == ModelType::CORE300S || model == ModelType::CORE400S)
        {
          // Core300S/400S status: ptype 0x30 0x40 or 0xB0 0x40
          if (msg_type == 0x22 && ((ptype0 == 0x30 && ptype1 == 0x40) || (ptype0 == 0xB0 && ptype1 == 0x40)))
          {
            decode_core_status(self, model, payload, payload_len);
          }
          // Core300S 19-byte status: ptype 0x32 0x40. Seen on a LAP-C302S-WGC
          // whose MCU reports 1.0.0; it never sends 0x30 0x40 or 0xB0 0x40.
          if (model == ModelType::CORE300S && msg_type == 0x22 && ptype0 == 0x32 && ptype1 == 0x40)
          {
            decode_core300s_status_19(self, payload, payload_len);
          }
          // The same status, returned in the ACK to requestCore300sStatus (01 33 40).
          if (model == ModelType::CORE300S && msg_type == 0x12 && ptype0 == 0x33 && ptype1 == 0x40)
          {
            decode_core300s_status_19(self, payload, payload_len);
          }
          // Timer
          if (msg_type == 0x12 && ptype0 == 0x65 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
          if (msg_type == 0x22 && ptype0 == 0x66 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
        }
        // On/Off button hold (all Core models): the MCU sends 01 02 D1 with 02 once
        // the hold registers, a few seconds in, and 03 on release. Stock firmware
        // starts Wi-Fi setup on it ("netcfg is start"); per the Core 300S manual
        // a 15 s hold disconnects Wi-Fi and restores defaults. Seen on a Core 300S.
        if ((model == ModelType::CORE200S || model == ModelType::CORE300S ||
             model == ModelType::CORE400S || model == ModelType::CORE600S) &&
            msg_type == 0x22 && ptype0 == 0x02 && ptype1 == 0xD1 && payload_len >= 1)
        {
          if (payload[0] == 0x02)
            self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, true);
          else if (payload[0] == 0x03)
            self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
        }
        if (model == ModelType::CORE200S)
        {
          // Core200S status: frame bytes {0x01, 0x60, 0x40} → ptype0=0x60, ptype1=0x40
          // The answer to a 01 61 40 query is an ACK with the same payload. The MCU pushes only on
          // a change, so for a command it never got this answer is the only correction.
          if ((msg_type == 0x22 && ptype0 == 0x60 && ptype1 == 0x40) ||
              (msg_type == 0x12 && ptype0 == 0x61 && ptype1 == 0x40 && payload_len >= 12))
          {
            decode_core_status(self, model, payload, payload_len);
          }
          // Timer: device echoes set command back (ptype 0x64) or pushes update (ptype 0x66)
          if (msg_type == 0x22 && ptype0 == 0x64 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
          if (msg_type == 0x12 && ptype0 == 0x65 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
          if (msg_type == 0x22 && ptype0 == 0x66 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
        }
        if (model == ModelType::CORE600S)
        {
          // Core600S status push: MCU sends SEND(0x22) CMD=01 40 41
          if (msg_type == 0x22 && ptype0 == 0x40 && ptype1 == 0x41)
          {
            decode_core_status(self, model, payload, payload_len);
          }
          // Timer
          if (msg_type == 0x12 && ptype0 == 0x65 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
          if (msg_type == 0x22 && ptype0 == 0x66 && ptype1 == 0xA2)
          {
            decode_core_timer(self, model, payload, payload_len);
          }
        }
        if (model == ModelType::VITAL100S || model == ModelType::VITAL200S || model == ModelType::SPROUT || model == ModelType::EVERESTAIR || model == ModelType::ELEVA300X ||
            model == ModelType::VITALPETPRO)
        {
          // Vital/Sprout/EverestAir/Eleva models: status payload is flat TLV, CMD=02 00 55.
          // The Eleva 300X sends it as REPORT (0x02) instead of SEND (0x22).
          const bool status_type_ok = msg_type == 0x22 || (model == ModelType::ELEVA300X && msg_type == 0x02);
          if (status_type_ok && ptype0 == 0x00 && ptype1 == 0x55)
          {
            decode_vital_status(self, model, payload, payload_len);
          }
          // Timer ack payload, sent after status requested
          if (msg_type == 0x12 && ptype0 == 0x1A && ptype1 == 0x50)
          {
            decode_vital_timer(self, model, payload, payload_len);
          }
          // Timer update pushed from device (Eleva 300X: as REPORT, every second)
          if (status_type_ok && ptype0 == 0x1B && ptype1 == 0x50)
          {
            decode_vital_timer(self, model, payload, payload_len);
          }
          // Sprout: async MCU event notifications (CMD=02 08 55)
          if (model == ModelType::SPROUT && msg_type == 0x22 && ptype0 == 0x08 && ptype1 == 0x55)
          {
            decode_sprout_event(self, payload, payload_len);
          }
          // Vital Pet Pro: power key held, 02 42 51 + 01 01 02 a few seconds
          // in, 03 about 2 s later; the stock ESP starts Wi-Fi pairing on 02
          // (devices/levoit-vital-pet-pro/uart/session24.txt, session25), like
          // the Core models' 01 02 D1
          if (model == ModelType::VITALPETPRO && msg_type == 0x22 && ptype0 == 0x42 && ptype1 == 0x51 &&
              payload_len >= 3 && payload[0] == 0x01)
          {
            if (payload[2] == 0x02)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, true);
            else if (payload[2] == 0x03)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
          }
        }
        if (model == ModelType::SUPERIOR6000S)
        {
          // Superior 6000S: status report is a TLV payload under CMD=02 30 55
          if (msg_type == 0x22 && ptype0 == 0x30 && ptype1 == 0x55)
          {
            decode_superior_status(self, model, payload, payload_len);
          }
          // Timer set from the device's own button (same shape as the Vital timer)
          if (msg_type == 0x22 && ptype0 == 0x1B && ptype1 == 0x50)
          {
            decode_superior_timer(self, model, payload, payload_len);
          }
          // Filter reset pressed on the display
          if (msg_type == 0x22 && ptype0 == 0x44 && ptype1 == 0x55)
          {
            ESP_LOGI(TAG_DEC, "Filter reset from display (Superior 6000S)");
            self->set_used_cadr(0);
            self->set_total_runtime(0);
            self->publish_filter_stats_now();
          }
        }
        if (model == ModelType::OASISMIST450S)
        {
          // OasisMist 450S: status pushed as REPORT 01 11 41, and the same
          // payload in the ACK to the 01 10 41 request. Neither is ACKed by
          // the stock ESP (devices/levoit-oasismist-450s/uart/session1.txt).
          if ((msg_type == 0x02 && ptype0 == 0x11 && ptype1 == 0x41) ||
              (msg_type == 0x12 && ptype0 == 0x10 && ptype1 == 0x41))
          {
            decode_oasismist_status(self, payload, payload_len);
          }
        }
        if (model == ModelType::NEOCLASSIC650S)
        {
          // NeoClassic 650S: status pushed as 02 30 55, and the same fields in
          // the ACK to the 02 31 55 request
          const bool is_ack = (msg_type & 0x10) != 0;
          if (ptype1 == 0x55 && ptype0 == (is_ack ? 0x31 : 0x30))
            decode_neoclassic650s_status(self, payload, payload_len);
          if (!is_ack && ptype0 == 0x1B && ptype1 == 0x50)
            decode_neoclassic650s_timer(self, payload, payload_len);
          // Power button held: 02 starts the stock ESP's Wi-Fi setup, 03 ends it
          if (!is_ack && ptype0 == 0x42 && ptype1 == 0x51 && payload_len >= 3 && payload[0] == 0x01)
          {
            if (payload[2] == 0x02)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, true);
            else if (payload[2] == 0x03)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
          }
          // 02 43 51 makes the stock ESP factory reset itself. Nothing is erased
          // here. The MCU sends no 03 after it, so the hold ends with it
          // (devices/levoit-neoclassic-650s/uart/esphome-capture.txt, 419.75).
          if (!is_ack && ptype0 == 0x43 && ptype1 == 0x51)
          {
            self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
            ESP_LOGI(TAG_DEC, "Reset hold on the panel, ignored");
          }
          // 02 63 55: a press on the panel stopped the scene. 02 62 55 (the
          // panel changed the scene's mist or light) is only ACKed.
          if (!is_ack && ptype0 == 0x63 && ptype1 == 0x55)
            self->scene_stopped_on_panel();
        }
        if (model == ModelType::CLASSIC300S)
        {
          // Classic 300S: status pushed as REPORT 01 85 40 on every change, and
          // the same payload in the ACK to the 01 84 40 request. Neither is
          // ACKed by the stock ESP (devices/levoit-classic-300s/uart/session1.txt).
          if ((msg_type == 0x02 && ptype0 == 0x85 && ptype1 == 0x40) ||
              (msg_type == 0x12 && ptype0 == 0x84 && ptype1 == 0x40))
          {
            decode_classic300s_status(self, payload, payload_len);
          }
          // Power button held, as REPORT: 01 02 D1 02 at about 5 s, 03 on
          // release (session2); 01 03 D1 04 at about 15 s, the reset (session14)
          if (msg_type == 0x02 && ptype0 == 0x02 && ptype1 == 0xD1 && payload_len >= 1)
          {
            if (payload[0] == 0x02)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, true);
            else if (payload[0] == 0x03)
              self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
          }
          // No release event follows the 15 s one (session14), so the hold ends here
          if (msg_type == 0x02 && ptype0 == 0x03 && ptype1 == 0xD1)
          {
            ESP_LOGI(TAG_DEC, "Power button held 15 s (the stock firmware resets here)");
            self->publish_binary_sensor(BinarySensorType::POWER_BUTTON_HELD, false);
          }
        }
      }


      // Other models: add other decoders later
    }

} // namespace levoit

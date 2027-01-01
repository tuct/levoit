#pragma once
#include "esphome/components/light/light_output.h"
#include "esphome/components/light/light_state.h"
#include "esphome/components/light/light_effect.h"

namespace esphome {
namespace levoit_component {

class Levoit;

// Breathing effect: signals LevoitSproutLight that breathing mode is active.
// The MCU handles the actual animation — this just toggles a flag.
class LevoitSproutBreathingEffect : public light::LightEffect {
 public:
  LevoitSproutBreathingEffect(const char *name, bool *active_flag)
      : LightEffect(name), active_flag_(active_flag) {}
  void start() override { *active_flag_ = true; }
  void stop() override { *active_flag_ = false; }
  void apply() override {}

 private:
  bool *active_flag_;
};

class LevoitSproutLight : public light::LightOutput {
 public:
  void set_parent(Levoit *parent) { parent_ = parent; }

  // Called by ESPHome when the LightState is created — attach the breathing effect here
  void setup_state(light::LightState *state) override;

  light::LightTraits get_traits() override;

  // Called by ESPHome whenever HA changes brightness / on-off / effect
  void write_state(light::LightState *state) override;

  // Called from vital_status via Levoit to sync MCU → HA without triggering write_state
  void apply_from_mcu(bool on, float brightness, float color_temp, bool breathing);

 private:
  Levoit *parent_{nullptr};
  light::LightState *state_{nullptr};
  // ESPHome 2026.11+ stores a pointer to the effects table instead of copying
  // it, so the table must live as long as the light: keep it as a member.
  light::LightEffect *effects_[1]{nullptr};
  bool breathing_active_{false};
  bool publishing_{false};
};

// OasisMist 450S night light (CMD 01 C2 40): on/off and R, G, B bytes. The app
// sets the brightness by scaling all three (devices/levoit-oasismist-450s/uart/
// session1.txt, night-light), so brightness here is the largest of them.
class LevoitNightlight : public light::LightOutput {
 public:
  void set_parent(Levoit *parent) { parent_ = parent; }
  void setup_state(light::LightState *state) override { state_ = state; }
  light::LightTraits get_traits() override;
  // Called by ESPHome whenever HA changes the light
  void write_state(light::LightState *state) override;
  // The MCU's report; a write_state that only echoes it sends nothing
  void apply_from_mcu(bool on, uint8_t red, uint8_t green, uint8_t blue);

 private:
  Levoit *parent_{nullptr};
  light::LightState *state_{nullptr};
  bool reported_{false};
  bool reported_on_{false};
  uint8_t reported_rgb_[3]{0, 0, 0};
};

// NeoClassic 650S night light (CMD 02 0B 55): brightness 1-100 % and colour
// temperature 1700-5500 K, the stock ESP's limits.
class LevoitWhiteNightlight : public light::LightOutput {
 public:
  void set_parent(Levoit *parent) { parent_ = parent; }
  void setup_state(light::LightState *state) override { state_ = state; }
  light::LightTraits get_traits() override;
  void write_state(light::LightState *state) override;
  // The MCU's report; a write_state that only echoes it sends nothing
  void apply_from_mcu(bool on, uint8_t brightness, uint16_t kelvin);

 private:
  Levoit *parent_{nullptr};
  light::LightState *state_{nullptr};
  bool reported_{false};
  bool reported_on_{false};
  uint8_t reported_brightness_{0};
  uint16_t reported_kelvin_{0};
};

}  // namespace levoit_component
}  // namespace esphome

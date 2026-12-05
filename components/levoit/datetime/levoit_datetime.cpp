#include "levoit_datetime.h"
#include "../levoit.h"
#include "esphome/core/log.h"
#include <cmath>

namespace esphome {
namespace levoit_component {

static const char *const TAG = "levoit.datetime";

void LevoitTime::dump_config() {
  ESP_LOGCONFIG(TAG, "Levoit Time '%s'", this->get_name().c_str());
}

void LevoitTime::publish_minutes(float minutes) {
  if (!std::isfinite(minutes) || minutes < 0.0f)
    return;
  const uint32_t m = static_cast<uint32_t>(std::lround(minutes)) % 1440;
  const uint8_t hour = m / 60, minute = m % 60;
  if (this->published_ && this->hour_ == hour && this->minute_ == minute)
    return;
  this->published_ = true;
  this->hour_ = hour;
  this->minute_ = minute;
  this->second_ = 0;
  this->publish_state();
}

void LevoitTime::control(const datetime::TimeCall &call) {
  const uint8_t hour = call.get_hour().value_or(this->hour_);
  const uint8_t minute = call.get_minute().value_or(this->minute_);
  if (parent_ == nullptr) {
    ESP_LOGW(TAG, "No parent set for time");
    return;
  }
  // The core saves it and publishes it back (publish_minutes)
  parent_->on_number_command(this->type_, static_cast<float>(hour * 60 + minute));
}

}  // namespace levoit_component
}  // namespace esphome

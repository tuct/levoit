#pragma once
#include "esphome/components/datetime/time_entity.h"
#include "esphome/core/component.h"
#include "../types.h"
#include "../esphome_ns.h"

namespace esphome {
namespace levoit_component {

class Levoit;

// A time of day the core keeps as minutes after midnight (a NumberType slot),
// so Home Assistant shows a time picker. The core saves and restores it.
class LevoitTime : public datetime::TimeEntity, public Component {
 public:
  void set_parent(Levoit *parent) { parent_ = parent; }
  void set_type(NumberType t) { type_ = t; }
  void dump_config() override;
  // The core's value, minutes after midnight
  void publish_minutes(float minutes);

 protected:
  void control(const datetime::TimeCall &call) override;
  Levoit *parent_{nullptr};
  NumberType type_{NumberType::AUTO_CLEAN_TIME};
  bool published_{false};
};

}  // namespace levoit_component
}  // namespace esphome

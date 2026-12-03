#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/voltage_sampler/voltage_sampler.h"
#include "../cc2500.h"

namespace esphome {
namespace cc2500 {

/// Percentage of received packets with a valid CRC, since the previous update
class CC2500PacketSuccessSensor : public sensor::Sensor, public PollingComponent {
 public:
  void set_parent(CC2500Component *parent) { this->parent_ = parent; }
  void update() override;
  void dump_config() override;

 protected:
  CC2500Component *parent_{nullptr};
  uint32_t last_received_{0};
  uint32_t last_valid_{0};
};

class CC2500TemperatureSensor : public sensor::Sensor, public PollingComponent {
 public:
  void setup() override;
  void set_parent(CC2500Component *parent) { this->parent_ = parent; }
  void update() override;
  void dump_config() override;

 protected:
  CC2500Component *parent_{nullptr};
  voltage_sampler::VoltageSampler *voltage_sampler_{nullptr};
};

}  // namespace cc2500
}  // namespace esphome

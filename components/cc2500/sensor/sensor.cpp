#include "esphome/core/log.h"
#include "sensor.h"

namespace esphome {
namespace cc2500 {

static const char *const TAG = "cc2500.sensor";

// Converts the adc reading to volts at the GDO0 pin. The ESP8266 adc returns a fraction of its
// 1 V range, and the D1 mini has a 220k/100k divider in front of it, so 1.0 means 3.2 V at the pin.
// The ESP32 adc already returns calibrated volts at the pin.
#ifdef USE_ESP8266
static constexpr float VOLTAGE_MULTIPLIER = (220.0f + 100.0f) / 100.0f;
#else
static constexpr float VOLTAGE_MULTIPLIER = 1.0f;
#endif

// Analog temperature sensor characteristics at 3.0 V (datasheet section 4.7, Table 10)
static constexpr float SENSOR_VOLTAGE_AT_0C = 0.750f;  // V
static constexpr float SENSOR_COEFFICIENT = 0.00243f;  // V per degree Celsius

void CC2500TemperatureSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up CC2500 temperature sensor...");
  this->voltage_sampler_ = this->parent_->get_temperature_sampler();
  if (this->voltage_sampler_ == nullptr) {
    ESP_LOGE(TAG, "gdo0_pin must be set on the cc2500 component to read the temperature");
    this->mark_failed();
  }
}

void CC2500TemperatureSensor::dump_config() {
  LOG_SENSOR("", "CC2500 Temperature", this);
  LOG_UPDATE_INTERVAL(this);
}

void CC2500TemperatureSensor::update() {
  if (this->voltage_sampler_ == nullptr)
    return;

  bool restore_ptest;
  if (!this->parent_->begin_temperature_read(restore_ptest))
    return;  // Radio is calibrating or settling, try again next update
  float value_v = this->voltage_sampler_->sample() * VOLTAGE_MULTIPLIER;
  this->parent_->end_temperature_read(restore_ptest);

  ESP_LOGV(TAG, "'%s': Got voltage=%.4fV", this->get_name().c_str(), value_v);
  float temperature = (value_v - SENSOR_VOLTAGE_AT_0C) / SENSOR_COEFFICIENT;
  ESP_LOGV(TAG, "'%s': Got temperature=%.4f°C", this->get_name().c_str(), temperature);
  this->publish_state(temperature);
}

}  // namespace cc2500
}  // namespace esphome

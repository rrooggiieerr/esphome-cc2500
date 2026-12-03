#include "esphome/core/log.h"
#include "sensor.h"

namespace esphome {
namespace cc2500 {

static const char *const TAG = "cc2500.sensor";

// Converts the adc reading to volts at GDO0: the ESP8266 adc returns a fraction of full scale,
// the ESP32 adc returns calibrated volts
#ifdef USE_ESP8266
static constexpr float VOLTAGE_MULTIPLIER = 3.0f;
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
  // No reading without a sampler, or when the CC2500 did not answer during setup
  if (this->voltage_sampler_ == nullptr || this->parent_->is_failed())
    return;

  bool return_to_idle;
  if (!this->parent_->begin_temperature_read(return_to_idle))
    return;  // Radio is busy or the synthesizer did not start, try again next update
  float value_v = this->voltage_sampler_->sample() * VOLTAGE_MULTIPLIER;
  this->parent_->end_temperature_read(return_to_idle);

  ESP_LOGV(TAG, "'%s': Got voltage=%.4fV", LOG_STR_ARG(this->get_log_name()), value_v);
  float temperature = (value_v - SENSOR_VOLTAGE_AT_0C) / SENSOR_COEFFICIENT;
  ESP_LOGV(TAG, "'%s': Got temperature=%.4f°C", LOG_STR_ARG(this->get_log_name()), temperature);
  this->publish_state(temperature);
}

void CC2500PacketSuccessSensor::dump_config() {
  LOG_SENSOR("", "CC2500 Packet success", this);
  LOG_UPDATE_INTERVAL(this);
}

void CC2500PacketSuccessSensor::update() {
  uint32_t received = this->parent_->get_packets_received();
  uint32_t valid = this->parent_->get_packets_valid();
  uint32_t new_received = received - this->last_received_;
  uint32_t new_valid = valid - this->last_valid_;
  this->last_received_ = received;
  this->last_valid_ = valid;
  // Nothing received, no percentage
  if (new_received == 0)
    return;
  this->publish_state(100.0f * new_valid / new_received);
}

}  // namespace cc2500
}  // namespace esphome

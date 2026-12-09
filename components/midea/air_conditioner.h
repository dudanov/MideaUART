#pragma once

#if (defined(USE_ARDUINO) && !defined(USE_RP2) && !defined(USE_LIBRETINY)) || defined(USE_ESP_IDF)

// MideaUART
#include <Appliance/AirConditioner/AirConditioner.h>

#include "appliance_base.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

namespace esphome::midea::ac {

using sensor::Sensor;
using climate::ClimateCall;
using climate::ClimatePreset;
using climate::ClimateTraits;
using climate::ClimateMode;
using climate::ClimateSwingMode;
using climate::ClimateFanMode;
using climate::ClimateModeMask;
using climate::ClimateSwingModeMask;
using climate::ClimatePresetMask;

// How the display toggle reaches the appliance; the AUTO rules are in do_display_toggle()
enum class DisplayControl : uint8_t {
  DISPLAY_CONTROL_UART,  // always the UART request
  DISPLAY_CONTROL_AUTO,  // UART when the appliance reports it or no transmitter is built in, else IR
  DISPLAY_CONTROL_IR,    // always the IR remote, needs a transmitter
};

class AirConditioner final : public ApplianceBase<dudanov::midea::ac::AirConditioner>, public climate::Climate {
  SUB_SENSOR(outdoor_temperature)
  SUB_SENSOR(humidity_setpoint)
  SUB_SENSOR(power)
  SUB_BINARY_SENSOR(compressor_running)

 public:
  void setup() override;
  void dump_config() override;
  void set_binary_power_format(bool binary) {
    this->base_.setPowerFormat(binary ? dudanov::midea::ac::POWER_FORMAT_BINARY : dudanov::midea::ac::POWER_FORMAT_BCD);
  }
  void set_compressor_frequency_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_FREQUENCY] = sensor; }
  void set_target_compressor_frequency_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::TARGET_COMPRESSOR_FREQUENCY] = sensor; }
  void set_compressor_current_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_CURRENT] = sensor; }
  void set_compressor_voltage_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_VOLTAGE] = sensor; }
  void set_indoor_ambient_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_AMBIENT_TEMPERATURE] = sensor; }
  void set_indoor_coil_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_COIL_TEMPERATURE] = sensor; }
  void set_outdoor_coil_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_COIL_TEMPERATURE] = sensor; }
  void set_outdoor_ambient_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_AMBIENT_TEMPERATURE] = sensor; }
  void set_discharge_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::DISCHARGE_TEMPERATURE] = sensor; }
  void set_target_indoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::TARGET_INDOOR_FAN_SPEED] = sensor; }
  void set_indoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_FAN_SPEED] = sensor; }
  void set_outdoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_FAN_SPEED] = sensor; }
  void probe_diagnostic_group(uint8_t group);
  void report_follow_me_uart(float temperature) { this->base_.setFollowMeTemp(temperature); }
  void set_compressor_power_sensor(Sensor *sensor) { this->compressor_power_sensor_ = sensor; }
  void set_display_control(DisplayControl control) { this->display_control_ = control; }
  void on_status_change() override;

  /* ############### */
  /* ### ACTIONS ### */
  /* ############### */

  void do_follow_me(float temperature, bool use_fahrenheit, bool beeper = false);
  void do_display_toggle();
  void do_swing_step();
  void do_beeper_on() { this->set_beeper_feedback(true); }
  void do_beeper_off() { this->set_beeper_feedback(false); }
  void do_power_on() { this->base_.setPowerState(true); }
  void do_power_off() { this->base_.setPowerState(false); }
  void do_power_toggle() { this->base_.setPowerState(this->mode == ClimateMode::CLIMATE_MODE_OFF); }
  void set_supported_modes(ClimateModeMask modes) { this->supported_modes_ = modes; }
  void set_supported_swing_modes(ClimateSwingModeMask modes) { this->supported_swing_modes_ = modes; }
  void set_supported_presets(ClimatePresetMask presets) { this->supported_presets_ = presets; }

 protected:
  void poll_compressor_power_();
  void poll_diagnostics_();
  bool has_diagnostic_group_(uint8_t group) const;
  void publish_diagnostics_(uint8_t group, const dudanov::midea::ac::DiagnosticReadings &readings);
  Sensor *diagnostic_sensors_[dudanov::midea::ac::DIAGNOSTIC_FIELD_COUNT]{};
  uint8_t diagnostic_group_{0};
  uint8_t diagnostic_failures_[3]{};
  uint32_t diagnostic_cooldown_[3]{};
  bool diagnostic_paused_[3]{};
  Sensor *compressor_power_sensor_{nullptr};
  uint8_t compressor_power_failures_{0};
  bool compressor_power_cooldown_{false};
  void control(const ClimateCall &call) override;
  ClimateTraits traits() override;
  ClimateModeMask supported_modes_{};
  ClimateSwingModeMask supported_swing_modes_{};
  ClimatePresetMask supported_presets_{};
  bool frost_protection_set_{false};
  DisplayControl display_control_{DisplayControl::DISPLAY_CONTROL_AUTO};
};

}  // namespace esphome::midea::ac

#endif  // USE_ARDUINO || USE_ESP_IDF

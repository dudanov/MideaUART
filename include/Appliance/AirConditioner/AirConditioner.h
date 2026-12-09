#pragma once
#include "Helpers/Platform.h"
#include "Appliance/ApplianceBase.h"
#include "Appliance/AirConditioner/Capabilities.h"
#include "Appliance/AirConditioner/StatusData.h"
#include "Appliance/AirConditioner/DiagnosticData.h"
#include "Helpers/Helpers.h"

namespace dudanov {
namespace midea {
namespace ac {

// Air conditioner control command
struct Control {
  Optional<float> targetTemp{};
  Optional<Mode> mode{};
  Optional<Preset> preset{};
  Optional<FanMode> fanMode{};
  Optional<SwingMode> swingMode{};
};

class AirConditioner : public ApplianceBase {
 public:
  AirConditioner() : ApplianceBase(AIR_CONDITIONER) {}
  void m_setup() override;
  void m_onIdle() override { this->m_getStatus(); }
  void control(const Control &control);
  // Explicit opt-in query; one transmission, using the configured response timeout.
  // Returns false if another Group 7 query is already queued or awaiting a reply.
  // onData receives watts; onError runs if no valid reply arrives before the deadline.
  bool requestGroup7Power(std::function<void(float)> onData, Handler onError = nullptr);
  // Read-only, manually requested diagnostic group. Only one probe may be pending.
  bool requestDiagnosticGroup(uint8_t group, Handler onSuccess = nullptr, Handler onError = nullptr,
                              std::function<void(const DiagnosticReadings &)> onReadings = nullptr) {
    if ((onReadings && (group < 1 || group > 3)) || this->m_diagnosticPending || (group != 0 && group != 1 && group != 2 && group != 3 && group != 5))
      return false;
    this->m_diagnosticPending = true;
    const uint8_t selector = static_cast<uint8_t>(0x40 | group);
    FrameData query({0x41, 0x21, 0x01, selector, 0x00, 0x01});
    query.appendCRC();
    this->m_queueRequest(DEVICE_QUERY, std::move(query),
      [this, group, selector, onReadings](FrameData data) -> ResponseStatus {
        if (data.size() < 5 || data.data()[0] != 0xC1 ||
            data.data()[1] != 0x21 || data.data()[2] != 0x01 ||
            (data.data()[3] != selector && !(group == 3 && data.data()[3] == 0x03)) ||
            !data.hasValidCRC())
          return RESPONSE_WRONG;
        if (onReadings && !DiagnosticReadings::decode(group, data, this->m_diagnosticReadings))
          return RESPONSE_WRONG;
        return RESPONSE_OK;
      },
      [this, onSuccess, onReadings]() {
        this->m_diagnosticPending = false;
        if (onReadings) onReadings(this->m_diagnosticReadings);
        if (onSuccess) onSuccess();
      },
      [this, onError]() {
        this->m_diagnosticPending = false;
        if (onError) onError();
      }, 1);
    return true;
  }
  void setPowerState(bool state);
  bool getPowerState() const { return this->m_mode != Mode::MODE_OFF; }
  void togglePowerState() { this->setPowerState(this->m_mode == Mode::MODE_OFF); }
  float getTargetTemp() const { return this->m_targetTemp; }
  float getIndoorTemp() const { return this->m_indoorTemp; }
  float getOutdoorTemp() const { return this->m_outdoorTemp; }
  float getIndoorHum() const { return this->m_indoorHumidity; }
  float getPowerUsage() const { return this->m_powerUsage; }
  void setPowerFormat(PowerFormat format) { this->m_powerFormat = format; }
  PowerFormat getPowerFormat() const { return this->m_powerFormat; }
  Mode getMode() const { return this->m_mode; }
  SwingMode getSwingMode() const { return this->m_swingMode; }
  FanMode getFanMode() const { return this->m_fanMode; }
  Preset getPreset() const { return this->m_preset; }
  Display getLight() const { return this->m_light; }
  const Capabilities &getCapabilities() const { return this->m_capabilities; }
  void displayToggle() { this->m_displayToggle(); }
  /// Report an external room temperature in °C ("Follow Me"). Repeat at least every few minutes.
  /// While active, getIndoorTemp() returns the reported value, not the appliance's own sensor.
  void setFollowMeTemp(float temp);
 protected:
  void m_getPowerUsage();
  void m_getCapabilities();
  void m_getStatus();
  void m_setStatus(StatusData status);
  void m_processPendingControl();
  void m_displayToggle();
  ResponseStatus m_readStatus(FrameData data);
  Capabilities m_capabilities{};
  Timer m_powerUsageTimer;
  float m_indoorHumidity{};
  float m_indoorTemp{};
  float m_outdoorTemp{};
  float m_targetTemp{};
  float m_powerUsage{};
  PowerFormat m_powerFormat{POWER_FORMAT_BCD};
  Display m_light{};
  Mode m_mode{Mode::MODE_OFF};
  Preset m_preset{Preset::PRESET_NONE};
  FanMode m_fanMode{FanMode::FAN_AUTO};
  SwingMode m_swingMode{SwingMode::SWING_OFF};
  Preset m_lastPreset{Preset::PRESET_NONE};
  StatusData m_status{};
  bool m_sendControl{};
  Control m_pendingControl{};
  bool m_hasPendingControl{};
  bool m_group7Pending{};
  bool m_diagnosticPending{};
  DiagnosticReadings m_diagnosticReadings{};
  float m_group7Power{};
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov

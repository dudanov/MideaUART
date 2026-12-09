#include "Appliance/AirConditioner/AirConditioner.h"
#include "Helpers/Timer.h"
#include "Helpers/Log.h"
#include <cmath>

namespace dudanov {
namespace midea {
namespace ac {

static const char *TAG = "AirConditioner";

bool AirConditioner::requestGroup7Power(std::function<void(float)> onData, Handler onError) {
  if (this->m_group7Pending)
    return false;
  this->m_group7Pending = true;
  FrameData query({0x41, 0x21, 0x01, 0x47, 0x00, 0x01});
  query.appendCRC();
  this->m_queueRequest(DEVICE_QUERY, std::move(query),
    [this](FrameData data) -> ResponseStatus {
      // The payload includes its CRC, but excludes the outer frame checksum.
      if (data.size() < 13 || data.data()[0] != 0xC1 || data.data()[1] != 0x21 ||
          data.data()[2] != 0x01 || data.data()[3] != 0x47 || !data.hasValidCRC())
        return RESPONSE_WRONG;
      this->m_group7Power = static_cast<float>(data.data()[10] | (uint16_t(data.data()[11]) << 8));
      return RESPONSE_OK;
    },
    [this, onData]() {
      const float power = this->m_group7Power;
      this->m_group7Pending = false;
      if (onData) onData(power);
    },
    [this, onError]() {
      this->m_group7Pending = false;
      if (onError) onError();
    }, 1);
  return true;
}

void AirConditioner::m_setup() {
  if (this->m_autoconfStatus != AUTOCONF_DISABLED)
    this->m_getCapabilities();
  this->m_timerManager.registerTimer(this->m_powerUsageTimer);
  this->m_powerUsageTimer.setCallback([this](Timer *timer) {
    timer->reset();
    this->m_getPowerUsage();
  });
  this->m_powerUsageTimer.start(30000);
}

static bool checkConstraints(const Mode &mode, const Preset &preset) {
  if (mode == Mode::MODE_OFF)
    return preset == Preset::PRESET_NONE;
  switch (preset) {
    case Preset::PRESET_NONE:
      return true;
    case Preset::PRESET_ECO:
      return mode == Mode::MODE_COOL;
    case Preset::PRESET_TURBO:
      return mode == Mode::MODE_COOL || mode == Mode::MODE_HEAT;
    case Preset::PRESET_SLEEP:
      return mode != Mode::MODE_DRY && mode != Mode::MODE_FAN_ONLY;
    case Preset::PRESET_FREEZE_PROTECTION:
      return mode == Mode::MODE_HEAT;
    default:
      return false;
  }
}

template<typename T>
static void mergeOptional(Optional<T> &dst, const Optional<T> &src) {
  if (src.hasValue())
    dst = src;
}

void AirConditioner::control(const Control &control) {
  if (this->m_sendControl) {
    mergeOptional(this->m_pendingControl.targetTemp, control.targetTemp);
    mergeOptional(this->m_pendingControl.mode, control.mode);
    mergeOptional(this->m_pendingControl.preset, control.preset);
    mergeOptional(this->m_pendingControl.fanMode, control.fanMode);
    mergeOptional(this->m_pendingControl.swingMode, control.swingMode);
    this->m_hasPendingControl = true;
    LOG_D(TAG, "SET_STATUS(0x40) request in progress. Control deferred...");
    return;
  }
  StatusData status = this->m_status;
  Mode mode = this->m_mode;
  Preset preset = this->m_preset;
  bool hasUpdate = false;
  bool isModeChanged = false;
  if (control.mode.hasUpdate(mode)) {
    hasUpdate = true;
    isModeChanged = true;
    mode = control.mode.value();
    if (this->m_mode == Mode::MODE_OFF)
      preset = this->m_lastPreset;
    else if (!checkConstraints(mode, preset))
      preset = Preset::PRESET_NONE;
  }
  if (control.preset.hasUpdate(preset) && checkConstraints(mode, control.preset.value())) {
    hasUpdate = true;
    preset = control.preset.value();
  }
  if (mode != Mode::MODE_OFF) {
    if (mode == Mode::MODE_AUTO || preset != Preset::PRESET_NONE) {
      if (this->m_fanMode != FanMode::FAN_AUTO) {
        hasUpdate = true;
        status.setFanMode(FanMode::FAN_AUTO);
      }
    } else if (control.fanMode.hasUpdate(this->m_fanMode)) {
      hasUpdate = true;
      status.setFanMode(control.fanMode.value());
    }
    if (control.swingMode.hasUpdate(this->m_swingMode)) {
      hasUpdate = true;
      status.setSwingMode(control.swingMode.value());
    }
  }
  if (control.targetTemp.hasUpdate(this->m_targetTemp)) {
    hasUpdate = true;
    status.setTargetTemp(control.targetTemp.value());
  }
  if (hasUpdate) {
    this->m_sendControl = true;
    status.setMode(mode);
    status.setPreset(preset);
    if (this->m_preset == Preset::PRESET_SLEEP && control.preset == Preset::PRESET_NONE) {
      status.clearPowerSaving();
    }
    status.setBeeper(this->m_beeper);
    status.appendCRC();
    if (isModeChanged && preset != Preset::PRESET_NONE && preset != Preset::PRESET_SLEEP) {
      // Last command with preset
      this->m_setStatus(status);
      status.setPreset(Preset::PRESET_NONE);
      status.setBeeper(false);
      status.updateCRC();
      // First command without preset
      this->m_queueRequestPriority(FrameType::DEVICE_CONTROL, std::move(status),
        // onData
        std::bind(&AirConditioner::m_readStatus, this, std::placeholders::_1)
      );
    } else {
      this->m_setStatus(std::move(status));
    }
  }
}

void AirConditioner::m_setStatus(StatusData status) {
  LOG_D(TAG, "Enqueuing a priority SET_STATUS(0x40) request...");
  this->m_queueRequestPriority(FrameType::DEVICE_CONTROL, std::move(status),
    // onData
    std::bind(&AirConditioner::m_readStatus, this, std::placeholders::_1),
    // onSuccess
    [this]() {
      this->m_sendControl = false;
      this->m_processPendingControl();
    },
    // onError
    [this]() {
      LOG_W(TAG, "SET_STATUS(0x40) request failed...");
      this->m_sendControl = false;
      this->m_processPendingControl();
    }
  );
}

void AirConditioner::m_processPendingControl() {
  if (!this->m_hasPendingControl)
    return;
  const Control control = std::move(this->m_pendingControl);
  this->m_pendingControl = Control{};
  this->m_hasPendingControl = false;
  LOG_D(TAG, "Applying deferred control...");
  this->control(control);
}

void AirConditioner::setPowerState(bool state) {
  if (state != this->getPowerState()) {
    Control control;
    control.mode = state ? this->m_status.getRawMode() : Mode::MODE_OFF;
    this->control(control);
  }
}

void AirConditioner::m_getPowerUsage() {
  QueryPowerData data{};
  LOG_D(TAG, "Enqueuing a GET_POWERUSAGE(0x41) request...");
  this->m_queueRequest(FrameType::DEVICE_QUERY, std::move(data),
    // onData
    [this](FrameData data) -> ResponseStatus {
      const auto status = data.to<StatusData>();
      if (!status.hasPowerInfo())
        return ResponseStatus::RESPONSE_WRONG;
      const float usage = status.getPowerUsage(this->m_powerFormat);
      if (this->m_powerUsage != usage) {
        this->m_powerUsage = usage;
        this->sendUpdate();
      }
      return ResponseStatus::RESPONSE_OK;
    }
  );
}

void AirConditioner::m_getCapabilities() {
  GetCapabilitiesData data{};
  this->m_autoconfStatus = AUTOCONF_PROGRESS;
  LOG_D(TAG, "Enqueuing a priority GET_CAPABILITIES(0xB5) request...");
  this->m_queueRequest(FrameType::DEVICE_QUERY, std::move(data),
    // onData
    [this](FrameData data) -> ResponseStatus {
      if (!data.hasID(0xB5))
        return ResponseStatus::RESPONSE_WRONG;
      if (this->m_capabilities.read(data)) {
        GetCapabilitiesSecondData data{};
        this->m_sendFrame(FrameType::DEVICE_QUERY, data);
        return ResponseStatus::RESPONSE_PARTIAL;
      }
      return ResponseStatus::RESPONSE_OK;
    },
    // onSuccess
    [this]() {
      this->m_autoconfStatus = AUTOCONF_OK;
    },
    // onError
    [this]() {
      LOG_W(TAG, "Failed to get 0xB5 capabilities report.");
      this->m_autoconfStatus = AUTOCONF_ERROR;
    }
  );
}

void AirConditioner::m_getStatus() {
  QueryStateData data{};
  LOG_D(TAG, "Enqueuing a GET_STATUS(0x41) request...");
  this->m_queueRequest(FrameType::DEVICE_QUERY, std::move(data),
    // onData
    std::bind(&AirConditioner::m_readStatus, this, std::placeholders::_1)
  );
}

void AirConditioner::m_displayToggle() {
  DisplayToggleData data{};
  LOG_D(TAG, "Enqueuing a priority TOGGLE_LIGHT(0x41) request...");
  this->m_queueRequest(FrameType::DEVICE_QUERY, std::move(data),
    // onData
    std::bind(&AirConditioner::m_readStatus, this, std::placeholders::_1)
  );
}

void AirConditioner::setFollowMeTemp(float temp) {
  if (!std::isfinite(temp)) {
    LOG_W(TAG, "Follow Me temperature is not a number, not sent.");
    return;
  }
  // Encode first (celsius * 2 + 50), then check the byte. The pre-clamp only keeps lround() away from
  // huge values; anything outside it is out of range after encoding anyway.
  const long value = std::lround(std::fmax(-1000.0F, std::fmin(temp, 1000.0F)) * 2.0F) + 50;
  // 0xFF is not a temperature: the appliance ignores it (keeps the previous value).
  if (value < 0x00 || value > 0xFE) {
    LOG_W(TAG, "Follow Me temperature out of range, not sent.");
    return;
  }
  FollowMeData data(static_cast<uint8_t>(value), this->m_beeper);
  LOG_D(TAG, "Enqueuing a FOLLOW_ME(0x41) request...");
  this->m_queueRequest(FrameType::DEVICE_QUERY, std::move(data),
    // onData
    std::bind(&AirConditioner::m_readStatus, this, std::placeholders::_1)
  );
}

template<typename T>
void setProperty(T &property, const T &value, bool &update) {
  if (property != value) {
    property = value;
    update = true;
  }
}

ResponseStatus AirConditioner::m_readStatus(FrameData data) {
  if (!data.hasStatus())
    return ResponseStatus::RESPONSE_WRONG;
  LOG_D(TAG, "New status data received. Parsing...");
  bool hasUpdate = false;
  // Do not decode the trailing integrity byte as an optional status field.
  const StatusData newStatus(FrameData(data.data(), data.size() - 1));
  this->m_status.copyStatus(newStatus);
  if (this->m_mode != newStatus.getMode()) {
    hasUpdate = true;
    this->m_mode = newStatus.getMode();
    if (newStatus.getMode() == Mode::MODE_OFF)
      this->m_lastPreset = this->m_preset;
  }
  setProperty(this->m_light, newStatus.getLight(), hasUpdate);
  setProperty(this->m_preset, newStatus.getPreset(), hasUpdate);
  setProperty(this->m_fanMode, newStatus.getFanMode(), hasUpdate);
  setProperty(this->m_swingMode, newStatus.getSwingMode(), hasUpdate);
  setProperty(this->m_targetTemp, newStatus.getTargetTemp(), hasUpdate);
  setProperty(this->m_indoorTemp, newStatus.getIndoorTemp(), hasUpdate);
  setProperty(this->m_outdoorTemp, newStatus.getOutdoorTemp(), hasUpdate);
  setProperty(this->m_indoorHumidity, newStatus.getHumiditySetpoint(), hasUpdate);
  if (hasUpdate)
    this->sendUpdate();
  return ResponseStatus::RESPONSE_OK;
}

}  // namespace ac
}  // namespace midea
}  // namespace dudanov

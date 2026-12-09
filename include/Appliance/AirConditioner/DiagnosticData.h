#pragma once
#include "Frame/FrameData.h"
#include <cmath>

namespace dudanov {
namespace midea {
namespace ac {

enum DiagnosticField : uint8_t {
  COMPRESSOR_FREQUENCY,
  TARGET_COMPRESSOR_FREQUENCY,
  COMPRESSOR_CURRENT,
  COMPRESSOR_VOLTAGE,
  INDOOR_AMBIENT_TEMPERATURE,
  INDOOR_COIL_TEMPERATURE,
  OUTDOOR_COIL_TEMPERATURE,
  OUTDOOR_AMBIENT_TEMPERATURE,
  DISCHARGE_TEMPERATURE,
  TARGET_INDOOR_FAN_SPEED,
  INDOOR_FAN_SPEED,
  OUTDOOR_FAN_SPEED,
  DIAGNOSTIC_FIELD_COUNT
};

inline uint8_t diagnosticGroup(DiagnosticField field) {
  return field <= DISCHARGE_TEMPERATURE ? 1 :
         field <= INDOOR_FAN_SPEED ? 2 : 3;
}

struct DiagnosticReadings {
  float values[DIAGNOSTIC_FIELD_COUNT];
  DiagnosticReadings() {
    for (float &value : values) value = NAN;
  }

  // Group layout reference: midea-local, AC XC1MessageBody (88a0b0b).
  // https://github.com/midea-lan/midea-local/blob/88a0b0b79e8e90e1c68f7c4401550f48ab039ba8/midealocal/devices/ac/message.py
  static bool decode(uint8_t group, const FrameData &frame, DiagnosticReadings &out) {
    const uint8_t minimum = group == 1 ? 16 : group == 2 ? 10 : group == 3 ? 12 : 0;
    if (!minimum || frame.size() < minimum || !frame.hasValidCRC())
      return false;
    const auto *p = frame.data();
    if (p[0] != 0xC1 || p[1] != 0x21 || p[2] != 0x01 ||
        (p[3] != (0x40 | group) && !(group == 3 && p[3] == 0x03)))
      return false;
    out = DiagnosticReadings{};
    if (group == 1) {
      out.values[COMPRESSOR_FREQUENCY] = p[4];
      out.values[TARGET_COMPRESSOR_FREQUENCY] = p[5];
      out.values[COMPRESSOR_CURRENT] = p[7];
      out.values[COMPRESSOR_VOLTAGE] = p[8];
      out.values[INDOOR_AMBIENT_TEMPERATURE] = (int(p[10]) - 30) / 2.0f;
      out.values[INDOOR_COIL_TEMPERATURE] = (int(p[11]) - 30) / 2.0f;
      out.values[OUTDOOR_COIL_TEMPERATURE] = (int(p[12]) - 50) / 2.0f;
      out.values[OUTDOOR_AMBIENT_TEMPERATURE] = (int(p[13]) - 50) / 2.0f;
      out.values[DISCHARGE_TEMPERATURE] = p[14];
    } else if (group == 2) {
      out.values[TARGET_INDOOR_FAN_SPEED] = 8.0f * p[4];
      out.values[INDOOR_FAN_SPEED] = 8.0f * p[5];
    } else {
      out.values[OUTDOOR_FAN_SPEED] = 8.0f * p[10];
    }
    return true;
  }
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov

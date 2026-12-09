# MideaUART

Arduino and ESPHome library for controlling Midea-compatible air conditioners over UART (9600 8N1).

Community fork of [dudanov/MideaUART](https://github.com/dudanov/MideaUART). Thanks to Sergey Dudanov and the original contributors for their work on the library and protocol.

## Supported brands

- Midea
- Electrolux
- Qlima
- Artel
- Carrier
- Comfee
- Inventor
- Dimstal / Simando
- Durastar

Compatible models and available features vary by appliance. Group 7 compressor power has been tested on Durastar DRAW12F1B and reported working on Carrier 40MPHAQ09XA3, both using the SMLIGHT SLWF-01Pro. Group 1–3 diagnostic replies have been captured from the Durastar.

## Changes from upstream

- ESPHome external component for ESP8266 and ESP32 (Arduino and ESP-IDF on ESP32).
- Group 7 compressor power and Group 1–3 diagnostic sensors.
- Selectable Group 4 power encoding (BCD or binary).
- UART Follow Me and selectable UART/IR display control.
- Improved UART frame recovery, response validation and capability parsing.
- Queued climate controls and a fix for switching off while in Sleep mode.
- Display state getter in the Arduino library.
- Automated protocol regression tests and firmware build checks.

See [upstream contributions](docs/INTEGRATION.md) for individual PRs and authors.

## ESPHome

```yaml
external_components:
  - source: github://76cb/MideaUART@main
    components: [midea]
```

The standard [ESPHome Midea configuration](https://esphome.io/components/climate/midea/) applies. Add optional sensors under the Midea climate configuration:

```yaml
climate:
  - platform: midea
    name: Air Conditioner
    id: midea_ac
    power_format: BCD
    display_control: AUTO
    compressor_power:
      name: Compressor Power
    compressor_frequency:
      name: Compressor Frequency
    compressor_running:
      name: Compressor Running
    indoor_coil_temperature:
      name: Indoor Coil Temperature
    indoor_fan_speed:
      name: Indoor Fan Speed
```

### Sensors

Each option accepts the standard ESPHome sensor configuration, including `name`, `id` and filters. `compressor_running` is a binary sensor.

| Option | Unit | Source |
| --- | --- | --- |
| `outdoor_temperature` | °C | Standard status |
| `humidity_setpoint` | % | Standard status humidity field; not measured relative humidity |
| `power_usage` | W | Group 4 |
| `compressor_power` | W | Group 7 |
| `compressor_frequency` | Hz | Group 1 |
| `target_compressor_frequency` | Hz | Group 1 |
| `compressor_current` | A | Group 1 |
| `compressor_voltage` | V | Group 1 |
| `compressor_running` | On/Off | Group 1, frequency > 0 |
| `indoor_ambient_temperature` | °C | Group 1, T1 |
| `indoor_coil_temperature` | °C | Group 1, T2 |
| `outdoor_coil_temperature` | °C | Group 1, T3 |
| `outdoor_ambient_temperature` | °C | Group 1, T4 |
| `discharge_temperature` | °C | Group 1, TP |
| `target_indoor_fan_speed` | rpm | Group 2 |
| `indoor_fan_speed` | rpm | Group 2 |
| `outdoor_fan_speed` | rpm | Group 3 |

Groups 1–3 are queried only when their sensors are configured. Polling rotates through enabled groups at 10-second intervals (approximately 30 seconds per group with all three enabled). Invalid or stale readings are cleared, and a group is paused for five minutes after three failed queries.

Group 7 is polled separately every 30 seconds when configured. Available measurements depend on the appliance; current and voltage are reported outdoor-unit values and are not independently calibrated. Fan speed scaling and the meaning of Group 3 speed may vary by model. Compressor power is not necessarily whole-unit electrical consumption. Native cumulative energy and measured indoor humidity are not currently exposed.

### Additional configuration

| Option | Description |
| --- | --- |
| `power_format` | Group 4 power decoding: `BCD` (default) or `BINARY`. |
| `display_control` | `AUTO` (default), `UART` or `IR`. IR requires a remote transmitter. |

### UART Follow Me

Use an external room temperature as the appliance's temperature input. Repeat the action periodically while enabled; the timeout depends on the appliance.

```yaml
midea_ac.follow_me_uart:
  id: midea_ac
  temperature: 22 °C
```

### Diagnostic queries

Request a diagnostic group manually for protocol troubleshooting. Supported group numbers are 0, 1, 2, 3 and 5. Raw replies are visible with DEBUG logging.

```yaml
midea_ac.query_diagnostic_group:
  id: midea_ac
  group: 1
```

For reproducible builds, replace `main` in the external component source with a commit SHA.

## Arduino usage

1. Create appliance instance of `dudanov::midea::ac::AirConditioner`.
2. Set serial stream interface and communication mode to `9600 8N1`.
3. Add `setup()` and `loop()` methods to the same-named global functions of the project.
4. Control device via `void control(const Control &control)` with optional parameters.
5. You may optionally add your callback function for receive state changes notifications.

```cpp
#include <Arduino.h>
#include <Appliance/AirConditioner/AirConditioner.h>

using namespace dudanov::midea::ac;

AirConditioner ac;

// Example how can change work mode easily
static inline void switchMode(Mode mode) {
  Control control;
  control.mode = mode;
  ac.control(control);
}

// Example how can change mode and temp in same time
static inline void changeState(Mode mode, float targetTemp) {
  Control control;
  control.mode = mode;
  control.targetTemp = targetTemp;
  ac.control(control);
}

// Example how can change power state
static inline void setPowerState(bool state) {
  ac.setPowerState(state);
}

// Example how can change mode to AUTO and set target temp to 25C
static inline void changeAuto25() {
  Control control;
  control.mode = Mode::MODE_AUTO;
  control.targetTemp = 25.0f;
  ac.control(control);
}

// Here you may get new properties states
void onStateChange() {
  ac.getTargetTemp();
  ac.getIndoorTemp();
  ac.getMode();
  ac.getPreset();
  ac.getSwingMode();
  ac.getFanMode();
}

void setup() {
  Serial.begin(9600);     // set serial baudrate to 9600 8N1
  ac.setStream(&Serial);  // set stream serial interface
  ac.addOnStateCallback(onStateChange); // add callback
  ac.setup();
}

void loop() {
  ac.loop();
}
```

## Credits

- [Sergey Dudanov](https://github.com/dudanov) — original MideaUART library.
- [Mac Zhou](https://github.com/mac-zhou/midea-msmart), [Rene Klootwijk](https://github.com/reneklootwijk/midea-uart), [NeoAcheron](https://github.com/NeoAcheron/midea-ac-py) — UART protocol research and implementations.

Upstream contributions incorporated in this fork: [#50](https://github.com/dudanov/MideaUART/pull/50), [#51](https://github.com/dudanov/MideaUART/pull/51), [#52](https://github.com/dudanov/MideaUART/pull/52), [#56](https://github.com/dudanov/MideaUART/pull/56), [#58](https://github.com/dudanov/MideaUART/pull/58), [#59](https://github.com/dudanov/MideaUART/pull/59), [#60](https://github.com/dudanov/MideaUART/pull/60), [#61](https://github.com/dudanov/MideaUART/pull/61). Group 7 ESPHome support is based on [ESPHome #20156](https://github.com/esphome/esphome/pull/20156).

Diagnostic group mappings reference [midea-local](https://github.com/midea-lan/midea-local) and [msmart-ng #278](https://github.com/mill1000/midea-msmart/pull/278).

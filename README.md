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

Compatible models and available features vary by appliance. Tested models for Group 7 compressor power include Durastar DRAW12F1B and Carrier 40MPHAQ09XA3, both using the SMLIGHT SLWF-01Pro.

## ESPHome

Add the external component to your ESPHome configuration:

```yaml
external_components:
  - source: github://76cb/MideaUART@main
    components: [midea]
```

The standard [ESPHome Midea configuration](https://esphome.io/components/climate/midea/) applies. Additional options:

```yaml
climate:
  - platform: midea
    name: Air Conditioner
    id: midea_ac
    power_format: BCD
    compressor_power:
      name: Compressor Power
```

| Option | Description |
| --- | --- |
| `compressor_power` | Optional Group 7 power sensor (W). |
| `power_format` | Group 4 power encoding: `BCD` (default) or `BINARY`. |

UART Follow Me action:

```yaml
midea_ac.follow_me_uart:
  id: midea_ac
  temperature: 22 °C
```

Compressor power and UART Follow Me require appliance support. Compressor power is not necessarily total electrical consumption. For reproducible builds, replace `main` with a commit SHA.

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

See the [contribution credits](docs/INTEGRATION.md) for individual authors.

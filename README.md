# MideaUART — Community Fork

A community-maintained fork of [Sergey Dudanov's MideaUART](https://github.com/dudanov/MideaUART), a library for controlling Midea and compatible home appliances using the UART protocol.

This independent fork aims to continue development of the original library by integrating community contributions, improving protocol robustness and expanding telemetry and ESPHome compatibility. It is not an official successor or a statement about the original project's maintenance status.

Thank you to Sergey Dudanov for creating and sharing MideaUART, and to everyone who has contributed fixes, protocol research, hardware testing and documentation. The original implementation and contributor history are preserved.

Control is possible with a compatible UART dongle, such as a SMLIGHT SLWF-01Pro, or a suitable DIY adapter.

A far from complete list of supported brands:
1. [Midea](https://www.midea.com/)
2. [Electrolux](https://www.electrolux.ru/)
3. [Qlima](https://www.qlima.com/)
4. [Artel](https://www.artelgroup.com/)
5. [Carrier](https://www.carrier.com/)
6. [Comfee](http://www.comfee-russia.ru/)
7. [Inventor](https://www.inventorairconditioner.com/)
8. [Dimstal/Simando](https://www.simando24.de/)
9. Durastar (DRAW12F1B — confirmed on hardware; see below)

## Hardware compatibility

The brand list above is inherited from upstream, with Durastar added based on direct testing. Optional features vary by model.

| Brand / model | Controller | Confirmed functionality | Limitations |
| --- | --- | --- | --- |
| Durastar DRAW12F1B | SMLIGHT SLWF-01Pro (ESP8266), ESPHome 2026.11.2 | Climate control/status, outdoor temperature, Group 7 (`0x47`) compressor power (2 W and 141 W observed) | Group 4 power reports 0 W; native cumulative energy and measurement accuracy not yet verified |
| Carrier 40MPHAQ09XA3 | SMLIGHT SLWF-01Pro (ESP8266) | Group 7 compressor power, reported in [upstream PR #51](https://github.com/dudanov/MideaUART/pull/51) | Contributor-reported testing; not independently retested by this fork |

Durastar Group 7 was tested on December 9, 2026 using [fork commit e6aadb7](https://github.com/76cb/MideaUART/commit/e6aadb7ecc6e01cf5b68b557116aa064769e0b9a). ESPHome compilation and OTA installation succeeded; connectivity recovered after a temporary startup timeout. Long-term stability remains to be verified. Compressor power is not necessarily total appliance electrical consumption.

## ESPHome integration (experimental)

An optional external component is available on the hardware-tested [revision of this fork](https://github.com/76cb/MideaUART/tree/e6aadb7ecc6e01cf5b68b557116aa064769e0b9a/components/midea). Pin a tested commit rather than a moving development branch. Existing `power_usage` remains separate from the opt-in `compressor_power` sensor.

```yaml
external_components:
  - source: github://76cb/MideaUART@e6aadb7ecc6e01cf5b68b557116aa064769e0b9a
    components: [midea]
    refresh: never
```

Add the following to the existing `platform: midea` climate entry:

```yaml
compressor_power:
  name: Compressor Power
```

See [development pull requests](https://github.com/76cb/MideaUART/pulls) for the status of additional improvements. Integration-branch changes are experimental pending combined validation.

## Contributing

Bug reports, sanitized UART captures, device compatibility reports, documentation and pull requests are welcome. Include the exact appliance model, controller, firmware revision and observed behavior. Keep unsupported features optional and preserve backward compatibility wherever possible. Avoid sharing credentials, API keys or device identifiers.

## Using
It's simple.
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

// Example how can report the room temperature from an external sensor ("Follow Me").
// The appliance falls back to its own sensor after ~7 minutes, so repeat this periodically.
static inline void reportRoomTemp(float celsius) {
  ac.setFollowMeTemp(celsius);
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

## Acknowledgments

Special thanks to [Sergey Dudanov](https://github.com/dudanov) for creating MideaUART and maintaining the original project. The upstream project also credits the following contributors for reverse engineering the UART protocol and sharing source code:

* [Mac Zhou](https://github.com/mac-zhou/midea-msmart)
* [Rene Klootwijk](https://github.com/reneklootwijk/midea-uart)
* [NeoAcheron](https://github.com/NeoAcheron/midea-ac-py)

### Community contributions

- [aalkon](https://github.com/aalkon): Group 7 compressor power ([upstream #51](https://github.com/dudanov/MideaUART/pull/51)) and corresponding ESPHome work ([ESPHome #20156](https://github.com/esphome/esphome/pull/20156)).
- [maxd2s](https://github.com/maxd2s): UART frame receiver resynchronization ([upstream #58](https://github.com/dudanov/MideaUART/pull/58)).
- [salaman](https://github.com/salaman): Sleep-off transition fix ([upstream #59](https://github.com/dudanov/MideaUART/pull/59)).
- [maiksprenger](https://github.com/maiksprenger): UART Follow Me temperature reporting ([upstream #60](https://github.com/dudanov/MideaUART/pull/60)).
- [aalkon](https://github.com/aalkon): C0 payload integrity validation ([upstream #50](https://github.com/dudanov/MideaUART/pull/50)).
- [gcormier](https://github.com/gcormier): robustness and control queue improvements ([upstream #61](https://github.com/dudanov/MideaUART/pull/61)); adapted to retain Group 7 matching and validated status payloads.
- [ketanc1011](https://github.com/ketanc1011): configurable BCD/binary power decoding ([upstream #56](https://github.com/dudanov/MideaUART/pull/56)).
- [pomeloy](https://github.com/pomeloy): display status feedback ([upstream #52](https://github.com/dudanov/MideaUART/pull/52)), building on [rrelande's earlier work](https://github.com/dudanov/MideaUART/pull/7).

Additional contributors are credited in the Git history and linked pull requests. The improvements above are being integrated and tested in development branches; they are not all part of a stable release.

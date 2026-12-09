# Experimental ESPHome Midea component

Based on ESPHome 2026.11.2 (https://github.com/esphome/esphome/tree/2026.11.2/esphome/components/midea). Group 7 support adapted from aalkon's ESPHome PR #20156 (https://github.com/esphome/esphome/pull/20156) and MideaUART PR #51 (https://github.com/dudanov/MideaUART/pull/51). See LICENSE for the ESPHome license. Original authors retain credit.

This component is experimental; compilation and Durastar hardware compatibility have not yet been verified. Group 7 polling is opt-in. The library dependency is pinned to the original Group 7 implementation in this fork.

```yaml
external_components:
  - source: github://76cb/MideaUART@test/group7-power
    components: [midea]
    refresh: never

# Add under your existing climate: platform: midea entry:
# compressor_power:
#   name: Compressor Power
```

# Integration branch: upstream contributions

This branch is experimental. It combines the hardware-tested Group 7 work with the following upstream changes. It is not a stable release.

| Upstream PR | Contribution | Credit |
| --- | --- | --- |
| [#51](https://github.com/dudanov/MideaUART/pull/51) | Group 7 compressor power | aalkon |
| [#58](https://github.com/dudanov/MideaUART/pull/58) | UART frame recovery | maxd2s |
| [#59](https://github.com/dudanov/MideaUART/pull/59) | Sleep-off transition fix | salaman |
| [#60](https://github.com/dudanov/MideaUART/pull/60) | UART Follow Me | maiksprenger |
| [#50](https://github.com/dudanov/MideaUART/pull/50) | C0 integrity checks (adapted) | aalkon |
| [#61](https://github.com/dudanov/MideaUART/pull/61) | Robustness and queued controls (adapted) | gcormier |
| [#56](https://github.com/dudanov/MideaUART/pull/56) | BCD/binary power format (adapted) | ketanc1011 |
| [#52](https://github.com/dudanov/MideaUART/pull/52) | Display light feedback, library API (adapted) | pomeloy, building on rrelande's earlier [#7](https://github.com/dudanov/MideaUART/pull/7) |

Special thanks to Sergey Dudanov and the original project contributors.

## New optional ESPHome features

Within the Midea climate configuration, `power_format: BINARY` selects binary decoding for Group 4 power. The default is BCD. Group 7 decoding is unchanged.

The `midea_ac.follow_me_uart` action accepts `temperature` in Celsius and uses the UART Follow Me command. It is separate from the existing IR action. Repeat at suitable intervals; the appliance may revert to its own sensor after approximately seven minutes. Supported models differ.

The combined branch needs CI and real hardware regression tests before release. Cumulative energy decoding remains deferred because the observed raw field does not establish a reliable unit or encoding. No private device credentials are included in test configurations.

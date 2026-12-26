# Controller architecture and integration

[Matrix](README.md) · [Pin declarations](pins.csv) · [Board data](boards.csv)

[Phase 2 evidence](phase2.md) confirms V2.4 on the Alpha 4 FCC sample. Alpha3 below is a source target. The Alpha 3 FCC sample shows V2.3.

## Identify the host first

On the original Pi design the host talks to the LCD and motion electronics separately. On older separate-radio machines the ESP12F belongs to the ESP8266 family. The proposed OctoPrint path uses a Pi as another host. Establish which host owns serial transmission at any time. A touch panel or a VET6 suffix cannot resolve that question.

On the [documented smart display unit](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md), the CH340 reaches the ESP32-WROOM-32 series display on PCB C-00072-X-X-15. Another UART reaches the HC32F460. The 4 MiB external flash measurement is for that display. Alpha Link replaces display software only. The HC32 settings report cannot restore a controller.

## Marlin source map

The following paths refer to [official commit 4fd4fb4910](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/4fd4fb4910e10f4ccf9f7b471602c0910441fc75). The three named [builds](builds.md) compiled. Pin assignments below come from source and have no hardware validation.

| Named environment | Base in ini/hc32.ini | Configuration.h selector | M10002 version / build | X step / temperature / heater |
|---|---|---|---|---|
| Alpha3 | HC32F460C_ASD_HC_V1_5 | ENV_ALPHA3 | 1.0.1 / 10 | PC6 / PA0 / PC9 |
| Alpha4 | HC32F460C_ASD_HC_V2_4 | ENV_ALPHA4 | 1.0.0 / 221 | PC6 / PA0 / PC9 |
| No named product found | HC32F460C_ASD_HC_V4_0 | board definition only | unknown | PC6 / PA0 / PC9 |
| Charlie | HC32F460C_ASD_HC_V4_1 | ENV_CHARLIE | 1.0.0 / 101 | PA10 / PA4 / PA9 |

The named environments in platformio.ini set product macros. Without one, the configuration has a RAMPS fallback. The older alpha3 branch instead selects V1.5 directly. The bugfix-2.1.x branch defaults to mega2560. A branch name does not select the build, as CharlieSettings illustrates with its Alpha3 default.

The dispatch table in Marlin/src/pins/pins.h selects headers in hc32f4. The raw inventory includes conditional, alternative and dummy symbols. Inspect guards before interpreting any line. V2.4 requires Z_PROBE_CS1237 and uses a placeholder probe pin. V1.5 defaults Z_MIN_PROBE_PIN to -1. The V4.1 environment has a stale V4.0 comment in ini/hc32.ini. Its environment name, header and product macro agree on V4.1. HC32F460C is the build family, with HC32F460KCTA noted in comments. No package marking was verified on a retail board.

The four base definitions specify offset 0x6000. This is insufficient to reconstruct a bootloader. buildroot/share/PlatformIO/scripts/hc32fpu.py is build support. Alpha4 has an additional tools/generate_hash.py post-step. The config directory contains a README at this revision. Preserve these dependencies when comparing future builds.

## Host protocol

- Marlin/Configuration.h selects serial port 1 and 250000 baud. The V2.4 PlatformIO monitor setting of 115200 serves a different purpose. Configuration_adv.h enables EMERGENCY_PARSER and ADVANCED_OK.
- Marlin/src/gcode/toybox/M10002.cpp reports identity from build_numbers.h. M10003 signals filament_out when sensor support is enabled. M10010 through M10012 concern the Alpha4 CS1237 path. M10013 is conditional probe compensation. M10014 is a sensor fault test hook.
- Marlin/src/feature/e_parser.cpp handles M10004 cancel and M10005 pause separately from the normal dispatcher. feature/toybox/fast_commands.cpp coordinates queue clearing and reports the resume boundary. An acknowledgment alone cannot establish that motion stopped or heaters shut down.
- gcode/host/M110.cpp handles the current line number and optional modulus. Compare commits ff050e3e4c and bb79b252ef. gcode/queue.cpp wraps the next expected number and resend requests. A host test should distinguish received, queued, executed and interrupted lines.

## Local management options

Keep [OctoPrint](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) tied to the separate-radio layout. For smart displays, start with an offline parser for existing logs and compare version-specific behavior. The [SKR Pico conversion](../../readme.md) offers a separate Klipper host path. Moonraker integration belongs on a compatible Klipper host once the conversion and safety controls are validated. No stock Toybox Moonraker endpoint or stock HC32 Klipper port was established.

Retail Luna uses Toybox-managed software on modified Anycubic hardware. The [Rinkhals project](https://github.com/rinkhals-community/Rinkhals/tree/257d3f6eec77e84a99b07a327b0cebfe5721ed86) describes KX as K4 with a C++ Klipper implementation. That lineage does not establish a standard host API. Preserve the vendor update path.

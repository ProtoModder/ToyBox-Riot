# Toybox Riot Mod / Software

[Project home](../README.md) · [Printable parts](../3D%20Models/README.md) · [Firmware notes](https://github.com/ProtoModder/Project-I.M.P/wiki/firmware%E2%80%90guides)

## Factory board

The [OctoPrint guide](https://github.com/ProtoModder/Project-I.M.P/wiki/Toybox-Alpha-Jail-Break-Mod) describes the experimental Pi Zero 2 adapter. The [OrcaSlicer start](OrcaSlicer%20Gcode/Start%20Gcode.txt) and [end](OrcaSlicer%20Gcode/End%20Gcode.txt) snippets are not a full machine profile. Check coordinates, homing and temperatures against your machine before running any G-code.

## SKR Pico conversion

The [Klipper example](Klipper%20Config/printer.cfg) is for a replacement BIGTREETECH SKR Pico V1.0, **not the factory controller**.

- The header describes USB communication, but the active MCU path is `/dev/ttyAMA0` (UART). Match the firmware transport, wiring and host device. Copying a UF2 over USB is separate from the connection Klipper uses while printing.
- The example includes `mainsail.cfg` and `macros.cfg`. Neither file ships here. Supply and review the matching files on your host before starting Klipper.
- Check thermistor readings at room temperature, pin assignments, endstop states and motion limits before enabling heat or homing. Follow [Klipper’s configuration checks](https://www.klipper3d.org/Config_checks.html).

## Board research

[OEM hardware references](OEM%20Hardware%20Resource%20Repos/) include MKS material and tuorum’s Marlin work. The [bundled Marlin notes](OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) report testing on a GD32F303VET6. That does not establish compatibility with an STM32F303VET6. Identify the exact board and establish a recovery path before considering a flash.

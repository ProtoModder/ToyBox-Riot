# ToyBox-Riot / Software

[Project home](../README.md) · [Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Printable parts](../3D%20Models/README.md)

## SKR Pico conversion

`02 / Klipper` · The original build replaced the factory controller and used a Raspberry Pi Zero 2 as the host. Keeping the factory board? [Skip to the Jailbreak notes](#factory-board).

The [Klipper example](Klipper%20Config/printer.cfg) is for a replacement BIGTREETECH SKR Pico V1.0, **not the factory controller**.

- The header describes USB communication, but the active MCU path is `/dev/ttyAMA0` (UART). Match the firmware transport, wiring and host device. Copying a UF2 over USB is separate from the connection Klipper uses while printing.
- The example includes `mainsail.cfg` and `macros.cfg`. Neither file ships here. Supply and review the matching files on your host before starting Klipper.
- Check thermistor readings at room temperature, pin assignments, endstop states and motion limits before enabling heat or homing. Follow [Klipper’s configuration checks](https://www.klipper3d.org/Config_checks.html).

## Factory board

### [01 / Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod)

**No printer firmware changes required.** OctoPrint runs on a Raspberry Pi alongside the original controller. Write OctoPi only to the Pi’s microSD card. The Pi Zero 2 adapter is experimental. Never let two hosts drive the printer at once.

[Watch ProtoModder’s original Jailbreak build](https://www.youtube.com/shorts/6WdmfVNmp5U) · [Download the 22-second demo](../docs/jailbreak/original-jailbreak.mp4?raw=true) (silent MP4). The video shows the Pi under the display and OctoPrint tracking a 3DBenchy print.

ProtoModder confirmed the filmed build has a **VET6 motion controller and a separate ESP8266 Wi-Fi module**. Look for a basic LCD and compare the [Gen 1 layout](OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#gen-1). The VET6 suffix alone does not identify the exact chip. The mod is expected to work with GD32F303VET6 and STM32F303VET6 boards in this layout. Testing on both chips remains unconfirmed. Do not assume their firmware is interchangeable.

<a name="03--smart-lcd-firmware"></a>
<a name="alpha-link"></a>

### [03 / Alpha Link](Alpha%20Link/README.md)

The test printer used an ESP32-WROOM-32-series module on touchscreen PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. Alpha Link runs on the ESP32. The HC32F460 kept its factory firmware. Compare the [hardware guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) with the [stock applications and controller records](OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md).

**[Alpha Link 0.9.9](Alpha%20Link/versions/0.9.9/README.md)** adds Live Tune, one-time layer actions and four routine templates. The panel starts the reviewed job and confirms macro steps. The paired Bridge can request changes to an eligible print. [Compare the eight new snapshots](Alpha%20Link/README.md#whats-new).

> **Research only.** All [28 snapshots](Alpha%20Link/README.md#version-archive) were built with AI assistance. No public loader is available. Do not flash. The 0.9.9 hardware check covered cold operation. Heating, motion and tuning during a print remain unverified on this build. [Earlier shutdown investigation](Alpha%20Link/incident.md)

[![Riot dashboard with the simulated cube at layer 63 of 150, a temperature trace and sample files](Alpha%20Link/versions/0.9.9/media/bridge/dashboard.png)](Alpha%20Link/versions/0.9.9/media/README.md)

| Printer home | Print status | Tune draft |
|:---:|:---:|:---:|
| [![ToyBox-Riot home screen](Alpha%20Link/versions/0.9.9/media/panel/home.png)](Alpha%20Link/versions/0.9.9/media/panel/home.png) | [![Simulated print at 42 percent](Alpha%20Link/versions/0.9.9/media/panel/print.png)](Alpha%20Link/versions/0.9.9/media/panel/print.png) | [![Draft pause after layer 75](Alpha%20Link/versions/0.9.9/media/panel/tune.png)](Alpha%20Link/versions/0.9.9/media/panel/tune.png) |

*Offline Bridge and touchscreen simulations in ToyBox-Riot, theme #50.* [Full gallery](Alpha%20Link/versions/0.9.9/media/README.md) · [Mobile layout](Alpha%20Link/versions/0.9.9/media/bridge/mobile.png) · [Bridge source](Alpha%20Link/versions/0.9.9/source/Bridge/)

**The Bridge is optional for direct uploads.** The Alpha Moon preset sends the file to the ESP32 when the SD card is ready. The laptop library and dashboard still need the Bridge. Uploading does not start a print.

[Three upload diagrams](Alpha%20Link/moonraker.md#how-the-transfer-path-changed) · [OrcaSlicer presets](Alpha%20Link/moonraker.md#which-connection-does-what) · [Live status and tuning](Alpha%20Link/moonraker.md#live-status-and-tuning)

**[Emulator research](Alpha%20Link/emulators.md)** · We built a local service emulator and a virtual printer. Pending legal review and technical testing, we may explore a choice between **Toybox Cloud** and **Local Service**. Version 0.9.9 has no source selector.

## OrcaSlicer

The [start G-code](OrcaSlicer%20Gcode/Start%20Gcode.txt) and [end G-code](OrcaSlicer%20Gcode/End%20Gcode.txt) are snippets, not a full machine profile. Check coordinates, homing and temperatures against your machine before running any G-code.

## Board research

[Compare controller layouts](OEM%20Hardware%20Resource%20Repos/README.md) before consulting a firmware reference.

- **Original Raspberry Pi host.** The [SD export review](OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) identifies separate motion and display ports. The [Alpha Link comparison](Alpha%20Link/cancel-review.md) traces what happened after a cancellation request.
- **Separate ESP12F and microSD board.** [Tuorum’s research](OEM%20Hardware%20Resource%20Repos/Tuorum/README.md) maps the controller, radio, raw print cache and fan photographs. The [full upstream index](OEM%20Hardware%20Resource%20Repos/Tuorum/files.md) links the firmware artifacts, sample job and Kiri:Moto profile.
- **Replacement Robin Nano.** [Compare the legacy text and both Marlin branches](OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md). The configurations disagree on dimensions, steps and serial speed. The board ID and serial connection matter.
- **ESP32 display and HC32F460.** [Factory extracts](OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) and [Alpha Link logs](Alpha%20Link/README.md) describe a different hardware path.

The [bundled collection](OEM%20Hardware%20Resource%20Repos/Tuorum/files.md) includes 21 original files in Git clones and ZIP downloads. It also includes a [redacted ESP12F research copy](OEM%20Hardware%20Resource%20Repos/Tuorum/redacted/README.md). Never flash this partial image. [Verify the files offline](OEM%20Hardware%20Resource%20Repos/Tuorum/README.md#verify-the-bundled-files).

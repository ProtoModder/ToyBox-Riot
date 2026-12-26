# <a name="toybox-riot"></a>![ToyBox-Riot](docs/riot.svg "Proto, ProtoModder’s rabbit avatar")

**You bought the printer. You should own it.**\
ToyBox-Riot: mods and guides for Toybox printers.

<a name="identify-your-hardware"></a>

## Which controller do you have?

**[Toybox Alpha 1 hardware generation guide](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md)** · Compare Beta, Gen 1, Gen 1.5 and Gen 2 by the underside grille, mounting holes and controller boards. All four belong to the Alpha 1 family.

| Gen 1 pattern · Four screws | Gen 1.5 pattern · Four empty holes |
|:---:|:---:|
| [<img src="docs/alpha-1/gen-1-wide.png" width="300" alt="Four silver screws around the smaller grille on the left">](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides) | [<img src="docs/alpha-1/gen-1-5-wide.png" width="300" alt="Four empty mounting holes around the smaller grille on the left">](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides) |

Look at the **left grille** in each photo. [Compare the close-ups](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides) from the eBay and ShopGoodwill listings, then confirm the boards in your printer.

[Board revisions, manufacturer evidence and firmware](Software/OEM%20Hardware%20Resource%20Repos/Firmware%20research/README.md) · [Four HC32 research builds and source](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1)

**Check the board revision first.** The Alpha 3 FCC sample shows V2.3, while the upstream `Alpha3` build targets V1.5. None of these builds has been tested on a printer.

[Compare the board layouts](Software/OEM%20Hardware%20Resource%20Repos/README.md) · [Controller and ESP12F photos](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/README.md#identify-the-boards) · [Tuorum’s research archive](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/files.md)

Check where the Wi-Fi module sits. Both a front-button printer with a separate radio and the ESP32 display model can have a touchscreen.

**Was a Raspberry Pi already inside?** [Identify the original Pi host](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) before choosing the OctoPrint modification. The original software drives the display separately from the motion controller.

### [01 / Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) <img align="right" src="docs/register.svg" alt="">

**ProtoModder designed and installed the original Jailbreak** on a Toybox Alpha 1 with a **VET6 motion controller and a separate ESP8266 Wi-Fi module**. A Raspberry Pi Zero 2 under the display runs OctoPrint and sends G-code to the factory controller over USB. **No printer firmware changes required.**

| Demo preview | Pi under the display | 3DBenchy at 20% |
|:---:|:---:|:---:|
| [<img src="docs/jailbreak/preview.gif" width="216" alt="Toybox printing, the Pi inside the case and OctoPrint reporting progress">](https://www.youtube.com/shorts/6WdmfVNmp5U) | [<img src="docs/jailbreak/pi-mount.jpg" width="216" alt="Pi Zero 2 on its mount beneath the display">](docs/jailbreak/pi-mount.jpg) | [<img src="docs/jailbreak/octoprint.jpg" width="216" alt="OctoPrint shows 3DBenchy printing at 20% after 9 minutes">](docs/jailbreak/octoprint.jpg) |

[Watch the full 22 seconds on YouTube](https://www.youtube.com/shorts/6WdmfVNmp5U) · [Download the silent MP4](docs/jailbreak/original-jailbreak.mp4?raw=true) · [Read the build guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod)

The front button and separate ESP8266 match the [Gen 1 layout](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#gen-1). Switching between the Toybox controls and OctoPrint still needs testing.

### [02 / Klipper](Software/readme.md) <img align="right" src="docs/register.svg" alt="">

Replace the factory controller with an SKR Pico. The original build used a Pi Zero 2. Check your wiring and tailor the sample configuration before use.

<a name="03--smart-lcd-firmware"></a>
<a name="alpha-link"></a>

### [03 / Alpha Link](Software/Alpha%20Link/README.md) <img align="right" src="docs/register.svg" alt="">

**ESP32 on the touchscreen board and a separate HC32F460 motion controller.** Alpha Link replaces the display software and keeps the factory motion firmware. See the [hardware guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) and [stock applications and controller records](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md).

**[Alpha Link 0.9.1](Software/Alpha%20Link/versions/0.9.1/README.md)** adds a 5 mm lift to Home all. The [Bridge UI](Software/Alpha%20Link/versions/0.9.1/media/README.md) brings the SD library, layer viewer, macro editor and temperature history into one dashboard. Each macro step still needs confirmation on the touchscreen.

> **Research only.** The [20 archived versions](Software/Alpha%20Link/README.md#version-archive) were built and compiled with AI assistance. No public loader is available. Alpha Link is not ready for use. The operator [confirmed that the 0.8.2 heater warning was a false positive](Software/Alpha%20Link/incident.md#operator-confirmed-false-positive).

**The Bridge is optional for direct uploads.** With the Alpha Moon preset and a ready SD card, OrcaSlicer sends the file straight to the ESP32. The printer stores it locally. The laptop library and web dashboard still use the Bridge.

[See the three upload diagrams](Software/Alpha%20Link/moonraker.md#how-the-transfer-path-changed) · [Compare the two OrcaSlicer presets](Software/Alpha%20Link/moonraker.md#which-connection-does-what)

[![Alpha Link Bridge with sample temperature traces, printer status and SD file previews](Software/Alpha%20Link/versions/0.9.1/media/bridge/dashboard.png)](Software/Alpha%20Link/versions/0.9.1/media/README.md)

*Bridge UI with simulated readings and sample files.* [Browse the gallery](Software/Alpha%20Link/versions/0.9.1/media/README.md) · [Read the Bridge source](Software/Alpha%20Link/versions/0.9.1/source/Bridge/)

| Layer viewer | Macro editor |
|---|---|
| ![Spiral vase toolpath with the top layer highlighted](Software/Alpha%20Link/versions/0.9.1/media/bridge/viewer.png) | ![Editor with touchscreen preview and card sync review](Software/Alpha%20Link/versions/0.9.1/media/bridge/editor.png) |

<details>
<summary>See the touchscreen, file library, themes and mobile layout</summary>

| SD library | Theme browser |
|---|---|
| ![Six sample files](Software/Alpha%20Link/versions/0.9.1/media/bridge/library.png) | ![Foundry and other themes](Software/Alpha%20Link/versions/0.9.1/media/bridge/themes.png) |

| Touchscreen macro list · 0.9.0 | Home all · 0.9.1 |
|---|---|
| ![Panel macro menu](Software/Alpha%20Link/versions/0.9.0/media/panel.png) | ![Panel confirmation for the clearance lift](Software/Alpha%20Link/versions/0.9.1/media/panel.png) |

<p align="center"><img src="Software/Alpha%20Link/versions/0.9.1/media/bridge/mobile.png" width="280" alt="Bridge UI at phone width"></p>

</details>

**[Emulator research](Software/Alpha%20Link/emulators.md)** · We built a local service emulator and a virtual printer. Pending legal review and technical testing, we may explore a choice between **Toybox Cloud** and **Local Service**. Version 0.9.1 has no source selector.

### [04 / Printable hardware](3D%20Models/README.md) <img align="right" src="docs/register.svg" alt="">

Find mounts, adapters and spool-holder parts. Check fit and insert style before printing.

[Check the board markings and display layout](https://github.com/ProtoModder/ToyBox-Riot/wiki) before you order parts for the Jailbreak build.

## Before you take it apart

Photograph the connectors, record the board revision and keep the original parts. Disconnect power before changing wiring. Check the [stock slicer settings](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings) and [EEPROM notes](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings) before changing anything you might want back.

A bracket that fits another revision doesn't establish that its wiring or firmware matches. Stock-board Klipper remains experimental. The [Robin Nano comparison](Software/OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) documents three different configurations from replacement-board research.

## From the bench

[Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Build log](https://github.com/ProtoModder/ToyBox-Riot/wiki/Completed%E2%80%90Task) · [Open work](https://github.com/ProtoModder/ToyBox-Riot/wiki/to%E2%80%90do%E2%80%90list) · [Report a problem](https://github.com/ProtoModder/ToyBox-Riot/issues)

If you've tried a part, tell us which printer and board you used, what fit and what needed a file or a drill. [How to contribute](CONTRIBUTING.md).

Independent project by **ProtoModder**, not affiliated with Toybox Labs. Thanks to [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info) for the original research and to the printer modding community. Some early documentation used AI assistance.

[GNU GPL v3](LICENSE). See the original notices in the bundled hardware references for third-party terms.

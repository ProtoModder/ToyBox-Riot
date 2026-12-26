# <a name="toybox-riot"></a>![ToyBox-Riot](docs/riot.svg "Proto, ProtoModder’s rabbit avatar")

**You bought the printer. You should own it.**\
ToyBox-Riot: mods and guides for Toybox printers.

<a name="identify-your-hardware"></a>

## Which controller do you have?

[Board revisions, manufacturer evidence and firmware](Software/OEM%20Hardware%20Resource%20Repos/Firmware%20research/README.md) · [Four HC32 research builds and source](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1)

**Check the board revision first.** The Alpha 3 FCC sample shows V2.3, while the upstream `Alpha3` build targets V1.5. None of these builds has been tested on a printer.

[Compare the board layouts](Software/OEM%20Hardware%20Resource%20Repos/README.md) · [Controller and ESP12F photos](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/README.md#identify-the-boards) · [Tuorum’s research archive](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/files.md)

Check where the Wi-Fi module sits. Both a front-button printer with a separate radio and the ESP32 display model can have a touchscreen.

**Was a Raspberry Pi already inside?** [Identify the original Pi host](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) before choosing the OctoPrint modification. The original software drives the display separately from the motion controller.

### [01 / Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) <img align="right" src="docs/register.svg" alt="">

Basic LCD and a separate ESP Wi-Fi module beside the controller? Run OctoPrint on a Raspberry Pi. **No printer firmware changes required.** The guide is preliminary; switching between hosts still needs testing.

### [02 / Klipper](Software/readme.md) <img align="right" src="docs/register.svg" alt="">

Replace the factory controller with an SKR Pico. The original build used a Pi Zero 2. Check your wiring and tailor the sample configuration before use.

<a name="03--smart-lcd-firmware"></a>
<a name="alpha-link"></a>

### [03 / Alpha Link](Software/Alpha%20Link/README.md) <img align="right" src="docs/register.svg" alt="">

**ESP32 on the touchscreen board and a separate HC32F460 motion controller.** Alpha Link replaces the display software and keeps the factory motion firmware. See the [hardware guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) and [stock applications and controller records](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md).

**Research only.** The [12 archived versions](Software/Alpha%20Link/README.md#version-archive) were built and compiled with AI assistance. There is no public loader. Alpha Link is not ready for use. During the [supervised test](Software/Alpha%20Link/incident.md), the operator canceled at 5% and the software could not confirm heater shutdown.

### [04 / Printable hardware](3D%20Models/README.md) <img align="right" src="docs/register.svg" alt="">

Find mounts, adapters and spool-holder parts. Check fit and insert style before printing.

The original Jailbreak build used a VET6 board. [Check the board markings and display layout](https://github.com/ProtoModder/ToyBox-Riot/wiki) before you order parts.

## Before you take it apart

Photograph the connectors, record the board revision and keep the original parts. Disconnect power before changing wiring. Check the [stock slicer settings](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings) and [EEPROM notes](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings) before changing anything you might want back.

A bracket that fits another revision doesn't establish that its wiring or firmware matches. Stock-board Klipper remains experimental. The [Robin Nano comparison](Software/OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) documents three different configurations from replacement-board research.

## From the bench

[Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Build log](https://github.com/ProtoModder/ToyBox-Riot/wiki/Completed%E2%80%90Task) · [Open work](https://github.com/ProtoModder/ToyBox-Riot/wiki/to%E2%80%90do%E2%80%90list) · [Report a problem](https://github.com/ProtoModder/ToyBox-Riot/issues)

If you've tried a part, tell us which printer and board you used, what fit and what needed a file or a drill. [How to contribute](CONTRIBUTING.md).

Independent project by **ProtoModder**, not affiliated with Toybox Labs. Thanks to [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info) for the original research and to the printer modding community. Some early documentation used AI assistance.

[GNU GPL v3](LICENSE). See the original notices in the bundled hardware references for third-party terms.

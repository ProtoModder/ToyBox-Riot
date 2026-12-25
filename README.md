![ToyBox-Riot · ProtoModder’s avatar, Proto · Alpha V1](docs/riot.svg)

# ToyBox-Riot

**You bought the printer. You should own it.**

ToyBox-Riot collects printable parts, hardware mods and setup guides for Toybox printers. We’re also developing custom firmware for a specific hardware revision. It isn’t ready to flash.

## Alpha V1

Want to slice your own parts on a Toybox Alpha V1? Start with the board under the printer. Keeping the factory controller and replacing it lead to different builds. The parts and firmware aren't interchangeable.

| What you want | Where to start | What’s been tried |
| --- | --- | --- |
| Keep the Toybox controls and try local printing | [Pi Zero 2 + OctoPrint](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) | Preliminary guide. Switching between workflows still needs testing. |
| Replace the controller and run Klipper | [SKR Pico + Pi Zero 2](Software/readme.md) | The original build ran Klipper. The sample config needs local setup. |
| Print a mount or fit a larger spool | [Printable parts](3D%20Models/README.md) | Browse the adapter photos and pick the right insert style. |

## Before you take it apart

Photograph the connectors, record the board revision and keep the original parts. Disconnect power before changing wiring. Check the [stock slicer settings](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings) and [EEPROM notes](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings) before changing anything you might want back.

The guides cover the **Alpha V1**. A bracket that fits a V2 doesn't establish that its wiring or firmware matches. Stock-board Klipper remains experimental. The [Marlin notes](Software/readme.md) cover a specific controller, not a universal firmware download.

## From the bench

[Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Build log](https://github.com/ProtoModder/ToyBox-Riot/wiki/Completed%E2%80%90Task) · [Open work](https://github.com/ProtoModder/ToyBox-Riot/wiki/to%E2%80%90do%E2%80%90list) · [Report a problem](https://github.com/ProtoModder/ToyBox-Riot/issues)

If you've tried a part, tell us which printer and board you used, what fit and what needed a file or a drill. [How to contribute](CONTRIBUTING.md).

Independent project by **ProtoModder**, not affiliated with Toybox Labs. Thanks to [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info) for the original research and to the printer modding community. Some early documentation used AI assistance.

[GNU GPL v3](LICENSE). See the original notices in the bundled hardware references for third-party terms.
# <a name="toybox-riot"></a>![ToyBox-Riot](docs/riot.svg "Proto, ProtoModder’s rabbit avatar")

**You bought the printer. You should own it.**

<a name="02--klipper-"></a>
<a name="04--printable-hardware-"></a>

| Toybox Alpha | Choose a project |
|:---|:---|
| VET6 + ESP8266 | [Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) · OctoPrint |
| ESP32 + HC32F460 | [Alpha Link](Software/Alpha%20Link/README.md) · Research |
| SKR Pico | [Klipper](Software/readme.md#skr-pico-conversion) · Board swap |
| Mounts and adapters | [Printable parts](3D%20Models/README.md) |

<a name="identify-your-hardware"></a>
<a name="which-controller-do-you-have"></a>

<details>
<summary>Which Alpha 1 do I have? Compare photos</summary>

[<img src="docs/alpha-1/gen-1-wide.png" width="48%" alt="Gen 1 pattern with four screws around the smaller grille">](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides) [<img src="docs/alpha-1/gen-1-5-wide.png" width="48%" alt="Gen 1.5 pattern with four empty holes around that grille">](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides)

Look at the smaller grille in each photo. **Left** · Four screws suggest Gen 1. **Right** · Four empty holes suggest Gen 1.5. Gen 2 omits that grille. A factory Raspberry Pi points to the Beta.

<a name="before-you-take-it-apart"></a>

**Before opening the printer, disconnect power.** Photograph the wiring and check the PCB revision and chip markings. Keep the original parts.

[Compare all four generations](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md) · [Close-ups and photo sources](Software/OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md#compare-the-undersides) · [Factory Pi guide](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20Raspberry%20Pi/README.md)

</details>

<a name="alpha-link"></a>
<a name="03--smart-lcd-firmware"></a>
<a name="03--alpha-link-"></a>

## [Alpha Link 0.9.9](Software/Alpha%20Link/versions/0.9.9/README.md) · Live Tune

> **Research only. No public loader. Do not flash.** The display passed cold hardware checks. Live tuning has only been tested in simulation.

The Bridge and printer now show the same print settings. **Tune** lets the operator draft a speed change, adjust the nozzle target or schedule a one-time layer action. Four new routine templates open in the macro editor. Each step still needs confirmation on the touchscreen.

[![Riot dashboard with the simulated cube at layer 63 of 150, a temperature trace and sample files](Software/Alpha%20Link/versions/0.9.9/media/bridge/dashboard.png)](Software/Alpha%20Link/versions/0.9.9/media/README.md)

| Printer home | Print status | Tune draft |
|:---:|:---:|:---:|
| [![ToyBox-Riot home screen](Software/Alpha%20Link/versions/0.9.9/media/panel/home.png)](Software/Alpha%20Link/versions/0.9.9/media/panel/home.png) | [![Simulated print at 42 percent](Software/Alpha%20Link/versions/0.9.9/media/panel/print.png)](Software/Alpha%20Link/versions/0.9.9/media/panel/print.png) | [![Draft pause after layer 75](Software/Alpha%20Link/versions/0.9.9/media/panel/tune.png)](Software/Alpha%20Link/versions/0.9.9/media/panel/tune.png) |

*Offline Bridge and touchscreen simulations in ToyBox-Riot, theme #50.* [Full gallery](Software/Alpha%20Link/versions/0.9.9/media/README.md) · [Mobile layout](Software/Alpha%20Link/versions/0.9.9/media/bridge/mobile.png) · [Bridge source](Software/Alpha%20Link/versions/0.9.9/source/Bridge/)

**The Bridge is optional for direct uploads.** With the [Alpha Moon preset](Software/Alpha%20Link/moonraker.md#which-connection-does-what) and a ready SD card, OrcaSlicer sends files straight to the ESP32. The touchscreen starts the reviewed job. The HC32F460 keeps its factory firmware.

[What changed since 0.9.1](Software/Alpha%20Link/README.md#whats-new) · [Upload diagrams](Software/Alpha%20Link/moonraker.md#how-the-transfer-path-changed) · [Hardware checks](Software/Alpha%20Link/versions/0.9.9/logs/Trial/summary.txt)

<details>
<summary>Compare the Tune controls, routine templates and SD library</summary>

| Tune on the Bridge | The same draft on the printer |
|---|---|
| [![Bridge Tune dialog](Software/Alpha%20Link/versions/0.9.9/media/bridge/tune-detail.png)](Software/Alpha%20Link/versions/0.9.9/media/bridge/tune.png) | ![Printer Tune screen](Software/Alpha%20Link/versions/0.9.9/media/panel/tune.png) |

Both drafts show 80% XY speed, a 207 °C target and a pause after layer 75. The settings are still pending.

| Routine templates | Layer viewer |
|---|---|
| [![Four routine templates](Software/Alpha%20Link/versions/0.9.9/media/bridge/routines.png)](Software/Alpha%20Link/versions/0.9.9/media/bridge/routines.png) | [![Spiral vase layer preview](Software/Alpha%20Link/versions/0.9.9/media/bridge/viewer.png)](Software/Alpha%20Link/versions/0.9.9/media/bridge/viewer.png) |
| **SD library** | **Theme selector** |
| [![Six sample toolpaths](Software/Alpha%20Link/versions/0.9.9/media/bridge/library.png)](Software/Alpha%20Link/versions/0.9.9/media/bridge/library.png) | [![Riot selected for both displays](Software/Alpha%20Link/versions/0.9.9/media/bridge/themes.png)](Software/Alpha%20Link/versions/0.9.9/media/bridge/themes.png) |

[Present print and motor release](Software/Alpha%20Link/versions/0.9.9/media/README.md#present-print-and-motor-release) · [Print history](Software/Alpha%20Link/versions/0.9.9/media/bridge/history.png) · [Mobile Tune](Software/Alpha%20Link/versions/0.9.9/media/bridge/mobile-tune.png)

</details>

<a name="01--jailbreak-"></a>

## [The original Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) · A Pi under the display

[<img src="docs/jailbreak/preview.gif" width="26%" alt="Toybox Alpha printing a blue 3DBenchy">](https://www.youtube.com/shorts/6WdmfVNmp5U) [<img src="docs/jailbreak/pi-mount.jpg" width="26%" alt="Pi Zero 2 mounted beneath the display">](docs/jailbreak/pi-mount.jpg) [<img src="docs/jailbreak/octoprint.jpg" width="26%" alt="OctoPrint reporting 20% progress on 3DBenchy">](docs/jailbreak/octoprint.jpg)

ProtoModder designed and installed this mod on an Alpha 1 with a VET6 controller and a separate ESP8266. OctoPrint runs on the Pi Zero 2 and sends G-code over USB. **No printer firmware changes required.** The demo shows 3DBenchy at 20%. Switching hosts still needs testing. Use one at a time.

[Watch the 22-second demo](https://www.youtube.com/shorts/6WdmfVNmp5U) · [Silent MP4](docs/jailbreak/original-jailbreak.mp4?raw=true) · [Build guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod)

<details>
<summary>Board research, test results and emulator plans</summary>

- **Motion boards.** The Alpha 3 FCC sample shows V2.3. The upstream build targets V1.5. The [four HC32 builds](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) are untested on hardware. [Board evidence](Software/OEM%20Hardware%20Resource%20Repos/Firmware%20research/README.md) · [Robin Nano comparison](Software/OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md)
- **Alpha Link.** The operator physically checked the printer and confirmed the 0.8.2 warning was a [false positive](Software/Alpha%20Link/incident.md#operator-confirmed-false-positive). Physical heater cutoff remains unverified. [Follow-up tests](Software/Alpha%20Link/incident.md#follow-up-tests)
- **Local service.** We built a [service emulator and virtual printer](Software/Alpha%20Link/emulators.md). A Toybox Cloud / Local Service selector is a proposal pending legal review and testing. Version 0.9.9 has no source selector.

[Board layouts](Software/OEM%20Hardware%20Resource%20Repos/README.md) · [ESP12F photos](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/README.md#identify-the-boards) · [Tuorum’s archive](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/files.md) · [Stock ESP32 and HC32 records](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md)

[Alpha Link hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) · [OrcaSlicer presets](Software/Alpha%20Link/moonraker.md#which-connection-does-what) · [Stock slicer settings](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings) · [EEPROM notes](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings)

</details>

<a name="from-the-bench"></a>

---

[Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Build log](https://github.com/ProtoModder/ToyBox-Riot/wiki/Completed%E2%80%90Task) · [Open work](https://github.com/ProtoModder/ToyBox-Riot/wiki/to%E2%80%90do%E2%80%90list) · [Contribute](CONTRIBUTING.md) · [Report a problem](https://github.com/ProtoModder/ToyBox-Riot/issues)

Independent project by **ProtoModder**. No affiliation with Toybox Labs. Thanks to [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info) and the printer modding community. AI assisted with documentation and the [28 Alpha Link builds](Software/Alpha%20Link/README.md#version-archive). [GPL v3](LICENSE) · Third-party files retain their own notices.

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

## [Alpha Link 0.9.22-dev](Software/Alpha%20Link/versions/0.9.22-dev/README.md) · Live Z on both screens

> **AI-assisted research. No public loader.** Do not flash the archive or use these example measurements on a printer.

The Desktop Bridge now shows **Live Z** beside the running job. It also compares two named plates, tracks usage beyond the last 32 results and flags interrupted jobs for review. The [Live Z 1 update](Software/Alpha%20Link/versions/0.9.22-dev/README.md#live-z-1) changed the Desktop interface. The ESP32 firmware still reports **0.9.22-dev**.

[![Live Z in the Desktop Bridge](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/overview.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/dashboard.png)

| Printer home | Printing at 42% | Live Z at −0.05 mm |
|:---:|:---:|:---:|
| [![Printer home](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/home-49.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/home-49.png) | [![Printing at 42%](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/matched.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/matched.png) | [![Live Z at −0.05 mm](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/z-active.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/z-active.png) |

*ToyBox-Riot, theme #50. The Bridge and printer display show the same simulated print at 42%. The saved offset is zero and the job adjustment is −0.05 mm.* [Full gallery](Software/Alpha%20Link/versions/0.9.22-dev/media/README.md) · [Phone view](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/live-phone.png)

<details>
<summary>Compare two plates, review an SD file and see the new printer controls</summary>

**Plates A and B.** The height map shows one plate. The comparison shows B minus A at each point, before print offsets.

| Height map | Difference between plates |
|:---:|:---:|
| [![Height map](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/height-map.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/height-map.png) | [![Difference between plates](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/comparison.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/comparison.png) |

**File review.** The paired Bridge can request a start after a successful check. Its approval applies to one file, works once and expires after two minutes.

| Selected SD file | After the Bridge check |
|:---:|:---:|
| [![Selected SD file](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/file.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/file.png) | [![After the Bridge check](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/approve.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/approve.png) |

**Printer display.** A new fine Z adjustment is required at a revisited point. The guided sequence lifts after the last reading.

| Guided grid | Revisit a point | New reading |
|:---:|:---:|:---:|
| [![Guided grid](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/guide-center.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/guide-center.png) | [![Revisit a point](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/mesh-arrival.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/mesh-arrival.png) | [![New reading](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/mesh-adjusted.png)](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/mesh-adjusted.png) |

[Upload destinations](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/upload.png) · [Usage totals](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/totals.png) · [Profile selection](Software/Alpha%20Link/versions/0.9.22-dev/media/panel/active-slot.png) · [Theme selector](Software/Alpha%20Link/versions/0.9.22-dev/media/bridge/themes.png)

</details>

On [0.9.21-p9](Software/Alpha%20Link/versions/0.9.21-p9/README.md), the operator confirmed several completed prints, including a raftless print with mesh compensation and a saved Z offset. The same Alpha V1.5 went straight from p9 to [0.9.22-dev](Software/Alpha%20Link/versions/0.9.22-dev/README.md). The installation preserved all 15 SD jobs, the macros, both grids and their offsets. A full print started from the new Bridge still needs verification.

**Uploading only saves the file.** A separate **Heat + print** request from the touchscreen or the paired Bridge can start motion and heating. The HC32F460 still runs factory firmware.

[13 new checkpoints](Software/Alpha%20Link/README.md#whats-new) · [All 56 milestones](Software/Alpha%20Link/README.md#version-archive) · [How the mesh works](Software/Alpha%20Link/architecture.md#jog-and-manual-mesh) · [Upload paths](Software/Alpha%20Link/moonraker.md#how-the-transfer-path-changed) · [Hardware guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link)

<a name="01--jailbreak-"></a>

## [The original Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) · A Pi under the display

[<img src="docs/jailbreak/preview.gif" width="26%" alt="Toybox Alpha printing a blue 3DBenchy">](https://www.youtube.com/shorts/6WdmfVNmp5U) [<img src="docs/jailbreak/pi-mount.jpg" width="26%" alt="Pi Zero 2 mounted beneath the display">](docs/jailbreak/pi-mount.jpg) [<img src="docs/jailbreak/octoprint.jpg" width="26%" alt="OctoPrint reporting 20% progress on 3DBenchy">](docs/jailbreak/octoprint.jpg)

ProtoModder designed and installed this mod on an Alpha 1 with a VET6 controller and a separate ESP8266. OctoPrint runs on the Pi Zero 2 and sends G-code over USB. **No printer firmware changes required.** The demo shows 3DBenchy at 20%. Switching hosts still needs testing. Use one at a time.

[Watch the 22-second demo](https://www.youtube.com/shorts/6WdmfVNmp5U) · [Silent MP4](docs/jailbreak/original-jailbreak.mp4?raw=true) · [Build guide](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod)

<details>
<summary>Board research, test results and emulator plans</summary>

- **Motion boards.** The Alpha 3 FCC sample shows V2.3. The upstream build targets V1.5. The [four HC32 builds](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) are untested on hardware. [Board evidence](Software/OEM%20Hardware%20Resource%20Repos/Firmware%20research/README.md) · [Robin Nano comparison](Software/OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md)
- **Alpha Link.** The operator physically checked the printer and confirmed the 0.8.2 warning was a [false positive](Software/Alpha%20Link/incident.md#operator-confirmed-false-positive). Physical heater cutoff remains unverified. [Follow-up tests](Software/Alpha%20Link/incident.md#follow-up-tests)
- **Local service.** We built a [service emulator and virtual printer](Software/Alpha%20Link/emulators.md). A Toybox Cloud / Local Service selector is a proposal pending legal review and testing. Version 0.9.22-dev has no source selector.

[Board layouts](Software/OEM%20Hardware%20Resource%20Repos/README.md) · [ESP12F photos](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/README.md#identify-the-boards) · [Tuorum’s archive](Software/OEM%20Hardware%20Resource%20Repos/Tuorum/files.md) · [Stock ESP32 and HC32 records](Software/OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md)

[Alpha Link hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) · [OrcaSlicer presets](Software/Alpha%20Link/moonraker.md#which-connection-does-what) · [Stock slicer settings](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings) · [EEPROM notes](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings)

</details>

<a name="from-the-bench"></a>

---

[Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki) · [Build log](https://github.com/ProtoModder/ToyBox-Riot/wiki/Completed%E2%80%90Task) · [Open work](https://github.com/ProtoModder/ToyBox-Riot/wiki/to%E2%80%90do%E2%80%90list) · [Contribute](CONTRIBUTING.md) · [Report a problem](https://github.com/ProtoModder/ToyBox-Riot/issues)

Independent project by **ProtoModder**. No affiliation with Toybox Labs. Thanks to [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info) and the printer modding community. AI assisted with documentation and the [55 Alpha Link builds](Software/Alpha%20Link/README.md#version-archive). [GPL v3](LICENSE) · Third-party files retain their own notices.

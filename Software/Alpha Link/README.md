# Alpha Link · ToyBox-Riot

[Project home](../../README.md) · [Software](../readme.md) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [How the system works](architecture.md) · [What was sanitized](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The most recent physical test ended with an unresolved heater shutdown warning.

Alpha Link is ToyBox-Riot’s experimental firmware for the **ESP32 touchscreen** on the Toybox Alpha. The test unit had an ESP32-WROOM-32-series module on display PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The display received sliced files, showed live status and supervised a local job. The motion controller kept its factory firmware. [Identify the hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link).

**Which project fits the hardware?** A basic display with a separate Wi-Fi module belongs to the [Jailbreak investigation](../readme.md#factory-board). The [SKR Pico conversion](../readme.md#skr-pico-conversion) replaces the controller. Check the display board and the motion controller together before choosing a project.

## What happened on the bench

A supervised test of 0.8.2 produced a physical print. The operator paused, resumed and intentionally stopped at 5%. The last job record showed 4,577 accepted commands and an unconfirmed heater shutdown. The target returned to zero and the measured temperature fell. The trial established physical printing on one unit. It did **not** establish clean cancellation, safe operation, completed print quality or compatibility with other units.

[Read the incident timeline](incident.md) · [Review the ordered samples](versions/0.8.2/logs/Trial/retry-082.jsonl) · [Trace the reply parser](versions/0.8.2/source/src/stream.h)

[Compare cancellation on the original Pi host and Alpha Link](cancel-review.md) · [Proposed offline cases](cancel-cases.csv)

## Version archive

The 12 rows below correspond to distinct saved ESP32 builds, oldest first. Each version has a separate sanitized source tree, a file comparison, development evidence and independent host rechecks. The 378 records include unsuccessful tests and repeated captures of the same work. They are not 378 independent trials.

| Version | Change | Bench evidence | Files |
|---|---|---|---|
| [0.1.0](versions/0.1.0/README.md) | Display and laptop handshake | First boot and bridge | [Source](versions/0.1.0/source/) · [21 records](versions/0.1.0/logs/README.md) |
| [0.2.0](versions/0.2.0/README.md) | Touch input and calibration | Physical touch test | [Source](versions/0.2.0/source/) · [12 records](versions/0.2.0/logs/README.md) |
| [0.3.0](versions/0.3.0/README.md) | OrcaSlicer review library | Physical file list | [Source](versions/0.3.0/source/) · [18 records](versions/0.3.0/logs/README.md) |
| [0.4.0](versions/0.4.0/README.md) | Independent themes | Physical theme assignment | [Source](versions/0.4.0/source/) · [19 records](versions/0.4.0/logs/README.md) |
| [0.5.0](versions/0.5.0/README.md) | Cyberpunk collection and card discovery | Physical assignment and separate SD capture | [Source](versions/0.5.0/source/) · [37 records](versions/0.5.0/logs/README.md) |
| [0.6.0](versions/0.6.0/README.md) | First native file API | Physical upload, lookup failed | [Source](versions/0.6.0/source/) · [19 records](versions/0.6.0/logs/README.md) |
| [0.6.1](versions/0.6.1/README.md) | Native upload verification | Physical upload and metadata retest | [Source](versions/0.6.1/source/) · [26 records](versions/0.6.1/logs/README.md) |
| [0.7.0](versions/0.7.0/README.md) | SD storage on the ESP32 display board | Physical SD transfer and reboot | [Source](versions/0.7.0/source/) · [38 records](versions/0.7.0/logs/README.md) |
| [0.7.1](versions/0.7.1/README.md) | First-boot Wi-Fi setup | Physical recovery, simulated save paths | [Source](versions/0.7.1/source/) · [25 records](versions/0.7.1/logs/README.md) |
| [0.8.0](versions/0.8.0/README.md) | Read-only print monitor | Live telemetry and separate homing probe | [Source](versions/0.8.0/source/) · [84 records](versions/0.8.0/logs/README.md) |
| [0.8.1](versions/0.8.1/README.md) | First supervised cube attempt | Stopped at 0% | [Source](versions/0.8.1/source/) · [45 records](versions/0.8.1/logs/README.md) |
| [0.8.2](versions/0.8.2/README.md) | First confirmed physical print | Partial print, canceled at 5% | [Source](versions/0.8.2/source/) · [34 records](versions/0.8.2/logs/README.md) |

## Start with a question

- **Why did uploads change?** Compare [the laptop library](versions/0.3.0/README.md), [the native route layer](versions/0.6.0/README.md) and [SD storage](versions/0.7.0/README.md).
- **How does the display read the machine?** See [the monitor](versions/0.8.0/README.md) and [the controller records](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- **Which software actually moved the printer?** Read [the failed first attempt](versions/0.8.1/README.md) before [the partial retry](versions/0.8.2/README.md).
- **Are stock backups available?** [Three extracted ESP32 applications](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are kept with the OEM resources. No HC32 firmware image was recovered.

Historical filenames and status strings may describe a device as ready, installed or enabled. They describe that test session only. Public source has been edited for privacy and cannot reproduce the private images byte for byte.

[Contributing](../../CONTRIBUTING.md) · [Project license](../../LICENSE) · [Version inventory](inventory.json)

# Factory motion controller · runtime settings

[Hardware resources](../README.md) · [Identification reply](../logs/ControllerBackup/M115-response.txt) · [Settings reply](../logs/ControllerBackup/M503-response.txt) · [Capture log](../logs/ControllerBackup/session.log)

> [!IMPORTANT]
> No HC32F460 flash image or public loader is available. The record below is a diagnostic reading from one printer. It is unsuitable as an EEPROM restore file or a tested slicer profile.

The identification reply reported a Toybox machine with one extruder and no controller version. The HC32F460 part number came from the hardware identification. The M503 report described active settings, which can differ from persisted defaults.

| Quantity in the report | X | Y | Z | E |
|---|---:|---:|---:|---:|
| Steps per unit | 94.12 | 94.12 | 400 | 92.62 |
| Maximum feed rate in mm/s | 200 | 200 | 10 | 100 |
| Maximum acceleration in mm/s² | 1,000 | 1,000 | 100 | 5,000 |

The controller reported zero home offsets and zero probe Z offset. It also reported a PID tuple and jerk values. Those numbers describe one controller state. They do not establish its travel envelope, thermal protection behavior, sensor calibration or heater limits.

The [inspection of preserved media](../logs/ControllerBackup/local-check.json) did not establish a recoverable motion firmware image. The display’s ESP32 firmware cannot substitute for the motion-controller firmware. The original controller was retained throughout the Alpha Link experiments.

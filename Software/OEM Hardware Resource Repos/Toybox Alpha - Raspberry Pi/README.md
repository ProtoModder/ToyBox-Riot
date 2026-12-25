# Toybox Alpha with a Raspberry Pi

[Hardware selector](../README.md) · [Alpha Link cancellation review](../../Alpha%20Link/cancel-review.md) · [ESP12F comparison](../Tuorum/README.md)

**One owner reported a printer supplied with a Raspberry Pi, a USB Wi-Fi adapter and a Super Mini controller.** Its recovered application supports a Pi host with separate connections to the motion controller and LCD. The [ToyBox-Riot Jailbreak](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) added a Pi running OctoPrint to a different setup. Finding a Pi alone does not identify which software a printer ran.

## Two folders, one implementation

The owner supplied an export of application files from the card. **Every one of the 65 relative paths in `beta` has a byte-identical counterpart in `web`.** The folder labels tell us nothing about which copy ran or whether the launch settings differed.

| Contents | Per tree | Both trees |
|---|---:|---:|
| Python source | 32 | 64 |
| Compiled Python caches | 27 | 54 |
| Bitmap examples | 2 | 4 |
| Text files | 2 | 4 |
| Hidden files | 2 | 4 |
| **Total** | **65** | **130** |

Six Python files per tree are empty package markers. Two LCD examples have identical contents. That leaves 25 distinct nonempty Python source bodies. The review checked archive integrity, relative paths, SHA-256 digests and exact bytes without running the applications or loading the bytecode. The export does not establish the OS image or startup configuration.

## Identify the connections

| Interface | Evidence in either tree | What the source establishes |
|---|---|---|
| Motion | `printerHandler/printerConnector.py` lines 12–23 and 47–72 | The Linux connector starts with `/dev/ttyUSB0`, searches USB serial devices and defaults to 250,000 baud. |
| LCD | `hardwaremodules/LCD/ToyboxLCD.py` lines 53–68 and `SerialHelper.py` lines 5–35 | A separate `/dev/ttyAMA0` connection uses 115,200 baud, eight data bits, no parity and one stop bit. The helper terminates display messages with three `FF` bytes. |
| Button and LED | `hardwaremodules/ToyboxButton.py` line 11, `ToyboxLED.py` line 3 and `toybox.py` lines 93–98 and 177–187 | The software uses Raspberry Pi GPIO and separate button callbacks. A short press while printing requests cancellation. |
| Simulation | `toybox.py` lines 205–217 | The debug path selects a fake print controller. The archive cannot establish that debug mode isolates every peripheral. |

The USB Wi-Fi adapter comes from the owner's hardware description. The USB serial port in the code carries motion commands. The LCD has a separate link. These records do not establish the radio chipset, MCU, pinout, voltage levels or exact controller revision.

## How the Pi supervised a print

- **Replies.** The sender tracks pending line lengths against a 127-byte software budget. Temperature and position parsing are separate from queue accounting. An error can also remove an entry, so a shorter queue alone does not establish success. See `bencore/bencore.py` lines 37, 303–339 and 600–610.
- **Display.** The sender handles temperature waits. The LCD status card flags an update when the displayed integer temperature changes. See `bencore/printJob.py` lines 53–100 and `hardwaremodules/LCD/StatusCard.py` lines 11–43.
- **Cancellation.** One client path sets a canceled state before asking the sender to stop. A developer note flags a delay during warmup. The [sequence comparison](../../Alpha%20Link/cancel-review.md) separates those observations from the later ESP32 trial.

## Where Createbot fits

The owner identifies the [Createbot Super Mini](https://www.createbot.net/products/super-mini-ID28.html) as the design reference. [Tuorum's hardware notes](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Toybox-Hardware) independently propose that connection. A text search found no literal Createbot or Super Mini name in the Python source.

A separate static comparison found the same Createbot domain and URL path in the original ESP12F capture and [all three archived ESP32 applications](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md). The ESP12F string used HTTP and the ESP32 strings used HTTPS. No requests were sent to that service. A shared reference does not establish active traffic, a specific mechanical design or interchangeable firmware.

## Distinguish other Alpha layouts

The [separate ESP12F module](../Tuorum/README.md) cached jobs and used MKS serial framing. Its reported 115,200 baud refers to a different connection from the Pi's LCD. On the [Alpha Link test unit](../../Alpha%20Link/README.md), the ESP32 lives on the display board and communicates with an HC32F460.

This page publishes only summarized observations. The export, source, bytecode, identifiers, settings and original artwork remain private. No generation number or firmware compatibility is inferred.

# ESP12F redacted research copy

**For offline inspection only. Never flash this file.** Boot and application headers, initialized data and device settings are absent. A write could leave the board unable to start. This file concerns tuorum’s separate ESP12F module. Alpha Link uses a different ESP32 display.

[Research binary](esp12f-research-redacted.bin) · [Retained byte ranges](layout.json)

| Check | Result |
|---|---|
| File size | 4,194,304 bytes (4 MiB) |
| Retained | 452,186 bytes in 37 ranges at their original flash offsets |
| Other positions | Filled with `0xFF` |
| SHA-256 | `72ee4352ba6cc36f23cf0cd9f0d032df8d4f39b094d5daa651d05cd147b6c5e8` |

## What remains

The source is the ESP12F capture in [tuorum’s Toybox research](https://github.com/tuorum/Toybox-3D-Printer-Info/tree/7a8fcb488ad08ef759131c606cd70c5a31f163ba). The ToyBox-Riot maintainer reports permission from tuorum to include this material. This is a modified research artifact. The source capture stays outside the ToyBox-Riot distribution.

The review found two matching program copies. The extraction started from an empty buffer and copied selected portions of four executable segments from the first copy. The segment boundaries follow the [Espressif image format](https://docs.espressif.com/projects/esptool/en/latest/esp8266/advanced-topics/firmware-image-format.html). For mapping in a disassembler, use the start and load address below and consult the [layout](layout.json) for gaps. The end offset is exclusive.

| Start | End | Load address |
|---|---|---|
| `0x000010` | `0x000E10` | `0x4010F000` |
| `0x001010` | `0x06D670` | `0x40201010` |
| `0x06D678` | `0x06D7D8` | `0x40100000` |
| `0x06D7E0` | `0x07432C` | `0x40100160` |

## Privacy review

The extraction excludes the settings area, extra firmware copy, residual flash data, initialized RAM contents and image headers. Additional masks cover embedded web pages, identifier-like strings and ambiguous matches to stored settings. No print history or configuration data is needed to use this reference.

Every retained byte was compared against the same offset in the source. Everything outside the published ranges was checked for `0xFF`. Screening found no remaining matches for the identified profile paths, device-specific text, UUIDs, email addresses or network addresses. Automated checks cannot rule out all possible encoded identifiers. The integrity check verifies this specific artifact and does not establish that other dumps are safe to share.

On Windows, use `Get-FileHash .\esp12f-research-redacted.bin -Algorithm SHA256` from this folder to compare the file against the digest above.

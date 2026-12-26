# HC32 motion firmware builds

[Boards and manufacturers](README.md) · [Release](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) · [Corresponding source](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/marlin-hc32-source.zip) · [ZIP checksums](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/SHA256SUMS.txt) · [Build metadata](builds.json)

**Research only. No hardware testing.** Each ZIP contains a locally compiled Marlin motion application, a build record, a checksum and license notices. These images do not include a bootloader, ESP32 display software, settings backup or recovery system. None has been authenticated against a manufacturer image.

| Target | Board in source | Identity | BIN bytes | RAM bytes | Download | Evidence limit |
|---|---|---|---:|---:|---|---|
| `Alpha3` | ESP32-HC V1.5 | 1.0.1 / 10 | 93,656 | 19,856 | [ZIP](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/Alpha3-V1.5-build10-HC32-research.zip) | The retail Alpha 3 filing shows V2.3. No confirmed Alpha 2 or Alpha 3 use. |
| `Alpha4` | ESP32-HC V2.4 | 1.0.0 / 214 | 103,512 | 20,056 | [ZIP](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/Alpha4-V2.4-build214-HC32-research.zip) | Source tagged `A4-factory-release-version` and `214`. No factory BIN for comparison. |
| `Alpha4` | ESP32-HC V2.4 | 1.0.0 / 221 | 110,676 | 20,092 | [ZIP](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/Alpha4-V2.4-build221-HC32-research.zip) | Later branch snapshot. The board marking agrees with the FCC sample. |
| `Charlie` | ESP32-HC V4.1 | 1.0.0 / 101 | 103,340 | 17,884 | [ZIP](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/Charlie-V4.1-build101-HC32-research.zip) | No confirmed retail product. Comet Rev 16 remains separate. |

## How the targets were selected

The [upstream release workflow](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/.github/workflows/release.yml) lists three product environments. Their [build flags](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/platformio.ini#L148-L173) select [board IDs](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/Marlin/Configuration.h#L71-L84), [HC32 settings](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/ini/hc32.ini#L101-L137) and [build identities](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/Marlin/src/gcode/toybox/build_numbers.h). The fourth application preserves the earlier Alpha 4 factory tag.

- `tip/` uses [4fd4fb4910](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/4fd4fb4910e10f4ccf9f7b471602c0910441fc75) on the Alpha4 branch for all three environments. This revision includes the pyOCD dependency. Its Alpha4 image reports build 221. The [numeric 221 tag](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/3d84710bb909b520d649b5cc6e69185efe739a0d) points to a different commit.
- `factory/` uses [1fc80f0d4f](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/1fc80f0d4f3da700f465d9dce9e0b27a0f8fca67) for Alpha4 build 214. “Factory” identifies the source tag only. See the [original compilation and timestamp comparison](phase2.md#repeatable-local-build).
- V4.0 has a pin map and base environment, with no corresponding named product configuration. Omitting the product selector reaches the RAMPS fallback in this revision. No speculative configuration was compiled. The [board table](README.md) records other unresolved targets.

## Verification

Each application was built from a Git checkout and rebuilt in a fresh directory extracted from the source bundle, using the same toolchain cache. Every pair matched byte for byte. The comparison covers BIN files. ELF debug paths vary by build location.

For each BIN, the embedded `Toybox-marlin BUILD` and `VERSION` string agreed with the source. GNU objcopy reproduced the BIN from the ELF. The lowest load address was `0x6000`, and the reset vector matched the ELF entry `0x8815`. Each initial stack pointer lay within the declared main RAM. See [per-image measurements](builds.json). The configured application area is 237,568 bytes and main RAM is 192,512 bytes.

The Arduino framework warns that its HC32F460 SPI implementation is untested. Diagnostic settings omit panic messages and shorten filenames. No live test established probe behavior, temperature feedback, cancellation, shutdown, communications or recovery. A matching hash only identifies the bytes.

### SHA-256 of extracted applications

```text
07b80c24949c701493a3a4ba43acb2d444c84a2b10c1e536daffdc3fad672f36  Alpha3-V1.5-build10-HC32-research.bin
e1830990f006e68a656290b668aeaab4c44848cb317ca3354f28380994400694  Alpha4-V2.4-build214-HC32-research.bin
a2fe15ffbd46ef1f71c9cc9c881356e7f392fd2f84f4d51c74e43f299cb868c2  Alpha4-V2.4-build221-HC32-research.bin
19d5313d47d01f8a815e05f99b75d0d2b5cf6c33da655d1a8bdcb472300049d3  Charlie-V4.1-build101-HC32-research.bin
```

## Rebuild from source

Download [marlin-hc32-source.zip](https://github.com/ProtoModder/ToyBox-Riot/releases/download/hc32-research-1/marlin-hc32-source.zip). GitHub’s automatic source archives contain the ToyBox-Riot documentation tree. The named ZIP includes both Marlin build trees and the HC32 platform, Arduino and DDL source archives. It omits unrelated prebuilt images, font binaries, diagrams, datasheets and development tooling outside the build inputs. Included Marlin files retain their upstream contents.

The following PowerShell commands run from the extracted directory on Windows x64 with Python 3.11.9. Use a short path. PlatformIO fetches tools and dependencies over the network on first use. The `hc32/` directory preserves the exact three dependency archives for comparison. The compiler and Python runtime are separate downloads.

```powershell
py -3.11 -m venv .venv
$python = (Resolve-Path .venv/Scripts/python.exe).Path
$env:PATH = (Resolve-Path .venv/Scripts).Path + ';' + $env:PATH
$env:PLATFORMIO_CORE_DIR = Join-Path $PWD 'pio-core'
& $python -m pip install platformio==6.1.18
$env:TZ = 'UTC'
$env:SOURCE_DATE_EPOCH = '1797559305'
& $python -m platformio run -d tip -e Alpha3 -e Alpha4 -e Charlie
if ($LASTEXITCODE -ne 0) { throw 'Branch build failed' }
$env:SOURCE_DATE_EPOCH = '1782171510'
& $python -m platformio run -d factory -e Alpha4
if ($LASTEXITCODE -ne 0) { throw 'Factory tag build failed' }

foreach ($record in (Get-Content builds.json -Raw | ConvertFrom-Json)) {
    $bin = "$($record.source_dir)/.pio/build/$($record.environment)/firmware.bin"
    if ((Get-FileHash $bin -Algorithm SHA256).Hash -ne $record.sha256) {
        throw "Checksum mismatch for $bin"
    }
    Write-Output "Verified $($record.name)"
}
```

Both timestamps are upstream commit times. They fix the compile-time string in M115. The commands request compilation only. The tested tools were PlatformIO 6.1.18, SCons package 4.40801.0, Arm GCC 12.3.1 (1.120301.0), HC32 platform 1.1.1 and Arduino framework 1.3.1. The DDL ZIP is tagged 2.2.3 and identifies itself as 2.2.2 internally. The branch build also resolved tool-pyocd 2.3600.0. See [the package record](alpha4-packages.json) for the factory build and shared HC32 sources.

Marlin is distributed under the GNU GPL. See the [upstream license](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/LICENSE), individual file headers and included notices. Third-party components retain their respective terms. The release contains no newly acquired vendor firmware, user flash dumps or FCC exhibits.

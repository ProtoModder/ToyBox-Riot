# Publication and verification

[Archive](README.md) · [Inventory](inventory.json) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

## Provenance

The first seven snapshots cover 0.1.0 through 0.6.1. They came from the preserved development directories. For 0.1.0 and 0.2.0 the corresponding ZIP supplied the companion bridge. The next five came from the named 0.7.0 through 0.8.2 source checkpoints. The development candidate for 0.8.1 and first-print checkpoint for 0.8.2 did not introduce additional numbered firmware images. The trial evidence is filed with the applicable version.

The eight snapshots from 0.8.3 through 0.9.1 come from version-specific build directories. Each build output matched the corresponding private application image. The two 0.9.x snapshots use the companion Bridge and test sources saved for those builds. We carried forward shared font notices, theme artwork, example settings, dependencies and legacy test fixtures from the previous export. Changes compare the files present in these selected sets. These are research snapshots with private build dependencies removed.

The maintainer checked all 20 local application descriptors and their private SHA-256 sidecars before export. Only application sizes appear in the inventory. The public checksums identify **sanitized bytes**. They cannot authenticate an installed application on a different printer.

## What changed for publication

| Material | Treatment |
|---|---|
| ESP32 C, host Python, Rust and web assets | Selected from the corresponding version into a clean publication folder. Network examples use documentation addresses and a synthetic adapter identity. The built-in temporary portal address, loopback and protocol constants may remain. |
| Private inputs | No local device-key header, generated job fingerprint table, printer preset, user library, job file, Wi-Fi profile, unit calibration, raw card, NVS image or full flash dump |
| Device operations | No public loader, per-device installer, recovery tool, executable, deployable Alpha Link binary or pinned update script |
| Images | Generated theme art, panel renders and reviewed Bridge screenshots with synthetic files, telemetry and documentation addresses. No personal screen or camera captures. Font notices remain with snapshots that include the typeface data. |
| Testing | Relevant harnesses, protocol fixtures, verification logs and failure cases. Device-specific tests may depend on artifacts intentionally withheld. |
| Factory material | Separate [OEM folder](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) containing extracted stock application ranges and the HC32 settings record. The stock files are distinct from this project’s code. |

## How to interpret logs

Each record has a treatment label. Ordered samples are relative to the beginning of the respective logger, not the beginning of the print. Some JSON fields were removed and development filenames were normalized. Original absolute host times, paths, credentials, file handles, personal identifiers and private digests are omitted or replaced where applicable. Values like `[digest]` are masks. Equality flags describe comparisons performed privately. Repeated names such as `sample.gcode` do not imply equal contents.

One early bridge log spans the first two versions. Another spans 0.7.0 through 0.8.2. Their partitions use approximate installation boundaries. The early SD and UART bench sessions are included with the engineering milestone they informed. A record can predate the firmware carrying it. An empty record means the original retained no bytes. A privacy summary identifies a record whose original contents cannot be published. Raw captures, operating system inventories, arbitrary command history, package caches and machine-specific provisioning data do not belong here.

## Host-only checks

The first twelve versions account for 21 Python suite runs and 91 Rust tests. The eight later builds passed another 20 Python suite runs and 196 Rust tests. Repeated cases across versions count separately. Your local toolchain may differ. These examples operate on files on a development computer. They do not install firmware.

From the Alpha Link directory, verify the exported files with Python 3.

```sh
python verify.py
```

With a Rust host toolchain installed, the following command exercises the most recent standalone parser and API tests.

```sh
cargo test --locked --offline --manifest-path versions/0.9.1/source/api/Cargo.toml
```

The `Recheck` folders hold the publication-time results. Older build logs describe private builds. Reading those logs as a current installation recipe would omit private dependencies and recovery safeguards.

## Reporting an issue

Include the numbered version, board revision, whether the observation came from hardware or simulation, the relevant sample range, and the first and final fault codes. Omit account information, Wi-Fi data, screen codes, raw dumps and personal paths. Follow [the project contribution guide](../../CONTRIBUTING.md).

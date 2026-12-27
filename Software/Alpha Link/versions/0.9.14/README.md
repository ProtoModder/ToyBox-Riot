# Alpha Link 0.9.14 · Experimental OrcaSlicer PLA profiles

[← 0.9.13](../0.9.13/README.md) · [All versions](../../README.md#version-archive) · [0.9.15 →](../0.9.15/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Unpaired profile package. CLI slicing only.**

## A slicer package between firmware builds

This milestone contains three [generic OrcaSlicer templates](source/profiles/README.md). The machine, process and filament settings define the Alpha Link PLA v1 input used by the [file parser](../0.9.12/source/api/src/pla.rs). They carry no printer address or pairing data.

The original project used OrcaSlicer 2.5.4 from the command line. Interactive preset selection, uploads from the GUI and the physical dimensions of the print area remain unverified. There is no 0.9.14 firmware image, Bridge revision or printer screen to compare. Firmware development continues at [0.9.15](../0.9.15/README.md).

## Snapshot

| Scope | Record |
|---|---|
| Milestone | Standalone profile package · no firmware |
| Source | [OrcaSlicer templates](source/profiles/README.md) |
| Changes | [Source inventory](changes.md) |
| Evidence | [3 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)

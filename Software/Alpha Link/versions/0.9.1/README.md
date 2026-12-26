# Alpha Link 0.9.1 · Home all with a 5 mm lift

[← 0.9.0](../0.9.0/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Installed, Bridge and panel preview checked**

In 0.9.0, **Home all** ended at the home position. In 0.9.1 it checks the cold state again after homing and requests an absolute Z position of 5 mm. The [panel implementation](source/src/tools_run.h) waits for motion completion. The [Bridge editor](source/Bridge/Web/macros.js) distinguishes the two firmware versions when it describes that step.

![Bridge preview of Home all on the 0.9.1 panel](media/bridge/home.png)

![Touchscreen confirmation for the 5 mm lift](media/panel.png)

[Explore the full Bridge UI gallery](media/README.md) · [Bridge source](source/Bridge/) · [Macro tests](logs/Recheck/test_macros.txt)

The [installation record](logs/Trial/installation.txt) confirms the ESP32 update and API startup. The live editor showed the new wording. The images here use simulated data. This record does not verify physical clearance or movement.

## Does an upload need the Bridge?

**No, for direct SD uploads.** The Alpha Moon preset sends files directly to the ESP32 when the printer SD card is ready. The Bridge provides the optional web interface and is required for the laptop library. [Compare the three upload paths](../../moonraker.md#how-the-transfer-path-changed).

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.1-macros` · 1,255,248 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.0 | [0 added, 17 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.

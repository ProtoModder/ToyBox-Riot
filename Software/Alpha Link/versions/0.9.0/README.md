# Alpha Link 0.9.0 · Bridge macro editor and SD review

[← 0.8.8](../0.8.8/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Installed, defaults read back**

The [Bridge editor](source/Bridge/Web/macros.js) organizes eight slots with up to six steps each. It stores edits on the computer, keeps the previous revision and separates comparison from writing to the card. The [panel storage code](source/src/macro_store.h) alternates two checksummed copies. The operator confirms each step on the touchscreen.

![Bridge 0.9.0 editor showing a filament step](media/bridge/editor.png)

| Bridge preview before the lift change | Touchscreen menu |
|---|---|
| ![Home all in 0.9.0](media/bridge/home.png) | ![Example panel macro list](media/panel.png) |

These are offline previews with example data. After installation a serial log read failed. Independent Bridge and panel checks returned matching defaults for all eight slots. [Host tests](logs/Recheck/test_macros.txt) covered simulated writes and recovery. The installation check did not run a macro or establish physical SD write persistence.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.0-macros` · 1,255,280 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.8 | [23 added, 22 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.

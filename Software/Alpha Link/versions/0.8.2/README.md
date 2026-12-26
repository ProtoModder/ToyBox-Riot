# Alpha Link 0.8.2 · First confirmed physical print

[← 0.8.1](../0.8.1/README.md) · [0.8.3 →](../0.8.3/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**5% reached · intentional stop · operator-confirmed false positive**

An operator confirmed that the printer was physically producing the cube. The job passed the previous failure point, paused and resumed. The operator then canceled it. This is a partial print milestone. The original attempt did not produce a finished calibration cube.

| Scope | Record |
|---|---|
| Bench result | Partial print, canceled at 5% |
| Source provenance | Versioned source checkpoint |
| Private application size | 1,236,464 bytes |
| Public material | [Source snapshot](source/) · [All 34 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.8.1, 3 added, 12 changed and 0 removed](changes.md) |

## Design

### A two-line acknowledgement sequence

The [cold diagnostic](logs/LinkFix/cold-session.txt) checked that the controller was idle, reported zero heat demand and already had an E position of zero. The captured G92 E0 exchange returned this position line followed by an acknowledgement.

```text
X:14.00 Y:14.00 Z:5.00 E:0.00 Count X:1318 Y:1318 Z:2000
ok P15 B31
```

The parser accepts one structured report for a pending extruder reset and still requires the acknowledgement. It refuses malformed coordinates, a nonzero reset value, duplicate reports and missing acknowledgements. [Before](logs/LinkFix/before.txt) and [after](logs/LinkFix/after.txt) show the difference. The revised simulation processed 101,204 commands including 1,393 resets and 172 progress markers. There were 36 communication and thermal scenarios plus 11 stream cases.

The software threshold acts at a sampled 220.00 °C or higher. This cannot guarantee peak temperature between samples or independently interrupt heater power.

## Evidence and limits

### What the physical retry proved

The [ordered retry trace](logs/Trial/retry-082.jsonl) preserves 280 samples. Sample numbers refer to the public file. Elapsed job time and time since logging began use separate clocks.

| Sample | Result |
|---:|---|
| 60 | Running at 139 seconds, past both initial resets |
| 102–103 | Paused at 2%, then running again with 2,160 commands acknowledged |
| 143 | 5%, line 4,591, 4,577 commands acknowledged. Target zero at 209.84 °C. Initial fault 7 and final fault 10 |
| 144–146 | Two missing controller readings, then live at 205.31 °C and zero target |
| 165 | Idle at 148.40 °C |
| 280 | Idle at 44.78 °C with zero target |

**Operator-confirmed false positive.** The operator physically checked the printer after canceling and confirmed there was no heater fault. The likely cause of the warning was the timing of the first reading. The firmware checked heater drive immediately after the off acknowledgment. An early nonzero reading could leave the warning latched even if the next reading showed zero. The [offline replay and later measurements](../../incident.md#operator-confirmed-false-positive) support this explanation. The original log omitted drive. It shows cooling and does not establish thermal runaway or the instant power stopped. Do not run this build.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/stream.h](source/src/stream.h) | Position-report checks, sampled threshold and shutdown sequence |
| [src/job.h](source/src/job.h) | State and reason numbers |
| [src/moon.c](source/src/moon.c) | Status fields passed across the Rust boundary |
| [LinkFix/bench.c](source/LinkFix/bench.c) | Fault injection using the serial parser |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 22 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.8.1](../0.8.1/README.md) · [0.8.3 →](../0.8.3/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md)

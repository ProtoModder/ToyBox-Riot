# 0.8.3 · Evidence index

[Version record](../README.md) · [Publication policy](../../../archive.md)

6 records. Rows from overlapping observers may describe the same event. Host tests exercise the exported code with local fixtures.

For session logs, `sample` counts observer rows. The controller’s own counter is `monitor.samples`. Times are relative to each observer. A gap marks missing telemetry. Temperatures use hundredths of a degree Celsius. Drive is the controller’s reported value. No independent power measurement was made.

| Record | Treatment | Public bytes |
|---|---|---:|
| [Build/stream.txt](Build/stream.txt) | Simulated stream cases | 1,671 |
| [Build/summary.txt](Build/summary.txt) | Privacy summary | 174 |
| [Recheck/rust.txt](Recheck/rust.txt) | Offline publication recheck | 1,184 |
| [Recheck/test_desk.txt](Recheck/test_desk.txt) | Offline publication recheck | 296 |
| [Recheck/test_store.txt](Recheck/test_store.txt) | Offline publication recheck | 272 |
| [Trial/session.jsonl](Trial/session.jsonl) | 150 ordered observations with relative times and gaps | 44,124 |

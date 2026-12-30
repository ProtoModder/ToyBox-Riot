# Cloud and local service research

[Alpha Link](README.md) · [Bridge UI](versions/0.9.22-dev/media/README.md) · [System architecture](architecture.md)

**Alpha Link 0.9.22-dev does not include a source selector or verified Toybox Cloud integration.** We built two standalone Node.js emulators to study how a service and a printer exchange job state.

| Component | Role in the local test |
|---|---|
| Service emulator | Runs a Meteor-style DDP service over WebSockets. Keeps simulated accounts, printers and job state in memory. Provides a local dashboard and a sample file. |
| Virtual printer | Connects as a simulated printer, pairs with the test client, receives a sample job and reports simulated progress. It does not drive the HC32 or write to the printer’s SD card. |

The paired [Live Tune controls](architecture.md#live-tune) belong to the local Bridge. They do not connect to the emulators or provide cloud job selection.

## What we tested

We ran the pair on the same computer. The end-to-end test paired a virtual printer, dispatched a sample job and observed the simulated completion. This check used local test data and no physical printer. The [Bridge](versions/0.9.22-dev/source/Bridge/) is a separate tool for the local display workflow.

## What we may explore

Subject to legal review and technical testing, a future interface could offer **Toybox Cloud** or **Local Service** as a job source. An operator would be able to see where a job came from before reviewing it. A source choice would still leave file validation and local confirmation as separate decisions.

This is a research direction with no release date. The archive excludes emulator implementation files, account and printer identities, pairing material, captured jobs, cloud traffic and update packages.

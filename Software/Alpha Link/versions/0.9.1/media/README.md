# Alpha Link Bridge UI · 0.9.1

[Version notes](../README.md) · [Bridge source](../source/Bridge/) · [Architecture](../../../architecture.md) · [All versions](../../../README.md#version-archive)

The Bridge is an optional desktop companion for Alpha Link. [OrcaSlicer can upload directly to a ready printer SD card](../../../moonraker.md#how-the-transfer-path-changed) while the Bridge is closed. It brings panel readings, file previews and macro editing into one browser window. The ESP32 still handles touchscreen confirmation. The Bridge has no remote macro run button.

**About these images.** These are screenshots of the archived UI rendered offline. The printer address, sample objects, temperatures, events and job history are synthetic. “Connected” and “Ready” reflect simulated responses. The narrow views show responsive layouts on the same local web interface. They do not demonstrate remote phone access.

## Dashboard

![Dashboard with temperature plot, printer status, files, console and machine readings](bridge/dashboard.png)

The plot separates the measured hotend temperature from its target. The status card shows the firmware version, panel screen, current job and elapsed time. The file tiles below come from the SD card view.

<details>
<summary>See the layout controls</summary>

![Customize the order and visibility of dashboard cards](bridge/layout.png)

Panel order and visibility are local to the browser.

</details>

## From file library to layer view

![Six sample files with toolpath thumbnails in the SD card library](bridge/library.png)

The **SD card**, **Laptop** and **Archive** tabs separate the printer’s files from the local review library. Archiving a laptop file and removing an SD file are different actions.

![Rotatable spiral vase with layer 150 selected and the last layer highlighted](bridge/viewer.png)

The [viewer](../source/Bridge/Web/viewer.js) draws a selected layer in orange. The [parser](../source/Bridge/Web/paths.js) processes linear extrusion moves in a browser worker. A preview cannot establish that a file is printable or safe for a particular machine.

## From macro editor to touchscreen

![Editor showing eight macro slots, the selected Load filament step and the panel preview](bridge/editor.png)

Each macro holds up to six ordered steps. Saving edits updates the Bridge copy. Reviewing the differences and confirming a write are separate actions. The [macro tests](../logs/Recheck/test_macros.txt) use a simulated card.

![Home all editor with the added clearance lift](bridge/home.png)

| Example menu from 0.9.0 | Home all confirmation in 0.9.1 |
|---|---|
| ![Touchscreen macro menu](../../0.9.0/media/panel.png) | ![Confirm the single Home all step on the panel](panel.png) |

Compare the [0.9.0 preview](../../0.9.0/media/bridge/home.png) with the new Home all wording. Each step still needs a local confirmation.

## History and diagnostics

![History with one example filament session expanded](bridge/history.png)

Select a session to compare the event list with the temperature chart. The CSV export covers recorded samples. A gap in monitoring leaves the intervening behavior unknown.

![Temperature trace focused on a single simulated session](bridge/trace.png)

| Event console | Machine details |
|---|---|
| ![Filterable event messages](bridge/console.png) | ![Panel data, job diagnostics, storage and connection details](bridge/machine.png) |

The console filters observed events. The Machine page keeps panel status, job diagnostics and file storage separate. For real test observations, see the [shutdown timeline](../../../incident.md).

## Appearance and small screens

![Theme gallery with Foundry selected for the browser and display](bridge/themes.png)

The browser and touchscreen can share a theme or use separate palettes. The theme page previews the selected display appearance before applying it.

<p align="center">
  <img src="bridge/mobile.png" width="300" alt="Narrow dashboard with the status card above temperatures">
  <img src="bridge/mobile-editor.png" width="300" alt="Narrow editor with the panel preview below the sequence">
</p>

[Back to Alpha Link](../../../README.md) · [Display tools](../../0.8.7/README.md) · [Earlier editor](../../0.9.0/media/bridge/editor.png)

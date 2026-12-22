<p align="center">
  <img src="assets/spinner.svg" width="44" height="44" alt="ArchLab 3D spinner" align="absmiddle" />
  &nbsp;
  <b>ArchLab 3D — Physics &amp; Structural Test</b>
</p>

A lightweight 3D structural constructor and load/collapse physics sandbox written in **C++**. Build pillars, beams, slabs, and blocks, configure their transforms and materials, and run structural stress tests with real-time overload indicators.

<p align="center">
  <img src="assets/demo.gif" width="820" alt="ArchLab 3D Demo" />
</p>

## Screenshots

### Editor Mode
![ArchLab 3D Editor](assets/editor.png)

### Stress Test (`TEST RUNNING`)
![ArchLab 3D Stress Test](assets/stress-test.png)

## Features
- **Top Toolbar:** start/stop simulation (`Start` / `Stop`), `Reset`, add primitives (`+Block`, `+Beam`, `+Pillar`, `+Slab`), transform tools (`Move`, `Scale`, `Rotate`), grid snapping (`Snap 0.50`), `Copy`, and `Del`.
- **Structure Tree (`STRUCTURE TREE`):** quick selection of scene elements (`Pillar_1`, `Pillar_2`, `Beam_3`, `Block_4`).
- **Inspector (`INSPECTOR`):** edit `Shape`, `Position (m)`, `Dimensions (m)`, `Angle (deg)`, material (e.g., `Steel`), gravity lock (`Anchored OFF (Gravity)`), and monitor `Mass`, `Max` limit, and current `Load`.
- **Load State Feedback:** green (`OK`), orange (`High Load`), and red (`Broken`), with `Stop` restoring the initial layout.

## Controls

| Action | Input |
| --- | --- |
| Orbit Camera | Hold Left Mouse Button + Drag |
| Select Object | Left Click |
| Pan Camera | Hold Middle Mouse Button + Drag |
| Zoom | Mouse Wheel (`Shift` + Wheel for fine zoom) |

## Build (Windows / CMake)
```bash
cmake -B build -G Ninja
cmake --build build
```

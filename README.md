# SandPandaViewer

*[Version française](README.fr.md)*

**SandPandaViewer** displays in 3D the granular simulations produced by
[SandPanda](https://github.com/francoisludewig/SandPanda): grains and container, frame by frame or as an
animation. It can export the current view as an image, or a series of frames as a video.

> SandPandaViewer is part of a suite of five programs (see [The SandPanda ecosystem](#the-sandpanda-ecosystem)).
> Technical details are in the appendix [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Features

- **Loading a finished simulation**: choose the directory, then the first frame, the last frame and the
  step between frames. Loading runs in the background, in parallel, with a progress bar that can be
  cancelled.
- **3D display (OpenGL)** of the spheres and walls: planes, disks, cones, elbows. A coloured band on
  each sphere makes its rotation visible.
- **Container** shown solid, as a wireframe, or hidden.
- **Navigation** in time (previous or next frame, play, stop, back to start, adjustable step) and in
  space (rotation, translation, zoom with the mouse).
- **Export of the current frame** as PNG, JPEG or BMP.
- **Video export** as MP4 (H.264): frames per second, first frame, last frame and step between frames.
  The export keeps the current viewpoint.

## Building

Requirements:
- Qt 6 (modules `widgets`, `openglwidgets`, `concurrent`) with `qmake`;
- OpenGL, GLU and GLUT;
- `ffmpeg` in the `PATH` for video export (`sudo apt install ffmpeg`).

```bash
git clone https://github.com/francoisludewig/SandPandaViewer.git
cd SandPandaViewer
mkdir build && cd build
qmake ../SandPandaViewer.pro
make -j
make install        # into ~/.local: executable, .desktop launcher and icon
```

For a system-wide installation: `qmake PREFIX=/usr/local ../SandPandaViewer.pro` then
`sudo make install`.

## Usage

1. Start `sandpandaviewer`, click **Open** and choose a simulation directory (the one containing
   `Out/`).
2. Choose the frames to load: first, last and step.
3. Navigate:

| Action | Control |
|---|---|
| Rotate the view | drag with the left button |
| Move the view | double-click then drag |
| Zoom | mouse wheel |
| Reset the view | middle-button click |
| Previous / next frame | **−** / **+** buttons |
| Animation | **Play** / **Stop**; **Reset** goes back to the first frame |
| Animation step | **Step** field |
| Container display | **Full / Line / No Container** list |

4. Export with **Export Image** or **Export Video**.

## The SandPanda ecosystem

```mermaid
flowchart LR
    D["SandPandaDesign<br/>setup design"] -->|"Export/"| S["SandPanda<br/>DEM simulation"]
    Q["SandPandaScheduler<br/>job queue"] -->|starts| S
    S -->|"Out/"| V["SandPandaViewer<br/>visualisation"]
    S -->|"Out/"| A["SandPandaAnalytics<br/>post-processing"]
    S -->|"Start_stop/"| D
```

| Program | Role |
|---|---|
| [SandPandaDesign](https://github.com/francoisludewig/SandPandaDesign) | Graphical interface: builds the container and the grains, sets the parameters |
| [SandPanda](https://github.com/francoisludewig/SandPanda) | DEM simulation engine |
| [SandPandaScheduler](https://github.com/francoisludewig/SandPandaScheduler) | Job queue for simulations on a compute server |
| **SandPandaViewer** | 3D visualisation, image and video export |
| [SandPandaAnalytics](https://github.com/francoisludewig/SandPandaAnalytics) | Post-processing: packing fraction, energy, convection |

## Work in progress

- Display of contact forces: tubes between grain centres, with a cross-section proportional to the
  force. Contacts are only offered for loading when they have been detected —
  [PR #2](https://github.com/francoisludewig/SandPandaViewer/pull/2).

## Author

François Ludewig.

## Licence

No licence has been chosen for this repository yet. Without a licence, the code can be read, but all
rights remain reserved by the author.

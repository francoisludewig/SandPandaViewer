# SandPandaViewer — technical appendix

*[Version française](TECHNIQUE.md)*

This document describes the files read, the architecture and the technical choices of SandPandaViewer
(`main` branch). For a general presentation, see the [README](../README.md).

## Files read

SandPandaViewer reads the `Out/` directory of a SandPanda simulation:

| File | Content used |
|---|---|
| `Out/grain_<n>.txt` | one line per sphere: `n sp r x y z q0 q1 q2 q3 vx vy vz wx wy wz -9 -9` |
| `Out/container_<n>.txt` | position, orientation and dimensions of the walls |

Files are counted from `grain_0.txt` as long as the numbers are consecutive. The loading dialog then
asks for the first frame, the last frame and the step. The order of the spheres is set by the first
file read.

## Architecture

```
main.cpp, mainwindow.*        main window (buttons, container display list)
myglwidget.*                  OpenGL rendering, camera, animation, image and video export
loadrangedialog.*             choice of the frames to load
exportvideodialog.*           video export parameters
stripeonsphere.*              drawing of a sphere with its rotation band
Repository/
  simulationloader.*          background loading (QtConcurrent + QPromise)
  sphererepository.*          spheres: position, orientation and radius per frame
  containerrepository.*       walls per frame
Model/                        sphere, plane, disk, cone, elbow, velocity
deploy/                       .desktop launcher and icon for the Linux installation
```

### Loading

Loading runs in a worker thread (`QtConcurrent::run`) and never touches a graphical object.
- **Grains**: files are read in parallel, each file filling its own slot, with a fast number parser
  (`std::from_chars`).
- **Progress**: proportional to the amount of data read.
- **Cancellation**: stops the loading cleanly.
- **Result**: the data (`SimulationData`) is handed over to the OpenGL widget in one block at the end.

### Rendering

- Fixed-pipeline OpenGL, through `QOpenGLWidget`.
- Frame of reference: a simulation point (x, y, z) is displayed at (y, z, −x) in the OpenGL frame, so
  that the vertical axis z of the simulation appears vertical on screen.
- Each sphere is drawn with a coloured band oriented by its quaternion, which makes rotations visible.

### Export

- **Image**: `grabFramebuffer()` renders the current viewpoint again and returns a Qt image, saved as
  PNG, JPEG or BMP.
- **Video**: for each selected frame, the rendering is sent as raw RGB to the standard input of
  `ffmpeg`, started by `QProcess`. No temporary file is written. Command used:

  ```
  ffmpeg -f rawvideo -pix_fmt rgb24 -s WxH -r FPS -i - -c:v libx264 -preset veryfast -crf 18 \
         -pix_fmt yuv420p -movflags +faststart output.mp4
  ```

  - The video size is that of the OpenGL area, rounded down to even dimensions.
  - The animation is paused during the export, then the current frame is restored.
  - The export can be cancelled; an interrupted video is deleted.

## Known limitations

- The video has the resolution of the window. A fixed resolution would require rendering into an
  off-screen framebuffer of the desired size.
- All selected frames are kept in memory. For very long simulations, use a step between frames.
- Video export requires `ffmpeg` in the `PATH`.

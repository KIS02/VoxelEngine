# VoxelEngine

**VoxelEngine** is a voxel-based graphics engine developed in C++20 for a Computer Graphics term project (Team F). It renders the same scene through a CPU software renderer or an OpenGL GPU renderer and visualizes the graphics pipeline.

## Features

- **Dual rendering backends:** C++ software rasterization and OpenGL rendering.
- **Pipeline visualization:** Local → World → View → Clip → Screen transformations, followed by rasterization.
- **Lighting and materials:** Blinn–Phong and metallic–roughness PBR using Cook–Torrance BRDF.
- **Voxel world:** Procedural chunk-based terrain, block interaction, and gameplay systems.
- **Benchmarking:** Compare CPU and GPU frame times and FPS.

## Rendering Architecture

```text
main.cpp
   |
Application
   |
FrameBuilder -> RenderFrame
                  |
               RenderHost
               /        \
     Software Backend   OpenGL Backend
           CPU               GPU
```

Both rendering backends receive a `RenderFrame` containing the scene data. They differ in how the rendering work is performed.

## Portable Build (Windows)

The repository includes **CMake** and **MinGW** in `tools/`, as well as GLFW and GLAD in `external/`. No separate installation of these build tools is required on a compatible Windows system.

From the repository root:

```powershell
.\scripts\build.bat
.\bin\VoxelEngine.exe --opengl
```

To use the CPU renderer:

```powershell
.\bin\VoxelEngine.exe --software
```

To run a benchmark:

```powershell
.\bin\VoxelEngine.exe --opengl --benchmark
```

To run regression tests:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_regression_tests.ps1
```

VS Code launch and build configurations are included in `.vscode/`.

## Project Layout

| Path | Description |
| --- | --- |
| `src/core/` | Application and main loop |
| `src/render/` | Render frames, lighting, pipeline, and backends |
| `src/voxel/` | Chunks, generation, streaming, and world saves |
| `src/gameplay/` | Player interaction and gameplay systems |
| `assets/` | Textures and game resources |
| `external/` | GLFW and GLAD source dependencies |
| `tools/` | Bundled CMake and MinGW toolchain |
| `scripts/` | Build and verification scripts |
| `tests/` | Unit and regression tests |

## Team

Team F — Computer Graphics Term Project

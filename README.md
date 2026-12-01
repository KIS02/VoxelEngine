# VoxelEngine

A C++20 voxel engine and playable sandbox with two rendering backends. The same world runs on a custom **CPU software rasterizer** and an **OpenGL 3.3** renderer, making it possible to compare how each pipeline handles geometry, lighting, and materials.

![Procedurally generated voxel terrain beneath a golden sunset](docs/screenshots/voxel-world.jpg)

## Highlights

- **Two rendering pipelines** — Switch between OpenGL and software rendering at launch. Both consume the same scene data and support Blinn–Phong and metallic–roughness PBR shading.
- **Dynamic atmosphere** — Rayleigh and Mie scattering produce a sky that changes with the sun. Both backends sample a shared sky lookup table, and terrain sunlight uses the same atmospheric transmission.
- **Streamed voxel world** — Terrain is generated from a seed. Chunks load around the player, and block edits persist when chunks unload or the world is saved.
- **Playable sandbox** — Explore in Creative or Survival, mine and collect drops, craft tools at a workbench, and hold a torch to light the area around you.

| Title menu | Inventory and crafting |
| --- | --- |
| ![VoxelEngine title screen with Single Play, Options, and Quit](docs/screenshots/title-menu.jpg) | ![Survival inventory with two grass blocks in the crafting grid and bread in the result slot](docs/screenshots/crafting.jpg) |

## Run on Windows

Open PowerShell in the repository root. The repository bundles CMake, MinGW, GLFW, and GLAD.

```powershell
.\scripts\build.bat
.\bin\VoxelEngine.exe --opengl
```

Choose **Single Play** to start or continue your world. Open **Options** from the title or pause menu to change field of view, mouse sensitivity, chunk distance, texture set, projection, or shading.

```powershell
.\bin\VoxelEngine.exe --software
.\bin\VoxelEngine.exe --opengl --seed 42
```

The first command runs the CPU renderer. The second opens a world with a specific seed.

| Control | Action |
| --- | --- |
| `W A S D`, mouse | Move and look |
| Left click / Right click | Break blocks / place blocks or use a workbench |
| `1`–`9` or scroll | Select a hotbar slot |
| `E` / `Q` / `F` | Open inventory / drop selected item / eat selected food |
| `G` / `R` | Switch Creative and Survival / respawn |
| `Esc` / `F3` | Close inventory or pause / show renderer diagnostics |

## How it works

```text
Input → Application → DemoScene → GameplaySession + VoxelWorld
                          │
                          ▼
                    FrameBuilder
                          │
                      RenderFrame
                          │
                       RenderHost
                       ╱        ╲
              CPU rasterizer    OpenGL renderer
```

The entry point for voxel storage, generation, and streaming is [`src/voxel`](src/voxel). Render-frame assembly and both backends live in [`src/render`](src/render). Gameplay rules and the pixel interface live in [`src/gameplay`](src/gameplay) and [`src/ui`](src/ui).

## Benchmarks and tests

Benchmark mode uses the same fixed scene on both backends and writes per-frame results to `benchmark_results/`.

```powershell
.\bin\VoxelEngine.exe --opengl --benchmark
.\bin\VoxelEngine.exe --software --benchmark
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_regression_tests.ps1
```

The [test suite](tests) covers world saves, chunk streaming, gameplay, and CPU/GPU rendering parity. GPU parity tests can be built and run separately through CMake and CTest.

## Credits

Team F, Computer Graphics term project.

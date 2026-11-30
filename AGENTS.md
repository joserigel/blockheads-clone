# Blockheads Project Guide

## Project Direction

Blockheads is a C++20 / OpenGL 3.3 Core game aiming for a faithful 1:1 2.5D side-scrolling recreation of *The Blockheads* (Majic Jungle / Dave Frampton), adapted for desktop mouse/keyboard controls and offline-first progression. Treat `docs/GAME_DESIGN.md` as the target mechanics reference and `docs/ROADMAP.md` as the phased implementation sequence.

## Project Structure

Project design and milestone docs live in `docs/` (`docs/GAME_DESIGN.md`, `docs/ROADMAP.md`). Production C++ code lives in `src/`, with separate modules for startup, rendering, shaders, world data, and workers. Add tests under `tests/` or beside the modules they cover, and game assets in `assets/` as those systems are introduced. Keep rendering, world simulation, worker behavior, input, and UI code in focused modules. GLFW provides the window, OpenGL context, and event polling.

## Build, Run, and Development Commands

CMake builds the `blockheads` executable. Configure with `cmake -S . -B build`, build with `cmake --build build`, and run with `./build/blockheads`. The current CMake project requires C++20, OpenGL development files, GLFW 3.3 or newer, GLEW, and GLM; Assimp is fetched during initial configuration. The initial window is 800×600. Document platform-specific graphics dependencies as they are selected.

## Coding Style

Use C++20 and follow the Google C++ Style Guide. Use `#ifndef`/`#define` include guards named for the header path (for example, `BLOCKHEADS_SRC_WORLD_HPP_`); do not use `#pragma once`. Keep modules focused, and separate simulation and gameplay logic from rendering where practical so world and worker behavior can be reasoned about independently of OpenGL state. Add formatter or linter configuration when tooling is selected; avoid unrelated formatting changes.

## Testing Guidelines

Deterministic simulation tests live under `tests/` (`tests/world_tests.cpp`) and are registered with CTest against the `blockheads_sim` target (no OpenGL context required). Run the suite with `ctest --test-dir build --output-on-failure`. Prioritize deterministic world-generation, block/world operations, meshing, camera math, and worker-task logic as systems are added, and do not claim coverage requirements until the project defines them.

## Commit and Pull Request Guidelines

No Git history is available here to establish a commit convention. Use short, imperative commit subjects (for example, `Add worker task assignment`) and keep each change focused. Pull requests should explain the change and its purpose, list validation performed, and link related issues when applicable. Include screenshots or a short recording for visible game changes, and call out configuration or migration steps.

## Security and Configuration

Do not commit credentials, private keys, or local environment files containing secrets. Provide a sanitized example configuration when needed, and document required variables without including real values.

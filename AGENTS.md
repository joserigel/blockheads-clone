# Blockheads Project Guide

## Project Direction

Blockheads is intended to become an OpenGL game inspired by voxel sandbox games. Players should be able to explore and interact with a block-based world, with workers that can help gather resources, build, or carry out other useful tasks. Treat this as the project's design direction while implementation details are still being decided; avoid assuming specific game rules or technologies that are not documented yet.

## Project Structure

Production C++ code lives in `src/`, with separate modules for startup, rendering, world data, and workers. Add tests under `tests/` or beside the modules they cover, and game assets in `assets/` as those systems are introduced. Keep rendering, world simulation, worker behavior, input, and UI code in focused modules. GLFW currently provides the window, OpenGL context, and event polling.

## Build, Run, and Development Commands

CMake builds the `blockheads` executable. Configure with `cmake -S . -B build`, build with `cmake --build build`, and run with `./build/blockheads`. The current CMake project requires C++20, OpenGL development files, and an installed GLFW 3.3 or newer package; Assimp is fetched during initial configuration. The initial window is 800×600. Document platform-specific graphics dependencies as they are selected.

## Coding Style

Use C++20 and follow the Google C++ Style Guide. Use `#ifndef`/`#define` include guards named for the header path (for example, `BLOCKHEADS_SRC_WORLD_HPP_`); do not use `#pragma once`. Keep modules focused, and separate simulation and gameplay logic from rendering where practical so world and worker behavior can be reasoned about independently of OpenGL state. Add formatter or linter configuration when tooling is selected; avoid unrelated formatting changes.

## Testing Guidelines

There is no test framework or existing test suite yet. Add tests as tooling is introduced, prioritizing deterministic world-generation, block/world operations, and worker-task logic where those systems are implemented. Document the command contributors should use to run the suite, and do not claim coverage requirements until the project defines them.

## Commit and Pull Request Guidelines

No Git history is available here to establish a commit convention. Use short, imperative commit subjects (for example, `Add worker task assignment`) and keep each change focused. Pull requests should explain the change and its purpose, list validation performed, and link related issues when applicable. Include screenshots or a short recording for visible game changes, and call out configuration or migration steps.

## Security and Configuration

Do not commit credentials, private keys, or local environment files containing secrets. Provide a sanitized example configuration when needed, and document required variables without including real values.

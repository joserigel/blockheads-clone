# Blockheads Project Guide

## Project Direction

Blockheads is intended to become an OpenGL game inspired by voxel sandbox games. Players should be able to explore and interact with a block-based world, with workers that can help gather resources, build, or carry out other useful tasks. Treat this as the project's design direction while implementation details are still being decided; avoid assuming specific game rules or technologies that are not documented yet.

## Project Structure

This repository is currently a clean starting point with no application source, tests, or assets. As the project takes shape, keep production code under a clearly named source directory (such as `src/`), tests under `tests/` or beside the modules they cover, and game assets in `assets/`. Keep rendering, world simulation, worker behavior, input, and UI code in focused modules. Update this guide when the actual layout is established.

## Build, Run, and Development Commands

No build system or package manifest is present yet, so there are no repository commands to run. Once the OpenGL toolchain is selected, document setup and predictable commands for building, running, and testing the game here and in the README. Account for platform-specific graphics dependencies where needed.

## Coding Style

Follow the conventions of the selected language and graphics libraries. Use descriptive names and keep modules focused. Separate simulation and gameplay logic from rendering where practical so world and worker behavior can be reasoned about independently of OpenGL state. Add a formatter or linter configuration once a language stack is chosen; avoid unrelated formatting changes.

## Testing Guidelines

There is no test framework or existing test suite yet. Add tests as tooling is introduced, prioritizing deterministic world-generation, block/world operations, and worker-task logic where those systems are implemented. Document the command contributors should use to run the suite, and do not claim coverage requirements until the project defines them.

## Commit and Pull Request Guidelines

No Git history is available here to establish a commit convention. Use short, imperative commit subjects (for example, `Add worker task assignment`) and keep each change focused. Pull requests should explain the change and its purpose, list validation performed, and link related issues when applicable. Include screenshots or a short recording for visible game changes, and call out configuration or migration steps.

## Security and Configuration

Do not commit credentials, private keys, or local environment files containing secrets. Provide a sanitized example configuration when needed, and document required variables without including real values.

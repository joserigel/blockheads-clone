# Blockheads Clone
This Project is me just vibe-coding an old game called Blockheads that I used to play when I was in middle school. No copyright infringement intended, this won't be a naive copy
with all the original features. 

Credits to [Dave Frampton](https://bsky.app/profile/majicdave.bsky.social) as the original creator of Blockheads.

## Development

The C++ entry point is `src/main.cpp`. The current source tree separates game
startup, rendering, world data, and worker state into focused modules. GLFW opens
an 800×600 OpenGL window and draws a placeholder sky-colored frame.

Install the system dependencies first. On Ubuntu or Debian:

```sh
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
```

Then build with CMake. The first configure fetches Assimp; GLFW is provided by
the system package:

```sh
cmake -S . -B build
cmake --build build
./build/blockheads
```

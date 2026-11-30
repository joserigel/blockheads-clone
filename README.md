# Blockheads Clone
This Project is me just vibe-coding an old game called Blockheads that I used to play when I was in middle school. No copyright infringement intended, this won't be a naive copy
with all the original features. 

Credits to [Dave Frampton](https://bsky.app/profile/majicdave.bsky.social) as the original creator of Blockheads.

## Development

The C++ entry point is `src/main.cpp`. The current source tree separates game
startup, rendering, shaders, world data, and worker state into focused modules.
GLFW opens an 800×600 OpenGL 3.3 Core window using GLEW and GLM to render a
rotating placeholder block.

Install the system dependencies first. On Ubuntu or Debian:

```sh
sudo apt install build-essential cmake libglfw3-dev libglew-dev libglm-dev libgl1-mesa-dev
```

Then build with CMake. The first configure fetches Assimp; GLFW, GLEW, and GLM
are provided by the system packages:

```sh
cmake -S . -B build
cmake --build build
./build/blockheads
```

On Windows with MSYS2 UCRT64:

```sh
pacman -S --noconfirm --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-assimp
```

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS
cmake --build build
.\build\blockheads.exe
```

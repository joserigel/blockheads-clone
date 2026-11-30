# Blockheads Clone
This Project is me just vibe-coding an old game called Blockheads that I used to play when I was in middle school. No copyright infringement intended; the goal is a faithful 1:1 desktop recreation of *The Blockheads* in C++20 and OpenGL.

Credits to [Dave Frampton](https://bsky.app/profile/majicdave.bsky.social) as the original creator of Blockheads.

## Design & Roadmap

The project targets full gameplay parity with *The Blockheads* (2.5D cylindrical wrap-around world, multi-Blockhead action queuing, survival & temperature simulation, multi-tier crafting & electricity, dynamic fluids/lighting, and flora/fauna ecosystems), adapted for mouse/keyboard and offline-first play:

- **[Game Design Specification](docs/GAME_DESIGN.md):** Detailed 1:1 mechanics reference (world sizes & strata, 2.5D depth layers, lighting, Blockhead AI, crafting tree, flora/fauna, UI, and desktop controls).
- **[Implementation Roadmap](docs/ROADMAP.md):** Modular C++20 architecture and phased milestones from the current OpenGL scaffold to full parity.

## Development

The C++ entry point is `src/main.cpp`. The current source tree separates pure
simulation (`world`, `world_generator`, `lighting`, `world_clock`, `climate`,
`fluids`, `paint`, `electricity`, `storage`, `inventory`, `crafting`, `survival`,
`ecosystem`, `economy`, `game_rules`, `audio`, `persistence`, `chunk_mesh`,
`texture_atlas`, `camera`, `pathfinder`, `worker`, `worker_manager`) from
OpenGL rendering, audio playback, HUD, and GLFW input (`renderer`, `audio_playback`,
`shader`, `hud`, `input`, `game`). Launching the binary opens an 800×600 OpenGL
3.3 Core window with a complete 2.5D cylindrical world, up to 5 Blockheads,
industrial crafting & electricity grid, rails/boats/elevators/jetpacks, 148-color
paint, flora/fauna breeding & ecosystems, Trade Portal economy, Expert/Custom
game rules, synthesized SFX + piano music, HUD-less Camera mode, and save/load
persistence.

### Controls (Phase 7 Complete)

- **Queue Move / Mine / Place / Paint / Harvest / Attack:** `Left-Click` a tile, plant, or creature (`Left-Click` again to cancel queued tile)
- **Open Station / Trade Portal / Chest / Sleep / Refuel / Plant / Tame:** `Right-Click` (or `Left-Click` empty-handed) on stations, **Trade Portal**, chests, beds, steam generators, soil (to plant seeds/bulbs), or creatures (to feed/tame, shave Yak with **Razor**, scoop fish with **Tin Bucket**)
- **Switch / Customize Blockheads:** Click top-left portraits or press `G` to cycle Blockheads; `STYLE` in Profile changes appearance; recruit up to 5 at the **Portal**
- **Paint Colors (`[`, `]` or `<` / `>`):** Cycle all 148 paint colors while holding a **Paint Bucket**
- **Interrupt / Clear Queue:** `Left-Click` the Blockhead, `X`, or `Backspace`
- **Inventory & Equipment (`I` / `Tab` / `[I] BAG`):** `Left-Click` slots to pick up, swap, or stack items; `Right-Click` slots to quick-equip wearables or eat food
- **Select Hotbar / Basket Slots:** `1`–`7`, `Q` to cycle Basket sub-slots, or click slots directly
- **Survival Actions:** `P` (or click Portrait) Profile panel, `E` Eat food, `Z` Sleep/Wake, `M` Meditate (20× fast-forward)
- **Save / Load World:** `F5` quick-save to `saves/world.bhs`, `F9` quick-load
- **Settings Menu / Camera Mode / Help:** `Esc` or `MENU` toggles Settings (save/load, audio mute, Normal/Expert/Free Trade mode, Infinite Health, Exit); `F2` toggles HUD-less Camera Mode; `H` or `?` toggles Quick Guide
- **Day / Night & Time:** `N` to toggle Day/Night; hold `T` to fast-forward time
- **Pan & Zoom:** `W`/`A`/`S`/`D`, Arrow keys, or click-and-drag with mouse (`Left`/`Right`/`Middle`); scroll wheel or `+`/`-` to zoom to Map View
- **Toggle Camera Follow / Recenter:** `F` (or `[F] CAM`) to toggle follow; `C` or `Home` to snap to Blockhead

Install the system dependencies first. On Ubuntu or Debian:

```sh
sudo apt install build-essential cmake libglfw3-dev libglew-dev libglm-dev libgl1-mesa-dev
```

Then build with CMake. The first configure fetches Assimp; GLFW, GLEW, and GLM
are provided by the system packages:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/blockheads
```

On Windows with MSYS2 UCRT64:

```sh
pacman -S --noconfirm --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-assimp
```

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS
cmake --build build
ctest --test-dir build --output-on-failure
.\build\blockheads.exe
```

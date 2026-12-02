# Blockheads Clone
This Project is me just vibe-coding an old game called Blockheads that I used to play when I was in middle school. No copyright infringement intended.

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

## Multiplayer Hosting

Building with CMake produces both the game client (`blockheads`) and a headless dedicated server (`blockheads_server`). Multiplayer uses an authoritative **IPv4 UDP** protocol on port `17777` by default (supporting up to 15 remote players, plus the local host player when hosting from the game client).

### Option 1: Host from the Game Client (LAN / Co-op)

- **In-game UI:** Press `Esc` (or click `MENU`) → **LAN MULTIPLAYER (UDP)** → **HOST LAN GAME**. Click **STOP HOSTING** to close the server.
- **Command line:**

```sh
./build/blockheads --host --port 17777 --name "HostPlayer" --save saves/world.bhs
```

  - `--host` starts the UDP server immediately on launch.
  - `--port <N>` sets the UDP port (default `17777`).
  - `--name <str>` sets your player name (server appears as `<name>'s LAN`).
  - `--save <path>` sets the snapshot path used by quick-save (`F5`) and quick-load (`F9`). A fresh world is generated on startup, so press `F9` (or use **LOAD WORLD [F9]** in Settings) if you want to load an existing save before or during hosting.

### Option 2: Dedicated Headless Server (`blockheads_server`)

Run `blockheads_server` (or `.\build\blockheads_server.exe` on Windows) to host a world without opening a graphics window:

```sh
./build/blockheads_server --name "My Server" --port 17777 --world-size small --seed 1337 --mode normal --save saves/dedicated.bhs
```

Available flags:

- `--port <N>`: UDP listen port (default: `17777`)
- `--name <str>`: Server name shown in the LAN browser (default: `"Blockheads Dedicated"`)
- `--world-size <size>`: `tiny | small | normal` (default: `tiny`)
- `--seed <N>`: World seed (default: `1337`)
- `--mode <mode>`: `normal | expert | freetrade` (default: `normal`)
- `--save <path>`: Snapshot file to load on startup (if present) and save on exit

Press `Ctrl+C` (`SIGINT` / `SIGTERM`) to shut down gracefully and write the snapshot to `--save`.

### Joining a Hosted Game

- **LAN Browser:** Press `Esc` → **LAN MULTIPLAYER (UDP)** → **SCAN LAN SERVERS**, then click a discovered server to join.
- **Direct IP (UI):** In **LAN MULTIPLAYER (UDP)**, click the `IP:` box, enter an IPv4 address (e.g. `192.168.1.5:17777` or `127.0.0.1:17777`), and click **JOIN IP**.
- **Command line:**

```sh
./build/blockheads --connect 192.168.1.5:17777 --name "GuestPlayer"
```

  - `--connect <ip[:port]>` connects directly on launch (uses `--port` or `17777` if `:port` is omitted). Note that direct addresses must be an IPv4 address or `localhost` (DNS hostnames are not resolved).

### Firewall & Internet Hosting

- **LAN:** Allow **UDP port 17777** (or your custom `--port`) through your firewall on the host machine. LAN discovery broadcasts on UDP to that same port.
- **Over the Internet:** Forward **UDP port 17777** (or your custom `--port`) on your router to the host's local IP, then have players connect directly with your public IPv4 address via **JOIN IP** or `--connect <public-ipv4>:17777`.

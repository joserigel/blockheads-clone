# Blockheads Clone — Implementation Roadmap

This roadmap sequences the build-out of **Blockheads Clone** from the current OpenGL 3.3 Core scaffold to 1:1 parity with [GAME_DESIGN.md](GAME_DESIGN.md). Simulation modules must remain decoupled from OpenGL state so world, pathfinding, crafting, and AI systems can be unit-tested deterministically.

---

## Architecture & Module Map

```text
src/
├── main.cpp            # Entry point and top-level error handling
├── game.{hpp,cpp}      # Fixed-timestep simulation loop & module orchestration
├── world/              # Pure simulation: cylindrical grid, 32x32 chunks, terrain, fluids, lighting, climate
├── worker/             # Pure simulation: Blockheads, action queue, A* pathfinding, survival stats, inventory
├── crafting/           # Pure simulation: recipes, benches, Portal/Workbench tiers, electricity grid, Trade Portal
├── ecosystem/          # Pure simulation: trees, crops, tulip genetics, 9 fauna behaviors & breeding
├── render/             # OpenGL 3.3 Core: Shader, Camera, chunk mesh builder, 2.5D renderer, Map View, sky/clouds
├── input/              # GLFW keyboard/mouse bindings, tile picking, pan/zoom gestures
├── ui/                 # HUD: Blockhead portraits, 7-slot hotbar + baskets, profile, bench crafting popup
└── persistence/        # Chunk & entity serialization (save/load worlds)
tests/                  # Deterministic C++ unit & integration tests (CTest)
assets/                 # Textures/atlases, shaders, fonts, 3D models (Assimp), ambient SFX & piano tracks
```

*(Small early modules can live directly under `src/` and move into subdirectories as systems grow.)*

---

## Phased Milestones

### Phase 0 — Project Scaffold & First Rendered Block *(Done)*
* CMake C++20 build with OpenGL 3.3 Core, GLFW, GLEW, GLM, and Assimp.
* RAII `Shader` wrapper and minimal VAO/VBO pipeline rendering a rotating 3D grass/dirt cube.

### Phase 1 — 2.5D Chunked World, Terrain Slice & Camera *(Done)*
* **World Data:** Implement 3-layer tiles (Foreground, Mid-ground, Backwall), `32×32` chunk storage, and cylindrical horizontal wrap-around (`wrapX`).
* **Starter Generator:** Deterministic layered terrain (air, grass, dirt, stone, magma floor) for quick visual iteration.
* **2.5D Meshing & Renderer:** Batched chunk meshing with hidden-face culling and subtle 3D depth bevels for foreground vs. recessed backwall planes.
* **Camera & Input:** Mouse-drag / WASD panning, smooth scroll-wheel zoom all the way out to **Map View** (pixelated tiles, full vertical slice), and unit tests in `tests/` for wrap-around coordinates and world generation.

### Phase 2 — Tile Picking, Action Queue & First Blockhead *(Done)*
* **World Picking:** Screen-to-tile raycasting across the 2.5D projection, distinguishing foreground vs. backwall targets and drawing Green/White/Red tool-match outlines.
* **Worker & Queue:** Implement the first Blockhead with click-to-queue commands (move, mine, place), click-queued-tile cancellation, and spinning-gears pathfinding indicator.
* **Pathfinding:** Grid A* with cylindrical wrap-around, 1-block auto-stepping, and bare-backwall vertical climbing.
* **Visuals:** Animated Blockhead placeholder mesh/model and in-world queued action overlays.

### Phase 3 — Backwall Rules, Lighting & Day/Night Cycle *(Done)*
* **Backwall Rules:** Auto-generating backwalls on solid placement (~8–10 blocks downward, blocked by Reinforced Platforms) and enforcing the **2-exposed-sides** backwall removal rule.
* **Lighting Engine:** Chunk-aware light propagation supporting celestial ambient, **4–5 block solid-earth penetration**, glass/paint light transmission, and emissive/torch radii (Torch ~9, Oil Lantern ~20, Steel Lights ~24, Ice Torch).
* **Exploration Fog-of-War:** Unvisited chunks remain blackened on the map until explored; dug caves fall dark without local lights.
* **Time & Sky:** 20-minute day/night cycle, sun/8-phase moon/stars, latitude-based celestial arcs, and parallax clouds.

### Phase 4 — Core Survival & Early Crafting Loop *(Done)*
* **Inventory & Equipment:** 7-slot hotbar + 1 active hand slot (99 stack), expandable **Baskets** (4 sub-slots each, max 28), and 4 body wearable slots.
* **Survival Simulation:** 5 core bars (Health, Happiness speed scaling, Hunger, Energy with Golden buffer, Environment), conditional Air bar, and Death Bar → item drop → Portal regeneration.
* **Early Tech Tree:** Spawn **Portal** (starter Workbench warp), **Workbench Lv 1–2**, **Campfire**, **Tool Bench**, **Woodwork Bench**, **Craft Bench**, **Kiln**, **Furnace**, Wooden/Soft Beds, and universal **20× sleep/meditation fast-forward**.
* **UI:** Top-left Blockhead portrait, Profile panel (stats + Meditate), bottom hotbar, and bench crafting popup with quantity slider and progress ring.

### Phase 5 — Full World Generation, Biomes, Climate & Fluids *(Done)*
* **World Gen Parity:** All 5 world sizes (`1/16×` to `16×`), generation config sliders, 4 cardinal landmarks at 90° intervals with artifact wearables (`North Pole Hat`, `Sunrise Hat`, `South Pole Boots`, `Sunset Skirt`), undulating **Magma Core** (~25-block heat radius), caves, limestone/marble/sandstone/red marble/granite/black sand/lapis/basalt strata, all ores, 5 gem tiers, Time Crystal veins, Golden Chests, and **Sky Islands**.
* **Climate & Weather:** 4-season cycle (`Spring`/`Summer`/`Autumn`/`Winter`), latitude/altitude/depth/fixture temperatures, Clear/Overcast/Rain/Snow weather with precipitation particles, and freezing/overheating effects.
* **Fluid Physics:** Volume-conserving finite water flow (`0..8` levels) with sloped partial-water rendering, fragile light dislodging (vs. waterproof Steel Lanterns), Water + Magma → **Basalt** (and partial boiling), and water ↔ **Ice** freezing/melting.

### Phase 6 — Multi-Blockhead, Industrial Tier, Transport & Paint *(Done)*
* **Multi-Worker (Up to 5):** `WorkerManager` Portal recruitment (50/100/150/200 TC + fruit), appearance customization (`STYLE`), portrait switching/`G`, universal 20× sleep fast-forward across all Blockheads, and **Tin Foil Hat** autonomous AI.
* **Full Crafting & Electricity:** Portal upgrades Lv 1–6 (Amethyst → Diamond + Gem Pickaxe `2×..6×` yield multipliers), Workbench Lv 3–4, Tailor/Dye/Mixing/Press/Builders/Metalwork/Armor/Train Yard/Refinery/Electric Sluice/Egg Extractor, **Steam Generator**, **Solar Panel**, **Flywheel**, and **Copper Wire** 40-block power grid.
* **Traversal & Storage:** Ladders (fluid-dislodgeable), stairs, doors/trapdoors, **Electric Elevators**, Wooden Boats, **Rail Handcars**, **Steam Locomotives**, **Jetpacks**, Safes (ownership + content retention), Display Cabinets, Feeder Chests, synced **Portal Chests**, Golden Beds (`25×`), and 31×31 **Ownership Signs**.
* **Painting:** Pigment pressing/mixing and **148-color** Paint Buckets (128 uses) + Paint Stripper on foreground blocks, backwalls, and light-transmitting glass.

### Phase 7 — Ecosystem, Economy, Modes, Audio & Persistence *(Done)*
* **Flora:** All 9 trees (genetics, 4-day fruiting, climate/soil/compost rules), 10 ground/aquatic crops (Chilli warmth & glow, Kelp, Vines, Cactus, Wheat, Corn, etc.), and **Tulip** bulb cloning vs. seed cross-pollination hybrids.
* **Fauna:** All 9 creatures (Dodo mutation tree + Egg Extractor, 12-color Donkey → **Unicorn** breeding with infinite jump & no fall damage, Yak shaving, Dropbear, Scorpion, Fish, Shark, gold-coin **Cave Troll** taming/breeding).
* **Economy & Game Modes:** Copper/Gold/Platinum coins, **Trade Portal** (Lv 1–6, dynamic supply/demand, 25% sell ratio, discovery gating, jobs), **Custom Rules**, and **Expert Mode**.
* **Polish:** Ambient SFX + periodic classical piano soundtrack, HUD-less Camera mode (`F2`), crisp pixel-snapped UI typography & item cards, paginated crafting, and deterministic chunk/entity save persistence (`F5`/`F9`).

---

## Verification & Testing Strategy

Every simulation phase should ship alongside deterministic unit tests under `tests/` (integrated via CTest) covering:
1. Cylindrical wrap-around indexing, chunk coordinates, and deterministic seeded terrain generation.
2. Backwall auto-fill and 2-exposed-sides removal rules.
3. Finite fluid conservation, freezing/melting, and Water + Magma → Basalt transitions.
4. Light propagation (solid 4–5 block bleed, artificial radii, glass transparency).
5. A* pathfinding across wrapped world edges, ladders, stairs, doors, and elevators.
6. Inventory/basket capacity, tool-tier hardness/yield formulas, crafting consumption, and survival/temperature state transitions.

# Blockheads Clone — Game Design Specification

This document defines the 1:1 target mechanics for **Blockheads Clone**, a C++20 / OpenGL 3.3 Core recreation of *The Blockheads* (originally created by Dave Frampton / Majic Jungle). It is adapted for desktop mouse/keyboard play and offline-first progression without real-money microtransactions.

---

## 1. Vision & Scope

* **Core Experience:** A 2.5D side-scrolling voxel sandbox combining tile-based exploration, mining, and crafting with multi-worker ("Blockhead") autonomous task queuing and survival management.
* **Faithfulness & Desktop Adaptation:**
  * Gameplay, world structure, recipes, progression, survival stats, and ecosystems aim for 1:1 parity with *The Blockheads* (v1.7 feature set).
  * Touch gestures (tap-to-queue, drag-to-pan, pinch-to-zoom) map cleanly to desktop mouse and keyboard controls.
  * Real-money IAPs are omitted; **Time Crystals (TC)** remain an in-world minable underground crystal and Meditation reward, while **Custom Rules** and **Expert Mode** are available offline out of the box.

---

## 2. World Structure, Generation & Climate

### 2.1 Cylindrical Grid & Dimensions
* **Coordinate System:** 2D `(X, Y)` tile grid partitioned into **32×32** spatial chunks.
* **Horizontal Wrap-Around:** Worlds loop seamlessly east–west like a cylindrical planet circumference (`x mod width`). Walking continuously in one direction returns the Blockhead to the origin.
* **Fixed Vertical Height:** **~1,024 blocks** from the Magma Core (`y ≈ 0`) through Sea Level (`y ≈ 512`) up into Outer Space (`y ≈ 1,024`).
* **Selectable World Sizes:**

| Preset | Horizontal Circumference | Vertical Height | Sea Level |
| :--- | :--- | :--- | :--- |
| **1/16× (Tiny)** | 1,024 blocks | ~1,024 blocks | ~512 |
| **1/4× (Small)** | 4,096 blocks | ~1,024 blocks | ~512 |
| **1× (Normal / Default)** | 16,384 blocks | ~1,024 blocks | ~512 |
| **4× (Huge)** | 65,536 blocks | ~1,024 blocks | ~512 |
| **16× (Extra Huge)** | 262,144 blocks | ~1,024 blocks | ~512 |

* **Generation Sliders:** World Size, Terrain (roughness/mountains/caves), Oceans, Temperature, Rainfall, Plants/Trees, Caves, Ores, Treasures, and Sky Islands.

### 2.2 Cardinal Landmarks (90° Intervals)
Four unique pillars generate around the world circumference at exact **1/4-world intervals**, each topped with an indestructible, uncraftable artifact wearable:

| Landmark | Position | Artifact Reward | Effect |
| :--- | :--- | :--- | :--- |
| **North Pole** | 0° | *North Pole Hat of Warmth* | Prevents freezing in cold biomes |
| **East Equator** | 90° | *Sunrise Hat of Fullness* | Locks Hunger at 100% (no drain) |
| **South Pole** | 180° | *South Pole Boots of Speed* | Major movement speed boost |
| **West Equator** | 270° | *Sunset Skirt of Happiness* | Locks minimum Happiness at ≥ 50% |

### 2.3 Vertical Strata & Underground Generation
1. **Outer Space (~1,000+ height):** Vacuum with no oxygen (depletes the Air bar); reached via Jetpacks.
2. **Upper Sky & Floating Sky Islands:** Elevated islands above cloud layers hosting jewel trees, hanging grape vines, chests, and biome-appropriate hazards (e.g., desert sky scorpions).
3. **Surface Terrain (centered near Sea Level ~512):** Topmost Dirt (up to ~10 blocks deep) or Sand/Black Sand, sculpted into oceans, beaches, forests, jungles, deserts, tundra, and alpine peaks.
4. **Subterranean Strata (~512 blocks thick):**
   * Primary host **Stone**, intersected by curved **Limestone** veins (rare Lime drop), **Marble** / **Red Marble**, **Sandstone**, **Lapis Lazuli**, **Granite**, and deep **Basalt**.
   * Expanding cave networks containing subterranean pools, ice pockets, ores (Coal, Copper, Tin, Iron, Gold, Platinum, Titanium, Oil), **Time Crystal** blocks, **Golden Chests**, natural **Trade Portals**, and **Cave Trolls**.
   * **Five Gem Tiers (shallow → deep):** Amethyst → Sapphire → Emerald → Ruby → Diamond.
5. **Magma Core (bottom boundary):** Undulating molten Magma layer. Approaching within **~25 blocks** emits extreme heat (Blockheads smoke, armor degrades, and health drops without Ice Armor or Ice Torches).

### 2.4 Fluid & Ice Physics
* **Volume-Conserving Water:** Finite liquid that flows downward and spreads laterally into partial-height tiles without duplicating total volume. Flowing water pushes dropped items, buoys boats, and **dislodges ladders and Oil Lanterns**.
* **Freezing & Melting:** Standing water freezes into solid **Ice** in cold climates/winter/snow (partial water freezes into a full ice block) and melts back when warmed.
* **Magma Interaction:** ≥1 full block of water meeting Magma converts both into **Basalt**; smaller amounts boil into steam. Heating water with campfires, furnaces, or magma creates **steaming water** that heals partially immersed Blockheads.

### 2.5 Time, Seasons, Climate & Astronomy
* **Day/Night Cycle:** **1 in-game day = 20 real-world minutes** at 1× speed.
* **Universal 20× Fast-Forward:** Whenever **every** active Blockhead is simultaneously sleeping or meditating, time automatically runs at **20× speed** (1 in-game day = 1 real minute).
* **Seasons:** **1 in-game year = 4 in-game days** (1 day each for Spring, Summer, Autumn, Winter), controlling tree blossoms/leaf drop, ambient temperature, snowfall, and ocean freezing.
* **Latitude & Altitude Temperature:** Equators (90° / 270°) stay tropical/warm (water never freezes); Poles (0° / 180°) stay permanently frozen; mid-latitudes cycle across all 4 seasons. High peaks turn snowy; deep caves warm up near Magma.
* **Weather:** Clear, Overcast (dimmed light), Rain (drains unsheltered Environment), and Snow (accumulates and freezes exposed water).
* **Celestial Trajectories:** Sun, 8-phase Moon, Stars, and parallax Clouds move across the sky at an angle determined by latitude (horizontal left→right at North Pole, right→left at South Pole, vertical up/down at East/West Equators, diagonal in between).

---

## 3. 2.5D Rendering, Lighting & Camera

### 3.1 2.5D Visual Planes
Gameplay is strictly 2D on `(X, Y)`, rendered in OpenGL 3.3 Core with perspective depth so blocks expose top, bottom, and side bevels angled toward the camera center across **4 depth layers**:
1. **Foreground:** Solid blocks, liquids, doors, and Blockheads.
2. **Mid-ground:** Non-collidable interactive objects (trees, crops, workbenches, furniture, ladders, stairs, elevators).
3. **Background (Backwall):** Recessed wall tiles behind foreground space that seal shelters, anchor wall-mounted items/stairs/benches, and reflect interior light.
4. **Sky / Celestial Layer:** Dynamic sky gradient, sun, 8-phase moon, stars, and multi-layer parallax clouds.

### 3.2 Lighting, Shadows & Fog-of-War
* **Natural Ambient Light:** Driven by Sun, Moon, Stars, and Weather attenuation.
* **Solid-Block Penetration:** Light bleeds **4–5 blocks** into solid earth before dropping to pitch black, letting players spot nearby ores and caverns.
* **Glass & Paint:** Glass, Black Glass, and Windows transmit daylight indoors (supporting indoor trees and Environment comfort). Paint tints surfaces without blocking glass light transmission.
* **Artificial & Emissive Light Sources:**
  * **Basic Torch:** ~9-block radius (non-flammable around wood).
  * **Oil / Clay Lantern:** ~20-block radius (pops off in water).
  * **Steel Lantern / Downlight / Uplight:** ~24-block radius; directional beams; **waterproof**.
  * **Gem Chandeliers:** Bright multi-tier interior lights.
  * **Ice Torch:** Natural cold-cave light that **cools surrounding blocks**.
  * **Passive Glows:** Magma, gems, unmined Gold Nuggets, Time Crystals, mature Chilli plants, Portals, and active Campfires/Furnaces/Kilns.
* **Exploration Fog-of-War:** Unvisited chunks remain completely unrevealed/black on the map until a Blockhead explores near them. Explored underground tunnels stay mapped structurally, but fall dark locally without an active light source.

### 3.3 Camera & Map View
* **Camera Modes:** Smoothly tracks the selected active Blockhead by default; dragging pans freely anywhere in the explored world.
* **Continuous Zoom → Map View:** Zooming out transitions smoothly through gameplay scales into **Full-World Map View**, which strips block textures to single-pixel colors, disables nighttime darkness for readability, fits nearly the entire **~1,024-block vertical span** on screen, and displays **oversized Portal icons** and **Blockhead name labels**.
* **In-Game Camera Mode:** Crafted Camera item hides all HUD elements for unobstructed pan/zoom screenshots.

---

## 4. Block System, Layering & Painting

### 4.1 Tile Layers & Placement Rules
* **No Falling Solid Blocks:** Sand, Black Sand, and Dirt do **not** fall under gravity.
* **Inferred Layer Placement (No Manual Toggle):**
  * Placing a solid block in open air places a foreground block and automatically generates a matching **backwall** behind it, auto-filling downward **~8–10 blocks** to the next solid block or backwall below.
  * **Reinforced Platforms** explicitly block downward auto-backwall generation.
  * Mining a solid foreground block leaves its backwall intact.
* **Backwall Removal ("Two-Exposed-Sides Rule"):** A backwall tile can only be mined when at least **2 of its 4 cardinal edges** border open empty space (excluding unbreakable natural bedrock/portal-base backwalls).
* **Tool-Match Outlines:** Targeting a block highlights it **Green** (optimal tool: fast + full yield), **White** (neutral/hand), or **Red** (wrong tool: slow + extra durability wear).

### 4.2 Hardness, Mining Speed & Bonus Drops
* **Stone Benchmark:** Bare Hand (**1,024 hits**) → Flint Pickaxe (**128 hits**) → Stone Pickaxe (**64 hits**) → Steel Pickaxe (**2 hits**).
* **Ore Yield:** Pickaxes drop **3 ores** per ore block vs. **1** by hand (**2×** in Expert Mode).
* **Gem Pickaxes (Final-Hit Multiplier):** Multiply drops on the **breaking strike** — Amethyst **2×**, Sapphire **3×**, Emerald **4×**, Ruby **5×**, Diamond **6×** (including up to 18 TC from Time Crystal blocks).
* **Gold Tools (Per-Strike Roll):** Gold Pickaxe rolls bonus ores/gems/TC per hit on stone; Gold Spade rolls bonus seeds per hit on dirt; Magnet speeds up Black Sand digging with bonus Iron Ore.

### 4.3 Interactive Blocks & 148-Color Painting
* **Structural & Utility:** Wood/Iron **Doors** & **Trapdoors**, **Ladders**, **Stairs**, **Columns**, **Elevator Shafts** + **Electric Elevator Motors**, **Signs**, and **Ownership Signs** (31×31 block claim radius).
* **Painting:** Crush raw materials at a Press into Pigments → mix `1 Tin Bucket + 5 Oil + 1–3 Pigments` at a Mixing Bench into **148 unique Paint Buckets** (**128 uses** each). Paint applies to solid blocks, backwalls, glass, and functional furniture (ladders, beds, chests, shelves, signs, stairs); **Paint Stripper** cleans paint off.

---

## 5. Blockheads (Workers), Action Queue & Survival

### 5.1 Recruitment, Customization & Simulation
* **Up to 5 Blockheads:** Spawned at the **Portal**.
  * 1st Blockhead: **Free** (starts with Flint Spade, Basket, food in Normal mode; empty-handed in Expert mode).
  * 2nd–5th Blockheads: **50 / 100 / 150 / 200 TC** + randomized fruit requirement.
* **Customization:** Name, gender, expression, hairstyle, skin/hair/clothing colors (renameable anytime via profile).
* **Simultaneous Simulation:** All Blockheads execute queues concurrently across the world and continue simulating based on elapsed time when out of focus.

### 5.2 Action Queue & Traversal Hierarchy
* **Click-to-Queue Autopilot:** Players click world tiles, resources, mobs, or benches to append sequential actions (move, mine, place, harvest, craft batch via quantity slider, eat, sleep, meditate, attack).
  * Clicking an already-queued tile **cancels** that step.
  * Clicking a Blockhead interrupts/clears active work.
  * A **spinning gears** icon indicates active pathfinding computation.
* **Supported Traversal Modes:**
  1. Walk & auto-step **1-block** ledges.
  2. Slow vertical climbing along any bare **backwall** surface.
  3. **Ladders**, **Stairs**, and horizontal **Trapdoors**.
  4. **Swimming** (consumes Air bar underwater) & **Boats** (fast unpowered surface travel).
  5. **Mounts:** Tamed **Donkeys** (Carrot on a Stick) and **Unicorns** (infinite jump height, zero fall damage).
  6. **Railways:** Self-propelled **Rail Handcars** (rail jumps/ramps) and coal-fired **Steam Locomotives** with Passenger/Freight cars between **Train Stations**.
  7. **Electric Elevators:** High-speed vertical shafts driven by powered Elevator Motors.
  8. **Jetpacks:** Fuel-powered free flight (~1 in-game day per tank), hovering, and Sky Island traversal.

### 5.3 Survival Needs, Temperature & Death
* **5 Core Stats:**
  1. **Health:** Reduced by combat, falls, drowning/space suffocation, starvation, extreme temperature, or excessive chillies; restored by eating food or standing partially in **steaming water**.
  2. **Happiness:** Governs movement, mining, and crafting speed; tracks Hunger, Energy, and Environment (capped by current Health unless wearing the *Sunset Skirt of Happiness*).
  3. **Hunger:** Continuous drain; at 0, Health drains via starvation.
  4. **Energy:** Drains during actions; at 0 + low Happiness, Blockhead refuses work or collapses. Restored via **Sleep** (Floor **1×**, Wooden Bed **2×**, Soft Bed **5×**, Golden Bed **25×**) or **Coffee**; full bed rest / coffee grants a **Golden Energy buffer**. **Meditation** (15 real minutes on a solid block) halts Hunger/Energy drain, boosts Environment, grants 1–3 random bonus items, and counts toward 20× sleep fast-forward.
  5. **Environment:** Drains in darkness, rain, snow, and extreme temperatures; improved by enclosed shelter (walls + roof + backwalls + doors), lighting, and thermal gear.
* **Conditional Air Bar:** Appears underwater and in Space; eating **Kelp** restores ~50% Air underwater.
* **Temperature Regulation:** Cold causes shivering/damage (countered by Campfires, Fur/Leather, North Pole Hat, or Chillies +10°C); Heat near Magma causes smoke/damage (countered by **Ice Armor** or **Ice Torches**).
* **Death & Portal Regeneration:** Hitting 0 Health triggers a brief **Death Bar** warning before dropping carried items on the ground and regenerating back at the Portal over **~10 minutes** (or instant TC revive, or optional permanent R.I.P. removal).

---

## 6. Inventory, Storage & Equipment

* **Personal Inventory:** **7 primary hotbar slots + 1 active hand slot** (99 stack limit per slot).
* **Baskets:** Placing a Basket in a primary slot expands it into **4 sub-slots** (up to **28 portable slots** total; nested baskets do not expand).
* **Containers:**
  * **Wooden Chest** (16 slots), **Golden Chest** (16 slots, world-gen loot), **Feeder Chest** (16 slots, auto-feeds nearby animals), **Shelf** (4 slots, wall-mounted visual display).
  * **Portal Chest** (16 slots, Diamond Portal craft; cross-world/cross-distance synced inventory).
  * **Safe** & **Display Cabinet** (16 slots, owner-locked; Safe retains contents when picked up).
* **4 Wearable Slots (Head, Torso, Legs, Feet):**
  * **Thermal Clothing:** Linen → Leather → Fur.
  * **Armor Tiers:** Tin → Iron → Gold → **Ice** (cools against Magma, decays fast in heat) → Carbon Fiber → **Titanium**.
  * **Utility Wearables:** **Jetpack** (Torso flight), **Tin Foil Hat** (Head; enables autonomous mining/exploration AI), and the 4 indestructible Pole/Equator artifacts.

---

## 7. Crafting Progression, Electricity & Economy

### 7.1 Portal & Workbench Spine
* **Portal (Levels 1–6):** Base Portal warps Blockheads and the starter Workbench (`1 Dirt`), then upgrades via **Amethyst (+20 TC) → Sapphire (+40 TC) → Emerald (+60 TC) → Ruby (+80 TC) → Diamond (+100 TC)** to unlock Gem Pickaxes, Portal Chest, and Golden Bed.
* **Workbench (Levels 1–4 in Normal; extended tiers in Expert):**
  * **Lv 1 (Base):** Campfire, Woodwork Bench, Craft Bench, Tool Bench.
  * **Lv 2 (`5 Stone`):** Tailor's Bench, Kiln, Furnace, Press, Portal, Compost Bin, Easel, Builder's Bench.
  * **Lv 3 (`5 Bronze Ingots`):** Shop, Metalwork Bench, Dye Bench, Mixing Bench, Armor Bench, Train Yard.
  * **Lv 4 (`5 Steel Ingots`):** Electric/Industrial tier — Steam Generator, Flywheel, Solar Panel, Electric Stove/Kiln/Furnace/Metalwork Bench/Press/Sluice, Egg Extractor, Refinery.

### 7.2 Specialized Benches, Tools & Electricity
* **Tool & Weapon Tiers:**
  * **Pickaxes (12):** Flint → Stone → Bronze → Iron → Steel → Gold → Titanium + 5 Gem Pickaxes.
  * **Spades (7):** Flint → Stone → Tin (1-hit dirt) → Iron → Steel → Gold → Titanium.
  * **Machetes (5):** Flint → Bronze → Iron (1-swing crop clear, no wear) → Steel → Titanium.
  * **Axes (7):** Flint → Stone → Bronze → Iron → Steel → Gold → Titanium.
  * **Weapons & Utility:** Flint Spear, Bronze/Iron/Titanium Swords, Copper Bow (Arrows), Gold Bow (Poison Arrows), Magnet, Tin Bucket, Razor, Fishing Rod, Saddle / Carrot on a Stick.
* **Electricity Grid:**
  * **Generators:** **Steam Generator** (Wood = 1, Charcoal = 2, Coal = 5 fuel units; emits heat) and **Solar Panel** (cloudless direct daylight).
  * **Storage & Wiring:** **Flywheels** buffer burst power; **Copper Wire** (and metal blocks) transmit power over **~30–50 blocks**.

### 7.3 Economy, Custom Rules & Expert Mode
* **Coins:** **100 Copper = 1 Gold**, **100 Gold = 1 Platinum**.
* **Trade Portal (Levels 1–6):** Dynamic local supply/demand pricing (buying raises price, selling lowers price; **25% sell-to-buy ratio**; discovery-gated purchases; automated Job Listings).
* **Custom Rules:** Toggles for Infinite Health, Death Drops, Hunger/Happiness rules, Tool/Clothing Decay, Mob Difficulty, Day/Night Cycle, World Gen Sliders, and **"Free / All Items" Trade Portals** (disables natural TC block spawning and Portal Chests).
* **Expert Mode:** Empty-handed start, no Meditation or Portal Chests, 2× mob health, 2× ore tool yield (down from 3×), extended Workbench tiers, and Trade Portal/teleportation locked behind a Diamond Portal.

---

## 8. Flora & Fauna Ecosystem

### 8.1 Flora & Tulip Genetics
* **Growth Rules:** Trees/crops need Soil (Dirt, Sand/Black Sand for Cactus, ≥4-deep underwater for Kelp; **Compost** accepts any plant and boosts growth/size), sufficient Light, and compatible Temperature (mismatch kills planted seeds unless sheltered/heated). Mature trees fruit every **~4 game-days** and pass growth/size genetics to seeds.
* **Trees (9):** Pine, Apple, Cherry, Maple, Lime, Orange, Mango, Coffee (Coffee Cherry), Coconut (Palm).
* **Crops:** Flax, Carrot, Chilli Pepper (faint red glow; +10°C when eaten), Sunflower (night glow), Kelp (restores underwater Air), Vines, Tomato Vines, Cactus (Prickly Pear), Wheat, Corn.
* **Tulips:** Wild colors (Red, Yellow, White, Blue, Sky-Island Purple). **Bulbs** clone an exact flower; **Seeds** cross-pollinate adjacent plants to breed hybrid/gradient mutations.

### 8.2 Fauna, Taming & Breeding (9 Creatures)

| Creature | Habitat / Spawn | Drops & Role | Taming & Breeding |
| :--- | :--- | :--- | :--- |
| **Dodo** | Near Apple Trees | Raw Meat, Feathers, mutant resource drops | Tame with Apples; breeds along a **material mutation tree** (Dirt/Wood/Stone → Ores/Gems → Rainbow Dodo) for Egg Extractor |
| **Donkey** | Near Carrots (warm) | Rideable mount (Carrot on a Stick) | Tame with Carrots; **12-color breeding chain** → breeds **Unicorn** at Rainbow tier |
| **Unicorn** | Bred from Rainbow Donkey | Fast mount, sparkles, **infinite jump, no fall damage** | Tame/breed with Rainbow Cakes through the same **12-color chain** |
| **Yak** | Cold/mountain Wheat | Shaved with Razor (*Yak Shaving*), Milk, Horns, Leather | Tame with Wheat; cageable |
| **Dropbear** | Pine / Maple canopies | Hostile ambush predator; drops Fur & Leather | Tame with Pine Cones; cageable |
| **Scorpion** | Desert Cacti (nocturnal) | Hostile melee + poison ranged; drops Poison | Tame with Prickly Pears; cageable |
| **Fish** | Water with Kelp | Caught via Fishing Rod or live in Tin Bucket | Fed Kelp |
| **Shark** | Deep oceans | Hostile aquatic predator | Young sharks scoopable in Bucket; adults uncageable |
| **Cave Troll** | Deep caves / Ice Torches | Heavy boss mob; drops **Ice Armor**; uncageable | Tame by feeding ~10 Gold Coins; tamed pairs breed |

---

## 9. UI, Desktop Controls & Audio

### 9.1 HUD Layout
* **Top-Left:** Active Blockhead portraits (up to 5) with compact Health/Happiness indicators and status alerts; clicking opens the full **Profile Panel** (5 stat bars, Meditate button, 4 wearable slots, rename).
* **Bottom Bar:** **7 primary inventory slots + 1 active hand slot**; clicking a Basket opens its 4 sub-slots.
* **Top-Right:** Pause/Settings menu (save/exit, audio, rules).
* **In-World & Popups:** Color-coded target tile outlines, queued-action overlays, spinning-gears pathfinding indicator, and **Crafting Bench Popups** (tier recipes, upgrade button, quantity slider, real-time progress ring).

### 9.2 Desktop Mouse & Keyboard Mapping

| Action | Desktop Input |
| :--- | :--- |
| **Queue Move / Mine / Place / Interact** | `Left-Click` on world tile, object, or mob |
| **Cancel Queued Tile Action** | `Left-Click` an already-queued tile |
| **Interrupt / Select Blockhead** | `Left-Click` Blockhead or `F1`–`F5` / portrait |
| **Center Camera on Active Blockhead** | `Double-Click` Blockhead portrait or `C` |
| **Pan Camera Freely** | `Right-Drag` / `Middle-Drag` or `W/A/S/D` / `Arrow Keys` |
| **Continuous Zoom (Gameplay ↔ Map View)** | `Mouse Scroll Wheel` (`+` / `-`) |
| **Select Hotbar Slot** | `1`–`7` keys or `Left-Click` hotbar slot |
| **Pause / Menu** | `Esc` or `Space` |

### 9.3 Audio Direction
* **SFX:** Tactile mining/chopping/crafting impacts, water splashes, ambient wind, cave echoes, and alert cues (e.g., Death Bar warning).
* **Music:** Sparse, peaceful public-domain classical piano tracks (in the spirit of Erik Satie's *Gymnopédie No. 1*) triggered periodically during exploration.

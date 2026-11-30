#include "chunk_mesh.hpp"
#include "climate.hpp"
#include "fluids.hpp"
#include "inventory.hpp"
#include "survival.hpp"
#include "worker.hpp"
#include "world.hpp"
#include "world_clock.hpp"
#include "world_generator.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        std::exit(1);
    }
}

int SumWaterVolume(const blockheads::World& world,
                   int min_x,
                   int max_x,
                   int min_y,
                   int max_y) {
    int sum = 0;
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            sum += static_cast<int>(world.GetWaterLevel(x, y));
        }
    }
    return sum;
}

void TestWorldSizesAndLazyLargeWorld() {
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kTiny) == 1024,
           "1/16x size must be 1024");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kSmall) == 4096,
           "1/4x size must be 4096");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kNormal) == 16384,
           "1x size must be 16384");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kHuge) == 65536,
           "4x size must be 65536");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kExtraHuge) == 262144,
           "16x size must be 262144");

    blockheads::WorldConfig normal_cfg;
    normal_cfg.width = blockheads::WorldCircumference(blockheads::WorldSize::kNormal);
    normal_cfg.seed = 4242;
    blockheads::World large_world;
    large_world.Initialize(normal_cfg);
    Expect(large_world.Width() == 16384, "1x world width should initialize lazily");
    const int lm_x = large_world.LandmarkX(1);
    const int cx = lm_x / blockheads::kChunkSize;
    const int cy = large_world.SeaLevel() / blockheads::kChunkSize;
    large_world.EnsureRegionGenerated(cx - 1, cx + 1, cy - 1, cy + 2);
    Expect(large_world.FindChunk(cx, cy) != nullptr,
           "1x world should generate chunks lazily on demand");
}

void TestLandmarksAndArtifactBuffs() {
    blockheads::WorldConfig cfg;
    cfg.seed = 1337;
    blockheads::World world;
    world.Initialize(cfg);

    for (int i = 0; i < 4; ++i) {
        const int lx = world.LandmarkX(i);
        bool found_chest = false;
        for (int y = world.SeaLevel(); y < world.Height() - 10; ++y) {
            if (world.GetTile(lx, y).midground == blockheads::MidgroundType::kGoldenChest) {
                found_chest = true;
                Expect(blockheads::IsSolidOpaque(world.GetTile(lx, y - 1).foreground),
                       "Landmark golden chest must rest on a solid plinth");
                break;
            }
        }
        Expect(found_chest, "Every cardinal landmark must spawn a Golden Chest");
    }

    // North Pole chest drops North Pole Hat; South Pole drops South Pole Boots.
    blockheads::Worker worker;
    const blockheads::SpawnLocation spawn = world.FindDrySpawn();
    worker.SpawnAt(world, spawn.x, spawn.y);

    const int north_x = world.LandmarkX(0);
    int north_y = 0;
    for (int y = world.SeaLevel(); y < world.Height() - 10; ++y) {
        if (world.GetTile(north_x, y).midground == blockheads::MidgroundType::kGoldenChest) {
            north_y = y;
            break;
        }
    }
    Expect(north_y > 0, "North Pole chest y should be valid");
    worker.SpawnAt(world, north_x, north_y);
    worker.Items().SelectPrimary(0);
    Expect(worker.QueueOrToggleTile(world, north_x, north_y, true),
           "Worker should queue mining landmark Golden Chest");
    for (int i = 0; i < 60; ++i) {
        worker.Update(world, 0.1F, false);
    }
    Expect(worker.Items().CountItem(blockheads::ItemId::kNorthPoleHat) >= 1,
           "North Pole chest should grant North Pole Hat");

    // Equip North Pole Hat -> zero hunger drain and active restoration.
    worker.Items().EquipWearable(blockheads::WearableSlot::kHead,
                                 blockheads::ItemId::kNorthPoleHat);
    blockheads::SurvivalStats stats;
    stats.hunger = 40.0F;
    blockheads::SurvivalContext full_ctx;
    full_ctx.has_fullness_artifact = true;
    blockheads::UpdateSurvival(stats, full_ctx, 2.0F);
    Expect(stats.hunger > 45.0F,
           "North Pole Hat (fullness artifact) must prevent starvation and restore hunger");

    // Sunrise Hat doubles work speed multiplier.
    const float base_speed = blockheads::WorkSpeedMultiplier(stats, false);
    const float sun_speed = blockheads::WorkSpeedMultiplier(stats, true);
    Expect(sun_speed > base_speed * 1.99F && sun_speed < base_speed * 2.01F,
           "Sunrise Hat must double work speed");

    // Sunset Skirt boosts happiness toward 100% even in bleak environment.
    stats.hunger = 80.0F;
    stats.energy = 80.0F;
    stats.environment = 30.0F;
    stats.happiness = 40.0F;
    blockheads::SurvivalContext happy_ctx;
    happy_ctx.has_happiness_artifact = true;
    happy_ctx.ambient_light = 0.0F;
    blockheads::UpdateSurvival(stats, happy_ctx, 4.0F);
    Expect(stats.happiness > 55.0F && stats.environment > 40.0F,
           "Sunset Skirt must drive happiness & environment upward");
}

void TestSkyIslandsOresGemsAndMagmaHeat() {
    blockheads::WorldConfig cfg;
    cfg.seed = 2025;
    cfg.generate_sky_islands = true;
    blockheads::World world;
    world.Initialize(cfg);

    bool found_sky_island = false;
    for (int x = 0; x < world.Width(); ++x) {
        const int sy = world.SurfaceHeightAt(x);
        for (int y = sy + 40; y < world.Height() - 10; ++y) {
            if (blockheads::IsSolidOpaque(world.GetTile(x, y).foreground)) {
                found_sky_island = true;
                break;
            }
        }
        if (found_sky_island) {
            break;
        }
    }
    Expect(found_sky_island, "Sky islands should generate high above ground");

    bool found_ore = false;
    bool found_gem = false;
    bool found_strata = false;
    for (int x = 0; x < world.Width(); x += 5) {
        const int sy = world.SurfaceHeightAt(x);
        const int my = world.MagmaHeightAt(x);
        for (int y = my + 2; y < sy - 10; ++y) {
            const blockheads::BlockType fg = world.GetTile(x, y).foreground;
            if (fg == blockheads::BlockType::kSandstone ||
                fg == blockheads::BlockType::kRedMarble ||
                fg == blockheads::BlockType::kGranite ||
                fg == blockheads::BlockType::kLapisLazuli) {
                found_strata = true;
            }
            if (fg == blockheads::BlockType::kCoalOre ||
                fg == blockheads::BlockType::kIronOre ||
                fg == blockheads::BlockType::kGoldOre ||
                fg == blockheads::BlockType::kPlatinumOre ||
                fg == blockheads::BlockType::kTitaniumOre) {
                found_ore = true;
            }
            if (fg == blockheads::BlockType::kAmethystBlock ||
                fg == blockheads::BlockType::kSapphireBlock ||
                fg == blockheads::BlockType::kEmeraldBlock ||
                fg == blockheads::BlockType::kRubyBlock ||
                fg == blockheads::BlockType::kDiamondBlock ||
                fg == blockheads::BlockType::kTimeCrystalBlock) {
                found_gem = true;
            }
        }
        if (found_ore && found_gem && found_strata) {
            break;
        }
    }
    Expect(found_strata && found_ore && found_gem,
           "Underground generation must include stratified rocks, ores, and gems");

    // Magma core heat vs pole surface & mid-cave temperatures.
    blockheads::WorldClock clock;
    clock.SetTimeOfDay(0.5F);  // Noon
    const int pole_x = world.LandmarkX(0);
    const int eq_x = world.LandmarkX(1);
    const blockheads::SkyState pole_sky = clock.EvaluateSky(static_cast<float>(pole_x), world.Width());
    const float pole_temp = blockheads::ComputeTemperatureCelsius(
        world, pole_sky, pole_x, world.SurfaceHeightAt(pole_x) + 1);
    const float eq_temp = blockheads::ComputeTemperatureCelsius(
        world, pole_sky, eq_x, world.SurfaceHeightAt(eq_x) + 1);
    Expect(eq_temp > pole_temp + 20.0F,
           "Equators must be substantially warmer than Poles");

    const int magma_y = world.MagmaHeightAt(pole_x);
    const float magma_adj_temp = blockheads::ComputeTemperatureCelsius(
        world, pole_sky, pole_x, magma_y + 4);
    Expect(magma_adj_temp > 45.0F,
           "Magma core must radiantly heat tiles within 25 blocks above Magma");
}

void TestSeasonsAndWeather() {
    blockheads::WorldClock clock;
    Expect(clock.CurrentSeason() == blockheads::Season::kSpring, "Day 1 is Spring");
    clock.Advance(blockheads::kDayDurationSeconds * 3.0F, 1.0F);
    Expect(clock.CurrentSeason() == blockheads::Season::kSummer, "Day 4 is Summer");
    clock.Advance(blockheads::kDayDurationSeconds * 3.0F, 1.0F);
    Expect(clock.CurrentSeason() == blockheads::Season::kAutumn, "Day 7 is Autumn");
    clock.Advance(blockheads::kDayDurationSeconds * 3.0F, 1.0F);
    Expect(clock.CurrentSeason() == blockheads::Season::kWinter, "Day 10 is Winter");

    blockheads::WorldConfig dry_cfg;
    dry_cfg.rainfall = 0.0F;
    dry_cfg.generate_terrain = false;
    blockheads::World dry_world;
    dry_world.Initialize(dry_cfg);
    const blockheads::SkyState sky = clock.EvaluateSky(0.0F, dry_world.Width());
    Expect(blockheads::EvaluateWeather(dry_world, sky, 50, 20.0F) ==
               blockheads::WeatherType::kClear,
           "Zero rainfall must stay Clear");

    blockheads::WorldConfig wet_cfg;
    wet_cfg.rainfall = 1.8F;
    wet_cfg.generate_terrain = false;
    blockheads::World wet_world;
    wet_world.Initialize(wet_cfg);
    bool saw_snow = false;
    bool saw_rain = false;
    for (int i = 0; i < 16; ++i) {
        const auto w_cold = blockheads::EvaluateWeather(wet_world, sky, i * 96, -6.0F);
        const auto w_warm = blockheads::EvaluateWeather(wet_world, sky, i * 96, 22.0F);
        if (w_cold == blockheads::WeatherType::kSnow) {
            saw_snow = true;
        }
        if (w_warm == blockheads::WeatherType::kRain) {
            saw_rain = true;
        }
    }
    Expect(saw_snow && saw_rain,
           "High rainfall should produce Snow below freezing and Rain when warm");
}

void TestFluidsConservationLanternsBasaltAndIce() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);

    // Build sealed stone basin [10..26] x [10..22].
    for (int x = 10; x <= 26; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kStone);
        world.SetForeground(x, 22, blockheads::BlockType::kStone);
    }
    for (int y = 10; y <= 22; ++y) {
        world.SetForeground(10, y, blockheads::BlockType::kStone);
        world.SetForeground(26, y, blockheads::BlockType::kStone);
    }

    // Place backwalls + lights in flow path.
    world.SetBackwall(18, 12, blockheads::BlockType::kStone);
    world.SetBackwall(16, 11, blockheads::BlockType::kStone);
    world.SetBackwall(20, 11, blockheads::BlockType::kStone);
    world.SetMidground(18, 12, blockheads::MidgroundType::kTorch);
    world.SetMidground(16, 11, blockheads::MidgroundType::kOilLantern);
    world.SetMidground(20, 11, blockheads::MidgroundType::kSteelLantern);

    // Place 2 full blocks (16 units) suspended at (18, 16..17).
    world.SetWaterLevel(18, 17, 8U);
    world.SetWaterLevel(18, 16, 8U);
    Expect(SumWaterVolume(world, 11, 25, 11, 21) == 16,
           "Initial water sum should equal 16");

    int total_dislodged = 0;
    for (int step = 0; step < 30; ++step) {
        const auto s = blockheads::StepFluidsRegion(
            world, 11, 25, 11, 21, 15.0F, false, step);
        total_dislodged += s.dislodged_lights;
        Expect(SumWaterVolume(world, 11, 25, 11, 21) == 16,
               "Finite water simulation must conserve exact total volume");
    }
    Expect(total_dislodged == 2,
           "Flowing water should dislodge Torch and Oil Lantern");
    Expect(world.GetTile(18, 12).midground == blockheads::MidgroundType::kNone,
           "Torch must be dislodged by water");
    Expect(world.GetTile(16, 11).midground == blockheads::MidgroundType::kNone,
           "Oil Lantern must be dislodged by water");
    Expect(world.GetTile(20, 11).midground == blockheads::MidgroundType::kSteelLantern,
           "Steel Lantern must survive underwater");

    // Full Water + Magma -> Basalt (isolated column x=34).
    world.SetForeground(34, 12, blockheads::BlockType::kMagma);
    world.SetWaterLevel(34, 13, 8U);
    const auto basalt_res =
        blockheads::StepFluidsRegion(world, 33, 35, 11, 15, 15.0F, false, 0);
    Expect(basalt_res.basalt_formed == 1 &&
               world.GetTile(34, 12).foreground == blockheads::BlockType::kBasalt &&
               world.GetWaterLevel(34, 13) == 0U,
           "Full Water touching Magma must form Basalt and consume the water");

    // Partial Water + Magma -> boils away without forming Basalt (isolated column x=40).
    world.SetForeground(40, 12, blockheads::BlockType::kMagma);
    world.SetWaterLevel(40, 13, 3U);
    const auto boil_res =
        blockheads::StepFluidsRegion(world, 39, 41, 11, 15, 15.0F, false, 0);
    Expect(boil_res.boiled_water == 1 &&
               world.GetTile(40, 12).foreground == blockheads::BlockType::kMagma &&
               world.GetWaterLevel(40, 13) == 0U,
           "Partial water touching Magma must boil away without creating Basalt");

    // Exposed surface Water <-> Ice freezing & melting (isolated column x=46).
    world.SetForeground(46, 15, blockheads::BlockType::kStone);
    world.SetForeground(45, 16, blockheads::BlockType::kStone);
    world.SetForeground(47, 16, blockheads::BlockType::kStone);
    world.SetWaterLevel(46, 16, 8U);
    world.SetForeground(46, 17, blockheads::BlockType::kAir);
    const auto freeze_res =
        blockheads::StepFluidsRegion(world, 45, 47, 15, 18, -8.0F, true, 0);
    Expect(freeze_res.phase_changed >= 1 &&
               world.GetTile(46, 16).foreground == blockheads::BlockType::kIce,
           "Sub-zero air exposure must freeze full surface water into Ice");

    const auto melt_res =
        blockheads::StepFluidsRegion(world, 45, 47, 15, 18, 12.0F, true, 0);
    Expect(melt_res.phase_changed >= 1 &&
               world.GetTile(46, 16).foreground == blockheads::BlockType::kWater &&
               world.GetWaterLevel(46, 16) == 8U,
           "Warm air exposure must melt Ice back into Water");
}

void TestWaterPondLevelingFixturesAndSlopedMesh() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);

    // 5-wide sealed flat basin [10..14] x 10.
    for (int x = 9; x <= 15; ++x) {
        world.SetForeground(x, 9, blockheads::BlockType::kStone);
    }
    for (int y = 9; y <= 14; ++y) {
        world.SetForeground(9, y, blockheads::BlockType::kStone);
        world.SetForeground(15, y, blockheads::BlockType::kStone);
    }
    // Dump 12 units on the left edge (10, 10..11) and verify leveling.
    world.SetWaterLevel(10, 10, 8U);
    world.SetWaterLevel(10, 11, 4U);
    for (int step = 0; step < 30; ++step) {
        blockheads::StepFluidsRegion(world, 9, 15, 9, 14, 15.0F, false, step);
        Expect(SumWaterVolume(world, 10, 14, 10, 13) == 12,
               "Pond leveling must conserve all 12 water units");
    }
    int min_lvl = 8;
    int max_lvl = 0;
    for (int x = 10; x <= 14; ++x) {
        const int lvl = static_cast<int>(world.GetWaterLevel(x, 10));
        min_lvl = std::min(min_lvl, lvl);
        max_lvl = std::max(max_lvl, lvl);
    }
    Expect(max_lvl - min_lvl <= 1,
           "Downhill fluid lookahead must level flat pond within +/-1 unit");

    // Local Torch melts adjacent Ice even at -8C; IceTorch freezes Water at +10C.
    world.SetForeground(22, 10, blockheads::BlockType::kStone);
    world.SetForeground(21, 11, blockheads::BlockType::kStone);
    world.SetForeground(23, 11, blockheads::BlockType::kStone);
    world.SetForeground(22, 11, blockheads::BlockType::kIce);
    world.SetBackwall(22, 13, blockheads::BlockType::kStone);
    world.SetMidground(22, 13, blockheads::MidgroundType::kTorch);
    blockheads::StepFluidsRegion(world, 20, 24, 10, 15, -8.0F, true, 0);
    Expect(world.GetTile(22, 11).foreground == blockheads::BlockType::kWater,
           "Nearby Torch must melt adjacent Ice even in freezing ambient air");

    world.SetForeground(28, 10, blockheads::BlockType::kStone);
    world.SetForeground(27, 11, blockheads::BlockType::kStone);
    world.SetForeground(29, 11, blockheads::BlockType::kStone);
    world.SetWaterLevel(28, 11, 8U);
    world.SetBackwall(28, 13, blockheads::BlockType::kStone);
    world.SetMidground(28, 13, blockheads::MidgroundType::kIceTorch);
    blockheads::StepFluidsRegion(world, 26, 30, 10, 15, 10.0F, true, 0);
    Expect(world.GetTile(28, 11).foreground == blockheads::BlockType::kIce,
           "Nearby Ice Torch must freeze exposed full Water in warm air");

    // Continuous sloped water mesh: adjacent level=8 (x=40) & level=4 (x=41) share x=41 Y height.
    world.SetForeground(40, 9, blockheads::BlockType::kStone);
    world.SetForeground(41, 9, blockheads::BlockType::kStone);
    world.SetWaterLevel(40, 10, 8U);
    world.SetWaterLevel(41, 10, 4U);
    const blockheads::ChunkMeshData mesh =
        blockheads::BuildChunkMesh(world, 40 / blockheads::kChunkSize, 0);
    float seam_y_left_tile = -1.0F;
    float seam_y_right_tile = -2.0F;
    for (const blockheads::BlockVertex& v : mesh.translucent_vertices) {
        if (std::abs(v.x - 41.0F) < 0.01F && v.y > 10.1F &&
            std::abs(v.z - (-0.02F)) < 0.001F) {
            if (seam_y_left_tile < 0.0F) {
                seam_y_left_tile = v.y;
            } else {
                Expect(std::abs(v.y - seam_y_left_tile) < 0.001F,
                       "Adjacent full & partial water tiles must share seamless edge Y");
                seam_y_right_tile = v.y;
            }
        }
    }
    Expect(seam_y_left_tile > 10.70F && seam_y_left_tile < 10.80F &&
               seam_y_right_tile > 10.70F,
           "Shared corner between level=8 and level=4 must interpolate to 10.75");
}

void TestInventorySlotSwapAndQuickUse() {
    blockheads::WorldConfig cfg;
    cfg.seed = 1337;
    blockheads::World world;
    world.Initialize(cfg);

    blockheads::Worker worker;
    const blockheads::SpawnLocation spawn = world.FindDrySpawn();
    worker.SpawnAt(world, spawn.x, spawn.y);

    // Swap slot 0 (Flint Spade) with slot 4 (Dirt x10).
    const blockheads::SlotRef s0{blockheads::SlotRef::Kind::kPrimary, 0};
    const blockheads::SlotRef s4{blockheads::SlotRef::Kind::kPrimary, 4};
    Expect(worker.Items().SwapOrMergeSlots(s0, s4),
           "Swapping primary slots 0 and 4 should succeed");
    Expect(worker.Items().Slot(0).item.id == blockheads::ItemId::kDirt &&
               worker.Items().Slot(4).item.id == blockheads::ItemId::kFlintSpade,
           "Swapped primary slots must exchange their contents");

    // Stack merge: add another 5 Dirt into slot 5 and merge into slot 0.
    worker.Items().SetSlotItem(5, blockheads::ItemId::kDirt, 5);
    const blockheads::SlotRef s5{blockheads::SlotRef::Kind::kPrimary, 5};
    Expect(worker.Items().SwapOrMergeSlots(s5, s0) &&
               worker.Items().Slot(0).item.count == 15 &&
               worker.Items().Slot(5).item.Empty(),
           "SwapOrMergeSlots should merge matching stacks cleanly");

    // Reject Basket-into-Basket nesting, allow normal item transfer into Basket sub-slot.
    const blockheads::SlotRef b1_sub0{blockheads::SlotRef::Kind::kBasketSub, 1, 0};
    const blockheads::SlotRef s1{blockheads::SlotRef::Kind::kPrimary, 1};
    worker.Items().SetSlotItem(6, blockheads::ItemId::kBasket, 1);
    const blockheads::SlotRef s6{blockheads::SlotRef::Kind::kPrimary, 6};
    Expect(!worker.Items().SwapOrMergeSlots(s6, b1_sub0),
           "Putting a Basket inside a Basket sub-slot must be rejected");
    Expect(worker.Items().SwapOrMergeSlots(s4, s1),
           "Swapping a Basket primary slot with another primary slot must succeed");
    Expect(worker.Items().Slot(4).item.id == blockheads::ItemId::kBasket &&
               worker.Items().Slot(4).basket_slots[0].id == blockheads::ItemId::kApple,
           "Swapping a Basket must preserve its sub-slot contents");

    // QuickUseSlot eats Food inside basket sub-slot and unequips Wearables safely.
    worker.Survival().hunger = 50.0F;
    const blockheads::SlotRef b4_sub0{blockheads::SlotRef::Kind::kBasketSub, 4, 0};
    Expect(worker.QuickUseSlot(b4_sub0), "QuickUseSlot should eat Apple from basket");
    Expect(worker.Survival().hunger > 65.0F &&
               worker.Items().Slot(4).basket_slots[0].count == 4,
           "QuickUseSlot must restore hunger and decrement clicked stack");

    const blockheads::SlotRef head_slot{
        blockheads::SlotRef::Kind::kWearable, 0, -1, blockheads::WearableSlot::kHead};
    worker.Items().SetSlotItem(6, blockheads::ItemId::kLinenCap, 1);
    Expect(worker.QuickUseSlot(s6), "QuickUseSlot should equip wearable into head slot");
    Expect(worker.Items().Wearable(blockheads::WearableSlot::kHead).id ==
               blockheads::ItemId::kLinenCap,
           "Linen Cap should now be equipped");
    Expect(worker.QuickUseSlot(head_slot),
           "QuickUseSlot on worn gear should unequip it back into inventory");
    Expect(worker.Items().Wearable(blockheads::WearableSlot::kHead).Empty() &&
               worker.Items().CountItem(blockheads::ItemId::kLinenCap) == 1,
           "Unequipped wearable must return to inventory");
}

}  // namespace

int main() {
    TestWorldSizesAndLazyLargeWorld();
    TestLandmarksAndArtifactBuffs();
    TestSkyIslandsOresGemsAndMagmaHeat();
    TestSeasonsAndWeather();
    TestFluidsConservationLanternsBasaltAndIce();
    TestWaterPondLevelingFixturesAndSlopedMesh();
    TestInventorySlotSwapAndQuickUse();
    std::cout << "All Phase 5 tests passed!\n";
    return 0;
}

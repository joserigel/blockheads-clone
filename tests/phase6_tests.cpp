#include "chunk_mesh.hpp"
#include "climate.hpp"
#include "crafting.hpp"
#include "electricity.hpp"
#include "fluids.hpp"
#include "inventory.hpp"
#include "lighting.hpp"
#include "paint.hpp"
#include "pathfinder.hpp"
#include "storage.hpp"
#include "worker.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        std::exit(1);
    }
}

void TestMultiBlockheadRecruitmentAppearanceAndAi() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.sea_level = 30;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 30, blockheads::BlockType::kStone);
    }
    world.SetForeground(20, 31, blockheads::BlockType::kGoldOre);
    world.SetBackwall(10, 31, blockheads::BlockType::kStone);
    world.SetMidground(10, 31, blockheads::MidgroundType::kPortal);

    blockheads::WorkerManager mgr;
    mgr.SpawnInitial(world, {12, 31}, {10, 31});
    Expect(mgr.Count() == 1, "Initial spawn should start with 1 Blockhead");

    int tc_cost = 0;
    blockheads::ItemId fruit = blockheads::ItemId::kNone;
    Expect(mgr.RecruitCostForNext(tc_cost, fruit) && tc_cost == 50 &&
               fruit == blockheads::ItemId::kApple,
           "2nd Blockhead must cost 50 TC + Apple");
    Expect(!mgr.RecruitAtPortal(world, {10, 31}),
           "Recruiting without required Time Crystals must fail");

    mgr.ActiveWorker().Items().AddItem(blockheads::ItemId::kTimeCrystal, 500);
    mgr.ActiveWorker().Items().AddItem(blockheads::ItemId::kCarrot, 5);
    Expect(mgr.RecruitAtPortal(world, {10, 31}) && mgr.Count() == 2 &&
               mgr.ActiveIndex() == 1,
           "Recruiting 2nd Blockhead with 50 TC + starter Apple should succeed");
    mgr.SelectWorker(0);
    Expect(mgr.RecruitAtPortal(world, {10, 31}) && mgr.Count() == 3 &&
               mgr.ActiveIndex() == 2,
           "Recruiting 3rd Blockhead (100 TC + Carrot) should succeed");
    mgr.SelectWorker(0);
    Expect(mgr.RecruitAtPortal(world, {10, 31}) && mgr.Count() == 4 &&
               mgr.ActiveIndex() == 3,
           "Recruiting 4th Blockhead (150 TC + Apple) should succeed");
    mgr.SelectWorker(0);
    Expect(mgr.RecruitAtPortal(world, {10, 31}) && mgr.Count() == 5 &&
               mgr.ActiveIndex() == 4,
           "Recruiting 5th Blockhead (200 TC + Carrot) should succeed");
    Expect(!mgr.CanRecruitNext(), "Cannot exceed max 5 Blockheads");

    // Appearance cycle changes outfit color cleanly.
    const auto before_tunic = mgr.ActiveWorker().Appearance().tunic;
    mgr.ActiveWorker().CycleAppearance();
    const auto after_tunic = mgr.ActiveWorker().Appearance().tunic;
    Expect(before_tunic[0] != after_tunic[0] || before_tunic[1] != after_tunic[1],
           "CycleAppearance must change worker outfit colors");

    // Universal 20x sleep fast-forward requires ALL workers resting.
    mgr.At(0).StartSleepOnFloor();
    Expect(!mgr.AllRestingOrMeditating(),
           "20x fast-forward must wait until all Blockheads are resting");
    for (int i = 1; i < mgr.Count(); ++i) {
        mgr.At(i).StartMeditate();
    }
    Expect(mgr.AllRestingOrMeditating(),
           "20x fast-forward activates once every Blockhead sleeps or meditates");

    // Tin Foil Hat autonomous AI mines nearby ore automatically when idle.
    blockheads::Worker& w0 = mgr.At(0);
    w0.WakeUp();
    w0.SpawnAt(world, 18, 31);
    w0.Items().EquipWearable(blockheads::WearableSlot::kHead,
                             blockheads::ItemId::kTinFoilHat);
    for (int i = 0; i < 60; ++i) {
        w0.Update(world, 0.1F, false);
    }
    Expect(w0.Items().CountItem(blockheads::ItemId::kGoldOre) >= 1,
           "Tin Foil Hat autonomous AI must locate and mine nearby Gold Ore");
}

void TestPortalUpgradesGemPickaxesAndWorkbenchTiers() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 20, blockheads::BlockType::kStone);
    }
    world.SetBackwall(10, 21, blockheads::BlockType::kStone);
    world.SetMidground(10, 21, blockheads::MidgroundType::kPortal);
    world.SetBackwall(12, 21, blockheads::BlockType::kStone);
    world.SetMidground(12, 21, blockheads::MidgroundType::kWorkbench);

    const auto p_lv1 = blockheads::GetRecipesForStation(blockheads::MidgroundType::kPortal, 1);
    bool has_amethyst_upgrade = false;
    for (const auto& r : p_lv1) {
        if (r.is_upgrade && r.target_level == 2) {
            has_amethyst_upgrade = true;
        }
    }
    Expect(has_amethyst_upgrade, "Lv1 Portal must offer Amethyst Lv2 upgrade");

    const auto p_lv6 = blockheads::GetRecipesForStation(blockheads::MidgroundType::kPortal, 6);
    bool has_portal_chest = false;
    bool has_golden_bed = false;
    bool has_diamond_pick = false;
    for (const auto& r : p_lv6) {
        if (r.output == blockheads::ItemId::kPortalChest) {
            has_portal_chest = true;
        }
        if (r.output == blockheads::ItemId::kGoldenBed) {
            has_golden_bed = true;
        }
        if (r.output == blockheads::ItemId::kDiamondPickaxe) {
            has_diamond_pick = true;
        }
    }
    Expect(has_portal_chest && has_golden_bed && has_diamond_pick,
           "Diamond Portal (Lv6) must unlock Portal Chest, Golden Bed, and Diamond Pickaxe");

    // Verify Workbench Lv4 industrial recipes exist.
    const auto wb_lv4 = blockheads::GetRecipesForStation(blockheads::MidgroundType::kWorkbench, 4);
    bool has_steam = false;
    bool has_solar = false;
    bool has_refinery = false;
    for (const auto& r : wb_lv4) {
        if (r.output == blockheads::ItemId::kSteamGenerator) has_steam = true;
        if (r.output == blockheads::ItemId::kSolarPanel) has_solar = true;
        if (r.output == blockheads::ItemId::kRefinery) has_refinery = true;
    }
    Expect(has_steam && has_solar && has_refinery,
           "Workbench Lv4 must unlock Steam Generator, Solar Panel, and Refinery");

    // Verify Diamond Pickaxe gives 6x ore/TC yield (3 * 6 = 18 Time Crystals!).
    blockheads::Worker miner;
    miner.SpawnAt(world, 14, 21);
    miner.Items().ClearAll();
    miner.Items().SetSlotItem(0, blockheads::ItemId::kDiamondPickaxe, 1);
    miner.Items().SelectPrimary(0);
    world.SetForeground(15, 21, blockheads::BlockType::kTimeCrystalBlock);
    Expect(miner.QueueOrToggleTile(world, 15, 21, true),
           "Miner should queue Time Crystal Block with Diamond Pickaxe");
    for (int i = 0; i < 40; ++i) {
        miner.Update(world, 0.1F, false);
    }
    Expect(miner.Items().CountItem(blockheads::ItemId::kTimeCrystal) == 18,
           "Diamond Pickaxe must multiply Time Crystal drop 6x (3 * 6 = 18)");
}

void TestElectricityNetworkGeneratorsFlywheelAndElevator() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    for (int x = 5; x < 35; ++x) {
        world.SetForeground(x, 19, blockheads::BlockType::kStone);
        world.SetBackwall(x, 20, blockheads::BlockType::kStone);
    }

    // Build grid: SteamGenerator(10,20) -> CopperWire(11..15,20) -> Flywheel(16,20)
    //             -> CopperWire(17..19,20) -> Refinery(20,20) & ElevatorMotor(21,20)
    world.SetMidground(10, 20, blockheads::MidgroundType::kSteamGenerator);
    for (int x = 11; x <= 15; ++x) {
        world.SetMidground(x, 20, blockheads::MidgroundType::kCopperWire);
    }
    world.SetMidground(16, 20, blockheads::MidgroundType::kFlywheel);
    for (int x = 17; x <= 19; ++x) {
        world.SetMidground(x, 20, blockheads::MidgroundType::kCopperWire);
    }
    world.SetMidground(20, 20, blockheads::MidgroundType::kRefinery);
    world.SetMidground(21, 20, blockheads::MidgroundType::kElevatorMotor);
    for (int y = 21; y <= 28; ++y) {
        world.SetMidground(21, y, blockheads::MidgroundType::kElevatorShaft);
    }

    // Placed far Solar Panel at (30,20)
    world.SetMidground(30, 20, blockheads::MidgroundType::kSolarPanel);

    blockheads::WorldClock clock;
    clock.SetTimeOfDay(0.5F);  // Noon, Clear weather
    blockheads::SkyState day_sky = clock.EvaluateSky(15.0F, 64);

    blockheads::PowerNetwork power;
    Expect(power.AddGeneratorFuel(world, 10, 20, blockheads::ItemId::kWood),
           "Steam generator should accept Wood fuel");
    Expect(power.GetGeneratorFuel(world, 10, 20) >= 19.0F,
           "Wood adds 20s steam fuel");

    power.Step(world, day_sky, blockheads::WeatherType::kClear, 1.0F, 20, 20, 40);
    Expect(power.IsTilePowered(world, 20, 20),
           "Refinery connected via Copper Wire should be powered");
    Expect(power.IsTilePowered(world, 21, 28),
           "Elevator Shaft column above powered Elevator Motor must be powered");
    Expect(power.GetFlywheelCharge(world, 16, 20) > 10.0F,
           "Connected Flywheel must charge from active generator");
    Expect(power.IsTilePowered(world, 30, 20),
           "Solar Panel with clear sky at noon in clear weather must power");

    // Solar Panel loses power at night/rain; burn remaining fuel then verify Flywheel backup.
    power.Step(world, day_sky, blockheads::WeatherType::kClear, 25.0F, 20, 20, 40);
    clock.SetTimeOfDay(0.05F);  // Night
    blockheads::SkyState night_sky = clock.EvaluateSky(15.0F, 64);
    power.Step(world, night_sky, blockheads::WeatherType::kRain, 0.5F, 20, 20, 40);
    Expect(!power.IsTilePowered(world, 30, 20),
           "Solar Panel must shut off at night during rain");
    Expect(power.IsTilePowered(world, 20, 20),
           "Charged Flywheel must power connected Refinery after generator fuel runs out");
}

void TestTraversalVehiclesAndLadderDislodging() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);

    for (int x = 10; x <= 30; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kStone);
    }
    // Ladder tower with NO backwall at x=12, y=11..15
    for (int y = 11; y <= 15; ++y) {
        world.SetMidground(12, y, blockheads::MidgroundType::kLadder);
    }
    Expect(blockheads::FindPath(world, {10, 11}, {12, 15}).found,
           "Pathfinder must climb vertical Ladders without backwalls");

    // Ocean crossing at y=11 (stone shore 10..11, deep water 12..18, stone shore 19..20)
    for (int x = 12; x <= 18; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kWater);
        world.SetWaterLevel(x, 10, 8U);
    }
    blockheads::TraversalCapabilities boat_caps;
    boat_caps.has_boat = true;
    Expect(!blockheads::FindPath(world, {10, 11}, {20, 11}).found,
           "Without boat, air over water with no floor cannot be walked across");
    Expect(blockheads::FindPath(world, {10, 11}, {20, 11}, 4096, boat_caps).found,
           "With Boat, Blockhead must sail across open ocean surface");

    // Jetpack flight to high Sky Island platform (y=35) with zero backwall/bridges
    world.SetForeground(25, 34, blockheads::BlockType::kStone);
    blockheads::TraversalCapabilities jet_caps;
    jet_caps.has_jetpack = true;
    Expect(!blockheads::FindPath(world, {25, 11}, {25, 35}).found,
           "Without Jetpack, high sky ledge cannot be reached through open air");
    Expect(blockheads::FindPath(world, {25, 11}, {25, 35}, 4096, jet_caps).found,
           "With Jetpack, Blockhead can fly cleanly up to Sky Island");

    // Water dislodges Ladder
    world.SetForeground(40, 10, blockheads::BlockType::kStone);
    world.SetForeground(39, 11, blockheads::BlockType::kStone);
    world.SetForeground(41, 11, blockheads::BlockType::kStone);
    world.SetMidground(40, 11, blockheads::MidgroundType::kLadder);
    world.SetWaterLevel(40, 12, 8U);
    const auto flow = blockheads::StepFluidsRegion(world, 39, 41, 10, 14, 15.0F, false, 0);
    Expect(flow.dislodged_lights >= 1 &&
               world.GetTile(40, 11).midground == blockheads::MidgroundType::kNone,
           "Flowing water must dislodge Ladders");
}

void TestStorageSafesPortalChestAndOwnershipSign() {
    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    world.SetForeground(10, 19, blockheads::BlockType::kStone);
    world.SetForeground(50, 19, blockheads::BlockType::kStone);
    world.SetBackwall(10, 20, blockheads::BlockType::kStone);
    world.SetBackwall(50, 20, blockheads::BlockType::kStone);

    blockheads::StorageManager storage;
    // Synced Portal Chests across distance
    world.SetMidground(10, 20, blockheads::MidgroundType::kPortalChest);
    world.SetMidground(50, 20, blockheads::MidgroundType::kPortalChest);
    auto* pc1 = storage.OpenContainer(world, 10, 20);
    auto* pc2 = storage.OpenContainer(world, 50, 20);
    Expect(pc1 != nullptr && pc1 == pc2,
           "All Portal Chests must share a single synced inventory");
    pc1->AddItem(blockheads::ItemId::kDiamond, 7);
    Expect(pc2->CountItem(blockheads::ItemId::kDiamond) == 7,
           "Items added to one Portal Chest appear immediately in distant Portal Chests");

    // Safe ownership & pickup retention
    world.SetBackwall(14, 20, blockheads::BlockType::kStone);
    world.SetMidground(14, 20, blockheads::MidgroundType::kSafe);
    storage.SetSafeOwner(world, 14, 20, 1);
    Expect(storage.OpenContainer(world, 14, 20, 2) == nullptr,
           "Non-owner Blockhead must be denied access to locked Safe");
    auto* s_owner = storage.OpenContainer(world, 14, 20, 1);
    Expect(s_owner != nullptr, "Owner must access their Safe");
    s_owner->AddItem(blockheads::ItemId::kGoldIngot, 12);
    Expect(storage.StashSafeOnPickup(world, 14, 20, 1) && storage.HasStashedSafe(1),
           "Picking up Safe must retain its stored items");
    world.SetMidground(18, 20, blockheads::MidgroundType::kSafe);
    Expect(storage.RestoreSafeOnPlace(world, 18, 20, 1),
           "Re-placing Safe must restore retained items");
    Expect(storage.OpenContainer(world, 18, 20, 1)->CountItem(blockheads::ItemId::kGoldIngot) == 12,
           "Restored Safe must preserve original Gold Ingots");

    // 31x31 Ownership Sign radius check (dx, dy in -15..+15)
    world.SetBackwall(30, 20, blockheads::BlockType::kStone);
    world.SetMidground(30, 20, blockheads::MidgroundType::kOwnershipSign);
    storage.SetSignOwner(world, 30, 20, 3);
    Expect(storage.GetClaimOwnerAt(world, 45, 35) == 3,
           "Tile at (+15, +15) offset inside 31x31 box must be claimed");
    Expect(storage.GetClaimOwnerAt(world, 46, 20) == 0,
           "Tile at (+16, 0) outside 31x31 box must not be claimed");
}

void TestPaintPaletteGlassAndMeshTint() {
    const auto p1 = blockheads::PaintColorRgb(1);
    const auto p2 = blockheads::PaintColorRgb(2);
    const auto p148 = blockheads::PaintColorRgb(blockheads::kPaintColorCount);
    Expect(p1.r != p2.r || p1.g != p2.g || p1.b != p2.b,
           "Palette colors must be distinct");
    Expect(p148.r <= 1.0F && p148.g <= 1.0F && p148.b <= 1.0F,
           "148th paint color must remain valid RGB");
    Expect(blockheads::MixPigmentColor(0, 1, 1) == 4,
           "Mixing Yellow + Blue must produce Emerald Green (#4)");

    blockheads::WorldConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.generate_terrain = false;
    blockheads::World world;
    world.Initialize(cfg);
    world.SetForeground(10, 20, blockheads::BlockType::kStone);
    world.SetBackwall(10, 20, blockheads::BlockType::kStone);
    world.SetForeground(11, 20, blockheads::BlockType::kGlass);
    Expect(!blockheads::IsOpaqueToLight(world.GetTile(11, 20).foreground),
           "Painted glass must never block daylight");

    blockheads::Worker painter;
    painter.SpawnAt(world, 8, 20);
    painter.Items().ClearAll();
    painter.Items().SetSlotItem(0, blockheads::ItemId::kPaintBucket, 1);
    painter.Items().SetSlotItem(1, blockheads::ItemId::kPaintStripper, 1);
    painter.Items().SelectPrimary(0);
    painter.SelectPaintColor(2U);  // Red Ochre
    world.SetForeground(8, 19, blockheads::BlockType::kStone);
    world.SetForeground(9, 19, blockheads::BlockType::kStone);
    world.SetForeground(10, 19, blockheads::BlockType::kStone);
    world.SetForeground(11, 19, blockheads::BlockType::kStone);

    Expect(painter.QueueOrToggleTile(world, 10, 20, true),
           "Painter should queue painting foreground block");
    for (int i = 0; i < 20; ++i) {
        painter.Update(world, 0.1F, false);
    }
    Expect(world.GetForegroundPaint(10, 20) == 2U &&
               painter.PaintBucketUses() == 127,
           "Paint Bucket must paint foreground tile and consume 1 of 128 uses");

    // Verify ChunkMesh applies paint RGB onto block vertices.
    const auto painted_mesh = blockheads::BuildChunkMesh(world, 0, 0);
    bool saw_red_tint = false;
    for (const auto& v : painted_mesh.opaque_vertices) {
        if (v.x >= 9.99F && v.x <= 11.01F && v.y >= 19.99F && v.y <= 21.01F &&
            v.z >= -0.01F && v.r > v.b * 2.0F) {
            saw_red_tint = true;
            break;
        }
    }
    Expect(saw_red_tint, "ChunkMesh must tint painted blocks with PaintColorRgb");

    // Paint Stripper cleans painted block.
    painter.Items().SelectPrimary(1);
    Expect(painter.QueueOrToggleTile(world, 10, 20, true),
           "Painter should queue stripping tile");
    for (int i = 0; i < 20; ++i) {
        painter.Update(world, 0.1F, false);
    }
    Expect(world.GetForegroundPaint(10, 20) == 0U,
           "Paint Stripper must remove paint back to 0");
}

}  // namespace

int main() {
    TestMultiBlockheadRecruitmentAppearanceAndAi();
    TestPortalUpgradesGemPickaxesAndWorkbenchTiers();
    TestElectricityNetworkGeneratorsFlywheelAndElevator();
    TestTraversalVehiclesAndLadderDislodging();
    TestStorageSafesPortalChestAndOwnershipSign();
    TestPaintPaletteGlassAndMeshTint();
    std::cout << "All Phase 6 tests passed!\n";
    return 0;
}

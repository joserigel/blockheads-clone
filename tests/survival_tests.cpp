#include "crafting.hpp"
#include "inventory.hpp"
#include "survival.hpp"
#include "worker.hpp"
#include "world.hpp"

#include <cstdlib>
#include <iostream>

namespace {

int g_failures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    }
}

void TestInventoryBasketsAndStacking() {
    blockheads::Inventory inv;
    // Fill all 7 primary slots with Baskets -> 7 * 4 = 28 usable slots.
    for (int i = 0; i < blockheads::kPrimarySlotCount; ++i) {
        inv.SetSlotItem(i, blockheads::ItemId::kBasket, 1);
    }

    // Add 28 stacks of dirt (99 * 28 = 2772) should fit, 29th should not.
    const bool added_28 = inv.AddItem(blockheads::ItemId::kDirt, 99 * 28);
    Expect(added_28 && inv.CountItem(blockheads::ItemId::kDirt) == 99 * 28,
           "7 baskets in primary slots should hold 28 stacks of 99 items");
    Expect(!inv.AddItem(blockheads::ItemId::kStone, 1),
           "29th stack should fail when all 28 basket sub-slots are full");

    // Nested basket placed inside a basket sub-slot must NOT expand further.
    inv.ClearAll();
    inv.SetSlotItem(0, blockheads::ItemId::kBasket, 1);
    inv.SetBasketSubItem(0, 0, blockheads::ItemId::kBasket, 1);
    // Only slots 1..6 (6 primary) + sub-slots (0,1..3) (3 sub-slots) = 9 slots remain.
    for (int i = 0; i < 9; ++i) {
        Expect(inv.AddItem(blockheads::ItemId::kFlintPickaxe, 1),
               "Unnested slots should hold 9 single tools");
    }
    Expect(!inv.AddItem(blockheads::ItemId::kFlintPickaxe, 1),
           "Nested basket must not provide extra sub-slots");

    inv.EquipWearable(blockheads::WearableSlot::kFeet, blockheads::ItemId::kFurBoots);
    Expect(inv.TotalWarmth() >= 0.49F,
           "Equipping Fur Boots should increase TotalWarmth");
}

void TestCraftingProgressionAndRecipes() {
    blockheads::Inventory inv;
    inv.AddItem(blockheads::ItemId::kDirt, 2);
    inv.AddItem(blockheads::ItemId::kStone, 5);
    inv.AddItem(blockheads::ItemId::kStick, 10);

    const auto portal_recipes =
        blockheads::GetRecipesForStation(blockheads::MidgroundType::kPortal, 1);
    Expect(portal_recipes.size() == 1 &&
               portal_recipes[0].output == blockheads::ItemId::kWorkbench,
           "Portal should offer Warp Workbench for 1 Dirt");
    Expect(blockheads::CanCraftRecipe(inv, portal_recipes[0], 1),
           "Should be able to warp Workbench with 1 Dirt");

    const auto wb_lv1 =
        blockheads::GetRecipesForStation(blockheads::MidgroundType::kWorkbench, 1);
    bool has_campfire = false;
    bool has_upgrade_lv2 = false;
    bool has_kiln_at_lv1 = false;
    for (const auto& r : wb_lv1) {
        if (r.output == blockheads::ItemId::kCampfire) {
            has_campfire = true;
        }
        if (r.is_upgrade && r.target_level == 2) {
            has_upgrade_lv2 = true;
        }
        if (r.output == blockheads::ItemId::kKiln) {
            has_kiln_at_lv1 = true;
        }
    }
    Expect(has_campfire && has_upgrade_lv2 && !has_kiln_at_lv1,
           "Workbench Lv.1 should unlock Campfire & Lv.2 upgrade, gating Kiln to Lv.2");

    const auto wb_lv2 =
        blockheads::GetRecipesForStation(blockheads::MidgroundType::kWorkbench, 2);
    bool has_kiln_at_lv2 = false;
    for (const auto& r : wb_lv2) {
        if (r.output == blockheads::ItemId::kKiln) {
            has_kiln_at_lv2 = true;
        }
    }
    Expect(has_kiln_at_lv2, "Workbench Lv.2 should unlock Kiln");
}

void TestSurvivalBedsMeditationAirAndDeath() {
    blockheads::SurvivalStats floor_stats;
    floor_stats.energy = 20.0F;
    floor_stats.rest_mode = blockheads::RestMode::kSleepingFloor;

    blockheads::SurvivalStats soft_bed_stats;
    soft_bed_stats.energy = 20.0F;
    soft_bed_stats.rest_mode = blockheads::RestMode::kSleepingSoftBed;

    blockheads::SurvivalContext ctx;
    blockheads::UpdateSurvival(floor_stats, ctx, 5.0F);
    blockheads::UpdateSurvival(soft_bed_stats, ctx, 5.0F);
    Expect(soft_bed_stats.energy > floor_stats.energy + 15.0F,
           "Soft Bed (5x) should recover energy much faster than bare floor (1x)");

    // Fill Soft Bed to 100 -> builds Golden Energy buffer.
    blockheads::UpdateSurvival(soft_bed_stats, ctx, 25.0F);
    Expect(soft_bed_stats.energy >= 99.9F && soft_bed_stats.golden_energy > 5.0F,
           "Resting full in a bed should build Golden Energy buffer");

    // Meditation freezes hunger/energy drain and completes after 900s.
    blockheads::SurvivalStats med;
    med.hunger = 60.0F;
    med.energy = 40.0F;
    med.rest_mode = blockheads::RestMode::kMeditating;
    const auto med_res =
        blockheads::UpdateSurvival(med, ctx, blockheads::kMeditationDurationSec);
    Expect(med_res.meditation_completed && med.hunger == 60.0F && med.energy == 40.0F,
           "Meditation should freeze Hunger & Energy and complete at 900s");

    // Underwater Air drain + Kelp +50% restore.
    blockheads::SurvivalStats swim;
    blockheads::SurvivalContext water_ctx;
    water_ctx.submerged = true;
    blockheads::UpdateSurvival(swim, water_ctx, 10.0F);
    const float depleted_air = swim.air;
    Expect(depleted_air < 40.0F, "Submerged Blockhead should lose Air");
    blockheads::EatFoodItem(swim, blockheads::ItemId::kKelp);
    Expect(swim.air >= depleted_air + 49.0F,
           "Eating Kelp should restore 50% Air underwater");

    // Death Bar -> Regenerating -> Alive.
    blockheads::SurvivalStats dying;
    dying.health = 0.5F;
    dying.hunger = 0.0F;
    blockheads::UpdateSurvival(dying, ctx, 1.0F);
    Expect(dying.life_state == blockheads::LifeState::kDying,
           "Hitting 0 health should enter Dying state");
    const auto died =
        blockheads::UpdateSurvival(dying, ctx, blockheads::kDeathBarDurationSec + 0.5F);
    Expect(died.just_died && dying.life_state == blockheads::LifeState::kRegenerating,
           "Completing Death Bar should transition to Regenerating");
    const auto regen =
        blockheads::UpdateSurvival(dying, ctx, blockheads::kPortalRegenDurationSec + 0.5F);
    Expect(regen.just_regenerated &&
               dying.life_state == blockheads::LifeState::kAlive &&
               dying.health == 100.0F,
           "Completing Portal regeneration should restore Blockhead to full health");
}

void TestWorkerMineDropsAndQueuedCraft() {
    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = 64;
    config.height = 64;
    config.sea_level = 32;
    config.generate_terrain = false;
    world.Initialize(config);
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kDirt);
        world.SetBackwall(x, 10, blockheads::BlockType::kDirt);
    }

    const auto portal = world.PlaceSpawnPortal(blockheads::SpawnLocation{4, 11});
    blockheads::Worker worker;
    worker.SpawnAt(world, 5, 11);
    worker.SetPortalLocation(portal);

    const int dirt_before = worker.Items().CountItem(blockheads::ItemId::kDirt);
    world.SetForeground(8, 11, blockheads::BlockType::kStone);
    worker.Items().SelectPrimary(2);  // Flint Pickaxe
    worker.QueueOrToggleTile(world, 8, 11, true);
    for (int i = 0; i < 60; ++i) {
        worker.Update(world, 0.05F);
    }
    Expect(worker.Items().CountItem(blockheads::ItemId::kStone) >= 1,
           "Mining stone should deposit Stone into Worker Inventory");

    // Warp Workbench at Portal using 1 Dirt.
    const auto portal_recipes =
        blockheads::GetRecipesForStation(blockheads::MidgroundType::kPortal, 1);
    Expect(worker.QueueCraft(world, portal.x, portal.y, portal_recipes[0], 1),
           "Should queue Workbench warp at Portal");
    for (int i = 0; i < 80; ++i) {
        worker.Update(world, 0.05F);
    }
    Expect(worker.Items().CountItem(blockheads::ItemId::kWorkbench) == 1 &&
               worker.Items().CountItem(blockheads::ItemId::kDirt) == dirt_before - 1,
           "Completing Portal craft should consume 1 Dirt and grant 1 Workbench");
}

}  // namespace

int main() {
    TestInventoryBasketsAndStacking();
    TestCraftingProgressionAndRecipes();
    TestSurvivalBedsMeditationAirAndDeath();
    TestWorkerMineDropsAndQueuedCraft();

    if (g_failures > 0) {
        std::cerr << g_failures << " survival test check(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Blockheads Phase 4 survival tests passed.\n";
    return EXIT_SUCCESS;
}

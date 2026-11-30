#include "camera.hpp"
#include "pathfinder.hpp"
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

blockheads::World MakeFlatWorld(int width = 64, int height = 64) {
    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = width;
    config.height = height;
    config.sea_level = height / 2;
    config.generate_terrain = false;
    world.Initialize(config);

    for (int x = 0; x < width; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kDirt);
        world.SetBackwall(x, 10, blockheads::BlockType::kDirt);
    }
    return world;
}

void StepWorker(blockheads::Worker& worker,
                blockheads::World& world,
                float seconds,
                float dt = 0.05F) {
    const int steps = static_cast<int>(seconds / dt);
    for (int i = 0; i < steps; ++i) {
        worker.Update(world, dt);
    }
}

void TestPathfindingWalkStepClimbAndWrap() {
    auto world = MakeFlatWorld(64, 64);

    // 1-block step up at x = 15, blocked 2-block sheer wall at x = 20.
    world.SetForeground(15, 11, blockheads::BlockType::kDirt);

    const auto step_path = blockheads::FindPath(
        world, blockheads::GridPos{12, 11}, blockheads::GridPos{16, 11});
    Expect(step_path.found && !step_path.steps.empty(),
           "Worker should pathfind over a 1-block step");

    // Wrap across x = 0 <-> x = 63 seam.
    const auto wrap_path = blockheads::FindPath(
        world, blockheads::GridPos{2, 11}, blockheads::GridPos{61, 11});
    Expect(wrap_path.found && wrap_path.steps.size() <= 7,
           "Wrapped path across x=0..63 should take shortest cylindrical route");

    // 2-block sheer wall without backwall blocks horizontal passage.
    world.SetForeground(20, 11, blockheads::BlockType::kStone);
    world.SetForeground(20, 12, blockheads::BlockType::kStone);
    // Seal world the other way too so only climbing could pass.
    world.SetForeground(40, 11, blockheads::BlockType::kStone);
    world.SetForeground(40, 12, blockheads::BlockType::kStone);
    const auto blocked = blockheads::FindPath(
        world, blockheads::GridPos{18, 11}, blockheads::GridPos{22, 11});
    Expect(!blocked.found,
           "2-block wall with no backwall should block pathing");

    // Add bare backwall behind the 2-block wall at x=19, x=20, x=21 so Blockhead climbs over!
    for (int y = 11; y <= 14; ++y) {
        world.SetBackwall(19, y, blockheads::BlockType::kStone);
        world.SetBackwall(20, y, blockheads::BlockType::kStone);
        world.SetBackwall(21, y, blockheads::BlockType::kStone);
    }
    const auto climb_path = blockheads::FindPath(
        world, blockheads::GridPos{18, 11}, blockheads::GridPos{22, 11});
    Expect(climb_path.found,
           "Bare backwall behind 2-block wall should allow vertical climb");
}

void TestToolMatchEvaluation() {
    blockheads::Tile stone_tile{blockheads::BlockType::kStone,
                                blockheads::MidgroundType::kNone,
                                blockheads::BlockType::kStone};
    blockheads::Tile dirt_tile{blockheads::BlockType::kDirt,
                               blockheads::MidgroundType::kNone,
                               blockheads::BlockType::kDirt};
    blockheads::Tile magma_tile{blockheads::BlockType::kMagma,
                                blockheads::MidgroundType::kNone,
                                blockheads::BlockType::kMagma};
    blockheads::Tile open_tile{};

    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kFlintPickaxe, stone_tile, true) ==
               blockheads::ToolMatch::kOptimal,
           "Pickaxe on stone should be Green (Optimal)");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kFlintPickaxe, dirt_tile, true) ==
               blockheads::ToolMatch::kWrong,
           "Pickaxe on dirt should be Red (Wrong)");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kFlintSpade, dirt_tile, true) ==
               blockheads::ToolMatch::kOptimal,
           "Spade on dirt should be Green (Optimal)");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kFlintSpade, stone_tile, true) ==
               blockheads::ToolMatch::kWrong,
           "Spade on stone should be Red (Wrong)");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kNone, stone_tile, true) ==
               blockheads::ToolMatch::kNeutral,
           "Bare hand on stone should be White (Neutral)");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kFlintPickaxe, magma_tile, true) ==
               blockheads::ToolMatch::kWrong,
           "Magma should always evaluate as Wrong/unmineable");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kDirt, open_tile, false) ==
               blockheads::ToolMatch::kNeutral,
           "Placing dirt on open tile should be Neutral");
    Expect(blockheads::EvaluateToolMatch(
               blockheads::ItemId::kDirt, stone_tile, true) ==
               blockheads::ToolMatch::kWrong,
           "Placing dirt on solid tile should be Wrong");
}

void TestWorkerQueueMinePlaceAndCancel() {
    auto world = MakeFlatWorld(64, 64);
    world.SetForeground(6, 11, blockheads::BlockType::kStone);
    world.SetBackwall(6, 11, blockheads::BlockType::kStone);

    blockheads::Worker worker;
    worker.SpawnAt(world, 2, 11);
    worker.Items().SelectPrimary(6);  // Empty hand slot

    // Queue move and cancel by clicking same tile.
    Expect(worker.QueueOrToggleTile(world, 4, 11, false),
           "Queuing valid move should return true");
    Expect(worker.Queue().size() == 1, "Queue should hold 1 move");
    Expect(!worker.QueueOrToggleTile(world, 4, 11, false),
           "Clicking already-queued tile should cancel it");
    Expect(worker.Queue().empty(), "Queue should be empty after cancel");

    // Queue mining foreground stone at (6, 11) with pickaxe; backwall must stay.
    worker.Items().SelectPrimary(2);  // Flint Pickaxe
    Expect(worker.QueueOrToggleTile(world, 6, 11, true),
           "Queuing foreground stone mine should succeed");
    StepWorker(worker, world, 3.0F);
    Expect(!blockheads::IsSolidOpaque(world.GetTile(6, 11).foreground),
           "Mined foreground stone should become kAir");
    Expect(world.GetTile(6, 11).backwall == blockheads::BlockType::kStone,
           "Mining foreground should preserve underlying backwall");

    // Now mine the exposed backwall at (6, 11).
    Expect(worker.QueueOrToggleTile(world, 6, 11, false),
           "Queuing backwall mine with pickaxe should succeed");
    StepWorker(worker, world, 2.0F);
    Expect(world.GetTile(6, 11).backwall == blockheads::BlockType::kAir,
           "Mined backwall should become kAir");

    // Place dirt block next to worker at (8, 11), ensuring no overlap with feet.
    worker.Items().SelectPrimary(4);  // Starter Dirt stack
    Expect(worker.QueueOrToggleTile(world, 8, 11, false),
           "Queuing foreground dirt placement should succeed");
    StepWorker(worker, world, 2.0F);
    Expect(world.GetTile(8, 11).foreground == blockheads::BlockType::kDirt,
           "Placed foreground block should update world to kDirt");
}

void TestCameraPickTile() {
    auto world = MakeFlatWorld(64, 64);
    world.SetForeground(10, 11, blockheads::BlockType::kStone);
    world.SetBackwall(12, 12, blockheads::BlockType::kDirt);

    blockheads::Camera camera;
    camera.Configure(world.Width(), world.Height());
    camera.SetVisibleHeight(24.0F);

    // Center ray on foreground stone (10.5, 11.5).
    camera.SetCenter(10.5F, 11.5F);
    const auto fg_pick = camera.PickTile(world, 0.0F, 0.0F, 16.0F / 9.0F);
    Expect(fg_pick.valid && fg_pick.hit_foreground &&
               fg_pick.wrapped_x == 10 && fg_pick.y == 11,
           "Center ray on solid stone should pick foreground tile (10, 11)");

    // Center ray on backwall-only tile (12.5, 12.5).
    camera.SetCenter(12.5F, 12.5F);
    const auto bg_pick = camera.PickTile(world, 0.0F, 0.0F, 16.0F / 9.0F);
    Expect(bg_pick.valid && !bg_pick.hit_foreground &&
               bg_pick.wrapped_x == 12 && bg_pick.y == 12,
           "Center ray on exposed backwall should pick backwall tile (12, 12)");
}

}  // namespace

int main() {
    TestPathfindingWalkStepClimbAndWrap();
    TestToolMatchEvaluation();
    TestWorkerQueueMinePlaceAndCancel();
    TestCameraPickTile();

    if (g_failures > 0) {
        std::cerr << g_failures << " worker test check(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Blockheads Phase 2 worker tests passed.\n";
    return EXIT_SUCCESS;
}

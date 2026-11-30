#include "chunk_mesh.hpp"
#include "lighting.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cmath>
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

blockheads::World MakeBlankWorld(int width = 64, int height = 64) {
    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = width;
    config.height = height;
    config.sea_level = height / 2;
    config.generate_terrain = false;
    config.fog_of_war = true;
    world.Initialize(config);
    return world;
}

void TestBackwallAutoFillAndExposureRules() {
    auto world = MakeBlankWorld(64, 64);

    // Ground floor at y = 10.
    for (int x = 0; x < 64; ++x) {
        world.SetForeground(x, 10, blockheads::BlockType::kDirt);
        world.SetBackwall(x, 10, blockheads::BlockType::kDirt);
    }

    // Placing stone at y = 15 (5 blocks above y = 10) auto-fills backwall 11..15.
    world.PlaceSolidBlockWithBackwall(20, 15, blockheads::BlockType::kStone);
    Expect(world.GetTile(20, 15).backwall == blockheads::BlockType::kStone &&
               world.GetTile(20, 14).backwall == blockheads::BlockType::kStone &&
               world.GetTile(20, 11).backwall == blockheads::BlockType::kStone,
           "Solid placement should auto-fill backwall down to ground within 9 blocks");

    // Reinforced Platform at y = 13 blocks downward auto-backwall from y = 16.
    world.SetForeground(24, 13, blockheads::BlockType::kReinforcedPlatform);
    world.PlaceSolidBlockWithBackwall(24, 16, blockheads::BlockType::kDirt);
    Expect(world.GetTile(24, 16).backwall == blockheads::BlockType::kDirt &&
               world.GetTile(24, 15).backwall == blockheads::BlockType::kAir &&
               world.GetTile(24, 12).backwall == blockheads::BlockType::kAir,
           "Reinforced Platform should prevent downward auto-backwall generation");

    // 2-exposed-sides backwall removal rule:
    // Build a 3x3 backwall block (x=30..32, y=20..22). Center (31,21) has 0 exposed sides.
    for (int y = 20; y <= 22; ++y) {
        for (int x = 30; x <= 32; ++x) {
            world.SetBackwall(x, y, blockheads::BlockType::kStone);
        }
    }
    Expect(!world.CanMineBackwall(31, 21),
           "Interior backwall with 0 exposed edges must not be mineable");
    Expect(!world.CanMineBackwall(31, 22),
           "Edge backwall with only 1 exposed side must not be mineable");
    Expect(world.CanMineBackwall(30, 22),
           "Corner backwall with 2 exposed sides must be mineable");
}

void TestLightingPenetrationGlassAndTorches() {
    auto world = MakeBlankWorld(64, 64);
    for (int y = 0; y <= 20; ++y) {
        for (int x = 0; x < 64; ++x) {
            world.SetForeground(x, y, blockheads::BlockType::kDirt);
            world.SetBackwall(x, y, blockheads::BlockType::kDirt);
        }
    }
    blockheads::RecomputeWorldLighting(world);

    Expect(world.GetSkyLight(10, 21) == blockheads::kMaxLightLevel,
           "Open sky tile above surface should have max sky light (24)");
    Expect(world.GetSkyLight(10, 20) > 0 && world.GetSkyLight(10, 17) > 0,
           "Sunlight should penetrate 4-5 blocks into solid dirt");
    Expect(world.GetSkyLight(10, 14) == 0,
           "Sunlight should decay to 0 deeper than 5 solid blocks");

    // Build enclosed dark stone chamber at x=25..31, y=21..26 with roof + backwall.
    for (int y = 21; y <= 26; ++y) {
        for (int x = 25; x <= 31; ++x) {
            world.SetBackwall(x, y, blockheads::BlockType::kStone);
            if (x == 25 || x == 31 || y == 26) {
                world.SetForeground(x, y, blockheads::BlockType::kStone);
            }
        }
    }
    blockheads::UpdateLightingRegion(world, 28, 23, 18);
    const std::uint8_t dark_room_sky = world.GetSkyLight(28, 25);
    Expect(dark_room_sky < blockheads::kMaxLightLevel && dark_room_sky <= 19,
           "Enclosed room with solid roof and backwall should be shaded");

    // Replace roof block with kGlass -> transmits sunlight directly inside.
    world.SetForeground(28, 26, blockheads::BlockType::kGlass);
    world.SetBackwall(28, 26, blockheads::BlockType::kAir);
    blockheads::UpdateLightingRegion(world, 28, 23, 18);
    Expect(world.GetSkyLight(28, 25) >= 22 &&
               world.GetSkyLight(28, 25) > dark_room_sky,
           "Glass window should transmit bright sunlight indoors");

    // Torches vs Oil/Steel Lantern radii in deep underground cave (y=4..8).
    for (int x = 8; x <= 48; ++x) {
        world.SetForeground(x, 6, blockheads::BlockType::kAir);
    }
    world.SetMidground(10, 6, blockheads::MidgroundType::kTorch);
    blockheads::UpdateLightingRegion(world, 10, 6, 26);
    Expect(world.GetBlockLight(10, 6) == 9 && world.GetBlockLight(18, 6) == 1 &&
               world.GetBlockLight(19, 6) == 0,
           "Basic Torch should illuminate ~9 blocks");

    world.SetMidground(10, 6, blockheads::MidgroundType::kSteelLantern);
    blockheads::UpdateLightingRegion(world, 10, 6, 28);
    Expect(world.GetBlockLight(10, 6) == 24 && world.GetBlockLight(30, 6) > 0,
           "Steel Lantern should illuminate 24 blocks");
}

void TestFogOfWarAndWorldClock() {
    auto world = MakeBlankWorld(64, 64);
    Expect(!world.IsExplored(0, 10), "Tiles start unexplored when fog_of_war is true");
    world.RevealAround(0, 10, 4);
    Expect(world.IsExplored(62, 10) && world.IsExplored(2, 10),
           "RevealAround should wrap seamlessly across x=0..63");
    Expect(!world.IsExplored(20, 10),
           "Distant unvisited tiles should stay unexplored");

    // Unexplored tile emits 0 light in mesh.
    world.SetForeground(20, 10, blockheads::BlockType::kStone);
    const auto unseen_mesh = blockheads::BuildChunkMesh(world, 0, 0);
    bool found_zero_lit = false;
    for (const auto& v : unseen_mesh.opaque_vertices) {
        if (v.x >= 19.9F && v.x <= 21.1F && v.sky_light == 0.0F &&
            v.block_light == 0.0F) {
            found_zero_lit = true;
            break;
        }
    }
    Expect(found_zero_lit, "Unexplored tiles in fog-of-war must emit zero lighting");

    blockheads::WorldClock clock;
    clock.SetTimeOfDay(0.50F);
    const auto noon = clock.EvaluateSky(256.0F, 1024);
    clock.SetTimeOfDay(0.00F);
    const auto midnight = clock.EvaluateSky(256.0F, 1024);
    Expect(noon.sky_light_tint.g > midnight.sky_light_tint.g * 2.0F,
           "Noon sky light should be much brighter than midnight");
    Expect(midnight.star_visibility > 0.9F && noon.star_visibility < 0.05F,
           "Stars should be visible at midnight and hidden at noon");

    // 20-minute day cycle + 8-phase moon progression.
    clock.Advance(blockheads::kDayDurationSeconds * 2.0F, 1.0F);
    Expect(clock.DayNumber() == 3 && clock.MoonPhase() == 2,
           "Advancing 2 * 1200s should reach Day 3 and Moon Phase 2");

    // Latitude celestial motion: North Pole (0) moves horizontally, East Equator (width/4) vertically.
    clock.SetTimeOfDay(0.35F);
    const auto pole_sky = clock.EvaluateSky(0.0F, 1024);
    const auto eq_sky = clock.EvaluateSky(256.0F, 1024);
    Expect(std::abs(pole_sky.sun_screen_offset.x) >
               std::abs(eq_sky.sun_screen_offset.x) + 0.3F,
           "North Pole sun path should sweep horizontally while Equator stays centered horizontally");
}

}  // namespace

int main() {
    TestBackwallAutoFillAndExposureRules();
    TestLightingPenetrationGlassAndTorches();
    TestFogOfWarAndWorldClock();

    if (g_failures > 0) {
        std::cerr << g_failures << " lighting test check(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Blockheads Phase 3 lighting tests passed.\n";
    return EXIT_SUCCESS;
}

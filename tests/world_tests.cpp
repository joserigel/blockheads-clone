#include "camera.hpp"
#include "chunk_mesh.hpp"
#include "texture_atlas.hpp"
#include "world.hpp"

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

void TestCylindricalWrapAndSizes() {
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kTiny) == 1024,
           "Tiny world size should be 1024");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kSmall) == 4096,
           "Small world size should be 4096");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kNormal) == 16384,
           "Normal world size should be 16384");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kHuge) == 65536,
           "Huge world size should be 65536");
    Expect(blockheads::WorldCircumference(blockheads::WorldSize::kExtraHuge) == 262144,
           "ExtraHuge world size should be 262144");

    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = 128;
    config.height = 128;
    config.sea_level = 64;
    config.generate_terrain = false;
    world.Initialize(config);

    Expect(world.Width() == 128, "World width should be 128");
    Expect(world.Height() == 128, "World height should be 128");
    Expect(world.ChunkCountX() == 4, "ChunkCountX should be 4");
    Expect(world.ChunkCountY() == 4, "ChunkCountY should be 4");

    Expect(world.WrapX(0) == 0, "WrapX(0) == 0");
    Expect(world.WrapX(-1) == 127, "WrapX(-1) == 127");
    Expect(world.WrapX(-129) == 127, "WrapX(-129) == 127");
    Expect(world.WrapX(128) == 0, "WrapX(128) == 0");
    Expect(world.WrapX(259) == 3, "WrapX(259) == 3");

    Expect(world.WrapChunkX(-1) == 3, "WrapChunkX(-1) == 3");
    Expect(world.WrapChunkX(4) == 0, "WrapChunkX(4) == 0");
    Expect(!world.IsValidY(-1), "Negative Y should be invalid");
    Expect(!world.IsValidY(128), "Y == height should be invalid");
    Expect(world.IsValidY(0) && world.IsValidY(127), "Valid Y bounds");
}

void TestDeterministicTerrainAndSeam() {
    blockheads::WorldConfig config_a;
    config_a.width = 512;
    config_a.height = 256;
    config_a.sea_level = 128;
    config_a.seed = 4242U;

    blockheads::World world_a;
    blockheads::World world_b;
    world_a.Initialize(config_a);
    world_b.Initialize(config_a);

    for (int x = 0; x < config_a.width; x += 17) {
        Expect(world_a.SurfaceHeightAt(x) == world_b.SurfaceHeightAt(x),
               "Equal seeds should produce identical surface heights");
        const int y = world_a.SurfaceHeightAt(x);
        Expect(world_a.GetTile(x, y).foreground == world_b.GetTile(x, y).foreground,
               "Equal seeds should produce identical surface blocks");
    }

    const int seam_diff = std::abs(world_a.SurfaceHeightAt(0) -
                                   world_a.SurfaceHeightAt(config_a.width - 1));
    Expect(seam_diff <= 2,
           "Cylindrical seam between x=0 and x=width-1 should be continuous");

    Expect(world_a.GetTile(0, 0).foreground == blockheads::BlockType::kMagma,
           "Bottom row y=0 should be magma");
    Expect(world_a.GetTile(0, config_a.height - 1).foreground ==
               blockheads::BlockType::kAir,
           "Top row should be air");

    blockheads::WorldConfig config_c = config_a;
    config_c.seed = 9999U;
    blockheads::World world_c;
    world_c.Initialize(config_c);
    bool any_difference = false;
    for (int x = 0; x < config_a.width; x += 16) {
        if (world_a.SurfaceHeightAt(x) != world_c.SurfaceHeightAt(x)) {
            any_difference = true;
            break;
        }
    }
    Expect(any_difference, "Different seeds should produce different terrain");
}

void TestTileMutationAndRevisions() {
    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = 64;
    config.height = 64;
    config.sea_level = 32;
    config.generate_terrain = false;
    world.Initialize(config);

    const std::uint64_t initial_rev = world.Revision();
    const std::uint64_t chunk_rev_before = world.FindChunk(1, 0)->revision;

    world.SetForeground(-1, 5, blockheads::BlockType::kStone);
    Expect(world.GetTile(63, 5).foreground == blockheads::BlockType::kStone,
           "SetForeground(-1, 5) should wrap to x=63");
    Expect(world.Revision() > initial_rev,
           "Mutating foreground should increment world revision");
    Expect(world.FindChunk(1, 0)->revision > chunk_rev_before,
           "Mutating tile should increment target chunk revision");

    world.SetBackwall(63, 5, blockheads::BlockType::kDirt);
    Expect(world.GetTile(-1, 5).backwall == blockheads::BlockType::kDirt,
           "SetBackwall should preserve foreground and update backwall");

    // Out-of-bounds Y must safely no-op.
    const std::uint64_t rev_before_oob = world.Revision();
    world.SetForeground(10, -5, blockheads::BlockType::kDirt);
    world.SetForeground(10, 64, blockheads::BlockType::kDirt);
    Expect(world.Revision() == rev_before_oob,
           "Out-of-bounds Y mutation must be ignored");
}

void TestChunkMeshHiddenFaceCulling() {
    blockheads::World world;
    blockheads::WorldConfig config;
    config.width = 64;
    config.height = 64;
    config.sea_level = 32;
    config.generate_terrain = false;
    config.fog_of_war = false;
    world.Initialize(config);

    // Empty chunk -> 0 vertices.
    const auto empty_mesh = blockheads::BuildChunkMesh(world, 0, 0);
    Expect(empty_mesh.opaque_vertices.empty() &&
               empty_mesh.translucent_vertices.empty(),
           "Empty air chunk should emit 0 vertices");

    // Isolated solid block -> 5 faces (front, top, bottom, left, right) * 6 = 30.
    world.SetForeground(10, 10, blockheads::BlockType::kStone);
    const auto single_mesh = blockheads::BuildChunkMesh(world, 0, 0);
    Expect(single_mesh.opaque_vertices.size() == 30,
           "Isolated solid block should emit 30 vertices (back face culled)");

    // Open foreground with backwall -> 1 quad = 6 vertices at z = -1.0f.
    world.SetBackwall(12, 12, blockheads::BlockType::kDirt);
    const auto with_backwall = blockheads::BuildChunkMesh(world, 0, 0);
    Expect(with_backwall.opaque_vertices.size() == 36,
           "Open tile with backwall should add 6 vertices");
    Expect(with_backwall.opaque_vertices.back().z == -1.0F,
           "Backwall quad should sit on the z=-1.0 plane");

    // Water tile -> translucent_vertices only, leaving opaque_vertices untouched.
    world.SetForeground(14, 14, blockheads::BlockType::kWater);
    const auto with_water = blockheads::BuildChunkMesh(world, 0, 0);
    Expect(with_water.opaque_vertices.size() == 36,
           "Water tile should not emit opaque vertices");
    Expect(with_water.translucent_vertices.size() == 36 &&
               with_water.translucent_vertices.front().a < 0.9F,
           "Isolated water tile with air around it should emit 36 translucent vertices");

    // Adjacent blocks across the cylindrical seam (x=0 and x=63) should cull
    // their shared side face so each emits 24 vertices (4 exposed faces).
    blockheads::World seam_world;
    seam_world.Initialize(config);
    seam_world.SetForeground(0, 20, blockheads::BlockType::kDirt);
    seam_world.SetForeground(63, 20, blockheads::BlockType::kDirt);
    const auto left_seam_chunk = blockheads::BuildChunkMesh(seam_world, 0, 0);
    const auto right_seam_chunk = blockheads::BuildChunkMesh(seam_world, 1, 0);
    Expect(left_seam_chunk.opaque_vertices.size() == 24,
           "Block at x=0 should cull left face against x=width-1");
    Expect(right_seam_chunk.opaque_vertices.size() == 24,
           "Block at x=width-1 should cull right face against x=0");
}

void TestDryLandSpawnAndTextureAtlas() {
    blockheads::World default_world;
    default_world.Initialize();
    const blockheads::SpawnLocation spawn = default_world.FindDrySpawn();
    Expect(spawn.y >= default_world.SeaLevel() + 2,
           "Default spawn should be on dry land above sea level");
    Expect(default_world.GetTile(spawn.x, spawn.y - 1).foreground ==
               blockheads::BlockType::kGrass,
           "Default spawn should stand on grass");
    Expect(default_world.GetTile(spawn.x, spawn.y).foreground ==
                   blockheads::BlockType::kAir &&
               default_world.GetTile(spawn.x, spawn.y + 1).foreground ==
                   blockheads::BlockType::kAir,
           "Default spawn should have 2 blocks of open air for the Blockhead");

    const blockheads::TextureAtlasData atlas =
        blockheads::BuildProceduralTextureAtlas();
    Expect(atlas.width == 128 && atlas.height == 64 &&
               atlas.rgba.size() == 128U * 64U * 4U,
           "Procedural atlas should be a 128x64 RGBA buffer");

    const int grass_side_idx = static_cast<int>(blockheads::AtlasTile::kGrassSide);
    const int base_x = (grass_side_idx % blockheads::kAtlasGridCols) *
                       blockheads::kAtlasTileSize;
    const int base_y = (grass_side_idx / blockheads::kAtlasGridCols) *
                       blockheads::kAtlasTileSize;
    const std::size_t top_px =
        (static_cast<std::size_t>(base_y + 15) * 128U + static_cast<std::size_t>(base_x + 4)) *
        4U;
    const std::size_t bot_px =
        (static_cast<std::size_t>(base_y) * 128U + static_cast<std::size_t>(base_x + 4)) *
        4U;
    Expect(atlas.rgba[top_px + 1U] > atlas.rgba[bot_px + 1U],
           "Grass side top row should be greener than bottom dirt row");
}

void TestCameraWrapZoomAndMapView() {
    blockheads::Camera camera;
    camera.Configure(1024, 1024);
    camera.SetCenter(-10.0F, 512.0F);
    Expect(std::abs(camera.CenterX() - 1014.0F) < 1e-3F,
           "Camera CenterX should wrap negatively into [0, width)");

    camera.Pan(20.0F, 2000.0F);
    Expect(std::abs(camera.CenterX() - 10.0F) < 1e-3F,
           "Camera Pan should wrap past width back near 0");
    Expect(std::abs(camera.CenterY() - 1024.0F) < 1e-3F,
           "Camera CenterY should clamp to world height");

    camera.SetVisibleHeight(24.0F);
    Expect(!camera.IsMapView(), "Default zoom should not be Map View");

    camera.SetVisibleHeight(blockheads::kMapViewThreshold);
    Expect(camera.IsMapView(), "Height at threshold should enter Map View");

    camera.ZoomByFactor(100.0F);
    Expect(std::abs(camera.VisibleHeight() - blockheads::kMaxVisibleHeight) < 1e-3F,
           "Camera zoom should clamp at max visible height");

    camera.ZoomByFactor(0.0001F);
    Expect(std::abs(camera.VisibleHeight() - blockheads::kMinVisibleHeight) < 1e-3F,
           "Camera zoom should clamp at min visible height");

    const auto visible = camera.ComputeVisibleChunks(16.0F / 9.0F);
    Expect(visible.min_cy >= 0 && visible.max_cy < 32,
           "Visible chunk Y bounds should stay within [0, ChunkCountY)");
    Expect(visible.max_cx >= visible.min_cx,
           "Visible chunk X bounds should form a valid range");
}

}  // namespace

int main() {
    TestCylindricalWrapAndSizes();
    TestDeterministicTerrainAndSeam();
    TestTileMutationAndRevisions();
    TestChunkMeshHiddenFaceCulling();
    TestDryLandSpawnAndTextureAtlas();
    TestCameraWrapZoomAndMapView();

    if (g_failures > 0) {
        std::cerr << g_failures << " test check(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Blockheads Phase 1 world tests passed.\n";
    return EXIT_SUCCESS;
}

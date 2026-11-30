#include "chunk_mesh.hpp"

#include "lighting.hpp"
#include "texture_atlas.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

constexpr float kDepthBackShade = 0.72F;

struct LightPair {
    float sky = 0.0F;
    float block = 0.0F;
};

AtlasTile AtlasTileForSolidBlock(BlockType type) noexcept {
    switch (type) {
        case BlockType::kAir:
            return AtlasTile::kWhite;
        case BlockType::kGrass:
            return AtlasTile::kGrassSide;
        case BlockType::kDirt:
            return AtlasTile::kDirt;
        case BlockType::kStone:
            return AtlasTile::kStone;
        case BlockType::kLimestone:
            return AtlasTile::kLimestone;
        case BlockType::kMarble:
            return AtlasTile::kMarble;
        case BlockType::kSand:
            return AtlasTile::kSand;
        case BlockType::kSnow:
            return AtlasTile::kSnow;
        case BlockType::kIce:
            return AtlasTile::kIce;
        case BlockType::kWater:
            return AtlasTile::kWater;
        case BlockType::kBasalt:
            return AtlasTile::kBasalt;
        case BlockType::kMagma:
            return AtlasTile::kMagma;
        case BlockType::kGlass:
            return AtlasTile::kGlass;
        case BlockType::kReinforcedPlatform:
            return AtlasTile::kReinforcedPlatform;
    }
    return AtlasTile::kWhite;
}

AtlasTile AtlasTileForBackwall(BlockType type) noexcept {
    if (type == BlockType::kGrass) {
        return AtlasTile::kDirt;
    }
    return AtlasTileForSolidBlock(type);
}

LightPair SampleTileLight(const World& world, int wx, int wy) noexcept {
    if (world.FogOfWarEnabled() && !world.IsExplored(wx, wy)) {
        return LightPair{0.0F, 0.0F};
    }
    const float denom = static_cast<float>(kMaxLightLevel);
    float sky = static_cast<float>(world.GetSkyLight(wx, wy)) / denom;
    float blk = static_cast<float>(world.GetBlockLight(wx, wy)) / denom;
    if (world.GetTile(wx, wy).foreground == BlockType::kMagma) {
        blk = 1.0F;
    }
    return LightPair{std::clamp(sky, 0.0F, 1.0F), std::clamp(blk, 0.0F, 1.0F)};
}

LightPair MaxLightPair(LightPair a, LightPair b) noexcept {
    return LightPair{std::max(a.sky, b.sky), std::max(a.block, b.block)};
}

void AppendQuad(std::vector<BlockVertex>& out,
                const BlockVertex& v0,
                const BlockVertex& v1,
                const BlockVertex& v2,
                const BlockVertex& v3) {
    out.push_back(v0);
    out.push_back(v1);
    out.push_back(v2);
    out.push_back(v0);
    out.push_back(v2);
    out.push_back(v3);
}

void EmitFrontQuad(std::vector<BlockVertex>& out,
                   float x0,
                   float y0,
                   float x1,
                   float y1,
                   float z,
                   const std::array<float, 4>& corner_shade,
                   float alpha,
                   UvRect uv,
                   LightPair light) {
    AppendQuad(
        out,
        BlockVertex{x0, y0, z, corner_shade[0], corner_shade[0], corner_shade[0],
                    alpha, uv.u0, uv.v0, light.sky, light.block},
        BlockVertex{x1, y0, z, corner_shade[1], corner_shade[1], corner_shade[1],
                    alpha, uv.u1, uv.v0, light.sky, light.block},
        BlockVertex{x1, y1, z, corner_shade[2], corner_shade[2], corner_shade[2],
                    alpha, uv.u1, uv.v1, light.sky, light.block},
        BlockVertex{x0, y1, z, corner_shade[3], corner_shade[3], corner_shade[3],
                    alpha, uv.u0, uv.v1, light.sky, light.block});
}

void EmitTopQuad(std::vector<BlockVertex>& out,
                 float x0,
                 float x1,
                 float y,
                 float z0,
                 float z1,
                 float front_shade,
                 float back_shade,
                 float alpha,
                 UvRect uv,
                 LightPair light) {
    AppendQuad(
        out,
        BlockVertex{x0, y, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u0, uv.v0, light.sky, light.block},
        BlockVertex{x1, y, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u1, uv.v0, light.sky, light.block},
        BlockVertex{x1, y, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u1, uv.v1, light.sky, light.block},
        BlockVertex{x0, y, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u0, uv.v1, light.sky, light.block});
}

void EmitBottomQuad(std::vector<BlockVertex>& out,
                    float x0,
                    float x1,
                    float y,
                    float z0,
                    float z1,
                    float front_shade,
                    float back_shade,
                    float alpha,
                    UvRect uv,
                    LightPair light) {
    AppendQuad(
        out,
        BlockVertex{x0, y, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u0, uv.v0, light.sky, light.block},
        BlockVertex{x1, y, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u1, uv.v0, light.sky, light.block},
        BlockVertex{x1, y, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u1, uv.v1, light.sky, light.block},
        BlockVertex{x0, y, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u0, uv.v1, light.sky, light.block});
}

void EmitRightQuad(std::vector<BlockVertex>& out,
                   float x,
                   float y0,
                   float y1,
                   float z0,
                   float z1,
                   float front_shade,
                   float back_shade,
                   float alpha,
                   UvRect uv,
                   LightPair light) {
    AppendQuad(
        out,
        BlockVertex{x, y0, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u0, uv.v0, light.sky, light.block},
        BlockVertex{x, y0, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u1, uv.v0, light.sky, light.block},
        BlockVertex{x, y1, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u1, uv.v1, light.sky, light.block},
        BlockVertex{x, y1, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u0, uv.v1, light.sky, light.block});
}

void EmitLeftQuad(std::vector<BlockVertex>& out,
                  float x,
                  float y0,
                  float y1,
                  float z0,
                  float z1,
                  float front_shade,
                  float back_shade,
                  float alpha,
                  UvRect uv,
                  LightPair light) {
    AppendQuad(
        out,
        BlockVertex{x, y0, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u0, uv.v0, light.sky, light.block},
        BlockVertex{x, y0, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u1, uv.v0, light.sky, light.block},
        BlockVertex{x, y1, z1, front_shade, front_shade, front_shade, alpha,
                    uv.u1, uv.v1, light.sky, light.block},
        BlockVertex{x, y1, z0, back_shade, back_shade, back_shade, alpha,
                    uv.u0, uv.v1, light.sky, light.block});
}

void EmitColoredQuad(std::vector<BlockVertex>& out,
                     float x0,
                     float y0,
                     float x1,
                     float y1,
                     float z,
                     float r,
                     float g,
                     float b,
                     float sky_light,
                     float block_light,
                     UvRect uv) {
    AppendQuad(
        out,
        BlockVertex{x0, y0, z, r, g, b, 1.0F, uv.u0, uv.v0, sky_light, block_light},
        BlockVertex{x1, y0, z, r, g, b, 1.0F, uv.u1, uv.v0, sky_light, block_light},
        BlockVertex{x1, y1, z, r, g, b, 1.0F, uv.u1, uv.v1, sky_light, block_light},
        BlockVertex{x0, y1, z, r, g, b, 1.0F, uv.u0, uv.v1, sky_light, block_light});
}

void EmitMidgroundLightFixture(std::vector<BlockVertex>& out,
                               float wx,
                               float wy,
                               MidgroundType type,
                               LightPair tile_light) {
    const UvRect wood_uv = GetAtlasUv(AtlasTile::kTorchWood);
    const UvRect white_uv = GetAtlasUv(AtlasTile::kWhite);
    const UvRect metal_uv = GetAtlasUv(AtlasTile::kReinforcedPlatform);
    const UvRect stone_uv = GetAtlasUv(AtlasTile::kStone);

    if (type == MidgroundType::kTorch || type == MidgroundType::kIceTorch) {
        EmitFrontQuad(out, wx + 0.43F, wy + 0.14F, wx + 0.57F, wy + 0.62F,
                      -0.78F, {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, wood_uv,
                      tile_light);
        const bool is_ice = (type == MidgroundType::kIceTorch);
        EmitColoredQuad(out, wx + 0.39F, wy + 0.62F, wx + 0.61F, wy + 0.86F,
                        -0.74F, is_ice ? 0.55F : 1.00F, is_ice ? 0.90F : 0.78F,
                        is_ice ? 1.00F : 0.24F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kOilLantern ||
        type == MidgroundType::kSteelLantern) {
        const float frame_shade =
            (type == MidgroundType::kSteelLantern) ? 0.75F : 0.62F;
        EmitFrontQuad(out, wx + 0.32F, wy + 0.24F, wx + 0.68F, wy + 0.76F, -0.78F,
                      {{frame_shade, frame_shade, frame_shade, frame_shade}}, 1.0F,
                      metal_uv, tile_light);
        EmitColoredQuad(out, wx + 0.38F, wy + 0.34F, wx + 0.62F, wy + 0.62F,
                        -0.74F, 1.0F, 0.90F, 0.48F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kPortal) {
        EmitFrontQuad(out, wx + 0.08F, wy, wx + 0.92F, wy + 0.18F, -0.78F,
                      {{0.78F, 0.78F, 0.78F, 0.78F}}, 1.0F, stone_uv, tile_light);
        EmitFrontQuad(out, wx + 0.12F, wy + 0.18F, wx + 0.26F, wy + 1.45F, -0.78F,
                      {{0.78F, 0.78F, 0.78F, 0.78F}}, 1.0F, stone_uv, tile_light);
        EmitFrontQuad(out, wx + 0.74F, wy + 0.18F, wx + 0.88F, wy + 1.45F, -0.78F,
                      {{0.78F, 0.78F, 0.78F, 0.78F}}, 1.0F, stone_uv, tile_light);
        EmitFrontQuad(out, wx + 0.12F, wy + 1.45F, wx + 0.88F, wy + 1.68F, -0.78F,
                      {{0.84F, 0.84F, 0.84F, 0.84F}}, 1.0F, stone_uv, tile_light);
        EmitColoredQuad(out, wx + 0.26F, wy + 0.18F, wx + 0.74F, wy + 1.45F,
                        -0.82F, 0.28F, 0.72F, 1.00F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kCampfire) {
        EmitFrontQuad(out, wx + 0.14F, wy, wx + 0.86F, wy + 0.22F, -0.76F,
                      {{0.90F, 0.90F, 0.90F, 0.90F}}, 1.0F, wood_uv, tile_light);
        EmitColoredQuad(out, wx + 0.26F, wy + 0.20F, wx + 0.74F, wy + 0.68F,
                        -0.72F, 1.00F, 0.56F, 0.12F, -1.0F, 1.0F, white_uv);
        EmitColoredQuad(out, wx + 0.36F, wy + 0.24F, wx + 0.64F, wy + 0.52F,
                        -0.70F, 1.00F, 0.90F, 0.32F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kWoodenBed || type == MidgroundType::kSoftBed) {
        EmitFrontQuad(out, wx + 0.06F, wy, wx + 0.94F, wy + 0.26F, -0.76F,
                      {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, wood_uv, tile_light);
        const bool soft = (type == MidgroundType::kSoftBed);
        EmitColoredQuad(out, wx + 0.08F, wy + 0.26F, wx + 0.92F, wy + 0.44F,
                        -0.74F, soft ? 0.88F : 0.78F, soft ? 0.32F : 0.76F,
                        soft ? 0.36F : 0.68F, tile_light.sky, tile_light.block, white_uv);
        EmitColoredQuad(out, wx + 0.10F, wy + 0.44F, wx + 0.36F, wy + 0.56F,
                        -0.72F, 0.95F, 0.95F, 0.95F, tile_light.sky, tile_light.block, white_uv);
        return;
    }

    if (type == MidgroundType::kWoodenChest) {
        EmitFrontQuad(out, wx + 0.14F, wy, wx + 0.86F, wy + 0.60F, -0.76F,
                      {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, wood_uv, tile_light);
        EmitColoredQuad(out, wx + 0.44F, wy + 0.30F, wx + 0.56F, wy + 0.44F,
                        -0.73F, 0.92F, 0.78F, 0.28F, tile_light.sky, tile_light.block, white_uv);
        return;
    }

    if (type == MidgroundType::kKiln || type == MidgroundType::kFurnace) {
        const bool is_furnace = (type == MidgroundType::kFurnace);
        EmitFrontQuad(out, wx + 0.10F, wy, wx + 0.90F, wy + 0.88F, -0.76F,
                      {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F,
                      is_furnace ? metal_uv : stone_uv, tile_light);
        EmitColoredQuad(out, wx + 0.30F, wy + 0.10F, wx + 0.70F, wy + 0.46F,
                        -0.73F, 1.00F, 0.48F, 0.14F, -1.0F, 1.0F, white_uv);
        return;
    }

    // Workbench / Woodwork / Craft / Tool benches: sturdy table + colored tool trim.
    EmitFrontQuad(out, wx + 0.12F, wy, wx + 0.24F, wy + 0.58F, -0.76F,
                  {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F, wood_uv, tile_light);
    EmitFrontQuad(out, wx + 0.76F, wy, wx + 0.88F, wy + 0.58F, -0.76F,
                  {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F, wood_uv, tile_light);
    EmitFrontQuad(out, wx + 0.06F, wy + 0.54F, wx + 0.94F, wy + 0.74F, -0.74F,
                  {{1.0F, 1.0F, 1.0F, 1.0F}}, 1.0F,
                  (type == MidgroundType::kToolBench) ? metal_uv : wood_uv,
                  tile_light);
    float tr = 0.75F;
    float tg = 0.55F;
    float tb = 0.30F;
    if (type == MidgroundType::kWorkbench) {
        tr = 0.36F;
        tg = 0.76F;
        tb = 0.92F;
    } else if (type == MidgroundType::kCraftBench) {
        tr = 0.90F;
        tg = 0.68F;
        tb = 0.26F;
    } else if (type == MidgroundType::kToolBench) {
        tr = 0.82F;
        tg = 0.84F;
        tb = 0.88F;
    }
    EmitColoredQuad(out, wx + 0.26F, wy + 0.74F, wx + 0.74F, wy + 0.88F,
                    -0.72F, tr, tg, tb, tile_light.sky, tile_light.block, white_uv);
}

float ComputeCornerAo(const World& world, int wx, int wy, int dx, int dy) noexcept {
    const bool side_x = IsSolidOpaque(world.GetTile(wx + dx, wy).foreground);
    const bool side_y = IsSolidOpaque(world.GetTile(wx, wy + dy).foreground);
    const bool corner = IsSolidOpaque(world.GetTile(wx + dx, wy + dy).foreground);

    const int occluders =
        (side_x && side_y)
            ? 3
            : (static_cast<int>(side_x) + static_cast<int>(side_y) +
               static_cast<int>(corner));

    constexpr std::array<float, 4> kAoCurve = {{1.00F, 0.74F, 0.56F, 0.42F}};
    return kAoCurve[static_cast<std::size_t>(occluders)];
}

}  // namespace

ColorRgb GetBlockMapColor(BlockType type) noexcept {
    switch (type) {
        case BlockType::kAir:
            return ColorRgb{0.45F, 0.68F, 0.88F};
        case BlockType::kGrass:
            return ColorRgb{0.34F, 0.68F, 0.27F};
        case BlockType::kDirt:
            return ColorRgb{0.55F, 0.37F, 0.22F};
        case BlockType::kStone:
            return ColorRgb{0.49F, 0.51F, 0.54F};
        case BlockType::kLimestone:
            return ColorRgb{0.73F, 0.71F, 0.63F};
        case BlockType::kMarble:
            return ColorRgb{0.89F, 0.89F, 0.91F};
        case BlockType::kSand:
            return ColorRgb{0.85F, 0.77F, 0.52F};
        case BlockType::kSnow:
            return ColorRgb{0.93F, 0.96F, 0.99F};
        case BlockType::kIce:
            return ColorRgb{0.59F, 0.84F, 0.96F};
        case BlockType::kWater:
            return ColorRgb{0.18F, 0.49F, 0.84F};
        case BlockType::kBasalt:
            return ColorRgb{0.23F, 0.24F, 0.27F};
        case BlockType::kMagma:
            return ColorRgb{0.96F, 0.34F, 0.08F};
        case BlockType::kGlass:
            return ColorRgb{0.72F, 0.90F, 0.96F};
        case BlockType::kReinforcedPlatform:
            return ColorRgb{0.48F, 0.52F, 0.58F};
    }
    return ColorRgb{0.0F, 0.0F, 0.0F};
}

ChunkMeshData BuildChunkMesh(const World& world, int chunk_x, int chunk_y) {
    ChunkMeshData mesh;
    const int wrapped_cx = world.WrapChunkX(chunk_x);
    const Chunk* chunk = world.FindChunk(wrapped_cx, chunk_y);
    if (chunk == nullptr) {
        return mesh;
    }

    const int base_x = wrapped_cx * kChunkSize;
    const int base_y = chunk_y * kChunkSize;
    mesh.opaque_vertices.reserve(kChunkSize * kChunkSize * 6);

    for (int local_y = 0; local_y < kChunkSize; ++local_y) {
        const int wy = base_y + local_y;
        const float y0 = static_cast<float>(wy);
        const float y1 = y0 + 1.0F;

        for (int local_x = 0; local_x < kChunkSize; ++local_x) {
            const Tile& tile = chunk->At(local_x, local_y);
            const int wx = base_x + local_x;
            const float x0 = static_cast<float>(wx);
            const float x1 = x0 + 1.0F;
            const LightPair self_light = SampleTileLight(world, wx, wy);

            if (tile.foreground == BlockType::kGlass) {
                const UvRect glass_uv = GetAtlasUv(AtlasTile::kGlass);
                EmitFrontQuad(mesh.translucent_vertices,
                              x0,
                              y0,
                              x1,
                              y1,
                              -0.02F,
                              {{1.0F, 1.0F, 1.0F, 1.0F}},
                              1.0F,
                              glass_uv,
                              self_light);
                if (!IsSolidOpaque(world.GetTile(wx, wy + 1).foreground)) {
                    EmitTopQuad(mesh.translucent_vertices,
                                x0,
                                x1,
                                y1,
                                -1.0F,
                                -0.02F,
                                1.0F,
                                0.80F,
                                1.0F,
                                glass_uv,
                                self_light);
                }
                if (tile.backwall != BlockType::kAir) {
                    EmitFrontQuad(mesh.opaque_vertices,
                                  x0,
                                  y0,
                                  x1,
                                  y1,
                                  -1.0F,
                                  {{0.58F, 0.58F, 0.58F, 0.58F}},
                                  1.0F,
                                  GetAtlasUv(AtlasTileForBackwall(tile.backwall)),
                                  self_light);
                }
                continue;
            }

            if (IsSolidOpaque(tile.foreground)) {
                constexpr float kFrontZ = 0.0F;
                constexpr float kBackZ = -1.0F;

                const AtlasTile front_tile =
                    AtlasTileForSolidBlock(tile.foreground);
                const AtlasTile top_tile =
                    (tile.foreground == BlockType::kGrass)
                        ? AtlasTile::kGrassTop
                        : front_tile;
                const AtlasTile bottom_tile =
                    (tile.foreground == BlockType::kGrass)
                        ? AtlasTile::kDirt
                        : front_tile;

                const UvRect front_uv = GetAtlasUv(front_tile);
                const UvRect top_uv = GetAtlasUv(top_tile);
                const UvRect bottom_uv = GetAtlasUv(bottom_tile);

                const float front_shade =
                    (tile.foreground == BlockType::kMagma) ? 1.00F : 0.95F;
                EmitFrontQuad(
                    mesh.opaque_vertices,
                    x0,
                    y0,
                    x1,
                    y1,
                    kFrontZ,
                    {{front_shade, front_shade, front_shade, front_shade}},
                    1.0F,
                    front_uv,
                    self_light);

                if (!IsSolidOpaque(world.GetTile(wx, wy + 1).foreground)) {
                    constexpr float kTopFront = 1.12F;
                    const LightPair top_light =
                        MaxLightPair(self_light, SampleTileLight(world, wx, wy + 1));
                    EmitTopQuad(mesh.opaque_vertices,
                                x0,
                                x1,
                                y1,
                                kBackZ,
                                kFrontZ,
                                std::min(1.0F, kTopFront),
                                kTopFront * kDepthBackShade,
                                1.0F,
                                top_uv,
                                top_light);
                }
                if (!IsSolidOpaque(world.GetTile(wx, wy - 1).foreground)) {
                    constexpr float kBottomFront = 0.48F;
                    const LightPair bot_light =
                        MaxLightPair(self_light, SampleTileLight(world, wx, wy - 1));
                    EmitBottomQuad(mesh.opaque_vertices,
                                   x0,
                                   x1,
                                   y0,
                                   kBackZ,
                                   kFrontZ,
                                   kBottomFront,
                                   kBottomFront * kDepthBackShade,
                                   1.0F,
                                   bottom_uv,
                                   bot_light);
                }
                if (!IsSolidOpaque(world.GetTile(wx + 1, wy).foreground)) {
                    constexpr float kRightFront = 0.68F;
                    const LightPair right_light =
                        MaxLightPair(self_light, SampleTileLight(world, wx + 1, wy));
                    EmitRightQuad(mesh.opaque_vertices,
                                  x1,
                                  y0,
                                  y1,
                                  kBackZ,
                                  kFrontZ,
                                  kRightFront,
                                  kRightFront * kDepthBackShade,
                                  1.0F,
                                  front_uv,
                                  right_light);
                }
                if (!IsSolidOpaque(world.GetTile(wx - 1, wy).foreground)) {
                    constexpr float kLeftFront = 0.78F;
                    const LightPair left_light =
                        MaxLightPair(self_light, SampleTileLight(world, wx - 1, wy));
                    EmitLeftQuad(mesh.opaque_vertices,
                                 x0,
                                 y0,
                                 y1,
                                 kBackZ,
                                 kFrontZ,
                                 kLeftFront,
                                 kLeftFront * kDepthBackShade,
                                 1.0F,
                                 front_uv,
                                 left_light);
                }
            } else {
                if (tile.backwall != BlockType::kAir) {
                    const float base_shade =
                        (tile.backwall == BlockType::kMagma) ? 0.92F : 0.58F;
                    const std::array<float, 4> ao_shades = {{
                        base_shade * ComputeCornerAo(world, wx, wy, -1, -1),
                        base_shade * ComputeCornerAo(world, wx, wy, 1, -1),
                        base_shade * ComputeCornerAo(world, wx, wy, 1, 1),
                        base_shade * ComputeCornerAo(world, wx, wy, -1, 1),
                    }};
                    EmitFrontQuad(mesh.opaque_vertices,
                                  x0,
                                  y0,
                                  x1,
                                  y1,
                                  -1.0F,
                                  ao_shades,
                                  1.0F,
                                  GetAtlasUv(AtlasTileForBackwall(tile.backwall)),
                                  self_light);
                }
                if (tile.midground != MidgroundType::kNone) {
                    EmitMidgroundLightFixture(
                        mesh.opaque_vertices, x0, y0, tile.midground, self_light);
                }
                if (IsFluid(tile.foreground)) {
                    const UvRect water_uv = GetAtlasUv(AtlasTile::kWater);
                    EmitFrontQuad(mesh.translucent_vertices,
                                  x0,
                                  y0,
                                  x1,
                                  y1,
                                  -0.06F,
                                  {{0.95F, 0.95F, 0.95F, 0.95F}},
                                  0.46F,
                                  water_uv,
                                  self_light);
                    const Tile above = world.GetTile(wx, wy + 1);
                    if (above.foreground == BlockType::kAir) {
                        EmitTopQuad(mesh.translucent_vertices,
                                    x0,
                                    x1,
                                    y1,
                                    -1.0F,
                                    -0.06F,
                                    1.0F,
                                    0.78F,
                                    0.68F,
                                    water_uv,
                                    self_light);
                    }
                }
            }
        }
    }

    return mesh;
}

}  // namespace blockheads

#include "chunk_mesh.hpp"

#include "lighting.hpp"
#include "paint.hpp"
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
        case BlockType::kSandstone:
            return AtlasTile::kSandstone;
        case BlockType::kRedMarble:
            return AtlasTile::kRedMarble;
        case BlockType::kGranite:
            return AtlasTile::kGranite;
        case BlockType::kBlackSand:
            return AtlasTile::kBlackSand;
        case BlockType::kLapisLazuli:
            return AtlasTile::kLapisLazuli;
        case BlockType::kCoalOre:
            return AtlasTile::kCoalOre;
        case BlockType::kCopperOre:
            return AtlasTile::kCopperOre;
        case BlockType::kTinOre:
            return AtlasTile::kTinOre;
        case BlockType::kIronOre:
            return AtlasTile::kIronOre;
        case BlockType::kGoldOre:
            return AtlasTile::kGoldOre;
        case BlockType::kPlatinumOre:
            return AtlasTile::kPlatinumOre;
        case BlockType::kTitaniumOre:
            return AtlasTile::kTitaniumOre;
        case BlockType::kAmethystBlock:
        case BlockType::kSapphireBlock:
        case BlockType::kEmeraldBlock:
        case BlockType::kRubyBlock:
        case BlockType::kDiamondBlock:
            return AtlasTile::kGemBlock;
        case BlockType::kTimeCrystalBlock:
            return AtlasTile::kTimeCrystalBlock;
        case BlockType::kCompost:
            return AtlasTile::kDirt;
    }
    return AtlasTile::kWhite;
}

ColorRgb SolidBlockTint(BlockType type) noexcept {
    switch (type) {
        case BlockType::kAmethystBlock:
            return ColorRgb{0.78F, 0.36F, 0.96F};
        case BlockType::kSapphireBlock:
            return ColorRgb{0.22F, 0.50F, 0.98F};
        case BlockType::kEmeraldBlock:
            return ColorRgb{0.20F, 0.88F, 0.44F};
        case BlockType::kRubyBlock:
            return ColorRgb{0.96F, 0.20F, 0.28F};
        case BlockType::kDiamondBlock:
            return ColorRgb{0.80F, 0.98F, 1.00F};
        case BlockType::kCompost:
            return ColorRgb{0.46F, 0.34F, 0.22F};
        default:
            return ColorRgb{1.0F, 1.0F, 1.0F};
    }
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
    const BlockType fg = world.GetTile(wx, wy).foreground;
    if (fg == BlockType::kMagma || fg == BlockType::kTimeCrystalBlock) {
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

    if (type == MidgroundType::kGoldenChest) {
        EmitColoredQuad(out, wx + 0.12F, wy, wx + 0.88F, wy + 0.64F,
                        -0.76F, 0.98F, 0.80F, 0.18F, tile_light.sky, tile_light.block, white_uv);
        EmitColoredQuad(out, wx + 0.42F, wy + 0.30F, wx + 0.58F, wy + 0.46F,
                        -0.73F, 0.36F, 0.86F, 1.00F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kKiln || type == MidgroundType::kFurnace ||
        type == MidgroundType::kRefinery) {
        const bool is_furnace = (type == MidgroundType::kFurnace ||
                                 type == MidgroundType::kRefinery);
        EmitFrontQuad(out, wx + 0.10F, wy, wx + 0.90F, wy + 0.88F, -0.76F,
                      {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F,
                      is_furnace ? metal_uv : stone_uv, tile_light);
        EmitColoredQuad(out, wx + 0.30F, wy + 0.10F, wx + 0.70F, wy + 0.46F,
                        -0.73F, 1.00F, 0.48F, 0.14F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kLadder) {
        EmitFrontQuad(out, wx + 0.20F, wy, wx + 0.30F, wy + 1.00F, -0.78F,
                      {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, wood_uv, tile_light);
        EmitFrontQuad(out, wx + 0.70F, wy, wx + 0.80F, wy + 1.00F, -0.78F,
                      {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, wood_uv, tile_light);
        for (int r = 0; r < 4; ++r) {
            const float ry = wy + 0.12F + static_cast<float>(r) * 0.24F;
            EmitFrontQuad(out, wx + 0.30F, ry, wx + 0.70F, ry + 0.08F, -0.77F,
                          {{0.90F, 0.90F, 0.90F, 0.90F}}, 1.0F, wood_uv, tile_light);
        }
        return;
    }

    if (type == MidgroundType::kStairs) {
        for (int s = 0; s < 4; ++s) {
            const float sx = wx + static_cast<float>(s) * 0.25F;
            const float sy = wy + static_cast<float>(s) * 0.25F;
            EmitFrontQuad(out, sx, wy, sx + 0.25F, sy + 0.25F, -0.76F,
                          {{0.92F, 0.92F, 0.92F, 0.92F}}, 1.0F, wood_uv, tile_light);
        }
        return;
    }

    if (type == MidgroundType::kWoodenDoor || type == MidgroundType::kIronDoor ||
        type == MidgroundType::kTrapdoor) {
        const UvRect& uv = (type == MidgroundType::kIronDoor) ? metal_uv : wood_uv;
        if (type == MidgroundType::kTrapdoor) {
            EmitFrontQuad(out, wx + 0.04F, wy + 0.78F, wx + 0.96F, wy + 0.96F, -0.72F,
                          {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, uv, tile_light);
        } else {
            EmitFrontQuad(out, wx + 0.36F, wy, wx + 0.64F, wy + 1.00F, -0.68F,
                          {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, uv, tile_light);
        }
        return;
    }

    if (type == MidgroundType::kElevatorShaft || type == MidgroundType::kElevatorMotor) {
        EmitFrontQuad(out, wx + 0.14F, wy, wx + 0.24F, wy + 1.00F, -0.82F,
                      {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F, metal_uv, tile_light);
        EmitFrontQuad(out, wx + 0.76F, wy, wx + 0.86F, wy + 1.00F, -0.82F,
                      {{0.85F, 0.85F, 0.85F, 0.85F}}, 1.0F, metal_uv, tile_light);
        EmitFrontQuad(out, wx + 0.24F, wy, wx + 0.76F, wy + 0.14F, -0.74F,
                      {{0.95F, 0.95F, 0.95F, 0.95F}}, 1.0F, metal_uv, tile_light);
        if (type == MidgroundType::kElevatorMotor) {
            EmitColoredQuad(out, wx + 0.24F, wy + 0.45F, wx + 0.76F, wy + 0.92F,
                            -0.72F, 0.88F, 0.56F, 0.20F, tile_light.sky, tile_light.block, white_uv);
        }
        return;
    }

    if (type == MidgroundType::kRail || type == MidgroundType::kTrainStation) {
        EmitFrontQuad(out, wx, wy, wx + 1.00F, wy + 0.12F, -0.72F,
                      {{0.92F, 0.92F, 0.92F, 0.92F}}, 1.0F, metal_uv, tile_light);
        if (type == MidgroundType::kTrainStation) {
            EmitFrontQuad(out, wx + 0.08F, wy + 0.12F, wx + 0.92F, wy + 0.96F, -0.78F,
                          {{0.92F, 0.92F, 0.92F, 0.92F}}, 1.0F, wood_uv, tile_light);
            EmitColoredQuad(out, wx + 0.20F, wy + 0.70F, wx + 0.80F, wy + 0.92F,
                            -0.74F, 0.86F, 0.26F, 0.20F, tile_light.sky, tile_light.block, white_uv);
        }
        return;
    }

    if (type == MidgroundType::kCopperWire) {
        EmitColoredQuad(out, wx + 0.40F, wy, wx + 0.60F, wy + 1.00F,
                        -0.84F, 0.88F, 0.48F, 0.20F, tile_light.sky, tile_light.block, white_uv);
        EmitColoredQuad(out, wx, wy + 0.40F, wx + 1.00F, wy + 0.60F,
                        -0.84F, 0.88F, 0.48F, 0.20F, tile_light.sky, tile_light.block, white_uv);
        return;
    }

    if (type == MidgroundType::kSteamGenerator || type == MidgroundType::kSolarPanel ||
        type == MidgroundType::kFlywheel) {
        EmitFrontQuad(out, wx + 0.10F, wy, wx + 0.90F, wy + 0.78F, -0.74F,
                      {{0.88F, 0.88F, 0.88F, 0.88F}}, 1.0F, metal_uv, tile_light);
        if (type == MidgroundType::kSteamGenerator) {
            EmitColoredQuad(out, wx + 0.24F, wy + 0.14F, wx + 0.76F, wy + 0.46F,
                            -0.70F, 0.96F, 0.46F, 0.16F, -1.0F, 1.0F, white_uv);
        } else if (type == MidgroundType::kSolarPanel) {
            EmitColoredQuad(out, wx + 0.08F, wy + 0.60F, wx + 0.92F, wy + 0.90F,
                            -0.70F, 0.16F, 0.44F, 0.90F, tile_light.sky, tile_light.block, white_uv);
        } else {
            EmitColoredQuad(out, wx + 0.22F, wy + 0.18F, wx + 0.78F, wy + 0.74F,
                            -0.70F, 0.92F, 0.74F, 0.24F, tile_light.sky, tile_light.block, white_uv);
        }
        return;
    }

    if (type == MidgroundType::kSafe || type == MidgroundType::kDisplayCabinet ||
        type == MidgroundType::kFeederChest || type == MidgroundType::kPortalChest ||
        type == MidgroundType::kOwnershipSign) {
        if (type == MidgroundType::kOwnershipSign) {
            EmitFrontQuad(out, wx + 0.44F, wy, wx + 0.56F, wy + 0.48F, -0.78F,
                          {{0.90F, 0.90F, 0.90F, 0.90F}}, 1.0F, wood_uv, tile_light);
            EmitColoredQuad(out, wx + 0.18F, wy + 0.46F, wx + 0.82F, wy + 0.86F,
                            -0.74F, 0.86F, 0.68F, 0.36F, tile_light.sky, tile_light.block, white_uv);
        } else if (type == MidgroundType::kPortalChest) {
            EmitColoredQuad(out, wx + 0.12F, wy, wx + 0.88F, wy + 0.64F,
                            -0.76F, 0.24F, 0.58F, 0.94F, tile_light.sky, tile_light.block, white_uv);
            EmitColoredQuad(out, wx + 0.40F, wy + 0.30F, wx + 0.60F, wy + 0.48F,
                            -0.72F, 0.76F, 0.96F, 1.00F, -1.0F, 1.0F, white_uv);
        } else {
            EmitFrontQuad(out, wx + 0.14F, wy, wx + 0.86F, wy + 0.66F, -0.76F,
                          {{0.88F, 0.88F, 0.88F, 0.88F}}, 1.0F,
                          (type == MidgroundType::kSafe) ? metal_uv : wood_uv, tile_light);
        }
        return;
    }

    if (type == MidgroundType::kGoldenBed) {
        EmitColoredQuad(out, wx + 0.06F, wy, wx + 0.94F, wy + 0.28F,
                        -0.76F, 0.98F, 0.82F, 0.22F, tile_light.sky, tile_light.block, white_uv);
        EmitColoredQuad(out, wx + 0.08F, wy + 0.28F, wx + 0.92F, wy + 0.46F,
                        -0.74F, 0.88F, 0.22F, 0.26F, tile_light.sky, tile_light.block, white_uv);
        return;
    }

    if (type == MidgroundType::kTradePortal) {
        EmitFrontQuad(out, wx + 0.08F, wy, wx + 0.92F, wy + 0.18F, -0.78F,
                      {{0.95F, 0.82F, 0.28F, 1.0F}}, 1.0F, white_uv, tile_light);
        EmitFrontQuad(out, wx + 0.12F, wy + 0.18F, wx + 0.26F, wy + 1.45F, -0.78F,
                      {{0.95F, 0.82F, 0.28F, 1.0F}}, 1.0F, white_uv, tile_light);
        EmitFrontQuad(out, wx + 0.74F, wy + 0.18F, wx + 0.88F, wy + 1.45F, -0.78F,
                      {{0.95F, 0.82F, 0.28F, 1.0F}}, 1.0F, white_uv, tile_light);
        EmitFrontQuad(out, wx + 0.12F, wy + 1.45F, wx + 0.88F, wy + 1.68F, -0.78F,
                      {{0.98F, 0.88F, 0.36F, 1.0F}}, 1.0F, white_uv, tile_light);
        EmitColoredQuad(out, wx + 0.26F, wy + 0.18F, wx + 0.74F, wy + 1.45F,
                        -0.82F, 0.22F, 0.92F, 0.82F, -1.0F, 1.0F, white_uv);
        return;
    }

    if (type == MidgroundType::kCompostBin) {
        EmitFrontQuad(out, wx + 0.10F, wy, wx + 0.90F, wy + 0.68F, -0.76F,
                      {{0.78F, 0.78F, 0.78F, 1.0F}}, 1.0F, wood_uv, tile_light);
        EmitColoredQuad(out, wx + 0.16F, wy + 0.56F, wx + 0.84F, wy + 0.74F,
                        -0.72F, 0.34F, 0.24F, 0.14F, tile_light.sky,
                        tile_light.block, white_uv);
        return;
    }

    if (type == MidgroundType::kShop) {
        EmitFrontQuad(out, wx + 0.08F, wy, wx + 0.92F, wy + 0.54F, -0.76F,
                      {{0.90F, 0.90F, 0.90F, 1.0F}}, 1.0F, wood_uv, tile_light);
        EmitColoredQuad(out, wx + 0.06F, wy + 0.84F, wx + 0.94F, wy + 1.08F,
                        -0.72F, 0.92F, 0.26F, 0.26F, tile_light.sky,
                        tile_light.block, white_uv);
        EmitColoredQuad(out, wx + 0.26F, wy + 0.84F, wx + 0.50F, wy + 1.08F,
                        -0.70F, 0.98F, 0.96F, 0.88F, tile_light.sky,
                        tile_light.block, white_uv);
        EmitColoredQuad(out, wx + 0.70F, wy + 0.84F, wx + 0.90F, wy + 1.08F,
                        -0.70F, 0.98F, 0.96F, 0.88F, tile_light.sky,
                        tile_light.block, white_uv);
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
        case BlockType::kSandstone:
            return ColorRgb{0.79F, 0.64F, 0.42F};
        case BlockType::kRedMarble:
            return ColorRgb{0.68F, 0.30F, 0.28F};
        case BlockType::kGranite:
            return ColorRgb{0.42F, 0.43F, 0.47F};
        case BlockType::kBlackSand:
            return ColorRgb{0.18F, 0.19F, 0.22F};
        case BlockType::kLapisLazuli:
            return ColorRgb{0.15F, 0.32F, 0.76F};
        case BlockType::kCoalOre:
            return ColorRgb{0.26F, 0.27F, 0.30F};
        case BlockType::kCopperOre:
            return ColorRgb{0.78F, 0.46F, 0.24F};
        case BlockType::kTinOre:
            return ColorRgb{0.66F, 0.72F, 0.76F};
        case BlockType::kIronOre:
            return ColorRgb{0.62F, 0.45F, 0.36F};
        case BlockType::kGoldOre:
            return ColorRgb{0.94F, 0.78F, 0.20F};
        case BlockType::kPlatinumOre:
            return ColorRgb{0.78F, 0.86F, 0.94F};
        case BlockType::kTitaniumOre:
            return ColorRgb{0.58F, 0.66F, 0.78F};
        case BlockType::kAmethystBlock:
            return ColorRgb{0.74F, 0.36F, 0.92F};
        case BlockType::kSapphireBlock:
            return ColorRgb{0.22F, 0.48F, 0.96F};
        case BlockType::kEmeraldBlock:
            return ColorRgb{0.20F, 0.86F, 0.44F};
        case BlockType::kRubyBlock:
            return ColorRgb{0.94F, 0.18F, 0.26F};
        case BlockType::kDiamondBlock:
            return ColorRgb{0.78F, 0.96F, 1.00F};
        case BlockType::kTimeCrystalBlock:
            return ColorRgb{0.64F, 0.44F, 0.98F};
        case BlockType::kCompost:
            return ColorRgb{0.34F, 0.24F, 0.14F};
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
                const PaintRgb gp = PaintColorRgb(world.GetForegroundPaint(wx, wy));
                const std::size_t g_start = mesh.translucent_vertices.size();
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
                if (gp.r != 1.0F || gp.g != 1.0F || gp.b != 1.0F) {
                    for (std::size_t i = g_start; i < mesh.translucent_vertices.size(); ++i) {
                        mesh.translucent_vertices[i].r *= gp.r;
                        mesh.translucent_vertices[i].g *= gp.g;
                        mesh.translucent_vertices[i].b *= gp.b;
                    }
                }
                if (tile.backwall != BlockType::kAir) {
                    const std::size_t gb_start = mesh.opaque_vertices.size();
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
                    const PaintRgb bp = PaintColorRgb(world.GetBackwallPaint(wx, wy));
                    if (bp.r != 1.0F || bp.g != 1.0F || bp.b != 1.0F) {
                        for (std::size_t i = gb_start; i < mesh.opaque_vertices.size(); ++i) {
                            mesh.opaque_vertices[i].r *= bp.r;
                            mesh.opaque_vertices[i].g *= bp.g;
                            mesh.opaque_vertices[i].b *= bp.b;
                        }
                    }
                }
                continue;
            }

            if (IsSolidOpaque(tile.foreground)) {
                constexpr float kFrontZ = 0.0F;
                constexpr float kBackZ = -1.0F;
                const std::size_t vert_start = mesh.opaque_vertices.size();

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

                const ColorRgb tint = SolidBlockTint(tile.foreground);
                const PaintRgb paint = PaintColorRgb(world.GetForegroundPaint(wx, wy));
                const float mul_r = tint.r * paint.r;
                const float mul_g = tint.g * paint.g;
                const float mul_b = tint.b * paint.b;
                if (mul_r != 1.0F || mul_g != 1.0F || mul_b != 1.0F) {
                    for (std::size_t i = vert_start; i < mesh.opaque_vertices.size(); ++i) {
                        mesh.opaque_vertices[i].r *= mul_r;
                        mesh.opaque_vertices[i].g *= mul_g;
                        mesh.opaque_vertices[i].b *= mul_b;
                    }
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
                    const std::size_t bw_start = mesh.opaque_vertices.size();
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
                    const PaintRgb b_paint = PaintColorRgb(world.GetBackwallPaint(wx, wy));
                    if (b_paint.r != 1.0F || b_paint.g != 1.0F || b_paint.b != 1.0F) {
                        for (std::size_t i = bw_start; i < mesh.opaque_vertices.size(); ++i) {
                            mesh.opaque_vertices[i].r *= b_paint.r;
                            mesh.opaque_vertices[i].g *= b_paint.g;
                            mesh.opaque_vertices[i].b *= b_paint.b;
                        }
                    }
                }
                if (tile.midground != MidgroundType::kNone) {
                    EmitMidgroundLightFixture(
                        mesh.opaque_vertices, x0, y0, tile.midground, self_light);
                }
                if (IsFluid(tile.foreground)) {
                    const UvRect water_uv = GetAtlasUv(AtlasTile::kWater);
                    const UvRect white_uv = GetAtlasUv(AtlasTile::kWhite);

                    auto tile_water_frac = [&](int tx, int ty) noexcept -> float {
                        if (world.GetTile(tx, ty + 1).foreground == BlockType::kWater) {
                            return 1.0F;
                        }
                        return static_cast<float>(std::max<std::uint8_t>(
                                   1U, world.GetWaterLevel(tx, ty))) /
                               8.0F;
                    };

                    auto corner_height = [&](int dx) noexcept -> float {
                        const bool self_above =
                            world.GetTile(wx, wy + 1).foreground == BlockType::kWater;
                        const Tile nb = world.GetTile(wx + dx, wy);
                        if (nb.foreground == BlockType::kWater) {
                            const bool nb_above =
                                world.GetTile(wx + dx, wy + 1).foreground == BlockType::kWater;
                            if (self_above || nb_above) {
                                return 1.0F;
                            }
                            return 0.5F * (tile_water_frac(wx, wy) +
                                           tile_water_frac(wx + dx, wy));
                        }
                        if (self_above) {
                            return 1.0F;
                        }
                        const float self_h = tile_water_frac(wx, wy);
                        if (IsSolidOpaque(nb.foreground)) {
                            return self_h;
                        }
                        // Open air neighbor: waterfall drop or tapered beach wedge.
                        const BlockType nb_below = world.GetTile(wx + dx, wy - 1).foreground;
                        if (nb_below == BlockType::kAir || nb_below == BlockType::kWater) {
                            return (self_h >= 0.99F) ? 0.14F : 0.02F;
                        }
                        return std::max(0.0F, self_h * 0.45F - 0.12F);
                    };

                    const float h_left = corner_height(-1);
                    const float h_right = corner_height(1);
                    const float top_l = y0 + h_left;
                    const float top_r = y0 + h_right;

                    int water_depth = 0;
                    while (water_depth < 6 &&
                           world.GetTile(wx, wy + 1 + water_depth).foreground ==
                               BlockType::kWater) {
                        ++water_depth;
                    }
                    const float depth_tint = 1.0F - static_cast<float>(water_depth) * 0.032F;
                    const float front_shade = 0.95F * depth_tint;

                    const float v_top_l =
                        water_uv.v0 + (water_uv.v1 - water_uv.v0) * h_left;
                    const float v_top_r =
                        water_uv.v0 + (water_uv.v1 - water_uv.v0) * h_right;
                    constexpr float kWaterFrontZ = -0.02F;
                    constexpr float kWaterBackZ = -1.0F;

                    AppendQuad(
                        mesh.translucent_vertices,
                        BlockVertex{x0, y0, kWaterFrontZ, front_shade, front_shade,
                                    front_shade, 0.50F, water_uv.u0, water_uv.v0,
                                    self_light.sky, self_light.block},
                        BlockVertex{x1, y0, kWaterFrontZ, front_shade, front_shade,
                                    front_shade, 0.50F, water_uv.u1, water_uv.v0,
                                    self_light.sky, self_light.block},
                        BlockVertex{x1, top_r, kWaterFrontZ, front_shade, front_shade,
                                    front_shade, 0.50F, water_uv.u1, v_top_r,
                                    self_light.sky, self_light.block},
                        BlockVertex{x0, top_l, kWaterFrontZ, front_shade, front_shade,
                                    front_shade, 0.50F, water_uv.u0, v_top_l,
                                    self_light.sky, self_light.block});

                    const Tile above = world.GetTile(wx, wy + 1);
                    if (above.foreground != BlockType::kWater &&
                        !IsSolidOpaque(above.foreground)) {
                        const LightPair surf_light =
                            MaxLightPair(self_light, SampleTileLight(world, wx, wy + 1));
                        AppendQuad(
                            mesh.translucent_vertices,
                            BlockVertex{x0, top_l, kWaterFrontZ, 1.0F, 1.0F, 1.0F,
                                        0.62F, water_uv.u0, water_uv.v0,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x1, top_r, kWaterFrontZ, 1.0F, 1.0F, 1.0F,
                                        0.62F, water_uv.u1, water_uv.v0,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x1, top_r, kWaterBackZ, 0.80F, 0.80F, 0.80F,
                                        0.62F, water_uv.u1, water_uv.v1,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x0, top_l, kWaterBackZ, 0.80F, 0.80F, 0.80F,
                                        0.62F, water_uv.u0, water_uv.v1,
                                        surf_light.sky, surf_light.block});

                        // Crisp waterline highlight crest matching the 2.5D surface edge.
                        const float crest_bot_l = std::max(y0, top_l - 0.055F);
                        const float crest_bot_r = std::max(y0, top_r - 0.055F);
                        AppendQuad(
                            mesh.translucent_vertices,
                            BlockVertex{x0, crest_bot_l, -0.015F, 0.74F, 0.90F,
                                        1.00F, 0.72F, white_uv.u0, white_uv.v0,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x1, crest_bot_r, -0.015F, 0.74F, 0.90F,
                                        1.00F, 0.72F, white_uv.u1, white_uv.v0,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x1, top_r, -0.015F, 0.74F, 0.90F,
                                        1.00F, 0.72F, white_uv.u1, white_uv.v1,
                                        surf_light.sky, surf_light.block},
                            BlockVertex{x0, top_l, -0.015F, 0.74F, 0.90F,
                                        1.00F, 0.72F, white_uv.u0, white_uv.v1,
                                        surf_light.sky, surf_light.block});
                    }

                    if (world.GetTile(wx - 1, wy).foreground == BlockType::kAir &&
                        h_left > 0.01F) {
                        const float side_s = 0.76F * depth_tint;
                        EmitLeftQuad(mesh.translucent_vertices, x0, y0, top_l,
                                     kWaterBackZ, kWaterFrontZ, side_s,
                                     side_s * kDepthBackShade, 0.48F, water_uv,
                                     self_light);
                    }
                    if (world.GetTile(wx + 1, wy).foreground == BlockType::kAir &&
                        h_right > 0.01F) {
                        const float side_s = 0.68F * depth_tint;
                        EmitRightQuad(mesh.translucent_vertices, x1, y0, top_r,
                                      kWaterBackZ, kWaterFrontZ, side_s,
                                      side_s * kDepthBackShade, 0.48F, water_uv,
                                      self_light);
                    }
                    if (world.GetTile(wx, wy - 1).foreground == BlockType::kAir) {
                        const float bot_s = 0.56F * depth_tint;
                        EmitBottomQuad(mesh.translucent_vertices, x0, x1, y0,
                                       kWaterBackZ, kWaterFrontZ, bot_s,
                                       bot_s * kDepthBackShade, 0.48F, water_uv,
                                       self_light);
                    }
                }
            }
        }
    }

    return mesh;
}

}  // namespace blockheads

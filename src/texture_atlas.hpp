#ifndef BLOCKHEADS_SRC_TEXTURE_ATLAS_HPP_
#define BLOCKHEADS_SRC_TEXTURE_ATLAS_HPP_

#include <cstdint>
#include <vector>

namespace blockheads {

inline constexpr int kAtlasTileSize = 16;
inline constexpr int kAtlasGridCols = 8;
inline constexpr int kAtlasGridRows = 4;

enum class AtlasTile : std::uint8_t {
    kWhite = 0,
    kGrassTop,
    kGrassSide,
    kDirt,
    kStone,
    kLimestone,
    kMarble,
    kSand,
    kSnow,
    kIce,
    kWater,
    kBasalt,
    kMagma,
    kGlass,
    kReinforcedPlatform,
    kTorchWood,
    kSandstone,
    kRedMarble,
    kGranite,
    kBlackSand,
    kLapisLazuli,
    kCoalOre,
    kCopperOre,
    kTinOre,
    kIronOre,
    kGoldOre,
    kPlatinumOre,
    kTitaniumOre,
    kGemBlock,
    kTimeCrystalBlock,
};

struct UvRect {
    float u0 = 0.0F;
    float v0 = 0.0F;
    float u1 = 1.0F;
    float v1 = 1.0F;
};

struct TextureAtlasData {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
};

UvRect GetAtlasUv(AtlasTile tile) noexcept;
TextureAtlasData BuildProceduralTextureAtlas();

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_TEXTURE_ATLAS_HPP_

#include "texture_atlas.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

struct PixelRgba {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;
};

std::uint32_t HashPixel(int x, int y, std::uint32_t salt) noexcept {
    std::uint32_t h = static_cast<std::uint32_t>(x * 374761393 + y * 668265263) ^
                      (salt * 0x9E3779B9U);
    h ^= h >> 13;
    h *= 0x85EBCA6BU;
    h ^= h >> 16;
    return h;
}

std::uint8_t ClampByte(int value) noexcept {
    return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
}

PixelRgba Vary(PixelRgba base, int delta) noexcept {
    return PixelRgba{ClampByte(static_cast<int>(base.r) + delta),
                     ClampByte(static_cast<int>(base.g) + delta),
                     ClampByte(static_cast<int>(base.b) + delta),
                     base.a};
}

void WriteTilePixel(TextureAtlasData& atlas,
                    AtlasTile tile,
                    int px,
                    int py,
                    PixelRgba color) noexcept {
    const int index = static_cast<int>(tile);
    const int tile_x = (index % kAtlasGridCols) * kAtlasTileSize + px;
    const int tile_y = (index / kAtlasGridCols) * kAtlasTileSize + py;
    const std::size_t offset =
        (static_cast<std::size_t>(tile_y) * static_cast<std::size_t>(atlas.width) +
         static_cast<std::size_t>(tile_x)) *
        4U;
    atlas.rgba[offset + 0U] = color.r;
    atlas.rgba[offset + 1U] = color.g;
    atlas.rgba[offset + 2U] = color.b;
    atlas.rgba[offset + 3U] = color.a;
}

PixelRgba PaintDirtPixel(int px, int py, std::uint32_t salt) noexcept {
    const std::uint32_t h = HashPixel(px, py, salt);
    const int noise = static_cast<int>(h % 25U) - 12;
    PixelRgba base{142, 92, 54, 255};
    if ((h % 19U) == 0U) {
        base = PixelRgba{108, 69, 41, 255};
    } else if ((h % 29U) == 0U) {
        base = PixelRgba{168, 118, 76, 255};
    }
    const int edge_shade =
        (px == 0 || px == 15 || py == 0 || py == 15) ? -8 : 0;
    return Vary(base, noise + edge_shade);
}

PixelRgba PaintGrassTopPixel(int px, int py) noexcept {
    const std::uint32_t h = HashPixel(px, py, 11U);
    const int noise = static_cast<int>(h % 29U) - 14;
    PixelRgba base{72, 168, 52, 255};
    if ((h % 11U) == 0U) {
        base = PixelRgba{96, 194, 68, 255};
    } else if ((h % 17U) == 0U) {
        base = PixelRgba{48, 128, 36, 255};
    }
    return Vary(base, noise);
}

PixelRgba PaintTilePixel(AtlasTile tile, int px, int py) noexcept {
    switch (tile) {
        case AtlasTile::kWhite:
            return PixelRgba{255, 255, 255, 255};

        case AtlasTile::kGrassTop:
            return PaintGrassTopPixel(px, py);

        case AtlasTile::kGrassSide: {
            constexpr std::array<int, 16> kOverhang = {
                3, 4, 2, 3, 5, 3, 2, 4, 3, 2, 4, 5, 3, 2, 3, 4};
            const int grass_bottom_row = 16 - kOverhang[static_cast<std::size_t>(px)];
            if (py >= grass_bottom_row) {
                return PaintGrassTopPixel(px, py);
            }
            if (py == grass_bottom_row - 1) {
                return Vary(PaintDirtPixel(px, py, 23U), -26);
            }
            return PaintDirtPixel(px, py, 23U);
        }

        case AtlasTile::kDirt:
            return PaintDirtPixel(px, py, 37U);

        case AtlasTile::kStone: {
            const std::uint32_t h = HashPixel(px, py, 53U);
            const int noise = static_cast<int>(h % 21U) - 10;
            const bool mortar_y = (py == 0 || py == 8);
            const int brick_offset = (py >= 8) ? 4 : 0;
            const bool mortar_x = (((px + brick_offset) % 8) == 0);
            int shade = (mortar_y || mortar_x) ? -22 : 0;
            if ((h % 17U) == 0U) {
                shade += 14;
            }
            return Vary(PixelRgba{126, 130, 138, 255}, noise + shade);
        }

        case AtlasTile::kLimestone: {
            const std::uint32_t h = HashPixel(px, py, 71U);
            const int band = ((py / 3) % 2 == 0) ? 7 : -7;
            const int noise = static_cast<int>(h % 17U) - 8;
            return Vary(PixelRgba{186, 179, 158, 255}, band + noise);
        }

        case AtlasTile::kMarble: {
            const std::uint32_t h = HashPixel(px, py, 89U);
            const int vein = (((px + py * 2) % 11) == 0) ? -26 : 0;
            const int noise = static_cast<int>(h % 11U) - 5;
            return Vary(PixelRgba{232, 232, 236, 255}, vein + noise);
        }

        case AtlasTile::kSand: {
            const std::uint32_t h = HashPixel(px, py, 103U);
            const int ripple = (((px + py) % 6) == 0) ? -10 : 0;
            const int noise = static_cast<int>(h % 19U) - 9;
            return Vary(PixelRgba{222, 198, 134, 255}, ripple + noise);
        }

        case AtlasTile::kSnow: {
            const std::uint32_t h = HashPixel(px, py, 127U);
            const int noise = static_cast<int>(h % 13U) - 6;
            const bool shadow_dot = ((h % 23U) == 0U);
            return shadow_dot ? PixelRgba{210, 224, 240, 255}
                              : Vary(PixelRgba{242, 247, 252, 255}, noise);
        }

        case AtlasTile::kIce: {
            const std::uint32_t h = HashPixel(px, py, 149U);
            const bool glint = ((px - py) == 3 || (px - py) == -6);
            if (glint) {
                return PixelRgba{225, 246, 255, 255};
            }
            const int noise = static_cast<int>(h % 15U) - 7;
            return Vary(PixelRgba{146, 212, 244, 255}, noise);
        }

        case AtlasTile::kWater: {
            const std::uint32_t h = HashPixel(px, py, 173U);
            const bool dash = ((px % 7) < 3);
            const bool wave = dash && (py == 4 || py == 11);
            const int noise = static_cast<int>(h % 9U) - 4;
            return wave ? PixelRgba{112, 174, 232, 255}
                        : Vary(PixelRgba{58, 128, 206, 255}, noise);
        }

        case AtlasTile::kBasalt: {
            const std::uint32_t h = HashPixel(px, py, 191U);
            const bool crack = ((px == 5 || px == 12) && ((py + px) % 4 != 0));
            const int noise = static_cast<int>(h % 17U) - 8;
            return Vary(PixelRgba{60, 62, 70, 255}, noise + (crack ? -16 : 0));
        }

        case AtlasTile::kMagma: {
            const std::uint32_t h = HashPixel(px, py, 211U);
            const bool bright_vein =
                ((px + py * 2) % 7 == 0) || ((h % 9U) == 0U);
            if (bright_vein) {
                return PixelRgba{255, 204, 56, 255};
            }
            const int noise = static_cast<int>(h % 21U) - 10;
            return Vary(PixelRgba{224, 72, 16, 255}, noise);
        }

        case AtlasTile::kGlass: {
            const bool border =
                (px == 0 || px == 15 || py == 0 || py == 15);
            const bool streak = ((px - py) == 2 || (px - py) == -5);
            if (border) {
                return PixelRgba{198, 232, 244, 230};
            }
            if (streak && px > 2 && px < 13) {
                return PixelRgba{236, 250, 255, 190};
            }
            return PixelRgba{176, 224, 242, 92};
        }

        case AtlasTile::kReinforcedPlatform: {
            const bool edge = (py <= 1 || py >= 14 || px == 0 || px == 15);
            const bool truss =
                ((px + py) % 6 == 0) || ((px - py + 16) % 6 == 0);
            const bool rivet = ((px == 3 || px == 12) && (py == 4 || py == 11));
            if (rivet) {
                return PixelRgba{196, 204, 214, 255};
            }
            if (edge || truss) {
                return PixelRgba{94, 102, 114, 255};
            }
            return PixelRgba{134, 142, 154, 255};
        }

        case AtlasTile::kTorchWood: {
            const int noise = static_cast<int>(HashPixel(px, py, 241U) % 15U) - 7;
            return Vary(PixelRgba{132, 86, 46, 255}, noise);
        }

        case AtlasTile::kSandstone: {
            const int layer = ((py / 4) % 2 == 0) ? 10 : -8;
            const int noise = static_cast<int>(HashPixel(px, py, 257U) % 15U) - 7;
            return Vary(PixelRgba{202, 162, 108, 255}, layer + noise);
        }

        case AtlasTile::kRedMarble: {
            const int vein = (((px * 2 + py) % 9) == 0) ? 32 : 0;
            const int noise = static_cast<int>(HashPixel(px, py, 271U) % 13U) - 6;
            return Vary(PixelRgba{168, 72, 68, 255}, vein + noise);
        }

        case AtlasTile::kGranite: {
            const std::uint32_t h = HashPixel(px, py, 283U);
            const int speckle = ((h % 7U) == 0U) ? 24 : (((h % 5U) == 0U) ? -22 : 0);
            const int noise = static_cast<int>(h % 13U) - 6;
            return Vary(PixelRgba{106, 108, 118, 255}, speckle + noise);
        }

        case AtlasTile::kBlackSand: {
            const int noise = static_cast<int>(HashPixel(px, py, 307U) % 17U) - 8;
            return Vary(PixelRgba{44, 45, 52, 255}, noise);
        }

        case AtlasTile::kLapisLazuli: {
            const std::uint32_t h = HashPixel(px, py, 313U);
            if ((h % 19U) == 0U) {
                return PixelRgba{224, 198, 92, 255};
            }
            const int noise = static_cast<int>(h % 19U) - 9;
            return Vary(PixelRgba{34, 74, 178, 255}, noise);
        }

        case AtlasTile::kCoalOre:
        case AtlasTile::kCopperOre:
        case AtlasTile::kTinOre:
        case AtlasTile::kIronOre:
        case AtlasTile::kGoldOre:
        case AtlasTile::kPlatinumOre:
        case AtlasTile::kTitaniumOre: {
            const std::uint32_t h = HashPixel(px, py, 331U);
            const bool vein = ((px + py * 3) % 7 == 0 && (h % 3U) != 0U) ||
                              ((h % 11U) == 0U && px > 1 && px < 14 && py > 1 && py < 14);
            if (vein) {
                switch (tile) {
                    case AtlasTile::kCoalOre:
                        return PixelRgba{28, 30, 34, 255};
                    case AtlasTile::kCopperOre:
                        return PixelRgba{216, 118, 54, 255};
                    case AtlasTile::kTinOre:
                        return PixelRgba{182, 198, 208, 255};
                    case AtlasTile::kIronOre:
                        return PixelRgba{174, 118, 92, 255};
                    case AtlasTile::kGoldOre:
                        return PixelRgba{248, 204, 48, 255};
                    case AtlasTile::kPlatinumOre:
                        return PixelRgba{212, 232, 248, 255};
                    case AtlasTile::kTitaniumOre:
                        return PixelRgba{156, 174, 204, 255};
                    default:
                        break;
                }
            }
            const int noise = static_cast<int>(h % 17U) - 8;
            return Vary(PixelRgba{120, 124, 132, 255}, noise);
        }

        case AtlasTile::kGemBlock: {
            const bool facet = (px == 3 || px == 12 || py == 3 || py == 12 ||
                                (px + py == 15 && px > 3 && px < 12));
            const int glint = ((px - py) == 0 && px > 4 && px < 11) ? 45 : 0;
            const int noise = static_cast<int>(HashPixel(px, py, 353U) % 13U) - 6;
            return Vary(PixelRgba{210, 210, 218, 255}, (facet ? -32 : 0) + glint + noise);
        }

        case AtlasTile::kTimeCrystalBlock: {
            const bool rim = (px <= 1 || px >= 14 || py <= 1 || py >= 14);
            const bool core = (px >= 5 && px <= 10 && py >= 4 && py <= 11);
            if (core && ((px + py) % 3 == 0)) {
                return PixelRgba{242, 218, 255, 255};
            }
            if (rim) {
                return PixelRgba{96, 62, 172, 255};
            }
            const int noise = static_cast<int>(HashPixel(px, py, 379U) % 17U) - 8;
            return Vary(PixelRgba{152, 108, 246, 255}, noise);
        }
    }
    return PixelRgba{255, 255, 255, 255};
}

}  // namespace

UvRect GetAtlasUv(AtlasTile tile) noexcept {
    const int index = static_cast<int>(tile);
    const int col = index % kAtlasGridCols;
    const int row = index / kAtlasGridCols;
    const float atlas_w = static_cast<float>(kAtlasGridCols * kAtlasTileSize);
    const float atlas_h = static_cast<float>(kAtlasGridRows * kAtlasTileSize);
    constexpr float kInsetPx = 0.08F;

    return UvRect{
        (static_cast<float>(col * kAtlasTileSize) + kInsetPx) / atlas_w,
        (static_cast<float>(row * kAtlasTileSize) + kInsetPx) / atlas_h,
        (static_cast<float>((col + 1) * kAtlasTileSize) - kInsetPx) / atlas_w,
        (static_cast<float>((row + 1) * kAtlasTileSize) - kInsetPx) / atlas_h,
    };
}

TextureAtlasData BuildProceduralTextureAtlas() {
    TextureAtlasData atlas;
    atlas.width = kAtlasGridCols * kAtlasTileSize;
    atlas.height = kAtlasGridRows * kAtlasTileSize;
    atlas.rgba.resize(
        static_cast<std::size_t>(atlas.width) *
            static_cast<std::size_t>(atlas.height) * 4U,
        255U);

    constexpr std::array<AtlasTile, 30> kTiles = {{
        AtlasTile::kWhite,
        AtlasTile::kGrassTop,
        AtlasTile::kGrassSide,
        AtlasTile::kDirt,
        AtlasTile::kStone,
        AtlasTile::kLimestone,
        AtlasTile::kMarble,
        AtlasTile::kSand,
        AtlasTile::kSnow,
        AtlasTile::kIce,
        AtlasTile::kWater,
        AtlasTile::kBasalt,
        AtlasTile::kMagma,
        AtlasTile::kGlass,
        AtlasTile::kReinforcedPlatform,
        AtlasTile::kTorchWood,
        AtlasTile::kSandstone,
        AtlasTile::kRedMarble,
        AtlasTile::kGranite,
        AtlasTile::kBlackSand,
        AtlasTile::kLapisLazuli,
        AtlasTile::kCoalOre,
        AtlasTile::kCopperOre,
        AtlasTile::kTinOre,
        AtlasTile::kIronOre,
        AtlasTile::kGoldOre,
        AtlasTile::kPlatinumOre,
        AtlasTile::kTitaniumOre,
        AtlasTile::kGemBlock,
        AtlasTile::kTimeCrystalBlock,
    }};

    for (const AtlasTile tile : kTiles) {
        for (int py = 0; py < kAtlasTileSize; ++py) {
            for (int px = 0; px < kAtlasTileSize; ++px) {
                WriteTilePixel(atlas, tile, px, py, PaintTilePixel(tile, px, py));
            }
        }
    }

    return atlas;
}

}  // namespace blockheads

#include "world_generator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace blockheads {

namespace {

constexpr double kTwoPi = 6.28318530717958647692;

std::uint32_t HashSeed(std::uint32_t seed, std::uint32_t salt) noexcept {
    std::uint32_t h = seed ^ (salt * 0x9E3779B9U);
    h ^= h >> 16;
    h *= 0x85EBCA6BU;
    h ^= h >> 13;
    h *= 0xC2B2AE35U;
    h ^= h >> 16;
    return h;
}

std::uint32_t HashTile(std::uint32_t seed, int x, int y, std::uint32_t salt) noexcept {
    std::uint32_t h = seed ^ (static_cast<std::uint32_t>(x) * 374761393U) ^
                      (static_cast<std::uint32_t>(y) * 668265263U) ^
                      (salt * 0x9E3779B9U);
    h ^= h >> 13;
    h *= 1274126177U;
    h ^= h >> 16;
    return h;
}

double HashUnit(std::uint32_t seed, int x, int y, std::uint32_t salt) noexcept {
    return static_cast<double>(HashTile(seed, x, y, salt) & 0xFFFFU) / 65535.0;
}

double SeedPhase(std::uint32_t seed, std::uint32_t salt) noexcept {
    return static_cast<double>(HashSeed(seed, salt) & 0xFFFFU) / 65536.0 * kTwoPi;
}

// Evaluates periodic 2D trigonometric noise mapped onto a circle of radius
// scaled by world circumference so x = 0 and x = width - 1 meet seamlessly.
double CircularWave(double angle,
                    double radius,
                    double y_coord,
                    std::uint32_t seed,
                    std::uint32_t salt) noexcept {
    const double cx = radius * std::cos(angle);
    const double cz = radius * std::sin(angle);
    const double p1 = SeedPhase(seed, salt);
    const double p2 = SeedPhase(seed, salt + 1U);
    const double p3 = SeedPhase(seed, salt + 2U);
    const double v1 = std::sin(cx * 0.9 + y_coord * 0.14 + p1) *
                      std::cos(cz * 0.9 - y_coord * 0.11 + p2);
    const double v2 = std::sin(cx * 2.1 - cz * 1.7 + y_coord * 0.27 + p3);
    return 0.65 * v1 + 0.35 * v2;
}

// Returns [0, 1] where 0 is at the poles (0 and width/2) and 1 at equators.
double ComputeEquatorWarmth(const WorldConfig& config, int wrapped_x) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    return 0.5 * (1.0 - std::cos(2.0 * angle));
}

int ComputeDirtDepth(const WorldConfig& config, int wrapped_x) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double p = SeedPhase(config.seed, 41U);
    const double n = 0.5 + 0.5 * std::sin(angle * 11.0 + p);
    return 4 + static_cast<int>(std::round(n * 4.0));
}

int ShortestCircularDist(int a, int b, int width) noexcept {
    const int wa = ((a % width) + width) % width;
    const int wb = ((b % width) + width) % width;
    const int diff = std::abs(wa - wb);
    return std::min(diff, width - diff);
}

int LandmarkColumnIndex(const WorldConfig& config, int wrapped_x) noexcept {
    for (int i = 0; i < 4; ++i) {
        const int lx = (config.width * i) / 4;
        if (ShortestCircularDist(wrapped_x, lx, config.width) <= 2) {
            return i;
        }
    }
    return -1;
}

bool IsCaveAir(const WorldConfig& config,
               int wrapped_x,
               int y,
               int magma_y,
               int surface_y) noexcept {
    if (y <= magma_y + 6 || y >= surface_y - 4 || config.cave_density <= 0.01F) {
        return false;
    }
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double radius = static_cast<double>(config.width) / kTwoPi / 22.0;
    const double primary = CircularWave(angle, radius, static_cast<double>(y) * 0.6,
                                        config.seed, 101U);
    const double secondary = CircularWave(angle, radius * 2.3,
                                          static_cast<double>(y) * 1.15,
                                          config.seed, 137U);
    const double ridge = std::abs(primary + 0.35 * secondary);
    const double depth_ratio =
        static_cast<double>(surface_y - y) /
        static_cast<double>(std::max(1, surface_y - magma_y));
    const double density = std::clamp(static_cast<double>(config.cave_density), 0.1, 2.5);
    const double threshold = (0.08 + 0.05 * depth_ratio) * density;
    return ridge < threshold;
}

bool IsLimestoneVein(const WorldConfig& config, int wrapped_x, int y) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double radius = static_cast<double>(config.width) / kTwoPi / 18.0;
    const double wave = CircularWave(angle, radius, static_cast<double>(y) * 0.8,
                                     config.seed, 211U);
    return std::abs(wave - 0.42) < 0.075;
}

bool IsMarblePocket(const WorldConfig& config, int wrapped_x, int y) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double radius = static_cast<double>(config.width) / kTwoPi / 14.0;
    const double wave = CircularWave(angle, radius, static_cast<double>(y) * 0.95,
                                     config.seed, 307U);
    return wave > 0.68;
}

BlockType SelectUndergroundBlock(const WorldConfig& config,
                                 int wx,
                                 int wy,
                                 int surface_y,
                                 int magma_y,
                                 bool is_desert,
                                 BlockType& out_backwall) noexcept {
    const int depth = surface_y - wy;
    const double total_depth = static_cast<double>(std::max(1, surface_y - magma_y));
    const double depth_frac = std::clamp(static_cast<double>(depth) / total_depth, 0.0, 1.0);
    const double ore_scale = std::clamp(static_cast<double>(config.ore_richness), 0.1, 3.0);

    // Base stratified rock by depth & noise.
    BlockType strata = BlockType::kStone;
    const double angle = kTwoPi * static_cast<double>(wx) /
                         static_cast<double>(config.width);
    const double strata_wave = CircularWave(
        angle, static_cast<double>(config.width) / kTwoPi / 20.0,
        static_cast<double>(wy) * 0.55, config.seed, 409U);

    if (depth_frac < 0.24) {
        if (is_desert && depth_frac < 0.16) {
            strata = BlockType::kSandstone;
        } else if (IsMarblePocket(config, wx, wy)) {
            strata = BlockType::kMarble;
        } else if (IsLimestoneVein(config, wx, wy)) {
            strata = BlockType::kLimestone;
        } else if (strata_wave > 0.52) {
            strata = BlockType::kSandstone;
        }
    } else if (depth_frac < 0.48) {
        if (IsMarblePocket(config, wx, wy)) {
            strata = BlockType::kMarble;
        } else if (IsLimestoneVein(config, wx, wy)) {
            strata = BlockType::kLimestone;
        } else if (strata_wave > 0.62) {
            strata = BlockType::kLapisLazuli;
        } else if (strata_wave < -0.58) {
            strata = BlockType::kGranite;
        }
    } else if (depth_frac < 0.74) {
        if (strata_wave > 0.48) {
            strata = BlockType::kRedMarble;
        } else if (strata_wave < -0.25) {
            strata = BlockType::kGranite;
        } else if (IsLimestoneVein(config, wx, wy)) {
            strata = BlockType::kMarble;
        }
    } else {
        if (strata_wave < -0.35) {
            strata = BlockType::kBasalt;
        } else if (strata_wave > 0.65) {
            strata = BlockType::kBlackSand;
        } else if (strata_wave > 0.25) {
            strata = BlockType::kRedMarble;
        } else {
            strata = BlockType::kGranite;
        }
    }

    out_backwall = strata;

    if (IsCaveAir(config, wx, wy, magma_y, surface_y)) {
        return BlockType::kAir;
    }

    // Deterministic clustered ores, gems, and Time Crystals.
    const double cluster = HashUnit(config.seed, wx / 2, wy / 2, 521U);
    const double fine = HashUnit(config.seed, wx, wy, 701U);

    if (config.spawn_time_crystals && depth_frac >= 0.42 &&
        cluster > 0.994 && fine < 0.45 * ore_scale) {
        return BlockType::kTimeCrystalBlock;
    }

    // Gems by depth tier.
    if (cluster > 0.968 && fine < 0.34 * ore_scale) {
        if (depth_frac >= 0.72) {
            return BlockType::kDiamondBlock;
        }
        if (depth_frac >= 0.54) {
            return BlockType::kRubyBlock;
        }
        if (depth_frac >= 0.36) {
            return BlockType::kEmeraldBlock;
        }
        if (depth_frac >= 0.20) {
            return BlockType::kSapphireBlock;
        }
        if (depth_frac >= 0.08) {
            return BlockType::kAmethystBlock;
        }
    }

    // Metals and coal by depth tier.
    if (fine < 0.036 * ore_scale) {
        const double ore_pick = HashUnit(config.seed, wx / 2, wy / 2, 883U);
        if (depth_frac >= 0.74 && ore_pick > 0.78) {
            return BlockType::kTitaniumOre;
        }
        if (depth_frac >= 0.58 && ore_pick > 0.62) {
            return BlockType::kPlatinumOre;
        }
        if (depth_frac >= 0.38 && ore_pick > 0.52) {
            return BlockType::kGoldOre;
        }
        if (depth_frac >= 0.18 && ore_pick > 0.38) {
            return BlockType::kIronOre;
        }
        if (ore_pick < 0.16) {
            return BlockType::kCoalOre;
        }
        if (ore_pick < 0.28) {
            return BlockType::kCopperOre;
        }
        return BlockType::kTinOre;
    }

    return strata;
}

// Sky Islands live high above the surface on deterministic sector spacing.
struct SkyIslandInfo {
    bool present = false;
    int center_y = 0;
    int half_width = 0;
    int core_depth = 0;
    bool has_lake = false;
    int center_x = 0;
};

SkyIslandInfo EvaluateSkyIslandColumn(const WorldConfig& config, int wx) noexcept {
    SkyIslandInfo info{};
    if (!config.generate_sky_islands || config.width <= 0 || config.height < 160) {
        return info;
    }
    constexpr int kIslandSpacing = 192;
    const int sector = wx / kIslandSpacing;
    const int sector_start = sector * kIslandSpacing;
    const int half_w = 8 + static_cast<int>(HashSeed(config.seed, static_cast<std::uint32_t>(sector) + 910U) % 5U);
    const int center_x = sector_start + kIslandSpacing / 2;

    // Keep clear of the 4 cardinal landmarks.
    for (int i = 0; i < 4; ++i) {
        if (ShortestCircularDist(center_x, (config.width * i) / 4, config.width) < 28) {
            return info;
        }
    }

    const int dx = std::abs(wx - center_x);
    if (dx > half_w) {
        return info;
    }

    const int ground_y = ComputeSurfaceHeight(config, center_x);
    const int sky_offset =
        92 + static_cast<int>(HashSeed(config.seed, static_cast<std::uint32_t>(sector) + 940U) % 36U);
    const int top_y = std::min(config.height - 28, ground_y + sky_offset);
    if (top_y <= ground_y + 40) {
        return info;
    }

    const float ratio = static_cast<float>(dx) / static_cast<float>(half_w);
    const int depth = std::max(2, static_cast<int>(std::round((1.0F - ratio * ratio) * 7.0F)));

    info.present = true;
    info.center_y = top_y;
    info.half_width = half_w;
    info.core_depth = depth;
    info.center_x = center_x;
    info.has_lake = dx <= 2;
    return info;
}

}  // namespace

int ComputeSurfaceHeight(const WorldConfig& config, int wrapped_x) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double p1 = SeedPhase(config.seed, 1U);
    const double p2 = SeedPhase(config.seed, 7U);
    const double p3 = SeedPhase(config.seed, 13U);
    const double p4 = SeedPhase(config.seed, 19U);

    const double roughness =
        std::clamp(static_cast<double>(config.terrain_roughness), 0.0, 2.5);
    const double rain_shift =
        (std::clamp(static_cast<double>(config.rainfall), 0.0, 2.0) - 1.0) * 5.0;

    // Low-frequency ocean/continent relief + mid/high-frequency hills/peaks.
    const double continents = 26.0 * std::sin(angle * 2.0 + p1) +
                              18.0 * std::cos(angle * 3.0 + p2);
    const double hills = 12.0 * std::sin(angle * 7.0 + p3) +
                         6.0 * std::cos(angle * 15.0 + p4);
    const double ridge_input = std::sin(angle * 5.0 + p2 - p3);
    const double mountains = 16.0 * std::pow(std::max(0.0, ridge_input), 2.0);

    const int raw_height =
        config.sea_level +
        static_cast<int>(std::round((continents + hills + mountains) * roughness - rain_shift));
    const int min_surface = std::min(40, std::max(4, config.height / 4));
    const int max_surface = std::max(min_surface, config.height - 48);
    return std::clamp(raw_height, min_surface, max_surface);
}

int ComputeMagmaHeight(const WorldConfig& config, int wrapped_x) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double p1 = SeedPhase(config.seed, 53U);
    const double p2 = SeedPhase(config.seed, 61U);
    const double wave = 6.0 * std::sin(angle * 4.0 + p1) +
                        3.0 * std::cos(angle * 9.0 + p2);
    const int base_magma = std::min(16, std::max(4, config.height / 32));
    return std::clamp(base_magma + static_cast<int>(std::round(wave)),
                      4,
                      std::max(6, config.sea_level / 4));
}

void GenerateChunk(const WorldConfig& config, Chunk& chunk) noexcept {
    const int base_x = chunk.chunk_x * kChunkSize;
    const int base_y = chunk.chunk_y * kChunkSize;

    for (int local_x = 0; local_x < kChunkSize; ++local_x) {
        const int wx = ((base_x + local_x) % config.width + config.width) % config.width;
        const int surface_y = ComputeSurfaceHeight(config, wx);
        const int magma_y = ComputeMagmaHeight(config, wx);
        const int dirt_depth = ComputeDirtDepth(config, wx);
        const double warmth = ComputeEquatorWarmth(config, wx);
        const double baseline_temp =
            -14.0 + 48.0 * warmth + static_cast<double>(config.temperature_bias_c);
        const bool is_polar = baseline_temp < 2.0;
        const bool is_desert =
            baseline_temp > 23.0 && config.rainfall < 1.35F &&
            surface_y >= config.sea_level && surface_y <= config.sea_level + 28;
        const bool is_alpine_peak = surface_y > config.sea_level + 42;
        const bool is_ocean = surface_y < config.sea_level;
        const SkyIslandInfo island = EvaluateSkyIslandColumn(config, wx);

        const int landmark_idx = LandmarkColumnIndex(config, wx);
        int landmark_center_x = 0;
        int landmark_floor_y = surface_y;
        if (landmark_idx >= 0) {
            landmark_center_x = (config.width * landmark_idx) / 4;
            landmark_floor_y = std::max(ComputeSurfaceHeight(config, landmark_center_x),
                                        config.sea_level + 1);
        }

        for (int local_y = 0; local_y < kChunkSize; ++local_y) {
            const int wy = base_y + local_y;
            Tile tile{};
            std::uint8_t water_lvl = 0U;

            if (wy < magma_y) {
                tile.foreground = BlockType::kMagma;
                tile.backwall = BlockType::kMagma;
            } else if (wy == magma_y && ((wx + wy) % 3 != 0)) {
                tile.foreground = BlockType::kBasalt;
                tile.backwall = BlockType::kBasalt;
            } else if (wy <= surface_y) {
                if (wy >= surface_y - dirt_depth) {
                    if (is_ocean || is_desert) {
                        tile.foreground = BlockType::kSand;
                        tile.backwall = BlockType::kSand;
                    } else if (wy == surface_y) {
                        tile.foreground =
                            (is_polar || is_alpine_peak) ? BlockType::kSnow
                                                         : BlockType::kGrass;
                        tile.backwall = BlockType::kDirt;
                    } else {
                        tile.foreground = BlockType::kDirt;
                        tile.backwall = BlockType::kDirt;
                    }
                } else {
                    BlockType bw = BlockType::kStone;
                    tile.foreground = SelectUndergroundBlock(
                        config, wx, wy, surface_y, magma_y, is_desert, bw);
                    tile.backwall = bw;

                    // Occasional deep cave floor Golden Chest.
                    if (tile.foreground == BlockType::kAir && wy > magma_y + 10) {
                        BlockType below_bw = BlockType::kStone;
                        const BlockType below_fg = SelectUndergroundBlock(
                            config, wx, wy - 1, surface_y, magma_y, is_desert, below_bw);
                        if (IsSolidOpaque(below_fg) &&
                            (HashTile(config.seed, wx, wy, 991U) & 0x3FFU) == 0U) {
                            tile.midground = MidgroundType::kGoldenChest;
                        }
                    }
                }
            } else if (is_ocean && wy <= config.sea_level) {
                const bool frozen_surface =
                    is_polar && wy >= config.sea_level - 1;
                tile.foreground =
                    frozen_surface ? BlockType::kIce : BlockType::kWater;
                tile.backwall = BlockType::kAir;
                water_lvl = frozen_surface ? 0U : 8U;
            }

            // Floating Sky Islands (high altitude).
            if (island.present && wy <= island.center_y &&
                wy >= island.center_y - island.core_depth) {
                if (wy == island.center_y && island.has_lake) {
                    tile.foreground = BlockType::kWater;
                    tile.backwall = BlockType::kAir;
                    water_lvl = 8U;
                } else if (wy == island.center_y) {
                    tile.foreground =
                        (baseline_temp - 18.0 < 2.0) ? BlockType::kSnow
                                                     : BlockType::kGrass;
                    tile.backwall = BlockType::kDirt;
                } else if (wy >= island.center_y - 2) {
                    tile.foreground = BlockType::kDirt;
                    tile.backwall = BlockType::kDirt;
                } else {
                    tile.foreground =
                        (wx == island.center_x && config.spawn_time_crystals)
                            ? BlockType::kTimeCrystalBlock
                            : BlockType::kMarble;
                    tile.backwall = BlockType::kMarble;
                }
                if (wy == island.center_y && wx == island.center_x - 3) {
                    tile.foreground = BlockType::kMarble;
                    tile.backwall = BlockType::kMarble;
                }
            } else if (island.present && wy == island.center_y + 1 &&
                       wx == island.center_x - 3) {
                tile.midground = MidgroundType::kGoldenChest;
            }

            // Cardinal Pole & Equator Landmark Shrines with Golden Chests.
            if (landmark_idx >= 0) {
                const BlockType plinth_block =
                    ((landmark_idx % 2) == 0) ? BlockType::kIce
                                              : BlockType::kMarble;
                if (wy <= landmark_floor_y && wy >= surface_y) {
                    tile.foreground = plinth_block;
                    tile.backwall = plinth_block;
                    water_lvl = 0U;
                } else if (wy > landmark_floor_y && wy <= landmark_floor_y + 4) {
                    tile.foreground = BlockType::kAir;
                    tile.backwall = BlockType::kAir;
                    water_lvl = 0U;
                    if (wx == landmark_center_x && wy == landmark_floor_y + 1) {
                        tile.midground = MidgroundType::kGoldenChest;
                    }
                }
            }

            chunk.At(local_x, local_y) = tile;
            chunk.WaterLevelAt(local_x, local_y) = water_lvl;
        }
    }
}

}  // namespace blockheads

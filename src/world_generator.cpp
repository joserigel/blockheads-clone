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

bool IsCaveAir(const WorldConfig& config,
               int wrapped_x,
               int y,
               int magma_y,
               int surface_y) noexcept {
    if (y <= magma_y + 6 || y >= surface_y - 4) {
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
    const double threshold = 0.08 + 0.05 * depth_ratio;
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

}  // namespace

int ComputeSurfaceHeight(const WorldConfig& config, int wrapped_x) noexcept {
    const double angle = kTwoPi * static_cast<double>(wrapped_x) /
                         static_cast<double>(config.width);
    const double p1 = SeedPhase(config.seed, 1U);
    const double p2 = SeedPhase(config.seed, 7U);
    const double p3 = SeedPhase(config.seed, 13U);
    const double p4 = SeedPhase(config.seed, 19U);

    // Low-frequency ocean/continent relief + mid/high-frequency hills/peaks.
    const double continents = 26.0 * std::sin(angle * 2.0 + p1) +
                              18.0 * std::cos(angle * 3.0 + p2);
    const double hills = 12.0 * std::sin(angle * 7.0 + p3) +
                         6.0 * std::cos(angle * 15.0 + p4);
    const double ridge_input = std::sin(angle * 5.0 + p2 - p3);
    const double mountains = 16.0 * std::pow(std::max(0.0, ridge_input), 2.0);

    const int raw_height =
        config.sea_level + static_cast<int>(std::round(continents + hills + mountains));
    return std::clamp(raw_height, 40, config.height - 48);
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
        const int wx = base_x + local_x;
        const int surface_y = ComputeSurfaceHeight(config, wx);
        const int magma_y = ComputeMagmaHeight(config, wx);
        const int dirt_depth = ComputeDirtDepth(config, wx);
        const double warmth = ComputeEquatorWarmth(config, wx);
        const bool is_polar = warmth < 0.22;
        const bool is_desert =
            warmth > 0.78 && surface_y >= config.sea_level &&
            surface_y <= config.sea_level + 28;
        const bool is_alpine_peak = surface_y > config.sea_level + 42;
        const bool is_ocean = surface_y < config.sea_level;

        for (int local_y = 0; local_y < kChunkSize; ++local_y) {
            const int wy = base_y + local_y;
            Tile tile{};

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
                    tile.backwall = BlockType::kStone;
                    if (IsCaveAir(config, wx, wy, magma_y, surface_y)) {
                        tile.foreground = BlockType::kAir;
                    } else if (IsMarblePocket(config, wx, wy)) {
                        tile.foreground = BlockType::kMarble;
                        tile.backwall = BlockType::kMarble;
                    } else if (IsLimestoneVein(config, wx, wy)) {
                        tile.foreground = BlockType::kLimestone;
                        tile.backwall = BlockType::kLimestone;
                    } else {
                        tile.foreground = BlockType::kStone;
                    }
                }
            } else if (is_ocean && wy <= config.sea_level) {
                const bool frozen_surface =
                    is_polar && wy >= config.sea_level - 1;
                tile.foreground =
                    frozen_surface ? BlockType::kIce : BlockType::kWater;
                tile.backwall = BlockType::kAir;
            }

            chunk.At(local_x, local_y) = tile;
        }
    }
}

}  // namespace blockheads

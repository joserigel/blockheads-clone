#include "climate.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace blockheads {

namespace {

constexpr float kTwoPi = 6.28318530717958647692F;

std::uint32_t HashWeather(std::uint32_t a,
                          std::uint32_t b,
                          std::uint32_t c) noexcept {
    std::uint32_t h = a ^ (b * 0x9E3779B9U) ^ (c * 0x85EBCA6BU);
    h ^= h >> 16;
    h *= 0x85EBCA6BU;
    h ^= h >> 13;
    h *= 0xC2B2AE35U;
    h ^= h >> 16;
    return h;
}

float SeasonTemperatureOffset(Season season) noexcept {
    switch (season) {
        case Season::kSpring:
            return 1.0F;
        case Season::kSummer:
            return 9.0F;
        case Season::kAutumn:
            return -2.0F;
        case Season::kWinter:
            return -12.0F;
    }
    return 0.0F;
}

}  // namespace

float ComputeLatitudeWarmth(const WorldConfig& config, int world_x) noexcept {
    if (config.width <= 0) {
        return 0.5F;
    }
    const int wx = ((world_x % config.width) + config.width) % config.width;
    const float angle = kTwoPi * static_cast<float>(wx) /
                        static_cast<float>(config.width);
    return 0.5F * (1.0F - std::cos(2.0F * angle));
}

float ComputeTemperatureCelsius(const World& world,
                                const SkyState& sky,
                                int world_x,
                                int world_y) noexcept {
    const WorldConfig& config = world.Config();
    const float warmth = ComputeLatitudeWarmth(config, world_x);

    // Base climate: Poles (~-14 C) to Equators (~+34 C).
    float temp_c = -14.0F + 48.0F * warmth + config.temperature_bias_c;
    temp_c += SeasonTemperatureOffset(sky.season);

    const int surface_y = world.SurfaceHeightAt(world_x);
    const int magma_y = world.MagmaHeightAt(world_x);

    // Diurnal swing applies strongest near/above the surface.
    const float sun_elev = -std::cos(sky.time_of_day * kTwoPi);
    const float surface_proximity =
        std::clamp(1.0F - static_cast<float>(std::max(0, surface_y - world_y)) / 36.0F,
                   0.1F,
                   1.0F);
    temp_c += sun_elev * 5.5F * surface_proximity;

    // Altitude cooling above sea level (mountain peaks and Sky Islands).
    if (world_y > world.SeaLevel()) {
        temp_c -= static_cast<float>(world_y - world.SeaLevel()) * 0.22F;
    } else if (world_y < surface_y) {
        // Underground moderates extreme surface cold/heat toward 14 C cave baseline.
        const float cave_blend =
            std::clamp(static_cast<float>(surface_y - world_y) / 60.0F, 0.0F, 0.75F);
        temp_c = temp_c * (1.0F - cave_blend) + 14.0F * cave_blend;
    }

    // Magma Core heat: strong radiant heat within 25 blocks above Magma bedrock.
    const int dist_above_magma = world_y - magma_y;
    if (dist_above_magma <= 25) {
        const float magma_factor =
            1.0F - static_cast<float>(std::max(0, dist_above_magma)) / 25.0F;
        temp_c = std::max(temp_c, 22.0F) + 46.0F * magma_factor;
    }

    // Nearby thermal midground fixtures & magma blocks within 7 blocks.
    float fixture_delta = 0.0F;
    for (int dy = -7; dy <= 7; ++dy) {
        const int ty = world_y + dy;
        if (!world.IsValidY(ty)) {
            continue;
        }
        for (int dx = -7; dx <= 7; ++dx) {
            const int dist_sq = dx * dx + dy * dy;
            if (dist_sq > 49) {
                continue;
            }
            const Tile tile = world.GetTile(world_x + dx, ty);
            const float falloff = 1.0F - std::sqrt(static_cast<float>(dist_sq)) / 7.5F;
            if (tile.foreground == BlockType::kMagma) {
                fixture_delta = std::max(fixture_delta, 36.0F * falloff);
            } else if (tile.midground == MidgroundType::kCampfire ||
                       tile.midground == MidgroundType::kFurnace ||
                       tile.midground == MidgroundType::kKiln) {
                fixture_delta = std::max(fixture_delta, 18.0F * falloff);
            } else if (tile.midground == MidgroundType::kTorch ||
                       tile.midground == MidgroundType::kOilLantern ||
                       tile.midground == MidgroundType::kSteelLantern ||
                       tile.midground == MidgroundType::kPortal) {
                fixture_delta = std::max(fixture_delta, 6.0F * falloff);
            } else if (tile.midground == MidgroundType::kIceTorch) {
                fixture_delta = std::min(fixture_delta, -12.0F * falloff);
            }
        }
    }
    temp_c += fixture_delta;
    return temp_c;
}

WeatherType EvaluateWeather(const World& world,
                            const SkyState& sky,
                            int world_x,
                            float surface_temp_c) noexcept {
    const WorldConfig& config = world.Config();
    if (config.rainfall <= 0.02F) {
        return WeatherType::kClear;
    }

    const int wx = world.WrapX(world_x);
    const std::uint32_t sector = static_cast<std::uint32_t>(wx / 96);
    const std::uint32_t time_slot =
        static_cast<std::uint32_t>((sky.day_number - 1) * 4 +
                                   static_cast<int>(sky.time_of_day * 4.0F));
    const std::uint32_t h = HashWeather(config.seed, time_slot, sector);
    const float roll = static_cast<float>(h & 0xFFFFU) / 65535.0F;

    float season_moisture = 1.0F;
    if (sky.season == Season::kSpring || sky.season == Season::kAutumn) {
        season_moisture = 1.15F;
    } else if (sky.season == Season::kSummer) {
        season_moisture = 0.85F;
    } else if (sky.season == Season::kWinter) {
        season_moisture = 1.10F;
    }

    const float wet_score =
        roll * std::clamp(config.rainfall * season_moisture, 0.0F, 1.8F);
    if (wet_score < 0.56F) {
        return WeatherType::kClear;
    }
    if (wet_score < 0.74F) {
        return WeatherType::kOvercast;
    }
    return (surface_temp_c <= 2.0F) ? WeatherType::kSnow : WeatherType::kRain;
}

}  // namespace blockheads

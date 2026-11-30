#ifndef BLOCKHEADS_SRC_CLIMATE_HPP_
#define BLOCKHEADS_SRC_CLIMATE_HPP_

#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>

namespace blockheads {

enum class WeatherType : std::uint8_t {
    kClear = 0,
    kOvercast,
    kRain,
    kSnow,
};

constexpr const char* WeatherName(WeatherType weather) noexcept {
    switch (weather) {
        case WeatherType::kClear:
            return "Clear";
        case WeatherType::kOvercast:
            return "Overcast";
        case WeatherType::kRain:
            return "Rain";
        case WeatherType::kSnow:
            return "Snow";
    }
    return "Clear";
}

constexpr float WeatherLightMultiplier(WeatherType weather) noexcept {
    switch (weather) {
        case WeatherType::kClear:
            return 1.00F;
        case WeatherType::kOvercast:
            return 0.78F;
        case WeatherType::kRain:
            return 0.64F;
        case WeatherType::kSnow:
            return 0.74F;
    }
    return 1.00F;
}

float ComputeLatitudeWarmth(const WorldConfig& config, int world_x) noexcept;

float ComputeTemperatureCelsius(const World& world,
                                const SkyState& sky,
                                int world_x,
                                int world_y) noexcept;

WeatherType EvaluateWeather(const World& world,
                            const SkyState& sky,
                            int world_x,
                            float surface_temp_c) noexcept;

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_CLIMATE_HPP_

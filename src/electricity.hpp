#ifndef BLOCKHEADS_SRC_ELECTRICITY_HPP_
#define BLOCKHEADS_SRC_ELECTRICITY_HPP_

#include "climate.hpp"
#include "inventory.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>

namespace blockheads {

class PowerNetwork {
public:
    bool AddGeneratorFuel(const World& world, int x, int y, ItemId fuel_item);
    float GetGeneratorFuel(const World& world, int x, int y) const noexcept;
    float GetFlywheelCharge(const World& world, int x, int y) const noexcept;
    bool IsTilePowered(const World& world, int x, int y) const noexcept;

    void Step(const World& world,
              const SkyState& sky,
              WeatherType weather,
              float dt,
              int center_x,
              int center_y,
              int radius = 48);

    const std::unordered_map<std::uint64_t, float>& GeneratorFuelMap() const noexcept;
    const std::unordered_map<std::uint64_t, float>& FlywheelChargeMap() const noexcept;
    void RestoreState(std::unordered_map<std::uint64_t, float> generator_fuel_sec,
                      std::unordered_map<std::uint64_t, float> flywheel_charge);

private:
    static std::uint64_t PackCoord(int wrapped_x, int y) noexcept;

    std::unordered_map<std::uint64_t, float> generator_fuel_sec_;
    std::unordered_map<std::uint64_t, float> flywheel_charge_;
    std::unordered_set<std::uint64_t> powered_tiles_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_ELECTRICITY_HPP_

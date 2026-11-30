#ifndef BLOCKHEADS_SRC_LIGHTING_HPP_
#define BLOCKHEADS_SRC_LIGHTING_HPP_

#include "world.hpp"

#include <cstdint>

namespace blockheads {

inline constexpr std::uint8_t kMaxLightLevel = 24;
inline constexpr std::uint8_t kSkySolidDecay = 5;
inline constexpr std::uint8_t kBlockSolidDecay = 3;

void RecomputeWorldLighting(World& world);
void UpdateLightingRegion(World& world,
                          int center_x,
                          int center_y,
                          int radius = 28);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_LIGHTING_HPP_

#ifndef BLOCKHEADS_SRC_WORLD_GENERATOR_HPP_
#define BLOCKHEADS_SRC_WORLD_GENERATOR_HPP_

#include "world.hpp"

namespace blockheads {

int ComputeSurfaceHeight(const WorldConfig& config, int wrapped_x) noexcept;
int ComputeMagmaHeight(const WorldConfig& config, int wrapped_x) noexcept;
void GenerateChunk(const WorldConfig& config, Chunk& chunk) noexcept;

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORLD_GENERATOR_HPP_

#include "world.hpp"

namespace blockheads {

void World::Initialize() {
    // Start with an empty world until world dimensions and generation are defined.
    blocks_.clear();
}

std::size_t World::BlockCount() const noexcept {
    return blocks_.size();
}

const std::vector<Block>& World::Blocks() const noexcept {
    return blocks_;
}

}  // namespace blockheads

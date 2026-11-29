#ifndef BLOCKHEADS_SRC_WORLD_HPP_
#define BLOCKHEADS_SRC_WORLD_HPP_

#include <cstddef>
#include <vector>

namespace blockheads {

enum class BlockType {
    kAir,
    kGrass,
    kDirt,
    kStone,
};

struct Block {
    BlockType type = BlockType::kAir;
};

class World {
public:
    void Initialize();

    std::size_t BlockCount() const noexcept;
    const std::vector<Block>& Blocks() const noexcept;

private:
    std::vector<Block> blocks_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORLD_HPP_

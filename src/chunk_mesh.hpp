#ifndef BLOCKHEADS_SRC_CHUNK_MESH_HPP_
#define BLOCKHEADS_SRC_CHUNK_MESH_HPP_

#include "world.hpp"

#include <vector>

namespace blockheads {

struct BlockVertex {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
};

struct ColorRgb {
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
};

struct ChunkMeshData {
    std::vector<BlockVertex> vertices;
};

ColorRgb GetBlockMapColor(BlockType type) noexcept;
ChunkMeshData BuildChunkMesh(const World& world, int chunk_x, int chunk_y);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_CHUNK_MESH_HPP_

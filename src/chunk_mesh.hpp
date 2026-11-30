#ifndef BLOCKHEADS_SRC_CHUNK_MESH_HPP_
#define BLOCKHEADS_SRC_CHUNK_MESH_HPP_

#include "world.hpp"

#include <vector>

namespace blockheads {

struct BlockVertex {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float r = 1.0F;
    float g = 1.0F;
    float b = 1.0F;
    float a = 1.0F;
    float u = 0.0F;
    float v = 0.0F;
    float sky_light = 1.0F;
    float block_light = 0.0F;
};

struct ColorRgb {
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
};

struct ChunkMeshData {
    std::vector<BlockVertex> opaque_vertices;
    std::vector<BlockVertex> translucent_vertices;
};

ColorRgb GetBlockMapColor(BlockType type) noexcept;
ChunkMeshData BuildChunkMesh(const World& world, int chunk_x, int chunk_y);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_CHUNK_MESH_HPP_

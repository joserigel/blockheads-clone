#include "chunk_mesh.hpp"

#include <algorithm>

namespace blockheads {

namespace {

ColorRgb ScaleColor(ColorRgb color, float factor) noexcept {
    return ColorRgb{
        std::clamp(color.r * factor, 0.0F, 1.0F),
        std::clamp(color.g * factor, 0.0F, 1.0F),
        std::clamp(color.b * factor, 0.0F, 1.0F),
    };
}

ColorRgb GetSideFaceColor(BlockType type) noexcept {
    if (type == BlockType::kGrass) {
        return GetBlockMapColor(BlockType::kDirt);
    }
    return GetBlockMapColor(type);
}

void AppendQuad(std::vector<BlockVertex>& out,
                const BlockVertex& v0,
                const BlockVertex& v1,
                const BlockVertex& v2,
                const BlockVertex& v3) {
    out.push_back(v0);
    out.push_back(v1);
    out.push_back(v2);
    out.push_back(v0);
    out.push_back(v2);
    out.push_back(v3);
}

void EmitFrontQuad(std::vector<BlockVertex>& out,
                   float x0,
                   float y0,
                   float x1,
                   float y1,
                   float z,
                   ColorRgb color) {
    AppendQuad(out,
               BlockVertex{x0, y0, z, color.r, color.g, color.b},
               BlockVertex{x1, y0, z, color.r, color.g, color.b},
               BlockVertex{x1, y1, z, color.r, color.g, color.b},
               BlockVertex{x0, y1, z, color.r, color.g, color.b});
}

void EmitTopQuad(std::vector<BlockVertex>& out,
                 float x0,
                 float x1,
                 float y,
                 float z0,
                 float z1,
                 ColorRgb color) {
    AppendQuad(out,
               BlockVertex{x0, y, z1, color.r, color.g, color.b},
               BlockVertex{x1, y, z1, color.r, color.g, color.b},
               BlockVertex{x1, y, z0, color.r, color.g, color.b},
               BlockVertex{x0, y, z0, color.r, color.g, color.b});
}

void EmitBottomQuad(std::vector<BlockVertex>& out,
                    float x0,
                    float x1,
                    float y,
                    float z0,
                    float z1,
                    ColorRgb color) {
    AppendQuad(out,
               BlockVertex{x0, y, z0, color.r, color.g, color.b},
               BlockVertex{x1, y, z0, color.r, color.g, color.b},
               BlockVertex{x1, y, z1, color.r, color.g, color.b},
               BlockVertex{x0, y, z1, color.r, color.g, color.b});
}

void EmitRightQuad(std::vector<BlockVertex>& out,
                   float x,
                   float y0,
                   float y1,
                   float z0,
                   float z1,
                   ColorRgb color) {
    AppendQuad(out,
               BlockVertex{x, y0, z1, color.r, color.g, color.b},
               BlockVertex{x, y0, z0, color.r, color.g, color.b},
               BlockVertex{x, y1, z0, color.r, color.g, color.b},
               BlockVertex{x, y1, z1, color.r, color.g, color.b});
}

void EmitLeftQuad(std::vector<BlockVertex>& out,
                  float x,
                  float y0,
                  float y1,
                  float z0,
                  float z1,
                  ColorRgb color) {
    AppendQuad(out,
               BlockVertex{x, y0, z0, color.r, color.g, color.b},
               BlockVertex{x, y0, z1, color.r, color.g, color.b},
               BlockVertex{x, y1, z1, color.r, color.g, color.b},
               BlockVertex{x, y1, z0, color.r, color.g, color.b});
}

}  // namespace

ColorRgb GetBlockMapColor(BlockType type) noexcept {
    switch (type) {
        case BlockType::kAir:
            return ColorRgb{0.45F, 0.68F, 0.88F};
        case BlockType::kGrass:
            return ColorRgb{0.34F, 0.68F, 0.27F};
        case BlockType::kDirt:
            return ColorRgb{0.55F, 0.37F, 0.22F};
        case BlockType::kStone:
            return ColorRgb{0.49F, 0.51F, 0.54F};
        case BlockType::kLimestone:
            return ColorRgb{0.73F, 0.71F, 0.63F};
        case BlockType::kMarble:
            return ColorRgb{0.89F, 0.89F, 0.91F};
        case BlockType::kSand:
            return ColorRgb{0.85F, 0.77F, 0.52F};
        case BlockType::kSnow:
            return ColorRgb{0.93F, 0.96F, 0.99F};
        case BlockType::kIce:
            return ColorRgb{0.59F, 0.84F, 0.96F};
        case BlockType::kWater:
            return ColorRgb{0.18F, 0.49F, 0.84F};
        case BlockType::kBasalt:
            return ColorRgb{0.23F, 0.24F, 0.27F};
        case BlockType::kMagma:
            return ColorRgb{0.96F, 0.34F, 0.08F};
    }
    return ColorRgb{0.0F, 0.0F, 0.0F};
}

ChunkMeshData BuildChunkMesh(const World& world, int chunk_x, int chunk_y) {
    ChunkMeshData mesh;
    const int wrapped_cx = world.WrapChunkX(chunk_x);
    const Chunk* chunk = world.FindChunk(wrapped_cx, chunk_y);
    if (chunk == nullptr) {
        return mesh;
    }

    const int base_x = wrapped_cx * kChunkSize;
    const int base_y = chunk_y * kChunkSize;
    mesh.vertices.reserve(kChunkSize * kChunkSize * 6);

    for (int local_y = 0; local_y < kChunkSize; ++local_y) {
        const int wy = base_y + local_y;
        const float y0 = static_cast<float>(wy);
        const float y1 = y0 + 1.0F;

        for (int local_x = 0; local_x < kChunkSize; ++local_x) {
            const Tile& tile = chunk->At(local_x, local_y);
            const int wx = base_x + local_x;
            const float x0 = static_cast<float>(wx);
            const float x1 = x0 + 1.0F;

            if (IsSolidOpaque(tile.foreground)) {
                constexpr float kFrontZ = 0.0F;
                constexpr float kBackZ = -1.0F;

                const ColorRgb top_base = GetBlockMapColor(tile.foreground);
                const ColorRgb side_base = GetSideFaceColor(tile.foreground);

                // Front (+Z) is always exposed toward the side-scrolling camera.
                EmitFrontQuad(mesh.vertices, x0, y0, x1, y1, kFrontZ, side_base);

                if (!IsSolidOpaque(world.GetTile(wx, wy + 1).foreground)) {
                    EmitTopQuad(mesh.vertices,
                                x0,
                                x1,
                                y1,
                                kBackZ,
                                kFrontZ,
                                ScaleColor(top_base, 1.10F));
                }
                if (!IsSolidOpaque(world.GetTile(wx, wy - 1).foreground)) {
                    EmitBottomQuad(mesh.vertices,
                                   x0,
                                   x1,
                                   y0,
                                   kBackZ,
                                   kFrontZ,
                                   ScaleColor(side_base, 0.62F));
                }
                if (!IsSolidOpaque(world.GetTile(wx + 1, wy).foreground)) {
                    EmitRightQuad(mesh.vertices,
                                  x1,
                                  y0,
                                  y1,
                                  kBackZ,
                                  kFrontZ,
                                  ScaleColor(side_base, 0.80F));
                }
                if (!IsSolidOpaque(world.GetTile(wx - 1, wy).foreground)) {
                    EmitLeftQuad(mesh.vertices,
                                 x0,
                                 y0,
                                 y1,
                                 kBackZ,
                                 kFrontZ,
                                 ScaleColor(side_base, 0.88F));
                }
            } else {
                if (tile.backwall != BlockType::kAir) {
                    const float shade =
                        (tile.backwall == BlockType::kMagma) ? 0.90F : 0.46F;
                    EmitFrontQuad(mesh.vertices,
                                  x0,
                                  y0,
                                  x1,
                                  y1,
                                  -1.0F,
                                  ScaleColor(GetSideFaceColor(tile.backwall),
                                             shade));
                }
                if (IsFluid(tile.foreground)) {
                    const ColorRgb water_color = GetBlockMapColor(BlockType::kWater);
                    EmitFrontQuad(mesh.vertices,
                                  x0,
                                  y0,
                                  x1,
                                  y1,
                                  -0.15F,
                                  water_color);
                    const Tile above = world.GetTile(wx, wy + 1);
                    if (above.foreground == BlockType::kAir) {
                        EmitTopQuad(mesh.vertices,
                                    x0,
                                    x1,
                                    y1,
                                    -1.0F,
                                    -0.15F,
                                    ScaleColor(water_color, 1.18F));
                    }
                }
            }
        }
    }

    return mesh;
}

}  // namespace blockheads

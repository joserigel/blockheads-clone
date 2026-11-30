#include "lighting.hpp"

#include <algorithm>
#include <array>
#include <queue>
#include <vector>

namespace blockheads {

namespace {

struct LightNode {
    int x = 0;
    int y = 0;
};

constexpr std::array<std::pair<int, int>, 4> kCardinalDirs = {{
    {-1, 0},
    {1, 0},
    {0, -1},
    {0, 1},
}};

std::uint8_t DecayAmount(const Tile& tile, bool is_sky_channel) noexcept {
    if (IsOpaqueToLight(tile.foreground)) {
        return is_sky_channel ? kSkySolidDecay : kBlockSolidDecay;
    }
    return 1;
}

bool BlocksDirectSunlight(const Tile& tile) noexcept {
    return IsOpaqueToLight(tile.foreground) || tile.backwall != BlockType::kAir;
}

std::uint8_t TileBlockEmission(const Tile& tile) noexcept {
    return std::max(MidgroundLightRadius(tile.midground),
                    BlockEmissiveRadius(tile.foreground));
}

}  // namespace

void RecomputeWorldLighting(World& world) {
    const int width = world.Width();
    const int height = world.Height();
    if (width <= 0 || height <= 0) {
        return;
    }

    const int cx_count = world.ChunkCountX();
    const int cy_count = world.ChunkCountY();
    for (int cy = 0; cy < cy_count; ++cy) {
        for (int cx = 0; cx < cx_count; ++cx) {
            Chunk* chunk = world.FindMutableChunk(cx, cy);
            if (chunk == nullptr) {
                continue;
            }
            chunk->sky_light.fill(0);
            chunk->block_light.fill(0);
        }
    }

    std::queue<LightNode> sky_queue;
    std::queue<LightNode> block_queue;

    for (int x = 0; x < width; ++x) {
        bool sky_exposed = true;
        for (int y = height - 1; y >= 0; --y) {
            Chunk* chunk = world.FindMutableChunk(x / kChunkSize, y / kChunkSize);
            if (chunk == nullptr) {
                sky_exposed = false;
                continue;
            }
            const int lx = x % kChunkSize;
            const int ly = y % kChunkSize;
            const Tile& tile = chunk->At(lx, ly);

            if (sky_exposed && BlocksDirectSunlight(tile)) {
                sky_exposed = false;
            }
            if (sky_exposed) {
                chunk->SkyLightAt(lx, ly) = kMaxLightLevel;
                sky_queue.push(LightNode{x, y});
            }

            const std::uint8_t emission = TileBlockEmission(tile);
            if (emission > 0) {
                chunk->BlockLightAt(lx, ly) = emission;
                block_queue.push(LightNode{x, y});
            }
        }
    }

    while (!sky_queue.empty()) {
        const LightNode cur = sky_queue.front();
        sky_queue.pop();
        const std::uint8_t cur_light = world.GetSkyLight(cur.x, cur.y);
        if (cur_light <= 1) {
            continue;
        }
        for (const auto& [dx, dy] : kCardinalDirs) {
            const int ny = cur.y + dy;
            if (!world.IsValidY(ny)) {
                continue;
            }
            const int nx = world.WrapX(cur.x + dx);
            Chunk* nchunk = world.FindMutableChunk(nx / kChunkSize, ny / kChunkSize);
            if (nchunk == nullptr) {
                continue;
            }
            const int nlx = nx % kChunkSize;
            const int nly = ny % kChunkSize;
            const std::uint8_t step_cost = DecayAmount(nchunk->At(nlx, nly), true);
            const std::uint8_t next_light =
                (cur_light > step_cost) ? static_cast<std::uint8_t>(cur_light - step_cost)
                                        : 0;
            if (next_light > nchunk->SkyLightAt(nlx, nly)) {
                nchunk->SkyLightAt(nlx, nly) = next_light;
                sky_queue.push(LightNode{nx, ny});
            }
        }
    }

    while (!block_queue.empty()) {
        const LightNode cur = block_queue.front();
        block_queue.pop();
        const std::uint8_t cur_light = world.GetBlockLight(cur.x, cur.y);
        if (cur_light <= 1) {
            continue;
        }
        for (const auto& [dx, dy] : kCardinalDirs) {
            const int ny = cur.y + dy;
            if (!world.IsValidY(ny)) {
                continue;
            }
            const int nx = world.WrapX(cur.x + dx);
            Chunk* nchunk = world.FindMutableChunk(nx / kChunkSize, ny / kChunkSize);
            if (nchunk == nullptr) {
                continue;
            }
            const int nlx = nx % kChunkSize;
            const int nly = ny % kChunkSize;
            const std::uint8_t step_cost = DecayAmount(nchunk->At(nlx, nly), false);
            const std::uint8_t next_light =
                (cur_light > step_cost) ? static_cast<std::uint8_t>(cur_light - step_cost)
                                        : 0;
            if (next_light > nchunk->BlockLightAt(nlx, nly)) {
                nchunk->BlockLightAt(nlx, nly) = next_light;
                block_queue.push(LightNode{nx, ny});
            }
        }
    }

    for (int cy = 0; cy < cy_count; ++cy) {
        for (int cx = 0; cx < cx_count; ++cx) {
            Chunk* chunk = world.FindMutableChunk(cx, cy);
            if (chunk != nullptr) {
                ++chunk->revision;
            }
        }
    }
}

void UpdateLightingRegion(World& world,
                          int center_x,
                          int center_y,
                          int radius) {
    const int width = world.Width();
    const int height = world.Height();
    if (width <= 0 || height <= 0 || radius <= 0) {
        return;
    }

    const int min_y = std::max(0, center_y - radius);
    const int max_y = std::min(height - 1, center_y + radius);
    const int clamped_rx = std::min(radius, (width - 1) / 2);
    const int span_x = 2 * clamped_rx + 3;
    const int span_y = (max_y - min_y + 1) + 2;

    std::vector<std::uint8_t> sky_buf(static_cast<std::size_t>(span_x * span_y), 0);
    std::vector<std::uint8_t> blk_buf(static_cast<std::size_t>(span_x * span_y), 0);

    auto idx = [span_x](int gx, int gy) noexcept {
        return static_cast<std::size_t>(gy * span_x + gx);
    };

    const int origin_x = center_x - clamped_rx - 1;
    const int origin_y = min_y - 1;

    std::queue<LightNode> sky_queue;
    std::queue<LightNode> block_queue;

    // Seed border ring from existing world lighting outside the modified box.
    for (int gy = 0; gy < span_y; ++gy) {
        const int wy = origin_y + gy;
        if (!world.IsValidY(wy)) {
            continue;
        }
        for (int gx = 0; gx < span_x; ++gx) {
            const bool is_border =
                (gx == 0 || gx == span_x - 1 || gy == 0 || gy == span_y - 1);
            if (!is_border) {
                continue;
            }
            const int wx = world.WrapX(origin_x + gx);
            const std::uint8_t sky = world.GetSkyLight(wx, wy);
            const std::uint8_t blk = world.GetBlockLight(wx, wy);
            if (sky > 0) {
                sky_buf[idx(gx, gy)] = sky;
                sky_queue.push(LightNode{gx, gy});
            }
            if (blk > 0) {
                blk_buf[idx(gx, gy)] = blk;
                block_queue.push(LightNode{gx, gy});
            }
        }
    }

    // Recompute direct column sunlight & interior emissive light inside [1..span-2].
    for (int gx = 1; gx <= span_x - 2; ++gx) {
        const int wx = world.WrapX(origin_x + gx);
        bool sky_exposed = true;
        for (int wy = height - 1; wy > max_y; --wy) {
            if (BlocksDirectSunlight(world.GetTile(wx, wy))) {
                sky_exposed = false;
                break;
            }
        }

        for (int wy = max_y; wy >= min_y; --wy) {
            const int gy = wy - origin_y;
            const Tile tile = world.GetTile(wx, wy);
            if (sky_exposed && BlocksDirectSunlight(tile)) {
                sky_exposed = false;
            }
            if (sky_exposed) {
                sky_buf[idx(gx, gy)] = kMaxLightLevel;
                sky_queue.push(LightNode{gx, gy});
            }
            const std::uint8_t emission = TileBlockEmission(tile);
            if (emission > 0) {
                blk_buf[idx(gx, gy)] = emission;
                block_queue.push(LightNode{gx, gy});
            }
        }
    }

    while (!sky_queue.empty()) {
        const LightNode cur = sky_queue.front();
        sky_queue.pop();
        const std::uint8_t cur_light = sky_buf[idx(cur.x, cur.y)];
        if (cur_light <= 1) {
            continue;
        }
        for (const auto& [dx, dy] : kCardinalDirs) {
            const int nx = cur.x + dx;
            const int ny = cur.y + dy;
            if (nx <= 0 || nx >= span_x - 1 || ny <= 0 || ny >= span_y - 1) {
                continue;
            }
            const int wy = origin_y + ny;
            if (!world.IsValidY(wy)) {
                continue;
            }
            const Tile tile = world.GetTile(origin_x + nx, wy);
            const std::uint8_t cost = DecayAmount(tile, true);
            const std::uint8_t next_light =
                (cur_light > cost) ? static_cast<std::uint8_t>(cur_light - cost) : 0;
            std::uint8_t& dest = sky_buf[idx(nx, ny)];
            if (next_light > dest) {
                dest = next_light;
                sky_queue.push(LightNode{nx, ny});
            }
        }
    }

    while (!block_queue.empty()) {
        const LightNode cur = block_queue.front();
        block_queue.pop();
        const std::uint8_t cur_light = blk_buf[idx(cur.x, cur.y)];
        if (cur_light <= 1) {
            continue;
        }
        for (const auto& [dx, dy] : kCardinalDirs) {
            const int nx = cur.x + dx;
            const int ny = cur.y + dy;
            if (nx <= 0 || nx >= span_x - 1 || ny <= 0 || ny >= span_y - 1) {
                continue;
            }
            const int wy = origin_y + ny;
            if (!world.IsValidY(wy)) {
                continue;
            }
            const Tile tile = world.GetTile(origin_x + nx, wy);
            const std::uint8_t cost = DecayAmount(tile, false);
            const std::uint8_t next_light =
                (cur_light > cost) ? static_cast<std::uint8_t>(cur_light - cost) : 0;
            std::uint8_t& dest = blk_buf[idx(nx, ny)];
            if (next_light > dest) {
                dest = next_light;
                block_queue.push(LightNode{nx, ny});
            }
        }
    }

    for (int gy = 1; gy <= span_y - 2; ++gy) {
        const int wy = origin_y + gy;
        if (!world.IsValidY(wy)) {
            continue;
        }
        for (int gx = 1; gx <= span_x - 2; ++gx) {
            const int wx = origin_x + gx;
            world.SetTileLighting(wx, wy, sky_buf[idx(gx, gy)], blk_buf[idx(gx, gy)]);
        }
    }
}

}  // namespace blockheads

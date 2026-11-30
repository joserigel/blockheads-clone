#include "world.hpp"

#include "world_generator.hpp"

#include <algorithm>

namespace blockheads {

namespace {

constexpr int kEagerGenerationChunkLimit = 2048;

int AlignToChunkMultiple(int value) noexcept {
    if (value < kChunkSize) {
        return kChunkSize;
    }
    return ((value + kChunkSize - 1) / kChunkSize) * kChunkSize;
}

}  // namespace

void World::Initialize(const WorldConfig& config) {
    config_ = config;
    config_.width = AlignToChunkMultiple(config_.width);
    config_.height = AlignToChunkMultiple(config_.height);
    config_.sea_level = std::clamp(config_.sea_level, 0, config_.height - 1);

    chunk_count_x_ = config_.width / kChunkSize;
    chunk_count_y_ = config_.height / kChunkSize;
    chunks_.clear();
    ++world_revision_;

    if (chunk_count_x_ * chunk_count_y_ <= kEagerGenerationChunkLimit) {
        chunks_.reserve(static_cast<std::size_t>(chunk_count_x_ * chunk_count_y_));
        for (int cy = 0; cy < chunk_count_y_; ++cy) {
            for (int cx = 0; cx < chunk_count_x_; ++cx) {
                EnsureChunk(cx, cy);
            }
        }
    }
}

int World::Width() const noexcept {
    return config_.width;
}

int World::Height() const noexcept {
    return config_.height;
}

int World::SeaLevel() const noexcept {
    return config_.sea_level;
}

std::uint32_t World::Seed() const noexcept {
    return config_.seed;
}

int World::ChunkCountX() const noexcept {
    return chunk_count_x_;
}

int World::ChunkCountY() const noexcept {
    return chunk_count_y_;
}

int World::WrapX(int x) const noexcept {
    if (config_.width <= 0) {
        return 0;
    }
    const int wrapped = x % config_.width;
    return wrapped < 0 ? wrapped + config_.width : wrapped;
}

int World::WrapChunkX(int cx) const noexcept {
    if (chunk_count_x_ <= 0) {
        return 0;
    }
    const int wrapped = cx % chunk_count_x_;
    return wrapped < 0 ? wrapped + chunk_count_x_ : wrapped;
}

bool World::IsValidY(int y) const noexcept {
    return y >= 0 && y < config_.height;
}

bool World::IsValidChunkY(int cy) const noexcept {
    return cy >= 0 && cy < chunk_count_y_;
}

Tile World::GetTile(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return Tile{};
    }
    const int wx = WrapX(x);
    const int cx = wx / kChunkSize;
    const int cy = y / kChunkSize;
    const Chunk* chunk = FindChunk(cx, cy);
    if (chunk == nullptr) {
        return Tile{};
    }
    return chunk->At(wx % kChunkSize, y % kChunkSize);
}

void World::SetForeground(int x, int y, BlockType type) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    Tile& tile = chunk.At(wx % kChunkSize, y % kChunkSize);
    if (tile.foreground == type) {
        return;
    }
    tile.foreground = type;
    ++chunk.revision;
    ++world_revision_;
}

void World::SetBackwall(int x, int y, BlockType type) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    Tile& tile = chunk.At(wx % kChunkSize, y % kChunkSize);
    if (tile.backwall == type) {
        return;
    }
    tile.backwall = type;
    ++chunk.revision;
    ++world_revision_;
}

void World::SetTile(int x, int y, Tile tile) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    chunk.At(wx % kChunkSize, y % kChunkSize) = tile;
    ++chunk.revision;
    ++world_revision_;
}

const Chunk* World::FindChunk(int chunk_x, int chunk_y) const noexcept {
    if (!IsValidChunkY(chunk_y) || chunk_count_x_ <= 0) {
        return nullptr;
    }
    const int wrapped_cx = WrapChunkX(chunk_x);
    const auto it = chunks_.find(PackChunkKey(wrapped_cx, chunk_y));
    if (it == chunks_.end()) {
        return nullptr;
    }
    return &it->second;
}

Chunk& World::EnsureChunk(int chunk_x, int chunk_y) {
    const int wrapped_cx = WrapChunkX(chunk_x);
    const int clamped_cy = std::clamp(chunk_y, 0, std::max(0, chunk_count_y_ - 1));
    const std::uint64_t key = PackChunkKey(wrapped_cx, clamped_cy);
    const auto [it, inserted] = chunks_.try_emplace(key);
    Chunk& chunk = it->second;
    if (inserted) {
        chunk.chunk_x = wrapped_cx;
        chunk.chunk_y = clamped_cy;
        chunk.revision = 1;
        if (config_.generate_terrain) {
            GenerateChunk(config_, chunk);
        }
    }
    return chunk;
}

void World::EnsureRegionGenerated(int min_cx, int max_cx, int min_cy, int max_cy) {
    if (chunk_count_x_ <= 0 || chunk_count_y_ <= 0) {
        return;
    }
    const int clamped_min_cy = std::clamp(min_cy, 0, chunk_count_y_ - 1);
    const int clamped_max_cy = std::clamp(max_cy, 0, chunk_count_y_ - 1);
    const int span_x = std::min(max_cx - min_cx + 1, chunk_count_x_);
    for (int cy = clamped_min_cy; cy <= clamped_max_cy; ++cy) {
        for (int offset_x = 0; offset_x < span_x; ++offset_x) {
            EnsureChunk(min_cx + offset_x, cy);
        }
    }
}

int World::SurfaceHeightAt(int x) const noexcept {
    return ComputeSurfaceHeight(config_, WrapX(x));
}

SpawnLocation World::FindDrySpawn() const noexcept {
    if (config_.width <= 0 || config_.height < 4) {
        return SpawnLocation{0, 0};
    }

    const int start_x = WrapX(config_.width / 8);
    const int max_offset = config_.width / 2;

    auto try_column = [&](int wx, bool require_grass, SpawnLocation& out) {
        const int sy = SurfaceHeightAt(wx);
        if (sy < config_.sea_level + (require_grass ? 2 : 0) ||
            sy + 2 >= config_.height) {
            return false;
        }
        const Tile surface = GetTile(wx, sy);
        if (require_grass) {
            if (surface.foreground != BlockType::kGrass) {
                return false;
            }
        } else if (!IsSolidOpaque(surface.foreground)) {
            return false;
        }
        if (GetTile(wx, sy + 1).foreground != BlockType::kAir ||
            GetTile(wx, sy + 2).foreground != BlockType::kAir) {
            return false;
        }
        out = SpawnLocation{wx, sy + 1};
        return true;
    };

    SpawnLocation found{};
    for (const bool require_grass : {true, false}) {
        if (try_column(start_x, require_grass, found)) {
            return found;
        }
        for (int offset = 1; offset <= max_offset; ++offset) {
            if (try_column(WrapX(start_x + offset), require_grass, found)) {
                return found;
            }
            if (try_column(WrapX(start_x - offset), require_grass, found)) {
                return found;
            }
        }
    }

    return SpawnLocation{
        0, std::clamp(SurfaceHeightAt(0) + 1, 0, config_.height - 2)};
}

std::uint64_t World::Revision() const noexcept {
    return world_revision_;
}

int World::FloorDiv(int value, int divisor) noexcept {
    int quotient = value / divisor;
    const int remainder = value % divisor;
    if (remainder != 0 && ((remainder < 0) != (divisor < 0))) {
        --quotient;
    }
    return quotient;
}

std::uint64_t World::PackChunkKey(int wrapped_cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_cx)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(cy));
}

}  // namespace blockheads

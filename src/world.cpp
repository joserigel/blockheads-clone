#include "world.hpp"

#include "lighting.hpp"
#include "world_generator.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

constexpr int kEagerGenerationChunkLimit = 2048;
constexpr int kAutoBackwallScanDepth = 9;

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
    station_levels_.clear();
    ++world_revision_;

    if (chunk_count_x_ * chunk_count_y_ <= kEagerGenerationChunkLimit) {
        chunks_.reserve(static_cast<std::size_t>(chunk_count_x_ * chunk_count_y_));
        for (int cy = 0; cy < chunk_count_y_; ++cy) {
            for (int cx = 0; cx < chunk_count_x_; ++cx) {
                EnsureChunk(cx, cy);
            }
        }
        RecomputeWorldLighting(*this);
    }
}

const WorldConfig& World::Config() const noexcept {
    return config_;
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

bool World::FogOfWarEnabled() const noexcept {
    return config_.fog_of_war;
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
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    Tile& tile = chunk.At(lx, ly);
    const std::uint8_t target_water = (type == BlockType::kWater) ? 8U : 0U;
    if (tile.foreground == type && chunk.WaterLevelAt(lx, ly) == target_water) {
        return;
    }
    tile.foreground = type;
    chunk.WaterLevelAt(lx, ly) = target_water;
    if (type == BlockType::kAir) {
        chunk.FgPaintAt(lx, ly) = 0U;
    }
    ++chunk.revision;
    ++world_revision_;
}

void World::SetMidground(int x, int y, MidgroundType type) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    Tile& tile = chunk.At(wx % kChunkSize, y % kChunkSize);
    if (tile.midground == type) {
        return;
    }
    tile.midground = type;
    if (type == MidgroundType::kNone) {
        station_levels_.erase(PackChunkKey(wx, y));
    }
    ++chunk.revision;
    ++world_revision_;
}

int World::GetStationLevel(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 1;
    }
    const int wx = WrapX(x);
    const auto it = station_levels_.find(PackChunkKey(wx, y));
    if (it == station_levels_.end()) {
        return 1;
    }
    return it->second;
}

void World::SetStationLevel(int x, int y, int level) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    station_levels_[PackChunkKey(wx, y)] = std::max(1, level);
}

void World::SetBackwall(int x, int y, BlockType type) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    Tile& tile = chunk.At(lx, ly);
    if (tile.backwall == type) {
        return;
    }
    tile.backwall = type;
    if (type == BlockType::kAir) {
        chunk.BgPaintAt(lx, ly) = 0U;
    }
    ++chunk.revision;
    ++world_revision_;
}

void World::SetTile(int x, int y, Tile tile) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    chunk.At(lx, ly) = tile;
    chunk.WaterLevelAt(lx, ly) = (tile.foreground == BlockType::kWater) ? 8U : 0U;
    if (tile.foreground == BlockType::kAir) {
        chunk.FgPaintAt(lx, ly) = 0U;
    }
    if (tile.backwall == BlockType::kAir) {
        chunk.BgPaintAt(lx, ly) = 0U;
    }
    ++chunk.revision;
    ++world_revision_;
}

std::uint8_t World::GetForegroundPaint(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 0U;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return 0U;
    }
    return chunk->FgPaintAt(wx % kChunkSize, y % kChunkSize);
}

void World::SetForegroundPaint(int x, int y, std::uint8_t paint_id) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    if (chunk.At(lx, ly).foreground == BlockType::kAir && paint_id != 0U) {
        return;
    }
    if (chunk.FgPaintAt(lx, ly) != paint_id) {
        chunk.FgPaintAt(lx, ly) = paint_id;
        ++chunk.revision;
        ++world_revision_;
    }
}

std::uint8_t World::GetBackwallPaint(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 0U;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return 0U;
    }
    return chunk->BgPaintAt(wx % kChunkSize, y % kChunkSize);
}

void World::SetBackwallPaint(int x, int y, std::uint8_t paint_id) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    if (chunk.At(lx, ly).backwall == BlockType::kAir && paint_id != 0U) {
        return;
    }
    if (chunk.BgPaintAt(lx, ly) != paint_id) {
        chunk.BgPaintAt(lx, ly) = paint_id;
        ++chunk.revision;
        ++world_revision_;
    }
}

std::uint8_t World::GetWaterLevel(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 0;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return 0;
    }
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    const Tile& tile = chunk->At(lx, ly);
    if (tile.foreground != BlockType::kWater) {
        return 0;
    }
    const std::uint8_t lvl = chunk->WaterLevelAt(lx, ly);
    return lvl > 0 ? lvl : 8U;
}

void World::SetWaterLevel(int x, int y, std::uint8_t level) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const std::uint8_t clamped = std::min<std::uint8_t>(level, 8U);
    const int wx = WrapX(x);
    Chunk& chunk = EnsureChunk(wx / kChunkSize, y / kChunkSize);
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    Tile& tile = chunk.At(lx, ly);

    if (clamped == 0U) {
        if (tile.foreground == BlockType::kWater) {
            tile.foreground = BlockType::kAir;
            chunk.WaterLevelAt(lx, ly) = 0U;
            ++chunk.revision;
            ++world_revision_;
        } else if (chunk.WaterLevelAt(lx, ly) != 0U) {
            chunk.WaterLevelAt(lx, ly) = 0U;
            ++chunk.revision;
            ++world_revision_;
        }
        return;
    }

    if (tile.foreground == BlockType::kAir || tile.foreground == BlockType::kWater) {
        if (tile.foreground != BlockType::kWater ||
            chunk.WaterLevelAt(lx, ly) != clamped) {
            tile.foreground = BlockType::kWater;
            chunk.WaterLevelAt(lx, ly) = clamped;
            ++chunk.revision;
            ++world_revision_;
        }
    }
}

int World::LandmarkX(int index) const noexcept {
    const int idx = ((index % 4) + 4) % 4;
    return WrapX((config_.width * idx) / 4);
}

int World::MagmaHeightAt(int x) const noexcept {
    return ComputeMagmaHeight(config_, WrapX(x));
}

bool World::CanMineBackwall(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return false;
    }
    const Tile tile = GetTile(x, y);
    if (IsSolidOpaque(tile.foreground) || tile.backwall == BlockType::kAir ||
        tile.backwall == BlockType::kMagma) {
        return false;
    }

    int exposed_sides = 0;
    constexpr std::array<std::pair<int, int>, 4> kDirs = {{
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1},
    }};
    for (const auto& [dx, dy] : kDirs) {
        const int ny = y + dy;
        if (ny < 0) {
            continue;
        }
        if (ny >= config_.height) {
            ++exposed_sides;
            continue;
        }
        const Tile neighbor = GetTile(x + dx, ny);
        if (!IsSolidOpaque(neighbor.foreground) &&
            neighbor.backwall == BlockType::kAir) {
            ++exposed_sides;
        }
    }
    return exposed_sides >= 2;
}

void World::PlaceSolidBlockWithBackwall(int x, int y, BlockType type) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    SetForeground(x, y, type);
    if (type == BlockType::kAir || type == BlockType::kWater ||
        type == BlockType::kGlass || type == BlockType::kReinforcedPlatform) {
        return;
    }

    SetBackwall(x, y, type);

    int anchor_depth = -1;
    for (int dy = 1; dy <= kAutoBackwallScanDepth; ++dy) {
        const int ny = y - dy;
        if (!IsValidY(ny)) {
            break;
        }
        const Tile below = GetTile(x, ny);
        if (below.foreground == BlockType::kReinforcedPlatform) {
            break;
        }
        if (IsSolidOpaque(below.foreground) ||
            below.backwall != BlockType::kAir) {
            anchor_depth = dy;
            break;
        }
    }

    if (anchor_depth > 1) {
        for (int dy = 1; dy < anchor_depth; ++dy) {
            const int ny = y - dy;
            if (GetTile(x, ny).backwall == BlockType::kAir) {
                SetBackwall(x, ny, type);
            }
        }
    }
}

std::uint8_t World::GetSkyLight(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 24;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return 0;
    }
    return chunk->SkyLightAt(wx % kChunkSize, y % kChunkSize);
}

std::uint8_t World::GetBlockLight(int x, int y) const noexcept {
    if (!IsValidY(y) || config_.width <= 0) {
        return 0;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return 0;
    }
    return chunk->BlockLightAt(wx % kChunkSize, y % kChunkSize);
}

void World::SetTileLighting(int x,
                            int y,
                            std::uint8_t sky,
                            std::uint8_t block) {
    if (!IsValidY(y) || config_.width <= 0) {
        return;
    }
    const int wx = WrapX(x);
    Chunk* chunk = FindMutableChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return;
    }
    const int lx = wx % kChunkSize;
    const int ly = y % kChunkSize;
    if (chunk->SkyLightAt(lx, ly) != sky ||
        chunk->BlockLightAt(lx, ly) != block) {
        chunk->SkyLightAt(lx, ly) = sky;
        chunk->BlockLightAt(lx, ly) = block;
        ++chunk->revision;
    }
}

bool World::IsExplored(int x, int y) const noexcept {
    if (!config_.fog_of_war) {
        return true;
    }
    if (!IsValidY(y) || config_.width <= 0) {
        return true;
    }
    const int wx = WrapX(x);
    const Chunk* chunk = FindChunk(wx / kChunkSize, y / kChunkSize);
    if (chunk == nullptr) {
        return false;
    }
    return chunk->ExploredAt(wx % kChunkSize, y % kChunkSize) != 0U;
}

void World::RevealAround(int center_x, int center_y, int radius) {
    if (config_.width <= 0 || radius < 0) {
        return;
    }
    bool any_revealed = false;
    const int radius_sq = radius * radius;
    for (int dy = -radius; dy <= radius; ++dy) {
        const int wy = center_y + dy;
        if (!IsValidY(wy)) {
            continue;
        }
        for (int dx = -radius; dx <= radius; ++dx) {
            if (dx * dx + dy * dy > radius_sq) {
                continue;
            }
            const int wx = WrapX(center_x + dx);
            Chunk* chunk = FindMutableChunk(wx / kChunkSize, wy / kChunkSize);
            if (chunk == nullptr) {
                continue;
            }
            std::uint8_t& flag =
                chunk->ExploredAt(wx % kChunkSize, wy % kChunkSize);
            if (flag == 0U) {
                flag = 1U;
                ++chunk->revision;
                any_revealed = true;
            }
        }
    }
    if (any_revealed) {
        ++world_revision_;
    }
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

Chunk* World::FindMutableChunk(int chunk_x, int chunk_y) noexcept {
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
    bool generated_any = false;
    for (int cy = clamped_min_cy; cy <= clamped_max_cy; ++cy) {
        for (int offset_x = 0; offset_x < span_x; ++offset_x) {
            const int cx = min_cx + offset_x;
            if (FindChunk(cx, cy) == nullptr) {
                EnsureChunk(cx, cy);
                generated_any = true;
            }
        }
    }
    if (generated_any) {
        const int center_cx = (min_cx + max_cx) / 2;
        const int center_cy = (clamped_min_cy + clamped_max_cy) / 2;
        UpdateLightingRegion(
            *this,
            center_cx * kChunkSize + kChunkSize / 2,
            center_cy * kChunkSize + kChunkSize / 2,
            std::max(32, span_x * kChunkSize / 2 + 16));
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

SpawnLocation World::PlaceSpawnPortal(SpawnLocation spawn) {
    int px = WrapX(spawn.x);
    const int py = std::clamp(spawn.y, 1, std::max(1, config_.height - 2));
    const int left_x = WrapX(spawn.x - 1);
    if (!IsSolidOpaque(GetTile(left_x, py).foreground) &&
        IsSolidOpaque(GetTile(left_x, py - 1).foreground)) {
        px = left_x;
    }
    SetMidground(px, py, MidgroundType::kPortal);
    SetStationLevel(px, py, 1);
    UpdateLightingRegion(*this, px, py, 18);
    return SpawnLocation{px, py};
}

std::uint64_t World::Revision() const noexcept {
    return world_revision_;
}

const std::unordered_map<std::uint64_t, Chunk>& World::Chunks() const noexcept {
    return chunks_;
}

const std::unordered_map<std::uint64_t, int>& World::StationLevels() const noexcept {
    return station_levels_;
}

void World::ResetForLoad(const WorldConfig& config) {
    config_ = config;
    config_.width = AlignToChunkMultiple(config_.width);
    config_.height = AlignToChunkMultiple(config_.height);
    config_.sea_level = std::clamp(config_.sea_level, 0, config_.height - 1);
    chunk_count_x_ = config_.width / kChunkSize;
    chunk_count_y_ = config_.height / kChunkSize;
    chunks_.clear();
    station_levels_.clear();
    ++world_revision_;
}

void World::ImportChunk(Chunk chunk) {
    const int wcx = WrapChunkX(chunk.chunk_x);
    if (!IsValidChunkY(chunk.chunk_y)) {
        return;
    }
    chunk.chunk_x = wcx;
    const std::uint64_t key = PackChunkKey(wcx, chunk.chunk_y);
    chunks_[key] = std::move(chunk);
    ++world_revision_;
}

void World::SetStationLevels(const std::unordered_map<std::uint64_t, int>& levels) {
    station_levels_ = levels;
    ++world_revision_;
}

std::uint64_t World::PackChunkKey(int wrapped_cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_cx)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(cy));
}

}  // namespace blockheads

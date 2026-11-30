#ifndef BLOCKHEADS_SRC_WORLD_HPP_
#define BLOCKHEADS_SRC_WORLD_HPP_

#include <array>
#include <cstdint>
#include <unordered_map>

namespace blockheads {

inline constexpr int kChunkSize = 32;
inline constexpr int kDefaultWorldHeight = 1024;
inline constexpr int kDefaultSeaLevel = 512;

enum class WorldSize : int {
    kTiny = 1024,
    kSmall = 4096,
    kNormal = 16384,
    kHuge = 65536,
    kExtraHuge = 262144,
};

constexpr int WorldCircumference(WorldSize size) noexcept {
    return static_cast<int>(size);
}

enum class BlockType : std::uint8_t {
    kAir = 0,
    kGrass,
    kDirt,
    kStone,
    kLimestone,
    kMarble,
    kSand,
    kSnow,
    kIce,
    kWater,
    kBasalt,
    kMagma,
};

constexpr bool IsSolidOpaque(BlockType type) noexcept {
    return type != BlockType::kAir && type != BlockType::kWater;
}

constexpr bool IsFluid(BlockType type) noexcept {
    return type == BlockType::kWater;
}

enum class MidgroundType : std::uint8_t {
    kNone = 0,
};

struct Tile {
    BlockType foreground = BlockType::kAir;
    MidgroundType midground = MidgroundType::kNone;
    BlockType backwall = BlockType::kAir;
};

struct Chunk {
    int chunk_x = 0;
    int chunk_y = 0;
    std::uint64_t revision = 1;
    std::array<Tile, kChunkSize * kChunkSize> tiles{};

    const Tile& At(int local_x, int local_y) const noexcept {
        return tiles[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    Tile& At(int local_x, int local_y) noexcept {
        return tiles[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }
};

struct WorldConfig {
    int width = WorldCircumference(WorldSize::kTiny);
    int height = kDefaultWorldHeight;
    int sea_level = kDefaultSeaLevel;
    std::uint32_t seed = 1337;
    bool generate_terrain = true;
};

struct SpawnLocation {
    int x = 0;
    int y = 0;
};

class World {
public:
    void Initialize(const WorldConfig& config = {});

    int Width() const noexcept;
    int Height() const noexcept;
    int SeaLevel() const noexcept;
    std::uint32_t Seed() const noexcept;
    int ChunkCountX() const noexcept;
    int ChunkCountY() const noexcept;

    int WrapX(int x) const noexcept;
    int WrapChunkX(int cx) const noexcept;
    bool IsValidY(int y) const noexcept;
    bool IsValidChunkY(int cy) const noexcept;

    Tile GetTile(int x, int y) const noexcept;
    void SetForeground(int x, int y, BlockType type);
    void SetBackwall(int x, int y, BlockType type);
    void SetTile(int x, int y, Tile tile);

    const Chunk* FindChunk(int chunk_x, int chunk_y) const noexcept;
    Chunk& EnsureChunk(int chunk_x, int chunk_y);
    void EnsureRegionGenerated(int min_cx, int max_cx, int min_cy, int max_cy);

    int SurfaceHeightAt(int x) const noexcept;
    SpawnLocation FindDrySpawn() const noexcept;
    std::uint64_t Revision() const noexcept;

private:
    static int FloorDiv(int value, int divisor) noexcept;
    static std::uint64_t PackChunkKey(int wrapped_cx, int cy) noexcept;

    WorldConfig config_{};
    int chunk_count_x_ = 0;
    int chunk_count_y_ = 0;
    std::uint64_t world_revision_ = 1;
    std::unordered_map<std::uint64_t, Chunk> chunks_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORLD_HPP_

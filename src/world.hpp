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
    kGlass,
    kReinforcedPlatform,
    kSandstone,
    kRedMarble,
    kGranite,
    kBlackSand,
    kLapisLazuli,
    kCoalOre,
    kCopperOre,
    kTinOre,
    kIronOre,
    kGoldOre,
    kPlatinumOre,
    kTitaniumOre,
    kAmethystBlock,
    kSapphireBlock,
    kEmeraldBlock,
    kRubyBlock,
    kDiamondBlock,
    kTimeCrystalBlock,
    kCompost,
};

constexpr bool IsSolidOpaque(BlockType type) noexcept {
    return type != BlockType::kAir && type != BlockType::kWater;
}

constexpr bool IsOpaqueToLight(BlockType type) noexcept {
    return IsSolidOpaque(type) && type != BlockType::kGlass;
}

constexpr bool IsFluid(BlockType type) noexcept {
    return type == BlockType::kWater;
}

constexpr const char* BlockName(BlockType type) noexcept {
    switch (type) {
        case BlockType::kAir:
            return "Air";
        case BlockType::kGrass:
            return "Grass";
        case BlockType::kDirt:
            return "Dirt";
        case BlockType::kStone:
            return "Stone";
        case BlockType::kLimestone:
            return "Limestone";
        case BlockType::kMarble:
            return "Marble";
        case BlockType::kSand:
            return "Sand";
        case BlockType::kSnow:
            return "Snow";
        case BlockType::kIce:
            return "Ice";
        case BlockType::kWater:
            return "Water";
        case BlockType::kBasalt:
            return "Basalt";
        case BlockType::kMagma:
            return "Magma";
        case BlockType::kGlass:
            return "Glass";
        case BlockType::kReinforcedPlatform:
            return "Reinforced Platform";
        case BlockType::kSandstone:
            return "Sandstone";
        case BlockType::kRedMarble:
            return "Red Marble";
        case BlockType::kGranite:
            return "Granite";
        case BlockType::kBlackSand:
            return "Black Sand";
        case BlockType::kLapisLazuli:
            return "Lapis Lazuli";
        case BlockType::kCoalOre:
            return "Coal Ore";
        case BlockType::kCopperOre:
            return "Copper Ore";
        case BlockType::kTinOre:
            return "Tin Ore";
        case BlockType::kIronOre:
            return "Iron Ore";
        case BlockType::kGoldOre:
            return "Gold Ore";
        case BlockType::kPlatinumOre:
            return "Platinum Ore";
        case BlockType::kTitaniumOre:
            return "Titanium Ore";
        case BlockType::kAmethystBlock:
            return "Amethyst";
        case BlockType::kSapphireBlock:
            return "Sapphire";
        case BlockType::kEmeraldBlock:
            return "Emerald";
        case BlockType::kRubyBlock:
            return "Ruby";
        case BlockType::kDiamondBlock:
            return "Diamond";
        case BlockType::kTimeCrystalBlock:
            return "Time Crystal";
        case BlockType::kCompost:
            return "Compost";
    }
    return "Block";
}

enum class MidgroundType : std::uint8_t {
    kNone = 0,
    kTorch,
    kOilLantern,
    kSteelLantern,
    kIceTorch,
    kPortal,
    kWorkbench,
    kCampfire,
    kWoodworkBench,
    kCraftBench,
    kToolBench,
    kKiln,
    kFurnace,
    kWoodenBed,
    kSoftBed,
    kWoodenChest,
    kGoldenChest,
    kTailorBench,
    kDyeBench,
    kMixingBench,
    kPress,
    kBuildersBench,
    kMetalworkBench,
    kArmorBench,
    kTrainYard,
    kRefinery,
    kElectricSluice,
    kEggExtractor,
    kSteamGenerator,
    kSolarPanel,
    kFlywheel,
    kCopperWire,
    kElevatorMotor,
    kLadder,
    kStairs,
    kWoodenDoor,
    kIronDoor,
    kTrapdoor,
    kElevatorShaft,
    kRail,
    kTrainStation,
    kSafe,
    kDisplayCabinet,
    kFeederChest,
    kPortalChest,
    kOwnershipSign,
    kGoldenBed,
    kTradePortal,
    kCompostBin,
    kShop,
};

constexpr std::uint8_t MidgroundLightRadius(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kTorch:
        case MidgroundType::kIceTorch:
            return 9;
        case MidgroundType::kKiln:
            return 8;
        case MidgroundType::kPortalChest:
            return 6;
        case MidgroundType::kPortal:
        case MidgroundType::kFurnace:
        case MidgroundType::kSteamGenerator:
            return 10;
        case MidgroundType::kCampfire:
        case MidgroundType::kTradePortal:
            return 12;
        case MidgroundType::kOilLantern:
            return 20;
        case MidgroundType::kSteelLantern:
            return 24;
        default:
            return 0;
    }
}

constexpr bool IsInteractiveStation(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kPortal:
        case MidgroundType::kWorkbench:
        case MidgroundType::kCampfire:
        case MidgroundType::kWoodworkBench:
        case MidgroundType::kCraftBench:
        case MidgroundType::kToolBench:
        case MidgroundType::kKiln:
        case MidgroundType::kFurnace:
        case MidgroundType::kTailorBench:
        case MidgroundType::kDyeBench:
        case MidgroundType::kMixingBench:
        case MidgroundType::kPress:
        case MidgroundType::kBuildersBench:
        case MidgroundType::kMetalworkBench:
        case MidgroundType::kArmorBench:
        case MidgroundType::kTrainYard:
        case MidgroundType::kRefinery:
        case MidgroundType::kElectricSluice:
        case MidgroundType::kEggExtractor:
        case MidgroundType::kTradePortal:
        case MidgroundType::kCompostBin:
        case MidgroundType::kShop:
            return true;
        default:
            return false;
    }
}

constexpr bool RequiresElectricity(MidgroundType type) noexcept {
    return type == MidgroundType::kRefinery ||
           type == MidgroundType::kElectricSluice ||
           type == MidgroundType::kEggExtractor ||
           type == MidgroundType::kElevatorMotor;
}

constexpr bool IsStorageContainer(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kWoodenChest:
        case MidgroundType::kGoldenChest:
        case MidgroundType::kSafe:
        case MidgroundType::kDisplayCabinet:
        case MidgroundType::kFeederChest:
        case MidgroundType::kPortalChest:
            return true;
        default:
            return false;
    }
}

constexpr bool IsClimbableMidground(MidgroundType type) noexcept {
    return type == MidgroundType::kLadder || type == MidgroundType::kStairs ||
           type == MidgroundType::kTrapdoor || type == MidgroundType::kElevatorShaft;
}

constexpr bool IsDoorOrTrapdoor(MidgroundType type) noexcept {
    return type == MidgroundType::kWoodenDoor || type == MidgroundType::kIronDoor ||
           type == MidgroundType::kTrapdoor;
}

constexpr bool IsPowerConductor(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kCopperWire:
        case MidgroundType::kSteamGenerator:
        case MidgroundType::kSolarPanel:
        case MidgroundType::kFlywheel:
        case MidgroundType::kElevatorMotor:
        case MidgroundType::kRefinery:
        case MidgroundType::kElectricSluice:
        case MidgroundType::kEggExtractor:
        case MidgroundType::kTradePortal:
        case MidgroundType::kCompostBin:
        case MidgroundType::kShop:
            return true;
        default:
            return false;
    }
}

constexpr bool IsBed(MidgroundType type) noexcept {
    return type == MidgroundType::kWoodenBed || type == MidgroundType::kSoftBed ||
           type == MidgroundType::kGoldenBed;
}

constexpr const char* MidgroundName(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kNone:
            return "None";
        case MidgroundType::kTorch:
            return "Torch";
        case MidgroundType::kOilLantern:
            return "Oil Lantern";
        case MidgroundType::kSteelLantern:
            return "Steel Lantern";
        case MidgroundType::kIceTorch:
            return "Ice Torch";
        case MidgroundType::kPortal:
            return "Portal";
        case MidgroundType::kWorkbench:
            return "Workbench";
        case MidgroundType::kCampfire:
            return "Campfire";
        case MidgroundType::kWoodworkBench:
            return "Woodwork Bench";
        case MidgroundType::kCraftBench:
            return "Craft Bench";
        case MidgroundType::kToolBench:
            return "Tool Bench";
        case MidgroundType::kKiln:
            return "Kiln";
        case MidgroundType::kFurnace:
            return "Furnace";
        case MidgroundType::kWoodenBed:
            return "Wooden Bed";
        case MidgroundType::kSoftBed:
            return "Soft Bed";
        case MidgroundType::kWoodenChest:
            return "Wooden Chest";
        case MidgroundType::kGoldenChest:
            return "Golden Chest";
        case MidgroundType::kTailorBench:
            return "Tailor Bench";
        case MidgroundType::kDyeBench:
            return "Dye Bench";
        case MidgroundType::kMixingBench:
            return "Mixing Bench";
        case MidgroundType::kPress:
            return "Press";
        case MidgroundType::kBuildersBench:
            return "Builders Bench";
        case MidgroundType::kMetalworkBench:
            return "Metalwork Bench";
        case MidgroundType::kArmorBench:
            return "Armor Bench";
        case MidgroundType::kTrainYard:
            return "Train Yard";
        case MidgroundType::kRefinery:
            return "Refinery";
        case MidgroundType::kElectricSluice:
            return "Electric Sluice";
        case MidgroundType::kEggExtractor:
            return "Egg Extractor";
        case MidgroundType::kSteamGenerator:
            return "Steam Generator";
        case MidgroundType::kSolarPanel:
            return "Solar Panel";
        case MidgroundType::kFlywheel:
            return "Flywheel";
        case MidgroundType::kCopperWire:
            return "Copper Wire";
        case MidgroundType::kElevatorMotor:
            return "Elevator Motor";
        case MidgroundType::kLadder:
            return "Ladder";
        case MidgroundType::kStairs:
            return "Stairs";
        case MidgroundType::kWoodenDoor:
            return "Wooden Door";
        case MidgroundType::kIronDoor:
            return "Iron Door";
        case MidgroundType::kTrapdoor:
            return "Trapdoor";
        case MidgroundType::kElevatorShaft:
            return "Elevator Shaft";
        case MidgroundType::kRail:
            return "Rail";
        case MidgroundType::kTrainStation:
            return "Train Station";
        case MidgroundType::kSafe:
            return "Safe";
        case MidgroundType::kDisplayCabinet:
            return "Display Cabinet";
        case MidgroundType::kFeederChest:
            return "Feeder Chest";
        case MidgroundType::kPortalChest:
            return "Portal Chest";
        case MidgroundType::kOwnershipSign:
            return "Ownership Sign";
        case MidgroundType::kGoldenBed:
            return "Golden Bed";
        case MidgroundType::kTradePortal:
            return "Trade Portal";
        case MidgroundType::kCompostBin:
            return "Compost Bin";
        case MidgroundType::kShop:
            return "Shop";
    }
    return "Station";
}

constexpr std::uint8_t BlockEmissiveRadius(BlockType type) noexcept {
    switch (type) {
        case BlockType::kMagma:
            return 12;
        case BlockType::kTimeCrystalBlock:
            return 10;
        default:
            return 0;
    }
}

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
    std::array<std::uint8_t, kChunkSize * kChunkSize> sky_light{};
    std::array<std::uint8_t, kChunkSize * kChunkSize> block_light{};
    std::array<std::uint8_t, kChunkSize * kChunkSize> explored{};
    std::array<std::uint8_t, kChunkSize * kChunkSize> water_level{};
    std::array<std::uint8_t, kChunkSize * kChunkSize> fg_paint{};
    std::array<std::uint8_t, kChunkSize * kChunkSize> bg_paint{};

    const Tile& At(int local_x, int local_y) const noexcept {
        return tiles[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    Tile& At(int local_x, int local_y) noexcept {
        return tiles[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t SkyLightAt(int local_x, int local_y) const noexcept {
        return sky_light[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& SkyLightAt(int local_x, int local_y) noexcept {
        return sky_light[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t BlockLightAt(int local_x, int local_y) const noexcept {
        return block_light[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& BlockLightAt(int local_x, int local_y) noexcept {
        return block_light[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t ExploredAt(int local_x, int local_y) const noexcept {
        return explored[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& ExploredAt(int local_x, int local_y) noexcept {
        return explored[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t WaterLevelAt(int local_x, int local_y) const noexcept {
        return water_level[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& WaterLevelAt(int local_x, int local_y) noexcept {
        return water_level[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t FgPaintAt(int local_x, int local_y) const noexcept {
        return fg_paint[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& FgPaintAt(int local_x, int local_y) noexcept {
        return fg_paint[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t BgPaintAt(int local_x, int local_y) const noexcept {
        return bg_paint[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }

    std::uint8_t& BgPaintAt(int local_x, int local_y) noexcept {
        return bg_paint[static_cast<std::size_t>(local_y * kChunkSize + local_x)];
    }
};

struct WorldConfig {
    int width = WorldCircumference(WorldSize::kTiny);
    int height = kDefaultWorldHeight;
    int sea_level = kDefaultSeaLevel;
    std::uint32_t seed = 1337;
    bool generate_terrain = true;
    bool fog_of_war = true;
    float terrain_roughness = 1.0F;
    float rainfall = 1.0F;
    float temperature_bias_c = 0.0F;
    float cave_density = 1.0F;
    float ore_richness = 1.0F;
    bool generate_sky_islands = true;
    bool spawn_time_crystals = true;
};

struct SpawnLocation {
    int x = 0;
    int y = 0;
};

class World {
public:
    void Initialize(const WorldConfig& config = {});

    const WorldConfig& Config() const noexcept;
    int Width() const noexcept;
    int Height() const noexcept;
    int SeaLevel() const noexcept;
    std::uint32_t Seed() const noexcept;
    int ChunkCountX() const noexcept;
    int ChunkCountY() const noexcept;
    bool FogOfWarEnabled() const noexcept;

    int WrapX(int x) const noexcept;
    int WrapChunkX(int cx) const noexcept;
    bool IsValidY(int y) const noexcept;
    bool IsValidChunkY(int cy) const noexcept;

    Tile GetTile(int x, int y) const noexcept;
    void SetForeground(int x, int y, BlockType type);
    void SetMidground(int x, int y, MidgroundType type);
    void SetBackwall(int x, int y, BlockType type);
    void SetTile(int x, int y, Tile tile);

    std::uint8_t GetWaterLevel(int x, int y) const noexcept;
    void SetWaterLevel(int x, int y, std::uint8_t level);

    std::uint8_t GetForegroundPaint(int x, int y) const noexcept;
    void SetForegroundPaint(int x, int y, std::uint8_t paint_id);
    std::uint8_t GetBackwallPaint(int x, int y) const noexcept;
    void SetBackwallPaint(int x, int y, std::uint8_t paint_id);

    int LandmarkX(int index) const noexcept;
    int MagmaHeightAt(int x) const noexcept;

    int GetStationLevel(int x, int y) const noexcept;
    void SetStationLevel(int x, int y, int level);

    bool CanMineBackwall(int x, int y) const noexcept;
    void PlaceSolidBlockWithBackwall(int x, int y, BlockType type);

    std::uint8_t GetSkyLight(int x, int y) const noexcept;
    std::uint8_t GetBlockLight(int x, int y) const noexcept;
    void SetTileLighting(int x, int y, std::uint8_t sky, std::uint8_t block);

    bool IsExplored(int x, int y) const noexcept;
    void RevealAround(int center_x, int center_y, int radius = 22);

    const Chunk* FindChunk(int chunk_x, int chunk_y) const noexcept;
    Chunk* FindMutableChunk(int chunk_x, int chunk_y) noexcept;
    Chunk& EnsureChunk(int chunk_x, int chunk_y);
    void EnsureRegionGenerated(int min_cx, int max_cx, int min_cy, int max_cy);

    int SurfaceHeightAt(int x) const noexcept;
    SpawnLocation FindDrySpawn() const noexcept;
    SpawnLocation PlaceSpawnPortal(SpawnLocation spawn);
    std::uint64_t Revision() const noexcept;

    const std::unordered_map<std::uint64_t, Chunk>& Chunks() const noexcept;
    const std::unordered_map<std::uint64_t, int>& StationLevels() const noexcept;
    void ResetForLoad(const WorldConfig& config);
    void ImportChunk(Chunk chunk);
    void SetStationLevels(const std::unordered_map<std::uint64_t, int>& levels);

private:
    static std::uint64_t PackChunkKey(int wrapped_cx, int cy) noexcept;

    WorldConfig config_{};
    int chunk_count_x_ = 0;
    int chunk_count_y_ = 0;
    std::uint64_t world_revision_ = 1;
    std::unordered_map<std::uint64_t, Chunk> chunks_;
    std::unordered_map<std::uint64_t, int> station_levels_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORLD_HPP_

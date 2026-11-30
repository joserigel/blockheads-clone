#ifndef BLOCKHEADS_SRC_ECOSYSTEM_HPP_
#define BLOCKHEADS_SRC_ECOSYSTEM_HPP_

#include "game_rules.hpp"
#include "inventory.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace blockheads {

enum class TreeSpecies : std::uint8_t {
    kPine = 0,
    kApple,
    kCherry,
    kMaple,
    kLime,
    kOrange,
    kMango,
    kCoffee,
    kCoconut,
    kCount,
};

struct TreeSpeciesInfo {
    const char* name = "Apple";
    float min_temp_c = -10.0F;
    float max_temp_c = 42.0F;
    ItemId fruit_item = ItemId::kApple;
    std::array<float, 3> canopy_rgb{0.20F, 0.62F, 0.24F};
    std::array<float, 3> trunk_rgb{0.48F, 0.30F, 0.16F};
};

const TreeSpeciesInfo& GetTreeSpeciesInfo(TreeSpecies species) noexcept;

struct PlantGenetics {
    float growth_rate = 1.0F;
    float max_size = 1.0F;
};

struct TreeInstance {
    int id = 0;
    int x = 0;
    int y = 0;
    TreeSpecies species = TreeSpecies::kApple;
    float growth = 1.0F;       // 0.0 sapling -> 1.0 mature
    float fruit_timer = 0.0F;  // Fruiting every 4 * kDayDurationSeconds
    int fruit_count = 0;
    PlantGenetics genetics{};
    bool alive = true;
};

enum class CropSpecies : std::uint8_t {
    kFlax = 0,
    kCarrot,
    kChilli,
    kSunflower,
    kKelp,
    kVines,
    kTomato,
    kCactus,
    kWheat,
    kCorn,
    kCount,
};

struct CropSpeciesInfo {
    const char* name = "Flax";
    float min_temp_c = 0.0F;
    float max_temp_c = 45.0F;
    ItemId harvest_item = ItemId::kFlax;
    bool emits_glow = false;
    bool requires_deep_water = false;
    bool requires_sand = false;
    std::array<float, 3> color_rgb{0.34F, 0.74F, 0.30F};
};

const CropSpeciesInfo& GetCropSpeciesInfo(CropSpecies species) noexcept;

struct CropInstance {
    int id = 0;
    int x = 0;
    int y = 0;
    CropSpecies species = CropSpecies::kFlax;
    float growth = 1.0F;
    bool mature = true;
    PlantGenetics genetics{};
    bool alive = true;
};

enum class TulipColor : std::uint8_t {
    kRed = 0,
    kYellow,
    kWhite,
    kBlue,
    kPurple,
    kCount,
};

std::array<float, 3> TulipColorRgb(TulipColor c) noexcept;

struct TulipGenetics {
    TulipColor primary = TulipColor::kRed;
    TulipColor secondary = TulipColor::kRed;
    bool is_hybrid = false;
};

struct TulipInstance {
    int id = 0;
    int x = 0;
    int y = 0;
    TulipGenetics genetics{};
    float growth = 1.0F;
    bool mature = true;
    bool alive = true;
};

enum class CreatureType : std::uint8_t {
    kDodo = 0,
    kDonkey,
    kUnicorn,
    kYak,
    kDropbear,
    kScorpion,
    kFish,
    kShark,
    kCaveTroll,
    kCount,
};

enum class DodoVariant : std::uint8_t {
    kNormal = 0,
    kDirt,
    kWood,
    kStone,
    kCopper,
    kTin,
    kIron,
    kGold,
    kPlatinum,
    kTitanium,
    kAmethyst,
    kSapphire,
    kEmerald,
    kRuby,
    kDiamond,
    kRainbow,
    kCount,
};

ItemId DodoEggDrop(DodoVariant variant) noexcept;

// 12-color Donkey/Unicorn breeding chain: 0..10 colors -> 11 = Rainbow.
inline constexpr int kEquineColorCount = 12;

struct CreatureInstance {
    int id = 0;
    CreatureType type = CreatureType::kDodo;
    float x = 0.0F;
    float y = 0.0F;
    float vx = 0.0F;
    int facing = 1;
    float hp = 20.0F;
    float max_hp = 20.0F;
    bool tamed = false;
    int tame_progress = 0;
    bool adult = true;
    DodoVariant dodo_variant = DodoVariant::kNormal;
    int equine_color = 0;  // 0..11, 11 = Rainbow tier
    bool shaved = false;
    float breed_cooldown = 0.0F;
    bool hostile = false;
    bool caged = false;
    bool alive = true;
};

const char* CreatureName(CreatureType type) noexcept;
ItemId TameFoodFor(CreatureType type) noexcept;
float MaxHealthForCreature(CreatureType type, float mob_difficulty = 1.0F) noexcept;

class EcosystemManager {
public:
    void Clear() noexcept;
    void PopulateInitial(const World& world,
                         SpawnLocation near_spawn,
                         const GameRules& rules);

    void Step(const World& world,
              const SkyState& sky,
              float dt,
              const GameRules& rules);

    bool PlantTree(const World& world,
                   int x,
                   int y,
                   TreeSpecies species,
                   PlantGenetics genetics = {},
                   float initial_growth = 0.05F);
    bool PlantCrop(const World& world,
                   int x,
                   int y,
                   CropSpecies species,
                   float initial_growth = 0.05F);
    bool PlantTulip(const World& world,
                    int x,
                    int y,
                    TulipGenetics genetics,
                    bool is_seed_cross_pollinate = false);
    bool HarvestAt(const World& world,
                   int x,
                   int y,
                   Inventory& out_inv,
                   PlantGenetics* out_seed_genetics = nullptr,
                   TulipGenetics* out_tulip_genetics = nullptr);

    int SpawnCreature(CreatureType type,
                      float x,
                      float y,
                      const GameRules& rules,
                      DodoVariant dodo_var = DodoVariant::kNormal,
                      int equine_color = 0);
    bool FeedCreature(int creature_id, ItemId food, Inventory& actor_inv);
    int BreedPair(int id_a, int id_b, const GameRules& rules);
    bool AttackCreature(int creature_id,
                        float damage,
                        Inventory& out_drops);
    bool ShaveYak(int creature_id, Inventory& actor_inv);
    bool ScoopAquaticCreature(int creature_id, Inventory& actor_inv);
    bool RideMountStep(int creature_id,
                       float dx,
                       float dy,
                       bool* out_has_infinite_jump = nullptr,
                       bool* out_no_fall_damage = nullptr) noexcept;

    int FindCreatureNear(const World& world,
                         float wx,
                         float wy,
                         float radius = 1.8F) const noexcept;
    const CreatureInstance* GetCreature(int id) const noexcept;
    CreatureInstance* GetMutableCreature(int id) noexcept;

    const std::vector<TreeInstance>& Trees() const noexcept;
    const std::vector<CropInstance>& Crops() const noexcept;
    const std::vector<TulipInstance>& Tulips() const noexcept;
    const std::vector<CreatureInstance>& Creatures() const noexcept;
    int NextEntityId() const noexcept;

    void RestoreState(std::vector<TreeInstance> trees,
                      std::vector<CropInstance> crops,
                      std::vector<TulipInstance> tulips,
                      std::vector<CreatureInstance> creatures,
                      int next_id);

private:
    bool HasCompostOrSoilForTree(const World& world, int x, int y) const noexcept;
    bool CanGrowCropAt(const World& world,
                       int x,
                       int y,
                       CropSpecies species,
                       bool& out_has_compost) const noexcept;

    std::vector<TreeInstance> trees_;
    std::vector<CropInstance> crops_;
    std::vector<TulipInstance> tulips_;
    std::vector<CreatureInstance> creatures_;
    int next_id_ = 1;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_ECOSYSTEM_HPP_

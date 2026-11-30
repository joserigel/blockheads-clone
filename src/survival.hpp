#ifndef BLOCKHEADS_SRC_SURVIVAL_HPP_
#define BLOCKHEADS_SRC_SURVIVAL_HPP_

#include "inventory.hpp"

#include <cstdint>

namespace blockheads {

inline constexpr float kMeditationDurationSec = 900.0F;
inline constexpr float kPortalRegenDurationSec = 600.0F;
inline constexpr float kDeathBarDurationSec = 8.0F;

enum class RestMode : std::uint8_t {
    kAwake = 0,
    kSleepingFloor,
    kSleepingWoodenBed,
    kSleepingSoftBed,
    kSleepingGoldenBed,
    kMeditating,
};

enum class LifeState : std::uint8_t {
    kAlive = 0,
    kDying,
    kRegenerating,
};

struct SurvivalStats {
    float health = 100.0F;
    float happiness = 100.0F;
    float hunger = 100.0F;
    float energy = 100.0F;
    float golden_energy = 0.0F;
    float environment = 100.0F;
    float air = 100.0F;
    float death_bar = 0.0F;
    float meditation_progress = 0.0F;
    float regen_progress = 0.0F;
    float chilli_warmth_timer = 0.0F;
    RestMode rest_mode = RestMode::kAwake;
    LifeState life_state = LifeState::kAlive;
};

struct SurvivalContext {
    bool is_working = false;
    bool is_moving = false;
    bool submerged = false;
    bool in_space = false;
    bool sheltered = false;
    float ambient_light = 1.0F;
    bool is_night = false;
    bool near_heat = false;
    float clothing_warmth = 0.0F;
    float ambient_temp_c = 20.0F;
    bool is_wet = false;
    bool has_fullness_artifact = false;
    bool has_speed_artifact = false;
    bool has_move_artifact = false;
    bool has_happiness_artifact = false;
    bool infinite_health = false;
    bool hunger_enabled = true;
    bool happiness_enabled = true;
    float chilli_warmth_bonus_c = 0.0F;
};

struct SurvivalStepResult {
    bool meditation_completed = false;
    bool just_died = false;
    bool just_regenerated = false;
};

float SleepMultiplier(RestMode mode) noexcept;
float WorkSpeedMultiplier(const SurvivalStats& stats,
                          bool has_speed_artifact = false) noexcept;
const char* StatusText(const SurvivalStats& stats) noexcept;

SurvivalStepResult UpdateSurvival(SurvivalStats& stats,
                                  const SurvivalContext& ctx,
                                  float dt) noexcept;

bool EatFoodItem(SurvivalStats& stats, ItemId food_id) noexcept;

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_SURVIVAL_HPP_

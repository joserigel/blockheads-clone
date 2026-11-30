#include "survival.hpp"

#include <algorithm>

namespace blockheads {

float SleepMultiplier(RestMode mode) noexcept {
    switch (mode) {
        case RestMode::kSleepingFloor:
            return 1.0F;
        case RestMode::kSleepingWoodenBed:
            return 2.0F;
        case RestMode::kSleepingSoftBed:
            return 5.0F;
        case RestMode::kSleepingGoldenBed:
            return 25.0F;
        default:
            return 1.0F;
    }
}

float WorkSpeedMultiplier(const SurvivalStats& stats,
                          bool has_speed_artifact) noexcept {
    if (stats.life_state != LifeState::kAlive) {
        return 0.0F;
    }
    const float artifact_mult = has_speed_artifact ? 2.0F : 1.0F;
    if (stats.energy <= 1.0F && stats.golden_energy <= 0.0F) {
        return 0.25F * artifact_mult;
    }
    return (0.50F + 0.65F * std::clamp(stats.happiness / 100.0F, 0.0F, 1.0F)) *
           artifact_mult;
}

const char* StatusText(const SurvivalStats& stats) noexcept {
    if (stats.life_state == LifeState::kDying) {
        return "DYING!";
    }
    if (stats.life_state == LifeState::kRegenerating) {
        return "Regenerating...";
    }
    switch (stats.rest_mode) {
        case RestMode::kSleepingFloor:
            return "Sleeping (1x)";
        case RestMode::kSleepingWoodenBed:
            return "Sleeping (2x)";
        case RestMode::kSleepingSoftBed:
            return "Sleeping (5x)";
        case RestMode::kSleepingGoldenBed:
            return "Sleeping (25x)";
        case RestMode::kMeditating:
            return "Meditating...";
        case RestMode::kAwake:
            break;
    }
    if (stats.hunger <= 5.0F) {
        return "Starving!";
    }
    if (stats.energy <= 5.0F && stats.golden_energy <= 0.0F) {
        return "TOO TIRED TO WORK";
    }
    if (stats.happiness >= 80.0F) {
        return "Very happy!";
    }
    if (stats.happiness >= 45.0F) {
        return "Doing okay";
    }
    return "Unhappy";
}

SurvivalStepResult UpdateSurvival(SurvivalStats& stats,
                                  const SurvivalContext& ctx,
                                  float dt) noexcept {
    SurvivalStepResult result;
    if (dt <= 0.0F) {
        return result;
    }

    if (stats.life_state == LifeState::kRegenerating) {
        stats.regen_progress =
            std::min(1.0F, stats.regen_progress + dt / kPortalRegenDurationSec);
        if (stats.regen_progress >= 1.0F) {
            stats.life_state = LifeState::kAlive;
            stats.health = 100.0F;
            stats.hunger = 80.0F;
            stats.energy = 80.0F;
            stats.environment = 85.0F;
            stats.air = 100.0F;
            stats.death_bar = 0.0F;
            stats.regen_progress = 0.0F;
            stats.rest_mode = RestMode::kAwake;
            result.just_regenerated = true;
        }
        return result;
    }

    if (stats.life_state == LifeState::kDying) {
        stats.rest_mode = RestMode::kAwake;
        stats.death_bar =
            std::min(1.0F, stats.death_bar + dt / kDeathBarDurationSec);
        if (stats.death_bar >= 1.0F) {
            stats.life_state = LifeState::kRegenerating;
            stats.regen_progress = 0.0F;
            result.just_died = true;
        }
        return result;
    }

    if (stats.chilli_warmth_timer > 0.0F) {
        stats.chilli_warmth_timer = std::max(0.0F, stats.chilli_warmth_timer - dt);
    }

    // Air bar (underwater or space).
    if (ctx.submerged || ctx.in_space) {
        stats.air = std::max(0.0F, stats.air - 7.5F * dt);
        if (stats.air <= 0.0F && !ctx.infinite_health) {
            stats.health = std::max(0.0F, stats.health - 12.0F * dt);
        }
    } else {
        stats.air = std::min(100.0F, stats.air + 30.0F * dt);
    }

    // Rest vs active energy/hunger updates.
    if (stats.rest_mode == RestMode::kMeditating) {
        // Meditation freezes Hunger & Energy drain and boosts Environment.
        stats.environment = std::min(100.0F, stats.environment + 2.5F * dt);
        stats.meditation_progress += dt / kMeditationDurationSec;
        if (stats.meditation_progress >= 1.0F) {
            stats.meditation_progress -= 1.0F;
            result.meditation_completed = true;
        }
    } else if (stats.rest_mode != RestMode::kAwake) {
        // Sleeping in bed or on floor recovers energy at 1x/2x/5x/25x.
        if (ctx.has_fullness_artifact || !ctx.hunger_enabled) {
            stats.hunger = std::min(100.0F, stats.hunger + 5.0F * dt);
        } else {
            const float hunger_drain = 0.025F;
            stats.hunger = std::max(0.0F, stats.hunger - hunger_drain * dt);
        }

        const float recovery_rate = 1.1F * SleepMultiplier(stats.rest_mode);
        float gained = recovery_rate * dt;
        if (stats.energy < 100.0F) {
            const float needed = 100.0F - stats.energy;
            const float to_energy = std::min(needed, gained);
            stats.energy += to_energy;
            gained -= to_energy;
        }
        if (gained > 0.0F && stats.rest_mode != RestMode::kSleepingFloor) {
            stats.golden_energy =
                std::min(100.0F, stats.golden_energy + gained * 0.65F);
        }
    } else {
        // Awake: continuous hunger drain + activity energy drain.
        if (ctx.has_fullness_artifact || !ctx.hunger_enabled) {
            stats.hunger = std::min(100.0F, stats.hunger + 5.0F * dt);
        } else {
            const float hunger_rate = ctx.is_working ? 0.14F : 0.06F;
            stats.hunger = std::max(0.0F, stats.hunger - hunger_rate * dt);
        }

        float energy_rate = 0.04F;
        if (ctx.is_working) {
            energy_rate = 0.45F;
        } else if (ctx.is_moving) {
            energy_rate = 0.18F;
        }
        float drain = energy_rate * dt;
        if (stats.golden_energy > 0.0F) {
            const float used_gold = std::min(stats.golden_energy, drain);
            stats.golden_energy -= used_gold;
            drain -= used_gold;
        }
        if (drain > 0.0F) {
            stats.energy = std::max(0.0F, stats.energy - drain);
        }
    }

    // Environment comfort (lighting, shelter, temperature, wetness, warmth).
    float env_target = 58.0F + 28.0F * std::clamp(ctx.ambient_light, 0.0F, 1.0F);
    if (ctx.sheltered) {
        env_target += 18.0F;
    }
    if (ctx.near_heat) {
        env_target += 14.0F;
    }
    if (ctx.is_night && !ctx.sheltered && !ctx.near_heat) {
        env_target -= std::max(0.0F, 24.0F - ctx.clothing_warmth * 24.0F);
    }

    // Extreme cold & heat stress modulated by clothing warmth and shelter/heat.
    float effective_temp =
        ctx.ambient_temp_c + ctx.clothing_warmth * 14.0F +
        (stats.chilli_warmth_timer > 0.0F ? 10.0F : 0.0F) +
        ctx.chilli_warmth_bonus_c;
    if (ctx.near_heat) {
        effective_temp = std::max(effective_temp, 20.0F);
    }
    if (ctx.is_wet && !ctx.sheltered) {
        effective_temp -= 7.0F;
        env_target -= 8.0F;
    }
    if (effective_temp < 6.0F) {
        const float cold_penalty = std::min(42.0F, (6.0F - effective_temp) * 1.4F);
        env_target -= cold_penalty;
        if (effective_temp < -10.0F && !ctx.infinite_health) {
            stats.health = std::max(
                0.0F, stats.health - (std::abs(effective_temp + 10.0F) * 0.12F) * dt);
        }
    } else if (ctx.ambient_temp_c > 42.0F) {
        const float heat_penalty =
            std::min(40.0F, (ctx.ambient_temp_c - 42.0F) * 1.2F);
        env_target -= heat_penalty;
        if (ctx.ambient_temp_c > 52.0F && !ctx.infinite_health) {
            stats.health = std::max(
                0.0F, stats.health - ((ctx.ambient_temp_c - 52.0F) * 0.18F) * dt);
        }
    }

    if (ctx.has_happiness_artifact) {
        env_target = std::max(env_target, 96.0F);
    }
    env_target = std::clamp(env_target, 5.0F, 100.0F);
    const float env_step = std::clamp((env_target - stats.environment) * 0.25F * dt,
                                      -6.0F * dt,
                                      6.0F * dt);
    stats.environment = std::clamp(stats.environment + env_step, 0.0F, 100.0F);

    // Starvation health loss.
    if (stats.hunger <= 0.0F && ctx.hunger_enabled && !ctx.infinite_health) {
        stats.health = std::max(0.0F, stats.health - 2.5F * dt);
    }

    if (ctx.infinite_health) {
        stats.health = 100.0F;
    }

    // Happiness tracks average of Hunger, Energy, and Environment, capped by Health.
    const float effective_energy =
        std::min(100.0F, stats.energy + stats.golden_energy * 0.5F);
    float target_happiness = std::min(
        stats.health,
        (stats.hunger + effective_energy + stats.environment) / 3.0F);
    if (ctx.has_happiness_artifact || !ctx.happiness_enabled) {
        target_happiness = std::min(stats.health, 100.0F);
    }
    const float hap_delta = target_happiness - stats.happiness;
    stats.happiness = std::clamp(
        stats.happiness + std::clamp(hap_delta * 0.5F * dt, -10.0F * dt, 10.0F * dt),
        0.0F,
        100.0F);
    if (!ctx.happiness_enabled) {
        stats.happiness = 100.0F;
    }

    if (stats.health <= 0.0F && !ctx.infinite_health) {
        stats.health = 0.0F;
        stats.life_state = LifeState::kDying;
        stats.death_bar = 0.0F;
        stats.rest_mode = RestMode::kAwake;
    }
    return result;
}

bool EatFoodItem(SurvivalStats& stats, ItemId food_id) noexcept {
    const ItemInfo& info = GetItemInfo(food_id);
    if (!info.is_food) {
        return false;
    }
    stats.hunger = std::min(100.0F, stats.hunger + info.hunger_restore);
    stats.health = std::min(100.0F, stats.health + info.health_restore);
    stats.air = std::min(100.0F, stats.air + info.air_restore);
    if (food_id == ItemId::kChilli) {
        stats.chilli_warmth_timer = 60.0F;
    }
    if (stats.life_state == LifeState::kDying && stats.health > 0.0F) {
        stats.life_state = LifeState::kAlive;
        stats.death_bar = 0.0F;
    }
    return true;
}

}  // namespace blockheads

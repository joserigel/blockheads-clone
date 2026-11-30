#ifndef BLOCKHEADS_SRC_GAME_RULES_HPP_
#define BLOCKHEADS_SRC_GAME_RULES_HPP_

#include "world.hpp"

#include <cstdint>

namespace blockheads {

enum class GameMode : std::uint8_t {
    kNormal = 0,
    kCustom = 1,
    kExpert = 2,
};

struct GameRules {
    GameMode mode = GameMode::kNormal;
    bool infinite_health = false;
    bool death_drops_items = true;
    bool hunger_enabled = true;
    bool happiness_enabled = true;
    bool tool_decay_enabled = true;
    float mob_difficulty = 1.0F;
    bool day_night_cycle = true;
    bool free_trade_portal = false;
    bool allow_meditation = true;
    bool allow_portal_chests = true;
    bool empty_handed_start = false;
    int ore_tool_yield_multiplier = 3;
    bool trade_portal_requires_diamond_portal = false;

    static GameRules Normal() noexcept;
    static GameRules Expert() noexcept;
    static GameRules CustomFreeTrade() noexcept;
};

const char* GameModeName(GameMode mode) noexcept;
void ApplyRulesToWorldConfig(const GameRules& rules,
                             WorldConfig& config) noexcept;

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_GAME_RULES_HPP_

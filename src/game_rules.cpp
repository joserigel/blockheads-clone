#include "game_rules.hpp"

namespace blockheads {

GameRules GameRules::Normal() noexcept {
    GameRules r;
    r.mode = GameMode::kNormal;
    return r;
}

GameRules GameRules::Expert() noexcept {
    GameRules r;
    r.mode = GameMode::kExpert;
    r.mob_difficulty = 2.0F;
    r.allow_meditation = false;
    r.allow_portal_chests = false;
    r.empty_handed_start = true;
    r.ore_tool_yield_multiplier = 2;
    r.trade_portal_requires_diamond_portal = true;
    return r;
}

GameRules GameRules::CustomFreeTrade() noexcept {
    GameRules r;
    r.mode = GameMode::kCustom;
    r.free_trade_portal = true;
    r.allow_portal_chests = false;
    return r;
}

const char* GameModeName(GameMode mode) noexcept {
    switch (mode) {
        case GameMode::kNormal:
            return "Normal";
        case GameMode::kCustom:
            return "Custom";
        case GameMode::kExpert:
            return "Expert";
    }
    return "Normal";
}

void ApplyRulesToWorldConfig(const GameRules& rules,
                             WorldConfig& config) noexcept {
    config.spawn_time_crystals = !rules.free_trade_portal;
}

}  // namespace blockheads

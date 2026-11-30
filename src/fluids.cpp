#include "fluids.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

bool CanAcceptWater(const World& world, int x, int y) noexcept {
    if (!world.IsValidY(y)) {
        return false;
    }
    const BlockType fg = world.GetTile(x, y).foreground;
    return fg == BlockType::kAir || fg == BlockType::kWater;
}

void DislodgeFragileLightIfWet(World& world,
                               int x,
                               int y,
                               FluidStepStats& stats) {
    const Tile tile = world.GetTile(x, y);
    if (tile.midground == MidgroundType::kTorch ||
        tile.midground == MidgroundType::kOilLantern ||
        tile.midground == MidgroundType::kLadder) {
        world.SetMidground(x, y, MidgroundType::kNone);
        ++stats.dislodged_lights;
    }
}

float ComputeLocalFluidTempC(const World& world,
                             int wx,
                             int wy,
                             float ambient_temp_c) noexcept {
    float temp = ambient_temp_c;
    for (int dy = -4; dy <= 4; ++dy) {
        const int ty = wy + dy;
        if (!world.IsValidY(ty)) {
            continue;
        }
        for (int dx = -4; dx <= 4; ++dx) {
            if (dx * dx + dy * dy > 16) {
                continue;
            }
            const Tile n = world.GetTile(wx + dx, ty);
            if (n.foreground == BlockType::kMagma ||
                n.midground == MidgroundType::kCampfire ||
                n.midground == MidgroundType::kFurnace ||
                n.midground == MidgroundType::kKiln) {
                temp = std::max(temp, 24.0F);
            } else if (n.midground == MidgroundType::kTorch ||
                       n.midground == MidgroundType::kOilLantern ||
                       n.midground == MidgroundType::kSteelLantern) {
                temp = std::max(temp, 14.0F);
            } else if (n.midground == MidgroundType::kIceTorch) {
                temp = std::min(temp, -10.0F);
            }
        }
    }
    return temp;
}

}  // namespace

FluidStepStats StepFluidsRegion(World& world,
                                int min_x,
                                int max_x,
                                int min_y,
                                int max_y,
                                float ambient_temp_c,
                                bool allow_phase_change,
                                int step_parity) {
    FluidStepStats stats{};
    if (world.Width() <= 0 || world.Height() <= 0 || min_x > max_x) {
        return stats;
    }

    const int clamped_min_y = std::max(0, min_y);
    const int clamped_max_y = std::min(world.Height() - 1, max_y);
    if (clamped_min_y > clamped_max_y) {
        return stats;
    }

    const std::array<std::array<int, 2>, 4> kDirs = {
        {{0, -1}, {-1, 0}, {1, 0}, {0, 1}}};

    // Pass 1: Dislodge fragile lights and handle Water + Magma reactions.
    for (int y = clamped_min_y; y <= clamped_max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const std::uint8_t level = world.GetWaterLevel(x, y);
            if (level == 0U) {
                continue;
            }
            DislodgeFragileLightIfWet(world, x, y, stats);

            for (const auto& dir : kDirs) {
                const int nx = x + dir[0];
                const int ny = y + dir[1];
                if (!world.IsValidY(ny)) {
                    continue;
                }
                if (world.GetTile(nx, ny).foreground == BlockType::kMagma) {
                    if (level == 8U) {
                        world.SetForeground(nx, ny, BlockType::kBasalt);
                        world.SetWaterLevel(x, y, 0U);
                        ++stats.basalt_formed;
                    } else {
                        world.SetWaterLevel(x, y, 0U);
                        ++stats.boiled_water;
                    }
                    break;
                }
            }
        }
    }

    // Pass 2: Volume-conserving downward gravity flow (bottom-to-top).
    for (int y = clamped_min_y + 1; y <= clamped_max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const std::uint8_t cur = world.GetWaterLevel(x, y);
            if (cur == 0U || !CanAcceptWater(world, x, y - 1)) {
                continue;
            }
            const std::uint8_t below = world.GetWaterLevel(x, y - 1);
            if (below >= 8U) {
                continue;
            }
            const std::uint8_t transfer =
                std::min<std::uint8_t>(cur, static_cast<std::uint8_t>(8U - below));
            if (transfer == 0U) {
                continue;
            }
            world.SetWaterLevel(x, y - 1, static_cast<std::uint8_t>(below + transfer));
            world.SetWaterLevel(x, y, static_cast<std::uint8_t>(cur - transfer));
            DislodgeFragileLightIfWet(world, x, y - 1, stats);
            ++stats.moved_tiles;
        }
    }

    // Pass 3: Volume-conserving lateral equalization across open air/water.
    const bool reverse_x = (step_parity & 1) != 0;
    for (int y = clamped_min_y; y <= clamped_max_y; ++y) {
        for (int i = 0; i <= (max_x - min_x); ++i) {
            const int x = reverse_x ? (max_x - i) : (min_x + i);
            std::uint8_t cur = world.GetWaterLevel(x, y);
            if (cur == 0U) {
                continue;
            }
            // Don't spread horizontally while still unsupported above an open space.
            if (CanAcceptWater(world, x, y - 1) && world.GetWaterLevel(x, y - 1) < 8U) {
                continue;
            }

            const std::array<int, 2> x_dirs =
                reverse_x ? std::array<int, 2>{1, -1} : std::array<int, 2>{-1, 1};
            for (const int dx : x_dirs) {
                cur = world.GetWaterLevel(x, y);
                if (cur == 0U) {
                    break;
                }
                const int nx = x + dx;
                if (!CanAcceptWater(world, nx, y)) {
                    continue;
                }
                const std::uint8_t nb = world.GetWaterLevel(nx, y);
                const bool nb_has_drop =
                    CanAcceptWater(world, nx, y - 1) && world.GetWaterLevel(nx, y - 1) < 8U;
                const bool should_spill_thin = (cur == 1U && nb == 0U && nb_has_drop);
                bool downhill_slope = false;
                if (cur >= 2U && cur == static_cast<std::uint8_t>(nb + 1U) &&
                    CanAcceptWater(world, nx + dx, y)) {
                    const std::uint8_t next_nb = world.GetWaterLevel(nx + dx, y);
                    const bool next_drop = CanAcceptWater(world, nx + dx, y - 1) &&
                                           world.GetWaterLevel(nx + dx, y - 1) < 8U;
                    downhill_slope = (next_nb < nb) || next_drop;
                }
                if (cur >= static_cast<std::uint8_t>(nb + 2U) || should_spill_thin ||
                    downhill_slope) {
                    const std::uint8_t diff = static_cast<std::uint8_t>(cur - nb);
                    const std::uint8_t give =
                        (should_spill_thin || downhill_slope)
                            ? 1U
                            : static_cast<std::uint8_t>(diff / 2U);
                    if (give > 0U) {
                        world.SetWaterLevel(nx, y, static_cast<std::uint8_t>(nb + give));
                        world.SetWaterLevel(x, y, static_cast<std::uint8_t>(cur - give));
                        DislodgeFragileLightIfWet(world, nx, y, stats);
                        ++stats.moved_tiles;
                    }
                }
            }
        }
    }

    // Pass 4: Freezing (Water -> Ice) and melting (Ice -> Water) near freezing point
    // or near warm/cold light & heat fixtures.
    if (allow_phase_change) {
        constexpr int kMaxPhaseChangesPerStep = 8;
        for (int y = clamped_max_y;
             y >= clamped_min_y && stats.phase_changed < kMaxPhaseChangesPerStep;
             --y) {
            for (int x = min_x;
                 x <= max_x && stats.phase_changed < kMaxPhaseChangesPerStep;
                 ++x) {
                const Tile tile = world.GetTile(x, y);
                if (tile.foreground != BlockType::kWater &&
                    tile.foreground != BlockType::kIce) {
                    continue;
                }
                const bool exposed_above =
                    world.IsValidY(y + 1) &&
                    world.GetTile(x, y + 1).foreground == BlockType::kAir;
                const float local_temp =
                    ComputeLocalFluidTempC(world, x, y, ambient_temp_c);
                const bool heat_melt = (local_temp >= 8.0F && ambient_temp_c < 4.0F);
                if (!exposed_above && !heat_melt) {
                    continue;
                }
                if (local_temp <= -2.0F && tile.foreground == BlockType::kWater &&
                    world.GetWaterLevel(x, y) == 8U) {
                    world.SetForeground(x, y, BlockType::kIce);
                    ++stats.phase_changed;
                } else if (local_temp >= 4.0F && tile.foreground == BlockType::kIce) {
                    world.SetForeground(x, y, BlockType::kWater);
                    ++stats.phase_changed;
                }
            }
        }
    }

    return stats;
}

}  // namespace blockheads

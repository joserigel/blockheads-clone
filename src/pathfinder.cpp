#include "pathfinder.hpp"

#include "electricity.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <queue>
#include <unordered_map>
#include <vector>

namespace blockheads {

namespace {

std::uint64_t PackPos(int x, int y) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(y));
}

struct OpenNode {
    GridPos pos{};
    float f_score = 0.0F;
};

struct OpenNodeCompare {
    bool operator()(const OpenNode& a, const OpenNode& b) const noexcept {
        return a.f_score > b.f_score;
    }
};

struct Neighbor {
    GridPos pos{};
    float cost = 1.0F;
};

void CollectNeighbors(const World& world,
                      GridPos current,
                      const TraversalCapabilities& caps,
                      std::vector<Neighbor>& out) {
    out.clear();
    const int x = current.x;
    const int y = current.y;
    const Tile cur_feet = world.GetTile(x, y);

    for (const int dir : {-1, 1}) {
        const int nx = world.WrapX(x + dir);
        const Tile nb_feet = world.GetTile(nx, y);

        // 1. Flat horizontal walk, Boat water skim, Rail glide, or Jetpack flight.
        if (IsStandableOrClimbable(world, nx, y, caps)) {
            float cost = 1.0F;
            if (cur_feet.midground == MidgroundType::kRail &&
                nb_feet.midground == MidgroundType::kRail) {
                cost = caps.has_rail_vehicle ? 0.35F : 0.75F;
            } else if (caps.has_boat &&
                       nb_feet.foreground == BlockType::kWater) {
                cost = 0.55F;
            } else if (caps.has_jetpack) {
                cost = 0.85F;
            }
            out.push_back(Neighbor{GridPos{nx, y}, cost});
        }

        // 2. Stairs / Auto-step UP 1 block (or Rail incline).
        if (world.IsValidY(y + 2) &&
            !IsSolidOpaque(world.GetTile(x, y + 2).foreground) &&
            (IsSolidOpaque(nb_feet.foreground) ||
             nb_feet.midground == MidgroundType::kStairs ||
             cur_feet.midground == MidgroundType::kStairs ||
             world.GetTile(nx, y + 1).midground == MidgroundType::kStairs) &&
            IsStandableOrClimbable(world, nx, y + 1, caps)) {
            const float step_cost =
                (world.GetTile(nx, y + 1).midground == MidgroundType::kStairs)
                    ? 0.90F
                    : 1.35F;
            out.push_back(Neighbor{GridPos{nx, y + 1}, step_cost});
        }

        // 3. Step or drop DOWN 1..3 blocks into open column nx.
        if (world.IsValidY(y + 1) &&
            !IsSolidOpaque(nb_feet.foreground) &&
            !IsSolidOpaque(world.GetTile(nx, y + 1).foreground)) {
            for (int drop = 1; drop <= 3; ++drop) {
                const int ny = y - drop;
                if (!world.IsValidY(ny)) {
                    break;
                }
                if (IsSolidOpaque(world.GetTile(nx, ny).foreground)) {
                    break;
                }
                if (IsStandableOrClimbable(world, nx, ny, caps)) {
                    out.push_back(Neighbor{GridPos{nx, ny},
                                           1.0F + 0.35F * static_cast<float>(drop)});
                    break;
                }
            }
        }
    }

    // 4. Vertical climb / Elevator / Jetpack UP.
    if (IsStandableOrClimbable(world, x, y + 1, caps)) {
        const Tile up_tile = world.GetTile(x, y + 1);
        const bool is_powered_elev =
            (cur_feet.midground == MidgroundType::kElevatorShaft ||
             up_tile.midground == MidgroundType::kElevatorShaft) &&
            caps.power != nullptr &&
            (caps.power->IsTilePowered(world, x, y) ||
             caps.power->IsTilePowered(world, x, y + 1));
        const bool is_climbable_struct =
            IsClimbableMidground(cur_feet.midground) ||
            IsClimbableMidground(up_tile.midground);
        const bool has_backwall =
            (cur_feet.backwall != BlockType::kAir ||
             up_tile.backwall != BlockType::kAir);
        if (is_powered_elev) {
            out.push_back(Neighbor{GridPos{x, y + 1}, 0.25F});
        } else if (is_climbable_struct) {
            out.push_back(Neighbor{GridPos{x, y + 1}, 0.85F});
        } else if (caps.has_jetpack) {
            out.push_back(Neighbor{GridPos{x, y + 1}, 0.75F});
        } else if (has_backwall) {
            out.push_back(Neighbor{GridPos{x, y + 1}, 1.60F});
        }
    }

    // 5. Vertical climb / Elevator / Jetpack DOWN.
    if (IsStandableOrClimbable(world, x, y - 1, caps)) {
        const Tile down_tile = world.GetTile(x, y - 1);
        const bool is_powered_elev =
            (cur_feet.midground == MidgroundType::kElevatorShaft ||
             down_tile.midground == MidgroundType::kElevatorShaft) &&
            caps.power != nullptr &&
            (caps.power->IsTilePowered(world, x, y) ||
             caps.power->IsTilePowered(world, x, y - 1));
        const bool is_climbable_struct =
            IsClimbableMidground(cur_feet.midground) ||
            IsClimbableMidground(down_tile.midground);
        const bool has_backwall =
            (cur_feet.backwall != BlockType::kAir ||
             down_tile.backwall != BlockType::kAir);
        if (is_powered_elev) {
            out.push_back(Neighbor{GridPos{x, y - 1}, 0.25F});
        } else if (is_climbable_struct) {
            out.push_back(Neighbor{GridPos{x, y - 1}, 0.85F});
        } else if (caps.has_jetpack) {
            out.push_back(Neighbor{GridPos{x, y - 1}, 0.75F});
        } else if (has_backwall) {
            out.push_back(Neighbor{GridPos{x, y - 1}, 1.50F});
        }
    }
}

template <typename IsGoalFn, typename HeuristicFn>
PathResult RunAStar(const World& world,
                    GridPos start,
                    int max_expansions,
                    const TraversalCapabilities& caps,
                    IsGoalFn&& is_goal,
                    HeuristicFn&& heuristic) {
    PathResult result;
    if (world.Width() <= 0 || !world.IsValidY(start.y) ||
        !world.IsValidY(start.y + 1)) {
        return result;
    }

    start.x = world.WrapX(start.x);
    if (is_goal(start)) {
        result.found = true;
        return result;
    }

    std::priority_queue<OpenNode, std::vector<OpenNode>, OpenNodeCompare> open;
    std::unordered_map<std::uint64_t, float> g_score;
    std::unordered_map<std::uint64_t, GridPos> came_from;
    std::vector<Neighbor> neighbors;
    neighbors.reserve(8);

    const std::uint64_t start_key = PackPos(start.x, start.y);
    g_score[start_key] = 0.0F;
    open.push(OpenNode{start, heuristic(start)});

    int expansions = 0;
    while (!open.empty() && expansions < max_expansions) {
        const OpenNode current_node = open.top();
        open.pop();

        const std::uint64_t current_key =
            PackPos(current_node.pos.x, current_node.pos.y);
        const auto g_it = g_score.find(current_key);
        if (g_it == g_score.end()) {
            continue;
        }
        const float current_g = g_it->second;
        if (current_node.f_score > current_g + heuristic(current_node.pos) + 1e-3F) {
            continue;
        }

        if (is_goal(current_node.pos)) {
            result.found = true;
            GridPos cursor = current_node.pos;
            while (cursor != start) {
                result.steps.push_back(cursor);
                cursor = came_from.at(PackPos(cursor.x, cursor.y));
            }
            std::reverse(result.steps.begin(), result.steps.end());
            return result;
        }

        ++expansions;
        CollectNeighbors(world, current_node.pos, caps, neighbors);
        for (const Neighbor& next : neighbors) {
            const float tentative_g = current_g + next.cost;
            const std::uint64_t next_key = PackPos(next.pos.x, next.pos.y);
            const auto existing = g_score.find(next_key);
            if (existing == g_score.end() || tentative_g < existing->second) {
                g_score[next_key] = tentative_g;
                came_from[next_key] = current_node.pos;
                open.push(OpenNode{next.pos, tentative_g + heuristic(next.pos)});
            }
        }
    }

    return result;
}

}  // namespace

int WrappedDeltaX(int from_x, int to_x, int world_width) noexcept {
    if (world_width <= 0) {
        return 0;
    }
    int delta = (to_x - from_x) % world_width;
    if (delta > world_width / 2) {
        delta -= world_width;
    } else if (delta < -world_width / 2) {
        delta += world_width;
    }
    return delta;
}

bool IsStandableOrClimbable(const World& world,
                            int x,
                            int y,
                            const TraversalCapabilities& caps) noexcept {
    if (!world.IsValidY(y) || !world.IsValidY(y + 1)) {
        return false;
    }
    const Tile feet = world.GetTile(x, y);
    const Tile head = world.GetTile(x, y + 1);
    if (IsSolidOpaque(feet.foreground) || IsSolidOpaque(head.foreground)) {
        return false;
    }
    if (caps.has_jetpack) {
        return true;
    }
    if (caps.has_boat && feet.foreground == BlockType::kWater &&
        !IsSolidOpaque(head.foreground)) {
        return true;
    }
    if (IsClimbableMidground(feet.midground) ||
        IsClimbableMidground(head.midground) ||
        feet.midground == MidgroundType::kRail ||
        feet.midground == MidgroundType::kTrainStation) {
        return true;
    }
    if (y > 0) {
        const Tile below = world.GetTile(x, y - 1);
        if (IsSolidOpaque(below.foreground) ||
            below.midground == MidgroundType::kTrapdoor ||
            below.midground == MidgroundType::kStairs) {
            return true;
        }
    }
    return feet.backwall != BlockType::kAir || head.backwall != BlockType::kAir;
}

bool IsWithinActionReach(const World& world,
                         GridPos feet,
                         GridPos target,
                         bool avoid_overlap_for_place) noexcept {
    const int dx = std::abs(WrappedDeltaX(feet.x, target.x, world.Width()));
    if (dx > 2 || target.y < feet.y - 1 || target.y > feet.y + 2) {
        return false;
    }
    if (avoid_overlap_for_place) {
        const int wx = world.WrapX(feet.x);
        const int tx = world.WrapX(target.x);
        if (tx == wx && (target.y == feet.y || target.y == feet.y + 1)) {
            return false;
        }
    }
    return true;
}

PathResult FindPath(const World& world,
                    GridPos start,
                    GridPos goal,
                    int max_expansions,
                    const TraversalCapabilities& caps) {
    goal.x = world.WrapX(goal.x);
    if (!IsStandableOrClimbable(world, goal.x, goal.y, caps)) {
        return PathResult{};
    }
    return RunAStar(
        world,
        start,
        max_expansions,
        caps,
        [&](GridPos pos) { return pos == goal; },
        [&](GridPos pos) {
            return static_cast<float>(
                std::abs(WrappedDeltaX(pos.x, goal.x, world.Width())) +
                std::abs(pos.y - goal.y));
        });
}

PathResult FindPathToInteract(const World& world,
                              GridPos start,
                              GridPos target,
                              bool avoid_overlap_for_place,
                              int max_expansions,
                              const TraversalCapabilities& caps) {
    target.x = world.WrapX(target.x);
    if (!world.IsValidY(target.y)) {
        return PathResult{};
    }
    return RunAStar(
        world,
        start,
        max_expansions,
        caps,
        [&](GridPos pos) {
            return IsWithinActionReach(
                world, pos, target, avoid_overlap_for_place);
        },
        [&](GridPos pos) {
            const int dx =
                std::abs(WrappedDeltaX(pos.x, target.x, world.Width()));
            const int dy_low = std::max(0, (target.y - 2) - pos.y);
            const int dy_high = std::max(0, pos.y - (target.y + 1));
            return static_cast<float>(std::max(0, dx - 2) + dy_low + dy_high);
        });
}

}  // namespace blockheads

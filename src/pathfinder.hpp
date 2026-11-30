#ifndef BLOCKHEADS_SRC_PATHFINDER_HPP_
#define BLOCKHEADS_SRC_PATHFINDER_HPP_

#include "world.hpp"

#include <vector>

namespace blockheads {

struct GridPos {
    int x = 0;
    int y = 0;

    bool operator==(const GridPos&) const = default;
};

struct PathResult {
    bool found = false;
    std::vector<GridPos> steps;
};

int WrappedDeltaX(int from_x, int to_x, int world_width) noexcept;

bool IsStandableOrClimbable(const World& world, int x, int y) noexcept;

bool IsWithinActionReach(const World& world,
                         GridPos feet,
                         GridPos target,
                         bool avoid_overlap_for_place) noexcept;

PathResult FindPath(const World& world,
                    GridPos start,
                    GridPos goal,
                    int max_expansions = 4096);

PathResult FindPathToInteract(const World& world,
                              GridPos start,
                              GridPos target,
                              bool avoid_overlap_for_place,
                              int max_expansions = 4096);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_PATHFINDER_HPP_

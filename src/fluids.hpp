#ifndef BLOCKHEADS_SRC_FLUIDS_HPP_
#define BLOCKHEADS_SRC_FLUIDS_HPP_

#include "world.hpp"

namespace blockheads {

struct FluidStepStats {
    int moved_tiles = 0;
    int basalt_formed = 0;
    int boiled_water = 0;
    int dislodged_lights = 0;
    int phase_changed = 0;
};

FluidStepStats StepFluidsRegion(World& world,
                                int min_x,
                                int max_x,
                                int min_y,
                                int max_y,
                                float ambient_temp_c = 15.0F,
                                bool allow_phase_change = true,
                                int step_parity = 0);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_FLUIDS_HPP_

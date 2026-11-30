#ifndef BLOCKHEADS_SRC_HUD_HPP_
#define BLOCKHEADS_SRC_HUD_HPP_

#include "chunk_mesh.hpp"
#include "climate.hpp"
#include "crafting.hpp"
#include "worker.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <vector>

namespace blockheads {

class Hud {
public:
    void ToggleProfile() noexcept;
    bool IsProfileOpen() const noexcept;

    void OpenStation(int x, int y, MidgroundType type) noexcept;
    void CloseStation() noexcept;
    bool IsStationOpen() const noexcept;

    // Returns true if the click landed on a HUD element.
    bool HandleClick(float mouse_x,
                     float mouse_y,
                     int win_width,
                     int win_height,
                     const World& world,
                     Worker& worker);

    std::vector<BlockVertex> BuildVertices(int win_width,
                                           int win_height,
                                           const World& world,
                                           const Worker& worker,
                                           const WorldClock& clock,
                                           float time_scale,
                                           float ambient_temp_c = 20.0F,
                                           WeatherType weather = WeatherType::kClear) const;

private:
    bool profile_open_ = false;
    bool station_open_ = false;
    int station_x_ = 0;
    int station_y_ = 0;
    MidgroundType station_type_ = MidgroundType::kNone;
    int selected_recipe_index_ = 0;
    int craft_quantity_ = 1;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_HUD_HPP_

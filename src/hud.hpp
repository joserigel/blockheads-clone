#ifndef BLOCKHEADS_SRC_HUD_HPP_
#define BLOCKHEADS_SRC_HUD_HPP_

#include "chunk_mesh.hpp"
#include "climate.hpp"
#include "crafting.hpp"
#include "storage.hpp"
#include "worker.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <string>
#include <vector>

namespace blockheads {

struct HudContextState {
    float mouse_x = -1.0F;
    float mouse_y = -1.0F;
    float ambient_temp_c = 20.0F;
    WeatherType weather = WeatherType::kClear;
    bool follow_worker = true;
    bool map_view = false;
    bool has_world_hover = false;
    std::string world_hover_title;
    std::string world_hover_hint;
    const WorkerManager* workers = nullptr;
    const StorageManager* storage = nullptr;
    const PowerNetwork* power = nullptr;
};

class Hud {
public:
    void ToggleProfile() noexcept;
    bool IsProfileOpen() const noexcept;

    void ToggleInventory() noexcept;
    bool IsInventoryOpen() const noexcept;

    void ToggleHelp() noexcept;
    bool IsHelpOpen() const noexcept;

    void OpenStation(int x, int y, MidgroundType type) noexcept;
    void CloseStation() noexcept;
    bool IsStationOpen() const noexcept;

    void OpenContainer(int x, int y, MidgroundType type) noexcept;
    void CloseContainer() noexcept;
    bool IsContainerOpen() const noexcept;

    // Closes held move state or top-most modal; returns true if anything closed.
    bool CloseTopPanel() noexcept;

    bool IsPointOverHud(float mouse_x,
                        float mouse_y,
                        int win_width,
                        int win_height,
                        const Worker& worker,
                        const WorkerManager* workers = nullptr) const noexcept;

    // Returns true if the click landed on a HUD element.
    bool HandleClick(float mouse_x,
                     float mouse_y,
                     int win_width,
                     int win_height,
                     const World& world,
                     Worker& worker,
                     bool* out_toggle_follow = nullptr,
                     WorkerManager* workers = nullptr,
                     StorageManager* storage = nullptr);

    // Right-click on HUD slots quick-equips wearables / eats food / swaps back.
    bool HandleRightClick(float mouse_x,
                          float mouse_y,
                          int win_width,
                          int win_height,
                          Worker& worker,
                          const World* world = nullptr,
                          StorageManager* storage = nullptr);

    std::vector<BlockVertex> BuildVertices(int win_width,
                                           int win_height,
                                           const World& world,
                                           const Worker& worker,
                                           const WorldClock& clock,
                                           float time_scale,
                                           const HudContextState& ctx = {}) const;

private:
    bool profile_open_ = false;
    bool inventory_open_ = false;
    bool help_open_ = false;
    bool station_open_ = false;
    int station_x_ = 0;
    int station_y_ = 0;
    MidgroundType station_type_ = MidgroundType::kNone;
    bool container_open_ = false;
    int container_x_ = 0;
    int container_y_ = 0;
    MidgroundType container_type_ = MidgroundType::kNone;
    int selected_recipe_index_ = 0;
    int craft_quantity_ = 1;
    bool has_moving_slot_ = false;
    SlotRef moving_slot_{};
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_HUD_HPP_

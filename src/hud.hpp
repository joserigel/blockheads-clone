#ifndef BLOCKHEADS_SRC_HUD_HPP_
#define BLOCKHEADS_SRC_HUD_HPP_

#include "chunk_mesh.hpp"
#include "climate.hpp"
#include "crafting.hpp"
#include "economy.hpp"
#include "ecosystem.hpp"
#include "game_rules.hpp"
#include "net_messages.hpp"
#include "storage.hpp"
#include "ui_draw.hpp"
#include "ui_font.hpp"
#include "worker.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>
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
    bool camera_mode = false;
    bool audio_muted = false;
    bool has_world_hover = false;
    std::string world_hover_title;
    std::string world_hover_hint;
    std::string hovered_entity_title;
    std::string hovered_entity_hint;
    const WorkerManager* workers = nullptr;
    const StorageManager* storage = nullptr;
    const PowerNetwork* power = nullptr;
    const EcosystemManager* ecosystem = nullptr;
    const EconomyManager* economy = nullptr;
    const GameRules* rules = nullptr;
    std::uint32_t local_player_id = 1U;
    bool lan_hosting = false;
    bool lan_connected = false;
    bool lan_connecting = false;
    int lan_player_count = 1;
    std::uint16_t lan_port = kDefaultLanPort;
    int lan_rtt_ms = 0;
    std::string lan_direct_ip = "127.0.0.1:17777";
    const std::vector<LanServerInfo>* lan_servers = nullptr;
};

struct HudActionResult {
    bool consumed = false;
    bool toggle_follow = false;
    bool toggle_camera_mode = false;
    bool toggle_audio_mute = false;
    bool request_save = false;
    bool request_load = false;
    bool request_exit = false;
    bool apply_preset_normal = false;
    bool apply_preset_expert = false;
    bool apply_preset_free_trade = false;
    bool toggle_inf_health = false;
    bool lan_host_toggle = false;
    bool lan_scan = false;
    bool lan_connect_direct = false;
    bool lan_disconnect = false;
    int lan_join_server_index = -1;
};

class Hud {
public:
    void Update(float dt, const Worker* active_worker = nullptr) noexcept;
    void ShowToast(const std::string& message, float seconds = 2.6F);

    void ToggleProfile() noexcept;
    bool IsProfileOpen() const noexcept;

    void ToggleInventory() noexcept;
    bool IsInventoryOpen() const noexcept;

    void ToggleHelp() noexcept;
    bool IsHelpOpen() const noexcept;

    void TogglePauseMenu() noexcept;
    bool IsPauseMenuOpen() const noexcept;

    void OpenLanMenu() noexcept;
    void CloseLanMenu() noexcept;
    bool IsLanMenuOpen() const noexcept;
    bool IsLanIpEditing() const noexcept;
    void SetLanIpEditing(bool editing) noexcept;

    void OpenStation(int x, int y, MidgroundType type) noexcept;
    void CloseStation() noexcept;
    bool IsStationOpen() const noexcept;

    void OpenContainer(int x, int y, MidgroundType type) noexcept;
    void CloseContainer() noexcept;
    bool IsContainerOpen() const noexcept;

    void OpenTradePortal(int x, int y) noexcept;
    void CloseTradePortal() noexcept;
    bool IsTradePortalOpen() const noexcept;

    // Closes held move state or top-most modal; returns true if anything closed.
    bool CloseTopPanel() noexcept;

    bool IsPointOverHud(float mouse_x,
                        float mouse_y,
                        int win_width,
                        int win_height,
                        const Worker& worker,
                        const WorkerManager* workers = nullptr,
                        bool camera_mode = false,
                        std::uint32_t local_player_id = 1U) const noexcept;

    // Returns true if the click landed on a HUD element.
    bool HandleClick(float mouse_x,
                     float mouse_y,
                     int win_width,
                     int win_height,
                     const World& world,
                     Worker& worker,
                     bool* out_toggle_follow = nullptr,
                     WorkerManager* workers = nullptr,
                     StorageManager* storage = nullptr,
                     EconomyManager* economy = nullptr,
                     GameRules* rules = nullptr,
                     HudActionResult* out_action = nullptr,
                     std::uint32_t local_player_id = 1U,
                     std::vector<PlayerCommand>* out_commands = nullptr);

    // Right-click on HUD slots quick-equips wearables / eats food / swaps back.
    bool HandleRightClick(float mouse_x,
                          float mouse_y,
                          int win_width,
                          int win_height,
                          Worker& worker,
                          const World* world = nullptr,
                          StorageManager* storage = nullptr,
                          WorkerManager* workers = nullptr,
                          std::vector<PlayerCommand>* out_commands = nullptr);

    void BuildDrawList(UiDrawList& out,
                       const UiFontAtlas& font,
                       int win_width,
                       int win_height,
                       const World& world,
                       const Worker& worker,
                       const WorldClock& clock,
                       float time_scale,
                       const HudContextState& ctx = {}) const;

private:
    void CloseModals() noexcept;
    [[nodiscard]] bool HasActiveModal() const noexcept;

    bool profile_open_ = false;
    bool inventory_open_ = false;
    bool help_open_ = false;
    bool pause_menu_open_ = false;
    bool lan_menu_open_ = false;
    bool lan_ip_editing_ = false;
    bool station_open_ = false;
    int station_x_ = 0;
    int station_y_ = 0;
    MidgroundType station_type_ = MidgroundType::kNone;
    int station_page_ = 0;
    bool container_open_ = false;
    int container_x_ = 0;
    int container_y_ = 0;
    MidgroundType container_type_ = MidgroundType::kNone;
    bool trade_open_ = false;
    int trade_x_ = 0;
    int trade_y_ = 0;
    int trade_tab_ = 0;   // 0 = BUY, 1 = SELL, 2 = JOBS
    int trade_page_ = 0;
    int selected_recipe_index_ = 0;
    int craft_quantity_ = 1;
    bool has_moving_slot_ = false;
    SlotRef moving_slot_{};
    std::string toast_message_;
    float toast_timer_ = 0.0F;
    ItemId last_held_id_ = ItemId::kNone;
    int last_held_primary_ = -1;
    int last_held_sub_ = -1;
    std::string held_caption_text_;
    float held_caption_timer_ = 0.0F;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_HUD_HPP_

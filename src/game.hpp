#ifndef BLOCKHEADS_SRC_GAME_HPP_
#define BLOCKHEADS_SRC_GAME_HPP_

#include "audio.hpp"
#include "audio_playback.hpp"
#include "camera.hpp"
#include "economy.hpp"
#include "ecosystem.hpp"
#include "electricity.hpp"
#include "game_rules.hpp"
#include "hud.hpp"
#include "input.hpp"
#include "net_session.hpp"
#include "persistence.hpp"
#include "renderer.hpp"
#include "storage.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>
#include <string>

namespace blockheads {

struct GameLaunchOptions {
    bool host_lan = false;
    std::uint16_t lan_port = kDefaultLanPort;
    std::string connect_addr;
    std::string player_name = "Player";
    std::string save_path = "saves/world.bhs";
};

class Game {
public:
    int Run(const GameLaunchOptions& options = {});

private:
    void InitializeFreshWorld();
    void CenterCameraOnWorker() noexcept;
    void UpdateWindowTitle() noexcept;

    World world_;
    WorldClock clock_;
    GameRules rules_{};
    WorkerManager workers_;
    PowerNetwork power_;
    StorageManager storage_;
    EcosystemManager ecosystem_;
    EconomyManager economy_;
    AudioEngine audio_;
    AudioPlayback audio_playback_;
    Camera camera_;
    Input input_;
    Hud hud_;
    Renderer renderer_;
    NetServer net_server_;
    NetClient net_client_;
    SpawnLocation portal_{};
    bool follow_worker_ = true;
    bool camera_mode_ = false;
    std::string save_path_ = "saves/world.bhs";
    std::string player_name_ = "Player";
    std::string lan_direct_ip_ = "127.0.0.1:17777";
    std::uint16_t lan_port_ = kDefaultLanPort;
    float net_time_scale_ = 1.0F;
    int last_reveal_x_ = -999999;
    int last_reveal_y_ = -999999;
    float fluid_accumulator_ = 0.0F;
    int fluid_step_parity_ = 0;
    std::string last_window_title_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_GAME_HPP_

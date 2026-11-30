#ifndef BLOCKHEADS_SRC_GAME_HPP_
#define BLOCKHEADS_SRC_GAME_HPP_

#include "camera.hpp"
#include "electricity.hpp"
#include "hud.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "storage.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <string>

namespace blockheads {

class Game {
public:
    int Run();

private:
    void CenterCameraOnWorker() noexcept;
    void UpdateWindowTitle() noexcept;

    World world_;
    WorldClock clock_;
    WorkerManager workers_;
    PowerNetwork power_;
    StorageManager storage_;
    Camera camera_;
    Input input_;
    Hud hud_;
    Renderer renderer_;
    SpawnLocation portal_{};
    bool follow_worker_ = true;
    int last_reveal_x_ = -999999;
    int last_reveal_y_ = -999999;
    float fluid_accumulator_ = 0.0F;
    int fluid_step_parity_ = 0;
    std::string last_window_title_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_GAME_HPP_

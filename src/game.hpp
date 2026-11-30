#ifndef BLOCKHEADS_SRC_GAME_HPP_
#define BLOCKHEADS_SRC_GAME_HPP_

#include "camera.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "worker.hpp"
#include "world.hpp"

namespace blockheads {

class Game {
public:
    int Run();

private:
    void CenterCameraAtSpawn() noexcept;

    World world_;
    Worker worker_;
    Camera camera_;
    Input input_;
    Renderer renderer_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_GAME_HPP_

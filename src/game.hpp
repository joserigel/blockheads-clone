#ifndef BLOCKHEADS_SRC_GAME_HPP_
#define BLOCKHEADS_SRC_GAME_HPP_

#include "renderer.hpp"
#include "world.hpp"
#include "worker.hpp"

namespace blockheads {

class Game {
public:
    int Run();

private:
    World world_;
    Worker worker_;
    Renderer renderer_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_GAME_HPP_

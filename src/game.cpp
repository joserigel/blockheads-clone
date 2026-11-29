#include "game.hpp"

#include <iostream>

namespace blockheads {

int Game::Run() {
    world_.Initialize();
    worker_.Initialize();

    std::cout << "Starting Blockheads...\n";
    if (!renderer_.Initialize()) {
        return 1;
    }

    while (!renderer_.ShouldClose()) {
        renderer_.DrawFrame();
        renderer_.PollEvents();
    }

    return 0;
}

}  // namespace blockheads

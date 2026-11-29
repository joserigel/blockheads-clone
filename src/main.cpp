#include "game.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        blockheads::Game game;
        return game.Run();
    } catch (const std::exception& error) {
        std::cerr << "Blockheads failed to start: " << error.what() << '\n';
        return 1;
    }
}

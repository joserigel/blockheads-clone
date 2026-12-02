#include "game.hpp"
#include "net_protocol.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    try {
        blockheads::GameLaunchOptions opts;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--host") {
                opts.host_lan = true;
            } else if (arg == "--port" && i + 1 < argc) {
                opts.lan_port = static_cast<std::uint16_t>(
                    std::strtoul(argv[++i], nullptr, 10));
            } else if (arg == "--connect" && i + 1 < argc) {
                opts.connect_addr = argv[++i];
            } else if (arg == "--name" && i + 1 < argc) {
                opts.player_name = argv[++i];
            } else if (arg == "--save" && i + 1 < argc) {
                opts.save_path = argv[++i];
            }
        }
        blockheads::Game game;
        return game.Run(opts);
    } catch (const std::exception& error) {
        std::cerr << "Blockheads failed to start: " << error.what() << '\n';
        return 1;
    }
}

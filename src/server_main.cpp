#include "climate.hpp"
#include "economy.hpp"
#include "ecosystem.hpp"
#include "electricity.hpp"
#include "fluids.hpp"
#include "game_rules.hpp"
#include "net_session.hpp"
#include "persistence.hpp"
#include "storage.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

std::atomic<bool> g_server_running{true};

void OnSignal(int) noexcept {
    g_server_running.store(false);
}

void PrintUsage() {
    std::cout << "Usage: blockheads_server [options]\n"
              << "  --port <N>               UDP listen port (default: 17777)\n"
              << "  --name <str>             Server name shown in LAN browser\n"
              << "  --world-size <size>      tiny | small | normal (default: tiny)\n"
              << "  --seed <N>               World seed (default: 1337)\n"
              << "  --mode <mode>            normal | expert | freetrade\n"
              << "  --save <path>            Load/save snapshot path\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::uint16_t port = blockheads::kDefaultLanPort;
    std::string server_name = "Blockheads Dedicated";
    blockheads::WorldSize world_size = blockheads::WorldSize::kTiny;
    std::uint32_t seed = 1337U;
    blockheads::GameRules rules = blockheads::GameRules::Normal();
    std::string save_path;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage();
            return 0;
        }
        if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::strtoul(argv[++i], nullptr, 10));
        } else if (arg == "--name" && i + 1 < argc) {
            server_name = argv[++i];
        } else if (arg == "--world-size" && i + 1 < argc) {
            const std::string ws = argv[++i];
            if (ws == "small") {
                world_size = blockheads::WorldSize::kSmall;
            } else if (ws == "normal") {
                world_size = blockheads::WorldSize::kNormal;
            } else {
                world_size = blockheads::WorldSize::kTiny;
            }
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 10));
        } else if (arg == "--mode" && i + 1 < argc) {
            const std::string m = argv[++i];
            if (m == "expert") {
                rules = blockheads::GameRules::Expert();
            } else if (m == "freetrade") {
                rules = blockheads::GameRules::CustomFreeTrade();
            } else {
                rules = blockheads::GameRules::Normal();
            }
        } else if (arg == "--save" && i + 1 < argc) {
            save_path = argv[++i];
        }
    }

    blockheads::World world;
    blockheads::WorldClock clock;
    blockheads::SpawnLocation portal{};
    blockheads::WorkerManager workers;
    blockheads::StorageManager storage;
    blockheads::PowerNetwork power;
    blockheads::EcosystemManager ecosystem;
    blockheads::EconomyManager economy;

    bool loaded = false;
    if (!save_path.empty()) {
        blockheads::GameSaveState gs{world, clock, rules, portal, workers,
                                     storage, power, ecosystem, economy};
        loaded = blockheads::LoadSnapshotFromFile(save_path, gs);
        if (loaded) {
            std::cout << "Loaded world from " << save_path << '\n';
        }
    }

    if (!loaded) {
        blockheads::WorldConfig cfg{};
        cfg.width = blockheads::WorldCircumference(world_size);
        cfg.seed = seed;
        blockheads::ApplyRulesToWorldConfig(rules, cfg);
        world.Initialize(cfg);
        const blockheads::SpawnLocation spawn = world.FindDrySpawn();
        portal = world.PlaceSpawnPortal(spawn);
        storage.SetPortalChestAllowed(rules.allow_portal_chests);
        ecosystem.PopulateInitial(world, spawn, rules);
        world.RevealAround(spawn.x, spawn.y, 24);
    }

    blockheads::SimStateRefs sim{world, clock, rules, portal, workers,
                                 storage, power, ecosystem, economy};
    blockheads::NetServer server;
    if (!server.Start(port, server_name, false)) {
        std::cerr << "Failed to bind UDP port " << port << '\n';
        return 1;
    }

    std::signal(SIGINT, OnSignal);
    std::signal(SIGTERM, OnSignal);

    std::cout << "Blockheads dedicated UDP server '" << server.ServerName()
              << "' listening on port " << server.BoundPort() << '\n';

    const auto start_tp = std::chrono::steady_clock::now();
    auto last_tp = start_tp;
    float fluid_acc = 0.0F;
    int fluid_parity = 0;

    while (g_server_running.load()) {
        const auto now_tp = std::chrono::steady_clock::now();
        const double now_sec =
            std::chrono::duration<double>(now_tp - start_tp).count();
        const float dt = std::clamp(
            std::chrono::duration<float>(now_tp - last_tp).count(),
            0.001F,
            0.05F);
        last_tp = now_tp;

        const bool all_resting =
            (workers.Count() > 0) && workers.AllRestingOrMeditating();
        const float time_scale = all_resting ? 20.0F : 1.0F;
        if (rules.day_night_cycle) {
            clock.Advance(dt, time_scale);
        }

        const blockheads::SkyState sky =
            clock.EvaluateSky(static_cast<float>(portal.x), world.Width());
        const int surface_y = std::clamp(world.SurfaceHeightAt(portal.x) + 1,
                                         0, world.Height() - 1);
        const float surface_temp =
            blockheads::ComputeTemperatureCelsius(world, sky, portal.x, surface_y);
        const blockheads::WeatherType weather =
            blockheads::EvaluateWeather(world, sky, portal.x, surface_temp);

        const float sim_dt = dt * time_scale;
        if (workers.Count() > 0) {
            for (const blockheads::Worker& w : workers.All()) {
                const int wx = world.WrapX(w.TileX());
                const int wy = std::clamp(w.TileY(), 0, world.Height() - 1);
                power.Step(world, sky, weather, sim_dt, wx, wy, 32);
                world.RevealAround(wx, wy, 24);
            }
            workers.UpdateAll(world, sim_dt, sky, weather, &power, &rules);
            for (int wi = 0; wi < workers.Count(); ++wi) {
                blockheads::Worker& w = workers.At(wi);
                economy.MarkDiscoveredFromInventory(w.Items());
                economy.DepositInventoryCoins(w.Items());
            }
        }
        ecosystem.Step(world, sky, sim_dt, rules);

        fluid_acc += dt * time_scale;
        if (fluid_acc >= 0.125F) {
            fluid_acc -= 0.125F;
            if (workers.Count() > 0) {
                for (const blockheads::Worker& w : workers.All()) {
                    const int wx = world.WrapX(w.TileX());
                    const int wy = std::clamp(w.TileY(), 1, world.Height() - 2);
                    blockheads::StepFluidsRegion(
                        world, wx - 28, wx + 28,
                        std::max(1, wy - 20),
                        std::min(world.Height() - 2, wy + 20),
                        surface_temp, true, fluid_parity++);
                }
            } else {
                blockheads::StepFluidsRegion(
                    world, portal.x - 28, portal.x + 28,
                    std::max(1, portal.y - 20),
                    std::min(world.Height() - 2, portal.y + 20),
                    surface_temp, true, fluid_parity++);
            }
        }

        std::vector<std::string> events;
        server.PollAndProcess(sim, now_sec, time_scale, &events);
        for (const std::string& ev : events) {
            std::cout << "[LAN] " << ev << '\n';
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    if (!save_path.empty()) {
        blockheads::GameSaveState gs{world, clock, rules, portal, workers,
                                     storage, power, ecosystem, economy};
        if (blockheads::SaveSnapshotToFile(save_path, gs)) {
            std::cout << "Saved world to " << save_path << '\n';
        }
    }
    server.Stop(&sim);
    return 0;
}

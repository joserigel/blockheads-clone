#ifndef BLOCKHEADS_SRC_PERSISTENCE_HPP_
#define BLOCKHEADS_SRC_PERSISTENCE_HPP_

#include "economy.hpp"
#include "ecosystem.hpp"
#include "electricity.hpp"
#include "game_rules.hpp"
#include "storage.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <iosfwd>
#include <string>

namespace blockheads {

struct GameSaveState {
    World& world;
    WorldClock& clock;
    GameRules& rules;
    SpawnLocation& portal;
    WorkerManager& workers;
    StorageManager& storage;
    PowerNetwork& power;
    EcosystemManager& ecosystem;
    EconomyManager& economy;
};

bool SaveSnapshot(std::ostream& out, const GameSaveState& state);
bool LoadSnapshot(std::istream& in, GameSaveState& state);

bool SaveSnapshotToFile(const std::string& path, const GameSaveState& state);
bool LoadSnapshotFromFile(const std::string& path, GameSaveState& state);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_PERSISTENCE_HPP_

#ifndef BLOCKHEADS_SRC_NET_MESSAGES_HPP_
#define BLOCKHEADS_SRC_NET_MESSAGES_HPP_

#include "crafting.hpp"
#include "economy.hpp"
#include "ecosystem.hpp"
#include "electricity.hpp"
#include "game_rules.hpp"
#include "inventory.hpp"
#include "net_protocol.hpp"
#include "net_socket.hpp"
#include "storage.hpp"
#include "survival.hpp"
#include "worker.hpp"
#include "worker_manager.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace blockheads {

struct LanServerInfo {
    NetAddress address{};
    std::string server_name;
    std::string mode_name;
    std::uint8_t player_count = 0U;
    std::uint8_t max_players = 8U;
    std::int32_t day_number = 1;
    double last_seen_sec = 0.0;
};

enum class PlayerCommandType : std::uint8_t {
    kQueueTile = 0,
    kClearQueue,
    kSelectSlot,
    kSwapSlots,
    kQuickUseSlot,
    kEatFood,
    kSleepToggle,
    kQueueSleepAt,
    kMeditate,
    kCyclePaint,
    kCycleStyle,
    kCraft,
    kContainerClick,
    kContainerStoreSlot,
    kTradeBuy,
    kTradeSell,
    kTradeJob,
    kTradeUpgrade,
    kAttackCreature,
    kInteractCreature,
    kPlant,
    kHarvest,
    kRefuelGenerator,
    kRecruitWorker,
};

struct PlayerCommand {
    PlayerCommandType type = PlayerCommandType::kQueueTile;
    std::int32_t worker_index = 0;
    std::int32_t x = 0;
    std::int32_t y = 0;
    bool flag = false;  // hit_foreground or secondary option
    std::int32_t arg0 = 0;
    std::int32_t arg1 = 0;
    std::int32_t arg2 = 0;
    SlotRef slot_a{};
    SlotRef slot_b{};
};

struct SimStateRefs {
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

bool ApplyPlayerCommand(SimStateRefs& sim,
                        std::uint32_t player_id,
                        const PlayerCommand& cmd,
                        std::string* out_toast = nullptr);

// LAN Discovery
std::vector<std::uint8_t> EncodeLanDiscoverReq(std::uint32_t nonce);
bool DecodeLanDiscoverReq(const std::vector<std::uint8_t>& buf,
                          std::uint32_t& out_nonce) noexcept;

std::vector<std::uint8_t> EncodeLanDiscoverResp(std::uint32_t nonce,
                                                const LanServerInfo& info);
bool DecodeLanDiscoverResp(const std::vector<std::uint8_t>& buf,
                           std::uint32_t& out_nonce,
                           LanServerInfo& out_info);

// Join handshake
std::vector<std::uint8_t> EncodeJoinRequest(const std::string& player_name,
                                            int appearance_preset);
bool DecodeJoinRequest(const std::vector<std::uint8_t>& buf,
                       std::string& out_name,
                       int& out_preset);

std::vector<std::uint8_t> EncodeJoinAccept(std::uint32_t player_id,
                                           std::int32_t worker_index,
                                           const std::string& server_name);
bool DecodeJoinAccept(const std::vector<std::uint8_t>& buf,
                      std::uint32_t& out_player_id,
                      std::int32_t& out_worker_index,
                      std::string& out_server_name);

// World init & Chunk sync
std::vector<std::uint8_t> EncodeWorldInit(const SimStateRefs& sim);
bool ApplyWorldInit(const std::vector<std::uint8_t>& buf, SimStateRefs& sim);

std::vector<std::uint8_t> EncodeChunkData(const Chunk& ch);
bool DecodeAndApplyChunkData(const std::vector<std::uint8_t>& buf, World& world);

std::vector<std::uint8_t> EncodeRequestChunk(std::int32_t cx, std::int32_t cy);
bool DecodeRequestChunk(const std::vector<std::uint8_t>& buf,
                        std::int32_t& out_cx,
                        std::int32_t& out_cy) noexcept;

// State snapshots
std::vector<std::uint8_t> EncodeStateSnapshot(
    const SimStateRefs& sim,
    std::uint32_t recipient_player_id,
    std::uint32_t server_tick,
    float time_scale,
    bool include_entities_and_storage);

bool ApplyStateSnapshot(const std::vector<std::uint8_t>& buf,
                        std::uint32_t local_player_id,
                        SimStateRefs& sim,
                        std::uint32_t& in_out_last_tick,
                        float& out_time_scale);

// Commands & Toasts
std::vector<std::uint8_t> EncodePlayerCommand(const PlayerCommand& cmd);
bool DecodePlayerCommand(const std::vector<std::uint8_t>& buf,
                         PlayerCommand& out_cmd) noexcept;

std::vector<std::uint8_t> EncodeServerToast(const std::string& message);
bool DecodeServerToast(const std::vector<std::uint8_t>& buf,
                       std::string& out_message);

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_NET_MESSAGES_HPP_

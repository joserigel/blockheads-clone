#ifndef BLOCKHEADS_SRC_NET_SESSION_HPP_
#define BLOCKHEADS_SRC_NET_SESSION_HPP_

#include "net_messages.hpp"
#include "net_protocol.hpp"
#include "net_socket.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace blockheads {

class NetServer {
public:
    bool Start(std::uint16_t port = kDefaultLanPort,
               const std::string& server_name = "Blockheads LAN",
               bool include_local_host_player = true);
    void Stop(SimStateRefs* sim = nullptr);

    bool IsRunning() const noexcept { return running_; }
    std::uint16_t BoundPort() const noexcept { return socket_.LocalPort(); }
    const std::string& ServerName() const noexcept { return server_name_; }
    int RemoteClientCount() const noexcept {
        return static_cast<int>(peers_.size());
    }
    int TotalPlayerCount() const noexcept {
        return RemoteClientCount() + (has_local_host_player_ ? 1 : 0);
    }

    void PollAndProcess(SimStateRefs& sim,
                        double now_sec,
                        float time_scale,
                        std::vector<std::string>* out_events = nullptr);

private:
    struct ClientPeer {
        NetAddress address{};
        std::uint32_t player_id = 0U;
        std::string player_name;
        ReliableChannel channel;
        std::unordered_map<std::uint64_t, std::uint64_t> sent_chunk_revisions;
        double last_heartbeat_sent_sec = 0.0;
        bool force_full_snapshot = false;
    };

    static std::uint64_t PackChunkKey(int cx, int cy) noexcept;
    void HandleDiscoverReq(const NetAddress& src,
                           const std::vector<std::uint8_t>& payload,
                           const SimStateRefs& sim) const;
    void HandleNewJoin(const NetAddress& src,
                       const std::uint8_t* raw_datagram,
                       std::size_t raw_size,
                       SimStateRefs& sim,
                       double now_sec,
                       std::vector<std::string>* out_events);
    void SendChunkToPeer(ClientPeer& peer, const Chunk& ch, double now_sec);
    void FlushPeer(ClientPeer& peer, double now_sec);

    UdpSocket socket_;
    bool running_ = false;
    bool has_local_host_player_ = true;
    std::string server_name_ = "Blockheads LAN";
    std::uint32_t next_player_id_ = 2U;
    std::uint32_t server_tick_ = 1U;
    double last_snapshot_sec_ = 0.0;
    std::unordered_map<NetAddress, ClientPeer, NetAddressHash> peers_;
};

class NetClient {
public:
    enum class State {
        kDisconnected = 0,
        kConnecting,
        kConnected,
    };

    bool StartDiscovery(std::uint16_t target_port = kDefaultLanPort);
    void SendDiscoveryProbe(double now_sec);
    void PollDiscovery(double now_sec);
    const std::vector<LanServerInfo>& DiscoveredServers() const noexcept {
        return discovered_;
    }

    bool Connect(const NetAddress& server_addr,
                 const std::string& player_name,
                 int appearance_preset,
                 double now_sec);
    void Disconnect(double now_sec);

    State ConnectionState() const noexcept { return state_; }
    bool IsConnecting() const noexcept { return state_ == State::kConnecting; }
    bool IsConnected() const noexcept { return state_ == State::kConnected; }
    std::uint32_t LocalPlayerId() const noexcept { return local_player_id_; }
    const NetAddress& ServerAddress() const noexcept { return server_addr_; }
    const std::string& ServerName() const noexcept { return server_name_; }
    const std::string& DisconnectReason() const noexcept {
        return disconnect_reason_;
    }
    double RttMs() const noexcept { return channel_.SmoothedRttMs(); }

    void PollAndSync(SimStateRefs& sim,
                     double now_sec,
                     float& out_time_scale,
                     std::vector<std::string>* out_toasts = nullptr);
    void RequestVisibleChunks(const World& world,
                              int min_cx,
                              int max_cx,
                              int min_cy,
                              int max_cy,
                              double now_sec);
    void SendCommand(const PlayerCommand& cmd, double now_sec);

private:
    static std::uint64_t PackChunkKey(int cx, int cy) noexcept;
    void FlushOutgoing(double now_sec);

    UdpSocket socket_;
    State state_ = State::kDisconnected;
    NetAddress server_addr_{};
    std::uint16_t discovery_target_port_ = kDefaultLanPort;
    std::uint32_t discovery_nonce_ = 1U;
    double last_discover_probe_sec_ = 0.0;
    std::vector<LanServerInfo> discovered_;

    ReliableChannel channel_;
    std::uint32_t local_player_id_ = 0U;
    std::int32_t initial_worker_index_ = -1;
    std::string server_name_;
    std::string disconnect_reason_;
    bool has_join_accept_ = false;
    bool has_world_init_ = false;
    std::uint32_t last_snapshot_tick_ = 0U;
    double connect_started_sec_ = 0.0;
    double last_heartbeat_sec_ = 0.0;
    std::unordered_map<std::uint64_t, double> requested_chunks_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_NET_SESSION_HPP_

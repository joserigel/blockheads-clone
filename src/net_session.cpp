#include "net_session.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

constexpr double kSnapshotIntervalSec = 0.05;  // 20 Hz
constexpr double kHeartbeatIntervalSec = 1.0;
constexpr double kPeerTimeoutSec = 12.0;
constexpr double kConnectTimeoutSec = 6.0;
constexpr double kChunkRequestRetrySec = 1.0;
constexpr int kMaxDirtyChunksPerTickPerPeer = 6;
constexpr int kMaxChunkRequestsPerFrame = 8;
constexpr int kMaxClients = 15;

}  // namespace

std::uint64_t NetServer::PackChunkKey(int cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32U) |
           static_cast<std::uint32_t>(cy);
}

bool NetServer::Start(std::uint16_t port,
                      const std::string& server_name,
                      bool include_local_host_player) {
    Stop(nullptr);
    if (!socket_.Open(port, true)) {
        return false;
    }
    running_ = true;
    server_name_ = server_name.empty() ? "Blockheads LAN" : server_name;
    has_local_host_player_ = include_local_host_player;
    next_player_id_ = 2U;
    server_tick_ = 1U;
    last_snapshot_sec_ = 0.0;
    return true;
}

void NetServer::Stop(SimStateRefs* sim) {
    if (running_) {
        for (auto& [addr, peer] : peers_) {
            (void)addr;
            peer.channel.QueueMessage(PacketType::kDisconnect, {}, false, 0.0);
            FlushPeer(peer, 0.0);
            if (sim != nullptr) {
                sim->workers.RemoveWorkersForOwner(peer.player_id);
            }
        }
    }
    peers_.clear();
    socket_.Close();
    running_ = false;
}

void NetServer::HandleDiscoverReq(const NetAddress& src,
                                  const std::vector<std::uint8_t>& payload,
                                  const SimStateRefs& sim) const {
    std::uint32_t nonce = 0U;
    if (!DecodeLanDiscoverReq(payload, nonce)) {
        return;
    }
    LanServerInfo info;
    info.address = NetAddress::Any(socket_.LocalPort());
    info.server_name = server_name_;
    info.mode_name = GameModeName(sim.rules.mode);
    info.player_count = static_cast<std::uint8_t>(std::min(255, TotalPlayerCount()));
    info.max_players = static_cast<std::uint8_t>(kMaxClients + (has_local_host_player_ ? 1 : 0));
    info.day_number = sim.clock.DayNumber();

    const std::vector<std::uint8_t> resp_payload = EncodeLanDiscoverResp(nonce, info);
    ByteWriter w;
    PacketHeader hdr;
    hdr.type = PacketType::kLanDiscoverResp;
    hdr.flags = kFlagNone;
    EncodeHeader(w, hdr);
    w.WriteBytes(resp_payload.data(), resp_payload.size());
    socket_.SendTo(src, w.Data().data(), w.Data().size());
}

void NetServer::SendChunkToPeer(ClientPeer& peer,
                                const Chunk& ch,
                                double now_sec) {
    const std::uint64_t key = PackChunkKey(ch.chunk_x, ch.chunk_y);
    peer.sent_chunk_revisions[key] = ch.revision;
    peer.channel.QueueMessage(PacketType::kChunkData,
                              EncodeChunkData(ch),
                              true,
                              now_sec);
}

void NetServer::HandleNewJoin(const NetAddress& src,
                              const std::uint8_t* raw_datagram,
                              std::size_t raw_size,
                              SimStateRefs& sim,
                              double now_sec,
                              std::vector<std::string>* out_events) {
    if (static_cast<int>(peers_.size()) >= kMaxClients) {
        ByteWriter w;
        PacketHeader hdr;
        hdr.type = PacketType::kJoinReject;
        EncodeHeader(w, hdr);
        w.WriteString("SERVER IS FULL");
        socket_.SendTo(src, w.Data().data(), w.Data().size());
        return;
    }

    ClientPeer peer;
    peer.address = src;
    std::vector<DecodedMessage> msgs;
    if (!peer.channel.OnDatagramReceived(raw_datagram, raw_size, now_sec, msgs)) {
        return;
    }
    std::string req_name;
    int req_preset = 0;
    bool found_join = false;
    for (const DecodedMessage& m : msgs) {
        if (m.type == PacketType::kJoinRequest &&
            DecodeJoinRequest(m.payload, req_name, req_preset)) {
            found_join = true;
            break;
        }
    }
    if (!found_join) {
        return;
    }

    peer.player_id = next_player_id_++;
    if (req_name.empty()) {
        req_name = "Player " + std::to_string(peer.player_id);
    }
    peer.player_name = req_name;
    peer.force_full_snapshot = true;

    const SpawnLocation spawn = sim.portal;
    const int worker_idx = sim.workers.SpawnForPlayer(
        peer.player_id, req_name, sim.world, spawn, sim.portal, &sim.rules);
    if (worker_idx < 0) {
        return;
    }
    if (req_preset >= 0) {
        sim.workers.At(worker_idx).SetAppearancePreset(req_preset);
    }
    sim.world.RevealAround(spawn.x, spawn.y, 24);

    peer.channel.QueueMessage(
        PacketType::kJoinAccept,
        EncodeJoinAccept(peer.player_id, worker_idx, server_name_),
        true,
        now_sec);
    peer.channel.QueueMessage(
        PacketType::kWorldInit,
        EncodeWorldInit(sim),
        true,
        now_sec);

    // Send immediate 3x3 chunk neighborhood around portal so client renders right away.
    const int pcx = sim.world.WrapChunkX(spawn.x / kChunkSize);
    const int pcy = std::clamp(spawn.y / kChunkSize, 0, sim.world.ChunkCountY() - 1);
    for (int dy = -1; dy <= 1; ++dy) {
        const int cy = pcy + dy;
        if (!sim.world.IsValidChunkY(cy)) {
            continue;
        }
        for (int dx = -1; dx <= 1; ++dx) {
            const int wcx = sim.world.WrapChunkX(pcx + dx);
            const Chunk& ch = sim.world.EnsureChunk(wcx, cy);
            SendChunkToPeer(peer, ch, now_sec);
        }
    }

    peer.last_heartbeat_sent_sec = now_sec;
    auto [it, inserted] = peers_.emplace(src, std::move(peer));
    (void)inserted;
    FlushPeer(it->second, now_sec);

    if (out_events != nullptr) {
        out_events->push_back(req_name + " JOINED LAN GAME");
    }
}

void NetServer::FlushPeer(ClientPeer& peer, double now_sec) {
    std::vector<std::vector<std::uint8_t>> dgrams;
    peer.channel.CollectOutgoingDatagrams(now_sec, dgrams);
    for (const auto& d : dgrams) {
        socket_.SendTo(peer.address, d.data(), d.size());
    }
}

void NetServer::PollAndProcess(SimStateRefs& sim,
                               double now_sec,
                               float time_scale,
                               std::vector<std::string>* out_events) {
    if (!running_) {
        return;
    }

    std::array<std::uint8_t, 2048> buf{};
    for (int iter = 0; iter < 512; ++iter) {
        NetAddress src{};
        const int n = socket_.RecvFrom(src, buf.data(), buf.size());
        if (n <= 0) {
            break;
        }
        const std::size_t usize = static_cast<std::size_t>(n);

        ByteReader probe(buf.data(), usize);
        PacketHeader hdr{};
        if (!DecodeHeader(probe, hdr)) {
            continue;
        }
        if (hdr.type == PacketType::kLanDiscoverReq) {
            const std::size_t rem = probe.Remaining();
            std::vector<std::uint8_t> body(rem);
            if (rem > 0U) {
                probe.ReadBytes(body.data(), rem);
            }
            HandleDiscoverReq(src, body, sim);
            continue;
        }

        auto it = peers_.find(src);
        if (it == peers_.end()) {
            if (hdr.type == PacketType::kJoinRequest) {
                HandleNewJoin(src, buf.data(), usize, sim, now_sec, out_events);
            }
            continue;
        }

        ClientPeer& peer = it->second;
        std::vector<DecodedMessage> msgs;
        if (!peer.channel.OnDatagramReceived(buf.data(), usize, now_sec, msgs)) {
            continue;
        }
        bool disconnected = false;
        for (const DecodedMessage& msg : msgs) {
            if (msg.type == PacketType::kDisconnect) {
                disconnected = true;
                break;
            }
            if (msg.type == PacketType::kRequestChunk) {
                std::int32_t cx = 0;
                std::int32_t cy = 0;
                if (DecodeRequestChunk(msg.payload, cx, cy) &&
                    sim.world.IsValidChunkY(cy)) {
                    const Chunk& ch =
                        sim.world.EnsureChunk(sim.world.WrapChunkX(cx), cy);
                    SendChunkToPeer(peer, ch, now_sec);
                }
            } else if (msg.type == PacketType::kPlayerCommand) {
                PlayerCommand cmd{};
                if (DecodePlayerCommand(msg.payload, cmd)) {
                    std::string toast;
                    ApplyPlayerCommand(sim, peer.player_id, cmd, &toast);
                    peer.force_full_snapshot = true;
                    if (!toast.empty()) {
                        peer.channel.QueueMessage(PacketType::kServerToast,
                                                  EncodeServerToast(toast),
                                                  true,
                                                  now_sec);
                    }
                }
            } else if (msg.type == PacketType::kJoinRequest) {
                // Resend accept/init in case client retried handshake before ACK.
                const auto owned = sim.workers.IndicesForOwner(peer.player_id);
                const std::int32_t widx = owned.empty() ? -1 : owned[0];
                peer.channel.QueueMessage(
                    PacketType::kJoinAccept,
                    EncodeJoinAccept(peer.player_id, widx, server_name_),
                    true,
                    now_sec);
            }
        }
        if (disconnected) {
            if (out_events != nullptr) {
                out_events->push_back(peer.player_name + " LEFT GAME");
            }
            sim.workers.RemoveWorkersForOwner(peer.player_id);
            peers_.erase(it);
        }
    }

    // Timeout stale clients.
    for (auto it = peers_.begin(); it != peers_.end();) {
        if (it->second.channel.HasTimedOut(now_sec, kPeerTimeoutSec)) {
            if (out_events != nullptr) {
                out_events->push_back(it->second.player_name + " TIMED OUT");
            }
            sim.workers.RemoveWorkersForOwner(it->second.player_id);
            it = peers_.erase(it);
        } else {
            ++it;
        }
    }

    // Broadcast snapshots at 20 Hz + push dirty chunks.
    const bool snapshot_due =
        (last_snapshot_sec_ <= 0.0) ||
        (now_sec - last_snapshot_sec_) >= kSnapshotIntervalSec;
    if (snapshot_due) {
        last_snapshot_sec_ = now_sec;
        ++server_tick_;
        const bool periodic_entities = (server_tick_ % 4U) == 0U;

        for (auto& [addr, peer] : peers_) {
            (void)addr;
            int sent_dirty = 0;
            for (const auto& [ckey, ch] : sim.world.Chunks()) {
                (void)ckey;
                const std::uint64_t pkey = PackChunkKey(ch.chunk_x, ch.chunk_y);
                const auto rev_it = peer.sent_chunk_revisions.find(pkey);
                if (rev_it != peer.sent_chunk_revisions.end() &&
                    rev_it->second != ch.revision) {
                    SendChunkToPeer(peer, ch, now_sec);
                    if (++sent_dirty >= kMaxDirtyChunksPerTickPerPeer) {
                        break;
                    }
                }
            }

            const bool include_full = periodic_entities || peer.force_full_snapshot;
            peer.force_full_snapshot = false;
            peer.channel.QueueMessage(
                PacketType::kStateSnapshot,
                EncodeStateSnapshot(sim, peer.player_id, server_tick_,
                                    time_scale, include_full),
                false,
                now_sec);
        }
    }

    for (auto& [addr, peer] : peers_) {
        (void)addr;
        if ((now_sec - peer.last_heartbeat_sent_sec) >= kHeartbeatIntervalSec) {
            peer.last_heartbeat_sent_sec = now_sec;
            peer.channel.QueueMessage(PacketType::kHeartbeat, {}, false, now_sec);
        }
        FlushPeer(peer, now_sec);
    }
}

std::uint64_t NetClient::PackChunkKey(int cx, int cy) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32U) |
           static_cast<std::uint32_t>(cy);
}

bool NetClient::StartDiscovery(std::uint16_t target_port) {
    if (state_ != State::kDisconnected) {
        return false;
    }
    discovery_target_port_ = (target_port == 0U) ? kDefaultLanPort : target_port;
    discovered_.clear();
    if (!socket_.IsOpen() && !socket_.Open(0U, true)) {
        return false;
    }
    SendDiscoveryProbe(0.0);
    return true;
}

void NetClient::SendDiscoveryProbe(double now_sec) {
    if (!socket_.IsOpen()) {
        return;
    }
    last_discover_probe_sec_ = now_sec;
    ++discovery_nonce_;
    const std::vector<std::uint8_t> body = EncodeLanDiscoverReq(discovery_nonce_);
    ByteWriter w;
    PacketHeader hdr;
    hdr.type = PacketType::kLanDiscoverReq;
    EncodeHeader(w, hdr);
    w.WriteBytes(body.data(), body.size());

    socket_.SendTo(NetAddress::Broadcast(discovery_target_port_),
                   w.Data().data(), w.Data().size());
    socket_.SendTo(NetAddress::Loopback(discovery_target_port_),
                   w.Data().data(), w.Data().size());
}

void NetClient::PollDiscovery(double now_sec) {
    if (!socket_.IsOpen() || state_ != State::kDisconnected) {
        return;
    }
    if (last_discover_probe_sec_ <= 0.0 ||
        (now_sec - last_discover_probe_sec_) >= 1.5) {
        SendDiscoveryProbe(now_sec);
    }

    std::array<std::uint8_t, 2048> buf{};
    for (int iter = 0; iter < 64; ++iter) {
        NetAddress src{};
        const int n = socket_.RecvFrom(src, buf.data(), buf.size());
        if (n <= 0) {
            break;
        }
        ByteReader r(buf.data(), static_cast<std::size_t>(n));
        PacketHeader hdr{};
        if (!DecodeHeader(r, hdr) || hdr.type != PacketType::kLanDiscoverResp) {
            continue;
        }
        const std::size_t rem = r.Remaining();
        std::vector<std::uint8_t> body(rem);
        if (rem > 0U) {
            r.ReadBytes(body.data(), rem);
        }
        std::uint32_t nonce = 0U;
        LanServerInfo info{};
        if (!DecodeLanDiscoverResp(body, nonce, info)) {
            continue;
        }
        info.address.ip_host = src.ip_host;
        if (info.address.port == 0U) {
            info.address.port = src.port;
        }
        info.last_seen_sec = now_sec;

        bool updated = false;
        for (LanServerInfo& existing : discovered_) {
            if (existing.address == info.address) {
                existing = info;
                updated = true;
                break;
            }
        }
        if (!updated) {
            discovered_.push_back(info);
        }
    }

    discovered_.erase(
        std::remove_if(discovered_.begin(),
                       discovered_.end(),
                       [now_sec](const LanServerInfo& s) {
                           return (now_sec - s.last_seen_sec) > 6.0;
                       }),
        discovered_.end());
}

bool NetClient::Connect(const NetAddress& server_addr,
                        const std::string& player_name,
                        int appearance_preset,
                        double now_sec) {
    Disconnect(now_sec);
    if (!server_addr.IsValid() || !socket_.Open(0U, true)) {
        disconnect_reason_ = "FAILED TO OPEN UDP SOCKET";
        return false;
    }
    server_addr_ = server_addr;
    channel_.Reset();
    local_player_id_ = 0U;
    initial_worker_index_ = -1;
    server_name_.clear();
    disconnect_reason_.clear();
    has_join_accept_ = false;
    has_world_init_ = false;
    last_snapshot_tick_ = 0U;
    requested_chunks_.clear();
    connect_started_sec_ = now_sec;
    last_heartbeat_sec_ = now_sec;
    state_ = State::kConnecting;

    channel_.QueueMessage(PacketType::kJoinRequest,
                          EncodeJoinRequest(player_name, appearance_preset),
                          true,
                          now_sec);
    FlushOutgoing(now_sec);
    return true;
}

void NetClient::Disconnect(double now_sec) {
    if (state_ != State::kDisconnected && socket_.IsOpen()) {
        channel_.QueueMessage(PacketType::kDisconnect, {}, false, now_sec);
        FlushOutgoing(now_sec);
    }
    socket_.Close();
    channel_.Reset();
    state_ = State::kDisconnected;
    local_player_id_ = 0U;
    has_join_accept_ = false;
    has_world_init_ = false;
    requested_chunks_.clear();
}

void NetClient::FlushOutgoing(double now_sec) {
    if (!socket_.IsOpen() || !server_addr_.IsValid()) {
        return;
    }
    std::vector<std::vector<std::uint8_t>> dgrams;
    channel_.CollectOutgoingDatagrams(now_sec, dgrams);
    for (const auto& d : dgrams) {
        socket_.SendTo(server_addr_, d.data(), d.size());
    }
}

void NetClient::PollAndSync(SimStateRefs& sim,
                            double now_sec,
                            float& out_time_scale,
                            std::vector<std::string>* out_toasts) {
    if (state_ == State::kDisconnected) {
        return;
    }

    std::array<std::uint8_t, 2048> buf{};
    for (int iter = 0; iter < 512; ++iter) {
        NetAddress src{};
        const int n = socket_.RecvFrom(src, buf.data(), buf.size());
        if (n <= 0) {
            break;
        }
        if (src != server_addr_) {
            continue;
        }
        std::vector<DecodedMessage> msgs;
        if (!channel_.OnDatagramReceived(buf.data(), static_cast<std::size_t>(n),
                                         now_sec, msgs)) {
            continue;
        }
        for (const DecodedMessage& msg : msgs) {
            switch (msg.type) {
                case PacketType::kJoinAccept: {
                    std::uint32_t pid = 0U;
                    std::int32_t widx = -1;
                    std::string sname;
                    if (DecodeJoinAccept(msg.payload, pid, widx, sname)) {
                        local_player_id_ = pid;
                        initial_worker_index_ = widx;
                        server_name_ = sname;
                        has_join_accept_ = true;
                    }
                    break;
                }
                case PacketType::kJoinReject: {
                    ByteReader r(msg.payload);
                    std::string reason;
                    if (!r.ReadString(reason, 256U)) {
                        reason = "JOIN REJECTED";
                    }
                    disconnect_reason_ = reason;
                    Disconnect(now_sec);
                    return;
                }
                case PacketType::kDisconnect: {
                    disconnect_reason_ = "SERVER CLOSED CONNECTION";
                    Disconnect(now_sec);
                    return;
                }
                case PacketType::kWorldInit: {
                    if (ApplyWorldInit(msg.payload, sim)) {
                        has_world_init_ = true;
                    }
                    break;
                }
                case PacketType::kChunkData: {
                    const std::size_t prev_chunks = sim.world.Chunks().size();
                    (void)prev_chunks;
                    if (DecodeAndApplyChunkData(msg.payload, sim.world)) {
                        ByteReader cr(msg.payload);
                        std::int32_t cx = 0;
                        std::int32_t cy = 0;
                        if (cr.ReadI32(cx) && cr.ReadI32(cy)) {
                            requested_chunks_.erase(PackChunkKey(
                                sim.world.WrapChunkX(cx), cy));
                        }
                    }
                    break;
                }
                case PacketType::kStateSnapshot: {
                    if (has_world_init_ && has_join_accept_) {
                        ApplyStateSnapshot(msg.payload, local_player_id_, sim,
                                           last_snapshot_tick_, out_time_scale);
                    }
                    break;
                }
                case PacketType::kServerToast: {
                    std::string toast;
                    if (out_toasts != nullptr &&
                        DecodeServerToast(msg.payload, toast)) {
                        out_toasts->push_back(std::move(toast));
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    if (state_ == State::kConnecting && has_join_accept_ && has_world_init_) {
        state_ = State::kConnected;
        if (out_toasts != nullptr) {
            out_toasts->push_back("CONNECTED TO " + server_name_);
        }
    }

    if (state_ == State::kConnecting &&
        (now_sec - connect_started_sec_) > kConnectTimeoutSec) {
        disconnect_reason_ = "CONNECTION TIMED OUT";
        Disconnect(now_sec);
        return;
    }

    if (state_ == State::kConnected &&
        channel_.HasTimedOut(now_sec, kPeerTimeoutSec)) {
        disconnect_reason_ = "LOST CONNECTION TO HOST";
        Disconnect(now_sec);
        return;
    }

    if ((now_sec - last_heartbeat_sec_) >= kHeartbeatIntervalSec) {
        last_heartbeat_sec_ = now_sec;
        channel_.QueueMessage(PacketType::kHeartbeat, {}, false, now_sec);
    }
    FlushOutgoing(now_sec);
}

void NetClient::RequestVisibleChunks(const World& world,
                                     int min_cx,
                                     int max_cx,
                                     int min_cy,
                                     int max_cy,
                                     double now_sec) {
    if (state_ != State::kConnected) {
        return;
    }
    int sent = 0;
    for (int cy = min_cy; cy <= max_cy && sent < kMaxChunkRequestsPerFrame; ++cy) {
        if (!world.IsValidChunkY(cy)) {
            continue;
        }
        for (int cx = min_cx; cx <= max_cx && sent < kMaxChunkRequestsPerFrame; ++cx) {
            const int wcx = world.WrapChunkX(cx);
            if (world.FindChunk(wcx, cy) != nullptr) {
                continue;
            }
            const std::uint64_t key = PackChunkKey(wcx, cy);
            const auto it = requested_chunks_.find(key);
            if (it != requested_chunks_.end() &&
                (now_sec - it->second) < kChunkRequestRetrySec) {
                continue;
            }
            requested_chunks_[key] = now_sec;
            channel_.QueueMessage(PacketType::kRequestChunk,
                                  EncodeRequestChunk(wcx, cy),
                                  true,
                                  now_sec);
            ++sent;
        }
    }
}

void NetClient::SendCommand(const PlayerCommand& cmd, double now_sec) {
    if (state_ != State::kConnected) {
        return;
    }
    channel_.QueueMessage(PacketType::kPlayerCommand,
                          EncodePlayerCommand(cmd),
                          true,
                          now_sec);
    FlushOutgoing(now_sec);
}

}  // namespace blockheads

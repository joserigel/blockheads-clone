#include "net_messages.hpp"
#include "net_protocol.hpp"
#include "net_session.hpp"
#include "net_socket.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

void Expect(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << '\n';
        std::exit(1);
    }
}

void TestNetAddressParsing() {
    blockheads::NetAddress a{};
    Expect(blockheads::NetAddress::Parse("192.168.1.42:18000", 17777, a),
           "Parse IPv4:port succeeds");
    Expect(a.ToString() == "192.168.1.42:18000", "ToString matches IPv4:port");

    Expect(blockheads::NetAddress::Parse("127.0.0.1", 17777, a),
           "Parse IPv4 with default port succeeds");
    Expect(a == blockheads::NetAddress::Loopback(17777), "Loopback equality");

    Expect(blockheads::NetAddress::Parse("localhost:19000", 17777, a),
           "Parse localhost:port succeeds");
    Expect(a.ip_host == 0x7F000001U && a.port == 19000U,
           "Localhost resolves to 127.0.0.1");

    Expect(!blockheads::NetAddress::Parse("999.999.1.1:17777", 17777, a),
           "Invalid IPv4 rejected");
    Expect(!blockheads::NetAddress::Parse("127.0.0.1:0", 17777, a),
           "Port 0 rejected");
    Expect(!blockheads::NetAddress::Parse("", 17777, a),
           "Empty address rejected");
}

void TestRleAndReliableFragmentation() {
    std::vector<std::uint8_t> raw(9216U, 7U);
    for (std::size_t i = 0; i < raw.size(); i += 17U) {
        raw[i] = static_cast<std::uint8_t>(i & 0xFFU);
    }
    const std::vector<std::uint8_t> comp =
        blockheads::RleCompress(raw.data(), raw.size());
    Expect(comp.size() < raw.size(), "RLE compresses repetitive chunk data");
    std::vector<std::uint8_t> decomp;
    Expect(blockheads::RleDecompress(comp.data(), comp.size(), raw.size(), decomp),
           "RLE decompresses cleanly");
    Expect(decomp == raw, "RLE round-trip matches original bytes");

    blockheads::ReliableChannel sender;
    blockheads::ReliableChannel receiver;

    sender.QueueMessage(blockheads::PacketType::kWorldInit, raw, true, 1.0);
    std::vector<std::vector<std::uint8_t>> dgrams;
    sender.CollectOutgoingDatagrams(1.0, dgrams);
    Expect(dgrams.size() > 4U, "Large reliable message splits into MTU fragments");

    // Drop the 2nd datagram and deliver the rest out of order to test recovery.
    std::vector<blockheads::DecodedMessage> decoded;
    for (std::size_t i = dgrams.size(); i > 0U; --i) {
        const std::size_t idx = i - 1U;
        if (idx == 1U) {
            continue;  // Simulated packet loss.
        }
        Expect(receiver.OnDatagramReceived(dgrams[idx].data(), dgrams[idx].size(),
                                             1.05, decoded),
               "Receiver processes out-of-order fragments");
    }
    Expect(decoded.empty(), "Incomplete fragmented message not delivered early");

    // Feed receiver's ACK back to sender so only the lost fragment retransmits.
    std::vector<std::vector<std::uint8_t>> ack_dgrams;
    receiver.CollectOutgoingDatagrams(1.12, ack_dgrams);
    Expect(!ack_dgrams.empty(), "Receiver generates ACK-only packet");
    for (const auto& ad : ack_dgrams) {
        sender.OnDatagramReceived(ad.data(), ad.size(), 1.13, decoded);
    }
    Expect(sender.PendingReliableCount() == 1U,
           "Sender retains only the 1 un-ACKed fragment");

    std::vector<std::vector<std::uint8_t>> retx;
    sender.CollectOutgoingDatagrams(1.30, retx);
    Expect(retx.size() == 1U, "Sender retransmits lost fragment after timeout");
    Expect(receiver.OnDatagramReceived(retx[0].data(), retx[0].size(), 1.31, decoded),
           "Receiver accepts retransmitted fragment");
    Expect(decoded.size() == 1U &&
               decoded[0].type == blockheads::PacketType::kWorldInit &&
               decoded[0].payload == raw,
           "Reassembled payload matches original bytes exactly");
}

void TestUdpSocketLoopback() {
    blockheads::UdpSocket rx;
    blockheads::UdpSocket tx;
    Expect(rx.Open(0U, false), "Bind receiver UDP socket on ephemeral port");
    Expect(tx.Open(0U, false), "Bind sender UDP socket on ephemeral port");
    Expect(rx.LocalPort() != 0U && tx.LocalPort() != 0U,
           "Ephemeral ports assigned");

    const std::string ping = "BLOCKHEADS_UDP_PING";
    Expect(tx.SendTo(blockheads::NetAddress::Loopback(rx.LocalPort()),
                     ping.data(), ping.size()),
           "UdpSocket SendTo loopback succeeds");

    char buf[128]{};
    blockheads::NetAddress src{};
    int n = 0;
    for (int i = 0; i < 20; ++i) {
        n = rx.RecvFrom(src, buf, sizeof(buf));
        if (n > 0) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Expect(n == static_cast<int>(ping.size()), "UdpSocket RecvFrom receives datagram");
    Expect(std::string(buf, static_cast<std::size_t>(n)) == ping,
           "Loopback payload matches");
    Expect(src.port == tx.LocalPort(), "Source port matches sender");
}

blockheads::SimStateRefs MakeWorldSim(blockheads::World& world,
                                      blockheads::WorldClock& clock,
                                      blockheads::GameRules& rules,
                                      blockheads::SpawnLocation& portal,
                                      blockheads::WorkerManager& workers,
                                      blockheads::StorageManager& storage,
                                      blockheads::PowerNetwork& power,
                                      blockheads::EcosystemManager& eco,
                                      blockheads::EconomyManager& econ,
                                      bool spawn_host_worker) {
    rules = blockheads::GameRules::Normal();
    blockheads::WorldConfig cfg{};
    cfg.width = blockheads::WorldCircumference(blockheads::WorldSize::kTiny);
    blockheads::ApplyRulesToWorldConfig(rules, cfg);
    world.Initialize(cfg);
    const blockheads::SpawnLocation spawn = world.FindDrySpawn();
    portal = world.PlaceSpawnPortal(spawn);
    if (spawn_host_worker) {
        workers.SpawnInitial(world, spawn, portal, &rules);
    }
    eco.PopulateInitial(world, spawn, rules);
    world.RevealAround(spawn.x, spawn.y, 24);
    return blockheads::SimStateRefs{world, clock, rules, portal, workers,
                                    storage, power, eco, econ};
}

void TestLanServerAndClientSession() {
    blockheads::World s_world;
    blockheads::WorldClock s_clock;
    blockheads::GameRules s_rules;
    blockheads::SpawnLocation s_portal{};
    blockheads::WorkerManager s_workers;
    blockheads::StorageManager s_storage;
    blockheads::PowerNetwork s_power;
    blockheads::EcosystemManager s_eco;
    blockheads::EconomyManager s_econ;
    blockheads::SimStateRefs s_sim = MakeWorldSim(
        s_world, s_clock, s_rules, s_portal, s_workers, s_storage,
        s_power, s_eco, s_econ, true);

    blockheads::NetServer server;
    Expect(server.Start(0U, "TestHostLAN", true),
           "NetServer binds ephemeral UDP port");
    const std::uint16_t port = server.BoundPort();
    Expect(port != 0U, "NetServer assigned non-zero UDP port");

    // 1. Test LAN discovery over UDP.
    blockheads::NetClient client;
    Expect(client.StartDiscovery(port), "Client starts LAN discovery");
    for (int i = 0; i < 40; ++i) {
        const double t = 0.02 * static_cast<double>(i);
        server.PollAndProcess(s_sim, t, 1.0F);
        client.PollDiscovery(t);
        if (!client.DiscoveredServers().empty()) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Expect(!client.DiscoveredServers().empty(),
           "Client discovered NetServer via UDP LAN probe");
    Expect(client.DiscoveredServers()[0].server_name == "TestHostLAN",
           "Discovered server name matches");

    // 2. Connect client to server.
    blockheads::World c_world;
    blockheads::WorldClock c_clock;
    blockheads::GameRules c_rules;
    blockheads::SpawnLocation c_portal{};
    blockheads::WorkerManager c_workers;
    blockheads::StorageManager c_storage;
    blockheads::PowerNetwork c_power;
    blockheads::EcosystemManager c_eco;
    blockheads::EconomyManager c_econ;
    blockheads::SimStateRefs c_sim{c_world, c_clock, c_rules, c_portal, c_workers,
                                   c_storage, c_power, c_eco, c_econ};

    Expect(client.Connect(blockheads::NetAddress::Loopback(port),
                          "GuestBob", 2, 1.0),
           "Client initiates UDP connection");

    float c_time_scale = 1.0F;
    double now = 1.0;
    for (int i = 0; i < 120; ++i) {
        now += 0.02;
        server.PollAndProcess(s_sim, now, 1.0F);
        client.PollAndSync(c_sim, now, c_time_scale);
        if (client.IsConnected() && c_workers.Count() == 2) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Expect(client.IsConnected(), "Client completed UDP handshake and world init");
    Expect(s_workers.Count() == 2 && c_workers.Count() == 2,
           "Both host and client Blockheads exist on server and client");
    Expect(client.LocalPlayerId() >= 2U, "Client assigned unique player ID");
    Expect(c_workers.ActiveWorker().OwnerPlayerId() == client.LocalPlayerId(),
           "Client active worker belongs to client player ID");

    // 3. Ownership check: client cannot command host's worker (index 0).
    blockheads::PlayerCommand illicit;
    illicit.type = blockheads::PlayerCommandType::kSelectSlot;
    illicit.worker_index = 0;
    illicit.arg0 = 4;
    illicit.arg1 = -1;
    Expect(!blockheads::ApplyPlayerCommand(s_sim, client.LocalPlayerId(), illicit),
           "Server rejects command targeting another player's Blockhead");

    // 4. Client queues a valid command (select slot 3 and cycle paint) -> syncs back.
    const int c_widx = c_workers.ActiveIndex();
    blockheads::PlayerCommand select_cmd;
    select_cmd.type = blockheads::PlayerCommandType::kSelectSlot;
    select_cmd.worker_index = c_widx;
    select_cmd.arg0 = 3;
    select_cmd.arg1 = -1;
    client.SendCommand(select_cmd, now);

    blockheads::PlayerCommand paint_cmd;
    paint_cmd.type = blockheads::PlayerCommandType::kCyclePaint;
    paint_cmd.worker_index = c_widx;
    paint_cmd.arg0 = 2;
    client.SendCommand(paint_cmd, now);

    // Also modify a tile on server and verify dirty chunk pushes to client.
    const int test_tx = s_portal.x + 2;
    const int test_ty = s_portal.y;
    s_world.SetForeground(test_tx, test_ty, blockheads::BlockType::kGlass);

    for (int i = 0; i < 80; ++i) {
        now += 0.025;
        server.PollAndProcess(s_sim, now, 1.0F);
        client.PollAndSync(c_sim, now, c_time_scale);
        if (c_workers.ActiveWorker().Items().ActivePrimary() == 3 &&
            c_workers.ActiveWorker().SelectedPaintColor() == 4 &&
            c_world.GetTile(test_tx, test_ty).foreground == blockheads::BlockType::kGlass) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Expect(s_workers.At(c_widx).Items().ActivePrimary() == 3,
           "Server applied client hotbar selection command");
    Expect(c_workers.ActiveWorker().Items().ActivePrimary() == 3,
           "Client snapshot synced updated hotbar slot");
    Expect(c_workers.ActiveWorker().SelectedPaintColor() == 4,
           "Client snapshot synced updated paint color");
    Expect(c_world.GetTile(test_tx, test_ty).foreground == blockheads::BlockType::kGlass,
           "Dirty chunk block placement synced over UDP to client");

    // 5. Disconnect cleans up client's worker on server.
    client.Disconnect(now + 0.02);
    for (int i = 0; i < 20; ++i) {
        now += 0.02;
        server.PollAndProcess(s_sim, now, 1.0F);
        if (server.RemoteClientCount() == 0) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Expect(server.RemoteClientCount() == 0, "Server removed disconnected client");
    Expect(s_workers.Count() == 1, "Server removed disconnected client's Blockhead");
    server.Stop(&s_sim);
}

}  // namespace

int main() {
    TestNetAddressParsing();
    TestRleAndReliableFragmentation();
    TestUdpSocketLoopback();
    TestLanServerAndClientSession();
    std::cout << "All UDP LAN multiplayer tests passed.\n";
    return 0;
}

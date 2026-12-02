#ifndef BLOCKHEADS_SRC_NET_PROTOCOL_HPP_
#define BLOCKHEADS_SRC_NET_PROTOCOL_HPP_

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

namespace blockheads {

inline constexpr std::uint32_t kNetMagic = 0x42484E31U;  // "BHN1"
inline constexpr std::uint16_t kDefaultLanPort = 17777U;
inline constexpr std::size_t kPacketHeaderBytes = 14U;
inline constexpr std::size_t kFragmentHeaderBytes = 8U;  // msg_id(4) + idx(2) + count(2)
inline constexpr std::size_t kMaxFragmentPayload = 1080U;
inline constexpr std::size_t kMaxDatagramBytes = 1400U;
inline constexpr std::size_t kMaxReassembledBytes = 4U * 1024U * 1024U;

enum class PacketType : std::uint8_t {
    kAckOnly = 0,
    kLanDiscoverReq = 1,
    kLanDiscoverResp = 2,
    kJoinRequest = 3,
    kJoinAccept = 4,
    kJoinReject = 5,
    kDisconnect = 6,
    kHeartbeat = 7,
    kWorldInit = 8,
    kChunkData = 9,
    kRequestChunk = 10,
    kStateSnapshot = 11,
    kPlayerCommand = 12,
    kServerToast = 13,
};

enum PacketFlags : std::uint8_t {
    kFlagNone = 0U,
    kFlagReliable = 1U << 0U,
    kFlagFragment = 1U << 1U,
};

struct PacketHeader {
    std::uint32_t magic = kNetMagic;
    PacketType type = PacketType::kAckOnly;
    std::uint8_t flags = kFlagNone;
    std::uint16_t seq = 0U;
    std::uint16_t ack = 0U;
    std::uint32_t ack_bits = 0U;
};

struct DecodedMessage {
    PacketType type = PacketType::kAckOnly;
    std::vector<std::uint8_t> payload;
};

class ByteWriter {
public:
    void WriteU8(std::uint8_t v);
    void WriteU16(std::uint16_t v);
    void WriteU32(std::uint32_t v);
    void WriteU64(std::uint64_t v);
    void WriteI32(std::int32_t v);
    void WriteF32(float v);
    void WriteF64(double v);
    void WriteBool(bool v);
    void WriteBytes(const void* data, std::size_t len);
    void WriteString(const std::string& s);

    const std::vector<std::uint8_t>& Data() const noexcept { return buf_; }
    std::vector<std::uint8_t> TakeData() noexcept { return std::move(buf_); }

private:
    std::vector<std::uint8_t> buf_;
};

class ByteReader {
public:
    ByteReader(const std::uint8_t* data, std::size_t size) noexcept
        : data_(data), size_(size) {}
    explicit ByteReader(const std::vector<std::uint8_t>& buf) noexcept
        : data_(buf.data()), size_(buf.size()) {}

    bool ReadU8(std::uint8_t& out) noexcept;
    bool ReadU16(std::uint16_t& out) noexcept;
    bool ReadU32(std::uint32_t& out) noexcept;
    bool ReadU64(std::uint64_t& out) noexcept;
    bool ReadI32(std::int32_t& out) noexcept;
    bool ReadF32(float& out) noexcept;
    bool ReadF64(double& out) noexcept;
    bool ReadBool(bool& out) noexcept;
    bool ReadBytes(void* out, std::size_t len) noexcept;
    bool ReadString(std::string& out, std::size_t max_len = 4096U);

    std::size_t Remaining() const noexcept { return size_ - pos_; }
    bool AtEnd() const noexcept { return pos_ == size_; }

private:
    const std::uint8_t* data_ = nullptr;
    std::size_t size_ = 0U;
    std::size_t pos_ = 0U;
};

// Simple deterministic RLE compression for chunk byte arrays.
std::vector<std::uint8_t> RleCompress(const std::uint8_t* data, std::size_t len);
bool RleDecompress(const std::uint8_t* data,
                   std::size_t len,
                   std::size_t expected_size,
                   std::vector<std::uint8_t>& out);

bool SeqMoreRecent(std::uint16_t a, std::uint16_t b) noexcept;
std::uint16_t SeqDiff(std::uint16_t newer, std::uint16_t older) noexcept;

void EncodeHeader(ByteWriter& w, const PacketHeader& hdr);
bool DecodeHeader(ByteReader& r, PacketHeader& out_hdr) noexcept;

// Per-peer reliable + fragmented UDP channel.
// Produces raw UDP datagrams to transmit and processes incoming datagrams.
class ReliableChannel {
public:
    void Reset() noexcept;

    // Enqueues a message (automatically splits into MTU-safe fragments if reliable & large).
    void QueueMessage(PacketType type,
                      const std::vector<std::uint8_t>& payload,
                      bool reliable,
                      double now_sec);

    // Processes an incoming UDP datagram. Appends any completed messages to out_messages.
    // Returns true if the packet header was valid for this protocol.
    bool OnDatagramReceived(const std::uint8_t* data,
                            std::size_t size,
                            double now_sec,
                            std::vector<DecodedMessage>& out_messages);

    // Collects outgoing datagrams due (new sends, retransmissions, and ACK-only heartbeats).
    void CollectOutgoingDatagrams(double now_sec,
                                  std::vector<std::vector<std::uint8_t>>& out_datagrams);

    bool HasTimedOut(double now_sec, double timeout_sec = 10.0) const noexcept;
    double SmoothedRttMs() const noexcept { return smoothed_rtt_ms_; }
    double LastRecvTime() const noexcept { return last_recv_sec_; }
    std::size_t PendingReliableCount() const noexcept { return unacked_.size(); }

private:
    struct PendingPacket {
        std::uint16_t seq = 0U;
        std::vector<std::uint8_t> wire_bytes;
        double first_sent_sec = 0.0;
        double last_sent_sec = 0.0;
        int send_count = 0;
    };

    struct FragmentAssembly {
        PacketType type = PacketType::kAckOnly;
        std::uint16_t total_count = 0U;
        std::uint16_t received_count = 0U;
        double created_sec = 0.0;
        std::vector<std::vector<std::uint8_t>> parts;
        std::vector<bool> present;
    };

    std::vector<std::uint8_t> BuildWirePacket(PacketType type,
                                              std::uint8_t flags,
                                              std::uint16_t seq,
                                              const std::uint8_t* body,
                                              std::size_t body_len) const;
    void ProcessAckBits(std::uint16_t ack, std::uint32_t ack_bits, double now_sec);
    void RecordReceivedSeq(std::uint16_t seq);
    bool WasReliableSeqSeen(std::uint16_t seq) const noexcept;
    void MarkReliableSeqSeen(std::uint16_t seq);
    void HandleFragment(PacketType type,
                        ByteReader& body,
                        double now_sec,
                        std::vector<DecodedMessage>& out_messages);
    void PruneStaleFragments(double now_sec);

    std::uint16_t next_send_seq_ = 1U;
    std::uint32_t next_msg_id_ = 1U;

    bool has_remote_seq_ = false;
    std::uint16_t remote_seq_ = 0U;
    std::uint32_t remote_ack_bits_ = 0U;

    bool ack_dirty_ = false;
    double last_any_send_sec_ = 0.0;
    double last_recv_sec_ = 0.0;
    double smoothed_rtt_ms_ = 0.0;

    std::deque<PendingPacket> unacked_;
    std::deque<std::vector<std::uint8_t>> unreliable_queue_;
    std::unordered_map<std::uint32_t, FragmentAssembly> assemblies_;

    // Ring buffer for duplicate reliable sequence detection (last 256 reliable seqs).
    std::vector<std::uint16_t> seen_reliable_seqs_;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_NET_PROTOCOL_HPP_

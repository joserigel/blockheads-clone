#include "net_protocol.hpp"

#include <algorithm>

namespace blockheads {

namespace {

constexpr double kRetransmitIntervalSec = 0.12;
constexpr double kMaxRetransmitIntervalSec = 0.60;
constexpr double kAckOnlyDelaySec = 0.04;
constexpr double kFragmentExpirySec = 8.0;
constexpr std::size_t kSeenSeqHistory = 256U;

}  // namespace

void ByteWriter::WriteU8(std::uint8_t v) {
    buf_.push_back(v);
}

void ByteWriter::WriteU16(std::uint16_t v) {
    buf_.push_back(static_cast<std::uint8_t>(v & 0xFFU));
    buf_.push_back(static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void ByteWriter::WriteU32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) {
        buf_.push_back(static_cast<std::uint8_t>((v >> (i * 8)) & 0xFFU));
    }
}

void ByteWriter::WriteU64(std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        buf_.push_back(static_cast<std::uint8_t>((v >> (i * 8)) & 0xFFU));
    }
}

void ByteWriter::WriteI32(std::int32_t v) {
    WriteU32(static_cast<std::uint32_t>(v));
}

void ByteWriter::WriteF32(float v) {
    std::uint32_t bits = 0U;
    std::memcpy(&bits, &v, sizeof(bits));
    WriteU32(bits);
}

void ByteWriter::WriteF64(double v) {
    std::uint64_t bits = 0ULL;
    std::memcpy(&bits, &v, sizeof(bits));
    WriteU64(bits);
}

void ByteWriter::WriteBool(bool v) {
    WriteU8(v ? 1U : 0U);
}

void ByteWriter::WriteBytes(const void* data, std::size_t len) {
    if (len == 0U || data == nullptr) {
        return;
    }
    const auto* ptr = static_cast<const std::uint8_t*>(data);
    buf_.insert(buf_.end(), ptr, ptr + len);
}

void ByteWriter::WriteString(const std::string& s) {
    const std::uint16_t len = static_cast<std::uint16_t>(
        std::min<std::size_t>(s.size(), 65535U));
    WriteU16(len);
    if (len > 0U) {
        WriteBytes(s.data(), len);
    }
}

bool ByteReader::ReadU8(std::uint8_t& out) noexcept {
    if (Remaining() < 1U) {
        return false;
    }
    out = data_[pos_++];
    return true;
}

bool ByteReader::ReadU16(std::uint16_t& out) noexcept {
    if (Remaining() < 2U) {
        return false;
    }
    out = static_cast<std::uint16_t>(data_[pos_]) |
          (static_cast<std::uint16_t>(data_[pos_ + 1U]) << 8U);
    pos_ += 2U;
    return true;
}

bool ByteReader::ReadU32(std::uint32_t& out) noexcept {
    if (Remaining() < 4U) {
        return false;
    }
    out = static_cast<std::uint32_t>(data_[pos_]) |
          (static_cast<std::uint32_t>(data_[pos_ + 1U]) << 8U) |
          (static_cast<std::uint32_t>(data_[pos_ + 2U]) << 16U) |
          (static_cast<std::uint32_t>(data_[pos_ + 3U]) << 24U);
    pos_ += 4U;
    return true;
}

bool ByteReader::ReadU64(std::uint64_t& out) noexcept {
    if (Remaining() < 8U) {
        return false;
    }
    std::uint64_t v = 0ULL;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<std::uint64_t>(data_[pos_ + static_cast<std::size_t>(i)])
             << (i * 8);
    }
    pos_ += 8U;
    out = v;
    return true;
}

bool ByteReader::ReadI32(std::int32_t& out) noexcept {
    std::uint32_t u = 0U;
    if (!ReadU32(u)) {
        return false;
    }
    out = static_cast<std::int32_t>(u);
    return true;
}

bool ByteReader::ReadF32(float& out) noexcept {
    std::uint32_t bits = 0U;
    if (!ReadU32(bits)) {
        return false;
    }
    std::memcpy(&out, &bits, sizeof(out));
    return true;
}

bool ByteReader::ReadF64(double& out) noexcept {
    std::uint64_t bits = 0ULL;
    if (!ReadU64(bits)) {
        return false;
    }
    std::memcpy(&out, &bits, sizeof(out));
    return true;
}

bool ByteReader::ReadBool(bool& out) noexcept {
    std::uint8_t b = 0U;
    if (!ReadU8(b)) {
        return false;
    }
    out = (b != 0U);
    return true;
}

bool ByteReader::ReadBytes(void* out, std::size_t len) noexcept {
    if (Remaining() < len) {
        return false;
    }
    if (len > 0U && out != nullptr) {
        std::memcpy(out, data_ + pos_, len);
    }
    pos_ += len;
    return true;
}

bool ByteReader::ReadString(std::string& out, std::size_t max_len) {
    std::uint16_t len = 0U;
    if (!ReadU16(len) || static_cast<std::size_t>(len) > max_len ||
        Remaining() < len) {
        return false;
    }
    out.assign(reinterpret_cast<const char*>(data_ + pos_), len);
    pos_ += len;
    return true;
}

std::vector<std::uint8_t> RleCompress(const std::uint8_t* data, std::size_t len) {
    std::vector<std::uint8_t> out;
    if (data == nullptr || len == 0U) {
        return out;
    }
    out.reserve(len / 2U + 16U);
    std::size_t i = 0U;
    while (i < len) {
        const std::uint8_t val = data[i];
        std::size_t run = 1U;
        while (i + run < len && data[i + run] == val && run < 255U) {
            ++run;
        }
        out.push_back(static_cast<std::uint8_t>(run));
        out.push_back(val);
        i += run;
    }
    return out;
}

bool RleDecompress(const std::uint8_t* data,
                   std::size_t len,
                   std::size_t expected_size,
                   std::vector<std::uint8_t>& out) {
    if ((len % 2U) != 0U) {
        return false;
    }
    out.clear();
    out.reserve(expected_size);
    for (std::size_t i = 0U; i < len; i += 2U) {
        const std::uint8_t count = data[i];
        const std::uint8_t val = data[i + 1U];
        if (count == 0U || out.size() + count > expected_size) {
            return false;
        }
        out.insert(out.end(), count, val);
    }
    return out.size() == expected_size;
}

bool SeqMoreRecent(std::uint16_t a, std::uint16_t b) noexcept {
    return (a != b) && (static_cast<std::uint16_t>(a - b) < 32768U);
}

std::uint16_t SeqDiff(std::uint16_t newer, std::uint16_t older) noexcept {
    return static_cast<std::uint16_t>(newer - older);
}

void EncodeHeader(ByteWriter& w, const PacketHeader& hdr) {
    w.WriteU32(hdr.magic);
    w.WriteU8(static_cast<std::uint8_t>(hdr.type));
    w.WriteU8(hdr.flags);
    w.WriteU16(hdr.seq);
    w.WriteU16(hdr.ack);
    w.WriteU32(hdr.ack_bits);
}

bool DecodeHeader(ByteReader& r, PacketHeader& out_hdr) noexcept {
    std::uint8_t raw_type = 0U;
    if (!r.ReadU32(out_hdr.magic) || out_hdr.magic != kNetMagic ||
        !r.ReadU8(raw_type) || !r.ReadU8(out_hdr.flags) ||
        !r.ReadU16(out_hdr.seq) || !r.ReadU16(out_hdr.ack) ||
        !r.ReadU32(out_hdr.ack_bits)) {
        return false;
    }
    out_hdr.type = static_cast<PacketType>(raw_type);
    return true;
}

void ReliableChannel::Reset() noexcept {
    next_send_seq_ = 1U;
    next_msg_id_ = 1U;
    has_remote_seq_ = false;
    remote_seq_ = 0U;
    remote_ack_bits_ = 0U;
    ack_dirty_ = false;
    last_any_send_sec_ = 0.0;
    last_recv_sec_ = 0.0;
    smoothed_rtt_ms_ = 0.0;
    unacked_.clear();
    unreliable_queue_.clear();
    assemblies_.clear();
    seen_reliable_seqs_.clear();
}

std::vector<std::uint8_t> ReliableChannel::BuildWirePacket(
    PacketType type,
    std::uint8_t flags,
    std::uint16_t seq,
    const std::uint8_t* body,
    std::size_t body_len) const {
    ByteWriter w;
    PacketHeader hdr;
    hdr.type = type;
    hdr.flags = flags;
    hdr.seq = seq;
    hdr.ack = remote_seq_;
    hdr.ack_bits = remote_ack_bits_;
    EncodeHeader(w, hdr);
    if (body != nullptr && body_len > 0U) {
        w.WriteBytes(body, body_len);
    }
    return w.TakeData();
}

void ReliableChannel::QueueMessage(PacketType type,
                                   const std::vector<std::uint8_t>& payload,
                                   bool reliable,
                                   double now_sec) {
    if (!reliable || payload.size() <= kMaxFragmentPayload) {
        const std::uint16_t seq = next_send_seq_++;
        if (next_send_seq_ == 0U) {
            next_send_seq_ = 1U;
        }
        const std::uint8_t flags = reliable ? kFlagReliable : kFlagNone;
        std::vector<std::uint8_t> wire =
            BuildWirePacket(type, flags, seq, payload.data(), payload.size());
        if (reliable) {
            PendingPacket p;
            p.seq = seq;
            p.wire_bytes = std::move(wire);
            p.first_sent_sec = now_sec;
            p.last_sent_sec = 0.0;
            p.send_count = 0;
            unacked_.push_back(std::move(p));
        } else {
            unreliable_queue_.push_back(std::move(wire));
        }
        return;
    }

    const std::size_t total =
        (payload.size() + kMaxFragmentPayload - 1U) / kMaxFragmentPayload;
    const std::uint32_t msg_id = next_msg_id_++;
    const std::uint16_t frag_count = static_cast<std::uint16_t>(total);
    for (std::uint16_t idx = 0U; idx < frag_count; ++idx) {
        const std::size_t offset =
            static_cast<std::size_t>(idx) * kMaxFragmentPayload;
        const std::size_t chunk_len =
            std::min(kMaxFragmentPayload, payload.size() - offset);
        ByteWriter body;
        body.WriteU32(msg_id);
        body.WriteU16(idx);
        body.WriteU16(frag_count);
        body.WriteBytes(payload.data() + offset, chunk_len);
        const std::vector<std::uint8_t> body_bytes = body.TakeData();

        const std::uint16_t seq = next_send_seq_++;
        if (next_send_seq_ == 0U) {
            next_send_seq_ = 1U;
        }
        PendingPacket p;
        p.seq = seq;
        p.wire_bytes = BuildWirePacket(
            type,
            static_cast<std::uint8_t>(kFlagReliable | kFlagFragment),
            seq,
            body_bytes.data(),
            body_bytes.size());
        p.first_sent_sec = now_sec;
        p.last_sent_sec = 0.0;
        p.send_count = 0;
        unacked_.push_back(std::move(p));
    }
}

void ReliableChannel::ProcessAckBits(std::uint16_t ack,
                                     std::uint32_t ack_bits,
                                     double now_sec) {
    if (ack == 0U) {
        return;
    }
    auto it = unacked_.begin();
    while (it != unacked_.end()) {
        bool acked = false;
        if (it->seq == ack) {
            acked = true;
        } else if (SeqMoreRecent(ack, it->seq)) {
            const std::uint16_t diff = SeqDiff(ack, it->seq);
            if (diff >= 1U && diff <= 32U) {
                acked = ((ack_bits & (1U << (diff - 1U))) != 0U);
            }
        }
        if (acked) {
            if (it->send_count == 1) {
                const double rtt_ms = (now_sec - it->first_sent_sec) * 1000.0;
                if (smoothed_rtt_ms_ <= 0.0) {
                    smoothed_rtt_ms_ = rtt_ms;
                } else {
                    smoothed_rtt_ms_ = smoothed_rtt_ms_ * 0.85 + rtt_ms * 0.15;
                }
            }
            it = unacked_.erase(it);
        } else {
            ++it;
        }
    }
}

void ReliableChannel::RecordReceivedSeq(std::uint16_t seq) {
    if (seq == 0U) {
        return;
    }
    if (!has_remote_seq_) {
        has_remote_seq_ = true;
        remote_seq_ = seq;
        remote_ack_bits_ = 0U;
        return;
    }
    if (seq == remote_seq_) {
        return;
    }
    if (SeqMoreRecent(seq, remote_seq_)) {
        const std::uint16_t diff = SeqDiff(seq, remote_seq_);
        if (diff >= 32U) {
            remote_ack_bits_ = 0U;
        } else {
            remote_ack_bits_ <<= diff;
            remote_ack_bits_ |= (1U << (diff - 1U));
        }
        remote_seq_ = seq;
    } else {
        const std::uint16_t diff = SeqDiff(remote_seq_, seq);
        if (diff >= 1U && diff <= 32U) {
            remote_ack_bits_ |= (1U << (diff - 1U));
        }
    }
}

bool ReliableChannel::WasReliableSeqSeen(std::uint16_t seq) const noexcept {
    for (const std::uint16_t s : seen_reliable_seqs_) {
        if (s == seq) {
            return true;
        }
    }
    return false;
}

void ReliableChannel::MarkReliableSeqSeen(std::uint16_t seq) {
    seen_reliable_seqs_.push_back(seq);
    if (seen_reliable_seqs_.size() > kSeenSeqHistory) {
        seen_reliable_seqs_.erase(seen_reliable_seqs_.begin());
    }
}

void ReliableChannel::HandleFragment(PacketType type,
                                     ByteReader& body,
                                     double now_sec,
                                     std::vector<DecodedMessage>& out_messages) {
    std::uint32_t msg_id = 0U;
    std::uint16_t frag_idx = 0U;
    std::uint16_t frag_count = 0U;
    if (!body.ReadU32(msg_id) || !body.ReadU16(frag_idx) ||
        !body.ReadU16(frag_count) || frag_count == 0U ||
        frag_idx >= frag_count) {
        return;
    }
    if (static_cast<std::size_t>(frag_count) * kMaxFragmentPayload >
        kMaxReassembledBytes) {
        return;
    }

    FragmentAssembly& asm_entry = assemblies_[msg_id];
    if (asm_entry.total_count == 0U) {
        asm_entry.type = type;
        asm_entry.total_count = frag_count;
        asm_entry.created_sec = now_sec;
        asm_entry.parts.resize(frag_count);
        asm_entry.present.assign(frag_count, false);
    } else if (asm_entry.total_count != frag_count || asm_entry.type != type) {
        return;
    }

    if (!asm_entry.present[frag_idx]) {
        const std::size_t rem = body.Remaining();
        std::vector<std::uint8_t> part(rem);
        if (rem > 0U && !body.ReadBytes(part.data(), rem)) {
            return;
        }
        asm_entry.parts[frag_idx] = std::move(part);
        asm_entry.present[frag_idx] = true;
        ++asm_entry.received_count;
    }

    if (asm_entry.received_count == asm_entry.total_count) {
        DecodedMessage msg;
        msg.type = asm_entry.type;
        std::size_t total_len = 0U;
        for (const auto& p : asm_entry.parts) {
            total_len += p.size();
        }
        msg.payload.reserve(total_len);
        for (const auto& p : asm_entry.parts) {
            msg.payload.insert(msg.payload.end(), p.begin(), p.end());
        }
        assemblies_.erase(msg_id);
        out_messages.push_back(std::move(msg));
    }
}

void ReliableChannel::PruneStaleFragments(double now_sec) {
    auto it = assemblies_.begin();
    while (it != assemblies_.end()) {
        if (now_sec - it->second.created_sec > kFragmentExpirySec) {
            it = assemblies_.erase(it);
        } else {
            ++it;
        }
    }
}

bool ReliableChannel::OnDatagramReceived(
    const std::uint8_t* data,
    std::size_t size,
    double now_sec,
    std::vector<DecodedMessage>& out_messages) {
    if (data == nullptr || size < kPacketHeaderBytes) {
        return false;
    }
    ByteReader r(data, size);
    PacketHeader hdr{};
    if (!DecodeHeader(r, hdr)) {
        return false;
    }

    if (last_recv_sec_ <= 0.0 || now_sec > last_recv_sec_) {
        last_recv_sec_ = now_sec;
    }
    ProcessAckBits(hdr.ack, hdr.ack_bits, now_sec);
    RecordReceivedSeq(hdr.seq);

    const bool is_reliable = (hdr.flags & kFlagReliable) != 0U;
    const bool is_fragment = (hdr.flags & kFlagFragment) != 0U;
    if (is_reliable) {
        ack_dirty_ = true;
        if (WasReliableSeqSeen(hdr.seq)) {
            return true;
        }
        MarkReliableSeqSeen(hdr.seq);
    }

    if (hdr.type == PacketType::kAckOnly) {
        return true;
    }

    if (is_fragment) {
        HandleFragment(hdr.type, r, now_sec, out_messages);
        PruneStaleFragments(now_sec);
        return true;
    }

    DecodedMessage msg;
    msg.type = hdr.type;
    const std::size_t rem = r.Remaining();
    msg.payload.resize(rem);
    if (rem > 0U && !r.ReadBytes(msg.payload.data(), rem)) {
        return false;
    }
    out_messages.push_back(std::move(msg));
    return true;
}

void ReliableChannel::CollectOutgoingDatagrams(
    double now_sec,
    std::vector<std::vector<std::uint8_t>>& out_datagrams) {
    bool sent_any = false;

    for (auto& pkt : unacked_) {
        const double interval = std::min(
            kMaxRetransmitIntervalSec,
            kRetransmitIntervalSec * static_cast<double>(std::max(1, pkt.send_count)));
        if (pkt.send_count == 0 || (now_sec - pkt.last_sent_sec) >= interval) {
            // Refresh ACK header fields on send/retransmit so peer gets latest ACKs.
            if (pkt.wire_bytes.size() >= kPacketHeaderBytes) {
                ByteWriter hdr_patch;
                hdr_patch.WriteU16(remote_seq_);
                hdr_patch.WriteU32(remote_ack_bits_);
                std::memcpy(pkt.wire_bytes.data() + 8U,
                            hdr_patch.Data().data(),
                            6U);
            }
            pkt.last_sent_sec = now_sec;
            ++pkt.send_count;
            out_datagrams.push_back(pkt.wire_bytes);
            sent_any = true;
        }
    }

    while (!unreliable_queue_.empty()) {
        std::vector<std::uint8_t> wire = std::move(unreliable_queue_.front());
        unreliable_queue_.pop_front();
        if (wire.size() >= kPacketHeaderBytes) {
            ByteWriter hdr_patch;
            hdr_patch.WriteU16(remote_seq_);
            hdr_patch.WriteU32(remote_ack_bits_);
            std::memcpy(wire.data() + 8U, hdr_patch.Data().data(), 6U);
        }
        out_datagrams.push_back(std::move(wire));
        sent_any = true;
    }

    if (sent_any) {
        ack_dirty_ = false;
        last_any_send_sec_ = now_sec;
    } else if (ack_dirty_ && (now_sec - last_any_send_sec_) >= kAckOnlyDelaySec) {
        out_datagrams.push_back(
            BuildWirePacket(PacketType::kAckOnly, kFlagNone, 0U, nullptr, 0U));
        ack_dirty_ = false;
        last_any_send_sec_ = now_sec;
    }
}

bool ReliableChannel::HasTimedOut(double now_sec,
                                  double timeout_sec) const noexcept {
    if (last_recv_sec_ <= 0.0) {
        return false;
    }
    return (now_sec - last_recv_sec_) > timeout_sec;
}

}  // namespace blockheads

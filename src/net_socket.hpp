#ifndef BLOCKHEADS_SRC_NET_SOCKET_HPP_
#define BLOCKHEADS_SRC_NET_SOCKET_HPP_

#include <cstddef>
#include <cstdint>
#include <string>

namespace blockheads {

struct NetAddress {
    std::uint32_t ip_host = 0U;  // Host byte order IPv4 (e.g. 0x7F000001 = 127.0.0.1).
    std::uint16_t port = 0U;     // Host byte order UDP port.

    bool IsValid() const noexcept { return port != 0U; }
    bool operator==(const NetAddress& other) const noexcept {
        return ip_host == other.ip_host && port == other.port;
    }
    bool operator!=(const NetAddress& other) const noexcept {
        return !(*this == other);
    }

    std::string ToString() const;

    static NetAddress Loopback(std::uint16_t port) noexcept;
    static NetAddress Broadcast(std::uint16_t port) noexcept;
    static NetAddress Any(std::uint16_t port) noexcept;
    static bool Parse(const std::string& text,
                      std::uint16_t default_port,
                      NetAddress& out_addr) noexcept;
};

struct NetAddressHash {
    std::size_t operator()(const NetAddress& a) const noexcept {
        return (static_cast<std::size_t>(a.ip_host) << 16U) ^
               static_cast<std::size_t>(a.port);
    }
};

// Cross-platform non-blocking IPv4 UDP socket wrapper (POSIX + Winsock2).
class UdpSocket {
public:
    UdpSocket() noexcept = default;
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;
    UdpSocket(UdpSocket&& other) noexcept;
    UdpSocket& operator=(UdpSocket&& other) noexcept;

    bool Open(std::uint16_t bind_port, bool enable_broadcast = true) noexcept;
    void Close() noexcept;

    bool IsOpen() const noexcept;
    std::uint16_t LocalPort() const noexcept;

    bool SendTo(const NetAddress& dst,
                const void* data,
                std::size_t size) const noexcept;
    // Returns bytes received (>0), 0 if would block, or -1 on error.
    int RecvFrom(NetAddress& out_src,
                 void* buffer,
                 std::size_t capacity) const noexcept;

private:
#if defined(_WIN32)
    std::uintptr_t handle_ = ~static_cast<std::uintptr_t>(0);
#else
    int handle_ = -1;
#endif
    std::uint16_t local_port_ = 0U;
    bool network_ref_acquired_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_NET_SOCKET_HPP_

#include "net_socket.hpp"

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace blockheads {

namespace {

#if defined(_WIN32)
constexpr std::uintptr_t kInvalidSock = static_cast<std::uintptr_t>(INVALID_SOCKET);
int g_wsa_refcount = 0;

bool AcquireNetworkRuntime() noexcept {
    if (g_wsa_refcount == 0) {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return false;
        }
    }
    ++g_wsa_refcount;
    return true;
}

void ReleaseNetworkRuntime() noexcept {
    if (g_wsa_refcount > 0) {
        --g_wsa_refcount;
        if (g_wsa_refcount == 0) {
            WSACleanup();
        }
    }
}
#else
constexpr int kInvalidSock = -1;
bool AcquireNetworkRuntime() noexcept { return true; }
void ReleaseNetworkRuntime() noexcept {}
#endif

sockaddr_in ToSockAddr(const NetAddress& addr) noexcept {
    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(addr.port);
    sa.sin_addr.s_addr = htonl(addr.ip_host);
    return sa;
}

NetAddress FromSockAddr(const sockaddr_in& sa) noexcept {
    NetAddress out;
    out.ip_host = ntohl(sa.sin_addr.s_addr);
    out.port = ntohs(sa.sin_port);
    return out;
}

bool ParseIpv4Text(const std::string& host, std::uint32_t& out_ip_host) noexcept {
    if (host == "localhost") {
        out_ip_host = 0x7F000001U;
        return true;
    }
    in_addr addr{};
    if (inet_pton(AF_INET, host.c_str(), &addr) == 1) {
        out_ip_host = ntohl(addr.s_addr);
        return true;
    }
    return false;
}

}  // namespace

std::string NetAddress::ToString() const {
    const std::uint32_t a = (ip_host >> 24U) & 0xFFU;
    const std::uint32_t b = (ip_host >> 16U) & 0xFFU;
    const std::uint32_t c = (ip_host >> 8U) & 0xFFU;
    const std::uint32_t d = ip_host & 0xFFU;
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u",
                  static_cast<unsigned>(a),
                  static_cast<unsigned>(b),
                  static_cast<unsigned>(c),
                  static_cast<unsigned>(d),
                  static_cast<unsigned>(port));
    return std::string(buf);
}

NetAddress NetAddress::Loopback(std::uint16_t port) noexcept {
    return NetAddress{0x7F000001U, port};
}

NetAddress NetAddress::Broadcast(std::uint16_t port) noexcept {
    return NetAddress{0xFFFFFFFFU, port};
}

NetAddress NetAddress::Any(std::uint16_t port) noexcept {
    return NetAddress{0U, port};
}

bool NetAddress::Parse(const std::string& text,
                       std::uint16_t default_port,
                       NetAddress& out_addr) noexcept {
    if (text.empty()) {
        return false;
    }
    const std::size_t colon = text.find(':');
    std::string host = text;
    std::uint16_t port = default_port;
    if (colon != std::string::npos) {
        host = text.substr(0, colon);
        const std::string port_str = text.substr(colon + 1);
        if (port_str.empty()) {
            return false;
        }
        char* end = nullptr;
        const unsigned long parsed_port = std::strtoul(port_str.c_str(), &end, 10);
        if (end == port_str.c_str() || *end != '\0' || parsed_port == 0UL ||
            parsed_port > 65535UL) {
            return false;
        }
        port = static_cast<std::uint16_t>(parsed_port);
    }
    if (port == 0U) {
        return false;
    }
    std::uint32_t ip_host = 0U;
    if (!ParseIpv4Text(host, ip_host)) {
        return false;
    }
    out_addr = NetAddress{ip_host, port};
    return true;
}

UdpSocket::~UdpSocket() {
    Close();
}

UdpSocket::UdpSocket(UdpSocket&& other) noexcept
    : handle_(other.handle_),
      local_port_(other.local_port_),
      network_ref_acquired_(other.network_ref_acquired_) {
    other.handle_ = kInvalidSock;
    other.local_port_ = 0U;
    other.network_ref_acquired_ = false;
}

UdpSocket& UdpSocket::operator=(UdpSocket&& other) noexcept {
    if (this != &other) {
        Close();
        handle_ = other.handle_;
        local_port_ = other.local_port_;
        network_ref_acquired_ = other.network_ref_acquired_;
        other.handle_ = kInvalidSock;
        other.local_port_ = 0U;
        other.network_ref_acquired_ = false;
    }
    return *this;
}

bool UdpSocket::Open(std::uint16_t bind_port, bool enable_broadcast) noexcept {
    Close();
    if (!AcquireNetworkRuntime()) {
        return false;
    }
    network_ref_acquired_ = true;

#if defined(_WIN32)
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        Close();
        return false;
    }
    handle_ = static_cast<std::uintptr_t>(sock);

    u_long non_blocking = 1;
    if (ioctlsocket(sock, FIONBIO, &non_blocking) != 0) {
        Close();
        return false;
    }
#else
    const int sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        Close();
        return false;
    }
    handle_ = sock;

    const int flags = ::fcntl(sock, F_GETFL, 0);
    if (flags < 0 || ::fcntl(sock, F_SETFL, flags | O_NONBLOCK) < 0) {
        Close();
        return false;
    }
#endif

    const int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    if (enable_broadcast) {
        const int bcast = 1;
        setsockopt(sock, SOL_SOCKET, SO_BROADCAST,
                   reinterpret_cast<const char*>(&bcast), sizeof(bcast));
    }

    // Increase socket buffers so bursts of chunk fragments don't drop locally.
    const int buf_bytes = 512 * 1024;
    setsockopt(sock, SOL_SOCKET, SO_RCVBUF,
               reinterpret_cast<const char*>(&buf_bytes), sizeof(buf_bytes));
    setsockopt(sock, SOL_SOCKET, SO_SNDBUF,
               reinterpret_cast<const char*>(&buf_bytes), sizeof(buf_bytes));

    const sockaddr_in sa = ToSockAddr(NetAddress::Any(bind_port));
    if (bind(sock, reinterpret_cast<const sockaddr*>(&sa),
             static_cast<int>(sizeof(sa))) != 0) {
        Close();
        return false;
    }

    sockaddr_in bound{};
#if defined(_WIN32)
    int bound_len = static_cast<int>(sizeof(bound));
#else
    socklen_t bound_len = static_cast<socklen_t>(sizeof(bound));
#endif
    if (getsockname(sock, reinterpret_cast<sockaddr*>(&bound), &bound_len) == 0) {
        local_port_ = ntohs(bound.sin_port);
    } else {
        local_port_ = bind_port;
    }
    return true;
}

void UdpSocket::Close() noexcept {
    if (handle_ != kInvalidSock) {
#if defined(_WIN32)
        closesocket(static_cast<SOCKET>(handle_));
#else
        ::close(handle_);
#endif
        handle_ = kInvalidSock;
    }
    local_port_ = 0U;
    if (network_ref_acquired_) {
        ReleaseNetworkRuntime();
        network_ref_acquired_ = false;
    }
}

bool UdpSocket::IsOpen() const noexcept {
    return handle_ != kInvalidSock;
}

std::uint16_t UdpSocket::LocalPort() const noexcept {
    return local_port_;
}

bool UdpSocket::SendTo(const NetAddress& dst,
                       const void* data,
                       std::size_t size) const noexcept {
    if (!IsOpen() || data == nullptr || size == 0U || !dst.IsValid()) {
        return false;
    }
    const sockaddr_in sa = ToSockAddr(dst);
#if defined(_WIN32)
    const int sent = sendto(static_cast<SOCKET>(handle_),
                            static_cast<const char*>(data),
                            static_cast<int>(size),
                            0,
                            reinterpret_cast<const sockaddr*>(&sa),
                            static_cast<int>(sizeof(sa)));
    return sent == static_cast<int>(size);
#else
    const ssize_t sent = ::sendto(handle_,
                                  data,
                                  size,
                                  0,
                                  reinterpret_cast<const sockaddr*>(&sa),
                                  static_cast<socklen_t>(sizeof(sa)));
    return sent == static_cast<ssize_t>(size);
#endif
}

int UdpSocket::RecvFrom(NetAddress& out_src,
                        void* buffer,
                        std::size_t capacity) const noexcept {
    if (!IsOpen() || buffer == nullptr || capacity == 0U) {
        return -1;
    }
    sockaddr_in sa{};
#if defined(_WIN32)
    int sa_len = static_cast<int>(sizeof(sa));
    const int n = recvfrom(static_cast<SOCKET>(handle_),
                           static_cast<char*>(buffer),
                           static_cast<int>(capacity),
                           0,
                           reinterpret_cast<sockaddr*>(&sa),
                           &sa_len);
    if (n == SOCKET_ERROR) {
        const int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK || err == WSAECONNRESET) {
            return 0;
        }
        return -1;
    }
    out_src = FromSockAddr(sa);
    return n;
#else
    socklen_t sa_len = static_cast<socklen_t>(sizeof(sa));
    const ssize_t n = ::recvfrom(handle_,
                                 buffer,
                                 capacity,
                                 0,
                                 reinterpret_cast<sockaddr*>(&sa),
                                 &sa_len);
    if (n < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN || errno == ECONNREFUSED) {
            return 0;
        }
        return -1;
    }
    out_src = FromSockAddr(sa);
    return static_cast<int>(n);
#endif
}

}  // namespace blockheads

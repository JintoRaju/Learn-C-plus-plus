#pragma once

// Linux/POSIX helpers shared by the networking lessons. Each lesson remains
// independently compilable, with no external library dependencies.
#include <arpa/inet.h>
#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <utility>

namespace lesson_net {
[[noreturn]] inline void fail(const char* operation) {
    throw std::system_error(errno, std::generic_category(), operation);
}

class Socket {
    int fd_ = -1;
public:
    explicit Socket(int fd = -1) noexcept : fd_(fd) {}
    ~Socket() { if (fd_ >= 0) ::close(fd_); }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) {
            if (fd_ >= 0) ::close(fd_);
            fd_ = std::exchange(other.fd_, -1);
        }
        return *this;
    }
    int get() const noexcept { return fd_; }
};

inline Socket open_socket(int family, int type) {
    int fd = ::socket(family, type, 0);
    if (fd < 0) fail("socket");
    return Socket{fd};
}

inline sockaddr_in loopback(int port) {
    if (port < 1 || port > 65535) throw std::invalid_argument("invalid port");
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<unsigned short>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return addr;
}

inline void set_nonblocking(int fd) {
    const int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) fail("fcntl");
}

inline void set_timeouts(int fd) {
    const timeval timeout{5, 0};
    if (::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 ||
        ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0)
        fail("setsockopt timeout");
}

inline Socket tcp_listener(int port, int backlog = 16) {
    auto listener = open_socket(AF_INET, SOCK_STREAM);
    const int enabled = 1;
    if (::setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) < 0)
        fail("setsockopt SO_REUSEADDR");
    const auto addr = loopback(port);
    if (::bind(listener.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        fail("bind");
    if (::listen(listener.get(), backlog) < 0) fail("listen");
    return listener;
}

inline Socket accept_client(int listener) {
    int fd;
    do { fd = ::accept(listener, nullptr, nullptr); } while (fd < 0 && errno == EINTR);
    if (fd < 0) fail("accept");
    auto client = Socket{fd};
    set_timeouts(fd);
    return client;
}

inline Socket tcp_client(int port) {
    auto client = open_socket(AF_INET, SOCK_STREAM);
    set_timeouts(client.get());
    const auto addr = loopback(port);
    if (::connect(client.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        fail("connect");
    return client;
}

inline ssize_t receive(int fd, char* buffer, std::size_t size) {
    ssize_t n;
    do { n = ::recv(fd, buffer, size, 0); } while (n < 0 && errno == EINTR);
    return n;
}

inline void send_all(int fd, std::string_view bytes) {
    // Blocking sockets: send() may accept fewer bytes than requested.
    while (!bytes.empty()) {
        const auto n = ::send(fd, bytes.data(), bytes.size(), MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail("send");
        if (n == 0) throw std::runtime_error("send made no progress");
        bytes.remove_prefix(static_cast<std::size_t>(n));
    }
}

inline void echo_stream(int fd) {
    char buffer[1024];
    while (true) {
        const auto n = receive(fd, buffer, sizeof(buffer));
        if (n == 0) return;  // orderly peer shutdown
        if (n < 0) fail("recv");
        send_all(fd, {buffer, static_cast<std::size_t>(n)});
    }
}

inline std::string echo_request(int fd, std::string_view message) {
    // Send a small chunk and read exactly its echoed length before sending
    // more. TCP is a byte stream; recv() has no message-boundary guarantee.
    std::string reply;
    while (!message.empty()) {
        const auto part = message.substr(0, 1024);
        send_all(fd, part);
        std::size_t remaining = part.size();
        char buffer[1024];
        while (remaining) {
            const auto n = receive(fd, buffer, remaining);
            if (n < 0) fail("recv");
            if (n == 0) throw std::runtime_error("peer closed before complete echo");
            reply.append(buffer, static_cast<std::size_t>(n));
            remaining -= static_cast<std::size_t>(n);
        }
        message.remove_prefix(part.size());
    }
    return reply;
}

inline void wait_ready(int fd, short events) {
    pollfd item{fd, events, 0};
    int result;
    do { result = ::poll(&item, 1, 5000); } while (result < 0 && errno == EINTR);
    if (result < 0) fail("poll");
    if (result == 0) throw std::runtime_error("I/O readiness timeout");
}
} // namespace lesson_net

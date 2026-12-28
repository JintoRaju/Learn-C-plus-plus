#include <cstddef>
#include "../socket_utils.hpp"
#include <iostream>
#include <string>

// UDP is datagram-oriented, connectionless, and may lose, duplicate or reorder
// packets. Each recvfrom() receives one datagram, not a stream of bytes.
constexpr int PORT = 8080;
constexpr std::size_t BUFFER_SIZE = 1024;

void udp_server() {
    auto socket = lesson_net::open_socket(AF_INET, SOCK_DGRAM);
    const auto addr = lesson_net::loopback(PORT);
    if (::bind(socket.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        lesson_net::fail("bind");
    std::cout << "UDP server on 127.0.0.1:" << PORT << std::endl;
    char buffer[BUFFER_SIZE];
    while (true) {
        sockaddr_in peer{};
        socklen_t len = sizeof(peer);
        // On Linux MSG_TRUNC reports the original datagram length. Drop oversized
        // packets instead of treating partial data as a complete message.
        const auto n = ::recvfrom(socket.get(), buffer, sizeof(buffer), MSG_TRUNC,
                                  reinterpret_cast<sockaddr*>(&peer), &len);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) lesson_net::fail("recvfrom");
        if (static_cast<std::size_t>(n) > sizeof(buffer)) continue;
        const auto sent = ::sendto(socket.get(), buffer, static_cast<std::size_t>(n), 0,
                                   reinterpret_cast<const sockaddr*>(&peer), len);
        if (sent != n) std::cerr << "UDP echo failed\n";
    }
}

void udp_client(const std::string& msg) {
    if (msg.size() > BUFFER_SIZE) throw std::invalid_argument("maximum datagram size: 1024 bytes");
    auto socket = lesson_net::open_socket(AF_INET, SOCK_DGRAM);
    lesson_net::set_timeouts(socket.get());
    const auto addr = lesson_net::loopback(PORT);
    // UDP connect chooses the permitted remote peer; it does not perform a TCP
    // handshake or make delivery reliable.
    if (::connect(socket.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        lesson_net::fail("connect");
    const auto sent = ::send(socket.get(), msg.data(), msg.size(), 0);
    if (sent < 0) lesson_net::fail("send");
    if (static_cast<std::size_t>(sent) != msg.size()) throw std::runtime_error("short datagram");
    char buffer[BUFFER_SIZE];
    const auto n = ::recv(socket.get(), buffer, sizeof(buffer), MSG_TRUNC);
    if (n < 0) lesson_net::fail("recv");
    if (static_cast<std::size_t>(n) > sizeof(buffer)) throw std::runtime_error("truncated datagram");
    std::cout << "Echo: " << std::string_view(buffer, static_cast<std::size_t>(n)) << '\n';
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") udp_server();
        else if (argc == 3 && std::string(argv[1]) == "client") udp_client(argv[2]);
        else std::cout << "Usage: " << argv[0] << " server | client <message>\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

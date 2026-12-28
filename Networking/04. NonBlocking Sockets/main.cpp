#include <cstddef>
#include "../socket_utils.hpp"
#include <iostream>
#include <string>

/*
================================================================================
NETWORKING_04_NONBLOCKING_SOCKETS.CPP
================================================================================
WHY DO WE NEED THIS TOPIC?
--------------------------------------------------------------------------------
O By default, socket I/O is *blocking*
    - recv() blocks until data arrives
    - accept() blocks until a client connects

O But in many cases, we need to:
    - Avoid blocking the main thread
    - Handle multiple sockets concurrently (e.g., in GUI apps, servers)
    - Integrate with event loops (select/poll/epoll)

O Non-blocking sockets solve this by letting syscalls return immediately.

================================================================================
TOPICS COVERED:
1. How to set O_NONBLOCK using fcntl()
2. Behavior of recv() and accept() in non-blocking mode
3. What errors to expect and how to handle them
================================================================================
*/

constexpr int PORT = 9091;

void nonblocking_tcp_server() {
    auto listener = lesson_net::tcp_listener(PORT);
    lesson_net::set_nonblocking(listener.get());
    std::cout << "Nonblocking server on 127.0.0.1:" << PORT << std::endl;

    // EAGAIN / EWOULDBLOCK means try again when the descriptor is ready.
    int fd;
    while ((fd = ::accept(listener.get(), nullptr, nullptr)) < 0) {
        if (errno == EINTR) continue;
        if (errno != EAGAIN && errno != EWOULDBLOCK) lesson_net::fail("accept");
        lesson_net::wait_ready(listener.get(), POLLIN);
    }
    lesson_net::Socket client{fd};
    lesson_net::set_nonblocking(fd);

    char buffer[1024];
    while (true) {
        const auto n = lesson_net::receive(fd, buffer, sizeof(buffer));
        if (n == 0) break;
        if (n < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) lesson_net::fail("recv");
            lesson_net::wait_ready(fd, POLLIN);
            continue;
        }
        // Keep unsent bytes until the socket becomes writable again.
        std::string_view pending(buffer, static_cast<std::size_t>(n));
        while (!pending.empty()) {
            auto sent = ::send(fd, pending.data(), pending.size(), MSG_NOSIGNAL);
            if (sent > 0) pending.remove_prefix(static_cast<std::size_t>(sent));
            else if (sent < 0 && errno == EINTR) continue;
            else if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
                lesson_net::wait_ready(fd, POLLOUT);
            else if (sent < 0) lesson_net::fail("send");
            else throw std::runtime_error("send made no progress");
        }
    }
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") nonblocking_tcp_server();
        else if (argc == 3 && std::string(argv[1]) == "client") {
            auto client = lesson_net::tcp_client(PORT);
            std::cout << "Echo: " << lesson_net::echo_request(client.get(), argv[2]) << '\n';
        } else std::cout << "Usage: " << argv[0] << " server | client <message>\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// This is a single-connection demo, not a multi-client event loop.
// poll() lets us wait for readiness instead of repeatedly sleeping and trying.

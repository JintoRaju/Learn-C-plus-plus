#include <cstddef>
#include <utility>
#include "../socket_utils.hpp"
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <sys/select.h>

// Both implementations multiplex readiness for multiple clients in one thread.
// Each client has at most one 1024-byte pending echo. Stop reading while there
// is pending output; this bounds memory and handles backpressure/partial sends.
using lesson_net::Socket;
constexpr int PORT = 9092;
constexpr std::size_t MAX_CLIENTS = 32;

struct Client {
    Socket socket;
    std::string pending;
};

using Clients = std::map<int, Client>;

bool process(Client& client, bool readable, bool writable) {
    const int fd = client.socket.get();
    if (writable && !client.pending.empty()) {
        auto n = ::send(fd, client.pending.data(), client.pending.size(), MSG_NOSIGNAL);
        if (n > 0) client.pending.erase(0, static_cast<std::size_t>(n));
        else if (n == 0 || (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK))
            return false;
    }
    if (readable && client.pending.empty()) {
        char buffer[1024];
        const auto n = lesson_net::receive(fd, buffer, sizeof(buffer));
        if (n > 0) client.pending.assign(buffer, static_cast<std::size_t>(n));
        else if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) return false;
    }
    return true;
}

void accept_new(int listener, Clients& clients, bool use_select) {
    const int fd = ::accept(listener, nullptr, nullptr);
    if (fd < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) return;
        lesson_net::fail("accept");
    }
    Socket socket{fd};
    // FD_SET is undefined for a descriptor at or above FD_SETSIZE.
    if (clients.size() >= MAX_CLIENTS || (use_select && fd >= FD_SETSIZE)) return;
    lesson_net::set_nonblocking(fd);
    clients.emplace(fd, Client{std::move(socket), {}});
}

void server_using_select(int listener) {
    if (listener >= FD_SETSIZE) throw std::runtime_error("listener exceeds FD_SETSIZE");
    Clients clients;
    while (true) {
        fd_set reads, writes;
        FD_ZERO(&reads);
        FD_ZERO(&writes);
        FD_SET(listener, &reads);
        int maximum = listener;
        for (const auto& [fd, client] : clients) {
            if (client.pending.empty()) FD_SET(fd, &reads);
            else FD_SET(fd, &writes);
            maximum = std::max(maximum, fd);
        }
        // select modifies the fd_sets, so rebuild them on each iteration.
        if (::select(maximum + 1, &reads, &writes, nullptr, nullptr) < 0) {
            if (errno == EINTR) continue;
            lesson_net::fail("select");
        }
        for (auto it = clients.begin(); it != clients.end();) {
            if (!process(it->second, FD_ISSET(it->first, &reads), FD_ISSET(it->first, &writes)))
                it = clients.erase(it);
            else ++it;
        }
        if (FD_ISSET(listener, &reads)) accept_new(listener, clients, true);
    }
}

void server_using_poll(int listener) {
    Clients clients;
    while (true) {
        // poll uses an array of descriptors, not fd_set / maximum fd.
        std::vector<pollfd> ready{{listener, POLLIN, 0}};
        for (const auto& [fd, client] : clients)
            ready.push_back({fd, static_cast<short>(client.pending.empty() ? POLLIN : POLLOUT), 0});
        if (::poll(ready.data(), ready.size(), -1) < 0) {
            if (errno == EINTR) continue;
            lesson_net::fail("poll");
        }
        if (ready[0].revents & (POLLERR | POLLHUP | POLLNVAL))
            throw std::runtime_error("listener error");
        for (std::size_t i = 1; i < ready.size(); ++i) {
            auto [fd, events, revents] = ready[i];
            (void)events;
            auto& client = clients.at(fd);
            if ((revents & (POLLERR | POLLNVAL)) ||
                !process(client, revents & (POLLIN | POLLHUP),
                         revents & (POLLOUT | POLLHUP)))
                clients.erase(fd);
        }
        if (ready[0].revents & POLLIN) accept_new(listener, clients, false);
    }
}

int main(int argc, char* argv[]) {
    try {
        if (argc != 2 || (std::string(argv[1]) != "select" && std::string(argv[1]) != "poll")) {
            std::cout << "Usage: " << argv[0] << " select | poll\n";
            return 0;
        }
        auto listener = lesson_net::tcp_listener(PORT);
        lesson_net::set_nonblocking(listener.get());
        std::cout << argv[1] << " server on 127.0.0.1:" << PORT << std::endl;
        if (std::string(argv[1]) == "select") server_using_select(listener.get());
        else server_using_poll(listener.get());
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// select has an FD_SETSIZE limit; poll avoids that limit but still scans the
// descriptor array. Both remain limited by OS resources; epoll is Linux-specific.
// These local demos run until stopped; production servers need idle timeouts,
// graceful shutdown, authentication and additional operational limits.

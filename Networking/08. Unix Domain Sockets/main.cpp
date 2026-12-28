#include "../socket_utils.hpp"
#include <cstring>
#include <iostream>
#include <string>
#include <sys/un.h>

// Unix domain sockets are local IPC. Use a private working directory for this
// lesson. Do not unlink an arbitrary pre-existing path before binding.
constexpr const char* SOCKET_PATH = "./learn_cpp_uds.sock";

sockaddr_un address() {
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    static_assert(sizeof("./learn_cpp_uds.sock") <= sizeof(addr.sun_path));
    std::memcpy(addr.sun_path, SOCKET_PATH, std::strlen(SOCKET_PATH) + 1);
    return addr;
}

struct SocketPathCleanup {
    ~SocketPathCleanup() { ::unlink(SOCKET_PATH); }
};

void uds_server() {
    auto server = lesson_net::open_socket(AF_UNIX, SOCK_STREAM);
    auto addr = address();
    if (::bind(server.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        lesson_net::fail("bind (choose a clean private directory)");
    SocketPathCleanup cleanup; // only unlink after successful bind
    if (::listen(server.get(), 1) < 0) lesson_net::fail("listen");
    std::cout << "UDS listening at " << SOCKET_PATH << std::endl;
    auto client = lesson_net::accept_client(server.get());
    lesson_net::echo_stream(client.get());
}

void uds_client(const std::string& msg) {
    auto client = lesson_net::open_socket(AF_UNIX, SOCK_STREAM);
    lesson_net::set_timeouts(client.get());
    auto addr = address();
    if (::connect(client.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
        lesson_net::fail("connect");
    std::cout << "Echo: " << lesson_net::echo_request(client.get(), msg) << '\n';
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") uds_server();
        else if (argc == 3 && std::string(argv[1]) == "client") uds_client(argv[2]);
        else std::cout << "Usage: " << argv[0] << " server | client <message>\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// After a forced termination, manually remove a stale socket only after
// verifying that no running server owns it. File permissions influence access.

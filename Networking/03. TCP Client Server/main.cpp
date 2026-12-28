#include "../socket_utils.hpp"
#include <iostream>
#include <string>

/*
WHY DO WE NEED THIS TOPIC?
--------------------------------------------------------------------------------
 TCP (Transmission Control Protocol) is reliable and ordered
 Used in web servers, SSH, FTP, HTTPS — almost everything critical
 Unlike UDP, TCP ensures data is delivered intact and in order

This program demonstrates:
 TCP server that accepts incoming connections and echoes back messages
 TCP client that connects, sends message, and waits for response

================================================================================
TOPICS COVERED:
1. Server side: socket(), bind(), listen(), accept(), send(), recv()
2. Client side: socket(), connect(), send(), recv()
3. Connection-oriented behavior
================================================================================
*/

constexpr int PORT = 9090;

void tcp_server() {
    auto listener = lesson_net::tcp_listener(PORT);
    std::cout << "TCP server listening on 127.0.0.1:" << PORT << std::endl;
    auto client = lesson_net::accept_client(listener.get());
    lesson_net::echo_stream(client.get());
}

void tcp_client(const std::string& message) {
    auto client = lesson_net::tcp_client(PORT);
    const auto reply = lesson_net::echo_request(client.get(), message);
    std::cout << "Echo: " << reply << '\n';
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") tcp_server();
        else if (argc == 3 && std::string(argv[1]) == "client") tcp_client(argv[2]);
        else std::cout << "Usage: " << argv[0] << " server | client <message>\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// TCP delivers an ordered byte stream, not application messages. recv() may
// read part of a message or several together. A client and server need an
// agreed framing protocol. This echo example uses exact byte counts on the
// client and streams chunks on the server. Socket RAII closes descriptors.

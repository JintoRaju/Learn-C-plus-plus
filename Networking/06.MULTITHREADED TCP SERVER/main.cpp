#include <cstddef>
#include <utility>
#include "../socket_utils.hpp"
#include <algorithm>
#include <atomic>
#include <iostream>
#include <memory>
#include <syncstream>
#include <thread>
#include <vector>

// One thread per client (bounded for this lesson). The worker owns its socket;
// jthread joins automatically. Finished workers are reclaimed on new accepts.
constexpr int PORT = 9093;
constexpr std::size_t MAX_CLIENTS = 16;

struct Worker {
    std::shared_ptr<std::atomic_bool> done;
    std::jthread thread;
};

void multithreaded_tcp_server() {
    auto listener = lesson_net::tcp_listener(PORT);
    std::vector<Worker> workers;
    workers.reserve(MAX_CLIENTS);
    std::cout << "Thread-per-client server on 127.0.0.1:" << PORT << std::endl;
    while (true) {
        auto client = lesson_net::accept_client(listener.get());
        std::erase_if(workers, [](const Worker& w) { return w.done->load(); });
        if (workers.size() >= MAX_CLIENTS) {
            std::cerr << "Client limit reached\n";
            continue; // RAII closes the rejected socket.
        }
        auto done = std::make_shared<std::atomic_bool>(false);
        std::jthread thread([socket = std::move(client), done] {
            try {
                lesson_net::echo_stream(socket.get());
            } catch (const std::exception& e) {
                std::osyncstream(std::cerr) << "Client: " << e.what() << '\n';
            }
            done->store(true);
        });
        workers.push_back({std::move(done), std::move(thread)});
    }
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") multithreaded_tcp_server();
        else std::cout << "Usage: " << argv[0] << " server\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// Blocking I/O per worker is easy to understand. The socket timeout prevents
// idle clients from using a worker indefinitely. A production server needs
// coordinated shutdown and stronger admission, duration and resource limits.

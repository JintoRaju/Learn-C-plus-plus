#include <cstddef>
#include <utility>
#include "../socket_utils.hpp"
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <syncstream>
#include <thread>
#include <vector>

// A fixed worker pool avoids unbounded thread creation. A bounded queue
// prevents accepted sockets from accumulating indefinitely under load.
constexpr int PORT = 9094;
constexpr int THREAD_POOL_SIZE = 4;
constexpr std::size_t MAX_PENDING = 16;

class ThreadPool {
    std::mutex mutex;
    std::condition_variable_any ready;
    std::queue<lesson_net::Socket> tasks;
    // Declared last: workers are stopped/joined before the shared state dies.
    std::vector<std::jthread> workers;
public:
    ThreadPool() {
        workers.reserve(THREAD_POOL_SIZE);
        for (int i = 0; i < THREAD_POOL_SIZE; ++i) {
            workers.emplace_back([this, i](std::stop_token stop) {
                while (!stop.stop_requested()) {
                    lesson_net::Socket client;
                    {
                        std::unique_lock lock(mutex);
                        if (!ready.wait(lock, stop, [&] { return !tasks.empty(); })) return;
                        if (stop.stop_requested()) return;
                        client = std::move(tasks.front());
                        tasks.pop();
                    } // Never hold the queue lock during blocking I/O.
                    try {
                        lesson_net::echo_stream(client.get());
                    } catch (const std::exception& e) {
                        std::osyncstream(std::cerr) << "Worker " << i << ": " << e.what() << '\n';
                    }
                }
            });
        }
    }

    bool enqueue(lesson_net::Socket client) {
        {
            std::lock_guard lock(mutex);
            if (tasks.size() >= MAX_PENDING) return false;
            tasks.push(std::move(client));
        }
        ready.notify_one();
        return true;
    }
};

void threadpool_server() {
    auto listener = lesson_net::tcp_listener(PORT);
    ThreadPool pool;
    std::cout << "Thread pool server on 127.0.0.1:" << PORT << std::endl;
    while (true) {
        if (!pool.enqueue(lesson_net::accept_client(listener.get())))
            std::cerr << "Queue full, connection rejected\n";
    }
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "server") threadpool_server();
        else std::cout << "Usage: " << argv[0] << " server\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

// The pool uses C++20 jthread/stop_token and predicate-based waiting. This is
// an educational blocking server, not a replacement for an event-driven server
// or a complete production shutdown/admission strategy.

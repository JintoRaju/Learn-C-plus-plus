# Learn C++

A hands-on, self-paced collection of independent C++ programs, from language
fundamentals to data structures, design patterns, concurrency and Linux networking.
Read the comments, compile a lesson, predict its output, run it, then modify it.

**Baseline:** C++20. The separately marked C++23 lesson requires a compiler and
standard library that implement `std::expected`. Most earlier lessons also work
with older language modes, as indicated in each file.

## Learning path

| Stage | Topics |
| --- | --- |
| 1. [Basics](Basics/) | Variables, types, qualifiers, control flow, functions, overloading, templates, arrays, classes, polymorphism, exceptions and RAII |
| 2. [Modern fundamentals](Modern%20Fundamentals/) | Type deduction, structured bindings, decltype, constexpr, lambdas, variadic templates, perfect forwarding, concepts and C++23 expected |
| 3. [Standard library containers](STLS/) | Vector, deque, linked containers, array, string, adapters, associative containers, iterators, tuple and string_view |
| 4. [Standard algorithms](STL%20algorithms/) | Transform, remove/erase, copy, sorting, set operations, permutations, ranges |
| 5. [Modern type wrappers](Modern%20type%20wrappers/) | variant, any, optional |
| 6. [Advanced C++](Advanced/) | Move semantics, views and ranges, memory ownership, smart pointers, Rule of Zero/Five, concurrency |
| 7. [Data structures and algorithms](DSA/) | Complexity, arrays, searching/sorting, linked lists, stack/queue, trees, AVL, heaps, graphs |
| 8. [Design patterns](Design%20Patterns/) | Creational, structural and behavioral patterns (including Observer and Visitor) |
| 9. [Networking](Networking/) | Linux POSIX TCP/UDP, nonblocking I/O, select/poll, thread-per-client, thread pool, Unix sockets and broadcast concepts |

The [concurrency lessons](Advanced/04.%20Memory%20and%20Smart%20Pointers/05.%20Multy%20Threading/)
are under Advanced. Older folder names are retained to avoid breaking existing paths.

## Build and run

Install a recent GCC (13+ recommended), or recent Clang with a C++20-capable
standard library, and Python 3. For all lessons, including networking, use Linux
or Windows Subsystem for Linux (WSL). Portable lessons avoid POSIX APIs;
native Windows and macOS networking lessons are not supported by this repository.

Clone and try a lesson:

```bash
git clone https://github.com/JintoRaju/Learn-C-plus-plus.git
cd Learn-C-plus-plus
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Wpedantic -pthread Basics/01.HelloWorld/main.cpp -o build/hello
./build/hello
```

Each `main.cpp` (including `Networking/01. Basics/Main.cpp`) is a separate
executable. Do not compile them all into one binary: each has its own `main()`.
Quote paths containing spaces.

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -pthread \
  "Modern Fundamentals/08. Concepts/main.cpp" -o build/concepts
./build/concepts

g++ -std=c++23 -Wall -Wextra -Wpedantic \
  "Modern Fundamentals/09. C++23 expected/main.cpp" -o build/expected
./build/expected
```

## Verify the repository

The automated checker discovers every lesson, compiles and links each separately
with warnings treated as errors, then executes each with a timeout. Dedicated
assertions check selected examples; other lessons receive compile/run smoke tests.

```bash
# C++20 (skips the optional C++23 lesson)
python3 scripts/check_examples.py

# Include C++23 where the standard library supports it
python3 scripts/check_examples.py --include-cpp23

# Linux only: real local socket echo integration checks
python3 scripts/check_examples.py --include-cpp23 --network

# Use another compiler, or enable address and undefined-behavior sanitizers
python3 scripts/check_examples.py --cxx clang++
python3 scripts/check_examples.py --sanitize --jobs 2
```

The network integration suite uses fixed local demo ports 8080 and 9090–9094.
Run it when those ports are free. If an execution sandbox explicitly prohibits
AF_UNIX sockets, use `--network --skip-uds` and verify the UDS case separately
on normal Linux. It uses no external services and does not send
broadcast packets. GitHub Actions runs the GCC and Clang checks on each push and PR.

## Networking demonstrations

These are Linux learning examples, not internet-facing servers. TCP and UDP echo
servers bind to **127.0.0.1** by default. They use byte lengths when reading and
writing buffers. The blocking TCP examples handle partial writes and the
nonblocking examples keep pending bytes until writable. Thread-per-client and
thread-pool examples cap active workers or queued clients.

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -pthread \
  "Networking/03. TCP Client Server/main.cpp" -o build/tcp
# terminal 1
./build/tcp server
# terminal 2
./build/tcp client "Hello, C++"
```

For lesson 05, pass `select` or `poll`. For lessons 06 and 07, pass `server`
explicitly. With no arguments, all networking programs print usage or an
introduction and exit. Stop persistent servers with Ctrl+C.

Lesson 08 creates `./learn_cpp_uds.sock` in the current directory; run both
processes in the same private working directory. It now echoes bytes rather
than using a canned response. A forced kill can leave the socket path behind:
verify that no process owns it before removing it.

Lesson 09 is deliberately a broadcast demonstration, not a multicast
implementation. Only use `send` on a network where you have permission;
the automated test does not transmit broadcast traffic.

## Guidelines for new lessons

- Keep the lesson standalone, runnable, and explain the minimum C++ version.
- Include required standard library headers directly.
- Prefer RAII, explicit ownership, checked indexing and deterministic examples.
- Demonstrate undefined behavior in comments, not by executing it.
- Add assertions for important behavior, including boundary and failure cases.
- Run the checker before committing new examples.

See [the review notes](REVIEW.md) for the recent corrections and remaining scope.

# Repository review and maintenance update

## Baseline

Reviewed the repository at commit `7cbe4620840fa416a75b67a5cdbe4c64a9b426ae`
(100 C++ files, including two empty placeholders). A GCC 14 C++20 syntax check
found six nonempty examples that failed compilation and additional warnings.
Empty placeholders could not link as independent executables.

## Changes

| Area | Finding and correction |
| --- | --- |
| Compilation | Fixed ambiguous names in string_view and synchronization lessons; corrupt class declarations in Visitor; missing vector header in Flyweight; variadic template declaration order; unterminated comment in copy algorithms. |
| Warning hygiene | Removed or used unused values, corrected unsigned indexing/size comparisons, handled array parameter decay explicitly, and added needed headers. |
| Concurrency | Removed execution of intentional data races from three examples; retained teaching notes. Replaced sleep-based detached completion with joining; bounded-buffer lesson now uses FIFO; added counter and acquire/release assertions. |
| Memory and DSA | Released remaining raw nodes in linked list, tree, BST and AVL demos; empty BST extrema and array search no longer rely on ambiguous integer sentinels. Added graph vertex validation and checks for empty input. |
| STL | Corrected substring indexes/trimming; convert characters to unsigned char before toupper; corrected destination-size guidance for copy algorithms. |
| Networking | Fixed length-unsafe buffer handling and short writes; loopback defaults, RAII descriptors, checked socket errors, select descriptor limit, bounded pending output, thread and queue limits, and safe Unix socket binding. |
| Content | Added control flow, OOP, exceptions/RAII, searching/sorting, Observer, C++20 concepts, Rule of Zero/Five and optional C++23 expected. |
| Structure | Removed an empty, nested Observer placeholder (placed the actual example beside Strategy) and an empty duplicate networking lesson. Kept the existing populated networking paths. |
| Automation | Added strict per-lesson compile/link/run checks, real loopback echo integration checks, and GCC/Clang GitHub Actions. |

## Scope and remaining work

- This is a teaching repository: most legacy examples still use output-based
  demonstrations rather than a full unit-test suite for every function.
- Linux networking examples are intentionally limited. They are not hardened
  services, have no TLS/authentication or production shutdown orchestration,
  and require free fixed ports. Broadcast/multicast behavior is not integration
  tested. The broadcast lesson demonstrates broadcast; multicast is conceptual.
- Raw-pointer data structures are retained to explain the mechanics: explicit
  cleanup is added for the demo path, but a production container should use
  exception-safe ownership and manage recursion depth.
- Native MSVC, macOS networking, and every historical language version have
  not been validated. C++20 is the supported common mode; C++23 is opt-in.
- Additional curricula worth adding later: separate compilation and headers,
  testing and debugging, allocator/invalidation details, advanced algorithms
  (dynamic programming, shortest paths), the remaining GoF patterns, and C++23
  feature coverage as compiler support permits.

## Verification performed

- GCC 14.2.0 on Linux: 106/106 examples compile, link and complete with
  `-Wall -Wextra -Wpedantic -Werror`; C++23 expected included.
- Seven local-network scenarios passed: UDP, TCP, nonblocking TCP, select, poll,
  thread-per-client and thread pool. Tests used binary full-buffer payloads and
  32 KiB streams; multiplexed servers handled multiple open connections.
- Unix-domain socket example compiled and its usage mode ran; actual AF_UNIX
  creation was denied by the execution sandbox (Operation not permitted). The
  integration test remains enabled by default and in CI.
- ASan/UBSan targeted runs passed for all ten DSA lessons, string_view, Rule of
  Zero/Five and Observer (13 programs). Leak detection was explicitly disabled
  because the local sandbox blocks LeakSanitizer's ptrace requirement.
- Clang and hosted GitHub Actions were not available for local execution; the
  workflow is configured to validate GCC and Clang on Linux.

### Hosted verification follow-up

The initial GitHub Actions GCC job passed, including the Unix-domain socket
integration test. The initial Clang run treated unqualified calls to
`std::move` / `std::forward` and an implicit double-to-int conversion as errors.
The affected calls now use explicit standard-library qualification, and the
intentional narrowing example uses an explicit cast. These corrections keep
strict warnings enabled for both compilers.

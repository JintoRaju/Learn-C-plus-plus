#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// RAII binds resource lifetime to an object. Its destructor runs when scope
// ends normally or when stack unwinding occurs after an exception.
struct ScopeProbe {
    bool& cleaned;
    explicit ScopeProbe(bool& flag) : cleaned(flag) { cleaned = false; }
    ~ScopeProbe() { cleaned = true; } // do not throw from a destructor
    ScopeProbe(const ScopeProbe&) = delete;
    ScopeProbe& operator=(const ScopeProbe&) = delete;
};

int read_element(const std::vector<int>& values, std::size_t index) {
    return values.at(index); // throws std::out_of_range for invalid index
}

int main() {
    bool cleaned = false;
    bool caught = false;
    try {
        ScopeProbe guard(cleaned);
        const std::vector<int> values{1, 2, 3};
        assert(read_element(values, 1) == 2);
        (void)read_element(values, 5);
    } catch (const std::out_of_range& e) {
        caught = true;
        std::cout << "Handled invalid index: " << e.what() << '\n';
    }
    assert(caught && cleaned);
    std::cout << "RAII cleanup verified during unwinding\n";
}
// Catch exceptions by const reference. Use standard RAII types (vector,
// unique_ptr, lock_guard, fstream) for owning resources. Prefer clear error
// handling; exceptions should not replace ordinary control flow.

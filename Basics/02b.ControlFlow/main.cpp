#include <cassert>
#include <iostream>
#include <string_view>
#include <vector>

// Branching, short-circuit logic, switch, and iteration. These functions can
// be called with different values rather than depending on interactive input.
std::string_view classify(int n) {
    if (n < 0) return "negative";
    if (n == 0) return "zero";
    return n % 2 == 0 ? "positive even" : "positive odd";
}

enum class Direction { north, south, east, west };
std::string_view direction_name(Direction direction) {
    switch (direction) {
        case Direction::north: return "north";
        case Direction::south: return "south";
        case Direction::east: return "east";
        case Direction::west: return "west";
    }
    return "unknown";
}

int sum_positive_until_zero(const std::vector<int>& values) {
    int sum = 0;
    for (int n : values) {
        if (n == 0) break;
        if (n < 0) continue;
        sum += n; // Small demonstration values; check overflow for arbitrary inputs.
    }
    return sum;
}

int main() {
    assert(classify(-3) == "negative");
    assert(classify(0) == "zero");
    assert(classify(6) == "positive even");
    assert(direction_name(Direction::east) == "east");
    assert(sum_positive_until_zero({2, -1, 4, 0, 100}) == 6);
    int countdown = 3;
    while (countdown > 0) std::cout << countdown-- << ' ';
    std::cout << "Go!\n";

    // && short-circuits: division is skipped if the divisor is zero.
    int divisor = 0;
    bool safe = divisor != 0 && 10 / divisor > 1;
    assert(!safe);
    std::cout << "Control flow checks passed\n";
}

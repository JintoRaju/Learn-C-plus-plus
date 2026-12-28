#include <cassert>
#include <concepts>
#include <iostream>
#include <string>
#include <type_traits>

// C++20 concepts describe valid template arguments and improve diagnostics.
// A requires-expression checks that an expression is well formed.
template<class T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
};

template<Addable T>
T add(const T& a, const T& b) {
    return a + b;
}

// Constrained overloads communicate intent and reject unrelated types.
template<std::integral T>
constexpr bool is_even(T value) {
    return value % 2 == 0;
}

struct NotAddable {};
static_assert(Addable<int>);
static_assert(Addable<std::string>);
static_assert(!Addable<NotAddable>);
static_assert(is_even(8));
static_assert(!is_even(3));

int main() {
    assert(add(2, 3) == 5);
    assert(add(std::string("Modern "), std::string("C++")) == "Modern C++");
    std::cout << "Concept checks passed\n";
}

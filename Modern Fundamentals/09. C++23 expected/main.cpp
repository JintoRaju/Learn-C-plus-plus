#include <cassert>
#include <charconv>
#include <expected>
#include <iostream>
#include <string_view>
#include <system_error>

// C++23: expected<T, E> represents either a successful value or an explicit
// error. Parsing invalid input is an ordinary recoverable failure.
enum class ParseError { empty, invalid, out_of_range };

std::expected<int, ParseError> parse_integer(std::string_view text) {
    if (text.empty()) return std::unexpected(ParseError::empty);
    int result = 0;
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
    if (error == std::errc::result_out_of_range) return std::unexpected(ParseError::out_of_range);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected(ParseError::invalid);
    return result;
}

int main() {
    auto number = parse_integer("42");
    assert(number && *number == 42);
    auto bad = parse_integer("42abc");
    assert(!bad && bad.error() == ParseError::invalid);
    assert(parse_integer("").error() == ParseError::empty);
    assert(parse_integer("999999999999999999999999").error() == ParseError::out_of_range);
    std::cout << "Parsed successfully: " << number.value() << '\n';
}
// Unlike optional<T>, expected<T,E> retains the reason for failure. Inspect
// the state before dereferencing; value() throws if no value exists.

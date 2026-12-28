#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

// Rule of Zero: std::vector owns its storage and provides correct copy/move
// behavior, so this class needs no custom special member functions.
struct Samples {
    std::vector<int> data;
};

// Rule of Five: if a class directly models an owning resource, design all five
// special members. This educational buffer uses unique_ptr for safe ownership.
// A normal application would usually choose vector instead.
class Buffer {
    std::size_t size_ = 0;
    std::unique_ptr<int[]> data_;
public:
    explicit Buffer(std::size_t n)
        : size_(n), data_(n ? std::make_unique<int[]>(n) : nullptr) {}
    ~Buffer() = default;
    Buffer(const Buffer& other) : Buffer(other.size_) {
        if (size_) std::copy_n(other.data_.get(), size_, data_.get());
    }
    Buffer& operator=(const Buffer& other) {
        if (this != &other) {
            Buffer copy(other); // allocate first; strong exception guarantee
            swap(copy);
        }
        return *this;
    }
    Buffer(Buffer&& other) noexcept
        : size_(std::exchange(other.size_, 0)), data_(std::move(other.data_)) {}
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            data_ = std::move(other.data_);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }
    void swap(Buffer& other) noexcept {
        std::swap(size_, other.size_);
        data_.swap(other.data_);
    }
    std::size_t size() const noexcept { return size_; }
    int& at(std::size_t i) {
        if (i >= size_) throw std::out_of_range("buffer index");
        return data_[i];
    }
};

int main() {
    Samples original{{1, 2, 3}};
    auto copy = original;
    copy.data[0] = 9;
    assert(original.data[0] == 1);

    Buffer first(2);
    first.at(0) = 42;
    Buffer second(first);
    second.at(0) = 7;
    assert(first.at(0) == 42);
    Buffer moved(std::move(second));
    assert(second.size() == 0 && moved.at(0) == 7);
    first = moved;
    assert(first.at(0) == 7);
    std::cout << "Copy and move ownership checks passed\n";
}

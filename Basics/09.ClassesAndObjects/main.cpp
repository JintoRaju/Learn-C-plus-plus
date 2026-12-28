#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Encapsulation: hide representation and enforce invariants in public methods.
class Counter {
    int value_ = 0;
public:
    explicit Counter(int initial = 0) : value_(initial) {
        if (initial < 0) throw std::invalid_argument("negative counter");
    }
    void increment() { ++value_; } // small demonstration values
    int value() const noexcept { return value_; }
};

// Runtime polymorphism: virtual behavior, override and a virtual destructor.
// Base-class pointers can own derived objects without object slicing.
class Shape {
public:
    virtual ~Shape() = default;
    virtual int area() const = 0;
};

class Rectangle final : public Shape {
    int width_, height_;
public:
    Rectangle(int width, int height) : width_(width), height_(height) {
        if (width <= 0 || height <= 0 || width > 1000 || height > 1000)
            throw std::invalid_argument("dimensions must be 1..1000");
    }
    int area() const override { return width_ * height_; }
};

int main() {
    Counter counter(3);
    counter.increment();
    assert(counter.value() == 4);

    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Rectangle>(3, 4));
    shapes.push_back(std::make_unique<Rectangle>(5, 2));
    int total = 0;
    for (const auto& shape : shapes) total += shape->area();
    assert(total == 22);
    std::cout << "Counter: " << counter.value() << ", total area: " << total << '\n';
}
// Prefer composition if there is no meaningful is-a relationship. Use RAII
// and value semantics instead of manually managing allocations.

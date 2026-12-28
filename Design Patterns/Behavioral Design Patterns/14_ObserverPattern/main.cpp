#include <utility>
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>

// Observer: a subject publishes changes to subscribers without knowing their
// concrete types. A weak_ptr makes subscriptions non-owning and avoids dangling
// pointers when an observer is destroyed. This example is single-threaded.
class Observer {
public:
    virtual ~Observer() = default;
    virtual void on_temperature(int celsius) = 0;
};

class WeatherStation {
    std::vector<std::weak_ptr<Observer>> observers;
public:
    void subscribe(const std::shared_ptr<Observer>& observer) {
        if (!observer) return;
        for (const auto& entry : observers)
            if (entry.lock() == observer) return;
        observers.emplace_back(observer);
    }

    void unsubscribe(const std::shared_ptr<Observer>& observer) {
        std::erase_if(observers, [&](const auto& entry) {
            auto current = entry.lock();
            return !current || current == observer;
        });
    }

    void publish(int celsius) {
        std::erase_if(observers, [](const auto& entry) { return entry.expired(); });
        // Snapshot: callbacks may subscribe or unsubscribe without invalidating
        // the current traversal. Changes take effect on the next publication.
        const auto snapshot = observers;
        for (const auto& entry : snapshot)
            if (auto observer = entry.lock()) observer->on_temperature(celsius);
    }
};

class Display final : public Observer {
    std::string name;
public:
    int updates = 0;
    int last_temperature = 0;
    explicit Display(std::string label) : name(std::move(label)) {}
    void on_temperature(int celsius) override {
        ++updates;
        last_temperature = celsius;
        std::cout << name << ": " << celsius << " C\n";
    }
};

int main() {
    WeatherStation station;
    auto kitchen = std::make_shared<Display>("Kitchen");
    auto office = std::make_shared<Display>("Office");
    station.subscribe(kitchen);
    station.subscribe(kitchen); // duplicate subscription is ignored
    station.subscribe(office);
    station.publish(25);
    assert(kitchen->updates == 1 && office->last_temperature == 25);
    station.unsubscribe(kitchen);
    station.publish(27);
    assert(kitchen->updates == 1 && office->updates == 2);
    office.reset(); // no dangling observer pointer
    station.publish(30);
    std::cout << "Observer checks passed\n";
}

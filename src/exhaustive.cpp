#include "common.hpp"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

struct State {
    std::size_t next;
    long long value;
    long long weight;
    std::vector<unsigned char> selected;
};

void updateBest(
    const Instance& instance,
    long long value,
    const std::vector<unsigned char>& selected,
    Result& best) {
    if (static_cast<double>(value) <= best.value) {
        return;
    }

    best.value = static_cast<double>(value);
    best.chosen.clear();
    for (std::size_t i = 0; i < selected.size(); ++i) {
        if (selected[i] != 0) {
            best.chosen.push_back({instance.items[i].id, 1.0});
        }
    }
}

bool canInclude(const Instance& instance, const State& state) {
    const Item& item = instance.items[state.next];
    return item.value > 0 &&
           item.weight >= 0 &&
           state.weight <= instance.capacity &&
           item.weight <= instance.capacity - state.weight;
}

void searchRecursive(
    const Instance& instance,
    std::size_t next,
    long long weight,
    long long value,
    std::vector<unsigned char>& selected,
    Result& best) {
    updateBest(instance, value, selected, best);
    if (next == instance.items.size()) {
        return;
    }

    searchRecursive(instance, next + 1, weight, value, selected, best);

    const Item& item = instance.items[next];
    if (item.weight < 0) {
        throw std::runtime_error("Exhaustive search requires nonnegative item weights");
    }
    if (item.value > 0 &&
        weight <= instance.capacity &&
        item.weight <= instance.capacity - weight) {
        selected[next] = 1;
        searchRecursive(
            instance, next + 1, weight + item.weight,
            value + item.value, selected, best);
        selected[next] = 0;
    }
}

Result searchWithStack(const Instance& instance) {
    Result best{0.0, {}};
    std::vector<State> work;
    work.push_back({
        0,
        0,
        0,
        std::vector<unsigned char>(instance.items.size(), 0)
    });

    while (!work.empty()) {
        State current = std::move(work.back());
        work.pop_back();
        updateBest(instance, current.value, current.selected, best);
        if (current.next == instance.items.size()) {
            continue;
        }

        const Item& item = instance.items[current.next];
        if (item.weight < 0) {
            throw std::runtime_error("Exhaustive search requires nonnegative item weights");
        }

        State excluded = current;
        ++excluded.next;
        work.push_back(std::move(excluded));

        if (canInclude(instance, current)) {
            current.selected[current.next] = 1;
            current.value += item.value;
            current.weight += item.weight;
            ++current.next;
            work.push_back(std::move(current));
        }
    }

    return best;
}

Result searchWithQueue(const Instance& instance) {
    Result best{0.0, {}};
    std::deque<State> work;
    const State initial{
        0,
        0,
        0,
        std::vector<unsigned char>(instance.items.size(), 0)
    };

    const std::size_t stateBytes =
        sizeof(State) + instance.items.size() + 32;
    const std::size_t memoryLimitBytes = 128ULL * 1024ULL * 1024ULL;
    const std::size_t maxQueuedStates = std::max<std::size_t>(
        1,
        std::min<std::size_t>(1000000, memoryLimitBytes / stateBytes));

    work.push_back(initial);
    while (!work.empty()) {
        State current = std::move(work.front());
        work.pop_front();
        updateBest(instance, current.value, current.selected, best);
        if (current.next == instance.items.size()) {
            continue;
        }

        const Item& item = instance.items[current.next];
        if (item.weight < 0) {
            throw std::runtime_error("Exhaustive search requires nonnegative item weights");
        }

        if (work.size() >= maxQueuedStates) {
            throw std::runtime_error(
                "RESOURCE_LIMIT: BFS frontier reached its safe memory limit");
        }
        State excluded = current;
        ++excluded.next;
        work.push_back(std::move(excluded));

        if (canInclude(instance, current)) {
            if (work.size() >= maxQueuedStates) {
                throw std::runtime_error(
                    "RESOURCE_LIMIT: BFS frontier reached its safe memory limit");
            }
            current.selected[current.next] = 1;
            current.value += item.value;
            current.weight += item.weight;
            ++current.next;
            work.push_back(std::move(current));
        }
    }

    return best;
}

} // namespace

Result dfsRecursive(const Instance& instance) {
    Result best{0.0, {}};
    std::vector<unsigned char> selected(instance.items.size(), 0);
    searchRecursive(instance, 0, 0, 0, selected, best);
    return best;
}

Result dfsIterative(const Instance& instance) {
    return searchWithStack(instance);
}

Result bfs(const Instance& instance) {
    return searchWithQueue(instance);
}

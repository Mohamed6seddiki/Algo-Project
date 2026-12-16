#include "common.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace {

enum class Strategy {
    HighestValue,
    LowestWeight,
    BestRatio
};

bool better(const Item& a, const Item& b, Strategy strategy) {
    switch (strategy) {
        case Strategy::HighestValue:
            if (a.value != b.value) {
                return a.value > b.value;
            }
            break;

        case Strategy::LowestWeight:
            if (a.weight != b.weight) {
                return a.weight < b.weight;
            }
            break;

        case Strategy::BestRatio: {
            const long double lhs =
                static_cast<long double>(a.value) * b.weight;
            const long double rhs =
                static_cast<long double>(b.value) * a.weight;

            if (lhs != rhs) {
                return lhs > rhs;
            }
            break;
        }
    }

    return a.id < b.id;
}

Result fractionalKnapsack(const Instance& instance, Strategy strategy) {
    Result result{0.0, {}};
    std::vector<Item> items = instance.items;

    std::stable_sort(items.begin(), items.end(),
        [strategy](const Item& a, const Item& b) {
            return better(a, b, strategy);
        });

    long double remaining = static_cast<long double>(instance.capacity);

    for (const Item& item : items) {
        if (item.weight < 0) {
            throw std::runtime_error(
                "Fractional knapsack requires nonnegative item weights");
        }
        if (item.weight == 0 && item.value > 0) {
            result.value += static_cast<double>(item.value);
            result.chosen.push_back({item.id, 1.0});
        }
    }

    for (const Item& item : items) {
        if (item.weight == 0) {
            continue;
        }

        if (remaining <= 0.0L) {
            break;
        }

        if (static_cast<long double>(item.weight) <= remaining) {
            result.value += static_cast<double>(item.value);
            result.chosen.push_back({item.id, 1.0});
            remaining -= item.weight;
        } else {
            const double fraction =
                static_cast<double>(remaining / item.weight);
            result.value += static_cast<double>(item.value) * fraction;
            result.chosen.push_back({item.id, fraction});
            break;
        }
    }

    return result;
}

} // namespace

Result greedyValue(const Instance& instance) {
    return fractionalKnapsack(instance, Strategy::HighestValue);
}

Result greedyWeight(const Instance& instance) {
    return fractionalKnapsack(instance, Strategy::LowestWeight);
}

Result greedyRatio(const Instance& instance) {
    return fractionalKnapsack(instance, Strategy::BestRatio);
}
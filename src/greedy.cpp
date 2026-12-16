#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

struct Item {
    int id;
    double value;
    double weight;
};

struct FractionalResult {
    double totalValue = 0.0;
    double totalWeight = 0.0;
    std::vector<std::pair<int, double>> taken;
    double timeMs = 0.0;
};

enum class Strategy { HighestValue, LowestWeight, BestRatio };

static bool better(const Item& a, const Item& b, Strategy s) {
    switch (s) {
        case Strategy::HighestValue:
            if (a.value != b.value) return a.value > b.value;
            return a.id < b.id;
        case Strategy::LowestWeight:
            if (a.weight != b.weight) return a.weight < b.weight;
            return a.id < b.id;
        case Strategy::BestRatio: {
            double lhs = a.value * b.weight;
            double rhs = b.value * a.weight;
            if (lhs != rhs) return lhs > rhs;
            return a.id < b.id;
        }
    }
    return false;
}

FractionalResult fractionalKnapsack(std::vector<Item> items, double capacity, Strategy strategy) {
    auto start = std::chrono::high_resolution_clock::now();
    FractionalResult res;

    std::sort(items.begin(), items.end(), [strategy](const Item& a, const Item& b) {
        return better(a, b, strategy);
    });

    double remaining = capacity;
    for (const Item& it : items) {
        if (remaining <= 0.0) break;
        if (it.weight <= 0.0) {
            res.totalValue += it.value;
            res.taken.emplace_back(it.id, 1.0);
            continue;
        }
        if (it.weight <= remaining) {
            res.totalValue += it.value;
            res.totalWeight += it.weight;
            remaining -= it.weight;
            res.taken.emplace_back(it.id, 1.0);
        } else {
            double fraction = remaining / it.weight;
            res.totalValue += it.value * fraction;
            res.totalWeight += remaining;
            remaining = 0.0;
            res.taken.emplace_back(it.id, fraction);
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    res.timeMs = std::chrono::duration<double, std::milli>(end - start).count();
    return res;
}

FractionalResult greedyHighestValue(const std::vector<Item>& items, double capacity) {
    return fractionalKnapsack(items, capacity, Strategy::HighestValue);
}

FractionalResult greedyLowestWeight(const std::vector<Item>& items, double capacity) {
    return fractionalKnapsack(items, capacity, Strategy::LowestWeight);
}

FractionalResult greedyBestRatio(const std::vector<Item>& items, double capacity) {
    return fractionalKnapsack(items, capacity, Strategy::BestRatio);
}

void printFractionalResult(const std::string& name, const FractionalResult& r) {
    std::cout << name << "\n";
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "  Valeur totale : " << r.totalValue << "\n";
    std::cout << "  Poids total   : " << r.totalWeight << "\n";
    std::cout << "  Temps (ms)    : " << r.timeMs << "\n";
    std::cout << "  Items (id:fraction) :";
    for (const auto& p : r.taken) std::cout << " " << p.first << ":" << p.second;
    std::cout << "\n";
}

#ifdef GREEDY_STANDALONE
int main() {
    int n;
    double W;
    if (!(std::cin >> n >> W)) return 1;
    std::vector<Item> items(n);
    for (int i = 0; i < n; ++i) {
        items[i].id = i + 1;
        std::cin >> items[i].value >> items[i].weight;
    }
    printFractionalResult("Strategie 1 : valeur max d'abord", greedyHighestValue(items, W));
    printFractionalResult("Strategie 2 : poids min d'abord", greedyLowestWeight(items, W));
    printFractionalResult("Strategie 3 : ratio valeur/poids", greedyBestRatio(items, W));
    return 0;
}
#endif

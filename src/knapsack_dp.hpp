#ifndef KNAPSACK_DP_HPP
#define KNAPSACK_DP_HPP

#include <string>
#include <vector>

struct Item {
    int index;       // 1-based item_index from items CSV
    int weight;
    long long value; // 'profit' column in items CSV
};

struct KnapsackInstance {
    std::string instance_id;
    std::string family;
    int n;
    int replicate;
    int capacity;
    std::vector<Item> items;
};

struct DPResult {
    long long max_value;
    std::vector<int> selected_item_indices; // 1-based item indices matching CSV
};

// Task 2.A: Recursive Dynamic Programming (Top-Down with Memoization)
DPResult solve_knapsack_top_down(const KnapsackInstance& instance);

// Task 2.B: Iterative Dynamic Programming (Bottom-Up with Tabulation)
DPResult solve_knapsack_bottom_up(const KnapsackInstance& instance);

#endif // KNAPSACK_DP_HPP

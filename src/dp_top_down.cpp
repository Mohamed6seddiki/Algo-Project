#include "knapsack_dp.hpp"
#include <algorithm>
#include <vector>

namespace {

/*
 * State: dp(i, rem_cap) = maximum value obtainable using a subset of items
 *        from index i to n-1 with remaining knapsack capacity rem_cap.
 *
 * Recurrence relation:
 *   - If items[i].weight > rem_cap:
 *       dp(i, rem_cap) = dp(i + 1, rem_cap)
 *   - Otherwise:
 *       dp(i, rem_cap) = max(
 *           dp(i + 1, rem_cap),                                   // exclude item i
 *           items[i].value + dp(i + 1, rem_cap - items[i].weight) // include item i
 *       )
 *
 * Base cases:
 *   - i == n or rem_cap == 0 => 0
 */
long long top_down_helper(
    int i,
    int rem_cap,
    const std::vector<Item>& items,
    std::vector<std::vector<long long>>& memo
) {
    if (i == static_cast<int>(items.size()) || rem_cap == 0) {
        return 0;
    }

    if (memo[i][rem_cap] != -1) {
        return memo[i][rem_cap];
    }

    // Option 1: Exclude current item
    long long best = top_down_helper(i + 1, rem_cap, items, memo);

    // Option 2: Include current item (if it fits)
    if (items[i].weight <= rem_cap) {
        long long take = items[i].value +
                         top_down_helper(i + 1, rem_cap - items[i].weight, items, memo);
        if (take > best) {
            best = take;
        }
    }

    memo[i][rem_cap] = best;
    return best;
}

} // namespace

DPResult solve_knapsack_top_down(const KnapsackInstance& instance) {
    int n = static_cast<int>(instance.items.size());
    int W = instance.capacity;

    if (n == 0 || W <= 0) {
        return {0, {}};
    }

    // Initialize memoization table with -1 (uncomputed)
    std::vector<std::vector<long long>> memo(n, std::vector<long long>(W + 1, -1));

    long long max_val = top_down_helper(0, W, instance.items, memo);

    // Reconstruct the chosen items using the memo table
    std::vector<int> selected;
    int rem_cap = W;
    for (int i = 0; i < n && rem_cap > 0; ++i) {
        if (instance.items[i].weight <= rem_cap) {
            long long exclude_val = (i + 1 < n) ? memo[i + 1][rem_cap] : 0;
            if (i + 1 < n && exclude_val == -1) {
                exclude_val = top_down_helper(i + 1, rem_cap, instance.items, memo);
            }

            long long rem_after_take = rem_cap - instance.items[i].weight;
            long long sub_take_val = (i + 1 < n) ? memo[i + 1][rem_after_take] : 0;
            if (i + 1 < n && sub_take_val == -1) {
                sub_take_val = top_down_helper(i + 1, rem_after_take, instance.items, memo);
            }

            long long include_val = instance.items[i].value + sub_take_val;

            if (include_val >= exclude_val && memo[i][rem_cap] == include_val) {
                selected.push_back(instance.items[i].index);
                rem_cap -= instance.items[i].weight;
            }
        }
    }

    return {max_val, selected};
}

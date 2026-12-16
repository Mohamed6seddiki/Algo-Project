#include "knapsack_dp.hpp"
#include <algorithm>
#include <vector>

/*
 * State: dp[i][w] = maximum value obtainable using a subset of the first i items
 *        (items[0..i-1]) with knapsack capacity w.
 *
 * Recurrence relation (for 1 <= i <= n, 0 <= w <= W):
 *   - If items[i - 1].weight > w:
 *       dp[i][w] = dp[i - 1][w]
 *   - Otherwise:
 *       dp[i][w] = max(
 *           dp[i - 1][w],                                           // exclude item i-1
 *           items[i - 1].value + dp[i - 1][w - items[i - 1].weight] // include item i-1
 *       )
 *
 * Base cases:
 *   - dp[0][w] = 0 for all 0 <= w <= W (0 items available)
 *   - dp[i][0] = 0 for all 0 <= i <= n (0 capacity available)
 */
DPResult solve_knapsack_bottom_up(const KnapsackInstance& instance) {
    int n = static_cast<int>(instance.items.size());
    int W = instance.capacity;

    if (n == 0 || W <= 0) {
        return {0, {}};
    }

    std::vector<std::vector<long long>> dp(n + 1, std::vector<long long>(W + 1, 0));

    for (int i = 1; i <= n; ++i) {
        int wt = instance.items[i - 1].weight;
        long long val = instance.items[i - 1].value;

        for (int w = 0; w <= W; ++w) {
            if (wt > w) {
                dp[i][w] = dp[i - 1][w];
            } else {
                dp[i][w] = std::max(dp[i - 1][w], val + dp[i - 1][w - wt]);
            }
        }
    }

    // Backtrack through the DP table to find selected item indices
    std::vector<int> selected;
    int w = W;
    for (int i = n; i >= 1 && w > 0; --i) {
        if (dp[i][w] != dp[i - 1][w]) {
            selected.push_back(instance.items[i - 1].index);
            w -= instance.items[i - 1].weight;
        }
    }

    std::reverse(selected.begin(), selected.end());

    return {dp[n][W], selected};
}

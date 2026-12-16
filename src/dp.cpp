#include "common.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

void ensureTableFits(std::size_t rows, long long capacity) {
    if (capacity < 0 ||
        static_cast<unsigned long long>(capacity) >=
            static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
        throw std::runtime_error("RESOURCE_LIMIT: DP capacity is too large to allocate");
    }

    const std::size_t columns = static_cast<std::size_t>(capacity) + 1;
    if (rows > std::numeric_limits<std::size_t>::max() / columns) {
        throw std::runtime_error("RESOURCE_LIMIT: DP table size overflows address space");
    }
    const std::size_t cells = rows * columns;
    const std::size_t maxCells =
        (512ULL * 1024ULL * 1024ULL) / sizeof(long long);
    if (cells > maxCells) {
        throw std::runtime_error(
            "RESOURCE_LIMIT: DP table exceeds the 512 MiB allocation limit");
    }
}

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
    long long rem_cap,
    const std::vector<Item>& items,
    std::vector<std::vector<long long>>& memo
) {
    if (i == static_cast<int>(items.size())) {
        return 0;
    }

    if (memo[i][static_cast<std::size_t>(rem_cap)] != -1) {
        return memo[i][static_cast<std::size_t>(rem_cap)];
    }

    long long best = top_down_helper(i + 1, rem_cap, items, memo);

    if (items[i].weight <= rem_cap) {
        long long take = items[i].value +
                         top_down_helper(i + 1, rem_cap - items[i].weight, items, memo);
        if (take > best) {
            best = take;
        }
    }

    memo[i][static_cast<std::size_t>(rem_cap)] = best;
    return best;
}

} // namespace

Result dpTopDown(const Instance& instance) {
    int n = static_cast<int>(instance.items.size());
    const long long W = instance.capacity;

    if (n == 0 || W < 0) {
        return {0.0, {}};
    }

    ensureTableFits(static_cast<std::size_t>(n), W);
    std::vector<std::vector<long long>> memo(
        n, std::vector<long long>(static_cast<std::size_t>(W + 1), -1));

    long long max_val = top_down_helper(0, W, instance.items, memo);

    std::vector<Chosen> selected;
    long long rem_cap = W;
    for (int i = 0; i < n; ++i) {
        if (instance.items[i].weight <= rem_cap) {
            long long exclude_val =
                (i + 1 < n) ? memo[i + 1][static_cast<std::size_t>(rem_cap)] : 0;
            if (i + 1 < n && exclude_val == -1) {
                exclude_val = top_down_helper(i + 1, rem_cap, instance.items, memo);
            }

            const long long rem_after_take = rem_cap - instance.items[i].weight;
            long long sub_take_val =
                (i + 1 < n)
                    ? memo[i + 1][static_cast<std::size_t>(rem_after_take)]
                    : 0;
            if (i + 1 < n && sub_take_val == -1) {
                sub_take_val = top_down_helper(i + 1, rem_after_take, instance.items, memo);
            }

            const long long include_val = instance.items[i].value + sub_take_val;

            if (include_val >= exclude_val &&
                memo[i][static_cast<std::size_t>(rem_cap)] == include_val) {
                selected.push_back({instance.items[i].id, 1.0});
                rem_cap -= instance.items[i].weight;
            }
        }
    }

    return {static_cast<double>(max_val), selected};
}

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
Result dpBottomUp(const Instance& instance) {
    int n = static_cast<int>(instance.items.size());
    const long long W = instance.capacity;

    if (n == 0 || W < 0) {
        return {0.0, {}};
    }

    ensureTableFits(static_cast<std::size_t>(n) + 1, W);
    std::vector<std::vector<long long>> dp(
        n + 1, std::vector<long long>(static_cast<std::size_t>(W + 1), 0));

    for (int i = 1; i <= n; ++i) {
        const long long wt = instance.items[i - 1].weight;
        const long long val = instance.items[i - 1].value;

        for (long long w = 0; w <= W; ++w) {
            if (wt > w) {
                dp[i][static_cast<std::size_t>(w)] =
                    dp[i - 1][static_cast<std::size_t>(w)];
            } else {
                dp[i][static_cast<std::size_t>(w)] = std::max(
                    dp[i - 1][static_cast<std::size_t>(w)],
                    val + dp[i - 1][static_cast<std::size_t>(w - wt)]);
            }
        }
    }

    std::vector<Chosen> selected;
    long long w = W;
    for (int i = n; i >= 1; --i) {
        if (dp[i][static_cast<std::size_t>(w)] !=
            dp[i - 1][static_cast<std::size_t>(w)]) {
            selected.push_back({instance.items[i - 1].id, 1.0});
            w -= instance.items[i - 1].weight;
        }
    }

    std::reverse(selected.begin(), selected.end());

    return {static_cast<double>(dp[n][static_cast<std::size_t>(W)]), selected};
}

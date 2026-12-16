
# Knapsack Algorithms

Build the C++17 executable with:

```sh
make
```

Run one algorithm on one instance:

```sh
./knapsack dp_bu data/datasets/knapsack_n0020/instances_n0020.csv KB001001
```

The matching `items_*.csv` file is read from the same directory as the
`instances_*.csv` file. The instance ID selects one row and its corresponding
items.

Available algorithm names are `dfs_rec`, `dfs_it`, `bfs`, `dp_td`, `dp_bu`,
`g_value`, `g_weight`, and `g_ratio`. The greedy entries are placeholders.

Each run prints one CSV data row with these columns:

```text
algo,instance,n,W,value,items,time_ms,memory_kb,status
```

The C++ implementation is kept in five files: `src/common.hpp` contains the
shared types and declarations; `src/main.cpp` handles input, timing, memory,
and CSV output; `src/exhaustive.cpp` contains the three exhaustive searches;
`src/dp.cpp` contains both dynamic-programming versions; and `src/greedy.cpp`
contains the greedy stubs.

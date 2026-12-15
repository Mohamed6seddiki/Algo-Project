# Knapsack Project: Exhaustive Search

Exhaustive search for the 0/1 Knapsack problem, written in C++ with plain procedures (no classes). It loads benchmark instances from CSV files and solves each one with a recursive DFS. Iterative DFS and iterative BFS are also implemented and produce the same optimal values.

## Project layout

```
src/
  common.h        Instance struct and dataset loading procedures
  common.cpp      Implementation of the dataset loader
  exhaustive.h    Set, stack, and queue structs and all search procedures
  exhaustive.cpp  Implementation of the search procedures
  main.cpp        Runs the recursive DFS on every dataset size
data/             Benchmark datasets (not committed, see "Datasets")
```

## Problem and approach

Given `n` items, each with a weight and a profit (value), and a capacity `W`, find the set of items with the highest total value whose total weight is at most `W`, where each item can be taken at most once.

The search builds a decision tree: each level decides one item, either **take** it (if it still fits) or **skip** it. A leaf is a complete decision. Every leaf is a candidate solution, and the best one is returned.

Item indices are zero-based inside the code. The output prints them one-based.

---

## Data structures

### `Instance` (`common.h`)

| Field | Type | Meaning |
|---|---|---|
| `id` | `char[32]` | Instance identifier, e.g. `KB000001` |
| `n` | `int` | Number of items |
| `capacity` | `int` | Knapsack capacity `W` |
| `weights` | `int*` | `weights[j]` is the weight of item `j + 1` |
| `values` | `int*` | `values[j]` is the profit of item `j + 1` |

`weights` and `values` are allocated by `read_instance` and released by `free_instance`.

### `set` (`exhaustive.h`)

A partial or complete solution in the search tree.

| Field | Type | Meaning |
|---|---|---|
| `A` | `int*` | `A[j] == 1` if item `j` is taken, `0` otherwise |
| `size` | `int` | Number of items `n` (length of `A`) |
| `value` | `int` | Total profit of the taken items so far |
| `weight` | `int` | Total weight of the taken items so far |
| `next` | `int` | Index of the next item to decide |

A failed search returns a `set` with `A == nullptr` and `value == -1`. The caller must check for this before reading `A`.

### `stack` (`exhaustive.h`)

A last-in, first-out list of `set` values, used by the DFS searches and to collect the leaves.

| Field | Type | Meaning |
|---|---|---|
| `S` | `set*` | Array of stored sets |
| `possibilities` | `int` | Number of entries currently stored |

### `queue` (`exhaustive.h`)

A first-in, first-out list of `set` values, used by the BFS.

| Field | Type | Meaning |
|---|---|---|
| `Q` | `set*` | Array of queued sets, never shrunk while the queue is in use |
| `head` | `int` | Position of the next entry to dequeue |
| `tail` | `int` | Position where the next entry will be enqueued |

### Global variable

- `bool error` (`exhaustive.cpp`): set to `true` by the build procedures when a push or enqueue fails (for example, when memory runs out). The `*_Knapsack` procedures reset it to `false` at the start of each run and read it at the end.

---

## Dataset procedures (`common.h`, `common.cpp`)

### `bool open_dataset(const char* root, int n, FILE** instances_file, FILE** items_file)`

Opens the two CSV files for size `n`:

```
<root>/knapsack_n<NNNN>/instances_n<NNNN>.csv
<root>/knapsack_n<NNNN>/items_n<NNNN>.csv
```

`<NNNN>` is `n` padded to four digits (for example, `10` becomes `0010`).

- Both headers are skipped, so the next read starts at the first data row.
- If either file cannot be opened, the procedure prints the two paths it tried, closes anything it opened, sets both pointers to `nullptr`, and returns `false`.
- On success, it returns `true`. The caller must close both files with `fclose`.

### `bool read_instance(FILE* instances_file, FILE* items_file, int n, Instance* inst)`

Reads the next instance: one row from the instances file, followed by `n` rows from the items file.

- Fills `inst->id`, `inst->capacity`, and `inst->n`.
- Allocates `inst->weights` and `inst->values` with `new int[n]`. The caller must release them with `free_instance`.
- Each item row is stored at position `index - 1`, so the order of rows in the file doesn't matter.
- Returns `false` when the instance file is at end of file, when a row is malformed, when an item index is outside `1..n`, or when an item row's ID doesn't match the instance's ID. On failure, any arrays it allocated are already freed.

### `void free_instance(Instance* inst)`

Releases `inst->weights` and `inst->values` and sets both pointers to `nullptr`. Call it once for every instance that `read_instance` returned `true` for.

---

## Set and stack procedures (`exhaustive.cpp`)

### `void initSet(set* s, int size)`

Creates the root state for a problem with `size` items: allocates `s->A` with `size` zeros, and sets `value = 0`, `weight = 0`, `next = 0`. The caller must free `s->A` (the search procedures below do this).

### `void initStack(stack* st)`

Empties a stack: `possibilities = 0` and `S = nullptr`. Storage is allocated by the first `push`.

### `bool push(stack* st, set s)`

Adds a copy of `s` to the top of the stack.

- The copy gets its own `A` array, so later changes to `s.A` don't affect the stored copy.
- Growth uses `realloc`, so it also works on an empty stack (`S == nullptr`).
- Returns `false` if memory cannot be allocated. The stack is unchanged in that case.

### `bool pop(stack* st, set* out)`

Removes the top entry and copies it into `*out`.

- Returns `false` when the stack is empty.
- On success, the caller owns `out->A` and must release it with `delete[]`.

---

## Queue procedures (`exhaustive.cpp`)

### `void initQueue(queue* q)`

Empties a queue: `Q = nullptr`, `head = 0`, `tail = 0`.

### `bool enqueue(queue* q, set s)`

Adds a copy of `s` at the back of the queue. Like `push`, it copies `s.A`, grows the array with `realloc`, and returns `false` on failure.

### `bool dequeue(queue* q, set* out)`

Removes the front entry and copies it into `*out`.

- Returns `false` when the queue is empty (`head == tail`).
- On success, the caller owns `out->A`.
- Dequeued positions are not reused, so the array grows with the total number of entries ever enqueued. It's released with `free(q->Q)` after the BFS finishes.

---

## Search procedures (`exhaustive.cpp`)

All search procedures use the same rules for an item `i = next`:

- **Leaf:** if `i == size` or `weight >= W`, the state is a complete decision and is stored in the result stack.
- **Take:** if `weight + weight[i] <= W`, a child with item `i` added is created.
- **Skip:** a child with item `i` left out is always created.

Because every leaf is stored, the result is exhaustive: the best leaf is the optimum.

### `void recursive_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

Recursive DFS over the decision tree.

- `s` is the current state, passed by value. `s.next` is the item to decide.
- Explores the **take** branch first, then the **skip** branch.
- Every leaf is pushed onto `st`. If a push fails, `error` is set to `true`.
- Recursion depth is `n`, so memory use for the call stack is `O(n)`.

### `set recursive_dfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the recursive DFS for one instance and returns the best solution.

1. Resets `error`, builds the root state, and runs `recursive_dfs_build_possibilities`.
2. If no error occurred, returns the leaf with the highest value (see `getMax`). The returned `A` belongs to the caller. All other stored copies are released.
3. If an error occurred, releases everything and returns a failed `set` (`A == nullptr`, `value == -1`).

### `void iterative_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

The same search as the recursive version, written with an explicit stack.

- Pops the top state, then pushes the **skip** child and then the **take** child. Because the stack is last-in, first-out, **take** is popped first, so the leaves are visited in the same order as in the recursive version.
- Each stored state keeps its own `next`, so no separate index is needed.
- Each popped state's array is released after its children have been copied.
- Leaves go to `st`, and the work stack is freed at the end.

### `set iterative_dfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the iterative DFS for one instance. It has the same contract as `recursive_dfs_Knapsack`: it returns the best leaf, or a failed `set` if `error` was set.

### `void iterative_bfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

Breadth-first search over the decision tree.

- Uses a `queue` instead of a stack. Every node at depth `d` is expanded before any node at depth `d + 1`.
- Otherwise, it works like the DFS: skip and take children are enqueued, and leaves are pushed onto `st`.
- Leaves are reached in a different order than in DFS, so when two solutions have the same value, BFS may return a different set. The optimal value is the same.
- Memory use can reach about `2^n` queued states, which is the main cost of BFS.

### `set iterative_bfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the BFS for one instance. It has the same contract as the DFS wrappers.

### `set getMax(stack st)`

Returns the stored leaf with the highest `value`. If several leaves tie, the one stored first is returned. The stack must not be empty.

---

## `main.cpp`

Runs `recursive_dfs_Knapsack` on every dataset size in order.

- `DATASET_SIZES` lists the sizes provided with the course: 10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000. `DATASET_COUNT` is the number of entries.
- `main()` reads from `../data/datasets` (relative to the working directory).
- For each size it prints `== n=<n>`, then one line per instance:

```
KB000001 cap=2382 best=3310 weight=2351 items: 1 3 5 8 10
```

Items are listed one-based. Each size ends with a summary line, `== n=<n>: <solved> instances solved, <failed> failed`. If a dataset folder can't be opened, the program prints `skipped (dataset not found)` and moves on. The program ends with the total number of solved instances.

Running it with sizes above 20 can take a very long time, because the search examines up to `2^n` subsets per instance.

---

## Building and running

1. Put the datasets in `data/datasets/knapsack_n<NNNN>/`, next to `src/`. The `data/` folder is not committed.
2. Build all sources (for example with `g++ -std=c++11 -O2 src/common.cpp src/exhaustive.cpp src/main.cpp -o knapsack`).
3. Run `./knapsack` from the folder that contains `data/` and `src/`.

## Complexity summary

| Procedure | Time | Extra memory |
|---|---|---|
| Recursive DFS | `O(2^n)` | `O(n)` call stack, plus every leaf stored |
| Iterative DFS | `O(2^n)` | `O(n)` pending states, plus every leaf stored |
| Iterative BFS | `O(2^n)` | Queue of up to `O(2^n)` states |
| Dataset loading | `O(n)` per instance | `O(n)` per instance |

Each stored state also keeps an array of `n` integers.
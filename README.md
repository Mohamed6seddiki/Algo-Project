# Knapsack Project: Exhaustive Search

Exhaustive search for the 0/1 Knapsack problem, written in C++ using plain procedures and structs (no classes). The program loads benchmark instances from CSV files and solves each one by enumerating every candidate subset of items. Three search methods are implemented: recursive DFS, iterative DFS, and iterative BFS. All three find the same optimal value. `main.cpp` runs the recursive DFS over every dataset.

## Project layout

```
src/
  common.h        Instance struct and dataset loading procedures
  common.cpp      Implementation of the dataset loader
  exhaustive.h    set, stack, and queue structs and all search procedures
  exhaustive.cpp  Implementation of the search procedures
  main.cpp        Runs the recursive DFS on every dataset size
data/             Benchmark datasets (not committed, see "Building and running")
```

## Problem

Given `n` items, where item `j` has a weight `w[j]` and a value `v[j]`, and a knapsack of capacity `W`, choose a subset of items with total weight at most `W` and the largest possible total value. Each item can be taken at most once.

## Approach

The search builds a decision tree. Each level decides one item:

- **take** the item, if it still fits in the remaining capacity, or
- **skip** the item.

A path from the root to a leaf is one complete decision. Every leaf is a candidate solution, and the best candidate is the answer. Because every subset is a leaf (except those cut because they exceed the capacity), the search is exhaustive and the result is optimal.

Items are indexed from zero inside the code. Output lists them from one.

---

## Data structures

### `Instance` (`common.h`)

| Field | Type | Meaning |
|---|---|---|
| `id` | `char[32]` | Instance identifier, for example `KB000001` |
| `n` | `int` | Number of items |
| `capacity` | `int` | Knapsack capacity `W` |
| `weights` | `int*` | `weights[j]` is the weight of item `j + 1` |
| `values` | `int*` | `values[j]` is the value of item `j + 1` |

The two arrays are allocated by `read_instance` and released by `free_instance`.

### `set` (`exhaustive.h`)

A partial or complete decision in the search tree.

| Field | Type | Meaning |
|---|---|---|
| `A` | `int*` | `A[j] == 1` if item `j` is taken, `0` otherwise |
| `size` | `int` | Number of items `n` (length of `A`) |
| `value` | `int` | Total value of the items taken so far |
| `weight` | `int` | Total weight of the items taken so far |
| `next` | `int` | Index of the next item to decide |

A failed search returns a `set` with `A == nullptr` and `value == -1`. Check `A` for `nullptr` before reading it.

### `stack` (`exhaustive.h`)

A last-in, first-out list of `set` values. The DFS searches use it as their working list, and every search uses it to store its leaves.

| Field | Type | Meaning |
|---|---|---|
| `S` | `set*` | Array of stored sets |
| `possibilities` | `int` | Number of entries currently stored |

### `queue` (`exhaustive.h`)

A first-in, first-out list of `set` values, used by the BFS.

| Field | Type | Meaning |
|---|---|---|
| `Q` | `set*` | Array of queued sets. Dequeued entries stay in the array, so it grows with the total number of entries ever enqueued |
| `head` | `int` | Position of the next entry to dequeue |
| `tail` | `int` | Position where the next entry will be enqueued |

### Global variable

- `bool error` (`exhaustive.cpp`): set to `true` by a build procedure when a push or enqueue fails, usually because memory ran out. Each `*_Knapsack` procedure resets it at the start of a run and checks it at the end.

---

## Dataset procedures (`common.h`, `common.cpp`)

### `bool open_dataset(const char* root, int n, FILE** instances_file, FILE** items_file)`

Opens the two CSV files for size `n`:

```
<root>/knapsack_n<NNNN>/instances_n<NNNN>.csv
<root>/knapsack_n<NNNN>/items_n<NNNN>.csv
```

`<NNNN>` is `n` padded to four digits, so `10` becomes `0010`. Both files start with a header line, which the procedure skips.

- On success it returns `true`. The caller must close both files with `fclose`.
- On failure it prints the two paths it tried, closes anything it opened, sets both pointers to `nullptr`, and returns `false`.

### `bool read_instance(FILE* instances_file, FILE* items_file, int n, Instance* inst)`

Reads the next instance: one row from the instances file, then `n` rows from the items file.

- Fills `inst->id`, `inst->capacity`, and `inst->n`.
- Allocates `inst->weights` and `inst->values` with `new int[n]`. The caller releases them with `free_instance`.
- Stores each item at position `index - 1`, so the row order in the file doesn't matter.
- Returns `false` at end of file, on a malformed row, on an item index outside `1..n`, or when an item row's ID doesn't match the instance ID. Any arrays it allocated are freed before it returns.

### `void free_instance(Instance* inst)`

Releases `inst->weights` and `inst->values` and sets both pointers to `nullptr`. Call it once for every instance that `read_instance` returned `true` for.

---

## Set, stack, and queue procedures (`exhaustive.cpp`)

### `void initSet(set* s, int size)`

Creates the root decision for `size` items: allocates `s->A` with `size` zeros and sets `value = 0`, `weight = 0`, `next = 0`. The caller frees `s->A`.

### `void initStack(stack* st)`

Empties a stack: `possibilities = 0`, `S = nullptr`.

### `bool push(stack* st, set s)`

Adds a copy of `s` to the top of the stack. The copy gets its own `A` array, so later changes to `s.A` don't affect it. Growth uses `realloc`, which also works on an empty stack. Returns `false` if memory can't be allocated, and the stack is left unchanged.

### `bool pop(stack* st, set* out)`

Removes the top entry and copies it into `*out`. Returns `false` if the stack is empty. On success the caller owns `out->A`.

### `void initQueue(queue* q)`

Empties a queue: `Q = nullptr`, `head = 0`, `tail = 0`.

### `bool enqueue(queue* q, set s)`

Adds a copy of `s` at the back of the queue. It copies `s.A`, grows the array with `realloc`, and returns `false` on failure.

### `bool dequeue(queue* q, set* out)`

Copies the front entry into `*out` and advances `head`. Returns `false` if the queue is empty (`head == tail`). On success the caller owns `out->A`.

---

## Search procedures (`exhaustive.cpp`)

All search procedures share the same rules. For the current state with `i = next`:

- **Leaf:** if `i == size` or `weight >= W`, the state is complete. It is stored in the result stack.
- **Take:** if `weight + weights[i] <= W`, create a child with item `i` added.
- **Skip:** always create a child with item `i` left out.

Every leaf is stored, so the result is the best of all leaves.

### `void recursive_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

Recursive DFS over the decision tree.

- `s` is the current state, passed by value. Its `next` field is the item to decide.
- Explores the **take** branch first, then the **skip** branch.
- Pushes each leaf onto `st`. A failed push sets `error`.

### `set recursive_dfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the recursive DFS for one instance and returns the best solution.

1. Resets `error`, creates the root state, and runs `recursive_dfs_build_possibilities`.
2. If there was no error, returns the leaf with the highest value (see `getMax`). The returned `A` belongs to the caller; every other stored copy is released.
3. If there was an error, releases everything and returns a failed `set`.

### `void iterative_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

The same search, with an explicit stack instead of recursion.

- Pops a state, then pushes its **skip** child followed by its **take** child. Because the stack is last-in, first-out, the take child is popped next, so the leaves are reached in the same order as in the recursive version.
- Each state carries its own `next`, so no separate index is needed.
- Releases each popped state's array after its children have been copied.
- Pushes leaves onto `st`, then frees the work stack.

### `set iterative_dfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the iterative DFS for one instance, with the same contract as `recursive_dfs_Knapsack`.

### `void iterative_bfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st)`

Breadth-first search over the decision tree.

- Uses a `queue` in place of the stack, so every state at depth `d` is expanded before any state at depth `d + 1`.
- Otherwise identical to the iterative DFS: skip and take children are enqueued, and leaves are pushed onto `st`.
- Leaves are reached in a different order. When two solutions have the same value, BFS may return a different one from DFS. The optimal value is the same.

### `set iterative_bfs_Knapsack(const int weights[], const int values[], int k, int size)`

Runs the BFS for one instance, with the same contract as the DFS wrappers.

### `set getMax(stack st)`

Returns the stored leaf with the highest `value`. When several leaves tie, the first one stored is returned. The stack must not be empty.

---

## `main.cpp`

Runs `recursive_dfs_Knapsack` on every dataset size, in order.

- `DATASET_SIZES` lists the sizes provided with the course: 10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000.
- The dataset root is `../data/datasets`, relative to the working directory.
- For each size, it prints `== n=<n>`, then one line per instance:

  ```
  KB000001 cap=2382 best=3310 weight=2351 items: 1 3 5 8 10
  ```

- Each size ends with `== n=<n>: <solved> instances solved, <failed> failed`.
- If a dataset folder can't be opened, it prints `skipped (dataset not found)` and continues.
- The last line is the total number of solved instances.

Sizes above about 20 will take a very long time, because the search examines up to `2^n` subsets per instance.

---

## Building and running

1. Place the datasets in `data/datasets/knapsack_n<NNNN>/`, where `data/` is a sibling of `src/`. The `data/` folder is not committed.
2. Build:

   ```
   g++ -std=c++11 -O2 src/common.cpp src/exhaustive.cpp src/main.cpp -o knapsack
   ```

3. Run the program from a subfolder of the project root, such as `build/`. This makes `../data/datasets` resolve to the dataset folder.

---

## Complexity

Let `n` be the number of items. Every search stores every leaf in its results stack, and copying a state costs `O(n)`, so the time of each search is `O(n·2^n)`.

| Procedure | Time | Extra memory |
|---|---|---|
| Recursive DFS | `O(n·2^n)` | `O(n)` call frames; results stack of up to `2^n` leaves × `n` integers |
| Iterative DFS | `O(n·2^n)` | Work stack of `O(n)` states × `n` integers = `O(n²)`; results stack `O(n·2^n)` |
| Iterative BFS | `O(n·2^n)` | Queue of up to `2^(n+1)` states × `n` integers; results stack `O(n·2^n)` |
| Dataset loading (per instance) | `O(n)` | Two arrays of `n` integers, freed before the next instance is read |

The results stack is the dominant cost in all three searches, because it keeps every leaf rather than only the best one. The loader holds only one instance at a time, so its memory does not grow with `2^n`.
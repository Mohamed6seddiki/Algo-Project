# Knapsack Algorithms

This project implements and compares algorithms for the **0/1 Knapsack** and
**Fractional Knapsack** problems. It includes a C++17 command-line program,
benchmarking and plotting scripts, provided CSV datasets, and a technical report.

## Algorithms

| Problem | Command name | Approach |
|---|---|---|
| 0/1 Knapsack | `dfs_rec` | Recursive depth-first exhaustive search |
| 0/1 Knapsack | `dfs_it` | Iterative depth-first exhaustive search |
| 0/1 Knapsack | `bfs` | Breadth-first exhaustive search |
| 0/1 Knapsack | `dp_td` | Top-down dynamic programming with memoization |
| 0/1 Knapsack | `dp_bu` | Bottom-up dynamic programming with tabulation |
| Fractional Knapsack | `g_value` | Highest value first |
| Fractional Knapsack | `g_weight` | Lowest weight first |
| Fractional Knapsack | `g_ratio` | Highest value-to-weight ratio first |

The three greedy algorithms solve the fractional variant and may select a
fraction of an item. The ratio-first strategy is optimal for fractional
knapsack; the other two strategies are comparisons, not guaranteed-optimal
methods.

## Project layout

```text
src/                 C++ algorithm implementations and command-line program
data/datasets/       Benchmark CSV files
scripts/run.py       Run benchmarks and write result CSV files
scripts/plot.py      Summarize and plot benchmark results
results/plots/       Generated charts and summary tables
report/              LaTeX technical report and figures
Makefile             C++ build rules
```

## Requirements

- C++17 compiler (for example, MinGW-w64 `g++` on Windows)
- GNU Make to use the Makefile (optional if compiling directly)
- Python 3.10 or later
- Matplotlib to generate charts

Install Matplotlib if needed:

```powershell
python -m pip install matplotlib
```

## Build

From the project directory in PowerShell:

```powershell
make
```

On Windows this builds `knapsack.exe`. If Make is unavailable, build directly:

```powershell
g++ -O2 -std=c++17 -Wall -Wextra src/*.cpp -o knapsack.exe -lpsapi
```

On Linux or macOS, use `make`; the executable is named `knapsack`.

## Run one instance

The command takes an algorithm name, an instances CSV path, and an instance ID.
The matching `items_*.csv` file must be in the same folder as the instances
file.

```powershell
.\knapsack.exe dp_bu .\data\datasets\knapsack_n0020\instances_n0020.csv KB001001
```

Example output:

```text
dp_bu,KB000001,10,2382,3310,5,1:1;3:1;5:1;8:1;10:1,0.2,6000,ok
```

The CSV columns are:

```text
algo,instance,n,W,value,items,selected_items,time_ms,memory_kb,status
```

- `items`: number of selected items.
- `selected_items`: semicolon-separated `item_id:fraction` pairs. A fraction
  of `1` means the complete item was selected.
- `status`: `ok`, `error`, or another status reported by the benchmark runner,
  such as `timeout` or `resource_limit`.

The executable prints one CSV row to standard output. `dfs_rec`, `dfs_it`, and
`bfs` have exponential worst-case time. BFS stops safely if its estimated queue
storage reaches 128 MiB. The DP implementations refuse estimated tables larger
than 512 MiB.

## Run benchmarks

Example: run the two DP algorithms and three greedy strategies on the first
three instances of sizes 10, 20, and 30, repeating the experiment three times:

```powershell
python scripts/run.py `
  --sizes 10 20 30 `
  --replicates 3 `
  --runs 3 `
  --algo dp_td dp_bu g_value g_weight g_ratio `
  --timeout 20 `
  --output results/results.csv
```

Run exhaustive algorithms on small instances with a timeout:

```powershell
python scripts/run.py `
  --sizes 10 20 30 `
  --replicates 1 `
  --runs 3 `
  --algo dfs_rec dfs_it bfs `
  --timeout 2 `
  --output results/exhaustive.csv
```

Runner options:

- `--sizes`: item counts to include. Omit it to include every dataset size.
- `--replicates`: number of instance rows per size; defaults to `1`. Use `0`
  to run every row in the selected datasets.
- `--runs`: number of complete repetitions; defaults to `1`.
- `--algo`: one or more algorithm names. By default, all eight are run.
- `--timeout`: optional per-run timeout in seconds, including process startup
  and dataset loading.
- `--output`: destination CSV; defaults to `results/results.csv`.

**Caution:** Omitting `--sizes` and `--algo` runs every algorithm over every
dataset. Exhaustive search can take a long time, while large DP capacities may
exceed the memory guard. Timed-out and resource-limited runs are recorded with
their status and are excluded from plotted averages.

The result CSV also contains a `run` column identifying the repetition. For
short algorithms, the executable repeats calls internally to improve timing
resolution and reports the average per-call time.

## Plot and summarize results

```powershell
python scripts/plot.py `
  --input results/results.csv `
  --output-dir results/plots
```

This creates time and memory charts, grouped comparisons, and `summary.csv`.
When successful results for all three greedy strategies exist for the same
instances and runs, it also creates `quality_gap.png` and `quality_gap.csv`.
The quality gap is measured relative to `g_ratio`, the optimal fractional
strategy.

## Build the report

The report source is [report/main.tex](report/main.tex). With a LaTeX
distribution installed, build it from the `report` directory:

```powershell
cd report
pdflatex -interaction=nonstopmode main.tex
bibtex main
pdflatex -interaction=nonstopmode main.tex
pdflatex -interaction=nonstopmode main.tex
```

The resulting PDF is `report/main.pdf`.

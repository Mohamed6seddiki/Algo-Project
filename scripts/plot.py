#!/usr/bin/env python3

import argparse
import csv
import sys
from collections import defaultdict
from pathlib import Path
from statistics import fmean
from typing import Iterable, Sequence


def project_root() -> Path:
    return Path(__file__).resolve().parent.parent


def read_results(path: Path) -> list[dict[str, str]]:
    with path.open("r", newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        required = {"algo", "n", "time_ms", "memory_kb", "status"}
        if not required.issubset(reader.fieldnames or []):
            raise ValueError(
                "Results CSV must contain algo,n,time_ms,memory_kb,status columns"
            )
        return [
            row
            for row in reader
            if row.get("status", "").strip() == "ok"
        ]


def numeric_rows(
    rows: Iterable[dict[str, str]],
) -> list[dict[str, float | str]]:
    parsed: list[dict[str, float | str]] = []
    for row in rows:
        try:
            parsed.append({
                "algo": row["algo"],
                "n": float(row["n"]),
                "time_ms": float(row["time_ms"]),
                "memory_kb": float(row["memory_kb"]),
            })
        except (KeyError, TypeError, ValueError):
            continue
    return parsed


def aggregate(
    rows: Iterable[dict[str, float | str]],
    metric: str,
) -> dict[str, list[tuple[float, float]]]:
    grouped: dict[str, dict[float, list[float]]] = defaultdict(
        lambda: defaultdict(list)
    )
    for row in rows:
        grouped[str(row["algo"])][float(row["n"])].append(
            float(row[metric])
        )

    return {
        algorithm: [
            (n, fmean(values))
            for n, values in sorted(size_values.items())
        ]
        for algorithm, size_values in grouped.items()
    }


def write_summary(
    path: Path,
    rows: Iterable[dict[str, float | str]],
) -> None:
    time_series = aggregate(rows, "time_ms")
    memory_series = aggregate(rows, "memory_kb")
    algorithms = sorted(set(time_series) | set(memory_series))

    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["algo", "n", "mean_time_ms", "mean_memory_kb"])
        for algorithm in algorithms:
            times = dict(time_series.get(algorithm, []))
            memories = dict(memory_series.get(algorithm, []))
            for n in sorted(set(times) | set(memories)):
                writer.writerow([
                    algorithm,
                    int(n),
                    times.get(n, ""),
                    memories.get(n, ""),
                ])


def quality_gap_series(
    rows: Iterable[dict[str, str]],
) -> dict[str, list[tuple[float, float]]]:
    grouped: dict[tuple[str, str, float], dict[str, float]] = {}
    for row in rows:
        if row.get("status", "").strip() != "ok":
            continue
        try:
            n = float(row["n"])
            value = float(row["value"])
        except (KeyError, TypeError, ValueError):
            continue
        key = (row.get("instance", ""), row.get("run", "1"), n)
        grouped.setdefault(key, {})[row.get("algo", "")] = value

    gaps: dict[str, dict[float, list[float]]] = defaultdict(
        lambda: defaultdict(list)
    )
    for (_, _, n), values in grouped.items():
        optimum = values.get("g_ratio")
        if optimum is None or optimum <= 0:
            continue
        for algorithm in ("g_value", "g_weight", "g_ratio"):
            if algorithm in values:
                gaps[algorithm][n].append(
                    (optimum - values[algorithm]) / optimum * 100.0
                )

    return {
        algorithm: [
            (n, fmean(percentages))
            for n, percentages in sorted(size_gaps.items())
        ]
        for algorithm, size_gaps in gaps.items()
    }


def write_quality_gaps(
    path: Path,
    series: dict[str, list[tuple[float, float]]],
) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["algo", "n", "mean_gap_percent"])
        for algorithm, points in sorted(series.items()):
            for n, gap in points:
                writer.writerow([algorithm, int(n), gap])


def plot_series(
    pyplot,
    series: dict[str, list[tuple[float, float]]],
    title: str,
    y_label: str,
    output: Path,
    log_scale: bool = False,
) -> None:
    pyplot.figure(figsize=(10, 6))
    for algorithm, points in sorted(series.items()):
        xs = [point[0] for point in points]
        ys = [point[1] for point in points]
        pyplot.plot(xs, ys, marker="o", linewidth=1.5, label=algorithm)
    pyplot.xlabel("Number of items (n)")
    pyplot.ylabel(y_label)
    pyplot.title(title)
    if log_scale:
        has_zero_or_negative = any(
            value <= 0
            for points in series.values()
            for _, value in points
        )
        if has_zero_or_negative:
            pyplot.yscale("symlog", linthresh=0.01)
        else:
            pyplot.yscale("log")
    pyplot.grid(alpha=0.25)
    pyplot.legend(fontsize="small")
    pyplot.tight_layout()
    pyplot.savefig(output, dpi=150)
    pyplot.close()


def build_parser() -> argparse.ArgumentParser:
    root = project_root()
    parser = argparse.ArgumentParser(
        description="Plot knapsack benchmark results.",
    )
    parser.add_argument(
        "--input",
        type=Path,
        default=root / "results" / "results.csv",
        help="Input benchmark CSV.",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=root / "results" / "plots",
        help="Directory for generated PNG files and summary CSV.",
    )
    parser.add_argument(
        "--summary",
        type=Path,
        help="Optional summary CSV path.",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    input_path = args.input.resolve()
    output_dir = args.output_dir.resolve()

    try:
        raw_rows = read_results(input_path)
    except (FileNotFoundError, ValueError, csv.Error) as error:
        print(error, file=sys.stderr)
        return 1

    rows = numeric_rows(raw_rows)
    if not rows:
        print("No successful numeric benchmark rows found.", file=sys.stderr)
        return 1

    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as pyplot
    except ImportError:
        print("matplotlib is required to generate plots.", file=sys.stderr)
        return 1

    output_dir.mkdir(parents=True, exist_ok=True)
    summary_path = (
        args.summary.resolve()
        if args.summary
        else output_dir / "summary.csv"
    )
    write_summary(summary_path, rows)

    time_series = aggregate(rows, "time_ms")
    memory_series = aggregate(rows, "memory_kb")
    quality_gaps = quality_gap_series(raw_rows)
    plot_series(
        pyplot,
        time_series,
        "Execution Time by Algorithm",
        "Mean time (ms)",
        output_dir / "time_by_n.png",
        log_scale=True,
    )
    plot_series(
        pyplot,
        memory_series,
        "Peak Memory by Algorithm",
        "Mean peak memory (KB)",
        output_dir / "memory_by_n.png",
        log_scale=True,
    )

    algorithm_groups = {
        "exhaustive": {"dfs_rec", "dfs_it", "bfs"},
        "dynamic_programming": {"dp_td", "dp_bu"},
        "greedy": {"g_value", "g_weight", "g_ratio"},
        "exhaustive_vs_dp": {"dfs_rec", "dfs_it", "bfs", "dp_td", "dp_bu"},
    }
    for group_name, names in algorithm_groups.items():
        group_times = {
            algorithm: points
            for algorithm, points in time_series.items()
            if algorithm in names
        }
        if group_times:
            plot_series(
                pyplot,
                group_times,
                f"Execution Time - {group_name.replace('_', ' ').title()}",
                "Mean time (ms)",
                output_dir / f"time_{group_name}.png",
                log_scale=True,
            )

        group_memory = {
            algorithm: points
            for algorithm, points in memory_series.items()
            if algorithm in names
        }
        if group_memory:
            plot_series(
                pyplot,
                group_memory,
                f"Peak Memory - {group_name.replace('_', ' ').title()}",
                "Mean peak memory (KB)",
                output_dir / f"memory_{group_name}.png",
                log_scale=True,
            )

    if quality_gaps:
        write_quality_gaps(output_dir / "quality_gap.csv", quality_gaps)
        plot_series(
            pyplot,
            quality_gaps,
            "Fractional Knapsack Quality Gap",
            "Mean gap from ratio optimum (%)",
            output_dir / "quality_gap.png",
        )

    print(f"Wrote plots and summary to {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
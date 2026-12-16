#!/usr/bin/env python3

import argparse
import csv
import subprocess
import sys
from pathlib import Path
from typing import Iterable, Sequence


ALGORITHMS = (
    "dfs_rec",
    "dfs_it",
    "bfs",
    "dp_td",
    "dp_bu",
    "g_value",
    "g_weight",
    "g_ratio",
)

EXECUTABLE_COLUMNS = (
    "algo",
    "instance",
    "n",
    "W",
    "value",
    "items",
    "selected_items",
    "time_ms",
    "memory_kb",
    "status",
)
OUTPUT_COLUMNS = EXECUTABLE_COLUMNS + ("run",)


def project_root() -> Path:
    return Path(__file__).resolve().parent.parent


def find_instance_files(data_dir: Path, sizes: Sequence[int] | None) -> list[Path]:
    if not data_dir.is_dir():
        raise FileNotFoundError(f"Dataset directory not found: {data_dir}")

    files = sorted(data_dir.glob("knapsack_n*/instances_n*.csv"))
    if sizes:
        selected = set(sizes)
        files = [
            path
            for path in files
            if parse_folder_size(path.parent.name) in selected
        ]
    return files


def parse_folder_size(folder_name: str) -> int | None:
    prefix = "knapsack_n"
    if not folder_name.startswith(prefix):
        return None
    try:
        return int(folder_name[len(prefix):])
    except ValueError:
        return None


def read_instances(path: Path, replicates: int) -> list[tuple[str, str, str]]:
    with path.open("r", newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        required = {"instance_id", "n", "capacity"}
        if not required.issubset(reader.fieldnames or []):
            raise ValueError(f"Missing required instance columns in {path}")
        instances = [
            (
                row["instance_id"].strip(),
                row["n"].strip(),
                row["capacity"].strip(),
            )
            for row in reader
            if row.get("instance_id", "").strip()
        ]
    if replicates > 0:
        return instances[:replicates]
    return instances


def parse_result_line(output: str) -> dict[str, str] | None:
    line = next((line for line in output.splitlines() if line.strip()), "")
    if not line:
        return None
    try:
        values = next(csv.reader([line]))
    except csv.Error:
        return None
    if len(values) != len(EXECUTABLE_COLUMNS):
        return None
    return dict(zip(EXECUTABLE_COLUMNS, values))


def run_benchmarks(
    executable: Path,
    instance_files: Iterable[Path],
    algorithms: Sequence[str],
    replicates: int,
    timeout: float | None,
    runs: int,
) -> list[dict[str, str]]:
    rows: list[dict[str, str]] = []
    for run_number in range(1, runs + 1):
        for instances_path in instance_files:
            for instance_id, item_count, capacity in read_instances(
                instances_path, replicates
            ):
                for algorithm in algorithms:
                    command = [
                        str(executable),
                        algorithm,
                        str(instances_path),
                        instance_id,
                    ]
                    try:
                        completed = subprocess.run(
                            command,
                            capture_output=True,
                            text=True,
                            timeout=timeout,
                            check=False,
                        )
                        row = parse_result_line(completed.stdout)
                        if row is None:
                            row = {
                                "algo": algorithm,
                                "instance": instance_id,
                                "n": "",
                                "W": "",
                                "value": "",
                                "items": "",
                                "selected_items": "",
                                "time_ms": "",
                                "memory_kb": "",
                                "status": "error",
                            }
                        row["instance"] = row["instance"] or instance_id
                        row["n"] = row["n"] or item_count
                        row["W"] = row["W"] or capacity
                        row["run"] = str(run_number)
                        rows.append(row)
                        if completed.returncode != 0:
                            message = completed.stderr.strip()
                            if message:
                                print(message, file=sys.stderr)
                                if "RESOURCE_LIMIT:" in message:
                                    row["status"] = "resource_limit"
                    except subprocess.TimeoutExpired:
                        rows.append({
                            "algo": algorithm,
                            "instance": instance_id,
                            "n": item_count,
                            "W": capacity,
                            "value": "",
                            "items": "",
                            "selected_items": "",
                            "time_ms": "",
                            "memory_kb": "",
                            "status": "timeout",
                            "run": str(run_number),
                        })
                    except OSError as error:
                        print(f"Could not run {executable}: {error}", file=sys.stderr)
                        raise
        print(f"Completed measurement run {run_number}/{runs}")
    return rows


def write_results(path: Path, rows: Iterable[dict[str, str]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=OUTPUT_COLUMNS)
        writer.writeheader()
        writer.writerows(rows)


def build_parser() -> argparse.ArgumentParser:
    root = project_root()
    parser = argparse.ArgumentParser(
        description="Run knapsack algorithms over the CSV datasets.",
    )
    parser.add_argument(
        "--executable",
        type=Path,
        default=root / ("knapsack.exe" if sys.platform.startswith("win") else "knapsack"),
        help="Path to the built knapsack executable.",
    )
    parser.add_argument(
        "--data",
        type=Path,
        default=root / "data" / "datasets",
        help="Dataset root directory.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=root / "results" / "results.csv",
        help="CSV file receiving benchmark rows.",
    )
    parser.add_argument(
        "--algo",
        nargs="+",
        choices=ALGORITHMS,
        default=list(ALGORITHMS),
        help="Algorithms to run.",
    )
    parser.add_argument(
        "--sizes",
        nargs="+",
        type=int,
        help="Item counts to run, for example --sizes 10 20 30.",
    )
    parser.add_argument(
        "--replicates",
        type=int,
        default=1,
        help="Number of instance rows to run per dataset (0 runs every row).",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        help="Per-run timeout in seconds.",
    )
    parser.add_argument(
        "--runs",
        type=int,
        default=1,
        help="Number of complete measurement repetitions.",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    executable = args.executable.resolve()
    data_dir = args.data.resolve()
    output = args.output.resolve()

    if not executable.is_file():
        print(
            f"Executable not found: {executable}\n"
            "Build it first with 'make' (or 'make all').",
            file=sys.stderr,
        )
        return 1
    if args.replicates < 0:
        print("--replicates must be zero or a positive integer", file=sys.stderr)
        return 2
    if args.runs < 1:
        print("--runs must be at least 1", file=sys.stderr)
        return 2

    try:
        instance_files = find_instance_files(data_dir, args.sizes)
        if not instance_files:
            print("No matching instance CSV files found.", file=sys.stderr)
            return 1
        rows = run_benchmarks(
            executable,
            instance_files,
            args.algo,
            args.replicates,
            args.timeout,
            args.runs,
        )
        write_results(output, rows)
        print(f"Wrote {len(rows)} benchmark rows to {output}")
        return 0
    except (FileNotFoundError, ValueError, csv.Error) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
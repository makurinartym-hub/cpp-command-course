"""Measure the console program end to end using a temporary directory."""

import argparse
from pathlib import Path
import statistics
import subprocess
import tempfile
import time


def measure(command, directory, runs):
    for _ in range(3):
        subprocess.run(command, cwd=directory, stdout=subprocess.DEVNULL, check=True)

    durations = []
    for _ in range(runs):
        start = time.perf_counter_ns()
        subprocess.run(command, cwd=directory, stdout=subprocess.DEVNULL, check=True)
        durations.append((time.perf_counter_ns() - start) / 1_000_000)
    return min(durations), statistics.median(durations), max(durations)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("demo", type=Path)
    parser.add_argument("--runs", type=int, default=30)
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs must be at least one")

    demo = str(args.demo.resolve())
    print("| Scenario | Runs | Minimum, ms | Median, ms | Maximum, ms |")
    print("| --- | ---: | ---: | ---: | ---: |")
    with tempfile.TemporaryDirectory() as work:
        for name, command in [
            ("Full demonstration", [demo]),
            ("Replay from attack.bin", [demo, "replay", "attack.bin"]),
        ]:
            minimum, median, maximum = measure(command, work, args.runs)
            print(f"| {name} | {args.runs} | {minimum:.3f} | {median:.3f} | {maximum:.3f} |")


if __name__ == "__main__":
    main()

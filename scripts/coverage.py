"""Combine executed project lines from GCC gcov JSON reports."""

import argparse
from collections import defaultdict
import gzip
import json
from pathlib import Path
import subprocess
import tempfile


def collect_lines(root, build):
    records = sorted(build.rglob("*.gcno"))
    if not records:
        raise SystemExit(f"No gcov records found in {build}")

    lines = defaultdict(dict)
    for record in records:
        with tempfile.TemporaryDirectory() as work:
            subprocess.run(
                ["gcov", "--json-format", str(record)],
                cwd=work,
                stdout=subprocess.DEVNULL,
                check=True,
            )
            for report in Path(work).glob("*.gcov.json.gz"):
                with gzip.open(report, "rt", encoding="utf-8") as file:
                    data = json.load(file)
                for source in data["files"]:
                    filename = (Path(data["current_working_directory"]) / source["file"]).resolve()
                    if not filename.is_relative_to(root):
                        continue
                    relative = filename.relative_to(root)
                    if relative.parts[0] not in {"src", "include"}:
                        continue
                    for line in source["lines"]:
                        number = line["line_number"]
                        executed = line["count"] > 0
                        lines[relative][number] = lines[relative].get(number, False) or executed
    return lines


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--minimum", type=float, default=70)
    args = parser.parse_args()

    lines = collect_lines(args.root.resolve(), args.build.resolve())
    if not lines:
        raise SystemExit("No coverage records for project sources")

    print("| Project file | Executed lines | Instrumented lines | Line coverage |")
    print("| --- | ---: | ---: | ---: |")
    covered = total = 0
    for filename, counters in sorted(lines.items()):
        hits = sum(counters.values())
        count = len(counters)
        covered += hits
        total += count
        print(f"| `{filename.as_posix()}` | {hits} | {count} | {100 * hits / count:.2f}% |")

    percentage = 100 * covered / total
    print(f"| **Total** | **{covered}** | **{total}** | **{percentage:.2f}%** |")
    return 0 if percentage >= args.minimum else 1


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Deterministic native CLI module-loader benchmark harness.

Requires Linux /usr/bin/time (GNU time). It creates isolated temporary projects,
runs the real `sok run` CLI, and records wall time and peak child RSS.
This is a measurement tool, not a test of the SOK-owned S3D2A VM.
"""
from __future__ import annotations

import argparse
import json
import os
import platform
import shutil
import subprocess
import tempfile
import time
from pathlib import Path


def write_module(path: Path, imports: list[str], padding_bytes: int = 0,
                 instructions: int = 0) -> None:
    lines = [f"paké {name}" for name in imports]
    lines.extend("tulis 1" for _ in range(instructions))
    source = ("\n".join(lines) + ("\n" if lines else ""))
    if padding_bytes:
        if padding_bytes < len(source.encode("utf-8")):
            raise ValueError("padding_bytes is smaller than generated source")
        source += " " * (padding_bytes - len(source.encode("utf-8")))
    path.write_text(source, encoding="utf-8")


def run_case(binary: Path, project: Path, label: str, repeats: int,
             time_bin: str) -> dict:
    command = [str(binary), "run", str(project / "main.sok")]
    samples = []
    for iteration in range(repeats + 1):  # first run is warm-up
        with tempfile.NamedTemporaryFile(prefix="sok-time-", delete=False) as out:
            time_path = Path(out.name)
        start = time.perf_counter()
        try:
            completed = subprocess.run(
                [time_bin, "-f", "%e %M", "-o", str(time_path), *command],
                cwd=project, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                text=True, check=False,
            )
            elapsed = time.perf_counter() - start
            measured = time_path.read_text(encoding="utf-8").strip().split()
        finally:
            time_path.unlink(missing_ok=True)
        if completed.returncode != 0:
            raise RuntimeError(
                f"{label}: CLI failed (exit {completed.returncode}): "
                f"{completed.stderr[-2000:]}"
            )
        if len(measured) != 2:
            raise RuntimeError(f"{label}: unexpected GNU time output: {measured!r}")
        if iteration:
            samples.append({
                "wall_seconds_gnu_time": float(measured[0]),
                "wall_seconds_including_process_start": round(elapsed, 6),
                "peak_rss_kib": int(measured[1]),
            })
    # GNU time's %e is only centisecond-resolution on these runners and
    # reports 0.00 for sub-centisecond cases. Use the parent monotonic clock
    # for summary statistics; retain GNU time's value as a secondary sample.
    times = sorted(x["wall_seconds_including_process_start"] for x in samples)
    rss = [x["peak_rss_kib"] for x in samples]
    middle = len(times) // 2
    median = times[middle] if len(times) % 2 else (times[middle - 1] + times[middle]) / 2
    return {
        "case": label,
        "repeats": repeats,
        "median_wall_seconds_including_process_start": median,
        "max_wall_seconds_including_process_start": max(times),
        "max_peak_rss_kib": max(rss),
        "samples": samples,
    }


def prepare_case(root: Path, name: str) -> Path:
    project = root / name
    project.mkdir(parents=True, exist_ok=True)
    return project


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--work-dir", type=Path)
    parser.add_argument("--sizes", default="1,4,16,64")
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--time-bin", default="/usr/bin/time")
    parser.add_argument("--json", type=Path, default=Path("s3d2a-benchmark-results.json"))
    args = parser.parse_args()

    binary = args.binary.resolve()
    if not binary.is_file():
        parser.error(f"binary does not exist: {binary}")
    if args.repeats < 1:
        parser.error("--repeats must be at least 1")
    time_bin = shutil.which(args.time_bin)
    if not time_bin:
        parser.error(f"GNU time not found: {args.time_bin}")
    sizes = [int(item) for item in args.sizes.split(",")]
    if not sizes or any(size < 1 for size in sizes):
        parser.error("--sizes must be comma-separated positive integers")

    owned_temp = args.work_dir is None
    temporary = tempfile.TemporaryDirectory(prefix="sok-s3d2a-") if owned_temp else None
    root = Path(temporary.name) if temporary else args.work_dir.resolve()
    root.mkdir(parents=True, exist_ok=True)
    try:
        compiler_version = subprocess.run(
            ["cc", "--version"], capture_output=True, text=True, check=False
        ).stdout.splitlines()[0]
    except (OSError, IndexError):
        compiler_version = "unavailable"
    memory_total_kib = None
    try:
        for line in Path("/proc/meminfo").read_text(encoding="utf-8").splitlines():
            if line.startswith("MemTotal:"):
                memory_total_kib = int(line.split()[1])
                break
    except OSError:
        pass
    cgroup_memory_limit = None
    try:
        cgroup_memory_limit = Path("/sys/fs/cgroup/memory.max").read_text(
            encoding="utf-8"
        ).strip()
    except OSError:
        pass
    results = {
        "purpose": "native module-loader baseline only; not S3D2A conformance",
        "platform": platform.platform(),
        "processor": platform.processor(),
        "logical_cpus": os.cpu_count(),
        "memory_total_kib": memory_total_kib,
        "cgroup_memory_limit_bytes": cgroup_memory_limit,
        "compiler_version": compiler_version,
        "python": platform.python_version(),
        "binary": str(binary),
        "repeats": args.repeats,
        "sizes": sizes,
        "cases": [],
    }
    try:
        for size in sizes:
            project = prepare_case(root, f"single-source-{size}")
            module = project / "payload.sok"
            write_module(module, [], padding_bytes=max(16, size * 1024), instructions=1)
            write_module(project / "main.sok", ["payload"])
            results["cases"].append(run_case(binary, project, f"single-source-{size}KiB",
                                               args.repeats, time_bin))

            project = prepare_case(root, f"wide-{size}")
            names = [f"mod{i:05d}" for i in range(size)]
            write_module(project / "main.sok", names)
            for name in names:
                write_module(project / f"{name}.sok", [], instructions=1)
            results["cases"].append(run_case(binary, project, f"wide-{size}-modules",
                                               args.repeats, time_bin))

            project = prepare_case(root, f"deep-{size}")
            names = [f"dep{i:05d}" for i in range(size)]
            write_module(project / "main.sok", [names[0]])
            for index, name in enumerate(names):
                children = [names[index + 1]] if index + 1 < len(names) else []
                write_module(project / f"{name}.sok", children, instructions=1)
            results["cases"].append(run_case(binary, project, f"deep-{size}-modules",
                                               args.repeats, time_bin))

            project = prepare_case(root, f"shared-{size}")
            branches = [f"branch{i:05d}" for i in range(size)]
            write_module(project / "main.sok", branches)
            for name in branches:
                write_module(project / f"{name}.sok", ["common"])
            write_module(project / "common.sok", [], instructions=1)
            results["cases"].append(run_case(binary, project, f"shared-dependency-{size}-branches",
                                               args.repeats, time_bin))

            project = prepare_case(root, f"repeated-{size}")
            repeated = ["shared"] * size
            write_module(project / "main.sok", repeated)
            write_module(project / "shared.sok", [], instructions=1)
            results["cases"].append(run_case(binary, project, f"repeated-import-{size}",
                                               args.repeats, time_bin))

            project = prepare_case(root, f"instructions-{size}")
            write_module(project / "main.sok", ["payload"])
            write_module(project / "payload.sok", [], instructions=size * 100)
            results["cases"].append(run_case(binary, project, f"instructions-{size * 100}",
                                               args.repeats, time_bin))

        output = args.json.resolve()
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({
            "result_file": str(output),
            "case_count": len(results["cases"]),
            "results": [
                {k: v for k, v in case.items() if k != "samples"}
                for case in results["cases"]
            ],
        }, indent=2))
    finally:
        if temporary:
            temporary.cleanup()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

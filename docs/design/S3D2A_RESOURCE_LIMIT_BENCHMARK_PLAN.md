# S3D2A Resource-Limit Benchmark Plan

Status: measurement plan; no numeric policy defaults are approved yet.

## 1. Purpose

Choose finite, deterministic S3D2A limits from repeatable measurements rather than copying unrelated limits such as `PATH_MAX` or `SOK_VM_DEFAULT_MAX_STACK`.

The measurements establish an engineering envelope for the supported CI hosts. They do not prove safety against hostile native code and do not replace the host resolver's root-containment checks.

## 2. Baseline facts

The current native CLI loader in `runtime/native/src/sok_main.c`:

- reads a source or bytecode file by seeking to its end and allocating `file_size + 1`; it has no loader-level maximum source-byte check;
- grows the active-import array and successful module cache dynamically;
- roots module environments in `cache_roots` for the runtime lifetime;
- checks active canonical paths for cycles and reuses successfully cached modules by canonical path;
- restores the importing source path after nested module execution.

The current native binding merge in `runtime/native/src/sok_value.c` preflights conflicting names and reserves the destination hash table, but `sok_dictionary_set` can still allocate insertion-order storage during the commit loop. The S3D2A implementation must provide all-or-nothing merge behavior even if native OOM behavior remains weaker.

## 3. Measurement environment

Run on both supported Ubuntu baselines:

- Ubuntu 22.04 x86_64
- Ubuntu 24.04 x86_64

Record for every run:

- OS image and kernel;
- CPU model and available logical CPUs;
- memory limit / cgroup limit when present;
- compiler version and CFLAGS;
- SOK commit SHA and build mode;
- workload parameters and generated graph manifest;
- wall-clock duration and peak resident set size (RSS);
- exit status and exact diagnostic for rejected workloads.

Use the same release-like optimized build for policy measurements. Run a smaller sanitizer pass separately to catch lifetime and cleanup defects; do not mix sanitizer RSS into the production envelope.

## 3.1. Existing harness

A deterministic Linux harness has been added at `runtime/native/tests/benchmark_module_loader.py`. It invokes the real native CLI and records GNU `time` wall time and peak RSS in KiB. It includes single-source size, wide graph, deep graph, shared dependency, repeated import, and instruction-count workloads.

Example after building the native CLI from `runtime/native`:

```sh
python3 tests/benchmark_module_loader.py \\
  --binary build/sok \\
  --sizes 1,4,16,64 \\
  --repeats 5 \\
  --json build/s3d2a-benchmark-results.json
```

Run the command on both Ubuntu CI baselines. Preserve the JSON output as a CI artifact. The harness currently measures the **native baseline only**; it does not test S3D2A semantics, and it does not establish policy limits until results are reviewed. Sanitizer runs should be separate from optimized-build measurements.

## 4. Workload families

Generate deterministic temporary project trees using the existing native module-loader test syntax and CLI invocation. The generator must record every generated path and source byte count.

1. **Single-module size sweep** — one entry source importing one module, with module source sizes increasing geometrically. Measures source read, lex/parse/compile, and per-module memory.
2. **Wide graph** — one entry imports many independent modules. Measures unique-module accounting, cache growth, and retained environments.
3. **Deep graph** — a linear import chain. Measures active import depth and nested execution state.
4. **Shared dependency graph** — multiple modules import the same canonical dependency. Confirms cache reuse and measures cache effectiveness.
5. **Repeated import** — one module is imported repeatedly through the same canonical identity. Confirms one execution and stable binding identity without duplicate cache growth.
6. **Large compiled output** — modules with increasing instruction and constant counts. Measures compiler and VM bytecode budgets independently from source bytes.
7. **Failure cleanup** — fail at the deepest module, after compilation, and during export conflict. Repeat within one process where the harness permits; verify temporary active-import entries and roots are released and a subsequent valid import succeeds.
8. **Cycle and path rejection** — direct/indirect cycles, traversal-like module names, symlink escape, non-regular files, and paths outside configured roots. These are correctness/security tests, not performance targets.

Each workload must have a small correctness control case and a larger stress case. Keep generated graphs deterministic from a fixed seed.

## 5. Sampling and interpretation

For each workload size, perform one warm-up and at least five measured repetitions. Report median and maximum wall time and peak RSS; retain raw per-run measurements as CI artifacts.

Do not select limits at the first failure point. Identify the largest reliably passing size, the first deterministic policy rejection after limits are implemented, and the memory/time headroom between them. Leave headroom for the entry program, runtime, compiler, and normal variance.

The selected limits must be mutually consistent. For example, the maximum source size, maximum module count, and maximum import depth must be simultaneously achievable within the aggregate instruction/constant and memory budgets.

## 5.1. Native baseline results (2026-12-29)

The optimized native CLI benchmark completed on both CI images with five measured repetitions after warm-up. The extended run covered 1, 4, 16, 64, 128, and 256 for each workload family. Raw JSON artifacts are attached to S3D2A Resource Benchmark workflow run [#4](https://github.com/Rdentertainment/sok-language/actions/runs/52433127053).

| Workload | Ubuntu 22.04 median | Ubuntu 24.04 median | Peak RSS 22.04 / 24.04 |
|---|---:|---:|---:|
| Single source, 256 KiB | 0.959 ms | 2.170 ms | 2,304 / 2,324 KiB |
| Wide graph, 256 modules | 2.297 ms | 4.935 ms | 2,304 / 2,408 KiB |
| Deep graph, 256 modules | 2.957 ms | 6.512 ms | 4,864 / 5,056 KiB |
| Shared dependency, 256 branches | 2.907 ms | 6.924 ms | 2,304 / 2,408 KiB |
| Repeated import, 256 references | 1.407 ms | 3.299 ms | 2,304 / 2,492 KiB |
| 25,600 source instructions | 10.548 ms | 15.011 ms | 17,024 / 17,060 KiB |

For reference, at size 64 the medians were: single source 0.723 / 1.406 ms; wide graph 1.031 / 2.053 ms; deep graph 1.161 / 2.409 ms; shared dependency 1.174 / 2.518 ms; repeated import 0.814 / 1.813 ms; 6,400 instructions 3.060 / 4.692 ms (Ubuntu 22.04 / 24.04 respectively).

These values describe only the current native CLI process on GitHub-hosted runners. They are not S3D2A performance targets, do not isolate every allocator/compiler cost, and are too small a range to choose production resource caps. Differences between runner images are material; preserve both platform results rather than averaging them into one expected latency. GNU `time %e` has centisecond resolution and reads as zero for these short runs; the harness therefore uses a monotonic high-resolution process timer for summary statistics and retains GNU time as a secondary cross-check.

The 256-size pass proves only that these generated workloads completed at that size on the two CI images. It does not establish a safe upper bound or a failure boundary. Before numeric defaults are approved, expand the stress envelope and include failure-at-limit tests, allocator-failure injection for export merge, and repeated failed-import cleanup checks. Do not extrapolate a production ceiling from this baseline.

## 6. Policy dimensions to freeze

S3D2A design review must approve finite defaults and documented override behavior for:

- maximum module-name bytes;
- maximum source bytes per module;
- maximum unique modules per execution;
- maximum active import depth;
- maximum instructions and constants per module;
- maximum aggregate instructions and constants across the import graph;
- maximum retained successful module environments/cache entries;
- maximum diagnostic bytes.

Every limit must have a named error category, deterministic boundary tests at limit-minus-one / limit / limit-plus-one where meaningful, and cleanup assertions. Host-provided limits may lower the defaults; they must not silently raise them beyond a documented hard ceiling.

## 7. Acceptance gates

Do not begin S3D2A implementation until all of the following are true:

- The benchmark harness uses the repository's real module syntax and CLI path.
- Both Ubuntu baselines produce repeatable measurements.
- Raw results and a concise summary are attached to the PR/CI run.
- Numeric defaults are justified by observed resource envelopes and documented headroom.
- Boundary tests cover every selected limit.
- Failure-path tests prove active-import state and temporary roots/environments are cleaned.
- The SOK VM's host resolver capability and opaque source identity contract are frozen.
- Export merge preallocates all required storage before mutating the destination, preserving shared binding-cell identity.

## 8. Explicit non-goals

This plan does not authorize implementation, merge, package management, registry access, network imports, arbitrary filesystem access, `.sokbc` loading, or changes to the Python reference interpreter / Gate B1. S3D2A remains source-module-only (`.sok`) and must fail closed for unsupported artifact formats.

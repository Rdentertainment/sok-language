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

## 5.1. First native baseline results (2026-12-29)

The first optimized native CLI benchmark completed successfully on both CI images using five measured repetitions after warm-up. Raw JSON artifacts are attached to the S3D2A Resource Benchmark workflow run.

| Workload at size 64 | Ubuntu 22.04 median | Ubuntu 24.04 median | Peak RSS 22.04 / 24.04 |
|---|---:|---:|---:|
| Single source, 64 KiB | 1.583 ms | 1.537 ms | 2,176 / 2,244 KiB |
| Wide graph, 64 modules | 2.769 ms | 2.427 ms | 2,176 / 2,272 KiB |
| Deep graph, 64 modules | 3.273 ms | 2.906 ms | 2,816 / 2,920 KiB |
| Shared dependency, 64 branches | 3.527 ms | 3.142 ms | 2,176 / 2,244 KiB |
| Repeated import, 64 references | 2.139 ms | 1.971 ms | 2,176 / 2,368 KiB |
| 6,400 source instructions | 6.145 ms | 6.194 ms | 5,760 / 5,768 KiB |

These values describe only the current native CLI process on GitHub-hosted runners. They are not S3D2A performance targets, do not isolate every allocator/compiler cost, and are too small a range to choose production resource caps. GNU `time %e` has centisecond resolution and reads as zero for these short runs; the harness therefore uses a monotonic high-resolution process timer for summary statistics and retains GNU time as a secondary cross-check.

The next stress pass extends the matrix through 256 modules/depth, 256 KiB source, and 25,600 instructions. Review that pass before proposing numeric defaults. Do not extrapolate a production ceiling from the 64-size baseline.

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

# Native Module Loader Architecture

Status: implemented in the experimental native C11 CLI. This document records the design constraints and implementation decisions; it is not a claim of a package manager or complete Python/native semantic parity.

## Reference semantics

The Python interpreter is the behavioral reference:

- Resolve `<name>.sokbc` first and `<name>.sok` second relative to the importing source file in source CLI mode.
- Canonicalize the candidate path and reject paths outside the entry-point project root.
- Cache a module after successful execution.
- Detect an import cycle using the active loading stack.
- Execute each module in its own environment whose parent is the shared global environment.
- Export only module-local bindings into the importing environment.
- Preserve binding identity and mutability; reject conflicting local names atomically.

## Native VM constraint

Native closures contain a function ID and captured environment. The VM must resolve that function ID against the bytecode program that created the closure, not whichever program happens to be executing the caller. A naive loader that compiles modules as separate programs but dispatches closures against the entry-point prototype table is unsafe.

## Selected bytecode ownership model

The native VM uses immutable, reference-counted `SokBytecodeImage` objects. An image deep-copies constants (including string bytes), instructions, prototypes, parameter metadata, and source maps. VM-created closures retain the image that owns their function prototype. A call switches to the closure's image and restores the caller image and instruction position on return. Active callees remain rooted for the lifetime of their call frames.

This permits compiler-owned module programs to be destroyed after execution while exported closures remain callable.

## Implemented loader behavior

The native CLI connects the `SOK_BC_IMPORT` opcode to a source-aware import callback. The loader:

1. Accepts one ASCII identifier as the module name.
2. Resolves sibling modules relative to the source file currently importing it. Ordinary source CLI mode prefers `.sokbc`, then falls back to `.sok`; standalone VM and bytecode-only bootstrap modes accept `.sokbc` only.
3. Canonicalizes the candidate path and requires it to remain inside the canonical directory of the entry-point source file.
4. Rejects missing files, non-regular files, and paths that escape the project root (including symlink escapes).
5. Detects cycles using an active-loading stack.
6. Caches successfully loaded modules by canonical path.
7. Executes each module in its own environment parented by the shared global environment.
8. Exports module-local bindings while preserving binding identity and mutability; conflicting names are rejected atomically.
9. Retains module environments through an explicit GC root list and retains bytecode images through closure ownership.

The CLI acceptance fixture covers nested imports, repeated import/cache reuse, cross-module function calls and arithmetic, plus missing-module failure. Strict C11, ASan, and UBSan checks are part of CI.

## Current limits

The native loader is a local source-module loader, not a package manager. It does not provide:

- Configurable standard-library search paths.
- A packaged or automatically installed standard library.
- Package manifests, dependency resolution, registries, or semantic versions.
- Multi-component module paths or namespace aliases.
- A general cross-project module trust model.

The current project-root restriction is intentional. A future standard-library directory must be an explicit trusted root, canonicalized separately from the project root; it must not weaken project-module confinement.

## Next extension: standard-library search path

The proposed CLI contract is:

```sh
sok run --stdlib <directory> <file.sok>
```

Resolution order for ordinary source CLI mode:

1. Try `<name>.sokbc`, then `<name>.sok`, in the importing source file's directory.
2. If no local module exists, try the explicitly configured standard-library root with the same `.sokbc`-before-`.sok` precedence.
3. Canonicalize the selected file and verify it is inside the project root or the configured standard-library root, respectively.
4. Cache by canonical path so identical files loaded through different routes share one module record.
5. For imports originating inside a standard-library module, resolve siblings in that module's directory first, then fall back to the same standard-library root.

The standard-library root must be opt-in; an implicit current-working-directory search would make module resolution depend on ambient process state. The CLI rejects an invalid configured directory before executing the entry point. Tests cover local-module shadowing, stdlib fallback, nested stdlib imports, missing modules, symlink escapes from both roots, cache reuse, and project-root confinement.

## Acceptance example

Given a configured standard-library directory containing `matematika.sok`:

```sok
paké matematika
tulis tambah(10, 20)
```

The program should load the module without copying it into the project directory. This behavior is a future acceptance target; the current CLI does not yet implement `--stdlib`.

## Non-goals

- Loading Python pickle or Python object memory.
- Treating native bytecode as a stable serialized ABI.
- Replacing the Python reference interpreter before conformance.
- Self-hosting or direct AI/robotics control as part of module loading.

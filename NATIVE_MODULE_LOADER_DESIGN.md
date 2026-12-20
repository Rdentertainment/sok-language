# Native Module Loader Architecture

Status: implementation design; native `paké` is not yet supported.

## Reference semantics

The Python interpreter is the behavioral reference:

- Resolve `<name>.sok` relative to the importing source file.
- Canonicalize the candidate path and reject paths outside the project root.
- Cache a module after successful execution.
- Detect an import cycle using the active loading stack.
- Execute each module in its own environment whose parent is the shared global environment.
- Export only module-local bindings into the importing environment.
- Preserve binding identity and mutability; reject conflicting local names atomically.

## Native VM constraint discovered

The native VM currently creates closures with a function ID and a captured environment. On invocation, it resolves that ID against the bytecode program passed to the current VM execution. Therefore, compiling an imported module into a separate bytecode program and then exporting its closure values is unsafe: a later call from the importer would interpret the module's function ID against the importer's prototype table.

The persistent-environment API and atomic binding-export API are necessary foundations, but they do not solve bytecode ownership.

## Required architectural change

Before enabling imports, closures must retain a stable reference to the bytecode program (or an immutable shared program image) that owns their prototype IDs. The VM must dispatch a closure using that owning program, not whichever program happens to be executing the call instruction.

The program lifetime must outlive every closure that references it. The implementation must use an explicit ownership model (reference counting or a runtime-managed program object); raw pointers to caller-owned compiler structures are not sufficient.

## Selected bytecode ownership model

Use an immutable, reference-counted `SokBytecodeImage` as the owning unit for compiled code. The image deep-copies the complete program graph: constants (including string bytes), instructions, prototypes, each prototype's parameter-constant array, and source-map entries/source-line bytes. It must reject malformed counts, overflow, and partial allocation cleanly.

Proposed API surface:

- `sok_bytecode_image_new(const SokBytecodeProgram *source)`: validate and deep-copy into an owned immutable image.
- `sok_bytecode_image_retain(image)` / `sok_bytecode_image_release(image)`: explicit lifetime management.
- `sok_bytecode_image_program(image)`: read-only view used by the VM.
- A closure constructor that accepts an image plus function ID; retain the image on construction and release it when the closure is reclaimed.
- The legacy closure constructor may remain for tests/compatibility, but VM-created language closures must always carry an image.

VM call frames must preserve the caller's image/program and instruction pointer. Calling a closure switches execution to the closure's owning image and restores the caller image on return. The active callee closure must remain rooted while its frame is active, so its image cannot be released during execution.

This model is preferred over raw program pointers because compiler-owned arrays and temporary source buffers can be destroyed immediately after image creation. It also avoids requiring a module cache to serve as an accidental bytecode memory owner.

## Loader design after closure ownership is fixed

A runtime module loader should own:

- canonical project root;
- current source path / importer directory;
- module cache keyed by canonical path;
- active loading stack for cycle detection;
- module records with their own environment and program ownership.

Import procedure:

1. Validate the module identifier and construct the sibling `.sok` path.
2. Canonicalize it; reject missing files and paths outside the canonical project root.
3. Reject a path already present in the active loading stack.
4. Reuse a successfully loaded cached module when present.
5. Read, lex, parse, and compile the module.
6. Create a module environment whose parent is the shared global environment.
7. Execute the module program in that environment while preserving the importer's source path and environment roots.
8. Cache only after successful execution.
9. Export local bindings with `sok_environment_import_bindings`; report conflicts without partial mutation.

## Implementation sequence

1. Implement immutable, deep-copied, reference-counted `SokBytecodeImage` objects and make closures retain their owning image.
2. Add VM tests proving a closure created by image A can be called while image B is executing, including nested closures, caller-image restoration, and garbage collection.
3. Add a loader API with canonical-path containment, cache, and cycle detection.
4. Integrate `SOK_AST_IMPORT` with source-path-aware execution.
5. Add Python-vs-native differential tests for nested imports, cache identity, conflicts, missing modules, traversal attempts, and cycles.

## Acceptance example

Given `main.sok`:

```sok
paké matematika

tulis tambah(10, 20)
tulis kali(6, 7)
```

and `matematika.sok` defining `tambah` and `kali`, native output must be `30` and `42`, matching the Python interpreter.

No native module-support claim should be made until the acceptance test and the security/error cases pass under strict C11, ASan, and UBSan.

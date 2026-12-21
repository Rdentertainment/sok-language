# SOK editor support

## Visual Studio Code

The `vscode/` directory contains a VS Code language extension manifest, TextMate grammar, language configuration, and snippets. Open this folder as an extension project and run `npm install` followed by `npm run package` to build a VSIX. Install the generated VSIX from VS Code's Extensions view using **Install from VSIX**. It registers `.sok`, comments, brackets, indentation, highlighting, and snippets. It does not bundle the compiler or language server.

## Acode on Android

Use `acode-plugin/`. Package its `plugin.json`, `main.js`, and `README.md` at the ZIP root, then install through **Settings → Plugins → + → LOCAL**. The plugin uses Acode's CodeMirror language registration API.

## Native terminal installation

Build and test the native tools, then install both executables:

```sh
make -C runtime/native clean test
make -C runtime/native install PREFIX=/usr/local
sok run examples/hello.sok
```

On Termux:

```sh
make -C runtime/native clean test
make -C runtime/native install PREFIX="$PREFIX"
sok run examples/hello.sok
```

The installation provides two commands:

- `sok`: native source CLI; accepts `.sok` source files.
- `sok-vm`: standalone bytecode VM; accepts precompiled native `.sokbc` files and optional `--stdlib DIR` for bytecode module lookup.

Example:

```sh
sok-vm --stdlib ./stdlib-bytecode program.sokbc
```

The bytecode VM does not compile source files and resolves imported modules from `.sokbc` artifacts only. The native CLI implements a documented subset; use the Python CLI for the broader reference implementation.

Uninstall both native commands with:

```sh
make -C runtime/native uninstall PREFIX=/usr/local
```

Use `PREFIX="$PREFIX"` on Termux.

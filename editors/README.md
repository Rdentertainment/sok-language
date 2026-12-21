# SOK editor support

## Visual Studio Code

The `vscode/` directory contains a VS Code language extension manifest, TextMate grammar, language configuration, and snippets. Open this folder as an extension project and run `npm install` followed by `npm run package` to build a VSIX. Install the generated VSIX from VS Code's Extensions view using **Install from VSIX**. It registers `.sok`, comments, brackets, indentation, highlighting, and snippets. It does not bundle the compiler or language server.

## Acode on Android

Use `acode-plugin/`. Package its `plugin.json`, `main.js`, and `README.md` at the ZIP root, then install through **Settings → Plugins → + → LOCAL**. The plugin uses Acode's CodeMirror language registration API.

## Native terminal installation

```sh
make -C runtime/native
make -C runtime/native install PREFIX=/usr/local
sok run examples/hello.sok
```

On Termux:

```sh
make -C runtime/native
make -C runtime/native install PREFIX="$PREFIX"
sok run examples/hello.sok
```

The native CLI implements a documented subset; use the Python CLI for the broader reference implementation.

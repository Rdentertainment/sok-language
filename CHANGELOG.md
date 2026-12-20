# Changelog

## Unreleased

- Add an experimental stack-based bytecode compiler and Python-hosted virtual machine for a documented subset of SOK.
- Add `sok bytecode file.sok` to compile and execute programs supported by the VM prototype.
- Add tests and an example for bytecode execution, short-circuit logic, variable mutability, and conditional branches.
- Add initial stdio Language Server Protocol server with live diagnostics, keyword and built-in completion, and hover documentation.
- Add standard library functions for mathematics, text processing, and type conversion.
- Add local `.sok` module imports using `paké`, with caching, collision and cycle detection, and path confinement.
- Add logical operators `jeung`, `atawa`, and `teu`, including precedence and short-circuit evaluation.
- Add source locations and caret indicators to lexical, syntax, and runtime diagnostics.
- Establish SOK language identity, draft specification, Python reference interpreter, examples, and automated tests.

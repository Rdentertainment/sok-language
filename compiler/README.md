# Compiler bootstrap workspace

This directory is reserved for compiler components implemented in SOK itself.

The first planned component is `lexer.sok`. See [the bootstrap plan](../SELF_HOSTING_BOOTSTRAP.md) for the current capability audit, token contract, known Unicode/numeric risks, and acceptance gates.

Do not add placeholder code that claims to tokenize source without executable tests. The first implementation must run on the native runtime and produce structured token records that can be compared against the Python reference lexer.

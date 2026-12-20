# Contributing to SOK

Thank you for your interest in SOK.

## Before contributing

1. Read [SPECIFICATION.md](SPECIFICATION.md).
2. Check existing issues before starting large changes.
3. Keep changes focused and explain the motivation.
4. Add or update tests for behavior changes.
5. Update the specification and changelog when language behavior changes.

## Development

Requires Python 3.10+.

```bash
python -m unittest discover -s tests -v
python -m sok examples/hello.sok
```

## Language design

Propose new Sundanese keywords with:
- the intended meaning in everyday Sundanese;
- an unambiguous programming-language meaning;
- examples and interaction with existing syntax;
- alternatives considered.

Avoid adding synonyms before the core vocabulary is stable. Consistency is more important than keyword quantity.

## Pull requests

Describe the change, its tests, compatibility impact, and documentation updates. Be respectful and constructive.

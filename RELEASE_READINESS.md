# SOK Stage 6 Release Readiness

**Audit date:** 2026-12-22  
**Audited branch:** `main`  
**Audited commit:** `3661bcb23484bd080edadd72143f138da91ebf8a`  
**Release decision:** **NO-GO — do not publish SOK 1.0 yet.**

This file is an evidence-based snapshot, not a declaration that the release work is complete. Re-check the branch, pull requests, workflow runs, package metadata, and deployment before changing this decision.

## Verified repository state

- The repository is public and the connected GitHub identity has repository push/admin permissions.
- The default branch is `main`.
- The project metadata in `pyproject.toml` still reports `0.1.0.dev0`.
- The README describes SOK as early development and identifies Python as the semantic reference, with experimental bytecode and native C11 execution paths.
- Separately authored English `/en/` and Sundanese `/su/` editions were added in PR #156. Detailed language references were merged in PR #158, with CI passing on exact head `c713cfa313d73dcfcb63c848c30c0f32dddbb4e9`. Separate English and Sundanese standard-library API references were merged in PR #159; the SOK Tests workflow passed on exact head `6a96e24159c807a89bced3d65ea86eeaee65b9a1`. PR #161 added an automated test that discovers and executes every fenced `sok` example in the English and Sundanese documentation pages with the Python reference interpreter; its exact-head SOK Tests workflow passed. PR #165 merged the bilingual CLI reference and clean-install smoke tests. All five required checks passed on exact head `da347b4a6f516cc1e51e0364afd4e0f3ee2e2cea`, including Python 3.10/3.11/3.12, wheel installation outside the checkout, strict C11, staged native install/run/bytecode/uninstall, and ASan/UBSan. PR #176 adds separate English and Sundanese Material for MkDocs sites, a language chooser, strict CI builds, and a preview artifact. Both site builds and all 12 Python/package CI jobs passed on exact head `127107cf9b783fae7c4e3f59760b6065f037fa68`; the PR merged as `37fa2cee8feef55f56d36f7dd6404e6c269de129`. The repository's Pages setting is still disabled, so the site is built but not publicly deployed. PR #178 added a manually triggered GitHub Pages deployment workflow; Pages must first be enabled in repository settings. PR #179 added a tag/version-checked release pipeline that builds wheel and sdist, runs the reference tests, validates distributions with Twine, generates SHA-256 checksums, and publishes GitHub Releases only for matching tags. All 13 checks passed on exact PR head `4ed391094e34e3d8b92f2293d2f99a8f6ab9ef0b`; release candidate artifact uploaded; merge commit `a57441f5c14371e58696c8b900bbc5a8a45e4b5f`. Package version remains `0.1.0.dev0`; no version tag or release has been created. PR #173 refreshed the audit after the expanded CI matrix (all 12 checks passed on exact head `938f8d6d14d2cf37ecd19e22a3876d59e30bd430`; merge `a6142e4773005ac1980de4baf87a13219a9cdfde`). PR #174 changed documentation example discovery to cover every Markdown page in both language editions; all 12 checks passed on exact head `43dcdbc62e3d915ac96431740aac978fe4a864a0`; merge `ef5c9ac3c1e3b1f93996490cc45a421828b6f83c`. PR #172 expanded Python and wheel smoke validation to Ubuntu 22.04 and 24.04 with CPython 3.10–3.14, and pinned native sanitizer CI to Ubuntu 24.04. All 13 required checks passed on exact PR head `987456d2e54b08ddc3dcfab8fecf3aa7545782dd`; PR #172 merged as `ed67dceb576ffab49ab0fec13ecc91cd0bcb4a14`.
- No GitHub releases were returned by the Releases API at audit time.
- The repository has Python tests and a native C11 test workflow. The native workflow builds with strict C11 warnings and also runs AddressSanitizer and UndefinedBehaviorSanitizer.
- PR #153 (`test: add native module differential conformance`) has been merged into `main` as `0138190c051db978d9ad88e794797e64bfede269`.
- Both required CI workflows passed on PR #153 head `a4de7583defda39f8450e291e437d2ccd79dd8cd`: SOK Tests and Native Runtime. The native job completed strict C11 compilation, bootstrap provenance verification, AddressSanitizer, and UndefinedBehaviorSanitizer successfully. PR #167 added native `nilai(dictionary)`, indexed dictionary-value access, direct C VM tests, and a Python/native differential smoke case. Both SOK Tests and Native Runtime passed on exact PR head `39c533f8c26532d1d06fb9968f063f0adaf9070e`; Native Runtime included strict C11, staged install/run/bytecode/uninstall, and ASan/UBSan. PR #167 merged as `e002779bd4a77eb23e368b794d3b01d648e9d613`. PR #169 added the bilingual SOK 1.0 compatibility-contract proposal; all four SOK Tests jobs passed on exact head `3dd4c5fe52d41c74578f3b4ae1ae93d8e41ec2b6`, and it merged as `026eef2e1552661eca854af8aa60819ad6646828`. PR #170 added end-to-end reference conformance for every documented built-in, invalid argument types, wrong arity, and insertion-ordered dictionary behavior. All four SOK Tests jobs passed on exact head `23db6383c1bf66f48c59d6f100085ecdd109ab2d`; it merged as `220e3fb7bd76259c720b8dca009515225875b1e4`.

## Capability boundary

### Implemented, with documented scope

- Python reference interpreter, parser, and lexer.
- Python-hosted experimental bytecode compiler and VM.
- Standalone C11 native runtime with lexer, parser, compiler, bytecode validation, VM, and CLI.
- Native local source-module loading with project-root confinement and an explicit `--stdlib` search root.
- Initial pure-SOK source modules under `stdlib/`.
- Initial SOK-written compiler components under `compiler/`: lexer, parser, semantic analysis, symbolic bytecode generation, verifier, and native descriptor lowering.

### Experimental or incomplete

- The native runtime is not feature-equivalent to the Python reference. Documented differences include binary64 numeric representation, string-only native dictionary keys, incomplete Unicode behavior, and differences in selected built-ins and diagnostics.
- The pure-SOK standard library is experimental, explicitly selected with `--stdlib`, and is not automatically installed or covered by a stable module compatibility policy.
- The SOK-written parser, semantic analyzer, symbolic bytecode generator, verifier, and descriptor-lowering stages have bounded contracts. Their own compiler documentation lists incomplete parity and unsupported cases. In particular, do not imply general language coverage from the existence of these components.
- The bootstrap driver uses native runtime services, a bytecode VM, a descriptor bridge, and prebuilt compiler-module bytecode artifacts.

### Not implemented / not demonstrated

- SOK is **not self-hosting**. `SELF_HOSTING_BOOTSTRAP.md` explicitly states this, and the acceptance chain for compiling the compiler with itself and performing a reproducible rebuild has not been demonstrated.
- Full Python/native semantic parity.
- A stable, versioned, automatically installed standard-library package.
- A published v1.0 package or release artifact.
- A deployed documentation website at a verified domain.

## Release gates

- [x] Review and merge PR #153 after both Python and native checks passed on its exact head commit.
- [x] Create matching, separately authored first-pass documentation editions at `/en/` and `/su/`. Do not mix languages within a page. See PR #156. Full release coverage and example verification remain separate gates.
- [x] Cover installation, primary CLI usage, syntax, values/types, operators, control flow, functions, scope, modules, built-ins, and the experimental standard-library APIs in separate English and Sundanese editions. See PRs #156, #158, and #159. Example execution remains a separate gate.
- [x] Publish a bilingual implementation/stability matrix for the major language and tooling feature groups, including target-specific boundaries. See PR #163.
- [x] Publish a bilingual grammar, opcode, and built-in inventory with direct reference-test links and explicit VM boundaries. See the current audit pages and PR #166.
- [x] Close the audited native `nilai` availability gap and add direct C VM plus Python/native differential smoke coverage. PR #167 merged after both required workflows passed on exact head `39c533f8c26532d1d06fb9968f063f0adaf9070e`; native CI included strict C11, staged installation, and ASan/UBSan.
- [ ] Accept the proposed v1.0 dictionary-ordering policy. The proposal specifies insertion order for the Python reference target and explicitly excludes the native runtime's unspecified hash-table order from stable-target guarantees; this policy is not yet accepted.
- [x] Discover and execute every fenced `sok` example in the English and Sundanese documentation pages using the Python reference interpreter. See PR #161 and exact-head CI evidence.
- [x] Make the documentation-example test discover every Markdown page in both `/en/` and `/su/` automatically, then execute every fenced `sok` block with the Python reference interpreter. PR #174 passed all 12 exact-head CI jobs; it still does not prove shell-command, bytecode, or native example conformance.
- [ ] Expand validation of shell-command examples and Python-bytecode/native-specific examples using their declared execution targets.
- [x] Expand Python-version and Linux distribution validation: CPython 3.10–3.14 and clean wheel installation on Ubuntu 22.04 and 24.04; native strict-C11, staged install, and sanitizer checks on Ubuntu 24.04. See PR #172; all 13 exact-head checks passed.
- [ ] Add a Windows CI runner and clean-install validation before claiming Windows support. macOS is also not yet validated; a macOS runner attempt was cancelled before allocation.
- [x] Draft separate English and Sundanese v1.0 compatibility-contract proposals that distinguish the stable reference target from experimental execution targets. See PR #169. Acceptance and platform verification remain open.
- [x] Add end-to-end reference conformance coverage for every documented built-in's successful behavior, invalid argument types, wrong arity, and dictionary insertion order. See PR #170 and exact-head CI.
- [ ] Establish and accept the final tested v1.0 language contract, supported-platform matrix, compatibility policy, and known limitations.
- [ ] Decide explicitly whether v1.0 requires self-hosting. If it does, keep the release NO-GO until the bootstrap acceptance gates pass. Never claim self-hosting based on a SOK program that invokes the native compiler.
- [ ] Set a consistent release version in package metadata and user-facing documentation only after the scope is frozen.
- [ ] Add a reproducible versioned release workflow, dated release notes, source archive, supported distribution packages (if reproducible), checksums, and installation/uninstallation instructions.
- [x] Add separate English and Sundanese documentation-site configurations, language selector, reproducible build script, strict CI, and preview artifact. See PR #176 and exact-head CI.
- [x] Add a manual GitHub Pages deployment workflow and document the activation procedure. See PR #178.
- [ ] Enable GitHub Pages with **Settings → Pages → GitHub Actions**, run the deployment workflow, and verify the public URL before calling it published.
- [x] Test Python wheel and native staged installation from clean environments without relying on the developer checkout, cached build output, or undeclared tools on the Linux CI target. See PR #165 and exact-head workflow evidence.
- [x] Extend Linux clean-install verification across Ubuntu 22.04/24.04 and CPython 3.10–3.14. See PR #172 exact-head checks.
- [ ] Extend clean-install verification to any additionally declared supported operating systems and distribution formats; Windows and macOS remain unverified.
- [ ] Run Python and native test suites, differential tests, sanitizer checks, package smoke tests, and all documentation examples on the release candidate.
- [ ] Tag and publish SOK 1.0 only after all declared release gates pass.

## Installation paths currently evidenced in the repository

### Python reference implementation

Requires Python 3.10 or newer:

```sh
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
python -m unittest discover -s tests -v
```

PR #165 also builds a wheel and installs it into a fresh virtual environment outside the checkout on Linux CI. A versioned release wheel/sdist workflow and published artifact are still not available.

### Native C11 runtime

From a source checkout with a C11 compiler and make:

```sh
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

Install and uninstall commands are defined by the native Makefile:

```sh
make -C runtime/native install PREFIX=/usr/local
make -C runtime/native uninstall PREFIX=/usr/local
```

The native standard-library directory remains a repository source directory; installation of the executables does not automatically install or configure that library. PR #165 verifies staged executable install/uninstall and a native source/bytecode smoke path on Linux CI.

## Deployment and execution limitations at audit time

- No live VPS checkout, clean-environment installation test, or deployment verification was performed as part of this repository audit.
- GitHub source and workflow metadata were accessible. CI evidence must be read from the exact commit/PR being evaluated; a successful workflow on a parent commit is not proof that a newer patch passes.
- No deployment target, verified documentation domain, or deploy credentials were established by this repository audit. Do not invent them.

## Audit references

- Main commit audited: https://github.com/Rdentertainment/sok-language/commit/37fa2cee8feef55f56d36f7dd6404e6c269de129
- Merged conformance PR: https://github.com/Rdentertainment/sok-language/pull/153
- Merged first-pass bilingual guides: https://github.com/Rdentertainment/sok-language/pull/156
- Merged detailed bilingual language references: https://github.com/Rdentertainment/sok-language/pull/158
- Merged bilingual standard-library API references: https://github.com/Rdentertainment/sok-language/pull/159
- Merged release-audit refresh: https://github.com/Rdentertainment/sok-language/pull/160
- Merged bilingual SOK documentation-example execution tests: https://github.com/Rdentertainment/sok-language/pull/161
- Merged bilingual implementation/stability matrix: https://github.com/Rdentertainment/sok-language/pull/163
- Merged release-audit refresh: https://github.com/Rdentertainment/sok-language/pull/164
- Merged bilingual CLI and clean-install smoke tests: https://github.com/Rdentertainment/sok-language/pull/165
- Merged native `nilai` builtin and exact-head conformance tests: https://github.com/Rdentertainment/sok-language/pull/167
- Merged bilingual v1.0 compatibility-contract proposal: https://github.com/Rdentertainment/sok-language/pull/169
- Merged reference builtin language-conformance expansion: https://github.com/Rdentertainment/sok-language/pull/170
- Merged expanded Linux/Python compatibility CI matrix: https://github.com/Rdentertainment/sok-language/pull/172
- Merged release audit refresh after PR #172: https://github.com/Rdentertainment/sok-language/pull/173
- Merged automatic discovery of all bilingual documentation example pages: https://github.com/Rdentertainment/sok-language/pull/174
- Merged bilingual documentation-site build and preview workflow: https://github.com/Rdentertainment/sok-language/pull/176
- Merged manual GitHub Pages deployment workflow: https://github.com/Rdentertainment/sok-language/pull/178
- Merged version-checked package release workflow and changelog consolidation: https://github.com/Rdentertainment/sok-language/pull/179
- Merged expanded specification-level reference conformance: https://github.com/Rdentertainment/sok-language/pull/181
- Merged clean installation tests for exact wheel and sdist release artifacts: https://github.com/Rdentertainment/sok-language/pull/182
- Merged bilingual compatibility proposal evidence refresh: https://github.com/Rdentertainment/sok-language/pull/184
- Documentation site deployment instructions: https://github.com/Rdentertainment/sok-language/blob/main/DOCS_SITE.md
- Merged release-audit refresh after PR #167: https://github.com/Rdentertainment/sok-language/pull/168
- Release tracking issue: https://github.com/Rdentertainment/sok-language/issues/154
- Bootstrap plan: https://github.com/Rdentertainment/sok-language/blob/main/SELF_HOSTING_BOOTSTRAP.md
- Native runtime contract: https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md
- Compiler component boundaries: https://github.com/Rdentertainment/sok-language/blob/main/compiler/README.md

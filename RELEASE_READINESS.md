# Historical release-candidate audit — SOK v0.1.0 (pre-publication)

> **This file contains historical audits and superseded NO-GO decisions.** Use [`PROJECT_STATUS.md`](PROJECT_STATUS.md) for current implementation status. The SOK v0.1.0 package metadata is `0.1.0`; the published release and immutable artifact history remain recorded below. The stable v0.1.0 contract remains the Python reference interpreter; bytecode, native, and SOK-owned VM/codec work remain experimental or in migration.
>
> **Post-tag correction:** PR #232 corrected the runtime version identity on `main` after the v0.1.0 tag was created. The published v0.1.0 artifacts are immutable and were not retroactively rebuilt; the correction applies to current source and subsequent package builds.

## Current release-state summary

- Package and source version: `0.1.0`.
- Stable implementation target: Python reference interpreter.
- Experimental targets: Python bytecode VM, native C11 source runtime, native
  `.sokbc` VM, SOK-owned VM components, and SOK-owned codec work.
- Gate B1: passed for the owner-approved frozen compiler subset.
- SOK 1.0: not ready for publication; normative specification, conformance,
  platform, native distribution, and final release gates remain open.

The sections after this summary are archival snapshots. A `NO-GO`,
`0.1.0.dev0`, or "until Gate B1 passes" statement must be read in the context of
the audit date and may have been superseded by a later addendum.

---

## Historical archive begins here


**Audit date:** 2026-12-23  
**Audited main commit:** `4f34896eab8fe8fdd971eb339220a0e7888632e7`  
**Package version:** `0.1.0`  
**Release status:** candidate checks PASS; Git tag and GitHub Release NOT YET CREATED.

## Verified candidate evidence

- PR #229 merged the v0.1.0 candidate metadata and release-scope documentation at `4f34896eab8fe8fdd971eb339220a0e7888632e7`.
- Exact-head PR checks passed: 12 SOK test jobs across CPython 3.10–3.14 on Ubuntu 22.04/24.04, two clean wheel package-smoke jobs, Documentation Site, and Build and Publish Release.
- The release workflow ran the reference test suite, built wheel and sdist, validated metadata with Twine, installed each distribution into a separate clean virtual environment outside the checkout, smoke-tested the CLI and language server, generated SHA-256 checksums, and uploaded the release candidate artifact. The publish step was correctly skipped because no version tag was pushed.
- Candidate artifact: `sok_language-0.1.0-py3-none-any.whl` and `sok_language-0.1.0.tar.gz`. SHA-256: wheel `f89716ea941a8a784201a4c963e4035c499b5631ee44ed0decb24029dd27cab5`; sdist `3d5f90a178f2336781422331e16ed7ac725ffff3d309aec142beef181ad2f04e`. Both checksums were independently verified against the downloaded artifact.
- Post-merge main checks on `4f34896eab8fe8fdd971eb339220a0e7888632e7` passed all 15 checks: the CPython matrix, package-smoke, release build, documentation build, and Pages deployment.
- Public documentation was fetched successfully after deployment: root chooser, `/en/` English edition, and `/su/` Basa Sunda edition. The language editions remain separate.
- Stable release boundary: Python reference interpreter only; CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64. Python bytecode compiler/VM and native C11 runtime remain experimental. Gate B1 remains PASS for the approved bounded bootstrap subset; full self-hosting is not a v0.1.0 blocker.

## Remaining publication action

- [x] Candidate package build, metadata, clean-install smoke, checksums, full Python matrix, docs build, and Pages deployment.
- [ ] Create tag `v0.1.0` pointing to the audited main commit `4f34896eab8fe8fdd971eb339220a0e7888632e7`.
- [ ] Confirm the tag-triggered Build and Publish Release workflow passes its tag/version equality check and publishes the verified wheel, sdist, and SHA-256SUMS.
- [ ] Fetch the published GitHub Release and verify its assets and release notes.

Do not claim SOK v0.1.0 is published until the tag-triggered workflow completes and the GitHub Release is visible. This initial release is intentionally scoped and does not claim SOK 1.0 maturity or stable bytecode/native interfaces.

---

# Current release-direction addendum — SOK v0.1.0

**Decision update:** 2026-12-23  
**Current main baseline:** `95117f89b782904deea54759cd6e2008fba51d7a`  
**Current package version:** `0.1.0.dev0`

The project owner has changed the release strategy: prioritize an initial **SOK v0.1.0** release once the Python reference implementation, packaging, installation, tests, and documentation are stable within an explicitly limited scope. Do not delay this initial release to pursue full language completeness or SOK 1.0 maturity.

For v0.1.0, the stable product contract is the Python reference interpreter on the verified CPython 3.10–3.14 / Ubuntu 22.04 and 24.04 x86_64 matrix. The bytecode compiler/VM and native C11 runtime remain experimental and must be clearly labeled as such. It is acceptable that the initial implementation is written in Python; this does not diminish the language's identity or prevent future self-hosting work.

Gate B1 remains a verified achievement for the owner-approved bounded compiler subset, but **full self-hosting is not a blocker for v0.1.0**. The stricter SOK 1.0 contract and roadmap can remain future milestones. The full normative-specification audit should continue as normal development, but only concrete defects affecting the declared v0.1.0 stable surface should block the initial release.

## v0.1.0 release gates

- [ ] Confirm the Python reference interpreter's supported feature set and known limitations are accurately described in README, SPECIFICATION.md, and both documentation editions.
- [ ] Run the full Python test suite on CPython 3.10–3.14 / Ubuntu 22.04 and 24.04.
- [ ] Build wheel and source distribution; validate metadata; install each in clean virtual environments outside the checkout; run CLI and documented hello-world smoke tests.
- [ ] Execute all documented SOK code examples in English and Basa Sunda documentation against the Python reference interpreter.
- [ ] Build both documentation editions and verify the public Pages URLs.
- [ ] Review changelog and release notes; replace development-status wording with the v0.1.0 release scope without implying experimental targets are stable.
- [ ] Confirm the release workflow's exact tag/version check and artifact generation; then tag `v0.1.0` only after all gates pass.
- [ ] Verify the published GitHub Release contains wheel, sdist, and SHA-256 checksums.

**Do not publish yet:** package metadata remains `0.1.0.dev0` until the release-candidate checks are run on the exact candidate. This addendum supersedes older statements that made full self-hosting a prerequisite for the first release; those statements remain historical records of the previous release policy.

---

# Current audit addendum — Gate B1 passed for the frozen self-hosting compiler subset

**Audit date:** 2026-12-23  
**Audited main base before this gate update:** `dea0bd209cbc3c90b0ac8bb6e8b7d7c3b57a1658`  
**Gate B1 decision:** **PASS for the owner-approved frozen bootstrap compiler subset.**  
**Package version:** `0.1.0.dev0`  
**Release decision:** **NO-GO — normative specification audit and final release-candidate gates remain open.**

This addendum supersedes earlier readiness statements where they conflict. It does not claim full SOK language parity or a self-hosted runtime.

## Criterion-by-criterion Gate B1 review

| Gate B1 criterion | Result | Verified evidence |
|---|---|---|
| SOK source performs compiler front-end and code generation | PASS | `compiler/lexer.sok`, `parser.sok`, `semantic.sok`, `verifier.sok`, `bytecode.sok`, `native.sok`, and `pipeline.sok` perform tokenization, parsing, semantic checks, verification, symbolic code generation, and ABI lowering. |
| Complete compiler source tree is rebuilt | PASS | The compiler directory contains exactly nine top-level `.sok` files; the bootstrap script asserts this inventory and rebuilds all nine at Stages 2–6. |
| Bootstrapped compiler rebuilds the same tree | PASS | Stages 2–6 use the preceding generation's SOK bytecode driver and module tree; every corresponding `.sokbc` artifact is compared byte-for-byte. |
| No Python/C compiler-pipeline delegation after trusted seed | PASS | Stage 2–6 calls use `--driver-bytecode --bytecode-modules-only`; the loader refuses source fallback, and the negative test removes `lexer.sokbc` while retaining `lexer.sok` and verifies compilation fails. C only provides the VM, codec, CLI orchestration, runtime services, and descriptor adaptation. Python is used for differential-test and provenance harnesses. |
| Clean-checkout reproducibility and provenance | PASS | Native Runtime workflow run [51221095658](https://github.com/Rdentertainment/sok-language/actions/runs/51221095658) checked out the PR merge commit, ran `make clean test`, retained the bootstrap log and manifest, and passed the native test job. |
| Frozen supported-subset conformance | PASS | Stage 6 passed 15 positive and five negative compiler fixtures, 18 lexer fixtures, 13 expression-parser fixtures, and 10 statement-parser fixtures against the Python reference. The owner-approved inventory is `tests/conformance/bootstrap_compiler_subset.json`. |
| CI strict C11, staged installation, ASan, and UBSan | PASS | All corresponding steps in Native Runtime run 51221095658 completed successfully. |
| English and Basa Sunda documentation | PASS | Separate `en/` and `su/` editions document the same bounded subset, bootstrap process, host boundary, and limitations. |

## Provenance artifact inspected

The retained artifact `sok-bootstrap-provenance` (artifact ID `17615957307`) from Native Runtime run 51221095658 contains `bootstrap-manifest.json` and `bootstrap-execution.log`.

The manifest records:
- source checkout commit `ee8d77800a816c62144255163f1c7c2d3cddfafa` (the pull-request merge commit for PR #216);
- nine compiler source modules: lexer, parser, semantic, verifier, bytecode, native, pipeline, module_interfaces, and compile_native;
- all module fixed-point flags true and identical Stage 2–6 compiler-driver SHA-256 values;
- native runtime binary SHA-256 `b1f42a24be5f58b208cdfc13db5e3a2bb75bb3700316acf279de71b81e567833`;
- CPython 3.12.3, Ubuntu 24.04 x86_64, C compiler 13.3.0, and GNU Make 4.3.

The execution log confirms all nine source modules rebuilt at each SOK-built generation, the bytecode-only source-fallback negative test, Stage 6 differential suites, strict C11 compilation, staged install/uninstall, ASan, and UBSan. The workflow was run on PR #216 head `c4796fb39094284b1fb335dfca9a04514f0fc5b3`; the manifest correctly records the synthetic merge commit actually checked out by the runner.

## Meaning and boundary of the PASS

The SOK-written compiler is now accepted as self-hosting **within the owner-approved frozen bootstrap subset**. The native C11 VM and codec remain the trusted execution substrate. This does not make the native runtime self-hosted, does not establish full language parity, and does not make the bytecode ABI or compiler a stable SOK 1.0 target.

The bootstrap manifest is updated to schema version 6 and reports `self_hosting: true` with an explicit bounded scope and `gate_b1_status: passed`. The project remains pre-release at `0.1.0.dev0`.

## Remaining SOK 1.0 release blockers

1. Complete the section-by-section normative audit of every statement in `SPECIFICATION.md` against the Python reference implementation and executable conformance tests; resolve and document any mismatch.
2. Run the final release-candidate gate on the exact candidate: clean wheel and sdist installation, all supported CPython/Ubuntu matrix entries, bilingual docs and examples, conformance suite, bootstrap, strict C11, ASan, and UBSan.
3. Only after every release gate passes may package metadata advance from `0.1.0.dev0` and a stable tag or GitHub Release be created.

**Gate B1: PASS for the bounded compiler subset. SOK 1.0: NO-GO pending final release gates.**

---

# Current audit addendum — owner-approved contract and verified public documentation

**Audit date:** 2026-12-23  
**Audited main commit:** `93b471c089a03b75b36257267daa43a68c1841c4`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. SOK 1.0 remains blocked pending Gate B1 acceptance and final release-candidate checks.**

This addendum supersedes earlier readiness statements where they conflict.

## Owner approval and exact-main CI

The owner explicitly approved the SOK 1.0 compatibility contract and support matrix on 2026-12-23. PR #220 recorded that approval in `RELEASE_READINESS.md`, `en/v1-compatibility-contract.md`, and `su/kontrak-kasaluyuan-v1.md`. PR #220 merged at `93b471c089a03b75b36257267daa43a68c1841c4`.

The approved stable matrix is CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64, with the Python reference interpreter as the sole stable execution target. Python bytecode compiler/VM and native C11 runtime/VM remain experimental. This decision is separate from the previously approved frozen bootstrap compiler subset.

All checks on exact main commit `93b471c089a03b75b36257267daa43a68c1841c4` passed:

- SOK tests: [run 51227613483](https://github.com/Rdentertainment/sok-language/actions/runs/51227613483) — all 12 Python/package matrix and package-smoke jobs passed.
- Documentation Site: [run 51227613501](https://github.com/Rdentertainment/sok-language/actions/runs/51227613501) — build succeeded.
- Deploy Documentation Site: [run 51227613437](https://github.com/Rdentertainment/sok-language/actions/runs/51227613437) — build and deploy jobs succeeded.

## Public documentation reachability — PASS

A live HTTPS fetch of each public GitHub Pages URL succeeded on 2026-12-23:

- Root: `https://rdentertainment.github.io/sok-language/` — returned the SOK Documentation landing page.
- English: `https://rdentertainment.github.io/sok-language/en/` — returned the English SOK Programming Language guide.
- Basa Sunda: `https://rdentertainment.github.io/sok-language/su/` — returned the Basa Pamrograman SOK guide.

The two language editions are separately served and identify their respective language. This closes the earlier external reachability blocker. It does not establish language implementation completeness or self-hosting.

## Current Gate B1 assessment

The existing six-stage bootstrap evidence remains technically significant: Stage 1 is an explicitly trusted native seed; Stages 2–6 rebuild the complete nine-entry compiler source inventory using the prior generation's SOK bytecode modules; deterministic artifact comparisons, bytecode-only loading, the negative source-fallback test, provenance, and the frozen bounded differential suite are recorded in prior audit addenda and CI artifacts.

However, do not infer that the project is self-hosting solely from the six-stage run. The release owner has not yet accepted the final Gate B1 evidence matrix as complete. The final review must explicitly re-check the call-path boundary: SOK source performs lexing, parsing, semantic analysis, verification, and code generation; C may only provide the trusted execution substrate, VM, codec, CLI orchestration, and descriptor adaptation; Python may only provide test/provenance harnesses, not compiler-pipeline work after the trusted seed.

Until that final Gate B1 review is recorded as PASS:
- keep the bootstrap manifest at `self_hosting: false`;
- keep package version `0.1.0.dev0`;
- do not create a stable tag or GitHub Release.

## Remaining release blockers

1. Complete and record the final criterion-by-criterion Gate B1 evidence review against `SELF_HOSTING_BOOTSTRAP.md`, including reproducible clean-checkout execution and the precise SOK/C/Python responsibility boundary.
2. Complete the final release-candidate gate on the exact candidate: section-by-section normative `SPECIFICATION.md` audit against reference conformance tests, all bilingual examples, clean wheel/sdist installation, accepted-matrix tests, bootstrap, strict C11, ASan, and UBSan.
3. Only after all gates pass may the project set `self_hosting: true`, advance from `0.1.0.dev0`, or create a stable tag/release.

**Release remains NO-GO.** Owner approvals and public Pages reachability are complete; mandatory self-hosting Gate B1 and final technical release checks are not yet accepted as complete.

---

# Current audit addendum — owner approval of SOK 1.0 compatibility contract

**Audit date:** 2026-12-23  
**Audited main commit before this addendum:** `5871e06f5fd9ee445304ee3bdb8952fc4885ac78`  
**Compatibility contract decision:** **OWNER-APPROVED**  
**Release decision:** **NO-GO — mandatory Gate B1 and final technical gates remain open.**

## Owner decision

On 2026-12-23, the project owner explicitly approved the SOK 1.0 compatibility contract and support matrix:

- Stable execution target: Python reference interpreter only.
- Supported interpreter matrix: CPython 3.10–3.14 on Ubuntu 22.04 and Ubuntu 24.04, x86_64.
- Python bytecode compiler/VM: experimental; no complete semantic-parity or bytecode-ABI promise.
- Native C11 source runtime and native serialized bytecode VM: experimental; no stable parity or ABI promise.
- SOK-written compiler bootstrap: experimental until the complete Gate B1 acceptance criteria pass.

This is a separate decision from the earlier owner approval of the bounded bootstrap compiler conformance subset (PR #216). The two approvals must not be conflated.

## PR #219 verification

PR #219 refreshed the prior post-PR-217 audit against main commit `8ad8e2ae32af6233f7b6dcf064023ac454d42f6a`. Its exact-head CI completed successfully: all 12 Python matrix and package-smoke jobs passed. PR #219 was merged as `5871e06f5fd9ee445304ee3bdb8952fc4885ac78`.

## Current release status

- Compatibility contract and support matrix: **owner-approved**; bilingual contract pages are being updated to record the decision.
- Bootstrap compiler subset: owner-approved and machine-readable in `tests/conformance/bootstrap_compiler_subset.json`.
- Six-stage bootstrap and Stage 2–6 reproducibility evidence: available, but not sufficient by themselves to claim self-hosting.
- GitHub Pages deployment workflow: successful on the audited prior main commit; external public reachability of the root, `/en/`, and `/su/` URLs remains independently unverified.
- Gate B1: **not yet accepted as passed**. Preserve `self_hosting: false`.
- Package version: `0.1.0.dev0`. No stable tag or GitHub Release.

## Remaining release blockers

1. Independently verify public HTTP access to the root site and both language editions.
2. Complete and independently review every Gate B1 criterion in `SELF_HOSTING_BOOTSTRAP.md`, including proof that the SOK-written compiler compiles the complete compiler source tree and rebuilds it reproducibly without Python/C compiler-pipeline delegation after the trusted seed.
3. Run the final release-candidate gate on the exact candidate: accepted-matrix conformance, bilingual docs/examples, clean wheel/sdist install, bootstrap, strict C11, ASan, and UBSan.
4. Only after every gate passes may package metadata be advanced, `self_hosting: false` be changed, or a stable tag/release be created.

**No release is authorized by this owner approval. SOK 1.0 remains NO-GO.**

---

# Current audit addendum — PR #217 canonical inventory and post-merge verification

**Audit date:** 2026-12-23  
**Audited main commit:** `8ad8e2ae32af6233f7b6dcf064023ac454d42f6a`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. SOK 1.0 remains blocked.**

This addendum supersedes earlier readiness statements where they conflict.

## Post-merge verification on the audited main commit

PR #217 merged the machine-readable, owner-approved bootstrap compiler subset inventory. The exact main-branch workflows for commit `8ad8e2ae32af6233f7b6dcf064023ac454d42f6a` all completed successfully:

- SOK tests: [run 51226455588](https://github.com/Rdentertainment/sok-language/actions/runs/51226455588) — success, all 14 jobs, including CPython 3.10–3.14 on Ubuntu 22.04/24.04 and wheel package smoke tests on both Ubuntu versions.
- Documentation Site: [run 51226455549](https://github.com/Rdentertainment/sok-language/actions/runs/51226455549) — success; both language editions built and validated.
- Deploy Documentation Site: [run 51226455442](https://github.com/Rdentertainment/sok-language/actions/runs/51226455442) — build, Pages artifact upload, Pages configuration, and deploy jobs all succeeded.

## Canonical bootstrap conformance inventory

`tests/conformance/bootstrap_compiler_subset.json` is now the machine-readable, owner-approved frozen Gate B1 subset inventory. It records the pipeline stages, lexical/expression/statement/semantic scope, exclusions, fixture source references, and counts:

- 15 positive end-to-end compiler fixtures;
- five negative semantic compiler fixtures;
- 18 lexer fixtures;
- 13 expression-parser fixtures;
- 10 statement-parser fixtures.

`tests/conformance/test_bootstrap_inventory.py` checks the inventory schema/status and checks declared fixture counts against the literal fixture collections in the test sources. This is a synchronization guard; it does not mean the test cases are generated from JSON or that the bounded suite proves full SOK language parity.

Owner approval of this bootstrap subset was recorded in PR #216. PR #217 adds the canonical inventory and CI check; it does not expand the approved language subset.

## Updated Gate B1 / release status

- The staged Stage 2–6 bootstrap, complete nine-entry compiler source rebuild, bytecode-only post-seed execution, negative fallback test, provenance bundle, and bounded differential tests remain technical evidence for the isolated bootstrap path.
- The owner-approved bootstrap compiler subset is frozen and CI-checked.
- Main-branch Python/package matrix, documentation build, and Pages deployment are green on the exact audited commit.
- External public reachability of `https://rdentertainment.github.io/sok-language/`, including `/en/` and `/su/`, remains independently unverified. A successful Pages deployment is not equivalent to an external HTTP reachability check.
- The separate SOK 1.0 compatibility contract and support-matrix decision remains OPEN. The bootstrap subset approval must not be interpreted as acceptance of that contract.
- The manifest must continue to report `self_hosting: false`; package version remains `0.1.0.dev0`.

## Remaining release blockers

1. Independently verify public HTTP access to the root site and both `/en/` and `/su/` editions.
2. Obtain the owner's separate explicit acceptance of the proposed SOK 1.0 compatibility contract/support matrix: CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64, with the Python reference interpreter as the only stable execution target.
3. Complete the final release-candidate gate after those decisions: clean wheel/sdist installation, documentation examples, frozen conformance, bootstrap, strict C11, ASan, and UBSan on the exact candidate.
4. Only after all release gates pass may the project change `self_hosting: false`, advance from `0.1.0.dev0`, or create a stable tag/release.

**Release remains NO-GO.** No stable tag or GitHub Release is authorized by this audit.

---

# Current audit addendum — owner-approved bootstrap conformance scope

**Audit date:** 2026-12-23  
**Audited main commit:** `ae2440dcee84a7daf325cc2c034415ace4d471f2`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. SOK 1.0 remains blocked.**

This addendum supersedes earlier readiness statements where they conflict.

## Owner decision recorded

On 2026-12-23, the project owner explicitly approved the exact bounded SOK-written bootstrap compiler conformance subset documented in Section 6 of both `en/v1-compatibility-contract.md` and `su/kontrak-kasaluyuan-v1.md`, merged in PR #215. That subset is now the **frozen Gate B1 bootstrap-compiler conformance boundary**. The approval covers its included constructs, explicit exclusions, and finite differential fixture inventory. Do not treat it as approval of the separate SOK 1.0 compatibility contract or support matrix.

## Current main CI after PR #215

PR #215 merged at `ae2440dcee84a7daf325cc2c034415ace4d471f2`. All three post-merge workflows on that exact main commit completed successfully:

- SOK tests: [run 51220724566](https://github.com/Rdentertainment/sok-language/actions/runs/51220724566) — success, all 12 jobs.
- Documentation Site: [run 51220724530](https://github.com/Rdentertainment/sok-language/actions/runs/51220724530) — success.
- Deploy Documentation Site: [run 51220724495](https://github.com/Rdentertainment/sok-language/actions/runs/51220724495) — success.

The conformance inventory itself remains the one tested in PR #215: 15 positive plus five negative end-to-end compiler fixtures, 18 lexer fixtures, 13 expression-parser fixtures, and 10 statement-parser fixtures. The fixture counts are bounded evidence, not a claim of exhaustive full-language parity.

## Updated Gate B1 matrix

| Criterion | Status | Evidence / remaining work |
|---|---|---|
| SOK-written compiler owns the frozen bootstrap subset | PASS for the tested path | Stage 6 differential suites and bytecode-only module execution. |
| Complete nine-entry compiler source inventory rebuilt | PASS | Six-stage bootstrap evidence and provenance artifact. |
| SOK-built generations rebuild complete compiler tree | PASS as staged bootstrap experiment | Stages 2–6 and deterministic comparisons; Stage 1 remains a trusted seed. |
| No Python/C compiler-pipeline delegation after Stage 1 in the isolated path | PASS for the tested path | Bytecode-only driver/module loading, negative fallback test, and call-path audit. |
| Clean-checkout provenance and retained execution log | PASS for the current CI experiment | Inspected main artifact records source commit, runtime hash, toolchain versions, module/driver hashes, and full log. |
| Owner-frozen bootstrap conformance inventory | PASS | Explicit owner approval on 2026-12-23; Section 6 in both language editions; PR #215. |
| CI after inventory documentation merge | PASS | All three main workflows above succeeded on exact main commit. |
| English and Basa Sunda scope documentation | PASS | Separate editions; inventory and limitations recorded. |
| SOK 1.0 compatibility contract/support matrix owner acceptance | OPEN | Separate decision; not included in the approval above. |
| Independent public Pages URL reachability | PARTIAL | GitHub Pages deployment workflow succeeds; external public HTTP reachability still needs independent verification. |

## Remaining release blockers

1. Independently verify `https://rdentertainment.github.io/sok-language/` and confirm both `/en/` and `/su/` load as public pages.
2. Obtain the owner's separate explicit acceptance of the proposed SOK 1.0 compatibility contract and support matrix: CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64, with the Python reference interpreter as the only stable execution target.
3. Run the final release-candidate gate after the preceding decisions: clean wheel/sdist installation, documented examples, frozen conformance suite, bootstrap, strict C11, ASan, and UBSan.
4. Only after all gates pass may the project change `self_hosting: false`, advance from `0.1.0.dev0`, or create a stable tag/release.

**Release remains NO-GO.** Owner approval of the bootstrap subset is recorded, but it does not itself certify all Gate B1 requirements or authorize SOK 1.0.

---

# Current audit addendum — PR #212 and verified main bootstrap evidence

**Audit date:** 2026-12-23  
**Audited main commit:** `6c6f26929caccf31a72389aeff565481e0b9ec5c`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. SOK 1.0 remains blocked.**

This addendum supersedes earlier readiness statements where they conflict. It records the exact main-branch evidence after PR #212.

## Verified changes and CI

- PR #212 merged at `6c6f26929caccf31a72389aeff565481e0b9ec5c`.
- PR #212 exact-head SOK tests run [51210737263](https://github.com/Rdentertainment/sok-language/actions/runs/51210737263) passed all 12 Python/package jobs, including CPython 3.10–3.14 on Ubuntu 22.04/24.04 and clean package smoke tests.
- PR #212 exact-head Native Runtime run [51210737439](https://github.com/Rdentertainment/sok-language/actions/runs/51210737439) passed strict C11, parser/statement/compiler differential suites, provenance upload, staged install/uninstall, AddressSanitizer, and UndefinedBehaviorSanitizer.
- Post-merge main Native Runtime run [51215924342](https://github.com/Rdentertainment/sok-language/actions/runs/51215924342) and SOK tests run [51215924356](https://github.com/Rdentertainment/sok-language/actions/runs/51215924356) both completed successfully on the audited main commit.
- PR #212 adds toolchain provenance and retains the complete bootstrap execution log in the `sok-bootstrap-provenance` artifact.

## Inspected main-branch provenance artifact

Artifact from main Native Runtime run `51215924342`, artifact ID `17613767298`, was downloaded and inspected. It contains:

- `bootstrap-manifest.json` (schema 5) and `bootstrap-execution.log`.
- Manifest source commit exactly matches audited main commit `6c6f26929caccf31a72389aeff565481e0b9ec5c`.
- Toolchain: CPython 3.12.3, Ubuntu 24.04 x86_64 runner, GCC-compatible `cc` 13.3.0, GNU Make 4.3.
- Native runtime executable SHA-256: `b1f42a24be5f58b208cdfc13db5e3a2bb75bb3700316acf279de71b81e567833`.
- The log records the complete six-stage bootstrap, including all ten compiler source entries (nine imported modules plus `compile_native.sok`), stage-by-stage rebuilds, bytecode-only negative fallback test, and the Stage 6 differential suites.
- Stage 6 evidence: 15 positive compiler fixtures plus five semantic rejection fixtures; 18 lexer fixtures; 13 expression-parser fixtures; 10 statement-parser fixtures.
- Manifest continues to report `self_hosting: false`. Identical outputs across generations are fixed-point evidence, not by themselves proof of release acceptance.

## C/SOK and Python boundary audit

The relevant bootstrap path was traced through `tools/test_compiler_module_bootstrap.sh`, `runtime/native/src/sok_main.c`, `runtime/native/src/sok_compile_vm_main.c`, and the compiler modules:

- Stage 1 uses the trusted native-host compiler to create seed bytecode.
- Stages 2–6 invoke `compile-native --driver-bytecode ... --bytecode-modules-only`, using only the preceding generation's `.sokbc` compiler-module tree.
- In this mode, the native module loader refuses source-module fallback; the negative test removes `lexer.sokbc` while leaving `lexer.sok` and confirms compilation fails rather than invoking the C source compiler.
- The native CLI supplies process orchestration, VM execution, bytecode decoding/encoding, runtime services, and descriptor-to-bytecode data adaptation. The SOK modules implement tokenization, parsing, semantic checks, verification, and symbolic bytecode generation.
- The C source-compiler fallback remains available in ordinary native CLI modes, but it is not selected by the Stage 2–6 bootstrap commands.
- Python scripts in the bootstrap path act as test harnesses, fixture comparators, and provenance generation; they do not implement the compiler pipeline used by the Stage 2–6 driver.

**Audit conclusion:** the isolated Stage 2–6 path has direct evidence that compiler-pipeline work is performed by the SOK-written compiler, with the native runtime restricted to the documented execution/serialization boundary. This closes the earlier call-path evidence gap for that bootstrap path. It does not waive the remaining Gate B1 acceptance requirements or turn the experimental native target into a stable target.

## Updated Gate B1 matrix

| Criterion | Status | Evidence / remaining work |
|---|---|---|
| SOK-written compiler owns the bounded lexer/parser/semantic/verifier/bytecode pipeline | PASS for the documented bootstrap subset | SOK compiler modules and Stage 6 differential suites; native runtime performs VM/codec/runtime duties. Full language parity is not claimed. |
| Complete compiler source inventory is rebuilt | PASS | Explicit ten-source inventory rebuilt at Stages 2–6. |
| SOK-built compiler rebuilds the complete compiler tree | PASS as a staged bootstrap experiment | Stages 3–6 use the preceding generation's compiler and bytecode-only module tree; deterministic outputs are compared. The trusted Stage 1 seed remains part of the bootstrap chain. |
| No Python/C compiler-pipeline delegation after Stage 1 in the isolated bootstrap path | PASS for the tested path | Explicit bytecode driver and bytecode-only module loading; negative fallback test; source and call-path audit above. |
| Clean-checkout reproducibility and retained provenance | PASS for the current CI experiment | Fresh GitHub checkout, exact source commit, runtime binary hash, toolchain versions, all module/driver hashes, and retained end-to-end log inspected from the main artifact. |
| Owner-frozen supported-subset conformance inventory | PARTIAL | Differential suites are bounded and passing, but the exact exhaustive supported-subset inventory and rejection boundary have not been frozen and accepted by the project owner. |
| CI and sanitizers | PASS on PR #212 and post-merge main | Exact run IDs above; no claim beyond the tested matrix. |
| English and Basa Sunda docs describe scope and limitations | PASS in existing content | Keep editions separate; this audit refreshes their baseline commit. |
| Compatibility contract and support matrix formally accepted | OPEN — owner decision required | Proposal remains unaccepted; no implicit acceptance is inferred from technical progress. |
| Public GitHub Pages URL independently reachable | PARTIAL | Deployment workflow has succeeded; independent public HTTP reachability remains unverified. |

## Remaining release blockers

1. Freeze the exact compiler subset, positive fixtures, negative fixtures, and unsupported syntax/error boundary; add a single authoritative inventory used by tests and both language editions.
2. Obtain explicit owner acceptance of the compatibility contract and proposed support matrix: CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64; Python reference interpreter as the only stable execution target.
3. Independently verify the public URL `https://rdentertainment.github.io/sok-language/`.
4. Complete a final release-candidate run after the above gates pass: clean wheel/sdist install, documentation/examples, full conformance, bootstrap, strict C11, ASan, and UBSan.
5. Only then consider changing `self_hosting: false`, package version `0.1.0.dev0`, or creating a stable tag/release.

**Release remains NO-GO.** Do not create a v1.0 tag or GitHub Release while any blocker above remains open.

---

# Current audit addendum — 2026-12-23

**Audited main commit:** `c62e1d0243bb556c43e5b786fde0c1400968fbff`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. SOK 1.0 remains blocked.** This addendum supersedes older status statements below where they conflict.

## Changes since the previous readiness snapshot

- PR #208 merged: all four Stage 6 differential suites now run through the Stage 6 compiler driver and Stage 6 module tree: end-to-end compiler (15 positive fixtures plus the negative semantic cases added by PR #209), lexer, expression parser, and statement parser.
- PR #209 merged: five semantic rejection cases verify failure at the semantic stage, exact diagnostics, and absence of emitted bytecode.
- PR #210 merged: compiler documentation now accurately describes Stage 6 differential coverage.
- PR #209 exact-head checks passed: Native Runtime C11/sanitizer run `51202609640`; package/Python matrix `51202609651`; release-artifact build `51202609650` (publish correctly skipped for a pull request).
- PR #210 exact-head checks passed: Native Runtime C11/sanitizer run `51202727428`; package/Python matrix `51202727384`. The PR was documentation-only.
- Current main commit is `c62e1d0243bb556c43e5b786fde0c1400968fbff`. Its post-merge Native Runtime and SOK test workflows were queued at the time of this audit (runs `51209379083` and `51209379024`); do not mark post-merge CI complete until both report success.

## Gate B1 evidence matrix

| Criterion | Status | Evidence and remaining work |
|---|---|---|
| SOK-written lexer, parser, semantic analysis, verifier, and bytecode generation own compiler-pipeline work | PARTIAL | The compiler source modules implement these stages in SOK. Native C remains the VM/runtime, CLI orchestrator, descriptor/bytecode adapter, and trusted Stage 1 seed. Complete boundary review and independent clean-run evidence are still required. |
| Complete compiler source inventory is rebuilt | PASS (bootstrap test scope) | `tools/test_compiler_module_bootstrap.sh` checks the explicit source inventory and rebuilds all ten entries in `all_modules` (nine imported modules plus `compile_native.sok`) at Stages 2–6. |
| A SOK-built driver rebuilds the same compiler tree | PASS (staged experiment) | Stage 5 driver and Stage 5 bytecode-only module tree rebuild Stage 6; every corresponding Stage 5/6 `.sokbc` artifact is compared with `cmp`. This is a staged rebuild, not by itself a full self-hosting claim. |
| No Python reference compiler or native C compiler performs compiler-pipeline work after the trusted seed | PARTIAL | Stages 2–6 invoke the SOK-built driver with `--driver-bytecode --bytecode-modules-only`; the bootstrap test deliberately removes a required `.sokbc` file and confirms source fallback is rejected. `compile_native.sok` delegates to the SOK pipeline, while the native descriptor adapter maps the returned descriptor to VM bytecode. Python scripts are test harness/manifest tooling. A final complete call-graph audit and clean-run evidence are still required before marking this boundary fully accepted. |
| Reproducible bootstrap from a clean checkout with retained provenance | PARTIAL | `.github/workflows/native-runtime.yml` starts with a fresh `actions/checkout`, runs `make -C runtime/native clean test`, and uploads `sok-bootstrap-provenance`. The schema-v5 manifest records the source commit, native runtime binary SHA-256, source and bytecode hashes for all nine compiler modules plus `compile_native`, and driver hashes for Stages 2–6. The remaining provenance gap is explicit compiler/runtime version metadata and a retained per-stage execution log/evidence bundle; verify the uploaded artifact on the completed main run. |
| Agreed supported-subset conformance suite passes through the bootstrapped compiler | PARTIAL | Stage 6 runs compiler, lexer, expression-parser, and statement-parser differential suites; compiler suite includes five negative semantic fixtures. The subset is bounded and does not yet have an owner-frozen, exhaustive acceptance inventory. |
| CI validates native runtime, package matrix, and bootstrap | PASS on PR heads; main pending at audit | Exact PR #209/#210 required workflows passed. Main push runs `51209379083` and `51209379024` were queued when recorded; refresh before treating main as green. |
| English and Basa Sunda docs explain the bootstrap subset and limitations | PASS (content present) | `SELF_HOSTING_BOOTSTRAP.md` and the separate `en/` and `su/` compatibility pages state that the six-stage experiment is not yet self-hosting and Gate B1 blocks 1.0. Keep the editions separate. |
| Compatibility contract formally accepted by project owner | FAIL / OPEN | Both compatibility pages remain proposals; stable target and support matrix still require explicit owner acceptance. |
| Public GitHub Pages URL independently reachable | PARTIAL | Pages configuration and deployment Actions previously succeeded; public HTTP reachability remains unverified. |

## Release blockers and next work

1. Refresh and confirm both post-merge main workflows for commit `c62e1d0243bb556c43e5b786fde0c1400968fbff`.
2. Produce a clean-checkout Gate B1 evidence bundle: exact commands, source commit, runtime/compiler versions, all stage hashes, generated manifest, and logs showing no compiler-pipeline delegation after Stage 1.
3. Freeze the precise self-hosted compiler subset and make its positive and negative conformance inventory exhaustive for the promised subset.
4. Complete and document the C/SOK boundary audit, including the seed-only role and every post-seed call path.
5. Obtain explicit owner acceptance of the English/Sunda compatibility contract and verify the public Pages URL.
6. Only after all gates pass, prepare a release candidate, rerun clean wheel/sdist installation and all CI/sanitizer checks, then consider version/tag/release changes.

**Do not change** `self_hosting: false`, package version `0.1.0.dev0`, or publish a stable tag/release while any item above remains open.

---

# SOK Release Readiness


**Audit date:** 2026-12-23  
**Audited branch:** `main`  
**Audited commit:** `f75414bf644f2e8d6fd0587cb84849c140c09494`  
**Package version:** `0.1.0.dev0`  
**Release decision:** **NO-GO — do not publish SOK 1.0 until the self-hosting bootstrap gate and every other release gate pass.**

This is an evidence-based release gate, not a statement that SOK 1.0 is complete. Re-check the exact branch head, CI, package metadata, and deployment state before changing the decision.

## Latest verification (2026-12-23)

- Current `main` head: `f75414bf644f2e8d6fd0587cb84849c140c09494` (PR #206 merge).
- PR #206 completed the Stage 6 bootstrap experiment: the Stage 5 SOK-built driver rebuilds all nine compiler modules into a separate Stage 6 tree using Stage 5 module artifacts; Stage 5 and Stage 6 outputs are compared byte-for-byte; the Stage 6 driver is exercised with a fresh-VM fixture and the 15-program compiler plus lexer differential corpora. Bootstrap provenance schema v5 records Stage 6 hashes and driver identity. The manifest still explicitly records `self_hosting: false`.
- Main-branch post-merge workflows: Python/package matrix run [51159985283](https://github.com/Rdentertainment/sok-language/actions/runs/51159985283) passed all 12 jobs, including CPython 3.10–3.14 on Ubuntu 22.04/24.04 and clean wheel/sdist smoke tests; release artifact build run [51159985562](https://github.com/Rdentertainment/sok-language/actions/runs/51159985562) passed; documentation build and Pages deployment run [51159985550](https://github.com/Rdentertainment/sok-language/actions/runs/51159985550) passed. Native Runtime run [51159985274](https://github.com/Rdentertainment/sok-language/actions/runs/51159985274) was still reported in progress at the latest audit poll; do not mark its strict-C11, differential, staged-install, or ASan/UBSan steps as passed until the workflow reports completion.
- PR #206 strengthens bootstrap reproducibility but does not meet Gate B1: the compiler still relies on a trusted native VM/codec/runtime boundary, bounded language/compiler coverage, and does not yet demonstrate complete compiler self-compilation with the required conformance and reproducible rebuild evidence. `self_hosting: false` remains mandatory.
- PR #202 aligned the English and Basa Sunda compatibility contracts and retained genuine self-hosting as a mandatory SOK 1.0 release gate. PR #203 added the lexer differential corpus to the stage-5 bootstrapped-driver path.
- PR #204 added automatic GitHub Pages deployment on relevant documentation changes. Exact-head pull-request checks passed; after merge, the `Deploy Documentation Site` workflow on `main` completed successfully (run [51153050388](https://github.com/Rdentertainment/sok-language/actions/runs/51153050388)). Its build, bilingual output checks, Pages artifact upload, Pages configuration, and deployment steps all succeeded. The separate `Documentation Site` validation workflow also passed (run [51153050642](https://github.com/Rdentertainment/sok-language/actions/runs/51153050642)).
- Repository metadata now reports `has_pages=true`. The Pages deployment action succeeded. The expected default project-site address is `https://rdentertainment.github.io/sok-language/`; external URL reachability was not independently verified during this audit, so do not treat an HTTP availability check as completed evidence.
- The PR #204 merge commit passed the main-branch SOK tests workflow (run [51153050344](https://github.com/Rdentertainment/sok-language/actions/runs/51153050344)).
- The package version remains `0.1.0.dev0`; no stable tag or GitHub Release has been created. The release decision remains **NO-GO** because Gate B1 and the compatibility-contract acceptance gates remain open.
- The current compiler bootstrap still reports `self_hosting: false`. Six isolated build stages (five SOK-built generations), byte-identical Stage 5/6 rebuilds, Stage 6 compiler execution, and compiler plus lexer differential corpora are valuable evidence, but they do not satisfy Gate B1 by themselves.

## Historical verification (2026-12-22)

- Current `main` head: `3a7612c2db5a3daae1a1b28b189949b5dc9c1a55` (PR #201 merge).
- PR #193 made genuine full self-hosting a mandatory first-release gate; PR #194 strengthened multi-generation bootstrap isolation and provenance; PR #195 added expression-AST differential tests; PR #196 added statement-AST differential tests; PR #197 added end-to-end SOK-written compiler-pipeline behavioral differential fixtures.
- PR #197 exact head `d6dd5fd5f73c9ae65716c144e37c3fe2325cd014` passed Native Runtime C11/sanitizer tests, the full CPython 3.10–3.14 matrix on Ubuntu 22.04/24.04, and clean wheel/sdist package smoke jobs. The release workflow build succeeded; publishing was correctly skipped because this was a pull request, not a release tag. PR #197 was merged as `730e5c937dbabac47fa756242a049c9f55b0b510`.
- PR #198 exact head `80c24e65093d7f83189ae75a12dceab1e8f8b42d` passed all three required workflows and was merged as `0ece16d8a083f40ec08b5f3e515155ab18b16822`. PR #201 subsequently advanced bootstrap provenance to schema v4 with stage-5 module/driver hashes; `self_hosting` remains false.
- PR #201 adds a fifth isolated bootstrap stage: the stage-4 SOK-built driver rebuilds the complete compiler module inventory into stage 5, stage-5 compiler output executes in a fresh VM, and the full 15-program differential corpus runs through the stage-5 driver. Exact-head CI passed all 12 Python/package jobs, native strict-C11 and differential tests, staged install/uninstall, ASan, UBSan, and release artifact build. PR #201 merged as `3a7612c2db5a3daae1a1b28b189949b5dc9c1a55`. This remains fixed-point bootstrap evidence, not Gate B1: `self_hosting` remains false.
- The latest verified `main` head is `3a7612c2db5a3daae1a1b28b189949b5dc9c1a55`. Current repository metadata still reports `has_pages=false`; the public documentation site is not deployed.
- Package metadata remains `0.1.0.dev0`; no stable tag or GitHub Release has been created.
- GitHub repository metadata currently reports `has_pages=false`. Public documentation deployment is therefore not active; an administrator must enable Settings → Pages → GitHub Actions, run the deployment workflow, and verify the public URL.
- The release decision remains **NO-GO**. PR #202 is the current open documentation-governance PR; do not treat it as merged until its exact-head checks pass.

## Verified baseline

### Language implementation and conformance

- The Python interpreter is the semantic reference implementation.
- The Python bytecode compiler/VM and standalone C11 runtime remain experimental and are not promised to have complete semantic parity.
- Native CI on Ubuntu 24.04 verifies strict C11 builds, staged installation, CLI/source/bytecode smoke tests, ASan, and UBSan.
- PR #167 added native `nilai(dictionary)`, direct C VM tests, and a Python/native differential smoke test. Both required workflows passed on exact head `39c533f8c26532d1d06fb9968f063f0adaf9070e`.
- PR #170 added end-to-end reference coverage for every documented built-in, successful behavior, invalid argument types, wrong arity, and dictionary insertion order. Exact-head checks passed on `23db6383c1bf66f48c59d6f100085ecdd109ab2d`.
- PR #181 expanded reference conformance for operator precedence, symbolic logical NOT, mixed collection values, truthiness, block scope, string/empty-list iteration, immutable loop variables, dictionary key behavior, closures, built-in type names, and built-in edge cases. All 12 checks passed on exact head `aa39a9b73788850f24b174bbb97c4938d41d6a82`; merge commit `164d2a4158c850e7d9b97fa9d6508c6b4fc5aa7b`.
- The stable Python-reference sections 1–18 and 20–21 now have an explicit section-to-test evidence map in separate English and Sundanese pages. Section 19 compatibility policy remains proposed and awaits acceptance. Sections 22–23 describe experimental bytecode/native targets, not stable 1.0 guarantees. `SPECIFICATION.md` remains titled Draft 0.1 until the contract is accepted and frozen.

### Documentation

- Official documentation exists in two separate editions: English under `en/` and Basa Sunda under `su/`. Do not mix the languages within a page.
- The documentation-example test automatically discovers every Markdown page in both editions and executes each fenced `sok` example with the Python reference interpreter. This does not verify shell commands or bytecode/native-specific examples.
- PR #176 added separate Material for MkDocs builds, the root language chooser, a language selector, strict build validation, and a preview artifact. Both language builds and all 12 Python/package jobs passed on exact head `127107cf9b783fae7c4e3f59760b6065f037fa68`; merge commit `37fa2cee8feef55f56d36f7dd6404e6c269de129`.
- PR #178 added a manually triggered GitHub Pages deployment workflow. The repository still reports `has_pages=false` in the last recorded repository audit; verify the current setting before release.
- Deployment procedure is documented in `DOCS_SITE.md`: a repository administrator must select **Settings → Pages → GitHub Actions**, then run **Actions → Deploy Documentation Site → Run workflow**. Do not call the site live until the deployment succeeds and the public URL is verified.

### Platform and packaging evidence

- The current verified Python test matrix is CPython 3.10–3.14 on GitHub-hosted Ubuntu 22.04 and Ubuntu 24.04 x86_64 runners.
- Clean wheel installation is tested on both Ubuntu versions.
- Native strict-C11, staged-install, ASan, and UBSan validation is performed on Ubuntu 24.04.
- Windows, macOS, alternate architectures, and other Linux distributions are not verified and are excluded from the proposed SOK 1.0 support matrix.
- PR #179 added a tag/version-checked release workflow: run the reference tests, build wheel and sdist, validate metadata with Twine, generate SHA-256 checksums, and publish a GitHub Release only when the pushed tag matches `pyproject.toml`.
- PR #182 strengthened this workflow by installing and smoke-testing the exact wheel and source distribution in separate clean virtual environments before checksumming and upload. All 13 checks passed on exact head `bf8494b3fbb655e2af074463bbceac559ef1f39e`; merge commit `e9ec5ec5f566a7c79bb83d3ab0664553d3c58898`.
- The release workflow has been exercised in pull-request mode and uploaded a release-candidate artifact. No version tag has been created and no GitHub Release has been published.
- Package metadata remains `0.1.0.dev0`. Do not change it to `1.0.0` until the contract and release gates are accepted.

### Compatibility and bootstrap boundary

- Separate English and Sundanese SOK 1.0 compatibility-contract proposals are maintained at `en/v1-compatibility-contract.md` and `su/kontrak-kasaluyuan-v1.md`.
- The proposal's conservative stable target is the Python reference interpreter only. The proposed verified matrix is CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64.
- Python dictionary iteration preserves insertion order. The native C11 runtime now accepts string, numeric, and boolean scalar keys and preserves native insertion order for `konci` and `nilai`; object keys remain unsupported, and native/Python parity is not complete.
- The native runtime, Python bytecode VM, serialized `.sokbc` VM, and SOK-written compiler bootstrap remain experimental. The bootstrap is now an explicit mandatory SOK 1.0 release gate, not a post-1.0 roadmap item.
- SOK is **not self-hosting**. The bootstrap still uses native runtime services, a bytecode VM, descriptor bridge, and prebuilt compiler-module bytecode. Full self-hosting requires the acceptance chain in `SELF_HOSTING_BOOTSTRAP.md`, including self-compilation and a reproducible rebuild.
- PR #184 refreshed both contract proposals with the current platform and package evidence. All 14 exact-head checks passed on `584038733361a841fb99b54f7f561f568e623a44`; merge commit `3661bcb23484bd080edadd72143f138da91ebf8a`. The proposal remains unaccepted.

## Remaining release gates

**Release policy decision (2026-12-22):** The project owner requires genuine self-hosting as a prerequisite for the first stable release. This supersedes the earlier proposal to defer self-hosting until after 1.0. The release gate below is mandatory and cannot be waived by a passing Python test matrix, documentation deployment, or package build.

- [x] Complete the section-by-section evidence map for stable Python-reference sections of `SPECIFICATION.md`. PR #187 added end-to-end comment, block-statement, and runtime source-location conformance; all 12 SOK test jobs and the release-build job passed on exact head `a2b1282343915e387dee9005fdff12fc48429ebf`. PR #188 added separate English/Sundanese specification-to-test matrices; both strict site builds and all 12 Python/package jobs passed on exact head `a24dbac48626bd4529847264649718e63ce27dfa`.
- [ ] Review and explicitly accept the v1.0 compatibility contract: Python reference interpreter as the only stable execution target; bytecode/native execution remain experimental. Section 19 compatibility policy is the remaining normative decision; the matrix records all other stable-reference sections as covered.
- [ ] Accept the proposed support matrix: CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64. Windows and macOS must remain unadvertised unless separate CI evidence is added.
- [ ] Review the exact language/API stability boundary and known limitations in both language editions.
- [x] Enable GitHub Pages in repository settings and run the deployment workflow; GitHub reports `has_pages=true` and the deployment job succeeded. External public URL reachability remains to be independently checked.
- [ ] **MANDATORY RELEASE BLOCKER — achieve and prove SOK self-hosting before SOK 1.0.** Complete Gates L1, L2, P1, C1, and B1 in `SELF_HOSTING_BOOTSTRAP.md`: the SOK-written lexer, parser, and compiler pipeline must compile their own source through a documented bootstrap chain, then the resulting compiler must rebuild itself reproducibly. Run the shared conformance suite on the bootstrapped compiler and preserve exact commands, source revisions, hashes, and outputs as release evidence. Python/C may provide the trusted runtime/VM substrate during bootstrap, but must not perform compiler front-end or compiler-pipeline work on behalf of the SOK compiler. A SOK program that shells out to the existing Python or C compiler does not satisfy this gate.
- [ ] Freeze the accepted specification and compatibility contract, then update user-facing version/status references consistently.
- [ ] Change package metadata from `0.1.0.dev0` to the approved stable version only after the scope is frozen.
- [ ] Run a final release-candidate pass on the exact tag candidate: all Python versions/platforms in the accepted matrix, conformance tests, native sanitizers, bilingual docs build/examples, wheel/sdist clean installation, and checksums.
- [ ] Create the matching `v1.0.0` tag only after every accepted gate passes; verify the GitHub Release and attached artifacts after publication.

## Release workflows and commands

### Python reference implementation

Requires Python 3.10 or newer:

```sh
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
python -m unittest discover -s tests -v
```

### Native C11 runtime (experimental)

From a source checkout with a C11 compiler and make:

```sh
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

The native `stdlib/` directory is a repository source directory and is not automatically installed as a stable, versioned package.

### Bilingual documentation site

```sh
python -m pip install -r requirements-docs.txt
sh scripts/build-docs-site.sh
```

The script builds separate English and Sundanese sites under `site/en/` and `site/su/`, plus a root language chooser. CI uploads a preview artifact; public deployment is a separate Pages action.

## Recent audit references

- Mandatory self-hosting release gate: [PR #193](https://github.com/Rdentertainment/sok-language/pull/193)
- Isolated multi-generation bootstrap and provenance: [PR #194](https://github.com/Rdentertainment/sok-language/pull/194)
- SOK-written expression AST differential tests: [PR #195](https://github.com/Rdentertainment/sok-language/pull/195)
- SOK-written statement AST differential tests: [PR #196](https://github.com/Rdentertainment/sok-language/pull/196)
- End-to-end SOK-written compiler pipeline differential suite: [PR #197](https://github.com/Rdentertainment/sok-language/pull/197)
- Runtime executable identity in bootstrap provenance manifest v3: [PR #198](https://github.com/Rdentertainment/sok-language/pull/198)
- Native `nilai` builtin and differential conformance: [PR #167](https://github.com/Rdentertainment/sok-language/pull/167)
- Bilingual SOK 1.0 compatibility proposal: [PR #169](https://github.com/Rdentertainment/sok-language/pull/169)
- Reference built-in conformance: [PR #170](https://github.com/Rdentertainment/sok-language/pull/170)
- Python/Linux compatibility matrix: [PR #172](https://github.com/Rdentertainment/sok-language/pull/172)
- Automatic discovery of all bilingual docs examples: [PR #174](https://github.com/Rdentertainment/sok-language/pull/174)
- Bilingual documentation-site build: [PR #176](https://github.com/Rdentertainment/sok-language/pull/176)
- Manual GitHub Pages deployment: [PR #178](https://github.com/Rdentertainment/sok-language/pull/178)
- Version-checked package release workflow: [PR #179](https://github.com/Rdentertainment/sok-language/pull/179)
- Expanded specification conformance: [PR #181](https://github.com/Rdentertainment/sok-language/pull/181)
- Clean wheel and sdist artifact installation: [PR #182](https://github.com/Rdentertainment/sok-language/pull/182)
- Bilingual compatibility evidence refresh: [PR #184](https://github.com/Rdentertainment/sok-language/pull/184)
- Comments, block statements, and diagnostic conformance: [PR #187](https://github.com/Rdentertainment/sok-language/pull/187)
- Bilingual specification-to-test matrices: [PR #188](https://github.com/Rdentertainment/sok-language/pull/188)
- Stable Python specification audit closure: [PR #189](https://github.com/Rdentertainment/sok-language/pull/189)
- Release tracking issue: [#154](https://github.com/Rdentertainment/sok-language/issues/154)
- Documentation deployment instructions: [DOCS_SITE.md](DOCS_SITE.md)
- Bootstrap acceptance plan: [SELF_HOSTING_BOOTSTRAP.md](SELF_HOSTING_BOOTSTRAP.md)
- Native runtime contract: [NATIVE_RUNTIME_SPEC.md](NATIVE_RUNTIME_SPEC.md)
- Compiler component boundaries: [compiler/README.md](compiler/README.md)


---

# Current audit addendum — exact integer conversion conformance

**Audit date:** 2026-12-23  
**Audited main commit:** `2d570fe189b6d92b50df628d569d8489c0d04803`  
**Package version:** `0.1.0.dev0`  
**Decision:** **NO-GO. Normative specification audit and final release-candidate gates remain open.**

## `kana_angka` integer precision correction

PR #225 merged at `2d570fe189b6d92b50df628d569d8489c0d04803`. The Python reference interpreter now attempts base-10 integer parsing before floating-point parsing. This preserves exact integer values beyond IEEE-754 binary64 precision while retaining decimal parsing and rejection of non-finite values.

The language-level regression covers positive and negative integers beyond the exact binary64 integer range and an integral decimal string. The normative built-in table now states the exact-integer behavior. All 13 PR checks passed on the exact PR head, including CPython 3.10–3.14 on Ubuntu 22.04/24.04, both package-smoke jobs, and build. The publish job was intentionally skipped for this pre-release change.

## Remaining audit scope

This correction closes one verified mismatch; it does not mean all 23 specification sections have been audited. Continue section-by-section against the Python reference interpreter and executable language-level tests. In particular, preserve the distinction between stable Python-reference behavior and experimental bytecode/native implementation boundaries.

## Release decision

- Gate B1: PASS for the owner-approved bounded bootstrap compiler subset (see the preceding Gate B1 addendum).
- Public documentation reachability: PASS (see the preceding Pages addendum).
- Owner-approved compatibility contract: PASS (see the preceding contract addendum).
- Normative specification audit: IN PROGRESS.
- Final release-candidate gate: NOT RUN on a final candidate.
- Package version remains `0.1.0.dev0`; no stable tag or GitHub Release is authorized.

**SOK 1.0: NO-GO until the complete specification audit and exact-candidate release gates pass.**

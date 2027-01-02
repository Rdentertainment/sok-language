# SOK v0.2.0 — Release Scope and Acceptance Criteria

**Status:** Proposed release plan; not a release announcement.  
**Baseline:** v0.1.0 (2026-12-23).  
**Release type:** Pre-1.0 stabilization and usability release.  
**Scope owner:** SOK project owner.

## 1. Release objective

SOK v0.2.0 should make the existing Python reference implementation easier to install, use, understand, and verify. It is a consolidation release, not a new-runtime or self-hosting milestone.

The release must preserve the v0.1.0 compatibility contract unless a specific, documented correction is approved and covered by tests. The Python reference interpreter remains the stable semantic reference. The Python bytecode VM and native C11 runtime remain experimental; progress in those tracks does not automatically promote them to stable status.

## 2. In-scope work

### A. Stable Python reference implementation
- Audit the implemented language surface against the published specification, compatibility matrix, and implementation matrix.
- Fix reproducible correctness defects in the stable reference interpreter.
- Add or improve regression tests for each accepted fix.
- Verify CLI, REPL, formatter, local module loading, diagnostics, and standard built-ins against the documented behavior.
- Keep unsupported syntax and behavior explicit; do not silently fall back between execution engines.

### B. Installation and distribution
- Verify clean installation from the source distribution and wheel in supported environments.
- Verify the installed `sok` command and documented entry points.
- Check package metadata, version consistency, and release artifacts.
- Keep the existing supported compatibility target: CPython 3.10–3.14 on Ubuntu 22.04 and 24.04 x86_64, unless a separately approved compatibility change is made.

### C. Documentation and examples
- Synchronize the English (`/en/`) and Sundanese (`/su/`) documentation editions.
- Ensure the README, language specification, CLI guide, compatibility matrix, implementation matrix, and changelog agree about what is stable, experimental, unsupported, and planned.
- Execute documented SOK examples against the Python reference interpreter.
- Correct claims that are stale, ambiguous, or broader than the implementation evidence.
- Keep each language edition separate; do not mix English and Sundanese within a page or paragraph.

### D. Regression and release evidence
- Run the complete required Python test suite and docs-example checks.
- Run bilingual documentation builds.
- Run clean-install and CLI smoke checks on the supported release matrix.
- Review CI results and record the exact commit, workflow results, and any exclusions before tagging.
- Update the changelog with user-visible changes only.

## 3. Release acceptance gates

A v0.2.0 release candidate is acceptable only when all gates below are satisfied:

1. **Reference behavior:** no known release-blocking correctness defect remains in the declared stable Python language surface.
2. **Regression coverage:** every bug fixed for this release has a test that fails before the fix and passes after it, where practical.
3. **Installation:** source distribution and wheel install cleanly in the supported matrix, and the installed CLI works.
4. **Tooling:** CLI, REPL, formatter, and local module workflows covered by the release documentation pass their smoke tests.
5. **Documentation:** English and Sundanese builds pass; runnable examples pass; implementation and compatibility claims match tested behavior.
6. **CI:** all required release workflows pass on the exact release-candidate commit. Any waived check must be explicitly justified and approved; a red or missing required check is not a pass.
7. **Release metadata:** package version, changelog, tag, and GitHub release metadata consistently identify v0.2.0.
8. **Known limitations:** experimental VM/runtime limitations and unsupported features are documented without implying stability or parity.

Passing these gates permits a release decision; it does not itself publish the release. The project owner makes the final release/tag decision.

## 4. Explicitly out of scope

The following work must not be added to v0.2.0 release gates:

- Full self-hosting or expansion of the owner-approved Gate B1 bootstrap subset.
- Replacing the C11 VM, codec, CLI, or trusted host services.
- Promoting the Python bytecode VM or native C11 runtime to stable.
- SOKBC decoder implementation in SOK.
- WASM, browser runtime, Web/Crypto/Android SDK, JIT, or major performance architecture work.
- Broad language redesign or breaking syntax changes.
- New experimental runtime features that are not required to fix a demonstrated release-blocking defect in the stable Python reference implementation.

These remain valid future research or roadmap topics. They are not prerequisites for v0.2.0.

## 5. Work ordering and stop conditions

Use this order to prevent parallel scope expansion:

1. Audit the stable Python reference implementation and classify findings by severity.
2. Fix only release-blocking or high-value correctness issues, each with focused regression tests.
3. Verify installation, CLI, REPL, formatter, and module workflows.
4. Synchronize documentation and execute examples.
5. Run the full release matrix and resolve failures.
6. Prepare changelog and release metadata.
7. Conduct a final release audit and request the owner's explicit release approval.

Do not start a new feature track while a release-blocking defect or required CI failure remains unresolved. Do not keep adding polish after all acceptance gates pass; close the release scope and make a release decision.

If an audit finds no qualifying defect in a subsystem, record the evidence and move on. Do not rewrite working code merely to create activity.

## 6. Change-control rules

- Every implementation task must identify the affected stable behavior, expected outcome, and regression test before code changes.
- Prefer small, independently reviewable pull requests.
- Do not merge a pull request solely because it is green; review scope, compatibility impact, and documentation.
- No experimental subsystem may enter the stable release contract without explicit owner approval and its own acceptance evidence.
- Keep the Gate B1 baseline intact. Do not reopen or redo completed bootstrap stages as part of this release.
- Update this plan only when an audit produces concrete evidence that materially changes the release scope. Record why.

## 7. Release completion record

Before publishing v0.2.0, fill in:

- Release commit:
- Tag:
- Required CI workflow links:
- Supported environment results:
- Source distribution and wheel verification:
- Documentation build and example results:
- Known limitations:
- Owner release approval:

Until these fields are completed and the release is approved, v0.2.0 is a planned target, not a published release.

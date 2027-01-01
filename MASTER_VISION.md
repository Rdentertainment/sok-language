# SOK Master Vision

**Version:** 1.0  
**Status:** Approved strategic direction  
**Target:** Global  
**Identity:** Rooted in Sunda. Engineered for the Future. Built for the World.

> This document defines SOK's strategic identity and long-term direction. It is non-normative: it does not modify the language specification, implementation contracts, compatibility guarantees, release gates, or approved technical roadmap.

## 1. Vision

To become an independent programming-language ecosystem rooted in the Sundanese language, built on increasingly self-owned computing technology, and accessible to developers around the world.

SOK aims to demonstrate that a language and cultural identity rooted in a local community can become the foundation of modern technology with global relevance.

## 2. Mission

1. Develop a programming language with an authentic and consistent identity rooted in everyday Sundanese (basa Sunda loma).
2. Build increasingly independent compiler, virtual machine, runtime, bytecode codec, and developer toolchain capabilities.
3. Prioritize correctness, reliability, security, and a productive developer experience.
4. Make the development experience effective for both people and AI-assisted workflows.
5. Grow an open-source ecosystem that people can learn, use, extend, and contribute to globally.

## 3. Core identity

**Rooted in Sunda. Engineered for the Future. Built for the World.**

SOK brings together two commitments:

- **Rooted in Sunda:** Sundanese language and cultural identity inform the language's terminology, learning experience, documentation, and community.
- **Engineered for the Future:** implementation quality, architecture, tooling, verification, and ecosystem development follow modern software-engineering practices.

SOK is not intended to be a copy of another programming language. It is intended to develop its own identity, technology, and ecosystem.

Sundanese is the foundation of SOK's linguistic identity. English documentation and other appropriate international resources make SOK accessible globally without replacing that foundation.

## 4. Five strategic pillars

### 4.1 Linguistic identity

Sundanese is more than a translation layer or a set of localized keywords. Its role should be reflected consistently in:

- Language terminology and the established syntax.
- Diagnostics and developer-facing messages where appropriate.
- Documentation, examples, and learning materials.
- The overall developer experience and community identity.

The existing language specification remains authoritative for current syntax and semantics. This pillar does not authorize syntax or semantic changes.

### 4.2 Independent technology

SOK's long-term ambition is to own more of its computing technology, including:

- Compiler and compiler pipeline.
- Interpreter and runtime.
- Virtual machine.
- Bytecode format implementation and codec.
- Standard library.
- CLI and developer toolchain.
- Distribution and package-management capabilities.

Python and C11 may remain trusted bootstrap, reference, or migration foundations while SOK-owned replacements are developed. A component should only be retired or made unnecessary after its replacement demonstrates equivalent behavior through documented tests and evidence.

Independence is a measured engineering outcome, not a marketing claim.

### 4.3 Trustworthy execution

SOK should make program behavior understandable, testable, and dependable.

Long-term areas of focus include:

- Consistent semantics across supported execution paths.
- Conformance and differential testing.
- Clear, actionable diagnostics.
- Program analysis and error detection.
- Carefully designed controls over access to system resources.
- Runtime hardening, compatibility testing, and reproducible builds.

Future safety mechanisms must be designed and reviewed without silently changing approved language semantics or compatibility contracts.

### 4.4 Human and AI collaboration

SOK should remain a language people can understand and use directly, while also being practical for AI-assisted development.

Potential ecosystem capabilities include:

- Machine-readable diagnostics and documentation.
- Accessible syntax-tree and semantic information for tools.
- Reliable test and validation interfaces.
- Dependency inspection and refactoring support.
- Well-defined integration points for AI coding assistants.

AI should improve the development workflow; it must not replace developer control or become a prerequisite for using SOK.

### 4.5 A living global ecosystem

SOK's growth should extend beyond its compiler and source repository.

Long-term ecosystem opportunities include:

- Separate, consistent Sundanese and English documentation.
- Tutorials, examples, and educational materials.
- Editor and language-server integrations.
- Reusable libraries and package distribution.
- An open contributor community.
- Online learning and experimentation tools.
- Additional platform support, introduced only when verified.

Platform support and ecosystem maturity must be described honestly and backed by working implementations and tests.

## 5. Global positioning

SOK does not need to compete in every programming-language category or win through feature count alone.

Its intended position comes from the combination of:

1. A distinctive linguistic and cultural identity.
2. Increasingly self-owned computing technology.
3. Trustworthy and verifiable execution.
4. Productive collaboration between human developers and AI tools.
5. An open ecosystem that can grow internationally.

Individual features can be copied. The harder-to-replicate advantage is the accumulated combination of language identity, engineering decisions, implementation history, documentation, contributors, and a living ecosystem.

## 6. Development principles

Strategic and technical decisions should be guided by these principles:

- Identity before imitation.
- Correctness before performance claims.
- Reliability before expansion.
- Independence through proven milestones.
- Compatibility before unnecessary redesign.
- Open development before artificial lock-in.
- Global accessibility without losing Sundanese identity.
- Evidence before claims of maturity, safety, or completeness.

## 7. Boundaries and governance

This Master Vision is strategic guidance, not a technical specification or implementation authorization.

It does **not** independently authorize:

- Changes to SOK syntax, grammar, or semantics.
- Changes to the approved SOK 1.0 compatibility matrix.
- Changes to the frozen bootstrap compiler conformance boundary or Gate B1 evidence.
- Replacement or removal of the Python reference interpreter.
- Replacement or removal of trusted C11 runtime and bootstrap components.
- New language features, security models, AI interfaces, or platform commitments.
- Changes to existing release gates or approved technical milestones.

All technical work remains governed by the existing specification, compatibility contracts, roadmap, release policy, and owner-approval process. A strategic idea must be turned into a separate technical proposal, audited for compatibility and scope, and approved before implementation.

## 8. Long-term indicators of progress

Progress against this vision should be evaluated through evidence such as:

- Consistent Sundanese identity and accurate, usable documentation.
- Stable, tested language behavior and clearly stated compatibility guarantees.
- Measurable progress toward SOK-owned toolchain components.
- Reliable execution on explicitly supported platforms.
- Useful human- and AI-oriented developer tooling.
- Accessible global documentation and learning resources.
- External contributors, libraries, and real projects using SOK.

These are long-term indicators, not claims that every capability exists today.

## 9. Identity statement

**SOK is more than a programming language that uses Sundanese words.**

It is a long-term effort to build an independent computing ecosystem rooted in Sundanese identity, open to the world, and engineered to evolve across generations.

**Rooted in Sunda. Engineered for the Future. Built for the World.**

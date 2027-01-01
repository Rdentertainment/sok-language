# SOK Identity Guidelines

**Version:** 1.0  
**Status:** Draft for review  
**Parent document:** [SOK Master Vision](MASTER_VISION.md)  
**Identity:** Rooted in Sunda. Engineered for the Future. Built for the World.

> These guidelines translate the approved SOK Master Vision into practical communication and presentation guidance. They are strategic and editorial guidance, not a language specification, technical contract, or implementation authorization.

## 1. Purpose and scope

SOK needs a recognizable identity that remains authentic to its Sundanese roots while being understandable and usable by an international developer community.

These guidelines cover:

1. Linguistic identity and terminology.
2. Documentation language editions.
3. Visual identity principles.
4. Developer experience and communication.
5. Global positioning and public communication.

They do not define or authorize changes to SOK syntax, grammar, semantics, compatibility guarantees, implementation architecture, release gates, or technical roadmap. The current language specification and approved technical contracts remain authoritative.

## 2. Identity foundation

### 2.1 Official identity

**Rooted in Sunda. Engineered for the Future. Built for the World.**

Use this exact line as the primary English identity statement. Do not rewrite it into competing slogans in official project materials without an explicit identity review.

### 2.2 What the identity means

- **Rooted in Sunda:** Sundanese is the source of SOK's linguistic character, terminology, and cultural context.
- **Engineered for the Future:** SOK is developed through disciplined engineering, testing, clear contracts, and evidence-based claims.
- **Built for the World:** SOK welcomes international learners, users, and contributors through accessible documentation and open development.

### 2.3 Identity rules

- Treat Sundanese as the foundation, not a decorative theme.
- Do not present SOK as merely another language translated into Sundanese.
- Do not claim that SOK is fully self-hosted, production-ready, secure, or feature-complete unless the relevant evidence supports that exact claim.
- Explain experimental components and limitations plainly.
- Preserve the distinction between long-term vision and capabilities that exist today.

## 3. Linguistic identity

### 3.1 Language character

SOK's language identity is based on **everyday Sundanese (basa Sunda loma)**. The intended voice is natural, direct, approachable, and consistent with ordinary loma usage.

The goal is not to force every technical concept into an unfamiliar literal translation. Prefer clear Sundanese expressions where they are natural; retain or carefully adapt an established technical term when translation would reduce precision or readability.

### 3.2 Authoritative terminology

- The current SOK language specification is the authority for implemented keywords, syntax, and semantics.
- Existing spellings and meanings must be reproduced exactly in examples and educational material.
- Do not invent new reserved words, built-ins, grammar, or semantic meanings as an editorial exercise.
- Proposed terminology additions must be reviewed as a separate language-design proposal, including compatibility impact, before implementation.
- Keep a terminology list for recurring concepts. Each entry should record the term, meaning, context, and whether it is normative, descriptive, or only a proposed translation.

### 3.3 Naturalness and review

When writing new Sundanese material:

- Prefer concise, natural loma sentences over word-for-word English translations.
- Avoid mixing speech levels within one passage without a clear reason.
- Avoid using regional, archaic, or highly formal expressions as if they were universally understood everyday loma.
- Ask a fluent Sundanese reviewer to review substantial new language material when possible.
- If a term is uncertain, explain it or retain the established technical term rather than presenting a guess as authoritative.

### 3.4 Code examples

- Use valid syntax supported by the implementation being documented.
- Keep identifiers readable and examples focused on one learning objective.
- Do not imply that a code example works on every execution backend when support differs.
- Label the required implementation or feature status where relevant.
- Verify examples against tests or a reproducible command before publishing them as working examples.

## 4. Documentation language editions

### 4.1 Separate editions

SOK documentation maintains two primary editions:

- **Sundanese:** `/su/`
- **English:** `/en/`

Each page must be written entirely in its selected language. Do not mix Sundanese and English paragraphs on the same page as a substitute for maintaining separate editions.

Code, commands, identifiers, API names, and established technical terms may remain unchanged where translation would make them incorrect or confusing.

### 4.2 Content parity

The two editions should communicate the same technical facts, limitations, warnings, and procedures.

- A technical correction in one edition must be reflected in the other.
- Do not allow one edition to promise features or compatibility absent from the other.
- If one edition is temporarily incomplete, label its status clearly and link to the corresponding edition where useful.
- Version-sensitive instructions must identify the SOK version or implementation to which they apply.

### 4.3 Writing standards

Every documentation page should:

- State its purpose near the beginning.
- Identify prerequisites and supported environments when applicable.
- Use reproducible commands and valid examples.
- Distinguish stable, experimental, unsupported, and not-yet-implemented capabilities.
- Explain errors and recovery steps where relevant.
- Link to the authoritative specification or implementation documentation for normative details.

### 4.4 Recommended documentation structure

Keep the existing documentation architecture authoritative. As the documentation grows, organize learning content around:

- Introduction and project identity.
- Installation and environment setup.
- Quick start and first program.
- Tutorials and practical examples.
- Syntax, values, types, functions, and modules.
- Standard library and tooling.
- Compatibility, limitations, and troubleshooting.
- Contributing, governance, and changelog.

This is an editorial information architecture, not an instruction to create or rewrite all pages in this change.

## 5. Visual identity principles

### 5.1 Official working wordmark and color direction

The current SOK logo direction is **wordmark-only**: the letters **SOK** form the complete logo. Do not add a kujang, shield, standalone symbol, mascot, or decorative cultural icon to this logo direction. Sundanese identity is expressed through the language, name, and project story rather than requiring a cultural illustration in the mark.

**Working wordmark asset**

- [SOK wordmark SVG](assets/brand/sok-wordmark.svg) is the approved geometric SOK wordmark.
- The wordmark uses custom geometric letter paths rather than a font dependency.
- Its background is transparent.
- The wordmark artwork has been visually approved by the project owner. Preserve its proportions and do not redraw it inconsistently.

**Selected working colors**

| Color | HEX | Role |
|---|---|---|
| Biru Paul | `#245A9C` | Primary wordmark and identity color |
| Hideung | `#202124` | Dark supporting color and dark-surface use |
| Bodas | `#FFFFFF` | Neutral contrast color where required |

Biru Paul and hideung are the selected direction for the SOK identity. Bodas is a neutral support color, not a competing primary brand color. The HEX values are contemporary digital design choices; they are not claimed to be canonical historical color codes.

**Usage and accessibility rules**

- Keep the primary wordmark in Biru Paul on transparent or light backgrounds when contrast is sufficient.
- Use a white wordmark on hideung only as a deliberate reverse variant; create and review that asset separately rather than applying automatic filters.
- Do not place Biru Paul directly on hideung for small text or small logo applications without checking contrast and legibility.
- Do not rely on color alone to communicate status or meaning.
- Test the approved wordmark at small sizes, on light and dark surfaces, and in monochrome before producing additional variants.
- Do not introduce additional brand colors without a separate identity review.

**Cultural accuracy**

SOK's cultural identity should remain grounded in authentic Sundanese language and context. Avoid claiming that one color, artifact, or visual motif represents every Sundanese community or tradition. The selected Biru Paul is a contemporary SOK brand choice, not a claim about a universal historical Sundanese palette.

### 5.2 Design character

SOK's visual identity should communicate:

- **Distinctive:** recognizably SOK, not a generic programming-language template.
- **Technical:** precise, structured, and credible.
- **Approachable:** welcoming to learners and new contributors.
- **Culturally grounded:** informed by Sundanese identity without relying on superficial decoration.
- **Accessible:** readable across devices, screen sizes, and light/dark environments.

### 5.3 Logo and symbols

- Use the SOK wordmark as the sole logo direction; no standalone pictorial symbol is part of the current concept.
- Preserve the proportions, clear space, and legibility of the SVG wordmark.
- Do not stretch, distort, add effects to, or redraw the wordmark inconsistently.
- Any future addition of a separate symbol requires a new, explicit identity decision.
- The wordmark artwork is approved; any new variant or separate symbol requires a new, explicit identity decision.

### 5.4 Color, typography, and layout

The visual system should define accessible color tokens, typography roles, spacing, and component behavior before they are applied inconsistently across multiple surfaces.

- Prioritize contrast and readability over decorative effects.
- Use typography with reliable support for Sundanese and the scripts used by the documentation.
- Keep code blocks, inline code, links, warnings, and navigation visually consistent.
- Ensure layouts work on narrow mobile screens as well as desktop.
- Do not treat any unapproved color palette or font selection as an official SOK brand standard.

### 5.5 Accessibility

- Do not communicate status through color alone.
- Provide meaningful text labels for icons and controls.
- Preserve keyboard navigation and visible focus in interactive documentation.
- Respect reduced-motion preferences.
- Test contrast and text scaling before calling a visual component accessible.

## 6. Developer experience identity

SOK's developer experience should feel consistent from first contact through daily use.

### 6.1 CLI and diagnostics

- Commands and options should be documented consistently.
- Diagnostics should identify the problem and, where feasible, the source location and a useful next step.
- Human-readable messages should be clear and respectful.
- Machine-readable output should be stable only when its format is explicitly documented as a contract.
- Do not promise uniform behavior across backends until parity is tested.

### 6.2 Editor and learning experience

- Identify which editor integrations and capabilities are actually available.
- Distinguish syntax highlighting, snippets, formatter support, and language-server features; one does not imply the others.
- Keep beginner examples small, runnable, and tied to documented language behavior.
- Make the first successful program easy to find and reproduce.

### 6.3 Human and AI collaboration

SOK may provide structured diagnostics, syntax and semantic information, test interfaces, and documented integration points that help both people and AI coding tools.

- AI assistance is optional; SOK must remain usable without it.
- Developers retain control over source code, execution, and consequential actions.
- AI-generated code must be validated using the same compiler, tests, and documentation as human-written code.
- Do not describe AI integrations as a substitute for language correctness, security review, or developer understanding.

## 7. Global positioning and communication

### 7.1 Short introduction

Recommended English introduction:

> SOK (Sunda Objektif Kreatif) is an open-source programming language rooted in everyday Sundanese. It is being developed as a distinct language and, over time, an increasingly independent computing ecosystem.

Recommended Sundanese introduction should be written and reviewed in natural basa Sunda loma before being published as official copy. Do not publish a literal machine-like translation as the authoritative Sundanese introduction.

### 7.2 Explain the difference

When introducing SOK internationally, explain its value through the combination of:

1. A real linguistic identity rooted in Sundanese.
2. An open-source development process.
3. A long-term direction toward independently owned tooling and runtime technology.
4. An emphasis on correctness and verifiable engineering.
5. Documentation and learning resources intended for a global community.

Avoid claiming that any one of these makes SOK technically superior to every other language.

### 7.3 Claims and maturity labels

Use precise labels consistently:

- **Stable:** explicitly included in the project's stable release contract and verified for that release.
- **Experimental:** implemented but not covered by the stable compatibility guarantee.
- **Unsupported:** known not to be supported in the stated context.
- **Not yet implemented:** planned or desired, but not currently available.
- **In progress:** active work that has not passed its acceptance criteria.

Do not use terms such as “production-ready,” “fully self-hosted,” “memory-safe,” “secure by design,” or “cross-platform” as broad promotional claims without a defined scope and supporting evidence.

### 7.4 Community tone

Official communication should be:

- Open, respectful, and technically honest.
- Welcoming to beginners without talking down to experienced developers.
- Clear about what is known, unknown, implemented, and planned.
- Respectful of Sundanese language and culture.
- Constructive when discussing other languages and projects; do not build SOK's identity by disparaging alternatives.

## 8. Applying and maintaining these guidelines

These guidelines should be used when creating or reviewing:

- README and project overview content.
- Official documentation and tutorials.
- Website and social profiles.
- Logo and visual assets once formally approved.
- CLI, diagnostics, editor, and learning experience copy.
- Contributor and community-facing materials.

For a proposed identity change:

1. Identify the guideline and affected project surfaces.
2. Explain why the change is needed.
3. Check consistency with the Master Vision.
4. Check for unintended technical or compatibility implications.
5. Review the proposal before treating it as an official standard.
6. Update affected editions and references together.

The guidelines may evolve as the project and community grow. Changes to language syntax, semantics, technical contracts, or implementation scope must still follow their separate approval and review processes.

## 9. Relationship to other project documents

- [SOK Master Vision](MASTER_VISION.md) defines strategic direction and the official identity statement.
- [Language specification](SPECIFICATION.md) defines the current language syntax and semantics.
- [README](README.md) describes the repository, current implementation status, and practical entry points.
- The compatibility contracts, roadmap, and release documentation define technical commitments and delivery status.

If an identity guideline appears to conflict with a technical specification or approved contract, the technical specification or approved contract takes precedence.

---

**Rooted in Sunda. Engineered for the Future. Built for the World.**

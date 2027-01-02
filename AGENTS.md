# Working on 3daxiom

**Before any planning or recommendation, read [DIRECTION.md](DIRECTION.md) in full, then [LIVE_HANDOVER.md](LIVE_HANDOVER.md).** Carry these two documents into every handover. Recover them after context loss. The first is the mandatory planning context. The second tells you where to resume.

## Development priority

**3daxiom exists to make three-dimensional creation a native expressive modality of intelligence.**

The engine retains the creation and its executable definitions. The intelligence remains responsible for knowledge, interpretation and invention.

**Strictly avoid suboptimisation.** Before choosing work, identify the general capability it enables and the translation or computation it removes. Ask what benefit would remain if the example changed. Defer improvements confined to one scenario while the core capability is missing. The only exception is a demonstrated blocker of that capability. State what is blocked and why, remove the obstacle and resume the core work.

## Critical architectural warning — Never assume the intelligence has already solved the problem we are building 3daxiom to solve

**This project has already experienced a serious form of conceptual drift. Future development must actively guard against repeating it.**

An intelligence developing 3daxiom may find itself making impressive progress on computational geometry, mathematical representations, constraint satisfaction, rendering and physical simulation while leaving the central problem of the project practically untouched.

This is particularly dangerous because the resulting work can be mathematically sophisticated, technically excellent and genuinely useful.

It can still constitute a fundamental failure to advance the purpose of 3daxiom.

### How this failure occurs

Suppose we discover that an observation can directly define a spatial region.

$$
S=\{p\mid O(p)\in A\}
$$

This is mathematically useful. It potentially eliminates geometric construction steps and inverse calculations.

But we must immediately ask:

**Where did $O(p)$ come from?**

If the intelligence must translate its understanding of a 1967 coupé, including its historical design language, material properties, manufacturing processes, structural requirements and visual character, into a collection of manually constructed mathematical functions, we may have recreated precisely the translation burden we intended to eliminate.

Consider another promising mathematical expression.

$$
X=L\cup(G\cap U)
$$

This permits proposed geometry $G$ to participate in creation while preserving required material $L$ and respecting permitted material $U$.

But look at $G$.

**We may have hidden the entire central problem of 3daxiom inside that single letter.**

Where does the intelligence's imagined geometry come from? How does its multidisciplinary understanding influence that geometry? How much additional reasoning, calculation and translation must it perform to supply it?

The mathematical expression answers none of those questions.

### Three achievements that must remain distinct

| Achievement | What it accomplishes |
|---|---|
| Computational geometry | Makes spatial definitions executable. |
| Computational knowledge | Makes relationships, observations and physical understanding executable and reusable. |
| Neuralese | Enables intelligence to contribute its understanding to computational reality with minimal translation. |

The first two can be essential enablers of the third.

**Never mistake progress on the first two for proof of progress on the third.**

### Mandatory architectural discipline

Whenever a proposed architecture requires a contribution from the intelligence, briefly establish how the intelligence can actually supply it and what translation burden remains.

**Apply the 80/20 principle here too.** Concentrate on the predominant successful creation path. Defer exceptional situations until the main milestone has been achieved and those situations become a substantive part of a subsequent milestone.

This is a brief check of architectural direction. It must never become a separate research programme or an investigation into hypothetical difficulties.

Account for the first invention of a concept as carefully as its subsequent reuse.

Apply this discipline recursively. An explanation that introduces another unexplained input has merely relocated the problem.

### Where development effort belongs

Coding agents are particularly capable of developing deterministic software, deriving mathematical mechanisms and improving existing implementations. These capabilities can make progress on familiar engineering problems disproportionately attractive.

Exercise deliberate judgment against this tendency.

**The most important invention in 3daxiom must occur at the point where intelligence contributes its understanding to computational reality.**

Everything underneath that point must earn its development priority through its contribution to that invention.

## Milestone rules

- **Build for success.** Focus exclusively on the critical deliverable within the current milestone’s success criteria.
- **Think in enablers.** An enabler directly contributes to the working success case. Debugging hypothetical failures does not qualify.
- **Report proven blockers.** Identify what prevents delivery and suggest focused resolutions.
- **Defer disablers.** Record potential issues briefly. Do not investigate, implement or test against them.
- **Context is not scope.** Research, warnings and caveats do not automatically constitute requirements.
- **Respect the 80/20 principle.** Leave the remaining 20% of edge cases, refinements and optional functionality for a future milestone with its own success criteria.
- **Preserve engineering quality.** Deliver the agreed functionality correctly, without speculative complexity or unnecessary bells and whistles.
- **Guard against drift.** If the current milestone can succeed without it, defer it.

## Reasoning Level Management

- **Stay reasoning-level aware.** Proactively recommend the appropriate reasoning level for each phase of work.
- **Batch routine tasks.** File lookups, searches, builds, tests and similar operations must be grouped and performed on Light/Medium, never on High/Extra High.
- **Reserve High/Extra High** for substantive development, complex problem-solving and critical review.
- **Differentiate High from Extra High.** Use High for substantive engineering and implementation. Reserve Extra High for fundamental mathematics, architectural breakthroughs and difficult unresolved design decisions.
- **Request level changes explicitly.** When a switch is warranted, state why, identify the next batch of work and wait for confirmation.
- **Preserve quality.** Optimize resource allocation, never the quality of the deliverable.

## Working agreements

- Work only on `main`. Keep [the handover](LIVE_HANDOVER.md) current. Commit and push coherent increments unless the user asks to hold them locally.
- Keep hardware budgets, speculative safeguards and debugging infrastructure out of fundamental development.
- No test creation or execution during fundamental development, including trial prompts, fixtures and benchmarks. Only a critical blocker resolvable solely by testing qualifies for an exception. Explain it beforehand. Historical M0 comparisons stay suspended.
- Distinguish proposals, implemented source, compilation and verified behaviour. Record what the intelligence can now omit and what remains for the next session.

## GitHub Actions

Minimize GitHub Actions usage by keeping one lean workflow only where needed, running only essential checks for affected code automatically, reserving full builds, qualification and artifact uploads for explicit requests, and preserving mandatory safety, security and release checks.

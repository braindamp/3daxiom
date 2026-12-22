# Working on 3daxiom

**Before any planning or recommendation, read [DIRECTION.md](DIRECTION.md) in full, then [LIVE_HANDOVER.md](LIVE_HANDOVER.md).** Carry these two documents into every handover. Recover them after context loss. The first is the mandatory planning context. The second tells you where to resume.

## Development priority

Build the general ability of the strongest available intelligence to combine what it understands, make it computationally real and extend the executable knowledge available to itself and its successors. Assume private model internals. Treat the [three research questions](DIRECTION.md#8-the-research-frontier) as connected parts of this objective.

**Strictly avoid suboptimisation.** Before choosing work, identify the general capability it enables and the translation or computation it removes. Ask what benefit would remain if the example changed. Defer improvements confined to one scenario while the core capability is missing. The only exception is a demonstrated blocker of that capability. State what is blocked and why, remove the obstacle and resume the core work.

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

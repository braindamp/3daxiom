# Working on 3daxiom

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.** This applies to every plan or recommendation, including research, architecture, development order and individual implementation choices. Keep both records available in context. After a handover or loss of context, read them again before planning. Include this requirement and the document in every handover.

Start with [the settled direction](VISION.md#settled-direction) and [the current state and standing instructions](LIVE_HANDOVER.md#resume-here). Carry both into fresh sessions and handovers. The latest feature describes where implementation stopped. The user’s current request determines the work.

When choosing work, apply [the implementation priorities](IMPLEMENTATION_PLAN.md#choosing-an-increment). Identify what the intelligence already understands, what it still has to translate or invent, and which work the engine can remove. Include creation from imagination as well as inspection and correction. Build the enabling path first.

Before proposing a new principle, check the vision and [Neuralese](NEURALESE.md). If the idea is already there, identify the implementation gap. Keep proposals separate from agreed decisions. Record a change of direction and its reason in the live handover when one is actually made.

Work on `main` only. Keep the handover current. Respect the [development rule](IMPLEMENTATION_PLAN.md#development-rule) on test creation and execution. Historical M0 comparisons remain suspended.

# 3daxiom

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.**

> **The ultimate objective is no distance between understanding and existence.**

3daxiom aims to let intelligence think and create in the same editable spatial world. **Neuralese** is the two-way interface we are developing. Wherever possible, the representation the intelligence uses to understand or imagine a form should already be executable.

Start with [the settled direction](VISION.md#settled-direction) and [the live handover](LIVE_HANDOVER.md#resume-here). The geometry engine, command interface and visual tools implement parts of this ambition. The most direct way for a model to express an unfamiliar form remains open.

## Four founding principles

1. **Everything an intelligence can bring to understanding an object should be available to the act of creating it.** Use visual, cultural, technical and physical understanding together. Preserve the difference between evidence, inference and creative choice.
2. **Anything the intelligence can observe should potentially become something it can control directly.** The same reference should take the model from inspection to a permitted correction.
3. **The software should be as efficient as possible while imposing as few limitations as possible on what intelligence can create.**
4. **Preserve exactly what the intelligence has decided, and preserve the freedom in everything it has not decided.** A computed completion can change when a new fact arrives.

## What exists

**21 December 2026** · Native progress through comparison of predicted image positions.

| Area | State at handover |
|---|---|
| [C geometry core](native/axiom.c) and [public API](include/axiom.h) | One surface between corresponding lines, cubics or [framed arcs](SPEC.md#circular-boundaries). Two independent points with local or cubic responses and one whole section at a different station. A point can also retain a projection condition on a finite image guide. |
| [C design API](include/axiom_design.h) | [Place an editable span more than once](SPEC.md#shared-placement-and-editing), move a selected point by moving its occurrence, change shared cylinder dimensions or give one occurrence its own radius. Save and reload the design. |
| [Session adapter](native/main.c) and [persistence](native/document.c) | Joint contributions, revision-bound observations, [selectable alternatives](SPEC.md#alternatives-and-selective-acceptance) and saved definitions |
| [CPU inspection](native/view.c) | [Shared design views and editable picks](SPEC.md#select-in-context), PNG output, [continuous pick refinement](SPEC.md#continuous-picks-and-normals), OBJ export and calibrated SVG comparison |
| [Rust library](src/lib.rs) | Typed interface over the same C geometry. Source written, Rust toolchain unavailable in the build workspace. |
| Build status | Native library and CLI compiled with warnings as errors. The C library and CLI support design editing. The Rust wrapper addresses individual spans. No runtime verification or performance claims. |

The archive contains source and build instructions. The native build uses `make` on a Unix host with a C11 compiler, libm and zlib development files. The outputs are `build/3daxiom` and `build/lib3daxiom.a`. The static library includes the viewer. Link viewer clients with `-lm -lz`. The Rust wrapper has its own `Cargo.toml` and `build.rs`. There is no general image reconstruction, curvature solver or physical simulation yet.

## Resume in a fresh session

[Neuralese](NEURALESE.md) describes the exchange. [The implementation plan](IMPLEMENTATION_PLAN.md#choosing-an-increment) explains how to choose work. [SPEC.md](SPEC.md) covers the implemented contract and [GEOMETRY.md](GEOMETRY.md) the underlying mathematics.

**First integrated interaction.** Select two points in an inspection view. With the calibrated source and mark in place, `align` can move one onto the guide while holding the other. Compare the projected wireframes, then revise the guide, the correspondence or either point. Visibility remains unknown. Inspect alternatives and adopt one property in a fresh proposal.

**Working with repeated parts.** [Pick a visible occurrence](SPEC.md#select-in-context) and use the returned handle to move it, resize its shared definition or give it a local radius. A preview identifies the affected parts before acceptance. [Attach two selected points](SPEC.md#one-way-attachments) to keep them together as either shape changes. [Fit a selected point to an image guide](SPEC.md#image-guided-assembly-fitting) by changing a shared radius or height on a connected part. [Select a model point directly from image coordinates](SPEC.md#calibrated-image-selection) without a separate inspection render. Use `design fits POINT` to discover feasible changes and `design use-fit ID` to preview each one before choosing.

**Choosing what to look at next.** When several changes fit the same guide, [compare their predictions](SPEC.md#distinguishing-fits) with `design distinguish`. It suggests another point to inspect. Use `design distinguish overlay FILE.svg SOURCE.png` to see each predicted position labelled by fit ID on the photograph. If you recognise that point in the source, `design match POINT X Y TOL_PX` records the observation. Run `design distinguish` again to compare only the fits consistent with every mark. Revise a tolerance with `design match POINT TOL_PX` or withdraw a mark with `design unmatch POINT`. All original fits remain available for preview and explicit acceptance.

Work only on `main`. Keep the live handover current. No new test cases or test runs during fundamental development unless a critical blocker can only be resolved by testing. The historical `m0/` comparison material is suspended. Conserve development credits. Build efficiently while preserving creative freedom. Keep hardware constraints and resource management out of the product design.

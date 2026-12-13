# 3daxiom

**Handover · 13 December 2026 · M1 partially implemented · Development paused to conserve credits**

3daxiom aims to make thinking about a three-dimensional object and creating it one continuous act. Neuralese is the proposed thin interface between a multimodal model and an editable spatial world.

## Two principles to carry forward

1. **Everything an intelligence can bring to understanding an object should be available to the act of creating it.** Use visual, cultural, technical and physical understanding together. Preserve the difference between evidence, inference and creative choice.
2. **Anything the intelligence can observe should potentially become something it can control directly.** The same reference should take the model from inspection to a permitted correction.

## What exists

| Area | State at handover |
|---|---|
| [C geometry core](native/axiom.c) and [public API](include/axiom.h) | One surface between two corresponding curves. One active material section with a target or displacement. Point edits preserve the section endpoints. |
| [Session adapter](native/main.c) and [persistence](native/document.c) | Line-oriented commands, revision-bound observations, proposed changes, acceptance, discard and saved definitions |
| [CPU inspection](native/view.c) | PNG views, approximate picking on visible triangles and OBJ export |
| [Rust library](src/lib.rs) | Typed interface over the same C geometry. Source written, Rust toolchain unavailable in the build workspace. |
| Build status | Native library and executable compiled at [e48a0d8](https://github.com/braindamp/3daxiom/commit/e48a0d82fa935245081a7384bfd6e323071ef2f0). No runtime verification or performance claims. |

The archive contains source and build instructions. The native build uses `make` on a Unix host with a C11 compiler, libm and zlib development files. The outputs are `build/3daxiom` and `build/lib3daxiom.a`. The Rust wrapper has its own `Cargo.toml` and `build.rs`. There is no general image reconstruction, curvature solver or physical simulation yet.

## Resume in a fresh session

Read [LIVE_HANDOVER.md](LIVE_HANDOVER.md#resume-here) first for standing instructions. [VISION.md](VISION.md#think-and-create-in-unison) explains the ambition. [NEURALESE.md](NEURALESE.md) describes the interaction. [SPEC.md](SPEC.md) covers the narrow implemented contract. [GEOMETRY.md](GEOMETRY.md) includes further derivations. [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md#first-implementation-tasks) gives the build sequence.

**Next proposed step when authorised** is to make a marked guide in a calibrated image usable as a target for an existing material point. Preserve the link from what the model sees to what it can change. Keep the current implementation and extend it.

Work only on `main`. Keep the live handover current. No new test cases or test runs during fundamental development unless a critical blocker can only be resolved by testing. The historical `m0/` comparison material is suspended. Conserve development credits. Build efficiently while preserving creative freedom. Keep hardware constraints and resource management out of the product design.

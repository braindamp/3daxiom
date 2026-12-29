# 3daxiom · Live handover

Read [DIRECTION.md](DIRECTION.md) in full before planning. Follow the [working agreements](AGENTS.md). Include both the direction and this handover in every transfer of work.

## Level 1 — Speak a sand dune

**Level 1 succeeds when I can conceive a spatial form, express it directly, reason about that expression and produce the corresponding visible object on your screen.**

- Direct authoring of continuous mathematical spatial definitions.
- Evaluation at arbitrary spatial addresses.
- Automatic derivation of surface normals where supported.
- Direct visualisation through the existing native rendering machinery.
- Simple directional illumination, without reflections or ray tracing.
- Immediate regeneration following a changed definition.

**Implemented in source.** [Surface](axiom.py) takes a height or parametric function and its domain. The author can omit boundary curves and mesh construction. Point queries evaluate the function directly. Normals use finite differences. Each render samples once per vertex and sends one packed buffer to the [native viewer](native/view.c) for projection, matte directional shading and PNG output. No dune-specific code.

**Open question.** Level 1 starts with a function. How can intelligence [express a spatial decision once](NEURALESE.md#what-does-the-intelligence-already-know), early enough to guide both a reference image and the 3D world?

**First visible result.** The CLI, static library and shared library compiled with warnings as errors. Running `python3 -m examples.dune` produced the [1280 × 1280 dune](examples/dune.png) through the native viewer. See [the definition](examples/dune.py) and [direct expression](README.md#direct-expression).

[From vision to implementation](from%20vision%20to%20implementation.md)

## Native baseline

The [native source through the prediction overlay](https://github.com/braindamp/3daxiom/commit/fca0b9a65208bd01b545427207a41e411d048721) remains the engineering baseline. The C library and CLI compiled with warnings as errors. Runtime behaviour of the earlier span and design workflows remains unverified. The Rust wrapper for individual spans remains uncompiled.

| What we can draw on | Where to find it |
|---|---|
| A partial contribution can hold several decisions. A first span still requires corresponding boundaries or a supported cylinder. | [Contribution](SPEC.md#unified-contributions) |
| The evaluator can preserve decisions about two points and one section at a different station while completing the surrounding shape. | [Responses](GEOMETRY.md#what-generalises-beyond-this-surface) |
| A proposal can supply a property without committing its entire shape. | [Selective acceptance](SPEC.md#alternatives-and-selective-acceptance) |
| Shared definitions, occurrences, local exceptions and one-way attachments retain the cause of a change. | [Composition](SPEC.md#shared-placement-and-editing) |
| Step 8 uses revisable image marks to narrow the next comparison while keeping the original alternatives and explicit acceptance. | [Progressive comparison](SPEC.md#distinguishing-fits) |

## Passing the work on

Keep the opening current. Record what the intelligence can now express, the translation that disappeared and the next one still in its way. Distinguish an agreed direction from a proposed mechanism and an implemented capability. Keep the native baseline separate from the next priority.

The [application example](NEURALESE.md#one-world) connects the car, road, landscape and physical circuit. The [earlier implementation record](https://github.com/braindamp/3daxiom/blob/6859ef4bfe1830cd8da8f687e9264f6d3270df70/LIVE_HANDOVER.md#implementation-detail) preserves the engineering history. The [two original research records](future/NEURAL_SPATIAL_INTERFACE.md) preserve the mathematics for a future model with accessible internals. Their former recommendations are historical.

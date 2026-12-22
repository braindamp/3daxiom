# 3daxiom

> **The ultimate objective is no distance between understanding and existence.**

3daxiom aims to make the maximum amount of existing frontier intelligence computationally effective through the minimum necessary communication.

**Neuralese** is the evolving connection through which intelligence can use and extend a persistent, executable understanding of a spatial world. Knowledge from different disciplines should be able to shape the same object and its behaviour simultaneously. The world should retain that knowledge as models change.

## Start here

Read [DIRECTION.md](DIRECTION.md) in full before planning, then [LIVE_HANDOVER.md](LIVE_HANDOVER.md). Together they give the settled direction and the current task. [AGENTS.md](AGENTS.md) holds the working agreements.

The native engine already supports a small family of editable surfaces, shared parts, attachments and revisable image comparisons. The [research frontier](DIRECTION.md#8-the-research-frontier) concerns how intelligence itself can originate spatial reality and introduce new executable concepts through its available interfaces.

| When you need… | Read… |
|---|---|
| The meaning of an exchange, from imagination to reuse | [Neuralese](NEURALESE.md) |
| The mathematics of observations, responses and remaining freedom | [Geometry](GEOMETRY.md) |
| The implemented operations, commands and saved definitions | [Native contract](SPEC.md) |

## How this fits the project

These milestones describe the intended capabilities. The [live handover](LIVE_HANDOVER.md) identifies the current priority.

| Milestones | What the intelligence gains |
|---|---|
| M0 · Shared meaning and M1 · Direct creation | Give partial knowledge a spatial consequence, then change one property while keeping others. |
| M2 · Visual evidence and M3 · Composition and reasoning | Use the original evidence, reuse relationships and investigate what is still open. |
| M4 · Persistent understanding | Hand the same editable world to another model. |
| M5 · Reconstruction, M6 · Engineering and M7 · Interactive worlds | Bring the [car, landscape and physical circuit](NEURALESE.md#one-world) together across reconstruction, manufacture and driving. |

The [earlier vision](https://github.com/braindamp/3daxiom/blob/6859ef4bfe1830cd8da8f687e9264f6d3270df70/VISION.md) and [full milestone history](https://github.com/braindamp/3daxiom/blob/6859ef4bfe1830cd8da8f687e9264f6d3270df70/IMPLEMENTATION_PLAN.md#milestones) remain available for historical detail.

## Native build

On Unix, `make` uses a C11 compiler, libm and zlib development files. It produces `build/3daxiom` and `build/lib3daxiom.a`. The static library includes the CPU viewer. Link viewer clients with `-lm -lz`. The [Rust wrapper](src/lib.rs) uses [build.rs](build.rs) and [Cargo.toml](Cargo.toml). See the [build record](LIVE_HANDOVER.md#native-baseline) for verification status.

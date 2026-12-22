# 3daxiom

> **The ultimate objective is no distance between understanding and existence.**

3daxiom aims to make the maximum amount of existing frontier intelligence computationally effective through the minimum necessary communication.

The intelligence supplies the understanding. Neuralese allows it to express that understanding directly as computationally executable spatial reality.

## Start here

Read [DIRECTION.md](DIRECTION.md) in full before planning, then [LIVE_HANDOVER.md](LIVE_HANDOVER.md). Together they give the settled direction and the current task. [AGENTS.md](AGENTS.md) holds the working agreements.

The native engine already supports a small family of editable surfaces, shared parts, attachments and revisable image comparisons.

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
| M4 · Persistent definitions | Hand the same editable world to another model. |
| M5 · Reconstruction, M6 · Engineering and M7 · Interactive worlds | Bring the [car, landscape and physical circuit](NEURALESE.md#one-world) together across reconstruction, manufacture and driving. |

The [earlier vision](https://github.com/braindamp/3daxiom/blob/6859ef4bfe1830cd8da8f687e9264f6d3270df70/VISION.md) and [full milestone history](https://github.com/braindamp/3daxiom/blob/6859ef4bfe1830cd8da8f687e9264f6d3270df70/IMPLEMENTATION_PLAN.md#milestones) remain available for historical detail.

## Direct expression

![First Level 1 surface rendered from the Python definition](examples/dune.png)

From the repository root, `make` and then `python3 -m examples.dune` produce
`build/dune.png`. Edit the function in [dune.py](examples/dune.py) and run
the Python command again to regenerate the view. No native rebuild is needed
when the expression changes.

[`Surface`](axiom.py) takes an ordinary function and two increasing parameter
intervals. A scalar result gives the height above the input coordinates.
A triple gives a general parametric point. Use consistent units throughout.

- `surface(u, v)` returns the point directly from the definition.
- `surface.normal(u, v)` estimates the unit normal along the cross product of
  the two parameter tangents, using finite differences at that address.
- `surface.render(path)` samples the current function and writes an orthographic
  PNG through the native viewer. Set `steps` for intervals along each axis,
  `size` for pixels per side, `azimuth` and `elevation` in degrees, `color` as
  RGB channels from 0 to 255 and `light` as the world direction towards the light.
  Shading uses normals estimated from neighbouring samples.

The Python definition remains editable independently of the display grid.
Only rendering needs the shared library.

## Native build

On Unix, `make` uses a C11 compiler, libm and zlib development files. It produces `build/3daxiom`, `build/lib3daxiom.a` and `build/lib3daxiom.so`. The static library includes the CPU viewer. Link viewer clients with `-lm -lz`. The [Rust wrapper](src/lib.rs) uses [build.rs](build.rs) and [Cargo.toml](Cargo.toml). See the [build record](LIVE_HANDOVER.md#native-baseline) for verification status.

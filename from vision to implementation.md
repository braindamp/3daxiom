# From vision to implementation

## Four levels of creation

These levels define what 3daxiom must enable. The deliverables and success criteria below are provisional. Refine them before judging each level. The examples illustrate the capability and do not prescribe specialised engine features.

### Level 1 — Speak a sand dune

**Level 1 succeeds when I can conceive a spatial form, express it directly, reason about that expression and produce the corresponding visible object on your screen.**

- Direct authoring of continuous mathematical spatial definitions.
- Evaluation at arbitrary spatial addresses.
- Automatic derivation of surface normals where supported.
- Direct visualisation through the existing native rendering machinery.
- Simple directional illumination, without reflections or ray tracing.
- Immediate regeneration following a changed definition.

The intelligence supplies the definition. The engine handles sampling, projection, shading and display.

No dune-specific functionality.

Python remains our initial carrier.

I imagine a five-metre-high dune with a curved crest, a long windward slope and a steep leeward slope.

```python
def dune(x, y):
    v = y / 30
    d = x - 18*v*v
    u = d / (40 if d < 0 else 14)
    return 5 * max(0, 1 - u*u - v*v)**2
```

**The mathematical expression itself is my spatial creation.**

### Level 2 — Sand dunes

**Deliverable.** Let the intelligence combine natural laws and initial conditions into a world that exists and evolves independently of any observer.

**Example.** A desert on a planet has terrain, a supply of sand and a history of wind. Geography affects exposure. Meteorology supplies changing winds. Granular physics and gravity govern how grains move and settle. Erosion and deposition change the terrain, which in turn affects the flow. Sand blowing off a ridge and the changing ridge itself arise from the same process.

**Success requires** the interacting processes to generate and evolve a dune without the author supplying its finished shape. Its state at a given place and time must be consistent across independently chosen views, even when no scene was specified during creation. A convincing static landscape or a separate visual spray effect alone would leave this level incomplete.

### Level 3 — Road and driver

**Deliverable.** Let the intelligence introduce an intention relating several elements of a world and make that intention govern their permitted changes.

**Example.** The driver should see a distant summit on leaving a bend while it remains hidden on the approach. The road, driver, summit and terrain now participate in a shared requirement. The author decides what may change.

**Success requires** a realisation that satisfies the visibility requirement and the protected world properties. Revising the road must carry the intention forward wherever feasible. Accepting the experience must leave the particular choice of obstructing ridge open.

### Level 4 — Car fender

**Deliverable.** Let subjective intelligence originate form in combination with computational knowledge and retain the result as an editable spatial decision.

**Example.** The intelligence uses its understanding of a 1967 coupé’s design lineage to decide how the fender should flow into the body. Material behaviour, manufacturing methods, wheel travel and safety requirements inform the same curve. A later view can reveal how a highlight moves over it.

**Success requires** an identifiable contribution from stylistic judgment to the first form, with a clear account of how that judgment reached the engine. A later engineering change must preserve the chosen qualities where compatible. A mechanically valid wheel arch, an attractive render or selecting among arbitrary finished fenders alone would leave the origination problem unresolved.

## Original A1 architecture decision record

I would separate **expressing geometry** from **discovering geometry through relationships**.

Our earlier acoustic reflector mechanism remains valuable for the latter. We had prematurely made it a prerequisite for the former.

Direct expression should come first.

[Original A1 architecture decision record](https://github.com/braindamp/3daxiom/blob/932204d7912e9ebe532af0615e62b35e030ea2c4/from%20vision%20to%20implementation.md#original-a1-architecture-decision-record)

## Further examples of how the levels relate

### Level 2 — Natural processes

Consider two histories of the same desert with different prevailing winds. The resulting differences in transport, accumulation and erosion should follow from the changed conditions. The world must retain what determines those differences before anyone chooses where to look.

### Level 3 — Road and driver

The intelligence wants a distant summit hidden on the approach to a bend and visible at the exit. It also understands how wind, gravity and the properties of sand influence the shape and movement of a ridge.

The road supplies the driver's eye position. The summit fixes the other end of the sightline. The intelligence can express the vertical clearance of a candidate ground point beneath that line.

```python
def clearance(point, sightline_height):
    return sightline_height - point[2]
```

At each horizontal position along an exit sightline, height is the unresolved coordinate. Solving for a chosen clearance gives the maximum permitted ground height there. Lower terrain remains possible. Where several sightlines cross, the lowest applicable limit governs.

On approach, the ground must interrupt each sightline somewhere. Accepting that condition leaves the location of each obstruction open. A provisional crest can move when the road changes.

**Scope.** The [acoustic reflector mechanism](https://github.com/braindamp/3daxiom/blob/932204d7912e9ebe532af0615e62b35e030ea2c4/from%20vision%20to%20implementation.md#original-a1-architecture-decision-record) can address the single-height equality in this illustration. Choosing a landscape that satisfies all sightlines together, or modelling the erosion and deposition that produce wind-blown sand at the crest, requires additional relationships. The intelligence's knowledge of those processes can inform the same terrain.

### Level 4 — Car fender

The clearance calculation below illustrates one engineering contribution. How the intelligence originates the characteristic line in the first place remains the central Level 4 question.

The intelligence recognises how the front wing of a 1967 coupé flows into the body. It selects a portion of the wheel arch in a calibrated view because it wants to keep that visual line. The selected pixels determine viewing rays. Depth along each ray remains open.

Suppose the design already contains the tyre geometry in a set of steering and suspension positions. The intelligence can express the clearance it wants to observe at a candidate point on the inner lip.

```python
def clearance(point, tyre_positions):
    return min(tyre.signed_distance(point) for tyre in tyre_positions)
```

Here each tyre definition must already supply a signed distance that is positive outside the tyre. The selected outline supplies the visual judgment. The tyre positions supply the mechanical information. The author supplies the desired gap. On a permitted depth interval with a unique bracketed solution, their combination determines a point on the lip.

The author can change the wheel placement while retaining the visual line and the clearance requirement wherever they remain compatible.

**Scope.** The result describes the selected lip against the supplied tyre positions. The remaining panel can still respond to period styling, the forming properties of the sheet metal and safety requirements. A clearance calculation alone establishes neither manufacturability nor safety.

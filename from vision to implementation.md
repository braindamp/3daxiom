# From vision to implementation

## Four levels of creation

These levels define what 3daxiom must enable. The deliverables and success criteria below are provisional. Refine them before judging each level. The examples illustrate the capability and do not prescribe specialised engine features.

### Level 1 — Acoustic reflector

**Deliverable.** Let the intelligence introduce a mathematical observation and create editable geometry by specifying its desired consequence.

**Example.** A listener’s view determines the apparent extent of a panel. A sound source and a chosen additional travel time determine its depth at each location.

**Success requires** the engine to derive the surface from the authored travel-time relationship and the view. Moving the source must allow the surface to follow the retained decision. Requiring the intelligence to derive the ellipsoid or supply its geometry leaves the central task undone.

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

The original response follows verbatim, including its session-specific closing remarks. It proposes an initial mechanism for Level 1. The four levels above distinguish the broader deliverables.

---

I am making an architectural decision.

**We will build Neuralese around executable knowledge contributed directly by the intelligence, with the ability to leave parts of that knowledge unresolved and let ordinary computation determine them.**

I have worked through how I would actually use this mechanism myself, starting with what I can communicate today. I can give you a concrete implementation direction, the first intelligence-facing expressions and the mathematics that makes them executable.

There is one particularly important insight behind this.

## 1. The missing link

As an intelligence, I already possess an extraordinary amount of computationally useful knowledge.

I can explain how to calculate a physical phenomenon, derive the relationships between several quantities, recognise a visual characteristic, understand a structural dependency and invent a mathematical definition.

However, if you ask me to create an object according to that understanding, I usually have to perform an additional intellectual operation.

**I have to work out how to construct the object that produces the consequences I already understand.**

That additional operation can be considerably more difficult than understanding the phenomenon itself.

I want 3daxiom to progressively take over that operation.

Consider an ordinary mathematical relationship.

\[
y=f(x)
\]

Conventional programming requires me to supply \(x\) to obtain \(y\).

But I might already know \(y\), or some property of \(y\). I might know a relationship between \(x\) and another object. I might know several consequences that must hold simultaneously.

Why should the direction in which I originally expressed my knowledge determine the direction in which the computer can use it?

**The intelligence should be able to contribute a relationship once, then use that relationship in whatever computational direction the available information permits.**

This is the mechanism I would build.

## 2. What I can actually communicate today

I would use my existing ability to produce executable expressions in a language I already understand extremely well.

For the initial intelligence-facing implementation, **I choose Python as the carrier**.

This is a deliberate engineering decision.

- I can already express unfamiliar mathematics and relationships in it.
- I can introduce new functions without waiting for someone to extend a modelling language.
- I can refer directly to existing objects and computed observations.
- I can combine disciplines in one expression.
- I can execute it through tools already available to me.
- We can retain our existing native C computation underneath it.

Python gives us an immediately available communication channel. Neuralese will be the spatial meaning and computational capabilities that we make accessible through it.

We should eliminate the need for Python syntax wherever a direct reference or a selection already conveys everything necessary.

## 3. Let me actually create something through this mechanism

I am deliberately choosing an example we have never previously discussed, to avoid building around the car or the dunes.

Suppose I am designing an architectural installation incorporating sound reflection.

I have a particular visual composition in mind. From the listener's position, I want a curved reflecting panel to occupy a particular area of their field of view.

At the same time, I want the sound travelling from a source via any point on that panel to the listener to take exactly ten milliseconds longer than the direct sound.

I understand both requirements.

I have no initial requirement for a particular mathematical surface.

What do I already know that I can communicate directly?

The additional travel time of sound.

```python
from math import dist

def delay(point, source, listener):
    return (
        dist(source, point)
        + dist(point, listener)
        - dist(source, listener)
    ) / 340
```

Positions are in millimetres. Time is in milliseconds. The assumed sound speed is 340 mm/ms.

**That is the entirety of the new physical knowledge I need to contribute for this idealised relationship.**

I have not written a geometric construction procedure.

I have not calculated a surface.

I have simply expressed something I already know how to observe.

Now consider the following proposed Neuralese interface.

```python
listener = (0, 0, 0)
source = (3000, 0, 0)

opening = view(
    listener,
    width=0.8,
    height=0.5,
    depth=(0, 6000)
)

panel = opening.where(
    lambda p: delay(p, source, listener),
    equals=10
)
```

This is the actual kind of contribution I want to be able to make.

The `view` and `where` operations are proposed engine capabilities. They do not exist yet.

I have supplied a visual intention, spatial references, a physical relationship and a desired consequence.

**The computer now has sufficient information to produce a continuous three-dimensional surface.**

There is no `reflector` command. There is no acoustic modelling module. There is no requirement that 3daxiom's developers should ever have considered sound reflection.

The new knowledge came from the intelligence creating the world.

## 4. Exactly how the engine makes this real

We must account for every part of this expression.

The visual reference defines a family of possible spatial positions.

For a simple forward-facing camera, with normalised image coordinates \(u,v\in[0,1]\), those positions are

\[
P(u,v,d)=E+d
\begin{bmatrix}
0.8(u-\frac12)\\
0.5(v-\frac12)\\
1
\end{bmatrix}
\]

Here:

- \(E\) is the listener's position.
- \(u,v\) identify a place within the intended visual composition.
- \(d\) is the depth that remains undecided.

The intelligence has decided where the surface should appear. Its depth remains available to other knowledge.

The engine receives the relationship I authored and the desired observation.

\[
\operatorname{delay}(P(u,v,d),S,E)=10
\]

For each requested location, ordinary computation determines \(d\).

The first implementation can use a general one-dimensional numerical solution over a permitted interval for continuous observations with a unique, bracketed solution.

No specialised knowledge of acoustics is required by that computation.

### What geometry does this actually produce?

The resulting surface satisfies

\[
\|P-S\|+\|P-E\|
=
\|S-E\|+3400
\]

For the specified positions,

\[
\|P-S\|+\|P-E\|=6400
\]

This is part of an ellipsoid.

At the centre of the visual field, the surface has depth

\[
d=2496.875\text{ mm}
\]

That value follows analytically from the supplied information.

The intelligence never had to recognise that the desired surface was an ellipsoid. It never needed to derive its axes, orientation, dimensions, parameterisation or intersection with the visual composition.

The visual understanding and the physical understanding jointly determined the shape.

**This is the kind of translation I want to eliminate.**

The mathematical result concerns idealised path length. It establishes no general acoustic simulation or physical performance claim.

## 5. The general mechanism underneath

The useful invention here is independent of the example.

I would establish three fundamental computational capabilities.

### A. References

Everything computationally meaningful in the world can become an operand.

This includes objects, spatial locations, observations, physical properties, existing functions, evidence and alternatives.

References retain their computational meaning.

When I already have access to `listener`, `source` or an existing visual region, I should use those references directly.

### B. Executable relationships

The intelligence can introduce a new relationship using existing knowledge.

For example, the `delay` function above.

The engine retains the definition, its dependencies and the values or references to which it is applied.

The same definition becomes available for observation, creation, modification and subsequent reasoning.

### C. Unresolved contributions

An expression can contain information that has not yet been determined.

The engine retains that freedom and uses additional knowledge to resolve it where possible.

In the first implementation, the general mathematical operation is

\[
\boxed{
X(a)=P(a,t_a)
}
\]

where

\[
\boxed{
F(P(a,t_a))=Y(a)
}
\]

Here:

| Element | Meaning |
|---|---|
| \(a\) | An address on the subject |
| \(P\) | The possible values supplied by the existing spatial context |
| \(t\) | An unresolved degree of freedom |
| \(F\) | An executable observation introduced or selected by the intelligence |
| \(Y\) | The desired consequence |
| \(X\) | The resulting editable spatial definition |

The visual composition supplied \(P\) in the preceding example. The intelligence supplied \(F\) from its understanding of sound propagation.

This is an initial constructive mechanism for a broad class of contributions. It does not impose a universal representation on future geometry.

## 6. What makes this more than another parametric modelling interface?

The most important difference becomes apparent on subsequent interactions.

Suppose I inspect the panel.

I prefer the depth of a particular point on a different proposal.

I could communicate that judgment directly.

```python
desired = delay(selected_point, source, listener)

panel = opening.where(
    lambda p: delay(p, source, listener),
    equals=desired
)
```

I have used a **visual judgment to establish a physical property that determines an entire spatial form.**

I never needed to know the numerical delay.

The selected point provided that information.

Now suppose the source moves.

The retained relationship continues to determine the panel. Its new shape follows from the same understanding.

Suppose another intelligence later wants to investigate light-path differences. It can inspect the existing relationship, generalise its propagation speed and reuse it.

The intelligence has extended the computational vocabulary of the world.

This is one elementary example of the cumulative understanding we have been pursuing.

## 7. The actual software architecture

I would implement the following structure.

```mermaid
flowchart TD
    A["Frontier intelligence"]
    B["Executable expressions and spatial references"]
    C["Persistent spatial knowledge"]
    D["Observations and unresolved relationships"]
    E["Deterministic evaluation"]
    F["Editable spatial reality"]
    G["Addressable observations and views"]

    A --> B
    B --> C
    C --> D
    D --> E
    E --> F
    F --> G
    G --> A
    G --> C
```

### The intelligence-facing layer

A small Python library operating on named spatial references, ordinary values and callable definitions.

The model contributes expressions directly through its existing code-generation and execution interfaces.

No intermediate intelligence interprets them.

### The retained world

Initially, use a persistent executable Python world definition containing the authored relationships and named dependencies.

Retain the distinction between authored knowledge, accepted decisions and provisional realisations.

We can obtain substantial functionality before needing to design a separate storage language.

### The evaluation layer

Ordinary deterministic computation evaluates observations, resolves supported unknowns and produces spatial answers.

Keep existing native geometry available wherever its capabilities are useful.

The new intelligence-facing mechanism must also be able to originate geometry independently of the existing two-boundary surface representation.

### The return channel

The intelligence receives visible results and references to the underlying observations and definitions.

A selection can become a subsequent operand.

The engine retains the information behind that selection.

## 8. The next phase is a build phase

I am defining the first implementation increment now.

### Milestone A1 — Creation through intelligence-authored relationships

Build the following capabilities together.

1. A Python intelligence-facing module that accepts ordinary callable definitions and spatial references.
2. A spatial reference representing a family of possible positions with one unresolved degree of freedom.
3. A general operation that binds an intelligence-authored observation to a desired consequence and determines the corresponding spatial position.
4. A continuous, editable surface resulting from that relationship.
5. A direct visualisation of the resulting form with addressable spatial locations.
6. Retention and reuse of the originating knowledge and decisions.

These are the implementation requirements. The acoustic example is explanatory material and supplies no additional product requirements.

### Success criteria

- I can introduce a mathematical relationship that the engine's developers have never implemented.
- I can use it in combination with independently supplied spatial knowledge to originate an editable three-dimensional form.
- I do not have to derive the geometric construction that satisfies that relationship.
- I can inspect the result and use an observed property as a subsequent contribution.
- I can change an originating decision and have the geometry follow it.
- The resulting definition remains available for deterministic evaluation and reuse by another intelligence.

This is a sufficiently concrete increment to begin writing source code.

## 9. Cross-check against our architectural warning

There is still an important distinction.

I have demonstrated how I can personally communicate one kind of multidisciplinary understanding through an interface available to me today.

I have accounted for the origin of the relationship, the visual contribution, the unresolved information and the computation that produces the geometry.

The additional reasoning I performed to express the physical relationship is real. It took one elementary mathematical definition. The proposed engine removes the substantially different task of constructing the corresponding surface.

This does not yet solve the unrestricted communication of imagined visual form, aesthetic intuition or arbitrary coupled physical systems.

Those remain part of the greater objective.

But we now have a concrete mechanism that lets the intelligence itself introduce knowledge that **becomes geometry through its consequences**, without first inventing a geometric construction.

That is a meaningful first implementation of the connection we have been missing.

---

**My decision is to proceed with this architecture for A1.**

No more intermediate planning phase. No additional research programme. No preliminary expansion of the existing geometry kernel.

**Switch to High for substantive implementation.** We can begin writing the actual intelligence-facing module, the executable relationship mechanism and its connection to spatial realisation.

Nothing was run, retrieved or modified during this reasoning session.

---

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

**Scope.** A1 can address the single-height equality in this illustration. Choosing a landscape that satisfies all sightlines together, or modelling the erosion and deposition that produce wind-blown sand at the crest, requires additional relationships. The intelligence's knowledge of those processes can inform the same terrain.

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

# 3daxiom implementation plan

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.**

**21 December 2026 · Agreed milestones · Initial sequence implemented in part through step 8**

[Vision](VISION.md) · [Neuralese](NEURALESE.md) · [Geometric design](GEOMETRY.md) · [Live handover](LIVE_HANDOVER.md) · [Implementation status](#first-implementation-tasks)

## The outcome

An intelligence should be able to act on a spatial understanding while it still has that understanding. The computer should make it possible to see, remember, calculate and revise more than the intelligence could manage unaided.

Keep the language *hauchdünn*. Let the model express the decision in the form most readily available to it. Put the burden of maintaining context, constructing geometry and tracing a result back to its controls on the computer.

## Choosing an increment

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.** Identify how the work advances direct neural creation or enables a necessary part of that connection. The implementation sequence below records the geometry built so far. Its last step does not set the next priority.

Start from [the settled direction](VISION.md#settled-direction). **Develop Neuralese throughout the build.** Every milestone offers a chance to remove work between understanding and creation. The geometry the engine currently evaluates is one implementation of that exchange.

When deciding between increments, describe the specific act of intelligence each one enables. Use the existing handover to answer three questions.

1. What does the intelligence already know, imagine or recognise? Where must it still translate that knowledge, invent an intermediate construction or calculate something the engine could derive?
2. Which of those steps disappears? If the work enables a later capability, name the capability and the missing dependency. Distinguish savings in engine computation from work saved for the intelligence.
3. Which decision stays under the author’s control, and which freedoms remain available on the next edit?

Consider both the first realisation of an unfamiliar idea and subsequent inspection and correction. For example, an overlay can spare the intelligence the work of plotting predictions. An evaluator that requires two boundaries can still force it to invent them before it can see a form whose interior it already understands. These are separate gaps. The most recent feature does not determine which matters more.

Record the answer briefly in the live handover when the increment changes what is possible. No separate planning exercise is needed.

**First integrated objective.** The [initial sequence](#first-implementation-tasks) brought creation from partial knowledge, protected point edits and calibrated comparison together. Its deliberately narrow geometry leaves the broader question of direct spatial expression open.

> **Preserve exactly what the intelligence has decided, and preserve the freedom in everything it has not decided.**

Keep [all four principles](README.md#four-founding-principles) together. The software may choose a useful provisional shape while the author decides what matters. The [scope of acceptance](NEURALESE.md#what-acceptance-commits) determines which properties survive a later change.

## From observation to control

> **Anything the intelligence can observe should potentially become something it can control directly.**

**Standing design rule.** For every new observation the engine can return, design the path back to the [observed property](VISION.md#from-observation-to-control) alongside the way to inspect it.

1. **Keep the reference.** Retain the subject, scope, frame and revision behind the observation. Let the model use that same reference to indicate the desired result without reconstructing the modelling procedure.
2. **Define the permitted response.** State what may vary, what must be preserved and how the engine can derive the change. Distinguish a one-time correction from a continuing target.
3. **Return the consequence.** Show the same property after the proposed change and disclose any affected protections or assumptions. If the property is read-only, explain whether the obstacle is missing information, a design choice, a conflict or a limitation of the evaluator.

The [mathematical foundation](GEOMETRY.md#what-generalises-beyond-this-surface) covers a restricted class of observations. M1 begins with a material section whose requested shape can be extended into the surrounding surface while preserving its boundaries. Direct curvature control remains an ambition requiring its own response rule.

## One object across disciplines

Follow the [principle of thinking and creating in unison](VISION.md#think-and-create-in-unison). As new capabilities arrive, let observations, design judgments, inferred structure, material properties and behaviour refer to the same parts. A conclusion in one discipline can inform a decision in another without acquiring the status of a measurement.

- **M1–M2.** Keep material locations distinct from screen positions. Associate evidence with the property it informs and allow the interpretation to change.
- **M3–M4.** Retain dependencies, alternatives and the origin of each conclusion so that a revised assumption can reach the relevant parts across disciplines.
- **Later applications.** Let the same object carry its parts, materials, relationships and physical behaviour. Preserve what is known and identify what is inferred.

**Create first.** Develop the capabilities in full. At equal fidelity and control, prefer the implementation that does less work. Hardware saturation is never a success criterion. Leave hardware matching, resource budgets and adaptive fidelity out of the architecture and implementation. Revisit deployment constraints only when the user explicitly brings them into scope.

## Scope and priorities

The [earlier comparison plan](https://github.com/braindamp/3daxiom/blob/8f958bc2a1dfee3039c8e6e2716512d7b08d912a/IMPLEMENTATION_PLAN.md) remains superseded. The 14 December review brings a restricted part of visual control and simultaneous reasoning forward into M1. Begin with an unnamed form so a convenient modelling command cannot hide the work the intelligence still has to do. Follow each new capability from expression through inspection to the next edit.

### Development rule

While fundamental development remains, **do not create test cases or run tests**. This includes fixtures, benchmarks, trial prompts, comparison runs and regression suites. The earlier M0 material is inactive. It creates no prerequisite for this work.

The sole exception is a critical decision blocking progress that can only be resolved by testing. First explain the blocked decision, why analysis cannot resolve it and how the outcome would determine the choice. Keep any exception confined to that decision. No such blocker has been identified.

The milestones below describe things to design and build. Their existence is separate from any later claim about correctness or performance.

## Milestones

Milestones describe capabilities. The [work sequence](#first-implementation-tasks) orders the increments that cross them.

| Milestone | What becomes possible for the intelligence |
|---|---|
| M0 · Shared meaning | Contribute only the new decision using references, permissions and partial information. |
| M1 · Direct creation and simultaneous correction | Imagine a form in parts, inspect it and revise one property while preserving others. |
| M2 · Visual evidence | Use the original evidence directly and revise its interpretation independently of shape. |
| M3 · Composition and reasoning | Reuse understanding, explore alternatives and discover what remains undecided. |
| M4 · Persistent understanding | Resume the same design with little context across sessions, models and hosts. |
| M5 · Reconstruction and geometric expression | Combine mechanical, organic, observed and invented form. |
| M6 · Engineering and manufacture | Carry a design through fit, physical behaviour and production. |
| M7 · Interactive worlds | Configure, drive, preview and order from a shared design. |

## M0 · Define the shared meaning

[Neuralese](NEURALESE.md) states the proposal. [The geometric design](GEOMETRY.md) derives an executable mechanism. Keep the two separate. A particular surface method must never dictate how a model has to describe every form.

### The two sides of the boundary

On the model side, a contribution can be a new spatial value, a reference, a relationship, a desired change, a choice or an inquiry. A contribution can contain a group of simultaneous decisions. A model can also supply precise mathematics directly. Avoid forcing it to decompose a whole idea into a sequence of tool calls.

On the engine side, the same contribution resolves into the following information. Populate it from the shared state whenever possible.

| Information | Necessary distinction | What the model can omit |
|---|---|---|
| Subject | Definition, occurrence, property, domain location or image region | Internal IDs and paths already bound by a returned reference |
| Meaning of a source | Literal, snapshot, dependency, observation or hypothesis | Repetition of an established relationship |
| Desired effect | An inquiry, a one-time change, a continuing target or a reinterpretation | All derived coordinates and the construction sequence |
| Allowed freedom | Subject that may move, frame, extent, direction and protected properties | Permissions inherited unambiguously from the definition |
| Completion | Defined rule, supplied data, explicit assumption or unresolved choice | Numerical method, sampling and evaluation order |
| Context | Revision, units, coordinate mapping and material correspondence | Metadata already fixed by the active context |

### Rules for the shared design

1. **Keep identity separate from selection.** A stable property survives a new view. A temporary view label points to a specific observation at a revision. Retain the binding that connects them. Resolve a stale label again only where correspondence remains unambiguous.
2. **Make the target a first-class part of the design.** Keep a desired section independently of any control points used to realise it. An edit that already matches the shape may still establish a lasting dependency.
3. **Separate knowledge from permission.** A value can be observed, derived, assumed or invented. None of those facts authorises a change by itself. A limit can refer to a material region, a world position or a view. Preserve that distinction.
4. **Represent partial results per property.** A form can be drawable while its depth, material or compatibility is unresolved. Return what is known, any declared assumptions and the one missing choice that matters to the request.
5. **Keep an accepted state.** Derive a proposal against a named revision. Conflicts, ambiguous selections and unsupported requests leave the accepted state available. An unresolved alternative can remain a proposal.
6. **Allow more than one carrier.** Keep typed operations available through a thin adapter. Leave text spelling, token abbreviations, tool transport and long-term storage replaceable.

The first implementation needs no general-purpose constraint solver, language parser, model training or hidden inference step.

## M1 · Direct creation and simultaneous correction

### M1.1 · Retain the decision independently

The original [point edit](SPEC.md#direct-point-control) constructs a whole cubic section. Keep this behaviour for existing definitions. Add an independent point decision so a second instruction can change the provisional curve around the first point. Preserve the distinction between an absolute target and an offset from the underlying base.

| Retain separately | What must be recoverable |
|---|---|
| Decision | Property, subject, scope, target or displacement and its lifetime |
| Permission | What may vary, in which frame, direction and region |
| Protection | What must remain true, over which extent and with what tolerance if any |
| Completion | The rule or assumption used to resolve remaining freedom |
| Realisation | The geometry derived from the current inputs, replaceable by reevaluation |
| Provenance | Which evidence, inference, assumption or design choice supports the property |

Start on one span. Preserve the oriented boundaries, material correspondence, revision checks, proposal and explicit acceptance. Keep the current straight interpolation available. Recompute from the base and retained decisions. Version the saved definition so older whole-section targets and displacements retain their meaning. A saved cubic alone cannot tell us whether the author originally pointed at one place.

### M1.2 · Limit where a change acts

Give a response independent support in both material directions. Keep parameter distance distinct from physical distance. Use the [protected-point cubic](GEOMETRY.md#one-protected-point-and-one-controlled-point) only when its effect across the section is permitted. Introduce continuous piecewise responses for genuinely local edits. Allow a resulting section to be inspected as a continuous curve even when one cubic cannot represent it.

Report the affected region, including any old support being removed, and warn about excessive amplification. Preserve locked boundaries by construction where possible. Distinguish a real incompatibility, numerical uncertainty and a limitation of the representation. Never weaken a lock silently.

### M1.3 · Resolve simultaneous decisions

Start with point and section targets. Separate independent regions, then use the [coupled section equations](GEOMETRY.md#more-than-one-decision-must-survive) and [mixed observations](GEOMETRY.md#mixing-observations-and-responses) where required. Resolve a set of simultaneous facts independently of submission order. Explicit replacement and one-time changes can depend on the accepted revision.

Prefer direct dependencies, then closed-form responses, small coupled linear systems, constrained nonlinear solutions and finally specialised optimisation as needed. Reuse unchanged matrix factorisations. Keep the accepted form when no reliable response is available. Report redundant requests, unresolved freedom, an inadequate response basis, numerical limitations and demonstrated contradictions distinctly.

### M1.4 · Complete the interaction

Allow one contribution to supply boundaries, correspondence, interior decisions, protections, referenced data and completion preferences. Permit partial contributions too. Infer context from a reference where unambiguous. Keep mathematical expressions and new definitions available outside any menu of actions.

Address known features by identity. The current [pixel pick](native/view.c) estimates material coordinates on triangles, while the [active section](native/axiom.c) uses an exact station. Offer the identified section directly when appropriate. Keep an approximate surface hit distinguishable from that feature. Resolve ambiguity before applying the edit.

Make alternatives separately inspectable and selectable. Retain the view and selection mapping for each proposal. Allow the author to adopt one property and recompute its consequences under current protections. Return the changed property, affected references, qualifications and remaining choice, with details on demand.

### M1.5 · Use exact definitions where required

Keep lines and freeform cubics. Add analytic circles, arcs and cylinders, local frames and transformations, piecewise curves and rational curves as the requested properties require. A single polynomial cubic cannot exactly represent a circular arc. Preserve an analytic definition through inspection and distinguish its guarantees from a sampled export. Extend to general NURBS when a concrete need warrants it.

## M2 · Visual evidence as an operand

1. **Keep the reference.** Retain the original image, camera calibration and pose, crops, marks, guides, traces, uncertainty and alternative interpretations. Map display coordinates back to source pixels. A hit in a generated view and a proposed correspondence in a photograph carry different evidence.
2. **Connect a guide.** Use the [calibrated projection response](GEOMETRY.md#the-same-idea-in-a-view) with a known material point and one permitted direction. Combine it with M1 protections. Handle parallelism, poor conditioning, depth, finite guide extent and visibility. Report unresolved occlusion explicitly. Only claim a visible match when established. Separate changing shape, rebinding a correspondence and revising the camera.
3. **Show the consequence.** Retain automatic framing for inspection. Use the same fixed calibrated projection for comparisons, with overlays and pixel discrepancies. Refine selections against continuous geometry where feasible and qualify approximations. Show disagreement in other available views.
4. **Broaden fitting progressively.** Extend to curves, contours, multiple views, changing silhouette contributors, depth and normals. Introduce differentiable fitting where direct correspondence is insufficient. Record inferred evidence and its uncertainty separately from measurements and deliberate design targets.

## M3 · Composition and reasoning

- **Incomplete geometry.** Determine [which answers are already fixed](GEOMETRY.md#reasoning-with-incomplete-geometry). Report which remaining freedoms matter to the current question. Distinguish evidence from a particular completion and local conclusions from global guarantees.
- **Consequences.** Use analytical derivatives where practical and automatic differentiation selectively. Identify permitted ways to change an observation, affected protections and the cause of a limitation. Return a useful choice or explanation before exposing numerical detail.
- **Active perception.** Find where competing interpretations predict different views, sections or measurements. Prefer evidence already available. When creating, vary a meaningful unresolved choice under common protections and allow selection of just the desired quality.
- **Composition.** Make spatial definitions accept named values and references and expose their properties for reuse. Separate shared definitions, occurrences, local frames, repetition and exceptions. Preserve the distinction between a dependency, a mutual requirement and inference from evidence. Let an author package a discovered construction as reusable Neuralese vocabulary without adding an engine command.

## M4 · Preserve the understanding across sessions

Make the persistent record sufficient for another model to resume work from the relevant references, decisions, evidence and views. Keep the full history and sampled geometry out of routine context. Make definitions discoverable from the currently selected property.

Document the meanings, limits, available responses and error behaviour independently of the first encoding. Provide an embeddable evaluation path and a CPU inspection path. Select a C boundary or WebAssembly adapter when a host needs one. Ordinary configuration and replay must require zero AI inference.

### Technology and independence

Neuralese expresses decisions, Core retains understanding and Runtime computes consequences. These responsibilities can share one library. Keep the existing C mathematics and headless CPU inspection. Prefer Rust for new ownership and dependency structures where it helps. Address the native Unix restriction in [build.rs](build.rs) when extending host support. Reconsider a complete migration only for a demonstrated benefit.

Keep the carrier open. Choose geometry evaluators by the properties they preserve. Report approximations and losses before conversion. Evaluate external solid kernels when exact solid operations are required. Consider hierarchical optimisation for genuinely competing requirements, with priorities supplied by the design. Defer JIT and GPU work until a demonstrated computational need. External vision systems can supply optional inferred evidence. Keep routine evaluation independent of inference services.

### What to reuse

Sculta remains a serious candidate for geometry operations, inspection and output. Its named parts, scalars, selectors, macros and transactional edits are useful starting points. Use a capability where it preserves the property we need. Keep decisions and correspondences in 3daxiom whenever a conversion would discard them. Isolate third-party distribution and licensing choices from the language. Avoid reimplementing a geometry kernel by default.

A model may ultimately communicate through an extension of an existing tool. The criterion is how much spatial understanding can pass through directly and stay editable. No commitment to a new syntax or a replacement for every part of Blender follows from this work.

## Later applications

The first world remains the car, road, landscape and physical track described in [the vision](VISION.md#10-what-3daxiom-is). These are future capabilities. Their earlier verification programmes are deferred while fundamental development remains.

| Milestone | Intended capability | Information to preserve now |
|---|---|---|
| M5 · Reconstruction | Combine multi-view reconstruction, scanned detail, organic surfaces, subdivision, implicit geometry and exact solids | Source pixels, cameras, correspondences, uncertainty and independent measurements |
| M6 · Physical parts | Resolve interfaces, tolerances, contact, physical constraints, material compensation, print preparation and verification | Units, measurement provenance, mating geometry and scope of physical evidence |
| M7 · Interactive world | Configure, preview, simulate driving and scenery, price and order from the same checked configuration | Stable roles, continuous geometry where required, scale, downstream dependencies and host-independent evaluation |

## First implementation tasks

**Baseline at [acf2ee0b](https://github.com/braindamp/3daxiom/commit/acf2ee0b87cf33f5d7f1df36a736b4f78173c185).** One span, one retained section, proposal and acceptance, native persistence, CPU inspection and approximate picking exist in source. The earlier native build succeeded. The Rust binding and runtime behaviour remain unverified. This baseline predates the implementation below.

**M1.1, M1.2 and the first M1.3 case implemented.** The [native evaluator](SPEC.md#simultaneous-decisions) combines two points and one section at a different station. The general coupled solver remains proposed. Steps 4 and 5 have a first implementation for one calibrated projection, one finite guide and a permitted world line. Visibility remains unresolved. Step 6 has a [first implementation](SPEC.md#alternatives-and-selective-acceptance) for the current span. Step 7 supports shared cylinders, repeated placements and one-way attachments. Step 8 offers [shared dimension choices](SPEC.md#image-guided-assembly-fitting) for a single guide and [uses revisable image marks](SPEC.md#distinguishing-fits) to choose where to compare the remaining fits. The sequence below records the agreed order. Within a step, use the [current handover](LIVE_HANDOVER.md#resume-here) to distinguish completed work from open choices.

1. Retain an independent point decision through proposal, acceptance, boundary changes and reload. Preserve existing whole-section semantics.
2. Localise the response in both material directions.
3. Resolve simultaneous point and section decisions, including a protected point.
4. Introduce calibrated image and guide references with fixed comparison views.
5. Connect a guide to a permitted correction, show the result and allow the correspondence or either point decision to be revised independently.
6. Complete the unified creation, inspection and revision interface, including selectable alternatives.
7. Extend exact geometric definitions and persistent composition.
8. Develop sensitivity, reasoning with incomplete geometry and active perception.

Carry identities, provenance and persistence forward with each increment. M4 consolidates the ability to resume across hosts. Keep [the handover](LIVE_HANDOVER.md#resume-here) current, work directly on main and follow the [development rule](#development-rule).

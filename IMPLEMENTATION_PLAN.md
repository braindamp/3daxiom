# 3daxiom implementation plan

**13 December 2026 · Revised direction · Fundamental development**

[Vision](VISION.md) · [Neuralese](NEURALESE.md) · [Geometric design](GEOMETRY.md) · [Live handover](LIVE_HANDOVER.md) · [Next work](#first-implementation-tasks)

## The outcome

An intelligence should be able to act on a spatial understanding while it still has that understanding. The computer should make it possible to see, remember, calculate and revise more than the intelligence could manage unaided.

Keep the language *hauchdünn*. Let the model express the decision in the form most readily available to it. Put the burden of maintaining context, constructing geometry and tracing a result back to its controls on the computer.

**The first capability we will build is the ability to create and change a form through the same addressable spatial properties.** The computer can show something the intelligence can then act upon. This makes the return path part of the original design.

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

## What changes now

This sequence supersedes the [earlier implementation plan](https://github.com/braindamp/3daxiom/blob/8f958bc2a1dfee3039c8e6e2716512d7b08d912a/IMPLEMENTATION_PLAN.md). M0–M4 have new meanings. The long-term applications remain.

| Earlier priority | New priority | Reason |
|---|---|---|
| Prepare a comparison and its fixtures | Define what crosses between intelligence and computer | The central question is which translation steps can disappear |
| Start with a known mechanical part | Start with the formation of an unnamed surface from partial knowledge | A named object can hide the entire design inside a convenient command |
| Return an image after building the evaluator | Return references the intelligence can immediately use to change what it sees | A picture that loses the route back to the design makes the model reconstruct context |
| Connect sight later | Carry references to views and source data from the first interaction | An image may already contain the information the author would otherwise have to transcribe |
| Add modelling operations | Add ways to express, retain and act on spatial understanding | Existing geometry code may already supply the required calculation |

### Development rule

While fundamental development remains, **do not create test cases or run tests**. This includes fixtures, benchmarks, trial prompts, comparison runs and regression suites. The earlier M0 material is inactive. It creates no prerequisite for this work.

The sole exception is a critical decision blocking progress that can only be resolved by testing. First explain the blocked decision, why analysis cannot resolve it and how the outcome would determine the choice. Keep any exception confined to that decision. No such blocker has been identified.

The milestones below describe things to design and build. Their existence is separate from any later claim about correctness or performance.

## The new sequence

| Milestone | What becomes possible for the intelligence | What we build |
|---|---|---|
| M0 · Shared understanding | Refer to something already seen or expressed, contribute only the new decision | A precise contract for references, property targets, permissions and partial information |
| M1 · Form and correction | Imagine a form in parts, see it and change a section directly | One small Rust implementation connecting definitions, geometric completion, inspection and revision |
| M2 · Sight as input | Use a location in a view or a marked image as part of a geometric instruction | Correspondences between original evidence, displayed views, material locations and permitted changes |
| M3 · Composition and choice | Retain several decisions, reuse understanding, distinguish a family from an exception, compare alternatives | Coupled properties, reusable definitions, scope and provisional alternatives |
| M4 · Make the interface usable beyond one session | Continue the same design with little context and an interchangeable carrier | Durable state, bounded discovery, host integration and a small documented model-facing interface |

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

### Decisions for the first implementation

1. **Keep identity separate from selection.** A stable property survives a new view. A temporary view label points to a specific observation at a revision. Retain the binding that connects them. Resolve a stale label again only where correspondence remains unambiguous.
2. **Make the target a first-class part of the design.** Keep a desired section independently of any control points used to realise it. An edit that already matches the shape may still establish a lasting dependency.
3. **Separate knowledge from permission.** A value can be observed, derived, assumed or invented. None of those facts authorises a change by itself. A limit can refer to a material region, a world position or a view. Preserve that distinction.
4. **Represent partial results per property.** A form can be drawable while its depth, material or compatibility is unresolved. Return what is known, any declared assumptions and the one missing choice that matters to the request.
5. **Keep an accepted state.** Derive a proposal against a named revision. Conflicts, ambiguous selections and unsupported requests leave the accepted state available. An unresolved alternative can remain a proposal.
6. **Allow more than one carrier.** Begin with typed values in Rust and one thin adapter. Leave text spelling, token abbreviations, tool transport and long-term storage replaceable.

The first implementation needs no general-purpose constraint solver, language parser, model training or hidden inference step.

## M1 · Let a form emerge and remain editable

Build one connected path through the system. Keep definitions, evaluation and inspection close enough to work in a single small library. The following are responsibilities within it.

### 1. Give geometry a persistent address

Represent a curve in a frame, its orientation and its parameter domain. Allow a curve to come from a supplied spatial definition or an existing reference. Start with directly evaluable line and cubic segments. Do not require the author of a referenced curve to provide its control points again.

Represent a surface by its definition and named properties. Give a returned section a binding to the surface, direction, station and domain convention. Its identity must survive a change in display resolution. A station in parameter space carries no automatic promise of equal physical distance.

### 2. Make partial knowledge executable

Allow two corresponding boundaries to define a span, with a named straight interpolation policy available as a first completion. Make correspondence explicit when orientation or pairing is ambiguous. Permit an interior section to arrive with the original definition or through later inspection.

Retain the base, desired section and allowed interval separately. Implement the [section response](GEOMETRY.md#making-and-changing-unfamiliar-form) as a pure function of the current definitions. Distinguish a retained target from a displacement fixed at the time of an edit. Begin with one active interior target and fixed boundaries. Expose unsupported combinations honestly.

This is the first mathematical capability underneath Neuralese. An author may use it through a reusable definition and never see the interpolation rule. It must remain possible to open that definition and replace the rule.

### 3. Make inspection part of authoring

Evaluate points and sections from the continuous definition. Generate a disposable sampled mesh and a CPU inspection view. Retain surface identity and local coordinates for visible samples. Carry the view transform and revision. A selected location can introduce a section reference without the model computing a station or identifying a triangle.

Use a simple projection and a depth buffer first. Interpolated mesh coordinates are a starting estimate for a curved surface. Report the approximation or refine it against the underlying definition. Keep rendering replaceable.

### 4. Close the interaction

Expose the same section through inspection and change. A returned reference plus a target can be enough when the definition already states how the surface may respond. Resolve scope on the computer. Return the resulting form, affected references, qualifications and any remaining decision. Keep explanation and detail available on demand.

Retain accepted definitions in a minimal versioned record. Use a small local adapter so a model can participate without generating Rust or a script for a host application. The adapter can provide a choice of available actions for a selected reference. It must also permit new definitions without first traversing a menu.

## M2 · Use the image itself

Keep a supplied image, crop, mark, trace and camera as separate referenced values. Preserve the mapping to the original pixels. A crop is a way of attending to evidence. It need not become a second source of geometric truth.

Start with an existing mark or a directly supplied guide. A candidate trace can be accepted, replaced or left ambiguous. Use known material positions from our own geometry separately from uncertain correspondences in outside images.

Implement the [restricted projection response](GEOMETRY.md#the-same-idea-in-a-view). With a calibrated camera, a known material point and one permitted direction, a guide can determine a movement. Return the consequence in the same view. Keep the distinction between changing a point, changing its correspondence and changing the camera. General silhouettes, lighting inference and unrestricted reconstruction remain open.

## M3 · Let understanding accumulate

- **Several decisions.** Keep targets simultaneous. Begin with independent regions. For overlapping section targets use the small coupled system derived in the geometric design where its conditions apply. Retain the reason for any unresolved interaction.
- **Composition.** Make spatial definitions accept named values and references, expose allowed freedom and return properties that can be used by another definition. Give the author a way to reuse a discovered construction without adding a command to the engine.
- **Structure.** Give shared definitions, occurrences, placements and local exceptions distinct identities. Preserve the intended scope of a correction. Stop an ambiguous reassignment before it changes the wrong feature.
- **Alternatives.** Keep provisional choices separate from accepted facts. Let the model inspect consequences under the same protections, refer to one result or select only one property of it. Retain its origin and dependencies.
- **Questions.** Support requests for the difference between alternatives and the properties responsible for that difference. This lets the computer help the intelligence decide what it needs to know next.

## M4 · Preserve the understanding across sessions

Make the persistent record sufficient for another model to resume work from the relevant references, decisions, evidence and views. Keep the full history and sampled geometry out of routine context. Make definitions discoverable from the currently selected property.

Document the meanings, limits, available responses and error behaviour independently of the first encoding. Provide an embeddable evaluation path and a CPU inspection path. Select a C boundary or WebAssembly adapter when a host needs one. Ordinary configuration and replay must require zero AI inference.

### What to reuse

Sculta remains a serious candidate for geometry operations, inspection and output. Its named parts, scalars, selectors, macros and transactional edits are useful starting points. Use a capability where it preserves the property we need. Keep decisions and correspondences in 3daxiom whenever a conversion would discard them. Isolate third-party distribution and licensing choices from the language. Avoid reimplementing a geometry kernel by default.

A model may ultimately communicate through an extension of an existing tool. The criterion is how much spatial understanding can pass through directly and stay editable. No commitment to a new syntax or a replacement for every part of Blender follows from this work.

## Later applications

The first world remains the car, road, landscape and physical track described in [the vision](VISION.md#10-what-3daxiom-is). These are future capabilities. Their earlier verification programmes are deferred while fundamental development remains.

| Milestone | Intended capability | Information to preserve now |
|---|---|---|
| M5 · Reconstruction | Recover and revise a form from multiple views, preserving deliberate inventions separately | Source pixels, cameras, correspondences, uncertainty and independent measurements |
| M6 · Physical parts | Carry a design through interfaces, tolerances, material compensation and production | Units, measurement provenance, mating geometry and scope of physical evidence |
| M7 · Interactive world | Configure, view, simulate and manufacture from a shared design | Stable roles, continuous geometry where required, scale, downstream dependencies and host-independent evaluation |

## First implementation tasks

**Status on 13 December 2026.** The first four items have an initial implementation, with the mathematics in C, a Rust interface and a native command adapter. The native library and CLI compiled. The Rust binding and runtime behaviour remain unverified. Item 5 is the next proposed capability. See [the handover](LIVE_HANDOVER.md#resume-here) before resuming.

1. Define the smallest Rust types spanning a source curve, a span, a section reference, a target and the allowed response. Keep material coordinates and view selections distinct. Add no parsing layer yet.
2. Implement direct evaluation of the span and the retained section target, including the distinction between a persistent target and a one-time displacement. Keep derived coefficients disposable.
3. Connect inspection to the same section reference and implement proposal, acceptance and a compact return. Add the CPU view and visible-sample mapping to give that reference a visual origin.
4. Put the thin model-facing adapter over this path. Remove any requirement to restate information already bound by a reference. Let the model supply an entire initial definition in one contribution.
5. Extend that same mechanism to a selected image guide. Keep the next addition tied to something the intelligence would otherwise have to translate or recover.

Work directly on main. Keep [the handover](LIVE_HANDOVER.md) current with each architectural change. Preserve the user's development rule throughout.

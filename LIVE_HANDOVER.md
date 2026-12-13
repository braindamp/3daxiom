# 3daxiom · Live handover

**13 December 2026 · M0 in progress · comparison rules frozen**

## Resume here

Start with [the first implementation tasks](IMPLEMENTATION_PLAN.md#first-implementation-tasks). [VISION.md](VISION.md) describes the ambition. The [implementation plan](IMPLEMENTATION_PLAN.md) defines the sequence and acceptance checks. This handover records why those decisions were made and what evidence should change them.

**The priority is the path from the person's input to a correct, editable 3D result.** The model should express its spatial decisions once. If it has recognised a relationship, it should be able to use that relationship directly. A change to one decision should cost roughly as much as expressing that change.

| Decision | Current position |
|---|---|
| Neuralese | Keep it as the working name for the executable interface. Optimise for existing models. No claim that a particular syntax matches their private representations. |
| First test | Try two expressions for the unnamed flowing form before choosing syntax. Then work through the bend example, including the later change and an independent numeric check. |
| First code | After M0, implement a small deterministic evaluator in Rust, the proposed default. Model output describes spatial decisions. Code in the runtime evaluates them. No generated Rust, Blender scripts or inference required for replay. |
| Comparison | Benchmark against direct Sculta and Blender. Check only the Sculta capabilities needed by M0. Backend adoption remains open. |
| Scope | Prove direct expression in M0–M4. Keep advanced reconstruction and physical verification possible through stable references, units and evidence. No prototype, measurements or benchmark wins yet. |

**Next action.** Use the [M0 protocol](m0/README.md) to collect unprimed descriptions, starting with the rise. The operator session knows the withheld changes. Develop the paired paper exchanges separately. Source two calibrated photo pairs before scoring visual cases. Work directly on main only.

## How we arrived here

1. **The starting problem was Blender translation.** A model sees a form, devises a construction, writes code against an API, sequences operations, inspects a result and tries to recover the decision responsible for a defect. The user wants to keep the human interaction at the level of examples and intention. The AI should be free to speak an efficient machine-oriented language underneath.
2. **The first feasibility discussion drifted towards building a comprehensive CAD engine.** It produced useful ideas about surfaces, tracks, embedding and inspection. The user brought the inquiry back to the interface. Preserve the engineering ideas as candidates that can serve the language. Building a kernel first would postpone the most important test.
3. **Direct expression is a complete first success.** An existing model creates, inspects and locally revises sophisticated, unfamiliar forms with substantially less intermediate work at matched fidelity and control. Compare the entire exchange. An efficient backend can still demand a great deal of modelling work from the AI.
4. **Enhanced capabilities are the second ambition.** Exploit relationships, fit evidence, reconstruct, compare alternatives, ask for a decisive observation and verify physical fit. Keep the path open from the start. Requiring these capabilities before a model can express a form would put the investigation in the wrong order.
5. **Understanding belongs primarily to the intelligence.** The engine need never know why wind shaped a dune. Sometimes the measured surface itself is enough. An AI can use engineering knowledge on a mounting face, its sense of proportion on the invisible rear of a car and creative freedom on the landscape. Preserve where those choices apply. An incomplete photograph should still allow a complete proposal.
6. **Sculta changes the comparison.** A smaller tool than Blender already offers declarative geometry and compact feedback. Test whether a new language preserves more of the model's spatial decisions than an existing AI-oriented tool can. If reusable definitions on an existing evaluator achieve the objective, that is a useful outcome.

## Why the interface is the experiment

We considered internal representations, communication between agents and an external language executable by ordinary code. The receiver here is a geometry evaluator. Even a very efficient exchange between two models would still require a mapping to geometry. The [LatentMAS](https://arxiv.org/abs/2511.20639) and [CacheFuse](https://arxiv.org/abs/2610.16165) approaches require access to internal model state. There is no dependency on that access in this plan.

[Proc3D](https://arxiv.org/abs/2601.12234) motivates testing editable graphs described through examples. [Set-of-Mark](https://arxiv.org/abs/2310.11441) motivates referring to identified regions in a view. Neither establishes our advantage on unfamiliar surfaces or repeated edits. The working hypothesis is that retaining a spatial decision and letting the model refer back to it saves more work than abbreviating its spelling.

Test meaning, encoding, perceptual references and feedback separately. If a capability is already available through reusable Sculta definitions, adopt that result as evidence against unnecessary implementation. Look for actual reductions in work across the whole interaction. Internal model effort remains only partially observable.

## What the language must let us investigate

The working loop is **perceive or imagine → express spatial choices → evaluate → inspect → revise**. The experience we want is *I see the join is wrong here. Show me what controls it. Change this part and keep the rest.* A simpler spelling for a command solves only a fraction of that problem.

### Four kinds of compression

The first three come from the earlier technical discussion. The fourth is a useful additional hypothesis. Test them independently where possible.

| Kind | What gets shorter | A discriminating experiment |
|---|---|---|
| Syntactic | Encoding the same instruction | Hold meaning and evaluator fixed. Compare familiar text, terse symbols and structured output, including examples, retries and later edits. |
| Geometric | Construction of repeated or complex geometry | Define a tread element once and repeat it 120 times. Charge separately for designing the element and using it again. |
| Semantic | Turning a relationship into lasting behaviour | Attach a shoulder to a bend at a specified width and keep its top flush. Change the radius. Check whether the intelligence must derive the boundaries again. |
| Perceptual | Transferring what the model sees | Let the AI point to a boundary in a photograph in one trial and transcribe it in another. Count the cost of identifying, correcting and validating the correspondence. |

A shorter expression can require more instruction or more corrections. A compact exchange can also conceal work delegated to another AI. Account for that work. Human readability is optional for the model-facing encoding. The resulting choices, effects and failures must remain inspectable.

### Where does the model have to descend?

| Level | Examples |
|---|---|
| 5 · Concept | Wheel, road, shoulder, tree |
| 4 · Structure | Hub, spoke, branch, panel, occurrence, exception |
| 3 · Relationship | Follows, connects, repeats, conforms, stays flush |
| 2 · Geometry | Profile, curve, sweep, surface, field |
| 1 · Mathematics | Dimension, frame, vector, function, transformation |
| 0 · Execution | Numerical methods, evaluation order, storage |

Record where the model first expresses a useful decision and where it has to descend to make it work. These are levels of explanation. A precise section at one join can coexist with a high-level description of the rest. The model should be able to package a successful construction into a new definition in the language, expose inputs, assumptions and checks, then let another model reuse or specialise it.

A strong test is a shape with no familiar name. If the intelligence has to specify every vertex, we have left mechanical work with the author. If it says *make a beautiful fender* and the evaluator must imagine the shape, a creative decision is still missing. Find the boundary by trying alternative expressions and asking what happens on the next edit.

## One spatial world

> All these contributions should become accessible within the same spatial representation.

A tyre clearance, a crown fitted to an image, a deliberate panel gap and a scanned dent can all govern one fender. The user wants to handle the fender as one editable thing. An engine that collects separate meshes without a way to relate these contributions would miss the objective.

### Keep three responsibilities distinct

| Responsibility | What must survive |
|---|---|
| **Neuralese** | The meaning of spatial decisions, references, inquiries and corrections. Several encodings may express the same meaning. |
| **3daxiom Core** | Persistent definitions, identities, evidence, units, frames, dependencies, alternatives and the freedom to edit particular properties. A fresh model can continue from this state. |
| **3daxiom Runtime** | Computation for geometry, measurements, inspection, simulation queries and outputs. A consumer can choose the precision it needs within the stated guarantees. |

These could fit in one library. One candidate is a typed graph of features and relationships, addressed through stable references. A textual language could compile into it. A structured model output might create the same definitions directly. Test that possibility before choosing a storage format or grammar.

**A useful distinction from the earlier work.** The model may decide that a shoulder depends on the track. Later, an observation of the shoulder may help estimate an unknown track radius. Fitting the radius from that observation need not reverse the design dependency. Keep the direction of a design decision separate from what can be inferred from it.

### Preserve the property that matters

| Property | What to use or check |
|---|---|
| Dimensions | Geometric definitions, units, measurements, uncertainty and tolerances |
| Mechanical compatibility | Mating geometry, allowed variation and physical fit tests |
| Identity | Named features, roles, shared definitions and individual occurrences |
| Behaviour | Surface and contact properties under a specified simulation model |
| Appearance | Camera, geometry, material, light, surroundings and reference views |
| Artistic intent | Chosen qualities of the reference, including deliberate departures from realism |
| Hidden detail | Explicit inference, assumption, invention or unresolved question |

A mathematical circle can supply a coarse game rim, a fine preview and an exact radius query. Changing tessellation must leave its defined radius intact. For a carving or landscape, dense acquired detail may be the best source available. Keep it even if the AI cannot explain it. Preserve an artist's deliberate perspective when that is the point of the work.

A definition can be measured, derived, inferred, assumed or invented. Keep its origin separate from permission to alter it. The artist can protect an invention. A later drawing can correct a measurement. Replacing evidence should reveal what needs rechecking. A generated view can help judge a proposal, but it supplies no independent confirmation of the original object.

### Make feedback actionable

- A reference should work in a request, a returned observation and the correction. Resolve a visible sample from our own render to the object, occurrence, feature and editable definition. Offer depth, world or surface coordinates, normal, material, curvature and dependencies when useful. Investigate lighting and reflections as possible causes too.
- A photograph begins with uncertain correspondences. Let regions, video frames, sketches, depth samples, existing geometry and measurements participate directly. Preserve the difference between copying an outline once, maintaining a dependency, solving a mutual constraint and fitting a projection.
- Let the engine report what changed, what stayed fixed, which dependants were affected and which requirement failed. A local repair should remain local. If an edit splits a feature, resolve an ambiguous reference before using it again.
- Distinguish a determined answer, several admissible answers, missing evidence, conflicting requirements and an evaluator unable to decide. Keep the last accepted state available. An unresolved thickness can leave the silhouette usable.
- Return the smallest observation that supports the next decision. A short section, labelled crop or moving highlight may beat a long report. Never hide a failed check to save tokens.

The following example uses invented values. Fit approval remains open.

```text
shoulder.right   middle width 60 → 70 mm
protected        ends, mating profile and running height unchanged
solid            closed
fit gap          +0.18 mm, allowable range still needed
print bed        exceeds by 12 mm in this orientation
possible split   148 mm along the bend, unverified
```

The next action can concern orientation, the allowable gap or a joint. There is no need to reconstruct the width decision.

## Sculta and the choice of evaluator

**README review on 13 December.** The [Sculta README](https://github.com/wrong-nebula/sculta/blob/main/README.md) was read directly. The older discussion also mentions a language-specification review. The current comparison rests on the README. Verify details against a pinned revision before making an integration decision.

| Already described in Sculta | What we still need to establish |
|---|---|
| Rust polyhedral kernel, native and WebAssembly execution, CPU previews, CLI and MCP tools | Fitness for the target hardware, embedding, reproducibility and inspection from a calibrated camera |
| Declarative pipelines, named selectors, patterns, placement, lofts, sweeps, subdivision and booleans | How much spatial intent survives a changed support, an unfamiliar organic surface or an exception to a shared definition |
| Sections, clearance, feature extraction, checks, transactional edits and incremental observations | Whether a visible discrepancy can lead back to the controlling decision across edits, sessions and changes in resolution |
| Geometry import, technical drawings, STEP, STL and 3MF output | Which exact properties and tolerances survive conversion, and which outputs use approximations |

The project's [12-task summary](https://github.com/wrong-nebula/sculta/blob/main/README.md#benchmarks) reports median code tokens of 644 for Blender and 115 for Sculta, first-attempt success of 68.8% and 81.2%, success within three attempts of 85.4% and 97.9%, and mean volumetric IoU of 0.8421 and 0.9814 respectively. These are the authors' results. They motivate a stronger comparison than Blender alone. They do not measure our full edit-and-recovery task.

**Candidate experiment.** Let 3daxiom retain the spatial decisions, translate the supported subset deterministically to Sculta, and relate the results back to those decisions. Compare against direct Sculta with equivalent reusable definitions and a conventional Blender workflow. If a library on Sculta delivers the same benefits, recognise that result. Identify a concrete lost property before deciding to build replacement geometry machinery.

Review the language specification, extension points, semantics of references after edits, supported feedback, numerical limitations, and the [declared GPL-3.0-or-later licence](https://github.com/wrong-nebula/sculta/blob/main/README.md#license) for the intended distribution arrangements. Investigate other relevant projects as well. Adoption, extension, use solely as a baseline and an independent backend remain open.

## Experiments that should shape the milestones

The first M0 design exercise is on paper. Give an existing model the freedom to express an unfamiliar form before suggesting a vocabulary. Try two ways to express the same intention. Follow each through creation, observation, correction and an unannounced edit. These examples are test proposals, not a frozen instruction set.

| Case | What to try | What would reveal a weakness |
|---|---|---|
| Unnamed flowing form | A broad rise curves left, grows steep on the inside, stays full outside, peaks late and fades into the support. Compare a crest with varying sections against a deformation of a fixed footprint. | Move the peak earlier while preserving the path, footprint and ending. Then try an overhang. Does the model need a new construction strategy? |
| Five-spoke alloy wheel | One tapered, twisted spoke design connects concentric supports. Five occurrences share it. One valve opening belongs to the first interval. | Change to seven spokes and a different rim diameter. Keep one valve, the attachment relationships and a local exception. Locate a broken highlight on one occurrence and inspect the shared join. |
| Measured Carrera shoulder | Follow a bend's outer edge at 60 mm, stay flush with the running surface and use a named, measured interface. Expose a missing definition. | Widen the middle by 10 mm. Preserve the full end regions and mating geometry. Change the bend radius, then correct the reference to the opposite side. Check limits on the printable result. |
| Unfamiliar photographed object | Preserve one characteristic irregularity. Compare direct reference to the observation with numerical transcription. Let the model complete hidden regions. | Supply a withheld oblique view or measurement. Can the model revise the inference without discarding unrelated work? |
| Transfer to another model | Package a construction and its checks as a reusable definition. Give a fresh model only the saved world and relevant definitions. | Have it use or specialise the construction on an unrelated object. Track what it must rediscover. |

For every proposed distinction, give a case that fails without it. Mark where the model calculates consequences, transcribes available data, guesses missing facts, reconstructs context or expects another intelligence to make an unexpressed creative choice. Show how a deterministic evaluator could realise each proposal and identify what remains free.

### How to judge a result

1. Set quality criteria before comparing approaches. Match evidence, prior definitions and permitted resources. Define protected properties, units and tolerances for each task. An attractive image with a broken interface fails that requirement.
2. Count the whole exchange. Record documentation and examples, model input and output, tool calls, manual arithmetic, feedback images, retries, corrections and human interventions. Keep wall time, compute and memory separate. Use observable work as evidence.
3. Check first-pass validity, dimensional and visual errors, unintended changes, and continuation in a fresh session. Separate discovery from reuse. Repeat with ChatGPT and Gemini when resources permit. A reusable answer hard-coded for one benchmark proves little.
4. Vary encoding with the meaning fixed. Vary the meaning with the evaluator fixed. Vary the feedback for the same defect. Measure which change made the task easier. Keep failures and report when comparisons are inconclusive.
5. Test locality as the world grows. Moving one transition on a shoulder should require roughly the same intelligence when that shoulder is part of a complete circuit.

**The eventual fidelity test has three parts.** Overlay both car and landscape from the source perspective, aiming for no visible discrepancy except perhaps lighting. Investigate geometry, camera, materials and illumination separately. Predict a withheld view with geometry fixed. Finally verify scale, interfaces and physical copies against independent measurements and actual fit. Preserve manufacturing adjustments separately.

When useful, ask *how different could this shape be and still fit every observation?* A frontal image can conceal a wider hub at a greater depth. Compare candidates, look for the most informative frame in the video or request the smallest decisive measurement. The AI can also proceed with a plausible completion when the difference can wait. This is an enabled workflow, never a compulsory interrogation before creation.

## Engineering ideas worth keeping

These are options recovered from the original discussion. Promote them to milestones only when a specific experiment or application requires them.

- **Roads.** A candidate continuous surface is `S(s,u) = C(s) + u L(s) + h(s,u) U(s)`. Here `s` is distance along the reference curve, `u` lateral offset, and the lateral and up directions incorporate banking. Height can add crown and local detail. Boundaries, kerbs, barriers and shoulders can depend on the same path. A simulator can query height, normal, curvature and material independently of display tessellation.
- **Bodywork.** A closed mesh may have visibly broken highlights. Compare sections, gap, tangent and curvature across joins. Try moving reflection bands or zebra stripes. Ask whether continuity of position, tangent plane or curvature is required at that particular boundary. Preserve intentional seams.
- **Mixed geometry.** Start with representations justified by a case. Curves, swept profiles, surface patches, analytic solids, meshes, subdivision, fields and acquired samples can coexist if identity, frames, evaluation, approximation and traceability remain meaningful.
- **Inspection and embedding.** Seek CPU inspection without a separate modelling package, optional external rendering via geometry buffers and browser evaluation. Perspective, orthographic, silhouette, depth, normals, feature IDs, deviation and sections have different uses. Rust is the proposed first implementation. A C-compatible interface and WebAssembly remain options for host integration.
- **Verification.** When implementation begins, introduce regression tests, dimensional checks and modelling comparisons immediately. Additional future cases include a brake disc, patterned tyre, exhaust, suspension arm, rear wing, banked corner, full circuit and complete car body. The earlier phase list was a source of examples, not an agreed build order.

## First end-to-end application and resource limits

A customer brings car photos, a dune landscape with a road and a close-up of a Carrera shoulder with real dimensions. They configure a feasible modular tabletop circuit in a browser, race its virtual counterpart, adjust shoulders, preview, price and order printed pieces. Keep the checked configuration tied to the preview, quote and order.

Track closure, module dimensions, elevation, banking, interfaces, material compensation, print-bed segmentation and fit need their own checks. A full-size virtual interpretation of a 1:32 layout needs explicit scale and adaptation rules. Free-driving and slot-car simulation may use different physical models. The same layout decision should reach the relevant uses. Sunset colour should leave the printable part untouched.

**Resource assumptions.** Target an older desktop CPU. Extra memory and GPU acceleration are optional. Use existing interactive models for authoring experiments. Assume no dedicated training budget or mandatory paid inference API.

- During development, use existing intelligence to interpret references, test the language and capture reusable knowledge.
- Once a design is defined, routine configuration, preview, simulation and printable output should use deterministic computation and **zero AI inference credits**.
- Bring intelligence back for genuinely new evidence, unfamiliar components or creative choices. Save verified definitions, controls, corrections and checks so another model can reuse them. Retain a tested connector together with the conditions under which it fits.

## Evidence to record next

| Stage | What should change this record |
|---|---|
| M0 | Which choices remain creative, which can be derived, which require a default, and where each baseline runs out of support |
| M1 | First replayable change, measured radii, independent checks and a failed edit that left the accepted model intact |
| M2–M3 | Evidence of transfer to unfamiliar form, cost of pointing to evidence and correction of a mistaken reference |
| M4 | Matched results including failures, what actually saved work and what merits inclusion in the first release |

## Record of changes

**13 December 2026 · Initial handover.** Recovered the original feasibility discussion, Carrera application, distinctions between kinds of compression and the change in priority from building a geometry kernel to testing direct expression.

**13 December 2026 · Research review.** Distinguished communication between models from a language executable by a geometric evaluator. Identified editable graphs and direct visual references as candidates. No experimental claims about our system follow from those papers.

**13 December 2026 · Implementation planning.** The user clarified that reducing the model's translation burden is the objective. Retained Neuralese as a measurable interface hypothesis. Added the [implementation plan](IMPLEMENTATION_PLAN.md), moved the bounded Sculta comparison into M0 and left the vision unchanged. No implementation has started.

**13 December 2026 · M0 protocol v1.** Supersedes the planning status above. Four author briefs, reserved variants, run sheet and hand-calculated bend radii are committed. The rise uses planar distance so the edit cannot change its own measuring frame. No candidate results yet.

**For the next editor.** Update the current state and next action first. Record dated evidence and the decision it changed. Mark superseded ideas explicitly. Keep this file sufficient for a fresh session without the original chat.

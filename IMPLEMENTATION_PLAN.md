# 3daxiom implementation plan

**13 December 2026 · Proposed milestones · Start at M0**

[Vision](VISION.md) · [Live handover](LIVE_HANDOVER.md) · [First implementation tasks](#first-implementation-tasks)

## The outcome to prove

Give an existing multimodal model a request, a reference or both. Let it express the important spatial decisions once. Ordinary code should turn those decisions into a model the AI can see, measure and revise.

**The first release succeeds when a model can produce a correct, editable shape with substantially less work than it takes through existing modelling tools.** Photographic reconstruction, racing and physical production build on that result. The first release must work on an unfamiliar form as well as a familiar mechanical part.

We will use **Neuralese** as the working name for the two-way interface. Its test is how little the model must translate, calculate, describe again and repair. We cannot inspect the model's internal representation through this workflow. We can compare alternative expressions and observe what the model can reliably achieve with them.

A model writing Rust mesh loops would still be doing the construction work. **The model writes spatial decisions. A runtime written in Rust evaluates them.** Rust is the proposed starting point for the small reference implementation. The language can also have a C consumer. No second LLM, private activations, custom training or model-specific cache is required between a valid expression and the resulting geometry.

## First demonstration

Ask for a shoulder following the outside of a measured bend. It is 60 mm wide and flush with the road. Now widen the middle by 10 mm, keeping both ends and the inner interface untouched. Substitute a bend of a different radius. Finally ask a fresh model to start the widening earlier without changing where it ends.

The interesting output is the **change** the model has to express. With a previously defined shoulder and a known bend, the exchange might look like this.

```text
create shoulder S along B.outer, width 60 mm, top flush B.running
edit S.width add 10 mm over path fraction .4 .. .6
  ease from .3 and to .8, protect S.mate and both ends
```

This is a sketch of meaning. The runtime still needs precise definitions for the section, local frame, easing rule and protected intervals. Missing attachment data leaves a useful preview possible and physical compatibility unresolved. A named shoulder definition has to be created and costed before this short expression earns any credit.

The decisive second demonstration starts with **no named object**. A broad rise curves left, grows steep on its inside, reaches its highest point late and fades into the support. Move the peak earlier while holding the footprint and the ending fixed. If the language only performs well when someone has already programmed the object, revise it before expanding the engine.

## What must get shorter

Keep two paths open. With a photograph, let the model point at the actual evidence and state what to preserve. When inventing a form, let it choose the relationships and spatial qualities directly. In both paths the runtime supplies numerical consequences and returns the smallest useful observation. Once a choice is saved, subsequent requests can refer to it.

For the bend example, the model's next message should convey only that the widening begins at 0.2 instead of 0.3. The engine already knows the bend, its frame, the plateau, the exit, the protected intervals and how to sample the result. If the model must recompute any of those to move the entry, identify the lost dependency. If the engine cannot determine the result, expose the missing choice.

**First risk to retire.** A compact interface may shift effort into deciphering instructions or correcting guesses. Keep the model's input, result and next edit together in every benchmark. A faster renderer, shorter spelling or a more elaborate library can each help, but report separately which one produced the gain.

## Delivery sequence

| Milestone | Output someone can inspect | Depends on |
|---|---|---|
| M0 · Define the comparison | Task briefs, two candidate descriptions per case, checks and baseline protocol | Start here |
| M1 · Run the shortest complete loop | One expression produces a measurable object, a view and a targeted edit | M0 |
| M2 · Express unfamiliar form and shared structure | Asymmetric rise, repeated wheel, reusable definitions and independent checks | M1 |
| M3 · Connect sight to edits | A marked image or render region becomes an operand in a correction | Stable references in M1, examples in M2 |
| M4 · Decide what earns a place in v1 | Paired trial results, a small language specification and a replayable release | M2–M3 |
| M5 · Reconstruct from evidence | One part recovered, challenged and corrected across views | M4 |
| M6 · Verify a physical product | One measured track family and a physically tested printable shoulder | M4 and real dimensions, independent of M5 |
| M7 · Carry the same design into a scene | Browser configuration, road queries and a checked path to production | M6 for physical use, M5 for reconstructed assets |

M0–M4 are the first implementation programme. M5–M7 specify the later demonstrations and the information the first release must preserve. Replan them using the evidence from M4. Do not schedule a complete CAD kernel, renderer, simulator or shop ahead of the language experiment.

## M0 · Define the comparison

**Question.** Which decisions does the model already have, and which extra decisions does a modelling interface force it to make?

1. Write four small task briefs from the cases below. Start each with the actual user request. Keep the scoring geometry, withheld changes and any withheld views outside the authoring context.
2. Before supplying a vocabulary, collect a direct description from an existing model. Compare at least two ways to make the description executable. For each, follow creation, observation, correction and one later edit on paper.
3. Identify the source of every omitted detail. It must come from an existing reference, a relationship, a supplied value, a defined default or an explicit choice left open. Flag any instruction that would quietly require another AI to finish the design.
4. Pin the versions and settings for direct Sculta and Blender scripting. Check the Sculta subset needed for the comparison, including how it identifies edited geometry and exposes inspection results. Treat packaging and distribution as a separate decision before integrating third-party code. Keep the reference evaluation independent of that decision.
5. Freeze the initial checks and comparison rules before seeing candidate results. Use hand-computed or independently generated references for numeric checks. Keep a second variant of each case for testing after the vocabulary is frozen.

| Case | Alternatives to compare | Discriminating change |
|---|---|---|
| Bend and shoulder | Copy today's offset boundary or retain an attachment to the named edge | Change the bend radius, then move only the entry of the widening |
| Unnamed rise | Vary cross-sections along a crest or deform a bounded patch | Move the peak without moving the footprint. Ask separately for an overhang to expose representational limits |
| Wheel | Place occurrences explicitly or retain one design, a repeat rule and an exception | Change five to seven spokes. Preserve one valve in the first interval and one local exception |
| Photographed object | Transcribe points or bind a marked region to a projected feature | Correct a mistaken correspondence, then check an independent view |

**Done when** each brief specifies inputs, allowed freedoms, protected properties, a failure example and an objective check or a blinded visual comparison. Demonstrate a case where two apparently identical first results behave differently under an edit. Draft the smallest vocabulary needed to explain that difference.

## M1 · Run the shortest complete loop

**Build the complete loop for one part in a small Rust workspace.** A command-line process accepts a document or a change to an existing document, validates it, evaluates the affected definitions, produces an inspection view and returns a compact result. Start with a typed record format that is easy to test. Change its spelling later without changing its meaning.

| Boundary | Minimum behaviour |
|---|---|
| Input and change | Stable feature ID, operation, typed arguments, units, referenced IDs and expected revision. Accept a complete first definition and small subsequent edits. |
| Saved model | Versioned definitions, local frames, dependencies, explicit defaults, source references and protected properties. Persist what a fresh model needs to continue. Keep generated samples disposable where their definition is available. |
| Evaluation | Resolve units and references. Reject invalid dimensions and unintended dependency cycles. Evaluate one-way relationships in dependency order. A general constraint solver can wait. |
| Result | Report the revision, changed references, failed checks with units and locations, remaining choices and a handle to the view. Provide detailed data on request. |
| Recovery | Evaluate a proposed change separately. Reject a stale revision or failed protected check without losing the last accepted model. Allow an underdetermined preview only with its assumptions and unresolved uses visible. |

A small planar example is enough. Use a horizontal circular bend, a named outer edge, a constant section and a width function of normalised distance along the arc. Derive the outer boundary in the local outward direction. Make the top match the running plane. Use a defined smooth transition between constant regions. Evaluate the analytic boundaries for measurements. Sample them separately for a top view and a mesh preview.

**First reproducible fixture.** These are synthetic inputs for software tests. Actual Carrera dimensions must come from measurements.

- A 90° bend has outer radius 300 mm. A 60 mm shoulder ends at radius 360 mm. The edited middle ends at 370 mm. With a replacement radius of 450 mm those two radii become 510 and 520 mm.
- Preserve the first and last fifths of the arc, the inner boundary and the top height. Hold added width at 10 mm from fraction 0.4 to 0.6. Use smoothstep, `3t² − 2t³`, over each transition, with local fraction `t` running from 0 to 1 in the direction of increasing width.
- For the later edit, move the start of the entry transition from 0.3 to 0.2. Keep the plateau and exit fixed. Independently check endpoints, transition midpoints, boundaries and intermediate samples. Verify constant protected intervals from the function definition as well.
- Use 0.01 mm as a proposed numeric regression tolerance for this synthetic case. It says nothing about printer accuracy. Changing preview resolution must leave the measured boundaries and IDs unchanged.

**Done when** a clean process can load, evaluate, inspect, change, reject an invalid edit and replay the accepted result offline. A change to the bend propagates to the shoulder. The author supplies no mesh indices or per-point coordinates. Record the model's first successful exchange, including the cost of the reusable definition.

## M2 · Express unfamiliar form and shared structure

Extend the working slice one missing capability at a time. Avoid a special engine command for each benchmark object.

**Form.** Try a path with a moving local frame and independent left and right profiles. Compare it with a height change on a bounded patch using the same intended shape. Define where height, width, steepness and blending are controlled. Let the model select or replace the profile. Record which details the runtime had to choose. A path frame must stay continuous through the turn.

For one synthetic test, move the maximum height from 70% to 45% of crest length. Keep its height, the boundary and the final tenth unchanged. Compare sections and a moving highlight, plus an independent numerical check of the peak and protected region. Ask for an overhang. A height field may report that it cannot represent one. Silent flattening fails the test.

**Structure.** Build a rim and hub sharing an axis. Attach one tapered spoke to both and repeat it. Refer separately to its definition, each occurrence and a local variation. Bind the valve to an interval. Check count, equal angular spacing, attachment endpoints, one valve and isolation of the exception after a radius and count change. Preserve or explicitly rebind an ambiguous occurrence when the pattern changes.

**Reuse.** Package one flow or attachment construction as a definition with typed parameters, defaults and checks. Apply it in a different context, such as a rib on a leaf. Give a fresh model access to the saved definitions and relevant views. It should be able to change a local detail without reading the authoring conversation or replacing the whole object.

**Done when** the stated freedoms are available through the same general operations in at least two domains. Show one supported local edit, one rejected change and one reusable definition authored outside the engine. Charge the cost of the new vocabulary to the experiment.

## M3 · Connect sight to edits

Start with two different sources of visual information.

- **An inspection render.** Keep a correspondence from the visible sample to the view revision, part, occurrence and controlling definition. Let the model point at one broken join, request a section and compare siblings. Return the smallest marked crop or measured discrepancy that helps. A stale selection must be revalidated.
- **A supplied image.** Start with a manually marked region, a known camera and a projected boundary. The original pixels and selection remain available to the evaluator. Let the model say whether the region is evidence, an outline to copy or a style reference. Keep an image association revisable. A silhouette alone supplies no unique depth.

Test the cost of identifying the region, including manual preparation. Compare point transcription with a direct reference on the same image. Then deliberately bind the wrong region. Can the model correct the reference without altering unrelated geometry? Where a numerical fit is needed, start with a bounded search over one known parameter. Report the residual and unresolved alternatives.

**Done when** one visual correction reaches the intended shared definition, one remains local to an occurrence, and one changes only a mistaken correspondence. Check that the selected feature survives a change in display resolution. Record the cost of the return message as well as that of the edit.

## M4 · Decide what earns a place in v1

The model's private processing is unobservable here. Measure the whole task from raw input to accepted geometry. Report the first usable result separately from the cost of getting a correct result, making the later edit and continuing in a fresh session.

### Run a small paired trial

Use the same model version, reasoning setting, task, references, allowance for examples and stopping rule within each pair. Randomise the order and use fresh contexts. Compare direct Sculta, Blender scripting and the proposed interface. Give baselines equivalent reusable definitions where possible. Record unsupported cases separately. If two approaches can use the same evaluator, do so.

Start with one debugging run per task. Exclude these from scoring. Freeze the candidate and run three fresh trials on each of the four held-out variants per approach, with an initial attempt and at most two corrections per stage. That is 36 task runs for the first model. Spread them across sessions if needed. Start manually without a paid API. Repeat the decisive pairs on a second available model before claiming transfer. Report sample sizes and failures. This pilot guides engineering choices and cannot establish general superiority.

| Change one thing | Hold fixed | What a win would justify |
|---|---|---|
| Familiar records versus terse symbols | Meaning, defaults and evaluator | An optional compact encoding |
| Construction steps versus retained spatial relationships | Shape target, equivalent definitions and backend where possible | New language semantics or a reusable library |
| Points versus references to evidence | Image, intended feature and accuracy | First-class visual references |
| Full preview versus targeted comparison | Same initial defect and permissible edits | A more useful return message |

Run these focused comparisons on the cases where the main trial leaves uncertainty. A shorter string alone cannot explain a gain in the whole task.

### Score before committing to a design

1. **Quality comes first.** Record first-pass and final success, dimensions, protected regions, visible defects, independent view error where available and unintended changes. Use blinded side-by-side judgment for shape qualities without a reliable numerical measure. A failed requirement cannot be traded for token savings.
2. **Count the work.** Log documentation, definitions, examples, requests, responses, tool outputs, image count and resolution, retries, human intervention and observable calculations or transcription. Record provider usage when available. Otherwise describe the counting method and mark missing measurements. Keep generation time, runtime, memory and inference cost separate.
3. **Check the later edit.** Count changed definitions and affected features. Test the same change in an isolated bend and in a larger scene. Report whether the extra scene forced more information into the model's context.
4. **Report cold and repeated use.** Show the cost of discovering a definition, then its cost on new instances. Include failed trials. Compare cost on paired successes alongside the success counts so a method cannot win by failing early.

**Proposed engineering threshold.** Before running the pilot, freeze a practical target of at least 25% lower median total text tokens on paired complete successes against the strongest passing baseline, or at least one fewer median correction round where corrections are needed. Require no drop in complete success count per claimed task, no increase in human intervention or hidden transfer of work into image preparation, and matched visual and numeric acceptance. Require repeatable benefit on the unfamiliar form and at least one other case for a general direct-expression claim. If tokens are unavailable, report only the measurable claim. When available, record aggregate reasoning-token usage separately. A reduction in visible output alone cannot establish that the model did less internal processing. These are decision thresholds for a small pilot, not results.

**If the result is mixed**, retain only the demonstrated benefit. A syntax win can be a new encoding. A relationship win can be a definition library. A feedback win can be an inspection tool. If direct Sculta with equivalent definitions ties the candidate, prefer reuse and identify the first property it cannot preserve before investing in new evaluation machinery. A uniquely supported task justifies a capability claim, not a speedup.

**Release contents.** Publish a versioned meaning and error specification, one working encoding, reference executor, deterministic replay fixtures, independent checks, failed examples, measured comparisons and instructions for a fresh model. Demonstrate CPU-only evaluation on the older desktop. A previously defined product must be usable without inference.

## After v1

### M5 · Reconstruct from evidence

Recover a single component with a known measurement and more than one view. Estimate or supply camera pose, projection, distortion and scale. Fit only permitted parameters. Preserve the observed material separately from the interpretation, measured dimensions, guesses and designed changes. Let the AI finish hidden areas creatively. A later observation should replace an inference locally.

Overlay the matched view at source resolution. Inspect boundaries, holes and distinctive irregularities separately from lighting. Freeze geometry and predict an independently posed view withheld from fitting. Try to produce two significantly different shapes that pass the first overlay. If depth matters, find a frame or measurement that distinguishes them. Repeat on a car panel and a dune scene before claiming generality.

**Exit evidence.** A versioned reconstruction with overlays, independent view residuals, measured errors, remaining uncertainty and a demonstrated correction. A single-view match alone supports a claim about that view.

### M6 · Verify the physical shoulder

Replace the synthetic section with a measured track module and connector. Establish units, tolerances, material and printer settings. Test end regions, interference, running height, solid closure, segmentation, bed orientation and manufacturing adjustments. Keep the recovered shape separate from the printable derivative.

**Exit evidence.** Measure a printed sample and check fit on the identified physical module. Record deviations, configuration, process and limits of compatibility. A closed file or attractive preview alone cannot establish fit. Change the configuration and show which checks must be repeated.

### M7 · Carry the design into a scene

Expose the same validated definitions to a browser and an embedded consumer. Choose the simplest working target, such as WebAssembly for browser evaluation or a narrow C interface for a native host. Provide buffers for other renderers and a standalone inspection path. Start with one banked bend, then a closed modular circuit. Derive a continuous road query for height, normal and surface properties independently of display resolution.

**Exit evidence.** A person edits a circuit, inspects it at two display resolutions, drives its virtual interpretation and obtains the checked physical configuration for a preview and printable parts. Preserve explicit scaling and adaptation between tabletop and full-size uses. Changes to lighting leave manufacturing results unchanged. A change to the bend reaches all dependent uses. Ordinary configuration and replay use zero AI inference credits. Commercial ordering follows physical validation.

## First implementation tasks

1. Create the M0 task briefs, independent checks and paired run sheet. Begin with the unnamed form on paper. Use the bend as the first executable fixture.
2. Write the two alternative exchanges for that bend. Demonstrate the different result of replacing its support. Record the input a fresh model needs to continue.
3. Confirm the baseline versions and mark unsupported operations. Select the smallest evaluator that can run the bend comparison faithfully.
4. Add a failing test for the expected radii and unchanged protected intervals, then implement the typed request, deterministic evaluation and inspection loop. Commit the reproducible example with its checks.
5. Update [the handover](LIVE_HANDOVER.md) after each decision with evidence, remaining uncertainty and the next executable task. Revisit the vision only when a finding changes the enduring objective.

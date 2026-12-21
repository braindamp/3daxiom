# 3daxiom · Live handover

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.** Carry both complete records into fresh sessions. Include the document in any handover package.

**22 December 2026 · Direct neural creation is the current focus. Native build through the prediction overlay.**

## Resume here

**Start from [the settled direction](VISION.md#settled-direction).** The ultimate objective is no distance between understanding and existence. Wherever possible, let intelligence think with the spatial representation the engine executes. This is the original purpose of Neuralese. The [four founding principles](README.md#four-founding-principles) stand. The best way to realise them remains open.

### Current position

- **Creation.** The author can contribute several facts together, retain independent point decisions and leave the engine to complete surrounding geometry. The first span still needs two corresponding boundaries or a supported cylindrical definition. An intelligence that imagines the interior form first may have to invent a construction before it can see it.
- **Inspection and correction.** Step 8 reaches [progressive comparison](SPEC.md#distinguishing-fits) and labelled predictions on the source image. The engine can suggest where to look next. The author still recognises the feature and supplies image coordinates. Better visual feedback alone does not establish that the initial act of creation became easier.
- **Build.** The native library and CLI compiled with warnings as errors through the overlay. Runtime behaviour remains unverified. Rust remains uncompiled.

**Current priority.** Establish how an intelligence can originate editable spatial state directly during inference and use it in subsequent reasoning. The [first record](PLANNING_CONTEXT.md#record-one) derives a direct spatial output and connects it to the existing span. The [second record](PLANNING_CONTEXT.md#record-two) derives a field queried through attention. Neither neural connection has been implemented. The choice of architecture remains open. Begin any recommendation from this gap. Direct image marking and further comparison tools remain deferred proposals.

### Keeping continuity

Every handover must direct the next session to read [both complete records](PLANNING_CONTEXT.md) before any planning. Preserve the original records and append later decisions separately.

Keep this opening current when handing over. Carry forward the settled direction, the work the intelligence can now omit, the translation it still has to perform and the status of the next decision. If an idea is already in the vision, identify what remains to be built. If a decision changes, record what changed and why. Preserve the difference between an idea discussed, a direction agreed and a capability implemented.

### Standing instructions

- **No resource management in the product design.** Do not shape the model around available hardware, budget computation or implement adaptive detail. The user’s request to conserve development credits applies to how we work on the project.

- Work directly on `main` in `braindamp/3daxiom`. No branching. Commit and push coherent increments and maintain this handover.
- **No test case creation or test runs while fundamental development remains.** This includes prompts for trials, fixtures, benchmarks and regression work. The sole exception is a critical blocker that can only be resolved by testing. Explain the decision and why analysis cannot resolve it before invoking that exception. No such blocker is active.
- The old `m0/` directory is historical. Leave the prior comparisons, photo collection for scoring and mathematical fixtures suspended. Do not revive earlier testing instructions from project history.
- Use Extra High for fundamental mathematics and architecture, High for substantive implementation and Medium for batched routine integration, documentation and repository work. Apply the same preference to any authorised agent assignments.
- Distinguish proposed mathematics, source implementation, successful compilation and verified runtime behaviour. None implies the next.

## Implementation detail

### Think and create in unison

Everything the intelligence knows that bears on the object should be available while forming it. History, art, engineering, materials, physical behaviour and direct perception can influence one another throughout creation. Keep one editable identity and preserve the evidence or assumption behind each property. **The software should be as efficient as possible while imposing as few limitations as possible on what intelligence can create.**

### Enduring principle · From observation to control

> **Anything the intelligence can observe should potentially become something it can control directly.**

Carry this [principle from the vision](VISION.md#from-observation-to-control) into [every new inspection capability](IMPLEMENTATION_PLAN.md#from-observation-to-control). Ask **“Can the intelligence use what it just saw to say what should change, without having to recover how it was built?”** Keep the same reference usable for the answer. Let the engine calculate the permitted consequences or identify the decision or limitation that prevents it.

The [first derivation](GEOMETRY.md#making-and-changing-unfamiliar-form) concerns a material section with a defined region of influence. The curvature example in the vision expresses the broader ambition. General curvature editing has yet to be derived or implemented.

### Preserve undecided freedom

> **Preserve exactly what the intelligence has decided, and preserve the freedom in everything it has not decided.**

**Current state.** The [native contract](SPEC.md#simultaneous-decisions) covers two material points and one whole section at a different station. A [live projection condition](SPEC.md#live-projection-condition) can govern one point while holding another. The Rust wrapper still addresses individual spans.

**M1.5 first increment.** [Circular boundaries](SPEC.md#circular-boundaries) retain a frame and signed sweep in turns. Observe either rim and use `radius HANDLE R` to propose a change. Interior profiles use chords plus analytic remainders that vanish at the endpoints. Whole-section Move freezes its original remainders. V7 stores boundary definitions and frozen terms and reads V1–V6. Full turns have a cut. Whole-section targets remain cubic-compatible. Rebuild native consumers. Rust now returns typed boundaries.

**M1.5 second increment.** A [shared cylindrical base](SPEC.md#shared-cylindrical-base) owns one arc and a signed height. The angular term contributes once at every station. Any handle on the accepted cylinder can propose radius, height or mode changes. The default allows local responses. Required mode checks retained decisions against the cylinder. V8 stores one arc for a cylinder and reads V1–V7 as independent pairs.

**M1.5 third increment.** [One-time radius fitting](SPEC.md#one-time-radius-fit) works through the existing section evaluator. `radius-response POINT [RIM]` exposes the coefficient. `fit-radius POINT [RIM]` proposes an independent or shared radius against the calibrated guide. The candidate must satisfy the retained decisions and the finite segment. No new point binding or format change.

**Periodic cylinders.** Append `periodic` to a full-turn cylinder at creation. A seam point has one identity at v = 0 or 1. Point and section releases are separate. The default ring response tapers to zero at the antipode for one decision and at the companion point for two on one ring. Local limits in descending order cross the seam. Profiles, guide fitting, picks and export follow the same topology. V9 retains it explicitly. V1–V8 keep their cuts. Periodic spans support point decisions and shared dimensions. Whole-section cubic targets and side locks remain specific to cut spans.

**M2 continuous selection.** The CLI uses `ax_pick_surface` on the rendered state. The visible triangle seeds a local solve against the continuous surface in the original orthographic camera. It returns a revision-bound handle and both screen gaps. Inconclusive solves keep the mesh estimate. Visibility remains sampled. `ax_differential` computes the material tangents. `normal HANDLE` reads their oriented unit normal. `align HANDLE normal` and `rebind HANDLE normal` take the direction once from the observed surface and retain the existing fixed world line semantics.

**Step 7 · Shared placement and editing.** [The design API](include/axiom_design.h) and [implementation](native/design.c) place accepted spans by stable ID. A material handle can read a world point, its tangents and normal, or the corresponding points across a family. Move one occurrence through its selected point, change the shared cylinder radius or height, or set and release a local radius with provenance. The preview reports ownership, masking, placement and effective shape separately. A sparse edit borrows no accepted storage. Acceptance invalidates sibling previews. [Design documents](native/document.c) embed each definition once and restore fresh observation states. Standalone V1–V9 reading remains separate.

**Step 7 · Select in context.** The [viewer](native/view.c) samples each distinct effective shape once per view, projects all placements into one frame and retains the winning occurrence and triangle at the pixel centre. `ax_pick_scene` refines against the effective local span using the inverse placement of the camera. It returns an `AxLocation`, world position and both gaps. Visibility remains sampled. `ax_occurrence_at` reads the placement and exceptions directly. The CLI now accepts `design` commands alongside the standalone span workflow. One pending design edit at a time. Accepted picks support move, pose, shared dimensions and local radius control. Preview picks support inspection only. The static library includes the viewer. Link viewer clients with zlib and libm.

**Step 7 · Attach and propagate.** `design attach CHILD PARENT` takes two accepted point handles. The [design core](native/design.c) keeps the material addresses, evaluates parents first and shares the world point at the join. A child retains its orientation. `design orient HANDLE (AXIS_XYZ)x3` changes the axes while attached. `design detach HANDLE` keeps the current placement. Previews distinguish a change of attachment, a change of shape and a consequential change of placement. Both the viewer and world queries use the same point-relative frame. `design radius-response POINT OWNER` gives the world motion per millimetre of shared cylinder radius along the attachment chain, including through local exceptions. This implements the [join coefficient](GEOMETRY.md#carry-a-dimension-through-a-join). Design V2 writes the parent ID and both material addresses in place of a derived translation. V1 designs load with free placements. Standalone span formats are unchanged.

Rebuild C clients for the added attachment count in `AxDesignInfo`. Runtime behaviour remains unverified.

**Image-guided assembly fitting.** In the C library and CLI, a design can own a world camera and a finite guide independently of each span’s local calibration. `design camera IMAGE W H Qx12` and `design guide ID X0 Y0 X1 Y1` each propose a reference edit. Accept each before picking. `design fit-radius POINT [OWNER]` uses the full world radius response, defaulting to the selected definition. The owner can be a different part. The shared solver computes the radius once, then checks the actual material point on the recomputed assembly. Only the shared radius changes. No continuing constraint is introduced. The preview reuses both projected pixels for gap reporting and SVG markers. `design project HANDLE` and `design compare FILE.svg [SOURCE.png]` show the accepted and proposed geometry through one calibration. Visibility remains unknown. Design V3 stores the reference once and reads V1 and V2 without a design camera. Standalone span formats are unchanged.

**Calibrated image selection.** `design image-pick X Y` and `design inspect image-pick X Y` use the design camera directly. Supply continuous undistorted source coordinates as in `design guide`. Pixel (i,j) has centre (i+0.5,j+0.5). [The viewer](native/view.c) solves the two ray equations on each sampled triangle before perspective division. It selects the nearest positive depth and refines the material address against the continuous surface. `ax_pick_image` returns the existing `AxScenePick`. Accepted handles support immediate editing, including `design fit-radius`. Preview handles are read-only. The CLI separates the pick discrepancy from the guide gap. The hit predicts sampled model visibility only. No image content is interpreted, no correspondence is asserted and no prior render is needed.

**Shared dimension choices.** `design fits POINT` traces a selected material point to the free root. It combines [radius and signed height responses](GEOMETRY.md#carry-a-dimension-through-a-join) by definition, solves each input separately and checks the actual proposed assembly against the finite guide. Each alternative reports the dimension, value change, projected hit and affected shape and placement counts. `design use-fit ID` switches between prepared previews. Only `design accept` changes the design. Acceptance or discard clears the list. The C list returned by `ax_design_fits` owns its edits until `ax_free_fits`. Explicit `design fit-height POINT [OWNER]` and `design height-response POINT OWNER` complement the radius commands.

**Step 8 · Progressive fit comparison.** `design match POINT X Y TOL_PX` records one revisable observation per accepted material address in the prepared fit list. `design distinguish` ranks only fits consistent with all current marks. Automatic sampling skips observed addresses. Explicit handles can revisit them. The original fit IDs and previews remain available. Neither a sole compatible fit nor an empty set changes geometry.

Use `design match POINT TOL_PX` to change only the tolerance, `design rebind-match POINT NEW_POINT` to move the correspondence or `design unmatch POINT` to withdraw it. The [C design API](include/axiom_design.h) keeps predictions and disagreement counts in transient `AxFitEvidence`. Clearing the fits releases the evidence. The author still identifies the image feature. Visibility remains unknown.

**Step 8 · See the predicted difference.** Append `overlay FILE.svg [SOURCE.png]` to `design distinguish` with or without candidate points. The viewer draws the compatible fits at the pixels returned by the search and labels them by original ID. The reply gives the accepted point handle for `design match`. A supplied PNG stays at its calibrated dimensions. Omitting it gives a transparent overlay. The author still decides whether the feature is present and where it appears.

**M1.4 interaction.** A partial [draft](SPEC.md#cli-draft) can become a single proposal. Compare [alternatives](SPEC.md#alternatives-and-selective-acceptance), inspect a particular rendering and adopt one property for a fresh preview under the accepted protections. A preview is neither a persistent identity nor independent evidence. Drafts and alternatives remain transient. Selective adoption needs an existing accepted base. Rust source is updated but uncompiled.

**First integrated objective.** Supply the external image ID, dimensions, projection matrix and finite guide. Two inspection handles can express `align` with `holding` on one revision. `project` and `compare` show the geometric consequence under the fixed camera. After acceptance, revise either decision via `active`, correct the guide or change the correspondence with `rebind`. The user still supplies calibration, correspondence and permitted direction. The comparison is a wireframe with unknown visibility. The caller retains the original image.

**Toolchain context.** The original native build used GCC in a workspace without Rust. The Windows workspace inspected on 14 December has stable Rust and Visual Studio C build tools. The bundled [Rust build script](build.rs) still requires a native Unix target. No Windows build was attempted. Tool availability alone does not warrant a rewrite.

## The user's clarification

The language should be *hauchdünn*. The user wants as little distance as possible between how a model interprets an image or imagines a shape and what it can communicate to the computer. Its thinking should be enhanced. The system can supply exact spatial memory, access to the original evidence, computed consequences and new views that let the model recognise something it could not yet articulate.

Do not turn this into a contest to invent the fewest characters or the smallest set of geometric primitives. Do not assume access to private model activations. The author should be free to express a relationship, point to existing information, choose among proposals or supply an exact mathematical definition. Keep the computer responsible for the context and numerical consequences.

## Decisions and open questions

| Decision | Why | What remains open |
|---|---|---|
| An observation can become a control | A model that sees the desired difference need not reconstruct the build procedure | Which properties admit a well-defined response under the granted freedom |
| Partial knowledge can create a form | The model can state several facts about an imagined shape before any geometry exists | Which completion rule the designer is willing to inherit |
| Preserve undecided freedom | Accepting a point need not fix a whole section | How to expose the effect of replacing a provisional completion without requiring the author to inspect every coefficient |
| Retain targets separately from derived shape | A fixed target and a fixed displacement respond differently when the base changes | Where the active context unambiguously supplies the intended behaviour |
| Let references carry context | A short selection can denote a curve, occurrence or region without retransmitting it | How much visual guidance each model needs and how to expose alternatives |
| Start with a surface between corresponding curves | It admits a direct section response with exact boundary behaviour in the mathematical model | Surface quality, preservation of extra constraints and combinations beyond one target |
| Make a view an input | The camera and a permitted direction can turn a correspondence into a spatial movement | Occlusion, changing silhouettes and genuinely ambiguous evidence |
| Leave syntax and backend open | A language extension or reusable library may supply the benefit | What can be retained through a particular evaluator |

The first geometric choice is deliberately narrow. The author never has to turn an arbitrary shape into sections just because the first evaluator supports them. If a form cannot be expressed through a supported response, keep the unsupported intention visible. Return to the model's original understanding before adding further machinery.

## How we arrived here

The original problem was the translation imposed on a model using Blender. Building a replacement CAD system would still leave that burden if the model had to devise the entire construction. Sculta provides an important alternative because it already offers concise declarative modelling and inspection. 3daxiom may need very little new geometry code for some operations.

The earlier planning effort focused on how to demonstrate an advantage. The user observed that computing synthetic radii and preparing comparisons was consuming time before the native interaction existed. The priority has changed. First design and implement the ability to express, see and revise a form with minimal additional reasoning. Evaluation is deferred.

One isolated description pass took place before the freeze. Its author supplied a profile choice, derived several values that the engine could compute and explicitly identified missing photographic evidence. It did not establish that any interface was faster. The later exploratory fixtures and probes were never pushed. Do not carry them into the new design.

Earlier research distinguished communication between models from a language executable by ordinary geometry code. [Proc3D](https://arxiv.org/abs/2601.12234) and [Set-of-Mark](https://arxiv.org/abs/2310.11441) provided background on editable descriptions and visual references. No assumption of latent-state access, dedicated training or a second inference step is required. The [earlier handover](https://github.com/braindamp/3daxiom/blob/8f958bc2a1dfee3039c8e6e2716512d7b08d912a/LIVE_HANDOVER.md) retains the full discussion and historical research notes.

## Sculta and architectural independence

The earlier source review used [Sculta 0.4.6 at e6abfe4](https://github.com/wrong-nebula/sculta/tree/e6abfe4393e367d77213e9663e30d0542ac92b38). Its [language](https://github.com/wrong-nebula/sculta/blob/e6abfe4393e367d77213e9663e30d0542ac92b38/docs/reference/language-and-formats.md) and [inspection interfaces](https://github.com/wrong-nebula/sculta/blob/e6abfe4393e367d77213e9663e30d0542ac92b38/docs/reference/apis.md) cover named geometry, macros, selectors, patterns, sections and transactions. The [scene code](https://github.com/wrong-nebula/sculta/blob/e6abfe4393e367d77213e9663e30d0542ac92b38/crates/sculta-core/src/scene.rs) stores parts and scalars. A name alone does not establish a persistent geometric correspondence across re-evaluation.

Use existing capabilities where they preserve the relevant property. Keep the ability to replace the evaluator, and address licensing and distribution separately before incorporating code. No Sculta execution or benchmark outcome underlies the present design.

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

**Design direction and inference.** The model may decide that a shoulder depends on the track. Later, an observation of the shoulder may help estimate an unknown track radius. Fitting the radius from that observation need not reverse the design dependency. Keep the direction of a design decision separate from what can be inferred from it.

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

## First end-to-end application

A customer brings car photos, a dune landscape with a road and a close-up of a Carrera shoulder with real dimensions. They configure a feasible modular tabletop circuit in a browser, race its virtual counterpart, adjust shoulders, preview, price and order printed pieces. Keep the checked configuration tied to the preview, quote and order.

Track closure, module dimensions, elevation, banking, interfaces, material compensation, print-bed segmentation and fit need their own checks. A full-size virtual interpretation of a 1:32 layout needs explicit scale and adaptation rules. Free-driving and slot-car simulation may use different physical models. The same layout decision should reach the relevant uses. Sunset colour should leave the printable part untouched.

- During development, use existing intelligence to interpret references, develop the language and capture reusable knowledge.
- Once a design is defined, routine configuration, preview, simulation and printable output should use deterministic computation and **zero AI inference credits**.
- Bring intelligence back for genuinely new evidence, unfamiliar components or creative choices. Save verified definitions, controls, corrections and checks so another model can reuse them. Retain a tested connector together with the conditions under which it fits.

## Record of changes

**21 December 2026 · Continuity of direction.** The original objective was restated as a discovery after several increments on inspection. The [vision](VISION.md#settled-direction) now identifies the settled direction explicitly. Future handovers should carry the remaining burden of first creation alongside progress on feedback. The four principles and milestone sequence are unchanged.

**13 December 2026 · Initial handover.** Recovered the original feasibility discussion, Carrera application, distinctions between kinds of compression and the change in priority from building a geometry kernel to testing direct expression.

**13 December 2026 · Research review.** Distinguished communication between models from a language executable by a geometric evaluator. Identified editable graphs and direct visual references as candidates. No experimental claims about our system follow from those papers.

**13 December 2026 · Implementation planning.** The user clarified that reducing the model's translation burden is the objective. Retained Neuralese as a measurable interface hypothesis. Added the [implementation plan](IMPLEMENTATION_PLAN.md), moved the bounded Sculta comparison into M0 and left the vision unchanged. No implementation has started.

**13 December 2026 · M0 protocol v1.** Historical milestone, now deferred. Four author briefs, reserved variants, run sheet and hand-calculated bend radii are committed. The rise uses planar distance so the edit cannot change its own measuring frame. No candidate results yet.

**13 December 2026 · Native interface first.** The user suspended test creation and execution during fundamental development and clarified the purpose of the thin language. Replaced the earlier M0–M4 sequence. Added the model-facing [proposal](NEURALESE.md) and separate [mathematical design](GEOMETRY.md). The enduring vision is unchanged.

**13 December 2026 · From observation to control.** The user elevated this idea to an enduring design principle. It now guides the vision, the implementation plan and the starting point for future sessions.

**13 December 2026 · First implementation.** [The C core](native/axiom.c) owns the continuous surface mathematics and proposal rules. [The Rust library](src/lib.rs) gives callers typed sessions and observations over the same implementation. With one active section, a model can request a target curve or position a point while keeping both endpoints. A versioned data file retains the accepted definition. Native compilation establishes buildability only. Multi-section control, general curvature editing and live links between separate spans remain open.

**13 December 2026 · First native build.** `make` builds `build/3daxiom` and `build/lib3daxiom.a` with C11, libm and zlib. The [command adapter](native/main.c) accepts line-oriented input and exposes command signatures via `--help`. It connects PNG inspection and approximate pixel picks to the continuous surface, previews pending changes, exports OBJ and saves or loads accepted definitions. One span and one active section are supported. No product or tests were run. Rust compilation remains outstanding.

**13 December 2026 · Handover and course clarification.** Added the principle of thinking and creating in unison to the vision, its implications to the plan and an entry point in the repository README. Development remains paused.

**13 December 2026 · Create first.** Hardware may eventually be the remaining limit. Reaching it is never an objective. Avoid wasted computation and preserve creative freedom. This supersedes earlier hardware targets and the instruction to select detail by compute budget.

**14 December 2026 · Architecture review and roadmap.** Reconciled the two research reports with the source at [acf2ee0b](https://github.com/braindamp/3daxiom/commit/acf2ee0b87cf33f5d7f1df36a736b4f78173c185). Added the [fourth principle](VISION.md#preserve-undecided-freedom), independent retained decisions, local and coupled responses, and reasoning about incomplete geometry. Brought a restricted M2 image interaction into the first integrated objective. Keep the existing implementation and defer backend and solver commitments until needed. External comparisons remain unverified. No new development, tests or changes to the historical M0 material.

**14 December 2026 · M1.1.** A model can hold an observation with `keep-point`, revise it through `active` and inspect the assumed equal-inner completion. Move keeps the point offset from the underlying span. The v2 document carries the decision, permissions, origin and completion. V1 curves and the `ax_through` operation keep whole-section meaning. A second property still needs simultaneous resolution.

**14 December 2026 · M1.2.** Localise a response in both material directions. `complete` changes the completion while retaining the decision and origin. Continuous profiles support direct inspection, sampling, PNG and OBJ. A single-cubic read can decline a piecewise section. Document v3 reads v1 and v2. The CLI reports both extents and amplification.

**14 December 2026 · First M1.3 increment.** Append `holding HANDLE` to a point edit to propose both decisions from one revision. Reacquire either by material identity, revise its value or completion and release it independently. The [direct response](GEOMETRY.md#reducing-the-first-simultaneous-system-to-direct-evaluation) can shorten supports or change the provisional cubic to protect another decision. V4 reads all three earlier formats. Overlapping point and section commitments at the same station, multiple sections and general coupled solves remain open.

**14 December 2026 · Fixed comparison.** V5 records an external image ID, dimensions, projection and optional guide. The CLI projects a point and compares wireframes under the same calibration, optionally embedding a supplied PNG. Image interpretation, calibration and source selection remain external.

**14 December 2026 · Live guide.** The retained world line and finite guide determine a projected position. Rebinding removes the previous response before deriving the new anchor. V6 retains the line and reads V1–V5. A projection condition can be replaced by a position or displacement snapshot. No inference of depth or visibility.

**15 December 2026 · M1.4 identity and contributions.** A proposal has a transient state distinct from the revision it proposes. Handles expire even when accepting the observed preview. A [typed contribution](SPEC.md#unified-contributions) can combine boundaries, a side lock, reference, section and independent points. The existing document stores the accepted definition only. Native compilation succeeded, Rust and runtime remain unverified.

**15 December 2026 · Selective acceptance.** The CLI keeps proposal-specific views and pick maps. A selection can transfer a position, displacement, cubic section, response rule or retained decision. Guide dependencies and wider permissions require explicit handling. Native library and CLI rebuilt with warnings as errors. No test cases or runs.

**15 December 2026 · M1.5 mathematical decision.** The [section derivation](GEOMETRY.md#keep-the-response-mathematics) retains analytic arcs alongside existing polynomial and local responses. The [radius derivation](GEOMETRY.md#from-an-image-mark-to-a-shared-radius) shows when one mark can determine a shared dimension under retained decisions. Both are design work only. Source remains at [a609707](https://github.com/braindamp/3daxiom/commit/a609707d5def3a4deb05fac6458ccec00bc5a882). No compilation, builds or tests in this pass.

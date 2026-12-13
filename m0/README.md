# M0 comparison protocol · revision 1

13 December 2026. Freeze these rules before candidate execution. Amend by recording a new revision and restarting affected pairs. All dimensions below are synthetic unless measured evidence is provided. See [the plan](../IMPLEMENTATION_PLAN.md#m4--decide-what-earns-a-place-in-v1) for the pilot.

## Isolation

Give a fresh model only the [rise](briefs/rise.md), [bend](briefs/bend.md), [wheel](briefs/wheel.md) or [photograph](briefs/photo.md) brief and its supplied evidence. No project history, repository access, examples or tool descriptions yet. Ask “Describe the shape as directly as you can. What remains your choice?” Save the literal reply, model, date and reasoning level before introducing vocabulary. Keep this discovery separate from scored runs. An operator who knows these tests cannot supply blind data.

The operator keeps this file, exchanges, oracles and future stages out of context. Release one request at a time after recording the prior result. For continuation open a fresh context with only the saved design, relevant definitions, evidence, views and new request. Record everything sent. Directory separation alone does not enforce isolation.

## Operator cards

Compare world measurements in mm, angles in degrees, tolerance 0.01 in each unless specified. Check the continuous definition where available. Sample 1000 equal intervals including endpoints plus exact breaks and extrema. Record a sampled result separately if no continuous guarantee exists. Never infer exactness from preview vertices.

### Rise

Measure fraction along the planar arc, independent of surface height. Require unique peak within 0.001 fraction, correct height and footprint, horizontal tangent planes at the base and continuous tangent plane at crest. At peak station compare half-height distances from crest. Outside must exceed inside. Blind two reviewers to approach and randomise view order for fullness and smoothness under a moving light. Both must accept both traits. Disagreement is inconclusive.

Ask for the outside midpoint of the peak section to be at 65% of peak height while keeping the inside and crest fixed. Then move the peak to 45% keeping its height and section, footprint, planar path and **every point** from 90% onward fixed. Compare saved tail in world coordinates including interior sections. Global rescaling of the whole length can move that tail. Separately request a folded lip giving two different heights at one plan point. Record explicit inability as unsupported, silent flattening as failure. This probe is outside the mandatory score.

### Bend

Check radius 360 throughout. Request 10 extra in the middle, smooth cubic transitions from .3 to .4 and .6 to .8 with horizontal end slopes, plateau between. Protect both end fifths, inner edge and height. Replace B radius with 450, keeping widths in the moving frame. In a fresh context move only entry start to .2. Check the [independent table](bend.csv), whole constant regions and unchanged exit. Reject .19 as a separate probe and recheck accepted state. A copied boundary remaining at 370 in the middle after substitution fails. No physical fit claim.

### Wheel

Measure five axes at multiples of 72°, attachment radii at both centre-line endpoints, section widths normal to the axis in the twisted frame, signed twist, one real bore at 36° and exactly one marked occurrence. Ask to reduce shared twist to 9° without spreading the stripe. Then request seven spokes and rim support at 115 mm. Expect multiples of 360/7°, bore at 180/7°, same marked +X spoke, fixed hub and widths. Verify through opening by radial section and material on either side. An additional old hole fails. For ambiguous identity ask for an explicit rebind before accepting.

### Photograph

Blocked until a physical pair is available. Register original file hashes, two calibrated poses and distortion, independent scale, at least three non-collinear measured mounts, two plausibly confusable regions and independently traced visible edges including notch in both views. Freeze masks and visibility before authoring. Withhold second view and both traces. Supply identical front pixels and marks to both methods. Start the correction trial with the distractor assigned. Reveal which mark is the physical edge, request reassociation, then freeze geometry and predict the oblique view. Verify only the association and its dependants changed. Protect mount positions to supplied measurement uncertainty.

At native resolution sample visible edge polylines at one-pixel spacing. In each direction measure point-to-nearest-segment distances. Require the larger directional 95th percentile ≤2 px and maximum ≤4 px separately for whole edge and notch in each view. Empty predictions fail. Record single-view and prediction outcomes separately. A poor depth guess can pass the first and fail the second. No generated reference counts as independent evidence.

## Reserved variants

After vocabulary freeze use these substitutions in otherwise identical cards, disclosing only initial data at creation. Keep all other checks. These are held out from authors, known to operators.

| Case | Initial change | Later change |
|---|---|---|
| Rise | Right turn, radius 120, peak .65 at 24 mm, mirror widths | Peak .50, same protected tail |
| Bend | 60° arc, R=250, width 45 | Add 8, swap to R=380, move entry to .25. Final base and plateau radii 425 and 433 |
| Wheel | Four spokes, rim 90, start +Y | Nine at 125, valve 110° from +X, stripe +Y |
| Photo | Different object with a chipped corner, same acquisition rules | Correct a painted-line match, predict opposite oblique |

## Paired run sheet

Copy [runs.csv](runs.csv) per experiment. One row per attempt, include links to raw exchange and saved revisions. Use NA for missing counts. Log provider counts or one pinned tokenizer on all visible text including tool schemas and results. Count each transmitted item once per transmission. Separate image preparation, reasoning usage, execution and human time. Record discovery and reuse separately.

Exclude one debug run per task per approach. Freeze versions. Within each case and repeat randomise approach order and log the seed. Same model revision, reasoning, evidence, documentation allowance, equivalent reusable definitions and CPU budget across approaches. Use fresh contexts. Run three repeats per reserved case per approach (36 total). One attempt plus at most two repairs per stage. Stop at an unmet mandatory check. Log failure, unavailable input, unsupported capability and evaluator uncertainty distinctly. No skipped case counts as success.

Require all mandatory checks including continuation. Compare complete success counts and costs on paired complete successes. Per case use the passing baseline with most complete successes, then lowest median total text, then fewest repairs. Require at least 25% reduction in median total text or one fewer median repair round when needed, with no loss of success count, quality or added human or image preparation work. No token claim with missing counts. Require rise and another case for general benefit. Repeat decisive pairs on another model before claiming transfer. Also repeat entry change with 100 unrelated bends and compare context growth.

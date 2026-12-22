# 3daxiom · Native contract

This reference describes the existing span and design interfaces. See the [native baseline](LIVE_HANDOVER.md#native-baseline) for build status and [DIRECTION.md](DIRECTION.md) for what we are working towards.

An editable span has its own frame. A design can place the same span in several locations. One identification of a material section serves inspection, creation of a target and revision of that target. The author never has to identify a mesh element.

## What an observation names

A span owns a nonzero 64-bit identity and a positive revision. Each oriented boundary A and B can be a line, cubic Bézier or framed circular arc. Positions and radii use millimetres. The input supplies correspondence through the order and parameterisation of the two curves. The engine does not infer a better pairing.

The coordinate u goes from A to B. The coordinate v runs along both curves. Both range from zero to one. A section is the **material curve at fixed u**. A point adds v. Neither coordinate denotes physical distance, a stationary cutting plane or a screen position. A reference records identity, revision, u and the transient state of its observation. Each creation, proposal, acceptance and reload receives a distinct state. Sibling previews can have the same revision. Their handles are read-only and cannot address one another or a later accepted span. Only a reference to the current accepted state can initiate an edit.

## Circular boundaries

`arc NAME CX CY CZ R NX NY NZ HX HY HZ TURNS` supplies the centre, positive radius, plane normal, start direction hint and signed sweep. Project the hint into the plane and normalise it to e. With unit normal n the second axis is n × e. Reject zero or ill-conditioned directions. The angle at v is 2π × TURNS × v. Allow 0 < |TURNS| ≤ 1. A full turn shares one endpoint value with two material sides at the cut. A full turn alone implies no periodic constraint.

Use the name with `span` or `boundaries`, including in drafts. A boundary observation at u = 0 or 1 reports its frame, sweep, radius, length and curvature magnitude. `radius HANDLE R` proposes a new radius for that one observed arc. It preserves angular correspondence, reapplies active decisions and checks side locks. Equal radii on independent boundaries remain independent. Whole-section targets still require a line or cubic.

In C supply `AxContribution.forms` alongside the boundary pair. Zero selects the existing cubic, AX_LINE uses the two end controls, and `ax_arc` constructs an AX_ARC form that supersedes the corresponding controls. `ax_radius` takes the observed boundary section. In Rust use `Contribution::definitions`, `CircularArc::new` and `Session::radius`. `Span::boundaries` now returns two typed `Boundary` values.

The polynomial component of an arc is its endpoint chord. Each additional `bend` with positive frequency t turns and vector coefficients A and B contributes

    A [(cos(ωv) − 1) − v(cos(ω) − 1)] + B [sin(ωv) − v sin(ω)],   ω = 2πt.

The sign of the sweep is carried by B. This is the [analytic section law](GEOMETRY.md#keep-the-response-mathematics) with the linear part grouped into the cubic. Both endpoints vanish in each bend. A whole-section Move freezes the negative weighted bends of its original base along with its polynomial displacement. Keep derives them from the current boundaries. The same point rules apply to the complete function.

## Shared cylindrical base

`cylinder ID ARC H [base|required] [locked|free|periodic]` creates a span from one named arc and a nonzero signed height in millimetres. Use `cylinder ARC H [base|required]` in a draft or to propose a replacement base. The first rim fixes the origin, normal, radius, start direction and signed sweep. Each base section is that arc translated by uH along its normal. Partial sweeps and cut full turns use the same law. Only explicit creation of a shared definition links the rims.

Any current point or section handle on a cylinder addresses its dimensions. `radius HANDLE R` changes the shared radius of both rims. `height HANDLE H` moves the opposite rim while keeping the first fixed. Proposals and observations report the shared scope and base dimensions. These dimensions can differ from measurements on a locally deformed section.

- `base` is the default. Keep, Move and guide responses apply to the cylindrical base.
- `required` preserves the cylindrical result. The current evaluator admits points with zero residual and a zero whole-section displacement. A change that would need a deformation returns AX_CYLINDRICAL. This includes a dimension edit that conflicts with a retained position.
- `cylinder-mode HANDLE base|required` proposes a change of requirement with all current decisions in place. Explicitly relax a required cylinder before replacing it with independent boundaries.

In C set `AxContribution.boundaries` to 1, set `forms[0]` to the defining arc and supply `cylinder.height` and `cylinder.mode`. Leave the second form zero. Read the derived rims with `ax_boundary_form`. Rust exposes `Contribution::cylinder` and `Span::cylinder`. Reusing two boundary snapshots as a pair creates independent owners.

## Periodic cylinder editing

Append `periodic` to a full-turn cylinder at creation, including in a draft. The first and last angular coordinates then name one material point. Observations and stored decisions use v = 0 for that point. The topology persists across edits. Cut spans retain separate sides. Side locks and whole-section cubic targets apply only to cut spans.

The default `ring` response tapers smoothly to zero opposite a lone point. For two full-ring decisions at the same u, each response reaches zero at the other point. Their [weights](GEOMETRY.md#closure-and-the-first-implementation-boundary) sum to one around the ring. Use `local V0 V1` with V0 greater than V1 for a narrower interval crossing the seam. The selected point must lie strictly inside the interval. Use `complete HANDLE ring` to restore full permission.

Effective support is reported in unwrapped coordinates around the station. A wrapped change can require the entire v range in the conservative proposal box. Picks use the same material identity. OBJ shares seam positions while keeping distinct texture coordinates at 0 and 1.

Set `AxCylinder.periodic` to 1 or Rust `Cylinder::periodic` to true. Use `AX_RING` or `Completion::Ring` for explicit full-ring placement. `ax_release_point` accepts a seam point, while `ax_release_section` names a whole section. Rust `release_at` uses `Some(0.0)` and `None` respectively.

## Whole-section decisions

At station a the base section is the pointwise interpolation F(a) between A and B. One interior section can be controlled. Its influence is zero outside a named interval [l,r] with 0 ≤ l < a < r ≤ 1. The [weight function](GEOMETRY.md#specify-the-freedom-once) is evaluated continuously, independently of display samples.

| Operation | What survives acceptance | Effect of replacing a boundary |
|---|---|---|
| Keep | Target curve T in the world frame | Recompute D = T − F(a). The section stays at T. |
| Move | Displacement curve D = T − F(a) in the world frame | Retain D. The section follows the changed span. |
| Release | Remove that section | Remaining point decisions still apply. |

An edit at the same station replaces its decision. A different station requires explicit release. Replacing the interval can change the union of the old and new intervals. The protected u edges always agree with the current boundaries. Optional locked v sides require both section endpoints to agree with the base exactly. The lock protects the response relative to the current boundaries. It does not forbid an explicit boundary replacement.

## Direct point control

**Point scope.** `ax_place` and Rust `Target::Point` retain the material coordinates (a,t) and one world position (Keep) or offset from F(a,t) (Move). Both take an absolute target. Only that point is committed. A boundary change recomputes the provisional section from the current base and that decision. The response may use all three world axes inside the u interval. On cut spans both v endpoints stay on the base, even with free sides. The engine can revise this point or release it independently.

`keep-point HANDLE` holds an observation at its current position. `move-point HANDLE` retains its current offset. Either accepts an absolute X Y Z, optional LEFT RIGHT in u and an optional `from KIND ID`. A supplied position defaults to design with source 0. An omitted position defaults to a snapshot of the observed revision. Other origins are evidence, inference and assumption. The source is a design-local unsigned 64-bit reference. The record carries no external data or live link. A [pick](#continuous-picks-and-normals) establishes material coordinates once. `active` returns the exact retained reference at the current revision, including after reload. `info` and the proposal report scope, point value, origin and completion.

**Equal-inner completion.** For a point decision use the base section as C. For the existing whole-section operation (`ax_through`, Rust `Target::Through`, CLI `keep` or `move` with coordinates) use the observed section as C.

A desired position at a material point can define a section without exposing its Bézier controls. Let the desired displacement at an interior v be Δ. Translate its two inner controls by the same vector

    Δ / (3 v (1 − v))

Their combined cubic basis weight at v is exactly the denominator. This reaches the requested position in real arithmetic, keeps both endpoints fixed and preserves the difference between the two inner controls. It chooses one particular response out of infinitely many. Near an endpoint the required movement of the surrounding curve can be large. The returned section and proposal remain inspectable before acceptance. Endpoint motion requires explicit editing of a boundary or an unlocked whole section.

For `ax_through` Keep and Move apply to the **whole resulting section**. For `ax_place` the two inner control changes are derived afresh. For a lone point the curve displacement peaks at 1/(4t(1−t)) times the point displacement from the base. Point queries at the decision use the defining value directly. Evaluating a derived cubic independently may differ by rounding.

### Local completion and continuous inspection

`ax_place_with` with AX_LOCAL, Rust `Target::Local` or `local V0 V1` before the optional origin uses the product of two [interval weights](GEOMETRY.md#specify-the-freedom-once). Both intervals strictly contain the selected material coordinate. The point response and its first two derivatives vanish on the rectangle boundary. The peak movement from the base is the point residual magnitude, with no amplification. The CLI reports a bounding rectangle for the union of removed and new support. A base change can affect the whole span.

`complete HANDLE [LEFT RIGHT]` followed by `local V0 V1` or `cubic` revises support and completion without reauthoring the point. The CLI inherits the current point response on a position edit unless overridden. The C and Rust callers select the response explicitly. The cubic response requires the full v interval.

`ax_profile` returns a continuous section snapshot evaluable with `ax_evaluate`. Rust exposes `Span::profile` and `Profile::point`. The CLI returns the defining arc at an arc boundary. Elsewhere `section` reports the polynomial and any bend and quintic terms. `sample HANDLE V` gives a fresh point handle on that section. A remaining bend or nonzero local term prevents a single-cubic read or named curve snapshot (AX_NONCUBIC). PNG and OBJ sample the profiles and include support limits and stations on both axes. Both remain approximations. Arc-bearing grids use at least four divisions along v.

### Simultaneous decisions

The first simultaneous evaluator retains up to two interior material points and one whole section at a distinct station. A new point adds a decision. A request at the exact same (u,v) replaces that decision. Independent targets and offsets are always resolved against the same base. Snapshotting an observation and revising a decision are explicit acts that depend on the accepted revision.

- `ax_place_pair` and Rust `Session::propose_pair` propose two absolute placements together. Append `holding HANDLE` to a CLI point edit to keep a second, previously unretained observation from the same revision. The hold takes a snapshot with full-ring permission on periodic cylinders and full cubic permission on cut spans. Existing decisions already participate. One acceptance advances the revision once.
- `info` numbers the points by (u,v). `active 1`, `active 2` and `active section` bind fresh handles. Numbers are current lookup positions and can change. Identity follows the material location. `release HANDLE` selects one decision. Unqualified release or lookup requires a single decision. Rust `Span::decisions` enumerates all decisions and `retained` reads the whole section alone.
- A quintic tapers to zero at another station where that response would change a decision. On a shared station, local terms stop at the other point and full-width cubic terms use the [protected-point response](GEOMETRY.md#one-protected-point-and-one-controlled-point). A cubic with a second node closer than √DBL_EPSILON in v and nonzero residual returns AX_NUMERIC. Local terms do not require division by node separation.
- `ax_influence` gives the effective support and peak magnitude of each contribution. `ax_affected` bounds changed responses before and after the proposal, including changes to neighbours and removed support. These are conservative extents in material coordinates. The sum of overlapping fields can have a different peak.
- Duplicate pair inputs return AX_REDUNDANT for identical requests, AX_CONFLICT for incompatible positions and AX_AMBIGUOUS for competing meanings at the same position. An independent point on a whole section returns AX_OVERLAP. This evaluator cannot reconcile those scopes yet. AX_OCCUPIED identifies a capacity limit.

## Continuous picks and normals

`pick X Y [VIEW]` starts at the frontmost rendered triangle covering the pixel centre. It refines that material location on the continuous surface using the original orthographic camera. This applies to accepted views and `inspect ID pick` on a preview. The returned handle belongs to the rendered state. Preview handles remain read-only.

The solver projects both material tangents into the view and solves for a correction in u and v. Steps must reduce the pixel distance and stay within one sampled interval of the original hit on each axis. Periodic v can cross the seam. A regular solution with the triangle's orientation and a gap of at most 10⁻⁶ pixel is labelled `refined`. Otherwise the original hit is labelled `approximate`. The output gives the original coordinates in `seed_uv` and the continuous surface's screen distances before and after selection in `seed_gap_px` and `gap_px`. Visibility remains sampled. A small gap alone cannot establish the frontmost continuous intersection.

C callers can use `ax_pick_surface` with the original span and view or `ax_pick` for the mesh estimate. `ax_differential` and Rust `Span::differential` return position and both analytic tangents in millimetres per unit material coordinate. `normal HANDLE`, `ax_normal` and Rust `Span::normal` return the unit direction of du × dv. Its orientation follows the material coordinates. A degenerate tangent plane can return AX_AMBIGUOUS.

## Fixed calibrated comparison

`camera IMAGE W H Qx12` supplies an external image ID, width and height in pixels and a row-major 3×4 projection matrix. Q maps homogeneous world millimetres to (x depth, y depth, depth). The supplied sign defines positive depth in front of the camera. Use undistorted source pixels, origin at the top left corner, x right and y down. The native check requires finite rows and a numerically independent spatial block. Calibration accuracy is supplied by the caller.

`guide ID X0 Y0 X1 Y1` identifies a finite segment on this image. Both IDs are nonzero. The camera and guide use proposals and explicit acceptance. `project HANDLE` returns the point in source pixels and the distance to the finite segment when present. `compare FILE.svg [SOURCE.png]` draws the accepted wireframe in blue, the proposal in orange and the guide in pink. Both use the same proposed camera, or the accepted camera when there is no proposal. The PNG is optional and its header dimensions must agree. The caller resolves the image ID and supplies the original file. A missing image gives a transparent overlay. The comparison declines nonpositive sampled depths. It does not resolve occlusion.

### One-time radius fit

`radius-response POINT [RIM]` reports the current radius, its scope and the selected point’s world displacement per millimetre of radius change. It needs no camera. On a cylinder any accepted point identifies the shared radius. For an independent arc, select a point on it or pass its boundary handle as RIM to control the radius from an interior point. Both handles must belong to the same accepted revision.

`fit-radius POINT [RIM]` uses the same selection and the accepted camera and guide. It proposes one positive radius that places the selected material point on the finite segment. The [response calculation](GEOMETRY.md#from-an-image-mark-to-a-shared-radius) includes the retained point and section decisions. A zero response cannot determine a unique radius. The engine checks protections and projects the actual candidate before offering it. Inspect the pixel gap with `project POINT`. Visibility remains unknown.

Acceptance changes only the radius. The fit consumes no point slot and creates no continuing dependence on the guide. Existing guide bindings remain live. Use `ax_radius_response` and `ax_fit_radius` in C or `Session::radius_response` and `Session::fit_radius` in Rust. Supply the selected section and v plus the section that identifies the radius owner.

### Live projection condition

`align HANDLE DX DY DZ` binds a point to the current guide along the world line through its observed position in the supplied nonzero direction. Either sign of travel is allowed. The command accepts optional u bounds, `local V0 V1` or `cubic` and a final `holding HANDLE` for a new independent protection in the same revision. The C and Rust entry points are `ax_align` and `ax_align_holding`, and `Session::align` and `Session::align_holding`.

Use `align HANDLE normal` or `rebind HANDLE normal` to take the direction once from the observed surface. The normal is sampled before any rebinding. The resulting world direction stays fixed through subsequent geometry edits. Rust callers can pass the result of `Span::normal` to `Session::align` or `Session::align_holding`.

The point retains its material location, world anchor, direction, design choice of guide, permissions and completion. Revisions to the same guide or camera recompute the [intersection](GEOMETRY.md#the-same-idea-in-a-view). The original anchor survives boundary changes. An accepted position can instead be captured with `keep-point` or `move-point`, ending the live condition. The sole live guide must be released or converted before switching source IDs.

`rebind HANDLE` transfers the correspondence to a previously uncommitted point. The engine removes the old response before taking the new anchor. The CLI inherits the direction, support and completion unless explicitly changed. It declines a location outside the granted region. A bare `camera` reads back the accepted projection matrix.

The geometric operation declines a parallel direction, an underdetermined intersection, unreliable arithmetic, nonpositive depth or an intersection beyond the segment. Only the projection is constrained. A wireframe does not determine visibility. The result carries no claim about occlusion, silhouette membership or true depth.

## Unified contributions

`AxContribution` can carry both oriented boundaries, their correspondence by parameter, a creation side lock, a reference, a whole-section target and up to two point goals. The caller can keep a partial contribution and supply missing facts later. A new span needs a boundary pair or a [shared cylinder](#shared-cylindrical-base) that defines both rims. With `AxContribution.boundaries` unset, creation returns AX_INCOMPLETE. A creation proposal accepts into an empty span at revision 1. An edit carries the current design ID and state and inherits omitted properties. Side locks persist.

Keep and Move goals supply absolute positions. Compute Move offsets against the contributed base. An explicit guide goal supplies a world anchor and direction. Validate the joint result before offering a proposal. This permits simultaneous replacement of a boundary and a locked section that would disagree in an intermediate state. Rust exposes `Contribution::new`, `Contribution::create`, `Session::contribution` and `Session::contribute`. Proposals and partial contributions are transient.

### CLI draft

`begin ID [locked|free]` starts a draft for a new span. On an existing span, `begin` binds a draft to the current accepted state. Supply `boundaries A B` or a [cylinder](#shared-cylindrical-base) for the base. Add `camera`, `guide`, `at-section keep|move U CURVE [LEFT RIGHT]`, `at keep|move U V X Y Z [LEFT RIGHT] [local V0 V1] [from KIND ID]` or `hold HANDLE` as needed. For a live guide use `at guide U V X Y Z DX DY DZ` with optional support. XYZ is the world anchor. Point goals each occupy a slot. `omit INDEX` removes a draft point by entry order and `omit section` removes the draft section. These leave accepted decisions intact. `offer` creates one alternative. An unsuccessful offer keeps the draft open. `cancel` abandons the draft.

### Alternatives and selective acceptance

Each proposal receives a short session ID. `alternatives` lists IDs with the current choice first. `use ID` selects the proposal for `preview`, `compare` and comparison against an accepted point. `inspect ID` followed by `info`, `point`, `section`, `active`, `sample` or `pick` addresses a specific alternative. PNG renders retain their camera and pick map. `pick X Y [VIEW]` defaults to the latest view of that state. The pick reports its screen discrepancy and whether refinement converged. `active` retrieves exact decisions.

`adopt HANDLE PROPERTY [replace]` selects one property from a live alternative of an existing design. C exposes `ax_adopt` and Rust exposes `Proposal::observe` and `Session::adopt`. The output is a fresh proposal against the accepted definition. The source alternative remains available. All other accepted decisions continue to apply.

| Property | Meaning |
|---|---|
| `position` or `offset` | Keep the observed world point or retain its offset from the preview base. Point snapshots use source 0 because the transient preview is not archived. Existing support takes precedence, then the selected point’s support, then the full cubic response. |
| `section` or `section-offset` | Take an exact cubic or its displacement from the preview base. A retained Move can transfer its full displacement directly. Other snapshots requiring a cubic can decline conversion. |
| `rule` | Transfer support and completion to the same retained point, preserving its value and origin. Wider permission requires `replace`. |
| `decision` | Transfer a retained point or whole section including its lifetime and permissions. A live guide needs the same calibration and mark on the accepted span. |

Replacing an existing target requires `replace`. `accept ID` commits one alternative, expires the other choices and invalidates earlier handles. `discard ID` drops only that choice. With one proposal, the ID is optional. Before first acceptance, creation alternatives can be inspected and accepted as wholes. Partial adoption needs an accepted base.

## Ownership and failure

The accepted span is a value. An edit creates a proposal holding its source and candidate. Only acceptance replaces the source. It requires the same identity, revision and source definition, and advances the revision once. Rendering or exporting leaves the definition unchanged. Transient selections expire on revision changes. A client may explicitly observe the same station again.

Report invalid input, stale reference, protected property, occupied station, numeric limitation and revision exhaustion separately. An unsupported combination implies nothing about the feasibility of the shape. A surface can be finite and still fold, intersect itself or have no enclosed volume. The engine makes no solid or manufacturing guarantee.

## Shared placement and editing

The [C design API](include/axiom_design.h) groups accepted spans and placed occurrences. Create an empty design with `ax_design_create`. For the first occurrence, pass the accepted span and an `AxOccurrence` with its matching definition ID to `ax_design_add`. For each further placement of that definition, supply NULL for the span and a fresh occurrence ID. IDs are nonzero and unique within each kind. Start with `ax_identity_pose()` or supply three right-handed orthonormal rotation columns and a translation in millimetres.

Use `AxScene` to inspect a design with either NULL or one pending edit. The scene borrows both inputs. `ax_locate` binds an occurrence, its definition and material coordinates to this exact scene state. Read positions with `ax_world_point`, tangents with `ax_world_differential` and oriented normals with `ax_world_normal`. Only positions include translation. `ax_family_points` evaluates the shared point once and returns a position and handle for each occurrence of that definition, accounting for local exceptions.

| Intent through an accepted location | Proposal | What changes |
|---|---|---|
| Put this point at a world destination once | `ax_design_move` | Translation of this occurrence, preserving orientation |
| Replace the rigid placement | `ax_design_pose` | Rotation and translation of this occurrence |
| Resize the defining cylinder | `ax_shared_radius`, `ax_shared_height` | The shared input, even when selected through an exception |
| Own this radius locally | `ax_local_radius` | One absolute radius with provenance, leaving height shared |
| Resume inheritance | `ax_inherit_radius` | Remove the local value and follow the current and future shared radius |

The evaluator applies a local radius before computing retained responses in the definition frame. Keep, Move, guide conditions, side locks and cylinder requirements still apply. A shared height proposal also validates the occurrences with local radii. Use `ax_design_info` and `ax_design_occurrence` to inspect the preview. Effects distinguish a change of owner from a change of effective shape. A local value equal to the shared radius still masks later shared radius edits.

Only `ax_design_accept` changes the design. It advances the revision once and expires previous locations and sibling proposals. Release every proposal with `ax_edit_free`, including after acceptance. Release the design with `ax_design_free`.

## Select in context

A design view shows all placed occurrences in one orthographic frame. The closest triangle covering the pixel centre identifies the occurrence. The viewer transforms the camera into that part’s frame and applies the [continuous pick solver](#continuous-picks-and-normals) to its effective shape. Occurrences of one definition with the same effective radius reuse local samples even when their radius ownership differs. Visibility remains sampled.

The [C viewer](native/view.h) exposes `ax_render_scene` and `ax_pick_scene`. Supply the exact accepted or preview scene used to render the view. A successful pick returns an `AxLocation`, world position, seed coordinates, both screen gaps and refinement status. Pass the location directly to `ax_occurrence_at`, `ax_world_normal` or an edit on the accepted design. Write the snapshot with `ax_write_png` and release it with `ax_free_view`. Link viewer clients with `-lm -lz`.

### Design commands

The CLI keeps a design alongside the standalone span. Each addition or edit proposes one change. Use `design accept` or `design discard` before proposing another. A proposal reports changed occurrences and any local exceptions masking a shared radius edit.

| Command | Meaning |
|---|---|
| `design new ID` or `design load FILE` | Start an empty design or restore an accepted one. |
| `design add OCC [X Y Z]` | Bring the current accepted span into the design as a new definition and place its first occurrence. Later standalone changes stay separate. |
| `design import OCC FILE [X Y Z]` | Bring in an accepted span from a standalone file. |
| `design reuse OCC DEF [X Y Z]` | Place another occurrence of an existing definition. Initial placement uses identity rotation and defaults to zero translation. |
| `design info` or `design inspect info` | Read placements, shared dimensions and local decisions in the accepted design or preview. |
| `design view FILE.png [SIZE AZ EL]` or `design preview FILE.png [SIZE AZ EL]` | Render the accepted design or pending edit and return a view ID. Each image fits its own scene bounds. |
| `design pick X Y [VIEW]` or `design point OCC U V` | Obtain a handle by pixel or material address. A pick reports occurrence, definition, world position and available controls. |
| `design inspect pick X Y [VIEW]` or `design inspect point OCC U V` | Inspect the pending edit with a read-only handle. Omitting VIEW selects the latest view of the requested state. |
| `design normal HANDLE` | Read the oriented world normal on either state. |
| `design move HANDLE X Y Z` | Translate the occurrence so the selected point reaches this world position once. |
| `design pose HANDLE X Y Z (AXIS_XYZ)x3` | Set the translation and three right-handed orthonormal rotation columns. |
| `design shared-radius HANDLE R` or `design shared-height HANDLE H` | Change the defining cylinder through any occurrence. |
| `design local-radius HANDLE R [from KIND ID]` or `design inherit-radius HANDLE` | Set an absolute exception with optional provenance or resume inheritance. |
| `design save FILE` | Write the accepted design only. |

Accepting expires both sets of views and handles. Discarding leaves the accepted ones usable.

## One-way attachments

`design attach CHILD PARENT` takes two accepted point handles. The child keeps its orientation and follows the selected parent point as either shape changes. Each child has one parent at most. Chains resolve from the root outward. A preview reports attachment, shape and placement changes separately.

Use `design orient HANDLE (AXIS_XYZ)x3` to change the three world axes while preserving the join. Use `design detach HANDLE` to keep the current placement and free the translation for move or pose edits. These operations follow the usual proposal and acceptance rules.

`design radius-response POINT OWNER` reports the world displacement vector per millimetre of the owner’s shared cylinder radius. `design height-response POINT OWNER` gives the corresponding vector for signed height. `ax_world_cylinder_response` returns both vectors. Both handles must belong to the same scene state. A local exception masks the direct radius change while allowing movement through a parent. See [the derivation](GEOMETRY.md#carry-a-dimension-through-a-join).

The C equivalents are `ax_design_attach`, `ax_design_orient`, `ax_design_detach` and `ax_world_radius_response`. Read the endpoints and current join position with `ax_design_attachment`. Rebuild clients for the attachment count added to `AxDesignInfo`.

## Image-guided assembly fitting

A design owns one calibrated world camera and an optional finite guide. Each definition keeps its own local camera and guide. Supply `design camera IMAGE W H Qx12` using the existing row-major pinhole convention, then `design guide ID X0 Y0 X1 Y1`. Accept each proposal before selecting points. Read the matrix with `design camera` or `design inspect camera`.

With no pending design edit, `design fits POINT` finds single changes that bring an accepted material point onto the finite guide. It considers shared cylinder radii and signed heights along the attachment chain. Repeated occurrences contribute to one result per definition and dimension. Each proposed value must change the input, respect protections and put the recomputed point on the segment at positive depth. A zero count leaves combinations of changes unexplored.

Each fit lists its ID, definition, dimension, old and new values, projected pixel and counts of changed shapes and placements. Use `design use-fit ID` to preview one or switch between them. Compare or inspect the preview before `design accept` or `design discard`. Either action clears the list, as does a successful replacement query. C clients call `ax_design_fits`, inspect or accept a returned edit directly and release the entire list with `ax_free_fits`.

Use `design fit-radius POINT [OWNER]` to bring a selected material point onto the guide once. Both handles belong to the accepted design. OWNER selects the defining cylinder and defaults to POINT. The [world radius response](GEOMETRY.md#carry-a-dimension-through-a-join) includes motion through attachments. The engine solves for the shared radius, recomputes the assembly and checks that the projected point lands on the finite segment at positive depth. The proposal reports both pixels, their distances to the guide and the affected parts. Acceptance changes only the shared radius. The same procedure with `design fit-height POINT [OWNER]` changes only the nonzero signed height. Later edits remain free of this correspondence.

`design project HANDLE` compares the same material address before and after a proposal through one camera. `design compare FILE.svg [SOURCE.png]` overlays accepted geometry in blue and changed or added parts in orange. Circles mark the selected point before and after a fit. The caller supplies the optional original PNG at the calibrated size. Wireframes and projected points do not establish visibility.

C clients use `ax_design_reference`, `ax_scene_reference`, `ax_design_project`, `ax_design_fit_radius`, `ax_design_fit_height`, `ax_fit_pixels` and `ax_compare_scene`.

## Distinguishing fits

After `design fits`, alternate between `design distinguish` and `design match`. Each observation narrows the next search to the original fits consistent with every current mark. Without marks all fits participate.

| Command | Effect |
|---|---|
| `design distinguish` | Suggest an unmarked material point on an affected occurrence. Skip the original fitted address. |
| `design distinguish POINT ...` | Compare only the supplied accepted addresses, including previously observed ones. |
| `design match POINT X Y TOL_PX` | Add or replace the mark for any accepted material address. Use continuous source pixels and a nonnegative inclusive Euclidean tolerance. |
| `design match POINT TOL_PX` | Change just the tolerance at a marked address. |
| `design rebind-match POINT NEW_POINT` | Transfer the same image coordinates and tolerance to another unmarked accepted address. |
| `design unmatch POINT` | Withdraw that observation. |

Append `overlay FILE.svg [SOURCE.png]` to either form of `design distinguish` to see the predictions. On a successful point selection the SVG shows an open ring at each compatible prediction, labelled by original fit ID. It embeds the optional PNG at the calibrated dimensions or leaves the background transparent. The reply gives the file path and compatible count in place of the pixel list. Use the returned point handle with `design match`. No file is written when there is no comparison.

The C viewer’s `ax_write_predictions` takes the calibrated reference, comparison, borrowed pixels, original fit count and first fit ID. It skips zero-depth entries and uses the search coordinates directly.

Automatic selection samples attachment anchors, retained point decisions and quarter intervals along the two boundaries, middle section and any retained section. Each candidate must project at positive depth inside the calibrated image for every compatible fit. The [ranking rule](GEOMETRY.md#distinguish-prepared-fits-in-one-image) maximises the closest separation (`min_px`), then the widest (`max_px`). The first candidate wins a remaining tie. The reply returns an accepted handle, the closest original fit IDs and each compatible fit’s predicted pixel. A zero minimum means some predictions coincide. `no_common_projection` means no candidate qualified.

A full match reports each original fit’s gap or `no_projection` and the number agreeing with that mark alone. Every evidence change reports `compatible` followed by the count and IDs agreeing with all marks. With fewer than two, `design distinguish` reports `one_compatible_fit` or `no_compatible_fit`. The caller supplies the correspondence. Visibility remains unknown.

Evidence changes leave the selected preview untouched. Any original ID remains available through `design use-fit`. Only explicit acceptance commits geometry. Marks and predictions expire with the prepared list and stay out of saved designs.

In C, create `AxFitEvidence` with `ax_fit_evidence_create` on a nonempty prepared list. Use `ax_match_fits`, `ax_fit_tolerance`, `ax_rebind_fit_mark` and `ax_remove_fit_mark` to revise evidence. Read membership with `ax_compatible_count` and `ax_fit_compatible`. Pass accepted locations to `ax_distinguish_remaining` or zero locations for automatic selection. A zero result point state means no comparison. The closest pair and borrowed pixels use original zero-based indices. Read pixels only for compatible fits before the next search, evidence change or release. Free evidence with `ax_fit_evidence_free` before releasing the fits or design. The original `ax_distinguish_fits` still compares the full list into caller-provided storage.

## Calibrated image selection

After accepting a design camera, use `design image-pick X Y` to obtain an editable material point directly from the calibrated image coordinates. Use `design inspect image-pick X Y` for a read-only preview handle. Both accept continuous, undistorted source coordinates with the origin at the top left corner. Pixel (i,j) has centre (i+0.5,j+0.5). Coordinates from `design project` can be used directly. No prior render or PNG is required.

The [C viewer](native/view.h) exposes `ax_pick_image` and returns an `AxScenePick` on success. It intersects the selected camera ray with sampled triangles before perspective division, selects the nearest positive depth and refines the material address on the continuous surface. A hit predicts model visibility from sampled geometry. The photograph may show a different object or an occlusion.

The CLI reports the requested coordinates in `source_xy`, the initial discrepancy in `seed_gap_px` and the final discrepancy in `pick_gap_px`. A separate `gap_px` measures distance to the finite guide when present. An accepted handle can be passed directly to `design fit-radius` or another design edit.

## What crosses a session boundary

[Design persistence](native/document.h) uses a separate `3daxiom design 3 mm` envelope. `ax_design_save` writes each accepted definition once as a V9 span, followed by occurrences with stable IDs, definition references, poses and any explicit radius and origin. `ax_design_load` restores fresh observation states. Free placements store translation. Attached placements store the parent ID and both material addresses. V3 stores the design reference once after the occurrences. Reload derives attached translations. V1 and V2 designs have no design camera on load. V1 placements are free. Standalone span files continue to use `ax_save` and `ax_load`.

Version 9 records periodicity explicitly for cylinders. Versions 1–8 retain their cuts. Rebuild consumers of AxCylinder, AxTerm and AxProfile. Profile terms now expose knot and local response presence independently of their coordinates.

Version 8 records the cylinder mode. A shared definition stores one framed arc and signed height. Independent pairs keep both definitions. Versions 1–7 always load as independent pairs. Rebuild consumers of AxSpan and AxContribution.

Version 7 tags each boundary and stores only its defining data. A line stores endpoints. A circular arc stores its frame, centre, radius and signed turns. A whole-section Move includes two optional frozen bends. The reader accepts versions 1–6 as cubic boundaries without inferring their construction.

Version 6 records a live guide condition as an anchor and direction. Version 5 adds an external image reference, projection and optional guide. Version 4 stores both point records in material order. Version 3 adds the v interval. Version 2 points load with the full v interval and equal-inner rule. The document retains the oriented boundaries, side lock, identity, revision, influence limits, scope, mode and value, plus point provenance and completion where applicable. A version 1 curve always loads as a whole-section decision. Rebuild consumers against the new AxSpan, AxContribution and AxProfile layouts. Persist the accepted definition only. Meshes, inspection view settings, selections, unused curve names and pending proposals are disposable. A retained calibration belongs to the definition. A new session can inspect and edit the same definition without any conversation history.

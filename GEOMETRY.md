# How an observation can control geometry

[Neuralese](NEURALESE.md) · [Implementation plan](IMPLEMENTATION_PLAN.md)

**19 December 2026 · Mathematical design.** The [native contract](SPEC.md) covers a pair of points and one whole section at a distinct station. One point may carry a [live guide condition](SPEC.md#live-projection-condition). The identities below assume real arithmetic unless stated otherwise.

## Making and changing unfamiliar form

We need a mechanism that can turn these ideas into coordinates without another act of imagination. Start with a surface bounded by two curves. Its application and name are irrelevant.

Let the curves be A(v) and B(v), oriented so corresponding values of v meet across the surface. The author can supply that correspondence, inherit it from a common definition or accept a proposed one. Pairing points by equal fractions of length is a possible convention. It can put important features opposite the wrong partners. Equal array indices have no inherent spatial significance.

For a first completion, join corresponding points directly.

    F(u,v) = (1−u) A(v) + u B(v)          0 ≤ u,v ≤ 1

This is already an evaluable surface. The straight connection is a replaceable choice. A, B and their correspondence are the information worth keeping. A different base surface can supply F later.

Here a **section** means the material curve at a fixed value of u. A cut with a fixed plane can cross different material as the surface changes. Keep that distinction in the reference returned to the intelligence. The first implementation covers the material curve only.

Now let the intelligence give the shape T(v) of an entire section at a position a between the boundaries. T uses the same frame and corresponding v values. If the source is a profile in a different frame, its placement must be inherited or supplied. A direct geometric interpretation is

    D(v)   = T(v) − F(a,v)
    X(u,v) = F(u,v) + w(u) D(v)

Here w equals one at a and vanishes at the boundaries. **The computer can derive the change at every point from the difference between the section we have and the section we want.** The model never describes that difference point by point. T can itself be another spatial reference.

At the selected section the old value cancels and the requested section remains. At either boundary the added term vanishes. Neither property depends on how densely we draw the surface. If the boundaries move and T is a live target, recompute D from the new F. If the designer wanted a bulge that travels with the base instead, retain a displacement in the chosen frame. That is a different decision even if the current geometry agrees.

This construction also explains how to work from a blank world. The boundaries, correspondence and interior section can arrive together in any order. Straight interpolation is an internal completion rule. The author never has to request a temporary straight surface and then issue a deformation command.

### Specify the freedom once

For the first implementation use an allowed interval [l,r] with l < a < r in the surface’s own domain. Inherit the full span when the definition author has allowed it. Define

    h(t) = t³ (10 − 15t + 6t²)

    w(u) = 0                         outside [l,r]
           h((u−l)/(a−l))             l ≤ u ≤ a
           h((r−u)/(r−a))             a < u ≤ r

The weight and its first two derivatives join continuously. At each outer limit all three vanish. The surrounding surface retains its position and its first two derivatives there, wherever the original derivatives exist. At the selected section the rule leaves the transverse first and second derivatives of the base unchanged. That last choice is an assumption about the transition. A user who wants control of slope as well as position needs more freedom.

The edges at v=0 and v=1 require a separate decision. If those sides must stay fixed, the respective endpoints of T must already agree with F(a,v). Otherwise the requirements contradict one another at the same point. Silently fading the correction there would destroy the requested section. A locked neighbourhood requires agreement throughout the overlap.

The interval describes **where the form may vary**. Parameter distance need not be physical distance. This rule permits overhangs because the correction is a spatial vector. It can also introduce a fold or a self-intersection. It makes no promise of a solid, manufacturability, fairness, or a particular highlight.

## One protected point and one controlled point

The [equal-inner point response](SPEC.md#direct-point-control) moves both interior Bézier controls equally. For a requested displacement Δ at v=t, the resulting change at v is

    ΔC(v) = v(1−v) Δ / (t(1−t))

The maximum curve displacement is ‖Δ‖ / (4t(1−t)). This differs from the movement of the two controls. The effect can be large near an endpoint even when the arithmetic is finite. Report the predicted extent and amplification before acceptance.

Now protect a distinct interior point v=s on the same section at u=a. With fixed endpoints, a cubic that changes by Δ at t and by zero at s can be constructed directly.

    0 < s,t < 1,  s ≠ t
    φ(v)   = v(1−v)(v−s) / (t(1−t)(t−s))
    X(u,v) = F(u,v) + w(u) φ(v) Δ

Here F is a completion satisfying the protection, w(a)=1 and w vanishes outside the allowed u interval. Substitution gives φ(0)=φ(s)=φ(1)=0 and φ(t)=1. This response also leaves the entire material line v=s unchanged. That extra property belongs to the completion unless explicitly protected.

If both point positions are retained targets, evaluate their residuals against a common base. Use the displayed basis for t and the same expression with s and t exchanged for s. Sum the two contributions. This fixes both points without depending on which was supplied first.

The response changes sign across s and can amplify movement when s and t approach one another or t approaches an endpoint. A single polynomial that vanishes over an open interval is identically zero. If part of the curve must remain untouched, use a piecewise response such as the product of two [interval weights](#specify-the-freedom-once), centred at a and t. Choose supports within the granted region and exclude protected points or solve for their preservation together. A local response generally takes the resulting section outside the single-cubic representation. Keep the continuous definition available and disclose any approximation made for a consumer.

### Reducing the first simultaneous system to direct evaluation

For the [first simultaneous evaluator](SPEC.md#simultaneous-decisions), the granted intervals are upper bounds. At distinct stations shorten the quintic on the side of another decision until the other station is a zero, only if the response would reach that decision. At a shared station do the same in v for local terms. For a full cubic, the two inner control changes are −sH/(t−s) and (1−s)H/(t−s), with H = Δ/(3t(1−t)). This is the displayed φ in Bernstein form. Its two interior extrema lie at (1+s ± √(1−s+s²))/3.

Each response is one at its own observation and zero at the others. The observation matrix is therefore the identity, even where interiors of supports overlap. A changed target can reuse the same geometric rule. Adding or removing a decision can change the provisional transition used by its neighbours. Reconstruct the effective intervals from the granted ones each time. This choice assumes freedom to shorten the transition. Prescribed response shapes can still require the coupled equations below.

## What generalises beyond this surface?

The key operation can be stated independently of curves and meshes. Let L read a property of the current form F. Let E extend a proposed change of that property into an allowed change of the form.

    new form = F + E(target − L(F))

For a linear observation, the useful contract is that reading the extension gives back the requested difference, L(E(d)) = d. For each protected linear observation C the extension must contribute zero, C(E(d)) = 0. In mathematics E is a restricted right inverse. The section calculation above is a concrete one.

This makes a construction decision explicit. Forward evaluation tells us what an object looks like. **The permitted response to an edit tells us what kind of editable object it is.** Two evaluators can agree on every visible point and disagree on the latter.

We do not need an inverse for every possible query. A definition can expose a controlled response for some properties, offer alternatives for others and leave the rest read-only. An exact relationship, a direct displacement, a fit to uncertain evidence and an aesthetic preference need different treatment. Applying the linear formula blindly to curvature, visibility or lighting would be wrong.

### More than one decision must survive

Blindly adding a second deformation can undo the first. Preserve the active targets together, independently of message order. For several sections in one common parameterisation choose permitted weight functions wⱼ. For each v the unknowns are vector coefficients cⱼ(v).

    X(u,v) = F(u,v) + Σⱼ wⱼ(u) cⱼ(v)
    Mᵢⱼ    = wⱼ(aᵢ)
    Σⱼ Mᵢⱼ cⱼ(v) = Tᵢ(v) − F(aᵢ,v)       one row per retained section

The small matrix depends on the selected stations and weights. Its factorisation is reusable across the whole section and across changes to target values. Its size depends on the number of coupled decisions, independently of the preview mesh.

Use the single-section formula first. For disjoint supports the equations separate. For overlapping supports, changing one target can alter other coefficients and spread movement beyond the newly selected interval. Check the combined permitted region before claiming locality. A rank deficiency can mean redundant requests or a poor choice of freedom. Only a demonstrated contradiction justifies reporting conflict. If the formulation is ill-conditioned, expose the limitation and keep the accepted form.

### Mixing observations and responses

Choose allowed displacement fields Eⱼ and scalar coefficients xⱼ. For linear observations Lᵢ with targets Tᵢ, write

    X = F + Σⱼ Eⱼ xⱼ
    Aᵢⱼ = Lᵢ(Eⱼ)
    bᵢ = Tᵢ − Lᵢ(F)
    A x = b

Split vector observations into components. For affine observations use Lᵢ(F+Eⱼ) − Lᵢ(F) for each matrix entry. Protections already satisfied by F have zero right-hand side. Eliminate them by construction when possible. A retained world target updates its residual when the base changes. A retained displacement is relative to that base. A previously computed coefficient need not equal either decision.

Separate independent groups. Reuse a factorisation only while its matrix remains valid. Account for units, scale and conditioning before interpreting numerical rank. A left null vector y with yᵀb ≠ 0 establishes inconsistency in the stated linear system. Check whether the obstruction comes from the chosen response fields or the requirements themselves. An unresolved numeric result warrants neither conclusion.

## The same idea in a view

A rendered point can carry its object, occurrence and location on the surface. Once the model points to it, those details can stay on the computer. A line in a calibrated image can supply a target without the model ever producing a 3D coordinate.

Consider the restricted case of a known material point P = F(a,c) allowed to move along a known direction d. A straight image guide in an undistorted pinhole view defines a plane through the camera. For a homogeneous image line g and the 3×4 projection matrix Q from the object's frame, the four coefficients (n,b) are Qᵀg. The plane is n·X + b = 0. Ordinary computation gives the required movement.

    distance = −(n·P + b) / (n·d)          for a unit direction d

The camera supplies the plane. The design supplies the permission and direction. The intelligence supplies the correspondence. A local weight in each surface direction can distribute the resulting displacement around the point. For a material point at (a,c), a possible update is

    X(u,v) = F(u,v) + w₁(u) w₂(v) distance d

Use weights centred on a and c with support inside the permitted region. At the point their product is one. Outside that region it is zero. Keep previously fixed properties intact or decline that response. This is a fixed-direction edit in one frame. A varying direction field would need its own definition.

If the direction runs parallel to the plane, the point already satisfies the guide or cannot reach it along that direction. Near parallelism makes the result sensitive to error. A point behind the camera, outside a finite guide segment or occluded in the new view cannot be accepted as a visible match. A silhouette can change which material point contributes to it. That is a different problem. A photograph by itself establishes neither correspondence nor depth.

This is why the image path belongs in the language design now. The model can communicate **which things correspond** while the original visual data stays available to computation. Choosing the right physical feature remains an act of intelligence.

For a known point at (a,t) with another point protected at (a,s), the [cubic response](#one-protected-point-and-one-controlled-point) can take Δ = distance d where its full effect is permitted. For several decisions together, the fixed guide contributes the affine row n·X(a,t)+b=0. Check the visibility and segment conditions separately. A guide supplies one scalar condition. The prescribed direction supplies the additional restriction that makes the movement unique in the nonparallel case. It does not establish the true depth of the photographed object.

## Reasoning with incomplete geometry

For consistent affine equalities A x = b, let x₀ be one solution and the columns of N span the nullspace of A. All solutions have the form

    x = x₀ + N z
    qᵀx = qᵀx₀ + qᵀN z

A linear quantity qᵀx is determined if and only if qᵀN=0 when z is unrestricted. In that case return qᵀx₀ without choosing the remaining details. Otherwise identify the variations that affect the question. A candidate measurement is useful if it can distinguish relevant possibilities under its uncertainty and visibility limits. Look for an existing view or measurement first.

State which freedoms the calculation covers. A fixed completion rule can make a quantity unique in one evaluator even though the evidence leaves it unknown. Bounds and inequalities may narrow the feasible set further.

For nonlinear properties, derivatives describe local sensitivity. At a feasible regular point, directions in the nullspace of the protection Jacobian preserve those equalities to first order. Evaluate the requested property's derivative along those directions. A finite step can still violate a protection, change visibility or cross an active bound. Re-evaluate the actual conditions before accepting the result. A failed local solve cannot by itself prove a global conflict.

### Distinguish prepared fits in one image

For each candidate material address p, project the same occurrence and parameters through each prepared assembly i to obtain yᵢ(p). Keep candidates with every prediction in the calibrated frame at positive depth. Choose the largest minimum pairwise pixel distance, breaking ties by the largest maximum pairwise distance. The minimum measures how far apart the hardest pair is. The maximum can still reveal a difference when some alternatives coincide.

For a supplied Euclidean error bound ε, a minimum strictly above 2ε makes the closed prediction discs disjoint. At most one fit can then agree with a mark within ε. Compare the mark with every prediction directly, including when the discs overlap. This conclusion assumes the same material point is identified and the camera is fixed. It establishes neither visibility nor correctness of any fit. Automatic selection ranks a finite sample of the affected parts.

With several marks, count disagreements for each original fit. A mark disagrees when the point has no in-frame projection at positive depth or the distance exceeds that mark’s tolerance. Only fits with zero disagreements participate in the next search, including its in-frame check. Skip observed addresses during automatic selection. Revising a mark replaces its contribution to each count. A fit returns when its last disagreement disappears. This narrows the prepared alternatives only. Even a single remaining fit does not establish a unique shape.

## What survives evaluation

Keep the references, correspondence, base definition, targets, allowed region, rule and protected properties. The derived differences and sampled vertices can be discarded. Evaluate a recalculated target from the underlying base and current inputs. Repeatedly adding corrections to an already modified mesh would turn a persistent design into a history-dependent approximation.

A one-time edit can retain the derived displacement against the base. A persistent target retains the desired property and recomputes the displacement as dependencies change. Binding a target to the very surface being solved can create a cycle. Distinguish a snapshot of the accepted surface from a live source before accepting that dependency.

The algebra describes equalities in exact arithmetic. A finite evaluator must distinguish constraints satisfied by construction from approximate numeric observations and from properties it cannot establish. A preview is an evaluated consequence, never the only record of why the form looks as it does.

For exact endpoint locks, share the defining value wherever possible. Distinguish an incompatible absolute section target from disagreement caused by rounding in two evaluation paths. If the evaluator cannot establish agreement, report that limitation. Only a declared tolerance authorises approximate satisfaction.

## Exact circular geometry and control

**19 December 2026 · M1.5.** Source covers [independent arcs](SPEC.md#circular-boundaries) and [shared cylindrical bases](SPEC.md#shared-cylindrical-base). The [one-time radius fit](SPEC.md#one-time-radius-fit) is implemented. Full-turn cylinders support [periodic editing](SPEC.md#periodic-cylinder-editing). Here *exact* means retaining a defining law and the properties that follow from it. Floating-point evaluations, picks and meshes have separate accuracy limits.

An intelligence that recognises a circular edge should be able to change its radius, put one of its points on an image guide or ask for a different local shape. These requests can agree at the selected point and disagree everywhere else. Keep the choice of **what may change** attached to the observation. Offer the radius only where the definition exposes it and the author has granted that freedom.

### A curve carries a material correspondence

Retain a centre O, a right-handed orthonormal frame (e, f, n), a positive radius r and a signed sweep ω in radians. The start direction is e, the normal is n and f = n × e. A partial arc has 0 < |ω| < 2π. A full turn carries an explicit orientation and shares its defining endpoint. Reject a degenerate frame. A direction hint may be projected into the plane when that interpretation is explicit. Projecting a required point would change the request.

    q(v) = e cos(ωv) + f sin(ωv)
    C(v) = O + r q(v)
    C′(v) = rω (−e sin(ωv) + f cos(ωv))
    C″(v) = −rω² q(v)

Here v is the fraction of the signed sweep. Length is r|ω| and curvature magnitude is 1/r. A change to the sweep keeps a material fraction attached. A fixed world angle or a fixed distance from the start would require a different binding. Retain the parameter law through conversion. Even an exact rational representation of the same circular locus can place the same v at a different point. Reversing or moving the parameter origin requires a correspondence for dependent references or an explicit change of meaning.

**Why this matters for a cylinder.** With one shared circular definition, B(v) = A(v) + Hn gives F(u,v) = O + uHn + r q(v) for nonzero signed height H. The shared radius has one owner. Two independent circles whose radii happen to agree retain two owners. Even congruent coaxial rims with a relative angular shift δ in their correspondence give

    radius²(u) = r² [1 − 4u(1−u) sin²(δ/2)]

by taking the squared length of the interpolated radial vector. The interior can collapse while both rims remain perfect circles. Preserve the correspondence and the shared definition wherever the author supplied them.

A cylindrical **base** can carry a local response. A requirement that the **result** remain cylindrical restricts the available responses. Expose a permitted radius or frame edit in that case. Decline an unsupported local deformation under the requirement. An explicit radius edit can change both defining rims and must disclose that scope.

### Keep the response mathematics

At fixed u, interpolation, whole-section differences and the existing point responses use addition and scalar multiplication of functions of v. Evaluate those operations on curve definitions. For example, the equal-inner response extends to any starting curve by adding v(1−v)Δ/[t(1−t)]. Its derivation needs only the requested value and the endpoint conditions. The [protected cubic](#one-protected-point-and-one-controlled-point) and local quintic terms work the same way.

For the first family of lines, cubics and arcs, a sufficient representation of a **derived section** is

    P₃(v) + Σₖ [Aₖ (cos(αₖv) − 1) + Bₖ sin(αₖv)] + Σⱼ dⱼ wⱼ(v)

P₃ is a vector polynomial of degree at most three. Each positive frequency α is a sweep magnitude, with orientation carried by B. The last terms are the existing piecewise local responses. This family is closed under the required linear combinations. Combine terms only where their parameter laws agree. Retain the original definitions independently of any simplification. Near zero, evaluate cos(x) − 1 as −2 sin²(x/2).

A constant P and one harmonic with perpendicular equal-length nonzero A and B define a circle or arc with centre P − A and radius ‖A‖. A rigid placement preserves this property. Under a uniform scale the radius changes by the magnitude of the scale. Under a general linear map the two transformed vectors may define an ellipse. Certify circularity from the definition or established identities. Near equality of sampled lengths cannot grant a radius control.

- **Keep** stores the target function. **Move** stores the vector difference against the base at the time of the decision. Freeze the operands of that difference or an equivalent independent vector function. A translation acts on positions and cancels in a difference.
- Evaluate a profile, selected property, inspection view and export from the same functions. Permit exact cubic extraction only when established. Retain a continuous profile otherwise. Preserve the existing failure path for consumers requiring a single cubic.
- Preserve authored lines as lines in the new path. Read historical cubic records as cubics. Keep the current cubic API available. A snapshot of a derived circle conveys no permission to edit its former sources.

### From an image mark to a shared radius

A useful consequence of this representation is that the engine can solve for a permitted dimension directly, even with other decisions active. Choose one free radius ρ. Keep frames, material coordinates, supports and response functions fixed. Assume all driving positions are affine in ρ. A point bound to a fixed guide along a fixed world line acts as a fixed position here. Write the base as F₀ + Δρ J_F. When only one circular boundary depends on ρ, J_F is its radial unit vector multiplied by its interpolation weight. For the shared cylinder J_F = q(v).

Let Lᵢ read a retained point or section and Eᵢ extend its residual using the [simultaneous response](#reducing-the-first-simultaneous-system-to-direct-evaluation). For a Keep target Tᵢ, write Jᵢ for its dependence on ρ, zero for a fixed world target. A frozen Move displacement has zero derivative as a **residual**. Therefore

    J_X = J_F + Σ_{i in Keep} Eᵢ (Jᵢ − Lᵢ J_F)
    X(ρ₀ + Δρ) = X(ρ₀) + Δρ J_X

This is a finite identity under the assumptions above. Evaluate a pair consisting of the position and its coefficient of Δρ through the same linear operations. No numerical perturbations or general solver are needed. At a fixed Keep point the two contributions cancel. At a Move point the base dependence survives. The answer can therefore identify why changing a radius will have no effect on a selected point.

At the selected location let P = X(ρ₀) and j = J_X. For the [back-projected guide plane](#the-same-idea-in-a-view) with normal m and constant b,

    Δρ = −(m·P + b) / (m·j)

The denominator measures change per unit radius. Normalising j would lose that scale. The author supplies the correspondence and the permitted dimension. The engine supplies the direction, amount and effects on every dependent property.

The implementation applies the section evaluator to the coefficients of Δρ. Only the chosen radius has unit input coefficient. Translations, fixed positions and frozen displacements have zero input coefficient. Keep every support and station, including zero Move rows that restrict another response. The mark supplies the equation once. Adding a second point correction would change the meaning. If m·j vanishes, the plane condition is either already met or unreachable through this freedom. Check finite segment membership separately. Decline ill-conditioned results, nonpositive radii, invalid depths and failed protections. Re-evaluate the actual candidate, including side locks, projected discrepancy and any other dependencies. Visibility remains a separate question. A changing silhouette, frame or response basis falls outside this derivation.

### Closure and the first implementation boundary

Start with the existing interval domain. A full turn on a cut span has coincident endpoints and two distinct side references. Label that cut explicitly. A periodic surface identifies v = 0 and v = 1. The endpoint-preserving quadratic has opposite derivatives at the two ends and can introduce a crease across a welded seam.

For a periodic point t and a distinct protected point s on the same station, take z = (v−s) mod 1 and a = (t−s) mod 1. Apply the [interval weight](#specify-the-freedom-once) to z with limits 0 and 1 and station a. The response is one at t and zero at s. Its first two derivatives agree across the cut at s. At the shared station the companion response is its complement. The combined displacement lies on the segment between the two residual vectors. This construction needs permission around the whole ring. Respect narrower grants by restricting the support.

For a lone full-ring decision the evaluator chooses the antipode as the zero of the response. A narrower grant is lifted to an interval containing the canonical station. Evaluate each query on the corresponding turn. Explicit topology distinguishes a closed ring from a cut with coincident endpoints.

## Persistent composition

**20 December 2026 · Architectural decision for step 7 · Shared placement, contextual selection, one-way attachments and shared radius propagation compiled in C.**

Select one visible spoke. Moving the spoke, changing its design and making one dimension exceptional are three different decisions. The selection supplies the occurrence, definition, material location and observation frame. The author supplies the intended scope. The engine can compute the transformations, affected occurrences and surviving freedoms.

### Own each decision once

Begin with a design containing named definitions and placed occurrences. The first definition type is the existing editable span in its own frame. An occurrence owns its placement, refers to a definition by stable ID and can own individual exceptions. A definition needs no visible occurrence at the origin. Equal shapes alone establish no sharing.

For occurrence i and material address p = (u,v), resolve the authored inputs of definition D with the exceptions Eᵢ. Evaluate the resulting span in definition coordinates, then place it in the design.

    xᵢ(p) = evaluate(resolve(D, Eᵢ), p)
    Xᵢ(p) = Rᵢ xᵢ(p) + tᵢ

The first placements are proper rigid motions in millimetres. RᵀR = I and det R = 1. Points include translation. Displacements, both material tangents and oriented unit normals rotate by R alone. Material addresses, support intervals, periodicity and radius survive placement. Evaluate an unmodified definition once for identical material queries across its placements.

| Intent through a selection | Retained change | Consequence |
|---|---|---|
| Move this occurrence | Its placement | Its local shape stays the same |
| Edit the definition | One authored input of D | Every occurrence inheriting that input recomputes |
| Set this radius here | One absolute value in Eᵢ | The other inputs still follow D |
| Inherit this radius again | Remove that entry from Eᵢ | The current and future values of D apply |

Use the shared cylinder radius as the first exception. Its key is the radius of the defining cylinder, accessible through either rim. An explicit local value equal to today's shared value still changes future behaviour. Releasing it restores inheritance even if no vertex moves. Report this ownership change separately from the geometric extent. Show which occurrences inherit and which are excepted before acceptance. A request to change every occurrence needs explicit authority to replace any exceptions.

Apply the exception **before** computing Keep residuals, frozen Move responses and guide conditions. Preserve all unrelated decisions and protections. Never write an effective span back as the shared definition. In particular a shared edit made through an exceptional occurrence starts from D. An inherited point Move uses the original displacement against each effective base. A local radius change cannot split the two rims, remove a side lock or weaken a cylindrical requirement.

Keep the observation and the write destination separate. The handle binds the design state, occurrence ID, definition ID and material address. A world request is interpreted through the observed occurrence. Only the chosen input is written to its owner. For example, when a future shared point Move is specified by a world destination Y on a freely placed occurrence, store Rᵢᵀ(Y − tᵢ) − Fᵢ(p), where Fᵢ is that occurrence's effective underlying base. Measuring against the unmodified definition would miss the requested position on an exceptional part.

### From a selected point to placement

For a free placement and fixed orientation, putting p at world position Y in one action gives t′ = t + Y − X(p). A shape target expressed in the placed frame can instead be mapped to Rᵀ(Y − t) while the placement is fixed. Storing that value as a definition Keep makes it travel with the part. A continuing world target has different semantics. Keep the target frame explicit.

The first persistent attachment needs only two material references. Let a be the point of the child that must stay on point b of a parent. Keep the child's chosen orientation. Eliminate its translation by substitution.

    Y = X_parent(b)
    X_child(p) = Y + R_child [x_child(p) − x_child(a)]

The same expression accepts a fixed world Y. The attachment owns translation. Store the references and orientation. Compute translation from the current effective shapes, and share Y at the attachment itself. The point relation leaves rotation free. Retaining the present orientation for display adds no tangency, axis alignment or rotation lock. A one-way attachment lets either shape change without asking the author to recalculate offsets. Evaluate parents before children. Mutual constraints are a separate problem.

### Carry a dimension through a join

For a scalar ρ with fixed rotations and material references, let jᵢ be the [local position coefficient](#from-an-image-mark-to-a-shared-radius) and Jᵢ the world coefficient. For a shared radius, jᵢ is zero wherever a local exception owns that radius. For a free placement Jᵢ = Rᵢ jᵢ. For an attachment,

    J_child(p) = J_parent(b) + R_child [j_child(p) − j_child(a)].

For a cylinder, one evaluation gives both coefficients. In the rim frame the unit field is (cos θ, sin θ, u), where θ follows the signed sweep. A fixed target contributes zero and a fixed offset leaves the base response unchanged. Completion applies the same scalar weights to each coordinate. Given the completed field (x,y,z), the radius coefficient is x e + y (n × e) and the signed height coefficient is z n, with e the rim start direction and n the cylinder axis. If every retained change is an offset, use the unit field directly.

Walk from the selection to the free root, adding the rotated differences above by definition and dimension. A local radius masks only that occurrence's radial contribution. Sum repeated contributions before solving the guide equation. Each nonzero coefficient gives a separate possible edit. Reproject the selected material address on each proposed assembly to check the finite segment.

At the join the child's shape contribution cancels exactly. An occurrence with its own radius can still move because its parent moved. Even when the same definition occurs on both sides, the formula counts each dependence once. It remains a finite affine identity while the underlying responses do. This lets a mark on an attached part determine a permitted dimension upstream through the existing guide equation. Recompute the entire affected placement chain for the candidate.

Keep the evidence frame with its owner. An existing span's camera, guide line and world targets remain in that span's original coordinate system when it is used as a part. A design camera Q observing occurrence i sees the local geometry through Q Hᵢ, where Hᵢ is its homogeneous placement. A live design guide must retain the camera and selected occurrence and update the composed projection when the placement changes. A one-time fit may use the current projection only when placement is fixed during the fit. Otherwise use the world coefficient above. Never duplicate one image observation as evidence for every sibling.

### Native implementation sequence

1. **Shared placement and editing.** Add a design owner around the existing span API. Start with free rigid placements, direct material observations, one-shot placement through a selected point, shared radius and height edits, and setting or releasing one occurrence's radius. Resolve effective spans transiently. A design proposal validates the changed definition and all affected effective spans together. Accept once or leave the design intact. Persist definitions once, occurrence IDs, definition references, placements, explicit exceptions and their provenance. Keep standalone V1–V9 loading and editing. Use a separate design envelope with embedded span records.
2. **Select in context.** Use one inspection camera and depth comparison across occurrences. Keep occurrence identity with the visible triangle. Refine in the selected part's frame by transforming the view through its inverse placement. Bind the resulting handle to the design state, occurrence, definition and material address. Resolve the property owner when an operation is requested. Preview states remain distinct even at the same revision. Reload renews transient states. Stable references survive wherever correspondence survives.
3. **Attach and propagate.** Add the one-way point relation, persistence of both endpoints and the coefficient above. Show direct shape changes and consequential placement changes separately. Keep repeated placement rules as authored relationships when introduced. A single exception must never require reconstructing an entire family.

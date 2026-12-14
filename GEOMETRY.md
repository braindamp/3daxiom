# How an observation can control geometry

[Neuralese](NEURALESE.md) · [Implementation plan](IMPLEMENTATION_PLAN.md)

**14 December 2026 · Mathematical design.** The [native contract](SPEC.md) covers a pair of points and one whole section at a distinct station. One point may carry a [live guide condition](SPEC.md#live-projection-condition). General coupled solves and reasoning about incomplete geometry are proposals. The identities below assume real arithmetic unless stated otherwise.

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

## What survives evaluation

Keep the references, correspondence, base definition, targets, allowed region, rule and protected properties. The derived differences and sampled vertices can be discarded. Evaluate a recalculated target from the underlying base and current inputs. Repeatedly adding corrections to an already modified mesh would turn a persistent design into a history-dependent approximation.

A one-time edit can retain the derived displacement against the base. A persistent target retains the desired property and recomputes the displacement as dependencies change. Binding a target to the very surface being solved can create a cycle. Distinguish a snapshot of the accepted surface from a live source before accepting that dependency.

The algebra describes equalities in exact arithmetic. A finite evaluator must distinguish constraints satisfied by construction from approximate numeric observations and from properties it cannot establish. A preview is an evaluated consequence, never the only record of why the form looks as it does.

For exact endpoint locks, share the defining value wherever possible. Distinguish an incompatible absolute section target from disagreement caused by rounding in two evaluation paths. If the evaluator cannot establish agreement, report that limitation. Only a declared tolerance authorises approximate satisfaction.

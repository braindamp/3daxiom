# 3daxiom · First native surface contract

This is the contract for the first implementation of [observation as control](VISION.md#from-observation-to-control). Its scope is one editable span in a fixed world frame. One identification of a material section serves inspection, creation of a target and revision of that target. The author never has to identify a mesh element.

## What an observation names

A span owns a nonzero 64-bit identity and a positive revision. Its two oriented boundaries A and B are cubic Bézier curves expressed in millimetres. A line uses the same representation with controls at thirds. The input supplies correspondence through the order and parameterisation of the two curves. The engine does not infer a better pairing.

The coordinate u goes from A to B. The coordinate v runs along both curves. Both range from zero to one. A section is the **material curve at fixed u**. A point adds v. Neither coordinate denotes physical distance, a stationary cutting plane or a screen position. A reference records identity, revision and u. Only a reference to the current accepted state can initiate an edit.

## The retained decision

At station a the base section is the pointwise interpolation F(a) between A and B. One interior section can be controlled. Its influence is zero outside a named interval [l,r] with 0 ≤ l < a < r ≤ 1. The [weight function](GEOMETRY.md#specify-the-freedom-once) is evaluated continuously, independently of display samples.

| Operation | What survives acceptance | Effect of replacing a boundary |
|---|---|---|
| Keep | Target curve T in the world frame | Recompute D = T − F(a). The section stays at T. |
| Move | Displacement curve D = T − F(a) in the world frame | Retain D. The section follows the changed span. |
| Release | No active section | The original interpolation rule applies everywhere. |

An edit at the same station replaces its decision. A different station requires explicit release. Replacing the interval can change the union of the old and new intervals. The protected u edges always agree with the current boundaries. Optional locked v sides require both section endpoints to agree with the base exactly. The lock protects the response relative to the current boundaries. It does not forbid an explicit boundary replacement.

## Direct point control

A desired position at a material point can define a section without exposing its Bézier controls. Let C be the currently observed section and let the desired displacement at an interior v be Δ. Translate its two inner controls by the same vector

    Δ / (3 v (1 − v))

Their combined cubic basis weight at v is exactly the denominator. This reaches the requested position in real arithmetic, keeps both endpoints fixed and preserves the difference between the two inner controls. It chooses one particular response out of infinitely many. Near an endpoint the required movement of the surrounding curve can be large. The returned section and proposal remain inspectable before acceptance. Endpoint motion requires explicit editing of a boundary or an unlocked whole section.

Keep and move then apply to the **whole resulting section**. A point does not introduce a second independent constraint.

## Ownership and failure

The accepted span is a value. An edit creates a proposal holding its source and candidate. Only acceptance replaces the source. It requires the same identity, revision and source definition, and advances the revision once. Rendering or exporting leaves the definition unchanged. Transient selections expire on revision changes. A client may explicitly observe the same station again.

Report invalid input, stale reference, protected property, occupied station, numeric limitation and revision exhaustion separately. Missing support for a second simultaneous target is an implementation limit. It implies nothing about the feasibility of the shape. A surface can be finite and still fold, intersect itself or have no enclosed volume. The engine makes no solid or manufacturing guarantee.

## What crosses a session boundary

Retain the two oriented cubics, side lock, identity, revision, influence limits and the target or displacement with its mode. Persist the accepted definition only. Meshes, camera settings, selections, unused curve names and pending proposals are disposable. A new session can inspect and edit the same definition without any conversation history.

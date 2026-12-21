# Neuralese · A thin language for spatial thought

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.** It connects direct expression, direct neural output and shared spatial cognition.

[Vision](VISION.md) · [Implementation plan](IMPLEMENTATION_PLAN.md) · [Geometry underneath](GEOMETRY.md)

**21 December 2026 · Interaction design · See the [native contract](SPEC.md) for what exists today**

> The language should be *hauchdünn*. It should take very little effort for an intelligence to use what it already understands. Having the computer there should also let it understand more.

## What is settled and what remains open

The [direction](VISION.md#settled-direction) is settled. Let the intelligence use its understanding directly in creation and let the consequences become available to its next thought. **The form of the exchange is open to discovery.** The current CLI makes some operations accessible. Its vocabulary tells us what the engine accepts today. It cannot tell us which representation comes most naturally to an intelligence.

Consider three ways an intelligence might know a transition.

| What it already knows | What it should be able to contribute | What the engine can supply |
|---|---|---|
| An exact law for the variation of a section | The law in the relevant frame | Evaluate it and carry its consequences through the design |
| Which change between two proposed surfaces it wants to reuse | The two references, the intended region and what must stay fixed | Recover the difference where correspondence is known and derive a permitted response |
| How several parts of an imagined object relate, with their shapes still open | The relationship and the decisions made so far | Retain them together and expose what can already be evaluated |

These are intended meanings. The [native contract](SPEC.md) defines current support. Making the model derive an equation for the second case would add work. Asking it to describe the first case in prose could lose precision. In all three, protect the distinction between what the author decided and what the engine supplied provisionally.

A future model might learn to read and write a spatial representation that ordinary computation can evaluate. Leave room for that possibility. A vector, a shorter command or a specialised vocabulary earns its place by reducing the work of creating and revising a form while preserving control.

Imagine recognising a line in a photograph and seeing, almost at once, how a surface should flow away from it. The line already exists in the image. The important new information might be what the line means, which side the surface belongs on and how the form changes as it leaves the line.

How much would we lose by asking the model to stop at that moment and devise a modelling procedure?

We want it to be able to give the computer that understanding while it is still useful, see the consequences and continue thinking. Sometimes it will discover what it wants only after seeing the result.

## What “native” can mean here

A multimodal model can recognise a boundary, a resemblance, a repeated structure, a changing proportion or an exception. It can connect a detail in one view with something seen from another angle. It can also reason analytically and invent forms for which it has no image.

These are capabilities we can work with. We have no direct readout of the model's internal visual state. In particular, recognising a contour does not make an exact array of its pixels available to the geometry engine.

**Give the intelligence and the engine access to the same thing.** The computer keeps the source image, any marks and the mapping from the displayed view to that source. The model can identify the relevant part and say what to do with it. When the computer already has the data, the model should be able to refer to it in place.

This principle applies equally to a mathematically defined surface, a previous design, an imagined relationship just expressed, or a particular part of an alternative the computer has shown. They can all be available to the next thought.

## What the language adds

The thin part is the distance from a new understanding to an executable act. It can be as small as a selection when the question is already known. It can be a whole mathematical definition when that is the most direct expression of the idea.

| What the intelligence has in mind | What it should be able to contribute directly | What the computer brings to the thought |
|---|---|---|
| “That is the same feature.” | A correspondence between two references | Continuity across views and the ability to expose disagreement |
| “These belong together.” | A relationship, its direction and any exception | All the dependent geometry, including what happens after a change |
| “This is the shape here.” | A section, a trace, a profile or a function in a known frame | A completion of the surrounding form under stated freedoms |
| “Keep that part.” | The property and extent that matter | Memory of the decision and restrictions on later changes |
| “I can tell which is right when I see it.” | A choice, possibly confined to part of a proposal | Distinct realisations of the unresolved freedom under the same protections |
| “I am unsure what I am looking at.” | Competing interpretations or a question | A view, section or measurement that would distinguish their consequences |
| “I meant the other one.” | A replacement reference | Reconsideration of only what depended on that interpretation |

A small spelling for a long construction procedure would still ask the model to think like the procedure. A tiny universal vocabulary can impose much the same burden if the model has to compose everything from primitives. Let the language grow through reusable, inspectable meanings. Keep the amount that has to be learned and supplied for the current thought small.

## The language works in both directions

### Let seeing establish the vocabulary

An inspection view can introduce a part or a section to the model without sending its definition. A short label on the view can stand for the exact spatial reference the computer kept. When a view is crowded, request the relevant region or resolve a coarse indication to a short selection of plausible features. Keep the original data behind the view.

For geometry we produced, the computer may know the visible occurrence and the place on its surface. For a photograph, a mark identifies evidence. It takes an interpretation to connect that evidence to a physical feature. A line might be a reflection. The system should let the model revise the interpretation itself.

A model need not emit a pixel mask from memory. It can use supplied marks, select among available traces, point approximately when the interface supports it, or describe a distinctive relationship that disambiguates a selection. Where no reliable selection exists, keep the uncertainty visible. Automatic tracing, manual preparation and model interpretation all have costs.

### Let an observation become a control

If an intelligence can ask for a section and recognise that the section should be different, why should it have to discover which construction parameters produced it?

Keep the returned section addressable. Let another curve supply its desired shape. If the design grants suitable freedom, the engine can work out the change around that section. The same principle can turn an image correspondence into a geometric correction when the camera and allowed motion make that possible.

This suggests a way to create an unfamiliar object from imagination, too. **Partial observations of an imagined object can be its first definition.** An intelligence may know how the surface begins, how it ends and the character of a section between them. It should be able to contribute all three together. The computer can treat them as simultaneous facts about one form. No temporary construction or prescribed modelling sequence need cross the interface.

A model that prefers to express a path, symmetry, field or analytic rule should be able to do that directly as those capabilities become available. We will implement one family of responses first. It has no privileged status as the way intelligence thinks about form.

### Help the intelligence make decisions

The return journey should sometimes supply information the model did not have before. Persistent geometry gives the model a place to leave a complex idea, look at it from elsewhere and reason about only the part that matters now.

If several continuations are possible, the computer can vary the unresolved choice while holding known properties fixed. A model can select a result, keep only a local quality or ask where the possibilities differ most. The selection becomes a reference to the actual proposal and the freedom that produced it. It need never be translated back into a guessed list of parameters.

Where two interpretations of evidence remain credible, seeing where their predictions diverge may tell the model which part of an existing video to inspect. Where a geometric change cannot explain a visual discrepancy, identifying what else could explain it can prevent an unnecessary edit. These are ways the computer can enhance reasoning.

## What actually crosses the boundary

One working proposal is to let both sides refer to the same evolving design. **Transmit the new decision and let the existing context supply what has already been decided.** The model can contribute many related facts together. It need not issue one command per fact.

The distinction below concerns information, independent of how it is encoded.

| Already shared | New contribution | Retained by the computer |
|---|---|---|
| An open choice with displayed alternatives | The selected reference | The underlying definition, scope and remaining freedoms |
| An observed property and an authorised way to vary it | The desired value or another reference | The change that satisfies it and the properties held fixed |
| An existing design with named roles | A new dependency or changed source | The corresponding updates throughout the design |
| Nothing yet | As much of the spatial idea as the model knows | Relationships, open questions and any explicit completion assumptions |

A reference can be shorthand for substantial information. Its meaning must survive the round trip. A material point on a surface, a fixed position in the world and a pixel under a camera may coincide now. They part company when the object or camera moves. Retain the chosen meaning. A view selection can resolve to a material point once or remain a condition in that view.

A source can supply a value once, remain a live input, provide evidence with uncertainty, or express a requirement. A measurement alone grants no permission to edit its source. A target that already happens to be met can change the future behaviour of a design.

### A first concrete proposal for the exchange

Let a returned observation carry the context needed to complete the next expression. The names below describe roles. Their spelling can change.

    observe(subject, property)  →  observation
    observation.keep(target)    →  proposal
    observation.move(target)    →  proposal
    proposal.accept()           →  revision

With **keep**, the target continues to govern the property as its surroundings change. With **move**, the system derives a change now and retains that change in the agreed frame. A target may itself be a reference. Acceptance can be included in the original request when the author has already decided. The steps describe meaning and impose no minimum number of messages.

For creation, the author can bind a target to a property of a form that is still being defined. The observation and the target address the same property whether the computer has drawn it yet or not.

The smallest useful message can be even smaller. If the computer has already asked which source should supply a particular property, the answer can be the source reference alone. The pending question supplies the operation, subject and scope. The model remains free to reject the premise or express a different intention.

The first surface implementation will expose a section attached to the surface itself. A section made by cutting with a stationary plane behaves differently as the surface moves. A short reference saves work only if the model can tell which meaning it carries.

### What acceptance commits

The reference determines the scope of the decision. Its lifetime determines what happens after the next change. Keep those choices independent. The [native contract](SPEC.md#direct-point-control) now distinguishes point and whole-section decisions. The first [live guide condition](SPEC.md#live-projection-condition) governs a projection. Visibility and general proposal selection remain open.

| What the intelligence adopts | What must survive a later change |
|---|---|
| A position for a material point | The point stays there. The surrounding curve may be completed again. |
| A displacement for that point | The offset from the underlying base stays fixed in the agreed frame. |
| A section from a proposal | The selected curve governs the section. Other properties of the proposal remain provisional. |
| A continuing match to a marked line | The projection condition remains active under the named camera, correspondence and permitted motion. |
| A one-time placement using that line | The agreed result or displacement survives. Changing the mark alone does not move it again. |

A photographic mark can also be evidence with uncertainty. The author may correct its interpretation, or deliberately depart from the photograph. Retain the source and the interpretation separately. Distinguish an inferred position from permission to adjust it.

When accepting a proposal, retain the decisions in scope, their protections and the rule used to complete the remaining shape. Show any consequential assumption before acceptance. A later decision may replace a provisional completion. It must not silently release a previous commitment. Where a point lies on an already retained whole section, make the need to revise that section explicit if they disagree.

Let a proposal carry its own identity as well as the accepted revision it came from. Two alternatives can share a proposed revision number. A selection from one must remain bound to that alternative. Reconcile the selected property with the current design before committing it. A stale or ambiguous selection leaves the accepted state intact.

### Keep the machinery on the computer

There is a difference between the information a computer must maintain and the information the intelligence must repeatedly send. Identity, scope, units, frames, revisions, dependencies and permissions must be precise. Where the active reference already determines them, the adapter can supply them. Require an explicit choice when two meanings would lead to materially different effects.

A first implementation can use typed operations behind a small context-dependent interface. An observation can carry a short reference to its available actions. Choosing one may require only the new operand. This avoids loading a catalogue of every operation into context. There must also be a way to introduce a new relationship, expression or definition outside the offered choices.

The model can use spatial language, structured output or mathematical expressions according to the task. Free prose remains useful between the person and the model. The part handed to ordinary computation must resolve to known meanings. A hidden second model interpreting a vague instruction would add the very translation cost we hope to remove.

## Where the remaining shape comes from

One exact section leaves infinitely many surfaces possible around it. Asking what else is allowed to change is as important as naming the target.

| Source | Contribution |
|---|---|
| Intelligence | The new shape, correspondence, intention or judgment |
| Shared design | Existing relationships, where movement is allowed and what must remain true |
| Geometric definition | How to complete the remaining freedom, including how far a change spreads |

A completion rule can be inherited, supplied directly, selected from alternatives or proposed as an assumption. Its consequences must be inspectable and replaceable. Let an unresolved property stay open where it has no bearing on the current question. Do not silently turn an aesthetic adjective into an exact geometric guarantee.

The [first mathematical design](GEOMETRY.md) derives two concrete ways to put this into ordinary code. One connects partial knowledge into a surface and lets a section remain directly editable. The other turns a correspondence in a view into a permitted spatial movement. The formulae belong beneath the language. A model should be able to reach them when it wants precise control and otherwise use their consequences.

## The architectural decision

**Build the shared references and the ability to act on an observation together.** A reference without a geometric consequence is only a label. A geometry routine without an addressable result leaves the model to reverse-engineer its own work.

We will keep the first implementation small enough to see exactly what the intelligence still has to do. We will preserve the option that an existing evaluator with a thin extension suffices. We have made no claim yet about efficiency, model preference or the superiority of a new language.

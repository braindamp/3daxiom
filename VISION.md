# 3daxiom

**Before any planning step, read [PLANNING_CONTEXT.md](PLANNING_CONTEXT.md) in full.** It preserves the two research proposals for making a model’s own spatial state executable.

> We want to make the act of expressing a three-dimensional understanding almost indistinguishable from the act of constructing it.

Imagine an AI looking at a photograph of a wheel. It recognises five instances of the same twisted spoke, each flowing from the hub into the rim. At that instant it already knows something extraordinarily useful about how to build the wheel. **How much of that understanding can we make executable while it is still in that form?**

Now imagine the AI looking at the result. It can see that the spoke meets the rim too abruptly. **Can it act on what it sees as directly as it could express what it imagined?**

These two questions define 3daxiom. **The innovation we are pursuing is the interface between intelligence and geometry.** We call its two-way language **Neuralese**.

## Settled direction

**Our objective is to minimise the distance between what intelligence understands and what it can make computationally real, while extending its ability to understand, investigate and refine that reality.**

**The ultimate objective is no distance between understanding and existence.**

Our continuing task is to shorten that distance in two ways. **Translation** asks how many times an intelligence must recast what it understands before the engine can act on it. **Implementation** asks how many construction steps and calculations the engine needs to make that understanding real. For the wheel, can the model express the repeated spoke directly? Can the engine then compute its shape once and reuse it in all five places?

If models gain more direct access to their own internal representations, we may be able to eliminate further translations, explicit instructions and even some construction calculations. Keep asking which steps can disappear. Neuralese and the engine itself should both become *hauchdünn*, retaining only what is needed to turn understanding into precise, persistent, editable computational reality.

**Wherever possible, let the intelligence reason with the very representation the engine can execute.** This is the direction behind the [four founding principles](README.md#four-founding-principles). It has guided the project from the beginning. Which representations best achieve it remains an open research question.

When the intelligence imagines the wheel, it may already understand that the five spokes share a design before it knows the profile of even one. That relationship should be able to exist, guide further thought and govern the emerging wheel immediately. If the intelligence later recognises the right transition in a proposed spoke, that recognition should be usable directly too. Neither act should require it to devise a construction history.

**Creation from imagination has equal standing with reconstruction from evidence.** Ask what the intelligence must still invent before it can see a first realisation. Then ask what it must reconstruct to change what it sees. Progress on the return journey can leave the entire outward journey untouched.

Neuralese is the name for this two-way capability. Its most direct expression may be a reference, a relationship, a visual contribution or an equation. Human language, mathematical notation and modelling commands are optional ways of conveying understanding. An engine that needs equations can often derive them itself. A future model might learn spatial representations that the engine can evaluate directly. We have no basis for assuming access to such a representation today.

The aim of [learning from feedback](#learning-to-anticipate-the-result) is to improve the next act of creation. A shorter path between a spatial decision and its visible consequence may help intelligence learn what that decision will look like, even in an unfamiliar object. Whether this reduces corrective work is an open question.

**On resuming development**, take this direction as the starting point. Use [the current handover](LIVE_HANDOVER.md#resume-here) to find what remains difficult and [the implementation priorities](IMPLEMENTATION_PLAN.md#choosing-an-increment) to judge proposed work. The examples below explore possible ways to realise the vision.

## Think and create in unison

> **Everything an intelligence can bring to understanding an object should be available to the act of creating it.**

A roofline in a photograph can evoke a period, a design tradition, the cars that came before it and the ways people then worked with glass and metal. At the same moment the intelligence may be considering headroom, the structure around the doors, how the panels were joined and which requirements applied when the car was made. Each can change how it interprets the very same line.

We want that whole understanding to shape one car as it takes form. A change in the apparent age of the car might revise the inferred construction of its pillars. A newly visible joint might cause the intelligence to reconsider both the construction and the date. Through Neuralese, thinking about what the object is and creating it in three dimensions should become one continuous act.

**Use all relevant knowledge together. Keep the grounds for each conclusion distinct.** A model's knowledge of comparable cars can suggest what lies behind a panel. A generated view can help it imagine a possibility. A drawing of this particular car can correct both. The accepted shape should remain editable throughout, with the origin and uncertainty of its details intact.

### A world that can behave

The same ambition applies to processes. If the intelligence understands why sand lifts from a dune crest in the wind, it should be able to give that relationship to the world. The wind, the shape of the ridge and the properties of the sand can then govern where grains move. For water, knowledge of flow can inform both the movement of the surface and the way it catches the light.

A car should be able to exist in the design as an assembly of parts, with joints, materials and internal structure that contribute to its behaviour. The intelligence should be free to bring all of that understanding to the same object it sees from outside.

> **The software should be as efficient as possible while imposing as few limitations as possible on what intelligence can create.**

**Create first.** Pursue the full capability without designing around a particular machine. Hardware may eventually be the remaining limit. Reaching that limit is never a goal or a measure of success.

## From observation to control

> **Anything the intelligence can observe should potentially become something it can control directly.**

If I can recognise that a surface has the wrong curvature, why should I have to discover which modelling operations originally generated it? If I can indicate the desired shape, the system should be able to calculate the necessary changes wherever the permitted freedoms allow it.

The intelligence should be able to point to **the very thing it just observed** and say how it should differ. The computer should remember what that observation refers to, what may change around it and what must remain true. The same reference should carry the intention through perception, correction and renewed inspection.

*Potentially* matters. Seeing a defect does not tell us which change is right, or even whether the geometry is responsible. Where the design leaves a real choice, show the intelligence what it needs to decide. Where a protected property prevents the change, expose the conflict. Keep the intelligence free to think about the result.

## Preserve undecided freedom

> **Preserve exactly what the intelligence has decided, and preserve the freedom in everything it has not decided.**

Imagine marking the height of the roof at one place. The computer can show a plausible roof through that point. Later, a photograph reveals how the roof meets the rear window. The computer should be free to reconsider the curve it supplied while keeping the height we chose. If we deliberately adopted the entire curve, that second request has a different meaning.

A useful provisional shape lets us keep thinking. Give the author a way to adopt just the property they recognise in it. Keep the rest open within the existing relationships, permissions and protections. Sometimes every admissible completion already agrees on the answer to our next question. Give that answer without requiring a decision about the rest of the object.

The [Neuralese proposal](NEURALESE.md#what-acceptance-commits) describes how to express that choice. The [geometric design](GEOMETRY.md#reasoning-with-incomplete-geometry) describes how to recognise an answer that is already determined.

## 1. Returning to the original objective

A person should be able to describe something, point to it, sketch it, photograph it, film it or combine all of those. They should be able to say *this is the car, this is the landscape, this is how the road should feel, and this little piece has to fit the track on my desk.*

The human can stay in the world of intentions, examples and judgments. We want the AI to stay as close as possible to its understanding of that world, too.

Consider what can happen between recognising the wheel and producing it. The model translates the image into a verbal description, invents a construction strategy, writes a program against a modelling API, chooses an order of operations, calculates intermediate coordinates and interprets the resulting geometry. Then it sees a defect in a render and has to work backwards through those choices to find what to change.

A great deal of intelligence can be spent recovering information the model had at the beginning.

Neuralese should shorten that path to a single loop.

```mermaid
flowchart TD
    A["Multimodal intelligence"] -->|Neuralese| B["Executable spatial representation"]
    B --> C["3D result"]
    C --> D["Visual and geometric feedback"]
    D -->|Neuralese| A
```

The AI expresses a spatial understanding. An expression is executable when the computer can act on its meaning, whether by constructing something, solving for a choice, predicting a view or exposing a conflict. What comes back changes the AI's understanding, and the next expression can be as small as the change of mind.

The computation underneath may be formidable. The distance the intelligence has to travel should be exceptionally short **in both directions**.

Ultimately, moving from *show me the other side* to *change that transition*, *give me a section through it*, *let me drive it* or *make the part that fits here* should feel like continuing one thought about one persistent world. That is what it would mean for 3D modelling to become a natural modality of intelligence.

## 2. What would a language close to the model look like?

We have no direct access to an existing model's internal activations. We can discover which forms of expression let it preserve spatial understanding with the least translation, error and effort. That gives “close” a meaning we can investigate with the models available to us today.

Start with what the model can recognise in the wheel. There is a whole and there are parts. There is a common axis, a repeated relationship, a family resemblance, a direction of twist, a changing section, a particular quality of transition and perhaps a single exception. Those observations contain a surprising amount of construction information.

Here is a sketch of the meaning that might cross the boundary. All examples in this document are thought experiments. Numbers are illustrative.

```text
wheel
  hub and rim share an axis
  one spoke connects hub.outer to rim.inner
    section tapers towards the rim
    twist 12 degrees about the spoke's length
    blend into both supports
  five equally spaced instances around the common axis
  one valve opening between the first two spokes
```

The AI has made a structural decision. There is **one spoke design** and there are **five occurrences**. That is useful even before we know the exact profile. Once the profile, attachment and initial orientation are known, the engine can place every occurrence. If the rim grows, the ends still belong on the rim. If the count grows to seven, the valve opening stays singular and its placement rule still has meaning.

The word *blend* leaves choices open. An existing definition might supply the transition. A photograph might constrain its profile. The designer might specify a radius or demand continuity of curvature. We should be able to add exactly the missing information at the place it belongs, without restating the wheel.

This is the division of labour we want to keep testing.

- **The model** identifies what matters, proposes structure, recognises correspondences, chooses between meaningful alternatives and judges results.
- **The engine** retains those decisions, computes their consequences, fits permitted unknowns and exposes what remains unsatisfied or ambiguous.
- **The person** supplies purpose, evidence and judgments that only they can provide. The system should make good use of each one.

Whenever we design an instruction, ask *why did the AI have to work that out?* Sometimes the answer reveals a genuine design decision. Sometimes it reveals missing mathematics. Sometimes it reveals that we threw away a relationship two steps earlier.

## 3. Three kinds of compression

| Kind | What gets shorter | Example |
| --- | --- | --- |
| Syntactic | The spelling of an instruction | Abbreviate the name and arguments of a cylinder. |
| Geometric | The description of a construction | Define a tread element once and repeat it 120 times. |
| Semantic | The distance between understanding a relationship and making it work | Attach a shoulder to the outside of a track and keep its running surface flush. |

All three can help. **Semantic compression is where we should concentrate our most original work.**

Suppose the world already contains a measured bend, a definition of a shoulder and a physically tested connection for this family of parts. The AI might only need to contribute this much new information.

```text
shoulder follows bend.outer
  width 60 mm
  top flush with bend.running_surface
  use the tested interface for this bend
```

The boundary carries curvature, length, direction and elevation. The attachment determines placement. The width and the local frame determine an outer edge. The interface supplies the relevant mating geometry. The shoulder definition may already know how to close the section into a solid. The same surface can be sampled by a vehicle or shown to a customer.

Every omitted detail has to come from somewhere. It can follow from a relationship, come from a named definition, be fitted to evidence, remain open, or be introduced as an explicit assumption. If the tested interface is missing, the phrase *use the tested interface* should reveal that gap immediately.

### Two geometrically identical shoulders

Make one outer edge by copying the curve that happens to lie 60 mm outside this bend. Make another by stating that it must follow the bend at 60 mm. At this moment every measured point and every rendered pixel could agree.

Now substitute a bend of a different radius.

Only the second description already contains the answer to what should happen next. The first preserved a shape. The second also preserved a piece of understanding.

That distinction is central. A compact expression earns its power when it captures **why the geometry is the way it is**. The next edit tells us whether we succeeded.

## 4. Move freely between a concept and its mathematics

The easiest way to get a spectacularly short description of a wheel is to add a command for exactly that wheel. The interesting test comes when someone wants a wheel we have never seen, or points to a form we have no name for.

We need to be able to work at several levels in the same expression.

| Level | What is available there | Example |
| --- | --- | --- |
| 5 · Concept | A reusable whole with meaningful choices | Wheel, road, shoulder, tree |
| 4 · Structure | Parts, roles, boundaries and exceptions | Spoke, track edge, branching stem |
| 3 · Relationship | What belongs together and how it should change | Connects, follows, repeats, conforms |
| 2 · Geometry | A precise construction where it matters | Profile, curve, sweep, surface, field |
| 1 · Mathematics | Numerical and functional control | Quantity, vector, local frame, function, transformation |
| 0 · Execution | How the computer carries it out | Algorithms, evaluation order, storage |

These are levels of explanation. A model can start anywhere it has useful information. Routine authoring should rarely have to reach execution.

Consider a wheel whose spokes divide like branches near the rim. Keep the hub, rim, axis and repetition. Open the definition of one spoke. Replace its outer third with two branches. Control one branch with a curve from a sketch. Specify the section precisely at the fork. Inspect the result on all five occurrences. If it works, give the branching construction a name and use it in another design.

**The ability to descend into detail and the ability to turn that detail back into vocabulary belong together.** We want to define new concepts in Neuralese itself wherever the existing mathematics permits. A useful definition should expose its inputs, assumptions, editable parts, guarantees and limits. A later model should be able to rely on it, open it, specialise it or challenge it.

This is how the system can learn from work without training a neural network. A hard-won construction, a corrected misunderstanding and a verified interface can become durable, inspectable knowledge. Future reasoning can start one level higher.

## 5. Images themselves should be valid operands

Suppose an AI can see the exact line it wants in a photograph. Why ask it to turn the line into words, guess a list of coordinates and transmit the list so a computer can try to reconstruct the line?

Let the model **refer to what it sees**. The act of identifying a correspondence can be the modelling instruction.

```text
use the wheel centres and known wheelbase to constrain the side view
fit the projected bonnet profile to this boundary in that view
use this interval of the video to distinguish the crease from a reflection
preserve the measured mounting points
show where the other views disagree
```

The AI supplies the interpretation, correspondence and limits of the fit. The image region, the camera estimate, the frames and the measurements participate in the computation directly. The engine can trace, project, fit and compare. A sketch, a depth sample, a section of existing geometry or a physical measurement should be equally usable where it carries the right information.

This is a deeper opportunity than finding a compact spelling for a curve. **An entire translation can disappear.** As multimodal models improve at identifying what matters, the very same spatial machinery should become more powerful.

### What did the image mean?

The same photograph can have very different roles. *Reconstruct this car* makes the image evidence. *Give my car this stance* makes a selected proportion a design target. *Make this feel like a pencil drawing* makes the marks a guide to appearance. Those intentions justify different changes to the world.

An outline in one view constrains a projection. Its contributing points on a curved surface can change with the camera. A dark line might be a panel gap, paint, shadow or reflection. Geometry, material, light, surroundings and camera can explain overlapping parts of the same image. We need to be able to revise the interpretation itself.

Imagine two plausible rear wings that agree in the side photograph. One curves across the width of the car. The other is straight. Project both into candidate views and find where their predictions separate. Look for that angle in the supplied video. If it is missing, ask for the one view or measurement that would settle a consequential choice. Keep both possibilities if the distinction can wait.

This is **active perception**. A provisional 3D understanding helps decide what to look at next. A new observation improves the 3D understanding. The return journey begins before the object is finished.

### The same connection must work in reverse

A rendered image should be a way back into the world. Point to a visible part of a spoke and recover the object, the occurrence, the surface location, the definition that produced it and the choices that govern it. Ask for a normal, a section or a curvature plot only when it would help. Pick out a reflection and investigate lighting and material as well as shape.

A photograph starts with uncertain correspondences. A render from our own world can supply known geometric correspondences for its visible surfaces. Linking the two lets an AI ask a genuinely useful question about a picture.

> Which of the things I can still change would explain the difference I am looking at?

The answer might be a control on a surface, an incorrect camera, a mistaken identification, several competing explanations or a need for more evidence. A useful answer preserves those distinctions.

## 6. One spatial memory, several ways to represent it

What intelligence needs to communicate and how a computer evaluates it are separate design problems. An AI can know that two surfaces must meet with a common tangent plane before choosing any particular surface technology.

3daxiom should remember the world between reasoning steps and across sessions. A fresh model should be able to find the wheel, establish what controls its arch, see which measurements support it, discover unresolved choices and predict the effects of moving the axle. It should be possible to do that without replaying the conversation or loading every vertex into context.

The persistent understanding includes identities, reference frames, definitions, dependencies, constraints, evidence, decisions and alternatives. It should survive changes in viewpoint, display resolution and evaluator wherever the intended correspondence survives. If a feature splits and its old identity becomes ambiguous, report that ambiguity before applying the next edit.

### Authority belongs to a property

The intelligence can consider all these aspects in unison. This table identifies what can substantiate a claim about each one.

| What we care about | What we should consult or preserve |
| --- | --- |
| Identity and intent | The named object, its roles, relationships and design decisions |
| Dimensions | The relevant measurements, units, tolerances and geometric definitions |
| Physical compatibility | Mating geometry, allowed variation and evidence from real fit tests |
| Appearance from a view | The reference, camera, geometry, materials, lighting and surroundings |
| Driving behaviour | The surface and contact properties together with a stated simulation model |
| Artistic expression | The chosen qualities of the reference, including deliberate departures from physical realism |

A circular rim can remain a circle while a distant car uses a coarse mesh and a close inspection uses a finer one. A simulator can query a continuous road surface independently of the triangles being drawn. A dune may be a height field, a seat a subdivision surface, and a tree a branching structure with procedural foliage. A drawn landscape may need a particular projection to preserve the artist's composition.

A generated preview might introduce a convincing extra connector. It has no standing as evidence of physical fit. A precise solid can still miss the character of a drawing. The question is always *which property are we promising to preserve, for which use, and how can we tell?*

### What the different representations owe each other

We need a common way to identify a feature, locate it in a frame, declare the properties required of it, evaluate or inspect those properties, report approximation and trace a result back to its controls. An evaluator can choose a supported method when the relevant guarantees survive. If a conversion would lose a meaningful property, make the loss visible while there is still a choice.

Keep the origin of a value separate from the freedom to change it. A measured dimension carries a source and uncertainty. A derived dimension inherits dependencies. An inference is an estimate from evidence. An assumption fills a gap. An invention is an intentional contribution. Any of these can matter enough to protect during a particular edit.

A designer may insist that an invented silhouette stay fixed. A later drawing may correct a measurement. Replacing the evidence should reveal what depends on it and which previous conclusions need checking again.

Build the representations that real cases need. Keep the intelligence-facing meanings stable enough that adding a new way to evaluate a form does not force the AI to relearn how to express the relationships around it.

## 7. Optimise the return journey as aggressively

If creating a model takes 100 tokens and understanding the failure takes 10,000, we have barely shortened the journey. Feedback is half the language.

The most useful return is the smallest observation that lets the model make its next good decision. Sometimes that is a number. Sometimes it is an overlay, a moving highlight, a section, a comparison between alternatives or a single unresolved choice.

| The AI asks to… | The engine should be able to return… |
| --- | --- |
| Create | What exists now, its identity and any choices still open |
| Relate | What follows what, in which direction and over what extent |
| Constrain | What holds, what conflicts and how much freedom remains |
| Modify | What changed, what stayed fixed and which dependants were affected |
| Investigate | The relevant fact or view and a path to the responsible definitions |
| Compare | Where the discrepancy is, how large it is and what the comparison used |
| Correct | What improved, what remains and any new consequence |

The same reference ought to work in a request, a returned observation and a correction. That continuity may save more work than any abbreviation.

### Sometimes choosing is easier than describing

An AI might recognise the right transition between a bonnet and a fender the moment it sees it, yet struggle to prescribe the curve in advance. Let it ask for a few deliberately different transitions within the same dimensional constraints, shown under a moving band of light. It might point to one and say *keep the way this begins, but let the highlight finish as it does in the second version.*

That comparison contains design information. The two trials, the selected regions and the protected dimensions can be operands in the next expression. The engine can try to satisfy them together and show where they conflict. **Feedback can help intelligence form an intention it could not fully specify at the outset.** This matters as much for creating something new as for reconstructing something that exists.

### A change that starts with a human request

A person points at the shoulder beside a bend in a track photograph.

> Widen this shoulder by 10 mm through the middle of the bend. Keep both ends, the track connection and the running height unchanged.

The reference shows the original part. Its edge helps establish the starting shape. The requested widening gives us permission to depart from that edge. Fitting the revised part back to the entire photograph would quietly undo the design.

1. **Identify.** Link *this* to the particular shoulder and *middle* to distance along the bend. Identify the width direction in the local track frame. Preserve the existing width function as the baseline.
2. **Propose.** For a first preview, add 10 mm over the central fifth, leave the first and last fifths untouched and ease between them. The extent and taper are visible design choices. The amount and the protected properties come from the request.
3. **Evaluate.** Derive the new outer boundary from the track. Check the full extent of both protected regions, the mating interface and the running surface. Compare the edited silhouette with the old one and test the resulting solid against the intended print setup.
4. **Return.** Show an overlay of the changed strip with the following information available against the same shoulder.

   ```text
   shoulder.right · proposed revision
   middle width       60 → 70 mm
   ends, mate, height unchanged
   solid              closed
   print              exceeds bed by 12 mm in selected orientation
   candidate split    148 mm along the bend
   ```

5. **Decide.** The next question is whether a different orientation works, or where a joint could go without harming the connection or the running surface. The AI can investigate those choices directly. The agreed width need never be reconstructed.
6. **Verify.** Recheck affected properties, show remaining discrepancies and retain the accepted design separately from any unverified print proposal. A closed solid alone says little about fit on a real piece of track.

A later request might say *start the widening a little earlier on entry*. At that point the AI should be able to move the start of one transition while keeping the exit, maximum width, attachments and every other bend intact.

There is a second test hidden here. If the person instead says *I meant the other side of the road*, the correction is a change of **reference**. Changing the geometry of the first shoulder more skilfully will never fix it. Neuralese has to let the model revise what it meant as readily as it can revise a number.

Keep the detail available behind a short answer. Never compress away a failed requirement, an important assumption or a consequential unknown.

### A change that starts with the AI seeing something

Return to the wheel in the opening paragraph. The transition looks wrong at the top spoke. We can now complete the original thought.

> **AI** — The highlight breaks here. Show me the same place on the other four spokes and a section through the join.
>
> **3daxiom** — All five occurrences use this join. Their sections agree. The surfaces meet tangentially, but the curvature changes abruptly at the rim. The current view catches it clearly on just one spoke.
>
> **AI** — Try a continuous change of curvature there. Preserve the rim profile, spoke outline in front view and attachment width. Compare under the same light.
>
> **3daxiom** — The trial satisfies the join and width conditions. The front outline moves outside its allowed band here. The section shows where the blend runs out of room.
>
> **AI** — Allow the transition to begin earlier along the spoke. Keep the outline protected. Show both versions as the light moves.

This is the kind of exchange we want to make possible. A visual judgment entered at the level of a particular occurrence. A geometric observation led back to a shared definition. A conflict exposed a remaining design choice. One correction could improve five joins. The model never needed to name a patch index, compute a control polygon or reconstruct the wheel.

Had the sections been smooth and the break travelled with a reflection in the environment, the productive next step might have been to change **nothing at all** about the wheel. The value of feedback includes the edits it prevents.

### Learning to anticipate the result

**Can each round of feedback teach the intelligence enough to need fewer rounds next time?**

The closer the spatial representation comes to the way an intelligence conceives a form, the easier it may become to connect a visible consequence to the thought that produced it. Every construction choice introduced in translation makes that connection harder to see. If the same concept shapes both what the intelligence imagines and what the engine builds, the intelligence may already have a good sense of how the result will look before it sees a render.

Consider the spoke again. The intelligence imagined a highlight flowing smoothly into the rim. It saw the break, changed how the curvature eased into the join and watched the highlight travel across it. What could it learn that would help it imagine a transition on a car bonnet it has never seen? The transferable knowledge may lie in how a change of curvature shapes a moving reflection under particular lighting.

For future versions, explore how such experience could refine the underlying spatial concepts themselves, through reusable definitions or eventually through model fine-tuning. One sign of progress would be a closer first realisation of an unfamiliar form, with fewer corrective views and the same freedom to edit it. Inspection remains valuable wherever the world can still surprise us.

## 8. How will we know whether we have achieved Neuralese?

**A language is closer to our intended Neuralese when an AI can translate its understanding into a correct, editable geometric result with less intermediate work.**

The unit of comparison is a whole task. Begin with the same evidence and intent. Establish what counts as success before comparing approaches. Create the result, inspect it, find a defect, correct it and make a previously undisclosed change. Ask a fresh model to continue from the saved world. That last step tests how much understanding actually survived.

| What to examine | What to record |
| --- | --- |
| Cost of entering the language | Documentation, examples, tool descriptions and prior definitions required in context |
| Work on the way out | Generated tokens, intermediate construction choices, explicit arithmetic and manual transcription |
| Work on the way back | Feedback tokens, images and their cost, calls, retries, corrections and human intervention |
| Quality | First-pass validity, dimensional error, visual discrepancy in relevant views and unresolved requirements |
| Control | Success on the next edit, unintended changes, preserved constraints and ability to inspect the cause |
| Reach | Unfamiliar forms, unexpected combinations, transfer between models and success after context is lost |
| Practicality | Elapsed time, compute and memory, reported separately from the work asked of the AI |

Compare alternatives at matched quality and control. Record failures as failures, including attractive results that break a required property. Keep costs visible separately where units differ. Use observable decisions and exchanges as evidence of effort.

A fair experiment should distinguish **discovering a construction** from **using it again**. Record the work of defining a new concept, then measure what it saves on subsequent variations. Give competing approaches equivalent information. A command containing the answer to one benchmark tells us little about generality.

### Experiments that could change our minds

- Give the same evaluator a conventional construction, a relational description and a structured expression of the same intent. Change only the spelling in a separate comparison. Find out which improvements came from meaning and which came from notation.
- Let the same model refer directly to a curve in an image in one trial and transcribe it in another. Include the cost of identifying the region, correcting correspondences and checking a view withheld from the fit.
- Hold the forward expression fixed. Vary what comes back after a deliberately introduced defect. Find out whether a small labelled crop, a discrepancy tied to a feature, a section or a combination leads to the right correction most reliably.
- Introduce a branching organic form without a ready-made concept. See whether the same language can express it, preserve a local exception and package what was learned for a second unfamiliar object.

Use available models such as ChatGPT and Gemini. Repeat with new examples and different sessions as resources allow. If a terser dialect takes more explanation, a higher-level concept hides an essential choice, or a richer observation reliably removes several rounds of correction, follow the evidence.

The strongest result would be that **as the world grows more complex, the work of expressing a local change stays close to the complexity of the change itself**. A request to move one transition should cost roughly the same intelligence whether the shoulder is alone or part of a complete desert circuit.

## 9. What to work out next, from first principles

**Design the exchange before designing the machinery.** When a new spatial intention is hard to express, set implementation languages, storage, rendering algorithms and the choice of geometry kernel aside long enough to identify the missing meaning. Bring in a car, a track or an organic form when it can expose a weakness in our thinking.

Start with a blank page. Suppose the intelligence and the computer already share a world. One of them has just understood something new. What, exactly, needs to cross the boundary for the other to make use of it?

### Try to remove information until meaning breaks

Take the phrase *the lip follows this edge*. Now consider four intentions that could produce exactly the same geometry today.

| Intention | What should happen tomorrow? |
| --- | --- |
| Use the edge as a starting outline | The lip keeps its shape when the source changes. |
| Keep the lip attached to the edge | The lip follows subsequent changes to the edge. |
| Make both parts meet | Either part may move within its allowed freedom to satisfy the joint. |
| Use the visible edge in the photo as evidence | The projected lip should agree within the uncertainty of the observation. A better camera estimate may change the fit. |

A coordinate list can be identical in all four cases. Even the verb *follow* can hide the difference. What matters here is the distinction between copying, depending, jointly satisfying and observing. Losing that distinction forces an intelligence to make the decision again later, often without the evidence that originally justified it.

Now reverse the exercise. If the attachment already determines every point of the lip, try removing all the points from the exchange. If the image already contains the outline, try removing the transcription. If a failure already names the responsible relationship, try removing the construction history from the response. Keep removing work until the next meaningful decision would become harder or less reliable.

This is how we should search for the smallest **useful** vocabulary. A small set of mathematical primitives might be enough to compute everything and still be exhausting for a model to use.

### A first hypothesis to challenge

**The natural unit of expression may be a change to the shared understanding of the world.** That change could introduce an object, bind a reference, establish a dependency, restrict a choice, designate evidence or revise an earlier interpretation. Its size may bear very little relation to the amount of geometry it generates.

Investigate the needs below before settling on any list of instructions.

| Question the model must be able to answer | Distinctions worth testing |
| --- | --- |
| What am I talking about? | Whole, definition, occurrence, feature, region in a view, region along a path |
| What do I know about it? | Identity, structure, quantity, unit, frame, provenance, uncertainty |
| What determines what? | Shared definition, one-way dependency, mutual constraint, observation, exception |
| Where does choice remain? | Fixed property, bounded freedom, preference, hypothesis, unresolved decision |
| How can I be precise here? | Local profile, field, transformation, mathematical expression, reference to evidence |
| How do I find out whether I am right? | Query, view, comparison, prediction, consequence of a proposed change |
| What exactly am I changing? | A value, a relationship, one instance, the family, the interpretation or the evidence |
| What can we understand once and use again? | A reusable definition with explicit scope, controls, assumptions and checks |

A first test of execution semantics follows from this. With one determined answer, compute it. With several admissible answers, preserve the freedom, use an explicit preference or show alternatives. With missing evidence, identify what the evidence would decide. With conflicting requirements, expose the conflict and keep the last accepted state available. Distinguish all four from the engine simply being unable to establish an answer.

Those distinctions should matter only where they affect the present question. An unknown wall thickness can leave the silhouette completely determined and the print unresolved. We want the AI to be able to carry on with the part it understands.

### Put the hypothesis under pressure

Here is a first pass at the experiment. Read each row across as a tiny conversation. Then imagine what would happen if the engine kept only the visible surface at the end of the first column.

| What the intelligence expresses | What needs to come back | What the next act reveals |
| --- | --- | --- |
| Repeat this spoke around the hub. Put one valve opening in the first interval. | Selecting a spoke shows its siblings and the shared definition. Selecting the valve shows its separate placement rule. | Change the count to seven. Repetition and the exception have different scopes. |
| Fit this panel to the outline in the side view while keeping its mounts fixed. | Two depths fit the side view. Their predictions diverge in an oblique view. | Bind a new observation to the same part. The AI can settle a question of depth without redrawing the side. |
| Carry this shoulder along the track edge and preserve the end interfaces. | A short section shows interference on the inside of a tight bend. | Change the local section here. Decide explicitly whether other instances should inherit the change. |
| Grow ribs from the spine of this unfamiliar leaf towards its boundary. Use the spacing in this sketch. | A comparison marks one rib that crosses a tear in the leaf. | Treat the tear as a local interruption. Widen the leaf and check that the other ribs still reach its boundary. |

Consider that last row in more detail. One strategy asks the AI to trace every rib twice, before and after the edit. Another asks it to identify the spine, the boundary, a spacing pattern and the exception. The second strategy still needs a rule for how the ribs travel. If the sketch supplies their paths, refer to those paths. If a family of curves explains them, describe that family once. If neither works, retain individual control.

Here we can see a possible common vocabulary emerging. The wheel and leaf both need repetition with exceptions. The shoulder and leaf both need features that remain attached as their support changes. The panel and leaf both need evidence to constrain a selected property. The same relation can carry knowledge across domains that share almost no application terminology.

The candidate is therefore a language in which we can **refer to something, state what depends on it, say what is free or protected, and ask what follows**. Apply those abilities to collections, individual exceptions and observations as readily as to physical parts. Let an answer become a reference in the next expression. Test how far that takes us before adding specialised concepts.

### How to extend the language

Develop these paired exchanges on paper. For each, try at least two ways to express the same understanding through creation, observation, correction and a later edit. Mark every place where the AI calculates a consequence, translates evidence the computer already has, guesses a missing fact or reconstructs context.

From those exchanges, derive a candidate vocabulary and the meaning of its relationships. Give each proposed distinction a counterexample that fails without it. Show how a new concept could be built from the others. Specify what a partial definition means, when it can be evaluated, what happens when requirements conflict, how alternative interpretations survive and what comes back to the AI. Only then choose candidate encodings to test.

A particularly valuable outcome would be eliminating an entire class of instructions because a more direct expression makes them unnecessary. The [implementation plan](IMPLEMENTATION_PLAN.md#first-implementation-tasks) sets the current order of work.

## 10. What 3daxiom is

**3daxiom is a way for intelligence to express, investigate and refine a persistent three-dimensional understanding of a world.** The geometry engine gives that understanding computational consequences. The renderer lets the intelligence see them. Simulation and physical experiments let it discover whether they behave as expected.

| Component | Responsibility | What to optimise |
| --- | --- | --- |
| **Neuralese** | The compositional, two-way language through which intelligence expresses and investigates spatial understanding | The distance between understanding, result and correction |
| **3daxiom Core** | Persistent identities, geometric knowledge, relationships, mathematical definitions and ways to evaluate and interrogate them | Continuity of meaning, precision and control across changes |
| **3daxiom Runtime** | The computational implementation that produces geometry, inspection views, simulation data and other outputs | Faithful execution, reliability and ease of embedding |

These are conceptual responsibilities. They could live in one small library. Text may be a good first carrier for some meanings. Structured model output, direct references into other media and future interfaces may carry others better. We should be able to replace the carrier while keeping the understanding.

### The first world in which to prove it

Someone brings photographs of a car, a dune landscape with a road winding through it, and a close-up of a Carrera track shoulder with a few real measurements.

They want to see the car from the original camera, check the overlay, walk around it, place it on that road and drive through the dunes. They want to design a circuit on a website, race it, change a shoulder, preview the tabletop layout and order the pieces that make it real.

The strength of this application is that it asks very different questions of shared information.

- **Visually**, recover the proportions, silhouette and character of the car and landscape. Compare calibrated views, check unseen angles when evidence is available and distinguish reconstruction from invented detail. A perfect overlay in one view can still hide a wrong shape.
- **Virtually**, use the layout to derive a drivable surface, materials, scenery and collision geometry. Let the simulation query the surface at the precision it needs. Keep scale and adaptation rules explicit when translating a modular tabletop layout into a full-sized racing interpretation.
- **Physically**, honour actual track modules, closure, joins, heights and measured interfaces. Derive printable shoulders, account for manufacturing tolerances and segmentation, and verify compatibility on real samples. Tie the preview, quote and order to the configuration that was checked.

A change to the circuit should travel to every affected use. A change to the colour of the sunset should leave the print untouched. A stylised dune can be invented. The mating face of a part sold as compatible needs evidence. Those distinctions are precisely why this is such a demanding test.

### Independence is part of the ambition

Use the intelligence available to us to interpret new evidence and develop reusable spatial knowledge. Once a configurable design is defined, ordinary computation should be able to evaluate it, render it, race it and generate its printable parts. A routine customer configuration should consume zero AI inference credits.

Keep evaluation deterministic and make it available in a browser. Allow other applications to embed the engine and use their own rendering systems. Provide a way to inspect results without requiring separate rendering software. Keep the essential work independent of any particular model provider, training budget, paid inference service or mandatory cloud infrastructure.

Training, generative photorealism, a comprehensive organic or industrial CAD kernel, the full commercial site and a choice of implementation language can wait. A better multimodal model should be able to bring more understanding to the same world. A better evaluator should be able to realise that understanding more faithfully.

### Where to return when priorities drift

Before adopting a new capability, take one real exchange and show what becomes easier for the intelligence to express, perceive, verify or change. Identify the property it still controls. Try an unfamiliar case. If the benefit lies entirely in execution, evaluate it on those terms and keep the language question open.

The ambition is larger than generating a complex model from a short prompt. It is to let intelligence carry an understanding into three dimensions, discover something by looking at the result, and continue from there without losing what it already knew.

> The ultimate measure of our success may be how much of a complex model the AI doesn't have to explicitly describe, while still retaining complete control over the properties that matter.
>
> That is where I believe the intellectual core of this project lies.

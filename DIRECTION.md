# 3daxiom · Project direction

**The ultimate objective is no distance between understanding and existence.**

Our objective is to minimise the distance between what intelligence understands and what it can make computationally real, while extending its ability to understand, investigate and refine that reality.

**We should design 3daxiom for the most capable intelligence available at any given moment, assuming we have absolutely no access to its internal workings.**

Every improvement in frontier intelligence should immediately increase what can be created with 3daxiom.

**The intelligence must be able to combine its understanding across disciplines in the act of creation.** History, design, perception, materials, engineering and physics can all inform the same decision about an object's form or behaviour. What the intelligence knows in one field can change how it interprets and applies what it knows in another.

## Four founding principles

- Everything an intelligence can bring to understanding an object should be available to the act of creating it.
- Anything the intelligence can observe should potentially become something it can control directly.
- The software should be as efficient as possible while imposing as few limitations as possible on what intelligence can create.
- Preserve exactly what the intelligence has decided, and preserve the freedom in everything it has not decided.

Keep Neuralese and the engine *hauchdünn*. Continuously reduce both the translation the intelligence has to perform and the construction steps and calculations the engine needs to make that understanding real.

**Read this document in full before planning.** It establishes the direction. The [live handover](LIVE_HANDOVER.md) records the current work. Apply the [milestone rules](AGENTS.md#milestone-rules) when choosing and carrying out work. The examples illustrate general capabilities.

**Strictly avoid suboptimisation.** While the core capability is missing, defer work that only improves a particular example. The sole exception is a demonstrated blocker of the general capability. In that case, resolve what prevents the general capability from working.

## 1. Where Neuralese lives

Neuralese is the evolving connection through which intelligence can use and extend the world's executable knowledge.

Previously, we investigated whether Neuralese could exist inside a neural model as an executable spatial representation. That remains an interesting [long-term possibility](future/NEURAL_SPATIAL_INTERFACE.md), but our architecture cannot depend on it.

We have access only to whatever communication channels the provider exposes.

If the intelligence has two different spatial intentions but communicates exactly the same information about both in the same context, the engine cannot distinguish them.

**How much information does the intelligence actually need to communicate when the computer already possesses an extensive executable understanding of the world?**

Imagine the intelligence understands a wheel containing five identical spokes. Suppose the engine already knows the hub, the rim, the axis, the material, the attachment relationships and the geometric meaning of repetition.

The intelligence needs to communicate very little additional information to create an extraordinary amount of geometry.

The opportunity is to continuously increase the amount of computationally useful understanding that intelligence and engine share.

## 2. A language whose vocabulary is dynamically determined by the spatial world itself

Consider a language in which every existing object, observation, relationship, mathematical definition, physical property and alternative can immediately become an operand in the next expression.

Every time the intelligence establishes something useful, the language available to it becomes more powerful.

For example, after creating a particular transition between two surfaces, the intelligence can refer to any of the following.

- The transition itself.
- Its beginning and ending.
- Its characteristic curvature.
- The difference between it and another transition.
- The spatial influence of that difference.
- The conditions under which it was created.
- Its relationship to other parts.

All these references already contain computational information. The intelligence could potentially combine them without reconstructing any underlying geometry.

The language would grow with the world and with the understanding accumulated during creation.

Because the representation lives outside the neural model, **a future intelligence inherits everything its predecessor established.**

## 3. Creating through the consequences the intelligence understands

In our previous reasoning, we identified the principal unresolved problem as how the intelligence could supply an arbitrary spatial field $g(x)$ representing its imagined form.

**Should we require the intelligence to supply that field at all?**

Consider an experience I want to create for someone driving through a landscape.

> The driver approaches a sweeping bend between dunes. The summit of a distant mountain remains hidden until the car reaches the exit, where the landscape suddenly opens.

That is a spatial understanding.

I can conceive it immediately. I have knowledge of perspective, cinematic composition, road design, terrain, motion and human perception available simultaneously.

I do not yet know the exact shape of the dune. But **I already know something that can determine its shape mathematically.**

Let the driver's eye position be $E$, the mountain summit $T$, and the terrain height $h(x,y)$. The line of sight is

$$
P(t)=E+t(T-E).
$$

For continuous terrain, take the closed segment $I\subset(0,1)$ crossing the part of the landscape that can obstruct the view. The minimum vertical clearance between that line and the terrain is

$$
C(E,T,h)=\min_{t\in I}\left[P_z(t)-h(P_x(t),P_y(t))\right].
$$

My creative intention supplies two conditions, with a chosen clearance margin $\varepsilon>0$.

$$
C(E_{\text{approach}},T,h)\leq-\varepsilon
\qquad
C(E_{\text{exit}},T,h)\geq\varepsilon
$$

The first requires terrain to obstruct the sightline somewhere, leaving the location open. The second requires the sightline to remain clear, placing an upper limit on the terrain everywhere along the relevant segment. Apply each condition over the corresponding stretch of road.

Combine those conditions with directional slope limits, the road clearance and the available sand volume. The intelligence's understanding of a driving experience is participating directly in the construction of a mathematically constrained landscape.

I have supplied no terrain mesh, heightmap, neural latent or geometric construction sequence. And if the road changes, the original intention can remain active.

**This is an example of the multidisciplinary intelligence we originally wanted to unlock.**

The same intelligence can bring together its understanding of weather dynamics, local wind flow, the physics of fine particles, gravity, erosion and deposition. The shape of the ridge influences the airflow. The flow and the properties of the grains influence which particles lift, how far they travel and where they settle. Erosion and deposition change the ridge, which in turn changes the flow.

In such a world, the sight of sand blowing off a dune crest can follow from the same understanding that shapes the dune. The intelligence should be able to create both the form and the processes that give rise to its appearance and behaviour.

The engine can use knowledge that conventional geometry systems would normally require the author to translate into construction decisions.

## 4. How intelligence can extend Neuralese

A sufficiently capable intelligence can itself derive new executable knowledge.

For example, the sightline relationship above might not exist in 3daxiom when the intelligence first conceives the driving experience.

The intelligence could introduce that relationship mathematically, bind it to existing spatial references and make it available for subsequent reasoning.

Once established, the relationship could be reused in many contexts.

- Driver visibility.
- Architectural sightlines.
- Landscape composition.
- Camera placement.
- Lighting and shadow investigations.
- Concealment and visual revelation.

Where the underlying mathematical conditions agree, one piece of understanding can serve many purposes.

This gives intelligence two complementary capabilities.

### Creating the world

Using existing executable knowledge to produce and modify spatial reality.

### Extending the language with which it creates

Introducing previously unavailable relationships, physical laws, mathematical functions and reusable spatial concepts.

**The intelligence can progressively eliminate its own future translation burden.**

A difficult mathematical derivation performed once can become a simple spatial reference in thousands of subsequent creations.

A more intelligent successor could discover better formulations, simplify them or combine them into more powerful concepts.

This is a form of cumulative learning that does not require access to model weights.

## 5. How do we deal with genuinely arbitrary imagined form?

Some aspects of imagination cannot conveniently be expressed as mathematical requirements or relationships.

An intelligence might have a very particular understanding of the elegance of a 1930s racing car's bodywork without being able to specify its surface analytically.

Suppose the intelligence is creating a new car with that character. Knowledge of the design style of the period can tell it how the curve of the front wing should flow into the body. At the same time, it can draw on the physics of how the chosen metal stretches during forming, the space the wheel needs as it steers and the room a panel needs to deform under a pedestrian impact. A change in the alloy or in the safety requirements may suggest a different way to continue the curve while preserving the character of the car.

**All of that understanding should be able to shape the same curve.** The intelligence should be able to preserve its stylistic judgment, the physical relationships and the applicable safety requirements as distinct reasons for the form it creates.

We need to accommodate several routes into spatial reality simultaneously.

| What intelligence possesses     | Direct contribution                                         |
| ------------------------------- | ----------------------------------------------------------- |
| A mathematical understanding    | An executable function or relationship                      |
| A structural understanding      | Dependencies, identities and composition                    |
| A recognisable visual reference | The reference itself and its intended meaning               |
| A spatial judgment              | A selection, comparison or desired difference               |
| An understanding of behaviour   | Governing relationships and conditions                      |
| An imagined visual form         | Spatial contributions through available multimodal channels |
| Partial understanding           | The known properties with remaining freedom preserved       |

Future closed models may expose increasingly capable spatial outputs, including images, depth, geometry, masks or other representations.

We should make those channels immediately usable when available.

We should also recognise the genuine limitation of present restricted interfaces. An arbitrary, highly detailed imagined shape cannot always be communicated through a handful of symbolic decisions. Where the information is unavailable, the engine must preserve that uncertainty.

We cannot solve a missing communication channel through mathematical ingenuity alone.

## 6. Architecture

```mermaid
flowchart TD
    I["Most capable available intelligence"] <--> N["Neuralese"]
    N <-->|Uses and extends| P["Persistent executable spatial knowledge"]
    P --> M["Mathematics and relationships"]
    P --> K["Physical and material knowledge"]
    P --> S["Spatial form and evidence"]
    M --> R["Computational reality"]
    K --> R
    S --> R
    R --> O["Observations and consequences"]
    O --> N
```

The intelligence remains replaceable. The accumulated understanding persists. The engine handles deterministic computation independently.

Through Neuralese the intelligence can use existing knowledge, observe the consequences and create new executable knowledge.

### Architectural requirements

- No dependency on access to model weights.
- No dependency on access to internal activations.
- No mandatory model training.
- No dependency on a particular model provider.
- No additional intelligence required to interpret Neuralese during ordinary deterministic execution.
- Direct access to richer neural and multimodal representations whenever providers make them available.

## 7. What this means for EVA01 and the research

We have discontinued the investigation into adopting EVA01 or Qwen as our primary intelligence.

The research remains useful because it showed how spatially organised neural contributions can be made and how geometric information can enter neural reasoning. We can retain those insights without adopting those models.

There is also a strategically important distinction between employing a specialised model as an optional geometric evaluator and employing it as the intelligence responsible for understanding and creating the world.

The latter role should belong to the strongest suitable intelligence available.

## 8. The research frontier

We are concentrating on three tightly connected questions.

### I. Can the world itself supply most of the language?

Can every meaningful spatial property become immediately addressable, composable and potentially controllable, with its mathematical context already established?

### II. Can intelligence create through the consequences it understands?

Can a combination of observations, intentions, relationships and physical knowledge determine spatial reality directly, even when the intelligence has never formulated the resulting geometry?

### III. Can intelligence extend its own executable vocabulary?

Can a frontier model introduce genuinely new spatial mathematics and concepts that become immediately available to itself and future models, without requiring us to modify the underlying engine for every new capability?

## Conclusion

Direct neural output through accessible model internals remains an optional future capability.

**Our primary objective is to make the maximum amount of existing frontier intelligence computationally effective through the minimum necessary communication.**

We should be able to develop 3daxiom today using the intelligence available today. If a radically more capable closed model becomes available tomorrow, it should immediately be able to use everything we have established, introduce knowledge we could never previously derive, and create things beyond the capabilities of its predecessor.

We should never have to rebuild 3daxiom to benefit from that intelligence.

We have previously derived how a geometric observation can become a control. The central mathematical question is now **how an arbitrary collection of executable observations and relationships can become the original definition of a spatial reality**, without requiring a predetermined geometric construction underneath it.

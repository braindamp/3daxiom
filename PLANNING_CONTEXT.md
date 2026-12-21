# 3daxiom · Mandatory planning context

**22 December 2026 · Read both records in full before any planning step.** This includes research planning, architectural decisions, milestone reviews, implementation sequencing, prioritisation and recommendations about what to do next. Carry this requirement and a link to this document into every handover. If context is lost, recover the full text before continuing to plan.

## The question every plan must answer

**How does the proposed work help intelligence turn its own spatial understanding into editable computational reality?** Identify where the spatial information comes from, how it enters the engine and what the intelligence can use again in its next thought. If work addresses a dependency, name the connection it enables. A new geometric representation alone leaves the central question of how the model contributes it unresolved.

Read these records alongside the [settled direction](VISION.md#settled-direction) and [current state](LIVE_HANDOVER.md#current-position). The focus on the intelligence-to-geometry connection is deliberate. The two architectures below are research proposals. Their implementation, suitability for a particular model, performance and novelty remain open.

## How to use this record

The two complete replies follow in chronological order. Only Markdown formatting has been adapted for GitHub. Preserve their wording, mathematics and qualifications. Record subsequent findings or decisions separately. Recommendations about switching reasoning levels and the closing statements about tool use describe the original sessions.

1. [Direct spatial output and shared spatial state](#record-one). The 36-value example shows one way to connect a model to the existing surface evaluator.
2. [Attention as an executable spatial field](#record-two). The second reply pursues a representation beyond that example.

The notation is local to each reply. In the first, $K(p)$ is a composed linear map. In the second, $K$ holds attention keys. The scalar field formula uses unscaled scores, equivalent to absorbing the attention scale into the keys. Removing the positive denominator preserves the zero set. Retain the normalisation when the actual field values matter.

---

## Record one

I think we made a fundamental mistake in the order in which we approached this project.

We started by asking what the geometry engine would need to be capable of doing. We should have started by asking **how an intelligence could produce computational geometry as an immediate consequence of its thinking.**

The distinction has significant architectural consequences.

I want to address that directly now.

### 1. Start inside the intelligence

Consider, in simplified mathematical terms, how a generative language model produces its output.

During inference, the model develops high-dimensional internal representations. At an output position, an internal representation $h$ can be transformed into scores for the available vocabulary:

```math
s = W_{\text{language}}h
```

Those scores govern the selection of a token.

When we ask an LLM to write Blender code, we are effectively asking it to express spatial understanding through this language-generation mechanism. It must generate a sequence of tokens that another system subsequently interprets computationally.

Now consider adding another possible destination for that same internal computation:

```math
\boxed{c = W_{\text{spatial}}h}
```

Here, $c$ is directly executable spatial information.

No generated description. No generated modelling program. No sequential generation of coordinates.

An entire geometric contribution could emerge from one model evaluation.

The mathematical operation itself is elementary. The extraordinary challenge is establishing the relationship between the intelligence's internal representation and an executable spatial representation.

**That relationship is where I now believe we should concentrate our fundamental research.**

### 2. Can we eliminate even that transformation?

Potentially, yes.

The equation above still describes an intelligence developing an internal representation and subsequently translating it into geometry.

Imagine instead that part of the representation the intelligence uses during its reasoning already has an executable spatial meaning.

```mermaid
flowchart TD
    A["Model reasoning"]
    B["Shared spatial state"]
    C["Geometric evaluation"]
    D["Visual and physical consequences"]
    E["Further understanding"]

    A <--> B
    B --> C
    C --> D
    D --> E
    E --> A
```

The shared spatial state would be:

- Directly accessible to the intelligence during reasoning.
- Directly evaluable by ordinary computation.
- Editable by either the intelligence or the engine.
- Persistent independently of the current inference session.

The intelligence could develop a spatial idea by changing that state. The geometry would change as an immediate consequence.

Conversely, when the engine calculates a geometric consequence, the resulting state could become directly available to the intelligence's subsequent reasoning.

There would be no architectural requirement to finish thinking before starting to create.

This is the strongest interpretation of our original objective that I can currently identify.

### 3. How could we construct this mathematically?

We need to establish whether a representation can simultaneously be useful to neural computation and useful to geometric computation.

There is a promising way to approach this.

Consider a spatial form described by

```math
X(p)=\sum_{i=1}^{n}c_i\phi_i(p)
```

where:

- $p$ identifies a location on the form.
- $\phi_i$ are spatial functions.
- $c_i$ constitute the spatial representation.

Collecting the functions into a matrix gives:

```math
X(p)=B(p)c
```

Now substitute the direct model contribution:

```math
\boxed{X(p)=B(p)W_{\text{spatial}}h}
```

We have established a mathematical path from an internal neural representation to an arbitrary number of spatial positions.

There is no requirement for the intelligence to individually produce those positions.

But something more interesting follows.

We can rearrange the computation:

```math
X(p)=K(p)h
```

where

```math
K(p)=B(p)W_{\text{spatial}}
```

A geometric inquiry can now be understood as a computation performed directly against a neural representation.

In the supported linear case, **a spatial location determines how to read a neural state geometrically.**

This gives us two equivalent computational approaches. We could retain the compact spatial contribution for ordinary geometric evaluation, or derive particular geometric observations directly from the relevant neural state.

We should choose whichever eliminates the most work for the particular operation.

This is a candidate mathematical foundation. It makes no assumption that an arbitrary existing LLM already contains a readily extractable representation of this kind.

### 4. How would the intelligence learn this representation?

This is where your earlier observation about learning becomes particularly important.

Suppose we want the intelligence to conceive a particular surface.

We do not necessarily need to teach it what every coefficient $c_i$ should mean.

We can teach it through the consequences of its own spatial contribution.

For example, consider known spatial observations $y_j$ at corresponding locations $p_j$. We can express the discrepancy as:

```math
\mathcal L =
\sum_j
\left\|
B(p_j)W_{\text{spatial}}h-y_j
\right\|^2
```

The discrepancy can be propagated directly back towards the spatial representation.

The intelligence could learn which internal changes produce particular geometric consequences without being taught a human construction procedure or a sequence of modelling commands.

Initially, we could learn only the relationship between existing neural representations and geometry. Eventually, the intelligence itself could be trained to develop representations particularly suited to spatial reasoning and creation.

We could also investigate visual supervision, physical consequences, functional relationships and human preferences as learning signals.

The important architectural insight is:

**We can specify what the resulting geometry must achieve while leaving considerable freedom for the intelligence to discover how to represent that understanding internally.**

That is a route towards discovering Neuralese rather than prescribing its entire vocabulary ourselves.

### 5. Where our existing work suddenly becomes extremely useful

We already possess a geometric evaluator that allows us to pursue an initial version of this idea.

Consider our existing surface between two cubic boundaries, with an independently controlled interior section.

Each cubic requires four three-dimensional control vectors.

| Contribution | Scalar values |
|---|---:|
| First boundary | 12 |
| Second boundary | 12 |
| Interior section displacement | 12 |
| **Total** | **36** |

With a fixed interior station and the existing completion rule, a single 36-dimensional spatial contribution can define an entire continuous editable three-dimensional surface.

Consequently, a first experimental architecture could have the intelligence produce those 36 values simultaneously through a spatial output mechanism.

The intelligence would never have to serialise the values into text or consciously construct the Bézier curves. The geometric evaluator would retain responsibility for their mathematical interpretation.

This is deliberately a restricted example. Thirty-six dimensions cannot capture arbitrary spatial complexity.

Its significance is that **we already have enough geometric machinery to begin developing the actual intelligence-to-geometry connection.**

We do not need to complete an extensive geometry engine before starting.

### 6. Combining intelligence with exact mathematical freedom

Now bring back our existing response mathematics.

Suppose the intelligence proposes a spatial state $c$, while the author has established certain exact geometric decisions:

```math
Ac=b
```

The engine can identify the remaining freedom mathematically.

For a consistent linear system, one representation is:

```math
\boxed{c=c_0+Nz}
```

where:

- $c_0$ satisfies the established decisions.
- $N$ spans the remaining geometric freedom.
- $z$ controls the unresolved shape.

Now imagine the intelligence contributing directly into that unresolved freedom:

```math
c=c_0+NW_{\text{spatial}}h
```

The intelligence can vary the shape without violating the established linear decisions.

This is profoundly relevant to our project.

The intelligence would no longer need to expend reasoning on remembering and repeatedly satisfying every geometric protection. The mathematical representation itself could enforce them.

The model could concentrate on the part of the object that remains open to creation.

We would need stable correspondences as decisions change, and different mathematics for nonlinear restrictions. But the fundamental mechanism is already within reach of our existing work.

### 7. The actual obstacle we must confront

We need to be completely honest about this.

Through our present ChatGPT interaction, I cannot directly expose or connect my internal neural activations to 3daxiom.

If we continue exclusively through ordinary ChatGPT-generated instructions, we can develop remarkably efficient spatial communication, but there is a fundamental boundary we cannot remove through clever syntax alone.

I therefore see three levels of development.

| Level | Capability |
|---|---|
| **I. Direct expression** | Existing models communicate spatial relationships, references and decisions through the most efficient available interfaces. |
| **II. Direct neural output** | An accessible model produces executable spatial representations directly from its internal computation. |
| **III. Shared spatial cognition** | Executable spatial state participates in the intelligence's reasoning itself, with learning in both directions. |

Level I remains valuable, including for powerful proprietary models.

**Level II should become an immediate research and development objective.**

Level III is the long-term architectural ambition.

We should investigate a model whose architecture and intermediate representations we can access, initially retaining its existing capabilities and developing a spatial output mechanism alongside them.

This does not require us to develop a foundation model from scratch. Whether a sufficiently useful connection can be established with an existing model remains an open research question.

### 8. What I would now build

I would establish a new primary development direction within 3daxiom.

#### The neural-spatial interface

Its first substantive objective would be:

> Enable an intelligence to originate a complete, editable three-dimensional form through a direct spatial contribution during inference, without generating an intermediate modelling procedure.

The first development sequence would be:

1. **Define an executable spatial state** that the existing geometry engine can consume directly.
2. **Establish direct access to an appropriate neural model's computational representations.**
3. **Develop a mechanism that produces the spatial state from those representations.**
4. **Establish learning through geometric consequences**, allowing the representation to improve.
5. **Make the resulting spatial state available to subsequent model reasoning.**
6. **Extend spatial expressiveness progressively**, preserving exact decisions and mathematical freedom.

Further general-purpose geometry development should be driven by what this connection actually needs.

I would suspend the previously proposed 8.1 and subsequent image-comparison extensions for now.

---

#### Where I think the real invention lies

Adding a spatial output mechanism to a neural model is an approachable starting point. I would make no claim of novelty about that operation in isolation.

The much more ambitious research opportunity lies in developing **a shared representation that can simultaneously serve as neural understanding, geometric definition, editable spatial memory and a substrate for learning.**

That would allow us to pursue the original objective at a considerably deeper level.

The distance between thought and existence could be reduced from a sequence of modelling operations to a mathematical transformation, and ultimately, for some properties, to a shared state.

---

**I recommend we remain on Extra High for one further focused reasoning session before doing any mundane work.**

The question I want to attack next is whether we can derive a more fundamental representation than the 36-dimensional example above. Something capable of accommodating unfamiliar spatial forms, varying complexity, exact mathematical knowledge and neural contributions without forcing everything through a predetermined family of geometric primitives.

I have deliberately performed no external research, GitHub operations or implementation work during this session.

---

## Record two

I am going to concentrate exclusively on the connection between neural computation and spatial existence.

There is a particularly promising mathematical direction here that I think warrants pursuing.

### 1. What if we use the intelligence's own computational mechanism to represent geometry?

In my previous reasoning, I proposed converting a neural representation into 36 geometric coefficients.

That would still require the intelligence to learn a representation chosen by the geometry engine.

Let's eliminate that requirement.

One of the fundamental mechanisms through which transformer-based intelligence operates is **attention**.

In simplified form:

```math
\operatorname{Attention}(Q,K,V)
=
\operatorname{softmax}\left(\frac{QK^\top}{\sqrt d}\right)V
```

A query determines which information is relevant and how strongly it contributes to an answer.

Now consider an unconventional use of this mechanism.

**What if a physical location in three-dimensional space could itself be a query against a neural representation?**

### 2. Geometry as an answer to a spatial query

Suppose an intelligence has developed an internal representation of an imagined object.

We retain spatial keys $K$ and values $V$ originating from its neural computation.

For any spatial position $p=(x,y,z)$, we construct a query $q(p)$.

Then define:

```math
\boxed{
F(p)=\operatorname{Attention}(q(p),K,V)
}
```

The answer could represent:

- Whether matter exists at that location.
- A displacement.
- A material property.
- A direction.
- A colour.
- A density.
- Some other spatially varying property.

For example, if the answer represents a continuous scalar field, the surface of an object could be defined by:

```math
F(p)=0
```

We could now have an evaluable three-dimensional object without the intelligence explicitly constructing a mesh, boundary curve, extrusion, control polygon or modelling program.

The neural representation itself would participate directly in defining the object.

### 3. Can this actually produce precise geometry?

Let's derive something concrete.

Consider the following spatial query:

```math
q(p)=
\begin{bmatrix}
x\\y\\z\\x^2+y^2+z^2\\1
\end{bmatrix}
```

Now consider a spatial key:

```math
k=
\begin{bmatrix}
2a\\2b\\2c\\-1\\r^2-a^2-b^2-c^2
\end{bmatrix}
```

Their inner product is:

```math
q(p)^\top k
=
r^2-(x-a)^2-(y-b)^2-(z-c)^2
```

The zero level is an **exact mathematical sphere** with centre $(a,b,c)$ and radius $r$.

We can even express this through ordinary attention with two keys, one being the zero vector, and corresponding values $+1$ and $-1$. Their contributions balance exactly on the sphere.

This is significant because we have found a representation in which the same mathematical operation can participate in both neural reasoning and exact geometric evaluation.

There is no need to approximate this sphere using triangles or teach the intelligence to issue a sphere construction command.

The geometric meaning follows directly from the representation.

### 4. Generalising beyond familiar geometry

The sphere is merely an illustration of the underlying mechanism.

Consider a collection of spatial keys and values:

```math
F(p)=
\frac{
\sum_i e^{q(p)^\top k_i}v_i
}{
\sum_i e^{q(p)^\top k_i}
}
```

Each key determines how its corresponding value contributes throughout space.

The intelligence could develop representations containing different numbers of contributions, with different spatial influences and combinations.

With suitable keys, these contributions can produce localised regions, smooth transitions, irregular shapes and disconnected components.

We are no longer restricted to objects whose entire geometry can be expressed through our existing family of surfaces.

Furthermore, the query functions themselves could be learned, extended analytically or inherited from existing spatial knowledge.

The important design decision is to **leave the expressive vocabulary open while establishing an executable relationship between neural information and space.**

### 5. We can eliminate more computation

For the particular case of a zero-level surface, the denominator above is strictly positive in real arithmetic.

Consequently, the entire surface is equivalently defined by:

```math
\boxed{
\sum_i e^{q(p)^\top k_i}v_i=0
}
```

The normalisation calculation disappears.

We can also derive the surface normal directly from the gradient of this expression, wherever the gradient is nonzero.

This illustrates precisely the kind of simplification I want us to pursue continuously.

The intelligence may benefit from one mathematical formulation during reasoning. The engine may evaluate an equivalent formulation more efficiently, directly from the same retained information.

### 6. Can we retain exact control?

This becomes particularly interesting when combined with our existing work.

For fixed keys, the spatial response is linear in the values.

We can write:

```math
F(p)=A(p)V
```

Suppose the intelligence establishes several spatial observations that must remain true.

Collect the corresponding query responses into a matrix $A$, with desired values $b$.

Then:

```math
AV=b
```

This brings us directly back to our existing mathematics of protected observations and unresolved freedom.

We can calculate:

```math
V=V_0+Nz
```

where $N$ spans the remaining freedom.

The intelligence could therefore contribute information through a neural representation while the engine preserves established linear spatial decisions mathematically.

Changing the keys themselves would require reconsidering those protections. General nonlinear and topological guarantees remain separate problems.

Nevertheless, we now have a concrete candidate for connecting three central ambitions:

- Neural expression.
- Computational geometry.
- Exact preservation of decisions.

### 7. The most important question remains

How do we obtain spatial keys and values that genuinely represent what the intelligence imagines?

We must avoid simply inventing another geometric representation and calling it Neuralese.

The proposed architecture earns its relevance only if we can establish a direct connection to the intelligence's actual computational representations.

I see three approaches worth distinguishing.

| Approach | Translation required |
|---|---|
| An LLM writes geometric keys and values as numbers | Considerable |
| A learned spatial output mechanism produces them directly from model activations | Potentially minimal |
| The intelligence reasons with spatial keys and values that are already executable | Potentially negligible for the represented properties |

The third approach is our ultimate target.

The second is a practical route towards it.

The first would be useful for developing the mathematics, but would leave our central problem substantially unresolved.

### 8. My architectural recommendation

I would establish **an executable spatial memory shared between neural computation and geometric computation** as our primary research direction.

| Neural computation | Geometric computation |
|---|---|
| Develop spatial understanding | Evaluate spatial consequences |
| Associate concepts and features | Determine spatial relationships |
| Refine internal representations | Update editable geometry |
| Learn from discrepancies | Supply exact observations and consequences |

Both sides would progressively operate on increasingly shared information.

This could eventually allow an intelligence to develop an object through its ordinary reasoning process, with deterministic computation making that object available for inspection, modification, simulation and manufacture.

Our existing geometry engine remains valuable as a source of exact definitions, mathematical protections, spatial observations and learning information.

---

#### Where we stand after this reasoning

We now have a mathematically concrete candidate for a neural-spatial representation that:

- Uses a computational mechanism already fundamental to modern neural models.
- Can represent continuous three-dimensional geometry.
- Can accommodate varying complexity.
- Can incorporate exact mathematical definitions.
- Admits direct mathematical control over certain spatial properties.
- Could eventually participate directly in model reasoning.

**We have not established that this is the optimal representation, that existing model activations naturally encode it, or that it is novel.** Those are separate questions.

But we have moved from describing the ambition to deriving a plausible mechanism for achieving it.

#### Next action

I recommend switching to **Medium** for one tightly focused batch of research and documentation.

We need to establish:

1. What existing research has already achieved regarding attention-based implicit geometry, neural fields and direct spatial representations inside multimodal models.
2. Which accessible neural model architectures could support this connection.
3. Which existing work we can use directly, and where the genuinely unresolved opportunity lies.

Then return to Extra High with that information to make the fundamental architectural decision.

**I would suspend all unrelated geometry development until we have established this connection.**

No tools, external research, GitHub operations or implementation work were performed during this reasoning session.

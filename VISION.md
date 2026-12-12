# 3daxiom

**Shorten the path from what an AI understands to a 3D model it can build, inspect and revise.**

People should be able to describe what they want or show it in a photo, drawing or video. The AI should express the spatial decisions directly. The engine should calculate everything that follows.

We call this two-way modelling language **Neuralese**. Its goal is to let existing multimodal models convey more intent with fewer translations. It requires no access to a model’s internal states.

## Design directives

1. **Express relationships once.** Let a shoulder follow a track edge. When the bend changes, the shoulder follows automatically. Give the AI precise geometric controls wherever the relationship leaves a choice open.
2. **Use visual evidence directly.** Let the AI reference an image region or video frame. Let the engine fit geometry, project it back into the reference view and identify which editable features explain a mismatch.
3. **Keep corrections small.** Preserve feature identities across edits. Return the affected feature, the measured discrepancy and any unresolved choices. Let the AI change just what matters.
4. **Protect physical accuracy.** Distinguish measurements, inferences and design choices. Keep verified dimensions fixed during visual fitting. Check physical fit on a printed sample before claiming compatibility.
5. **Keep the runtime embeddable.** Run configured designs deterministically on ordinary hardware, including in a browser, without separate rendering software, model training or paid inference.
6. **Let real tasks drive complexity.** Start with car and track parts. Add geometric representations only when a concrete task demands them. Leave room for organic forms.

## First proof

> Widen the shoulder by 10 mm through the middle of this Carrera bend. Keep both ends, the track connection and the running height unchanged.

Start from photos and measurements. Verify the edit against the reference and the locked dimensions. Use the same design to configure a circuit, race it in the browser and order the printed shoulder.

## Build or reuse?

Benchmark against [Sculta](https://github.com/wrong-nebula/sculta) on the same creation, inspection and revision tasks. Hold accuracy and editability constant. Count the whole exchange, including instructions, feedback, retries and manual intervention.

**Reuse Sculta wherever it meets the goal.** If the gain comes from Neuralese alone, build that layer over Sculta. Replace a component only when a repeatable test shows a substantial improvement or demonstrates a capability we cannot otherwise deliver.

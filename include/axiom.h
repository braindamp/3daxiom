#ifndef THREEDAXIOM_H
#define THREEDAXIOM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* World space, millimetres. v follows each oriented boundary.
   u crosses the span from boundary a to boundary b. */
typedef struct { double x, y, z; } AxPoint;
typedef struct { AxPoint p[4]; } AxCurve;
/* A zero-initialized form selects the existing cubic. Lines use its two
   end controls. Arcs own their frame and ignore the cubic entirely. */
enum { AX_CUBIC, AX_LINE, AX_ARC };
typedef struct {
    AxPoint centre, normal, start;
    double radius, turns;
    uint32_t kind;
} AxForm;
/* With a cylinder, forms[0] is the only defining arc. The opposite
   rim is translated by height along its normal. Zero mode selects a pair. */
enum { AX_INDEPENDENT, AX_CYLINDER_BASE, AX_CYLINDER_REQUIRED };
/* Explicit periodic full turns identify v=1 with v=0. Zero keeps the cut. */
typedef struct { double height; uint32_t mode, periodic; } AxCylinder;
/* Harmonic minus its endpoint chord. Positive frequency in turns.
   The sine vector includes orientation. Zero frequency means absent. */
typedef struct { AxPoint cosine, sine; double turns; } AxBend;
enum { AX_BENDS = 4 }; /* two current boundaries and two frozen terms */
typedef struct { double left, station, right; } AxRegion;
typedef struct { uint64_t id, revision; double u; uint64_t state; } AxSection;

enum { AX_NONE, AX_KEEP, AX_MOVE, AX_ON_GUIDE };
enum { AX_DESIGN, AX_SNAPSHOT, AX_EVIDENCE, AX_INFERENCE, AX_ASSUMPTION };
typedef struct {
    uint64_t source; /* design-local reference, 0 if unspecified */
    uint32_t kind;
} AxOrigin;

enum { AX_EQUAL_INNER = 1, AX_LOCAL, AX_CARDINAL, AX_RING };
enum { AX_POINTS = 2 }; /* first simultaneous evaluator */
typedef struct {
    double left, right; /* [0,1] for equal-inner or ring. Local left>right wraps on a ring. */
    uint32_t rule;
} AxResponse;
typedef struct {
    AxRegion u;
    double v;
    AxPoint value; /* position, offset from F or anchor of a guide line, mm */
    AxOrigin origin;
    uint32_t mode;
    AxResponse response;
    AxPoint direction; /* AX_ON_GUIDE only */
} AxPointDecision;
enum {
    AX_OK, AX_INVALID, AX_STALE, AX_PROTECTED, AX_OCCUPIED, AX_NUMERIC,
    AX_EXHAUSTED, AX_NONCUBIC, AX_OVERLAP, AX_AMBIGUOUS,
    AX_REDUNDANT, AX_CONFLICT, AX_NO_CAMERA, AX_BEHIND, AX_NO_GUIDE,
    AX_PARALLEL, AX_OUTSIDE, AX_BOUND, AX_INCOMPLETE, AX_REPLACE, AX_DEPENDENCY,
    AX_CYLINDRICAL, AX_NO_EFFECT, AX_MEMORY, AX_ATTACHED, AX_CYCLE
};

/* Undistorted pinhole projection. Row-major Q maps world mm to image
   (x depth, y depth, depth). Positive depth faces the camera. */
typedef struct {
    uint64_t image, guide;
    uint32_t width, height;
    double q[3][4];
    double x0, y0, x1, y1;
} AxReference;
typedef struct { double x, y, depth; } AxPixel;
/* Geometric intersection only. Visibility is unknown. */
int ax_intersect(const AxReference *ref, AxPoint anchor, AxPoint direction,
                 AxPoint *out);
int ax_check_reference(const AxReference *ref);
int ax_project(const AxReference *ref, AxPoint point, AxPixel *out);

typedef struct {
    uint64_t id, revision;
    AxCurve a, b;
    AxRegion region;
    AxCurve value; /* KEEP stores the target, MOVE the polynomial part of the displacement. */
    uint32_t mode; /* whole section only */
    uint32_t lock_sides; /* additionally preserve the spans at v=0 and v=1 */
    AxPointDecision points[AX_POINTS]; /* sorted by (u,v), empty entries last */
    AxReference reference; /* image == 0 means no calibration */
    uint64_t state; /* transient identity, never persisted */
    AxForm forms[2]; /* a, b */
    AxBend frozen[2]; /* add to value for whole-section Move */
    AxCylinder cylinder;
} AxSpan;

/* Value-only API. Inputs must be non-null. Keep proposals separate from the
   accepted span. The caller allocates unique nonzero IDs in its design. */
typedef struct { AxSpan before, after; } AxProposal;

const char *ax_error(int status);
AxCurve ax_line(AxPoint start, AxPoint end);
/* Project the start hint into the plane. Signed sweep up to one turn.
   A full turn has an explicit cut at v=0,1. */
int ax_arc(AxPoint centre, double radius, AxPoint normal, AxPoint hint,
           double turns, AxForm *out);
/* Read either rim of a valid span. Index 0 selects A and 1 selects B. */
AxForm ax_boundary_form(const AxSpan *span, unsigned index);
/* Any cylinder observation addresses the shared dimensions. Independent
   arcs require the matching boundary observation for radius edits. */
int ax_radius(const AxSpan *span, AxSection observed, double radius, AxProposal *out);
/* Position change per mm of one radius, including all retained responses.
   The owner is any cylinder observation or an independent arc boundary. */
typedef struct { AxPoint per_mm; double radius; } AxRadiusResponse;
int ax_radius_response(const AxSpan *span, AxSection point, double v,
                       AxSection owner, AxRadiusResponse *out);
/* Position per mm of shared radius and signed height, evaluated together. */
typedef struct { AxPoint radius, height; } AxCylinderResponse;
int ax_cylinder_response(const AxSpan *span, AxSection point, double v,
                         AxCylinderResponse *out);
/* One-time fit to the calibrated segment. Only the radius is proposed. */
int ax_fit_radius(const AxSpan *span, AxSection point, double v,
                  AxSection owner, AxProposal *out);
int ax_height(const AxSpan *span, AxSection observed, double height, AxProposal *out);
int ax_cylinder_mode(const AxSpan *span, AxSection observed, uint32_t mode, AxProposal *out);
int ax_create(uint64_t id, AxCurve a, AxCurve b, int lock_sides, AxSpan *out);
int ax_reference(const AxSpan *span, AxReference reference, AxProposal *out);
/* Restore a validated definition with fresh observation identity. */
int ax_restore(AxSpan *definition);
int ax_is_preview(const AxSpan *span);
int ax_validate(const AxSpan *span);
int ax_observe(const AxSpan *span, double u, AxSection *out);
/* A local interval may extend through the cut in unwrapped coordinates.
   Presence is independent of the coordinate, including at the seam. */
typedef struct {
    AxRegion local;
    AxPoint delta;
    double knot;
    AxPoint value;
    uint32_t has_knot, has_local;
} AxTerm;
typedef struct {
    AxCurve cubic;
    AxTerm terms[AX_POINTS];
    AxBend bends[AX_BENDS]; /* add each nonzero chord-relative harmonic */
    uint32_t periodic;
} AxProfile;

typedef struct {
    AxRegion u, v; /* effective support, inside the granted intervals */
    double amplification, peak_mm; /* individual contribution from base */
    uint32_t rule;
} AxInfluence;
AxRegion ax_section_support(const AxSpan *span); /* valid section span */
int ax_influence(const AxSpan *span, unsigned index, AxInfluence *out);

int ax_profile(const AxSpan *span, AxSection section, AxProfile *out);
int ax_evaluate(const AxProfile *profile, double v, AxPoint *out);
/* World position and analytic partial derivatives per unit of material
   coordinate. Tangents retain their magnitude and can be dependent. */
typedef struct { AxPoint position, du, dv; } AxDifferential;
int ax_differential(const AxSpan *span, AxSection section, double v, AxDifferential *out);
/* Unit direction of du cross dv, following material orientation. */
int ax_normal(const AxSpan *span, AxSection section, double v, AxPoint *out);
/* Exact cubic only. AX_NONCUBIC leaves out untouched. */
int ax_read(const AxSpan *span, AxSection section, AxCurve *out);
/* Peak contribution in mm for a single point. Use ax_influence for a pair. */
double ax_peak(const AxSpan *span);
int ax_point(const AxSpan *span, double u, double v, AxPoint *out);
int ax_target(const AxSpan *span, AxSection section, uint32_t mode,
              AxCurve target, double left, double right, AxProposal *out);
/* Bind a point to a finite guide along a world direction. With rebind=1,
   replace the existing correspondence at a new, uncommitted point. */
int ax_align(const AxSpan *span, AxSection section, double v, AxPoint direction,
             double left, double right, AxResponse response, int rebind, AxProposal *out);
int ax_align_holding(const AxSpan *span, AxSection section, double v, AxPoint direction,
                     double left, double right, AxResponse response,
                     AxSection held, double held_v, AxProposal *out);
/* Point placement may use all three world axes inside [left,right]
   and must vanish at both v endpoints. */
int ax_place(const AxSpan *span, AxSection section, uint32_t mode, double v,
             AxPoint target, double left, double right, AxOrigin origin,
             AxProposal *out);
int ax_place_with(const AxSpan *span, AxSection section, uint32_t mode, double v,
                  AxPoint target, double left, double right, AxOrigin origin,
                  AxResponse response, AxProposal *out);
/* Two absolute placements on the same accepted revision. */
typedef struct {
    AxSection section;
    double v;
    AxPoint target;
    double left, right;
    AxOrigin origin;
    AxResponse response;
    uint32_t mode;
} AxPlacement;
int ax_place_pair(const AxSpan *span, const AxPlacement pair[2], AxProposal *out);
/* A partial contribution. Zero-initialize, then fill the supplied fields.
   Keep and Move inputs are absolute. Offsets use the contributed base.
   A guide goal supplies a world anchor and direction instead. */
typedef struct {
    AxRegion u;
    double v;
    AxPoint target;
    AxOrigin origin;
    AxResponse response;
    AxPoint direction;
    uint32_t mode;
} AxPointGoal;
typedef struct {
    uint64_t id, source_state; /* source_state = 0 for creation */
    uint32_t boundaries, lock_sides; /* lock_sides for creation only */
    AxCurve a, b;
    AxReference reference; /* image = 0 to inherit */
    AxRegion section;
    AxCurve target;
    uint32_t mode, count;
    AxPointGoal points[AX_POINTS];
    AxForm forms[2]; /* when supplying boundaries */
    AxCylinder cylinder; /* supply with boundaries=1 and one arc in forms[0] */
} AxContribution;
/* Pass NULL for creation. Accept a creation into a zero-initialized span. */
int ax_contribute(const AxSpan *span, const AxContribution *input, AxProposal *out);
/* Change only support and completion. Preserve the exact retained value. */
int ax_complete(const AxSpan *span, AxSection section, double left, double right,
                AxResponse response, AxProposal *out);
int ax_complete_at(const AxSpan *span, AxSection section, double v,
                   double left, double right, AxResponse response, AxProposal *out);
/* Explicitly adopt the WHOLE section through this point. */
int ax_through(const AxSpan *span, AxSection section, uint32_t mode,
               double v, AxPoint target, double left, double right, AxProposal *out);
int ax_boundaries(const AxSpan *span, AxCurve a, AxCurve b, AxProposal *out);
int ax_release_point(const AxSpan *span, AxSection section, double v, AxProposal *out);
int ax_release_section(const AxSpan *span, AxSection section, AxProposal *out);
/* Compatibility selector. Zero denotes the section only on cut spans.
   Bare release requires one decision. */
int ax_release_at(const AxSpan *span, AxSection section, double v, AxProposal *out);
int ax_release(const AxSpan *span, AxProposal *out);
/* Conservative material bounds of changing responses, including removal.
   Returns zero for no change to the response fields or their values. */
typedef struct { double left, right, low, high; } AxExtent;
int ax_affected(const AxProposal *proposal, AxExtent *out);
/* Select a property from a sibling preview. The output is a fresh
   proposal on the accepted source. Section choices ignore v. */
enum { AX_POSITION, AX_OFFSET, AX_SECTION_POSITION, AX_SECTION_OFFSET,
       AX_POINT_RULE, AX_POINT_DECISION, AX_SECTION_DECISION };
int ax_adopt(const AxSpan *span, const AxProposal *alternative, AxSection selected,
             double v, uint32_t property, int replace, AxProposal *out);
int ax_accept(AxSpan *span, const AxProposal *proposal);

#ifdef __cplusplus
}
#endif
#endif

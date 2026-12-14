#ifndef THREEDAXIOM_H
#define THREEDAXIOM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* World space, millimetres. v follows the control points of each cubic.
   u crosses the span from boundary a to boundary b. */
typedef struct { double x, y, z; } AxPoint;
typedef struct { AxPoint p[4]; } AxCurve;
typedef struct { double left, station, right; } AxRegion;
typedef struct { uint64_t id, revision; double u; } AxSection;

enum { AX_NONE, AX_KEEP, AX_MOVE };
enum { AX_DESIGN, AX_SNAPSHOT, AX_EVIDENCE, AX_INFERENCE, AX_ASSUMPTION };
typedef struct {
    uint64_t source; /* design-local reference, 0 if unspecified */
    uint32_t kind;
} AxOrigin;

enum { AX_EQUAL_INNER = 1, AX_LOCAL };
typedef struct {
    double left, right; /* permitted v interval, full [0,1] for equal-inner */
    uint32_t rule;
} AxResponse;
typedef struct {
    AxRegion u;
    double v;
    AxPoint value; /* world position or offset from F(u.station,v), mm */
    AxOrigin origin;
    uint32_t mode;
    AxResponse response;
} AxPointDecision;
enum {
    AX_OK, AX_INVALID, AX_STALE, AX_PROTECTED, AX_OCCUPIED, AX_NUMERIC,
    AX_EXHAUSTED, AX_NONCUBIC
};

typedef struct {
    uint64_t id, revision;
    AxCurve a, b;
    AxRegion region;
    AxCurve value; /* KEEP stores the target, MOVE the displacement from base. */
    uint32_t mode; /* whole section only */
    uint32_t lock_sides; /* additionally preserve the spans at v=0 and v=1 */
    AxPointDecision point; /* independent of the provisional section */
} AxSpan;

/* Value-only API. Inputs must be non-null. Keep proposals separate from the
   accepted span. The caller allocates unique nonzero IDs in its design. */
typedef struct { AxSpan before, after; } AxProposal;

const char *ax_error(int status);
AxCurve ax_line(AxPoint start, AxPoint end);
int ax_create(uint64_t id, AxCurve a, AxCurve b, int lock_sides, AxSpan *out);
int ax_validate(const AxSpan *span);
int ax_observe(const AxSpan *span, double u, AxSection *out);
/* A derived section snapshot. Add weight(local,v)*delta to cubic when
   local.station is nonzero. The binding at knot shares the defining value. */
typedef struct {
    AxCurve cubic;
    AxRegion local;
    AxPoint delta;
    double knot;
    AxPoint value;
} AxProfile;

int ax_profile(const AxSpan *span, AxSection section, AxProfile *out);
int ax_evaluate(const AxProfile *profile, double v, AxPoint *out);
/* Exact cubic only. AX_NONCUBIC leaves out untouched. */
int ax_read(const AxSpan *span, AxSection section, AxCurve *out);
/* Maximum point response magnitude from the base, in mm (valid point span). */
double ax_peak(const AxSpan *span);
int ax_point(const AxSpan *span, double u, double v, AxPoint *out);
int ax_target(const AxSpan *span, AxSection section, uint32_t mode,
              AxCurve target, double left, double right, AxProposal *out);
/* Only the material point is retained. The response may use all three
   world axes within [left,right] and must vanish at both v endpoints. */
int ax_place(const AxSpan *span, AxSection section, uint32_t mode, double v,
             AxPoint target, double left, double right, AxOrigin origin,
             AxProposal *out);
int ax_place_with(const AxSpan *span, AxSection section, uint32_t mode, double v,
                  AxPoint target, double left, double right, AxOrigin origin,
                  AxResponse response, AxProposal *out);
/* Change only support and completion. Preserve the exact retained value. */
int ax_complete(const AxSpan *span, AxSection section, double left, double right,
                AxResponse response, AxProposal *out);
/* Explicitly adopt the WHOLE section through this point. */
int ax_through(const AxSpan *span, AxSection section, uint32_t mode,
               double v, AxPoint target, double left, double right, AxProposal *out);
int ax_boundaries(const AxSpan *span, AxCurve a, AxCurve b, AxProposal *out);
int ax_release(const AxSpan *span, AxProposal *out);
int ax_accept(AxSpan *span, const AxProposal *proposal);

#ifdef __cplusplus
}
#endif
#endif

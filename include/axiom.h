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
enum {
    AX_OK, AX_INVALID, AX_STALE, AX_PROTECTED, AX_OCCUPIED, AX_NUMERIC,
    AX_EXHAUSTED
};

typedef struct {
    uint64_t id, revision;
    AxCurve a, b;
    AxRegion region;
    AxCurve value; /* KEEP stores the target, MOVE the displacement from base. */
    uint32_t mode;
    uint32_t lock_sides; /* additionally preserve the spans at v=0 and v=1 */
} AxSpan;

/* Value-only API. Inputs must be non-null. Keep proposals separate from the
   accepted span. The caller allocates unique nonzero IDs in its design. */
typedef struct { AxSpan before, after; } AxProposal;

const char *ax_error(int status);
AxCurve ax_line(AxPoint start, AxPoint end);
int ax_create(uint64_t id, AxCurve a, AxCurve b, int lock_sides, AxSpan *out);
int ax_validate(const AxSpan *span);
int ax_observe(const AxSpan *span, double u, AxSection *out);
int ax_read(const AxSpan *span, AxSection section, AxCurve *out);
int ax_point(const AxSpan *span, double u, double v, AxPoint *out);
int ax_target(const AxSpan *span, AxSection section, uint32_t mode,
              AxCurve target, double left, double right, AxProposal *out);
/* Place a material point by changing its section, preserving both endpoints. */
int ax_through(const AxSpan *span, AxSection section, uint32_t mode,
               double v, AxPoint target, double left, double right, AxProposal *out);
int ax_boundaries(const AxSpan *span, AxCurve a, AxCurve b, AxProposal *out);
int ax_release(const AxSpan *span, AxProposal *out);
int ax_accept(AxSpan *span, const AxProposal *proposal);

#ifdef __cplusplus
}
#endif
#endif

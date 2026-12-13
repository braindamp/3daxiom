#ifndef AX_VECTOR_H
#define AX_VECTOR_H
#include "axiom.h"
#include <math.h>

static inline AxPoint ax_add(AxPoint p, AxPoint q) {
    return (AxPoint){p.x+q.x, p.y+q.y, p.z+q.z};
}
static inline AxPoint ax_sub(AxPoint p, AxPoint q) {
    return (AxPoint){p.x-q.x, p.y-q.y, p.z-q.z};
}
static inline AxPoint ax_mul(AxPoint p, double k) {
    return (AxPoint){p.x*k, p.y*k, p.z*k};
}
static inline AxPoint ax_mix(AxPoint p, AxPoint q, double t) {
    return ax_add(ax_mul(p, 1-t), ax_mul(q, t));
}
static inline int ax_finite(AxPoint p) {
    return isfinite(p.x) && isfinite(p.y) && isfinite(p.z);
}
#endif

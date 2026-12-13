#include "axiom.h"
#include "vector.h"
#include <float.h>
#include <stddef.h>

const char *ax_error(int status) {
    switch (status) {
    case AX_OK:        return "ok";
    case AX_INVALID:   return "invalid definition, mode or material coordinate";
    case AX_STALE:     return "source has changed; observe the current revision";
    case AX_PROTECTED: return "the requested change would move a protected endpoint";
    case AX_OCCUPIED:  return "another section is active; edit it or explicitly release it";
    case AX_NUMERIC:   return "non-finite or out-of-range geometry";
    case AX_EXHAUSTED: return "revision counter exhausted";
    default:           return "unknown geometry error";
    }
}

static int unit(double t) { return t >= 0.0 && t <= 1.0; }

static int same_point(AxPoint p, AxPoint q) {
    return p.x == q.x && p.y == q.y && p.z == q.z;
}

static int same_curve(const AxCurve *a, const AxCurve *b) {
    for (int i = 0; i < 4; ++i)
        if (!same_point(a->p[i], b->p[i])) return 0;
    return 1;
}

/* Leave headroom for forming the residual and adding it to a new base. */
static int bounded(AxPoint p) {
    const double limit = DBL_MAX / 32.0;
    return fabs(p.x) <= limit && fabs(p.y) <= limit && fabs(p.z) <= limit;
}

static int valid_curve(AxCurve c) {
    for (int i = 0; i < 4; ++i)
        if (!bounded(c.p[i])) return 0;
    return 1;
}

AxCurve ax_line(AxPoint start, AxPoint end) {
    return (AxCurve){{start, ax_mix(start, end, 1.0/3.0),
                     ax_mix(end, start, 1.0/3.0), end}};
}

static AxPoint at(AxCurve curve, double v) {
    if (v == 0.0) return curve.p[0];
    if (v == 1.0) return curve.p[3];
    for (int n = 3; n > 0; --n)
        for (int i = 0; i < n; ++i)
            curve.p[i] = ax_mix(curve.p[i], curve.p[i+1], v);
    return curve.p[0];
}

static AxCurve base(const AxSpan *span, double u) {
    if (u == 0.0) return span->a;
    if (u == 1.0) return span->b;
    AxCurve c;
    for (int i = 0; i < 4; ++i)
        c.p[i] = ax_mix(span->a.p[i], span->b.p[i], u);
    return c;
}

static AxCurve difference(AxCurve target, AxCurve source) {
    for (int i = 0; i < 4; ++i)
        target.p[i] = ax_sub(target.p[i], source.p[i]);
    return target;
}

static AxCurve displacement(const AxSpan *s) {
    return s->mode == AX_KEEP
        ? difference(s->value, base(s, s->region.station)) : s->value;
}

static int valid_region(AxRegion r) {
    return r.left >= 0.0 && r.left < r.station &&
           r.station < r.right && r.right <= 1.0;
}

int ax_validate(const AxSpan *s) {
    if (!s || !s->id || !s->revision || s->lock_sides > 1 || s->mode > AX_MOVE)
        return AX_INVALID;
    if (!valid_curve(s->a) || !valid_curve(s->b)) return AX_NUMERIC;
    if (s->mode == AX_NONE) return AX_OK;
    if (!valid_region(s->region)) return AX_INVALID;
    if (!valid_curve(s->value)) return AX_NUMERIC;
    if (s->lock_sides) {
        const AxPoint zero = {0, 0, 0};
        AxCurve d = displacement(s);
        if (!same_point(d.p[0], zero) || !same_point(d.p[3], zero))
            return AX_PROTECTED;
    }
    return AX_OK;
}

int ax_create(uint64_t id, AxCurve a, AxCurve b, int lock_sides, AxSpan *out) {
    if (!out || (lock_sides != 0 && lock_sides != 1)) return AX_INVALID;
    AxSpan s = {.id=id, .revision=1, .a=a, .b=b, .lock_sides=(uint32_t)lock_sides};
    int status = ax_validate(&s);
    if (status == AX_OK) *out = s;
    return status;
}

int ax_observe(const AxSpan *s, double u, AxSection *out) {
    if (!out || !unit(u)) return AX_INVALID;
    int status = ax_validate(s);
    if (status == AX_OK) *out = (AxSection){s->id, s->revision, u};
    return status;
}

static int resolve(const AxSpan *s, AxSection ref) {
    if (!unit(ref.u)) return AX_INVALID;
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    return (ref.id == s->id && ref.revision == s->revision) ? AX_OK : AX_STALE;
}

/* On each half use the distance to the closer endpoint. This avoids
   cancellation in the quintic near the maximum. */
static double ease(double t) {
    double x = t > 0.5 ? 1.0-t : t;
    double h = x*x*x * (10.0 + x * (6.0*x - 15.0));
    return t > 0.5 ? 1.0-h : h;
}

static AxCurve section_at(const AxSpan *s, double u) {
    AxCurve c = base(s, u);
    if (s->mode == AX_NONE) return c;
    AxRegion r = s->region;
    if (u <= r.left || u >= r.right) return c;
    if (u == r.station && s->mode == AX_KEEP) return s->value;
    double t = u < r.station ? (u-r.left)/(r.station-r.left)
                             : (r.right-u)/(r.right-r.station);
    double w = ease(t);
    AxCurve d = displacement(s);
    for (int i = 0; i < 4; ++i)
        c.p[i] = ax_add(c.p[i], ax_mul(d.p[i], w));
    return c;
}

int ax_read(const AxSpan *s, AxSection ref, AxCurve *out) {
    if (!out) return AX_INVALID;
    int status = resolve(s, ref);
    if (status == AX_OK) *out = section_at(s, ref.u);
    return status;
}

int ax_point(const AxSpan *s, double u, double v, AxPoint *out) {
    if (!out || !unit(u) || !unit(v)) return AX_INVALID;
    int status = ax_validate(s);
    if (status == AX_OK) *out = at(section_at(s, u), v);
    return status;
}

static int propose(const AxSpan *s, AxSpan candidate, AxProposal *out) {
    if (!out) return AX_INVALID;
    if (s->revision == UINT64_MAX) return AX_EXHAUSTED;
    candidate.revision = s->revision + 1;
    int status = ax_validate(&candidate);
    if (status == AX_OK) *out = (AxProposal){*s, candidate};
    return status;
}

int ax_target(const AxSpan *s, AxSection ref, uint32_t mode, AxCurve target,
              double left, double right, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (mode != AX_KEEP && mode != AX_MOVE) return AX_INVALID;
    if (ref.u == 0 || ref.u == 1) return AX_PROTECTED;
    if (s->mode != AX_NONE && ref.u != s->region.station) return AX_OCCUPIED;
    if (!valid_curve(target)) return AX_NUMERIC;
    AxSpan next = *s;
    next.mode = mode;
    next.region = (AxRegion){left, ref.u, right};
    /* Always measure against the underlying span. Measuring against the
       displayed curve here would lose the effect of the previous edit. */
    next.value = mode == AX_KEEP ? target : difference(target, base(s, ref.u));
    return propose(s, next, out);
}

int ax_through(const AxSpan *s, AxSection ref, uint32_t mode, double v,
               AxPoint target, double left, double right, AxProposal *out) {
    if (!unit(v)) return AX_INVALID;
    if (!bounded(target)) return AX_NUMERIC;
    AxCurve c;
    int status = ax_read(s, ref, &c);
    if (status != AX_OK) return status;
    if (v == 0 || v == 1) return AX_PROTECTED;
    /* B1(v) + B2(v) = 3v(1-v). Divide per component to avoid overflowing
       the reciprocal when the point is extremely close to an endpoint. */
    double influence = 3.0*v*(1.0-v);
    if (!(influence > 0)) return AX_NUMERIC;
    AxPoint diff = ax_sub(target, at(c, v));
    AxPoint d = {diff.x/influence, diff.y/influence, diff.z/influence};
    c.p[1] = ax_add(c.p[1], d);
    c.p[2] = ax_add(c.p[2], d);
    return ax_target(s, ref, mode, c, left, right, out);
}

int ax_boundaries(const AxSpan *s, AxCurve a, AxCurve b, AxProposal *out) {
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    AxSpan next = *s;
    next.a = a;
    next.b = b;
    return propose(s, next, out);
}

int ax_release(const AxSpan *s, AxProposal *out) {
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    if (s->mode == AX_NONE) return AX_INVALID;
    AxSpan next = *s;
    next.mode = AX_NONE;
    next.value = (AxCurve){0};
    next.region = (AxRegion){0};
    return propose(s, next, out);
}

static int same_source(const AxSpan *a, const AxSpan *b) {
    if (a->id != b->id || a->revision != b->revision ||
        a->mode != b->mode || a->lock_sides != b->lock_sides ||
        !same_curve(&a->a, &b->a) || !same_curve(&a->b, &b->b)) return 0;
    return a->mode == AX_NONE ||
           (a->region.left == b->region.left &&
            a->region.station == b->region.station &&
            a->region.right == b->region.right && same_curve(&a->value, &b->value));
}

int ax_accept(AxSpan *s, const AxProposal *proposal) {
    if (!s || !proposal) return AX_INVALID;
    if (!same_source(s, &proposal->before)) return AX_STALE;
    if (s->revision == UINT64_MAX) return AX_EXHAUSTED;
    const AxSpan *next = &proposal->after;
    if (s->id != next->id || next->revision != s->revision+1 ||
        s->lock_sides != next->lock_sides) return AX_INVALID;
    int status = ax_validate(next);
    if (status == AX_OK) *s = *next;
    return status;
}

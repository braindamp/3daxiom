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
    case AX_OCCUPIED:  return "another property is retained; revise it or explicitly release it";
    case AX_NUMERIC:   return "non-finite or out-of-range geometry";
    case AX_NONCUBIC:  return "piecewise section requires a continuous profile";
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

/* Equal inner control changes have combined basis weight 3v(1-v).
   Divide components directly, even when the reciprocal would overflow. */
static AxPoint inner_change(AxPoint delta, double v) {
    double k = 3.0*v*(1.0-v);
    return (AxPoint){delta.x/k, delta.y/k, delta.z/k};
}

static AxPoint residual(const AxSpan *s, const AxPointDecision *p) {
    return p->mode == AX_KEEP
        ? ax_sub(p->value, at(base(s, p->u.station), p->v)) : p->value;
}

double ax_peak(const AxSpan *s) {
    if (!s || !s->point.mode || ax_validate(s) != AX_OK) return NAN;
    const AxPointDecision *p = &s->point;
    AxPoint d = residual(s, p);
    if (p->response.rule == AX_EQUAL_INNER)
        d = ax_mul(inner_change(d, p->v), 0.75);
    return hypot(d.x, hypot(d.y, d.z));
}

static int validate_point(const AxSpan *s, const AxPointDecision *p) {
    if (p->mode > AX_MOVE || !valid_region(p->u) || !(p->v > 0 && p->v < 1) ||
        p->origin.kind > AX_ASSUMPTION) return AX_INVALID;
    AxResponse r = p->response;
    if (!valid_region((AxRegion){r.left, p->v, r.right})) return AX_INVALID;
    if (r.rule == AX_EQUAL_INNER) {
        if (r.left != 0 || r.right != 1) return AX_INVALID;
    } else if (r.rule != AX_LOCAL) return AX_INVALID;
    if (!bounded(p->value)) return AX_NUMERIC;
    if (r.rule == AX_EQUAL_INNER && !bounded(inner_change(residual(s, p), p->v)))
        return AX_NUMERIC;
    return AX_OK;
}

int ax_validate(const AxSpan *s) {
    if (!s || !s->id || !s->revision || s->lock_sides > 1 || s->mode > AX_MOVE)
        return AX_INVALID;
    if (!valid_curve(s->a) || !valid_curve(s->b)) return AX_NUMERIC;
    if (s->point.mode != AX_NONE) {
        if (s->mode != AX_NONE) return AX_OCCUPIED;
        return validate_point(s, &s->point);
    }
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

static double weight(AxRegion r, double u) {
    if (u <= r.left || u >= r.right) return 0;
    if (u == r.station) return 1;
    return ease(u < r.station ? (u-r.left)/(r.station-r.left)
                              : (r.right-u)/(r.right-r.station));
}

static AxCurve through(AxCurve c, AxPoint change) {
    c.p[1] = ax_add(c.p[1], change);
    c.p[2] = ax_add(c.p[2], change);
    return c;
}

static AxCurve section_at(const AxSpan *s, double u) {
    AxCurve c = base(s, u);
    if (s->mode == AX_NONE) return c;
    double w = weight(s->region, u);
    if (!w) return c;
    if (u == s->region.station && s->mode == AX_KEEP) return s->value;
    AxCurve d = displacement(s);
    for (int i = 0; i < 4; ++i)
        c.p[i] = ax_add(c.p[i], ax_mul(d.p[i], w));
    return c;
}

/* Build once per material section. No control polygon or sampling grid
   becomes an input to a subsequent decision. */
static AxProfile profile_at(const AxSpan *s, double u) {
    AxProfile result = {.cubic=section_at(s, u)};
    const AxPointDecision *p = &s->point;
    if (!p->mode) return result;
    double w = weight(p->u, u);
    if (!w) return result;
    if (u == p->u.station) {
        result.knot = p->v;
        result.value = p->mode == AX_KEEP ? p->value
                     : ax_add(at(result.cubic, p->v), p->value);
    }
    AxPoint d = residual(s, p);
    if (p->response.rule == AX_EQUAL_INNER)
        result.cubic = through(result.cubic, ax_mul(inner_change(d, p->v), w));
    else if (!same_point(d, (AxPoint){0})) {
        result.local = (AxRegion){p->response.left, p->v, p->response.right};
        result.delta = ax_mul(d, w);
    }
    return result;
}

int ax_profile(const AxSpan *s, AxSection ref, AxProfile *out) {
    if (!out) return AX_INVALID;
    int status = resolve(s, ref);
    if (status == AX_OK) *out = profile_at(s, ref.u);
    return status;
}

int ax_evaluate(const AxProfile *p, double v, AxPoint *out) {
    if (!p || !out || !unit(v)) return AX_INVALID;
    if (p->knot && v == p->knot) {
        *out = p->value;
        return AX_OK;
    }
    AxPoint x = at(p->cubic, v);
    if (p->local.station) {
        double w = weight(p->local, v);
        if (w) x = ax_add(x, ax_mul(p->delta, w));
    }
    *out = x;
    return AX_OK;
}

int ax_read(const AxSpan *s, AxSection ref, AxCurve *out) {
    if (!out) return AX_INVALID;
    AxProfile p;
    int status = ax_profile(s, ref, &p);
    if (status != AX_OK) return status;
    if (p.local.station) return AX_NONCUBIC;
    *out = p.cubic;
    return AX_OK;
}

int ax_point(const AxSpan *s, double u, double v, AxPoint *out) {
    if (!out || !unit(u) || !unit(v)) return AX_INVALID;
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    AxProfile p = profile_at(s, u);
    return ax_evaluate(&p, v, out);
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
    if (s->point.mode != AX_NONE ||
        (s->mode != AX_NONE && ref.u != s->region.station)) return AX_OCCUPIED;
    if (!valid_curve(target)) return AX_NUMERIC;
    AxSpan next = *s;
    next.mode = mode;
    next.region = (AxRegion){left, ref.u, right};
    /* Always measure against the underlying span. Measuring against the
       displayed curve here would lose the effect of the previous edit. */
    next.value = mode == AX_KEEP ? target : difference(target, base(s, ref.u));
    return propose(s, next, out);
}

int ax_place(const AxSpan *s, AxSection ref, uint32_t mode, double v,
             AxPoint target, double left, double right, AxOrigin origin,
             AxProposal *out) {
    AxResponse r = {0, 1, AX_EQUAL_INNER};
    return ax_place_with(s, ref, mode, v, target, left, right, origin, r, out);
}

int ax_place_with(const AxSpan *s, AxSection ref, uint32_t mode, double v,
                  AxPoint target, double left, double right, AxOrigin origin,
                  AxResponse response, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (!unit(v) || (mode != AX_KEEP && mode != AX_MOVE)) return AX_INVALID;
    if (ref.u == 0 || ref.u == 1 || v == 0 || v == 1) return AX_PROTECTED;
    if (s->mode != AX_NONE || (s->point.mode != AX_NONE &&
        (s->point.u.station != ref.u || s->point.v != v))) return AX_OCCUPIED;
    if (!bounded(target)) return AX_NUMERIC;
    AxSpan next = *s;
    next.point = (AxPointDecision){
        .u={left, ref.u, right}, .v=v, .origin=origin,
        .mode=mode, .response=response,
        .value=mode == AX_KEEP ? target : ax_sub(target, at(base(s, ref.u), v))
    };
    return propose(s, next, out);
}

int ax_complete(const AxSpan *s, AxSection ref, double left, double right,
                AxResponse response, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (!s->point.mode || ref.u != s->point.u.station) return AX_INVALID;
    AxSpan next = *s;
    next.point.u = (AxRegion){left, ref.u, right};
    next.point.response = response;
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
    c = through(c, inner_change(ax_sub(target, at(c, v)), v));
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
    if (s->mode == AX_NONE && s->point.mode == AX_NONE) return AX_INVALID;
    AxSpan next = *s;
    next.mode = AX_NONE;
    next.point = (AxPointDecision){0};
    next.value = (AxCurve){0};
    next.region = (AxRegion){0};
    return propose(s, next, out);
}

static int same_region(AxRegion a, AxRegion b) {
    return a.left == b.left && a.station == b.station && a.right == b.right;
}

static int same_source(const AxSpan *a, const AxSpan *b) {
    if (a->id != b->id || a->revision != b->revision ||
        a->mode != b->mode || a->lock_sides != b->lock_sides ||
        !same_curve(&a->a, &b->a) || !same_curve(&a->b, &b->b)) return 0;
    const AxPointDecision *p = &a->point, *q = &b->point;
    if (p->mode != q->mode) return 0;
    if (p->mode != AX_NONE)
        return same_region(p->u, q->u) && p->v == q->v &&
               p->response.rule == q->response.rule &&
               p->response.left == q->response.left && p->response.right == q->response.right &&
               same_point(p->value, q->value) &&
               p->origin.kind == q->origin.kind && p->origin.source == q->origin.source;
    return a->mode == AX_NONE ||
           (same_region(a->region, b->region) && same_curve(&a->value, &b->value));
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

#include "axiom.h"
#include "vector.h"
#include "state.h"
#include <float.h>
#include <stddef.h>
#include <stdatomic.h>

/* The prospective revision alone cannot distinguish sibling alternatives.
   Reserve the upper bit for read-only candidates. Copies share identity. */
#define PREVIEW (UINT64_C(1) << 63)

int ax_new_state(uint64_t *state, int preview) {
    static _Atomic uint64_t serial = 0;
    uint64_t n = atomic_load_explicit(&serial, memory_order_relaxed);
    do {
        if (n == PREVIEW-1) return AX_EXHAUSTED;
    } while (!atomic_compare_exchange_weak_explicit(&serial, &n, n+1,
              memory_order_relaxed, memory_order_relaxed));
    *state = (n+1) | (preview ? PREVIEW : 0);
    return AX_OK;
}

int ax_is_preview(const AxSpan *s) {
    return s && (s->state & PREVIEW) != 0;
}

int ax_restore(AxSpan *s) {
    if (!s || s->state) return AX_INVALID;
    int status = ax_validate(s);
    return status == AX_OK ? ax_new_state(&s->state, 0) : status;
}

const char *ax_error(int status) {
    switch (status) {
    case AX_OK:        return "ok";
    case AX_NO_EFFECT: return "changing this dimension cannot move the selected point";
    case AX_CYLINDRICAL: return "the result must stay cylindrical. Edit the shared dimensions or change cylinder mode";
    case AX_REPLACE:   return "explicit replacement required for a retained decision or wider permission";
    case AX_DEPENDENCY:return "the selected relationship needs its original camera and guide";
    case AX_INCOMPLETE: return "supply both oriented boundaries before realisation";
    case AX_INVALID:   return "invalid definition, mode or material coordinate";
    case AX_STALE:     return "source has changed; observe the current revision";
    case AX_PROTECTED: return "the requested change would move a protected endpoint";
    case AX_OCCUPIED:  return "this evaluator supports two points and one whole section";
    case AX_NUMERIC:   return "numeric range or conditioning limit; consider local support";
    case AX_OVERLAP:   return "point on retained section unsupported; revise the section explicitly";
    case AX_PARALLEL:  return "permitted direction is parallel to the guide plane";
    case AX_OUTSIDE:   return "intersection lies beyond the marked segment";
    case AX_BOUND:     return "guide is already bound; rebind or release explicitly";
    case AX_NO_CAMERA: return "a calibrated image is required";
    case AX_NO_GUIDE:  return "a marked image segment is required";
    case AX_BEHIND:    return "non-positive projected depth";
    case AX_REDUNDANT: return "the same point decision was supplied twice";
    case AX_CONFLICT:  return "two different positions requested for the same point";
    case AX_AMBIGUOUS: return "no unique selection or movement";
    case AX_NONCUBIC:  return "this section requires a continuous profile";
    case AX_EXHAUSTED: return "revision counter exhausted";
    case AX_ATTACHED:  return "attachment owns translation. Orient the part or detach it first";
    case AX_CYCLE:     return "a one-way attachment cannot depend on itself";
    case AX_MEMORY:    return "unable to allocate design storage";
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

static AxPoint cross(AxPoint a, AxPoint b) {
    return (AxPoint){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

static double dot(AxPoint a, AxPoint b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

static int normalize(AxPoint p, AxPoint *out) {
    double scale = fmax(fabs(p.x), fmax(fabs(p.y), fabs(p.z)));
    if (!ax_finite(p) || !scale) return 0;
    p = (AxPoint){p.x/scale, p.y/scale, p.z/scale};
    *out = ax_mul(p, 1/sqrt(dot(p,p)));
    return 1;
}

static int check_form(AxForm f) {
    if (f.kind == AX_CUBIC || f.kind == AX_LINE) return AX_OK;
    if (f.kind != AX_ARC || !(f.radius > 0) || !f.turns || !(fabs(f.turns) <= 1))
        return AX_INVALID;
    if (!bounded(f.centre) || f.radius > DBL_MAX/64 ||
        !(fabs(dot(f.normal,f.normal)-1) <= 16*DBL_EPSILON) ||
        !(fabs(dot(f.start,f.start)-1) <= 16*DBL_EPSILON) ||
        !(fabs(dot(f.normal,f.start)) <= 16*DBL_EPSILON)) return AX_NUMERIC;
    return AX_OK;
}

int ax_arc(AxPoint centre, double radius, AxPoint normal, AxPoint hint,
           double turns, AxForm *out) {
    AxForm f = {.kind=AX_ARC, .centre=centre, .radius=radius, .turns=turns};
    if (!out || !normalize(normal, &f.normal) || !normalize(hint, &hint))
        return AX_INVALID;
    AxPoint side = cross(f.normal, hint);
    if (dot(side,side) <= DBL_EPSILON) return AX_NUMERIC;
    if (!normalize(cross(side, f.normal), &f.start)) return AX_INVALID;
    int status = check_form(f);
    if (status == AX_OK) *out = f;
    return status;
}

/* Reduce about the shared cut before converting turns to radians. */
static void phase(double turns, double *cm1, double *sn) {
    double t = turns > 0.5 ? turns-1 : turns;
    if (!t) { *cm1 = 0; *sn = 0; return; }
    if (fabs(t) == 0.5) { *cm1 = -2; *sn = 0; return; }
    if (fabs(t) == 0.25) { *cm1 = -1; *sn = copysign(1, t); return; }
    double half = 3.14159265358979323846*t;
    double h = sin(half);
    *cm1 = -2*h*h;
    *sn = sin(2*half);
}

static AxBend bend(AxForm f, double scale) {
    if (f.kind != AX_ARC || !scale) return (AxBend){0};
    double r = f.radius*scale;
    return (AxBend){ax_mul(f.start, r),
                    ax_mul(cross(f.normal,f.start), f.turns < 0 ? -r : r),
                    fabs(f.turns)};
}

static AxCurve polynomial(AxCurve c, AxForm f) {
    if (f.kind == AX_CUBIC) return c;
    if (f.kind == AX_LINE) return ax_line(c.p[0], c.p[3]);
    AxBend b = bend(f, 1);
    AxPoint start = ax_add(f.centre, b.cosine);
    if (b.turns == 1) return (AxCurve){{start, start, start, start}};
    double cm1, sn;
    phase(b.turns, &cm1, &sn);
    AxPoint end = ax_add(f.centre, ax_add(ax_mul(b.cosine, 1+cm1), ax_mul(b.sine, sn)));
    return ax_line(start, end);
}

static AxForm cylinder_section(const AxSpan *s, double u) {
    AxForm f = s->forms[0];
    f.centre = ax_add(f.centre, ax_mul(f.normal, u*s->cylinder.height));
    return f;
}

AxForm ax_boundary_form(const AxSpan *s, unsigned index) {
    if (!s || index > 1) return (AxForm){0};
    return s->cylinder.mode ? cylinder_section(s, index) : s->forms[index];
}

/* A shared angular law contributes once with unit weight at every u.
   The signed height enters only through the translated chord. */
static double arc_weight(const AxSpan *s, int i, double u) {
    if (s->cylinder.mode) return i == 0;
    return i ? u : 1-u;
}

/* Only the polynomial component participates in endpoint constraints.
   Every remaining term vanishes identically at both sides. */
static AxCurve base(const AxSpan *s, double u) {
    if (s->cylinder.mode) return polynomial(s->a, cylinder_section(s,u));
    if (u == 1) return polynomial(s->b, s->forms[1]);
    AxCurve a = polynomial(s->a, s->forms[0]);
    if (u == 0) return a;
    AxCurve b = polynomial(s->b, s->forms[1]);
    for (int i = 0; i < 4; ++i) a.p[i] = ax_mix(a.p[i], b.p[i], u);
    return a;
}

static AxPoint add_bend(AxPoint x, AxBend b, double v) {
    if (!b.turns || v == 0 || v == 1) return x;
    double cm1, sn, end_c, end_s;
    phase(b.turns*v, &cm1, &sn);
    phase(b.turns, &end_c, &end_s);
    return ax_add(x, ax_add(ax_mul(b.cosine, cm1-v*end_c),
                            ax_mul(b.sine, sn-v*end_s)));
}

static AxPoint base_point(const AxSpan *s, double u, double v) {
    AxPoint x = at(base(s,u), v);
    for (int i = 0; i < 2; ++i)
        x = add_bend(x, bend(s->forms[i], arc_weight(s,i,u)), v);
    return x;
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

static void section_value(AxSpan *next, const AxSpan *source, AxCurve target) {
    double a = next->region.station;
    int move = next->mode == AX_MOVE;
    next->value = move ? difference(target, base(source, a)) : target;
    for (int i = 0; i < 2; ++i)
        next->frozen[i] = bend(source->forms[i], move ? -arc_weight(source,i,a) : 0);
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

/* Validation establishes that every live projection has a unique result.
   Keep the world line in the definition and recompute its intersection. */
static AxPoint position(const AxSpan *s, const AxPointDecision *p) {
    if (p->mode == AX_MOVE)
        return ax_add(base_point(s, p->u.station, p->v), p->value);
    AxPoint result = p->value;
    if (p->mode == AX_ON_GUIDE)
        ax_intersect(&s->reference, p->value, p->direction, &result);
    return result;
}

static AxPoint residual(const AxSpan *s, const AxPointDecision *p) {
    return p->mode == AX_MOVE ? p->value
        : ax_sub(position(s, p), base_point(s, p->u.station, p->v));
}

static int earlier(const AxPointDecision *a, const AxPointDecision *b) {
    return a->u.station < b->u.station ||
           (a->u.station == b->u.station && a->v < b->v);
}

static double material_v(const AxSpan *s, double v) {
    return s->cylinder.periodic && v == 1 ? 0 : v;
}

static AxResponse default_response(const AxSpan *s) {
    return (AxResponse){0, 1, s && s->cylinder.periodic ? AX_RING : AX_EQUAL_INNER};
}

static int find_point(const AxSpan *s, double u, double v) {
    v = material_v(s, v);
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = s->points+i;
        if (p->mode && p->u.station == u && p->v == v) return i;
    }
    return -1;
}

/* Cardinal responses by construction. A quintic can end at another
   decision without changing the granted support or storing a coefficient. */
static AxRegion stop_at(AxRegion r, double x) {
    if (x > r.left && x < r.station) r.left = x;
    if (x < r.right && x > r.station) r.right = x;
    return r;
}

AxRegion ax_section_support(const AxSpan *s) {
    AxRegion r = s->region;
    for (int i = 0; i < AX_POINTS; ++i)
        if (s->points[i].mode) r = stop_at(r, s->points[i].u.station);
    return r;
}

typedef struct {
    AxRegion u, v;
    double root; /* nonzero for the cubic with an additional protected v */
} Basis;

/* Lift a local grant across the cut once, keeping its station canonical.
   The retained response keeps the author's original limits. */
static AxRegion grant(const AxPointDecision *p) {
    AxRegion r = {p->response.left, p->v, p->response.right};
    if (r.left > r.right) {
        if (p->v >= r.left) r.right += 1;
        else r.left -= 1;
    }
    return r;
}

static double lift(AxRegion r, double v) {
    if (r.left < 0 && v > r.right) return v-1;
    if (r.right > 1 && v < r.left) return v+1;
    return v;
}

static Basis basis(const AxSpan *s, unsigned i) {
    const AxPointDecision *p = s->points+i;
    Basis b = {p->u, grant(p), 0};
    if (s->mode) b.u = stop_at(b.u, s->region.station);
    const AxPointDecision *q = s->points+(1-i);
    if (p->response.rule == AX_RING) {
        /* A lone response fades to zero at its antipode. Two on one
           ring use each other's stations as the common zero and one.
           The two quintics then sum to one on both paths around it. */
        double t = p->v;
        b.v = (AxRegion){t-0.5, t, t+0.5};
        if (q->mode && q->u.station == p->u.station) {
            double a = q->v;
            b.v = a < t ? (AxRegion){a,t,a+1} : (AxRegion){a-1,t,a};
            return b;
        }
    }
    if (!q->mode) return b;
    double other = lift(b.v, q->v);
    if (other <= b.v.left || other >= b.v.right) return b;
    if (q->u.station != p->u.station) b.u = stop_at(b.u, q->u.station);
    else if (p->response.rule == AX_LOCAL) b.v = stop_at(b.v, other);
    else b.root = q->v;
    return b;
}

/* For t=p->v and protected s=root, the changes are the two interior
   Bernstein coefficients of v(1-v)(v-s) / (t(1-t)(t-s)) times delta. */
static void controls(AxPoint delta, double t, double root, AxPoint *a, AxPoint *b) {
    *a = *b = inner_change(delta, t);
    if (root && !same_point(delta, (AxPoint){0})) {
        *a = ax_mul(*a, -root/(t-root));
        *b = ax_mul(*b, (1-root)/(t-root));
    }
}

static int validate_point(const AxSpan *s, const AxPointDecision *p) {
    int ring = s->cylinder.periodic;
    if (p->mode > AX_ON_GUIDE || !valid_region(p->u) || !(p->v >= 0 && p->v < 1) ||
        (!ring && p->v == 0) ||
        p->origin.kind > AX_ASSUMPTION) return AX_INVALID;
    AxResponse r = p->response;
    if (r.rule == AX_LOCAL) {
        if (!unit(r.left) || !unit(r.right) || (!ring && r.left > r.right))
            return AX_INVALID;
        AxRegion g = grant(p);
        if (!(g.left < g.station && g.station < g.right)) return AX_INVALID;
    } else if (r.rule == (ring ? AX_RING : AX_EQUAL_INNER)) {
        if (r.left != 0 || r.right != 1) return AX_INVALID;
    } else return AX_INVALID;
    return bounded(p->value) ? AX_OK : AX_NUMERIC;
}

static int check_base(const AxSpan *s) {
    if (s->cylinder.periodic && (s->cylinder.periodic != 1 || !s->cylinder.mode ||
        fabs(s->forms[0].turns) != 1 || s->lock_sides)) return AX_INVALID;
    if (s->cylinder.mode) {
        if (s->cylinder.mode > AX_CYLINDER_REQUIRED || s->forms[0].kind != AX_ARC ||
            s->forms[1].kind != AX_CUBIC || !isfinite(s->cylinder.height) ||
            !s->cylinder.height) return AX_INVALID;
    } else if (s->cylinder.height != 0) return AX_INVALID;
    for (int i = 0; i < 2; ++i) {
        int status = check_form(ax_boundary_form(s, i));
        if (status != AX_OK) return status;
        if (!valid_curve(base(s,i))) return AX_NUMERIC;
    }
    return AX_OK;
}

int ax_validate(const AxSpan *s) {
    if (!s || !s->id || !s->revision || s->lock_sides > 1 || s->mode > AX_MOVE)
        return AX_INVALID;
    if (s->reference.image || s->reference.guide) {
        int status = ax_check_reference(&s->reference);
        if (status != AX_OK) return status;
    }
    int base_status = check_base(s);
    if (base_status != AX_OK) return base_status;
    int required = s->cylinder.mode == AX_CYLINDER_REQUIRED;
    for (int i = 0; i < 2; ++i) {
        AxBend b = s->frozen[i];
        if (b.turns && (s->mode != AX_MOVE || !unit(b.turns) ||
            !bounded(b.cosine) || !bounded(b.sine))) return AX_INVALID;
    }
    int guided = 0;
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = s->points+i;
        if (!p->mode) continue;
        int status = validate_point(s, p);
        if (status != AX_OK) return status;
        if (p->mode == AX_ON_GUIDE) {
            if (guided++) return AX_BOUND;
            AxPoint hit;
            status = ax_intersect(&s->reference, p->value, p->direction, &hit);
            if (status != AX_OK) return status;
            if (!bounded(hit)) return AX_NUMERIC;
            if (p->origin.kind != AX_DESIGN || p->origin.source != s->reference.guide)
                return AX_BOUND;
        }
        if (required && !same_point(residual(s,p), (AxPoint){0})) return AX_CYLINDRICAL;
        if (i && (!s->points[i-1].mode || !earlier(p-1, p))) return AX_INVALID;
        if (s->mode && s->region.station == p->u.station) return AX_OVERLAP;
    }
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = s->points+i;
        if (!p->mode || p->response.rule != AX_EQUAL_INNER) continue;
        double root = basis(s, i).root;
        /* Avoid losing half the mantissa to nearly coincident cubic nodes.
           This is a response limitation, never a tolerance on a target. */
        if (root && fabs(p->v-root) < sqrt(DBL_EPSILON) &&
            !same_point(residual(s, p), (AxPoint){0})) return AX_NUMERIC;
        AxPoint a, b;
        controls(residual(s, p), p->v, root, &a, &b);
        if (!bounded(a) || !bounded(b)) return AX_NUMERIC;
    }
    if (s->mode == AX_NONE) return AX_OK;
    /* A general cubic target cannot promise periodic derivatives. */
    if (s->cylinder.periodic) return AX_NONCUBIC;
    if (!valid_region(s->region)) return AX_INVALID;
    if (!valid_curve(s->value)) return AX_NUMERIC;
    if (required) {
        /* A cubic target cannot coincide with a nondegenerate arc.
           A retained zero displacement leaves the cylinder unchanged. */
        if (s->mode != AX_MOVE || s->frozen[0].turns || s->frozen[1].turns ||
            !same_curve(&s->value, &(AxCurve){0})) return AX_CYLINDRICAL;
    }
    if (s->lock_sides) {
        const AxPoint zero = {0, 0, 0};
        AxCurve d = displacement(s);
        if (!same_point(d.p[0], zero) || !same_point(d.p[3], zero))
            return AX_PROTECTED;
    }
    return AX_OK;
}

static double lobe(double v, double root) {
    return v*(1-v)*fabs(v-root);
}

int ax_influence(const AxSpan *s, unsigned i, AxInfluence *out) {
    if (!out || i >= AX_POINTS) return AX_INVALID;
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    const AxPointDecision *p = s->points+i;
    if (!p->mode) return AX_INVALID;
    Basis b = basis(s, i);
    AxPoint d = residual(s, p);
    double gain = 1;
    if (p->response.rule == AX_EQUAL_INNER) {
        double peak = 0.25, r = b.root;
        if (r) {
            /* The two extrema of v(1-v)(v-r) bracket the protected point. */
            double k = sqrt(1-r+r*r);
            peak = fmax(lobe((1+r-k)/3, r), lobe((1+r+k)/3, r)) / fabs(p->v-r);
        }
        gain = peak / (p->v*(1-p->v));
        if (!same_point(d, (AxPoint){0})) d = ax_mul(inner_change(d, p->v), 3*peak);
    }
    *out = (AxInfluence){b.u, b.v, gain, hypot(d.x, hypot(d.y, d.z)),
                         b.root ? AX_CARDINAL : p->response.rule};
    return AX_OK;
}

double ax_peak(const AxSpan *s) {
    AxInfluence impact;
    return ax_influence(s, 0, &impact) == AX_OK && !s->points[1].mode
        ? impact.peak_mm : NAN;
}

int ax_create(uint64_t id, AxCurve a, AxCurve b, int lock_sides, AxSpan *out) {
    if (!out || (lock_sides != 0 && lock_sides != 1)) return AX_INVALID;
    AxSpan s = {.id=id, .revision=1, .a=a, .b=b, .lock_sides=(uint32_t)lock_sides};
    int status = ax_restore(&s);
    if (status == AX_OK) *out = s;
    return status;
}

int ax_observe(const AxSpan *s, double u, AxSection *out) {
    if (!out || !unit(u)) return AX_INVALID;
    int status = ax_validate(s);
    if (!s || !s->state) return AX_INVALID;
    if (status == AX_OK) *out = (AxSection){s->id, s->revision, u, s->state};
    return status;
}

static int resolve(const AxSpan *s, AxSection ref) {
    if (!unit(ref.u)) return AX_INVALID;
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    return (ref.id == s->id && ref.revision == s->revision && ref.state == s->state && s->state) ? AX_OK : AX_STALE;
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

/* Differentiate the two halves in their own material intervals.
   The join and both limits have zero slope by construction. */
static double weight_slope(AxRegion r, double x) {
    if (x <= r.left || x >= r.right || x == r.station) return 0;
    double end = x < r.station ? r.left : r.right;
    double width = r.station-end;
    double t = (x-end)/width;
    double q = t*(1-t);
    return 30*q*q/width;
}

static AxCurve through(AxCurve c, AxPoint change) {
    c.p[1] = ax_add(c.p[1], change);
    c.p[2] = ax_add(c.p[2], change);
    return c;
}

static AxCurve section_at(const AxSpan *s, double u, double w, int du) {
    AxCurve c;
    if (!du) c = base(s,u);
    else if (s->cylinder.mode) {
        AxPoint axis = ax_mul(s->forms[0].normal, s->cylinder.height);
        c = (AxCurve){{axis,axis,axis,axis}};
    } else c = difference(base(s,1),base(s,0));
    if (!w) return c;
    if (!du && u == s->region.station && s->mode == AX_KEEP) return s->value;
    AxCurve d = displacement(s);
    for (int i = 0; i < 4; ++i)
        c.p[i] = ax_add(c.p[i], ax_mul(d.p[i], w));
    return c;
}

/* Cancel equal and opposite operands before summation. No tolerance
   can establish that a nearly circular or nearly cubic curve is exact. */
static void append_bend(AxProfile *p, AxBend b) {
    if (!b.turns) return;
    for (int i = 0; i < AX_BENDS; ++i) {
        AxBend *q = p->bends+i;
        if (!q->turns) { *q = b; return; }
        if (q->turns == b.turns && same_point(q->cosine, ax_mul(b.cosine,-1)) &&
            same_point(q->sine, ax_mul(b.sine,-1))) {
            for (; i+1 < AX_BENDS; ++i) p->bends[i] = p->bends[i+1];
            p->bends[AX_BENDS-1] = (AxBend){0};
            return;
        }
    }
}

/* The section and its u derivative use the same functions of v. Only
   interpolation coefficients and support weights vary along u. */
static AxProfile section_profile(const AxSpan *s, double u, int du) {
    double influence = 0;
    if (s->mode) {
        AxRegion support = ax_section_support(s);
        influence = du ? weight_slope(support,u) : weight(support,u);
    }
    AxProfile result = {.cubic=section_at(s,u,influence,du), .periodic=s->cylinder.periodic};
    for (int i = 0; i < 2; ++i) {
        double coeff = du ? (s->cylinder.mode ? 0 : i ? 1 : -1) : arc_weight(s,i,u);
        if (s->mode == AX_KEEP)
            coeff -= influence * arc_weight(s,i,s->region.station);
        append_bend(&result, bend(s->forms[i], coeff));
        if (influence && s->frozen[i].turns) {
            AxBend b = s->frozen[i];
            b.cosine = ax_mul(b.cosine, influence);
            b.sine = ax_mul(b.sine, influence);
            append_bend(&result, b);
        }
    }
    for (unsigned i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = s->points+i;
        if (!p->mode) break;
        Basis b = basis(s, i);
        double w = du ? weight_slope(b.u,u) : weight(b.u,u);
        if (!w) continue;
        AxTerm *term = result.terms+i;
        if (!du && u == p->u.station) {
            term->has_knot = 1;
            term->knot = p->v;
            term->value = position(s, p);
        }
        AxPoint d = residual(s, p);
        if (p->response.rule == AX_EQUAL_INNER) {
            AxPoint left, right;
            controls(d, p->v, b.root, &left, &right);
            AxPoint *c = result.cubic.p;
            c[1] = ax_add(c[1], ax_mul(left, w));
            c[2] = ax_add(c[2], ax_mul(right, w));
        } else if (!same_point(d, (AxPoint){0})) {
            term->has_local = 1;
            term->local = b.v;
            term->delta = ax_mul(d, w);
        }
    }
    return result;
}

static AxProfile profile_at(const AxSpan *s, double u) {
    return section_profile(s,u,0);
}

int ax_profile(const AxSpan *s, AxSection ref, AxProfile *out) {
    if (!out) return AX_INVALID;
    int status = resolve(s, ref);
    if (status == AX_OK) *out = profile_at(s, ref.u);
    return status;
}

int ax_evaluate(const AxProfile *p, double v, AxPoint *out) {
    if (!p || !out || !unit(v)) return AX_INVALID;
    if (p->periodic && v == 1) v = 0;
    AxPoint x = at(p->cubic, v);
    for (int i = 0; i < AX_BENDS && p->bends[i].turns; ++i)
        x = add_bend(x, p->bends[i], v);
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxTerm *t = p->terms+i;
        if (t->has_knot && v == t->knot) {
            *out = t->value;
            return AX_OK;
        }
        if (t->has_local) {
            double w = weight(t->local, lift(t->local, v));
            if (w) x = ax_add(x, ax_mul(t->delta, w));
        }
    }
    *out = x;
    return AX_OK;
}

static AxPoint profile_tangent(const AxProfile *p, double v) {
    /* A knot overrides the rounded position only. Differentiate the
       underlying interpolant, including at a retained point. */
    const AxPoint *c = p->cubic.p;
    AxPoint a = ax_sub(c[1],c[0]), b = ax_sub(c[2],c[1]), d = ax_sub(c[3],c[2]);
    AxPoint dv = ax_mul(ax_mix(ax_mix(a,b,v),ax_mix(b,d,v),v),3);
    for (int i = 0; i < AX_BENDS && p->bends[i].turns; ++i) {
        AxBend h = p->bends[i];
        double omega = 6.28318530717958647692*h.turns;
        double cm1, sn, end_c, end_s;
        phase(h.turns*v, &cm1, &sn);
        phase(h.turns, &end_c, &end_s);
        /* Each harmonic is stored relative to its endpoint chord. */
        dv = ax_add(dv, ax_add(ax_mul(h.cosine,-omega*sn-end_c),
                               ax_mul(h.sine,omega*(1+cm1)-end_s)));
    }
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxTerm *t = p->terms+i;
        if (t->has_local) {
            double slope = weight_slope(t->local, lift(t->local,v));
            dv = ax_add(dv, ax_mul(t->delta,slope));
        }
    }
    return dv;
}

int ax_differential(const AxSpan *s, AxSection ref, double v, AxDifferential *out) {
    if (!out || !unit(v)) return AX_INVALID;
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    v = material_v(s,v);
    AxProfile p = profile_at(s,ref.u), du = section_profile(s,ref.u,1);
    AxDifferential result;
    status = ax_evaluate(&p,v,&result.position);
    if (status == AX_OK) status = ax_evaluate(&du,v,&result.du);
    if (status != AX_OK) return status;
    result.dv = profile_tangent(&p,v);
    if (!ax_finite(result.position) || !ax_finite(result.du) || !ax_finite(result.dv))
        return AX_NUMERIC;
    *out = result;
    return AX_OK;
}

int ax_normal(const AxSpan *s, AxSection ref, double v, AxPoint *out) {
    if (!out) return AX_INVALID;
    AxDifferential surface;
    int status = ax_differential(s,ref,v,&surface);
    if (status != AX_OK) return status;
    AxPoint a, b;
    if (!normalize(surface.du,&a) || !normalize(surface.dv,&b)) return AX_AMBIGUOUS;
    AxPoint normal = cross(a,b);
    if (dot(normal,normal) <= DBL_EPSILON) return AX_AMBIGUOUS;
    return normalize(normal,out) ? AX_OK : AX_NUMERIC;
}

int ax_read(const AxSpan *s, AxSection ref, AxCurve *out) {
    if (!out) return AX_INVALID;
    AxProfile p;
    int status = ax_profile(s, ref, &p);
    if (status != AX_OK) return status;
    for (int i = 0; i < AX_POINTS; ++i)
        if (p.terms[i].has_local) return AX_NONCUBIC;
    if (p.bends[0].turns) return AX_NONCUBIC;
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
    if (!s->state || ax_is_preview(s)) return AX_STALE;
    if (s->revision == UINT64_MAX) return AX_EXHAUSTED;
    candidate.revision = s->revision + 1;
    int status = ax_validate(&candidate);
    if (status == AX_OK) status = ax_new_state(&candidate.state, 1);
    if (status == AX_OK) *out = (AxProposal){*s, candidate};
    return status;
}

int ax_reference(const AxSpan *s, AxReference reference, AxProposal *out) {
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    status = ax_check_reference(&reference);
    if (status != AX_OK) return status;
    AxSpan next = *s;
    for (int i = 0; i < AX_POINTS; ++i)
        if (s->points[i].mode == AX_ON_GUIDE &&
            (reference.image != s->reference.image || reference.guide != s->reference.guide))
            return AX_BOUND;
    next.reference = reference;
    return propose(s, next, out);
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
    section_value(&next, s, target);
    return propose(s, next, out);
}

int ax_place(const AxSpan *s, AxSection ref, uint32_t mode, double v,
             AxPoint target, double left, double right, AxOrigin origin,
             AxProposal *out) {
    AxResponse r = default_response(s);
    return ax_place_with(s, ref, mode, v, target, left, right, origin, r, out);
}

static int install_point(AxSpan *next, AxPointDecision p) {
    int status = validate_point(next, &p);
    if (status != AX_OK) return status;
    int i = find_point(next, p.u.station, p.v);
    if (i < 0) {
        i = next->points[0].mode ? 1 : 0;
        if (next->points[i].mode) return AX_OCCUPIED;
        if (i && earlier(&p, next->points)) {
            next->points[1] = next->points[0];
            i = 0;
        }
    }
    next->points[i] = p;
    return AX_OK;
}

/* Build both rows against the same source. Only validate the combined
   response after all requested replacements have been installed. */
static int put_point(const AxSpan *s, AxSpan *next, const AxPlacement *x) {
    double u = x->section.u, v = material_v(s, x->v);
    if (s->state != x->section.state || s->id != x->section.id || s->revision != x->section.revision) return AX_STALE;
    if (!unit(u) || !unit(v) || (x->mode != AX_KEEP && x->mode != AX_MOVE))
        return AX_INVALID;
    if (u == 0 || u == 1 || (!s->cylinder.periodic && (v == 0 || v == 1)))
        return AX_PROTECTED;
    if (!bounded(x->target)) return AX_NUMERIC;
    if (s->mode && s->region.station == u) return AX_OVERLAP;
    AxPointDecision p = {
        .u={x->left, u, x->right}, .v=v, .origin=x->origin,
        .mode=x->mode, .response=x->response,
        .value=x->mode == AX_KEEP ? x->target : ax_sub(x->target, base_point(s, u, v))
    };
    return install_point(next, p);
}

static int bind_guide(const AxSpan *s, AxSection ref, double v, AxPoint direction,
                      double left, double right, AxResponse response, int rebind,
                      const AxSection *held, double held_v, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (!unit(v) || (rebind != 0 && rebind != 1)) return AX_INVALID;
    v = material_v(s, v);
    held_v = material_v(s, held_v);
    if (!s->reference.guide) return AX_NO_GUIDE;
    int bound = -1;
    for (int i = 0; i < AX_POINTS; ++i)
        if (s->points[i].mode == AX_ON_GUIDE) bound = i;
    int existing = find_point(s, ref.u, v);
    AxSpan next = *s;
    if (rebind) {
        if (bound < 0) return AX_NO_GUIDE;
        if (existing >= 0) return AX_OCCUPIED;
        /* Remove the mistaken correspondence before obtaining a new anchor. */
        next.points[0] = s->points[1-bound];
        next.points[1] = (AxPointDecision){0};
    } else if (bound >= 0 && bound != existing) return AX_BOUND;
    AxPoint anchor;
    status = ax_point(&next, ref.u, v, &anchor);
    if (status != AX_OK) return status;
    AxPlacement x = {ref, v, anchor, left, right, {s->reference.guide, AX_DESIGN},
                     response, AX_KEEP};
    status = put_point(s, &next, &x);
    if (status != AX_OK) return status;
    int i = find_point(&next, ref.u, v);
    if (i < 0) return AX_INVALID;
    next.points[i].mode = AX_ON_GUIDE;
    next.points[i].direction = direction;
    if (held) {
        status = resolve(s, *held);
        if (status != AX_OK) return status;
        if (ref.u == held->u && v == held_v) return AX_AMBIGUOUS;
        if (find_point(s, held->u, held_v) >= 0) return AX_OCCUPIED;
        AxPoint fixed;
        status = ax_point(s, held->u, held_v, &fixed);
        if (status != AX_OK) return status;
        AxPlacement hold = {*held, held_v, fixed, 0, 1, {s->revision, AX_SNAPSHOT},
                            default_response(s), AX_KEEP};
        status = put_point(s, &next, &hold);
        if (status != AX_OK) return status;
    }
    return propose(s, next, out);
}

int ax_align(const AxSpan *s, AxSection ref, double v, AxPoint direction,
             double left, double right, AxResponse response, int rebind, AxProposal *out) {
    return bind_guide(s, ref, v, direction, left, right, response, rebind, NULL, 0, out);
}

int ax_align_holding(const AxSpan *s, AxSection ref, double v, AxPoint direction,
                     double left, double right, AxResponse response,
                     AxSection held, double held_v, AxProposal *out) {
    return bind_guide(s, ref, v, direction, left, right, response, 0, &held, held_v, out);
}

int ax_place_with(const AxSpan *s, AxSection ref, uint32_t mode, double v,
                  AxPoint target, double left, double right, AxOrigin origin,
                  AxResponse response, AxProposal *out) {
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    AxSpan next = *s;
    AxPlacement x = {ref, v, target, left, right, origin, response, mode};
    status = put_point(s, &next, &x);
    return status == AX_OK ? propose(s, next, out) : status;
}

int ax_place_pair(const AxSpan *s, const AxPlacement pair[2], AxProposal *out) {
    if (!pair || !out) return AX_INVALID;
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    AxSpan next = *s;
    for (int i = 0; i < 2; ++i) {
        status = put_point(s, &next, pair+i);
        if (status != AX_OK) return status;
    }
    const AxPlacement *a = pair, *b = pair+1;
    if (a->section.u == b->section.u && material_v(s,a->v) == material_v(s,b->v)) {
        if (!same_point(a->target, b->target)) return AX_CONFLICT;
        if (a->mode != b->mode || a->left != b->left || a->right != b->right ||
            a->response.rule != b->response.rule || a->response.left != b->response.left ||
            a->response.right != b->response.right || a->origin.kind != b->origin.kind ||
            a->origin.source != b->origin.source) return AX_AMBIGUOUS;
        return AX_REDUNDANT;
    }
    return propose(s, next, out);
}

int ax_contribute(const AxSpan *s, const AxContribution *c, AxProposal *out) {
    if (!c || !out || !c->id || c->count > AX_POINTS || c->boundaries > 1 ||
        c->mode > AX_MOVE || c->lock_sides > 1) return AX_INVALID;
    if (!c->boundaries && (c->cylinder.mode || c->cylinder.height || c->cylinder.periodic))
        return AX_INVALID;
    AxSpan next = {0};
    if (s) {
        if (s->state != c->source_state || c->id != s->id || ax_is_preview(s))
            return AX_STALE;
        int status = ax_validate(s);
        if (status != AX_OK) return status;
        if (c->lock_sides) return AX_INVALID;
        next = *s;
    } else {
        if (c->source_state) return AX_STALE;
        if (!c->boundaries) return AX_INCOMPLETE;
        next.id = c->id;
        next.revision = 1;
        next.lock_sides = c->lock_sides;
    }
    if (c->boundaries) {
        /* Existing material references retain their topology. */
        if (s && s->cylinder.periodic != c->cylinder.periodic) return AX_INVALID;
        if (next.cylinder.mode == AX_CYLINDER_REQUIRED &&
            c->cylinder.mode != AX_CYLINDER_REQUIRED) return AX_CYLINDRICAL;
        next.a = c->a;
        next.b = c->b;
        next.forms[0] = c->forms[0];
        next.forms[1] = c->forms[1];
        next.cylinder = c->cylinder;
        int status = check_base(&next);
        if (status != AX_OK) return status;
    }
    if (c->reference.image || c->reference.guide) {
        int status = ax_check_reference(&c->reference);
        if (status != AX_OK) return status;
        for (int i = 0; i < AX_POINTS; ++i)
            if (next.points[i].mode == AX_ON_GUIDE &&
                (next.reference.image != c->reference.image ||
                 next.reference.guide != c->reference.guide)) return AX_BOUND;
        next.reference = c->reference;
    }
    if (c->mode) {
        if (!valid_region(c->section)) return AX_INVALID;
        if (!valid_curve(c->target)) return AX_NUMERIC;
        if (next.mode && next.region.station != c->section.station) return AX_OCCUPIED;
        next.region = c->section;
        next.mode = c->mode;
        section_value(&next, &next, c->target);
    }
    /* Every row sees the final base. Do not evaluate a partially replaced
       definition, which could violate a side lock or guide temporarily. */
    for (unsigned i = 0; i < c->count; ++i) {
        const AxPointGoal *p = c->points+i;
        if (i && p->u.station == c->points[0].u.station &&
            material_v(&next,p->v) == material_v(&next,c->points[0].v)) {
            if (p->mode == AX_ON_GUIDE || c->points[0].mode == AX_ON_GUIDE)
                return AX_AMBIGUOUS;
            const AxPointGoal *q = c->points;
            if (!same_point(p->target, q->target)) return AX_CONFLICT;
            if (p->mode == q->mode && p->u.left == q->u.left && p->u.right == q->u.right &&
                p->response.rule == q->response.rule && p->response.left == q->response.left &&
                p->response.right == q->response.right && p->origin.kind == q->origin.kind &&
                p->origin.source == q->origin.source) return AX_REDUNDANT;
            return AX_AMBIGUOUS;
        }
        AxSection ref = {next.id, next.revision, p->u.station, next.state};
        int guide = p->mode == AX_ON_GUIDE;
        AxPlacement x = {ref, p->v, p->target, p->u.left, p->u.right,
                         p->origin, p->response, guide ? AX_KEEP : p->mode};
        if (guide) x.origin = (AxOrigin){next.reference.guide, AX_DESIGN};
        int status = put_point(&next, &next, &x);
        if (status != AX_OK) return status;
        if (guide) {
            int k = find_point(&next, ref.u, p->v);
            next.points[k].mode = AX_ON_GUIDE;
            next.points[k].direction = p->direction;
        }
    }
    if (s) return propose(s, next, out);
    int status = ax_validate(&next);
    if (status == AX_OK) status = ax_new_state(&next.state, 1);
    if (status == AX_OK) *out = (AxProposal){.after=next};
    return status;
}

int ax_complete(const AxSpan *s, AxSection ref, double left, double right,
                AxResponse response, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (s->points[1].mode && s->points[0].u.station == s->points[1].u.station)
        return AX_AMBIGUOUS;
    for (int i = 0; i < AX_POINTS; ++i)
        if (s->points[i].mode && s->points[i].u.station == ref.u)
            return ax_complete_at(s, ref, s->points[i].v, left, right, response, out);
    return AX_INVALID;
}

int ax_complete_at(const AxSpan *s, AxSection ref, double v, double left,
                   double right, AxResponse response, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    int i = find_point(s, ref.u, v);
    if (i < 0) return AX_INVALID;
    AxSpan next = *s;
    next.points[i].u = (AxRegion){left, ref.u, right};
    next.points[i].response = response;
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
    if (!s) return AX_INVALID;
    AxContribution c = {.id=s->id, .source_state=s->state, .boundaries=1, .a=a, .b=b};
    return ax_contribute(s, &c, out);
}

static int radius_owner(const AxSpan *s, AxSection observed, int *index) {
    int status = resolve(s, observed);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode && observed.u != 0 && observed.u != 1) return AX_INVALID;
    int side = !s->cylinder.mode && observed.u == 1;
    if (s->forms[side].kind != AX_ARC) return AX_INVALID;
    *index = side;
    return AX_OK;
}

int ax_radius(const AxSpan *s, AxSection observed, double radius, AxProposal *out) {
    int side;
    int status = radius_owner(s, observed, &side);
    if (status != AX_OK) return status;
    AxSpan next = *s;
    next.forms[side].radius = radius;
    return propose(s, next, out);
}

/* The completion operator is linear in base geometry for fixed material
   addresses, supports and decisions. Fixed targets and frozen offsets have
   zero coefficient. Preserve even zero rows that stop another response. */
static int response_at(const AxSpan *s, AxSpan *field, double u, double v, AxPoint *out) {
    field->region = s->region;
    field->mode = s->mode;
    field->cylinder.periodic = s->cylinder.periodic;
    for (int i = 0; i < AX_POINTS && s->points[i].mode; ++i) {
        const AxPointDecision *p = s->points+i;
        field->points[i] = (AxPointDecision){
            .u=p->u, .v=p->v, .response=p->response,
            .mode=p->mode == AX_MOVE ? AX_MOVE : AX_KEEP
        };
    }
    AxProfile profile = profile_at(field,u);
    AxPoint j;
    int status = ax_evaluate(&profile,v,&j);
    if (status != AX_OK) return status;
    if (!ax_finite(j)) return AX_NUMERIC;
    *out = j;
    return AX_OK;
}

int ax_cylinder_response(const AxSpan *s, AxSection point, double v,
                         AxCylinderResponse *out) {
    if (!out || !unit(v)) return AX_INVALID;
    int status = resolve(s,point);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode) return AX_INVALID;

    /* For the unit cylinder in its own frame, (cos t, sin t, u)
       carries both derivatives. Completion acts component by component,
       so x,y remain radial coefficients and z remains the axial one. */
    AxForm rim = s->forms[0];
    AxPoint j;
    int fixed = s->mode == AX_KEEP;
    for (int i = 0; i < AX_POINTS && s->points[i].mode; ++i)
        fixed |= s->points[i].mode != AX_MOVE;
    if (!fixed) {
        /* Fixed offsets leave the base coefficients unchanged. */
        double cm1, sn;
        phase(fabs(rim.turns)*v,&cm1,&sn);
        j = (AxPoint){1+cm1,rim.turns < 0 ? -sn : sn,point.u};
    } else {
        AxSpan field = {.cylinder={.mode=AX_CYLINDER_BASE,.height=1}};
        field.forms[0] = (AxForm){.kind=AX_ARC,.radius=1,.turns=rim.turns,
                                  .start={1,0,0},.normal={0,0,1}};
        status = response_at(s,&field,point.u,v,&j);
        if (status != AX_OK) return status;
    }
    AxPoint tangent = cross(rim.normal,rim.start);
    out->radius = ax_add(ax_mul(rim.start,j.x),ax_mul(tangent,j.y));
    out->height = ax_mul(rim.normal,j.z);
    return AX_OK;
}

int ax_radius_response(const AxSpan *s, AxSection point, double v,
                       AxSection owner, AxRadiusResponse *out) {
    if (!out || !unit(v)) return AX_INVALID;
    int side;
    int status = radius_owner(s,owner,&side);
    if (status == AX_OK) status = resolve(s,point);
    if (status != AX_OK) return status;
    AxSpan field = {0};
    field.cylinder.mode = s->cylinder.mode;
    field.forms[side] = s->forms[side];
    field.forms[side].centre = (AxPoint){0};
    field.forms[side].radius = 1;
    AxPoint j;
    status = response_at(s,&field,point.u,v,&j);
    if (status == AX_OK) *out = (AxRadiusResponse){j,s->forms[side].radius};
    return status;
}

int ax_height(const AxSpan *s, AxSection observed, double height, AxProposal *out) {
    int status = resolve(s, observed);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode) return AX_INVALID;
    AxSpan next = *s;
    next.cylinder.height = height;
    return propose(s, next, out);
}

int ax_cylinder_mode(const AxSpan *s, AxSection observed, uint32_t mode, AxProposal *out) {
    int status = resolve(s, observed);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode || !mode) return AX_INVALID;
    AxSpan next = *s;
    next.cylinder.mode = mode;
    return propose(s, next, out);
}

int ax_release(const AxSpan *s, AxProposal *out) {
    int status = ax_validate(s);
    if (status != AX_OK) return status;
    const AxPointDecision *p = s->points;
    if (!s->mode && !p->mode) return AX_INVALID;
    if ((s->mode && p->mode) || s->points[1].mode) return AX_AMBIGUOUS;
    AxSection ref = {s->id, s->revision, s->mode ? s->region.station : p->u.station, s->state};
    return s->mode ? ax_release_section(s, ref, out) : ax_release_point(s, ref, p->v, out);
}

int ax_release_section(const AxSpan *s, AxSection ref, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    if (!s->mode || s->region.station != ref.u) return AX_INVALID;
    AxSpan next = *s;
    next.mode = AX_NONE;
    next.value = (AxCurve){0};
    next.frozen[0] = next.frozen[1] = (AxBend){0};
    next.region = (AxRegion){0};
    return propose(s, next, out);
}

int ax_release_point(const AxSpan *s, AxSection ref, double v, AxProposal *out) {
    int status = resolve(s, ref);
    if (status != AX_OK) return status;
    int i = find_point(s, ref.u, v);
    if (i < 0) return AX_INVALID;
    AxSpan next = *s;
    if (i == 0) next.points[0] = next.points[1];
    next.points[1] = (AxPointDecision){0};
    return propose(s, next, out);
}

int ax_release_at(const AxSpan *s, AxSection ref, double v, AxProposal *out) {
    return s && !s->cylinder.periodic && v == 0
        ? ax_release_section(s, ref, out) : ax_release_point(s, ref, v, out);
}

static int same_region(AxRegion a, AxRegion b) {
    return a.left == b.left && a.station == b.station && a.right == b.right;
}

static void include_region(AxExtent *box, AxRegion u, double low, double high) {
    /* A single conservative box must cover both halves of a wrapped edit. */
    if (low < 0 || high > 1) { low = 0; high = 1; }
    box->left = fmin(box->left, u.left);
    box->right = fmax(box->right, u.right);
    box->low = fmin(box->low, low);
    box->high = fmax(box->high, high);
}

/* Check both directions. An unchanged decision may have acquired a
   different response because a neighbour appeared or disappeared. */
static int same_boundaries(const AxSpan *a, const AxSpan *b) {
    if (a->cylinder.height != b->cylinder.height ||
        a->cylinder.periodic != b->cylinder.periodic) return 0;
    int count = a->cylinder.mode ? 1 : 2;
    for (int i = 0; i < count; ++i) {
        AxForm f = a->forms[i], g = b->forms[i];
        if (f.kind != g.kind) return 0;
        if (f.kind == AX_ARC) {
            if (f.radius != g.radius || f.turns != g.turns ||
                !same_point(f.centre,g.centre) || !same_point(f.start,g.start) ||
                !same_point(f.normal,g.normal)) return 0;
        } else {
            AxCurve x = base(a,i), y = base(b,i);
            if (!same_curve(&x,&y)) return 0;
        }
    }
    return 1;
}

static int same_frozen(const AxSpan *a, const AxSpan *b) {
    for (int i = 0; i < 2; ++i) {
        AxBend x = a->frozen[i], y = b->frozen[i];
        if (x.turns != y.turns || (x.turns && (!same_point(x.cosine,y.cosine) ||
            !same_point(x.sine,y.sine)))) return 0;
    }
    return 1;
}

static void include_changes(AxExtent *box, const AxSpan *a, const AxSpan *b) {
    if (a->mode) {
        AxRegion u = ax_section_support(a);
        if (a->mode != b->mode || !same_frozen(a,b) || !same_curve(&a->value, &b->value) ||
            !same_region(u, ax_section_support(b))) include_region(box, u, 0, 1);
    }
    for (unsigned i = 0; i < AX_POINTS && a->points[i].mode; ++i) {
        const AxPointDecision *p = a->points+i;
        Basis f = basis(a, i);
        int j = find_point(b, p->u.station, p->v);
        if (j >= 0) {
            const AxPointDecision *q = b->points+j;
            Basis g = basis(b, (unsigned)j);
            if (p->mode == q->mode && same_point(p->value, q->value) &&
                (p->mode != AX_ON_GUIDE || same_point(position(a, p), position(b, q))) &&
                p->response.rule == q->response.rule && f.root == g.root &&
                same_region(f.u, g.u) && same_region(f.v, g.v)) continue;
        }
        include_region(box, f.u, f.v.left, f.v.right);
    }
}

int ax_affected(const AxProposal *proposal, AxExtent *out) {
    if (!proposal || !out) return 0;
    const AxSpan *a = &proposal->before, *b = &proposal->after;
    if (!a->id || !same_boundaries(a,b)) {
        *out = (AxExtent){0, 1, 0, 1};
        return 1;
    }
    *out = (AxExtent){1, 0, 1, 0};
    include_changes(out, a, b);
    include_changes(out, b, a);
    return out->right > out->left;
}

static int same_reference(const AxReference *a, const AxReference *b) {
    if (a->image != b->image || a->guide != b->guide) return 0;
    if (!a->image) return 1;
    if (a->width != b->width || a->height != b->height) return 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            if (a->q[i][j] != b->q[i][j]) return 0;
    return !a->guide || (a->x0 == b->x0 && a->y0 == b->y0 &&
                         a->x1 == b->x1 && a->y1 == b->y1);
}

static int same_source(const AxSpan *a, const AxSpan *b) {
    if (a->state != b->state || a->id != b->id || a->revision != b->revision ||
        !same_reference(&a->reference, &b->reference) ||
        a->mode != b->mode || a->lock_sides != b->lock_sides ||
        a->cylinder.mode != b->cylinder.mode ||
        !same_boundaries(a,b) || !same_frozen(a,b)) return 0;
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = a->points+i, *q = b->points+i;
        if (p->mode != q->mode) return 0;
        if (p->mode && (!same_region(p->u, q->u) || p->v != q->v ||
            p->response.rule != q->response.rule ||
            p->response.left != q->response.left || p->response.right != q->response.right ||
            (p->mode == AX_ON_GUIDE && !same_point(p->direction, q->direction)) ||
            !same_point(p->value, q->value) || p->origin.kind != q->origin.kind ||
            p->origin.source != q->origin.source)) return 0;
    }
    return a->mode == AX_NONE ||
           (same_region(a->region, b->region) && same_curve(&a->value, &b->value));
}

int ax_adopt(const AxSpan *s, const AxProposal *alt, AxSection ref,
             double v, uint32_t property, int replace, AxProposal *out) {
    if (!s || !alt || !out || out == alt || property > AX_SECTION_DECISION ||
        (replace != 0 && replace != 1)) return AX_INVALID;
    const AxSpan *from = &alt->after;
    if (!s->id || !same_source(s, &alt->before) || !ax_is_preview(from) ||
        from->id != s->id || from->revision != s->revision+1) return AX_STALE;
    int status = resolve(from, ref);
    if (status != AX_OK) return status;
    double u = ref.u;
    if (u == 0 || u == 1) return AX_PROTECTED;
    AxSpan next = *s;
    AxSection current = {s->id, s->revision, u, s->state};
    if (property == AX_SECTION_POSITION || property == AX_SECTION_OFFSET ||
        property == AX_SECTION_DECISION) {
        if (s->mode && s->region.station != u) return AX_OCCUPIED;
        if (s->mode && !replace) return AX_REPLACE;
        int named = from->mode && from->region.station == u;
        if (property == AX_SECTION_DECISION ||
            (property == AX_SECTION_OFFSET && named && from->mode == AX_MOVE)) {
            if (!named) return AX_INVALID;
            if (property == AX_SECTION_DECISION || !s->mode) next.region = from->region;
            next.mode = from->mode;
            next.value = from->value;
            next.frozen[0] = from->frozen[0];
            next.frozen[1] = from->frozen[1];
        } else {
            AxCurve curve;
            status = ax_read(from, ref, &curve);
            if (status != AX_OK) return status;
            if (!s->mode) next.region = named ? from->region : (AxRegion){0, u, 1};
            next.mode = property == AX_SECTION_POSITION ? AX_KEEP : AX_MOVE;
            section_value(&next, from, curve);
        }
        return propose(s, next, out);
    }
    if (!unit(v)) return AX_INVALID;
    if (!s->cylinder.periodic && (v == 0 || v == 1)) return AX_PROTECTED;
    v = material_v(s,v);
    int i = find_point(from, u, v), j = find_point(s, u, v);
    const AxPointDecision *p = i < 0 ? NULL : from->points+i;
    if (property == AX_POINT_RULE) {
        if (!p || j < 0) return AX_INVALID;
        const AxPointDecision *prior = s->points+j;
        AxRegion wanted = grant(p), allowed = grant(prior);
        int wider = prior->response.rule != AX_RING &&
            (p->response.rule == AX_RING || wanted.left < allowed.left ||
             wanted.right > allowed.right);
        if (!replace && (p->u.left < prior->u.left || p->u.right > prior->u.right || wider))
            return AX_REPLACE;
        return ax_complete_at(s, current, v, p->u.left, p->u.right, p->response, out);
    }
    if (j >= 0 && !replace) return AX_REPLACE;
    if (s->mode && s->region.station == u) return AX_OVERLAP;
    AxPointDecision decision;
    if (property == AX_POINT_DECISION) {
        if (!p) return AX_INVALID;
        if (p->mode == AX_ON_GUIDE && !same_reference(&s->reference, &from->reference))
            return AX_DEPENDENCY;
        decision = *p;
    } else {
        /* Transfer a sampled value, preserving existing permissions. An
           offset is measured in the SOURCE preview, before recompletion. */
        const AxPointDecision *policy = j >= 0 ? s->points+j : p;
        AxPoint value;
        status = ax_point(from, u, v, &value);
        if (status != AX_OK) return status;
        if (property == AX_OFFSET)
            value = p ? residual(from, p) : ax_sub(value, base_point(from, u, v));
        decision = (AxPointDecision){
            .u=policy ? policy->u : (AxRegion){0, u, 1}, .v=v, .value=value,
            .origin={0, AX_SNAPSHOT}, .mode=property == AX_POSITION ? AX_KEEP : AX_MOVE,
            .response=policy ? policy->response : default_response(s)
        };
    }
    status = install_point(&next, decision);
    return status == AX_OK ? propose(s, next, out) : status;
}

int ax_accept(AxSpan *s, const AxProposal *proposal) {
    if (!s || !proposal) return AX_INVALID;
    if (!ax_is_preview(&proposal->after) || ax_is_preview(s)) return AX_INVALID;
    if (!same_source(s, &proposal->before)) return AX_STALE;
    if (s->revision == UINT64_MAX) return AX_EXHAUSTED;
    const AxSpan *next = &proposal->after;
    if (next->revision != s->revision+1) return AX_INVALID;
    if (s->id && (s->id != next->id || s->lock_sides != next->lock_sides ||
                  s->cylinder.periodic != next->cylinder.periodic))
        return AX_INVALID;
    int status = ax_validate(next);
    AxSpan accepted = *next;
    if (status == AX_OK) status = ax_new_state(&accepted.state, 0);
    if (status == AX_OK) *s = accepted;
    return status;
}

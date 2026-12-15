#include "axiom.h"
#include "document.h"
#include "vector.h"
#include "view.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CURVES = 256, HANDLES = 256, MAX_ARGS = 16 };
typedef struct { char name[64]; AxCurve curve; } Named;
typedef struct { AxSection section; int has_v; double v; } Observation;
typedef struct { unsigned size; double az, el; } Camera;
typedef struct {
    Named curves[CURVES];
    unsigned count;
    Observation observations[HANDLES];
    uint64_t serial;
    AxSpan span;
    AxProposal proposal;
    int pending;
    AxView *view;
    Camera camera;
} Session;

static const char help[] =
    "ok help mm | line NAME X Y Z X Y Z | cubic NAME (X Y Z)x4"
    " | span ID A B [locked|free] | section U | point U V | snapshot NAME HANDLE"
    " | keep|move HANDLE CURVE [LEFT RIGHT] | keep|move HANDLE X Y Z [LEFT RIGHT]"
    " | active [1|2|section] | keep-point|move-point HANDLE [X Y Z] [LEFT RIGHT] [local V0 V1] [from KIND ID] [holding HANDLE]"
    " | complete HANDLE [LEFT RIGHT] cubic|local V0 V1 | sample HANDLE V"
    " | boundaries A B | release [HANDLE] | preview FILE.png | accept | discard | info"
    " | view FILE.png [SIZE AZ EL] | pick X Y | obj FILE [STEPS]"
    " | camera IMAGE W H Qx12 | guide ID X0 Y0 X1 Y1 | project HANDLE"
    " | align HANDLE DX DY DZ [LEFT RIGHT] [local V0 V1] [holding HANDLE]"
    " | rebind HANDLE [DX DY DZ] [LEFT RIGHT] [local V0 V1]"
    " | compare FILE.svg [SOURCE.png]"
    " | save FILE | load FILE | help | quit";

/* Stable first token for clients, followed by the core's explanation. */
static const char *core_error(int status)
{
    static const char *const codes[] = {
        [AX_INVALID] = "invalid", [AX_STALE] = "stale", [AX_PROTECTED] = "protected",
        [AX_OCCUPIED] = "occupied", [AX_NUMERIC] = "numeric", [AX_EXHAUSTED] = "exhausted",
        [AX_NONCUBIC] = "noncubic", [AX_OVERLAP] = "overlap",
        [AX_AMBIGUOUS] = "ambiguous", [AX_REDUNDANT] = "redundant", [AX_CONFLICT] = "conflict",
        [AX_NO_CAMERA] = "no_camera", [AX_BEHIND] = "behind", [AX_NO_GUIDE] = "no_guide",
        [AX_PARALLEL] = "parallel", [AX_OUTSIDE] = "outside", [AX_BOUND] = "bound",
        [AX_INCOMPLETE] = "incomplete"
    };
    static char message[256];
    if (status <= AX_OK || status > AX_INCOMPLETE) return "geometry_error";
    snprintf(message, sizeof message, "%s %s", codes[status], ax_error(status));
    return message;
}

static int number(const char *s, double *out)
{
    if (!*s || s[strspn(s, "0123456789.+-eE")]) return 0;
    char *end;
    errno = 0;
    double x = strtod(s, &end);
    if (*end || !isfinite(x) || (errno == ERANGE && x == 0)) return 0;
    *out = x;
    return 1;
}

static int xyz(char **a, AxPoint *out)
{
    return number(a[0], &out->x) && number(a[1], &out->y) && number(a[2], &out->z);
}

static int integer(const char *s, uint64_t *out)
{
    if (!*s || s[strspn(s, "0123456789")]) return 0;
    errno = 0;
    uintmax_t value = strtoumax(s, NULL, 10);
    if (errno || value > UINT64_MAX) return 0;
    *out = (uint64_t)value;
    return 1;
}

static int bounded(const char *s, unsigned lo, unsigned hi, unsigned *out)
{
    uint64_t value;
    if (!integer(s, &value) || value < lo || value > hi) return 0;
    *out = (unsigned)value;
    return 1;
}

static const AxCurve *curve(const Session *s, const char *name)
{
    for (unsigned i = 0; i < s->count; ++i)
        if (!strcmp(s->curves[i].name, name)) return &s->curves[i].curve;
    return NULL;
}

/* Serial numbers never wrap. Only the storage slots are recycled. */
static const Observation *lookup(const Session *s, const char *token)
{
    uint64_t id;
    if (*token != '@' || !integer(token + 1, &id) || !id ||
        id > s->serial || s->serial - id >= HANDLES) return NULL;
    return &s->observations[(id - 1) % HANDLES];
}

static const char *define(Session *s, int n, char **a)
{
    int snapshot = !strcmp(a[0], "snapshot"), line = !strcmp(a[0], "line");
    if (n != (snapshot ? 3 : line ? 8 : 14)) return "syntax";
    const char *name = a[1];
    if (strlen(name) >= sizeof s->curves[0].name || isdigit((unsigned char)*name))
        return "invalid_name";
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        if (!isalnum(*p) && *p != '_') return "invalid_name";
    if (curve(s, name)) return "name_taken";
    if (s->count == CURVES) return "curve_limit";

    AxCurve value;
    if (snapshot) {
        const Observation *h = lookup(s, a[2]);
        if (!h) return "unknown_handle";
        int rc = ax_read(&s->span, h->section, &value);
        if (rc != AX_OK) return core_error(rc);
    } else {
        for (int i = 0; i < (line ? 2 : 4); ++i)
            if (!xyz(a + 2 + i * 3, &value.p[i])) return "invalid_coordinates";
        if (line) value = ax_line(value.p[0], value.p[1]);
        for (int i = 0; i < 4; ++i)
            if (!ax_finite(value.p[i])) return core_error(AX_NUMERIC);
    }
    Named *entry = &s->curves[s->count++];
    strcpy(entry->name, name);
    entry->curve = value;
    printf("ok curve %s\n", name);
    return NULL;
}

static const char *start(Session *s, int n, char **a)
{
    if (s->span.id) return "span_exists";
    AxSpan span;
    if (!strcmp(a[0], "load")) {
        if (n != 2) return "syntax";
        if (s->count) return "session_not_empty";
        FILE *f = fopen(a[1], "rb");
        if (!f) return "open_failed";
        int ok = ax_load(f, &span);
        if (fclose(f) != 0 || !ok) return "load_failed";
    } else {
        if (n != 4 && n != 5) return "syntax";
        int locked = n == 5 && !strcmp(a[4], "locked");
        if (n == 5 && !locked && strcmp(a[4], "free")) return "syntax";
        uint64_t id;
        if (!integer(a[1], &id) || !id) return "invalid_id";
        const AxCurve *p = curve(s, a[2]), *q = curve(s, a[3]);
        if (!p || !q) return "unknown_curve";
        int rc = ax_create(id, *p, *q, locked, &span);
        if (rc != AX_OK) return core_error(rc);
    }
    s->span = span;
    printf("ok span %" PRIu64 " revision %" PRIu64 "\n", span.id, span.revision);
    return NULL;
}

static void print_point(AxPoint p)
{
    printf(" %.17g %.17g %.17g", p.x, p.y, p.z);
}

static const char *const origins[] = {
    "design", "snapshot", "evidence", "inference", "assumption"
};

static const AxPointDecision *retained(const AxSpan *s, double u, double v)
{
    for (int i = 0; i < AX_POINTS; ++i) {
        const AxPointDecision *p = s->points+i;
        if (p->mode && p->u.station == u && p->v == v) return p;
    }
    return NULL;
}

static const char *const modes[] = {"none", "keep", "move", "guide"};

static void describe_point(const AxSpan *s, unsigned i)
{
    const AxPointDecision *p = s->points+i;
    AxRegion r = p->u;
    printf(" point %u mode %s station %.17g support %.17g %.17g",
           i+1, modes[p->mode], r.station, r.left, r.right);
    printf(" v %.17g %s", p->v, p->mode == AX_ON_GUIDE ? "anchor" :
           p->mode == AX_KEEP ? "target" : "offset");
    print_point(p->value);
    if (p->mode == AX_ON_GUIDE) {
        printf(" direction");
        print_point(p->direction);
        printf(" projection_only visibility unknown");
    }
    AxPoint result;
    if (ax_point(s, r.station, p->v, &result) == AX_OK) {
        printf(" xyz");
        print_point(result);
    }
    AxInfluence field;
    if (ax_influence(s, i, &field) != AX_OK) return;
    const char *rule = field.rule == AX_LOCAL ? "local" :
                       field.rule == AX_CARDINAL ? "protected-cubic" : "equal-inner";
    printf(" from %s %" PRIu64 " completion %s endpoints fixed support_v %.17g %.17g",
           origins[p->origin.kind], p->origin.source, rule, p->response.left, p->response.right);
    printf(" effective %.17g %.17g %.17g %.17g",
           field.u.left, field.u.right, field.v.left, field.v.right);
    double amplification = field.amplification;
    if (isfinite(amplification)) printf(" amplification %.8g", amplification);
    else printf(" amplification out-of-range");
    printf(" peak_contribution_mm %.8g", field.peak_mm);
    if (amplification > 1) printf(" warning amplified");
}

static void describe(const AxSpan *s)
{
    const AxReference *ref = &s->reference;
    if (ref->image) {
        printf(" image %" PRIu64 " size %" PRIu32 " %" PRIu32, ref->image, ref->width, ref->height);
        if (ref->guide)
            printf(" guide %" PRIu64 " %.17g %.17g %.17g %.17g",
                   ref->guide, ref->x0, ref->y0, ref->x1, ref->y1);
    }
    if (!s->mode && !s->points[0].mode) printf(" mode none");
    if (s->mode) {
        AxRegion r = ax_section_support(s);
        printf(" mode %s scope section station %.17g support %.17g %.17g effective %.17g %.17g",
               modes[s->mode], r.station, s->region.left, s->region.right, r.left, r.right);
    }
    for (unsigned i = 0; i < AX_POINTS && s->points[i].mode; ++i) describe_point(s, i);
}

static const char *observe(Session *s, int n, char **a)
{
    int pick = !strcmp(a[0], "pick"), point = strcmp(a[0], "section") != 0;
    int active = !strcmp(a[0], "active");
    if (active ? n > 2 : n != (point ? 3 : 2)) return "syntax";
    if (s->serial == UINT64_MAX) return "handle_limit";
    double u, v = 0;
    if (active) {
        if (n == 1 && (s->span.points[1].mode || (s->span.mode && s->span.points[0].mode)))
            return core_error(AX_AMBIGUOUS);
        point = n == 1 ? !s->span.mode : strcmp(a[1], "section") != 0;
        if (point) {
            unsigned index = 1;
            if (n == 2 && !bounded(a[1], 1, AX_POINTS, &index)) return "syntax";
            const AxPointDecision *p = &s->span.points[index-1];
            if (!p->mode) return "no_decision";
            u = p->u.station;
            v = p->v;
        } else {
            if (!s->span.mode) return "no_decision";
            u = s->span.region.station;
        }
    } else if (!strcmp(a[0], "sample")) {
        const Observation *h = lookup(s, a[1]);
        if (!h) return "unknown_handle";
        if (h->section.revision != s->span.revision) return core_error(AX_STALE);
        if (!number(a[2], &v)) return "invalid_parameter";
        u = h->section.u;
    } else if (pick) {
        unsigned x, y;
        if (!s->view) return "view_required";
        if (!bounded(a[1], 0, s->camera.size - 1, &x) ||
            !bounded(a[2], 0, s->camera.size - 1, &y)) return "invalid_pixel";
        if (!ax_pick(s->view, x, y, &u, &v)) return "miss";
    } else if (!number(a[1], &u) || (point && !number(a[2], &v))) {
        return "invalid_parameter";
    }
    AxSection section;
    int rc = ax_observe(&s->span, u, &section);
    if (rc != AX_OK) return core_error(rc);
    AxPoint p;
    AxProfile profile;
    rc = point ? ax_point(&s->span, u, v, &p) : ax_profile(&s->span, section, &profile);
    if (rc != AX_OK) return core_error(rc);

    s->observations[s->serial % HANDLES] = (Observation){section, point, v};
    ++s->serial;
    printf("ok %s @%" PRIu64 " u %.17g", a[0], s->serial, u);
    if (point) {
        printf(" v %.17g%s xyz", v, pick ? " approximate" : "");
        print_point(p);
        if (pick) {
            if (u == 0 || u == 1 || v == 0 || v == 1) printf(" control protected");
            else if (retained(&s->span, u, v)) printf(" control current");
            else if (s->span.mode && u == s->span.region.station) printf(" control section");
            else if (s->span.points[1].mode) printf(" control occupied use active");
            else printf(" control available");
        }
    } else {
        printf(" cubic");
        for (int i = 0; i < 4; ++i) print_point(profile.cubic.p[i]);
        for (int i = 0; i < AX_POINTS; ++i) {
            AxRegion r = profile.terms[i].local;
            if (!r.station) continue;
            printf(" plus quintic %.17g %.17g %.17g delta", r.left, r.station, r.right);
            print_point(profile.terms[i].delta);
        }
    }
    putchar('\n');
    return NULL;
}

static const char *place(Session *s, int n, char **a)
{
    if (n < 2) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    if (!h->has_v) return "point_handle_required";
    if (h->section.revision != s->span.revision) return core_error(AX_STALE);
    uint32_t mode = !strcmp(a[0], "keep-point") ? AX_KEEP : AX_MOVE;
    const Observation *hold = NULL;
    if (n >= 4 && !strcmp(a[n-2], "holding")) {
        hold = lookup(s, a[n-1]);
        if (!hold) return "unknown_handle";
        if (!hold->has_v) return "point_handle_required";
        if (hold->section.revision != s->span.revision) return core_error(AX_STALE);
        n -= 2;
    }
    AxOrigin origin = {0};
    int supplied = n >= 5 && !strcmp(a[n-3], "from");
    if (supplied) {
        while (origin.kind <= AX_ASSUMPTION && strcmp(a[n-2], origins[origin.kind]))
            ++origin.kind;
        if (origin.kind > AX_ASSUMPTION || !integer(a[n-1], &origin.source))
            return "invalid_origin";
        n -= 3;
    }
    int complete = !strcmp(a[0], "complete");
    int rebind = !strcmp(a[0], "rebind");
    int align = rebind || !strcmp(a[0], "align");
    if (align && ((rebind && hold) || supplied)) return "syntax";
    const AxPointDecision *prior = retained(&s->span, h->section.u, h->v);
    if (rebind) {
        if (prior) return "point_already_retained";
        for (int i = 0; i < AX_POINTS; ++i)
            if (s->span.points[i].mode == AX_ON_GUIDE) prior = &s->span.points[i];
        if (!prior) return "no_correspondence";
    }
    if (complete && (hold || supplied || !prior)) return "invalid_completion";
    AxResponse response = prior ? prior->response : (AxResponse){0, 1, AX_EQUAL_INNER};
    if (n >= 5 && !strcmp(a[n-3], "local")) {
        if (!number(a[n-2], &response.left) || !number(a[n-1], &response.right))
            return "invalid_support";
        response.rule = AX_LOCAL;
        n -= 3;
    } else if (n >= 3 && !strcmp(a[n-1], "cubic")) {
        response = (AxResponse){0, 1, AX_EQUAL_INNER};
        --n;
    } else if (complete) return "syntax";
    double l = 0, r = 1;
    if (prior) {
        l = prior->u.left;
        r = prior->u.right;
    }
    if (n == 4 || n == 7) {
        if (!number(a[n-2], &l) || !number(a[n-1], &r)) return "invalid_support";
        n -= 2;
    }
    if (align) {
        AxPoint d;
        if (rebind && n == 2) d = prior->direction;
        else if (n != 5 || !xyz(a+2, &d)) return "invalid_direction";
        int rc = hold ? ax_align_holding(&s->span, h->section, h->v, d, l, r, response,
                                         hold->section, hold->v, &s->proposal)
                      : ax_align(&s->span, h->section, h->v, d, l, r, response,
                                 rebind, &s->proposal);
        return rc == AX_OK ? NULL : core_error(rc);
    }
    if (complete) {
        if (n != 2) return "invalid_completion";
        int rc = ax_complete_at(&s->span, h->section, h->v, l, r, response, &s->proposal);
        return rc == AX_OK ? NULL : core_error(rc);
    }
    AxPoint p;
    if (n == 2) {
        int rc = ax_point(&s->span, h->section.u, h->v, &p);
        if (rc != AX_OK) return core_error(rc);
        if (!supplied) origin = (AxOrigin){h->section.revision, AX_SNAPSHOT};
    } else if (n != 5) return "syntax";
    else if (!xyz(a+2, &p)) return "invalid_coordinates";
    int rc;
    if (hold) {
        /* Only a new hold introduces a snapshot. Never convert an existing
           Move to Keep or discard its origin as a side effect. */
        const AxPointDecision *old = retained(&s->span, hold->section.u, hold->v);
        if (old) return "already_retained";
        AxPoint fixed;
        rc = ax_point(&s->span, hold->section.u, hold->v, &fixed);
        if (rc != AX_OK) return core_error(rc);
        AxPlacement pair[] = {
            {h->section, h->v, p, l, r, origin, response, mode},
            {hold->section, hold->v, fixed, 0, 1, {hold->section.revision, AX_SNAPSHOT},
             {0, 1, AX_EQUAL_INNER}, AX_KEEP}
        };
        rc = ax_place_pair(&s->span, pair, &s->proposal);
    } else {
        rc = ax_place_with(&s->span, h->section, mode, h->v, p, l, r, origin,
                           response, &s->proposal);
    }
    return rc == AX_OK ? NULL : core_error(rc);
}

static const char *target(Session *s, int n, char **a)
{
    if (n != 3 && n != 5 && n != 7) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    uint32_t mode = !strcmp(a[0], "keep") ? AX_KEEP : AX_MOVE;
    double l = 0, r = 1;
    if (s->span.mode != AX_NONE) {
        l = s->span.region.left;
        r = s->span.region.right;
    }
    /* The two five-token forms are unambiguous: names cannot be numbers. */
    int named = isalpha((unsigned char)a[2][0]) || a[2][0] == '_';
    int required = named ? 3 : 5;
    if (n == required + 2) {
        if (!number(a[n-2], &l) || !number(a[n-1], &r)) return "invalid_support";
    } else if (n != required) return "syntax";

    int rc;
    if (named) {
        const AxCurve *c = curve(s, a[2]);
        if (!c) return "unknown_curve";
        rc = ax_target(&s->span, h->section, mode, *c, l, r, &s->proposal);
    } else {
        AxPoint p;
        if (!h->has_v) return "point_handle_required";
        if (!xyz(a + 2, &p)) return "invalid_coordinates";
        rc = ax_through(&s->span, h->section, mode, h->v, p, l, r, &s->proposal);
    }
    return rc == AX_OK ? NULL : core_error(rc);
}

static const char *calibrate(Session *s, int n, char **a)
{
    AxReference r = s->span.reference;
    if (!strcmp(a[0], "camera")) {
        uint64_t image, w, h;
        if (n != 16 || !integer(a[1], &image) || !image ||
            !integer(a[2], &w) || !w || w > UINT32_MAX ||
            !integer(a[3], &h) || !h || h > UINT32_MAX) return "invalid_camera";
        if (r.image != image) r = (AxReference){0};
        else if (r.width != w || r.height != h) return "image_size_changed";
        r.image = image;
        r.width = (uint32_t)w;
        r.height = (uint32_t)h;
        for (int i = 0; i < 12; ++i)
            if (!number(a[i+4], &r.q[i/4][i%4])) return "invalid_camera";
    } else {
        if (n != 6 || !integer(a[1], &r.guide) || !r.guide ||
            !number(a[2], &r.x0) || !number(a[3], &r.y0) ||
            !number(a[4], &r.x1) || !number(a[5], &r.y1)) return "invalid_guide";
    }
    int rc = ax_reference(&s->span, r, &s->proposal);
    return rc == AX_OK ? NULL : core_error(rc);
}

static const char *project(const Session *s, int n, char **a)
{
    if (n != 2) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    if (!h->has_v) return "point_handle_required";
    if (h->section.revision != s->span.revision) return core_error(AX_STALE);
    const AxSpan *next = s->pending ? &s->proposal.after : &s->span;
    const AxReference *r = &next->reference;
    AxPixel pixels[2];
    for (int i = 0; i <= s->pending; ++i) {
        AxPoint p;
        int rc = ax_point(i ? next : &s->span, h->section.u, h->v, &p);
        if (rc == AX_OK) rc = ax_project(r, p, pixels+i);
        if (rc != AX_OK) return core_error(rc);
    }
    printf("ok project %s image %" PRIu64, a[1], r->image);
    for (int i = 0; i <= s->pending; ++i) {
        AxPixel p = pixels[i];
        printf(" %s %.17g %.17g depth %.17g", i ? "proposed" : "accepted", p.x, p.y, p.depth);
        if (r->guide) {
            double dx = r->x1-r->x0, dy = r->y1-r->y0;
            double length = hypot(dx, dy);
            double t = (p.x-r->x0)*(dx/length) + (p.y-r->y0)*(dy/length);
            t = fmax(0, fmin(1, t/length));
            printf(" gap_px %.12g", hypot(p.x-r->x0-t*dx, p.y-r->y0-t*dy));
        }
    }
    puts(" visibility unknown");
    return NULL;
}

static const char *propose(Session *s, int n, char **a)
{
    if (s->pending) return "pending";
    int boundaries = !strcmp(a[0], "boundaries");
    if (!strcmp(a[0], "camera") || !strcmp(a[0], "guide")) {
        const char *error = calibrate(s, n, a);
        if (error) return error;
    } else if (!strcmp(a[0], "release")) {
        int rc;
        if (n == 1) rc = ax_release(&s->span, &s->proposal);
        else if (n == 2) {
            const Observation *h = lookup(s, a[1]);
            if (!h) return "unknown_handle";
            if (h->has_v && h->v == 0) return "not_retained";
            rc = ax_release_at(&s->span, h->section, h->has_v ? h->v : 0, &s->proposal);
        } else return "syntax";
        if (rc != AX_OK) return core_error(rc);
    } else if (boundaries) {
        if (n != 3) return "syntax";
        const AxCurve *p = curve(s, a[1]), *q = curve(s, a[2]);
        if (!p || !q) return "unknown_curve";
        int rc = ax_boundaries(&s->span, *p, *q, &s->proposal);
        if (rc != AX_OK) return core_error(rc);
    } else {
        int point = !strcmp(a[0], "align") || !strcmp(a[0], "rebind") ||
                    !strcmp(a[0], "complete") ||
                    !strcmp(a[0], "keep-point") || !strcmp(a[0], "move-point");
        const char *error = point ? place(s, n, a) : target(s, n, a);
        if (error) return error;
    }
    s->pending = 1;
    const AxSpan *next = &s->proposal.after;
    AxExtent box;
    printf("ok pending %s revision %" PRIu64, a[0], next->revision);
    if (ax_affected(&s->proposal, &box))
        printf(" affected %.17g %.17g affected_v %.17g %.17g",
               box.left, box.right, box.low, box.high);
    else printf(" affected none");
    describe(next);
    putchar('\n');
    return NULL;
}

static const char *decide(Session *s, int n, char **a)
{
    if (n != 1) return "syntax";
    if (!s->pending) return "no_proposal";
    if (!strcmp(a[0], "accept")) {
        int rc = ax_accept(&s->span, &s->proposal);
        if (rc != AX_OK) return core_error(rc);
        if (s->view) ax_free_view(s->view);
        s->view = NULL;
    }
    s->pending = 0;
    printf("ok %s revision %" PRIu64 "\n", a[0], s->span.revision);
    return NULL;
}

static const char *output(Session *s, int n, char **a)
{
    int view = !strcmp(a[0], "view"), preview = !strcmp(a[0], "preview");
    int obj = !strcmp(a[0], "obj"), compare = !strcmp(a[0], "compare");
    Camera cam = s->camera;
    unsigned steps = 64;
    if (view && n == 5) {
        if (!bounded(a[2], 128, 2048, &cam.size) ||
            !number(a[3], &cam.az) || !number(a[4], &cam.el)) return "invalid_camera";
    } else if (obj && n == 3) {
        if (!bounded(a[2], 2, 512, &steps)) return "invalid_steps";
    } else if (n != 2 && !(compare && n == 3)) return "syntax";
    if (preview && !s->pending) return "no_proposal";

    FILE *f = fopen(a[1], "wbx");
    if (!f) return errno == EEXIST ? "file_exists" : "create_failed";
    AxView *image = NULL;
    int ok;
    if (compare) {
        FILE *source = n == 3 ? fopen(a[2], "rb") : NULL;
        ok = (n != 3 || source) && ax_compare(f, &s->span,
             s->pending ? &s->proposal.after : NULL, source);
        if (source && fclose(source) != 0) ok = 0;
    } else if (view || preview) {
        const AxSpan *span = preview ? &s->proposal.after : &s->span;
        image = ax_render(span, cam.size, cam.az, cam.el);
        ok = image && ax_write_png(image, f);
    } else {
        ok = obj ? ax_write_obj(&s->span, steps, f) : ax_save(f, &s->span);
    }
    if (fclose(f) != 0 || !ok) {
        remove(a[1]);
        if (compare) return "comparison_failed check camera, positive depth and PNG dimensions";
        if ((view || preview) && !image) return "render_failed";
        if (image) ax_free_view(image);
        return "write_failed";
    }
    /* A preview or failed write must never change the accepted pick map. */
    if (view) {
        if (s->view) ax_free_view(s->view);
        s->view = image;
        s->camera = cam;
    } else if (preview) ax_free_view(image);
    if (compare) {
        printf("ok compare accepted %" PRIu64, s->span.revision);
        if (s->pending) printf(" proposed %" PRIu64, s->proposal.after.revision);
        puts(" visibility unknown");
        return NULL;
    }
    printf("ok %s revision %" PRIu64 "\n", a[0],
           preview ? s->proposal.after.revision : s->span.revision);
    return NULL;
}

static const char *command(Session *s, int n, char **a)
{
    const char *cmd = a[0];
    if (!strcmp(cmd, "help")) {
        if (n != 1) return "syntax";
        puts(help);
        return NULL;
    }
    if (!strcmp(cmd, "line") || !strcmp(cmd, "cubic") || !strcmp(cmd, "snapshot"))
        return define(s, n, a);
    if (!strcmp(cmd, "span") || !strcmp(cmd, "load")) return start(s, n, a);
    if (!s->span.id) return "span_required";
    if (!strcmp(cmd, "section") || !strcmp(cmd, "point") || !strcmp(cmd, "pick") ||
        !strcmp(cmd, "sample") || !strcmp(cmd, "active"))
        return observe(s, n, a);
    if (!strcmp(cmd, "project")) return project(s, n, a);
    if (!strcmp(cmd, "camera") && n == 1) {
        const AxReference *r = &s->span.reference;
        if (!r->image) return core_error(AX_NO_CAMERA);
        printf("ok camera %" PRIu64 " %" PRIu32 " %" PRIu32, r->image, r->width, r->height);
        for (int i = 0; i < 12; ++i) printf(" %.17g", r->q[i/4][i%4]);
        putchar('\n');
        return NULL;
    }
    if (!strcmp(cmd, "camera") || !strcmp(cmd, "guide") || !strcmp(cmd, "keep") || !strcmp(cmd, "move") ||
        !strcmp(cmd, "keep-point") || !strcmp(cmd, "move-point") ||
        !strcmp(cmd, "align") || !strcmp(cmd, "rebind") ||
        !strcmp(cmd, "complete") || !strcmp(cmd, "boundaries") || !strcmp(cmd, "release")) return propose(s, n, a);
    if (!strcmp(cmd, "accept") || !strcmp(cmd, "discard")) return decide(s, n, a);
    if (!strcmp(cmd, "compare") || !strcmp(cmd, "save") || !strcmp(cmd, "obj") ||
        !strcmp(cmd, "view") || !strcmp(cmd, "preview")) return output(s, n, a);
    if (!strcmp(cmd, "info")) {
        if (n != 1) return "syntax";
        const AxSpan *b = &s->span;
        printf("ok info mm id %" PRIu64 " revision %" PRIu64 " sides %s",
               b->id, b->revision, b->lock_sides ? "locked" : "free");
        describe(b);
        printf(" pending %d\n", s->pending);
        return NULL;
    }
    return "unknown_command";
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--help")) { puts(help); return 0; }
    if (argc != 1) { fputs("usage: 3daxiom [--help]\n", stderr); return 1; }
    static Session s = {.camera = {768, 35, 25}};
    int failed = 0;
    for (;;) {
        /* Drain an entire bad line so its tail cannot become a new command. */
        char line[4096], *args[MAX_ARGS];
        int c, bad = 0, n = 0;
        size_t used = 0;
        while ((c = getchar()) != EOF && c != '\n') {
            if (!c || used == sizeof line - 1) bad = 1;
            else line[used++] = (char)c;
        }
        if (ferror(stdin)) { failed = 1; break; }
        if (c == EOF && !used && !bad) break;
        line[used] = '\0';
        for (char *p = strtok(line, " \t\r\v\f"); p; p = strtok(NULL, " \t\r\v\f")) {
            if (n == MAX_ARGS) { bad = 1; break; }
            args[n++] = p;
        }
        if (!bad && !n) continue;
        if (!bad && n == 1 && !strcmp(args[0], "quit")) { puts("ok quit"); break; }
        const char *error = bad ? "invalid_line" : command(&s, n, args);
        if (error) { printf("error %s\n", error); failed = 1; }
        if (fflush(stdout) != 0 || ferror(stdout)) { failed = 1; break; }
    }
    if (s.view) ax_free_view(s.view);
    return failed || fflush(stdout) != 0 || ferror(stdout);
}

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

enum { CURVES = 256, HANDLES = 256, MAX_ARGS = 17 };
typedef struct { char name[64]; AxCurve curve; AxForm form; } Named;
typedef struct { AxSection section; int has_v; double v; uint64_t view; AxLocation location; } Observation;
typedef struct { unsigned size; double az, el; } Camera;
typedef struct Shot {
    uint64_t id;
    Camera camera;
    AxView *map;
    struct Shot *next;
} Shot;
typedef struct Choice {
    uint64_t id;
    AxProposal proposal;
    Shot *views;
    struct Choice *next;
} Choice;
typedef struct {
    Named curves[CURVES];
    unsigned count;
    Observation observations[HANDLES];
    uint64_t serial;
    AxSpan span;
    AxProposal proposal; /* staging only, never the source of a selection */
    AxContribution draft;
    int draft_guide;
    Choice *choices;
    uint64_t proposals, renders;
    Shot *views;
    Camera camera;
    AxDesign *design;
    AxDesignEdit *edit;
    AxGuideFit *fits;
    size_t fit_count;
    uint64_t fit_serial, selected_fit; /* selected edits belong to fits */
    AxFitEvidence *evidence;
    Shot *design_views, *edit_views;
} Session;

static const char help[] =
    "ok help mm | line NAME X Y Z X Y Z | cubic NAME (X Y Z)x4"
    " | arc NAME CX CY CZ R NX NY NZ HX HY HZ TURNS | radius HANDLE R"
    " | cylinder ID ARC H [base|required] [locked|free|periodic] | cylinder ARC H [base|required] [periodic]"
    " | height HANDLE H | cylinder-mode HANDLE base|required"
    " | span ID A B [locked|free] | section U | point U V | snapshot NAME HANDLE"
    " | keep|move HANDLE CURVE [LEFT RIGHT] | keep|move HANDLE X Y Z [LEFT RIGHT]"
    " | active [1|2|section] | keep-point|move-point HANDLE [X Y Z] [LEFT RIGHT] [local V0 V1] [from KIND ID] [holding HANDLE]"
    " | complete HANDLE [LEFT RIGHT] cubic|ring|local V0 V1 | sample HANDLE V"
    " | boundaries A B | release [HANDLE] | preview FILE.png [SIZE AZ EL] | info"
    " | view FILE.png [SIZE AZ EL] | obj FILE [STEPS]"
    " | camera IMAGE W H Qx12 | guide ID X0 Y0 X1 Y1 | project HANDLE"
    " | radius-response POINT [RIM] | fit-radius POINT [RIM]"
    " | normal HANDLE | align HANDLE (normal|DX DY DZ) [LEFT RIGHT] [local V0 V1] [holding HANDLE]"
    " | rebind HANDLE [normal|DX DY DZ] [LEFT RIGHT] [local V0 V1]"
    " | compare FILE.svg [SOURCE.png]"
    " | begin [ID [locked|free]] | at keep|move U V X Y Z [LEFT RIGHT] [local V0 V1]"
    " | at guide U V X Y Z DX DY DZ [LEFT RIGHT] [local V0 V1]"
    " | at-section keep|move U CURVE [LEFT RIGHT] | hold HANDLE | omit INDEX|section | offer | cancel"
    " | alternatives | use ID | inspect ID point|section|active|pick|sample ..."
    " | adopt HANDLE position|offset|section|section-offset|rule|decision [replace]"
    " | accept [ID] | discard [ID] | pick X Y [VIEW]"
    " | save FILE | load FILE | help | quit"
    " | design new ID | design load FILE | design save FILE"
    " | design add OCC [X Y Z] | design import OCC FILE [X Y Z] | design reuse OCC DEF [X Y Z]"
    " | design view|preview FILE.png [SIZE AZ EL] | design [inspect] pick X Y [VIEW]"
    " | design [inspect] image-pick X Y"
    " | design [inspect] point OCC U V | design [inspect] info | design normal HANDLE"
    " | design attach CHILD PARENT | design detach CHILD | design orient HANDLE (AXIS_XYZ)x3"
    " | design camera IMAGE W H Qx12 | design guide ID X0 Y0 X1 Y1"
    " | design project HANDLE | design compare FILE.svg [SOURCE.png]"
    " | design fits POINT | design distinguish [POINT ...] [overlay FILE.svg [SOURCE.png]]"
    " | design match POINT [X Y] TOL_PX"
    " | design rebind-match POINT NEW_POINT | design unmatch POINT | design use-fit ID"
    " | design radius-response|height-response POINT OWNER | design fit-radius|fit-height POINT [OWNER]"
    " | design move HANDLE X Y Z | design pose HANDLE X Y Z (AXIS_XYZ)x3"
    " | design shared-radius|shared-height HANDLE VALUE | design local-radius HANDLE R [from KIND ID]"
    " | design inherit-radius HANDLE | design accept|discard";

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
        [AX_INCOMPLETE] = "incomplete", [AX_REPLACE] = "replace",
        [AX_DEPENDENCY] = "dependency", [AX_CYLINDRICAL] = "cylindrical",
        [AX_NO_EFFECT] = "no_effect", [AX_MEMORY] = "allocation_failed",
        [AX_ATTACHED] = "attached", [AX_CYCLE] = "cycle"
    };
    static char message[256];
    if (status <= AX_OK || status > AX_CYCLE) return "geometry_error";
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

static const Named *curve(const Session *s, const char *name)
{
    for (unsigned i = 0; i < s->count; ++i)
        if (!strcmp(s->curves[i].name, name)) return &s->curves[i];
    return NULL;
}

/* Serial numbers never wrap. Only the storage slots are recycled. */
static const Observation *handle(const Session *s, const char *token)
{
    uint64_t id;
    if (*token != '@' || !integer(token + 1, &id) || !id ||
        id > s->serial || s->serial - id >= HANDLES) return NULL;
    return &s->observations[(id - 1) % HANDLES];
}

static const Observation *lookup(const Session *s, const char *token)
{
    const Observation *h = handle(s,token);
    return h && !h->location.state ? h : NULL;
}

static Choice *by_state(const Session *s, uint64_t state)
{
    for (Choice *c = s->choices; c; c = c->next)
        if (c->proposal.after.state == state) return c;
    return NULL;
}

static void clear_views(Shot *shot)
{
    while (shot) {
        Shot *next = shot->next;
        ax_free_view(shot->map);
        free(shot);
        shot = next;
    }
}

static void drop_choice(Choice **link)
{
    Choice *c = *link;
    *link = c->next;
    clear_views(c->views);
    free(c);
}

static int boundaries(const Session *s, char **names, AxContribution *c)
{
    const Named *a = curve(s, names[0]), *b = curve(s, names[1]);
    if (!a || !b) return 0;
    c->boundaries = 1;
    c->a = a->curve;
    c->b = b->curve;
    c->forms[0] = a->form;
    c->forms[1] = b->form;
    c->cylinder = (AxCylinder){0};
    return 1;
}

static uint32_t cylinder_mode(const char *token)
{
    if (!strcmp(token, "base")) return AX_CYLINDER_BASE;
    if (!strcmp(token, "required")) return AX_CYLINDER_REQUIRED;
    return 0;
}

static const char *cylinder(const Session *s, int n, char **args, AxContribution *c)
{
    uint32_t periodic = s->span.cylinder.periodic;
    if (n >= 3 && !strcmp(args[n-1], "periodic")) {
        periodic = 1;
        --n;
    }
    if (n != 2 && n != 3) return "syntax";
    const Named *rim = curve(s, args[0]);
    if (!rim) return "unknown_curve";
    if (rim->form.kind != AX_ARC) return "arc_required";
    double height;
    if (!number(args[1], &height) || !height) return "invalid_height";
    uint32_t mode = n == 3 ? cylinder_mode(args[2]) : AX_CYLINDER_BASE;
    if (!mode) return "syntax";
    c->boundaries = 1;
    c->a = c->b = (AxCurve){0};
    c->forms[0] = rim->form;
    c->forms[1] = (AxForm){0};
    c->cylinder = (AxCylinder){height, mode, periodic};
    return NULL;
}

static const char *define(Session *s, int n, char **a)
{
    int snapshot = !strcmp(a[0], "snapshot"), line = !strcmp(a[0], "line");
    int arc = !strcmp(a[0], "arc");
    if (n != (snapshot ? 3 : line ? 8 : arc ? 13 : 14)) return "syntax";
    const char *name = a[1];
    if (strlen(name) >= sizeof s->curves[0].name || isdigit((unsigned char)*name))
        return "invalid_name";
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        if (!isalnum(*p) && *p != '_') return "invalid_name";
    if (curve(s, name)) return "name_taken";
    if (s->count == CURVES) return "curve_limit";

    AxCurve value = {0};
    AxForm form = {.kind=line ? AX_LINE : AX_CUBIC};
    if (arc) {
        AxPoint centre, normal, hint;
        double radius, turns;
        if (!xyz(a+2, &centre) || !number(a[5], &radius) || !xyz(a+6, &normal) ||
            !xyz(a+9, &hint) || !number(a[12], &turns)) return "invalid_coordinates";
        int rc = ax_arc(centre, radius, normal, hint, turns, &form);
        if (rc != AX_OK) return core_error(rc);
    } else if (snapshot) {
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
    entry->form = form;
    printf("ok curve %s\n", name);
    return NULL;
}

static const char *start(Session *s, int n, char **a)
{
    if (s->span.id || s->choices) return "span_exists";
    AxSpan span;
    if (!strcmp(a[0], "load")) {
        if (n != 2) return "syntax";
        if (s->count) return "session_not_empty";
        FILE *f = fopen(a[1], "rb");
        if (!f) return "open_failed";
        int ok = ax_load(f, &span);
        if (fclose(f) != 0 || !ok) return "load_failed";
    } else {
        int shared = !strcmp(a[0], "cylinder");
        if (n < 4 || n > 5+shared) return "syntax";
        int locked = n > 4 && !strcmp(a[n-1], "locked");
        if (locked || (n > 4 && !strcmp(a[n-1], "free"))) --n;
        if (!shared && n != 4) return "syntax";
        uint64_t id;
        if (!integer(a[1], &id) || !id) return "invalid_id";
        AxContribution c = {.id=id, .lock_sides=(uint32_t)locked};
        if (shared) {
            const char *error = cylinder(s, n-2, a+2, &c);
            if (error) return error;
        } else if (!boundaries(s, a+2, &c)) return "unknown_curve";
        span = (AxSpan){0};
        int rc = ax_contribute(NULL, &c, &s->proposal);
        if (rc == AX_OK) rc = ax_accept(&span, &s->proposal);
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
    if (s->cylinder.periodic && v == 1) v = 0;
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
    const char *rule = field.rule == AX_RING ? "ring" : field.rule == AX_LOCAL ? "local" :
                       field.rule == AX_CARDINAL ? "protected-cubic" : "equal-inner";
    printf(" from %s %" PRIu64 " completion %s %s support_v %.17g %.17g",
           origins[p->origin.kind], p->origin.source, rule,
           s->cylinder.periodic ? "periodic" : "endpoints fixed",
           p->response.left, p->response.right);
    printf(" effective %.17g %.17g %.17g %.17g",
           field.u.left, field.u.right, field.v.left, field.v.right);
    double amplification = field.amplification;
    if (isfinite(amplification)) printf(" amplification %.8g", amplification);
    else printf(" amplification out-of-range");
    printf(" peak_contribution_mm %.8g", field.peak_mm);
    if (amplification > 1) printf(" warning amplified");
}

static void describe_cylinder(const AxSpan *s)
{
    if (!s->cylinder.mode) return;
    if (s->cylinder.periodic) printf(" periodic");
    printf(" cylinder %s base_radius_mm %.17g shared both_rims signed_height_mm %.17g",
           s->cylinder.mode == AX_CYLINDER_REQUIRED ? "required" : "base",
           s->forms[0].radius, s->cylinder.height);
}

static void describe(const AxSpan *s)
{
    describe_cylinder(s);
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

static void describe_boundary(const AxSpan *span, double u)
{
    if (u != 0 && u != 1) return;
    AxForm f = ax_boundary_form(span, u == 1);
    if (f.kind == AX_LINE) printf(" boundary line");
    if (f.kind != AX_ARC) return;
    printf(" boundary arc centre");
    print_point(f.centre);
    printf(" normal");
    print_point(f.normal);
    printf(" start");
    print_point(f.start);
    printf(" turns %.17g%s radius_mm %.17g length_mm %.17g curvature_per_mm",
           f.turns, fabs(f.turns) == 1 && !span->cylinder.periodic ? " cut" : "", f.radius,
           f.radius*(6.28318530717958647692*fabs(f.turns)));
    double curvature = 1/f.radius;
    if (isfinite(curvature)) printf(" %.17g", curvature);
    else printf(" out-of-range");
}

static const char *observe(Session *s, Choice *choice, int n, char **a)
{
    const AxSpan *span = choice ? &choice->proposal.after : &s->span;
    Shot *shot = choice ? choice->views : s->views;
    int pick = !strcmp(a[0], "pick"), point = strcmp(a[0], "section") != 0;
    int active = !strcmp(a[0], "active");
    if (active ? n > 2 : !(pick && n == 4) && n != (point ? 3 : 2)) return "syntax";
    if (s->serial == UINT64_MAX) return "handle_limit";
    AxPick hit = {0};
    double u, v = 0;
    if (active) {
        if (n == 1 && (span->points[1].mode || (span->mode && span->points[0].mode)))
            return core_error(AX_AMBIGUOUS);
        point = n == 1 ? !span->mode : strcmp(a[1], "section") != 0;
        if (point) {
            unsigned index = 1;
            if (n == 2 && !bounded(a[1], 1, AX_POINTS, &index)) return "syntax";
            const AxPointDecision *p = &span->points[index-1];
            if (!p->mode) return "no_decision";
            u = p->u.station;
            v = p->v;
        } else {
            if (!span->mode) return "no_decision";
            u = span->region.station;
        }
    } else if (!strcmp(a[0], "sample")) {
        const Observation *h = lookup(s, a[1]);
        if (!h) return "unknown_handle";
        if (h->section.state != span->state) return core_error(AX_STALE);
        if (!number(a[2], &v)) return "invalid_parameter";
        u = h->section.u;
    } else if (pick) {
        unsigned x, y;
        if (n == 4) {
            uint64_t id;
            if (!integer(a[3], &id)) return "invalid_view";
            while (shot && shot->id != id) shot = shot->next;
        }
        if (!shot) return "view_required";
        if (!bounded(a[1], 0, shot->camera.size - 1, &x) ||
            !bounded(a[2], 0, shot->camera.size - 1, &y)) return "invalid_pixel";
        if (!ax_pick_surface(shot->map, span, x, y, &hit)) return "miss";
        u = hit.section.u;
        v = hit.v;
    } else if (!number(a[1], &u) || (point && !number(a[2], &v))) {
        return "invalid_parameter";
    }
    if (point && span->cylinder.periodic && v == 1) v = 0;
    AxSection section;
    AxPoint p;
    AxProfile profile;
    if (pick) {
        section = hit.section;
        p = hit.position;
    } else {
        int rc = ax_observe(span, u, &section);
        if (rc != AX_OK) return core_error(rc);
        rc = point ? ax_point(span, u, v, &p) : ax_profile(span, section, &profile);
        if (rc != AX_OK) return core_error(rc);
    }

    s->observations[s->serial % HANDLES] = (Observation){section, point, v, pick ? shot->id : 0, {0}};
    ++s->serial;
    printf("ok %s @%" PRIu64 " u %.17g", a[0], s->serial, u);
    if (choice) printf(" proposal %" PRIu64, choice->id);
    if (pick) printf(" view %" PRIu64, shot->id);
    if (point) {
        printf(" v %.17g%s xyz", v, pick ? (hit.refined ? " refined" : " approximate") : "");
        print_point(p);
        if (pick)
            printf(" gap_px %.12g seed_uv %.17g %.17g seed_gap_px %.12g visibility sampled",
                   hit.gap_px, hit.seed_u, hit.seed_v, hit.seed_gap_px);
        if (pick && choice) {
            printf(" select via adopt");
        } else if (pick) {
            if (span->cylinder.mode == AX_CYLINDER_REQUIRED)
                printf(" control radius height");
            else if ((u == 0 || u == 1) && ax_boundary_form(span, u == 1).kind == AX_ARC)
                printf(" control radius");
            else if (u == 0 || u == 1 || (!span->cylinder.periodic && (v == 0 || v == 1)))
                printf(" control protected");
            else if (retained(span, u, v)) printf(" control current");
            else if (span->mode && u == span->region.station) printf(" control section");
            else if (span->points[1].mode) printf(" control occupied use active");
            else printf(" control available");
        }
    } else if ((u != 0 && u != 1) || ax_boundary_form(span, u == 1).kind != AX_ARC) {
        printf(" cubic");
        for (int i = 0; i < 4; ++i) print_point(profile.cubic.p[i]);
        for (int i = 0; i < AX_BENDS && profile.bends[i].turns; ++i) {
            AxBend b = profile.bends[i];
            printf(" plus bend %.17g cosine", b.turns);
            print_point(b.cosine);
            printf(" sine");
            print_point(b.sine);
        }
        for (int i = 0; i < AX_POINTS; ++i) {
            AxRegion r = profile.terms[i].local;
            if (!profile.terms[i].has_local) continue;
            printf(" plus quintic %.17g %.17g %.17g delta", r.left, r.station, r.right);
            print_point(profile.terms[i].delta);
        }
    }
    describe_boundary(span, u);
    describe_cylinder(span);
    putchar('\n');
    return NULL;
}

static const char *normal(Session *s, int n, char **a)
{
    if (n != 2) return "syntax";
    const Observation *h = lookup(s,a[1]);
    if (!h) return "unknown_handle";
    if (!h->has_v) return "point_handle_required";
    const AxSpan *span = &s->span;
    Choice *choice = by_state(s,h->section.state);
    if (choice) span = &choice->proposal.after;
    AxPoint direction;
    int rc = ax_normal(span,h->section,h->v,&direction);
    if (rc != AX_OK) return core_error(rc);
    printf("ok normal %s",a[1]);
    if (choice) printf(" proposal %" PRIu64,choice->id);
    printf(" du_cross_dv unit");
    print_point(direction);
    putchar('\n');
    return NULL;
}

static const char *place(Session *s, int n, char **a)
{
    if (n < 2) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    if (!h->has_v) return "point_handle_required";
    if (h->section.state != s->span.state) return core_error(AX_STALE);
    uint32_t mode = !strcmp(a[0], "keep-point") ? AX_KEEP : AX_MOVE;
    const Observation *hold = NULL;
    if (n >= 4 && !strcmp(a[n-2], "holding")) {
        hold = lookup(s, a[n-1]);
        if (!hold) return "unknown_handle";
        if (!hold->has_v) return "point_handle_required";
        if (hold->section.state != s->span.state) return core_error(AX_STALE);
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
    AxResponse full = {0, 1, s->span.cylinder.periodic ? AX_RING : AX_EQUAL_INNER};
    AxResponse response = prior ? prior->response : full;
    if (n >= 5 && !strcmp(a[n-3], "local")) {
        if (!number(a[n-2], &response.left) || !number(a[n-1], &response.right))
            return "invalid_support";
        response.rule = AX_LOCAL;
        n -= 3;
    } else if (n >= 3 && (!strcmp(a[n-1], "cubic") || !strcmp(a[n-1], "ring"))) {
        response = (AxResponse){0, 1, !strcmp(a[n-1], "ring") ? AX_RING : AX_EQUAL_INNER};
        --n;
    } else if (complete) return "syntax";
    double l = 0, r = 1;
    if (prior) {
        l = prior->u.left;
        r = prior->u.right;
    }
    int use_normal = align && n >= 3 && !strcmp(a[2], "normal");
    if (use_normal ? n == 5 : (n == 4 || n == 7)) {
        if (!number(a[n-2], &l) || !number(a[n-1], &r)) return "invalid_support";
        n -= 2;
    }
    if (align) {
        AxPoint d;
        if (use_normal) {
            if (n != 3) return "syntax";
            /* Take the direction once from the observed surface. The live
               binding continues to use its fixed world line. */
            int status = ax_normal(&s->span, h->section, h->v, &d);
            if (status != AX_OK) return core_error(status);
        } else if (rebind && n == 2) d = prior->direction;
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
             full, AX_KEEP}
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
        const Named *c = curve(s, a[2]);
        if (!c) return "unknown_curve";
        if (c->form.kind == AX_ARC) return core_error(AX_NONCUBIC);
        rc = ax_target(&s->span, h->section, mode, c->curve, l, r, &s->proposal);
    } else {
        AxPoint p;
        if (!h->has_v) return "point_handle_required";
        if (!xyz(a + 2, &p)) return "invalid_coordinates";
        rc = ax_through(&s->span, h->section, mode, h->v, p, l, r, &s->proposal);
    }
    return rc == AX_OK ? NULL : core_error(rc);
}

static const char *parse_reference(AxReference *ref, int keep_guide, int n, char **a)
{
    AxReference r = *ref;
    if (!strcmp(a[0], "camera")) {
        uint64_t image, w, h;
        if (n != 16 || !integer(a[1], &image) || !image ||
            !integer(a[2], &w) || !w || w > UINT32_MAX ||
            !integer(a[3], &h) || !h || h > UINT32_MAX) return "invalid_camera";
        if (r.image == image && (r.width != w || r.height != h)) return "image_size_changed";
        if (r.image != image && !keep_guide) r = (AxReference){0};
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
    *ref = r;
    return NULL;
}

static const char *calibrate(Session *s, int n, char **a)
{
    AxReference r = s->draft.id && (s->draft.reference.image || s->draft_guide) ?
                    s->draft.reference : s->span.reference;
    const char *error = parse_reference(&r,s->draft_guide,n,a);
    if (error) return error;
    if (s->draft.id) {
        if (!strcmp(a[0], "guide")) s->draft_guide = 1;
        s->draft.reference = r;
        return NULL;
    }
    int rc = ax_reference(&s->span, r, &s->proposal);
    return rc == AX_OK ? NULL : core_error(rc);
}

static void print_pixel(const AxReference *r, AxPixel p, const char *label)
{
    printf(" %s %.17g %.17g depth %.17g", label, p.x, p.y, p.depth);
    if (r->guide) {
        double dx = r->x1-r->x0, dy = r->y1-r->y0;
        double length = hypot(dx, dy);
        double t = (p.x-r->x0)*(dx/length) + (p.y-r->y0)*(dy/length);
        t = fmax(0, fmin(1, t/length));
        printf(" gap_px %.12g", hypot(p.x-r->x0-t*dx, p.y-r->y0-t*dy));
    }
}

static const char *project(const Session *s, int n, char **a)
{
    if (n != 2) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    if (!h->has_v) return "point_handle_required";
    Choice *choice = s->choices;
    if (h->section.state != s->span.state) {
        choice = by_state(s, h->section.state);
        if (!choice) return core_error(AX_STALE);
    }
    const AxSpan *next = choice ? &choice->proposal.after : &s->span;
    const AxReference *r = &next->reference;
    AxPixel pixels[2];
    for (int i = 0; i <= (s->choices != NULL); ++i) {
        AxPoint p;
        int rc = ax_point(i ? next : &s->span, h->section.u, h->v, &p);
        if (rc == AX_OK) rc = ax_project(r, p, pixels+i);
        if (rc != AX_OK) return core_error(rc);
    }
    printf("ok project %s image %" PRIu64, a[1], r->image);
    if (choice) printf(" proposal %" PRIu64, choice->id);
    for (int i = 0; i <= (s->choices != NULL); ++i) {
        print_pixel(r,pixels[i],i ? "proposed" : "accepted");
    }
    puts(" visibility unknown");
    return NULL;
}

static const char *publish_with_owner(Session *s, const char *action, const AxSection *owner)
{
    if (s->proposals == UINT64_MAX) return "proposal_limit";
    Choice *c = malloc(sizeof *c);
    if (!c) return "allocation_failed";
    *c = (Choice){++s->proposals, s->proposal, NULL, s->choices};
    s->choices = c;
    const AxSpan *next = &c->proposal.after;
    printf("ok pending %s revision %" PRIu64 " proposal %" PRIu64,
           action, next->revision, c->id);
    AxExtent box;
    if (ax_affected(&c->proposal, &box))
        printf(" affected %.17g %.17g affected_v %.17g %.17g",
               box.left, box.right, box.low, box.high);
    else printf(" affected none");
    if (owner) {
        unsigned side = !next->cylinder.mode && owner->u == 1;
        printf(" scope %s radius_mm %.17g one_time visibility unknown",
               next->cylinder.mode ? "both_rims" : side ? "b" : "a",
               next->forms[side].radius);
    }
    describe(next);
    putchar('\n');
    return NULL;
}

static const char *publish(Session *s, const char *action)
{
    return publish_with_owner(s, action, NULL);
}

static const char *radius_control(Session *s, int n, char **a)
{
    if (n != 2 && n != 3) return "syntax";
    const Observation *p = lookup(s, a[1]);
    const Observation *owner = n == 3 ? lookup(s, a[2]) : p;
    if (!p || !owner) return "unknown_handle";
    if (!p->has_v) return "point_handle_required";
    if (p->section.state != s->span.state || owner->section.state != s->span.state)
        return core_error(AX_STALE);
    if (!s->span.cylinder.mode && owner->section.u != 0 && owner->section.u != 1)
        return "arc_boundary_handle_required";
    if (!strcmp(a[0], "fit-radius")) {
        int rc = ax_fit_radius(&s->span, p->section, p->v, owner->section, &s->proposal);
        if (rc != AX_OK) return core_error(rc);
        return publish_with_owner(s, a[0], &owner->section);
    }
    AxRadiusResponse response;
    int rc = ax_radius_response(&s->span, p->section, p->v, owner->section, &response);
    if (rc != AX_OK) return core_error(rc);
    printf("ok radius-response %s scope %s radius_mm %.17g xyz_per_mm", a[1],
           s->span.cylinder.mode ? "both_rims" : owner->section.u == 1 ? "b" : "a",
           response.radius);
    print_point(response.per_mm);
    putchar('\n');
    return NULL;
}

static const char *draft_point(Session *s, int n, char **a)
{
    AxContribution *c = &s->draft;
    AxPointGoal g = {.u={0,0,1}, .response={0,1,0}};
    if (!strcmp(a[0], "hold")) {
        if (n != 2) return "syntax";
        const Observation *h = lookup(s, a[1]);
        if (!h || !h->has_v) return "point_handle_required";
        if (h->section.state != s->span.state) return core_error(AX_STALE);
        g.u.station = h->section.u;
        g.v = h->v;
        g.mode = AX_KEEP;
        g.origin = (AxOrigin){s->span.revision, AX_SNAPSHOT};
        int rc = ax_point(&s->span, g.u.station, g.v, &g.target);
        if (rc != AX_OK) return core_error(rc);
    } else {
        if (n < 7 || !number(a[2], &g.u.station) || !number(a[3], &g.v) ||
            !xyz(a+4, &g.target)) return "syntax";
        if (!strcmp(a[1], "keep")) g.mode = AX_KEEP;
        else if (!strcmp(a[1], "move")) g.mode = AX_MOVE;
        else if (!strcmp(a[1], "guide")) {
            if (n < 10 || !xyz(a+7, &g.direction)) return "invalid_direction";
            g.mode = AX_ON_GUIDE;
        } else return "syntax";
    }
    const AxPointDecision *prior = retained(&s->span, g.u.station, g.v);
    if (prior) {
        g.u = prior->u;
        g.response = prior->response;
    }
    if (n != 2) {
        int base = g.mode == AX_ON_GUIDE ? 10 : 7;
        if (n >= base+3 && !strcmp(a[n-3], "from") && g.mode != AX_ON_GUIDE) {
            while (g.origin.kind <= AX_ASSUMPTION && strcmp(a[n-2], origins[g.origin.kind]))
                ++g.origin.kind;
            if (g.origin.kind > AX_ASSUMPTION || !integer(a[n-1], &g.origin.source))
                return "invalid_origin";
            n -= 3;
        }
        if (n >= base+3 && !strcmp(a[n-3], "local")) {
            if (!number(a[n-2], &g.response.left) || !number(a[n-1], &g.response.right))
                return "invalid_support";
            g.response.rule = AX_LOCAL;
            n -= 3;
        }
        if (n == base+2) {
            if (!number(a[base], &g.u.left) || !number(a[base+1], &g.u.right))
                return "invalid_support";
        } else if (n != base) return "syntax";
    }
    if (c->count == AX_POINTS) return core_error(AX_OCCUPIED);
    c->points[c->count++] = g;
    return NULL;
}

/* Accumulate facts without building intermediate geometry. A failed
   offer leaves the draft available for correction. */
static const char *contribute(Session *s, int n, char **a)
{
    AxContribution *c = &s->draft;
    const char *cmd = a[0];
    if (!strcmp(cmd, "begin")) {
        if (c->id) return "draft_exists";
        if (s->span.id) {
            if (n != 1) return "syntax";
            c->id = s->span.id;
            c->source_state = s->span.state;
        } else {
            uint64_t id;
            if ((n != 2 && n != 3) || !integer(a[1], &id) || !id) return "invalid_id";
            if (n == 3 && strcmp(a[2], "free") && strcmp(a[2], "locked")) return "syntax";
            c->id = id;
            c->lock_sides = n == 3 && !strcmp(a[2], "locked");
        }
    } else if (!strcmp(cmd, "cancel")) {
        if (n != 1) return "syntax";
        *c = (AxContribution){0};
        s->draft_guide = 0;
        puts("ok cancelled");
        return NULL;
    } else if (!strcmp(cmd, "offer")) {
        if (n != 1) return "syntax";
        /* Points may precede the topology. Resolve defaults only at offer. */
        AxContribution input = *c;
        int periodic = c->boundaries ? c->cylinder.periodic : s->span.cylinder.periodic;
        for (unsigned i = 0; i < input.count; ++i)
            if (!input.points[i].response.rule)
                input.points[i].response.rule = periodic ? AX_RING : AX_EQUAL_INNER;
        int rc = ax_contribute(s->span.id ? &s->span : NULL, &input, &s->proposal);
        if (rc != AX_OK) return core_error(rc);
        const char *error = publish(s, "contribution");
        if (!error) {
            *c = (AxContribution){0};
            s->draft_guide = 0;
        }
        return error;
    } else if (!strcmp(cmd, "cylinder")) {
        const char *error = cylinder(s, n-1, a+1, c);
        if (error) return error;
    } else if (!strcmp(cmd, "boundaries")) {
        if (n != 3) return "syntax";
        if (!boundaries(s, a+1, c)) return "unknown_curve";
    } else if (!strcmp(cmd, "camera") || !strcmp(cmd, "guide")) {
        const char *error = calibrate(s, n, a);
        if (error) return error;
    } else if (!strcmp(cmd, "at-section")) {
        if (n != 4 && n != 6) return "syntax";
        const Named *p = curve(s, a[3]);
        if (!p) return "unknown_curve";
        if (p->form.kind == AX_ARC) return core_error(AX_NONCUBIC);
        AxRegion r = s->span.mode ? s->span.region : (AxRegion){0,0,1};
        if (!number(a[2], &r.station) || (n == 6 &&
            (!number(a[4], &r.left) || !number(a[5], &r.right)))) return "invalid_support";
        if (!strcmp(a[1], "keep")) c->mode = AX_KEEP;
        else if (!strcmp(a[1], "move")) c->mode = AX_MOVE;
        else return "syntax";
        c->section = r;
        c->target = p->curve;
    } else if (!strcmp(cmd, "at") || !strcmp(cmd, "hold")) {
        const char *error = draft_point(s, n, a);
        if (error) return error;
    } else if (!strcmp(cmd, "omit")) {
        unsigned index;
        if (n != 2) return "syntax";
        if (!strcmp(a[1], "section")) c->mode = AX_NONE;
        else if (bounded(a[1], 1, c->count, &index)) {
            if (index < c->count) c->points[index-1] = c->points[index];
            --c->count;
        } else return "unknown_goal";
    } else return "draft_open";
    printf("ok draft id %" PRIu64 " boundaries %u section %u points %u\n",
           c->id, c->boundaries, c->mode != AX_NONE, c->count);
    return NULL;
}

static const char *adopt(Session *s, int n, char **a)
{
    if (n != 3 && !(n == 4 && !strcmp(a[3], "replace"))) return "syntax";
    const Observation *h = lookup(s, a[1]);
    if (!h) return "unknown_handle";
    Choice *c = by_state(s, h->section.state);
    if (!c) return "live_preview_handle_required";
    uint32_t what;
    if (!strcmp(a[2], "position")) what = AX_POSITION;
    else if (!strcmp(a[2], "offset")) what = AX_OFFSET;
    else if (!strcmp(a[2], "section")) what = AX_SECTION_POSITION;
    else if (!strcmp(a[2], "section-offset")) what = AX_SECTION_OFFSET;
    else if (!strcmp(a[2], "rule")) what = AX_POINT_RULE;
    else if (!strcmp(a[2], "decision")) what = h->has_v ? AX_POINT_DECISION : AX_SECTION_DECISION;
    else return "syntax";
    if (!h->has_v && (what == AX_POSITION || what == AX_OFFSET || what == AX_POINT_RULE))
        return "point_handle_required";
    int rc = ax_adopt(&s->span, &c->proposal, h->section, h->v, what, n == 4, &s->proposal);
    return rc == AX_OK ? publish(s, "adopt") : core_error(rc);
}

static const char *propose(Session *s, int n, char **a)
{
    if (!strcmp(a[0], "camera") || !strcmp(a[0], "guide")) {
        const char *error = calibrate(s, n, a);
        if (error) return error;
    } else if (!strcmp(a[0], "release")) {
        int rc;
        if (n == 1) rc = ax_release(&s->span, &s->proposal);
        else if (n == 2) {
            const Observation *h = lookup(s, a[1]);
            if (!h) return "unknown_handle";
            rc = h->has_v ? ax_release_point(&s->span, h->section, h->v, &s->proposal)
                          : ax_release_section(&s->span, h->section, &s->proposal);
        } else return "syntax";
        if (rc != AX_OK) return core_error(rc);
    } else if (!strcmp(a[0], "boundaries") || !strcmp(a[0], "cylinder")) {
        AxContribution c = {.id=s->span.id, .source_state=s->span.state};
        if (!strcmp(a[0], "cylinder")) {
            const char *error = cylinder(s, n-1, a+1, &c);
            if (error) return error;
        } else {
            if (n != 3) return "syntax";
            if (!boundaries(s, a+1, &c)) return "unknown_curve";
        }
        int rc = ax_contribute(&s->span, &c, &s->proposal);
        if (rc != AX_OK) return core_error(rc);
    } else if (!strcmp(a[0], "radius") || !strcmp(a[0], "height") ||
               !strcmp(a[0], "cylinder-mode")) {
        if (n != 3) return "syntax";
        const Observation *h = lookup(s, a[1]);
        if (!h) return "unknown_handle";
        int rc;
        if (!strcmp(a[0], "cylinder-mode")) {
            uint32_t mode = cylinder_mode(a[2]);
            if (!mode) return "syntax";
            rc = ax_cylinder_mode(&s->span, h->section, mode, &s->proposal);
        } else {
            double value;
            if (!number(a[2], &value)) return "invalid_parameter";
            rc = !strcmp(a[0], "radius")
                ? ax_radius(&s->span, h->section, value, &s->proposal)
                : ax_height(&s->span, h->section, value, &s->proposal);
        }
        if (rc != AX_OK) return core_error(rc);
    } else {
        int point = !strcmp(a[0], "align") || !strcmp(a[0], "rebind") ||
                    !strcmp(a[0], "complete") ||
                    !strcmp(a[0], "keep-point") || !strcmp(a[0], "move-point");
        const char *error = point ? place(s, n, a) : target(s, n, a);
        if (error) return error;
    }
    return publish(s, a[0]);
}

static const char *decide(Session *s, int n, char **a)
{
    if (n > 2) return "syntax";
    Choice **link = &s->choices;
    if (!*link) return "no_proposal";
    if (n == 2) {
        uint64_t id;
        if (!integer(a[1], &id)) return "invalid_proposal";
        while (*link && (*link)->id != id) link = &(*link)->next;
        if (!*link) return "unknown_proposal";
    } else if ((*link)->next) return core_error(AX_AMBIGUOUS);
    Choice *c = *link;
    uint64_t id = c->id;
    if (!strcmp(a[0], "accept")) {
        int rc = ax_accept(&s->span, &c->proposal);
        if (rc != AX_OK) return core_error(rc);
        clear_views(s->views);
        s->views = NULL;
        while (s->choices) drop_choice(&s->choices);
    } else if (!strcmp(a[0], "use")) {
        *link = c->next;
        c->next = s->choices;
        s->choices = c;
    } else drop_choice(link);
    printf("ok %s revision %" PRIu64 " proposal %" PRIu64 "\n", a[0], s->span.revision, id);
    return NULL;
}

static const char *output(Session *s, int n, char **a, int design)
{
    int view = !strcmp(a[0], "view"), preview = !strcmp(a[0], "preview");
    int obj = !strcmp(a[0], "obj"), compare = !strcmp(a[0], "compare");
    Camera cam = s->camera;
    unsigned steps = 64;
    if ((view || preview) && n == 5) {
        if (!bounded(a[2], 128, 2048, &cam.size) ||
            !number(a[3], &cam.az) || !number(a[4], &cam.el)) return "invalid_camera";
    } else if (obj && n == 3) {
        if (!bounded(a[2], 2, 512, &steps)) return "invalid_steps";
    } else if (n != 2 && !(compare && n == 3)) return "syntax";
    if (preview && (design ? !s->edit : !s->choices)) return "no_proposal";
    AxScene scene = {s->design, (preview || compare) ? s->edit : NULL};
    AxDesignInfo info = {0};
    if (design && ax_design_info(scene,&info) != AX_OK) return "design_required";
    if ((view || preview) && s->renders == UINT64_MAX) return "view_limit";

    FILE *f = fopen(a[1], "wbx");
    if (!f) return errno == EEXIST ? "file_exists" : "create_failed";
    AxView *image = NULL;
    int ok;
    if (compare) {
        FILE *source = n == 3 ? fopen(a[2], "rb") : NULL;
        ok = (n != 3 || source) && (design ? ax_compare_scene(f,scene,source) :
             ax_compare(f,&s->span,s->choices ? &s->choices->proposal.after : NULL,source));
        if (source && fclose(source) != 0) ok = 0;
    } else if (view || preview) {
        if (design) image = ax_render_scene(scene,cam.size,cam.az,cam.el);
        else {
            const AxSpan *span = preview ? &s->choices->proposal.after : &s->span;
            image = ax_render(span, cam.size, cam.az, cam.el);
        }
        ok = image && ax_write_png(image, f);
    } else {
        ok = design ? ax_design_save(f,s->design) : obj ? ax_write_obj(&s->span, steps, f) : ax_save(f, &s->span);
    }
    if (fclose(f) != 0 || !ok) {
        remove(a[1]);
        if (compare) return "comparison_failed check camera, positive depth and PNG dimensions";
        if ((view || preview) && !image) return "render_failed";
        if (image) ax_free_view(image);
        return "write_failed";
    }
    if (view || preview) {
        Shot *shot = malloc(sizeof *shot);
        if (!shot) {
            ax_free_view(image);
            remove(a[1]);
            return "allocation_failed";
        }
        Shot **list = design ? (view ? &s->design_views : &s->edit_views)
                             : (view ? &s->views : &s->choices->views);
        *shot = (Shot){++s->renders, cam, image, *list};
        *list = shot;
        if (view) s->camera = cam;
    }
    printf("ok %s%s revision %" PRIu64, design ? "design " : "", a[0],
           design ? info.revision : preview ? s->choices->proposal.after.revision : s->span.revision);
    if (view || preview) printf(" view %" PRIu64, s->renders);
    if (!design && (preview || compare) && s->choices) printf(" proposal %" PRIu64, s->choices->id);
    if (compare) printf(" visibility unknown");
    putchar('\n');
    return NULL;
}

static void print_dimensions(const AxSpan *def, const AxOccurrence *o)
{
    if (!def->cylinder.mode) return;
    printf(" shared-radius %.17g shared-height %.17g",def->forms[0].radius,def->cylinder.height);
    if (o->has_radius) printf(" local-radius %.17g from %s %" PRIu64,
                              o->radius,origins[o->origin.kind],o->origin.source);
    else printf(" inherited");
}

static void print_attachment(const AxAttachment *link)
{
    if (!link->parent) return;
    printf(" attached %.17g %.17g to %" PRIu64 " %.17g %.17g at",
           link->u,link->v,link->parent,link->parent_u,link->parent_v);
    print_point(link->world);
}

static const char *design_info(AxScene scene, const char *action)
{
    AxDesignInfo info;
    int rc = ax_design_info(scene,&info);
    if (rc != AX_OK) return core_error(rc);
    AxReference ref;
    rc = ax_scene_reference(scene,&ref);
    if (rc != AX_OK) return core_error(rc);
    printf("ok design %s id %" PRIu64 " revision %" PRIu64 " definitions %zu occurrences %zu attachments %zu",
           action,info.id,info.revision,info.definitions,info.occurrences,info.attachments);
    if (ref.image) printf(" image %" PRIu64 " size %" PRIu32 " %" PRIu32,
                          ref.image,ref.width,ref.height);
    if (ref.guide) printf(" guide %" PRIu64 " %.17g %.17g %.17g %.17g",
                          ref.guide,ref.x0,ref.y0,ref.x1,ref.y1);
    AxPixel start, hit;
    if (ax_fit_pixels(scene.edit,&start,&hit)) {
        print_pixel(&ref,start,"accepted");
        print_pixel(&ref,hit,"proposed");
        printf(" visibility unknown");
    }
    for (size_t i = 0; i < info.occurrences; ++i) {
        AxOccurrence o;
        uint32_t effects;
        if (ax_design_occurrence(scene,i,&o,&effects) != AX_OK) break;
        if (!effects && !strcmp(action,"proposal")) continue;
        printf(" occurrence %" PRIu64 " definition %" PRIu64, o.id,o.definition);
        AxAttachment link;
        if (ax_design_attachment(scene,o.id,&link) != AX_OK) break;
        if (effects & AX_ADDED) printf(" added");
        if (effects & AX_ATTACHMENT_CHANGED) printf(" %s",link.parent ? "joined" : "detached");
        print_attachment(&link);
        if (effects & AX_PLACEMENT_CHANGED) printf(" placement");
        if (effects & AX_SHAPE_CHANGED) printf(" shape");
        if (effects & AX_OWNER_CHANGED) printf(" owner");
        if (effects & AX_ORIGIN_CHANGED) printf(" origin");
        if (effects & AX_RADIUS_MASKED) printf(" masked");
        AxSpan def;
        if (ax_design_definition(scene,o.definition,&def) == AX_OK) print_dimensions(&def,&o);
        printf(" translation");
        print_point(o.pose.translation);
        if (strcmp(action,"proposal") || (effects & AX_PLACEMENT_CHANGED)) {
            printf(" axes");
            print_point(o.pose.x);
            print_point(o.pose.y);
            print_point(o.pose.z);
        }
    }
    putchar('\n');
    return NULL;
}

static const char *design_observe(Session *s, AxScene scene, int n, char **a)
{
    if (s->serial == UINT64_MAX) return "handle_limit";
    AxScenePick hit = {0};
    Shot *shot = NULL;
    AxReference ref;
    int rc = ax_scene_reference(scene,&ref);
    if (rc != AX_OK) return core_error(rc);
    int image = !strcmp(a[0],"image-pick");
    double x_image = 0, y_image = 0;
    if (image) {
        if (n != 3) return "syntax";
        if (!ref.image) return core_error(AX_NO_CAMERA);
        if (!number(a[1],&x_image) || !number(a[2],&y_image) ||
            x_image < 0 || x_image > ref.width || y_image < 0 || y_image > ref.height)
            return "invalid_pixel";
        if (!ax_pick_image(scene,x_image,y_image,&hit)) return "miss";
    } else if (!strcmp(a[0],"pick")) {
        if (n != 3 && n != 4) return "syntax";
        shot = scene.edit ? s->edit_views : s->design_views;
        if (n == 4) {
            uint64_t id;
            if (!integer(a[3],&id)) return "invalid_view";
            while (shot && shot->id != id) shot = shot->next;
        }
        if (!shot) return "view_required";
        unsigned x,y;
        if (!bounded(a[1],0,shot->camera.size-1,&x) ||
            !bounded(a[2],0,shot->camera.size-1,&y)) return "invalid_pixel";
        if (!ax_pick_scene(shot->map,scene,x,y,&hit)) return "miss";
    } else {
        uint64_t id;
        double u,v;
        if (n != 4 || !integer(a[1],&id) || !number(a[2],&u) || !number(a[3],&v))
            return "syntax";
        rc = ax_locate(scene,id,u,v,&hit.location);
        if (rc == AX_OK) rc = ax_world_point(scene,hit.location,&hit.position);
        if (rc != AX_OK) return core_error(rc);
    }
    AxLocation at = hit.location;
    AxOccurrence owner;
    AxSpan def;
    AxAttachment link;
    rc = ax_occurrence_at(scene,at,&owner);
    if (rc == AX_OK) rc = ax_design_attachment(scene,owner.id,&link);
    if (rc == AX_OK) rc = ax_design_definition(scene,at.definition,&def);
    if (rc != AX_OK) return core_error(rc);
    s->observations[s->serial % HANDLES] = (Observation){.location=at,.view=shot ? shot->id : 0};
    ++s->serial;
    printf("ok design %s @%" PRIu64 " occurrence %" PRIu64 " definition %" PRIu64
           " u %.17g v %.17g xyz",a[0],s->serial,at.occurrence,at.definition,at.u,at.v);
    print_point(hit.position);
    if (shot) printf(" view %" PRIu64 " %s gap_px %.12g seed_uv %.17g %.17g seed_gap_px %.12g visibility sampled",
                     shot->id,hit.refined ? "refined" : "approximate",hit.gap_px,
                     hit.seed_u,hit.seed_v,hit.seed_gap_px);
    if (image) printf(" source_xy %.17g %.17g %s pick_gap_px %.12g seed_uv %.17g %.17g"
                      " seed_gap_px %.12g model_visibility sampled",
                      x_image,y_image,hit.refined ? "refined" : "approximate",hit.gap_px,
                      hit.seed_u,hit.seed_v,hit.seed_gap_px);
    print_attachment(&link);
    print_dimensions(&def,&owner);
    AxPixel pixel;
    if (ref.image && ax_project(&ref,hit.position,&pixel) == AX_OK) {
        printf(" image %" PRIu64,ref.image);
        print_pixel(&ref,pixel,"pixel");
        printf(" image_visibility unknown");
    }
    if (scene.edit) printf(" preview read_only");
    else {
        printf(" control orient %s",link.parent ? "detach" : "move pose attach");
        if (ref.guide && (def.cylinder.mode || link.parent)) printf(" fits fit-radius fit-height");
        if (def.cylinder.mode) {
            printf(" shared-radius shared-height local-radius");
            if (owner.has_radius) printf(" inherit-radius");
        }
    }
    putchar('\n');
    return NULL;
}

static const char *design_add(Session *s, int n, char **a)
{
    AxOccurrence o = {.pose=ax_identity_pose()};
    int current = !strcmp(a[0],"add"), args = current ? 2 : 3;
    if ((n != args && n != args+3) || !integer(a[1],&o.id) ||
        (n > args && !xyz(a+args,&o.pose.translation))) return "syntax";
    AxSpan loaded;
    const AxSpan *span = NULL;
    if (current) {
        if (!s->span.id) return "span_required";
        span = &s->span;
    } else if (!strcmp(a[0],"import")) {
        FILE *f = fopen(a[2],"rb");
        if (!f) return "open_failed";
        int ok = ax_load(f,&loaded);
        if (fclose(f) != 0 || !ok) return "load_failed";
        span = &loaded;
    } else if (!integer(a[2],&o.definition)) return "invalid_id";
    if (span) o.definition = span->id;
    int rc = ax_design_add(s->design,span,o,&s->edit);
    if (rc == AX_CONFLICT) return "duplicate_id use reuse for an existing definition";
    return rc == AX_OK ? NULL : core_error(rc);
}

/* Compare the same material address through a single calibration. Only
   an observation of the current accepted state or its preview can enter. */
static const char *design_projection(const Session *s, AxLocation at, const char *token)
{
    AxScene accepted = {s->design,NULL}, preview = {s->design,s->edit};
    AxDesignInfo before, after;
    AxReference ref;
    int rc = ax_design_info(accepted,&before);
    if (rc == AX_OK) rc = ax_design_info(preview,&after);
    if (rc == AX_OK) rc = ax_scene_reference(preview,&ref);
    if (rc != AX_OK) return core_error(rc);
    if (at.state != before.state && at.state != after.state) return core_error(AX_STALE);
    AxPixel pixels[2];
    int first = 0;
    for (int i = 0; i <= (s->edit != NULL); ++i) {
        AxScene scene = i ? preview : accepted;
        AxLocation location;
        AxPoint world;
        rc = ax_locate(scene,at.occurrence,at.u,at.v,&location);
        if (!i && rc == AX_INVALID && at.state != before.state) {
            first = 1; /* A newly added occurrence exists only in the preview. */
            continue;
        }
        if (rc == AX_OK) rc = ax_world_point(scene,location,&world);
        if (rc == AX_OK) rc = ax_project(&ref,world,&pixels[i]);
        if (rc != AX_OK) return core_error(rc);
    }
    printf("ok design project %s image %" PRIu64,token,ref.image);
    if (!first) print_pixel(&ref,pixels[0],"accepted");
    if (s->edit) print_pixel(&ref,pixels[1],"proposed");
    puts(" visibility unknown");
    return NULL;
}

static void clear_fits(Session *s)
{
    ax_fit_evidence_free(s->evidence);
    s->evidence = NULL;
    ax_free_fits(s->fits,s->fit_count);
    s->fits = NULL;
    s->fit_count = 0;
    s->selected_fit = 0;
}

static const char *offer_fits(Session *s, AxLocation at, const char *token)
{
    AxGuideFit *fits;
    size_t count;
    int rc = ax_design_fits(s->design,at,&fits,&count);
    if (rc != AX_OK) return core_error(rc);
    if (count > UINT64_MAX-s->fit_serial) {
        ax_free_fits(fits,count);
        return "proposal_limit";
    }
    AxFitEvidence *evidence = NULL;
    if (count) {
        rc = ax_fit_evidence_create(s->design,fits,count,&evidence);
        if (rc != AX_OK) {
            ax_free_fits(fits,count);
            return core_error(rc);
        }
    }
    clear_fits(s);
    s->evidence = evidence;
    s->fits = fits;
    s->fit_count = count;
    printf("ok design fits %s count %zu",token,count);
    for (size_t i = 0; i < count; ++i) {
        const AxGuideFit *fit = &fits[i];
        AxScene preview = {s->design,fit->edit};
        AxDesignInfo info;
        ax_design_info(preview,&info);
        size_t shapes = 0, placements = 0;
        for (size_t j = 0; j < info.occurrences; ++j) {
            AxOccurrence o;
            uint32_t effects;
            ax_design_occurrence(preview,j,&o,&effects);
            if (effects & AX_SHAPE_CHANGED) ++shapes;
            if (effects & AX_PLACEMENT_CHANGED) ++placements;
        }
        AxPixel start, hit;
        ax_fit_pixels(fit->edit,&start,&hit);
        printf(" fit %" PRIu64 " definition %" PRIu64 " shared-%s %.17g to %.17g"
               " pixel %.17g %.17g shapes %zu placements %zu",
               ++s->fit_serial,fit->owner.definition,
               fit->dimension == AX_SHARED_RADIUS ? "radius" : "height",
               fit->current,fit->proposed,hit.x,hit.y,shapes,placements);
    }
    puts(" visibility unknown");
    return NULL;
}

static void print_compatible(const Session *s)
{
    printf(" compatible %zu",ax_compatible_count(s->evidence));
    for (size_t i = 0; i < s->fit_count; ++i)
        if (ax_fit_compatible(s->evidence,i))
            printf(" %" PRIu64,s->fit_serial-s->fit_count+1+i);
    puts(" visibility unknown");
}

static const char *prediction_overlay(const char *path, const char *background,
                                      const AxReference *ref, const AxFitComparison *result,
                                      const AxPixel *pixels, size_t count, uint64_t first)
{
    FILE *f = fopen(path,"wbx");
    if (!f) return errno == EEXIST ? "file_exists" : "create_failed";
    FILE *source = background ? fopen(background,"rb") : NULL;
    int ok = (!background || source) &&
             ax_write_predictions(f,ref,result,pixels,count,first,source);
    if (source && fclose(source) != 0) ok = 0;
    if (fclose(f) != 0 || !ok) {
        remove(path);
        return "overlay_failed check source PNG and calibrated dimensions";
    }
    return NULL;
}

static const char *distinguish_fits(Session *s, int n, char **a)
{
    if (s->edit && !s->selected_fit) return "proposal_pending";
    if (!s->evidence) return "fits_required";
    const char *overlay = NULL, *background = NULL;
    for (int i = 0; i < n; ++i) {
        if (strcmp(a[i],"overlay")) continue;
        if (n-i != 2 && n-i != 3) return "syntax";
        overlay = a[i+1];
        if (n-i == 3) background = a[i+2];
        n = i;
        break;
    }
    size_t remaining = ax_compatible_count(s->evidence);
    if (remaining < 2) {
        printf("ok design distinguish %s",remaining ? "one_compatible_fit" : "no_compatible_fit");
        print_compatible(s);
        return NULL;
    }
    if (!n && s->serial == UINT64_MAX) return "handle_limit";
    AxLocation points[MAX_ARGS];
    for (int i = 0; i < n; ++i) {
        const Observation *h = handle(s,a[i]);
        if (!h || !h->location.state) return "unknown_handle";
        points[i] = h->location;
    }
    AxReference ref;
    int rc = ax_scene_reference((AxScene){s->design,NULL},&ref);
    if (rc != AX_OK) return core_error(rc);
    const AxPixel *pixels;
    AxFitComparison result;
    rc = ax_distinguish_remaining(s->evidence,n ? points : NULL,n,&result,&pixels);
    if (rc != AX_OK) return core_error(rc);
    AxLocation at = result.point;
    uint64_t first = s->fit_serial-s->fit_count+1;
    if (at.state && overlay) {
        const char *error = prediction_overlay(overlay,background,&ref,&result,pixels,s->fit_count,first);
        if (error) return error;
    }
    printf("ok design distinguish %s image %" PRIu64,n ? "supplied" : "sampled",ref.image);
    if (!at.state) {
        puts(" no_common_projection");
    } else {
        if (n) printf(" point %s",a[result.candidate]);
        else {
            s->observations[s->serial % HANDLES] = (Observation){.location=at};
            printf(" point @%" PRIu64,++s->serial);
        }
        printf(" occurrence %" PRIu64 " definition %" PRIu64 " u %.17g v %.17g"
               " min_px %.17g max_px %.17g closest %" PRIu64 " %" PRIu64,
               at.occurrence,at.definition,at.u,at.v,result.min_px,result.max_px,
               first+result.closest[0],first+result.closest[1]);
        if (overlay) printf(" overlay %s fits %zu",overlay,remaining);
        else for (size_t i = 0; i < s->fit_count; ++i)
            if (ax_fit_compatible(s->evidence,i))
                printf(" fit %" PRIu64 " pixel %.17g %.17g",first+i,pixels[i].x,pixels[i].y);
        puts(" visibility unknown");
    }
    return NULL;
}

/* Evidence belongs to the prepared list, independently of any preview. */
static const char *match_mark(Session *s, int n, char **a)
{
    if (s->edit && !s->selected_fit) return "proposal_pending";
    if (!s->evidence) return "fits_required";
    const Observation *h = handle(s,a[1]);
    if (!h || !h->location.state) return "unknown_handle";
    AxLocation at = h->location;
    int rc;
    if (!strcmp(a[0],"unmatch")) {
        rc = ax_remove_fit_mark(s->evidence,at);
        if (rc != AX_OK) return rc == AX_INCOMPLETE ? "unknown_mark" : core_error(rc);
        printf("ok design unmatch %s",a[1]);
    } else if (!strcmp(a[0],"rebind-match")) {
        const Observation *to = handle(s,a[2]);
        if (!to || !to->location.state) return "unknown_handle";
        rc = ax_rebind_fit_mark(s->evidence,at,to->location,NULL);
        if (rc == AX_INCOMPLETE) return "unknown_mark";
        if (rc == AX_OCCUPIED) return "point_already_marked";
        if (rc != AX_OK) return core_error(rc);
        printf("ok design rebind-match %s %s",a[1],a[2]);
    } else if (n == 3) {
        double tol;
        if (!number(a[2],&tol) || tol < 0) return "invalid_tolerance";
        rc = ax_fit_tolerance(s->evidence,at,tol);
        if (rc != AX_OK) return rc == AX_INCOMPLETE ? "unknown_mark" : core_error(rc);
        printf("ok design match %s tolerance_px %.17g",a[1],tol);
    } else {
        AxReference ref;
        rc = ax_scene_reference((AxScene){s->design,NULL},&ref);
        if (rc != AX_OK) return core_error(rc);
        double x,y,tol;
        if (!number(a[2],&x) || !number(a[3],&y) ||
            x < 0 || x > ref.width || y < 0 || y > ref.height) return "invalid_pixel";
        if (!number(a[4],&tol) || tol < 0) return "invalid_tolerance";
        double *gaps = calloc(s->fit_count,sizeof *gaps);
        if (!gaps) return core_error(AX_MEMORY);
        rc = ax_match_fits(s->evidence,at,x,y,tol,gaps);
        if (rc != AX_OK) {
            free(gaps);
            return core_error(rc);
        }
        printf("ok design match %s image %" PRIu64 " source_xy %.17g %.17g tolerance_px %.17g",
               a[1],ref.image,x,y,tol);
        size_t matches = 0;
        for (size_t i = 0; i < s->fit_count; ++i) {
            if (gaps[i] <= tol) ++matches;
            printf(" fit %" PRIu64,s->fit_serial-s->fit_count+1+i);
            if (!isfinite(gaps[i])) printf(" no_projection");
            else printf(" gap_px %.17g %s",gaps[i],gaps[i] <= tol ? "within" : "outside");
        }
        free(gaps);
        printf(" matches %zu",matches);
    }
    print_compatible(s);
    return NULL;
}

static const char *use_fit(Session *s, const char *token)
{
    if (s->edit && !s->selected_fit) return "proposal_pending";
    uint64_t id;
    if (!integer(token,&id) || id > s->fit_serial || s->fit_serial-id >= s->fit_count)
        return "unknown_fit";
    if (s->selected_fit != id) {
        clear_views(s->edit_views);
        s->edit_views = NULL;
        s->selected_fit = id;
        s->edit = s->fits[s->fit_count-1-(s->fit_serial-id)].edit;
    }
    return design_info((AxScene){s->design,s->edit},"proposal");
}

static const char *design_control(Session *s, int n, char **a)
{
    if (n < 2) return "syntax";
    const Observation *h = handle(s,a[1]);
    if (!h || !h->location.state) return "unknown_handle";
    AxLocation at = h->location;
    const char *cmd = a[0];
    int rc;
    if (!strcmp(cmd,"project") && n == 2) return design_projection(s,at,a[1]);
    if ((!strcmp(cmd,"normal") && n == 2) ||
        ((!strcmp(cmd,"radius-response") || !strcmp(cmd,"height-response")) && n == 3)) {
        AxScene scene = {s->design,NULL};
        AxDesignInfo info;
        rc = ax_design_info(scene,&info);
        if (rc != AX_OK) return core_error(rc);
        if (info.state != at.state) scene.edit = s->edit;
        if (n == 2) {
            AxPoint normal;
            rc = ax_world_normal(scene,at,&normal);
            if (rc != AX_OK) return core_error(rc);
            printf("ok design normal %s xyz",a[1]);
            print_point(normal);
        } else {
            const Observation *owner = handle(s,a[2]);
            if (!owner || !owner->location.state) return "unknown_handle";
            AxCylinderResponse response;
            AxSpan def;
            rc = ax_world_cylinder_response(scene,at,owner->location,&response);
            if (rc == AX_OK) rc = ax_design_definition(scene,owner->location.definition,&def);
            if (rc != AX_OK) return core_error(rc);
            int height = !strcmp(cmd,"height-response");
            printf("ok design %s %s definition %" PRIu64 " shared-%s %.17g per_mm",
                   cmd,a[1],def.id,height ? "height" : "radius",
                   height ? def.cylinder.height : def.forms[0].radius);
            print_point(height ? response.height : response.radius);
        }
        putchar('\n');
        return NULL;
    }
    if (s->edit) return "proposal_pending";
    double value;
    if (!strcmp(cmd,"fits") && n == 2) return offer_fits(s,at,a[1]);
    if ((!strcmp(cmd,"fit-radius") || !strcmp(cmd,"fit-height")) && (n == 2 || n == 3)) {
        const Observation *owner = n == 3 ? handle(s,a[2]) : h;
        if (!owner || !owner->location.state) return "unknown_handle";
        rc = !strcmp(cmd,"fit-height") ?
             ax_design_fit_height(s->design,at,owner->location,&s->edit) :
             ax_design_fit_radius(s->design,at,owner->location,&s->edit);
    } else if (!strcmp(cmd,"attach") && n == 3) {
        const Observation *parent = handle(s,a[2]);
        if (!parent || !parent->location.state) return "unknown_handle";
        rc = ax_design_attach(s->design,at,parent->location,&s->edit);
    } else if (!strcmp(cmd,"detach") && n == 2) {
        rc = ax_design_detach(s->design,at,&s->edit);
    } else if (!strcmp(cmd,"orient") && n == 11) {
        AxPoint x,y,z;
        if (!xyz(a+2,&x) || !xyz(a+5,&y) || !xyz(a+8,&z)) return "invalid_pose";
        rc = ax_design_orient(s->design,at,x,y,z,&s->edit);
    } else if (!strcmp(cmd,"move") && n == 5) {
        AxPoint target;
        if (!xyz(a+2,&target)) return "invalid_position";
        rc = ax_design_move(s->design,at,target,&s->edit);
    } else if (!strcmp(cmd,"pose") && n == 14) {
        AxPose pose;
        if (!xyz(a+2,&pose.translation) || !xyz(a+5,&pose.x) ||
            !xyz(a+8,&pose.y) || !xyz(a+11,&pose.z)) return "invalid_pose";
        rc = ax_design_pose(s->design,at,pose,&s->edit);
    } else if (!strcmp(cmd,"inherit-radius") && n == 2) {
        rc = ax_inherit_radius(s->design,at,&s->edit);
    } else if (!strcmp(cmd,"local-radius") && (n == 3 || n == 6) && number(a[2],&value)) {
        AxOrigin origin = {0};
        if (n == 6) {
            while (origin.kind <= AX_ASSUMPTION && strcmp(a[4],origins[origin.kind]))
                ++origin.kind;
            if (strcmp(a[3],"from") || origin.kind > AX_ASSUMPTION ||
                !integer(a[5],&origin.source)) return "invalid_origin";
        }
        rc = ax_local_radius(s->design,at,value,origin,&s->edit);
    } else if (!strcmp(cmd,"shared-radius") && n == 3 && number(a[2],&value)) {
        rc = ax_shared_radius(s->design,at,value,&s->edit);
    } else if (!strcmp(cmd,"shared-height") && n == 3 && number(a[2],&value)) {
        rc = ax_shared_height(s->design,at,value,&s->edit);
    } else return "syntax";
    if (rc != AX_OK) return core_error(rc);
    return design_info((AxScene){s->design,s->edit},"proposal");
}

static const char *design_command(Session *s, int n, char **a)
{
    if (!n) return "syntax";
    const char *cmd = a[0];
    if (!strcmp(cmd,"new") || !strcmp(cmd,"load")) {
        if (n != 2) return "syntax";
        if (s->design) return "design_exists";
        if (!strcmp(cmd,"new")) {
            uint64_t id;
            if (!integer(a[1],&id)) return "invalid_id";
            int rc = ax_design_create(id,&s->design);
            if (rc != AX_OK) return core_error(rc);
        } else {
            FILE *f = fopen(a[1],"rb");
            if (!f) return "open_failed";
            AxDesign *loaded = NULL;
            int ok = ax_design_load(f,&loaded);
            if (fclose(f) != 0 || !ok) {
                ax_design_free(loaded);
                return "load_failed";
            }
            s->design = loaded;
        }
        return design_info((AxScene){s->design,NULL},cmd);
    }
    if (!s->design) return "design_required";
    AxScene scene = {s->design,NULL};
    if (!strcmp(cmd,"inspect")) {
        if (!s->edit) return "no_proposal";
        if (--n == 0) return "syntax";
        cmd = *++a;
        scene.edit = s->edit;
    }
    if (!strcmp(cmd,"info") && n == 1) return design_info(scene,scene.edit ? "preview" : "info");
    if (!strcmp(cmd,"pick") || !strcmp(cmd,"image-pick") || !strcmp(cmd,"point"))
        return design_observe(s,scene,n,a);
    if (!strcmp(cmd,"camera") && n == 1) {
        AxReference ref;
        int rc = ax_scene_reference(scene,&ref);
        if (rc != AX_OK) return core_error(rc);
        if (!ref.image) return core_error(AX_NO_CAMERA);
        printf("ok design camera %" PRIu64 " %" PRIu32 " %" PRIu32,ref.image,ref.width,ref.height);
        for (int i = 0; i < 12; ++i) printf(" %.17g",ref.q[i/4][i%4]);
        putchar('\n');
        return NULL;
    }
    if (scene.edit) return "inspection_required";
    if (!strcmp(cmd,"distinguish")) return distinguish_fits(s,n-1,a+1);
    if ((!strcmp(cmd,"match") && (n == 3 || n == 5)) || (!strcmp(cmd,"unmatch") && n == 2) ||
        (!strcmp(cmd,"rebind-match") && n == 3)) return match_mark(s,n,a);
    if (!strcmp(cmd,"use-fit") && n == 2) return use_fit(s,a[1]);
    if (!strcmp(cmd,"camera") || !strcmp(cmd,"guide")) {
        if (s->edit) return "proposal_pending";
        AxReference ref;
        int rc = ax_scene_reference(scene,&ref);
        if (rc != AX_OK) return core_error(rc);
        const char *error = parse_reference(&ref,0,n,a);
        if (error) return error;
        rc = ax_design_reference(s->design,ref,&s->edit);
        if (rc != AX_OK) return core_error(rc);
        return design_info((AxScene){s->design,s->edit},"proposal");
    }
    if (!strcmp(cmd,"view") || !strcmp(cmd,"preview") || !strcmp(cmd,"save") || !strcmp(cmd,"compare"))
        return output(s,n,a,1);
    if (!strcmp(cmd,"accept") || !strcmp(cmd,"discard")) {
        if (n != 1) return "syntax";
        if (!s->edit) return "no_proposal";
        if (!strcmp(cmd,"accept")) {
            int rc = ax_design_accept(s->design,s->edit);
            if (rc != AX_OK) return core_error(rc);
            clear_views(s->design_views);
            s->design_views = NULL;
        }
        clear_views(s->edit_views);
        s->edit_views = NULL;
        if (!s->selected_fit) ax_edit_free(s->edit);
        s->edit = NULL;
        clear_fits(s);
        AxDesignInfo info;
        int rc = ax_design_info(scene,&info);
        if (rc != AX_OK) return core_error(rc);
        printf("ok design %s revision %" PRIu64 "\n",cmd,info.revision);
        return NULL;
    }
    if (!strcmp(cmd,"add") || !strcmp(cmd,"reuse") || !strcmp(cmd,"import")) {
        if (s->edit) return "proposal_pending";
        const char *error = design_add(s,n,a);
        return error ? error : design_info((AxScene){s->design,s->edit},"proposal");
    }
    return design_control(s,n,a);
}

static int inspection(const char *cmd)
{
    return !strcmp(cmd, "section") || !strcmp(cmd, "point") || !strcmp(cmd, "pick") ||
           !strcmp(cmd, "sample") || !strcmp(cmd, "active");
}

static const char *command(Session *s, int n, char **a)
{
    const char *cmd = a[0];
    if (!strcmp(cmd, "design")) return design_command(s,n-1,a+1);
    if (!strcmp(cmd, "help")) {
        if (n != 1) return "syntax";
        puts(help);
        return NULL;
    }
    if (!strcmp(cmd, "line") || !strcmp(cmd, "arc") || !strcmp(cmd, "cubic") || !strcmp(cmd, "snapshot"))
        return define(s, n, a);
    if (!strcmp(cmd, "begin") || s->draft.id) return contribute(s, n, a);
    if (!strcmp(cmd, "span") || !strcmp(cmd, "load") ||
        (!s->span.id && !strcmp(cmd, "cylinder"))) return start(s, n, a);
    if (!strcmp(cmd, "accept") || !strcmp(cmd, "discard") || !strcmp(cmd, "use"))
        return decide(s, n, a);
    if (!strcmp(cmd, "preview")) return output(s, n, a, 0);
    if (!strcmp(cmd, "alternatives")) {
        if (n != 1) return "syntax";
        printf("ok alternatives");
        for (Choice *c = s->choices; c; c = c->next) printf(" %" PRIu64, c->id);
        putchar('\n');
        return NULL;
    }
    if (!strcmp(cmd, "inspect")) {
        uint64_t id;
        if (n < 3 || !integer(a[1], &id)) return "syntax";
        Choice *c = s->choices;
        while (c && c->id != id) c = c->next;
        if (!c) return "unknown_proposal";
        if (!strcmp(a[2], "info") && n == 3) {
            printf("ok proposal %" PRIu64, id);
            describe(&c->proposal.after);
            putchar('\n');
            return NULL;
        }
        if (!inspection(a[2])) return "inspection_required";
        return observe(s, c, n-2, a+2);
    }
    if (!strcmp(cmd, "normal")) return normal(s, n, a);
    if (!s->span.id) return "span_required";
    if (inspection(cmd)) return observe(s, NULL, n, a);
    if (!strcmp(cmd, "adopt")) return adopt(s, n, a);
    if (!strcmp(cmd, "project")) return project(s, n, a);
    if (!strcmp(cmd, "radius-response") || !strcmp(cmd, "fit-radius"))
        return radius_control(s, n, a);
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
        !strcmp(cmd, "complete") || !strcmp(cmd, "radius") ||
        !strcmp(cmd, "cylinder") || !strcmp(cmd, "height") || !strcmp(cmd, "cylinder-mode") ||
        !strcmp(cmd, "boundaries") || !strcmp(cmd, "release")) return propose(s, n, a);
    if (!strcmp(cmd, "compare") || !strcmp(cmd, "save") || !strcmp(cmd, "obj") ||
        !strcmp(cmd, "view")) return output(s, n, a, 0);
    if (!strcmp(cmd, "info")) {
        if (n != 1) return "syntax";
        const AxSpan *b = &s->span;
        printf("ok info mm id %" PRIu64 " revision %" PRIu64 " sides %s",
               b->id, b->revision, b->lock_sides ? "locked" : "free");
        describe(b);
        printf(" pending %d\n", (s->choices != NULL));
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
    clear_views(s.design_views);
    clear_views(s.edit_views);
    if (!s.selected_fit) ax_edit_free(s.edit);
    clear_fits(&s);
    ax_design_free(s.design);
    clear_views(s.views);
    while (s.choices) drop_choice(&s.choices);
    return failed || fflush(stdout) != 0 || ferror(stdout);
}

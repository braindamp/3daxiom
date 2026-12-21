#include "document.h"
#include "design.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const char header[] = "3daxiom 9 mm";
static const char *const modes[] = {"none", "keep", "move", "guide"};

static int write_curve(FILE *file, const char *label, const AxCurve *curve)
{
    for (int i = 0; i < 4; ++i) {
        const AxPoint *p = &curve->p[i];
        if (fprintf(file, "%s%d %.17g %.17g %.17g\n", label, i,
                    p->x, p->y, p->z) < 0)
            return 0;
    }
    return 1;
}

static int write_vector(FILE *file, const char *label, AxPoint p)
{
    return fprintf(file, "%s %.17g %.17g %.17g\n", label, p.x, p.y, p.z) >= 0;
}

static int write_boundary(FILE *file, const char *label, AxCurve c, AxForm f)
{
    if (fprintf(file, "%s %" PRIu32 "\n", label, f.kind) < 0) return 0;
    if (f.kind == AX_CUBIC) return write_curve(file, label, &c);
    if (f.kind == AX_LINE)
        return write_vector(file, "start", c.p[0]) && write_vector(file, "end", c.p[3]);
    return write_vector(file, "centre", f.centre) &&
           write_vector(file, "normal", f.normal) &&
           write_vector(file, "start", f.start) &&
           fprintf(file, "radius %.17g\nturns %.17g\n", f.radius, f.turns) >= 0;
}

static int write_bend(FILE *file, AxBend b)
{
    if (fprintf(file, "bend %.17g\n", b.turns) < 0) return 0;
    return !b.turns || (write_vector(file, "cosine", b.cosine) &&
                        write_vector(file, "sine", b.sine));
}

static int write_point(FILE *file, const AxPointDecision *p)
{
    if (fprintf(file, "point %s\n", modes[p->mode]) < 0) return 0;
    if (p->mode != AX_NONE &&
        fprintf(file, "u %.17g %.17g %.17g\nv %.17g %.17g %.17g\n"
                      "xyz %.17g %.17g %.17g\norigin %" PRIu32 "\nsource %" PRIu64
                      "\ncompletion %" PRIu32 "\n",
                p->u.left, p->u.station, p->u.right,
                p->response.left, p->v, p->response.right,
                p->value.x, p->value.y, p->value.z, p->origin.kind, p->origin.source,
                p->response.rule) < 0) return 0;
    if (p->mode == AX_ON_GUIDE &&
        fprintf(file, "direction %.17g %.17g %.17g\n",
                p->direction.x, p->direction.y, p->direction.z) < 0) return 0;
    return 1;
}

static int write_reference(FILE *file, const AxReference *r)
{
    if (fprintf(file, "image %" PRIu64 "\n", r->image) < 0) return 0;
    if (r->image) {
        if (fprintf(file, "width %" PRIu32 "\nheight %" PRIu32 "\n", r->width, r->height) < 0)
            return 0;
        for (int i = 0; i < 3; ++i)
            if (fprintf(file, "row %.17g %.17g %.17g\nbias %.17g\n",
                        r->q[i][0], r->q[i][1], r->q[i][2], r->q[i][3]) < 0) return 0;
        if (fprintf(file, "guide %" PRIu64 "\n", r->guide) < 0) return 0;
        if (r->guide && fprintf(file, "x0 %.17g\ny0 %.17g\nx1 %.17g\ny1 %.17g\n",
                                r->x0, r->y0, r->x1, r->y1) < 0) return 0;
    }
    return 1;
}

static int write_span(FILE *file, const AxSpan *span)
{
    if (!file || !span || ax_is_preview(span) || ax_validate(span) != AX_OK)
        return 0;
    if (fprintf(file, "%s\nid %" PRIu64 "\nrevision %" PRIu64 "\n",
                header, span->id, span->revision) < 0 ||
        fprintf(file, "cylinder %" PRIu32 "\n", span->cylinder.mode) < 0 ||
        !write_boundary(file, "a", span->a, span->forms[0])) return 0;
    if (span->cylinder.mode) {
        if (fprintf(file, "height %.17g\nperiodic %" PRIu32 "\n",
                    span->cylinder.height, span->cylinder.periodic) < 0) return 0;
    } else if (!write_boundary(file, "b", span->b, span->forms[1])) return 0;
    if (fprintf(file, "lock_sides %" PRIu32 "\nmode %s\n",
                span->lock_sides, modes[span->mode]) < 0)
        return 0;
    if (span->mode != AX_NONE) {
        const AxRegion *r = &span->region;
        if (fprintf(file, "region %.17g %.17g %.17g\n",
                    r->left, r->station, r->right) < 0 ||
            !write_curve(file, "value", &span->value))
            return 0;
    }
    if (span->mode == AX_MOVE &&
        (!write_bend(file, span->frozen[0]) || !write_bend(file, span->frozen[1]))) return 0;
    for (int i = 0; i < AX_POINTS; ++i)
        if (!write_point(file, span->points+i)) return 0;
    if (!write_reference(file,&span->reference)) return 0;
    return fputs("end\n", file) >= 0;
}

int ax_save(FILE *file, const AxSpan *span)
{
    return write_span(file, span) && fflush(file) == 0 && !ferror(file);
}

/* Each embedded span has a bounded record count and line length. Require
   LF or CRLF even on the last record. Reject embedded NULs and controls. */
typedef char Line[128];

static int read_line(FILE *file, Line line)
{
    size_t n = 0;
    for (;;) {
        int c = fgetc(file);
        if (c == '\r') {
            if (fgetc(file) != '\n')
                return 0;
            c = '\n';
        }
        if (c == '\n') {
            line[n] = '\0';
            return 1;
        }
        if (c < ' ' || c > '~' || n == sizeof(Line) - 1)
            return 0;
        line[n++] = (char)c;
    }
}

static int read_number(FILE *file, const char *prefix, uint64_t *out)
{
    Line line;
    size_t n = strlen(prefix);
    if (!read_line(file, line) || strncmp(line, prefix, n) || !line[n])
        return 0;
    uint64_t value = 0;
    for (const char *p = line + n; *p; ++p) {
        if (*p < '0' || *p > '9')
            return 0;
        unsigned digit = (unsigned)(*p - '0');
        if (value > (UINT64_MAX - digit) / 10)
            return 0;
        value = value * 10 + digit;
    }
    *out = value;
    return 1;
}

static int read_values(FILE *file, const char *prefix,
                       double *x, double *y, double *z)
{
    Line line;
    size_t n = strlen(prefix);
    if (!read_line(file, line) || strncmp(line, prefix, n))
        return 0;
    double *values[] = {x, y, z};
    char *start = line + n;
    int count = y ? 3 : 1;
    for (int i = 0; i < count; ++i) {
        /* Restrict strtod to decimal tokens with exactly one separator. */
        size_t length = strspn(start, "0123456789.eE+-");
        if (!length || start[length] != (i == count - 1 ? '\0' : ' '))
            return 0;
        char *end;
        errno = 0;
        double value = strtod(start, &end);
        /* ERANGE is also possible for representable subnormals. */
        if (end != start + length || !isfinite(value) ||
            (errno == ERANGE && value == 0.0))
            return 0;
        *values[i] = value;
        start = end + 1;
    }
    return 1;
}

static int read_curve(FILE *file, const char *label, AxCurve *curve)
{
    for (int i = 0; i < 4; ++i) {
        char prefix[16];
        snprintf(prefix, sizeof prefix, "%s%d ", label, i);
        AxPoint *p = &curve->p[i];
        if (!read_values(file, prefix, &p->x, &p->y, &p->z))
            return 0;
    }
    return 1;
}

static int read_vector(FILE *file, const char *prefix, AxPoint *p)
{
    return read_values(file, prefix, &p->x, &p->y, &p->z);
}

static int read_boundary(FILE *file, const char *label, int tagged, AxCurve *c, AxForm *f)
{
    uint64_t kind = AX_CUBIC;
    if (tagged && (!read_number(file, label[0] == 'a' ? "a " : "b ", &kind) ||
                   kind > AX_ARC)) return 0;
    f->kind = (uint32_t)kind;
    if (kind == AX_CUBIC) return read_curve(file, label, c);
    if (kind == AX_LINE) {
        AxPoint start, end;
        if (!read_vector(file, "start ", &start) || !read_vector(file, "end ", &end))
            return 0;
        *c = ax_line(start, end);
        return 1;
    }
    /* Validate the original frame in ax_restore. Renormalising it on
       each load would slowly change the material correspondence. */
    return read_vector(file, "centre ", &f->centre) &&
           read_vector(file, "normal ", &f->normal) &&
           read_vector(file, "start ", &f->start) &&
           read_values(file, "radius ", &f->radius, NULL, NULL) &&
           read_values(file, "turns ", &f->turns, NULL, NULL);
}

static int read_bend(FILE *file, AxBend *b)
{
    return read_values(file, "bend ", &b->turns, NULL, NULL) &&
           (!b->turns || (read_vector(file, "cosine ", &b->cosine) &&
                          read_vector(file, "sine ", &b->sine)));
}

static int read_mode(FILE *file, const char *prefix, uint32_t *mode)
{
    Line line;
    size_t n = strlen(prefix);
    if (!read_line(file, line) || strncmp(line, prefix, n)) return 0;
    for (uint32_t m = AX_NONE; m <= AX_ON_GUIDE; ++m)
        if (!strcmp(line+n, modes[m])) {
            *mode = m;
            return 1;
        }
    return 0;
}

static int read_point(FILE *file, AxPointDecision *p, int v2)
{
    uint64_t kind, completion;
    if (!read_mode(file, "point ", &p->mode)) return 0;
    if (p->mode == AX_NONE) return 1;
    p->response.right = 1;
    if (!read_values(file, "u ", &p->u.left, &p->u.station, &p->u.right) ||
        !(v2 ? read_values(file, "v ", &p->v, NULL, NULL)
             : read_values(file, "v ", &p->response.left, &p->v, &p->response.right)) ||
        !read_values(file, "xyz ", &p->value.x, &p->value.y, &p->value.z) ||
        !read_number(file, "origin ", &kind) || kind > UINT32_MAX ||
        !read_number(file, "source ", &p->origin.source) ||
        !read_number(file, "completion ", &completion) || completion > UINT32_MAX)
        return 0;
    p->origin.kind = (uint32_t)kind;
    if (v2 && completion != AX_EQUAL_INNER) return 0;
    p->response.rule = (uint32_t)completion;
    if (p->mode == AX_ON_GUIDE &&
        !read_values(file, "direction ", &p->direction.x, &p->direction.y, &p->direction.z))
        return 0;
    return 1;
}

static int read_reference(FILE *file, AxReference *r)
{
    if (!read_number(file, "image ", &r->image)) return 0;
    if (!r->image) return 1;
    uint64_t w, h;
    if (!read_number(file, "width ", &w) || w > UINT32_MAX ||
        !read_number(file, "height ", &h) || h > UINT32_MAX) return 0;
    r->width = (uint32_t)w;
    r->height = (uint32_t)h;
    for (int i = 0; i < 3; ++i) {
        double *q = r->q[i];
        if (!read_values(file, "row ", q, q+1, q+2) ||
            !read_values(file, "bias ", q+3, NULL, NULL)) return 0;
    }
    if (!read_number(file, "guide ", &r->guide)) return 0;
    return !r->guide || (read_values(file, "x0 ", &r->x0, NULL, NULL) &&
                         read_values(file, "y0 ", &r->y0, NULL, NULL) &&
                         read_values(file, "x1 ", &r->x1, NULL, NULL) &&
                         read_values(file, "y1 ", &r->y1, NULL, NULL));
}

static int read_span(FILE *file, AxSpan *out)
{
    AxSpan span = {0};
    Line line;
    uint64_t lock;
    if (!file || !out || !read_line(file, line)) return 0;
    int legacy = !strcmp(line, "3daxiom 1 mm");
    int v2 = !strcmp(line, "3daxiom 2 mm");
    int v3 = !strcmp(line, "3daxiom 3 mm");
    int v9 = !strcmp(line, header);
    int cylinders = v9 || !strcmp(line, "3daxiom 8 mm");
    int tagged = cylinders || !strcmp(line, "3daxiom 7 mm");
    int v6 = !strcmp(line, "3daxiom 6 mm");
    int v5 = !strcmp(line, "3daxiom 5 mm");
    if ((!legacy && !v2 && !v3 && !v5 && !v6 && !tagged && strcmp(line, "3daxiom 4 mm")) ||
        !read_number(file, "id ", &span.id) ||
        !read_number(file, "revision ", &span.revision)) return 0;
    if (cylinders) {
        uint64_t mode;
        if (!read_number(file, "cylinder ", &mode) || mode > AX_CYLINDER_REQUIRED) return 0;
        span.cylinder.mode = (uint32_t)mode;
    }
    if (!read_boundary(file, "a", tagged, &span.a, &span.forms[0])) return 0;
    if (span.cylinder.mode) {
        if (!read_values(file, "height ", &span.cylinder.height, NULL, NULL)) return 0;
        if (v9) {
            uint64_t periodic;
            if (!read_number(file, "periodic ", &periodic) || periodic > 1) return 0;
            span.cylinder.periodic = (uint32_t)periodic;
        }
    } else if (!read_boundary(file, "b", tagged, &span.b, &span.forms[1])) return 0;
    if (!read_number(file, "lock_sides ", &lock) || lock > 1 ||
        !read_mode(file, "mode ", &span.mode) || span.mode > AX_MOVE)
        return 0;
    span.lock_sides = (uint32_t)lock;
    if (span.mode != AX_NONE) {
        AxRegion *r = &span.region;
        if (!read_values(file, "region ", &r->left, &r->station, &r->right) ||
            !read_curve(file, "value", &span.value))
            return 0;
    }
    if (tagged && span.mode == AX_MOVE &&
        (!read_bend(file, &span.frozen[0]) || !read_bend(file, &span.frozen[1]))) return 0;
    /* A v1 curve cannot tell us whether it was authored through a point. */
    int count = legacy ? 0 : v2 || v3 ? 1 : AX_POINTS;
    for (int i = 0; i < count; ++i)
        if (!read_point(file, span.points+i, v2) ||
            (!tagged && !v6 && span.points[i].mode > AX_MOVE)) return 0;
    if ((tagged || v6 || v5) && !read_reference(file, &span.reference)) return 0;
    if (!read_line(file, line) || strcmp(line, "end") ||
        ax_restore(&span) != AX_OK)
        return 0;
    *out = span;
    return 1;
}

int ax_load(FILE *file, AxSpan *out)
{
    AxSpan span;
    if (!out || !read_span(file, &span) || fgetc(file) != EOF || ferror(file)) return 0;
    *out = span;
    return 1;
}

static const char design_header[] = "3daxiom design 3 mm";

static int write_occurrence(FILE *file, const AxOccurrence *o, const AxAttachment *link)
{
    if (fprintf(file, "occurrence %" PRIu64 "\ndefinition %" PRIu64 "\n",
                o->id, o->definition) < 0 ||
        !write_vector(file, "x", o->pose.x) || !write_vector(file, "y", o->pose.y) ||
        !write_vector(file, "z", o->pose.z) ||
        fprintf(file, "parent %" PRIu64 "\n", link->parent) < 0) return 0;
    if (link->parent) {
        if (fprintf(file, "u %.17g\nv %.17g\nparent_u %.17g\nparent_v %.17g\n",
                    link->u,link->v,link->parent_u,link->parent_v) < 0) return 0;
    } else if (!write_vector(file, "translation", o->pose.translation)) return 0;
    if (fprintf(file, "local_radius %" PRIu32 "\n", o->has_radius) < 0) return 0;
    return !o->has_radius ||
        fprintf(file, "radius %.17g\norigin %" PRIu32 "\nsource %" PRIu64 "\n",
                o->radius, o->origin.kind, o->origin.source) >= 0;
}

int ax_design_save(FILE *file, const AxDesign *d)
{
    if (!file || !d ||
        fprintf(file, "%s\nid %" PRIu64 "\nrevision %" PRIu64 "\ndefinitions %zu\n",
                design_header, d->info.id, d->info.revision, d->info.definitions) < 0)
        return 0;
    for (size_t i = 0; i < d->info.definitions; ++i)
        if (!write_span(file, &d->definitions[i])) return 0;
    if (fprintf(file, "occurrences %zu\n", d->info.occurrences) < 0) return 0;
    if (fprintf(file, "attachments %zu\n", d->info.attachments) < 0) return 0;
    for (size_t i = 0; i < d->info.occurrences; ++i) {
        AxAttachment link;
        const AxOccurrence *o = &d->occurrences[i];
        if (ax_design_attachment((AxScene){d,NULL},o->id,&link) != AX_OK ||
            !write_occurrence(file,o,&link)) return 0;
    }
    if (!write_reference(file,&d->reference)) return 0;
    return fputs("end design\n", file) >= 0 && fflush(file) == 0 && !ferror(file);
}

static int read_occurrence(FILE *file, AxOccurrence *o, AxAttachment *link, int v2)
{
    uint64_t present, kind;
    if (!read_number(file, "occurrence ", &o->id) ||
        !read_number(file, "definition ", &o->definition) ||
        !read_vector(file, "x ", &o->pose.x) || !read_vector(file, "y ", &o->pose.y) ||
        !read_vector(file, "z ", &o->pose.z) ||
        (v2 && !read_number(file, "parent ", &link->parent))) return 0;
    if (link->parent) {
        link->child = o->id;
        if (!read_values(file,"u ",&link->u,NULL,NULL) ||
            !read_values(file,"v ",&link->v,NULL,NULL) ||
            !read_values(file,"parent_u ",&link->parent_u,NULL,NULL) ||
            !read_values(file,"parent_v ",&link->parent_v,NULL,NULL)) return 0;
    } else if (!read_vector(file, "translation ", &o->pose.translation)) return 0;
    if (!read_number(file, "local_radius ", &present) || present > 1) return 0;
    if (!present) return 1;
    if (!read_values(file, "radius ", &o->radius, NULL, NULL) ||
        !read_number(file, "origin ", &kind) || kind > AX_ASSUMPTION ||
        !read_number(file, "source ", &o->origin.source)) return 0;
    o->has_radius = 1;
    o->origin.kind = (uint32_t)kind;
    return 1;
}

int ax_design_load(FILE *file, AxDesign **out)
{
    Line line;
    uint64_t count;
    if (!file || !out || !read_line(file, line)) return 0;
    int v3 = !strcmp(line,design_header);
    int v2 = v3 || !strcmp(line,"3daxiom design 2 mm");
    if (!v2 && strcmp(line,"3daxiom design 1 mm")) return 0;
    AxDesign *d = calloc(1, sizeof *d);
    if (!d) return 0;
    if (!read_number(file, "id ", &d->info.id) ||
        !read_number(file, "revision ", &d->info.revision) ||
        !read_number(file, "definitions ", &count) || count > SIZE_MAX / sizeof(AxSpan))
        goto fail;
    d->info.definitions = (size_t)count;
    if (count && !(d->definitions = calloc((size_t)count, sizeof(AxSpan)))) goto fail;
    for (size_t i = 0; i < d->info.definitions; ++i)
        if (!read_span(file, &d->definitions[i])) goto fail;
    if (!read_number(file, "occurrences ", &count) || count > SIZE_MAX / sizeof(AxOccurrence))
        goto fail;
    d->info.occurrences = (size_t)count;
    if (count && !(d->occurrences = calloc((size_t)count, sizeof(AxOccurrence)))) goto fail;
    if (v2) {
        if (!read_number(file,"attachments ",&count) || count > d->info.occurrences) goto fail;
        d->info.attachments = (size_t)count;
        if (count && !(d->joins = calloc((size_t)count,sizeof *d->joins))) goto fail;
    }
    size_t used = 0;
    for (size_t i = 0; i < d->info.occurrences; ++i) {
        AxAttachment link = {0};
        if (!read_occurrence(file,&d->occurrences[i],&link,v2)) goto fail;
        if (link.parent) {
            if (used == d->info.attachments) goto fail;
            d->joins[used++] = link;
        }
    }
    if (used != d->info.attachments) goto fail;
    if (v3 && !read_reference(file,&d->reference)) goto fail;
    if (!read_line(file, line) || strcmp(line, "end design") ||
        fgetc(file) != EOF || ferror(file) || ax_design_restore(d) != AX_OK) goto fail;
    *out = d;
    return 1;
fail:
    ax_design_free(d);
    return 0;
}

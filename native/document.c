#include "document.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const char header[] = "3daxiom 6 mm";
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

int ax_save(FILE *file, const AxSpan *span)
{
    if (!file || !span || ax_is_preview(span) || ax_validate(span) != AX_OK)
        return 0;
    if (fprintf(file, "%s\nid %" PRIu64 "\nrevision %" PRIu64 "\n",
                header, span->id, span->revision) < 0 ||
        !write_curve(file, "a", &span->a) ||
        !write_curve(file, "b", &span->b) ||
        fprintf(file, "lock_sides %" PRIu32 "\nmode %s\n",
                span->lock_sides, modes[span->mode]) < 0)
        return 0;
    if (span->mode != AX_NONE) {
        const AxRegion *r = &span->region;
        if (fprintf(file, "region %.17g %.17g %.17g\n",
                    r->left, r->station, r->right) < 0 ||
            !write_curve(file, "value", &span->value))
            return 0;
    }
    for (int i = 0; i < AX_POINTS; ++i)
        if (!write_point(file, span->points+i)) return 0;
    const AxReference *r = &span->reference;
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
    return fputs("end\n", file) >= 0 && fflush(file) == 0 && !ferror(file);
}

/* The fixed record count and line limit bound the entire read. Require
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

int ax_load(FILE *file, AxSpan *out)
{
    AxSpan span = {0};
    Line line;
    uint64_t lock;
    if (!file || !out || !read_line(file, line)) return 0;
    int legacy = !strcmp(line, "3daxiom 1 mm");
    int v2 = !strcmp(line, "3daxiom 2 mm");
    int v3 = !strcmp(line, "3daxiom 3 mm");
    int current = !strcmp(line, header);
    int v5 = !strcmp(line, "3daxiom 5 mm");
    if ((!legacy && !v2 && !v3 && !v5 && !current && strcmp(line, "3daxiom 4 mm")) ||
        !read_number(file, "id ", &span.id) ||
        !read_number(file, "revision ", &span.revision) ||
        !read_curve(file, "a", &span.a) ||
        !read_curve(file, "b", &span.b) ||
        !read_number(file, "lock_sides ", &lock) || lock > 1 ||
        !read_mode(file, "mode ", &span.mode) || span.mode > AX_MOVE)
        return 0;
    span.lock_sides = (uint32_t)lock;
    if (span.mode != AX_NONE) {
        AxRegion *r = &span.region;
        if (!read_values(file, "region ", &r->left, &r->station, &r->right) ||
            !read_curve(file, "value", &span.value))
            return 0;
    }
    /* A v1 curve cannot tell us whether it was authored through a point. */
    int count = legacy ? 0 : v2 || v3 ? 1 : AX_POINTS;
    for (int i = 0; i < count; ++i)
        if (!read_point(file, span.points+i, v2) ||
            (!current && span.points[i].mode > AX_MOVE)) return 0;
    if ((current || v5) && !read_reference(file, &span.reference)) return 0;
    if (!read_line(file, line) || strcmp(line, "end") ||
        fgetc(file) != EOF || ferror(file) || ax_restore(&span) != AX_OK)
        return 0;
    *out = span;
    return 1;
}

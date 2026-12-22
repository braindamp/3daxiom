#include "view.h"
#include "design.h"
#include "vector.h"
#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
#include <zlib.h>

enum { MAX_STEPS = 512, MAX_CUTS = 2 + 3*(AX_POINTS+1),
       MAX_ROWS = (1+AX_POINTS+1)*MAX_STEPS + MAX_CUTS };

/* Merge the half-interval grids, retaining every knot even when two
   supports overlap. Each response adds at most two minimum-sized grids. */
static unsigned stations(const AxRegion *r, unsigned n, unsigned steps,
                         unsigned minimum, double *out) {
    double cuts[MAX_CUTS] = {0, 1};
    unsigned count = 2;
    for (unsigned i = 0; i < n; ++i) {
        double limits[] = {r[i].left, r[i].station, r[i].right};
        for (int k = 0; k < 3; ++k) {
            if (limits[k] < 0) limits[k] += 1;
            if (limits[k] > 1) limits[k] -= 1;
            unsigned j = 0;
            while (cuts[j] < limits[k]) ++j;
            if (cuts[j] == limits[k]) continue;
            for (unsigned m = count++; m > j; --m) cuts[m] = cuts[m-1];
            cuts[j] = limits[k];
        }
    }
    unsigned used = 1;
    out[0] = 0;
    for (unsigned i = 1; i < count; ++i) {
        double a = cuts[i-1], b = cuts[i];
        double divisions = steps*(b-a);
        for (unsigned j = 0; j < n; ++j) {
            /* The grid stays in [0,1]. Translate the response onto this
               side of the cut to keep the sampling density continuous. */
            AxRegion g = r[j];
            double shift = 0;
            if (g.left < 0 && a >= g.left+1) shift = 1;
            if (g.right > 1 && b <= g.right-1) shift = -1;
            if (a < g.left+shift || b > g.right+shift) continue;
            double length = b <= g.station+shift ? g.station-g.left : g.right-g.station;
            divisions = fmax(divisions, minimum*((b-a)/length));
        }
        unsigned parts = (unsigned)ceil(divisions);
        for (unsigned k = 1; k < parts; ++k) {
            double x = a + (b-a)*k/parts;
            if (x > out[used-1] && x < b) out[used++] = x;
        }
        out[used++] = b;
    }
    return used;
}

static void material_grid(const AxSpan *s, unsigned steps, unsigned minimum,
                          double *u, double *v, unsigned *rows, unsigned *cols) {
    AxRegion across[AX_POINTS+1], along[AX_POINTS];
    unsigned a = 0, b = 0;
    if (s->mode) across[a++] = ax_section_support(s);
    for (unsigned i = 0; i < AX_POINTS && s->points[i].mode; ++i) {
        AxInfluence field;
        ax_influence(s, i, &field);
        across[a++] = field.u;
        along[b++] = field.v;
    }
    *rows = stations(across, a, steps, minimum, u);
    /* Avoid collapsing a cut circle to a single diameter on coarse export. */
    if (steps < 4 && (s->forms[0].kind == AX_ARC || s->forms[1].kind == AX_ARC ||
                      s->frozen[0].turns || s->frozen[1].turns)) steps = 4;
    *cols = stations(along, b, steps, minimum, v);
}

int ax_write_obj(const AxSpan *span, unsigned steps, FILE *file) {
    if (!span || !file || steps < 2 || steps > MAX_STEPS ||
        ax_validate(span) != AX_OK) return 0;
    double u[MAX_ROWS], v[MAX_ROWS];
    unsigned rows, cols;
    material_grid(span, steps, 0, u, v, &rows, &cols);
    /* A periodic seam shares positions and keeps separate UVs at 0 and 1. */
    unsigned width = cols - span->cylinder.periodic;
    for (unsigned i = 0; i < rows; ++i) {
        AxProfile profile;
        AxSection ref = {span->id, span->revision, u[i], span->state};
        if (ax_profile(span, ref, &profile) != AX_OK) return 0;
        for (unsigned j = 0; j < width; ++j) {
            AxPoint p;
            if (ax_evaluate(&profile, v[j], &p) != AX_OK ||
                !ax_finite(p) ||
                fprintf(file, "v %.17g %.17g %.17g\n", p.x, p.y, p.z) < 0)
                return 0;
        }
    }
    for (unsigned i = 0; i < rows; ++i)
        for (unsigned j = 0; j < cols; ++j)
            if (fprintf(file, "vt %.17g %.17g\n", u[i], v[j]) < 0)
                return 0;
    if (fputs("s 1\n", file) == EOF) return 0;
    for (unsigned i = 1; i < rows; ++i) {
        for (unsigned j = 1; j < cols; ++j) {
            unsigned a = (i-1)*width + j, b = a + width;
            unsigned c = j == width ? a+1-width : a+1, d = c+width;
            unsigned ta = (i-1)*cols + j, tb = ta+cols;
            if (fprintf(file, "f %u/%u %u/%u %u/%u\nf %u/%u %u/%u %u/%u\n",
                        a,ta,b,tb,c,ta+1, d,tb+1,c,ta+1,b,tb) < 0) return 0;
        }
    }
    return !ferror(file);
}

typedef struct {
    AxPoint anchor, origin, right, up, eye;
    double unit, cx, cy, scale;
} Camera;

typedef struct {
    AxPoint p, rgb;
    double u, v;
} Vertex;

typedef struct {
    uint64_t occurrence, definition;
    double radius;
    AxPose pose;
    Camera camera; /* the common inspection camera in this local frame */
    unsigned rows, cols, periodic;
    double station;
    double point_u[AX_POINTS], point_v[AX_POINTS];
    int matte;
    AxPoint sun, color;
    Vertex *grid;
} Part;

typedef struct {
    const Part *part;
    int face;
} Hit;

struct AxView {
    AxSection source; /* standalone span */
    uint64_t scene_state;
    unsigned size;
    double stroke;
    size_t count;
    Part *parts;
    Hit *visible;
    unsigned char *scanlines;
};

static double dot(AxPoint a, AxPoint b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

static AxPoint cross(AxPoint a, AxPoint b) {
    return (AxPoint){a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}

static double max_abs(AxPoint p) {
    return fmax(fabs(p.x), fmax(fabs(p.y), fabs(p.z)));
}

static AxPoint divide(AxPoint p, double d) {
    return (AxPoint){p.x/d, p.y/d, p.z/d};
}

static AxPoint camera_vector(const Camera *cam, AxPoint vector) {
    AxPoint p = divide(vector, cam->unit);
    return (AxPoint){dot(p,cam->right), dot(p,cam->up), dot(p,cam->eye)};
}

static AxPoint screen_point(const AxView *view, const Camera *cam, AxPoint p) {
    p.x = 0.5*view->size + (p.x-cam->cx)*cam->scale;
    p.y = 0.5*view->size - (p.y-cam->cy)*cam->scale;
    return p;
}

/* Work in camera coordinates before the image y flip. */
static AxPoint light(const Part *part, AxPoint du, AxPoint dv) {
    AxPoint n = cross(du, dv);
    double m = max_abs(n);
    if (m > 0) {
        n = divide(n, m);
        n = ax_mul(n, 1 / sqrt(dot(n,n)));
    }
    if (part->matte) {
        double diffuse = fmax(0, dot(n,part->sun));
        return ax_mul(part->color, sqrt(0.10 + 0.90*diffuse));
    }
    /* Two-sided inspection material with a broad reflection. */
    if (n.z < 0) n = ax_mul(n,-1);
    double key = fmax(0, -0.46*n.x + 0.62*n.y + 0.635*n.z);
    double diffuse = 0.6*key + 0.125*(1+n.y) + 0.15*n.z;
    double shine = fmax(0, -0.255*n.x + 0.343*n.y + 0.903*n.z);
    for (int i = 0; i < 5; ++i) shine *= shine;
    return (AxPoint){22 + 102*diffuse + 95*shine,
                     48 + 139*diffuse + 62*shine,
                     71 + 135*diffuse + 43*shine};
}

/* Sample each effective shape in its own coordinates. Equal radii can
   reuse the same samples even when their future ownership differs. */
static int sample_part(AxView *view, Part *part, const AxSpan *span) {
    part->definition = span->id;
    part->radius = span->cylinder.mode ? span->forms[0].radius : 0;
    part->periodic = span->cylinder.periodic;
    part->station = span->mode == AX_NONE ? -1 : span->region.station;
    for (int i = 0; i < AX_POINTS && span->points[i].mode; ++i) {
        part->point_u[i] = span->points[i].u.station;
        part->point_v[i] = span->points[i].v;
    }
    for (const Part *other = view->parts; other < part; ++other) {
        if (other->definition != part->definition || other->radius != part->radius) continue;
        part->rows = other->rows;
        part->cols = other->cols;
        size_t bytes = part->rows * part->cols * sizeof(Vertex);
        part->grid = malloc(bytes);
        if (!part->grid) return 0;
        memcpy(part->grid,other->grid,bytes);
        return 1;
    }
    unsigned steps = 64 + view->size/16;
    if (steps > MAX_STEPS) steps = MAX_STEPS;
    double u[MAX_ROWS], v[MAX_ROWS];
    material_grid(span, steps, steps/2, u, v, &part->rows, &part->cols);
    part->grid = malloc(part->rows * part->cols * sizeof(Vertex));
    if (!part->grid) return 0;
    for (unsigned i = 0; i < part->rows; ++i) {
        AxSection ref = {span->id, span->revision, u[i], span->state};
        AxProfile profile;
        if (ax_profile(span,ref,&profile) != AX_OK) return 0;
        for (unsigned j = 0; j < part->cols; ++j) {
            Vertex *vertex = &part->grid[i*part->cols+j];
            vertex->u = u[i];
            vertex->v = v[j];
            if (ax_evaluate(&profile,v[j],&vertex->p) != AX_OK) return 0;
        }
    }
    return 1;
}

static AxPoint inverse_rotate(AxPose pose, AxPoint p) {
    return (AxPoint){dot(p,pose.x),dot(p,pose.y),dot(p,pose.z)};
}

static void shade(const AxView *view, Part *part) {
    unsigned count = part->rows * part->cols;
    for (unsigned k = 0; k < count; ++k) {
        unsigned i = k/part->cols, j = k%part->cols;
        Vertex *v = part->grid+k;
        int stride = (int)part->cols;
        AxPoint du = ax_sub(v[i+1 < part->rows ? stride : 0].p, v[i ? -stride : 0].p);
        int wrap = part->periodic ? stride-2 : 0;
        AxPoint dv = ax_sub(v[j+1 < part->cols ? 1 : -wrap].p, v[j ? -1 : wrap].p);
        v->rgb = light(part,du,dv);
    }
    for (unsigned k = 0; k < count; ++k) {
        AxPoint *p = &part->grid[k].p;
        *p = screen_point(view,&part->camera,*p);
    }
}

static int project(AxView *view, double az, double el) {
    const double radians = 0.017453292519943295;
    az = fmod(az, 360) * radians;
    el = fmod(el, 360) * radians;
    AxPoint right = {-sin(az), cos(az), 0};
    AxPoint eye = {cos(el)*cos(az), cos(el)*sin(az), sin(el)};
    AxPoint up = cross(eye,right);
    const Part *first = view->parts;
    AxPoint anchor = ax_sub(first->grid[0].p,first->camera.anchor);
    AxPose base = first->pose;
    base.translation = (AxPoint){0};
    AxPoint offset = ax_pose_point(base,anchor);
    double unit = 0;
    /* R^T maps the shared camera into each definition. Rebase before
       projection and use one unit, including for depth and pick refinement. */
    for (size_t n = 0; n < view->count; ++n) {
        Part *part = view->parts+n;
        AxPose pose = part->pose;
        Camera *cam = &part->camera;
        AxPoint delta = ax_sub(first->pose.translation,pose.translation);
        cam->origin = n ? inverse_rotate(pose,ax_add(offset,delta)) : anchor;
        cam->right = inverse_rotate(pose,right);
        cam->eye = inverse_rotate(pose,eye);
        cam->up = inverse_rotate(pose,up);
        if (part->matte) {
            AxPoint sun = part->sun;
            part->sun = (AxPoint){dot(sun,right), dot(sun,up), dot(sun,eye)};
        }
        for (unsigned k = 0; k < part->rows*part->cols; ++k) {
            AxPoint *p = &part->grid[k].p;
            *p = ax_sub(ax_sub(*p,cam->anchor),cam->origin);
            if (!ax_finite(*p)) return 0;
            unit = fmax(unit,max_abs(*p));
        }
    }
    if (!unit) return 0;
    double xmin = 0, xmax = 0, ymin = 0, ymax = 0;
    for (size_t n = 0; n < view->count; ++n) {
        Part *part = view->parts+n;
        part->camera.unit = unit;
        for (unsigned k = 0; k < part->rows*part->cols; ++k) {
            AxPoint q = camera_vector(&part->camera,part->grid[k].p);
            part->grid[k].p = q;
            xmin = fmin(xmin,q.x);
            xmax = fmax(xmax,q.x);
            ymin = fmin(ymin,q.y);
            ymax = fmax(ymax,q.y);
        }
    }
    double extent = fmax(xmax-xmin, ymax-ymin);
    if (extent < 1e-12) return 0;
    for (size_t n = 0; n < view->count; ++n) {
        Part *part = view->parts+n;
        part->camera.cx = (xmin+xmax)/2;
        part->camera.cy = (ymin+ymax)/2;
        part->camera.scale = 0.86 * view->size / extent;
        shade(view,part);
    }
    return 1;
}

/* Each triangle has one vertex a whose two edges follow the material axes.
   The hit records the placed part and the signed one-based vertex index.
   Its sign records which way the material edges run. */
typedef struct {
    const Vertex *a, *b, *c;
    AxPoint ab, ac;
    double det;
} Triangle;

static Triangle triangle(const Part *part, int face) {
    int step = face > 0 ? 1 : -1;
    const Vertex *a = part->grid + (abs(face)-1);
    const Vertex *b = a + step*(int)part->cols;
    const Vertex *c = a + step;
    AxPoint ab = ax_sub(b->p,a->p), ac = ax_sub(c->p,a->p);
    return (Triangle){a, b, c, ab, ac, ab.x*ac.y - ab.y*ac.x};
}

static int weights(const Triangle *t, double x, double y, double *b, double *c) {
    double dx = x-t->a->p.x, dy = y-t->a->p.y;
    *b = (dx*t->ac.y - dy*t->ac.x) / t->det;
    *c = (dy*t->ab.x - dx*t->ab.y) / t->det;
    return *b >= -1e-10 && *c >= -1e-10 && *b + *c <= 1+1e-10;
}

static double lerp(double x, double y, double f) {
    if (f <= 0) return x;
    if (f >= 1) return y;
    return x + f*(y-x);
}

static const Hit *hit_at(const AxView *view, unsigned x, unsigned y) {
    if (!view || x >= view->size || y >= view->size) return NULL;
    const Hit *hit = &view->visible[y*view->size+x];
    return hit->face ? hit : NULL;
}

static int seed_hit(const Hit *hit, double x, double y,
                    Triangle *t, double *u, double *v) {
    *t = triangle(hit->part,hit->face);
    double b, c;
    if (!weights(t, x, y, &b, &c)) return 0;
    *u = lerp(t->a->u, t->b->u, b);
    *v = lerp(t->a->v, t->c->v, c);
    if (hit->part->periodic && *v == 1) *v = 0;
    return 1;
}

int ax_pick(const AxView *view, unsigned x, unsigned y, double *u, double *v) {
    const Hit *hit = hit_at(view,x,y);
    Triangle t;
    return hit && !view->scene_state && u && v && seed_hit(hit,x+0.5,y+0.5,&t,u,v);
}

typedef struct {
    const AxView *view;
    const Part *part;
    const AxReference *image; /* NULL for orthographic inspection */
    double x, y;
} PickRay;

/* Report gaps in pixels for both cameras. The third component converts
   the gap to the homogeneous residual used for the tangent step. */
static AxPoint screen_error(const PickRay *ray, AxPoint position) {
    const Camera *cam = &ray->part->camera;
    AxPoint relative = ax_sub(position,cam->anchor);
    if (ray->image) {
        AxPixel q;
        AxPoint world = ax_pose_point(ray->part->pose,relative);
        if (ax_project(ray->image,world,&q) != AX_OK) return (AxPoint){INFINITY,INFINITY,0};
        return (AxPoint){ray->x-q.x,ray->y-q.y,q.depth};
    }
    AxPoint q = screen_point(ray->view,cam,camera_vector(cam,ax_sub(relative,cam->origin)));
    return (AxPoint){ray->x-q.x,ray->y-q.y,1};
}

/* Solve the two screen equations in the tangent plane. Normalising
   columns separately keeps a change of material scale out of the angle
   check. Both triangle edges reverse together on the second half-cell. */
static int pick_step(const Camera *cam, const AxDifferential *surface, double det,
                     AxPoint error, double *du, double *dv) {
    AxPoint a = camera_vector(cam,surface->du), b = camera_vector(cam,surface->dv);
    double lu = hypot(a.x,a.y), lv = hypot(b.x,b.y);
    if (!(lu > 0 && lv > 0)) return 0;
    a.x /= lu; a.y /= -lu;
    b.x /= lv; b.y /= -lv;
    double sine = a.x*b.y - a.y*b.x;
    if (!(fabs(sine) > sqrt(DBL_EPSILON)) || (sine < 0) != (det < 0)) return 0;
    error.x *= error.z;
    error.y *= error.z;
    *du = (error.x*b.y-error.y*b.x)/sine/lu/cam->scale;
    *dv = (a.x*error.y-a.y*error.x)/sine/lv/cam->scale;
    return isfinite(*du) && isfinite(*dv);
}

static int refine(const PickRay *ray, const Hit *hit, const AxSpan *span, AxPick *out) {
    const Camera *cam = &hit->part->camera;
    AxSection ref = {span->id,span->revision,0,span->state};
    Triangle t;
    double u, v;
    /* Image triangles already express displacement from the chosen ray. */
    if (!seed_hit(hit,ray->image ? 0 : ray->x,ray->image ? 0 : ray->y,&t,&u,&v)) return 0;
    ref.u = u;
    AxPick seed = {.section=ref, .v=v, .seed_u=u, .seed_v=v};
    AxDifferential surface;
    int regular = ax_differential(span,ref,v,&surface) == AX_OK;
    if (regular) seed.position = surface.position;
    else if (ax_point(span,u,v,&seed.position) != AX_OK) return 0;
    AxPoint error = screen_error(ray,seed.position);
    seed.gap_px = seed.seed_gap_px = hypot(error.x,error.y);
    if (!isfinite(seed.gap_px)) return 0;
    *out = seed;
    if (!regular) return 1;

    /* Stay within one sampled interval of the original hit on each axis.
       Keep v unwrapped for the step and its distance from the seed. */
    double width = fabs(t.b->u-t.a->u), height = fabs(t.c->v-t.a->v);
    double gap = seed.gap_px, along = v;
    for (int iteration = 0; ; ++iteration) {
        double du, dv;
        if (!pick_step(cam,&surface,t.det,error,&du,&dv)) break;
        if (gap <= 1e-6) {
            out->section = ref;
            out->v = v;
            out->position = surface.position;
            out->gap_px = gap;
            out->refined = 1;
            return 1;
        }
        if (iteration == 10) break;
        int improved = 0;
        for (double step = 1; step >= 1.0/64; step *= 0.5) {
            double a = ref.u+step*du, b = along+step*dv;
            if (a < 0 || a > 1 || fabs(a-seed.seed_u) > width ||
                fabs(b-seed.seed_v) > height) continue;
            double material = hit->part->periodic ? b-floor(b) : b;
            if (material < 0 || material > 1) continue;
            AxSection candidate = ref;
            candidate.u = a;
            AxDifferential trial;
            if (ax_differential(span,candidate,material,&trial) != AX_OK) continue;
            AxPoint e = screen_error(ray,trial.position);
            double next = hypot(e.x,e.y);
            if (!(next < gap)) continue;
            ref = candidate;
            surface = trial;
            along = b;
            v = material;
            gap = next;
            error = e;
            improved = 1;
            break;
        }
        if (!improved) break;
    }
    return 1;
}

int ax_pick_surface(const AxView *view, const AxSpan *span,
                    unsigned x, unsigned y, AxPick *out) {
    const Hit *hit = hit_at(view,x,y);
    if (!hit || view->scene_state || !span || !out) return 0;
    AxSection ref = view->source;
    if (span->id != ref.id || span->revision != ref.revision || span->state != ref.state)
        return 0;
    PickRay ray = {view,hit->part,NULL,x+0.5,y+0.5};
    return refine(&ray,hit,span,out);
}

static int scene_hit(AxScene scene, const PickRay *ray, const Hit *hit, AxScenePick *out) {
    const AxView *view = ray->view;
    size_t index = (size_t)(hit->part - view->parts);
    AxOccurrence part;
    AxSpan local;
    AxPick pick;
    if (ax_scene_part(scene,index,&part,&local) != AX_OK ||
        !refine(ray,hit,&local,&pick)) return 0;
    AxPoint relative = ax_sub(pick.position,hit->part->camera.anchor);
    AxPoint position = ax_pose_point(hit->part->pose,relative);
    if (!ax_finite(position)) return 0;
    AxLocation at = {view->scene_state,hit->part->occurrence,hit->part->definition,pick.section.u,pick.v};
    *out = (AxScenePick){at,position,pick.seed_u,pick.seed_v,
                         pick.seed_gap_px,pick.gap_px,pick.refined};
    return 1;
}

int ax_pick_scene(const AxView *view, AxScene scene,
                  unsigned x, unsigned y, AxScenePick *out) {
    const Hit *hit = hit_at(view,x,y);
    AxDesignInfo info;
    if (!hit || !out || ax_design_info(scene,&info) != AX_OK ||
        info.state != view->scene_state) return 0;
    PickRay ray = {view,hit->part,NULL,x+0.5,y+0.5};
    return scene_hit(scene,&ray,hit,out);
}

/* Reciprocal screen gradients turn material differences into pixels
   perpendicular to an isoline. Fade the grid when the lines crowd. */
static double spacing(double area, AxPoint along, double step, double stroke) {
    double width = fabs(area) / hypot(along.x, along.y);
    return width / fmax(fabs(step), 1e-290) / stroke;
}

static double grid_ink(double u, double scale) {
    if (scale < 40) return 0;
    double delta = fabs(u*10 - floor(u*10 + 0.5));
    return delta*scale < 4.5 ? fmin(1, (scale-40)/80) : 0;
}

static AxPoint paint(const Triangle *t, double b, double c, double su, double sv,
                     const Part *part) {
    AxPoint color = ax_add(ax_mul(t->a->rgb, 1-b-c),
                           ax_add(ax_mul(t->b->rgb,b), ax_mul(t->c->rgb,c)));
    if (part->matte) return color;
    double u = lerp(t->a->u, t->b->u, b);
    double v = lerp(t->a->v, t->c->v, c);
    AxPoint ink = {14, 38, 53};
    for (int i = 0; i < AX_POINTS && part->point_u[i]; ++i) {
        double dv = fabs(v-part->point_v[i]);
        if (part->periodic) dv = fmin(dv, 1-dv);
        double radius = hypot((u-part->point_u[i])*su, dv*sv);
        if (radius < 5) return radius < 4 ? (AxPoint){255, 171, 49} : ink;
    }
    double d = fabs(u-part->station);
    if (d < 0.025 && d*su < 2.2)
        return d*su < 1.4 ? (AxPoint){255, 171, 49} : ink;
    double edge_u = fmin(u,1-u), edge_v = fmin(v,1-v);
    if ((edge_u < 0.025 && edge_u*su < 1.3) ||
        (!part->periodic && edge_v < 0.025 && edge_v*sv < 1.3))
        return ax_mix(color,ink,0.84);
    return ax_mix(color,ink,0.28*grid_ink(u,su) + 0.17*grid_ink(v,sv));
}

enum { SAMPLES = 5, BAND = 32 };
typedef struct {
    double depth;
    unsigned char rgb[3];
} Sample;

static unsigned char channel(double x) {
    return (unsigned char)(x < 0 ? 0 : x > 255 ? 255 : x+0.5);
}

static void raster(AxView *view, const Part *part, Sample *band,
                   unsigned first, unsigned end, int face) {
    /* Rotated pattern. Only the centre sample can confer a material hit. */
    static const double dx[SAMPLES] = {0.5, 0.7, 0.3, 0.9, 0.1};
    static const double dy[SAMPLES] = {0.5, 0.9, 0.1, 0.3, 0.7};
    Triangle t = triangle(part,face);
    if (fabs(t.det) < 1e-8) return;
    AxPoint a = t.a->p, b = t.b->p, c = t.c->p;
    /* Auto-framing puts all projected vertices strictly inside the image. */
    unsigned y0 = (unsigned)fmin(a.y,fmin(b.y,c.y));
    unsigned y1 = (unsigned)fmax(a.y,fmax(b.y,c.y)) + 1;
    if (y1 <= first || y0 >= end) return;
    if (y0 < first) y0 = first;
    if (y1 > end) y1 = end;
    unsigned x0 = (unsigned)fmin(a.x,fmin(b.x,c.x));
    unsigned x1 = (unsigned)fmax(a.x,fmax(b.x,c.x)) + 1;
    double su = 0, sv = 0;
    if (!part->matte) {
        su = spacing(t.det,t.ac,t.b->u-t.a->u,view->stroke);
        sv = spacing(t.det,t.ab,t.c->v-t.a->v,view->stroke);
    }
    for (unsigned y = y0; y < y1; ++y) {
        for (unsigned x = x0; x < x1; ++x) {
            Sample *pixel = band + ((y-first)*view->size+x)*SAMPLES;
            for (unsigned s = 0; s < SAMPLES; ++s) {
                double wb, wc;
                if (!weights(&t, x+dx[s], y+dy[s], &wb, &wc)) continue;
                double z = a.z + wb*t.ab.z + wc*t.ac.z;
                if (z <= pixel[s].depth) continue;
                pixel[s].depth = z;
                if (s == 0) view->visible[y*view->size+x] = (Hit){part,face};
                AxPoint rgb = paint(&t, wb,wc, su,sv, part);
                pixel[s].rgb[0] = channel(rgb.x);
                pixel[s].rgb[1] = channel(rgb.y);
                pixel[s].rgb[2] = channel(rgb.z);
            }
        }
    }
}

static int draw(AxView *view) {
    unsigned size = view->size;
    Sample *band = malloc(BAND * size * SAMPLES * sizeof(Sample));
    if (!band) return 0;
    int covered = 0;
    for (unsigned first = 0; first < size; first += BAND) {
        unsigned end = first + BAND < size ? first + BAND : size;
        for (unsigned i = 0; i < (end-first)*size*SAMPLES; ++i)
            band[i].depth = -INFINITY;
        /* All occurrences compete for the same centre and edge samples. */
        for (size_t n = 0; n < view->count; ++n) {
            const Part *part = view->parts+n;
            unsigned cols = part->cols;
            for (unsigned i = 0; i+1 < part->rows; ++i) {
                for (unsigned j = 0; j+1 < cols; ++j) {
                    int a = (int)(i*cols+j+1);
                    raster(view,part,band,first,end,a);
                    raster(view,part,band,first,end,-(a+(int)cols+1));
                }
            }
        }
        for (unsigned y = first; y < end; ++y) {
            unsigned char *out = view->scanlines + y*(1+3*size);
            *out++ = 1; /* PNG Sub filter */
            unsigned previous[3] = {0};
            unsigned tone = 18*y / (size-1);
            unsigned paper[3] = {248-tone, 250-tone, 252-tone*2/3};
            for (unsigned x = 0; x < size; ++x) {
                Sample *pixel = band + ((y-first)*size+x)*SAMPLES;
                if (view->visible[y*size+x].face) covered = 1;
                for (unsigned k = 0; k < 3; ++k) {
                    unsigned sum = 0;
                    for (unsigned s = 0; s < SAMPLES; ++s)
                        sum += isfinite(pixel[s].depth) ? pixel[s].rgb[k] : paper[k];
                    unsigned value = (sum + SAMPLES/2) / SAMPLES;
                    *out++ = (unsigned char)(value-previous[k]);
                    previous[k] = value;
                }
            }
        }
    }
    free(band);
    return covered;
}

/* Both inspection cameras use the design's point-relative frame. */
static int frame(AxScene scene, size_t attachments, const AxOccurrence *o,
                 AxPose *pose, AxPoint *anchor) {
    *pose = o->pose;
    *anchor = (AxPoint){0};
    if (attachments) {
        AxAttachment link;
        if (ax_design_attachment(scene,o->id,&link) != AX_OK) return 0;
        if (link.parent) {
            *anchor = link.anchor;
            pose->translation = link.world;
        }
    }
    return 1;
}

static AxView *new_view(unsigned size, size_t count) {
    AxView *view = calloc(1,sizeof *view);
    if (!view) return NULL;
    view->size = size;
    view->stroke = fmax(0.85, size/800.0);
    view->parts = calloc(count,sizeof *view->parts);
    if (!view->parts) { free(view); return NULL; }
    view->count = count;
    return view;
}

/* Keep sampling independent of rasterisation. A source-image query
   needs the local surfaces but no colour, visibility or image buffers. */
static AxView *sample_view(const AxSpan *span, AxScene scene, unsigned size) {
    AxDesignInfo info = {.occurrences=1};
    if (span) {
        if (ax_validate(span) != AX_OK) return NULL;
    } else if (ax_design_info(scene,&info) != AX_OK || !info.occurrences) return NULL;
    AxView *view = new_view(size,info.occurrences);
    if (!view) return NULL;
    view->scene_state = info.state;
    if (span) {
        view->source = (AxSection){span->id,span->revision,0,span->state};
        view->parts->pose = ax_identity_pose();
        if (!sample_part(view,view->parts,span)) goto fail;
    } else {
        for (size_t i = 0; i < view->count; ++i) {
            AxOccurrence o;
            AxSpan local;
            if (ax_scene_part(scene,i,&o,&local) != AX_OK) goto fail;
            Part *part = view->parts+i;
            if (!frame(scene,info.attachments,&o,&part->pose,&part->camera.anchor)) goto fail;
            part->occurrence = o.id;
            if (!sample_part(view,part,&local)) goto fail;
        }
    }
    return view;
fail:
    ax_free_view(view);
    return NULL;
}

/* A source coordinate (x,y) specifies two planes through the camera:
   (Q0-x Q2)X = (Q1-y Q2)X = 0. Carry both residuals and depth through
   the triangle before division. The weights at (0,0) then interpolate
   material coordinates directly, even with different vertex depths. */
static void image_planes(const AxReference *ref, double x, double y,
                         long double planes[3][4]) {
    for (int j = 0; j < 4; ++j) {
        long double z = ref->q[2][j];
        planes[0][j] = ref->q[0][j] - x*z;
        planes[1][j] = ref->q[1][j] - y*z;
        planes[2][j] = z;
    }
}

static void image_coordinates(Part *part, long double planes[3][4]) {
    Camera *cam = &part->camera;
    AxPoint t = part->pose.translation;
    AxPoint axes[3];
    double bias[3];
    for (int i = 0; i < 3; ++i) {
        const long double *q = planes[i];
        axes[i] = inverse_rotate(part->pose,(AxPoint){q[0],q[1],q[2]});
        bias[i] = (double)(q[0]*t.x+q[1]*t.y+q[2]*t.z+q[3]);
    }
    /* The tangent solver takes camera up, while the image rows point down. */
    cam->right = axes[0];
    cam->up = ax_mul(axes[1],-1);
    cam->eye = axes[2];
    cam->unit = cam->scale = 1;
    for (unsigned k = 0; k < part->rows*part->cols; ++k) {
        AxPoint *p = &part->grid[k].p;
        AxPoint local = ax_sub(*p,cam->anchor);
        *p = (AxPoint){dot(axes[0],local)+bias[0],
                       dot(axes[1],local)+bias[1],
                       dot(axes[2],local)+bias[2]};
    }
}

static void nearer_hit(const Part *part, int face, double *depth, Hit *hit) {
    Triangle t = triangle(part,face);
    double b,c;
    if (!t.det || !weights(&t,0,0,&b,&c)) return;
    double z = t.a->p.z + b*t.ab.z + c*t.ac.z;
    if (z > 0 && z < *depth) {
        *depth = z;
        *hit = (Hit){part,face};
    }
}

int ax_pick_image(AxScene scene, double x, double y, AxScenePick *out) {
    AxReference ref;
    if (!out || ax_scene_reference(scene,&ref) != AX_OK || !ref.image ||
        !(x >= 0 && x <= ref.width && y >= 0 && y <= ref.height)) return 0;
    /* A camera is homogeneous up to a common positive scale. Remove
       that scale before forming determinants, preserving depth order. */
    double scale = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) scale = fmax(scale,fabs(ref.q[i][j]));
    int exponent;
    frexp(scale,&exponent);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j) ref.q[i][j] = scalbn(ref.q[i][j],-exponent);
    AxView *view = sample_view(NULL,scene,ref.width > ref.height ? ref.width : ref.height);
    if (!view) return 0;
    long double planes[3][4];
    image_planes(&ref,x,y,planes);
    Hit hit = {0};
    double depth = INFINITY;
    for (size_t n = 0; n < view->count; ++n) {
        Part *part = view->parts+n;
        image_coordinates(part,planes);
        unsigned cols = part->cols;
        for (unsigned i = 0; i+1 < part->rows; ++i) {
            for (unsigned j = 0; j+1 < cols; ++j) {
                int a = (int)(i*cols+j+1);
                nearer_hit(part,a,&depth,&hit);
                nearer_hit(part,-(a+(int)cols+1),&depth,&hit);
            }
        }
    }
    PickRay ray = {view,hit.part,&ref,x,y};
    int ok = hit.part && scene_hit(scene,&ray,&hit,out);
    ax_free_view(view);
    return ok;
}

static int render_view(AxView *view, double az, double el) {
    unsigned size = view->size;
    view->visible = calloc(size*size,sizeof *view->visible);
    view->scanlines = malloc((1+3*size)*size);
    return view->visible && view->scanlines && project(view,az,el) && draw(view);
}

static AxView *render(const AxSpan *span, AxScene scene, unsigned size, double az, double el) {
    if (size < 128 || size > 2048 || !isfinite(az) || !isfinite(el)) return NULL;
    AxView *view = sample_view(span,scene,size);
    if (!view || render_view(view,az,el)) return view;
    ax_free_view(view);
    return NULL;
}

int ax_surface_png(const double *xyz, unsigned steps, unsigned size,
                   double az, double el, AxPoint sun, AxPoint rgb, const char *path) {
    if (!xyz || !path || !steps || size < 128 || size > 2048 ||
        !isfinite(az) || !isfinite(el) || !ax_finite(sun) || !ax_finite(rgb)) return 0;
    double length = hypot(hypot(sun.x,sun.y),sun.z);
    unsigned side = steps+1;
    /* Triangle handles use signed, one-based vertex indices. */
    if (!length || !side || side > INT_MAX/side) return 0;
    AxView *view = new_view(size,1);
    if (!view) return 0;
    Part *part = view->parts;
    part->pose = ax_identity_pose();
    part->matte = 1;
    part->sun = divide(sun,length);
    part->color = rgb;
    part->rows = part->cols = side;
    part->grid = calloc(side*side,sizeof *part->grid);
    if (!part->grid) { ax_free_view(view); return 0; }
    for (unsigned k = 0; k < side*side; ++k, xyz += 3)
        part->grid[k].p = (AxPoint){xyz[0],xyz[1],xyz[2]};

    int ok = 0;
    if (render_view(view,az,el)) {
        FILE *file = fopen(path,"wb");
        if (file) {
            ok = ax_write_png(view,file);
            if (fclose(file)) ok = 0;
        }
    }
    ax_free_view(view);
    return ok;
}

AxView *ax_render(const AxSpan *span, unsigned size, double az, double el) {
    return span ? render(span,(AxScene){0},size,az,el) : NULL;
}

AxView *ax_render_scene(AxScene scene, unsigned size, double az, double el) {
    return render(NULL,scene,size,az,el);
}

void ax_free_view(AxView *view) {
    if (!view) return;
    for (size_t i = 0; i < view->count; ++i) free(view->parts[i].grid);
    free(view->parts);
    free(view->scanlines);
    free(view->visible);
    free(view);
}

static void be32(unsigned char *p, uint32_t n) {
    p[0] = (unsigned char)(n >> 24);
    p[1] = (unsigned char)(n >> 16);
    p[2] = (unsigned char)(n >> 8);
    p[3] = (unsigned char)n;
}

static int chunk(FILE *file, const char *type, const unsigned char *data, unsigned len) {
    unsigned char head[4], tail[4];
    be32(head,len);
    uLong crc = crc32(0, (const Bytef *)type, 4);
    if (len) crc = crc32(crc,data,len);
    be32(tail,(uint32_t)crc);
    return fwrite(head,1,4,file) == 4 && fwrite(type,1,4,file) == 4 &&
           (!len || fwrite(data,1,len,file) == len) && fwrite(tail,1,4,file) == 4;
}

int ax_write_png(const AxView *view, FILE *file) {
    if (!view || !file) return 0;
    static const unsigned char signature[] = {137,80,78,71,13,10,26,10};
    unsigned char ihdr[13] = {0};
    be32(ihdr,view->size);
    be32(ihdr+4,view->size);
    ihdr[8] = 8;
    ihdr[9] = 2; /* truecolour RGB */
    uLong raw = (1+3*view->size)*view->size;
    uLongf len = compressBound(raw);
    unsigned char *compressed = malloc(len);
    if (!compressed) return 0;
    int ok = compress2(compressed,&len,view->scanlines,raw,Z_BEST_SPEED) == Z_OK &&
             fwrite(signature,1,8,file) == 8 &&
             chunk(file,"IHDR",ihdr,13) && chunk(file,"IDAT",compressed,(unsigned)len) &&
             chunk(file,"IEND",NULL,0) && !ferror(file);
    free(compressed);
    return ok;
}

/* Embed an optional source PNG without interpreting or resampling its pixels.
   Check its dimensions. The caller owns the image ID to file association. */
static int backdrop(FILE *out, FILE *image, const AxReference *r) {
    unsigned char head[24] = {137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
    unsigned char actual[24];
    be32(head+16, r->width);
    be32(head+20, r->height);
    if (fread(actual, 1, sizeof actual, image) != sizeof actual ||
        memcmp(head, actual, sizeof head)) return 0;
    static const char digits[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    fputs("<image width=\"100%\" height=\"100%\" href=\"data:image/png;base64,", out);
    unsigned char buf[3];
    for (size_t i = 0;; ++i) {
        size_t n;
        if (i < 8) {
            memcpy(buf, actual+3*i, 3);
            n = 3;
        } else {
            buf[1] = buf[2] = 0;
            n = fread(buf, 1, 3, image);
            if (!n) break;
        }
        fputc(digits[buf[0]>>2], out);
        fputc(digits[((buf[0]&3)<<4)|(buf[1]>>4)], out);
        fputc(n < 2 ? '=' : digits[((buf[1]&15)<<2)|(buf[2]>>6)], out);
        fputc(n < 3 ? '=' : digits[buf[2]&63], out);
    }
    fputs("\"/>\n", out);
    return !ferror(image) && !ferror(out);
}

/* Wireframe only. Never infer visibility from the order of SVG elements. */
static int layer(FILE *file, const AxSpan *s, const AxReference *r, const char *ink,
                 AxPose pose, AxPoint anchor) {
    double u[MAX_ROWS], v[MAX_ROWS];
    unsigned rows, cols;
    material_grid(s, 16, 5, u, v, &rows, &cols);
    fprintf(file, "<g fill=\"none\" stroke=\"%s\"><path opacity=\".6\" d=\"", ink);
    AxPixel previous[MAX_ROWS];
    for (unsigned i = 0; i < rows; ++i) {
        AxProfile profile;
        AxSection ref = {s->id, s->revision, u[i], s->state};
        if (ax_profile(s, ref, &profile) != AX_OK) return 0;
        AxPixel left = {0};
        for (unsigned j = 0; j < cols; ++j) {
            AxPoint p;
            AxPixel pixel;
            if (ax_evaluate(&profile, v[j], &p) != AX_OK ||
                ax_project(r, ax_pose_point(pose,ax_sub(p,anchor)), &pixel) != AX_OK) return 0;
            if (j) fprintf(file, "M%.12g %.12gL%.12g %.12g", left.x, left.y, pixel.x, pixel.y);
            if (i) fprintf(file, "M%.12g %.12gL%.12g %.12g",
                           previous[j].x, previous[j].y, pixel.x, pixel.y);
            previous[j] = left = pixel;
        }
    }
    fputs("\"/>\n", file);
    for (unsigned i = 0; i < AX_POINTS && s->points[i].mode; ++i) {
        AxPoint p;
        AxPixel pixel;
        if (ax_point(s, s->points[i].u.station, s->points[i].v, &p) != AX_OK ||
            ax_project(r, ax_pose_point(pose,ax_sub(p,anchor)), &pixel) != AX_OK) return 0;
        fprintf(file, "<circle cx=\"%.17g\" cy=\"%.17g\" r=\"5\" stroke-width=\"3\"/>\n",
                pixel.x, pixel.y);
    }
    fputs("</g>\n", file);
    return !ferror(file);
}

static int start_comparison(FILE *file, const AxReference *r, FILE *image, const char *legend) {
    if (!r->image) return 0;
    fprintf(file, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%" PRIu32
            "\" height=\"%" PRIu32 "\" viewBox=\"0 0 %" PRIu32 " %" PRIu32 "\">\n"
            "<title>Image %" PRIu64 " | %s | visibility unknown</title>\n",
            r->width, r->height, r->width, r->height, r->image, legend);
    if (image && !backdrop(file, image, r)) return 0;
    return 1;
}

static int finish_comparison(FILE *file, const AxReference *r) {
    if (r->guide)
        fprintf(file, "<path stroke=\"#ce0774\" stroke-width=\"2\" d=\"M%.17g %.17gL%.17g %.17g\"/>\n",
                r->x0, r->y0, r->x1, r->y1);
    return fputs("</svg>\n", file) >= 0 && !ferror(file);
}

int ax_compare(FILE *file, const AxSpan *s, const AxSpan *next, FILE *image) {
    if (!file || ax_validate(s) != AX_OK || (next && ax_validate(next) != AX_OK)) return 0;
    const AxReference *r = next ? &next->reference : &s->reference;
    AxPose pose = ax_identity_pose();
    AxPoint origin = {0};
    return start_comparison(file,r,image,"blue accepted, orange proposed") &&
           layer(file,s,r,"#087ad9",pose,origin) &&
           (!next || layer(file,next,r,"#ed6200",pose,origin)) &&
           finish_comparison(file,r);
}

static int scene_layer(FILE *file, AxScene scene, const AxReference *ref) {
    AxDesignInfo info;
    if (ax_design_info(scene,&info) != AX_OK) return 0;
    for (size_t i = 0; i < info.occurrences; ++i) {
        AxOccurrence o;
        AxSpan local;
        AxPose pose;
        AxPoint anchor;
        if (scene.edit) {
            uint32_t effects;
            if (ax_design_occurrence(scene,i,&o,&effects) != AX_OK) return 0;
            if (!(effects & (AX_ADDED | AX_SHAPE_CHANGED | AX_PLACEMENT_CHANGED))) continue;
        }
        if (ax_scene_part(scene,i,&o,&local) != AX_OK ||
            !frame(scene,info.attachments,&o,&pose,&anchor) ||
            !layer(file,&local,ref,scene.edit ? "#ed6200" : "#087ad9",pose,anchor)) return 0;
    }
    return 1;
}

int ax_compare_scene(FILE *file, AxScene scene, FILE *image) {
    AxReference ref;
    if (!file || ax_scene_reference(scene,&ref) != AX_OK) return 0;
    if (!start_comparison(file,&ref,image,"blue accepted, orange proposed") ||
        !scene_layer(file,(AxScene){scene.design,NULL},&ref) ||
        (scene.edit && !scene_layer(file,scene,&ref))) return 0;
    AxPixel start, hit;
    if (ax_fit_pixels(scene.edit,&start,&hit)) {
        fprintf(file,"<g fill=\"none\" stroke-width=\"3\">"
                "<circle cx=\"%.17g\" cy=\"%.17g\" r=\"8\" stroke=\"#087ad9\"/>"
                "<circle cx=\"%.17g\" cy=\"%.17g\" r=\"5\" stroke=\"#ed6200\"/></g>\n",
                start.x,start.y,hit.x,hit.y);
    }
    return finish_comparison(file,&ref);
}

/* Move the labels, never the predictions. Try nearby positions on both
   sides of a cluster before moving farther away. */
typedef struct {
    AxPixel pixel;
    uint64_t id;
    double x, y, half_width;
} FitLabel;

static void place_label(FitLabel *labels, size_t count, size_t i,
                        const AxReference *r, double em) {
    FitLabel *label = labels+i;
    double w = label->half_width, h = .78*em;
    size_t best = SIZE_MAX;
    for (size_t row = 0; row <= count; ++row) {
        double dy = (1.9 + 1.8*row)*em;
        for (int k = 0; k < 6; ++k) {
            double dx = (k/2 == 0 ? 1 : k/2 == 1 ? -1 : 0)*(w+.8*em);
            double x = fmax(w,fmin(r->width-w,label->pixel.x+dx));
            double y = fmax(h,fmin(r->height-h,label->pixel.y+(k%2 ? dy : -dy)));
            size_t overlaps = 0;
            for (size_t j = 0; j < count; ++j) {
                const FitLabel *q = labels+j;
                if (fabs(x-q->pixel.x) < w+.55*em && fabs(y-q->pixel.y) < h+.55*em)
                    ++overlaps;
                if (j < i && fabs(x-q->x) < w+q->half_width+.15*em &&
                    fabs(y-q->y) < 2*h+.15*em) ++overlaps;
            }
            if (overlaps < best) {
                best = overlaps;
                label->x = x;
                label->y = y;
                if (!best) return;
            }
        }
    }
}

int ax_write_predictions(FILE *file, const AxReference *r,
                         const AxFitComparison *comparison, const AxPixel *pixels,
                         size_t count, uint64_t first_id, FILE *image) {
    if (!file || !r || !comparison || !comparison->point.state || !pixels || !count) return 0;
    if (!start_comparison(file,r,image,"predicted positions by fit ID")) return 0;
    AxLocation at = comparison->point;
    fprintf(file,"<g data-occurrence=\"%" PRIu64 "\" data-definition=\"%" PRIu64
            "\" data-u=\"%.17g\" data-v=\"%.17g\">\n",at.occurrence,at.definition,at.u,at.v);

    double side = fmin(r->width,r->height);
    double em = fmin(side/12,fmax(13,side/50));
    FitLabel *labels = calloc(count,sizeof *labels);
    if (!labels) return 0;
    size_t n = 0;
    for (size_t i = 0; i < count; ++i) {
        if (!pixels[i].depth) continue;
        uint64_t id = first_id+i;
        int digits = snprintf(NULL,0,"%" PRIu64,id);
        labels[n++] = (FitLabel){.pixel=pixels[i],.id=id,.half_width=(1.75+.32*digits)*em};
    }
    for (size_t i = 0; i < n; ++i) place_label(labels,n,i,r,em);

    /* Open centres leave the source visible. A dark outline keeps the
       coloured leaders readable on light and dark parts of a photograph. */
    static const char *const inks[] = {"#50e5ff","#ffbd49","#f49dff","#8ef595","#ff8787"};
    for (size_t i = 0; i < n; ++i) {
        const FitLabel *l = labels+i;
        const char *ink = inks[l->id % (sizeof inks / sizeof *inks)];
        double x = l->pixel.x, y = l->pixel.y;
        double dx = l->x-x, dy = l->y-y, length = hypot(dx,dy);
        double radius = .32*em;
        fprintf(file,"<g data-fit=\"%" PRIu64 "\" fill=\"none\">",l->id);
        for (int pass = 0; pass < 2; ++pass) {
            fprintf(file,"<g stroke=\"%s\" stroke-width=\"%.6g\">",
                    pass ? ink : "#101826",em*(pass ? .12 : .24));
            if (length > radius)
                fprintf(file,"<path d=\"M%.17g %.17gL%.17g %.17g\"/>",
                        x+radius*dx/length,y+radius*dy/length,l->x,l->y);
            fprintf(file,"<circle cx=\"%.17g\" cy=\"%.17g\" r=\"%.6g\"/></g>",x,y,radius);
        }
        fputs("</g>\n",file);
    }
    fprintf(file,"<g font-family=\"monospace\" font-weight=\"bold\" font-size=\"%.6g\""
            " text-anchor=\"middle\">\n",em);
    for (size_t i = 0; i < n; ++i) {
        const FitLabel *l = labels+i;
        const char *ink = inks[l->id % (sizeof inks / sizeof *inks)];
        fprintf(file,"<rect x=\"%.8g\" y=\"%.8g\" width=\"%.8g\" height=\"%.8g\""
                " rx=\"%.6g\" fill=\"#101826\" stroke=\"%s\" stroke-width=\"%.6g\"/>"
                "<text x=\"%.8g\" y=\"%.8g\" fill=\"%s\">Fit %" PRIu64 "</text>\n",
                l->x-l->half_width,l->y-.78*em,2*l->half_width,1.56*em,
                .4*em,ink,.1*em,l->x,l->y+.34*em,ink,l->id);
    }
    free(labels);
    return fputs("</g></g></svg>\n",file) >= 0 && !ferror(file);
}

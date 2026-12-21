#include "projection.h"
#include "vector.h"
#include <float.h>

/* Check independence of the three spatial rows without depending on the
   arbitrary common scale of Q. Calibration quality is external evidence. */
int ax_check_reference(const AxReference *r) {
    if (!r) return AX_INVALID;
    if (!r->image) return AX_NO_CAMERA;
    if (!r->width || !r->height) return AX_INVALID;
    double m[3][3];
    for (int i = 0; i < 3; ++i) {
        const double *q = r->q[i];
        for (int j = 0; j < 4; ++j)
            if (!isfinite(q[j])) return AX_NUMERIC;
        double scale = fmax(fabs(q[0]), fmax(fabs(q[1]), fabs(q[2])));
        if (!scale) return AX_INVALID;
        for (int j = 0; j < 3; ++j) m[i][j] = q[j]/scale;
    }
    double *a = m[0], *b = m[1], *c = m[2];
    double det = a[0]*(b[1]*c[2]-b[2]*c[1]) + a[1]*(b[2]*c[0]-b[0]*c[2])
               + a[2]*(b[0]*c[1]-b[1]*c[0]);
    if (fabs(det) <= 64*DBL_EPSILON) return AX_NUMERIC;
    if (!r->guide) return AX_OK;
    if (!(r->x0 >= 0 && r->x0 <= r->width && r->y0 >= 0 && r->y0 <= r->height &&
          r->x1 >= 0 && r->x1 <= r->width && r->y1 >= 0 && r->y1 <= r->height))
        return AX_INVALID;
    return r->x0 == r->x1 && r->y0 == r->y1 ? AX_INVALID : AX_OK;
}

static long double row(const double *q, AxPoint p) {
    return (long double)q[0]*p.x + (long double)q[1]*p.y +
           (long double)q[2]*p.z + q[3];
}

int ax_project(const AxReference *r, AxPoint p, AxPixel *out) {
    if (!out || !ax_finite(p)) return AX_INVALID;
    int status = ax_check_reference(r);
    if (status != AX_OK) return status;
    long double depth = row(r->q[2], p);
    if (!isfinite(depth) || depth > DBL_MAX) return AX_NUMERIC;
    if (depth <= 0) return AX_BEHIND;
    long double x = row(r->q[0], p)/depth, y = row(r->q[1], p)/depth;
    if (!(fabsl(x) <= DBL_MAX && fabsl(y) <= DBL_MAX) || (double)depth == 0)
        return AX_NUMERIC;
    *out = (AxPixel){(double)x, (double)y, (double)depth};
    return AX_OK;
}

/* One observed point and one guide define one plane equation for all
   possible controls, independent of how many placements contribute. */
int ax_guide_plane(const AxReference *r, AxPoint p, AxGuideStep *out) {
    AxPixel start;
    int status = ax_project(r, p, &start);
    if (status != AX_OK) return status;
    if (!r->guide) return AX_NO_GUIDE;
    /* The image line g passes through both marks. Q^T g is the plane
       through their rays. Scale the line by its length in pixels. */
    long double dx = (long double)r->x1-r->x0, dy = (long double)r->y1-r->y0;
    long double length = hypotl(dx, dy);
    if (length <= DBL_EPSILON*fmax(r->width, r->height)) return AX_NUMERIC;
    dx /= length;
    dy /= length;
    long double plane[4];
    for (int j = 0; j < 4; ++j)
        plane[j] = dx*(r->q[1][j]-(long double)r->y0*r->q[2][j])
                 - dy*(r->q[0][j]-(long double)r->x0*r->q[2][j]);
    long double n = hypotl(plane[0], hypotl(plane[1], plane[2]));
    long double gap = plane[0]*p.x+plane[1]*p.y+plane[2]*p.z+plane[3];
    if (!(n > 0) || !isfinite(n) || !isfinite(gap)) return AX_NUMERIC;
    *out = (AxGuideStep){.dx=dx,.dy=dy,.length=length,.start=start,.norm=n,.gap=gap,
                         .normal={plane[0],plane[1],plane[2]}};
    return AX_OK;
}

typedef struct { long double dir[3], scale, step; } GuideMotion;

static int guide_motion(const AxGuideStep *g, AxPoint d, GuideMotion *out) {
    if (!ax_finite(d)) return AX_INVALID;
    double m = fmax(fabs(d.x), fmax(fabs(d.y), fabs(d.z)));
    long double scale = m ? m : 1;
    long double dir[3] = {d.x/scale, d.y/scale, d.z/scale};

    long double speed = g->normal[0]*dir[0]+g->normal[1]*dir[1]+g->normal[2]*dir[2];
    if (!isfinite(speed)) return AX_NUMERIC;
    if (speed == 0) {
        if (g->gap == 0) return AX_AMBIGUOUS;
        return m ? AX_PARALLEL : AX_NO_EFFECT;
    }
    if (fabsl(speed) <= sqrt(DBL_EPSILON)*g->norm*hypotl(dir[0],hypotl(dir[1],dir[2])))
        return AX_NUMERIC;
    *out = (GuideMotion){{dir[0],dir[1],dir[2]},scale,-g->gap/speed};
    return AX_OK;
}

int ax_check_segment(const AxReference *r, AxPoint result, AxGuideStep *g) {
    long double dx = g->dx, dy = g->dy, length = g->length;
    AxPixel hit;
    int status = ax_project(r, result, &hit);
    if (status != AX_OK) return status;
    long double u = (long double)hit.x-r->x0, v = (long double)hit.y-r->y0;
    long double along = u*dx + v*dy;
    if ((along < 0 || along > length) &&
        !(hit.x == r->x1 && hit.y == r->y1)) return AX_OUTSIDE;
    /* Decline a numerically lost intersection. This is a roundoff guard,
       not an author-specified image tolerance. */
    if (fabsl(v*dx-u*dy) > 128*DBL_EPSILON*fmax(r->width, r->height))
        return AX_NUMERIC;
    g->hit = hit;
    return AX_OK;
}

int ax_intersect(const AxReference *r, AxPoint p, AxPoint d, AxPoint *out) {
    if (!out || (!d.x && !d.y && !d.z)) return AX_INVALID;
    AxGuideStep g;
    GuideMotion m;
    int status = ax_guide_plane(r,p,&g);
    if (status == AX_OK) status = guide_motion(&g,d,&m);
    if (status != AX_OK) return status;
    long double x = p.x+m.step*m.dir[0], y = p.y+m.step*m.dir[1], z = p.z+m.step*m.dir[2];
    if (!(fabsl(x) <= DBL_MAX && fabsl(y) <= DBL_MAX && fabsl(z) <= DBL_MAX))
        return AX_NUMERIC;
    AxPoint result = {(double)x, (double)y, (double)z};
    status = ax_check_segment(r, result, &g);
    if (status == AX_OK) *out = result;
    return status;
}

int ax_dimension_on_guide(const AxGuideStep *guide, AxPoint per_mm, double current,
                          int signed_value, double *out) {
    GuideMotion m;
    int status = guide_motion(guide,per_mm,&m);
    if (status != AX_OK) return status;
    long double value = current + m.step/m.scale;
    if (!value || (!signed_value && value < 0)) return AX_INVALID;
    if (!(fabsl(value) <= DBL_MAX) || (double)value == 0) return AX_NUMERIC;
    *out = (double)value;
    return AX_OK;
}

int ax_fit_radius(const AxSpan *s, AxSection point, double v,
                  AxSection owner, AxProposal *out) {
    if (!out) return AX_INVALID;
    AxRadiusResponse response;
    int status = ax_radius_response(s, point, v, owner, &response);
    if (status != AX_OK) return status;
    if (ax_is_preview(s)) return AX_STALE;
    AxPoint p;
    status = ax_point(s, point.u, v, &p);
    if (status != AX_OK) return status;
    AxGuideStep g;
    double radius;
    status = ax_guide_plane(&s->reference,p,&g);
    if (status == AX_OK)
        status = ax_dimension_on_guide(&g,response.per_mm,response.radius,0,&radius);
    if (status != AX_OK) return status;

    /* Re-evaluate the actual proposal with the rounded radius, all retained
       decisions and the same camera. No extra point correction is installed. */
    AxProposal candidate;
    status = ax_radius(s, owner, radius, &candidate);
    if (status != AX_OK) return status;
    status = ax_point(&candidate.after, point.u, v, &p);
    if (status == AX_OK) status = ax_check_segment(&s->reference, p, &g);
    if (status != AX_OK) return status;
    *out = candidate;
    return AX_OK;
}

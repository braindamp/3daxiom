#include "axiom.h"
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

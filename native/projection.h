#ifndef AX_PROJECTION_INTERNAL_H
#define AX_PROJECTION_INTERNAL_H
#include "axiom.h"

/* Reuse the normalised finite segment when checking the realised candidate. */
typedef struct {
    long double dx, dy, length;
    long double dir[3], scale, step;
    AxPixel start, hit;
} AxGuideStep;

int ax_radius_on_guide(const AxReference *ref, AxPoint position,
                       AxRadiusResponse response, AxGuideStep *step, double *out);
int ax_check_segment(const AxReference *ref, AxPoint result, AxGuideStep *step);
#endif

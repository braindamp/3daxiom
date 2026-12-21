#ifndef AX_PROJECTION_INTERNAL_H
#define AX_PROJECTION_INTERNAL_H
#include "axiom.h"

/* Reuse the normalised finite segment when checking the realised candidate. */
typedef struct {
    long double dx, dy, length;
    long double normal[3], norm, gap;
    AxPixel start, hit;
} AxGuideStep;

int ax_guide_plane(const AxReference *ref, AxPoint position, AxGuideStep *out);
int ax_dimension_on_guide(const AxGuideStep *guide, AxPoint per_mm, double current,
                          int signed_value, double *out);
int ax_check_segment(const AxReference *ref, AxPoint result, AxGuideStep *step);
#endif

#ifndef AX_VIEW_H
#define AX_VIEW_H

#include "axiom.h"
#include <stdio.h>

typedef struct AxView AxView;

/* Orthographic snapshot, 128..2048 pixels square. The eye orbits from +X
   towards +Y in azimuth, and towards +Z in elevation. Both angles must be
   finite. Returns NULL on failure, including a projection with no visible
   pixel centres. The caller tracks the originating span and revision. */
AxView *ax_render(const AxSpan *span, unsigned size, double azimuth_deg,
                  double elevation_deg);
void ax_free_view(AxView *view);

/* Top-left origin, zero-based x right and y down. Returns the frontmost
   tessellated material coordinates at the pixel centre, an approximation
   on curved spans. Returns 0 on background or error, leaving outputs alone. */
int ax_pick(const AxView *view, unsigned x, unsigned y, double *u, double *v);

/* Writers return 1 on success. Caller owns, flushes and closes the stream.
   Open the PNG in binary mode. OBJ uses the C numeric locale, millimetres,
   triangle winding along du cross dv and one material UV per vertex.
   steps (2..512) is the nominal number of subdivisions per axis. The u
   grid also respects both limits and the station of an active edit. */
int ax_write_png(const AxView *view, FILE *file);
int ax_write_obj(const AxSpan *span, unsigned steps, FILE *file);

#endif

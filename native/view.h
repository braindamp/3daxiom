#ifndef AX_VIEW_H
#define AX_VIEW_H

#include "axiom_design.h"
#include <stdio.h>

typedef struct AxView AxView;

/* Orthographic snapshot, 128..2048 pixels square. The eye orbits from +X
   towards +Y in azimuth, and towards +Z in elevation. Both angles must be
   finite. Returns NULL on failure, including a projection with no visible
   pixel centres. The caller tracks the originating span and revision. */
AxView *ax_render(const AxSpan *span, unsigned size, double azimuth_deg,
                  double elevation_deg);
/* One orthographic frame over all placed occurrences. The snapshot
   owns its grids and does not borrow the design or a pending edit. */
AxView *ax_render_scene(AxScene scene, unsigned size, double azimuth_deg,
                        double elevation_deg);
void ax_free_view(AxView *view);

/* Render a sampled mathematical surface with matte directional shading.
   xyz holds (steps+1)^2 triples in u-major order, v varying fastest.
   light points towards the source in world axes. RGB channels are 0..255.
   The caller retains the samples. Returns 1 after closing the PNG. */
int ax_surface_png(const double *xyz, unsigned steps, unsigned size,
                   double azimuth_deg, double elevation_deg, AxPoint light,
                   AxPoint rgb, const char *path);

/* Single-span views only. Top-left origin, zero-based x right and y down. Returns the frontmost
   tessellated material coordinates at the pixel centre, an approximation
   on curved spans. Returns 0 on background or error, leaving outputs alone. */
int ax_pick(const AxView *view, unsigned x, unsigned y, double *u, double *v);

/* A local continuous hit or the original mesh estimate. Both gaps measure
   the continuous surface against the pixel centre in the rendered camera.
   The frontmost triangle supplies the seed. Visibility of the continuous
   point is not certified. Returns 0 on miss or mismatched source. */
typedef struct {
    AxSection section;
    double v;
    AxPoint position;
    double seed_u, seed_v, seed_gap_px, gap_px;
    int refined;
} AxPick;
int ax_pick_surface(const AxView *view, const AxSpan *span,
                    unsigned x, unsigned y, AxPick *out);

/* Pick against the exact rendered design or preview. Position is in
   world mm. Only an accepted location can initiate a design edit. */
typedef struct {
    AxLocation location;
    AxPoint position;
    double seed_u, seed_v, seed_gap_px, gap_px;
    int refined;
} AxScenePick;
int ax_pick_scene(const AxView *view, AxScene scene,
                  unsigned x, unsigned y, AxScenePick *out);

/* Continuous undistorted source coordinates in the design calibration.
   Pixel (i,j) has centre (i+0.5,j+0.5). No inspection render required.
   A hit predicts the nearest sampled model surface at positive depth.
   Correspondence and visibility in the photograph remain unconfirmed. */
int ax_pick_image(AxScene scene, double x, double y, AxScenePick *out);

/* Writers return 1 on success. Caller owns, flushes and closes the stream.
   Open PNG in binary mode. The comparison SVG uses one fixed camera,
   optionally with a source PNG. The wireframe establishes no visibility. */
int ax_write_png(const AxView *view, FILE *file);
int ax_compare(FILE *file, const AxSpan *accepted, const AxSpan *proposed,
               FILE *background);
/* The scene reference supplies one world camera for both layers.
   With an edit, overlay the occurrences whose geometry or placement changes. */
int ax_compare_scene(FILE *file, AxScene scene, FILE *background);
/* Label the predictions from a single comparison in calibrated pixels.
   Pass the full original list length and the ID of its first fit. Zero
   depth skips a fit without renumbering the others. No geometry queries. */
int ax_write_predictions(FILE *file, const AxReference *reference,
                         const AxFitComparison *comparison, const AxPixel *pixels,
                         size_t count, uint64_t first_id, FILE *background);
/* OBJ uses the C numeric locale, millimetres, triangle winding along du
   cross dv and one UV per vertex. Both axes include response knots. */
int ax_write_obj(const AxSpan *span, unsigned steps, FILE *file);

#endif

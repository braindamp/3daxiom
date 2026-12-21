#ifndef THREEDAXIOM_DESIGN_H
#define THREEDAXIOM_DESIGN_H

#include "axiom.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A scene borrows the design and optionally one immutable pending edit.
   Pass (AxScene){design, NULL} to inspect the accepted state. */
typedef struct AxDesign AxDesign;
typedef struct AxDesignEdit AxDesignEdit;
typedef struct { const AxDesign *design; const AxDesignEdit *edit; } AxScene;
typedef struct {
    uint64_t id, revision, state;
    size_t definitions, occurrences, attachments;
} AxDesignInfo;

/* Columns of a proper rotation followed by world translation in mm. */
typedef struct { AxPoint x, y, z, translation; } AxPose;
AxPose ax_identity_pose(void);
typedef struct {
    uint64_t id, definition;
    AxPose pose;
    double radius; /* absolute local radius only when has_radius is set */
    AxOrigin origin;
    uint32_t has_radius;
} AxOccurrence;
typedef struct {
    uint64_t state, occurrence, definition;
    double u, v;
} AxLocation;

/* The two material addresses own the relation. The local anchor and
   shared world point are derived for this scene, never persisted. */
typedef struct {
    uint64_t child, parent; /* zero parent denotes a free occurrence */
    double u, v, parent_u, parent_v;
    AxPoint anchor, world;
} AxAttachment;

/* Per-occurrence preview effects. Shape means the effective base changes,
   even when a retained decision keeps the observed point stationary. */
enum {
    AX_ADDED = 1, AX_PLACEMENT_CHANGED = 2, AX_SHAPE_CHANGED = 4,
    AX_OWNER_CHANGED = 8, AX_RADIUS_MASKED = 16, AX_ORIGIN_CHANGED = 32,
    AX_ATTACHMENT_CHANGED = 64
};

int ax_design_create(uint64_t id, AxDesign **out);
void ax_design_free(AxDesign *design);
void ax_edit_free(AxDesignEdit *edit);
int ax_design_info(AxScene scene, AxDesignInfo *out);
int ax_design_occurrence(AxScene scene, size_t index, AxOccurrence *out,
                         uint32_t *effects); /* effects optional */
/* Read the shared definition, including any pending shared edit. */
int ax_design_definition(AxScene scene, uint64_t id, AxSpan *out);
int ax_locate(AxScene scene, uint64_t occurrence, double u, double v, AxLocation *out);
/* Resolve the selected placement and its local decisions directly. */
int ax_occurrence_at(AxScene scene, AxLocation at, AxOccurrence *out);
int ax_design_attachment(AxScene scene, uint64_t child, AxAttachment *out);
/* World motion in mm per mm of shared cylinder radius or signed height.
   Includes every occurrence along the chain, including repeated definitions. */
int ax_world_cylinder_response(AxScene scene, AxLocation at, AxLocation owner,
                               AxCylinderResponse *out);
int ax_world_radius_response(AxScene scene, AxLocation at, AxLocation owner,
                             AxRadiusResponse *out);
/* The scene owns one world camera and optional finite guide. A zero
   image in the returned reference means no calibration has been supplied. */
int ax_scene_reference(AxScene scene, AxReference *out);
int ax_design_project(AxScene scene, AxLocation at, AxPixel *out);
int ax_world_point(AxScene scene, AxLocation at, AxPoint *out);
/* The same material address on every occurrence of this definition,
   in occurrence order. The scene occurrence count is sufficient capacity.
   Use the returned positions and their own handles only on success. */
typedef struct { AxLocation location; AxPoint position; } AxPlacedPoint;
int ax_family_points(AxScene scene, AxLocation at, AxPlacedPoint *out,
                     size_t capacity, size_t *count);
int ax_world_differential(AxScene scene, AxLocation at, AxDifferential *out);
int ax_world_normal(AxScene scene, AxLocation at, AxPoint *out);

/* Proposals own the changed inputs and resolved joins. Free individually
   returned edits with ax_edit_free, including after acceptance.
   IDs are nonzero and unique within each kind.
   Supply an accepted definition once, then NULL to reuse its ID. */
int ax_design_add(const AxDesign *design, const AxSpan *definition,
                  AxOccurrence occurrence, AxDesignEdit **out);
/* Child translation follows the two points until explicitly detached.
   Orient supplies the three world axes and leaves translation ownership intact. */
int ax_design_attach(const AxDesign *design, AxLocation child, AxLocation parent,
                     AxDesignEdit **out);
int ax_design_detach(const AxDesign *design, AxLocation child, AxDesignEdit **out);
int ax_design_orient(const AxDesign *design, AxLocation at, AxPoint x, AxPoint y,
                     AxPoint z, AxDesignEdit **out);
int ax_design_pose(const AxDesign *design, AxLocation at, AxPose pose, AxDesignEdit **out);
int ax_design_move(const AxDesign *design, AxLocation at, AxPoint destination,
                   AxDesignEdit **out);
int ax_design_reference(const AxDesign *design, AxReference reference, AxDesignEdit **out);
/* Fit the selected point once by editing the owner's shared radius or height.
   The owner may be a different occurrence anywhere along the chain. */
int ax_design_fit_radius(const AxDesign *design, AxLocation point, AxLocation owner,
                         AxDesignEdit **out);
int ax_design_fit_height(const AxDesign *design, AxLocation point, AxLocation owner,
                         AxDesignEdit **out);
enum { AX_SHARED_RADIUS, AX_SHARED_HEIGHT };
typedef struct {
    AxLocation owner;
    uint32_t dimension;
    double current, proposed;
    AxPoint per_mm;
    AxDesignEdit *edit;
} AxGuideFit;
/* One validated, nontrivial edit per feasible shared input. The returned
   list owns its edits. Inspect or accept one directly before freeing the list.
   AX_OK with count zero means no single shared input offered a fit. */
int ax_design_fits(const AxDesign *design, AxLocation point, AxGuideFit **out, size_t *count);
void ax_free_fits(AxGuideFit *fits, size_t count);
/* Compare at least two prepared fits in their common image. Supply accepted
   addresses, or zero addresses to sample affected parts beyond the fitted
   point. Maximise the closest pair's pixel distance, then the widest pair's.
   The caller provides one pixel per fit in list order. A zero point.state on
   success means no candidate projected inside every frame. Visibility unknown. */
typedef struct {
    AxLocation point;
    size_t candidate; /* supplied index, or SIZE_MAX for automatic selection */
    size_t closest[2]; /* zero-based fit indices */
    double min_px, max_px;
} AxFitComparison;
int ax_distinguish_fits(const AxDesign *design, const AxGuideFit *fits, size_t count,
                        const AxLocation *points, size_t npoints,
                        AxFitComparison *out, AxPixel *pixels);
/* Transient evidence borrows one prepared list and its accepted design.
   Release it before freeing either. Fit indices always refer to the full list. */
typedef struct AxFitEvidence AxFitEvidence;
int ax_fit_evidence_create(const AxDesign *design, const AxGuideFit *fits, size_t count,
                           AxFitEvidence **out);
void ax_fit_evidence_free(AxFitEvidence *evidence);
/* One revisable mark per accepted material address. Rebinding moves its
   coordinates and tolerance to another address. Optional gaps_px takes
   count entries in original order, infinity for no in-frame projection. */
int ax_match_fits(AxFitEvidence *evidence, AxLocation point, double x, double y,
                  double tolerance_px, double *gaps_px);
int ax_fit_tolerance(AxFitEvidence *evidence, AxLocation point, double tolerance_px);
int ax_rebind_fit_mark(AxFitEvidence *evidence, AxLocation from, AxLocation to,
                       double *gaps_px);
int ax_remove_fit_mark(AxFitEvidence *evidence, AxLocation point);
size_t ax_compatible_count(const AxFitEvidence *evidence);
int ax_fit_compatible(const AxFitEvidence *evidence, size_t index);
/* Rank only fits consistent with every mark. Automatic sampling skips
   marked addresses. Borrowed pixels are indexed by original fit, with
   depth zero for excluded fits. Valid until the next search, evidence
   change or release.
   Fewer than two compatible fits or no common projection gives zero state. */
int ax_distinguish_remaining(AxFitEvidence *evidence, const AxLocation *points,
                             size_t npoints, AxFitComparison *out, const AxPixel **pixels);
/* Returns 1 for a fit proposal. Both pixels refer to the same material
   address in the design image. No live correspondence is retained. */
int ax_fit_pixels(const AxDesignEdit *edit, AxPixel *before, AxPixel *after);
int ax_shared_radius(const AxDesign *design, AxLocation at, double radius, AxDesignEdit **out);
int ax_shared_height(const AxDesign *design, AxLocation at, double height, AxDesignEdit **out);
int ax_local_radius(const AxDesign *design, AxLocation at, double radius,
                    AxOrigin origin, AxDesignEdit **out);
int ax_inherit_radius(const AxDesign *design, AxLocation at, AxDesignEdit **out);
int ax_design_accept(AxDesign *design, const AxDesignEdit *edit);

#ifdef __cplusplus
}
#endif
#endif

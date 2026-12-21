#ifndef AX_DESIGN_INTERNAL_H
#define AX_DESIGN_INTERNAL_H
#include "axiom_design.h"

struct AxDesign {
    AxDesignInfo info;
    AxReference reference; /* world to image, independent of definition cameras */
    AxSpan *definitions;
    AxOccurrence *occurrences;
    AxAttachment *joins; /* parents before children */
};

/* Transient input for local inspection only. Never publish this span
   as a definition or return a span handle for it. */
int ax_scene_part(AxScene scene, size_t index, AxOccurrence *part, AxSpan *local);
AxPoint ax_pose_point(AxPose pose, AxPoint p);

/* Used only while reconstructing a design from an unpublished record. */
int ax_design_restore(AxDesign *design);

#endif

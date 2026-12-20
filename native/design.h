#ifndef AX_DESIGN_INTERNAL_H
#define AX_DESIGN_INTERNAL_H
#include "axiom_design.h"

struct AxDesign {
    AxDesignInfo info;
    AxSpan *definitions;
    AxOccurrence *occurrences;
};

/* Used only while reconstructing a design from an unpublished record. */
int ax_design_restore(AxDesign *design);

#endif

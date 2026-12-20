#ifndef THREEDAXIOM_DOCUMENT_H
#define THREEDAXIOM_DOCUMENT_H

#include <stdio.h>
#include "axiom_design.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One ASCII document per stream, LC_NUMERIC=C. Caller owns the stream.
   Return 1 on success. A failed load leaves out unchanged. */
int ax_save(FILE *file, const AxSpan *span);
int ax_load(FILE *file, AxSpan *out);
/* Separate envelope for accepted designs. Release a loaded design with
   ax_design_free. The existing span documents retain their own framing. */
int ax_design_save(FILE *file, const AxDesign *design);
int ax_design_load(FILE *file, AxDesign **out);

#ifdef __cplusplus
}
#endif
#endif

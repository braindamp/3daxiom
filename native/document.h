#ifndef THREEDAXIOM_DOCUMENT_H
#define THREEDAXIOM_DOCUMENT_H

#include <stdio.h>
#include "axiom.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One ASCII document per stream, LC_NUMERIC=C. Caller owns the stream.
   Return 1 on success. A failed load leaves out unchanged. */
int ax_save(FILE *file, const AxSpan *span);
int ax_load(FILE *file, AxSpan *out);

#ifdef __cplusplus
}
#endif
#endif

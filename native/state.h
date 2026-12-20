#ifndef AX_STATE_H
#define AX_STATE_H
#include <stdint.h>

/* One transient identity space across spans, designs and their previews. */
int ax_new_state(uint64_t *state, int preview);
#endif

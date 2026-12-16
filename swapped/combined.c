#include <stdint.h>
#include "controller.c"
EXPORTED int step_covered(void *ptr, const Cell *row, Cell *out, uint64_t *bits) {
    int ok = step_impl(ptr,row,out);
    if (ok == 1 && !((RunState *)ptr)->delta)
        collect_committed((Runtime *)ptr,bits);
    return ok;
}

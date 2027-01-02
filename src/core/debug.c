#include "include/core/debug.h"

// *************************************
// Static data declarated.
// *************************************
static bool debug_mode = false;

// *************************************
// Public functions declarated.
// *************************************
bool debug_get(void) {
    return debug_mode;
}

void debug_toggle(void) {
    debug_mode = !debug_mode;
}

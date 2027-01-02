#ifndef CORE_DEBUG_H
#define CORE_DEBUG_H

#include <stdbool.h>

#if defined(__cplusplus)
extern "C" {
#endif

bool debug_get(void);
void debug_toggle(void);

#if defined(__cplusplus)
}
#endif

#endif // CORE_DEBUG_H

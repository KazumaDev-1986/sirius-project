#ifndef SIRIUS_GAME_H
#define SIRIUS_GAME_H

#include "utils.h"
#include "virtual_window.h"

typedef struct {
    VirtualWindow *virtual_window;
} Game;

#if defined(__cplusplus)
extern "C" {
#endif

Result game_create(void);
void game_run(Game *const game);
void game_destroy(Game **game_ptr);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_GAME_H

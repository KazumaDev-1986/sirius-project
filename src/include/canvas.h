#ifndef SIRIUS_CANVAS_H
#define SIRIUS_CANVAS_H

#include "config.h"
#include "include/rl/raylib.h"
#include "utils.h"

typedef struct {
    unsigned int buffer[SIRIUS_VIRTUAL_WINDOW_WIDTH * SIRIUS_VIRTUAL_WINDOW_HEIGHT];
    Texture texture;
} Canvas;

#if defined(__cplusplus)
extern "C" {
#endif

Result canvas_create(int width, int height, Color background);
void canvas_update(Canvas *const canvas);
void canvas_draw(const Canvas *const canvas);
void canvas_destroy(Canvas **canvas_ptr);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_CANVAS_H

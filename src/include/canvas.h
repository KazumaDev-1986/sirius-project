#ifndef SIRIUS_CANVAS_H
#define SIRIUS_CANVAS_H

#include "config.h"
#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/rl/raylib.h"
#include "utils.h"

typedef struct {
    Color buffer_color[SIRIUS_VIRTUAL_WINDOW_AREA];
    Texture texture;
    float zbuffer[SIRIUS_VIRTUAL_WINDOW_WIDTH];

} Canvas;

typedef struct {
    float height;
    int top;
    int start;
    int end;

} WallSlice;

#if defined(__cplusplus)
extern "C" {
#endif

Result canvas_create(int width, int height, Color background);
void canvas_update(Canvas *const canvas, const Map *const map, const RaycastCamera *const camera);
void canvas_draw(const Canvas *const canvas);
void canvas_destroy(Canvas **canvas_ptr);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_CANVAS_H

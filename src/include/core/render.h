#ifndef SIRIUS_RENDER_H
#define SIRIUS_RENDER_H

#include "include/config.h"
#include "include/map.h"
#include "include/player.h"
#include "include/rl/raylib.h"

#include "include/utils.h"

typedef struct {
    unsigned int cell_x;
    unsigned int cell_y;
    float distance;
    bool hit;
    bool hit_horizontal;

} RayHit;

typedef struct {
    Color buffer_color[SIRIUS_VIRTUAL_WINDOW_AREA];
    Texture texture;

} Render;

#if defined(__cplusplus)
extern "C" {
#endif
Result render_create(void);
void render_destroy(Render **render_ptr);
void render_update(Render *const render, const Map *const map, const Player *const player);
void render_draw(Render *const render);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RENDER_H

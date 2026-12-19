#ifndef SIRIUS_RAYCASTER_H
#define SIRIUS_RAYCASTER_H

#include "include/map.h"
#include "rl/raylib.h"

typedef struct {
    Vector2 direction;
    float distance;
    unsigned int hit_cell_x;
    unsigned int hit_cell_y;
    bool hit_horizontal;
    bool hit_door;
    bool hit_jamb;

} RayHit;

#if defined(__cplusplus)
extern "C" {
#endif
RayHit cast_ray(const Map *const map, Vector2 position, Vector2 direction, bool solid_doors);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RAYCASTER_H

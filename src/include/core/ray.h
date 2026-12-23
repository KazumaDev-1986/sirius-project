#ifndef SIRIUS_RAY_H
#define SIRIUS_RAY_H

#include "include/map.h"
typedef struct {
    unsigned int cell_x;
    unsigned int cell_y;
    float distance;
    bool hit;
    bool hit_horizontal;

} RayHit;

#if defined(__cplusplus)
extern "C" {
#endif

RayHit ray_cast(float pos_x, float pos_y, float dir_x, float dir_y, const Map *const map);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_RAY_H

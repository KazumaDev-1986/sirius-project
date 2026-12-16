#ifndef SIRIUS_RAYCAST_CAMERA_H
#define SIRIUS_RAYCAST_CAMERA_H

#include "include/rl/raylib.h"

typedef struct {
    Vector2 position;
    Vector2 direction;
    Vector2 plane;

} RaycastCamera;

#endif // SIRIUS_RAYCAST_CAMERA_H

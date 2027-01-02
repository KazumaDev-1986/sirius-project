#ifndef SIRIUS_PLAYER_H
#define SIRIUS_PLAYER_H

#include "include/core/map_loader.h"
#include "include/core/rl/raylib.h"
#include "include/utils.h"

typedef struct {
    Camera3D camera;
    float yaw;
    float pitch;
    Vector3 position;

    BoundingBox box;

} Player;

#if defined(__cplusplus)
extern "C" {
#endif
Result player_create(const Spawn *const spawn);
void player_destroy(Player **player_ptr);
void player_update(Player *const player);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_PLAYER_H

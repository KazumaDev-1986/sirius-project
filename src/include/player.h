#ifndef SIRIUS_PLAYER_H
#define SIRIUS_PLAYER_H

#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/utils.h"

typedef struct {
    RaycastCamera camera;
    bool is_moving;
    float pitch_px;

} Player;

#if defined(__cplusplus)
extern "C" {
#endif

Result player_create(Vector2 position, Vector2 direction);
void player_destroy(Player **player_ptr);
void player_update(Player *const player, const Map *const map);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_PLAYER_H

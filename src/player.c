#include "include/input_handler.h"
#include "include/player.h"
#include "include/raycast_camera.h"
#include "include/rl/raylib.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************
static void player_action_trigger(Player *const player);
static void player_rotate(RaycastCamera *const camera, float angle);

// *************************************
// Public functions implemented.
// *************************************
Result player_create(Vector2 position, Vector2 direction) {
    Result result = {};

    Player *player = MemAlloc(sizeof(Player));
    if (!player) {
        TraceLog(LOG_ERROR, "[Player] Error to create.");
        return result;
    }

    player->camera.position = position;
    player->camera.direction = direction;
    player->camera.plane = (Vector2){0.0f, 0.66f};

    result.data = player;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Player] Player pointer created successfully.");
#endif
    return result;
}

void player_destroy(Player **player_ptr) {
    if (!player_ptr || !(*player_ptr)) {
        return;
    }

    MemFree((*player_ptr));
    (*player_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Player] Player pointer destroyed successfully.");
#endif
}

void player_update(Player *const player) {
    player_action_trigger(player);
}

// *************************************
// Static functions implemented.
// *************************************
static void player_action_trigger(Player *const player) {
    float velocity = 0.06f;

    if (input_handler_is_down(ACTION_TYPE_UP)) {
        player->camera.position.x += player->camera.direction.x * velocity;
        player->camera.position.y += player->camera.direction.y * velocity;

    } else if (input_handler_is_down(ACTION_TYPE_DOWN)) {
        player->camera.position.x -= player->camera.direction.x * velocity;
        player->camera.position.y -= player->camera.direction.y * velocity;
    }

    if (input_handler_is_down(ACTION_TYPE_LEFT)) {
        player_rotate(&player->camera, -2.0f * DEG2RAD);
    } else if (input_handler_is_down(ACTION_TYPE_RIGHT)) {
        player_rotate(&player->camera, 2.0f * DEG2RAD);
    }
}

static void player_rotate(RaycastCamera *const camera, float angle) {
    Vector2 plane = camera->plane;
    Vector2 direction = camera->direction;

    float cos_angle = cosf(angle);
    float sin_angle = sinf(angle);

    camera->direction.x = direction.x * cos_angle - direction.y * sin_angle;
    camera->direction.y = direction.x * sin_angle + direction.y * cos_angle;

    camera->plane.x = plane.x * cos_angle - plane.y * sin_angle;
    camera->plane.y = plane.x * sin_angle + plane.y * cos_angle;
}

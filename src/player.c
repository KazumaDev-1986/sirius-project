#include "include/config.h"
#include "include/input_handler.h"
#include "include/map.h"
#include "include/player.h"
#include "include/raycast_camera.h"
#include "include/rl/raylib.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************
static void player_action_trigger(Player *const player, const Map *const map);
static void player_rotate(Player *const player);
static void player_move(Player *const player, const Map *const map, float delta);
static void player_strafe(Player *const player, const Map *const map, float delta);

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
    *player = (Player){};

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

void player_update(Player *const player, const Map *const map) {
    player_rotate(player);
    player_action_trigger(player, map);
}

// *************************************
// Static functions implemented.
// *************************************
static void player_action_trigger(Player *const player, const Map *const map) {
    float velocity = 0.04f;

    player->is_moving = false;

    if (input_handler_is_down(ACTION_TYPE_UP)) {
        player_move(player, map, velocity);

    } else if (input_handler_is_down(ACTION_TYPE_DOWN)) {
        player_move(player, map, -velocity);
    }

    if (input_handler_is_down(ACTION_TYPE_LEFT)) {
        player_strafe(player, map, -velocity);
    } else if (input_handler_is_down(ACTION_TYPE_RIGHT)) {
        player_strafe(player, map, velocity);
    }
}

static void player_rotate(Player *const player) {
    Vector2 delta = GetMouseDelta();

    float angle = DEG2RAD * delta.x * SIRIUS_MOUSE_YAW_SENSITIVITY;

    player->pitch_px += -delta.y * SIRIUS_MOUSE_PITCH_SENSITIVITY;
    player->pitch_px =
        fminf(fmaxf(-SIRIUS_PITCH_LIMIT, player->pitch_px), SIRIUS_PITCH_LIMIT);

    float cos_angle = cosf(angle);
    float sin_angle = sinf(angle);
    RaycastCamera *const camera = &player->camera;

    float dir_x = camera->direction.x;
    camera->direction.x = camera->direction.x * cos_angle - camera->direction.y * sin_angle;
    camera->direction.y = dir_x * sin_angle + camera->direction.y * cos_angle;

    float plane_x = camera->plane.x;
    camera->plane.x = camera->plane.x * cos_angle - camera->plane.y * sin_angle;
    camera->plane.y = plane_x * sin_angle + camera->plane.y * cos_angle;
}

static void player_move(Player *const player, const Map *const map, float delta) {
    RaycastCamera *const camera = &player->camera;

    float x = camera->position.x + camera->direction.x * delta;
    float y = camera->position.y + camera->direction.y * delta;

    unsigned int cell_x = floorf(x);
    unsigned int cell_y = floorf(y);

    if (cell_x >= map->width || cell_y >= map->height) {
        return;
    }

    Tile tile = map->tiles[cell_y * map->width + cell_x];
    if (tile.type == MAP_TILE_FLOOR) {
        camera->position.x = x;
        camera->position.y = y;
        player->is_moving = true;
    }
}

static void player_strafe(Player *const player, const Map *const map, float delta) {
    RaycastCamera *const camera = &player->camera;

    Vector2 dir = {.x = -camera->direction.y, .y = camera->direction.x};

    float x = camera->position.x + dir.x * delta;
    float y = camera->position.y + dir.y * delta;

    unsigned int cell_x = floorf(x);
    unsigned int cell_y = floorf(y);

    if (cell_x >= map->width || cell_y >= map->height) {
        return;
    }

    Tile tile = map->tiles[cell_y * map->width + cell_x];
    if (tile.type == MAP_TILE_FLOOR) {
        camera->position.x = x;
        camera->position.y = y;
        player->is_moving = true;
    }
}

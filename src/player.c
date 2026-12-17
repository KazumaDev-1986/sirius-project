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
static void player_rotate(Player *const player, float angle);
static void player_move(Player *const player, const Map *const map, float delta);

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

void player_update(Player *const player, const Map *const map) {
    player_action_trigger(player, map);
}

// *************************************
// Static functions implemented.
// *************************************
static void player_action_trigger(Player *const player, const Map *const map) {
    float velocity = 0.06f;

    if (input_handler_is_down(ACTION_TYPE_UP)) {
        player_move(player, map, velocity);

    } else if (input_handler_is_down(ACTION_TYPE_DOWN)) {
        player_move(player, map, -velocity);
    }

    if (input_handler_is_down(ACTION_TYPE_LEFT)) {
        player_rotate(player, -2.0f * DEG2RAD);
    } else if (input_handler_is_down(ACTION_TYPE_RIGHT)) {
        player_rotate(player, 2.0f * DEG2RAD);
    }
}

static void player_rotate(Player *const player, float angle_value) {
    static float angle = 0.0f;
    angle += angle_value;

    player->camera.direction = (Vector2){cosf(angle), sinf(angle)};
    player->camera.plane = (Vector2){-sinf(angle) * 0.66f, cosf(angle) * 0.66f};
}

static void player_move(Player *const player, const Map *const map, float delta) {
    Vector2 position = player->camera.position;

    position.x += player->camera.direction.x * delta;
    position.y += player->camera.direction.y * delta;

    if (map_is_walkable(map, position)) {
        player->camera.position = position;
    }
}

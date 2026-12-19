#include "include/player.h"
#include "include/config.h"
#include "include/input_handler.h"
#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/raycaster.h"
#include "include/rl/raylib.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************
static void player_action_trigger(Player *const player, Map *const map);
static void player_rotate(Player *const player, float angle);
static void player_move(Player *const player, const Map *const map, float delta);
static void player_strafe(Player *const player, const Map *const map, float delta);
static void player_pitch(Player *const player, float delta_px);
static void player_bob(Player *const player, bool is_moving);
static void player_open_door(Player *const player, Map *const map);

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
    player->camera.plane = (Vector2){0.0f, SIRIUS_CAMERA_PLANE_LENGTH};
    player->camera.pitch_px = 0.0f;
    player->camera.eye_height = 0.5f;
    player->bob_phase = 0.0f;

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

void player_update(Player *const player, Map *const map) {
    player_action_trigger(player, map);
}

// *************************************
// Static functions implemented.
// *************************************
static void player_action_trigger(Player *const player, Map *const map) {
    float velocity = 0.06f;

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

    bool is_moving =
        input_handler_is_down(ACTION_TYPE_UP) || input_handler_is_down(ACTION_TYPE_DOWN) ||
        input_handler_is_down(ACTION_TYPE_LEFT) || input_handler_is_down(ACTION_TYPE_RIGHT);
    player_bob(player, is_moving);

    if (input_handler_is_pressed(ACTION_TYPE_OPEN)) {
        player_open_door(player, map);
    }

    Vector2 mouse = input_handler_mouse_delta();
    player_rotate(player, mouse.x * SIRIUS_MOUSE_YAW_SENSITIVITY);
    player_pitch(player, mouse.y);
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

static void player_strafe(Player *const player, const Map *const map, float delta) {
    Vector2 position = player->camera.position;
    float scale = delta / SIRIUS_CAMERA_PLANE_LENGTH;

    position.x += player->camera.plane.x * scale;
    position.y += player->camera.plane.y * scale;

    if (map_is_walkable(map, position)) {
        player->camera.position = position;
    }
}

static void player_pitch(Player *const player, float delta_px) {
    player->camera.pitch_px -= delta_px * SIRIUS_MOUSE_PITCH_SENSITIVITY;

    if (player->camera.pitch_px > SIRIUS_MAX_PITCH_PX) {
        player->camera.pitch_px = SIRIUS_MAX_PITCH_PX;
    }
    if (player->camera.pitch_px < -SIRIUS_MAX_PITCH_PX) {
        player->camera.pitch_px = -SIRIUS_MAX_PITCH_PX;
    }
}

static void player_bob(Player *const player, bool is_moving) {
    if (is_moving) {
        player->bob_phase += SIRIUS_BOB_SPEED;
    } else {
        float rest = floorf(player->bob_phase / PI + 0.5f) * PI;
        player->bob_phase += (rest - player->bob_phase) * 0.3f;
    }

    player->camera.eye_height = 0.5f + SIRIUS_BOB_AMPLITUDE * sinf(player->bob_phase);
}

static void player_open_door(Player *const player, Map *const map) {
    RayHit ray = cast_ray(map, player->camera.position, player->camera.direction, true);
    if (!ray.hit_door || ray.distance > SIRIUS_DOOR_REACH) {
        return;
    }

    if (map_door_open(map, ray.hit_cell_x, ray.hit_cell_y) >= 1.0f) {
        float radius = SIRIUS_PLAYER_COLLISION_RADIUS;
        Vector2 position = player->camera.position;
        bool overlapping = ((int)floorf(position.x - radius) <= (int)ray.hit_cell_x &&
                            (int)floorf(position.x + radius) >= (int)ray.hit_cell_x &&
                            (int)floorf(position.y - radius) <= (int)ray.hit_cell_y &&
                            (int)floorf(position.y + radius) >= (int)ray.hit_cell_y);
        if (overlapping) {
            return;
        }
    }

    map_toggle_door(map, ray.hit_cell_x, ray.hit_cell_y);
}

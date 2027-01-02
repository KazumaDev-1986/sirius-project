#include "include/core/event_handler.h"
#include "include/core/input_handler.h"
#include "include/core/rl/raylib.h"
#include "include/core/rl/raymath.h"
#include "include/core/tile.h"
#include "include/player.h"
#include <math.h>

// *************************************
// Static data declarated.
// *************************************
static float bob_timer = 0.0f;
static float bob_offset_y = 0.0f;
static float bob_offset_x = 0.0f;

static const Sector *current_sector = nullptr;

static const float bob_speed = 35.0f;       // How fast the steps are
static const float bob_amplitude_y = 0.06f; // How much it moves up and down
static const float bob_amplitude_x = 0.04f; // How much it sways side to side
static const float player_speed = 4.0f;
static const float camera_sensitivity = 0.0025f;

// *************************************
// Static functions declarated.
// *************************************
static void static_data_reset(void);
static void update_controller(Player *const player);
static Vector3 update_look(Player *const player);
static void update_movement_and_bob(Player *const player, Vector3 forward, Vector3 right, float dt);
static void update_camera(Player *const player, Vector3 right, Vector3 look_dir);
static bool is_walkable(Vector3 position, const Sector *const sector);

static void set_current_sector(const void *ptr);

// *************************************
// Public functions implemented.
// *************************************
Result player_create(const Spawn *const spawn) {
    Result result = {};

    Player *player = MemAlloc(sizeof(*player));
    if (!player) {
        return result;
    }
    *player = (Player){};

    static_data_reset();
    player->position = (Vector3){spawn->x, spawn->y, spawn->z};
    player->camera.up = (Vector3){0.0f, 1.0f, 0.0f};
    player->camera.position = player->position;
    player->camera.fovy = 60.0f;
    player->camera.projection = CAMERA_PERSPECTIVE;

    player->yaw = spawn->yaw;
    player->pitch = 0.0f;

    Vector3 forward = {
        .x = sinf(player->yaw),
        .y = 0.0f,
        .z = -cosf(player->yaw),
    };

    player->camera.target = (Vector3){
        .x = player->camera.position.x + forward.x,
        .y = player->camera.position.y + forward.y,
        .z = player->camera.position.z + forward.z,
    };

    event_handler_subscribe(EVENT_TYPE_PLAYER_ENTER_SECTOR, set_current_sector);

    result.ok = true;
    result.data = player;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Player] Player pointer created successfully.");
#endif
    return result;
}

void player_destroy(Player **player_ptr) {
    if (!player_ptr || !(*player_ptr)) {
        return;
    }

    MemFree(*player_ptr);
    *player_ptr = nullptr;
#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Player] Player pointer destroyed successfully.");
#endif
}

void player_update(Player *const player) {
    // TraceLog(LOG_DEBUG, ">> x:%f, y:%f, z:%f ", player->position.x, player->position.y,
    //          player->position.z);

    update_controller(player);
}

// *************************************
// Static functions implemented.
// *************************************
static void static_data_reset(void) {
    bob_timer = 0.0f;
    bob_offset_y = 0.0f;
    bob_offset_x = 0.0f;
}

static void update_controller(Player *const player) {
    float dt = GetFrameTime();

    Vector3 look_dir = update_look(player);
    Vector3 forward = {sinf(player->yaw), 0.0f, -cosf(player->yaw)};
    Vector3 right = {cosf(player->yaw), 0.0f, sinf(player->yaw)};

    update_movement_and_bob(player, forward, right, dt);
    update_camera(player, right, look_dir);
}

static Vector3 update_look(Player *const player) {
    Vector2 delta = GetMouseDelta();
    player->yaw += delta.x * camera_sensitivity;
    player->pitch -= delta.y * camera_sensitivity;

    float limit_pitch = 89.0f * DEG2RAD;
    if (player->pitch > limit_pitch) {
        player->pitch = limit_pitch;
    }
    if (player->pitch < -limit_pitch) {
        player->pitch = -limit_pitch;
    }

    return (Vector3){
        .x = cosf(player->pitch) * sinf(player->yaw),
        .y = sinf(player->pitch),
        .z = cosf(player->pitch) * -cosf(player->yaw),
    };
}

static void update_movement_and_bob(Player *const player, Vector3 forward, Vector3 right,
                                    float dt) {
    Vector3 move = {0};
    if (input_handler_is_down(ACTION_TYPE_UP)) {
        move = Vector3Add(move, forward);
    }
    if (input_handler_is_down(ACTION_TYPE_DOWN)) {
        move = Vector3Subtract(move, forward);
    }
    if (input_handler_is_down(ACTION_TYPE_RIGHT)) {
        move = Vector3Add(move, right);
    }
    if (input_handler_is_down(ACTION_TYPE_LEFT)) {
        move = Vector3Subtract(move, right);
    }

    if (Vector3Length(move) > 0.0f) {
        move = Vector3Normalize(move);
        move = Vector3Scale(move, player_speed * dt);
        move = Vector3Add(player->position, move);
        if (!is_walkable(move, current_sector)) {
            return;
        }

        player->position = move;

        bob_timer += dt * bob_speed;
        bob_offset_y = sinf(bob_timer) * bob_amplitude_y;
        bob_offset_x = cosf(bob_timer * 0.5f) * bob_amplitude_x;
    } else {
        bob_timer = 0.0f;
        bob_offset_y = Lerp(bob_offset_y, 0.0f, dt * 10.0f);
        bob_offset_x = Lerp(bob_offset_x, 0.0f, dt * 10.0f);
    }
}

static void update_camera(Player *const player, Vector3 right, Vector3 look_dir) {
    Vector3 lateral_bob = Vector3Scale(right, bob_offset_x);
    player->camera.position = (Vector3){
        .x = player->position.x + lateral_bob.x,
        .y = player->position.y + bob_offset_y,
        .z = player->position.z + lateral_bob.z,
    };

    player->camera.target = Vector3Add(player->camera.position, look_dir);
}

static bool is_walkable(Vector3 position, const Sector *const sector) {
    if (!sector || !sector->tiles) {
        return false;
    }

    float local_x = position.x - sector->x;
    float local_z = position.z - sector->z;

    if (local_x < 0 || local_x >= sector->width || local_z < 0 || local_z >= sector->height) {
        return false;
    }

    int cell_x = (int)local_x;
    int cell_z = (int)local_z;

    return sector->tiles[cell_z * sector->width + cell_x] == TILE_FLOOR;
}

static void set_current_sector(const void *ptr) {
    if (!ptr) {
        return;
    }

    const Sector *sector = ptr;
    current_sector = sector;
}

#include "include/core/debug.h"
#include "include/core/event_handler.h"
#include "include/core/input_handler.h"
#include "include/core/map_loader.h"
#include "include/core/map_renderer.h"
#include "include/core/rl/raylib.h"
#include "include/player.h"
#include "include/screen.h"
#include "include/utils.h"

// *************************************
// Static functions declarated.
// *************************************
static Result gameplay_screen_create(void);
static void gameplay_screen_update(void *ptr);
static void gameplay_screen_draw(void *ptr);
static void gameplay_screen_destroy(void *ptr);
static void check_player_sector(const Map *const map, Vector3 position);
static void screen_info_debug(const GameplayScreen *const screen);
static void toggle_debug_on_input(void);

// *************************************
// Public functions implemented.
// *************************************
ScreenVTable gameplay_screen_vtable = {
    .update = gameplay_screen_update,
    .draw = gameplay_screen_draw,
    .destroy = gameplay_screen_destroy,
};

void gameplay_screen_init(Screen *const screen) {
    *screen = (Screen){};

    Result result = gameplay_screen_create();
    if (result.ok) {
        screen->data = result.data;
        screen->vtable = &gameplay_screen_vtable;

        DisableCursor();
#if defined(SIRIUS_DEBUG)
        TraceLog(LOG_DEBUG, "[GameplayScreen] GameplayScreen pointer created successfully.");
#endif
    }
}

// *************************************
// Static functions implemented.
// *************************************
static Result gameplay_screen_create(void) {
    Result result = {};

    GameplayScreen *screen = MemAlloc(sizeof(GameplayScreen));
    if (!screen) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create.");
        return result;
    }
    *screen = (GameplayScreen){0};

    const char *path_file = "data/maps/level_0.map";
    Map *map = map_load(path_file);
    if (!map) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create map %s.", path_file);
        gameplay_screen_destroy(&screen);
        return result;
    }
    screen->map = map;

    Result player_result = player_create(&map->spawn);
    if (!player_result.ok) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create Player");
        gameplay_screen_destroy(&screen);
        return result;
    }
    screen->player = player_result.data;

    MapRenderer *map_renderer = map_renderer_load(map);
    if (!map_renderer) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create map_renderer.");
        gameplay_screen_destroy(&screen);
        return result;
    }

    screen->map_renderer = map_renderer;
    screen->type = SCREEN_TYPE_GAMEPLAY;

    result.data = screen;
    result.ok = true;

    return result;
}

static void gameplay_screen_update(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen *screen = ptr;
    toggle_debug_on_input();
    check_player_sector(screen->map, screen->player->position);
    player_update(screen->player);
}

static void gameplay_screen_draw(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen *screen = ptr;
    ClearBackground(SKYBLUE);
    BeginMode3D(screen->player->camera);
    DrawGrid(10, 1.0f);
    map_renderer_draw(screen->map_renderer);
    EndMode3D();
    screen_info_debug(screen);
}

static void gameplay_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen **screen_ptr = ptr;

    if ((*screen_ptr)->player) {
        player_destroy(&(*screen_ptr)->player);
    }

    if ((*screen_ptr)->map) {
        map_unload(&(*screen_ptr)->map);
        (*screen_ptr)->map = nullptr;
    }

    if ((*screen_ptr)->map_renderer) {
        map_renderer_unload(&(*screen_ptr)->map_renderer);
        (*screen_ptr)->map_renderer = nullptr;
    }

    MemFree(*screen_ptr);
    (*screen_ptr) = nullptr;

    EnableCursor();

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[GameplayScreen] GameplayScreen pointer destroyed successfully.");
#endif
}

static void check_player_sector(const Map *const map, Vector3 position) {
    if (!map) {
        return;
    }

    const Sector *current_sector = nullptr;

    for (int i = 0; i < map->sectors_count; ++i) {
        const Sector *sector = &map->sectors[i];
        float sector_height = sector->ceiling - sector->floor;
        BoundingBox box1 = {
            .min = {sector->x, 0, sector->z},
            .max = {sector->x + sector->width, sector_height, sector->z + sector->height},
        };

        float radius = 0.2f;
        BoundingBox box2 = {
            .min = {position.x - radius, position.y, position.z - radius},
            .max = {position.x + radius, position.y, position.z + radius},
        };

        if (CheckCollisionBoxes(box1, box2)) {
            current_sector = sector;
            break;
        }
    }

    if (current_sector) {
        event_handler_emit(EVENT_TYPE_PLAYER_ENTER_SECTOR, current_sector);
    }
}

static void screen_info_debug(const GameplayScreen *const screen) {
    if (!debug_get()) {
        return;
    }

    const Player *const player = screen->player;
    float px = player->position.x;
    float py = player->position.y;
    float pz = player->position.z;

    DrawText(TextFormat("px:%.2f, py:%.2f, pz:%.2f", px, py, pz), 0, 0, 8, WHITE);
}

static void toggle_debug_on_input(void) {
    if (input_handler_is_pressed(ACTION_TYPE_DEBUG_TOGGLE)) {
        debug_toggle();
    }
}

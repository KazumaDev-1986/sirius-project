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

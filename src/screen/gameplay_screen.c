#include "include/core/map_loader.h"
#include "include/core/map_renderer.h"
#include "include/core/rl/raylib.h"
#include "include/screen.h"
#include "include/utils.h"

// *************************************
// Static Data declarated.
// *************************************
static Camera3D camera = (Camera3D){0};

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

    GameplayScreen *gameplay_screen = MemAlloc(sizeof(GameplayScreen));
    if (!gameplay_screen) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create.");
        return result;
    }

    const char *path_file = "data/maps/level_0.map";
    Map *map = map_load(path_file);
    if (!map) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create map %s.", path_file);
        gameplay_screen_destroy(&gameplay_screen);
        return result;
    }

    MapRenderer *map_renderer = map_renderer_load(map);
    if (!map_renderer) {
        TraceLog(LOG_ERROR, "[GameplayScreen] Error to create map_renderer.");
        gameplay_screen_destroy(&gameplay_screen);
        return result;
    }

    gameplay_screen->type = SCREEN_TYPE_GAMEPLAY;
    gameplay_screen->map = map;
    gameplay_screen->map_renderer = map_renderer;

    result.data = gameplay_screen;
    result.ok = true;

    camera.fovy = 60;
    camera.position = (Vector3){0.0f, 5.0f, 3.0f};
    camera.target = (Vector3){0.0f, 0.0f, 0.0f};
    camera.up = (Vector3){0.0f, 1.0f, 0.0f};
    camera.projection = CAMERA_PERSPECTIVE;

    return result;
}

static void gameplay_screen_update(void *ptr) {
    if (!ptr) {
        return;
    }

    // GameplayScreen *game_screen = ptr;

    UpdateCamera(&camera, CAMERA_FREE);
}

static void gameplay_screen_draw(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen *game_screen = ptr;
    ClearBackground(SKYBLUE);
    BeginMode3D(camera);
    DrawGrid(20, 1.0f);
    map_renderer_draw(game_screen->map_renderer);
    EndMode3D();
}

static void gameplay_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen **gameplay_screen_ptr = ptr;

    if ((*gameplay_screen_ptr)->map) {
        map_unload(&(*gameplay_screen_ptr)->map);
        (*gameplay_screen_ptr)->map = nullptr;
    }

    if ((*gameplay_screen_ptr)->map_renderer) {
        map_renderer_unload(&(*gameplay_screen_ptr)->map_renderer);
        (*gameplay_screen_ptr)->map_renderer = nullptr;
    }

    MemFree(*gameplay_screen_ptr);
    (*gameplay_screen_ptr) = nullptr;

    EnableCursor();

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[GameplayScreen] GameplayScreen pointer destroyed successfully.");
#endif
}

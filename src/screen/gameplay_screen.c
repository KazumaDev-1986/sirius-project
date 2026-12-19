#include "include/canvas.h"
#include "include/config.h"
#include "include/game_object.h"
#include "include/map.h"
#include "include/player.h"
#include "include/rl/raylib.h"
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

    Result result_canvas =
        canvas_create(SIRIUS_VIRTUAL_WINDOW_WIDTH, SIRIUS_VIRTUAL_WINDOW_HEIGHT, BLACK);
    if (!result_canvas.ok) {
        MemFree(gameplay_screen);
        return result;
    }

    Result result_map = map_create("data/maps/level_00.map");
    if (!result_map.ok) {
        canvas_destroy((Canvas **)&(result_canvas.data));
        MemFree(gameplay_screen);
        return result;
    }

    if (game_object_get_has_loaded_error()) {
        map_destroy((Map **)&result_map.data);
        canvas_destroy((Canvas **)&(result_canvas.data));
        MemFree(gameplay_screen);
        return result;
    }

    Result result_player =
        player_create(((Map *)(result_map.data))->player_spawn, (Vector2){1.0f, 0.0f});
    if (!result_player.ok) {
        map_destroy((Map **)&(result_map.data));
        canvas_destroy((Canvas **)&(result_canvas.data));
        MemFree(gameplay_screen);
        return result;
    }

    gameplay_screen->type = SCREEN_TYPE_GAMEPLAY;
    gameplay_screen->map = result_map.data;
    gameplay_screen->player = result_player.data;
    gameplay_screen->canvas = result_canvas.data;

    DisableCursor();

    result.data = gameplay_screen;
    result.ok = true;

    return result;
}

static void gameplay_screen_update(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen *game_screen = ptr;
    map_update(game_screen->map);
    player_update(game_screen->player, game_screen->map);
    canvas_update(game_screen->canvas, game_screen->map, &game_screen->player->camera);
}

static void gameplay_screen_draw(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen *game_screen = ptr;
    ClearBackground(ORANGE);
    canvas_draw(game_screen->canvas);
}

static void gameplay_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen **gameplay_screen_ptr = ptr;

    EnableCursor();

    if ((*gameplay_screen_ptr)->player) {
        player_destroy(&(*gameplay_screen_ptr)->player);
    }

    if ((*gameplay_screen_ptr)->map) {
        map_destroy(&(*gameplay_screen_ptr)->map);
    }

    canvas_destroy(&(*gameplay_screen_ptr)->canvas);

    MemFree(*gameplay_screen_ptr);
    (*gameplay_screen_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[GameplayScreen] GameplayScreen pointer destroyed successfully.");
#endif
}

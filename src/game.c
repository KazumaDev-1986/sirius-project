#include "include/config.h"
#include "include/game.h"
#include "include/game_object.h"
#include "include/input_handler.h"
#include "include/resource_manager.h"
#include "include/rl/raylib.h"
#include "include/virtual_window.h"

// *************************************
// Static functions declarated.
// *************************************
static void init_raylib(void);
static void deinit_raylib(void);
[[nodiscard]] static bool game_update(Game *const game);
static void game_draw(const Game *const game);

// *************************************
// Public functions implemented.
// *************************************
Result game_create(void) {
    Result result = {.data = nullptr, .ok = false};
    init_raylib();

    Game *game = MemAlloc(sizeof(Game));
    if (!game) {
        deinit_raylib();
        TraceLog(LOG_ERROR, "[Game] Error to create.");

        return result;
    }
    *game = (Game){};

    if (!resource_manager_init()) {
        TraceLog(LOG_ERROR, "[Game] Error to create ResourceManager.");
        game_destroy(&game);
        return result;
    }

    game_object_subscriptions_builder();

    Result virtual_window_result = virtual_window_create();
    if (!virtual_window_result.ok) {
        TraceLog(LOG_ERROR, "[Game] Error to create (virtual window failed).");
        resource_manager_deinit();
        game_destroy(&game);
        return result;
    }

    game->virtual_window = virtual_window_result.data;

    result.data = game;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Game] Game pointer created successfully.");
#endif

    return result;
}

bool game_run(Game *const game) {
    float accumulator = 0.0f;

    while (!WindowShouldClose()) {
        input_handler_update();

        float frame_time = GetFrameTime();
        if (frame_time > SIRIUS_FRAME_TIME) {
            frame_time = SIRIUS_FRAME_TIME;
        }

        accumulator += frame_time;

        while (accumulator >= SIRIUS_FIXED_TIMESTEP) {
            if (!game_update(game)) {
                return false;
            }
            input_handler_consume_edges();
            accumulator -= SIRIUS_FIXED_TIMESTEP;
        }

        game_draw(game);
    }

    return true;
}

void game_destroy(Game **game_ptr) {
    if (!game_ptr || !(*game_ptr)) {
        return;
    }

    virtual_window_destroy(&(*game_ptr)->virtual_window);
    game_object_destroy();
    resource_manager_deinit();

    MemFree(*game_ptr);
    *game_ptr = nullptr;
#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Game] Game pointer destroyed successfully.");
#endif
    deinit_raylib();
}

// *************************************
// Static functions implemented.
// *************************************
static void init_raylib(void) {
    int log_level = LOG_NONE;

#if defined(SIRIUS_DEBUG)
    log_level = LOG_DEBUG;
#endif
    SetTraceLogLevel(log_level);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(SIRIUS_WINDOW_WIDTH, SIRIUS_WINDOW_HEIGHT, SIRIUS_WINDOW_TITLE);
}

static void deinit_raylib(void) {
    CloseWindow();
}

static bool game_update(Game *const game) {
    return virtual_window_update(game->virtual_window);
}

static void game_draw(const Game *const game) {
    virtual_window_draw(game->virtual_window);
}

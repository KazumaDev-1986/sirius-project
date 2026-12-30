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

    gameplay_screen->type = SCREEN_TYPE_GAMEPLAY;

    result.data = gameplay_screen;
    result.ok = true;

    return result;
}

static void gameplay_screen_update(void *ptr) {
    if (!ptr) {
        return;
    }

    // GameplayScreen *game_screen = ptr;
}

static void gameplay_screen_draw(void *ptr) {
    if (!ptr) {
        return;
    }

    // GameplayScreen *game_screen = ptr;
    ClearBackground(ORANGE);
}

static void gameplay_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    GameplayScreen **gameplay_screen_ptr = ptr;

    MemFree(*gameplay_screen_ptr);
    (*gameplay_screen_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[GameplayScreen] GameplayScreen pointer destroyed successfully.");
#endif
}

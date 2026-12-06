#include "../include/screen.h"
#include "include/input_handler.h"
#include "include/rl/raylib.h"
#include "include/utils.h"

// *************************************
// Static functions declarated.
// *************************************
static Result menu_screen_create(void);
static void menu_screen_update(void *ptr);
static void menu_screen_draw(void *ptr);
static void menu_screen_destroy(void *ptr);
static ScreenType menu_screen_get_next_screen_type(void *ptr);

// *************************************
// Public functions implemented.
// *************************************
ScreenVTable menu_screen_vtable = {
    .update = menu_screen_update,
    .draw = menu_screen_draw,
    .destroy = menu_screen_destroy,
    .get_next_screen_type = menu_screen_get_next_screen_type,
};

void menu_screen_init(Screen *const screen) {
    *screen = (Screen){};

    Result result = menu_screen_create();
    if (result.ok) {
        screen->data = result.data;
        screen->vtable = &menu_screen_vtable;

#if defined(SIRIUS_DEBUG)
        TraceLog(LOG_DEBUG, "[MenuScreen] MenuScreen pointer created successfully.");
#endif
    }
}

// *************************************
// Static functions implemented.
// *************************************
static Result menu_screen_create(void) {
    Result result = {};

    MenuScreen *menu_screen = MemAlloc(sizeof(MenuScreen));
    if (!menu_screen) {
        TraceLog(LOG_ERROR, "[MenuScreen] Error to create.");
        return result;
    }

    menu_screen->type = SCREEN_TYPE_MENU;
    menu_screen->next_type = SCREEN_TYPE_UNDEFINED;

    result.data = menu_screen;
    result.ok = true;

    return result;
}

static void menu_screen_update([[maybe_unused]] void *ptr) {
    if (!ptr) {
        return;
    }

    MenuScreen *menu_screen = ptr;

    // TODO: Only to test input_handler events.
    if (input_handler_is_pressed(ACTION_TYPE_RIGHT)) {
        menu_screen->next_type = SCREEN_TYPE_CANVAS;
    }
}

static void menu_screen_draw([[maybe_unused]] void *ptr) {
    ClearBackground(GREEN);
}

static ScreenType menu_screen_get_next_screen_type(void *ptr) {
    if (!ptr) {
        return SCREEN_TYPE_UNDEFINED;
    }

    return ((MenuScreen *)ptr)->next_type;
}

static void menu_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    MenuScreen **menu_screen_ptr = ptr;

    MemFree(*menu_screen_ptr);
    (*menu_screen_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[MenuScreen] MenuScreen pointer destroyed successfully.");
#endif
}

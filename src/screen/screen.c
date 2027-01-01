#include "include/core/event_handler.h"
#include "include/screen.h"

#if defined(SIRIUS_DEBUG)
#include "include/core/rl/raylib.h"
#endif

// *************************************
// Static functions declarated.
// *************************************
static ScreenType next_screen_type = SCREEN_TYPE_UNDEFINED;

static void screen_change_by_type(Screen *const screen, ScreenType type);
static void change_screen_event(const void *data);

// *************************************
// Public functions implemented.
// *************************************
void screen_init(Screen *const screen, ScreenType type) {

    event_handler_subscribe(EVENT_TYPE_SCREEN_CHANGE, change_screen_event);
    screen_change_by_type(screen, type);
}

void screen_verify_and_change(Screen *const screen) {
    if (!screen || !screen->vtable) {
        return;
    }

    if (next_screen_type == SCREEN_TYPE_UNDEFINED) {
        return;
    }

    screen_destroy(screen);
    screen_change_by_type(screen, next_screen_type);
    if (!screen->data) {
        TraceLog(LOG_ERROR, "[Screen] Error to change screen to type %d.", (int)next_screen_type);
        next_screen_type = SCREEN_TYPE_UNDEFINED;
        return;
    }

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Screen] Screen changed to type %d.", (int)next_screen_type);
#endif
    next_screen_type = SCREEN_TYPE_UNDEFINED;
}

void screen_update(Screen *const screen) {
    if (!screen || !screen->vtable) {
        return;
    }

    screen->vtable->update(screen->data);
}

void screen_draw(const Screen *const screen) {
    if (!screen || !screen->vtable) {
        return;
    }

    screen->vtable->draw(screen->data);
}

void screen_destroy(Screen *const screen) {
    if (!screen || !screen->vtable) {
        return;
    }

    screen->vtable->destroy(&screen->data);
}

// *************************************
// Static functions implemented.
// *************************************
static void screen_change_by_type(Screen *const screen, ScreenType type) {
    switch (type) {
        case SCREEN_TYPE_MENU:
            menu_screen_init(screen);
            break;

        case SCREEN_TYPE_GAMEPLAY:
            gameplay_screen_init(screen);
            break;

        default:
            break;
    }
}

static void change_screen_event(const void *data) {
    if (!data) {
        return;
    }

    const ScreenType *type = data;
    next_screen_type = *type;
}

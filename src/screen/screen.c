#include "../include/screen.h"
#include "include/rl/raylib.h"

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
void screen_init_to_type(Screen *const screen, ScreenType type) {
    switch (type) {
        case SCREEN_TYPE_MENU:
            menu_screen_init(screen);
            break;

        case SCREEN_TYPE_CANVAS:
            canvas_screen_init(screen);
            break;

        default:
            break;
    }
}

void screen_verify_and_change(Screen *const screen) {
    if (!screen || !screen->vtable) {
        return;
    }

    ScreenType next_type = screen->vtable->get_next_screen_type(screen->data);
    if (next_type == SCREEN_TYPE_UNDEFINED) {
        return;
    }

    screen_destroy(screen);
    screen_init_to_type(screen, next_type);

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Screen] Screen changed to type %d.", (int)next_type);
#endif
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

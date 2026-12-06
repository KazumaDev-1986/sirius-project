#include "include/event_handler.h"
#include "include/input_handler.h"
#include "include/rl/raylib.h"
#include "include/screen.h"
#include "include/utils.h"

// *************************************
// Static functions declarated.
// *************************************
static ScreenType next_screen_type = SCREEN_TYPE_MENU;

static Result canvas_screen_create(void);
static void canvas_screen_update(void *ptr);
static void canvas_screen_draw(void *ptr);
static void canvas_screen_destroy(void *ptr);

// *************************************
// Public functions implemented.
// *************************************
ScreenVTable canvas_screen_vtable = {
    .update = canvas_screen_update,
    .draw = canvas_screen_draw,
    .destroy = canvas_screen_destroy,
};

void canvas_screen_init(Screen *const screen) {
    *screen = (Screen){};

    Result result = canvas_screen_create();
    if (result.ok) {
        screen->data = result.data;
        screen->vtable = &canvas_screen_vtable;

#if defined(SIRIUS_DEBUG)
        TraceLog(LOG_DEBUG, "[CanvasScreen] CanvasScreen pointer created successfully.");
#endif
    }
}

// *************************************
// Static functions implemented.
// *************************************
static Result canvas_screen_create(void) {
    Result result = {};

    CanvasScreen *canvas_screen = MemAlloc(sizeof(CanvasScreen));
    if (!canvas_screen) {
        TraceLog(LOG_ERROR, "[CanvasScreen] Error to create.");
        return result;
    }

    canvas_screen->type = SCREEN_TYPE_CANVAS;

    result.data = canvas_screen;
    result.ok = true;

    return result;
}

static void canvas_screen_update(void *ptr) {
    if (!ptr) {
        return;
    }

    // TODO: Only to test input_handler events.
    if (input_handler_is_pressed(ACTION_TYPE_LEFT)) {
        event_handler_emit(EVENT_TYPE_CHANGE_SCREEN, &next_screen_type);
    }
}

static void canvas_screen_draw([[maybe_unused]] void *ptr) {
    ClearBackground(ORANGE);
}

static void canvas_screen_destroy(void *ptr) {
    if (!ptr) {
        return;
    }

    CanvasScreen **canvas_screen_ptr = ptr;

    MemFree(*canvas_screen_ptr);
    (*canvas_screen_ptr) = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[CanvasScreen] CanvasScreen pointer destroyed successfully.");
#endif
}

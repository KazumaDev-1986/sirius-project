#include "include/canvas.h"
#include "include/rl/raylib.h"
#include <string.h>

// *************************************
// Static functions declarated.
// *************************************

// *************************************
// Public functions implemented.
// *************************************
Result canvas_create(int width, int height, Color background) {
    Result result = {};
    Canvas *canvas = MemAlloc(sizeof(Canvas));
    if (!canvas) {
        return result;
    }

    Image image = GenImageColor(width, height, background);
    canvas->texture = LoadTextureFromImage(image);
    UnloadImage(image);
    memset(canvas->buffer, 0, sizeof(canvas->buffer));

    result.data = canvas;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer created successfully.");
#endif

    return result;
}

void canvas_update([[maybe_unused]] Canvas *const canvas) {
    // TODO: Call Raycaster
    // UpdateTexture(canvas->texture, canvas->buffer);
}

void canvas_draw(const Canvas *const canvas) {
    DrawTexture(canvas->texture, 0, 0, WHITE);
}

void canvas_destroy(Canvas **canvas_ptr) {
    if (!canvas_ptr || !(*canvas_ptr)) {
        return;
    }

    UnloadTexture((*canvas_ptr)->texture);
    MemFree(*canvas_ptr);
    *canvas_ptr = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer destroyed successfully.");
#endif
}

// *************************************
// Static functions implemented.
// *************************************

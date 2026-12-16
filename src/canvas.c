#include "include/canvas.h"
#include "include/config.h"
#include "include/map.h"
#include "include/raycast_camera.h"
#include "include/raycaster.h"
#include "include/rl/raylib.h"

// *************************************
// Static data declarated.
// *************************************

// *************************************
// Static functions declarated.
// *************************************
static void buffer_color_update(Canvas *const canvas);

// *************************************
// Public functions implemented.
// *************************************
Result canvas_create(int width, int height, Color background) {
    Result result = {};
    Canvas *canvas = MemAlloc(sizeof(Canvas));
    if (!canvas) {
        TraceLog(LOG_ERROR, "[Canvas] Error to create Canvas.");
        return result;
    }

    Result result_map = map_create("Add some path xD"); // TODO: path of map.
    if (!result_map.ok) {
        MemFree(canvas);
        return result;
    }

    canvas->map = result_map.data;

    canvas->raycast_camera = (RaycastCamera){0};
    canvas->raycast_camera.position.x = 5.0f;
    canvas->raycast_camera.position.y = 9.0f;
    canvas->raycast_camera.direction.x = 1.0f;
    canvas->raycast_camera.direction.y = 0.0f;
    canvas->raycast_camera.plane.x = 0.0f;
    canvas->raycast_camera.plane.y = 0.66f;

    Image image = GenImageColor(width, height, background);
    canvas->texture = LoadTextureFromImage(image);
    UnloadImage(image);

    for (unsigned int i = 0; i < SIRIUS_VIRTUAL_WINDOW_AREA; ++i) {
        canvas->buffer_color[i] = BLACK;
    }
    UpdateTexture(canvas->texture, canvas->buffer_color);

    result.data = canvas;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[Canvas] Canvas pointer created successfully.");
#endif

    return result;
}

void canvas_update(Canvas *const canvas) {
    buffer_color_update(canvas);
}

void canvas_draw(const Canvas *const canvas) {
    UpdateTexture(canvas->texture, canvas->buffer_color);
    DrawTexture(canvas->texture, 0, 0, WHITE);
}

void canvas_destroy(Canvas **canvas_ptr) {
    if (!canvas_ptr || !(*canvas_ptr)) {
        return;
    }

    if ((*canvas_ptr)->map) {
        map_destroy(&(*canvas_ptr)->map);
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
static void buffer_color_update(Canvas *const canvas) {
    // for (unsigned int i = 0; i < SIRIUS_VIRTUAL_WINDOW_AREA; ++i) {
    //     canvas->buffer_color[i] = BLACK;
    // }

    for (unsigned int x = 0; x < SIRIUS_VIRTUAL_WINDOW_WIDTH; ++x) {
        float cam_x = 2.0f * (float)x / SIRIUS_VIRTUAL_WINDOW_WIDTH - 1.0f;
        Vector2 direction = {0};
        direction.x = canvas->raycast_camera.direction.x + canvas->raycast_camera.plane.x * cam_x;
        direction.y = canvas->raycast_camera.direction.y + canvas->raycast_camera.plane.y * cam_x;

        RayHit ray = cast_ray(canvas->map, canvas->raycast_camera.position, direction);
        // TODO: Save zbuffer[x]

        float height = (float)SIRIUS_VIRTUAL_WINDOW_HEIGHT / ray.distance;
        int start_y = (int)((int)SIRIUS_HORIZON_SCREEN - height * 0.5f);
        int end_y = (int)((int)SIRIUS_HORIZON_SCREEN + height * 0.5f);

        if (start_y < 0) {
            start_y = 0;
        }
        if (end_y > SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1) {
            end_y = SIRIUS_VIRTUAL_WINDOW_HEIGHT - 1;
        }

        for (int y = start_y; y <= end_y; ++y) {
            canvas->buffer_color[y * SIRIUS_VIRTUAL_WINDOW_WIDTH + x] =
                (ray.hit_horizontal == 0) ? GRAY : DARKGRAY;
        }
    }
}

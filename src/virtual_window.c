#include "include/config.h"
#include "include/rl/raylib.h"
#include "include/screen.h"
#include "include/utils.h"
#include "include/virtual_window.h"
#include <math.h>

// *************************************
// Static functions declarated.
// *************************************
static void render_texture_init(RenderTexture *const render_texture);
static void render_texture_deinit(RenderTexture *const render_texture);
static void render_texture_rec_update(RenderTexture *const render_texture, Rectangle *const rec);
static void render_texture_draw(const VirtualWindow *const virtual_window);

// *************************************
// Static data declarated.
// *************************************
static int last_window_width = 0;
static int last_window_height = 0;

// *************************************
// Public functions implemented.
// *************************************
Result virtual_window_create(void) {
    Result result = {};

    VirtualWindow *virtual_window = MemAlloc(sizeof(VirtualWindow));
    if (!virtual_window) {
        TraceLog(LOG_ERROR, "[VirtualWindow] Error to create.");
        return result;
    }

    render_texture_init(&virtual_window->render_texture);
    render_texture_rec_update(&virtual_window->render_texture, &virtual_window->render_texture_rec);
    screen_init(&virtual_window->current_screen, SCREEN_TYPE_GAMEPLAY);
    if (!virtual_window->current_screen.data) {
        return result;
    }

    result.data = virtual_window;
    result.ok = true;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[VirtualWindow] VirtualWindow pointer created successfully.");
#endif
    return result;
}

bool virtual_window_update(VirtualWindow *const virtual_window) {
    render_texture_rec_update(&virtual_window->render_texture, &virtual_window->render_texture_rec);
    screen_update(&virtual_window->current_screen);
    screen_verify_and_change(&virtual_window->current_screen);
    return !!virtual_window->current_screen.data;
}

void virtual_window_draw(const VirtualWindow *const virtual_window) {
    render_texture_draw(virtual_window);

    BeginDrawing();
    ClearBackground(RED);

    DrawTexturePro(virtual_window->render_texture.texture,
                   (Rectangle){0, 0, virtual_window->render_texture.texture.width,
                               -virtual_window->render_texture.texture.height},
                   virtual_window->render_texture_rec, (Vector2){0, 0}, 0, WHITE);

    EndDrawing();
}

void virtual_window_destroy(VirtualWindow **virtual_window_ptr) {
    if (!virtual_window_ptr || !(*virtual_window_ptr)) {
        return;
    }

    screen_destroy(&(*virtual_window_ptr)->current_screen);
    render_texture_deinit(&(*virtual_window_ptr)->render_texture);

    MemFree(*virtual_window_ptr);
    *virtual_window_ptr = nullptr;

#if defined(SIRIUS_DEBUG)
    TraceLog(LOG_DEBUG, "[VirtualWindow] VirtualWindow pointer destroyed successfully.");
#endif
}

// *************************************
// Static functions implemented.
// *************************************
static void render_texture_init(RenderTexture *const render_texture) {
    *render_texture = LoadRenderTexture(SIRIUS_VIRTUAL_WINDOW_WIDTH, SIRIUS_VIRTUAL_WINDOW_HEIGHT);
    SetTextureFilter(render_texture->texture, TEXTURE_FILTER_POINT);
}

static void render_texture_deinit(RenderTexture *const render_texture) {
    UnloadRenderTexture(*render_texture);
}

static void render_texture_rec_update(RenderTexture *const render_texture, Rectangle *const rec) {
    int window_width = GetScreenWidth();
    int window_height = GetScreenHeight();

    if ((window_width == last_window_width) && (window_height == last_window_height)) {
        return; // Window size did not change.
    }

    last_window_width = window_width;
    last_window_height = window_height;

    int virtual_width = render_texture->texture.width;
    int virtual_height = render_texture->texture.height;

    float scale_w = (float)window_width / virtual_width;
    float scale_h = (float)window_height / virtual_height;
    float scale = fminf(scale_w, scale_h);

    int width = virtual_width * scale;
    int height = virtual_height * scale;

    int x = (GetScreenWidth() - width) / 2;
    int y = (GetScreenHeight() - height) / 2;

    rec->width = width;
    rec->height = height;
    rec->x = x;
    rec->y = y;
}

static void render_texture_draw(const VirtualWindow *const virtual_window) {
    BeginTextureMode(virtual_window->render_texture);

    screen_draw(&virtual_window->current_screen);
    // DrawFPS(0, 0);

    EndTextureMode();
}

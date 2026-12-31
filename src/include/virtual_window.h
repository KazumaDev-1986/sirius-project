#ifndef SIRIUS_VIRTUAL_WINDOW_H
#define SIRIUS_VIRTUAL_WINDOW_H

#include "include/core/rl/raylib.h"
#include "screen.h"
#include "utils.h"

typedef struct {
    RenderTexture render_texture;
    Rectangle render_texture_rec;
    Screen current_screen;

} VirtualWindow;

#if defined(__cplusplus)
extern "C" {
#endif

Result virtual_window_create(void);
[[nodiscard]] bool virtual_window_update(VirtualWindow *const virtual_window);
void virtual_window_draw(const VirtualWindow *const virtual_window);
void virtual_window_destroy(VirtualWindow **virtual_window_ptr);

#if defined(__cplusplus)
}
#endif

#endif // SIRIUS_VIRTUAL_WINDOW_H

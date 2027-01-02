#ifndef CORE_INPUT_HANDLER_H
#define CORE_INPUT_HANDLER_H

#include "include/core/rl/raylib.h"

typedef enum {
    ACTION_TYPE_UNDEFINED = 0,
    ACTION_TYPE_UP,
    ACTION_TYPE_RIGHT,
    ACTION_TYPE_DOWN,
    ACTION_TYPE_LEFT,
    ACTION_TYPE_ENTER,
    ACTION_TYPE_ESCAPE,
    ACTION_TYPE_DEBUG_TOGGLE,
    ACTION_TYPE_COUNT,

} ActionType;

typedef struct {
    KeyboardKey key;
    GamepadButton button;
} InputAction;

#if defined(__cplusplus)
extern "C" {
#endif

void input_handler_update(void);
bool input_handler_is_down(ActionType action);
bool input_handler_is_pressed(ActionType action);
void input_handler_consume_edges(void);

#if defined(__cplusplus)
}
#endif

#endif // CORE_INPUT_HANDLER_H

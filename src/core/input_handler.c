#include "include/core/input_handler.h"
#include "include/core/rl/raylib.h"
#include <string.h>

// *************************************
// Static functions declarated.
// *************************************
static InputAction input_actions[ACTION_TYPE_COUNT] = {
    [ACTION_TYPE_UP] = {.key = KEY_W, .button = GAMEPAD_BUTTON_LEFT_FACE_UP},
    [ACTION_TYPE_RIGHT] = {.key = KEY_D, .button = GAMEPAD_BUTTON_LEFT_FACE_RIGHT},
    [ACTION_TYPE_DOWN] = {.key = KEY_S, .button = GAMEPAD_BUTTON_LEFT_FACE_DOWN},
    [ACTION_TYPE_LEFT] = {.key = KEY_A, .button = GAMEPAD_BUTTON_LEFT_FACE_LEFT},
    [ACTION_TYPE_ENTER] = {.key = KEY_ENTER, .button = GAMEPAD_BUTTON_RIGHT_FACE_DOWN},
    [ACTION_TYPE_ESCAPE] = {.key = KEY_ESCAPE, .button = GAMEPAD_BUTTON_MIDDLE_RIGHT},
    [ACTION_TYPE_DEBUG_TOGGLE] = {.key = KEY_F3, .button = GAMEPAD_BUTTON_MIDDLE_LEFT},
};

static bool is_action_down[ACTION_TYPE_COUNT] = {};
static bool is_action_pressed[ACTION_TYPE_COUNT] = {};

// *************************************
// Public functions implemented.
// *************************************
void input_handler_update(void) {
    for (unsigned int i = 0; i < ACTION_TYPE_COUNT; ++i) {
        bool is_down =
            IsKeyDown(input_actions[i].key) || IsGamepadButtonDown(0, input_actions[i].button);
        bool is_pressed = IsKeyPressed(input_actions[i].key) ||
                          IsGamepadButtonPressed(0, input_actions[i].button);

        is_action_down[i] = is_down;
        is_action_pressed[i] = is_action_pressed[i] || is_pressed;
    }
}

bool input_handler_is_down(ActionType action) {
    return is_action_down[action];
}

bool input_handler_is_pressed(ActionType action) {
    return is_action_pressed[action];
}

void input_handler_consume_edges(void) {
    memset(is_action_pressed, 0, sizeof(is_action_pressed));
}

// *************************************
// Static functions implemented.
// *************************************

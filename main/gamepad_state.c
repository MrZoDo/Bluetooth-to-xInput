/**
 * @file gamepad_state.c
 * @brief Normalized gamepad state implementation.
 */
#include "gamepad_state.h"
#include <string.h>

void gamepad_state_clear(gamepad_state_t *state)
{
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->updated = true;
}

void gamepad_state_set_button(gamepad_state_t *state, gamepad_button_id_t btn, bool pressed)
{
    if (!state || (unsigned)btn >= GAMEPAD_BTN_COUNT) return;
    uint32_t bit = (uint32_t)1 << btn;
    if (pressed)
        state->buttons |= bit;
    else
        state->buttons &= ~bit;
    state->updated = true;
}

void gamepad_state_set_axis(gamepad_state_t *state, gamepad_axis_id_t axis, gamepad_axis_t value)
{
    if (!state || (unsigned)axis >= GAMEPAD_AXIS_COUNT) return;
    state->axes[axis] = value;
    state->updated = true;
}

bool gamepad_state_get_button(const gamepad_state_t *state, gamepad_button_id_t btn)
{
    if (!state || (unsigned)btn >= GAMEPAD_BTN_COUNT) return false;
    return (state->buttons & ((uint32_t)1 << btn)) != 0;
}

gamepad_axis_t gamepad_state_get_axis(const gamepad_state_t *state, gamepad_axis_id_t axis)
{
    if (!state || (unsigned)axis >= GAMEPAD_AXIS_COUNT) return 0;
    return state->axes[axis];
}

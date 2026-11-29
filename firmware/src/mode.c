#include "mode.h"

#include <stddef.h>

static bool valid_target(mode_target_t target)
{
    return target <= TARGET_BT4;
}

static uint32_t connect_action_for_slot(slot_state_t slot)
{
    switch (slot) {
    case SLOT_CONNECTED:
    case SLOT_CONNECTING:
        return MODE_ACTION_CONNECT;
    case SLOT_PAIRING:
        return MODE_ACTION_PAIR;
    case SLOT_IDLE:
    default:
        return MODE_ACTION_ADVERTISE;
    }
}

void mode_slide_init(mode_slide_t *slide, conn_mode_t initial, uint32_t now_ms)
{
    slide->candidate = initial;
    slide->stable = initial;
    slide->candidate_since = now_ms;
    slide->initialized = true;
}

bool mode_slide_update(mode_slide_t *slide, conn_mode_t raw, uint32_t now_ms)
{
    if (!slide->initialized) {
        mode_slide_init(slide, raw, now_ms);
        return false;
    }

    if (raw != slide->candidate) {
        slide->candidate = raw;
        slide->candidate_since = now_ms;
    }

    if (slide->candidate != slide->stable &&
        (uint32_t)(now_ms - slide->candidate_since) >= MODE_SLIDE_DEBOUNCE_MS) {
        slide->stable = slide->candidate;
        return true;
    }
    return false;
}

mode_target_t mode_target_for_button(uint8_t button_index)
{
    switch (button_index) {
    case 0:
        return TARGET_PASSTHROUGH;
    case 1:
        return TARGET_BT1;
    case 2:
        return TARGET_BT2;
    case 3:
        return TARGET_BT3;
    case 4:
        return TARGET_BT4;
    default:
        return TARGET_PASSTHROUGH;
    }
}

uint32_t mode_plan_switch(const mode_state_t *state, mode_target_t next,
                          const slot_state_t slots[MODE_SLOT_COUNT])
{
    if (state == NULL || !valid_target(next) || slots == NULL) {
        return 0;
    }
    if (next == state->target) {
        return 0;
    }

    uint32_t actions = MODE_ACTION_RELEASE;

    if (state->target != TARGET_PASSTHROUGH && state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT;
    }

    if (next == TARGET_PASSTHROUGH) {
        if (state->conn_mode == CONN_MODE_SEQ) {
            actions |= MODE_ACTION_DISCONNECT_OTHERS;
        }
        return actions;
    }

    actions |= connect_action_for_slot(slots[next - 1u]);
    if (state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT_OTHERS;
    }
    return actions;
}

uint32_t mode_plan_long_press(const mode_state_t *state, uint8_t slot_index,
                              const slot_state_t slots[MODE_SLOT_COUNT])
{
    (void)slots;
    if (state == NULL || slot_index >= MODE_SLOT_COUNT) {
        return 0;
    }

    uint32_t actions = MODE_ACTION_RELEASE | MODE_ACTION_CLEAR_SLOT |
                       MODE_ACTION_PAIR;

    if (state->target != TARGET_PASSTHROUGH && state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT;
    }
    if (state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT_OTHERS;
    }
    return actions;
}

uint32_t mode_plan_short_press(const mode_state_t *state, uint8_t slot_index,
                               const slot_state_t slots[MODE_SLOT_COUNT])
{
    if (state == NULL || slot_index >= MODE_SLOT_COUNT || slots == NULL) {
        return 0;
    }

    mode_target_t next = (mode_target_t)(slot_index + 1u);
    if (slots[slot_index] == SLOT_CONNECTED ||
        slots[slot_index] == SLOT_CONNECTING) {
        return mode_plan_switch(state, next, slots);
    }

    uint32_t actions = MODE_ACTION_RELEASE | MODE_ACTION_PAIR;
    if (state->target != TARGET_PASSTHROUGH && state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT;
    }
    if (state->conn_mode == CONN_MODE_SEQ) {
        actions |= MODE_ACTION_DISCONNECT_OTHERS;
    }
    return actions;
}

uint32_t mode_plan_slide_change(const mode_state_t *state, conn_mode_t next,
                                const slot_state_t slots[MODE_SLOT_COUNT])
{
    if (state == NULL || slots == NULL || !valid_target(state->target) ||
        next == state->conn_mode) {
        return 0;
    }

    if (next == CONN_MODE_MULTI) {
        return MODE_ACTION_ADVERTISE_OTHERS;
    }

    uint32_t actions = MODE_ACTION_DISCONNECT_OTHERS;
    if (state->target != TARGET_PASSTHROUGH) {
        actions |= connect_action_for_slot(slots[state->target - 1u]);
    }
    return actions;
}

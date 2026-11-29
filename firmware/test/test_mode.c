#include "mode.h"
#include "test.h"

#include <string.h>

void test_mode(void)
{
    mode_slide_t slide;
    mode_state_t state;
    slot_state_t slots[MODE_SLOT_COUNT];

    memset(slots, 0, sizeof(slots));

    /* Slide switch debounce. */
    mode_slide_init(&slide, CONN_MODE_SEQ, 0);
    CHECK(!mode_slide_update(&slide, CONN_MODE_MULTI, 10));
    CHECK(!mode_slide_update(&slide, CONN_MODE_MULTI, 29));
    CHECK(mode_slide_update(&slide, CONN_MODE_MULTI, 30));
    CHECK_EQ_INT(CONN_MODE_MULTI, slide.stable);
    CHECK(!mode_slide_update(&slide, CONN_MODE_MULTI, 40));
    CHECK(!mode_slide_update(&slide, CONN_MODE_SEQ, 100));
    CHECK(mode_slide_update(&slide, CONN_MODE_SEQ, 120));

    /* Button mapping. */
    CHECK_EQ_INT(TARGET_PASSTHROUGH, mode_target_for_button(0));
    CHECK_EQ_INT(TARGET_BT1, mode_target_for_button(1));
    CHECK_EQ_INT(TARGET_BT4, mode_target_for_button(4));
    CHECK_EQ_INT(TARGET_PASSTHROUGH, mode_target_for_button(5));

    /* Switching targets. */
    state.target = TARGET_PASSTHROUGH;
    state.conn_mode = CONN_MODE_SEQ;
    slots[0] = SLOT_IDLE;
    CHECK_EQ_INT(0, mode_plan_switch(&state, TARGET_PASSTHROUGH, slots));
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_ADVERTISE |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_switch(&state, TARGET_BT1, slots));

    state.target = TARGET_BT1;
    slots[0] = SLOT_CONNECTED;
    slots[1] = SLOT_CONNECTED;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_DISCONNECT |
                     MODE_ACTION_CONNECT | MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_switch(&state, TARGET_BT2, slots));

    state.conn_mode = CONN_MODE_MULTI;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CONNECT,
                 mode_plan_switch(&state, TARGET_BT2, slots));
    CHECK_EQ_INT(MODE_ACTION_RELEASE,
                 mode_plan_switch(&state, TARGET_PASSTHROUGH, slots));

    state.conn_mode = CONN_MODE_SEQ;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_DISCONNECT |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_switch(&state, TARGET_PASSTHROUGH, slots));

    state.target = TARGET_PASSTHROUGH;
    slots[1] = SLOT_PAIRING;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_PAIR |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_switch(&state, TARGET_BT2, slots));
    slots[1] = SLOT_CONNECTING;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CONNECT |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_switch(&state, TARGET_BT2, slots));

    /* Long press clears the slot and starts pairing. */
    state.target = TARGET_BT1;
    state.conn_mode = CONN_MODE_MULTI;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CLEAR_SLOT |
                     MODE_ACTION_PAIR,
                 mode_plan_long_press(&state, 0, slots));

    state.conn_mode = CONN_MODE_SEQ;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CLEAR_SLOT |
                     MODE_ACTION_PAIR | MODE_ACTION_DISCONNECT |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_long_press(&state, 2, slots));

    state.target = TARGET_PASSTHROUGH;
    state.conn_mode = CONN_MODE_MULTI;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CLEAR_SLOT |
                     MODE_ACTION_PAIR,
                 mode_plan_long_press(&state, 1, slots));

    /* A short press on a connected slot switches to it. */
    state.target = TARGET_PASSTHROUGH;
    state.conn_mode = CONN_MODE_SEQ;
    slots[1] = SLOT_CONNECTED;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_CONNECT |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_short_press(&state, 1, slots));

    /* A short press on an idle slot starts pairing. */
    slots[2] = SLOT_IDLE;
    CHECK_EQ_INT(MODE_ACTION_RELEASE | MODE_ACTION_PAIR |
                     MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_short_press(&state, 2, slots));

    /* Slide mode changes. */
    state.target = TARGET_BT2;
    state.conn_mode = CONN_MODE_SEQ;
    CHECK_EQ_INT(MODE_ACTION_ADVERTISE_OTHERS,
                 mode_plan_slide_change(&state, CONN_MODE_MULTI, slots));

    state.conn_mode = CONN_MODE_MULTI;
    CHECK_EQ_INT(0, mode_plan_slide_change(&state, CONN_MODE_MULTI, slots));
    slots[1] = SLOT_CONNECTED;
    CHECK_EQ_INT(MODE_ACTION_DISCONNECT_OTHERS | MODE_ACTION_CONNECT,
                 mode_plan_slide_change(&state, CONN_MODE_SEQ, slots));

    state.target = TARGET_PASSTHROUGH;
    CHECK_EQ_INT(MODE_ACTION_DISCONNECT_OTHERS,
                 mode_plan_slide_change(&state, CONN_MODE_SEQ, slots));
}

#include "buttons.h"
#include "test.h"

#include <string.h>

static void update(buttons_t *buttons, uint8_t mask, uint32_t now,
                   button_event_t events[BUTTON_COUNT])
{
    buttons_update(buttons, mask, now, events);
}

void test_buttons(void)
{
    buttons_t buttons;
    button_event_t events[BUTTON_COUNT];

    buttons_init(&buttons, 0, 0);
    CHECK(!buttons_is_pressed(&buttons, BUTTON_PASS));
    CHECK_EQ_INT(0, buttons_pressed_mask(&buttons));

    /* A bounce shorter than the debounce interval is ignored. */
    update(&buttons, 0x01, 0, events);
    update(&buttons, 0x01, 5, events);
    update(&buttons, 0x00, 10, events);
    update(&buttons, 0x00, 20, events);
    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        CHECK_EQ_INT(BUTTON_EVENT_NONE, events[i]);
    }
    CHECK(!buttons_is_pressed(&buttons, BUTTON_PASS));

    /* A press held past the debounce interval and then released is short. */
    update(&buttons, 0x01, 30, events);
    update(&buttons, 0x01, 40, events);
    CHECK(buttons_is_pressed(&buttons, BUTTON_PASS));
    update(&buttons, 0x00, 50, events);
    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        CHECK_EQ_INT(BUTTON_EVENT_NONE, events[i]);
    }
    update(&buttons, 0x00, 60, events);
    CHECK_EQ_INT(BUTTON_EVENT_SHORT, events[BUTTON_PASS]);
    CHECK_EQ_INT(BUTTON_EVENT_NONE, events[BUTTON_BT1]);

    /* A long press is emitted once, and the following release is not short. */
    memset(events, 0xFF, sizeof(events));
    update(&buttons, 0x02, 100, events);
    update(&buttons, 0x02, 110, events);
    CHECK(buttons_is_pressed(&buttons, BUTTON_BT1));
    update(&buttons, 0x02, 5000, events);
    CHECK_EQ_INT(BUTTON_EVENT_NONE, events[BUTTON_BT1]);
    update(&buttons, 0x02, 5100, events);
    CHECK_EQ_INT(BUTTON_EVENT_LONG, events[BUTTON_BT1]);
    update(&buttons, 0x02, 5200, events);
    CHECK_EQ_INT(BUTTON_EVENT_NONE, events[BUTTON_BT1]);
    update(&buttons, 0x00, 5300, events);
    update(&buttons, 0x00, 5400, events);
    CHECK_EQ_INT(BUTTON_EVENT_NONE, events[BUTTON_BT1]);
    CHECK(!buttons_is_pressed(&buttons, BUTTON_BT1));

    /* Buttons are independent. */
    update(&buttons, 0x11, 6000, events);
    update(&buttons, 0x11, 6010, events);
    CHECK(buttons_is_pressed(&buttons, BUTTON_PASS));
    CHECK(buttons_is_pressed(&buttons, BUTTON_BT4));
    update(&buttons, 0x01, 6020, events);
    update(&buttons, 0x01, 6030, events);
    CHECK(buttons_is_pressed(&buttons, BUTTON_PASS));
    CHECK(!buttons_is_pressed(&buttons, BUTTON_BT4));
    CHECK_EQ_INT(BUTTON_EVENT_SHORT, events[BUTTON_BT4]);

    /* A button held at power-on is immediately considered pressed. */
    buttons_init(&buttons, 0x11, 7000);
    CHECK(buttons_is_pressed(&buttons, BUTTON_PASS));
    CHECK(buttons_is_pressed(&buttons, BUTTON_BT4));
    update(&buttons, 0x11, 7000, events);
    update(&buttons, 0x11, 12000, events);
    CHECK_EQ_INT(BUTTON_EVENT_LONG, events[BUTTON_PASS]);
    CHECK_EQ_INT(BUTTON_EVENT_LONG, events[BUTTON_BT4]);
}

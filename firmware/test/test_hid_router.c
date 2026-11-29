#include "hid_router.h"
#include "test.h"

#include <string.h>

static void reset_input(hid_input_t *input)
{
    memset(input, 0, sizeof(*input));
}

void test_hid_router(void)
{
    hid_router_t router;
    hid_input_t input;
    uint8_t report[HID_ROUTER_NKRO_REPORT_SIZE];

    hid_router_init(&router);
    CHECK(!hid_router_keyboard_pending(&router));

    reset_input(&input);
    input.keyboard = true;
    input.modifiers = 0x02;
    input.keys[0] = 0x10;
    hid_router_apply(&router, 0, &input);
    CHECK(hid_router_keyboard_pending(&router));

    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x02, report[0]);
    CHECK_EQ_INT(0x10, report[1]);
    CHECK(!hid_router_keyboard_pending(&router));

    /* An identical report does not create new work. */
    hid_router_apply(&router, 0, &input);
    CHECK(!hid_router_keyboard_pending(&router));

    /* Two keyboard sources are merged. */
    reset_input(&input);
    input.keyboard = true;
    input.keys[1] = 0x80;
    hid_router_apply(&router, 1, &input);
    CHECK(hid_router_keyboard_pending(&router));
    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x10, report[1]);
    CHECK_EQ_INT(0x80, report[2]);

    /* Removing one source releases only its keys. */
    hid_router_clear_source(&router, 0);
    CHECK(hid_router_keyboard_pending(&router));
    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x00, report[1]);
    CHECK_EQ_INT(0x80, report[2]);

    /* Boot reports contain modifiers and at most six key codes. */
    reset_input(&input);
    input.keyboard = true;
    input.modifiers = 0x01;
    for (unsigned usage = 1; usage <= 8; usage++) {
        input.keys[usage / 8] |= (uint8_t)(1u << (usage % 8));
    }
    hid_router_apply(&router, 2, &input);
    uint8_t boot[HID_ROUTER_BOOT_REPORT_SIZE];
    CHECK_EQ_INT(HID_ROUTER_BOOT_REPORT_SIZE,
                 hid_router_build_boot(&router, boot));
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x01, boot[0]);
    CHECK_EQ_INT(0x00, boot[1]);
    CHECK_EQ_INT(1, boot[2]);
    CHECK_EQ_INT(2, boot[3]);
    CHECK_EQ_INT(3, boot[4]);
    CHECK_EQ_INT(4, boot[5]);
    CHECK_EQ_INT(5, boot[6]);
    CHECK_EQ_INT(6, boot[7]);

    /* Mouse movement accumulates until a report is taken. */
    reset_input(&input);
    input.mouse = true;
    input.buttons = 0x01;
    input.x = 5;
    input.y = -5;
    input.wheel = 2;
    hid_router_apply(&router, 3, &input);
    input.x = 3;
    input.y = 1;
    input.wheel = 0;
    hid_router_apply(&router, 3, &input);

    CHECK(hid_router_mouse_pending(&router));
    uint8_t mouse[HID_ROUTER_MOUSE_REPORT_SIZE];
    CHECK(hid_router_take_mouse(&router, mouse));
    CHECK_EQ_INT(0x01, mouse[0]);
    CHECK_EQ_INT(8, (int16_t)(mouse[1] | (mouse[2] << 8)));
    CHECK_EQ_INT(-4, (int16_t)(mouse[3] | (mouse[4] << 8)));
    CHECK_EQ_INT(2, (int8_t)mouse[5]);
    CHECK(!hid_router_mouse_pending(&router));

    /* A button release alone still produces a report. */
    reset_input(&input);
    input.mouse = true;
    input.buttons = 0;
    hid_router_apply(&router, 3, &input);
    CHECK(hid_router_mouse_pending(&router));
    CHECK(hid_router_take_mouse(&router, mouse));
    CHECK_EQ_INT(0x00, mouse[0]);
    CHECK(!hid_router_mouse_pending(&router));

    /* Relative movement is clamped to the 16-bit report field. */
    reset_input(&input);
    input.mouse = true;
    input.x = 40000;
    input.y = -40000;
    hid_router_apply(&router, 3, &input);
    CHECK(hid_router_take_mouse(&router, mouse));
    CHECK_EQ_INT(32767, (int16_t)(mouse[1] | (mouse[2] << 8)));
    CHECK_EQ_INT(-32768, (int16_t)(mouse[3] | (mouse[4] << 8)));

    /* Consumer usage is edge-triggered. */
    CHECK(!hid_router_consumer_pending(&router));
    reset_input(&input);
    input.consumer = true;
    input.consumer_usage = 0x00E9;
    hid_router_apply(&router, 4, &input);
    CHECK(hid_router_consumer_pending(&router));
    uint8_t media[HID_ROUTER_CONSUMER_REPORT_SIZE];
    hid_router_build_consumer(&router, media);
    hid_router_commit_consumer(&router);
    CHECK_EQ_INT(0xE9, media[0]);
    CHECK_EQ_INT(0x00, media[1]);
    CHECK(!hid_router_consumer_pending(&router));

    input.consumer_usage = 0;
    hid_router_apply(&router, 4, &input);
    CHECK(hid_router_consumer_pending(&router));
    hid_router_build_consumer(&router, media);
    hid_router_commit_consumer(&router);
    CHECK_EQ_INT(0x00, media[0]);
    CHECK_EQ_INT(0x00, media[1]);

    /* Release-all clears keys, buttons, and consumer state. */
    reset_input(&input);
    input.keyboard = true;
    input.keys[0] = 0x01;
    input.mouse = true;
    input.buttons = 0x02;
    input.consumer = true;
    input.consumer_usage = 0x00E9;
    hid_router_apply(&router, 5, &input);
    hid_router_build_nkro(&router, report);
    hid_router_take_mouse(&router, mouse);
    hid_router_build_consumer(&router, media);
    hid_router_commit_consumer(&router);

    hid_router_release_all(&router);
    CHECK(hid_router_keyboard_pending(&router));
    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x00, report[0]);
    CHECK_EQ_INT(0x00, report[1]);
    CHECK(hid_router_mouse_pending(&router));
    hid_router_take_mouse(&router, mouse);
    CHECK_EQ_INT(0x00, mouse[0]);
    CHECK(hid_router_consumer_pending(&router));
    hid_router_build_consumer(&router, media);
    hid_router_commit_consumer(&router);
    CHECK_EQ_INT(0x00, media[0]);

    /* Accumulated movement saturates instead of overflowing. */
    reset_input(&input);
    input.mouse = true;
    input.x = INT32_MAX;
    input.y = INT32_MIN;
    input.wheel = INT32_MAX;
    hid_router_apply(&router, 7, &input);
    hid_router_apply(&router, 7, &input);
    CHECK(hid_router_take_mouse(&router, mouse));
    CHECK_EQ_INT(INT16_MAX, (int16_t)(mouse[1] | (mouse[2] << 8)));
    CHECK_EQ_INT(INT16_MIN, (int16_t)(mouse[3] | (mouse[4] << 8)));
    CHECK_EQ_INT(INT8_MAX, (int8_t)mouse[5]);

    /* A transport reconnect resends the current state even without a change. */
    reset_input(&input);
    input.keyboard = true;
    input.keys[0] = 0x04;
    hid_router_apply(&router, 6, &input);
    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK(!hid_router_keyboard_pending(&router));
    hid_router_resend(&router);
    CHECK(hid_router_keyboard_pending(&router));
    hid_router_build_nkro(&router, report);
    hid_router_commit_keyboard(&router);
    CHECK_EQ_INT(0x04, report[1]);
}

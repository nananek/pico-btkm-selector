#include "leds.h"
#include "test.h"

#include <string.h>

void test_leds(void)
{
    led_slot_state_t slots[LED_COUNT];

    /* Connected is steady on. */
    CHECK(leds_pattern_on(LED_SLOT_CONNECTED, 0));
    CHECK(leds_pattern_on(LED_SLOT_CONNECTED, 12345));
    CHECK(!leds_pattern_on(LED_SLOT_OFF, 0));

    /* Connecting is 500 ms on, 500 ms off. */
    CHECK(leds_pattern_on(LED_SLOT_CONNECTING, 0));
    CHECK(leds_pattern_on(LED_SLOT_CONNECTING, 499));
    CHECK(!leds_pattern_on(LED_SLOT_CONNECTING, 500));
    CHECK(!leds_pattern_on(LED_SLOT_CONNECTING, 999));
    CHECK(leds_pattern_on(LED_SLOT_CONNECTING, 1000));

    /* Pairing is 100 on, 100 off, 100 on, 700 off. */
    CHECK(leds_pattern_on(LED_SLOT_PAIRING, 0));
    CHECK(leds_pattern_on(LED_SLOT_PAIRING, 99));
    CHECK(!leds_pattern_on(LED_SLOT_PAIRING, 100));
    CHECK(!leds_pattern_on(LED_SLOT_PAIRING, 199));
    CHECK(leds_pattern_on(LED_SLOT_PAIRING, 200));
    CHECK(leds_pattern_on(LED_SLOT_PAIRING, 299));
    CHECK(!leds_pattern_on(LED_SLOT_PAIRING, 300));
    CHECK(!leds_pattern_on(LED_SLOT_PAIRING, 999));
    CHECK(leds_pattern_on(LED_SLOT_PAIRING, 1000));

    /* Only the active slot may light. */
    memset(slots, 0, sizeof(slots));
    slots[0] = LED_SLOT_CONNECTED;
    slots[1] = LED_SLOT_CONNECTED;
    slots[2] = LED_SLOT_CONNECTED;
    slots[3] = LED_SLOT_CONNECTED;

    CHECK_EQ_INT(0x01, leds_update(0, 1, slots));
    CHECK_EQ_INT(0x08, leds_update(0, 4, slots));
    CHECK_EQ_INT(0x00, leds_update(0, 0, slots));
    CHECK_EQ_INT(0x00, leds_update(0, 5, slots));

    slots[1] = LED_SLOT_CONNECTING;
    CHECK_EQ_INT(0x02, leds_update(0, 2, slots));
    CHECK_EQ_INT(0x00, leds_update(500, 2, slots));

    slots[2] = LED_SLOT_PAIRING;
    CHECK_EQ_INT(0x04, leds_update(200, 3, slots));
    CHECK_EQ_INT(0x00, leds_update(300, 3, slots));

    /* Inactive slots stay dark even when connected. */
    slots[3] = LED_SLOT_CONNECTED;
    CHECK_EQ_INT(0x00, leds_update(0, 0, slots));
    CHECK_EQ_INT(0x00, leds_update(0, 5, slots));
}

#include "leds.h"

bool leds_pattern_on(led_slot_state_t state, uint32_t now_ms)
{
    uint32_t phase = now_ms % 1000u;

    switch (state) {
    case LED_SLOT_CONNECTED:
        return true;
    case LED_SLOT_CONNECTING:
        return phase < 500u;
    case LED_SLOT_PAIRING:
        return phase < 100u || (phase >= 200u && phase < 300u);
    case LED_SLOT_OFF:
    default:
        return false;
    }
}

uint8_t leds_update(uint32_t now_ms, uint8_t active_target,
                    const led_slot_state_t slots[LED_COUNT])
{
    uint8_t mask = 0;

    if (active_target < 1u || active_target > LED_COUNT) {
        return 0;
    }

    unsigned index = (unsigned)(active_target - 1u);
    if (leds_pattern_on(slots[index], now_ms)) {
        mask |= (uint8_t)(1u << index);
    }
    return mask;
}

#ifndef BTKM_LEDS_H
#define BTKM_LEDS_H

#include <stdbool.h>
#include <stdint.h>

#define LED_COUNT 4u

typedef enum {
    LED_SLOT_OFF = 0,
    LED_SLOT_CONNECTED,
    LED_SLOT_CONNECTING,
    LED_SLOT_PAIRING,
} led_slot_state_t;

/* A target of 0 is USB passthrough; 1..4 selects a BLE slot. */
uint8_t leds_update(uint32_t now_ms, uint8_t active_target,
                    const led_slot_state_t slots[LED_COUNT]);

bool leds_pattern_on(led_slot_state_t state, uint32_t now_ms);

#endif

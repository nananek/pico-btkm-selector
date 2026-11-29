#include "buttons.h"

#include <stddef.h>

static bool mask_bit(uint8_t mask, unsigned index)
{
    return (mask & (uint8_t)(1u << index)) != 0u;
}

void buttons_init(buttons_t *buttons, uint8_t pressed_mask, uint32_t now_ms)
{
    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        bool pressed = mask_bit(pressed_mask, i);
        buttons->stable[i] = pressed;
        buttons->candidate[i] = pressed;
        buttons->candidate_since[i] = now_ms;
        buttons->pressed_since[i] = now_ms;
        buttons->long_sent[i] = false;
    }
    buttons->initialized = true;
}

void buttons_update(buttons_t *buttons, uint8_t pressed_mask, uint32_t now_ms,
                    button_event_t events[BUTTON_COUNT])
{
    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        events[i] = BUTTON_EVENT_NONE;
    }

    if (!buttons->initialized) {
        buttons_init(buttons, pressed_mask, now_ms);
        return;
    }

    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        bool raw = mask_bit(pressed_mask, i);

        if (raw != buttons->candidate[i]) {
            buttons->candidate[i] = raw;
            buttons->candidate_since[i] = now_ms;
        }

        if (buttons->candidate[i] != buttons->stable[i] &&
            (uint32_t)(now_ms - buttons->candidate_since[i]) >= BUTTON_DEBOUNCE_MS) {
            bool was_pressed = buttons->stable[i];

            buttons->stable[i] = buttons->candidate[i];
            if (buttons->stable[i]) {
                buttons->pressed_since[i] = buttons->candidate_since[i];
                buttons->long_sent[i] = false;
            } else {
                if (was_pressed && !buttons->long_sent[i]) {
                    events[i] = BUTTON_EVENT_SHORT;
                }
                buttons->long_sent[i] = false;
            }
        }

        if (buttons->stable[i] && !buttons->long_sent[i] &&
            (uint32_t)(now_ms - buttons->pressed_since[i]) >= BUTTON_LONG_PRESS_MS) {
            buttons->long_sent[i] = true;
            events[i] = BUTTON_EVENT_LONG;
        }
    }
}

bool buttons_is_pressed(const buttons_t *buttons, button_id_t id)
{
    if ((unsigned)id >= BUTTON_COUNT) {
        return false;
    }
    return buttons->stable[id];
}

uint8_t buttons_pressed_mask(const buttons_t *buttons)
{
    uint8_t mask = 0;

    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        if (buttons->stable[i]) {
            mask |= (uint8_t)(1u << i);
        }
    }
    return mask;
}

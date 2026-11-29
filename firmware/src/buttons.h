#ifndef BTKM_BUTTONS_H
#define BTKM_BUTTONS_H

#include <stdbool.h>
#include <stdint.h>

#define BUTTON_COUNT 5u
#define BUTTON_DEBOUNCE_MS 10u
#define BUTTON_LONG_PRESS_MS 5000u

typedef enum {
    BUTTON_PASS = 0,
    BUTTON_BT1 = 1,
    BUTTON_BT2 = 2,
    BUTTON_BT3 = 3,
    BUTTON_BT4 = 4,
} button_id_t;

typedef enum {
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_SHORT,
    BUTTON_EVENT_LONG,
} button_event_t;

typedef struct {
    bool stable[BUTTON_COUNT];
    bool candidate[BUTTON_COUNT];
    uint32_t candidate_since[BUTTON_COUNT];
    uint32_t pressed_since[BUTTON_COUNT];
    bool long_sent[BUTTON_COUNT];
    bool initialized;
} buttons_t;

/* Sets the initial debounced state from the level present at power-on. */
void buttons_init(buttons_t *buttons, uint8_t pressed_mask, uint32_t now_ms);

/*
 * Advances the debounce and long-press state machines. pressed_mask has bit n
 * set when button n is pressed. events must hold BUTTON_COUNT entries; every
 * entry is overwritten with NONE or the event produced by this call.
 */
void buttons_update(buttons_t *buttons, uint8_t pressed_mask, uint32_t now_ms,
                    button_event_t events[BUTTON_COUNT]);

bool buttons_is_pressed(const buttons_t *buttons, button_id_t id);
uint8_t buttons_pressed_mask(const buttons_t *buttons);

#endif

#ifndef BTKM_MODE_H
#define BTKM_MODE_H

#include <stdbool.h>
#include <stdint.h>

#define MODE_SLOT_COUNT 4u
#define MODE_SLIDE_DEBOUNCE_MS 20u

typedef enum {
    TARGET_PASSTHROUGH = 0,
    TARGET_BT1 = 1,
    TARGET_BT2 = 2,
    TARGET_BT3 = 3,
    TARGET_BT4 = 4,
} mode_target_t;

typedef enum {
    CONN_MODE_SEQ = 0,
    CONN_MODE_MULTI = 1,
} conn_mode_t;

typedef enum {
    SLOT_IDLE = 0,
    SLOT_CONNECTING,
    SLOT_CONNECTED,
    SLOT_PAIRING,
} slot_state_t;

#define MODE_ACTION_RELEASE (1u << 0)
#define MODE_ACTION_DISCONNECT (1u << 1)
#define MODE_ACTION_DISCONNECT_OTHERS (1u << 2)
#define MODE_ACTION_CONNECT (1u << 3)
#define MODE_ACTION_ADVERTISE (1u << 4)
#define MODE_ACTION_PAIR (1u << 5)
#define MODE_ACTION_CLEAR_SLOT (1u << 6)
#define MODE_ACTION_ADVERTISE_OTHERS (1u << 7)

typedef struct {
    mode_target_t target;
    conn_mode_t conn_mode;
} mode_state_t;

typedef struct {
    conn_mode_t candidate;
    conn_mode_t stable;
    uint32_t candidate_since;
    bool initialized;
} mode_slide_t;

void mode_slide_init(mode_slide_t *slide, conn_mode_t initial, uint32_t now_ms);

/* Returns true when a debounced slide change takes effect. */
bool mode_slide_update(mode_slide_t *slide, conn_mode_t raw, uint32_t now_ms);

uint32_t mode_plan_switch(const mode_state_t *state, mode_target_t next,
                          const slot_state_t slots[MODE_SLOT_COUNT]);
uint32_t mode_plan_long_press(const mode_state_t *state, uint8_t slot_index,
                              const slot_state_t slots[MODE_SLOT_COUNT]);
uint32_t mode_plan_short_press(const mode_state_t *state, uint8_t slot_index,
                               const slot_state_t slots[MODE_SLOT_COUNT]);
uint32_t mode_plan_slide_change(const mode_state_t *state, conn_mode_t next,
                                const slot_state_t slots[MODE_SLOT_COUNT]);

mode_target_t mode_target_for_button(uint8_t button_index);

#endif

#ifndef BTKM_HID_TYPES_H
#define BTKM_HID_TYPES_H

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>

#define HID_NKRO_BYTES 32u
#define HID_NKRO_USAGES 256u

static inline int32_t hid_saturating_add_i32(int32_t a, int32_t b)
{
    if (b > 0 && a > INT32_MAX - b) {
        return INT32_MAX;
    }
    if (b < 0 && a < INT32_MIN - b) {
        return INT32_MIN;
    }
    return a + b;
}

typedef struct {
    bool keyboard;
    uint8_t modifiers;
    uint8_t keys[HID_NKRO_BYTES];

    bool mouse;
    uint8_t buttons;
    int32_t x;
    int32_t y;
    int32_t wheel;

    bool consumer;
    uint16_t consumer_usage;
} hid_input_t;

#endif

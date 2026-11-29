#ifndef BTKM_HID_TYPES_H
#define BTKM_HID_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#define HID_NKRO_BYTES 32u
#define HID_NKRO_USAGES 256u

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

#ifndef BTKM_HID_PARSER_H
#define BTKM_HID_PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hid_types.h"

#define HID_MAX_FIELDS 64u
#define HID_MAX_LOCAL_USAGES 32u
#define HID_MAX_FIELD_ITEMS 1024u
#define HID_MAX_REPORT_ID 256u

#define HID_FIELD_CONSTANT 0x01u
#define HID_FIELD_VARIABLE 0x02u
#define HID_FIELD_RELATIVE 0x04u

typedef enum {
    HID_ROLE_IGNORE = 0,
    HID_ROLE_KEYBOARD_MODIFIERS,
    HID_ROLE_KEYBOARD_BITMAP,
    HID_ROLE_KEYBOARD_ARRAY,
    HID_ROLE_MOUSE_BUTTONS,
    HID_ROLE_MOUSE_X,
    HID_ROLE_MOUSE_Y,
    HID_ROLE_MOUSE_WHEEL,
    HID_ROLE_CONSUMER,
} hid_role_t;

typedef struct {
    uint8_t report_id;
    uint8_t role;
    uint8_t report_size;
    uint8_t flags;
    uint16_t report_count;
    uint16_t usage_page;
    uint16_t usage_min;
    uint16_t usage_max;
    uint16_t bit_offset;
    int32_t logical_min;
    int32_t logical_max;
} hid_field_t;

typedef struct {
    hid_field_t fields[HID_MAX_FIELDS];
    uint16_t field_count;
    uint16_t report_bits[HID_MAX_REPORT_ID];
    bool has_report_id;
    bool valid;
} hid_device_t;

/*
 * Parses the input items of a HID report descriptor. Output and feature items
 * are skipped because the gadget only needs inbound reports.
 */
bool hid_parser_parse(hid_device_t *device, const uint8_t *descriptor, size_t length);

/* Payload size in bytes, excluding the report ID byte. */
size_t hid_parser_report_size(const hid_device_t *device, uint8_t report_id);

/*
 * Decodes one report into normalized state. data points at the whole report,
 * including the report ID byte when the descriptor declares report IDs.
 */
void hid_parser_decode(const hid_device_t *device, uint8_t report_id,
                       const uint8_t *data, size_t length, hid_input_t *out);

#endif

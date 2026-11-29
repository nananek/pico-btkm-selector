#ifndef BTKM_HID_ROUTER_H
#define BTKM_HID_ROUTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hid_types.h"

#define HID_ROUTER_MAX_SOURCES 8u
#define HID_ROUTER_NKRO_REPORT_SIZE 33u
#define HID_ROUTER_BOOT_REPORT_SIZE 8u
#define HID_ROUTER_MOUSE_REPORT_SIZE 6u
#define HID_ROUTER_CONSUMER_REPORT_SIZE 2u

typedef struct {
    bool active;
    uint8_t modifiers;
    uint8_t keys[HID_NKRO_BYTES];
    uint8_t mouse_buttons;
    uint16_t consumer_usage;
} hid_router_source_t;

typedef struct {
    hid_router_source_t sources[HID_ROUTER_MAX_SOURCES];
    int32_t mouse_x;
    int32_t mouse_y;
    int32_t mouse_wheel;
    uint8_t last_sent_buttons;
    uint32_t keyboard_revision;
    uint32_t keyboard_sent_revision;
    uint16_t last_sent_consumer;
    bool consumer_sent_valid;
} hid_router_t;

void hid_router_init(hid_router_t *router);

/*
 * Merges one decoded report from a source. A source maps to a downstream
 * interface; applying a keyboard report replaces that source's key state,
 * while mouse movement accumulates until it is sent.
 */
void hid_router_apply(hid_router_t *router, uint8_t source, const hid_input_t *input);

/* Removes a source (unplug or failed interface) and releases its state. */
void hid_router_clear_source(hid_router_t *router, uint8_t source);

bool hid_router_keyboard_pending(const hid_router_t *router);
void hid_router_build_nkro(const hid_router_t *router,
                           uint8_t out[HID_ROUTER_NKRO_REPORT_SIZE]);
size_t hid_router_build_boot(const hid_router_t *router,
                             uint8_t out[HID_ROUTER_BOOT_REPORT_SIZE]);
void hid_router_commit_keyboard(hid_router_t *router);

bool hid_router_mouse_pending(const hid_router_t *router);
void hid_router_build_mouse(const hid_router_t *router,
                            uint8_t out[HID_ROUTER_MOUSE_REPORT_SIZE]);
bool hid_router_take_mouse(hid_router_t *router, uint8_t out[HID_ROUTER_MOUSE_REPORT_SIZE]);
void hid_router_commit_mouse(hid_router_t *router);

bool hid_router_consumer_pending(const hid_router_t *router);
void hid_router_build_consumer(const hid_router_t *router,
                               uint8_t out[HID_ROUTER_CONSUMER_REPORT_SIZE]);
void hid_router_commit_consumer(hid_router_t *router);

/* Clears all pressed keys, buttons, and consumer usages. */
void hid_router_release_all(hid_router_t *router);

/* Forces the current state to be sent again after a transport reconnects. */
void hid_router_resend(hid_router_t *router);

#endif

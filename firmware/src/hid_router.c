#include "hid_router.h"

#include <string.h>

static void merged_keyboard(const hid_router_t *router, uint8_t *modifiers,
                            uint8_t keys[HID_NKRO_BYTES])
{
    *modifiers = 0;
    memset(keys, 0, HID_NKRO_BYTES);

    for (unsigned s = 0; s < HID_ROUTER_MAX_SOURCES; s++) {
        const hid_router_source_t *source = &router->sources[s];
        if (!source->active) {
            continue;
        }
        *modifiers |= source->modifiers;
        for (unsigned i = 0; i < HID_NKRO_BYTES; i++) {
            keys[i] |= source->keys[i];
        }
    }
}

static uint8_t merged_mouse_buttons(const hid_router_t *router)
{
    uint8_t buttons = 0;

    for (unsigned s = 0; s < HID_ROUTER_MAX_SOURCES; s++) {
        if (router->sources[s].active) {
            buttons |= router->sources[s].mouse_buttons;
        }
    }
    return buttons;
}

static uint16_t merged_consumer(const hid_router_t *router)
{
    uint16_t usage = 0;

    for (unsigned s = 0; s < HID_ROUTER_MAX_SOURCES; s++) {
        if (router->sources[s].active && router->sources[s].consumer_usage != 0u) {
            usage = router->sources[s].consumer_usage;
        }
    }
    return usage;
}

static int16_t clamp_i16(int32_t value)
{
    if (value > INT16_MAX) {
        return INT16_MAX;
    }
    if (value < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)value;
}

static int8_t clamp_i8(int32_t value)
{
    if (value > INT8_MAX) {
        return INT8_MAX;
    }
    if (value < INT8_MIN) {
        return INT8_MIN;
    }
    return (int8_t)value;
}

void hid_router_init(hid_router_t *router)
{
    memset(router, 0, sizeof(*router));
    router->consumer_sent_valid = true;
}

void hid_router_apply(hid_router_t *router, uint8_t source_index,
                      const hid_input_t *input)
{
    if (router == NULL || input == NULL || source_index >= HID_ROUTER_MAX_SOURCES) {
        return;
    }

    hid_router_source_t *source = &router->sources[source_index];

    if (input->keyboard) {
        bool changed = !source->active ||
                       source->modifiers != input->modifiers ||
                       memcmp(source->keys, input->keys, HID_NKRO_BYTES) != 0;

        source->active = true;
        source->modifiers = input->modifiers;
        memcpy(source->keys, input->keys, HID_NKRO_BYTES);
        if (changed) {
            router->keyboard_revision++;
        }
    }

    if (input->mouse) {
        source->active = true;
        source->mouse_buttons = input->buttons;
        router->mouse_x = hid_saturating_add_i32(router->mouse_x, input->x);
        router->mouse_y = hid_saturating_add_i32(router->mouse_y, input->y);
        router->mouse_wheel = hid_saturating_add_i32(router->mouse_wheel, input->wheel);
    }

    if (input->consumer) {
        source->active = true;
        source->consumer_usage = input->consumer_usage;
    }
}

void hid_router_clear_source(hid_router_t *router, uint8_t source_index)
{
    if (router == NULL || source_index >= HID_ROUTER_MAX_SOURCES) {
        return;
    }

    hid_router_source_t *source = &router->sources[source_index];
    bool had_keyboard = false;

    if (source->modifiers != 0u) {
        had_keyboard = true;
    }
    for (unsigned i = 0; i < HID_NKRO_BYTES; i++) {
        if (source->keys[i] != 0u) {
            had_keyboard = true;
            break;
        }
    }

    memset(source, 0, sizeof(*source));
    if (had_keyboard) {
        router->keyboard_revision++;
    }
}

bool hid_router_keyboard_pending(const hid_router_t *router)
{
    return router->keyboard_revision != router->keyboard_sent_revision;
}

void hid_router_build_nkro(const hid_router_t *router,
                           uint8_t out[HID_ROUTER_NKRO_REPORT_SIZE])
{
    uint8_t keys[HID_NKRO_BYTES];

    merged_keyboard(router, &out[0], keys);
    memcpy(&out[1], keys, HID_NKRO_BYTES);
}

size_t hid_router_build_boot(const hid_router_t *router,
                             uint8_t out[HID_ROUTER_BOOT_REPORT_SIZE])
{
    uint8_t keys[HID_NKRO_BYTES];
    uint8_t modifiers;
    size_t used = 0;

    memset(out, 0, HID_ROUTER_BOOT_REPORT_SIZE);
    merged_keyboard(router, &modifiers, keys);
    out[0] = modifiers;

    for (unsigned usage = 1; usage < HID_NKRO_USAGES && used < 6u; usage++) {
        if (usage >= 0xE0u && usage <= 0xE7u) {
            continue;
        }
        uint8_t bit = (uint8_t)(1u << (usage % 8u));
        if ((keys[usage / 8u] & bit) != 0u) {
            out[2u + used] = (uint8_t)usage;
            used++;
        }
    }

    return HID_ROUTER_BOOT_REPORT_SIZE;
}

void hid_router_commit_keyboard(hid_router_t *router)
{
    router->keyboard_sent_revision = router->keyboard_revision;
}

bool hid_router_mouse_pending(const hid_router_t *router)
{
    return merged_mouse_buttons(router) != router->last_sent_buttons ||
           router->mouse_x != 0 || router->mouse_y != 0 ||
           router->mouse_wheel != 0;
}

void hid_router_build_mouse(const hid_router_t *router,
                            uint8_t out[HID_ROUTER_MOUSE_REPORT_SIZE])
{
    uint8_t buttons = merged_mouse_buttons(router);
    int16_t x = clamp_i16(router->mouse_x);
    int16_t y = clamp_i16(router->mouse_y);
    int8_t wheel = clamp_i8(router->mouse_wheel);

    out[0] = (uint8_t)(buttons & 0x1Fu);
    out[1] = (uint8_t)(x & 0xFF);
    out[2] = (uint8_t)((uint16_t)x >> 8);
    out[3] = (uint8_t)(y & 0xFF);
    out[4] = (uint8_t)((uint16_t)y >> 8);
    out[5] = (uint8_t)wheel;
}

void hid_router_commit_mouse(hid_router_t *router)
{
    router->mouse_x = 0;
    router->mouse_y = 0;
    router->mouse_wheel = 0;
    router->last_sent_buttons = merged_mouse_buttons(router);
}

bool hid_router_take_mouse(hid_router_t *router,
                           uint8_t out[HID_ROUTER_MOUSE_REPORT_SIZE])
{
    if (!hid_router_mouse_pending(router)) {
        return false;
    }
    hid_router_build_mouse(router, out);
    hid_router_commit_mouse(router);
    return true;
}

bool hid_router_consumer_pending(const hid_router_t *router)
{
    return !router->consumer_sent_valid ||
           merged_consumer(router) != router->last_sent_consumer;
}

void hid_router_build_consumer(const hid_router_t *router,
                               uint8_t out[HID_ROUTER_CONSUMER_REPORT_SIZE])
{
    uint16_t usage = merged_consumer(router);

    out[0] = (uint8_t)(usage & 0xFF);
    out[1] = (uint8_t)(usage >> 8);
}

void hid_router_commit_consumer(hid_router_t *router)
{
    router->last_sent_consumer = merged_consumer(router);
    router->consumer_sent_valid = true;
}

void hid_router_resend(hid_router_t *router)
{
    router->keyboard_revision++;
    router->last_sent_buttons = 0xFFu;
    router->consumer_sent_valid = false;
}

void hid_router_release_all(hid_router_t *router)
{
    if (router == NULL) {
        return;
    }

    for (unsigned s = 0; s < HID_ROUTER_MAX_SOURCES; s++) {
        hid_router_source_t *source = &router->sources[s];
        bool had_keyboard = source->modifiers != 0u || source->keys[0] != 0u;

        for (unsigned i = 1; i < HID_NKRO_BYTES && !had_keyboard; i++) {
            had_keyboard = source->keys[i] != 0u;
        }
        if (had_keyboard) {
            router->keyboard_revision++;
        }
        memset(source, 0, sizeof(*source));
    }

    router->mouse_x = 0;
    router->mouse_y = 0;
    router->mouse_wheel = 0;
}

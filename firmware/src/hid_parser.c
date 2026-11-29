#include "hid_parser.h"

#include <string.h>

#define HID_GLOBAL_STACK_DEPTH 4u

typedef struct {
    uint16_t usage_page;
    int32_t logical_min;
    int32_t logical_max;
    uint8_t report_size;
    uint8_t report_id;
    uint16_t report_count;
} hid_global_t;

typedef struct {
    uint32_t usages[HID_MAX_LOCAL_USAGES];
    uint16_t usage_count;
    uint32_t usage_min;
    uint32_t usage_max;
    bool has_min_max;
} hid_local_t;

static int32_t sign_extend(uint32_t value, unsigned bits)
{
    if (bits == 0u) {
        return 0;
    }
    if (bits >= 32u) {
        return (int32_t)value;
    }
    uint32_t sign = 1u << (bits - 1u);
    return (int32_t)((value ^ sign) - sign);
}

static uint32_t usage_with_page(uint32_t value, unsigned size, uint16_t page)
{
    if (size == 4u) {
        return value;
    }
    return ((uint32_t)page << 16) | (value & 0xFFFFu);
}

static uint16_t usage_page_of(uint32_t usage, uint16_t fallback)
{
    uint16_t page = (uint16_t)(usage >> 16);
    return page != 0u ? page : fallback;
}

static hid_role_t role_for(uint16_t page, uint16_t usage_min, uint16_t usage_max,
                           uint8_t report_size, bool variable)
{
    if (page == 0x07u) {
        if (variable && report_size == 1u && usage_min >= 0xE0u && usage_max <= 0xE7u) {
            return HID_ROLE_KEYBOARD_MODIFIERS;
        }
        if (variable && report_size == 1u) {
            return HID_ROLE_KEYBOARD_BITMAP;
        }
        if (!variable && report_size == 8u) {
            return HID_ROLE_KEYBOARD_ARRAY;
        }
        return HID_ROLE_IGNORE;
    }

    if (page == 0x09u) {
        return HID_ROLE_MOUSE_BUTTONS;
    }

    if (page == 0x01u) {
        if (usage_min == 0x30u && usage_max == 0x30u) {
            return HID_ROLE_MOUSE_X;
        }
        if (usage_min == 0x31u && usage_max == 0x31u) {
            return HID_ROLE_MOUSE_Y;
        }
        if (usage_min == 0x38u && usage_max == 0x38u) {
            return HID_ROLE_MOUSE_WHEEL;
        }
        return HID_ROLE_IGNORE;
    }

    if (page == 0x0Cu) {
        return HID_ROLE_CONSUMER;
    }

    return HID_ROLE_IGNORE;
}

static hid_field_t *add_field(hid_device_t *device)
{
    if (device->field_count >= HID_MAX_FIELDS) {
        device->valid = false;
        return NULL;
    }
    hid_field_t *field = &device->fields[device->field_count++];
    memset(field, 0, sizeof(*field));
    return field;
}

static void add_variable_fields(hid_device_t *device, const hid_global_t *global,
                                const hid_local_t *local, uint16_t base_bit,
                                uint8_t flags)
{
    unsigned count = local->usage_count;
    if (count > global->report_count) {
        count = global->report_count;
    }

    for (unsigned i = 0; i < count; i++) {
        uint32_t usage = local->usages[i];
        uint16_t page = usage_page_of(usage, global->usage_page);
        uint16_t usage_min = (uint16_t)(usage & 0xFFFFu);
        hid_role_t role = role_for(page, usage_min, usage_min,
                                   global->report_size, true);
        hid_field_t *field = add_field(device);
        if (field == NULL) {
            return;
        }
        field->report_id = global->report_id;
        field->role = (uint8_t)role;
        field->report_size = global->report_size;
        field->flags = flags;
        field->report_count = 1;
        field->usage_page = page;
        field->usage_min = usage_min;
        field->usage_max = usage_min;
        field->bit_offset = (uint16_t)(base_bit + i * global->report_size);
        field->logical_min = global->logical_min;
        field->logical_max = global->logical_max;
    }
}

static void add_range_field(hid_device_t *device, const hid_global_t *global,
                            const hid_local_t *local, uint16_t base_bit,
                            uint8_t flags, bool variable)
{
    uint16_t page = global->usage_page;
    uint16_t usage_min = 0;
    uint16_t usage_max = 0;

    if (local->has_min_max) {
        page = usage_page_of(local->usage_min, global->usage_page);
        usage_min = (uint16_t)(local->usage_min & 0xFFFFu);
        usage_max = (uint16_t)(local->usage_max & 0xFFFFu);
    }

    hid_role_t role = role_for(page, usage_min, usage_max,
                               global->report_size, variable);
    hid_field_t *field = add_field(device);
    if (field == NULL) {
        return;
    }
    field->report_id = global->report_id;
    field->role = (uint8_t)role;
    field->report_size = global->report_size;
    field->flags = flags;
    field->report_count = global->report_count > HID_MAX_FIELD_ITEMS
                              ? HID_MAX_FIELD_ITEMS
                              : global->report_count;
    field->usage_page = page;
    field->usage_min = usage_min;
    field->usage_max = usage_max;
    field->bit_offset = base_bit;
    field->logical_min = global->logical_min;
    field->logical_max = global->logical_max;
}

bool hid_parser_parse(hid_device_t *device, const uint8_t *descriptor, size_t length)
{
    hid_global_t global = {0};
    hid_global_t stack[HID_GLOBAL_STACK_DEPTH];
    unsigned stack_depth = 0;
    hid_local_t local;
    size_t pos = 0;

    memset(device, 0, sizeof(*device));
    memset(&local, 0, sizeof(local));
    device->valid = true;

    while (pos < length) {
        uint8_t prefix = descriptor[pos++];
        if (prefix == 0xFEu) {
            if (pos + 2u > length) {
                device->valid = false;
                break;
            }
            uint8_t data_size = descriptor[pos++];
            pos++; /* long item tag */
            if (pos + data_size > length) {
                device->valid = false;
                break;
            }
            pos += data_size;
            continue;
        }

        unsigned item_size = prefix & 0x03u;
        if (item_size == 3u) {
            item_size = 4u;
        }
        if (pos + item_size > length) {
            device->valid = false;
            break;
        }

        uint32_t unsigned_value = 0;
        for (unsigned i = 0; i < item_size; i++) {
            unsigned_value |= (uint32_t)descriptor[pos + i] << (8u * i);
        }
        int32_t signed_value = sign_extend(unsigned_value, item_size * 8u);
        pos += item_size;

        uint8_t item_type = (uint8_t)((prefix >> 2) & 0x03u);
        uint8_t item_tag = (uint8_t)((prefix >> 4) & 0x0Fu);

        if (item_type == 1u) {
            /* Global item. */
            switch (item_tag) {
            case 0x0u:
                global.usage_page = (uint16_t)unsigned_value;
                break;
            case 0x1u:
                global.logical_min = signed_value;
                break;
            case 0x2u:
                global.logical_max = signed_value;
                break;
            case 0x7u:
                global.report_size = (uint8_t)unsigned_value;
                break;
            case 0x8u:
                global.report_id = (uint8_t)unsigned_value;
                device->has_report_id = true;
                break;
            case 0x9u:
                global.report_count = (uint16_t)unsigned_value;
                break;
            case 0xAu:
                if (stack_depth < HID_GLOBAL_STACK_DEPTH) {
                    stack[stack_depth++] = global;
                } else {
                    device->valid = false;
                }
                break;
            case 0xBu:
                if (stack_depth > 0u) {
                    global = stack[--stack_depth];
                } else {
                    device->valid = false;
                }
                break;
            default:
                break;
            }
            continue;
        }

        if (item_type == 2u) {
            /* Local item. */
            switch (item_tag) {
            case 0x0u:
                if (local.usage_count < HID_MAX_LOCAL_USAGES) {
                    local.usages[local.usage_count++] =
                        usage_with_page(unsigned_value, item_size, global.usage_page);
                } else {
                    device->valid = false;
                }
                break;
            case 0x1u:
                local.usage_min = usage_with_page(unsigned_value, item_size,
                                                  global.usage_page);
                local.has_min_max = true;
                break;
            case 0x2u:
                local.usage_max = usage_with_page(unsigned_value, item_size,
                                                  global.usage_page);
                local.has_min_max = true;
                break;
            default:
                break;
            }
            continue;
        }

        if (item_type != 0u) {
            continue;
        }

        if (item_type == 0u) {
            /* Main item. Local items apply to exactly one main item. */
            if (item_tag == 0x8u) {
                bool variable = (unsigned_value & HID_FIELD_VARIABLE) != 0u;
                bool constant = (unsigned_value & HID_FIELD_CONSTANT) != 0u;
                uint32_t bits = (uint32_t)global.report_size * global.report_count;
                uint16_t base_bit = device->report_bits[global.report_id];

                if ((uint32_t)base_bit + bits > 0xFFFFu) {
                    device->valid = false;
                    break;
                }

                if (!constant && global.report_size > 0u && global.report_count > 0u) {
                    if (variable && local.usage_count > 0u) {
                        add_variable_fields(device, &global, &local, base_bit,
                                            (uint8_t)unsigned_value);
                    } else {
                        add_range_field(device, &global, &local, base_bit,
                                        (uint8_t)unsigned_value, variable);
                    }
                }

                device->report_bits[global.report_id] =
                    (uint16_t)(base_bit + bits);
            }
            memset(&local, 0, sizeof(local));
            continue;
        }
    }

    if (device->field_count == 0u) {
        device->valid = false;
    }
    return device->valid;
}

size_t hid_parser_report_size(const hid_device_t *device, uint8_t report_id)
{
    if (device == NULL || !device->valid) {
        return 0;
    }
    return ((size_t)device->report_bits[report_id] + 7u) / 8u;
}

static uint32_t get_bits(const uint8_t *data, size_t length, size_t bit_offset,
                         unsigned bit_count)
{
    uint32_t value = 0;

    if (bit_count > 32u) {
        bit_count = 32u;
    }
    for (unsigned i = 0; i < bit_count; i++) {
        size_t bit = bit_offset + i;
        if (bit / 8u >= length) {
            return value;
        }
        if ((data[bit / 8u] & (uint8_t)(1u << (bit % 8u))) != 0u) {
            value |= 1u << i;
        }
    }
    return value;
}

static void decode_keyboard_value(hid_input_t *out, uint16_t usage, uint32_t value)
{
    if (value == 0u || usage == 0u || usage >= HID_NKRO_USAGES) {
        return;
    }
    if (usage >= 0xE0u && usage <= 0xE7u) {
        out->modifiers |= (uint8_t)(1u << (usage - 0xE0u));
    } else {
        out->keys[usage / 8u] |= (uint8_t)(1u << (usage % 8u));
    }
}

void hid_parser_decode(const hid_device_t *device, uint8_t report_id,
                       const uint8_t *data, size_t length, hid_input_t *out)
{
    memset(out, 0, sizeof(*out));
    if (device == NULL || !device->valid || data == NULL) {
        return;
    }

    size_t payload_offset = 0;
    if (device->has_report_id) {
        if (length < 1u) {
            return;
        }
        payload_offset = 1u;
    }
    size_t payload_bits = payload_offset * 8u;

    bool has_bitmap = false;
    for (unsigned f = 0; f < device->field_count; f++) {
        const hid_field_t *field = &device->fields[f];
        if (field->report_id == report_id &&
            field->role == HID_ROLE_KEYBOARD_BITMAP) {
            has_bitmap = true;
            break;
        }
    }

    for (unsigned f = 0; f < device->field_count; f++) {
        const hid_field_t *field = &device->fields[f];
        if (field->report_id != report_id || field->role == HID_ROLE_IGNORE) {
            continue;
        }

        switch (field->role) {
        case HID_ROLE_KEYBOARD_MODIFIERS:
        case HID_ROLE_KEYBOARD_BITMAP:
        case HID_ROLE_KEYBOARD_ARRAY:
            out->keyboard = true;
            break;
        case HID_ROLE_MOUSE_BUTTONS:
        case HID_ROLE_MOUSE_X:
        case HID_ROLE_MOUSE_Y:
        case HID_ROLE_MOUSE_WHEEL:
            out->mouse = true;
            break;
        case HID_ROLE_CONSUMER:
            out->consumer = true;
            break;
        default:
            break;
        }

        if (has_bitmap && field->role == HID_ROLE_KEYBOARD_ARRAY) {
            continue;
        }

        for (unsigned i = 0; i < field->report_count; i++) {
            size_t offset = payload_bits + field->bit_offset +
                            (size_t)i * field->report_size;
            uint32_t value = get_bits(data, length, offset, field->report_size);

            switch (field->role) {
            case HID_ROLE_KEYBOARD_MODIFIERS:
                if (value != 0u) {
                    uint16_t usage = (uint16_t)(field->usage_min + i);
                    if (usage >= 0xE0u && usage <= 0xE7u) {
                        out->modifiers |= (uint8_t)(1u << (usage - 0xE0u));
                    }
                }
                break;
            case HID_ROLE_KEYBOARD_BITMAP:
                if (value != 0u) {
                    decode_keyboard_value(out, (uint16_t)(field->usage_min + i), 1u);
                }
                break;
            case HID_ROLE_KEYBOARD_ARRAY:
                decode_keyboard_value(out, (uint16_t)value, 1u);
                break;
            case HID_ROLE_MOUSE_BUTTONS:
                if (field->flags & HID_FIELD_VARIABLE) {
                    if (value != 0u && i < 8u) {
                        out->buttons |= (uint8_t)(1u << i);
                    }
                } else if (value >= 1u && value <= 8u) {
                    out->buttons |= (uint8_t)(1u << (value - 1u));
                }
                break;
            case HID_ROLE_MOUSE_X:
                out->x = hid_saturating_add_i32(out->x, sign_extend(value, field->report_size));
                break;
            case HID_ROLE_MOUSE_Y:
                out->y = hid_saturating_add_i32(out->y, sign_extend(value, field->report_size));
                break;
            case HID_ROLE_MOUSE_WHEEL:
                out->wheel = hid_saturating_add_i32(out->wheel, sign_extend(value, field->report_size));
                break;
            case HID_ROLE_CONSUMER:
                if (field->flags & HID_FIELD_VARIABLE) {
                    if (value != 0u) {
                        out->consumer_usage = (uint16_t)(field->usage_min + i);
                    }
                } else if (value != 0u) {
                    out->consumer_usage = (uint16_t)value;
                }
                break;
            default:
                break;
            }
        }
    }
}

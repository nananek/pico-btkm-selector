#include "settings.h"

#include <string.h>

#define OFFSET_MAGIC 0u
#define OFFSET_VERSION 4u
#define OFFSET_TARGET 5u
#define OFFSET_SLOT_COUNT 6u
#define OFFSET_RESERVED 7u
#define OFFSET_SEQUENCE 8u
#define OFFSET_SLOTS 12u
#define SLOT_SIZE 8u
#define OFFSET_CRC 44u

static void put_u32(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)(value & 0xFFu);
    dst[1] = (uint8_t)((value >> 8) & 0xFFu);
    dst[2] = (uint8_t)((value >> 16) & 0xFFu);
    dst[3] = (uint8_t)((value >> 24) & 0xFFu);
}

static uint32_t get_u32(const uint8_t *src)
{
    return (uint32_t)src[0] | ((uint32_t)src[1] << 8) |
           ((uint32_t)src[2] << 16) | ((uint32_t)src[3] << 24);
}

static uint32_t sector_offset(unsigned sector)
{
    return (uint32_t)sector * SETTINGS_SECTOR_SIZE;
}

static bool valid_slot_count(uint8_t count)
{
    return count == SETTINGS_SLOT_COUNT;
}

static bool valid_target(uint8_t target)
{
    return target <= SETTINGS_TARGET_BT4;
}

static void serialize(const settings_data_t *data, uint32_t sequence,
                      uint8_t out[SETTINGS_SERIALIZED_SIZE])
{
    memset(out, 0, SETTINGS_SERIALIZED_SIZE);
    put_u32(&out[OFFSET_MAGIC], SETTINGS_MAGIC);
    out[OFFSET_VERSION] = SETTINGS_VERSION;
    out[OFFSET_TARGET] = data->target;
    out[OFFSET_SLOT_COUNT] = SETTINGS_SLOT_COUNT;
    put_u32(&out[OFFSET_SEQUENCE], sequence);

    for (unsigned i = 0; i < SETTINGS_SLOT_COUNT; i++) {
        uint8_t *slot = &out[OFFSET_SLOTS + i * SLOT_SIZE];
        slot[0] = data->slots[i].valid ? 1u : 0u;
        slot[1] = data->slots[i].addr_type;
        memcpy(&slot[2], data->slots[i].addr, 6);
    }

    put_u32(&out[OFFSET_CRC],
            settings_crc32(out, SETTINGS_SERIALIZED_SIZE - 4u));
}

static bool parse(const uint8_t *buf, settings_data_t *data, uint32_t *sequence)
{
    if (get_u32(&buf[OFFSET_MAGIC]) != SETTINGS_MAGIC) {
        return false;
    }
    if (buf[OFFSET_VERSION] != SETTINGS_VERSION) {
        return false;
    }
    if (!valid_slot_count(buf[OFFSET_SLOT_COUNT])) {
        return false;
    }
    if (!valid_target(buf[OFFSET_TARGET])) {
        return false;
    }
    if (get_u32(&buf[OFFSET_CRC]) !=
        settings_crc32(buf, SETTINGS_SERIALIZED_SIZE - 4u)) {
        return false;
    }

    settings_data_t parsed;
    parsed.target = buf[OFFSET_TARGET];
    for (unsigned i = 0; i < SETTINGS_SLOT_COUNT; i++) {
        const uint8_t *slot = &buf[OFFSET_SLOTS + i * SLOT_SIZE];
        if (slot[0] > 1u) {
            return false;
        }
        if (slot[1] > 1u) {
            return false;
        }
        parsed.slots[i].valid = slot[0] != 0u;
        parsed.slots[i].addr_type = slot[1];
        memcpy(parsed.slots[i].addr, &slot[2], 6);
    }

    if (data != NULL) {
        *data = parsed;
    }
    if (sequence != NULL) {
        *sequence = get_u32(&buf[OFFSET_SEQUENCE]);
    }
    return true;
}

static bool sequence_is_newer(uint32_t candidate, uint32_t reference)
{
    return (int32_t)(candidate - reference) > 0;
}

uint32_t settings_crc32(const void *data, size_t length)
{
    const uint8_t *bytes = data;
    uint32_t crc = 0xFFFFFFFFu;

    for (size_t i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8u; bit++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

void settings_data_defaults(settings_data_t *data)
{
    memset(data, 0, sizeof(*data));
    data->target = SETTINGS_TARGET_PASSTHROUGH;
}

bool settings_init(settings_t *settings, const settings_flash_t *flash)
{
    if (settings == NULL || flash == NULL || flash->read == NULL) {
        return false;
    }

    settings->flash = *flash;
    settings->sequence = 0;
    settings->latest_sector = -1;

    uint32_t best_sequence = 0;
    int best_sector = -1;

    for (unsigned sector = 0; sector < SETTINGS_SECTOR_COUNT; sector++) {
        uint8_t buf[SETTINGS_SERIALIZED_SIZE];
        if (!flash->read(flash->ctx, sector_offset(sector), buf, sizeof(buf))) {
            continue;
        }
        uint32_t sequence;
        if (!parse(buf, NULL, &sequence)) {
            continue;
        }
        if (best_sector < 0 || sequence_is_newer(sequence, best_sequence)) {
            best_sequence = sequence;
            best_sector = (int)sector;
        }
    }

    if (best_sector < 0) {
        return false;
    }

    settings->sequence = best_sequence;
    settings->latest_sector = best_sector;
    return true;
}

bool settings_load(settings_t *settings, settings_data_t *data)
{
    if (settings == NULL || data == NULL || settings->latest_sector < 0) {
        return false;
    }

    uint8_t buf[SETTINGS_SERIALIZED_SIZE];
    if (!settings->flash.read(settings->flash.ctx,
                              sector_offset((unsigned)settings->latest_sector),
                              buf, sizeof(buf))) {
        return false;
    }

    uint32_t sequence;
    if (!parse(buf, data, &sequence)) {
        return false;
    }
    settings->sequence = sequence;
    return true;
}

bool settings_save(settings_t *settings, const settings_data_t *data)
{
    if (settings == NULL || data == NULL || settings->flash.write == NULL ||
        settings->flash.erase == NULL) {
        return false;
    }
    if (!valid_target(data->target)) {
        return false;
    }
    for (unsigned i = 0; i < SETTINGS_SLOT_COUNT; i++) {
        if (data->slots[i].addr_type > 1u) {
            return false;
        }
    }

    unsigned sector = settings->latest_sector < 0
                          ? 0u
                          : (unsigned)(settings->latest_sector ^ 1);
    uint32_t sequence = settings->sequence + 1u;

    uint8_t buf[SETTINGS_SERIALIZED_SIZE];
    serialize(data, sequence, buf);

    if (!settings->flash.erase(settings->flash.ctx, sector_offset(sector),
                               SETTINGS_SECTOR_SIZE)) {
        return false;
    }
    if (!settings->flash.write(settings->flash.ctx, sector_offset(sector),
                               buf, sizeof(buf))) {
        return false;
    }

    settings->sequence = sequence;
    settings->latest_sector = (int)sector;
    return true;
}

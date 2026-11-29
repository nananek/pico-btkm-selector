#ifndef BTKM_SETTINGS_H
#define BTKM_SETTINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_SLOT_COUNT 4u
#define SETTINGS_SECTOR_SIZE 4096u
#define SETTINGS_SECTOR_COUNT 2u
#define SETTINGS_SERIALIZED_SIZE 48u
#define SETTINGS_MAGIC 0x4D4B5442u /* "BTKM" in little-endian byte order */
#define SETTINGS_VERSION 1u
#define SETTINGS_TARGET_PASSTHROUGH 0u
#define SETTINGS_TARGET_BT1 1u
#define SETTINGS_TARGET_BT4 4u

typedef struct {
    bool (*read)(void *ctx, uint32_t offset, void *dst, size_t length);
    bool (*erase)(void *ctx, uint32_t offset, size_t length);
    bool (*write)(void *ctx, uint32_t offset, const void *src, size_t length);
    void *ctx;
} settings_flash_t;

typedef struct {
    bool valid;
    uint8_t addr_type;
    uint8_t addr[6];
} settings_slot_t;

typedef struct {
    uint8_t target;
    settings_slot_t slots[SETTINGS_SLOT_COUNT];
} settings_data_t;

typedef struct {
    settings_flash_t flash;
    uint32_t sequence;
    int latest_sector;
} settings_t;

void settings_data_defaults(settings_data_t *data);

/*
 * Finds the newest valid record and remembers its sequence. Returns true when
 * a valid record exists. load() may be called afterwards to read the data.
 */
bool settings_init(settings_t *settings, const settings_flash_t *flash);

bool settings_load(settings_t *settings, settings_data_t *data);
bool settings_save(settings_t *settings, const settings_data_t *data);

uint32_t settings_crc32(const void *data, size_t length);

#endif

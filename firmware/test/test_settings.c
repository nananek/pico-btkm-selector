#include "settings.h"
#include "test.h"

#include <string.h>

#define FAKE_SIZE (SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT)

typedef struct {
    uint8_t memory[FAKE_SIZE];
    bool fail_erase;
    bool fail_write;
    unsigned erase_count;
    unsigned write_count;
} fake_flash_t;

static bool fake_read(void *ctx, uint32_t offset, void *dst, size_t length)
{
    fake_flash_t *flash = ctx;
    if ((size_t)offset + length > sizeof(flash->memory)) {
        return false;
    }
    memcpy(dst, &flash->memory[offset], length);
    return true;
}

static bool fake_erase(void *ctx, uint32_t offset, size_t length)
{
    fake_flash_t *flash = ctx;
    flash->erase_count++;
    if (flash->fail_erase) {
        return false;
    }
    if ((size_t)offset + length > sizeof(flash->memory)) {
        return false;
    }
    memset(&flash->memory[offset], 0xFF, length);
    return true;
}

static bool fake_write(void *ctx, uint32_t offset, const void *src, size_t length)
{
    fake_flash_t *flash = ctx;
    flash->write_count++;
    if (flash->fail_write) {
        return false;
    }
    if ((size_t)offset + length > sizeof(flash->memory)) {
        return false;
    }
    memcpy(&flash->memory[offset], src, length);
    return true;
}

static settings_flash_t make_flash(fake_flash_t *fake)
{
    settings_flash_t flash = {
        .read = fake_read,
        .erase = fake_erase,
        .write = fake_write,
        .ctx = fake,
    };
    return flash;
}

static bool data_equal(const settings_data_t *a, const settings_data_t *b)
{
    if (a->target != b->target) {
        return false;
    }
    for (unsigned i = 0; i < SETTINGS_SLOT_COUNT; i++) {
        if (a->slots[i].valid != b->slots[i].valid ||
            a->slots[i].addr_type != b->slots[i].addr_type ||
            memcmp(a->slots[i].addr, b->slots[i].addr, 6) != 0) {
            return false;
        }
    }
    return true;
}

static void set_sequence_and_crc(fake_flash_t *fake, unsigned sector,
                                 uint32_t sequence)
{
    uint8_t *record = &fake->memory[sector * SETTINGS_SECTOR_SIZE];
    record[8] = (uint8_t)(sequence & 0xFF);
    record[9] = (uint8_t)((sequence >> 8) & 0xFF);
    record[10] = (uint8_t)((sequence >> 16) & 0xFF);
    record[11] = (uint8_t)((sequence >> 24) & 0xFF);
    uint32_t crc = settings_crc32(record, SETTINGS_SERIALIZED_SIZE - 4u);
    record[44] = (uint8_t)(crc & 0xFF);
    record[45] = (uint8_t)((crc >> 8) & 0xFF);
    record[46] = (uint8_t)((crc >> 16) & 0xFF);
    record[47] = (uint8_t)((crc >> 24) & 0xFF);
}

void test_settings(void)
{
    fake_flash_t fake;
    settings_t settings;
    settings_data_t data;
    settings_data_t loaded;

    memset(&fake, 0, sizeof(fake));
    memset(fake.memory, 0xFF, sizeof(fake.memory));
    settings_flash_t flash = make_flash(&fake);

    settings_data_defaults(&data);
    CHECK_EQ_INT(0, data.target);
    for (unsigned i = 0; i < SETTINGS_SLOT_COUNT; i++) {
        CHECK(!data.slots[i].valid);
    }

    CHECK(!settings_init(&settings, &flash));
    CHECK(!settings_load(&settings, &loaded));

    data.target = 2;
    data.slots[0].valid = true;
    data.slots[0].addr_type = 1;
    const uint8_t address[6] = {1, 2, 3, 4, 5, 6};
    memcpy(data.slots[0].addr, address, sizeof(address));
    data.slots[2].valid = true;
    data.slots[2].addr_type = 0;
    const uint8_t address2[6] = {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5};
    memcpy(data.slots[2].addr, address2, sizeof(address2));

    CHECK(settings_save(&settings, &data));
    CHECK_EQ_INT(1, settings.sequence);
    CHECK_EQ_INT(0, settings.latest_sector);

    CHECK(settings_init(&settings, &flash));
    CHECK_EQ_INT(1, settings.sequence);
    CHECK_EQ_INT(0, settings.latest_sector);
    CHECK(settings_load(&settings, &loaded));
    CHECK(data_equal(&data, &loaded));

    /* The second save goes to the other sector. */
    data.target = 4;
    data.slots[1].valid = true;
    data.slots[1].addr_type = 0;
    memcpy(data.slots[1].addr, address2, sizeof(address2));
    CHECK(settings_save(&settings, &data));
    CHECK_EQ_INT(2, settings.sequence);
    CHECK_EQ_INT(1, settings.latest_sector);

    CHECK(settings_init(&settings, &flash));
    CHECK_EQ_INT(2, settings.sequence);
    CHECK_EQ_INT(1, settings.latest_sector);
    CHECK(settings_load(&settings, &loaded));
    CHECK(data_equal(&data, &loaded));

    /* Corruption in the newest record falls back to the previous one. */
    fake.memory[SETTINGS_SECTOR_SIZE + 20] ^= 0x5A;
    CHECK(settings_init(&settings, &flash));
    CHECK_EQ_INT(1, settings.sequence);
    CHECK_EQ_INT(0, settings.latest_sector);
    CHECK(settings_load(&settings, &loaded));
    CHECK_EQ_INT(2, loaded.target);
    CHECK(loaded.slots[0].valid);
    CHECK(!loaded.slots[1].valid);

    /* If the only record is corrupt, there is nothing to load. */
    memset(&fake, 0, sizeof(fake));
    memset(fake.memory, 0xFF, sizeof(fake.memory));
    CHECK(!settings_init(&settings, &flash));
    settings_data_defaults(&data);
    CHECK(settings_save(&settings, &data));
    fake.memory[8] ^= 0x01;
    CHECK(!settings_init(&settings, &flash));
    CHECK(!settings_load(&settings, &loaded));

    /* Sequence numbers wrap; zero is newer than 0xFFFFFFFF. */
    memset(&fake, 0, sizeof(fake));
    memset(fake.memory, 0xFF, sizeof(fake.memory));
    data.target = 1;
    CHECK(settings_save(&settings, &data));
    data.target = 3;
    CHECK(settings_save(&settings, &data));
    set_sequence_and_crc(&fake, 0, 0xFFFFFFFFu);
    set_sequence_and_crc(&fake, 1, 0);
    CHECK(settings_init(&settings, &flash));
    CHECK_EQ_INT(1, settings.latest_sector);
    CHECK(settings_load(&settings, &loaded));
    CHECK_EQ_INT(3, loaded.target);

    /* A failed write keeps the previous record valid. */
    memset(&fake, 0, sizeof(fake));
    memset(fake.memory, 0xFF, sizeof(fake.memory));
    data.target = 2;
    CHECK(settings_save(&settings, &data));
    settings_data_t failed = data;
    failed.target = 4;
    fake.fail_write = true;
    CHECK(!settings_save(&settings, &failed));
    fake.fail_write = false;
    CHECK(settings_init(&settings, &flash));
    CHECK(settings_load(&settings, &loaded));
    CHECK_EQ_INT(2, loaded.target);

    /* A failed erase also keeps the previous record valid. */
    fake.fail_erase = true;
    CHECK(!settings_save(&settings, &failed));
    fake.fail_erase = false;
    CHECK(settings_init(&settings, &flash));
    CHECK(settings_load(&settings, &loaded));
    CHECK_EQ_INT(2, loaded.target);

    /* Invalid values are rejected before touching flash. */
    unsigned writes_before = fake.write_count;
    failed.target = 9;
    CHECK(!settings_save(&settings, &failed));
    CHECK_EQ_INT(writes_before, fake.write_count);
    failed.target = 0;
    failed.slots[0].addr_type = 2;
    CHECK(!settings_save(&settings, &failed));
    CHECK_EQ_INT(writes_before, fake.write_count);
}

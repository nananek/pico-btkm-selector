#include "board.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "hardware/flash.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "hardware/uart.h"
#include "pico/btstack_flash_bank.h"
#include "pico/stdlib.h"

#define LED_MASK ((uint8_t)((1u << BOARD_PIN_LED_BT1) | (1u << BOARD_PIN_LED_BT2) | \
                            (1u << BOARD_PIN_LED_BT3) | (1u << BOARD_PIN_LED_BT4)))

#define SETTINGS_FLASH_OFFSET \
    (PICO_FLASH_BANK_STORAGE_OFFSET - SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT)

_Static_assert(PICO_FLASH_BANK_STORAGE_OFFSET >=
                   SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT,
               "settings region must not overlap the BTstack flash bank");

static const uint8_t button_pins[BUTTON_COUNT] = {
    BOARD_PIN_BUTTON_PASS,
    BOARD_PIN_BUTTON_BT1,
    BOARD_PIN_BUTTON_BT2,
    BOARD_PIN_BUTTON_BT3,
    BOARD_PIN_BUTTON_BT4,
};

static const uint8_t led_pins[LED_COUNT] = {
    BOARD_PIN_LED_BT1,
    BOARD_PIN_LED_BT2,
    BOARD_PIN_LED_BT3,
    BOARD_PIN_LED_BT4,
};

static bool flash_read(void *ctx, uint32_t offset, void *dst, size_t length)
{
    (void)ctx;
    if (offset + length > SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT) {
        return false;
    }
    memcpy(dst, (const void *)(XIP_BASE + SETTINGS_FLASH_OFFSET + offset), length);
    return true;
}

static bool flash_erase(void *ctx, uint32_t offset, size_t length)
{
    (void)ctx;
    if ((offset % FLASH_SECTOR_SIZE) != 0u || (length % FLASH_SECTOR_SIZE) != 0u ||
        offset + length > SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT) {
        return false;
    }

    uint32_t interrupts = save_and_disable_interrupts();
    flash_range_erase(SETTINGS_FLASH_OFFSET + offset, length);
    restore_interrupts(interrupts);
    return true;
}

static bool flash_write(void *ctx, uint32_t offset, const void *src, size_t length)
{
    (void)ctx;
    if (offset + length > SETTINGS_SECTOR_SIZE * SETTINGS_SECTOR_COUNT) {
        return false;
    }

    const uint8_t *bytes = src;
    while (length > 0u) {
        uint32_t page_offset = offset % FLASH_PAGE_SIZE;
        size_t chunk = FLASH_PAGE_SIZE - page_offset;
        if (chunk > length) {
            chunk = length;
        }

        uint8_t page[FLASH_PAGE_SIZE];
        memset(page, 0xFF, sizeof(page));
        memcpy(&page[page_offset], bytes, chunk);

        uint32_t interrupts = save_and_disable_interrupts();
        flash_range_program(SETTINGS_FLASH_OFFSET + offset - page_offset,
                            page, sizeof(page));
        restore_interrupts(interrupts);

        offset += (uint32_t)chunk;
        bytes += chunk;
        length -= chunk;
    }
    return true;
}

void board_init(void)
{
    gpio_set_function(BOARD_PIN_UART_TX, GPIO_FUNC_UART);
    gpio_set_function(BOARD_PIN_UART_RX, GPIO_FUNC_UART);
    uart_init(uart0, 115200);

    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        gpio_init(button_pins[i]);
        gpio_set_dir(button_pins[i], GPIO_IN);
        gpio_pull_up(button_pins[i]);
    }

    for (unsigned i = 0; i < LED_COUNT; i++) {
        gpio_init(led_pins[i]);
        gpio_set_dir(led_pins[i], GPIO_OUT);
        gpio_put(led_pins[i], false);
    }

    gpio_init(BOARD_PIN_SLIDE_MODE);
    gpio_set_dir(BOARD_PIN_SLIDE_MODE, GPIO_IN);
    gpio_pull_up(BOARD_PIN_SLIDE_MODE);
}

uint8_t board_read_buttons(void)
{
    uint8_t mask = 0;

    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        if (!gpio_get(button_pins[i])) {
            mask |= (uint8_t)(1u << i);
        }
    }
    return mask;
}

conn_mode_t board_read_slide(void)
{
    return gpio_get(BOARD_PIN_SLIDE_MODE) ? CONN_MODE_MULTI : CONN_MODE_SEQ;
}

void board_set_leds(uint8_t mask)
{
    for (unsigned i = 0; i < LED_COUNT; i++) {
        gpio_put(led_pins[i], (mask & (uint8_t)(1u << i)) != 0u);
    }
}

settings_flash_t board_settings_flash(void)
{
    settings_flash_t flash = {
        .read = flash_read,
        .erase = flash_erase,
        .write = flash_write,
        .ctx = NULL,
    };
    return flash;
}

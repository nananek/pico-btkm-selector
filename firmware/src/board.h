#ifndef BTKM_BOARD_H
#define BTKM_BOARD_H

#include <stdint.h>

#include "buttons.h"
#include "leds.h"
#include "mode.h"
#include "settings.h"

#define BOARD_PIN_UART_TX 0u
#define BOARD_PIN_UART_RX 1u

#define BOARD_PIN_USB_A_DP 2u
#define BOARD_PIN_USB_A_DN 3u
#define BOARD_PIN_USB_B_DP 4u
#define BOARD_PIN_USB_B_DN 5u

#define BOARD_PIN_BUTTON_PASS 6u
#define BOARD_PIN_BUTTON_BT1 7u
#define BOARD_PIN_BUTTON_BT2 8u
#define BOARD_PIN_BUTTON_BT3 9u
#define BOARD_PIN_BUTTON_BT4 10u

#define BOARD_PIN_LED_BT1 11u
#define BOARD_PIN_LED_BT2 12u
#define BOARD_PIN_LED_BT3 13u
#define BOARD_PIN_LED_BT4 14u

#define BOARD_PIN_SLIDE_MODE 15u

void board_init(void);

/* Returns one bit per button, set while the button is pressed. */
uint8_t board_read_buttons(void);
conn_mode_t board_read_slide(void);
void board_set_leds(uint8_t mask);

settings_flash_t board_settings_flash(void);

#endif

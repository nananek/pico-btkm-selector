#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ble_hid.h"
#include "board.h"
#include "btstack.h"
#include "hardware/clocks.h"
#include "buttons.h"
#include "hardware/watchdog.h"
#include "hid_router.h"
#include "leds.h"
#include "mode.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "settings.h"
#include "usb_device.h"
#include "usb_host.h"

static hid_router_t router;
static buttons_t buttons;
static mode_state_t mode_state;
static mode_slide_t slide;
static settings_t settings_store;
static settings_data_t settings_data;
static btstack_timer_source_t tick_timer;
static uint32_t last_button_ms;
static uint32_t last_led_ms;
static uint32_t last_slide_ms;

static void read_slot_states(slot_state_t states[MODE_SLOT_COUNT])
{
    for (unsigned i = 0; i < MODE_SLOT_COUNT; i++) {
        states[i] = ble_hid_slot_state((uint8_t)i);
    }
}

static void on_hid_report(uint8_t source, const hid_input_t *input)
{
    hid_router_apply(&router, source, input);
}

static void on_hid_source(uint8_t source, bool connected)
{
    if (!connected) {
        hid_router_clear_source(&router, source);
    }
}

static void save_target(void)
{
    settings_data.target = (uint8_t)mode_state.target;
    if (!settings_save(&settings_store, &settings_data)) {
        printf("settings save failed\n");
    }
}

static void apply_plan(mode_target_t next, uint32_t actions)
{
    if (actions == 0u && next == mode_state.target) {
        return;
    }

    mode_target_t previous = mode_state.target;

    if ((actions & MODE_ACTION_RELEASE) != 0u) {
        hid_router_release_all(&router);
        if (previous == TARGET_PASSTHROUGH) {
            usb_device_send_release(&router);
        } else {
            ble_hid_release_target(previous);
        }
    }

    if ((actions & MODE_ACTION_DISCONNECT) != 0u) {
        ble_hid_disconnect_target(previous);
    }
    if ((actions & MODE_ACTION_DISCONNECT_OTHERS) != 0u) {
        ble_hid_disconnect_others(next);
    }
    if ((actions & MODE_ACTION_CLEAR_SLOT) != 0u && next != TARGET_PASSTHROUGH) {
        ble_hid_clear_slot((uint8_t)(next - 1u));
    }

    mode_state.target = next;
    ble_hid_set_active(next);

    if ((actions & MODE_ACTION_PAIR) != 0u && next != TARGET_PASSTHROUGH) {
        ble_hid_start_pairing((uint8_t)(next - 1u));
    } else if ((actions & (MODE_ACTION_CONNECT | MODE_ACTION_ADVERTISE |
                           MODE_ACTION_ADVERTISE_OTHERS)) != 0u) {
        ble_hid_start_reconnect();
    }

    save_target();
}

static void handle_button_events(const button_event_t events[BUTTON_COUNT])
{
    slot_state_t slots[MODE_SLOT_COUNT];
    read_slot_states(slots);

    for (unsigned i = 0; i < BUTTON_COUNT; i++) {
        if (events[i] == BUTTON_EVENT_LONG) {
            if (i == BUTTON_PASS) {
                continue;
            }
            mode_target_t target = mode_target_for_button((uint8_t)i);
            uint32_t actions = mode_plan_long_press(&mode_state,
                                                    (uint8_t)(i - 1u), slots);
            apply_plan(target, actions);
        } else if (events[i] == BUTTON_EVENT_SHORT) {
            if (i == BUTTON_PASS) {
                uint32_t actions = mode_plan_switch(&mode_state,
                                                    TARGET_PASSTHROUGH, slots);
                apply_plan(TARGET_PASSTHROUGH, actions);
            } else {
                mode_target_t target = mode_target_for_button((uint8_t)i);
                uint32_t actions = mode_plan_short_press(&mode_state,
                                                         (uint8_t)(i - 1u), slots);
                apply_plan(target, actions);
            }
        }
    }
}

static void update_leds(uint32_t now_ms)
{
    led_slot_state_t states[LED_COUNT];
    for (unsigned i = 0; i < LED_COUNT; i++) {
        switch (ble_hid_slot_state((uint8_t)i)) {
        case SLOT_CONNECTED:
            states[i] = LED_SLOT_CONNECTED;
            break;
        case SLOT_CONNECTING:
            states[i] = LED_SLOT_CONNECTING;
            break;
        case SLOT_PAIRING:
            states[i] = LED_SLOT_PAIRING;
            break;
        case SLOT_IDLE:
        default:
            states[i] = LED_SLOT_OFF;
            break;
        }
    }

    uint8_t target = mode_state.target == TARGET_PASSTHROUGH
                         ? 0u
                         : (uint8_t)mode_state.target;
    board_set_leds(leds_update(now_ms, target, states));
}

static void handle_slide(uint32_t now_ms)
{
    conn_mode_t raw = board_read_slide();
    if (!mode_slide_update(&slide, raw, now_ms)) {
        return;
    }

    mode_state.conn_mode = slide.stable;
    ble_hid_set_conn_mode(slide.stable);
}

static void tick(btstack_timer_source_t *ts)
{
    uint32_t now_ms = to_ms_since_boot(get_absolute_time());

    usb_host_task();
    usb_device_task();

    if ((uint32_t)(now_ms - last_button_ms) >= 5u) {
        button_event_t events[BUTTON_COUNT];
        buttons_update(&buttons, board_read_buttons(), now_ms, events);
        handle_button_events(events);
        last_button_ms = now_ms;
    }

    if ((uint32_t)(now_ms - last_led_ms) >= 10u) {
        update_leds(now_ms);
        last_led_ms = now_ms;
    }

    if ((uint32_t)(now_ms - last_slide_ms) >= 50u) {
        handle_slide(now_ms);
        last_slide_ms = now_ms;
    }

    if (mode_state.target == TARGET_PASSTHROUGH) {
        usb_device_poll(&router);
    } else {
        ble_hid_poll(&router);
    }

    watchdog_update();

    btstack_run_loop_set_timer(ts, 1);
    btstack_run_loop_add_timer(ts);
}

int main(void)
{
    set_sys_clock_khz(120000, true);
    stdio_init_all();
    board_init();

    settings_flash_t flash = board_settings_flash();
    bool have_settings = settings_init(&settings_store, &flash);
    if (have_settings) {
        if (!settings_load(&settings_store, &settings_data)) {
            settings_data_defaults(&settings_data);
        }
    } else {
        settings_data_defaults(&settings_data);
    }

    buttons_init(&buttons, board_read_buttons(), 0);
    bool erase_all = buttons_is_pressed(&buttons, BUTTON_PASS) &&
                     buttons_is_pressed(&buttons, BUTTON_BT4);
    if (erase_all) {
        settings_data_defaults(&settings_data);
        settings_save(&settings_store, &settings_data);
    }

    if (cyw43_arch_init() != PICO_OK) {
        panic("cyw43 init failed");
    }

    hid_router_init(&router);
    ble_hid_init(&settings_data, &settings_store, erase_all);

    usb_device_init();
    usb_host_init(on_hid_report, on_hid_source);

    mode_slide_init(&slide, board_read_slide(), 0);
    mode_state.conn_mode = slide.stable;
    mode_state.target = settings_data.target <= TARGET_BT4
                            ? (mode_target_t)settings_data.target
                            : TARGET_PASSTHROUGH;

    ble_hid_set_conn_mode(mode_state.conn_mode);
    ble_hid_set_active(mode_state.target);
    if (mode_state.target != TARGET_PASSTHROUGH) {
        ble_hid_start_reconnect();
    }

    update_leds(0);
    watchdog_enable(8000, true);

    tick_timer.process = tick;
    btstack_run_loop_set_timer(&tick_timer, 1);
    btstack_run_loop_add_timer(&tick_timer);

    btstack_run_loop_execute();
    return 0;
}

#ifndef BTKM_BLE_HID_H
#define BTKM_BLE_HID_H

#include <stdbool.h>
#include <stdint.h>

#include "hid_router.h"
#include "mode.h"
#include "settings.h"

void ble_hid_init(settings_data_t *data, settings_t *store, bool erase_all);

void ble_hid_set_conn_mode(conn_mode_t mode);
void ble_hid_set_active(mode_target_t target);
void ble_hid_start_pairing(uint8_t slot_index);
void ble_hid_start_reconnect(void);

void ble_hid_disconnect_target(mode_target_t target);
void ble_hid_disconnect_others(mode_target_t target);
void ble_hid_release_target(mode_target_t target);
void ble_hid_clear_slot(uint8_t slot_index);
void ble_hid_clear_all(void);

void ble_hid_poll(hid_router_t *router);
slot_state_t ble_hid_slot_state(uint8_t slot_index);

#endif

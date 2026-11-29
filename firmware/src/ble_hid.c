#include "ble_hid.h"

#include <stdio.h>
#include <string.h>

#include "ble/gatt-service/hids_device.h"
#include "btkm_hid.h"
#include "btstack.h"

#define BLE_SLOT_COUNT 4u
#define BLE_REPORT_ID_NKRO 2u
#define BLE_REPORT_ID_MOUSE 3u
#define BLE_REPORT_ID_CONSUMER 4u

typedef struct {
    bool valid;
    uint8_t addr_type;
    bd_addr_t addr;
    hci_con_handle_t handle;
    slot_state_t state;
    uint8_t enabled_mask;
    bool can_send_requested;
    bool release_pending;
    bool need_resend;
    uint8_t release_next;
} ble_slot_t;

static const uint8_t ble_report_descriptor[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, BLE_REPORT_ID_NKRO,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x08, 0x75, 0x01, 0x81, 0x02,
    0x19, 0x00, 0x2A, 0xFF, 0x00, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x96, 0x00, 0x01, 0x81, 0x02,
    0xC0,

    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, BLE_REPORT_ID_MOUSE,
    0x09, 0x01, 0xA1, 0x00,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x05, 0x75, 0x01, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x03, 0x81, 0x03,
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x00, 0x80, 0x26, 0xFF, 0x7F,
    0x75, 0x10, 0x95, 0x02, 0x81, 0x06,
    0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
    0xC0, 0xC0,

    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, BLE_REPORT_ID_CONSUMER,
    0x19, 0x01, 0x2A, 0xA0, 0x02, 0x15, 0x00, 0x26, 0xA0, 0x02,
    0x95, 0x01, 0x75, 0x10, 0x81, 0x00,
    0xC0,
};

static const uint8_t adv_data[] = {
    0x02, 0x01, 0x06,
    0x0A, 0x09, 'P', 'i', 'c', 'o', ' ', 'B', 'T', 'K', 'M',
    0x03, 0x03, 0x12, 0x18,
    0x03, 0x19, 0xC1, 0x03,
};

static ble_slot_t slots[BLE_SLOT_COUNT];
static hids_device_report_t report_storage[3];
static btstack_packet_callback_registration_t hci_registration;
static btstack_packet_callback_registration_t sm_registration;

static settings_data_t *settings_data;
static settings_t *settings_store;
static hid_router_t *active_router;

static mode_target_t active_target = TARGET_PASSTHROUGH;
static conn_mode_t connection_mode = CONN_MODE_SEQ;
static bool pairing_active;
static uint8_t pairing_slot;
static bool advertising;

static int slot_for_target(mode_target_t target)
{
    if (target < TARGET_BT1 || target > TARGET_BT4) {
        return -1;
    }
    return (int)(target - 1u);
}

static int slot_for_handle(hci_con_handle_t handle)
{
    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if (slots[i].handle != HCI_CON_HANDLE_INVALID && slots[i].handle == handle) {
            return (int)i;
        }
    }
    return -1;
}

static int slot_for_address(uint8_t addr_type, const uint8_t *addr)
{
    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if (slots[i].valid && slots[i].addr_type == addr_type &&
            memcmp(slots[i].addr, addr, 6) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static void persist_settings(void)
{
    if (settings_data != NULL && settings_store != NULL &&
        !settings_save(settings_store, settings_data)) {
        printf("ble: settings save failed\n");
    }
}

static void remove_le_db_entry(uint8_t addr_type, const uint8_t *addr)
{
    for (int i = le_device_db_max_count() - 1; i >= 0; i--) {
        int type = 0;
        bd_addr_t db_addr;
        sm_key_t irk;
        le_device_db_info(i, &type, db_addr, irk);
        if (type == (int)addr_type && memcmp(db_addr, addr, 6) == 0) {
            le_device_db_remove(i);
        }
    }
}

static void remove_all_le_db_entries(void)
{
    for (int i = le_device_db_max_count() - 1; i >= 0; i--) {
        le_device_db_remove(i);
    }
}

static void stop_advertising(void)
{
    if (advertising) {
        gap_advertisements_enable(0);
        advertising = false;
    }
}

static void start_advertising(uint8_t filter_policy)
{
    bd_addr_t null_addr;
    memset(null_addr, 0, sizeof(null_addr));

    gap_advertisements_set_params(0x30, 0x30, 0, 0, null_addr, 0x07, filter_policy);
    gap_advertisements_set_data(sizeof(adv_data), (uint8_t *)adv_data);
    gap_advertisements_enable(1);
    advertising = true;
}

static void request_send(ble_slot_t *slot)
{
    if (slot->handle == HCI_CON_HANDLE_INVALID || slot->can_send_requested) {
        return;
    }
    if (hids_device_request_can_send_now_event(slot->handle) == ERROR_CODE_SUCCESS) {
        slot->can_send_requested = true;
    }
}

static bool has_unconnected_slots(void)
{
    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if (slots[i].valid && slots[i].handle == HCI_CON_HANDLE_INVALID) {
            return true;
        }
    }
    return false;
}

static void start_reconnect(void)
{
    if (pairing_active) {
        return;
    }

    stop_advertising();
    gap_whitelist_clear();

    unsigned count = 0;
    if (connection_mode == CONN_MODE_SEQ) {
        int index = slot_for_target(active_target);
        if (index >= 0 && slots[index].valid &&
            slots[index].handle == HCI_CON_HANDLE_INVALID) {
            gap_whitelist_add((bd_addr_type_t)slots[index].addr_type,
                              slots[index].addr);
            slots[index].state = SLOT_CONNECTING;
            count++;
        }
    } else {
        for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
            if (!slots[i].valid) {
                continue;
            }
            if (slots[i].handle == HCI_CON_HANDLE_INVALID) {
                gap_whitelist_add((bd_addr_type_t)slots[i].addr_type, slots[i].addr);
                slots[i].state = SLOT_CONNECTING;
                count++;
            } else {
                slots[i].state = SLOT_CONNECTED;
            }
        }
    }

    if (count == 0u) {
        return;
    }
    start_advertising(1);
}

void ble_hid_set_conn_mode(conn_mode_t mode)
{
    connection_mode = mode;

    if (mode == CONN_MODE_SEQ) {
        if (active_target == TARGET_PASSTHROUGH) {
            ble_hid_disconnect_others(TARGET_PASSTHROUGH);
            stop_advertising();
        } else {
            ble_hid_disconnect_others(active_target);
            int index = slot_for_target(active_target);
            if (index >= 0 &&
                slots[index].handle != HCI_CON_HANDLE_INVALID) {
                slots[index].state = SLOT_CONNECTED;
                stop_advertising();
            } else {
                start_reconnect();
            }
        }
    } else {
        start_reconnect();
    }
}

void ble_hid_set_active(mode_target_t target)
{
    active_target = target;

    if (target == TARGET_PASSTHROUGH) {
        if (connection_mode == CONN_MODE_SEQ) {
            ble_hid_disconnect_others(TARGET_PASSTHROUGH);
        }
        stop_advertising();
        return;
    }

    int index = slot_for_target(target);
    if (index < 0) {
        return;
    }

    if (slots[index].handle != HCI_CON_HANDLE_INVALID) {
        slots[index].state = SLOT_CONNECTED;
        if (connection_mode == CONN_MODE_SEQ) {
            stop_advertising();
        } else {
            start_reconnect();
        }
    } else {
        slots[index].state = SLOT_CONNECTING;
        start_reconnect();
    }
}

void ble_hid_start_pairing(uint8_t slot_index)
{
    if (slot_index >= BLE_SLOT_COUNT) {
        return;
    }

    stop_advertising();
    if (slots[slot_index].handle != HCI_CON_HANDLE_INVALID) {
        gap_disconnect(slots[slot_index].handle);
    }
    if (slots[slot_index].valid) {
        remove_le_db_entry(slots[slot_index].addr_type, slots[slot_index].addr);
    }

    memset(&settings_data->slots[slot_index], 0, sizeof(settings_data->slots[slot_index]));
    persist_settings();

    slots[slot_index].valid = false;
    slots[slot_index].handle = HCI_CON_HANDLE_INVALID;
    slots[slot_index].state = SLOT_PAIRING;
    slots[slot_index].enabled_mask = 0;
    slots[slot_index].can_send_requested = false;
    slots[slot_index].release_pending = false;

    pairing_active = true;
    pairing_slot = slot_index;
    start_advertising(0);
}

void ble_hid_start_reconnect(void)
{
    start_reconnect();
}

void ble_hid_disconnect_target(mode_target_t target)
{
    int index = slot_for_target(target);
    if (index >= 0 && slots[index].handle != HCI_CON_HANDLE_INVALID) {
        gap_disconnect(slots[index].handle);
    }
}

void ble_hid_disconnect_others(mode_target_t target)
{
    int keep = slot_for_target(target);

    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if ((int)i == keep) {
            continue;
        }
        if (slots[i].handle != HCI_CON_HANDLE_INVALID) {
            gap_disconnect(slots[i].handle);
        }
    }
}

void ble_hid_release_target(mode_target_t target)
{
    int index = slot_for_target(target);
    if (index < 0) {
        return;
    }

    ble_slot_t *slot = &slots[index];
    if (slot->handle == HCI_CON_HANDLE_INVALID) {
        return;
    }
    slot->release_pending = true;
    slot->release_next = BLE_REPORT_ID_NKRO;
    request_send(slot);
}

void ble_hid_clear_slot(uint8_t slot_index)
{
    if (slot_index >= BLE_SLOT_COUNT) {
        return;
    }

    if (slots[slot_index].handle != HCI_CON_HANDLE_INVALID) {
        gap_disconnect(slots[slot_index].handle);
    }
    if (slots[slot_index].valid) {
        remove_le_db_entry(slots[slot_index].addr_type, slots[slot_index].addr);
    }

    memset(&settings_data->slots[slot_index], 0, sizeof(settings_data->slots[slot_index]));
    persist_settings();

    slots[slot_index].valid = false;
    slots[slot_index].handle = HCI_CON_HANDLE_INVALID;
    slots[slot_index].state = SLOT_IDLE;
    slots[slot_index].enabled_mask = 0;
    slots[slot_index].release_pending = false;
    slots[slot_index].need_resend = false;
    if (pairing_active && pairing_slot == slot_index) {
        pairing_active = false;
        stop_advertising();
    }
}

void ble_hid_clear_all(void)
{
    stop_advertising();
    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if (slots[i].handle != HCI_CON_HANDLE_INVALID) {
            gap_disconnect(slots[i].handle);
        }
        slots[i].valid = false;
        slots[i].handle = HCI_CON_HANDLE_INVALID;
        slots[i].state = SLOT_IDLE;
        slots[i].enabled_mask = 0;
        slots[i].release_pending = false;
        slots[i].need_resend = false;
    }
    remove_all_le_db_entries();
    if (settings_data != NULL) {
        settings_data_defaults(settings_data);
        persist_settings();
    }
    pairing_active = false;
}

slot_state_t ble_hid_slot_state(uint8_t slot_index)
{
    if (slot_index >= BLE_SLOT_COUNT) {
        return SLOT_IDLE;
    }
    return slots[slot_index].state;
}

static bool send_release_step(ble_slot_t *slot)
{
    static const uint8_t zero[33] = {0};

    while (slot->release_next <= BLE_REPORT_ID_CONSUMER) {
        uint8_t report_id = slot->release_next;
        uint16_t length = 0;

        switch (report_id) {
        case BLE_REPORT_ID_NKRO:
            length = HID_ROUTER_NKRO_REPORT_SIZE;
            break;
        case BLE_REPORT_ID_MOUSE:
            length = HID_ROUTER_MOUSE_REPORT_SIZE;
            break;
        case BLE_REPORT_ID_CONSUMER:
            length = HID_ROUTER_CONSUMER_REPORT_SIZE;
            break;
        default:
            break;
        }

        slot->release_next++;
        if ((slot->enabled_mask & (uint8_t)(1u << report_id)) == 0u) {
            continue;
        }

        uint8_t status = hids_device_send_input_report_for_id(
            slot->handle, report_id, zero, length);
        if (status != ERROR_CODE_SUCCESS) {
            return false;
        }
        return true;
    }

    slot->release_pending = false;
    return false;
}

static bool send_pending_report(ble_slot_t *slot)
{
    if (active_router == NULL ||
        slot_for_target(active_target) != (int)(slot - slots)) {
        return false;
    }

    if (hid_router_keyboard_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_NKRO)) != 0u) {
        uint8_t report[HID_ROUTER_NKRO_REPORT_SIZE];
        hid_router_build_nkro(active_router, report);
        if (hids_device_send_input_report_for_id(
                slot->handle, BLE_REPORT_ID_NKRO, report, sizeof(report)) ==
            ERROR_CODE_SUCCESS) {
            hid_router_commit_keyboard(active_router);
            return true;
        }
        return false;
    }

    if (hid_router_mouse_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_MOUSE)) != 0u) {
        uint8_t report[HID_ROUTER_MOUSE_REPORT_SIZE];
        hid_router_build_mouse(active_router, report);
        if (hids_device_send_input_report_for_id(
                slot->handle, BLE_REPORT_ID_MOUSE, report, sizeof(report)) ==
            ERROR_CODE_SUCCESS) {
            hid_router_commit_mouse(active_router);
            return true;
        }
        return false;
    }

    if (hid_router_consumer_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_CONSUMER)) != 0u) {
        uint8_t report[HID_ROUTER_CONSUMER_REPORT_SIZE];
        hid_router_build_consumer(active_router, report);
        if (hids_device_send_input_report_for_id(
                slot->handle, BLE_REPORT_ID_CONSUMER, report, sizeof(report)) ==
            ERROR_CODE_SUCCESS) {
            hid_router_commit_consumer(active_router);
            return true;
        }
        return false;
    }

    return false;
}

static bool slot_has_pending(const ble_slot_t *slot)
{
    if (slot->release_pending) {
        return true;
    }
    if (active_router == NULL ||
        slot_for_target(active_target) != (int)(slot - slots)) {
        return false;
    }
    if (hid_router_keyboard_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_NKRO)) != 0u) {
        return true;
    }
    if (hid_router_mouse_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_MOUSE)) != 0u) {
        return true;
    }
    if (hid_router_consumer_pending(active_router) &&
        (slot->enabled_mask & (1u << BLE_REPORT_ID_CONSUMER)) != 0u) {
        return true;
    }
    return false;
}

void ble_hid_poll(hid_router_t *router)
{
    active_router = router;

    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        if (slots[i].release_pending &&
            slots[i].handle != HCI_CON_HANDLE_INVALID) {
            request_send(&slots[i]);
        }
    }

    int index = slot_for_target(active_target);
    if (index < 0) {
        return;
    }
    ble_slot_t *slot = &slots[index];
    if (slot->handle != HCI_CON_HANDLE_INVALID) {
        if (slot->need_resend && router != NULL) {
            hid_router_resend(router);
            slot->need_resend = false;
        }
        if (slot_has_pending(slot)) {
            request_send(slot);
        }
    }
}

static void handle_connection_complete(const uint8_t *packet)
{
    if (gap_subevent_le_connection_complete_get_status(packet) != ERROR_CODE_SUCCESS) {
        return;
    }

    hci_con_handle_t handle =
        (hci_con_handle_t)gap_subevent_le_connection_complete_get_connection_handle(packet);
    bd_addr_t addr;
    gap_subevent_le_connection_complete_get_peer_address(packet, addr);
    uint8_t addr_type =
        (uint8_t)gap_subevent_le_connection_complete_get_peer_address_type(packet);

    int index = slot_for_address(addr_type, addr);
    if (index < 0) {
        if (!pairing_active) {
            gap_disconnect(handle);
            return;
        }
        index = pairing_slot;
    }

    ble_slot_t *slot = &slots[index];
    bool was_pairing = pairing_active && pairing_slot == index;
    bool address_changed = !slot->valid || slot->addr_type != addr_type ||
                           memcmp(slot->addr, addr, 6) != 0;

    slot->valid = true;
    slot->addr_type = addr_type;
    memcpy(slot->addr, addr, 6);
    slot->handle = handle;
    slot->state = SLOT_CONNECTED;
    slot->enabled_mask = 0;
    slot->can_send_requested = false;
    slot->release_pending = false;
    slot->need_resend = true;

    if (was_pairing || address_changed) {
        settings_data->slots[index].valid = true;
        settings_data->slots[index].addr_type = addr_type;
        memcpy(settings_data->slots[index].addr, addr, 6);
        persist_settings();
    }

    if (was_pairing) {
        pairing_active = false;
    }

    gap_request_connection_parameter_update(handle, 12, 12, 0, 400);

    if (connection_mode == CONN_MODE_SEQ || !has_unconnected_slots()) {
        stop_advertising();
    }

    if (slot_for_target(active_target) == index) {
        request_send(slot);
    }
}

static void handle_disconnect(hci_con_handle_t handle)
{
    int index = slot_for_handle(handle);
    if (index < 0) {
        return;
    }

    ble_slot_t *slot = &slots[index];
    slot->handle = HCI_CON_HANDLE_INVALID;
    slot->state = SLOT_IDLE;
    slot->enabled_mask = 0;
    slot->can_send_requested = false;
    slot->release_pending = false;
    slot->need_resend = false;

    if (pairing_active && pairing_slot == (uint8_t)index) {
        slot->state = SLOT_PAIRING;
        start_advertising(0);
        return;
    }

    if (slot_for_target(active_target) == index) {
        if (connection_mode == CONN_MODE_SEQ) {
            slot->state = SLOT_CONNECTING;
        }
        start_reconnect();
    } else if (connection_mode == CONN_MODE_MULTI) {
        start_reconnect();
    }
}

static void handle_hids_event(const uint8_t *packet)
{
    switch (hci_event_hids_meta_get_subevent_code(packet)) {
    case HIDS_SUBEVENT_INPUT_REPORT_ENABLE: {
        hci_con_handle_t handle =
            (hci_con_handle_t)hids_subevent_input_report_enable_get_con_handle(packet);
        uint8_t report_id = hids_subevent_input_report_enable_get_report_id(packet);
        uint8_t enable = hids_subevent_input_report_enable_get_enable(packet);
        int index = slot_for_handle(handle);
        if (index < 0 || report_id >= 8u) {
            break;
        }
        if (enable) {
            slots[index].enabled_mask |= (uint8_t)(1u << report_id);
        } else {
            slots[index].enabled_mask &= (uint8_t)~(1u << report_id);
        }
        if (slot_for_target(active_target) == index) {
            request_send(&slots[index]);
        }
        break;
    }
    case HIDS_SUBEVENT_CAN_SEND_NOW: {
        hci_con_handle_t handle =
            (hci_con_handle_t)hids_subevent_can_send_now_get_con_handle(packet);
        int index = slot_for_handle(handle);
        if (index < 0) {
            break;
        }
        ble_slot_t *slot = &slots[index];
        slot->can_send_requested = false;

        bool sent = false;
        if (slot->release_pending) {
            sent = send_release_step(slot);
        } else {
            sent = send_pending_report(slot);
        }
        if (sent || slot->release_pending) {
            request_send(slot);
        }
        break;
    }
    default:
        break;
    }
}

static void packet_handler(uint8_t packet_type, uint16_t channel,
                           uint8_t *packet, uint16_t size)
{
    (void)channel;
    (void)size;

    if (packet_type != HCI_EVENT_PACKET) {
        return;
    }

    switch (hci_event_packet_get_type(packet)) {
    case HCI_EVENT_META_GAP:
        if (hci_event_gap_meta_get_subevent_code(packet) ==
            GAP_SUBEVENT_LE_CONNECTION_COMPLETE) {
            handle_connection_complete(packet);
        }
        break;
    case HCI_EVENT_DISCONNECTION_COMPLETE:
        handle_disconnect(hci_event_disconnection_complete_get_connection_handle(packet));
        break;
    case HCI_EVENT_HIDS_META:
        handle_hids_event(packet);
        break;
    case SM_EVENT_JUST_WORKS_REQUEST:
        sm_just_works_confirm(sm_event_just_works_request_get_handle(packet));
        break;
    case SM_EVENT_NUMERIC_COMPARISON_REQUEST:
        sm_numeric_comparison_confirm(sm_event_numeric_comparison_request_get_handle(packet));
        break;
    default:
        break;
    }
}

void ble_hid_init(settings_data_t *data, settings_t *store, bool erase_all)
{
    settings_data = data;
    settings_store = store;
    active_router = NULL;
    active_target = TARGET_PASSTHROUGH;
    connection_mode = CONN_MODE_SEQ;
    pairing_active = false;
    advertising = false;

    for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
        memset(&slots[i], 0, sizeof(slots[i]));
        slots[i].handle = HCI_CON_HANDLE_INVALID;
        slots[i].state = SLOT_IDLE;
        if (data->slots[i].valid) {
            slots[i].valid = true;
            slots[i].addr_type = data->slots[i].addr_type;
            memcpy(slots[i].addr, data->slots[i].addr, 6);
        }
    }

    l2cap_init();
    sm_init();
    sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
    sm_set_authentication_requirements(SM_AUTHREQ_SECURE_CONNECTION | SM_AUTHREQ_BONDING);

    gap_set_max_number_peripheral_connections((int)BLE_SLOT_COUNT);

    att_server_init(profile_data, NULL, NULL);
    hids_device_init_with_storage(0, ble_report_descriptor,
                                  sizeof(ble_report_descriptor),
                                  sizeof(report_storage) / sizeof(report_storage[0]),
                                  report_storage);
    hids_device_register_packet_handler(packet_handler);

    hci_registration.callback = packet_handler;
    hci_add_event_handler(&hci_registration);
    sm_registration.callback = packet_handler;
    sm_add_event_handler(&sm_registration);

    if (erase_all) {
        remove_all_le_db_entries();
        settings_data_defaults(settings_data);
        persist_settings();
        for (unsigned i = 0; i < BLE_SLOT_COUNT; i++) {
            slots[i].valid = false;
            slots[i].state = SLOT_IDLE;
        }
    }
}

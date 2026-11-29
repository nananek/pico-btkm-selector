#include "usb_host.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "hid_parser.h"
#include "pio_usb.h"
#include "tusb.h"

#define USB_HOST_MAX_INTERFACES 8u

typedef struct {
    bool used;
    bool has_mapped_role;
    uint8_t dev_addr;
    uint8_t instance;
    hid_device_t parser;
} host_interface_t;

static host_interface_t interfaces[USB_HOST_MAX_INTERFACES];
static usb_host_report_cb_t report_callback;
static usb_host_source_cb_t source_callback;

static const uint8_t boot_keyboard_descriptor[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
    0x15, 0x00, 0x25, 0x01, 0x95, 0x08, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01,
    0x75, 0x08, 0x81, 0x03, 0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
    0x19, 0x00, 0x29, 0x65, 0x81, 0x00, 0xC0,
};

static const uint8_t boot_mouse_descriptor[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09,
    0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01,
    0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x03, 0x05, 0x01, 0x09, 0x30,
    0x09, 0x31, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02, 0x81, 0x06,
    0xC0, 0xC0,
};

static host_interface_t *find_interface(uint8_t dev_addr, uint8_t instance)
{
    for (unsigned i = 0; i < USB_HOST_MAX_INTERFACES; i++) {
        if (interfaces[i].used && interfaces[i].dev_addr == dev_addr &&
            interfaces[i].instance == instance) {
            return &interfaces[i];
        }
    }
    return NULL;
}

static host_interface_t *allocate_interface(uint8_t dev_addr, uint8_t instance)
{
    for (unsigned i = 0; i < USB_HOST_MAX_INTERFACES; i++) {
        if (!interfaces[i].used) {
            memset(&interfaces[i], 0, sizeof(interfaces[i]));
            interfaces[i].used = true;
            interfaces[i].dev_addr = dev_addr;
            interfaces[i].instance = instance;
            return &interfaces[i];
        }
    }
    return NULL;
}

static uint8_t interface_source(const host_interface_t *itf)
{
    return (uint8_t)(itf - interfaces);
}

static bool has_mapped_role(const hid_device_t *device)
{
    for (unsigned i = 0; i < device->field_count; i++) {
        if (device->fields[i].role != HID_ROLE_IGNORE) {
            return true;
        }
    }
    return false;
}

static bool parse_interface(host_interface_t *itf, const uint8_t *descriptor,
                            uint16_t length, uint8_t protocol)
{
    if (descriptor != NULL && length > 0u &&
        hid_parser_parse(&itf->parser, descriptor, length)) {
        return true;
    }

    if (protocol == HID_ITF_PROTOCOL_KEYBOARD) {
        return hid_parser_parse(&itf->parser, boot_keyboard_descriptor,
                                sizeof(boot_keyboard_descriptor));
    }
    if (protocol == HID_ITF_PROTOCOL_MOUSE) {
        return hid_parser_parse(&itf->parser, boot_mouse_descriptor,
                                sizeof(boot_mouse_descriptor));
    }
    return false;
}

void usb_host_init(usb_host_report_cb_t report_cb, usb_host_source_cb_t source_cb)
{
    report_callback = report_cb;
    source_callback = source_cb;
    memset(interfaces, 0, sizeof(interfaces));

    pio_usb_configuration_t config = PIO_USB_DEFAULT_CONFIG;
    config.pin_dp = BOARD_PIN_USB_A_DP;
    config.pinout = PIO_USB_PINOUT_DPDM;

    tuh_hid_set_default_protocol(HID_PROTOCOL_REPORT);
    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &config);
    if (!tuh_init(1)) {
        printf("usb host init failed\n");
        return;
    }

    if (pio_usb_host_add_port(BOARD_PIN_USB_B_DP, PIO_USB_PINOUT_DPDM) != 0) {
        printf("usb host second port failed\n");
    }
}

void usb_host_task(void)
{
    tuh_task();
}

void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      uint8_t const *desc_report, uint16_t desc_len)
{
    host_interface_t *itf = allocate_interface(dev_addr, instance);
    if (itf == NULL) {
        printf("usb host: no free interface slot\n");
        return;
    }

    uint8_t protocol = tuh_hid_interface_protocol(dev_addr, instance);
    if (protocol != HID_ITF_PROTOCOL_NONE) {
        tuh_hid_set_protocol(dev_addr, instance, HID_PROTOCOL_REPORT);
    }

    if (!parse_interface(itf, desc_report, desc_len, protocol)) {
        printf("usb host: interface %u/%u has no usable report\n",
               dev_addr, instance);
        return;
    }

    itf->has_mapped_role = has_mapped_role(&itf->parser);
    if (source_callback != NULL) {
        source_callback(interface_source(itf), true);
    }

    if (itf->has_mapped_role && !tuh_hid_receive_report(dev_addr, instance)) {
        printf("usb host: cannot request report %u/%u\n", dev_addr, instance);
    }
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
    host_interface_t *itf = find_interface(dev_addr, instance);
    if (itf == NULL) {
        return;
    }

    if (source_callback != NULL) {
        source_callback(interface_source(itf), false);
    }
    memset(itf, 0, sizeof(*itf));
}

void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                uint8_t const *report, uint16_t len)
{
    host_interface_t *itf = find_interface(dev_addr, instance);
    if (itf == NULL) {
        return;
    }

    if (itf->has_mapped_role && len > 0u) {
        uint8_t report_id = 0;
        if (itf->parser.has_report_id) {
            report_id = report[0];
        }

        hid_input_t input;
        hid_parser_decode(&itf->parser, report_id, report, len, &input);
        if (report_callback != NULL) {
            report_callback(interface_source(itf), &input);
        }
    }

    if (itf->has_mapped_role) {
        tuh_hid_receive_report(dev_addr, instance);
    }
}

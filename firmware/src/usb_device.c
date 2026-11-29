#include "usb_device.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "tusb.h"

#define USB_ITF_KEYBOARD 0u
#define USB_ITF_MOUSE 1u
#define USB_ITF_CONSUMER 2u

#define USB_EP_KEYBOARD 0x81u
#define USB_EP_MOUSE 0x82u
#define USB_EP_CONSUMER 0x83u

#define USB_VID 0x1209u
#define USB_PID 0x0001u

static bool force_resend;

void tud_mount_cb(void)
{
    force_resend = true;
}

static const uint8_t keyboard_report_descriptor[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
    /* Boot keyboard: report ID 1. */
    0x85, 0x01,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x08, 0x75, 0x01, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x03,
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0xFF, 0x19, 0x00,
    0x29, 0xFF, 0x81, 0x00,
    /* NKRO keyboard: report ID 2. */
    0x85, 0x02,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x08, 0x75, 0x01, 0x81, 0x02,
    0x19, 0x00, 0x2A, 0xFF, 0x00, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x96, 0x00, 0x01, 0x81, 0x02,
    0xC0,
};

static const uint8_t mouse_report_descriptor[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x03, 0x09, 0x01, 0xA1, 0x00,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x05, 0x75, 0x01, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x03, 0x81, 0x03,
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x00, 0x80, 0x26, 0xFF, 0x7F,
    0x75, 0x10, 0x95, 0x02, 0x81, 0x06,
    0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
    0xC0, 0xC0,
};

static const uint8_t consumer_report_descriptor[] = {
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x04,
    0x19, 0x01, 0x2A, 0xA0, 0x02, 0x15, 0x00, 0x26, 0xA0, 0x02,
    0x95, 0x01, 0x75, 0x10, 0x81, 0x00, 0xC0,
};

static const tusb_desc_device_t device_descriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN * 3u)

static const uint8_t config_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, 3, 0, CONFIG_TOTAL_LEN, 0x00, 500),
    TUD_HID_DESCRIPTOR(USB_ITF_KEYBOARD, 0, HID_ITF_PROTOCOL_KEYBOARD,
                       sizeof(keyboard_report_descriptor), USB_EP_KEYBOARD, 64, 1),
    TUD_HID_DESCRIPTOR(USB_ITF_MOUSE, 0, HID_ITF_PROTOCOL_MOUSE,
                       sizeof(mouse_report_descriptor), USB_EP_MOUSE, 64, 1),
    TUD_HID_DESCRIPTOR(USB_ITF_CONSUMER, 0, HID_ITF_PROTOCOL_NONE,
                       sizeof(consumer_report_descriptor), USB_EP_CONSUMER, 64, 1),
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device_descriptor;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return config_descriptor;
}

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    switch (instance) {
    case USB_ITF_KEYBOARD:
        return keyboard_report_descriptor;
    case USB_ITF_MOUSE:
        return mouse_report_descriptor;
    case USB_ITF_CONSUMER:
        return consumer_report_descriptor;
    default:
        return NULL;
    }
}

static const char *string_for_index(uint8_t index)
{
    switch (index) {
    case 1:
        return "Pico BTKM Selector";
    case 2:
        return "Pico BTKM Selector";
    case 3:
        return "0001";
    default:
        return NULL;
    }
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static uint16_t descriptor[32];
    (void)langid;

    if (index == 0) {
        descriptor[0] = (uint16_t)((TUSB_DESC_STRING << 8) | 4u);
        descriptor[1] = 0x0409u;
        return descriptor;
    }

    const char *text = string_for_index(index);
    if (text == NULL) {
        return NULL;
    }

    size_t length = strlen(text);
    if (length > 31u) {
        length = 31u;
    }
    descriptor[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2u * length + 2u));
    for (size_t i = 0; i < length; i++) {
        descriptor[1 + i] = (uint16_t)(uint8_t)text[i];
    }
    return descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                               hid_report_type_t report_type, uint8_t *buffer,
                               uint16_t reqlen)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type, uint8_t const *buffer,
                           uint16_t bufsize)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}

void usb_device_init(void)
{
    tud_init(0);
}

void usb_device_task(void)
{
    tud_task();
}

void usb_device_poll(hid_router_t *router)
{
    if (force_resend) {
        hid_router_resend(router);
        force_resend = false;
    }

    if (tud_hid_n_ready(USB_ITF_KEYBOARD) && hid_router_keyboard_pending(router)) {
        if (tud_hid_n_get_protocol(USB_ITF_KEYBOARD) == HID_PROTOCOL_BOOT) {
            uint8_t boot[HID_ROUTER_BOOT_REPORT_SIZE];
            hid_router_build_boot(router, boot);
            if (tud_hid_n_report(USB_ITF_KEYBOARD, 0, boot, sizeof(boot))) {
                hid_router_commit_keyboard(router);
            }
        } else {
            uint8_t nkro[HID_ROUTER_NKRO_REPORT_SIZE];
            hid_router_build_nkro(router, nkro);
            if (tud_hid_n_report(USB_ITF_KEYBOARD, 2, nkro, sizeof(nkro))) {
                hid_router_commit_keyboard(router);
            }
        }
    }

    if (tud_hid_n_ready(USB_ITF_MOUSE) && hid_router_mouse_pending(router)) {
        uint8_t report[HID_ROUTER_MOUSE_REPORT_SIZE];
        hid_router_build_mouse(router, report);
        if (tud_hid_n_report(USB_ITF_MOUSE, 3, report, sizeof(report))) {
            hid_router_commit_mouse(router);
        }
    }

    if (tud_hid_n_ready(USB_ITF_CONSUMER) && hid_router_consumer_pending(router)) {
        uint8_t report[HID_ROUTER_CONSUMER_REPORT_SIZE];
        hid_router_build_consumer(router, report);
        if (tud_hid_n_report(USB_ITF_CONSUMER, 4, report, sizeof(report))) {
            hid_router_commit_consumer(router);
        }
    }
}

void usb_device_send_release(hid_router_t *router)
{
    if (tud_hid_n_ready(USB_ITF_KEYBOARD)) {
        if (tud_hid_n_get_protocol(USB_ITF_KEYBOARD) == HID_PROTOCOL_BOOT) {
            uint8_t boot[HID_ROUTER_BOOT_REPORT_SIZE];
            hid_router_build_boot(router, boot);
            if (tud_hid_n_report(USB_ITF_KEYBOARD, 0, boot, sizeof(boot))) {
                hid_router_commit_keyboard(router);
            }
        } else {
            uint8_t nkro[HID_ROUTER_NKRO_REPORT_SIZE];
            hid_router_build_nkro(router, nkro);
            if (tud_hid_n_report(USB_ITF_KEYBOARD, 2, nkro, sizeof(nkro))) {
                hid_router_commit_keyboard(router);
            }
        }
    }

    if (tud_hid_n_ready(USB_ITF_MOUSE) && hid_router_mouse_pending(router)) {
        uint8_t report[HID_ROUTER_MOUSE_REPORT_SIZE];
        hid_router_build_mouse(router, report);
        if (tud_hid_n_report(USB_ITF_MOUSE, 3, report, sizeof(report))) {
            hid_router_commit_mouse(router);
        }
    }

    if (tud_hid_n_ready(USB_ITF_CONSUMER) && hid_router_consumer_pending(router)) {
        uint8_t report[HID_ROUTER_CONSUMER_REPORT_SIZE];
        hid_router_build_consumer(router, report);
        if (tud_hid_n_report(USB_ITF_CONSUMER, 4, report, sizeof(report))) {
            hid_router_commit_consumer(router);
        }
    }
}

#ifndef BTKM_USB_DEVICE_H
#define BTKM_USB_DEVICE_H

#include "hid_router.h"

void usb_device_init(void);
void usb_device_task(void);

/* Sends any pending normalized reports to the upstream USB host. */
void usb_device_poll(hid_router_t *router);

/* Sends zeroed keyboard, mouse, and consumer reports. */
void usb_device_send_release(hid_router_t *router);

#endif

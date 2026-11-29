#ifndef BTKM_USB_HOST_H
#define BTKM_USB_HOST_H

#include <stdbool.h>
#include <stdint.h>

#include "hid_types.h"

typedef void (*usb_host_report_cb_t)(uint8_t source, const hid_input_t *input);
typedef void (*usb_host_source_cb_t)(uint8_t source, bool connected);

void usb_host_init(usb_host_report_cb_t report_cb, usb_host_source_cb_t source_cb);
void usb_host_task(void);

#endif

/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * USB device setup, based on the Zephyr device_next stack.
 */
#ifndef TRACKBALL_USB_H
#define TRACKBALL_USB_H

#include <zephyr/usb/usbd.h>

/*
 * Set up the USB device: descriptors, full-speed configuration, HID and CDC ACM
 * classes. Return a context ready for usbd_enable(), or NULL on error.
 */
struct usbd_context *app_usbd_init(void);

#endif /* TRACKBALL_USB_H */

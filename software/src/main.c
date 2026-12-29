/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * USB HID mouse for the RP2040-Zero and the PMW3610 optical sensor.
 *
 * The PMW3610 driver publishes ball movement as input events (INPUT_REL_X and
 * INPUT_REL_Y), and gpio-keys publishes the buttons (INPUT_BTN_*). input_cb()
 * merges both into HID reports, and main() sends the reports to the USB host.
 * In scroll mode, vertical ball movement drives the wheel instead.
 */

#include "usb.h"
#include "i2c_target.h"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/usb/class/hid.h>
#include <zephyr/usb/class/usbd_hid.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* The macro argument is the number of declared buttons. It must be 3, otherwise
 * the host ignores the middle button (bit 2). */
static const uint8_t hid_report_desc[] = HID_MOUSE_REPORT_DESC(3);

enum mouse_report_idx {
	MOUSE_BTN_REPORT_IDX = 0,
	MOUSE_X_REPORT_IDX = 1,
	MOUSE_Y_REPORT_IDX = 2,
	MOUSE_WHEEL_REPORT_IDX = 3,
	MOUSE_REPORT_COUNT = 4,
};

/* Reports ready to send, filled by input_cb() and consumed by main(). */
K_MSGQ_DEFINE(mouse_msgq, MOUSE_REPORT_COUNT, 8, 1);

static const struct device *hid_dev;
static bool mouse_ready;

/* Current HID protocol, selected by the host with SET_PROTOCOL. A boot report
 * has 3 bytes (buttons, X, Y). A normal report adds the wheel as a 4th byte, so
 * its first 3 bytes already match the boot format. */
static volatile uint8_t hid_protocol = HID_PROTOCOL_REPORT;
#define MOUSE_BOOT_REPORT_COUNT 3

/* Sensor counts per wheel step in scroll mode. */
#define SCROLL_DIV 20

/* State kept between events: pressed buttons (bit field) and scroll mode. */
static uint8_t mouse_buttons;
static bool scroll_mode;
static int32_t scroll_accum;

/* Limit a delta to the signed 8-bit range of the HID report. */
static inline uint8_t clamp_delta(int32_t v)
{
	if (v > 127) {
		v = 127;
	} else if (v < -127) {
		v = -127;
	}
	return (uint8_t)(int8_t)v;
}

/* Merge sensor and button events into a mouse report. The report is queued on
 * the last event of a batch (sync flag). */
static void input_cb(struct input_event *evt, void *user_data)
{
	static uint8_t report[MOUSE_REPORT_COUNT];

	ARG_UNUSED(user_data);

	switch (evt->code) {
	case INPUT_BTN_LEFT:
		WRITE_BIT(mouse_buttons, 0, evt->value);
		app_i2c_target_feed(0, 0, mouse_buttons);
		break;
	case INPUT_BTN_RIGHT:
		WRITE_BIT(mouse_buttons, 1, evt->value);
		app_i2c_target_feed(0, 0, mouse_buttons);
		break;
	case INPUT_BTN_MIDDLE:
		WRITE_BIT(mouse_buttons, 2, evt->value);
		app_i2c_target_feed(0, 0, mouse_buttons);
		break;
	case INPUT_KEY_SCROLLLOCK:
		/* Toggle scroll mode on press. This key is not sent to the host. */
		if (evt->value) {
			scroll_mode = !scroll_mode;
			scroll_accum = 0;
			LOG_INF("Scroll mode: %s", scroll_mode ? "on" : "off");
		}
		return;
	case INPUT_REL_X:
		/* The I2C output always gets raw movement, even in scroll mode. */
		app_i2c_target_feed(evt->value, 0, mouse_buttons);
		/* Scroll mode ignores the X axis: there is no horizontal scroll. */
		if (!scroll_mode) {
			report[MOUSE_X_REPORT_IDX] = clamp_delta(evt->value);
		}
		break;
	case INPUT_REL_Y:
		app_i2c_target_feed(0, evt->value, mouse_buttons);
		if (scroll_mode) {
			/* Accumulate counts, then convert them to wheel steps. */
			scroll_accum += evt->value;
			int32_t ticks = scroll_accum / SCROLL_DIV;

			if (ticks != 0) {
				scroll_accum -= ticks * SCROLL_DIV;
				report[MOUSE_WHEEL_REPORT_IDX] = clamp_delta(-ticks);
			}
		} else {
			report[MOUSE_Y_REPORT_IDX] = clamp_delta(evt->value);
		}
		break;
	default:
		return;
	}

	report[MOUSE_BTN_REPORT_IDX] = mouse_buttons;

	if (!evt->sync) {
		return;   /* incomplete batch: wait for the last event */
	}

	if (k_msgq_put(&mouse_msgq, report, K_NO_WAIT) != 0) {
		LOG_WRN("Report queue full, event lost");
	}

	report[MOUSE_X_REPORT_IDX] = 0U;
	report[MOUSE_Y_REPORT_IDX] = 0U;
	report[MOUSE_WHEEL_REPORT_IDX] = 0U;
}
INPUT_CALLBACK_DEFINE(NULL, input_cb, NULL);

static void mouse_iface_ready(const struct device *dev, const bool ready)
{
	LOG_INF("HID interface %s: %s", dev->name, ready ? "ready" : "not ready");
	mouse_ready = ready;
}

static int mouse_get_report(const struct device *dev, const uint8_t type,
			    const uint8_t id, const uint16_t len, uint8_t *const buf)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(type);
	ARG_UNUSED(id);
	ARG_UNUSED(len);
	ARG_UNUSED(buf);
	return 0;
}

static void mouse_set_protocol(const struct device *dev, const uint8_t proto)
{
	ARG_UNUSED(dev);
	hid_protocol = proto;
	LOG_INF("HID protocol: %s", proto == HID_PROTOCOL_BOOT ? "boot" : "report");
}

static struct hid_device_ops mouse_ops = {
	.iface_ready = mouse_iface_ready,
	.get_report = mouse_get_report,
	.set_protocol = mouse_set_protocol,
};

int main(void)
{
	const struct device *const sensor = DEVICE_DT_GET(DT_NODELABEL(pmw3610));
	struct usbd_context *usbd;
	int ret;

	/* USB must start even if the sensor does not. When the PMW3610 is missing or
	 * miswired, its driver fails to initialise and the device is not ready. The
	 * console must stay available to diagnose that fault. */

	hid_dev = DEVICE_DT_GET_ONE(zephyr_hid_device);
	if (device_is_ready(hid_dev)) {
		ret = hid_device_register(hid_dev, hid_report_desc,
					  sizeof(hid_report_desc), &mouse_ops);
		if (ret != 0) {
			LOG_ERR("Failed to register the HID device (%d)", ret);
		}
	} else {
		LOG_ERR("HID device not ready");
	}

	usbd = app_usbd_init();
	if (usbd == NULL) {
		LOG_ERR("Failed to initialise USB");
		return -ENODEV;
	}

	ret = usbd_enable(usbd);
	if (ret != 0) {
		LOG_ERR("Failed to enable USB (%d)", ret);
		return ret;
	}

	LOG_INF("USB enabled: HID mouse and CDC ACM console");

	if (device_is_ready(sensor)) {
		LOG_INF("PMW3610 sensor ready");
	} else {
		LOG_WRN("PMW3610 sensor not ready: the pointer will not move "
			"(check the SPI wiring and the MOSI series resistor)");
	}

	/* Optional output: a failure here must not stop the USB mouse. */
	(void)app_i2c_target_init();

	while (true) {
		UDC_STATIC_BUF_DEFINE(report, MOUSE_REPORT_COUNT);

		k_msgq_get(&mouse_msgq, &report, K_FOREVER);

		if (!mouse_ready) {
			continue;   /* no USB host: drop the report */
		}

		/* The boot protocol has no wheel byte. */
		const uint8_t len = (hid_protocol == HID_PROTOCOL_BOOT)
					    ? MOUSE_BOOT_REPORT_COUNT
					    : MOUSE_REPORT_COUNT;

		ret = hid_device_submit_report(hid_dev, len, report);
		if (ret != 0) {
			LOG_ERR("Failed to send the HID report (%d)", ret);
		}
	}

	return 0;
}

/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * I2C target output of the trackball, on i2c0 (GP28 = SDA, GP29 = SCL).
 *
 * A host controller reads the trackball through four registers:
 *
 *   0x00  WHO_AM_I  identification constant (0x3C)
 *   0x01  BUTTONS   bit 0 left, bit 1 right, bit 2 middle (current state)
 *   0x02  DX        X movement (int8), cleared by the read
 *   0x03  DY        Y movement (int8), cleared by the read
 *
 * The host writes the first register number, then reads N bytes. The register
 * number increases after each byte. DX and DY return at most +/-127 counts and
 * keep the remainder for the next read, so large movements are not lost.
 *
 * The target callbacks run in interrupt context. app_i2c_target_feed() runs in
 * thread context and protects its update with irq_lock().
 */

#include "i2c_target.h"

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app_i2c, LOG_LEVEL_INF);

#define I2C_TARGET_NODE DT_NODELABEL(i2c0)

/* 7-bit target address. */
#define I2C_TARGET_ADDRESS 0x54

/* Register map */
#define REG_WHO_AM_I 0x00
#define REG_BUTTONS  0x01
#define REG_DX       0x02
#define REG_DY       0x03
#define WHO_AM_I_VALUE 0x3C

/* Shared between the input callback (thread) and the I2C interrupt. */
static int32_t acc_dx;
static int32_t acc_dy;
static uint8_t cur_buttons;

/* Register number of the next byte to read. */
static uint8_t reg_ptr;

/* Take up to +/-127 counts from the accumulator and leave the remainder for the
 * next read. Interrupt context. */
static int8_t take_delta(int32_t *acc)
{
	int32_t v = *acc;

	if (v > 127) {
		v = 127;
	} else if (v < -127) {
		v = -127;
	}
	*acc -= v;
	return (int8_t)v;
}

/* Read one register and move to the next. Interrupt context. */
static uint8_t reg_read(void)
{
	uint8_t val;

	switch (reg_ptr) {
	case REG_WHO_AM_I:
		val = WHO_AM_I_VALUE;
		break;
	case REG_BUTTONS:
		val = cur_buttons;
		break;
	case REG_DX:
		val = (uint8_t)take_delta(&acc_dx);
		break;
	case REG_DY:
		val = (uint8_t)take_delta(&acc_dy);
		break;
	default:
		val = 0x00;
		break;
	}

	reg_ptr++;
	return val;
}

static int target_write_requested(struct i2c_target_config *config)
{
	ARG_UNUSED(config);
	return 0;
}

/* The byte written by the host is the first register number. */
static int target_write_received(struct i2c_target_config *config, uint8_t val)
{
	ARG_UNUSED(config);
	reg_ptr = val;
	return 0;
}

static int target_read_requested(struct i2c_target_config *config, uint8_t *val)
{
	ARG_UNUSED(config);
	*val = reg_read();
	return 0;
}

static int target_read_processed(struct i2c_target_config *config, uint8_t *val)
{
	ARG_UNUSED(config);
	*val = reg_read();
	return 0;
}

static int target_stop(struct i2c_target_config *config)
{
	ARG_UNUSED(config);
	return 0;
}

static struct i2c_target_callbacks target_cbs = {
	.write_requested = target_write_requested,
	.write_received = target_write_received,
	.read_requested = target_read_requested,
	.read_processed = target_read_processed,
	.stop = target_stop,
};

static struct i2c_target_config target_cfg = {
	.address = I2C_TARGET_ADDRESS,
	.callbacks = &target_cbs,
};

void app_i2c_target_feed(int dx, int dy, uint8_t buttons)
{
	unsigned int key = irq_lock();

	acc_dx += dx;
	acc_dy += dy;
	cur_buttons = buttons;

	irq_unlock(key);
}

int app_i2c_target_init(void)
{
	const struct device *const dev = DEVICE_DT_GET(I2C_TARGET_NODE);
	int ret;

	if (!device_is_ready(dev)) {
		LOG_ERR("I2C0 bus not ready");
		return -ENODEV;
	}

	ret = i2c_target_register(dev, &target_cfg);
	if (ret != 0) {
		LOG_ERR("Failed to register the I2C target (%d)", ret);
		return ret;
	}

	LOG_INF("I2C target enabled at 0x%02x (GP28 = SDA, GP29 = SCL)",
		target_cfg.address);
	return 0;
}

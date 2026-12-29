/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * I2C target output: lets a host controller read the trackball.
 */
#ifndef TRACKBALL_I2C_TARGET_H
#define TRACKBALL_I2C_TARGET_H

#include <stdint.h>

/*
 * Register the trackball as an I2C target. Return 0 on success or a negative
 * errno. On failure only the I2C output is missing, the USB mouse still works.
 */
int app_i2c_target_init(void);

/*
 * Add movement and update the button state for the next host read. Called from
 * the input callback, in thread context.
 *   dx, dy  : raw sensor deltas, independent of scroll mode
 *   buttons : bit 0 left, bit 1 right, bit 2 middle
 */
void app_i2c_target_feed(int dx, int dy, uint8_t buttons);

#endif /* TRACKBALL_I2C_TARGET_H */

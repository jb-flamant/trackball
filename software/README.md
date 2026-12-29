# Trackball firmware

A Zephyr application for the Waveshare RP2040-Zero. It reads a PMW3610 optical sensor
and up to four buttons, then reports them as a USB mouse and through an I2C register map.

It uses only Zephyr v4.4.0 and the drivers that ship with it. Acronyms are
defined in the [main README](../README.md#acronyms).

## Build

First install the Zephyr host dependencies with the
[Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html).
Then run these commands from the repository root:

```sh
python3 -m venv .venv && . .venv/bin/activate
pip install west

west init -l software
west update
west packages pip --install
west sdk install

west build -p always -b rp2040_zero software
```

`west` downloads Zephyr and its modules into the repository root. Git ignores them.

The result is `build/zephyr/zephyr.uf2`.

## Flash

1. Hold **BOOT** while you plug in the USB cable. A USB drive appears.
2. Copy `build/zephyr/zephyr.uf2` to the drive, or run `west flash`.

The board restarts as a USB mouse and a USB serial port. The serial port carries the log.
USB starts even if the sensor is missing, so the log is always available for diagnosis.

## Behaviour

```
PMW3610 --SPI--> Zephyr driver --+
                                 +--> input_cb() --> queue --> main() --> USB HID report
buttons --GPIO-> gpio-keys ------+        |
                                          +--> register map --> I2C host
```

**Mouse report.** The report has four bytes: buttons, X, Y and wheel. X and Y are limited
to ±127 per report.

**Boot protocol.** The interface declares itself as a boot mouse for use in a BIOS (Basic
Input/Output System) or UEFI (Unified Extensible Firmware Interface) menu. In that mode it
sends three bytes, without the wheel.

**Scroll mode.** Press the scroll button to turn the mode on, and press it again to turn it
off. While it is on, vertical ball movement drives the wheel, horizontal movement is
ignored, and 20 sensor counts make one wheel step.

## Configuration

| Setting | Location | Default |
| --- | --- | --- |
| Sensor resolution | `res-cpi` in `boards/rp2040_zero.overlay` | 800 CPI (200 to 3200, steps of 200) |
| Axis direction | `invert-x`, `invert-y` in the overlay | Not inverted |
| Pin assignment | `boards/rp2040_zero.overlay` | See [Wiring](../README.md#wiring) |
| Counts per wheel step | `SCROLL_DIV` in `src/main.c` | 20 |
| I2C address | `I2C_TARGET_ADDRESS` in `src/i2c_target.c` | `0x54` |
| USB identifiers | `APP_USBD_VID`, `APP_USBD_PID` in `src/usb.c` | `0x1209`, `0x0001` |

The Zephyr documentation lists all
[sensor properties](https://docs.zephyrproject.org/latest/build/dts/api/bindings/input/pixart,pmw3610.html).

## USB identifiers

> [!WARNING]
> **Replace the VID/PID before you distribute a device.** `0x1209:0x0001` is reserved by
> pid.codes for private testing. It is not unique, and it must not be used on a device
> that is redistributed, sold or manufactured.
> See the [pid.codes conditions](https://pid.codes/1209/0001/).

## I2C target interface

The trackball is an I2C target at 7-bit address `0x54`, configured for 100 kHz.

| Register | Name | Content |
| --- | --- | --- |
| `0x00` | `WHO_AM_I` | Always `0x3C` |
| `0x01` | `BUTTONS` | Bit 0 left, bit 1 right, bit 2 middle. 1 means pressed. |
| `0x02` | `DX` | Signed 8-bit X movement since the last read |
| `0x03` | `DY` | Signed 8-bit Y movement since the last read |

To read, write the first register number, then read one or more bytes. The register number
increases after each byte. Registers above `0x03` read as `0x00`, and writes have no other effect.

Example on a Linux host, for bus 1:

```sh
i2ctransfer -y 1 w1@0x54 0x00 r4
```

The first byte returned should be `0x3c`.

Rules for the host:

- **Discard the first movement reading.** Movement accumulates from power-up, even when
  no host reads it.
- **Read again after `127` or `-127`.** Each read returns at most ±127 counts and keeps the
  remainder for the next read.
- **Poll often enough to see clicks.** `BUTTONS` holds the current state only. A click that
  starts and ends between two reads is lost.
- **Expect raw movement.** Scroll mode affects USB only.

## Source files

| File | Role |
| --- | --- |
| `src/main.c` | Merges sensor and button events, sends HID reports |
| `src/usb.c`, `src/usb.h` | USB descriptors and device setup |
| `src/i2c_target.c`, `src/i2c_target.h` | I2C register map |
| `boards/rp2040_zero.overlay` | Pins, sensor, buttons, HID, console and I2C nodes |
| `prj.conf` | Zephyr options |
| `west.yml` | Zephyr version |

## Troubleshooting

| Symptom | Check |
| --- | --- |
| The log says the PMW3610 is not ready | SDIO wiring: GP4 direct, GP3 through about 1 kΩ. Then nCS, nRESET, and jumper JP1 at 3.3 V. |
| The pointer moves the wrong way | Set `invert-x` or `invert-y`. |
| The wheel moves instead of the pointer | Scroll mode is on. Press the scroll button. |
| No answer at address `0x54` | Pull-ups on SDA and SCL, and a common ground |

## Sources

- [RP2040-Zero board, Zephyr documentation](https://docs.zephyrproject.org/latest/boards/waveshare/rp2040_zero/doc/index.html)
- [`pixart,pmw3610` devicetree binding, Zephyr documentation](https://docs.zephyrproject.org/latest/build/dts/api/bindings/input/pixart,pmw3610.html)
- [I2C target callbacks, Zephyr documentation](https://docs.zephyrproject.org/latest/doxygen/html/structi2c__target__callbacks.html)
- [Test PID conditions, pid.codes](https://pid.codes/1209/0001/)

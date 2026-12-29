# Trackball: 34 mm ball, PMW3610 sensor, RP2040-Zero

A small 3D-printed trackball with open firmware. It works as a USB mouse, and a
host controller can also read it over I2C.

![Isometric view of the assembled trackball](hardware/images/isometric.png)

- **Enclosure:** parametric OpenSCAD model, 52 × 55.75 mm base, snap-in 34 mm ball
  carried by three 2.5 mm bearing balls.
- **Sensor:** PixArt PMW3610 optical sensor on a breakout board.
- **Controller:** Waveshare RP2040-Zero running Zephyr v4.4.0.
- **Outputs:** USB HID mouse with a serial debug console, and an I2C target with a
  four-register map.
- **Buttons:** left, right, middle, and a scroll-mode toggle. All are optional.

## Status

The trackball is fully working. Three points to know before you build one:

- **Lens holder:** the enclosure model does not include one. The optical opening is the
  10 mm hole of the original design.
- **Buttons:** the firmware supports them, but the enclosure model has no button openings.
- **USB identifiers:** the firmware uses test values. Replace them before you distribute a
  device. See [USB identifiers](software/README.md#usb-identifiers).

## Repository layout

| Path | Content |
| --- | --- |
| [`hardware/`](hardware/README.md) | OpenSCAD model, renders, dimensions, printing and assembly |
| [`software/`](software/README.md) | Zephyr application, configuration, I2C protocol |
| `.github/workflows/build.yml` | Firmware build for `rp2040_zero` |

## Parts

| Quantity | Part | Note |
| --- | --- | --- |
| 1 | Ball, 34 mm diameter | |
| 3 | Bearing balls, 2.5 mm diameter | Steel or ceramic |
| 1 | PMW3610 breakout with its lens | [siderakb/pmw3610-pcb](https://github.com/siderakb/pmw3610-pcb), 23.5 × 31.5 mm |
| 1 | Waveshare RP2040-Zero | |
| 1 | Resistor, about 1 kΩ | In series with MOSI |
| 2 + 2 | M3 countersunk screws, 20 mm (front) and 16 mm (rear) | Lengths derived from the model |
| 0 to 4 | Momentary push buttons | Optional |

## Wiring

### Sensor

| Breakout pin | RP2040-Zero pin | Function |
| --- | --- | --- |
| SCLK | GP6 | SPI clock |
| SDIO | GP4, direct | SPI data, sensor to controller (MISO) |
| SDIO | GP3, through about 1 kΩ | SPI data, controller to sensor (MOSI) |
| nCS | GP5 | Chip select, active low |
| MOTION | GP7 | Motion interrupt, active low |
| nRESET | GP2 | Sensor reset, active low |
| VIN | 3V3 | Supply |
| GND | GND | Ground |

```
RP2040-Zero                      PMW3610 breakout
  GP6  ------------------------- SCLK
  GP4  ---------------+--------- SDIO
  GP3  ---[ ~1 kΩ ]---+
  GP5  ------------------------- nCS
  GP7  ------------------------- MOTION
  GP2  ------------------------- nRESET
  3V3  ------------------------- VIN
  GND  ------------------------- GND
```

> [!IMPORTANT]
> **Do not connect GP3 directly to SDIO.** The PMW3610 has one bidirectional data
> pin, and GP3 is a permanently driven output. Without the resistor, both devices
> drive the line during reads and the sensor self-test fails.

> [!IMPORTANT]
> **Set the breakout for 3.3 V logic (jumper JP1).** The sensor core runs at 1.8 V
> from the regulator on the breakout. See the
> [breakout documentation](https://siderakb-website.pages.dev/mouse-sensors/pmw3610/rev2).

### Buttons

Connect each button between its pin and GND. The pins use internal pull-ups, so an
unconnected button reads as released.

| Button | Pin |
| --- | --- |
| Left | GP8 |
| Right | GP9 |
| Middle | GP10 |
| Scroll mode, press to toggle | GP11 |

### I2C output (optional)

| Signal | RP2040-Zero pin |
| --- | --- |
| SDA | GP28 |
| SCL | GP29 |
| GND | GND |

The bus needs external pull-up resistors to 3.3 V, typically 2.2 to 4.7 kΩ, usually
on the host side. The 7-bit address is `0x54`. See the
[register map](software/README.md#i2c-target-interface).

### Power

Use **one** of these sources:

- **USB-C:** the normal case.
- **3.3 V from the I2C host:** connect it to the `3V3` pin, with USB unplugged.

> [!WARNING]
> **Do not connect USB and a host 3.3 V supply together without isolation.** The two
> supplies would drive the same rail.

If both may be connected, put an ideal diode such as the
[LM66100](https://ti.com/product/LM66100) between the host supply and the `3V3` pin,
with its CE pin tied to its output. A Schottky diode (anode on the host side) also
isolates the supplies, but it lowers the rail to about 3.0 V. That is below the 3.3 V
input that the breakout documentation asks for with 3.3 V logic.

## Quick start

1. Print the two enclosure parts: [printing instructions](hardware/README.md#printing).
2. Wire the sensor as shown above.
3. Build the firmware: [build instructions](software/README.md#build). You can also
   download `zephyr.uf2` from a successful run of the build workflow.
4. Hold **BOOT** while you plug in the USB cable. A USB drive appears.
5. Copy `zephyr.uf2` to that drive. The board restarts as a mouse and a serial port.

If the pointer does not move, open the serial port. The firmware logs whether the
sensor started.

## Acronyms

| Acronym | Definition |
| --- | --- |
| CDC ACM | Communications Device Class, Abstract Control Model (USB serial port) |
| CPI | Counts Per Inch (sensor resolution) |
| GPIO | General-Purpose Input/Output |
| HID | Human Interface Device (USB class for mice and keyboards) |
| I2C | Inter-Integrated Circuit (two-wire bus) |
| MISO / MOSI | Master In Slave Out / Master Out Slave In (SPI data lines) |
| PETG | Polyethylene Terephthalate Glycol (printing material) |
| SCL / SDA | Serial Clock / Serial Data (I2C lines) |
| SDIO | Serial Data Input/Output (the sensor's bidirectional data pin) |
| SPI | Serial Peripheral Interface |
| STEP | Standard for the Exchange of Product model data (CAD file format) |
| STL | Stereolithography (mesh file format for 3D printing) |
| UF2 | USB Flashing Format |
| USB | Universal Serial Bus |
| VID / PID | Vendor Identifier / Product Identifier |

## Credits

- The ball support, base and cable notch derive from
  [Trackball 1.5 by jfedor](https://www.printables.com/model/131450-trackball-15),
  designed for a 38 mm ball.
- The sensor breakout is [siderakb/pmw3610-pcb](https://github.com/siderakb/pmw3610-pcb).
- The firmware uses the [Zephyr Project](https://zephyrproject.org/) and its PMW3610 driver.
- Claude (Anthropic) helped write the model, the firmware and this documentation.

## Licence

| Path | Licence |
| --- | --- |
| Everything except `hardware/` | [Apache License 2.0](LICENSE) |
| `hardware/` | No licence granted yet. The model derives from Trackball 1.5, so its terms depend on the original licence. |

See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for third-party material.

## Sources

- [RP2040-Zero board, Zephyr documentation](https://docs.zephyrproject.org/latest/boards/waveshare/rp2040_zero/doc/index.html)
- [PMW3610 breakout Rev 2.x, siderakb](https://siderakb-website.pages.dev/mouse-sensors/pmw3610/rev2)
- [LM66100 ideal diode, Texas Instruments](https://ti.com/product/LM66100)

# Third-party notices

## Zephyr USB sample code

`software/src/usb.c` is adapted from `samples/subsys/usb/common/sample_usbd_init.c` in the
[Zephyr Project](https://github.com/zephyrproject-rtos/zephyr).

- Copyright (c) 2023 Nordic Semiconductor ASA
- Licence: Apache License 2.0
- Changes: reduced to one full-speed configuration, with project-specific descriptors

## Trackball 1.5

`hardware/trackball.scad` derives from
[Trackball 1.5](https://www.printables.com/model/131450-trackball-15) by jfedor. The ball
support, base and cable notch use dimensions measured on the original STEP file. The
original files are not included in this repository.

## Referenced, not included

- [siderakb/pmw3610-pcb](https://github.com/siderakb/pmw3610-pcb): sensor breakout board
- [Zephyr](https://github.com/zephyrproject-rtos/zephyr) and its modules: downloaded by `west` at build time

# Trackball enclosure

`trackball.scad` is a parametric OpenSCAD model of a two-part enclosure: a top shell
that carries the ball, and a tray that holds the electronics.

It derives from [Trackball 1.5 by jfedor](https://www.printables.com/model/131450-trackball-15).
Dimensions marked *original* were measured on that design's STEP file and adapted from
a 38 mm ball to a 34 mm ball.

| Top shell | Vertical section, X = 0 |
| --- | --- |
| ![Top shell with three retaining lips](images/top-shell.png) | ![Vertical section through the rear post](images/section-vertical.png) |

## Before you print

- **Lens holder:** the guide posts for the PMW3610 lens (LM18-LSI) are not modelled.
  The optical opening is the 10 mm hole of the original.
- **Buttons:** the model has no button openings.
- **USB cable:** the notch is 5 mm wide, so a USB-C plug does not pass through it. Pass a
  bare cable, and use a short or angled plug inside the tray.
- **Boards:** the sensor standoffs have 3.2 mm clearance bores, 2.5 mm deep. The
  RP2040-Zero sits in a friction frame. Secure the boards with a spot of glue.

The fit depends on your printer and material. Print a test piece first, with only the
plate and the three posts, to check that the ball rolls freely and snaps in easily.

## Printing

Requires [OpenSCAD](https://openscad.org/) 2021.01 or later. From the repository root:

```sh
openscad -o top.stl    -D 'RENDER="top"'    hardware/trackball.scad
openscad -o bottom.stl -D 'RENDER="bottom"' hardware/trackball.scad
```

PETG is recommended. The retaining lips bend when the ball snaps in, and PLA
(polylactic acid) is close to its limit there.

| `RENDER` | Result |
| --- | --- |
| `assembly` | Both parts, with the ball for reference (default) |
| `top` | Top shell |
| `bottom` | Electronics tray |
| `section_h` | Horizontal section through the bearing balls |
| `section_v` | Vertical section at X = 0 |

## Assembly

1. Put one 2.5 mm bearing ball in each of the three sockets of the top shell.
2. Place the PMW3610 breakout on the front standoffs, with the optics centred under the ball.
3. Place the RP2040-Zero in the frame behind it, with the USB-C connector towards the cable notch side.
4. Route the cable through the notch in the front wall.
5. Close the enclosure from below: M3 × 20 mm screws at the front, M3 × 16 mm at the rear.
6. Press the ball in from above until it passes the three lips.

To remove the ball, pinch it between two posts and pull.

## How it works

**Ball support.** Three bearing balls sit in blind sockets at 60° from the bottom of the
ball, at azimuths 30°, 150° and 270°. They are the only contact points. The cup around
the ball has 0.625 mm of clearance.

**Ball retention.** A flexible tab extends each post above the equator and ends in a
rounded lip. The opening between the lips is 33.46 mm, about 0.27 mm less than the ball
on each side. At rest the lips do not touch the ball. This feature is not in the original.

**Base.** Four countersunk M3 screws enter from below and cut their thread in the top
shell. The cable notch is closed by the top shell.

## Dimensions

All values are in millimetres unless noted.

| Dimension | Original | This model | Origin |
| --- | --- | --- | --- |
| Ball diameter | 38 | 34 | Design choice |
| Cup radius | 19.625 | 17.625 | Original, ball radius + 0.625 |
| Bearing ball diameter | 2.5 | 2.5 | Original |
| Bearing socket diameter | 2.6 | 2.6 | Original |
| Bearing angle from the bottom | 60° | 60° | Original |
| Post width | 10 | 10 | Original |
| Top plate thickness | 4 | 4 | Original |
| Optical opening diameter | 10 | 10 | Original |
| Opening between lips | none | 33.46 | Design choice |
| Base | 52 × 54 | 52 × 55.75 | Original width, depth adapted to the boards |
| Wall and floor thickness | 2 | 2 | Original |
| Cable notch width | 5 | 5 | Original |
| Screw pilot hole diameter | 2.8 | 2.8 | Original |
| Sensor board top to ball | 5.8 (PMW3360) | 7.40 | PMW3610 datasheet, figure 4 |
| Height of the split plane | not listed | 13.1 | Calculated |
| Height of the ball centre | not listed | 30.5 | Calculated |

Calculated behaviour, not measured: 0.19 mm clearance between lips and ball at rest,
0.95 mm of free lift before the ball meets the lips, and about 20 N to insert or remove
the ball in PETG.

## Adjusting the model

The parameters are at the top of `trackball.scad`. These are the most useful ones:

| Parameter | Default | Effect |
| --- | --- | --- |
| `lip_interf` | 0.3 | Snap-in force. Adjust in steps of 0.1. |
| `lip_finger_t` | 1.6 | Stiffness of the tabs |
| `lip_clear` | 0.2 | Clearance between lips and ball at rest |
| `ball_d` | 34 | Ball diameter. Other sizes are not checked. |
| `rp_h_components` | 3.5 | Height reserved above the RP2040-Zero |

The model contains `assert()` checks. OpenSCAD stops with a message if the boards, screw
pillars or cable notch collide.

## Views

| Front | Back | Top |
| --- | --- | --- |
| ![Front](images/view-front.png) | ![Back](images/view-back.png) | ![Top](images/view-top.png) |

| Left | Right | Bottom |
| --- | --- | --- |
| ![Left](images/view-left.png) | ![Right](images/view-right.png) | ![Bottom](images/view-bottom.png) |

| Cable notch | Horizontal section at lip height |
| --- | --- |
| ![Cable notch in the front wall](images/cable-notch.png) | ![Horizontal section through the lips](images/section-horizontal.png) |

## Sources

- [Trackball 1.5, jfedor](https://www.printables.com/model/131450-trackball-15): original design
- [PMW3610 breakout Rev 2.x, siderakb](https://siderakb-website.pages.dev/mouse-sensors/pmw3610/rev2): board size and mounting holes

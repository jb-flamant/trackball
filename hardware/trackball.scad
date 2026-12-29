// =============================================================================
// Parametric trackball enclosure: 34 mm ball, PMW3610 sensor, RP2040-Zero
// =============================================================================
// Derived from "Trackball 1.5" by jfedor, designed for a 38 mm ball:
// https://www.printables.com/model/131450-trackball-15
// All dimensions are in millimetres. Z = 0 is the underside of the tray.
//
// BALL SUPPORT (from the original, adapted to 34 mm)
//   Three 2.5 mm bearing balls sit in blind 2.6 mm sockets, at 60 degrees from the
//   bottom of the ball and at azimuths 30, 150 and 270 degrees. They are the only
//   contact points. Wall posts, 10 mm wide, rise to the equator of the ball.
// BASE (from the original)
//   Rectangular body, 52 mm wide, with 8 mm corner radii and 2 mm walls. Four M3
//   screws enter from below and cut their thread in the top shell. The depth is
//   adapted to fit the PMW3610 under the ball and the RP2040-Zero behind it.
// SNAP-IN RETENTION (added, not in the original)
//   A flexible tab extends each post above the equator and carries a rounded lip.
//   The opening between the lips is smaller than the ball, so the ball snaps in
//   over a 45 degree ramp and comes out when pulled. At rest the lips do not touch
//   the ball. The estimated force is about 20 N in PETG.
// CABLE NOTCH (from the original)
//   U-shaped notch in the front wall of the tray, closed by the top shell.
//
// Origin of each value, noted beside the parameters:
//   STEP       measured on the STEP file of the original design
//   DATASHEET  component documentation
//   CHOICE     design decision of this project
// =============================================================================

/* [Ball] */
ball_d          = 34;      // CHOICE (38 in the original)
ball_r          = ball_d/2;

/* [Ball support] STEP values, independent of the ball diameter */
cup_clearance   = 0.625;   // STEP: radial clearance between cup or posts and ball
brg_ball_d      = 2.5;     // STEP: bearing ball diameter (ceramic or steel)
brg_hole_d      = 2.6;     // STEP: bearing socket diameter
brg_polar       = 60;      // STEP: angle from the bottom of the ball, in degrees
brg_az          = [30, 150, 270]; // STEP: 30 and 150 at the front corners, 270 at the back
post_w          = 10;      // STEP: post width
post_top_flat   = 2;       // STEP: radial thickness of the flat post top
post_overhang   = 1;       // STEP: how far the posts extend beyond the body
plate_t         = 4;       // STEP: top plate thickness
plate_edge_v    = 1;       // STEP: vertical edge of the plate
plate_chamfer   = 3;       // STEP: 45 degree chamfer
split_below_pole= 0.4;     // STEP: split plane below the lowest point of the ball
aperture_d      = 10;      // STEP: optical opening at the bottom of the cup

/* [Snap-in retention] CHOICE */
lip_interf      = 0.3;     // radial interference per lip (opening = ball_d - 2*lip_interf, before rounding)
lip_clear       = 0.2;     // clearance between lip and ball at rest
lip_finger_t    = 1.6;     // radial thickness of the tab (stiffness)
lip_finger_w    = 6;       // tab width, centred on the post
lip_lead        = 1.2;     // height of the 45 degree entry ramp above the lip
lip_round       = 0.3;     // lip nose radius

/* [Base] */
base_w          = 52;      // STEP: x from -26 to 26
front_min       = 18;      // STEP: minimum distance from the ball axis to the front edge
corner_r        = 8;       // STEP: corner radius
wall            = 2.0;     // STEP: tray wall thickness
floor_t         = 2.0;     // STEP: tray floor thickness
pillar_r        = 4;       // CHOICE: screw pillar radius
elec_gap        = 0.75;    // CHOICE: clearance around the boards

/* [Cable notch] STEP: U-shaped notch in the front wall */
cable_x         = -12;     // STEP: notch centre
cable_w         = 5;       // STEP: width (rounded bottom)
cable_depth     = 5.5;     // STEP: depth below the split plane

/* [Screws] M3 countersunk, from below, threaded in the top shell */
screw_clear_d   = 3.4;
screw_head_d    = 6.5;     // 90 degree countersink
screw_pilot_d   = 2.8;     // STEP: pilot hole diameter
pilot_depth_front = 8;     // CHOICE: into the front posts
pilot_depth_back  = 3.5;   // CHOICE: into the plate (3 in the original)

/* [PMW3610 breakout] DATASHEET: board drawing */
pmw_hole_dx     = 17.5;
pmw_hole_dy     = 25.5;
pmw_hole_d      = 3.2;
pmw_thickness   = 1.6;

/* [PMW3610 optics] DATASHEET: PMW3610DM-SUDU */
lens_gap        = 2.4;     // table 2: lens to surface, 2.2 / 2.4 / 2.6
pcb_top_to_ball = 7.40;    // figure 4: "Top of PCB to Surface"

/* [RP2040-Zero] DATASHEET: vendor page */
rp_w            = 18.0;
rp_h            = 24.0;
rp_thickness    = 1.6;     // CHOICE
rp_h_components = 3.5;     // CHOICE: height reserved for components and USB-C

/* [Board supports] */
standoff_h      = 2.5;     // CHOICE

/* [Rendering] */
RENDER    = "assembly";    // assembly | top | bottom | section_h | section_v
SHOW_BALL = true;          // show the ball and bearing balls in the assembly
$fn = 72;

// =============================================================================
// Vertical positions
// =============================================================================
pcb_top_z     = floor_t + standoff_h + pmw_thickness;
ball_south_z  = pcb_top_z + pcb_top_to_ball;       // DATASHEET
ball_center_z = ball_south_z + ball_r;
split_z       = ball_south_z - split_below_pole;   // STEP
plate_top_z   = split_z + plate_t;
R_cup         = ball_r + cup_clearance;
brg_r         = ball_r + brg_ball_d/2;             // bearing ball centre
brg_bottom_r  = ball_r + brg_ball_d;               // socket bottom
rp_top_z      = floor_t + rp_thickness + rp_h_components;
lip_r_tip     = ball_r - lip_interf;                              // horizontal radius of the lip nose
lip_h         = sqrt(ball_r*ball_r - pow(lip_r_tip - lip_clear, 2)); // height of the lip nose above the equator

// =============================================================================
// Base outline: the depth is calculated to fit both boards
// =============================================================================
pmw_len  = 31.5;  pmw_wid = 23.5;                  // board size, long side along Y
front_y  = max(front_min, pmw_len/2 + elec_gap + wall);
rp_cy    = -(pmw_len/2 + elec_gap + rp_w/2);       // RP2040-Zero placed crosswise behind the PMW3610
back_y   = -(pmw_len/2 + elec_gap + rp_w + elec_gap + wall);
corner_c = [[ base_w/2-corner_r, front_y-corner_r], [-(base_w/2-corner_r), front_y-corner_r],
            [ base_w/2-corner_r, back_y+corner_r],  [-(base_w/2-corner_r), back_y+corner_r]];
screw_pos = corner_c;

echo(str("base ", base_w, " x ", front_y-back_y, "  (y ", back_y, " -> ", front_y,
         ")  split_z=", split_z, " plate_top_z=", plate_top_z, " ball_center_z=", ball_center_z));
assert(abs(cable_x) + cable_w/2 <= base_w/2 - corner_r, "Cable notch overlaps the corner radius");
assert(split_z >= rp_top_z + 0.5, "Split plane too low for the RP2040-Zero");
assert(base_w/2 - corner_r - pillar_r >= pmw_wid/2 + 0.5, "Front pillars collide with the PMW3610");
assert(base_w/2 - corner_r - pillar_r >= rp_h/2 + 1, "Rear pillars collide with the RP2040-Zero");

module footprint_2d() {
    hull() for (c = corner_c) translate(c) circle(r=corner_r);
}

// unit vector from the ball centre to bearing i
function brg_dir(i) = [sin(brg_polar)*cos(brg_az[i]), sin(brg_polar)*sin(brg_az[i]), -cos(brg_polar)];
function brg_center(i) = [0,0,ball_center_z] + brg_r*brg_dir(i);

// =============================================================================
// ELECTRONICS TRAY (bottom part)
// =============================================================================
// U-shaped notch through the front wall, open at the top (closed by the top shell)
module cable_notch() {
    zc_cable = split_z - cable_depth + cable_w/2;
    translate([cable_x, front_y - wall - 1, 0]) {
        translate([0,0,zc_cable]) rotate([-90,0,0]) cylinder(d=cable_w, h=wall+2, $fn=48);
        translate([-cable_w/2, 0, zc_cable]) cube([cable_w, wall+2, cable_depth]);
    }
}

module bottom_tray() {
    difference() {
        union() {
            difference() {
                linear_extrude(height=split_z) footprint_2d();
                translate([0,0,floor_t]) linear_extrude(height=split_z) offset(delta=-wall) footprint_2d();
            }
            for (p = screw_pos) translate([p[0], p[1], 0]) cylinder(r=pillar_r, h=split_z);
        }
        cable_notch();
        for (p = screw_pos) translate([p[0], p[1], 0]) {
            translate([0,0,-0.1]) cylinder(d=screw_clear_d, h=split_z+0.2);
            translate([0,0,-0.01]) cylinder(d1=screw_head_d, d2=screw_clear_d, h=(screw_head_d-screw_clear_d)/2);
        }
    }
    // PMW3610 standoffs, with the optics centred under the ball
    for (dx=[-1,1]) for (dy=[-1,1])
        translate([dx*pmw_hole_dx/2, dy*pmw_hole_dy/2, floor_t])
            difference() { cylinder(d=6, h=standoff_h); translate([0,0,-0.1]) cylinder(d=pmw_hole_d, h=standoff_h+0.2); }
    // RP2040-Zero frame (friction fit and glue)
    translate([0, rp_cy, floor_t])
        difference() {
            translate([-(rp_h+2)/2, -(rp_w+2)/2, 0]) cube([rp_h+2, rp_w+2, 1.5]);
            translate([-rp_h/2, -rp_w/2, -0.1]) cube([rp_h, rp_w, 2]);
        }
}

// =============================================================================
// TOP SHELL: chamfered plate, cup and three posts
// =============================================================================
module post_raw(az) {
    r_top  = R_cup + post_top_flat;
    r_foot = r_top + (ball_center_z - split_z);   // 45 degree slope down to the split plane,
    rotate([0,0,az]) rotate([90,0,0])             // then trimmed to the outline (+post_overhang)
        linear_extrude(height=post_w, center=true)
            polygon([[0,split_z],[r_foot,split_z],[r_top,ball_center_z],[0,ball_center_z]]);
}
module post_inner_cut(az) {
    translate([0,0,ball_center_z]) rotate([0,0,az]) rotate([90,0,0])
        cylinder(r=R_cup, h=post_w+2, center=true);
}
module brg_hole(i) {
    d = brg_dir(i);
    translate([0,0,ball_center_z])
        rotate([0, 0, atan2(d[1],d[0])]) rotate([0, 180-brg_polar, 0])
            cylinder(d=brg_hole_d, h=brg_bottom_r, $fn=32);
}
// tab and lip, drawn in the radial plane of the post (x = distance to axis, y = height)
module lip(az) {
    r_out = R_cup + lip_finger_t;
    z_top = lip_h + lip_lead;
    translate([0,0,ball_center_z]) rotate([0,0,az]) rotate([90,0,0])
        linear_extrude(height=lip_finger_w, center=true)
            offset(r=lip_round) offset(delta=-lip_round)
                polygon([[R_cup-0.01,-1], [r_out,-1], [r_out,z_top],
                         [lip_r_tip+lip_lead, z_top], [lip_r_tip, lip_h], [R_cup-0.01, 0]]);
}

module plate() {
    translate([0,0,split_z]) linear_extrude(height=plate_edge_v) footprint_2d();
    hull() {
        translate([0,0,split_z+plate_edge_v]) linear_extrude(height=0.01) footprint_2d();
        translate([0,0,plate_top_z-0.01]) linear_extrude(height=0.01) offset(delta=-plate_chamfer) footprint_2d();
    }
}

module top_body() {
    difference() {
        union() {
            plate();
            intersection() {
                union() for (i=[0:2]) difference() { post_raw(brg_az[i]); post_inner_cut(brg_az[i]); }
                translate([0,0,split_z]) linear_extrude(height=100) offset(r=post_overhang) footprint_2d();
            }
        }
        translate([0,0,ball_center_z]) sphere(r=R_cup);                 // cup
        translate([0,0,split_z-1]) cylinder(d=aperture_d, h=plate_t+2); // optical opening
        for (i=[0:2]) brg_hole(i);                                      // bearing sockets
        for (k=[0:3]) translate([screw_pos[k][0], screw_pos[k][1], split_z-0.1])
            cylinder(d=screw_pilot_d, h=(k<2 ? pilot_depth_front : pilot_depth_back)+0.1, $fn=24);
    }
    for (i=[0:2]) lip(brg_az[i]);   // added after the cup cut, because the nose is inside R_cup
}

// =============================================================================
// Reference parts (display only)
// =============================================================================
module ball_ref() {
    color([0.2,0.6,0.9,0.35]) translate([0,0,ball_center_z]) sphere(d=ball_d);
    color([0.25,0.25,0.28]) for (i=[0:2]) translate(brg_center(i)) sphere(d=brg_ball_d, $fn=24);
}

module assembly() {
    color([0.75,0.77,0.8]) bottom_tray();
    color([0.9,0.85,0.6])  top_body();
    if (SHOW_BALL) ball_ref();
}

module section_cut_h(z) { difference() { assembly(); translate([-200,-200,z]) cube([400,400,200]); } }
module section_cut_v(x) { difference() { assembly(); translate([x,-200,-50]) cube([200,400,200]); } }

SECTION_Z = brg_center(0)[2];   // plane of the bearing balls
SECTION_X = 0;                  // vertical plane through the rear post

if      (RENDER == "top")       top_body();
else if (RENDER == "bottom")    bottom_tray();
else if (RENDER == "section_h") section_cut_h(SECTION_Z);
else if (RENDER == "section_v") section_cut_v(SECTION_X);
else                            assembly();

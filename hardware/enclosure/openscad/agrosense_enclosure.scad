// AgroSense ESP32 - parametric enclosure (OpenSCAD)
// Main electronics box + removable lid with OLED window, lid screws,
// ventilation slots, cable glands area and mounting bosses.
// Render:  openscad -o enclosure.stl agrosense_enclosure.scad
//          openscad -o lid.stl -Dpart="lid" agrosense_enclosure.scad
// Units are millimetres. Print in PETG/ASA, 3 walls, 20% infill.
// NOTE: this is a design file. Water resistance depends on gaskets,
// cable glands and sealing work - it is NOT a certified waterproof box.

part = "assembly";            // "assembly" | "box" | "lid"
box_w = 110; box_d = 80; box_h = 42;       // outer footprint / height
wall = 2.4; lid_t = 3;
oled_w = 27; oled_h = 13;                  // visible OLED window (128x64 @0.96")
boss_r = 3; boss_h = 12;                   // PCB mounting bosses
screw_r = 1.6; screw_inset = 6;

module rounded_box(w, d, h, r = 4) {
  hull() for (x = [-1, 1], y = [-1, 1])
    translate([x * (w / 2 - r), y * (d / 2 - r), 0]) cylinder(r = r, h = h, $fn = 24);
}

module box() {
  difference() {
    rounded_box(box_w, box_d, box_h);
    translate([0, 0, wall]) rounded_box(box_w - 2 * wall, box_d - 2 * wall, box_h);
    // cable entry slots (bottom wall): soil, DHT, pump/power cables
    for (x = [-30, 0, 30])
      translate([x, -box_d / 2 - 1, 6]) cube([14, 6, 12], center = true);
    // ventilation slots on the +X wall
    for (i = [0 : 5])
      translate([box_w / 2, -22 + i * 9, box_h * 0.62])
        rotate([0, 0, 0]) cube([4, 4.5, 8], center = true);
    // mounting bosses inside corners
  }
  for (x = [-1, 1], y = [-1, 1])
    translate([x * (box_w / 2 - screw_inset - boss_r),
               y * (box_d / 2 - screw_inset - boss_r), wall])
      difference() {
        cylinder(r = boss_r, h = boss_h, $fn = 20);
        translate([0, 0, -1]) cylinder(r = screw_r, h = boss_h + 2, $fn = 16);
      }
}

module lid() {
  difference() {
    translate([0, 0, 0]) rounded_box(box_w, box_d, lid_t);
    // OLED window
    translate([-oled_w / 2 + 0, -box_d / 4 - oled_h / 2, -1])
      cube([oled_w, oled_h, lid_t + 2]);
    // light pipe / LDR window (small round aperture)
    translate([box_w / 4, -box_d / 4, -1]) cylinder(r = 4, h = lid_t + 2, $fn = 20);
    // ventilation slots near the back edge
    for (i = [0 : 7])
      translate([-38 + i * 11, box_d / 2 - 10, -1]) cube([6, 3, lid_t + 2]);
    // lid screw holes aligned with bosses
    for (x = [-1, 1], y = [-1, 1])
      translate([x * (box_w / 2 - screw_inset - boss_r),
                 y * (box_d / 2 - screw_inset - boss_r), -1])
        cylinder(r = screw_r, h = lid_t + 2, $fn = 16);
  }
  // shallow gasket groove lip on underside perimeter
  difference() {
    translate([0, 0, -1.2]) rounded_box(box_w - 2 * wall - 1, box_d - 2 * wall - 1, 1.2);
    translate([0, 0, -2]) rounded_box(box_w - 2 * wall - 3.4, box_d - 2 * wall - 3.4, 3);
  }
}

if (part == "box") box();
else if (part == "lid") lid();
else { box(); translate([0, 0, box_h + 1]) lid(); }

// Gehäuse für die WPS-Brücke (ESP32-DevKit, 38-Pin, Micro-USB)
// Parametrisch, OpenSCAD 2021.01 oder neuer.
//
// Teile:   part = "base" | "lid" | "plunger" | "plate" | "assembly"
//   base     Unterschale (USB-Ausschnitt, Auflagepads, Platz für Stiftleisten)
//   lid      Deckel (WPS-Gravur, LED-Lichtleiter, Loch für Tastenstößel, Schnappnasen)
//   plunger  Tastenstößel: sitzt im Deckel, drückt die BOOT-Taste von außen
//   plate    alle drei Teile in Druckausrichtung nebeneinander
//   assembly zusammengebaut, Deckel angehoben (nur zur Ansicht)
//
// Koordinaten: Platinenmitte = Ursprung, USB-Ende zeigt nach -Y, Draufsicht.
// Alle Maße in mm. Die Werte unter "Platine" und "Taste/LED" bitte mit der
// Schieblehre am echten Board nachmessen – Klone unterscheiden sich um einige mm.

part = "plate";

/* ---------- Platine ---------- */
pcb_l   = 54.6;   // Länge (USB-Kante bis Antennenkante)
pcb_w   = 28.2;   // Breite
pcb_t   = 1.6;    // Platinendicke
clr     = 0.5;    // Luft pro Seite um die Platine
headers = true;   // Stiftleisten angelötet (zeigen nach unten)? false = ohne
pin_below = 8.5;  // Stiftleiste unter der Platine (2,5 Kunststoff + 6 Pin)
module_t = 1.0;   // Antennenende des ESP32-Moduls über der Platine
usb_h   = 2.8;    // Höhe der Micro-USB-Buchse über der Platine
usb_w   = 13;     // Breite des USB-Ausschnitts (Platz für Stecker-Überwurf)
usb_zlow = 3.0;   // Ausschnitt reicht so weit unter Platinenoberseite

/* ---------- Taste / LED (vom USB-Ende bzw. von der Mitte aus) ---------- */
btn_x        = 9.0;   // BOOT-Taste, seitlich von Mitte (+ = rechts bei USB unten)
btn_from_end = 3.8;   // BOOT-Taste, Abstand Tastenmitte zur USB-Kante
btn_h        = 3.6;   // Höhe der Taste über der Platinenoberseite
btn_protrude = 2.7;   // so weit ragt der Stößel oben aus dem Deckel
en_hole      = true;  // kleines Nadelloch für EN (spiegelbildlich zu BOOT)
led_x        = -7.0;  // LED (GPIO 2), seitlich von Mitte
led_from_end = 14.0;  // LED, Abstand zur USB-Kante
led_gap      = 2.5;   // Lichtleiter endet so hoch über der Platine

/* ---------- Gehäuse ---------- */
wall    = 2.4;    // Wandstärke
skirt_t = 1.2;    // Wandstärke des überlappenden Deckelrandes
t_floor = 2.0;    // Bodenstärke
t_lid   = 2.0;    // Deckelstärke
top_space = 6.0;  // Luft über der Platine bis Deckelunterseite
step_h  = 3.5;    // Höhe der Überlappung Deckel/Unterschale
fit     = 0.15;   // Spiel Deckel/Unterschale
r_out   = 3.2;    // Außenradius der Ecken

/* ---------- Beschriftung ---------- */
engrave = 0.6;    // Gravurtiefe
txt_font = "Liberation Sans:style=Bold";

/* ---------- abgeleitet ---------- */
cav_w = pcb_w + 2*clr;
cav_l = pcb_l + 2*clr;
O_w   = cav_w + 2*wall;
O_l   = cav_l + 2*wall;
rail_h = headers ? pin_below + 1.0 : 3.0;
z_pb   = t_floor + rail_h;       // Platinenunterseite
z_pt   = z_pb + pcb_t;           // Platinenoberseite
z_split = z_pt + top_space;      // Trennebene Unterschale/Deckel
z_top  = z_split + t_lid;        // Oberseite Deckel
btn_y  = -pcb_l/2 + btn_from_end;
led_y  = -pcb_l/2 + led_from_end;
plunger_d = 5.0;
plunger_hole_d = 5.4;
flange_d = 7.5;
flange_t = 1.2;
plunger_len = z_top + btn_protrude - (z_pt + btn_h);
rib_rear_z  = z_pt + module_t + 0.6;          // Unterkante hintere Rippen
$fn = 48;

module rrect(w, l, r, h) {
    linear_extrude(h) offset(r = r) square([w - 2*r, l - 2*r], center = true);
}

// Ausschnitt für den USB-Stecker in der Vorderwand
module usb_notch(z0, z1) {
    translate([-usb_w/2, -O_l/2 - 1, z0])
        cube([usb_w, wall + 1.5, z1 - z0]);
}

module ridge_x(x) { translate([x, 0, z_split - 1.5]) rotate([90, 0, 0]) cylinder(r = 0.5, h = 14, center = true, $fn = 16); }
module ridge_y(y) { translate([0, y, z_split - 1.5]) rotate([0, 90, 0]) cylinder(r = 0.5, h = 14, center = true, $fn = 16); }
module groove_x(x) { translate([x, 0, z_split - 1.5]) rotate([90, 0, 0]) cylinder(r = 0.62, h = 15, center = true, $fn = 16); }
module groove_y(y) { translate([0, y, z_split - 1.5]) rotate([0, 90, 0]) cylinder(r = 0.62, h = 15, center = true, $fn = 16); }

rim_x = O_w/2 - skirt_t;
rim_y = O_l/2 - skirt_t;

module base() {
    difference() {
        union() {
            rrect(O_w, O_l, r_out, z_split - step_h);
            translate([0, 0, z_split - step_h - 0.01])
                rrect(O_w - 2*skirt_t, O_l - 2*skirt_t, r_out - skirt_t, step_h + 0.01);
            // Schnappnasen
            ridge_x(rim_x); ridge_x(-rim_x); ridge_y(rim_y);
        }
        translate([0, 0, t_floor]) rrect(cav_w, cav_l, 0.8, 100);
        usb_notch(z_pt - usb_zlow, z_split + 0.05);
    }
    // Auflagepads zwischen den Stiftleisten
    for (sx = [-1, 1], cy = [-pcb_l/2 + 5, pcb_l/2 - 6])
        translate([sx*7.5 - 2.5, cy - 2.5, t_floor - 0.01])
            cube([5, 5, rail_h + 0.01]);
}

// 2D-Beschriftung in Ansichtskoordinaten (u nach rechts, v nach oben, USB rechts)
module art2d() {
    translate([-10, 1.5]) text("WPS", size = 11, font = txt_font, halign = "center", valign = "center");
    translate([-10, -7.5]) text("BRIDGE", size = 3.6, font = txt_font, halign = "center", valign = "center", spacing = 1.15);
    // Beschriftung neben Taste und LED (u = -y, v = x)
    translate([-btn_y, btn_x - 5.0]) text("BOOT", size = 2.8, font = txt_font, halign = "center", valign = "center");
    translate([-led_y, led_x - 4.8]) text("LED", size = 2.8, font = txt_font, halign = "center", valign = "center");
    if (en_hole) translate([-btn_y, -btn_x + 4.2]) text("EN", size = 2.4, font = txt_font, halign = "center", valign = "center");
}

module lid() {
    tube_len = z_split - (z_pt + led_gap);
    difference() {
        union() {
            // Deckelplatte
            translate([0, 0, z_split]) rrect(O_w, O_l, r_out, t_lid);
            // Überlappender Rand, vorn für den USB-Stecker offen
            difference() {
                translate([0, 0, z_split - step_h + 0.1])
                    rrect(O_w, O_l, r_out, step_h - 0.1 + 0.01);
                translate([0, 0, z_split - step_h - 1])
                    rrect(O_w - 2*skirt_t + 2*fit, O_l - 2*skirt_t + 2*fit, r_out - skirt_t + fit, step_h + 3);
                usb_notch(z_split - step_h - 1, z_split + 0.5);
            }
            // Lichtleiter über der LED
            translate([led_x, led_y, z_split - tube_len]) cylinder(d = 6.4, h = tube_len + 0.01);
            // Niederhalter-Rippen (hinten über dem Antennenende des Moduls, vorn auf der USB-Buchse)
            for (sx = [-1, 1])
                translate([sx*5 - 2, pcb_l/2 - 4, rib_rear_z]) cube([4, 2, z_split - rib_rear_z + 0.01]);
            translate([-3, -pcb_l/2 + 1.0, z_pt + usb_h + 0.2]) cube([6, 3, z_split - z_pt - usb_h - 0.2 + 0.01]);
        }
        // Rastnuten innen im Rand
        groove_x(rim_x + fit); groove_x(-rim_x - fit); groove_y(rim_y + fit);
        // Loch für den Tastenstößel
        translate([btn_x, btn_y, z_split - 1]) cylinder(d = plunger_hole_d, h = t_lid + 2);
        // EN-Nadelloch
        if (en_hole) translate([-btn_x, btn_y, z_split - 1]) cylinder(d = 2.4, h = t_lid + 2, $fn = 24);
        // LED-Fenster
        translate([led_x, led_y, z_split - tube_len - 1]) cylinder(d = 4.0, h = tube_len + 1.01);
        translate([led_x, led_y, z_split - 1]) cylinder(d = 3.0, h = t_lid + 2);
        // Gravur
        translate([0, 0, z_top - engrave]) linear_extrude(engrave + 0.1) rotate(-90) art2d();
    }
}

module plunger() {
    cylinder(d = flange_d, h = flange_t);
    cylinder(d = plunger_d, h = plunger_len - 0.4);
    translate([0, 0, plunger_len - 0.4]) cylinder(d1 = plunger_d, d2 = plunger_d - 0.8, h = 0.4);
}

if (part == "base") base();
else if (part == "lid") translate([0, 0, z_top]) rotate([180, 0, 0]) lid();   // Druckausrichtung
else if (part == "plunger") plunger();
else if (part == "plate") {
    base();
    // Deckel mit der Außenseite nach unten auf das Druckbett
    translate([O_w + 6, 0, z_top]) rotate([180, 0, 0]) lid();
    translate([-(O_w/2 + 10), 0, 0]) plunger();
}
else if (part == "assembly") {
    base();
    translate([0, 0, 10]) lid();
    translate([btn_x, btn_y, z_pt + btn_h + 10]) plunger();
}

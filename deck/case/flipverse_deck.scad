// Flipverse Deck : boitier imprime en 3D pour le grand ecran des apps Flipverse.
// Ecran SPI 3,5" (ST7796, 480 x 320) + ESP32-S3 Super Mini + 7 boutons tactiles 6 x 6.
//
// Ouvre ce fichier dans OpenSCAD, choisis la piece dans "part" (ou le Customizer),
// F6 pour calculer, F7 pour exporter le STL. Les STL prets a imprimer sont dans stl/.
//
// Repere : vu de face, x vers la droite, y vers le haut. La face avant est en z = 0 et le
// boitier s'etend vers les z negatifs ; les "profondeurs" (d...) se comptent depuis la face avant.
// Unites : mm.
//
// SPDX-FileCopyrightText: 2026 dafreshtouch
// SPDX-License-Identifier: MIT

/* [Piece] */
part = "assembly"; // [assembly, exploded, front, back, carrier, dpad, btn_ok, btn_back, btn_mode, bezel, fit_test]

/* [Ecran : mesure ton module avant d'imprimer] */
// Longueur du circuit de l'ecran (cote avec le connecteur a 14 broches)
pcb_w = 98.0;
// Hauteur du circuit
pcb_h = 55.5;
pcb_t = 1.6;
// Epaisseur de la dalle (cadre metal + verre), du circuit jusqu'a la vitre
glass_t = 2.2;
// Zone active (pixels) de l'ecran 3,5" 480 x 320
aa_w = 73.44;
aa_h = 48.96;
// Decalage du centre de la zone active par rapport au centre du circuit (vu de face)
aa_dx = 0;
aa_dy = 0;
// Jeu autour du circuit
pcb_clear = 0.5;

/* [Boitier] */
W = 114;
H = 116;
D = 24;
split = 12; // separation avant / arriere
R = 9; // rayon des coins
wall = 2.4;
front_t = 2.0;
back_t = 2.0;
chamf = 1.2;

/* [Boutons] */
cap_clear = 0.35;
cap_out = 2.0; // saillie des boutons
sw_h = 5.0; // bouton tactile 6 x 6 : hauteur totale, corps + poussoir
d_plate = 11; // face avant de la plaque des boutons
plate_t = 2.0;

/* [Hidden] */
$fn = 48;
font = "Liberation Sans:style=Bold";

pcb_top = H - wall - 2.0;
pcb_c = [0, pcb_top - pcb_h / 2];
aa_c = pcb_c + [aa_dx, aa_dy];
win = [aa_w + 1.6, aa_h + 1.6];
bezel = [win[0] + 8, win[1] + 8];
d_pcb_f = front_t + glass_t;
d_pcb_b = d_pcb_f + pcb_t;

dpad_c = [-31, 24];
dpad_span = 25;
dpad_arm = 8.5;
dpad_sw = 8; // distance centre -> bouton tactile
ok_c = [34, 28];
ok_d = 12;
bk_c = [15, 19];
bk_d = 8;
mode_y = 40;
mode_dc = 7.5; // profondeur du centre du bouton MODE
grille_c = [-3, 10];
logo_y = 44;

boss_pos = [[-53, H - 9], [53, H - 9], [-50, 7], [50, 7]];
plate_pos = [[-42, 7], [-42, 41], [6, 41], [42, 9]]; // appuis de la plaque des boutons
switches = [
    dpad_c + [0, dpad_sw], dpad_c - [0, dpad_sw], dpad_c + [dpad_sw, 0], dpad_c - [dpad_sw, 0],
    ok_c, bk_c
];
esp = [18.0, 22.5]; // ESP32-S3 Super Mini
esp_y0 = wall + 1.0; // bord USB de la carte
usb_d = 18.4; // profondeur du centre de la prise USB-C
port_x = -30; // connecteur femelle 1 x 4 vers le Flipper, dans le dessus
port_d = 17;
port_labels = ["5V", "GND", "TX", "RX"];

mode_x_flange = W / 2 - wall - 1.2; // face interieure de la collerette du bouton MODE
mode_x_bracket = mode_x_flange - 0.1 - sw_h - 2;

/* ---------- Outils 2D / 3D ---------- */

module rrect(size, r) {
    offset(r = r) square([size[0] - 2 * r, size[1] - 2 * r], center = true);
}

module outline(inset = 0) {
    translate([0, H / 2]) rrect([W - 2 * inset, H - 2 * inset], max(R - inset, 0.5));
}

// Extrude une forme 2D entre deux profondeurs (d0 < d1)
module depth(d0, d1) {
    translate([0, 0, -d1]) linear_extrude(d1 - d0) children();
}

module cross2d(span, arm) {
    rrect([span, arm], 1.5);
    rrect([arm, span], 1.5);
}

module logo_stripes2d() {
    for(i = [0:3]) translate([-W / 2 + 12 + i * 3.4, logo_y]) polygon([[0, 0], [1.7, 0], [3.7, 5], [2.0, 5]]);
}

module logo_text2d() {
    translate([-W / 2 + 28, logo_y]) text("FLIPVERSE", size = 5, font = font);
}

module grille2d() {
    translate(grille_c) for(i = [0:3]) translate([(i - 1.5) * 4.4, 0]) rotate(-22) rrect([2.0, 12], 0.8);
}

/* ---------- Coque avant ---------- */

module pcb_corner2d(sx, sy) {
    intersection() {
        difference() {
            rrect([pcb_w + 2 * pcb_clear + 2.4, pcb_h + 2 * pcb_clear + 2.4], 1);
            square([pcb_w + 2 * pcb_clear, pcb_h + 2 * pcb_clear], center = true);
        }
        translate([sx * pcb_w / 2, sy * pcb_h / 2]) square(20, center = true);
    }
}

module front_inner_parts() {
    for(p = boss_pos) depth(front_t, split) translate(p) circle(d = 6);
    for(p = plate_pos) {
        depth(front_t, d_plate) translate(p) circle(d = 5);
        depth(d_plate - 0.01, d_plate + 1.8) translate(p) circle(d = 2.0); // ergot de centrage
    }
    // Quatre coins qui centrent le circuit de l'ecran
    for(sx = [-1, 1], sy = [-1, 1]) depth(front_t, d_pcb_b + 0.4) translate(pcb_c) pcb_corner2d(sx, sy);
    // Appui du bouton MODE : le bouton tactile s'y adosse, ses pattes traversent
    translate([mode_x_bracket, mode_y - 6, -split]) cube([2, 12, split - front_t + 0.01]);
}

module front_shell() {
    difference() {
        union() {
            difference() {
                hull() {
                    depth(0, 0.01) outline(chamf);
                    depth(chamf, split) outline(0);
                }
                depth(front_t, split + 1) outline(wall);
            }
            intersection() {
                depth(0, split) outline(wall - 0.01);
                front_inner_parts();
            }
        }
        // Fenetre de l'ecran et logement du cadre noir
        depth(-1, front_t + 1) translate(aa_c) rrect(win, 1);
        depth(-1, 0.8) translate(aa_c) rrect(bezel, 3);
        // Boutons
        depth(-1, front_t + 1) translate(dpad_c) offset(delta = cap_clear) cross2d(dpad_span, dpad_arm);
        depth(-1, front_t + 1) translate(ok_c) circle(d = ok_d + 2 * cap_clear);
        depth(-1, front_t + 1) translate(bk_c) circle(d = bk_d + 2 * cap_clear);
        // Grille et logo
        depth(-1, front_t + 1) grille2d();
        depth(-1, 0.6) {
            logo_stripes2d();
            logo_text2d();
        }
        // Fente du bouton MODE (cote droit)
        translate([W / 2 - wall - 1, mode_y - 3.6, -(mode_dc + 1.9)]) cube([wall + 2, 7.2, 3.8]);
        // Pattes du bouton tactile MODE
        for(dy = [-3.25, 3.25], dd = [-2.25, 2.25])
            translate([mode_x_bracket - 1, mode_y + dy, -(mode_dc + dd)]) rotate([0, 90, 0]) cylinder(d = 1.3, h = 4, $fn = 12);
        // Avant-trous des vis M3
        for(p = boss_pos) depth(front_t + 1.5, split + 1) translate(p) circle(d = 2.5);
    }
}

/* ---------- Coque arriere ---------- */

module esp_cradle2d() {
    ex = esp[0] + 0.6;
    ey = esp[1] + 0.6;
    difference() {
        translate([-ex / 2 - 1.5, esp_y0 - 1]) square([ex + 3, ey + 2.5]);
        translate([-ex / 2, esp_y0 - 2]) square([ex, ey + 2]);
    }
}

module back_inner_parts() {
    floor_d = D - back_t + 0.01;
    for(p = boss_pos) depth(split, floor_d) translate(p) circle(d = 7);
    // Plots qui plaquent l'ecran contre la face avant
    for(sx = [-1, 1], sy = [-1, 1])
        depth(d_pcb_b + 0.1, floor_d) translate(pcb_c + [sx * (pcb_w / 2 - 4), sy * (pcb_h / 2 - 4)]) circle(d = 5);
    // Plots qui tiennent la plaque des boutons
    for(p = plate_pos) depth(d_plate + plate_t, floor_d) translate(p) circle(d = 5);
    // Berceau de l'ESP32 (fixe au double face), prise USB-C vers le bas
    depth(D - back_t - 3, floor_d) esp_cradle2d();
    // Fourreau du connecteur femelle 1 x 4 vers le Flipper
    translate([port_x - 7, H - wall - 7, -floor_d]) cube([14, 7.01, floor_d - (port_d - 3)]);
}

// Levre qui s'emboite dans la coque avant, reliee a la paroi par un rebord
module lip() {
    difference() {
        union() {
            depth(split - 2, split + 0.01) difference() {
                outline(wall + 0.25);
                outline(wall + 1.45);
            }
            depth(split, split + 1.5) difference() {
                outline(wall - 0.01);
                outline(wall + 1.45);
            }
        }
        for(p = boss_pos) depth(split - 3, split + 1) translate(p) circle(d = 7.6);
        translate([W / 2 - 14, mode_y - 8, -split - 1]) cube([14, 16, 4]);
    }
}

module back_shell() {
    difference() {
        union() {
            difference() {
                hull() {
                    depth(split, D - chamf) outline(0);
                    depth(D - 0.01, D) outline(chamf);
                }
                depth(split - 1, D - back_t) outline(wall);
            }
            intersection() {
                depth(0, D) outline(wall - 0.01);
                back_inner_parts();
            }
            lip();
        }
        // Vis M3 x 20, tete cylindrique
        for(p = boss_pos) depth(split - 1, D + 1) translate(p) circle(d = 3.3);
        // Prise USB-C de l'ESP32
        translate([0, wall / 2, -usb_d]) rotate([90, 0, 0]) linear_extrude(wall + 4, center = true) rrect([9.8, 4.2], 1.6);
        // Connecteur vers le Flipper
        translate([port_x - 5.33, H - wall - 8, -(port_d + 1.47)]) cube([10.66, wall + 9, 2.94]);
        // Reperes des broches, lisibles de dos
        depth(D - 0.5, D + 1) for(i = [0:3])
            translate([port_x + (i - 1.5) * 2.54, H - 9.5]) mirror([1, 0]) rotate(90)
                text(port_labels[i], size = 1.7, halign = "right", valign = "center", font = font);
        depth(D - 0.6, D + 1) translate([0, H / 2 - 6]) mirror([1, 0]) {
            text("FLIPVERSE", size = 7, halign = "center", font = font);
            translate([0, -10]) text("DECK", size = 5, halign = "center", font = font);
        }
    }
}

/* ---------- Plaque des boutons ---------- */

module carrier() {
    depth(d_plate, d_plate + plate_t) difference() {
        translate([-1, 24.5]) rrect([90, 41], 3);
        for(p = plate_pos) translate(p) circle(d = 2.5);
        for(s = switches, dx = [-3.25, 3.25], dy = [-2.25, 2.25]) translate(s + [dx, dy]) circle(d = 1.3, $fn = 12);
    }
}

/* ---------- Boutons ---------- */

module dpad_cap() {
    translate(dpad_c) difference() {
        union() {
            depth(-cap_out, front_t) cross2d(dpad_span, dpad_arm);
            depth(front_t, front_t + 1.2) offset(r = 1.5) cross2d(dpad_span, dpad_arm);
            depth(front_t + 1.19, d_plate - 0.3) circle(d = 3); // pivot central
            for(a = [0:3]) rotate(a * 90) depth(front_t + 1.19, d_plate - sw_h - 0.1) translate([dpad_sw, 0]) circle(d = 3.5);
        }
        // Fleches en creux
        for(a = [0:3]) rotate(a * 90) depth(-cap_out - 1, -cap_out + 0.4) translate([dpad_span / 2 - 3.2, 0])
            polygon([[1.4, 0], [-0.8, 1.6], [-0.8, -1.6]]);
    }
}

module round_cap(c, d) {
    translate(c) {
        hull() {
            depth(-cap_out + 0.8, front_t) circle(d = d);
            depth(-cap_out, -cap_out + 0.01) circle(d = d - 1.6);
        }
        depth(front_t, front_t + 1.2) circle(d = d + 3);
        depth(front_t + 1.19, d_plate - sw_h - 0.1) circle(d = 3.5);
    }
}

module mode_cap() {
    translate([0, mode_y, -mode_dc]) {
        translate([mode_x_flange, -5, -3]) cube([1.2, 10, 6]);
        translate([mode_x_flange + 1.19, -3.2, -1.6]) cube([wall + 1.5 + 0.01, 6.4, 3.2]);
    }
}

module bezel_inlay() {
    depth(0, 0.8) translate(aa_c) difference() {
        rrect(bezel - [0.3, 0.3], 2.85);
        rrect(win, 1);
    }
}

module fit_test() {
    intersection() {
        front_shell();
        translate([-W / 2 - 1, pcb_c[1] - pcb_h / 2 - 6, -7]) cube([W + 2, H, 7.01]);
    }
}

/* ---------- Apercus ---------- */

// Image d'exemple : pixels allumes de l'ecran du Flipper, generee par deck/tools/make_previews.py
include <screen_frame.scad>

lcd_px = aa_w / 480; // pas des pixels de l'ecran 3,5"
fw_px = 3 * lcd_px; // un pixel du Flipper, agrandi x3 par le firmware

module screen_visual() {
    color("#151a16") depth(front_t + 0.05, d_pcb_f) translate(aa_c) rrect([aa_w + 6, aa_h + 4], 0.5);
    color("#1d4f8a") depth(d_pcb_f, d_pcb_b) translate(pcb_c) square([pcb_w, pcb_h], center = true);
    // Fond de l'ecran du Flipper (encre) puis pixels eclaires
    ox = aa_c[0] - aa_w / 2 + 48 * lcd_px;
    oy = aa_c[1] + aa_h / 2 - 64 * lcd_px;
    color("#0b2a0e") translate([ox, oy - 64 * fw_px, -front_t + 0.02]) cube([128 * fw_px, 64 * fw_px, 0.02]);
    color("#6CFF3C") for(r = screen_runs)
        translate([ox + r[0] * fw_px, oy - (r[1] + 1) * fw_px, -front_t + 0.05]) cube([r[2] * fw_px, fw_px * 0.8, 0.03]);
    // Bandeau du haut affiche par le firmware
    ty = aa_c[1] + aa_h / 2 - 36 * lcd_px;
    color("#6CFF3C") translate([ox, ty, -front_t + 0.05]) linear_extrude(0.03) {
        text("FLIPVERSE", size = 14 * lcd_px, font = "Liberation Mono:style=Bold");
        translate([128 * fw_px - 14 * lcd_px, 0])
            text("SPACE SHUTTLE", size = 14 * lcd_px, halign = "right", font = "Liberation Mono:style=Bold");
        translate([128 * fw_px - 5 * lcd_px, 7 * lcd_px]) circle(r = 6 * lcd_px, $fn = 16);
    }
}

module switch_visual(c) {
    color("#222") depth(d_plate - 3.5, d_plate) translate(c) square(6, center = true);
    color("#555") depth(d_plate - sw_h, d_plate - 3.5) translate(c) circle(d = 3.5);
}

module esp_visual() {
    color("#202428") depth(D - back_t - 2, D - back_t - 1) translate([0, esp_y0 + esp[1] / 2]) square(esp, center = true);
    color("#c8c8c8") translate([-4.5, esp_y0 - 0.8, -(usb_d + 1.6)]) cube([9, 7.5, 3.2]);
}

c_front = "#E3DCCB";
c_back = "#D2C9B6";
c_orange = "#FF7A1A";
c_dark = "#2E2E2E";

module assembly(e = 0) {
    color(c_front) front_shell();
    // Logo en creux, peint (ou rempli d'un autre filament)
    color(c_orange) translate([0, 0, 0.1]) depth(0.05, 0.6) logo_stripes2d();
    color("#3a3a3a") translate([0, 0, 0.1]) depth(0.05, 0.6) logo_text2d();
    color("#121212") translate([0, 0, e * 6]) bezel_inlay();
    translate([0, 0, -e * 8]) screen_visual();
    translate([0, 0, -e * 22]) {
        color("#2d6b39") carrier();
        for(s = switches) switch_visual(s);
    }
    translate([0, 0, e * 14]) {
        color(c_dark) dpad_cap();
        color(c_orange) round_cap(ok_c, ok_d);
        color("#1f1f1f") round_cap(bk_c, bk_d);
    }
    color(c_orange) translate([e * 12, 0, 0]) mode_cap();
    translate([0, 0, -e * 40]) {
        color(c_back) back_shell();
        esp_visual();
    }
}

/* ---------- Pieces a imprimer (posees sur le plateau) ---------- */

module print_front() { rotate([180, 0, 0]) front_shell(); } // face avant sur le plateau
module print_back() { translate([0, 0, D]) back_shell(); } // dos sur le plateau
module print_carrier() { translate([0, 0, d_plate + plate_t]) carrier(); }
// Boutons : dessus sur le plateau, centres sur l'origine
module print_dpad() { translate([0, 0, cap_out]) rotate([180, 0, 0]) translate(-dpad_c) dpad_cap(); }
module print_round(c, d) { translate([0, 0, cap_out]) rotate([180, 0, 0]) translate(-c) round_cap(c, d); }
module print_mode() { translate([0, 0, -mode_x_flange]) rotate([0, -90, 0]) mode_cap(); }
module print_bezel() { rotate([180, 0, 0]) bezel_inlay(); }
module print_fit_test() { rotate([180, 0, 0]) fit_test(); }

if(part == "assembly") assembly(0);
else if(part == "exploded") assembly(1);
else if(part == "front") print_front();
else if(part == "back") print_back();
else if(part == "carrier") print_carrier();
else if(part == "dpad") print_dpad();
else if(part == "btn_ok") print_round(ok_c, ok_d);
else if(part == "btn_back") print_round(bk_c, bk_d);
else if(part == "btn_mode") print_mode();
else if(part == "bezel") print_bezel();
else if(part == "fit_test") print_fit_test();
// Pieces en place, sans couleur, pour le prototype 3D interactif (deck/tools/make_prototype.py)
else if(part == "proto_front") front_shell();
else if(part == "proto_back") back_shell();
else if(part == "proto_bezel") bezel_inlay();
else if(part == "proto_carrier") carrier();
else if(part == "proto_dpad") dpad_cap();
else if(part == "proto_ok") round_cap(ok_c, ok_d);
else if(part == "proto_back_btn") round_cap(bk_c, bk_d);
else if(part == "proto_mode") mode_cap();
else if(part == "proto_stripes") translate([0, 0, 0.1]) depth(0.05, 0.6) logo_stripes2d();
else if(part == "proto_logo") translate([0, 0, 0.1]) depth(0.05, 0.6) logo_text2d();
else if(part == "proto_glass") depth(front_t + 0.05, d_pcb_f) translate(aa_c) rrect([aa_w + 6, aa_h + 4], 0.5);
else if(part == "proto_pcb") depth(d_pcb_f, d_pcb_b) translate(pcb_c) square([pcb_w, pcb_h], center = true);
else if(part == "proto_switches") {
    for(s = switches) switch_visual(s);
    translate([mode_x_bracket + 2, mode_y - 3, -mode_dc - 3]) cube([3.5, 6, 6]);
}
else if(part == "proto_esp") depth(D - back_t - 2, D - back_t - 1) translate([0, esp_y0 + esp[1] / 2]) square(esp, center = true);
else if(part == "proto_usb") translate([-4.5, esp_y0 - 0.8, -(usb_d + 1.6)]) cube([9, 7.5, 3.2]);

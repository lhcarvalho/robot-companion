// Robot Companion — industrial_reference_core_mobile_v03.scad
// V03 independent concept: rounded head + Nano WIFI6 DB proxy + 2" IPS active region + optional mobile base.
// NOT PRINT-READY. No board mounting, FFC cable routing, mechanical coupler, servo torque or safety validation.
// Front = -Y, width X, height Z. Units mm. Earlier V01/V02 files remain untouched.
$fn = 28;
base_variant = "mobile"; // "mobile" or "desk"
show_lcd_active = true;
show_board_proxy = true;
head_w = 100; head_d = 82; head_h = 88; head_z = 123; // top 167, bottom 79
core_w = 88; core_d = 65; core_h = 43; core_z = 58; // 36.5..79.5
base_w = 136; base_d = 126; base_h = 44; base_z = 22;
face_w = 78; face_h = 51;
lcd_active_w = 40.8; lcd_active_h = 30.6; // Waveshare 2inch official active area, rotated to landscape
lcd_module_w = 58; lcd_module_h = 35; // Waveshare module planar envelope in landscape
head_corner = 19;

module rr2d(w,h,r) { offset(r=r) square([w-2*r,h-2*r],center=true); }
module rrbox(w,d,h,r) {
    // radius applies in plan XY; height edges are less rounded than full industrial product
    linear_extrude(height=h, center=true, convexity=10)
      offset(r=r) square([w-2*r,d-2*r],center=true);
}
module display_surface() {
  // Face plane is X/Z. Black decorative face is much larger than emitting LCD area!
  translate([0,-head_d/2-0.25,head_z+0])
    rotate([90,0,0]) {
      color([0.07,0.09,0.11]) linear_extrude(height=1.0,center=true)
          rr2d(face_w,face_h,11);
      if (show_lcd_active) {
        color([0.025,0.10,0.13]) translate([0,0,-1.4])
          linear_extrude(height=0.5) rr2d(lcd_active_w,lcd_active_h,2);
        // Two luminous eyes fit INSIDE the actual 40.8 x 30.6mm display.
        for (dx=[-11,11]) {
          color([0.68,0.98,0.99]) translate([dx,3,-2.0])
            scale([0.75,1.1,1]) cylinder(h=0.7,r=7,center=true);
          color([0.05,0.10,0.15]) translate([dx+1.1,3,-2.7])
            scale([0.80,1.15,1]) cylinder(h=0.8,r=4.4,center=true);
          color([1,1,1]) translate([dx-0.5,6,-3.4]) cylinder(h=0.8,r=1.4,center=true);
        }
        color([0.20,0.54,0.56]) translate([0,-8,-2.3])
            linear_extrude(height=0.3) rr2d(5,1.2,0.4);
      }
    }
  // Thin camera ring above face, at center. Lens diameter PROXY.
  translate([0,-head_d/2-1.8,head_z+face_h/2+7])
    rotate([90,0,0]) {
      color([0.42,0.45,0.47]) cylinder(r=6.8,h=2.5,center=true);
      color([0.05,0.07,0.09]) translate([0,0,-1.6]) cylinder(r=4.9,h=0.7,center=true);
      color([0.17,0.27,0.37]) translate([0,0,-2.05]) cylinder(r=2.2,h=0.4,center=true);
    }
}
module head() {
  color([0.92,0.90,0.86]) translate([0,0,head_z])
      rrbox(head_w,head_d,head_h,head_corner);
  display_surface();
  // hidden top touch electrode suggested as a translucent proxy, not a physical slot
  color([0.90,0.90,0.86,0.65])
      translate([0,0,head_z+head_h/2-1])
      linear_extrude(height=0.2) rr2d(46,34,9);
}
module torso() {
  color([0.89,0.88,0.85]) translate([0,0,core_z])
      rrbox(core_w,core_d,core_h,12);
  // common core/base interface plate only; no connector mating dimensions qualified
  color([0.35,0.43,0.47]) translate([0,0,37])
      rrbox(67,50,4,6);
  // board envelope deliberately a guess; NOT exact Nano geometry
  if (show_board_proxy)
    color([0.05,0.20,0.17,0.35]) translate([0,0,core_z])
      cube([60,48,10],center=true);
}
module mobile_base() {
 color([0.89,0.87,0.84]) translate([0,0,base_z])
     rrbox(base_w-26,base_d-10,base_h,15);
 // Side dark track-like protective covers: COSMETIC. The actual drive remains 2WD.
 for (side=[-1,1]) {
    color([0.12,0.14,0.16]) translate([side*(base_w/2-15),0,22])
       rrbox(26,base_d-8,39,10);
    // Wheel axle proxies, no track linkage or motor dimensions defined
    for (sy=[-30,30]) {
      color([0.20,0.22,0.24]) translate([side*(base_w/2-1),sy,21])
         rotate([0,90,0]) cylinder(r=16,h=2,center=true);
    }
 }
 // back support sphere proxy
 color([0.32,0.33,0.34]) translate([0,base_d/2-17,9]) sphere(r=8);
}
module desk_base() {
 color([0.90,0.88,0.85]) translate([0,0,base_z])
   rrbox(125,110,base_h,19);
}
if (base_variant=="desk") desk_base(); else mobile_base();
torso();
head();

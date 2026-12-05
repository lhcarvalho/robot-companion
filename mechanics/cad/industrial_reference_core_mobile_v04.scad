// Robot Companion V04. Original appearance study; no WonderDuck geometry imported.
// Front -Y; X width, Z height; millimetres. Not print-ready or fitted.
$fn=32;
base_variant="mobile"; // desk or mobile
exploded=false;       // shows removal of the complete head + neck/core
part="all";           // render groups: shell, mask, lcd, eyes, lens, trim, wheels
lift=exploded ? 22 : 0;
head_w=100; head_d=82; head_h=88; head_z=106;
cam_z=head_z+25; screen_z=head_z-10;
lcd_w=40.8; lcd_h=30.6;
base_h=44; width=base_variant=="desk" ? 125 : 136;
depth=base_variant=="desk" ? 110 : 126;
function on(p)=part=="all" || part==p;
module rounded_box(w,d,h,r) {
  hull() for(x=[-1,1],y=[-1,1],z=[-1,1])
    translate([x*(w/2-r),y*(d/2-r),z*(h/2-r)]) sphere(r=r);
}
module face_round(w,h,r,d) {
  rotate([90,0,0]) linear_extrude(height=d)
    offset(r=r) square([w-2*r,h-2*r],center=true);
}
module face_circle(r,d) { rotate([90,0,0]) cylinder(r=r,h=d); }
module eye(x) {
  translate([x,-41.52,screen_z+1])
    scale([.55,1,1]) face_round(17,19,8,0.32);
}
if(on("shell")) color("#f2eadb") {
  translate([0,0,head_z+lift]) difference() {
    rounded_box(head_w,head_d,head_h,11);
    // Cosmetic pocket, not a camera cutout or LCD mounting feature.
    translate([0,-39.4,3]) face_round(76,74,13,7);
  }
  translate([0,0,27]) rounded_box(width,depth,34,12);
}
if(on("mask")) color("#25292d") {
  translate([0,-39.3,head_z+3+lift]) face_round(75.5,73.5,13,1.45);
  // Visual interface seam and yoke, not dimensioned latch/servo geometry.
  translate([0,0,47+lift]) rounded_box(62,49,8,3);
  translate([0,0,55+lift]) rounded_box(48,39,14,6);
  translate([0,0,10]) rounded_box(width-3,depth-3,17,7);
}
if(on("lcd")) color("#0b1820")
  translate([0,-40.65,screen_z+lift]) face_round(lcd_w,lcd_h,2.0,0.98);
if(on("eyes")) color("#57ebef") translate([0,0,lift]) for(x=[-11,11]) eye(x);
if(on("trim")) color("#bb804e") {
  // Short, rounded stationary accent, NOT a beak or new actuator.
  translate([0,-39.5,head_z-33+lift]) face_round(40,6,2.5,3);
  translate([0,-40.65,cam_z+lift]) face_circle(7.6,1.45);
}
if(on("lens")) color("#15232e")
  translate([0,-41.9,cam_z+lift]) face_circle(5.9,0.85);
if(on("wheels") && base_variant=="mobile") color("#1a1b1d") {
  // Exactly one drive wheel per side; passive rear support. Neither sized nor selected.
  for(side=[-1,1]) translate([side*64,1,19])
    rotate([0,90,0]) cylinder(r=19,h=9,center=true);
  translate([0,42,7]) sphere(r=7);
}

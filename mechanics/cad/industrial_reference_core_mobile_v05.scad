// Robot Companion V05 / B · Pato. Original, not a WonderDuck mesh.
// Visual packaging study only; solid volumes, not printable shells.
// X width, front -Y, Z height, millimetres.
$fn=40;
base_variant="mobile"; // desk or mobile
exploded=false;
part="all"; // head_shell, mask, lcd, eyes, lens, lens_ring, bill, base_shell, base_dark, collar, wheels
pan=0; tilt=0; // preview only, not servo configuration or limits
show_boards=false; // nominal PCB envelopes; fit/depth/offset not confirmed

lift=exploded ? 26 : 0;
pivot_z=67; cam_z=127; screen_z=92; face_y=-31.5;
width=base_variant=="desk" ? 125 : 136;
depth=base_variant=="desk" ? 110 : 126;
function on(p)=part=="all" || part==p;
function clamp(i)=min(max(i,0),len(ribs)-1);
function mixc(a,b,c,d,t)=.5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t*t*t);
function value(i,k,t)=mixc(ribs[clamp(i-1)][k],ribs[i][k],ribs[i+1][k],ribs[clamp(i+2)][k],t);
function sgnpow(x,p)=sign(x)*pow(abs(x),p);
// z, half-width, front/back radius, y center; pear-shaped with low wide cheeks.
ribs=[
 [62,16,15,1],[64,28,25,0],[69,40,33,-1],[78,50,39,0],
 [87,53,41,0],[96,50,42,0],[106,45,42,0],[117,42,41,0],
 [128,39,41,0],[138,31,37,1],[143,25,29,2],
 [147,18,20,4],[149,10,12,6],[150,.1,.1,7]
];
steps=3; n=64;
rings=concat([for(i=[0:len(ribs)-2],j=[0:steps-1]) [for(k=[0:3]) value(i,k,j/steps)]],[ribs[len(ribs)-1]]);
function point(r,i) = let(a=i*360/n) [r[1]*sgnpow(cos(a),.72),r[3]+r[2]*sgnpow(sin(a),.66),r[0]];
module organic() {
  polyhedron(points=[for(r=rings,i=[0:n-1]) point(r,i)],
    faces=concat(
      [[for(i=[0:n-1]) i]],
      [for(j=[0:len(rings)-2],i=[0:n-1]) each
        [[j*n+i,(j+1)*n+i,(j+1)*n+(i+1)%n],
         [j*n+i,(j+1)*n+(i+1)%n,j*n+(i+1)%n]]],
      [[for(i=[n-1:-1:0]) (len(rings)-1)*n+i]]
    ),convexity=6);
}
module rounded_box(w,d,h,r) {
  hull() for(x=[-1,1],y=[-1,1],z=[-1,1])
    translate([x*(w/2-r),y*(d/2-r),z*(h/2-r)]) sphere(r=r);
}
function bz(a,b,c,d,t)=a*pow(1-t,3)+3*b*pow(1-t,2)*t+3*c*(1-t)*t*t+d*t*t*t;
arc=[
 [[0,138],[19,138],[33,130],[34,115]],
 [[34,115],[35,103],[29,98],[25,83]],
 [[25,83],[22,74],[14,73],[0,73]]
];
half=[for(s=arc,i=[0:15]) bz(s[0],s[1],s[2],s[3],i/16)];
module mask_2d() {
  polygon(concat(half,[[0,73]],[for(i=[len(half)-1:-1:1]) [-half[i][0],half[i][1]]]));
}
module mask_at(y,d,clear=0) {
  translate([0,y,0]) rotate([90,0,0]) linear_extrude(height=d)
    offset(delta=clear) mask_2d();
}
module facade(w,h,r,d) {
  rotate([90,0,0]) linear_extrude(height=d)
    offset(r=r) square([w-2*r,h-2*r],center=true);
}
module coin(r,d) { rotate([90,0,0]) cylinder(r=r,h=d); }
module moving() {
  translate([0,0,pivot_z+lift]) rotate([0,0,pan]) rotate([tilt,0,0])
    translate([0,0,-pivot_z]) children();
}
moving() {
  if(part=="envelope") organic();
  if(on("head_shell")) color("#eee7da") difference() {
    organic();
    mask_at(face_y+.8,17,.3);
  }
  if(on("mask")) color("#303237") mask_at(face_y+.84,1.05);
  if(on("lcd")) color("#0b171c")
    translate([0,face_y-.18,screen_z]) facade(40.8,30.6,2,1);
  if(on("eyes")) color("#66eef0")
    for(x=[-10.5,10.5]) translate([x,face_y-1.17,screen_z+1.2]) scale([.58,1,1]) facade(14,17,6.8,.34);
  if(on("lens_ring")) color("#d7a46f") translate([0,face_y+.1,cam_z]) coin(7.2,1.6);
  if(on("lens")) color("#1d2731") translate([0,face_y-1.45,cam_z]) coin(5.9,1);
  if(on("bill")) color("#e9a449")
    hull() {
      for(x=[-16,16]) translate([x,-36,74.5]) scale([1,.78,.49]) sphere(r=7);
      for(x=[-12,12]) translate([x,-44,74]) scale([1,.88,.36]) sphere(r=7);
    }
  if(show_boards) {
    // Camera at Y -21..-19, LCD at Y -30..-28: clearance-study positions only.
    color([.2,.66,.5,.56]) translate([0,-20,cam_z]) cube([32,2,32],center=true);
    color([.3,.52,1,.56]) translate([0,-29,screen_z]) cube([58,2,35],center=true);
  }
}
if(on("base_shell")) color("#eee7da") translate([0,0,27]) rounded_box(width,depth,34,12);
if(on("base_dark")) color("#303237") translate([0,0,10]) rounded_box(width-3,depth-3,17,7);
if(on("collar")) color("#303237") {
  // Fixed core moves with the removable module, not with the moving shell.
  translate([0,0,47+lift]) rounded_box(62,49,8,3);
  translate([0,0,55+lift]) rounded_box(48,39,14,6);
}
if(on("wheels") && base_variant=="mobile") color("#1a1b1d") {
  for(side=[-1,1]) translate([side*64,1,19])
    rotate([0,90,0]) cylinder(r=19,h=9,center=true);
  translate([0,42,7]) sphere(r=7);
}

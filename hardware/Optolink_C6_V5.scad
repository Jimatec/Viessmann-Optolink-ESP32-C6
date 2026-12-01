// V5, dimensions mm. Original housing, modified optical guides and PCB supports.
$fn=80;
optical_pitch=14.4;
optical_bore=3.25; // nominal 3 mm components, adjust for printer
flange_bore=4.15;
guide_height=5.0;
module base_clean(){
 difference(){
 import("Optolink_base_30mm.stl",convexity=12);
 for(x=[-6.7625,6.7625]) translate([x,0,-0.1]) cylinder(h=6.3,d=7.0);
 }
}
difference(){
 union(){
 base_clean();
 // Replace original bosses, retaining original front surface.
 for(x=[-1,1]){
 translate([x*6.7625,0,0]) cylinder(h=1.6,d=7.12);
 translate([x*optical_pitch/2,0,0]) cylinder(h=guide_height+1.5,d=7.0);
 }
 // Four peripheral pads; no clips over PCB, open central wiring area.
 for(s=[-1,1]) scale([1,s,1]) for(x=[-6,13]){
 hull(){
 translate([x-2.5,15.1,21]) cube([5,0.9,1]);
 translate([x-2.5,8.4,24]) cube([5,7.6,1]);
 }
 translate([x,11.4,24]) cylinder(h=2,d=4.2);
 }
 // rear stops outside board outline
 for(s=[-1,1]) scale([1,s,1]) translate([-9.6,8.4,24]) cube([1.2,4,2.5]);
 }
 // Straight optical bore; flange relief starts above 5 mm guide.
 for(x=[-optical_pitch/2,optical_pitch/2]){
 translate([x,0,-0.2]) cylinder(h=guide_height+0.2,d=optical_bore);
 translate([x,0,guide_height-0.01]) cylinder(h=2,d=flange_bore);
 }
 // USB-C plug clearance, open to top for easy insertion.
 translate([18.9,-6.5,24.2]) cube([3.5,13,6.1]);
 // M2 self-tapping pilot holes for optional washers over PCB edges.
 for(s=[-1,1]) for(x=[-6,13]) translate([x,s*11.4,23.7]) cylinder(h=3.5,d=1.6);
}

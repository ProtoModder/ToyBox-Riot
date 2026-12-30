//! Fixed 3x3 manual plate. Z contact and grid bounds in hundredths of a mm.
const MM:i32 = 100_000;
pub(super) const STEP:i32 = MM / 400;
// Measurements are absolute machine Z values at equal drag on folded paper.
// A 0.20 mm nominal first layer therefore passes through the measured values.
const PAPER_CENTI_MM:i16 = 20;
#[no_mangle]
pub extern "C" fn alpha_plate_gauge() -> u32 { PAPER_CENTI_MM as u32 }
type Point = [i32;4]; // XYZE
#[derive(Clone,Copy)]
#[repr(C)]
pub(super) struct Grid {
    // Contact Z, 0.01 mm, rear row first. Origin here is independent of homing.
    contact:[i16;9],
    gauge:i16,
    // Measured rectangle in 0.01 mm. Store it with each map.
    bounds:[i16;4],
}
fn axis(v:i32,lo:i32,pitch:i32)->(usize,i64) {
    let n=(v-lo).clamp(0,pitch*2);
    let cell=if n>=pitch {1} else {0};
    (cell, (n-cell as i32*pitch) as i64 * 10000 / pitch as i64)
}
impl Grid {
    pub fn new(readings:[i16;9])->Option<Self>{
        Self::with_bounds(readings,[1000,1000,6500,7000])
    }
    pub fn with_bounds(readings:[i16;9],bounds:[i16;4])->Option<Self>{
        let [x0,y0,x1,y1]=bounds;
        if x0<0 || y0<0 || x1>7500 || y1>8000 || x1<=x0 || y1<=y0 {return None}
        if readings.iter().any(|&r| !(1..=150).contains(&r)){return None}
        // A zero contact would command the Z endstop on a 0.20 mm first layer.
        if readings.iter().max()? - readings.iter().min()? > 50 {return None}
        Some(Self{contact:readings,gauge:PAPER_CENTI_MM,bounds})
    }
    pub fn inside(&self,x:i32,y:i32)->bool {
        let [x0,y0,x1,y1]=self.bounds.map(|v|v as i32*(MM/100));
        (x0..=x1).contains(&x) && (y0..=y1).contains(&y)
    }
    #[inline(never)]
    pub fn delta_steps(&self,x:i32,y:i32,z:i32)->i32 {
        // Only evaluate already validated model moves. Never compensate homing.
        if z>=5*MM{return 0}
        let [x0,y0,x1,y1]=self.bounds.map(|v|v as i32*(MM/100));
        let (col,fx)=axis(x,x0,(x1-x0)/2);
        let (row,fy)=axis(y1-y,0,(y1-y0)/2);
        let k=3*row+col;
        let v=|idx:usize| (self.contact[idx]-self.gauge) as i64;
        let a=v(k)*(10000-fx)+v(k+1)*fx;
        let b=v(k+3)*(10000-fx)+v(k+4)*fx;
        let q=a*(10000-fy)+b*fy;
        // Full through 1 mm, linear fade to native Z at 5 mm. Round once.
        let gain=(5*MM-z).clamp(0,4*MM) as i64;
        let denominator=100_000_000i64*(4*MM) as i64;
        // Integer division truncates toward zero. Round signed magnitudes
        // symmetrically, including half-steps, before restoring the sign.
        let magnitude=(q.abs()*4*gain+denominator/2)/denominator;
        (q.signum()*magnitude) as i32
    }
    #[inline(never)]
    pub fn parts(&self,from:Point,to:Point)->i32 {
        if from[2].min(to[2])>=5*MM || self.contact.iter().all(|&v|v==self.contact[0]) && from[2]==to[2] {return 1}
        let span=(to[0]-from[0]).abs().max((to[1]-from[1]).abs());
        ((span+5*MM-1)/(5*MM)).max(1)
    }

    pub fn corrected(&self,p:Point)->i32 {
        p[2]+STEP*self.delta_steps(p[0],p[1],p[2])
    }
}
#[no_mangle]
pub extern "C" fn alpha_grid(ctx:&mut super::Reader,values:&[i16;9])->bool {
    if ctx.stats.bytes!=0 || ctx.stage!=0 {return false}
    let Some(g)=Grid::new(*values) else {return false};
    ctx.grid=g;
    ctx.mapped=1;
    true
}
#[no_mangle]
pub extern "C" fn alpha_planar(ctx:&super::Reader)->bool {ctx.planar!=0}

#[no_mangle]
pub extern "C" fn alpha_edges(ctx:&super::Reader)->bool {ctx.edges!=0}

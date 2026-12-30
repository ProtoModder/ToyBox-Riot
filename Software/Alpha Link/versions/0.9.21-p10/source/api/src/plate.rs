//! Fixed 3x3 manual plate. Z contact and grid bounds in hundredths of a mm.
const MM:i32 = 100_000;
pub(super) const STEP:i32 = MM / 400;
// Measurements are absolute machine Z values at equal drag on a single sheet of paper.
// A 0.20 mm first layer is 0.10 mm above each untrimmed gauge reading.
const PAPER_CENTI_MM:i16 = 10;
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
        // Positive machine Z coordinates, bounded by the Alpha's physical
        // travel. Spread is descriptive and does not invalidate a grid.
        if readings.iter().any(|&r| !(1..=9800).contains(&r)){return None}
        Some(Self{contact:readings,gauge:PAPER_CENTI_MM,bounds})
    }
    pub fn inside(&self,x:i32,y:i32)->bool {
        let [x0,y0,x1,y1]=self.bounds.map(|v|v as i32*(MM/100));
        (x0..=x1).contains(&x) && (y0..=y1).contains(&y)
    }
    #[inline(never)]
    pub fn delta_steps(&self,x:i32,y:i32,_z:i32)->i32 {
        // Only evaluate already validated model moves. Never compensate homing.
        let [x0,y0,x1,y1]=self.bounds.map(|v|v as i32*(MM/100));
        let (col,fx)=axis(x,x0,(x1-x0)/2);
        let (row,fy)=axis(y1-y,0,(y1-y0)/2);
        let k=3*row+col;
        let v=|idx:usize| (self.contact[idx]-self.gauge) as i64;
        let a=v(k)*(10000-fx)+v(k+1)*fx;
        let b=v(k+3)*(10000-fx)+v(k+4)*fx;
        let q=a*(10000-fy)+b*fy;
        // A fixed XY has the same signed adjustment on every layer.
        // Round to the nearest 1/400 mm, with ties away from zero.
        let steps=(q.abs()*4+50_000_000)/100_000_000;
        (q.signum()*steps) as i32
    }
    pub fn max_offset(&self)->i32 {
        let high=*self.contact.iter().max().unwrap_or(&self.gauge);
        i32::from(high-self.gauge)*(MM/100)
    }
    pub fn flat(&self)->bool {self.contact.iter().all(|&v|v==self.contact[0])}
    #[inline(never)]
    pub fn parts(&self,from:Point,to:Point)->i32 {
        if self.flat(){return 1}
        let span=(to[0]-from[0]).abs().max((to[1]-from[1]).abs());
        ((span+5*MM-1)/(5*MM)).max(1)
    }
    // Stop at the first crossed grid line so even a short move over Mid
    // or the clamped outer edge follows the change in slope. A strict
    // interior cut must advance at least one axis and cannot repeat.
    #[inline(never)]
    pub fn knot(&self,from:Point,to:Point)->Option<Point>{
        if self.flat(){return None}
        let mut num=1_i64;
        let mut den=1_i64;
        for axis in 0..2 {
            let a=from[axis];
            let b=to[axis];
            if a==b {continue}
            let lo=i32::from(self.bounds[axis])*(MM/100);
            let hi=i32::from(self.bounds[axis+2])*(MM/100);
            for edge in [lo,(lo+hi)/2,hi]{
                if edge<=a.min(b)||edge>=a.max(b){continue}
                let n=i64::from((edge-a).abs());
                let d=i64::from((b-a).abs());
                if n*den<num*d {num=n;den=d;}
            }
        }
        if num==den{return None}
        let mut p=from;
        for i in 0..4 {p[i]+=(i64::from(to[i]-from[i])*num/den) as i32;}
        Some(p)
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

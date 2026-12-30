//! Incremental reader for the Alpha Link Orca PLA profile. Both preflight
//! and execution use this exact state machine. The caller supplies storage.
//! Only canonical commands produced here reach the existing UART worker.
use super::Buffer;
#[path="plate.rs"]
mod plate;
use core::{fmt::Write, slice, str};

const U: i32 = 100_000;
// All accepted motion boards have at least Z90. Leave 5 mm above
// physical print moves for the drained final lift. Logical Orca limits stay.
const MAX_PHYSICAL: i32 = 85*U;
const MAX_LAYER: u32 = 1600;
const START: [&str; 10] = [
    "M140 S0",
    "G21",
    "G90",
    "M82",
    "G28",
    "G1 Z5 F300",
    "M400",
    "M104 S210",
    "M109 S210",
    "G92 E0",
];
const PROFILE: u32 = 1;
const SYNTAX: u32 = 2;
const ORDER: u32 = 3;
const BOUNDS: u32 = 4;
const FLOW: u32 = 5;
const LAYER: u32 = 6;
const PROGRESS: u32 = 7;
const INCOMPLETE: u32 = 8;
const TEMPERATURE: u32 = 9;
const SIZE: u32 = 10;
const TIME: u32 = 11;
const SEGMENT: u32 = 12;
const X_BOUNDS: u32 = 13;
const Y_BOUNDS: u32 = 14;
type Result<T> = core::result::Result<T, u32>;

#[repr(C)]
#[derive(Clone, Copy, Default, Debug, PartialEq)]
pub struct Stats {
    pub line: u32,
    pub commands: u32,
    pub layers: u32,
    pub markers: u32,
    pub seconds: u32,
    pub max_z: u32,
    pub first_step: u32,
    pub last_step: u32,
    pub fan_requested: u32,
    pub error: u32,
    pub bytes: u32,
    pub finish_z: u32,
    pub filament: u32, // positive XY extrusion, units of 0.00001 mm
}

#[repr(C)]
pub struct Reader {
    stats: Stats,
    axis: [i32; 4],
    feed: i32,
    target: i32,
    deposit: i32,
    declared: u32,
    stage: u32,
    start: u32,
    percent: u32,
    used: u32,
    comment: u32,
    complete_layer: u32,
    xy: u32,
    cr: u32,
    last_reset: u32,
    retracted: i32,
    // Absolute Orca E minus the last emitted E at a rounded duplicate.
    vertex_e: i32,
    // A validated long XY deposition can produce several absolute G1 commands.
    split_end: [i32; 4],
    split_left: i32,
    split_feed: i32,
    split_seen: u32,
    grid: plate::Grid,
    mapped: u32,
    edges: u32,
    planar: u32,
    buf: [u8; 144],
}
const _: () =
    assert!(core::mem::size_of::<Reader>() <= 352 && core::mem::align_of::<Reader>() == 4);

// Post-process only the numeric Z of the canonical absolute command generated
// here. The immutable replay stats, mesh, nominal position and E stay untouched.
#[no_mangle]
pub extern "C" fn alpha_shift_z(line:&mut [u8;84],centi:i32)->i32 {
    if !(-9800..=9800).contains(&centi){return -1}
    let Some(len)=line.iter().position(|&b|b==0) else{return -1};
    let Ok(s)=str::from_utf8(&line[..len]) else{return -1};
    if !s.starts_with("G1 "){return -1}
    let Some(pos)=s.find(" Z") else{return 0};
    let start=pos+2;
    let Some(n)=s[start..].find(' ') else{return -1};
    let Ok(base)=mm(&s[start..start+n]) else{return -1};
    let Some(v)=base.checked_add(centi*(U/100)) else{return -1};
    if !(plate::STEP..=MAX_PHYSICAL).contains(&v){return -1}
    if centi!=0 {
        let mut digits=[0u8;12];
        let mut w=Buffer{dst:&mut digits,len:0};
        if write!(&mut w,"{}.{:05}",v/U,v%U).is_err(){return -1}
        let size=w.len;
        if len+size-n>=line.len(){return -1}
        line.copy_within(start+n..=len,start+size);
        line[start..start+size].copy_from_slice(&digits[..size]);
    }
    base
}
fn number(s: &str) -> Result<u32> {
    if s.is_empty() || s.len() > 7 || !s.bytes().all(|b| b.is_ascii_digit()) {
        return Err(SYNTAX);
    }
    s.parse().map_err(|_| SYNTAX)
}
// Never accept exponents, special floats or precision beyond five decimals.
fn mm(s: &str) -> Result<i32> {
    let raw = s.strip_prefix('-').unwrap_or(s);
    let (whole, frac) = raw.split_once('.').unwrap_or((raw, ""));
    if raw.is_empty() || raw.ends_with('.') || frac.len() > 5 || whole.len() > 5 {
        return Err(SYNTAX);
    }
    let mut v = if whole.is_empty() { 0 } else { number(whole)? };
    if v > 12000 {
        return Err(BOUNDS);
    }
    v *= U as u32;
    if !frac.is_empty() {
        v += number(frac)? * 10u32.pow(5 - frac.len() as u32);
    }
    Ok(if s.starts_with('-') {
        -(v as i32)
    } else {
        v as i32
    })
}
fn duration(s: &str) -> Result<u32> {
    let mut prev = 86401;
    let mut total = 0;
    for word in s.split_ascii_whitespace() {
        let scale = match word.as_bytes().last() {
            Some(b'h') => 3600,
            Some(b'm') => 60,
            Some(b's') => 1,
            _ => return Err(TIME),
        };
        let n = number(&word[..word.len() - 1])?;
        if scale >= prev || n > (10800 - total) / scale {
            return Err(TIME);
        }
        total += n * scale;
        prev = scale;
    }
    if total == 0 {
        return Err(TIME);
    }
    Ok(total)
}
impl Reader {
    fn movement(&mut self, tail: &str, w: &mut Buffer) -> Result<()> {
        let mut dest = self.axis;
        let mut seen = 0;
        if self.target == 0 {
            return Err(LAYER);
        }
        for arg in tail.split_ascii_whitespace() {
            let i = b"XYZEF"
                .iter()
                .position(|a| *a == arg.as_bytes()[0])
                .ok_or(SYNTAX)?;
            if seen & (1 << i) != 0 {
                return Err(SYNTAX);
            }
            seen |= 1 << i;
            let v = mm(&arg[1..])?;
            if i == 4 {
                self.feed = v / U;
            } else {
                dest[i] = v;
            }
        }
        if !(60..=12000).contains(&self.feed) || seen == 0 {
            return Err(SYNTAX);
        }
        if seen & 15 == 0 {
            return Ok(());
        }
        let [x, y, z, e] = dest;
        let [px, py, pz, pe] = self.axis;
        if seen & 3 != 0 {
            if !(0..=75 * U).contains(&x) { return Err(X_BOUNDS); }
            if !(0..=80 * U).contains(&y) { return Err(Y_BOUNDS); }
            self.xy = 1;
        }
        if !(U / 5..=80 * U + 40000).contains(&z)
            || z > (self.target + 40000).max(5 * U)
            || (z < self.target && !(z == pz && x == px && y == py && e <= pe))
            || (self.xy == 0 && z < 5 * U)
        {
            return Err(BOUNDS);
        }
        let travel = (x - px).abs().max((y - py).abs());
        if !(-U..=1000 * U).contains(&e) { return Err(FLOW); }
        // Orca can round adjacent wall vertices to identical XY. Keep this
        // difference relative to the last emitted E, never a running sum.
        if seen & 15 == 11 && travel == 0 && z == pz && z == self.target
            && self.retracted == 0 && self.complete_layer != 0 && (1..=10).contains(&(e-pe)) {
            self.vertex_e = e-pe;
            return Ok(());
        }
        // No stationary extrusion was sent. Preserve the slicer's exact
        // retract distance from that skipped vertex, even before G92 E0.
        // Rejoin absolute E on the next actual deposition. Pure XYZ moves
        // leave both E origins alone.
        if self.vertex_e != 0 && seen & 8 != 0 {
            if travel > 0 && e > pe + self.vertex_e {
                self.vertex_e = 0;
            } else {
                dest[3] -= self.vertex_e;
            }
        }
        let de = dest[3] - pe;
        if !(-U..=1000 * U).contains(&dest[3]) || de.abs() > 4 * U || (travel == 0 && de.abs() > U) {
            return Err(FLOW);
        }
        // G92 changes the logical E origin only. It must never restore an
        // allowance for repeated stationary extrusions or retractions.
        if travel == 0 && de != 0 {
            if z != pz {
                return Err(FLOW);
            }
            self.retracted -= de;
            if !(0..=U).contains(&self.retracted) {
                return Err(FLOW);
            }
        }
        if travel > 0 && de < 0 {
            return Err(FLOW);
        }
        if de > 0 && travel > 0 {
            if self.retracted != 0 || z != self.target || pz != z || de > travel / 6 + 1000 {
                return Err(FLOW);
            }
            if self.mapped!=0 && (!self.grid.inside(x,y) || !self.grid.inside(px,py)) {
                self.edges=1;
            }
            self.complete_layer = 1;
            self.deposit = z;
        }
        if de > 0 && (self.xy == 0 || z != self.target) {
            return Err(FLOW);
        }
        if dest == self.axis {
            return Ok(());
        }
        let mut feed = self.feed.min(if de > 0 { 2400 } else { 3000 });
        if z != pz {
            let dz = (z - pz).abs() as i64;
            feed = feed.min((300_i64 * (travel as i64).max(dz) / dz) as i32);
        }
        if travel == 0 && de != 0 {
            feed = feed.min(1200);
        }
        if de > 0 && travel > 0 {
            feed = feed.min((150_i64 * travel as i64 / de as i64) as i32);
        }
        // Bound nominal segment time at 50% XY tune. Compare squared
        // distances in fixed point so long diagonals are treated correctly.
        let path2 = ((x - px) as i64).pow(2) + ((y - py) as i64).pow(2) + ((z - pz) as i64).pow(2);
        let slow = if seen & 4 == 0 && seen & 3 != 0 {
            feed / 2
        } else {
            feed
        };
        let distance = 14_i64 * slow as i64 * U as i64 / 60;
        if feed < 2 {
            return Err(FLOW);
        }
        let mut parts = if self.mapped!=0 {self.grid.parts(self.axis,dest)} else {1};
        if path2 > distance * distance {
            // Only split validated, constant-Z XY deposition. Original limits on
            // flow, retraction, whole-move E and coordinates apply before this.
            // Allow for rounding to five decimals on each axis.
            if travel == 0 || de <= 0 || seen & 4 != 0 {
                return Err(SEGMENT);
            }
            let count = (2..=16).find(|&n| {
                let span = (distance - 2) * n as i64;
                path2 <= span * span
            }).ok_or(SEGMENT)?;
            parts=parts.max(count);
        }
        if parts>1 || (self.mapped!=0 && travel>0 && !self.grid.flat()) {
            if parts>16 || (de>0 && de < parts) {
                return Err(SEGMENT);
            }
            self.split_end = dest;
            self.split_left = parts;
            self.split_seen = seen;
            self.split_feed = feed;
            return self.split_move(w);
        }
        self.emit_move(dest, seen, feed, w)
    }
    fn split_move(&mut self, w: &mut Buffer) -> Result<()> {
        // Divide the remaining displacement, not the absolute coordinate.
        // The last part absorbs fixed-point residue and ends exactly at Orca's X/Y/E.
        let mut dest = self.axis;
        for (v, end) in dest.iter_mut().zip(self.split_end) {
            *v += (end - *v) / self.split_left;
        }
        if self.mapped!=0 {
            if let Some(cut)=self.grid.knot(self.axis,dest) {
                // Retain the original logical endpoint and remaining
                // divisions. The next call starts exactly at the knot.
                return self.emit_move(cut,self.split_seen,self.split_feed,w);
            }
        }
        self.split_left -= 1;
        self.emit_move(dest, self.split_seen, self.split_feed, w)
    }
    fn emit_move(&mut self, dest: [i32; 4], seen: u32, feed: i32, w: &mut Buffer) -> Result<()> {
        if dest[3] > self.axis[3] && dest[..2] != self.axis[..2] {
            let de = (dest[3] - self.axis[3]) as u32;
            self.stats.filament = self.stats.filament.checked_add(de).ok_or(FLOW)?;
        }
        // Store the logical position separately from the corrected controller endpoint.
        self.planar=((seen&3)!=0 && seen&4==0) as u32;
        let mut physical=dest;
        let mut seen=seen;
        let mut feed=feed;
        if self.mapped!=0 && seen&7!=0 {
            let z=self.grid.corrected(dest);
            let prev=self.grid.corrected(self.axis);
            // The slicer floor was checked on logical Z in movement(). A low
            // plate point may require a machine Z below that floor. Never
            // command the endstop, clip a correction, or relax the input check.
            if !(plate::STEP..=MAX_PHYSICAL).contains(&z){return Err(BOUNDS)}
            // Larger measurements are valid data. A pure Z move must
            // still travel in the commanded direction after compensation.
            if dest[..2]==self.axis[..2] && dest[2]!=self.axis[2] &&
                (z-prev).signum()!=(dest[2]-self.axis[2]).signum(){return Err(BOUNDS)}
            if z!=prev {seen|=4;}
            physical[2]=z;
            let dz=(z-prev).abs() as i64;
            let dx=(dest[0]-self.axis[0]).abs() as i64;
            let dy=(dest[1]-self.axis[1]).abs() as i64;
            if dz!=0 {
                feed=feed.min((300*dx.max(dy).max(dz)/dz) as i32);
                let slow=if self.planar!=0 {feed/2} else {feed};
                let max=14_i64*slow as i64*U as i64/60;
                if dx*dx+dy*dy+dz*dz>max*max{return Err(SEGMENT)}
            }
        }
        // Render absolute positions with an explicit integer feed for tune.
        // A numeric token never enters the UART as unparsed file text.
        w.write_str("G1").map_err(|_| SIZE)?;
        for (i, v) in physical.iter().enumerate() {
            if seen & (1 << i) == 0 {
                continue;
            }
            let u = v.abs();
            write!(
                w,
                " {}{}{}",
                b"XYZE"[i] as char,
                if *v < 0 { "-" } else { "" },
                u / U
            )
            .map_err(|_| SIZE)?;
            if u % U != 0 {
                write!(w, ".{:05}", u % U).map_err(|_| SIZE)?;
            }
        }
        write!(w, " F{}", feed).map_err(|_| SIZE)?;
        self.axis = dest;
        self.last_reset = 0;
        Ok(())
    }
    fn parse(&mut self, s: &str, w: &mut Buffer) -> Result<()> {
        let s = s.trim_ascii();
        if s.is_empty() {
            return Ok(());
        }
        if s.starts_with(';') {
            if let Some(total) = s.strip_prefix("; total layer number: ") {
                if self.stage != 0 || self.declared != 0 {
                    return Err(LAYER);
                }
                self.declared = number(total)?;
                if !(1..=MAX_LAYER).contains(&self.declared) {
                    return Err(LAYER);
                }
            } else if s == "; EXECUTABLE_BLOCK_START" {
                if self.stage != 0 || self.declared == 0 {
                    return Err(PROFILE);
                }
                self.stage = 1;
            } else if s == "; ALPHA_LINK_PLA_V1" {
                if self.stage != 1 {
                    return Err(PROFILE);
                }
                self.stage = 2;
            } else if s == ";LAYER_CHANGE" {
                if self.stage != 3
                    || (self.stats.layers != 0 && self.complete_layer == 0)
                    || self.stats.layers >= self.declared
                {
                    return Err(LAYER);
                }
                self.stats.layers += 1;
                self.complete_layer = 0;
                self.target = 0;
            } else if let Some(z) = s.strip_prefix(";Z:") {
                if self.stage != 3 || self.target != 0 || self.stats.layers == 0 {
                    return Err(LAYER);
                }
                self.target = mm(z)?;
                // Rafts and adaptive layers need not share the first layer's pitch.
                // A marker alone cannot authorize extrusion at a different Z.
                let dz = self.target - self.deposit;
                if !(U / 20..=2 * U / 5).contains(&dz) || self.target > 80 * U {
                    return Err(LAYER);
                }
                if self.stats.layers == 1 {
                    self.stats.first_step = dz as u32;
                }
                self.stats.last_step = dz as u32;
                self.stats.max_z = self.target as u32;
            } else if s == "; ALPHA_LINK_END_V1" {
                if self.stage != 5 {
                    return Err(ORDER);
                }
                self.stage = 6;
                // Clear even the highest corrected part of the final layer.
                // The integer finish command is in physical machine space.
                let offset=if self.mapped!=0 {self.grid.max_offset()}else{0};
                let lift = (self.axis[2] + offset + U - 1) / U + 5;
                if !(6..=90).contains(&lift) {
                    return Err(BOUNDS);
                }
                self.stats.finish_z = lift as u32;
                write!(w, "G1 Z{} F300", lift).map_err(|_| SIZE)?;
            } else if s == "; EXECUTABLE_BLOCK_END" {
                if self.stage != 7 {
                    return Err(INCOMPLETE);
                }
                self.stage = 8;
                w.write_str("M400").map_err(|_| SIZE)?;
            } else if let Some(t) = s.strip_prefix("; estimated printing time (normal mode) = ") {
                if self.stage != 8 || self.stats.seconds != 0 {
                    return Err(TIME);
                }
                self.stats.seconds = duration(t)?;
            }
            return Ok(());
        }
        let s = s.split(';').next().unwrap_or("").trim_ascii_end();
        if let Some(progress) = s.strip_prefix("M73 P") {
            if !matches!(self.stage, 1..=3 | 6) {
                return Err(PROGRESS);
            }
            let (p, r) = progress.split_once(" R").ok_or(PROGRESS)?;
            let p = number(p)?;
            let r = number(r)?;
            if p < self.percent
                || p > 100
                || r > 180
                || (self.stats.markers == 0 && p != 0)
                || (p == 100 && (r != 0 || self.stage != 6))
                || (self.stage == 6 && p != 100)
            {
                return Err(PROGRESS);
            }
            self.percent = p;
            self.stats.markers += 1;
            if p == 100 {
                self.stage = 7;
            }
            write!(w, "M73 P{} R{}", p, r).map_err(|_| SIZE)?;
            return Ok(());
        }
        if s.starts_with('M')
            && ["M104", "M109", "M140", "M190", "M141", "M191"]
                .iter()
                .any(|p| s.starts_with(p))
            && !(self.stage == 2 && s == START[self.start as usize]
                || self.stage == 4 && s == "M104 S0")
        {
            return Err(TEMPERATURE);
        }
        match self.stage {
            0 | 1 => return Err(PROFILE),
            2 => {
                if s != START[self.start as usize] {
                    return Err(ORDER);
                }
                self.start += 1;
                if self.start == START.len() as u32 {
                    self.stage = 3;
                    self.axis = [80 * U, 80 * U, 5 * U, 0];
                    self.feed = 300;
                }
                if self.mapped!=0 && s=="G1 Z5 F300" {
                    // G28 remains native. Establish the mapped height at
                    // home before the first XY move, even on a flat map.
                    let z=self.grid.corrected([80*U,80*U,5*U,0]);
                    if !(plate::STEP..=MAX_PHYSICAL).contains(&z){return Err(BOUNDS)}
                    if z%U==0 {write!(w,"G1 Z{} F300",z/U).map_err(|_| SIZE)?;}
                    else {write!(w,"G1 Z{}.{:05} F300",z/U,z%U).map_err(|_| SIZE)?;}
                    return Ok(());
                }
                if s == "M140 S0" {
                    return Ok(());
                } // suppress Orca bed heating, no bed UART
            }
            3 => match s {
                // Single part fan. Emit canonical commands, never raw slicer text.
                "M107" => return w.write_str("M106 S0").map_err(|_| SIZE),
                "M106" => {
                    self.stats.fan_requested = 1;
                    return w.write_str("M106 S255").map_err(|_| SIZE);
                }
                _ if s.starts_with("M106 S") => {
                    let pwm = number(&s[6..])?;
                    if pwm > 255 { return Err(SYNTAX); }
                    if pwm != 0 { self.stats.fan_requested = 1; }
                    return write!(w,"M106 S{}",pwm).map_err(|_| SIZE);
                }
                "G21" | "G90" | "M82" if self.stats.layers == 0 => {}
                "G92 E0" => {
                    self.axis[3] = 0;
                    self.vertex_e = 0;
                    self.last_reset = 1;
                }
                "M400" => {
                    if self.complete_layer == 0
                        || self.stats.layers != self.declared
                        || self.last_reset == 0
                        || self.axis[2] < self.deposit
                    {
                        return Err(INCOMPLETE);
                    }
                    self.stage = 4;
                }
                _ => return self.movement(s.strip_prefix("G1 ").ok_or(SYNTAX)?, w),
            },
            4 if s == "M104 S0" => self.stage = 5,
            _ => return Err(ORDER),
        }
        w.write_str(s).map_err(|_| SIZE)
    }

    fn line(&mut self, out: &mut [u8]) -> Result<usize> {
        self.stats.line += 1;
        let used = self.used as usize;
        self.used = 0;
        self.comment = 0;
        let buf = self.buf;
        let line = str::from_utf8(&buf[..used]).map_err(|_| SYNTAX)?;
        let mut w = Buffer { dst: out, len: 0 };
        self.parse(line, &mut w)?;
        if w.len != 0 && !w.dst.starts_with(b"M73 ") && !w.dst.starts_with(b"M109 ") {
            self.stats.commands += 1;
        }
        Ok(w.len)
    }
    fn read(&mut self, data: &[u8], out: &mut [u8]) -> Result<(usize, usize)> {
        if self.split_left > 0 {
            let mut w = Buffer { dst: out, len: 0 };
            self.split_move(&mut w)?;
            self.stats.commands += 1;
            return Ok((0, w.len));
        }
        for (i, &b) in data.iter().enumerate() {
            self.stats.bytes += 1;
            if self.cr != 0 && b != b'\n' {
                return Err(SYNTAX);
            }
            self.cr = (b == b'\r') as u32;
            match b {
                b'\r' => continue,
                b'\n' => {
                    let len = self.line(out)?;
                    if len > 0 {
                        return Ok((i + 1, len));
                    }
                }
                0..=8 | 11..=31 | 127 => return Err(SYNTAX),
                _ => {
                    if b == b';' {
                        self.comment = 1
                    }
                    if self.comment == 1 && (self.used as usize == self.buf.len() || b >= 128) {
                        self.comment = 2;
                    }
                    if self.comment == 2 {
                        continue;
                    }
                    if b >= 128 || self.used as usize == self.buf.len() {
                        return Err(SYNTAX);
                    }
                    self.buf[self.used as usize] = b;
                    self.used += 1;
                }
            }
        }
        Ok((data.len(), 0))
    }
}
// C zeroes the opaque reader. A split continuation emits one command
// without consuming input. Each source move has at most 15 continuations.
// An empty chunk checks EOF. Valid files end after the required trailer.
#[no_mangle]
pub unsafe extern "C" fn alpha_pla(
    ctx: &mut Reader,
    data: *const u8,
    len: usize,
    stats: &mut Stats,
    command: &mut [u8; 84],
) -> usize {
    command[0] = 0;
    let read = if len == 0 {
        if ctx.split_left != 0 || ctx.used != 0 || ctx.cr != 0 || ctx.stage != 8 || ctx.stats.seconds == 0 {
            Err(INCOMPLETE)
        } else {
            Ok((0, 0))
        }
    } else {
        ctx.read(slice::from_raw_parts(data, len), &mut command[..83])
    };
    let consumed = match read {
        Ok((n, size)) => {
            command[size] = 0;
            n
        }
        Err(reason) => {
            ctx.stats.error = reason;
            0
        }
    };
    *stats = ctx.stats;
    if stats.error != 0 && (ctx.used != 0 || len == 0) {
        stats.line += 1;
    }
    consumed
}

#[cfg(test)]
#[path = "pla_tests.rs"]
mod tests;

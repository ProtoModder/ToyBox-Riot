#[cfg(test)]
#[path = "live_tests.rs"]
mod tests;
// Bounded Moonraker subset. HTTP and WebSocket share the same object projector.
// No allocator, expression evaluator or raw G-code transport.
use super::{valid_name, Buffer, Snapshot};
use core::{
    fmt::{self, Write},
    slice, str,
};

pub(super) const PRINTER: u32 = 11;
pub(super) const OBJECTS: u32 = 12;
pub(super) const QUERY: u32 = 13;
pub(super) const TUNE: u32 = 14;
pub(super) const ADJUST: u32 = 15;
pub(super) const PAUSE: u32 = 16;
pub(super) const RESUME: u32 = 17;
pub(super) const CANCEL: u32 = 18;
pub(super) const THUMB: u32 = 19;
pub(super) const PLAN_META: u32 = 20;
const WS: u32 = 21;
const NOTIFY: u32 = 22;
pub(super) static THUMBNAIL: &[u8] = include_bytes!("review.png");

#[repr(C)]
pub struct Live {
    boot: u32,
    seq: u32,
    revision: u32,
    layer: u32,
    layers: u32,
    bytes: u32,
    size: u32,
    enabled: u32,
    speed: u32,
    nozzle: u32,
    rule: u32,
    after: u32,
    applied_speed: u32,
    applied_nozzle: u32,
    total_seconds: u32,
    filament: u32,
    filename: [u8; 192],
    z_want:i32, z_applied:i32, z_low:i32, z_high:i32, z_saved:i32, z_ready:i32,
    mesh_profile:u32, mesh_trim:i32,
}

const FIELDS: [(&str, &[&str]); 6] = [
    (
        "print_stats",
        &[
            "filename",
            "state",
            "print_duration",
            "total_duration",
            "info",
            "message",
            "filament_used",
        ],
    ),
    (
        "virtual_sdcard",
        &[
            "file_path",
            "progress",
            "is_active",
            "file_position",
            "file_size",
        ],
    ),
    ("extruder", &["temperature", "target"]),
    ("pause_resume", &["is_paused"]),
    ("gcode_move", &["speed_factor"]),
    (
        "alpha_tune",
        &[
            "session",
            "available",
            "speed",
            "nozzle",
            "rule",
            "after",
            "applied_speed",
            "applied_nozzle",
            "layer",
            "layers",
            "filename",
            "phase",
            "can_pause",
            "can_resume",
            "can_cancel",
            "remaining",
            "z_ready", "z_want", "z_applied", "z_low", "z_high", "z_saved", "mesh_profile", "mesh_trim",
        ],
    ),
];
#[repr(C)]
#[derive(Clone, Copy, Default, Debug, PartialEq)]
pub struct Selection {
    masks: [u32; 6],
}
type Check<T> = Result<T, ()>;
impl Selection {
    fn add(&mut self, k: &str) -> Check<usize> {
        let i = FIELDS.iter().position(|x| x.0 == k).ok_or(())?;
        if self.masks[i] != 0 {
            return Err(());
        }
        Ok(i)
    }
    fn field(&mut self, i: usize, key: &str) -> Check<()> {
        let bit = 1u32 << FIELDS[i].1.iter().position(|v| *v == key).ok_or(())?;
        if self.masks[i] & bit != 0 {
            return Err(());
        }
        self.masks[i] |= bit;
        Ok(())
    }
    fn query(uri: &str) -> Check<Self> {
        let mut sel = Self::default();
        if !uri.contains('?') {
            sel.masks = [u32::MAX; 6];
            return Ok(sel);
        }
        let query = uri.split_once('?').ok_or(())?.1;
        for segment in query.split('&') {
            let (key, fields) = segment.split_once('=').unwrap_or((segment, ""));
            let i = sel.add(key)?;
            if fields.is_empty() {
                sel.masks[i] = u32::MAX
            } else {
                for k in fields.split(',') {
                    sel.field(i, k)?
                }
            }
        }
        Ok(sel)
    }
}

// Fixed grammar for field selection, numeric tune values and JSON-RPC.
// Only unescaped ASCII member names are part of this protocol.
struct Parser<'a>(&'a str);
impl<'a> Parser<'a> {
    fn skip(&mut self) {
        self.0 = self.0.trim_start_matches([' ', '\n', '\r', '\t']);
    }
    fn eat(&mut self, x: &str) -> bool {
        self.skip();
        if let Some(rest) = self.0.strip_prefix(x) {
            self.0 = rest;
            true
        } else {
            false
        }
    }
    fn need(&mut self, x: &str) -> Check<()> {
        if self.eat(x) {
            Ok(())
        } else {
            Err(())
        }
    }
    fn finish(&mut self) -> Check<()> {
        self.skip();
        if self.0.is_empty() {
            Ok(())
        } else {
            Err(())
        }
    }
    fn word(&mut self) -> Check<&'a str> {
        self.need("\"")?;
        let (w, rest) = self.0.split_once('"').ok_or(())?;
        if w.is_empty()
            || !w
                .bytes()
                .all(|b| b.is_ascii_alphanumeric() || b"._".contains(&b))
        {
            return Err(());
        }
        self.0 = rest;
        Ok(w)
    }
    fn number(&mut self) -> Check<u32> {
        self.skip();
        let n = self.0.bytes().take_while(u8::is_ascii_digit).count();
        let (num, rest) = self.0.split_at(n);
        if n > 1 && num.starts_with('0') {
            return Err(());
        }
        self.0 = rest;
        num.parse().map_err(|_| ())
    }
    fn object(&mut self, mut field: impl FnMut(&mut Self, &str) -> Check<()>) -> Check<()> {
        self.need("{")?;
        if self.eat("}") {
            return Ok(());
        }
        loop {
            let k = self.word()?;
            self.need(":")?;
            field(self, k)?;
            if self.eat("}") {
                return Ok(());
            }
            self.need(",")?;
        }
    }
    fn params(&mut self) -> Check<Selection> {
        let mut sel = Selection::default();
        let mut seen = false;
        self.object(|p, k| {
            if k != "objects" || seen {
                return Err(());
            }
            seen = true;
            p.object(|p, obj| {
                let i = sel.add(obj)?;
                if p.eat("null") {
                    sel.masks[i] = u32::MAX;
                    return Ok(());
                }
                p.need("[")?;
                loop {
                    sel.field(i, p.word()?)?;
                    if p.eat("]") {
                        break;
                    }
                    p.need(",")?;
                }
                Ok(())
            })
        })?;
        if !seen {
            return Err(());
        }
        Ok(sel)
    }
    fn rpc(&mut self) -> Check<(u32, bool, Selection)> {
        let (mut ver, mut id, mut method, mut params) = (false, None, None, None);
        self.object(|p, k| {
            match k {
                "id" if id.is_none() => id = Some(p.number()?),
                "jsonrpc" if !ver => {
                    p.need("\"2.0\"")?;
                    ver = true;
                }
                "method" if method.is_none() => method = Some(p.word()?),
                "params" if params.is_none() => params = Some(p.params()?),
                _ => return Err(()),
            }
            Ok(())
        })?;
        self.finish()?;
        if !ver {
            return Err(());
        }
        let sub = match method {
            Some("printer.objects.subscribe") => true,
            Some("printer.objects.query") => false,
            _ => return Err(()),
        };
        Ok((id.ok_or(())?, sub, params.ok_or(())?))
    }
    fn tune(&mut self, layer: u32, layers: u32) -> Check<[u16; 4]> {
        let mut values = [None; 4];
        self.object(|p, k| {
            let i = ["speed", "nozzle", "after", "rule"]
                .iter()
                .position(|n| *n == k)
                .ok_or(())?;
            if values[i].is_some() {
                return Err(());
            }
            values[i] = Some(p.number()?);
            Ok(())
        })?;
        self.finish()?;
        let [Some(speed), Some(nozzle), Some(after), Some(rule)] = values else {
            return Err(());
        };
        if !(50..=100).contains(&speed)
            || speed % 5 != 0
            || !(205..=210).contains(&nozzle)
            || !(rule == 0 && after == 0
                || (1..=3).contains(&rule) && after >= layer.max(1) && after < layers && layers <= 1600)
        {
            return Err(());
        }
        Ok([speed as u16, nozzle as u16, after as u16, rule as u16])
    }
}
fn phase(s: &Snapshot) -> &'static str {
    if s.job_kind != 2 {
        return "idle";
    }
    [
        "idle",
        "starting",
        "homing",
        "heating",
        "running",
        "pausing",
        "paused",
        "resuming",
        "stopping",
        "cancelled",
        "complete",
        "error",
    ]
    .get(s.job_phase as usize)
    .copied()
    .unwrap_or("error")
}
fn sample(s: &Snapshot) -> bool {
    matches!(s.monitor, 1 | 4)
}
fn active(s: &Snapshot) -> bool {
    s.job_kind == 2 && (1..=8).contains(&s.job_phase)
}
impl Live {
    fn writable(&self, s: &Snapshot) -> bool {
        active(s)
            && self.enabled == 1
            && sample(s)
            && s.target > 0
            && (19300..22000).contains(&s.temp)
            && s.reason == 0
            && s.first_fault == 0
    }
    fn file(&self) -> &str {
        let n = self.filename.iter().position(|v| *v == 0).unwrap_or(0);
        str::from_utf8(&self.filename[..n])
            .ok()
            .filter(|v| valid_name(v))
            .unwrap_or("")
    }
    pub(super) fn matches(&self, tag: &str) -> bool {
        let mut chunks = tag.split('.');
        [self.boot, self.seq, self.revision]
            .iter()
            .all(|v| chunks.next().and_then(|k| k.parse::<u32>().ok()) == Some(*v))
            && chunks.next().is_none()
    }
    fn field(&self, w: &mut Buffer<'_>, s: &Snapshot, obj: usize, f: usize) -> fmt::Result {
        let local = s.job_kind == 2;
        let filename = if local { self.file() } else { "" };
        let state = match phase(s) {
            "idle" => "standby",
            "paused" => "paused",
            "cancelled" => "cancelled",
            "complete" => "complete",
            "error" => "error",
            _ => "printing",
        };
        let run = self.writable(s) && s.job_phase == 4;
        match (obj, f) {
            (0, 0) | (5, 10) => write!(w, "\"{}\"", filename),
            (0, 1) => write!(w, "\"{}\"", state),
            (0, 2) => write!(w, "{}", if local { s.elapsed } else { 0 }),
            (0, 3) if local => write!(w, "{}", self.total_seconds),
            (0, 3) => w.write_str("0"),
            (0, 4) if local && self.layers > 0 => {
                write!(w, "{{\"total_layer\":{},\"current_layer\":", self.layers)?;
                if self.layer == 0 {
                    w.write_str("null}")
                } else {
                    write!(w, "{}}}", self.layer)
                }
            }
            (0, 4) => w.write_str("{\"total_layer\":null,\"current_layer\":null}"),
            (0, 5) if local && s.reason != 0 => write!(w, "\"Alpha fault {}\"", s.reason),
            (0, 5) => w.write_str("\"\""),
            (0, 6) if local && self.filament != u32::MAX =>
                write!(w,"{}.{:05}",self.filament/100000,self.filament%100000),
            (1, 0) if !filename.is_empty() => write!(w, "\"{}\"", filename),
            (1, 1) => write!(
                w,
                "{}.{:02}",
                if local { s.progress / 100 } else { 0 },
                if local { s.progress % 100 } else { 0 }
            ),
            (1, 2) => write!(w, "{}", active(s) && !matches!(s.job_phase, 6 | 8)),
            (1, 3) => write!(w, "{}", if local { self.bytes } else { 0 }),
            (1, 4) => write!(w, "{}", if local { self.size } else { 0 }),
            (2, _) if sample(s) => {
                let n = if f == 0 { s.temp } else { s.target };
                write!(
                    w,
                    "{}{}.{:02}",
                    if n < 0 { "-" } else { "" },
                    n.unsigned_abs() / 100,
                    n.unsigned_abs() % 100
                )
            }
            (3, 0) => write!(w, "{}", active(s) && s.job_phase == 6),
            (4, 0) if active(s) => write!(
                w,
                "{}.{:02}",
                self.applied_speed / 100,
                self.applied_speed % 100
            ),
            (5, 0) => write!(w, "\"{}.{}.{}\"", self.boot, self.seq, self.revision),
            (5, 1) | (5, 12) => write!(w, "{}", run),
            (5, 2..=9) if local => write!(
                w,
                "{}",
                [
                    self.speed,
                    self.nozzle,
                    self.rule,
                    self.after,
                    self.applied_speed,
                    self.applied_nozzle,
                    self.layer,
                    self.layers
                ][f - 2]
            ),
            (5, 11) => write!(w, "\"{}\"", phase(s)),
            (5, 13) => write!(w, "{}", self.writable(s) && s.job_phase == 6),
            (5, 14) => write!(w, "{}", active(s) && s.job_phase < 8),
            (5, 16) => write!(w,"{}",run && self.z_ready==1),
            (5, 17..=21) if local => write!(w,"{}",
                [self.z_want,self.z_applied,self.z_low,self.z_high,self.z_saved][f-17]),
            (5, 22) => write!(w,"{}",self.mesh_profile),
            (5, 23) => write!(w,"{}",self.mesh_trim),
            (5, 15) if local && s.remaining != u32::MAX => write!(w, "{}", s.remaining),
            _ => w.write_str("null"),
        }
    }
    fn project(
        &self,
        w: &mut Buffer<'_>,
        s: &Snapshot,
        sel: &Selection,
        flat: bool,
    ) -> fmt::Result {
        if !flat {
            w.write_str("{")?;
        }
        let mut any = false;
        for (i, (name, fields)) in FIELDS.iter().enumerate() {
            if sel.masks[i] == 0 {
                continue;
            }
            if any {
                w.write_str(",")?
            }
            any = true;
            if !flat {
                write!(w, "\"{}\":", name)?;
            }
            w.write_str("{")?;
            let mut comma = false;
            for (j, key) in fields.iter().enumerate() {
                if sel.masks[i] & (1 << j) == 0 {
                    continue;
                }
                if comma {
                    w.write_str(",")?
                }
                comma = true;
                write!(w, "\"{}\":", key)?;
                self.field(w, s, i, j)?;
            }
            w.write_str("}")?;
        }
        if !flat {
            w.write_str("}")?;
        }
        Ok(())
    }
}
fn serve(
    w: &mut Buffer<'_>,
    s: &Snapshot,
    l: &Live,
    op: u32,
    uri: &str,
    body: &str,
    tag: &str,
    sub: &mut Selection,
    out: &mut [u16; 4],
    z_delta: &mut i32,
) -> Result<(), u32> {
    // Keep writes out of the WebSocket handler and bind HTTP mutations to
    // the observed boot, job and edit revision. Never replay a stale action.
    if (ADJUST..=CANCEL).contains(&op) {
        if !l.matches(tag) || !active(s) || s.job_phase >= 8 {
            return Err(409);
        }
        if op != CANCEL && (!l.writable(s) || s.job_phase != if op == RESUME { 6 } else { 4 }) {
            return Err(409);
        }
        if op == ADJUST {
            // One signed incremental edit per boot, job and revision.
            // Whitelist exact integer steps. This path cannot carry UART text.
            if let Some(v)=body.strip_prefix("{\"z_delta\":").and_then(|v|v.strip_suffix('}')) {
                let delta=match v {"-10"=>-10,"-5"=>-5,"-1"=>-1,"1"=>1,"5"=>5,"10"=>10,_=>return Err(422)};
                if l.z_ready!=1 || l.z_want!=l.z_applied{return Err(409)}
                let target=l.z_applied.checked_add(delta).ok_or(422u32)?;
                if !(l.z_low..=l.z_high).contains(&target){return Err(422)}
                *z_delta=delta;
            } else {
                *out = Parser(body).tune(l.layer, l.layers).map_err(|_| 422u32)?
            }
        } else if !matches!(body, "" | "{}") {
            return Err(400);
        }
        return w.write_str(r#"{"result":"ok"}"#).map_err(|_| 502);
    }
    let mut saved = None;
    let mut id = None;
    let sel = match op {
        WS => {
            let (request_id, subscribe, selection) = Parser(body).rpc().map_err(|_| 400u32)?;
            id = Some(request_id);
            if subscribe {
                saved = Some(selection)
            }
            selection
        }
        NOTIFY => *sub,
        QUERY if body.is_empty() => Selection::query(uri).map_err(|_| 400u32)?,
        QUERY => {
            let mut parser = Parser(body);
            let q = parser.params().map_err(|_| 400u32)?;
            parser.finish().map_err(|_| 400u32)?;
            q
        }
        TUNE => Selection {
            masks: [0, 0, 0, 0, 0, u32::MAX],
        },
        _ => Selection::default(),
    };
    (||->fmt::Result{
        let t=s.uptime_ms;
        if op==NOTIFY{
            w.write_str(r#"{"jsonrpc":"2.0","method":"notify_status_update","params":["#)?;
            l.project(w,s,&sel,false)?;
            return write!(w,",{}.{:03}]}}",t/1000,t%1000)
        }
        if let Some(id)=id{write!(w,"{{\"jsonrpc\":\"2.0\",\"id\":{},\"result\":",id)?}
        else{w.write_str("{\"result\":")?}
        match op{
            OBJECTS=>{
                w.write_str("{\"objects\":[")?;
                for (i,(k,_)) in FIELDS.iter().enumerate(){
                    if i>0{w.write_str(",")?}
                    write!(w,"\"{}\"",k)?;
                }
                w.write_str("]}")?
            }
            PRINTER=>write!(w,r#"{{"state":"{}","state_message":"Alpha Link factory adapter","hostname":"alpha-link","software_version":"0.9.21-p10","alpha_subset":true}}"#,if sample(s){"ready"}else{"error"})?,
            TUNE=>l.project(w,s,&sel,true)?,
            QUERY|WS=>{
                write!(w,"{{\"eventtime\":{}.{:03},\"status\":",t/1000,t%1000)?;
                l.project(w,s,&sel,false)?;w.write_str("}")?
            }
            _=>return Err(fmt::Error)
        }
        w.write_str("}")
    })().map_err(|_|502u32)?;
    if let Some(selection) = saved {
        *sub = selection
    }
    Ok(())
}

#[repr(C)]
pub struct Request {
    op: u32,
    uri: *const u8,
    uri_len: usize,
    body: *const u8,
    body_len: usize,
    tag: *const u8,
    tag_len: usize,
    out: [u16; 4],
    size: usize,
    z_delta:i32,
}
/// # Safety
/// Caller owns the disjoint structures and bounded buffers for this call.
#[no_mangle]
pub unsafe extern "C" fn alpha_live(
    req: &mut Request,
    s: &Snapshot,
    l: &Live,
    sub: &mut Selection,
    dst: *mut u8,
    cap: usize,
) -> u32 {
    req.size = 0;
    if cap > 4096 || dst.is_null() {
        return 502;
    }
    if req.uri_len > 256 || req.body_len > 768 || req.tag_len > 40 {
        return 400;
    }
    let text = |p: *const u8, n: usize| {
        if n == 0 {
            Some("")
        } else if p.is_null() {
            None
        } else {
            str::from_utf8(slice::from_raw_parts(p, n)).ok()
        }
    };
    let (Some(uri), Some(body), Some(tag)) = (
        text(req.uri, req.uri_len),
        text(req.body, req.body_len),
        text(req.tag, req.tag_len),
    ) else {
        return 400;
    };
    let mut w = Buffer {
        dst: slice::from_raw_parts_mut(dst, cap),
        len: 0,
    };
    req.z_delta=0;
    match serve(&mut w, s, l, req.op, uri, body, tag, sub, &mut req.out,&mut req.z_delta) {
        Ok(()) => {
            req.size = w.len;
            200
        }
        Err(code) => code,
    }
}
/// # Safety
/// len points to one writable size_t. Bytes live in firmware flash.
#[no_mangle]
pub unsafe extern "C" fn alpha_thumbnail(len: &mut usize) -> *const u8 {
    *len = THUMBNAIL.len();
    THUMBNAIL.as_ptr()
}

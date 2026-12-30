//! ESP-IDF owns HTTP, clocks and sockets. Rust owns dispatch, review policy,
//! backend state and the public JSON contract. No allocator or unwind runtime.
#![cfg_attr(not(test), no_std)]
use core::fmt::{self, Write};
use core::{slice, str};
#[cfg(not(test))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    extern "C" {
        fn abort() -> !;
    }
    unsafe { abort() }
}

const INFO: u32 = 1;
const STATUS: u32 = 2;
const ROOTS: u32 = 3;
const UPLOAD: u32 = 4;
const LIST: u32 = 5;
const METADATA: u32 = 6;
const DOWNLOAD: u32 = 7;
const REMOVE: u32 = 8;
const HOMING: u32 = 9;
const MACROS: u32 = 10;
const CONSOLE: u32 = 23;
const ACTION: u32 = 24;
mod commands;
mod journal;
mod pla;
mod live;
use live::{PRINTER,OBJECTS,QUERY,TUNE,ADJUST,PAUSE,RESUME,CANCEL,THUMB,PLAN_META};
const MACRO_BYTES: u32 = 400;
const PREFIX: &str = "/server/files/gcodes/";
const MAX_BODY: u32 = 128 * 1024 * 1024 + 65536;

#[repr(C)]
#[derive(Default, Copy, Clone)]
struct HeatCheck {
    checks: u32,
    sample: u32,
    at_ms: u32,
    age_us: u32,
    temp: i32,
    target: i32,
    drive: i32,
}

impl HeatCheck {
    fn render(&self, w: &mut Buffer<'_>) -> fmt::Result {
        write!(w, r#"{{"checks":{},"at_ms":{},"age_us":{},"reading":"#,
            self.checks, self.at_ms, self.age_us)?;
        if self.checks & (32 | 128) != 0 {
            w.write_str("null}")
        } else {
            write!(w, r#"{{"sample":{},"hotend_centi_c":{},"target_centi_c":{},"drive":{}}}}}"#,
                self.sample, self.temp, self.target, self.drive)
        }
    }
}

#[repr(C)]
#[derive(Default, Copy, Clone)]
pub struct Snapshot {
    uptime_ms: u32,
    age_ms: u32,
    store: u32,
    screen: u32,
    theme: u32,
    files: u32,
    adc: u32,
    heap: u32,
    low: u32,
    largest: u32,
    dma: u32,
    ui_stack: u32,
    link_stack: u32,
    http_stack: u32,
    upload_stack: u32,
    draw_us: u32,
    draw_max_us: u32,
    frames: u32,
    upload_busy: u32,
    source: u32,
    valid: u32,
    motion_age_ms: u32,
    baseline_heap: u32,
    baseline_largest: u32,
    baseline_dma: u32,
    connects: u32,
    sd: u32,
    free: u32,
    limit: u32,
    entries: u32,
    monitor: u32,
    temp: i32,
    target: i32,
    drive: i32,
    seconds: u32,
    samples: u32,
    monitor_stack: u32,
    job_phase: u32,
    job_kind: u32,
    progress: u32,
    elapsed: u32,
    remaining: u32,
    reason: u32,
    first_fault: u32,
    plan_line: u32,
    acked: u32,
    request_ms: u32,
    ack_ms: u32,
    attempted: u32,
    prior: HeatCheck,
    off: HeatCheck,
    rechecks: u32,
    initial: HeatCheck,
    intermediate: HeatCheck,
    motor_state: u32,
    motor_left: u32,
    websockets: u32,
    present_left: u32,
    check_error: u32,
    scan_layers: u32,
    scan_seconds: u32,
    file_seconds: u32,
    file_filament: u32,
    file_z: u32,
    file_first: u32,
    file_step: u32,
    file_fan: u32,
    pause_left: u32,
}
#[repr(C)]
pub struct Entry {
    size: u32,
    modified: u32,
    layers: u32,
    name: [u8; 192],
}
#[derive(Copy, Clone)]
enum Motion {
    None,
    Factory,
    Klipper,
}
trait Backend {
    fn motion(&self) -> Motion;
}
impl Backend for Snapshot {
    fn motion(&self) -> Motion {
        if self.valid != 1 || self.motion_age_ms >= 5_000 {
            return Motion::None;
        }
        match self.source {
            1 => Motion::Factory,
            2 => Motion::Klipper,
            _ => Motion::None,
        }
    }
}
impl Snapshot {
    fn online(&self) -> bool {
        self.age_ms < 20_000
    }
    fn storage(&self) -> bool {
        self.sd == 2 || (self.sd != 3 && self.online() && self.store == 1)
    }
}
fn valid_name(s: &str) -> bool {
    !s.starts_with('.')
        && !s.contains("..")
        && s.len() <= 191
        && s.bytes()
            .all(|b| b.is_ascii_alphanumeric() || b"._-".contains(&b))
        && (s.ends_with(".gcode") || s.ends_with(".gco") || s.ends_with(".g"))
}
fn route(post: bool, path: &str, auth: bool, length: u32) -> u32 {
    if !auth && (post || !matches!(path, "/server/info" | "/alpha/status")) {
        return 401;
    }
    if post {
        return match path {
            "/printer/objects/query" if (1..=768).contains(&length) => QUERY,
            "/printer/print/pause" if length<=2 => PAUSE,
            "/printer/print/resume" if length<=2 => RESUME,
            "/printer/print/cancel" if length<=2 => CANCEL,
            "/alpha/tune" if (1..=128).contains(&length) => ADJUST,
            "/alpha/console" if (1..=48).contains(&length) => CONSOLE,
            "/alpha/action" if (1..=48).contains(&length) => ACTION,
            "/alpha/macros" => match length {
                0 => 411,
                MACRO_BYTES => MACROS,
                _ => 400,
            },
            "/server/files/upload" => match length {
                0 => 411,
                1..=MAX_BODY => UPLOAD,
                _ => 413,
            },
            s if s.starts_with("/printer/")
                || s.starts_with("/machine/")
                || s.starts_with("/server/job_queue/") =>
            {
                403
            }
            _ => 404,
        };
    }
    if length != 0 {
        return 400;
    }
    match path {
        s if s.starts_with("/server/files/gcodes/.thumbs/") => {
            match s.strip_prefix("/server/files/gcodes/.thumbs/").and_then(|v|v.strip_suffix(".png")){
                Some(file) if valid_name(file)=>THUMB,
                _=>400,
            }
        }
        s if s.starts_with(PREFIX) => {
            if valid_name(&s[PREFIX.len()..]) {
                DOWNLOAD
            } else {
                400
            }
        }
        "/server/info" => INFO,
        "/alpha/status" => STATUS,
        "/alpha/homing" => HOMING,
        "/alpha/prints" => 25,
        "/alpha/plate" => 26,
        "/alpha/macros" => MACROS,
        "/server/files/roots" => ROOTS,
        "/server/files/list" | "/server/files/list?root=gcodes" => LIST,
        s if s.starts_with("/server/files/metadata?filename=") => {
            if valid_name(&s["/server/files/metadata?filename=".len()..]) {
                METADATA
            } else {
                400
            }
        }
        "/printer/info" => PRINTER,
        "/printer/objects/list" => OBJECTS,
        "/printer/objects/query" => QUERY,
        "/alpha/tune" => TUNE,
        s if s.starts_with("/printer/objects/query?") => QUERY,
        _ => 404,
    }
}
/// # Safety
/// URI points to len readable bytes throughout this call.
#[no_mangle]
pub unsafe extern "C" fn alpha_route(
    post: u32,
    uri: *const u8,
    len: usize,
    auth: u32,
    length: u32,
) -> u32 {
    if uri.is_null() || len > 256 {
        return 400;
    }
    match str::from_utf8(slice::from_raw_parts(uri, len)) {
        Ok(p) if post == 2 => {
            if auth != 1 {
                401
            } else if length == 0 && p.starts_with(PREFIX) && valid_name(&p[PREFIX.len()..]) {
                REMOVE
            } else {
                403
            }
        }
        Ok(p) => route(post != 0, p, auth == 1, length),
        Err(_) => 400,
    }
}

struct Buffer<'a> {
    dst: &'a mut [u8],
    len: usize,
}
impl Write for Buffer<'_> {
    fn write_str(&mut self, v: &str) -> fmt::Result {
        let end = self.len + v.len();
        self.dst
            .get_mut(self.len..end)
            .ok_or(fmt::Error)?
            .copy_from_slice(v.as_bytes());
        self.len = end;
        Ok(())
    }
}
fn render(w: &mut Buffer<'_>, op: u32, s: &Snapshot, file: Option<&Entry>) -> fmt::Result {
    let motion = s.motion();
    match op {
        INFO => {
            let connected = matches!(motion, Motion::Klipper);
            let state = if connected { "startup" } else { "disconnected" };
            let (component, dirs) = if s.storage() {
                ("\"file_manager\"", "\"gcodes\"")
            } else {
                ("", "")
            };
            write!(
                w,
                r#"{{"result":{{"klippy_connected":{},"klippy_state":"{}","components":[{}],"failed_components":[],"registered_directories":[{}],"warnings":["Upload only. Local start requires the touchscreen."],"websocket_count":{},"moonraker_version":"alpha-link-0.9.22-dev","missing_klippy_requirements":[],"api_version":[1,0,0],"api_version_string":"1.0.0","alpha_subset":true}}}}"#,
                connected, state, component, dirs, s.websockets.min(1)
            )
        }
        STATUS => {
            let backend = match motion {
                Motion::None => "none",
                Motion::Factory => "factory",
                Motion::Klipper => "klipper",
            };
            write!(
                w,
                r#"{{"result":{{"firmware":"0.9.22-dev","api":"rust","uptime_ms":{},"bridge_online":{},"link_age_ms":"#,
                s.uptime_ms,
                s.online()
            )?;
            if s.age_ms == u32::MAX {
                w.write_str("null")?;
            } else {
                write!(w, "{}", s.age_ms)?;
            }
            write!(
                w,
                r#","store":"{}","sd":{{"state":"{}","free":{},"upload_limit":{},"count":{},"slots":64}},"store_available":{},"upload_busy":{},"motion_source":"{}","mode":"review","printing_enabled":{},"screen":{},"theme":{},"files":{},"touch_adc":{},"#,
                if s.sd == 2 || s.sd == 3 {
                    "sd"
                } else {
                    "laptop"
                },
                match s.sd {
                    2 => "ready",
                    3 => "fault",
                    1 => "unavailable",
                    _ => "checking",
                },
                s.free,
                s.limit,
                s.entries,
                s.storage(),
                s.upload_busy != 0,
                backend,
                s.job_kind == 2 && (1..=8).contains(&s.job_phase),
                s.screen,
                s.theme,
                s.files,
                s.adc == 1
            )?;
            let phase = ["idle", "starting", "homing", "heating", "running", "pausing",
                "paused", "resuming", "stopping", "canceled", "complete", "error"]
                .get(s.job_phase as usize).copied().unwrap_or("error");
            let kind = match s.job_kind { 1 => "check", 2 => "print", 3 => "motors_off", 4 => "filament", 5 => "macro", 6 => "present", 7 => "jog", _ => "none" };
            write!(w, r#""job":{{"state":"{}","kind":"{}","percent":{},"elapsed":{},"remaining":"#,phase,kind,s.progress,s.elapsed)?;
            if s.remaining == u32::MAX || s.job_kind == 0 {w.write_str("null")?;}
            else {write!(w,"{}",s.remaining)?;}
            write!(w,r#","pause_left":{}}},"#,s.pause_left)?;
            write!(w, r#""present_seconds":{},"#, s.present_left)?;
            let motors = match s.motor_state {
                1 if s.motor_left > 0 && s.motor_left <= 300 => "countdown",
                1 | 2 => "waiting", 3 => "releasing", 4 => "released",
                5 => "unconfirmed", _ => "unknown",
            };
            write!(w, r#""motors":{{"state":"{}","remaining":"#, motors)?;
            if motors == "countdown" { write!(w, "{}", s.motor_left)?; }
            else { w.write_str("null")?; }
            w.write_str("},")?;
            write!(w, r#""job_diagnostics":{{"reason":{},"first_fault":{},"plan_line":{},"acked":{}}},"#,
                s.reason, s.first_fault, s.plan_line, s.acked)?;
            if s.job_kind==1 {
                write!(w,r#""file_check":{{"error":{},"line":{},"layers":{},"estimated_time":{}}},"#,
                    s.check_error,s.plan_line,s.scan_layers,s.scan_seconds)?;
            }
            w.write_str(r#""shutdown":{"prior":"#)?;
            if s.prior.checks != 0 { s.prior.render(w)?; } else { w.write_str("null")?; }
            w.write_str(r#","off":"#)?;
            if s.attempted != 0 {
                write!(w, r#"{{"request_ms":{},"ack_ms":"#, s.request_ms)?;
                if s.off.checks & 128 != 0 { w.write_str("null")?; }
                else { write!(w, "{}", s.ack_ms)?; }
                w.write_str(r#","decision":"#)?;
                s.off.render(w)?;
                write!(w, r#","rechecks":{},"initial":"#, s.rechecks)?;
                if s.rechecks > 0 { s.initial.render(w)?; } else { w.write_str("null")?; }
                w.write_str(r#","intermediate":"#)?;
                if s.rechecks > 1 { s.intermediate.render(w)?; } else { w.write_str("null")?; }
                w.write_str("}")?;
            } else { w.write_str("null")?; }
            w.write_str("},")?;
            let link = match s.monitor {
                1 => "live",
                2 => "offline",
                3 => "fault",
                4 => "temperature_only",
                _ => "waiting",
            };
            write!(
                w,
                r#""monitor":{{"state":"{}","samples":{},"stack_free":{},"hotend_centi_c":"#,
                link, s.samples, s.monitor_stack
            )?;
            if matches!(s.monitor, 1 | 4) {
                write!(w, "{}", s.temp)?;
            } else {
                w.write_str("null")?;
            }
            w.write_str(r#","target_centi_c":"#)?;
            if matches!(s.monitor, 1 | 4) {
                write!(w, "{}", s.target)?;
            } else {
                w.write_str("null")?;
            }
            w.write_str(r#","drive":"#)?;
            if matches!(s.monitor, 1 | 4) { write!(w, "{}", s.drive)?; }
            else { w.write_str("null")?; }
            w.write_str(r#","print_seconds":"#)?;
            if s.monitor == 1 {
                write!(w, "{}", s.seconds)?;
            } else {
                w.write_str("null")?;
            }
            w.write_str("},")?;
            write!(
                w,
                r#""heap":{{"free":{},"minimum":{},"largest":{},"dma_largest":{}}},"before_listener":{{"free":{},"largest":{},"dma_largest":{}}},"#,
                s.heap,
                s.low,
                s.largest,
                s.dma,
                s.baseline_heap,
                s.baseline_largest,
                s.baseline_dma
            )?;
            write!(
                w,
                r#""stack_free_min":{{"ui":{},"link":{},"http":{},"upload":{}}},"draw_us":{},"draw_max_us":{},"frames":{},"bridge_sessions":{}}}}}"#,
                s.ui_stack,
                s.link_stack,
                s.http_stack,
                s.upload_stack,
                s.draw_us,
                s.draw_max_us,
                s.frames,
                s.connects
            )
        }
        ROOTS => w.write_str(if s.sd == 2 && s.limit == 0 {
            r#"{"result":[{"name":"gcodes","path":"/gcodes","permissions":"r"}]}"#
        } else if s.sd == 2 {
            r#"{"result":[{"name":"gcodes","path":"/gcodes","permissions":"rwd"}]}"#
        } else if s.storage() {
            r#"{"result":[{"name":"gcodes","path":"/gcodes","permissions":"rw"}]}"#
        } else {
            r#"{"result":[]}"#
        }),
        REMOVE => {
            let f = file.ok_or(fmt::Error)?;
            let n = f.name.iter().position(|&b| b == 0).ok_or(fmt::Error)?;
            let name = str::from_utf8(&f.name[..n]).map_err(|_| fmt::Error)?;
            if !valid_name(name) {
                return Err(fmt::Error);
            }
            write!(
                w,
                r#"{{"result":{{"item":{{"root":"gcodes","path":"{}"}},"action":"delete_file"}}}}"#,
                name
            )
        }
        UPLOAD | LIST | METADATA | PLAN_META => {
            let f = file.ok_or(fmt::Error)?;
            let end = f.name.iter().position(|&b| b == 0).ok_or(fmt::Error)?;
            let name = str::from_utf8(&f.name[..end]).map_err(|_| fmt::Error)?;
            if !valid_name(name) || f.size == 0 || f.size > MAX_BODY - 65536 {
                return Err(fmt::Error);
            }
            if op == UPLOAD {
                w.write_str(r#"{"item":{"root":"gcodes","#)?;
            }
            if op == LIST {
                w.write_str("{")?;
            }
            if matches!(op, METADATA | LIST) && s.file_seconds>0 && (1..=1600).contains(&f.layers) {
                if op==METADATA {
                    write!(w,r#"{{"result":{{"filename":"{}","thumbnails":[],"slicer":"OrcaSlicer","nozzle_diameter":0.4,"layer_height":{}.{:05},"first_layer_height":{}.{:05},"first_layer_extr_temp":210,"first_layer_bed_temp":0,"filament_type":"PLA","object_height":{}.{:05},"alpha_part_fan_requested":{},"#,
                          name, s.file_step/100000,s.file_step%100000,s.file_first/100000,s.file_first%100000,
                          s.file_z/100000,s.file_z%100000,s.file_fan!=0)?;
                }else{
                    write!(w,r#""path":"{}","#,name)?;
                }
                write!(w,r#""alpha_checked":true,"layer_count":{},"estimated_time":{},"filament_total":{}.{:05},"#,
                    f.layers,s.file_seconds,s.file_filament/100000,s.file_filament%100000)?;
            } else if op == PLAN_META {
                write!(w,r#"{{"result":{{"filename":"{}","estimated_time":4308,"layer_count":150,"layer_height":0.2,"first_layer_height":0.2,"object_height":30,"first_layer_extr_temp":210,"thumbnails":[{{"relative_path":".thumbs/{}.png","width":128,"height":128,"size":{}}}],"#,name,name,live::THUMBNAIL.len())?;
            } else if op == METADATA {
                write!(w, r#"{{"result":{{"filename":"{}","thumbnails":[],"#, name)?;
                if f.layers > 0 {
                    write!(w, r#""layer_count":{},"#, f.layers)?;
                }
            } else {
                write!(w, r#""path":"{}","#, name)?;
            }
            write!(
                w,
                r#""modified":{},"size":{},"permissions":"{}"}}"#,
                f.modified,
                f.size,
                if s.sd == 2 { "rw" } else { "r" }
            )?;
            if op == UPLOAD {
                w.write_str(
                    r#","action":"create_file","print_started":false,"print_queued":false}"#,
                )?;
            }
            if op == METADATA || op == PLAN_META {
                w.write_str("}")?;
            }
            Ok(())
        }
        code => {
            let why = match code {
                400 => "Invalid request",
                401 => "API key required",
                403 => "Action unavailable. Starting a job requires the touchscreen",
                404 => "Not found",
                409 => "Busy, stale job or command unavailable in this state",
                411 => "Content length required",
                413 => "Upload too large",
                415 => "Expected multipart form data",
                422 => "Unsupported file, checksum mismatch or invalid control values",
                503 => "Backend unavailable",
                504 => "Transfer timed out",
                507 => "Storage full",
                _ => "Storage transaction failed. Check library before retrying",
            };
            write!(w, r#"{{"error":{{"code":{},"message":"{}"}}}}"#, code, why)
        }
    }
}
/// # Safety
/// Snapshot and optional entry are aligned and readable. The caller owns cap
/// exclusive writable bytes at dst. Output is length-delimited.
#[no_mangle]
pub unsafe extern "C" fn alpha_render(
    op: u32,
    snap: *const Snapshot,
    entry: *const Entry,
    dst: *mut u8,
    cap: usize,
) -> usize {
    if dst.is_null() || snap.is_null() || cap > 4096 {
        return 0;
    }
    let mut buf = Buffer {
        dst: slice::from_raw_parts_mut(dst, cap),
        len: 0,
    };
    if render(&mut buf, op, &*snap, entry.as_ref()).is_err() {
        0
    } else {
        buf.len
    }
}
#[cfg(test)]
mod tests;

mod form;

// Transport-free, read-only factory controller protocol. No UART or HTTP routes.
pub mod factory;

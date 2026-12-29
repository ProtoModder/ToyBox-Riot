//! Read-only, local results. There is no trusted wall clock on the ESP32.
use super::{valid_name, Buffer};
use core::{
    fmt::{self, Write},
    slice, str,
};

#[repr(C)]
pub struct Record {
    magic: u32,
    number: u32,
    phase: u32,
    reason: u32,
    layer: u32,
    layers: u32,
    elapsed: u32,
    wall: u32,
    percent: u32,
    filament: u32,
    commands: u32,
    size: u32,
    file: [u8; 192],
    reserved: [u8; 268],
    crc: u32,
}
const _: () = assert!(core::mem::size_of::<Record>() == 512);

fn render(r: &Record, w: &mut Buffer) -> fmt::Result {
    let n = r.file.iter().position(|b| *b == 0).ok_or(fmt::Error)?;
    let file = str::from_utf8(&r.file[..n]).map_err(|_| fmt::Error)?;
    if !valid_name(file)
        || n <= 17
        || !r.file[..16].iter().all(u8::is_ascii_hexdigit)
        || r.file[16] != b'_'
        || r.number == 0
        || r.layers == 0
        || r.layer > r.layers
        || r.layers > 1600
        || r.percent > 100
        || r.elapsed > r.wall
    {
        return Err(fmt::Error);
    }
    let state = match r.phase {
        9 => "canceled",
        10 => "complete",
        11 => "error",
        _ => return Err(fmt::Error),
    };
    write!(
        w,
        r#"{{"id":{},"filename":"{}","state":"{}","reason":{},"layer":{},"layers":{},"print_duration":{},"total_duration":{},"percent":{},"commands":{},"size":{},"filament_used":"#,
        r.number,
        file,
        state,
        r.reason,
        r.layer,
        r.layers,
        r.elapsed,
        r.wall,
        r.percent,
        r.commands,
        r.size
    )?;
    if r.filament == u32::MAX {
        w.write_str("null")?
    } else {
        write!(w, "{}.{:05}", r.filament / 100000, r.filament % 100000)?
    }
    w.write_str("}")
}

/// # Safety
/// Caller owns an aligned record and a disjoint writable output buffer.
#[no_mangle]
pub unsafe extern "C" fn alpha_print_row(row: &Record, ptr: *mut u8, cap: usize) -> usize {
    if ptr.is_null() || cap > 1024 {
        return 0;
    }
    let mut w = Buffer {
        dst: slice::from_raw_parts_mut(ptr, cap),
        len: 0,
    };
    if render(row, &mut w).is_ok() {
        w.len
    } else {
        0
    }
}

#[test]
fn bounded_and_authenticated() {
    use super::route;
    assert_eq!(route(false, "/alpha/prints", false, 0), 401);
    assert_eq!(route(false, "/alpha/prints", true, 0), 25);
    assert_eq!(route(true, "/alpha/prints", true, 0), 404);
    let mut r: Record = unsafe { core::mem::zeroed() };
    r.phase = 10;
    r.layers = 400;
    r.number = 3;
    r.filament = 1234567;
    r.file[..16].fill(b'a');
    r.file[16] = b'_';
    r.file[17..185].fill(b'b');
    r.file[185..].copy_from_slice(b".gcode\0");
    let mut out = [0; 519];
    let n = unsafe { alpha_print_row(&r, out.as_mut_ptr(), out.len()) };
    assert!(str::from_utf8(&out[..n])
        .unwrap()
        .contains("\"filament_used\":12.34567"));
    r.file[17] = b'"';
    assert_eq!(
        unsafe { alpha_print_row(&r, out.as_mut_ptr(), out.len()) },
        0
    );
}

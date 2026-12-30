//! Read-only Toybox controller protocol. No allocator, transport, or command queue.
//! Use monotonic milliseconds. One query at a time. A failed exchange drops
//! every reading and locks the decoder until the transport has resynchronized.
use core::str;

// The longest capture is 77 bytes. Even a position report with all signed
// values at their numeric limits and an extended acknowledgement fits in 144.
const CAP: usize = 144;
pub const REPLY_MS: u64 = 1_000;
pub const FRESH_MS: u64 = 5_000;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Query {
    Identity,
    PrintTime,
    Hotend,
    Position,
    Endstops,
}

impl Query {
    pub fn request(self) -> &'static [u8] {
        match self {
            Self::Identity => b"M115\n",
            Self::PrintTime => b"M31\n",
            Self::Hotend => b"M105\n",
            Self::Position => b"M114\n",
            Self::Endstops => b"M119\n",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Hotend {
    pub measured_centi_c: i32,
    pub target_centi_c: i32,
    pub output: u8,
}
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Position {
    /// Reported X, Y, Z, E in hundredths of the controller's current unit.
    /// No homing state or physical position can be inferred.
    pub xyze: [i32; 4],
    pub counts: [i32; 3],
}
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Switch {
    Open,
    Triggered,
}
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Endstops {
    pub x_max: Switch,
    pub y_max: Switch,
    pub z_min: Switch,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Report {
    ToyboxSingle,
    PrintTime(u32),
    Hotend(Hotend),
    Position(Position),
    Endstops(Endstops),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    Busy,
    Desynchronized,
    Unsolicited,
    Clock,
    Timeout,
    Malformed,
    Overflow,
    RetryRequested,
    Fault,
    Reset,
    Unsupported,
    AcknowledgedWithoutReport,
}

#[derive(Default, Debug, PartialEq, Eq)]
pub struct Readings {
    pub elapsed_s: Option<u32>,
    pub hotend: Option<Hotend>,
    pub position: Option<Position>,
    pub endstops: Option<Endstops>,
}

fn fresh<T: Copy>(sample: &mut Option<(u64, T)>, now: u64) -> Option<T> {
    if let Some((stamp, value)) = *sample {
        if now.saturating_sub(stamp) < FRESH_MS {
            return Some(value);
        }
    }
    *sample = None;
    None
}

pub struct Decoder {
    buf: [u8; CAP],
    used: usize,
    start: usize,
    pending: Option<(Query, u64)>,
    last: u64,
    locked: bool,
    elapsed_s: Option<(u64, u32)>,
    hotend: Option<(u64, Hotend)>,
    position: Option<(u64, Position)>,
    endstops: Option<(u64, Endstops)>,
}

impl Default for Decoder {
    fn default() -> Self {
        Self {
            buf: [0; CAP],
            used: 0,
            start: 0,
            pending: None,
            last: 0,
            locked: false,
            elapsed_s: None,
            hotend: None,
            position: None,
            endstops: None,
        }
    }
}

impl Decoder {
    /// Invalidate all state when a UART error, overflow or disconnect occurs.
    pub fn disconnect(&mut self) {
        *self = Self {
            locked: true,
            ..Self::default()
        };
    }

    /// Call only after the transport has discarded old input and confirmed idle.
    /// Never transmit or automatically retry a command on reconnect.
    pub fn resynchronized(&mut self) {
        *self = Self::default();
    }

    fn fail<T>(&mut self, error: Error) -> Result<T, Error> {
        self.disconnect();
        Err(error)
    }

    fn advance(&mut self, now: u64) -> Result<(), Error> {
        if self.locked {
            return Err(Error::Desynchronized);
        }
        if now < self.last {
            return self.fail(Error::Clock);
        }
        self.last = now;
        if let Some((_, stamp)) = self.pending {
            if now - stamp >= REPLY_MS {
                return self.fail(Error::Timeout);
            }
        }
        Ok(())
    }

    /// Returns only a fixed status query. The owner decides whether to send it.
    pub fn begin(&mut self, query: Query, now: u64) -> Result<&'static [u8], Error> {
        self.advance(now)?;
        if self.pending.is_some() {
            return Err(Error::Busy);
        }
        self.start = 0;
        self.used = 0;
        self.pending = Some((query, now));
        Ok(query.request())
    }

    /// Readings expire independently. Use an empty view on any error.
    pub fn readings(&mut self, now: u64) -> Result<Readings, Error> {
        self.advance(now)?;
        Ok(Readings {
            elapsed_s: fresh(&mut self.elapsed_s, now),
            hotend: fresh(&mut self.hotend, now),
            position: fresh(&mut self.position, now),
            endstops: fresh(&mut self.endstops, now),
        })
    }

    /// Supply bytes in wire order. Only publish an expected, complete report
    /// with its acknowledgement. An acknowledgement never means motion finished.
    pub fn receive(&mut self, bytes: &[u8], now: u64) -> Result<Option<Report>, Error> {
        self.advance(now)?;
        let Some((query, _)) = self.pending else {
            return self.fail(Error::Unsolicited);
        };
        for (index, &byte) in bytes.iter().enumerate() {
            if self.used >= CAP {
                return self.fail(Error::Overflow);
            }
            if !matches!(byte, b'\r' | b'\n' | b' '..=b'~')
                || (self.used > 0 && self.buf[self.used - 1] == b'\r' && byte != b'\n')
            {
                return self.fail(Error::Malformed);
            }
            self.buf[self.used] = byte;
            self.used += 1;
            if byte != b'\n' {
                continue;
            }
            let Ok(frame) = str::from_utf8(&self.buf[..self.used]) else {
                return self.fail(Error::Malformed);
            };
            let line = frame[self.start..].trim_end_matches(['\r', '\n']);
            if let Some(e) = exception(line) {
                return self.fail(e);
            }
            self.start = self.used;
            if line != "ok" && !line.starts_with("ok ") {
                continue;
            }
            if index + 1 != bytes.len() {
                return self.fail(Error::Malformed);
            }
            let Some(report) = parse(query, frame) else {
                return self.fail(if frame.lines().count() == 1 && ack(line) {
                    Error::AcknowledgedWithoutReport
                } else {
                    Error::Malformed
                });
            };
            match report {
                Report::Hotend(v) => self.hotend = Some((now, v)),
                Report::Position(v) => self.position = Some((now, v)),
                Report::Endstops(v) => self.endstops = Some((now, v)),
                Report::PrintTime(seconds) => self.elapsed_s = Some((now, seconds)),
                Report::ToyboxSingle => (),
            }
            self.pending = None;
            return Ok(Some(report));
        }
        Ok(None)
    }
}

fn exception(line: &str) -> Option<Error> {
    if line.starts_with("Error:") || line.starts_with("!!") || line.contains("HALT") {
        Some(Error::Fault)
    } else if line.starts_with("Resend:") || line.starts_with("rs ") {
        Some(Error::RetryRequested)
    } else if line == "start" {
        Some(Error::Reset)
    } else if line.starts_with("echo:Unknown command") {
        Some(Error::Unsupported)
    } else if line.is_empty() {
        Some(Error::Malformed)
    } else {
        None
    }
}

fn unsigned(s: &str) -> Option<u8> {
    if !s.bytes().all(|b| b.is_ascii_digit()) {
        return None;
    }
    s.parse().ok()
}

fn ack(s: &str) -> bool {
    if s == "ok" {
        return true;
    }
    let Some((p, b)) = s.strip_prefix("ok P").and_then(|v| v.split_once(" B")) else {
        return false;
    };
    unsigned(p).is_some() && unsigned(b).is_some()
}

// Fixed precision matching the actual controller. Avoid float formatting or
// accepting scientific notation, non-finite values, or excess precision.
fn hundredths(s: &str) -> Option<i32> {
    let (negative, abs) = s.strip_prefix('-').map_or((false, s), |s| (true, s));
    let (whole, fraction) = abs.split_once('.')?;
    if fraction.len() != 2 || !whole.bytes().all(|b| b.is_ascii_digit()) {
        return None;
    }
    let value = whole
        .parse::<i32>()
        .ok()?
        .checked_mul(100)?
        .checked_add(unsigned(fraction)? as i32)?;
    Some(if negative { -value } else { value })
}

fn switch(s: &str) -> Option<Switch> {
    match s {
        "open" => Some(Switch::Open),
        "TRIGGERED" => Some(Switch::Triggered),
        _ => None,
    }
}

fn parse(query: Query, frame: &str) -> Option<Report> {
    let mut lines = frame.lines();
    let first = lines.next()?;
    let report = match query {
        Query::Identity if first == "MACHINE_TYPE:Toybox EXTRUDER_COUNT:1" => Report::ToyboxSingle,
        Query::Identity => return None,
        Query::PrintTime => Report::PrintTime(elapsed(first.strip_prefix("echo:Print time: ")?)?),
        Query::Hotend => {
            let (measured, tail) = first.strip_prefix("ok T:")?.split_once(" /")?;
            let (target, output) = tail.split_once(" @:")?;
            if lines.next().is_some() {
                return None;
            }
            return Some(Report::Hotend(Hotend {
                measured_centi_c: hundredths(measured)?,
                target_centi_c: hundredths(target)?,
                output: unsigned(output)?,
            }));
        }
        Query::Position => {
            let (position, counts) = first.split_once(" Count ")?;
            let mut p = position.split_ascii_whitespace();
            let mut c = counts.split_ascii_whitespace();
            let mut xyze = [0; 4];
            let mut steps = [0; 3];
            for (i, label) in ["X:", "Y:", "Z:", "E:"].into_iter().enumerate() {
                xyze[i] = hundredths(p.next()?.strip_prefix(label)?)?;
                if i < 3 {
                    steps[i] = c.next()?.strip_prefix(label)?.parse().ok()?;
                }
            }
            if p.next().is_some() || c.next().is_some() {
                return None;
            }
            Report::Position(Position {
                xyze,
                counts: steps,
            })
        }
        Query::Endstops => {
            if first != "Reporting endstop status" {
                return None;
            }
            Report::Endstops(Endstops {
                x_max: switch(lines.next()?.strip_prefix("x_max: ")?)?,
                y_max: switch(lines.next()?.strip_prefix("y_max: ")?)?,
                z_min: switch(lines.next()?.strip_prefix("z_min: ")?)?,
            })
        }
    };
    if !ack(lines.next()?) || lines.next().is_some() {
        return None;
    }
    Some(report)
}

// Marlin duration_t includes units in descending order, omitting leading zero units.
fn elapsed(s: &str) -> Option<u32> {
    let mut sum = 0u32;
    let mut prev = u32::MAX;
    for part in s.split_ascii_whitespace() {
        let (raw, unit) = part.split_at(part.len().checked_sub(1)?);
        if !raw.bytes().all(|v| v.is_ascii_digit()) {
            return None;
        }
        let n = raw.parse::<u32>().ok()?;
        let scale = match unit {
            "d" => 86400,
            "h" => 3600,
            "m" => 60,
            "s" => 1,
            _ => return None,
        };
        if scale >= prev || (scale <= 60 && n >= 60) || (prev == 86400 && scale == 3600 && n >= 24)
        {
            return None;
        }
        prev = scale;
        sum = sum.checked_add(n.checked_mul(scale)?)?;
    }
    (prev == 1).then_some(sum)
}

/// # Safety
/// Data points to len bytes and out to three writable i32s. The UART
/// owner supplies one bounded frame. The function has no transport access.
#[no_mangle]
pub unsafe extern "C" fn alpha_monitor_decode(
    code: u32,
    data: *const u8,
    len: usize,
    out: *mut i32,
) -> i32 {
    if data.is_null() || out.is_null() || len == 0 || len > CAP {
        return 0;
    }
    let query = match code {
        115 => Query::Identity,
        114 => Query::Position,
        119 => Query::Endstops,
        105 => Query::Hotend,
        31 => Query::PrintTime,
        _ => return 0,
    };
    let mut decoder = Decoder::default();
    if decoder.begin(query, 0).is_err() {
        return 0;
    }
    let bytes = core::slice::from_raw_parts(data, len);
    let values = match decoder.receive(bytes, 0) {
        Ok(Some(Report::ToyboxSingle | Report::Position(_) | Report::Endstops(_))) => [0; 3],
        Ok(Some(Report::Hotend(h)))
            if (-9999..=99999).contains(&h.measured_centi_c)
                && (0..=99999).contains(&h.target_centi_c) =>
        {
            [h.measured_centi_c, h.target_centi_c, h.output as i32]
        }
        Ok(Some(Report::PrintTime(s))) if s <= i32::MAX as u32 => [s as i32, 0, 0],
        Err(Error::Fault) => return -1,
        _ => return 0,
    };
    core::ptr::copy_nonoverlapping(values.as_ptr(), out, 3);
    1
}
#[cfg(test)]
mod tests;

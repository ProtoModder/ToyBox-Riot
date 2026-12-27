//! Streaming multipart reader for the SD store. One fixed 4 KiB window.
//! A closing boundary and every trailing field must be valid before commit.
use core::str;
type Result<T> = core::result::Result<T, u32>;
#[repr(C)]
pub struct Form {
    pub name: [u8; 168],
    pub sha: [u8; 65],
    pub ignored: u8,
}
impl Form {
    fn empty() -> Self {
        Self {
            name: [0; 168],
            sha: [0; 65],
            ignored: 0,
        }
    }
}

trait Pipe {
    fn get(&mut self, buf: &mut [u8]) -> Result<usize>;
    fn put(&mut self, buf: &[u8]) -> Result<()>;
}
fn filename(v: &str, out: &mut Form) -> Result<()> {
    let (stem, ext) = v.rsplit_once('.').ok_or(400u32)?;
    if stem.is_empty()
        || v.len() > 240
        || v.bytes()
            .any(|c| c < 32 || c == 127 || b"/\\:<>\"|?*".contains(&c))
    {
        return Err(400);
    }
    let ext = if ext.eq_ignore_ascii_case("gcode") {
        b".gcode".as_slice()
    } else if ext.eq_ignore_ascii_case("gco") {
        b".gco".as_slice()
    } else if ext.eq_ignore_ascii_case("g") {
        b".g".as_slice()
    } else {
        return Err(400);
    };
    let mut len = 0;
    for c in stem.bytes().take(156) {
        out.name[len] = if c.is_ascii_alphanumeric() || c == b'-' {
            c
        } else {
            b'_'
        };
        len += 1;
    }
    out.name[len..len + ext.len()].copy_from_slice(ext);
    Ok(())
}
fn disposition(header: &str, out: &mut Form) -> Result<u8> {
    let mut name = None;
    let mut file = None;
    let mut found = false;
    for line in header.split("\r\n") {
        let (key, content) = line.split_once(':').ok_or(400u32)?;
        if key.eq_ignore_ascii_case("Content-Type") {
            continue;
        }
        if found || !key.eq_ignore_ascii_case("Content-Disposition") {
            return Err(400);
        }
        let mut parts = content.split(';');
        if parts.next().map(str::trim) != Some("form-data") {
            return Err(400);
        }
        found = true;
        for part in parts {
            let (k, v) = part.trim().split_once('=').ok_or(400u32)?;
            let v = v
                .strip_prefix('"')
                .and_then(|t| t.strip_suffix('"'))
                .ok_or(400u32)?;
            match k {
                "name" if name.is_none() => name = Some(v),
                "filename" if file.is_none() => file = Some(v),
                _ => return Err(400),
            }
        }
    }
    if let Some(v) = file {
        if name != Some("file") {
            return Err(400);
        }
        filename(v, out)?;
        return Ok(1);
    }
    match name {
        Some("root") => Ok(2),
        Some("path") => Ok(4),
        Some("plateindex") => Ok(8),
        Some("print") => Ok(16),
        Some("checksum") => Ok(32),
        _ => Err(400),
    }
}
fn field(kind: u8, buf: &[u8], out: &mut Form) -> Result<()> {
    match kind {
        2 if buf == b"gcodes" => (),
        4 if buf.is_empty() => (),
        8 if buf.len() <= 12 && buf.iter().all(u8::is_ascii_digit) => (),
        16 if buf.eq_ignore_ascii_case(b"true") || buf == b"1" => out.ignored = 1,
        16 if buf.eq_ignore_ascii_case(b"false") || buf == b"0" => (),
        32 if buf.len() == 64 && buf.iter().all(u8::is_ascii_hexdigit) => {
            out.sha[..64].copy_from_slice(buf);
            out.sha.make_ascii_lowercase();
        }
        _ => return Err(400),
    }
    Ok(())
}
fn locate(h: &[u8], tag: &[u8]) -> Option<usize> {
    h.windows(tag.len()).position(|s| s == tag)
}
fn parse(pipe: &mut impl Pipe, ctype: &str, b: &mut [u8], out: &mut Form) -> Result<()> {
    let (mime, opt) = ctype.split_once(';').ok_or(415u32)?;
    if !mime.trim().eq_ignore_ascii_case("multipart/form-data") {
        return Err(415);
    }
    let boundary = opt.trim().strip_prefix("boundary=").ok_or(415u32)?;
    let boundary = boundary
        .strip_prefix('"')
        .and_then(|s| s.strip_suffix('"'))
        .unwrap_or(boundary);
    if boundary.is_empty()
        || boundary.len() > 70
        || !boundary
            .bytes()
            .all(|c| c.is_ascii_alphanumeric() || b"'-_+.=".contains(&c))
    {
        return Err(415);
    }
    let mut pattern = [0u8; 74];
    let m = boundary.len() + 4;
    pattern[..4].copy_from_slice(b"\r\n--");
    pattern[4..m].copy_from_slice(boundary.as_bytes());
    let tag = &pattern[..m];
    let (mut used, mut phase, mut claimed, mut kind) = (0, 0, 0, 0);
    let mut bytes: usize = 0;
    let mut eof = false;
    loop {
        if !eof && used < b.len() {
            let n = pipe.get(&mut b[used..])?;
            if n > b.len() - used {
                return Err(400);
            }
            eof = n == 0;
            used += n;
        }
        let mut pos = 0;
        loop {
            let buf = &b[pos..used];
            match phase {
                0 => {
                    if buf.len() < m {
                        break;
                    }
                    if !buf.starts_with(&tag[2..]) || &buf[m - 2..m] != b"\r\n" {
                        return Err(400);
                    }
                    pos += m;
                    phase = 1;
                }
                1 => {
                    let Some(end) = locate(buf, b"\r\n\r\n") else {
                        if buf.len() > 1100 {
                            return Err(400);
                        }
                        break;
                    };
                    if end > 1024 {
                        return Err(400);
                    }
                    kind = disposition(str::from_utf8(&buf[..end]).map_err(|_| 400u32)?, out)?;
                    if claimed & kind != 0 {
                        return Err(400);
                    }
                    claimed |= kind;
                    pos += end + 4;
                    phase = 2;
                }
                2 => {
                    let end = locate(buf, tag);
                    let n = end.unwrap_or_else(|| buf.len().saturating_sub(m - 1));
                    if kind == 1 {
                        if n == 0 && end.is_none() {
                            break;
                        }
                        if buf[..n].contains(&0) {
                            return Err(400);
                        }
                        bytes += n;
                        if bytes > 128 * 1024 * 1024 {
                            return Err(413);
                        }
                        if n > 0 {
                            pipe.put(&buf[..n])?;
                        }
                    } else if end.is_some() {
                        field(kind, &buf[..n], out)?;
                    } else {
                        if buf.len() > 256 {
                            return Err(400);
                        }
                        break;
                    }
                    pos += n;
                    if end.is_some() {
                        pos += m;
                        phase = 3;
                    } else {
                        break;
                    }
                }
                3 => {
                    if buf.len() < 2 {
                        break;
                    }
                    phase = match &buf[..2] {
                        b"--" => 4,
                        b"\r\n" => 1,
                        _ => return Err(400),
                    };
                    pos += 2;
                }
                _ => {
                    if buf.len() > 2 {
                        return Err(400);
                    }
                    if eof && (buf.is_empty() || buf == b"\r\n") && bytes != 0 {
                        return Ok(());
                    }
                    break;
                }
            }
        }
        if eof || pos == 0 && used == b.len() {
            return Err(400);
        }
        b.copy_within(pos..used, 0);
        used -= pos;
    }
}
#[cfg(not(test))]
mod ffi {
    use super::*;
    use core::ffi::c_void;
    struct Transfer(*mut c_void);
    extern "C" {
        fn card_receive(ctx: *mut c_void, dst: *mut u8, len: usize) -> i32;
        fn card_append(ctx: *mut c_void, src: *const u8, len: usize) -> i32;
    }
    impl Pipe for Transfer {
        fn get(&mut self, b: &mut [u8]) -> Result<usize> {
            let n = unsafe { card_receive(self.0, b.as_mut_ptr(), b.len()) };
            if n < 0 {
                Err(504)
            } else {
                Ok(n as usize)
            }
        }
        fn put(&mut self, b: &[u8]) -> Result<()> {
            let e = unsafe { card_append(self.0, b.as_ptr(), b.len()) };
            if e != 0 {
                Err(e as u32)
            } else {
                Ok(())
            }
        }
    }
    /// Caller supplies live transfer context, bounded MIME bytes, an exclusive
    /// 4096-byte scratch region and a separate writable Form for this call.
    #[no_mangle]
    pub unsafe extern "C" fn alpha_form(
        ctx: *mut c_void,
        ty: *const u8,
        len: usize,
        scratch: *mut u8,
        res: *mut Form,
    ) -> u32 {
        if ctx.is_null() || ty.is_null() || scratch.is_null() || res.is_null() || len > 160 {
            return 400;
        }
        let Ok(mime) = str::from_utf8(core::slice::from_raw_parts(ty, len)) else {
            return 415;
        };
        *res = Form::empty();
        match parse(
            &mut Transfer(ctx),
            mime,
            core::slice::from_raw_parts_mut(scratch, 4096),
            &mut *res,
        ) {
            Ok(()) => 0,
            Err(e) => e,
        }
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    struct Fixture {
        input: Vec<u8>,
        pos: usize,
        out: Vec<u8>,
        split: usize,
        fail: bool,
    }
    impl Pipe for Fixture {
        fn get(&mut self, b: &mut [u8]) -> Result<usize> {
            let n = (self.input.len() - self.pos).min(b.len()).min(self.split);
            b[..n].copy_from_slice(&self.input[self.pos..self.pos + n]);
            self.pos += n;
            Ok(n)
        }
        fn put(&mut self, b: &[u8]) -> Result<()> {
            if self.fail {
                return Err(507);
            }
            self.out.extend(b);
            Ok(())
        }
    }
    fn fixture() -> String {
        format!("--XYZ\r\nContent-Disposition: form-data; name=\"file\"; filename=\"Part A.GCODE\"\r\nContent-Type: application/octet-stream\r\n\r\n{}\r\n--XYZ\r\nContent-Disposition: form-data; name=\"print\"\r\n\r\ntrue\r\n--XYZ\r\nContent-Disposition: form-data; name=\"root\"\r\n\r\ngcodes\r\n--XYZ--\r\n","; review\r\n".repeat(950))
    }
    fn run(s: String, n: usize, fail: bool) -> Result<(Form, Vec<u8>)> {
        let mut f = Fixture {
            input: s.into_bytes(),
            pos: 0,
            out: vec![],
            split: n,
            fail,
        };
        let mut res = Form::empty();
        parse(
            &mut f,
            "multipart/form-data; boundary=\"XYZ\"",
            &mut [0; 4096],
            &mut res,
        )?;
        Ok((res, f.out))
    }
    #[test]
    fn fragmented_upload() {
        for n in (1..129).chain([255, 256, 511, 1024, 4032, 4096]) {
            let (v, body) = run(fixture(), n, false).unwrap();
            assert_eq!(v.ignored, 1);
            assert!(v.name.starts_with(b"Part_A.gcode\0"));
            assert_eq!(body, b"; review\r\n".repeat(950));
        }
    }
    #[test]
    fn no_bad_commit() {
        for (a, b) in [
            ("Part A", "../bad"),
            ("gcodes", "config"),
            ("XYZ--", "XYZ"),
            ("review", "rev\0"),
            ("name=\"root\"", "name=\"print\""),
            ("XYZ--", "XYZ--junk"),
            ("GCODE", "bin"),
        ] {
            assert!(run(fixture().replace(a, b), 94, false).is_err());
        }
        assert_eq!(run(fixture(), 3, true).err(), Some(507));
    }
}

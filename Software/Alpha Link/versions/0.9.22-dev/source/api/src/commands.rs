//! Only symbolic actions and complete diagnostic tokens cross the HTTP boundary.
//! The C side receives fixed-width numbers. No input string reaches the UART.
use super::{live::Live, Snapshot, ACTION, CONSOLE};
use core::{slice, str};

#[derive(Default, Copy, Clone, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct Command {
    pub code: u32,
    pub slot: u32,
    pub step: u32,
    pub revision: u32,
    pub crc: u32,
}
fn parse(op: u32, value: &str) -> Option<Command> {
    let mut req = Command::default();
    req.code = match (op, value) {
        (CONSOLE, "M115") => 115,
        (CONSOLE, "M105") => 105,
        (CONSOLE, "M31") => 31,
        (CONSOLE, "M27") => 27,
        (CONSOLE, "M114") => 114,
        (CONSOLE, "M119") => 119,
        (CONSOLE, "FAN_TEST") => 106,
        (ACTION, text) if text.starts_with("PLATE:") => {
            let (op,n)=text[6..].split_once(':')?;
            if matches!(op,"SET_A"|"SET_B") {
                let digits=n.strip_prefix('-').unwrap_or(n);
                if digits.is_empty() || digits.len()>4 || !digits.bytes().all(|c|c.is_ascii_digit()){return None}
                let value=n.parse::<i32>().ok()?;
                if !(-9799..=9799).contains(&value) {return None}
                req.code=13;
                req.slot=if op=="SET_A" {24} else {25};
                req.step=(value+9800) as u32;
                return Some(req);
            }
            if n.len()>4 || !n.bytes().all(|c|c.is_ascii_digit()) {return None}
            let value=n.parse::<u32>().ok()?;
            req.step=value;
            req.slot=match (op,value) {
                ("HOME",0)=>1, ("X-",100|500|1000)=>2, ("X+",100|500|1000)=>3,
                ("Y-",100|500|1000)=>4, ("Y+",100|500|1000)=>5,
                ("Z-",1|5|10|100|500|1000)=>6, ("Z+",1|5|10|100|500|1000)=>7,
                ("POINT",0..=8)=>8, ("APPROACH",0|1)=>9, ("MARK",0..=8)=>10,
                ("CLEAR",0)=>11, ("SAVE",0|1)=>12, ("LOAD",0|1)=>13,
                ("ENABLE",0|1)=>14, ("OFF",0)=>15,
                ("CLOSER",1|5|10)=>16, ("FARTHER",1|5|10)=>17,
                ("ZERO",0)=>18, ("RECENTER",0|1)=>19,
                ("GUIDE",0|1)=>20, ("ADVANCE",0..=8)=>21, ("LEAVE",0)=>22,
                ("LOWER",100)=>23, ("PIN",0..=2)=>26,
                _=>return None,
            };
            13
        }
        (ACTION, text) if text.starts_with("SD:") => {
            let (verb,id)=text[3..].split_once(':')?;
            if id.len()!=16 || !id.bytes().all(|c|matches!(c,b'0'..=b'9'|b'a'..=b'f')) {return None}
            req.slot=u32::from_str_radix(&id[..8],16).ok()?;
            req.step=u32::from_str_radix(&id[8..],16).ok()?;
            match verb {"CHECK"=>15,"APPROVE"=>16,"CLEAR"=>17,_=>return None}
        }
        (ACTION, "HOME") => 1,
        (ACTION, "RELEASE") => 2,
        (ACTION, "COOL") => 8,
        (ACTION, "OFF_ONLY") => 14,
        (ACTION, "DISMISS") => 10,
        (ACTION, "STOP") => 11,
        (ACTION, "PRESENT") => 12,
        (ACTION, s) if s.starts_with("RUN:") => {
            let mut parts = s[4..].split(':');
            let mut number = || {
                let part = parts.next()?;
                if !part.bytes().all(|b| b.is_ascii_digit()) || part.len() > 10 {
                    return None;
                }
                part.parse::<u32>().ok()
            };
            req.slot = number()?;
            req.step = number()?;
            req.revision = number()?;
            req.crc = number()?;
            if parts.next().is_some() || req.slot >= 8 || req.step >= 6 {
                return None;
            }
            9
        }
        _ => return None,
    };
    Some(req)
}
fn allowed(s: &Snapshot, cmd: Command) -> bool {
    let service = matches!(s.job_kind, 4 | 5 | 6);
    if cmd.code == 11 {
        return service && (1..8).contains(&s.job_phase);
    }
    if cmd.code == 10 {
        return service && s.job_phase == 10;
    }
    if cmd.code==17 {
        return matches!(s.job_kind,1|2) && matches!(s.job_phase,9..=11) && s.upload_busy==0;
    }
    if s.sd!=2 && (matches!(cmd.code,15|16) || (cmd.code==13 && matches!(cmd.slot,24|25))){return false}
    if matches!(cmd.code,15|16) && s.upload_busy!=0{return false}
    let next = cmd.code == 9 && cmd.step > 0;
    let ready = if cmd.code==16 {
        s.job_kind==1 && s.job_phase==10 && s.scan_layers>0
    } else if next {
        matches!(s.job_kind, 4 | 5) && s.job_phase == 10
    } else {
        s.job_phase == 0 && s.job_kind == 0
    };
    ready
        && s.monitor == 1
        && (cmd.code == 14 || (s.target == 0 && s.drive == 0))
        && s.seconds == 0
        && s.reason == 0
        && s.first_fault == 0
        && (500..22000).contains(&s.temp)
        && (cmd.code != 12 || (1..=300).contains(&s.present_left))
}
/// # Safety
/// The caller provides disjoint structures and bounded readable slices for one request.
#[no_mangle]
pub unsafe extern "C" fn alpha_command(
    op: u32,
    body: *const u8,
    size: usize,
    tag: *const u8,
    len: usize,
    s: &Snapshot,
    l: &Live,
    dest: &mut Command,
) -> u32 {
    if body.is_null() || tag.is_null() || size == 0 || size > 48 || len == 0 || len > 40 {
        return 400;
    }
    let Ok(token) = str::from_utf8(slice::from_raw_parts(tag, len)) else {
        return 400;
    };
    if !l.matches(token) {
        return 409;
    }
    let Ok(text) = str::from_utf8(slice::from_raw_parts(body, size)) else {
        return 400;
    };
    let Some(cmd) = parse(op, text) else {
        return 422;
    };
    if !allowed(s, cmd) {
        return 409;
    }
    *dest = cmd;
    200
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::route;
    #[test]
    fn sd_selection_and_exact_offset() {
        let s=Snapshot{sd:2,monitor:1,temp:20500,..Default::default()};
        let check=parse(ACTION,"SD:CHECK:0123456789abcdef").unwrap();
        assert!(parse(ACTION,"SD:START:0123456789abcdef").is_none());
        let clear=parse(ACTION,"SD:CLEAR:0123456789abcdef").unwrap();
        assert_eq!((check.code,check.slot,check.step),(15,0x01234567,0x89abcdef));
        assert!(allowed(&s,check) && !allowed(&s,clear));
        let done=Snapshot{job_kind:1,job_phase:10,scan_layers:50,..s};
        let decision=parse(ACTION,"SD:APPROVE:0123456789abcdef").unwrap();
        assert!(allowed(&done,decision) && !allowed(&s,decision));
        for bad in [Snapshot{job_phase:4,..done},Snapshot{first_fault:1,..done},
            Snapshot{target:21000,..done},Snapshot{upload_busy:1,..done},Snapshot{scan_layers:0,..done},
            Snapshot{job_kind:2,..done},Snapshot{monitor:0,..done},Snapshot{sd:1,..done}]{
            assert!(!allowed(&bad,decision));
        }
        assert!(!allowed(&done,check) && allowed(&done,clear));
        for closed in [Snapshot{reason:1,..s},Snapshot{first_fault:1,..s},
            Snapshot{job_kind:2,..s},Snapshot{job_phase:4,..s},Snapshot{upload_busy:1,..s},
            Snapshot{target:1,..s},Snapshot{sd:1,..s},Snapshot{monitor:2,..s}]{
            assert!(!allowed(&closed,check));
        }
        let a=parse(ACTION,"PLATE:SET_A:-95").unwrap();
        assert_eq!((a.code,a.slot,a.step),(13,24,9705));
        assert!(allowed(&s,a) && !allowed(&done,a));
        assert_eq!(parse(ACTION,"PLATE:SET_B:12").unwrap().step,9812);
        for bad in ["SD:START:0123456789abcde","SD:START:0123456789abcdeG","SD:START:0123456789abcdef ",
          "SD:RUN:0123456789abcdef","PLATE:SET_A:9800","PLATE:SET_B:-9800","PLATE:SET_C:0",
          "PLATE:SET_A:+1","PLATE:SET_A:0.95","PLATE:SET_A:--1","PLATE:SET_B:"] {
            assert!(parse(ACTION,bad).is_none());
        }
        assert!(parse(CONSOLE,"SD:START:0123456789abcdef").is_none());
    }
    #[test]
    fn command_routes_and_tokens() {
        assert_eq!(core::mem::size_of::<Command>(), 20);
        for (op, path) in [(CONSOLE, "/alpha/console"), (ACTION, "/alpha/action")] {
            assert_eq!(route(true, path, true, 4), op);
            assert_eq!(route(true, path, false, 4), 401);
            assert_ne!(route(false, path, true, 0), op);
            assert_ne!(route(true, path, true, 49), op);
        }
        for code in [105, 115, 27, 31, 114, 119] {
            let token = format!("M{}", code);
            assert_eq!(parse(CONSOLE, &token).unwrap().code, code);
            assert_eq!(parse(ACTION, &token), None);
        }
        for value in [
            "M105\n",
            "M105\rM84",
            "M119;",
            "M105\0",
            "M104 S200",
            "G28",
            "M84",
            "HOME",
            "M500",
            "M112",
            "RUN:1:0:1:2",
        ] {
            assert_eq!(parse(CONSOLE, value), None);
        }
        for value in [
            "RUN:8:0:0:0",
            "RUN:1:6:0:0",
            "RUN:0:+1:1:2",
            "RUN:0:0:1:4294967296",
            "RUN:0:0:1:2:3",
            "G1 E1",
            "FEED",
            "START",
            "RETRACT",
        ] {
            assert_eq!(parse(ACTION, value), None);
        }
        assert_eq!(
            parse(ACTION, "RUN:7:5:23:4294967295").unwrap(),
            Command {
                code: 9,
                slot: 7,
                step: 5,
                revision: 23,
                crc: u32::MAX
            }
        );
    }
    #[test]
    fn presentation_requires_live_position_and_heater_off() {
        let present = parse(ACTION, "PRESENT").unwrap();
        assert!(parse(CONSOLE, "PRESENT").is_none());
        let s = Snapshot {
            monitor: 1,
            temp: 21000,
            present_left: 1,
            ..Default::default()
        };
        assert!(allowed(&s, present));
        assert!(allowed(
            &Snapshot {
                present_left: 300,
                ..s
            },
            present
        ));
        for closed in [
            Snapshot { monitor: 2, ..s },
            Snapshot {
                present_left: 0,
                ..s
            },
            Snapshot { temp: 22000, ..s },
            Snapshot { drive: 1, ..s },
            Snapshot { target: 1, ..s },
            Snapshot {
                job_phase: 10,
                job_kind: 2,
                ..s
            },
            Snapshot {
                first_fault: 1,
                ..s
            },
        ] {
            assert!(!allowed(&closed, present));
        }
        let finished = Snapshot {
            job_kind: 6,
            job_phase: 10,
            ..s
        };
        assert!(allowed(&finished, parse(ACTION, "DISMISS").unwrap()));
        assert!(!allowed(&finished, parse(ACTION, "RUN:0:1:1:2").unwrap()));
        assert!(allowed(
            &Snapshot {
                job_phase: 4,
                ..finished
            },
            parse(ACTION, "STOP").unwrap()
        ));
    }
    #[test]
    fn command_states() {
        let mut s = Snapshot {
            monitor: 1,
            temp: 2000,
            ..Default::default()
        };
        let off = parse(ACTION,"OFF_ONLY").unwrap();
        assert_eq!(off.code,14);
        let heating=Snapshot{target:20000, drive:128, ..s};
        assert!(allowed(&heating,off));
        assert!(!allowed(&heating,parse(ACTION,"COOL").unwrap()));
        assert!(parse(CONSOLE,"OFF_ONLY").is_none());
        for blocked in [Snapshot{monitor:2,..heating},Snapshot{seconds:1,..heating},
            Snapshot{job_kind:1,..heating},Snapshot{job_phase:4,..heating},
            Snapshot{reason:1,..heating},Snapshot{temp:22000,..heating}] {
            assert!(!allowed(&blocked,off));
        }
        for cmd in ["HOME", "RELEASE", "COOL", "RUN:0:0:1:2"] {
            let a = parse(ACTION, cmd).unwrap();
            assert!(allowed(&s, a));
            for other in [
                Snapshot { target: 20500, ..s },
                Snapshot { seconds: 1, ..s },
                Snapshot { drive: 1, ..s },
                Snapshot {
                    job_kind: 2,
                    job_phase: 4,
                    ..s
                },
                Snapshot { monitor: 2, ..s },
                Snapshot { job_kind: 1, ..s },
                Snapshot {
                    first_fault: 1,
                    ..s
                },
            ] {
                assert!(!allowed(&other, a));
            }
        }
        let home = parse(ACTION, "HOME").unwrap();
        for temp in [4500, 9000, 21000, 21999] {
            let warm = Snapshot { temp, ..s };
            assert!(allowed(&warm, home));
            assert!(!allowed(&Snapshot { drive: 1, ..warm }, home));
            assert!(!allowed(&Snapshot { target: 21000, ..warm }, home));
        }
        assert!(!allowed(&Snapshot { temp: 22000, ..s }, home));
        s.job_kind = 5;
        s.job_phase = 10;
        assert!(allowed(&s, parse(ACTION, "RUN:1:1:1:2").unwrap()));
        assert!(!allowed(&s, parse(ACTION, "RUN:1:0:1:2").unwrap()));
        assert!(allowed(&s, parse(ACTION, "DISMISS").unwrap()));
        s.job_phase = 4;
        s.monitor = 2;
        assert!(allowed(&s, parse(ACTION, "STOP").unwrap()));
        s.job_kind = 2;
        assert!(!allowed(&s, parse(ACTION, "STOP").unwrap()));
    }
}

#[test]
fn plate_commands_are_typed(){
    for (msg,step) in [("PLATE:PIN:0",0),("PLATE:PIN:1",1),("PLATE:PIN:2",2)] {
        let pin=parse(ACTION,msg).unwrap();
        assert_eq!((pin.code,pin.slot,pin.step),(13,26,step));
        assert!(parse(CONSOLE,msg).is_none());
    }
    assert!(parse(ACTION,"PLATE:PIN:3").is_none());
    assert_eq!(parse(ACTION,"PLATE:LOWER:100").unwrap().slot,23);
    for bad in ["PLATE:LOWER:0","PLATE:LOWER:500","PLATE:LOWER:-100","PLATE:GUIDE:2","PLATE:ADVANCE:9","PLATE:LEAVE:1","PLATE:RECENTER:2","PLATE:CLOSER:11","PLATE:FARTHER:0","PLATE:ZERO:1","PLATE:X+:1","PLATE:Y-:5000","PLATE:Z-:-1","PLATE:POINT:9","PLATE:SAVE:2","PLATE:HOME:1","PLATE:APPROACH:2","PLATE:Z+:1\\nG28"] {
        assert!(parse(ACTION,bad).is_none());
    }
    for good in ["PLATE:LOWER:100","PLATE:GUIDE:0","PLATE:GUIDE:1","PLATE:ADVANCE:8","PLATE:LEAVE:0","PLATE:RECENTER:0","PLATE:RECENTER:1","PLATE:CLOSER:10","PLATE:FARTHER:1","PLATE:ZERO:0","PLATE:APPROACH:0","PLATE:APPROACH:1","PLATE:X+:500","PLATE:Z-:1","PLATE:MARK:8","PLATE:OFF:0"]{
        assert_eq!(parse(ACTION,good).unwrap().code,13);
        assert!(parse(CONSOLE,good).is_none());
    }
}

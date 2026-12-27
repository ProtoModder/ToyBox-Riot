use super::*;
use std::path::Path;

fn parse(src: &[u8], block: usize) -> (Stats, Vec<String>) {
    let mut reader: Reader = unsafe { core::mem::zeroed() };
    let mut stats = Stats::default();
    let mut commands = Vec::new();
    let mut out = [0; 84];
    for mut data in src.chunks(block) {
        while !data.is_empty() {
            let n =
                unsafe { alpha_pla(&mut reader, data.as_ptr(), data.len(), &mut stats, &mut out) };
            if stats.error != 0 {
                return (stats, commands);
            }
            assert!(n > 0);
            if out[0] != 0 {
                let end = out.iter().position(|b| *b == 0).unwrap();
                commands.push(str::from_utf8(&out[..end]).unwrap().to_owned());
            }
            data = &data[n..];
        }
    }
    unsafe {
        alpha_pla(&mut reader, core::ptr::null(), 0, &mut stats, &mut out);
    }
    (stats, commands)
}

const VALID: &str = "; total layer number: 1
; EXECUTABLE_BLOCK_START
M73 P0 R1
; ALPHA_LINK_PLA_V1
M140 S0
G21
G90
M82
G28
G1 Z5 F300
M400
M104 S210
M109 S210
G92 E0
;LAYER_CHANGE
;Z:0.2
G1 X30 Y20 F3000
G1 Z.2
G1 X45 E.5 F4500
G92 E0
M400
M104 S0
; ALPHA_LINK_END_V1
M73 P100 R0
; EXECUTABLE_BLOCK_END
; estimated printing time (normal mode) = 1m 12s
";

#[test]
fn bounded_reader() {
    let (s, tx) = parse(VALID.as_bytes(), 1);
    assert_eq!(s.error, 0, "{:?}", s);
    assert_eq!((s.seconds, s.layers, s.markers, s.max_z), (72, 1, 2, 20000));
    assert_eq!(s.commands as usize, tx.len() - 3);
    assert!(tx.iter().any(|s| s == "G1 X45 E0.50000 F2400"));
    assert!(tx.iter().any(|s| s == "G1 Z0.20000 F300"));
    assert!(!tx.iter().any(|s| s.contains("M140")));
    let src = format!(";{}\n{}\n", "abc".repeat(6000), VALID.replace('\n', "\r\n"));
    for block in [1, 7, 37, 4096] {
        let (s2, tx2) = parse(src.as_bytes(), block);
        assert_eq!(s2.error, 0);
        assert_eq!(tx2, tx);
    }
}

#[test]
fn reject_unsafe_and_truncated() {
    for (old, new) in [
        ("M140 S0", "M190 S60"),
        ("M109 S210", ""),
        ("G28", "G28 X"),
        ("G1 Z.2", "G1 Z.2\nG1 E0.8 F1200"),
        ("G1 Z.2", "G1 Z.2\nG1 E-.8 F1200\nG92 E0\nG1 E-.8 F1200"),
        ("X30 Y20 F3000", "X30 Y20 F60"),
        ("M104 S210", "M104 S220"),
        ("G21", "G20"),
        ("M82", "M83"),
        ("G90", "G91"),
        ("G1 Z.2", "G1 Z0"),
        ("X30", "X76"),
        ("Y20", "Y81"),
        ("E.5", "E1e5"),
        ("E.5", "E0.5.0"),
        ("E.5", "E5"),
        ("X45", "X44 X45"),
        ("X45", "Xnan"),
        ("F4500", "F0"),
        ("F4500", "F1\rG28"),
        ("F4500", "F1000\0"),
        ("F4500", "F300\nM211 S0"),
        ("F4500", "F4500\nG28"),
        ("M104 S0", ""),
        ("E.5", "E0"),
        ("P100 R0", "P1 R0"),
        ("1m 12s", "3h 1s"),
        ("1m 12s", "0s"),
        (";Z:0.2", ";Z:0.5"),
        ("number: 1", "number: 2"),
        ("G1 X30 Y20 F3000", "G1 X30 Y20 F3000\nG1 Z82"),
        ("G1 X30 Y20 F3000", "G1 Z.2"),
        ("ALPHA_LINK_PLA_V1", "OTHER"),
        ("ALPHA_LINK_END_V1", "OTHER"),
        ("M104 S0", "M104 S0\nG1 X5"),
    ] {
        let (s, _) = parse(VALID.replacen(old, new, 1).as_bytes(), 7);
        assert_ne!(s.error, 0, "accepted {old:?} -> {new:?}");
        assert!(s.line > 0);
    }
    for n in 0..VALID.len() {
        assert_ne!(parse(&VALID.as_bytes()[..n], 64).0.error, 0, "prefix {n}");
    }
    for bad in ["G1 X1\n", "G28\n", ";x\0\n"] {
        assert_ne!(
            parse(format!("{}{}", VALID, bad).as_bytes(), 4096).0.error,
            0
        );
    }
}

#[test]
#[ignore = "requires GeneralPrint/slice_test.py outputs"]
fn orca_files() {
    let dir = std::env::var("ALPHA_SLICES").unwrap();
    for (file, count) in [
        ("tile", 8),
        ("tower", 165),
        ("spindle", 370),
        ("ring", 20),
        ("wide", 3),
        ("tiny", 1),
        ("fullz", 400),
    ] {
        let src = std::fs::read(Path::new(&dir).join(file).join("plate_1.gcode")).unwrap();
        let (s, tx) = parse(&src, 4096);
        println!("{file} {s:?}");
        assert_eq!(
            s.error,
            0,
            "{}: {:?}",
            s.line,
            String::from_utf8_lossy(&src)
                .lines()
                .nth(s.line.saturating_sub(1) as usize)
        );
        assert_eq!(s.layers, count);
        assert_eq!(s.bytes as usize, src.len());
        assert_eq!(s.commands as usize, tx.len() - s.markers as usize - 1);
        assert_eq!(tx.last().unwrap(), "M400");
        assert_eq!(parse(&src, 13), (s, tx));
    }
}

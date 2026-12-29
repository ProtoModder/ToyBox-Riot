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
            assert!(n > 0 || out[0] != 0);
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

#[test]
fn fan_and_raft_are_slicer_choices() {
    let two=VALID.replace("number: 1", "number: 2").replace("G92 E0\nM400",
        "M106 S255\n;LAYER_CHANGE\n;Z:0.5\nG1 Z.5 F300\nG1 X35 E.8 F1600\nM107\nG92 E0\nM400");
    let (stats,wire)=parse(two.as_bytes(),7);
    assert_eq!((stats.error,stats.layers,stats.max_z,stats.first_step,stats.last_step,stats.fan_requested),(0,2,50000,20000,30000,1));
    assert_eq!(wire.iter().filter(|s|s.starts_with("M106")).map(String::as_str).collect::<Vec<_>>(), ["M106 S255","M106 S0"]);
    for bad in ["M106 S-1","M106 S256","M106 S255 P1","M107 P1","M106 S0 G28"] {
        assert_ne!(parse(two.replace("M106 S255",bad).as_bytes(),3).0.error,0);
    }
    for bad in ["0.2","0.1","0.201","0.601","82"] {
        assert_ne!(parse(two.replace(";Z:0.5",&format!(";Z:{bad}")).as_bytes(),1).0.error,0);
    }
}
#[test]
fn duplicate_vertex_does_not_prime() {
    let s=VALID.replace("G92 E0\nM400","G1 X45 Y20 E.50001\nG1 X44 Y20 E.54\nG92 E0\nM400");
    let (stats,lines)=parse(s.as_bytes(),5);
    assert_eq!((stats.error,stats.filament),(0,54000));
    assert!(!lines.iter().any(|line| line.contains("50001")));
    for bad in ["G1 X45 Y20 E.51","G1 E.50001","G1 X45 Y20 E.50010\nG1 X45 Y20 E.50011"] {
        assert_eq!(parse(s.replace("G1 X45 Y20 E.50001",bad).as_bytes(),3).0.error,FLOW);
    }
}

#[test]
fn slow_first_layer_does_not_change_feed_or_filament() {
    let file = VALID.replace("X30 Y20 F3000", "X56.631 Y44.387 F3000")
        .replace("G1 X45 E.5 F4500", "G1 F300\nG1 X11.736 Y44.387 E1.30634\nG1 X12 E1.31");
    let (s, tx) = parse(file.as_bytes(), 4096);
    assert_eq!((s.error, s.filament, s.bytes), (0, 131000, file.len() as u32));
    assert_eq!(s.commands as usize, tx.len()-3);
    let xy: Vec<_> = tx.iter().filter(|s|s.starts_with("G1 X") && s.contains(" E")).map(String::as_str).collect();
    assert_eq!(xy, ["G1 X34.18350 Y44.38700 E0.65317 F300",
                    "G1 X11.73600 Y44.38700 E1.30634 F300","G1 X12 E1.31000 F300"]);
    for block in [1, 2, 7, 32, 83, 144] {
        assert_eq!(parse(file.as_bytes(), block), (s, tx.clone()));
    }
    assert_eq!(parse(file.replace("E1.30634","E4.1").as_bytes(),1).0.error, FLOW);
    assert_eq!(parse(file.replace("E1.30634","E.00001").as_bytes(),1).0.error, SEGMENT);
}

#[test]
fn slow_diagonal_respects_half_speed_and_absolute_endpoint() {
    let file=VALID.replace("X30 Y20 F3000","X1 Y1 F3000")
        .replace("X45 E.5 F4500","X74 Y79 E3.12347 F61");
    let (s,tx)=parse(file.as_bytes(),1);
    assert_eq!((s.error,s.filament),(0,312347));
    let (mut x,mut y,mut e)=(U,U,0);
    let mut n=0;
    for line in tx.iter().filter(|l|l.starts_with("G1 X") && l.contains(" E")) {
        let values: Vec<_>=line.split_whitespace().skip(1).map(|s|mm(&s[1..]).unwrap()).collect();
        let (nx,ny,ne)=(values[0],values[1],values[2]);
        assert_eq!(values[3],61*U);
        assert!(ne>e && nx>x && ny>y);
        assert!(((nx-x) as i64).pow(2)+((ny-y) as i64).pow(2)<=(7*U as i64).pow(2));
        (x,y,e)=(nx,ny,ne);
        n+=1;
    }
    assert_eq!((x,y,e,n),(74*U,79*U,312347,16));
}

#[test]
fn plate_mapping_and_fade() {
    let g=plate::Grid::new([19,20,21,18,20,20,14,17,19]).unwrap();
    assert_eq!(g.delta_steps(10*U,10*U,U),0);
    assert_eq!(g.delta_steps(65*U,70*U,U),28);
    assert_eq!(g.delta_steps(65*U,70*U,3*U),14);
    assert_eq!(g.delta_steps(65*U,70*U,5*U),0);
    assert_eq!(g.delta_steps(80*U,80*U,U),28);
    assert_eq!(g.delta_steps(375*U/10,40*U,U),24);
    assert!(plate::Grid::new([0,0,51,0,0,0,0,0,0]).is_none());
    assert!(plate::Grid::new([-1;9]).is_none());
    let mut ctx:Reader=unsafe{core::mem::zeroed()};
    assert!(plate::alpha_grid(&mut ctx,&[10,20,30,10,20,30,10,20,30]));
    let(mut stats,mut line)=(Stats::default(),[0u8;84]);
    let mut rem=VALID.as_bytes();
    let mut moves=Vec::new();
    while !rem.is_empty() {
        let n=unsafe{alpha_pla(&mut ctx,rem.as_ptr(),rem.len(),&mut stats,&mut line)};
        assert_eq!(stats.error,0);
        if line.starts_with(b"G1 X") && line.contains(&b'E') && line[3..].split(|b|*b==0).next().unwrap().contains(&b'E') {
            assert!(plate::alpha_planar(&ctx));
            moves.push(String::from_utf8(line.to_vec()).unwrap());
        }
        assert!(n>0 || line[0]!=0);
        rem=&rem[n..];
    }
    assert_eq!(moves.len(),3);
    assert!(moves[2].starts_with("G1 X45 Z0.32750 E0.50000"));
    assert_eq!(stats.filament,parse(VALID.as_bytes(),4096).0.filament);
    assert!(!plate::alpha_grid(&mut ctx,&[0;9]));
}

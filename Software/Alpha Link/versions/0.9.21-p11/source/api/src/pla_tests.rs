use super::*;
use std::path::Path;

fn parse(src: &[u8], block: usize) -> (Stats, Vec<String>) {
    parse_grid(src, block, None)
}

fn parse_grid(src: &[u8], block: usize, grid:Option<[i16;9]>) -> (Stats, Vec<String>) {
    let mut reader: Reader = unsafe { core::mem::zeroed() };
    if let Some(points)=grid {assert!(plate::alpha_grid(&mut reader,&points));}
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
fn report_axis_outside_print_area() {
    for (point,err) in [("X30 Y-1.385",Y_BOUNDS),("X30 Y81.498",Y_BOUNDS),
                        ("X75.001 Y20",X_BOUNDS),("X-.001 Y20",X_BOUNDS)] {
        let source=VALID.replace("X30 Y20",point);
        assert_eq!(parse(source.as_bytes(),3).0.error,err);
    }
}

#[test]
fn rounded_vertex_before_retract_and_reset() {
    let src=VALID.replace("G1 X45 E.5 F4500",
        "G1 X45 E1.39492 F4500\nG1 X45 Y20 E1.39493\nG1 E.59493 F1200\nG92 E0\nG1 X42 Y21 Z.6 F3000\nG1 Z.2\nG1 E.8 F1200\nG1 X43 E.82");
    let plain=src.replace("G1 X45 Y20 E1.39493\n","").replace("E.59493","E.59492");
    for grid in [None,Some([130,160,150,130,140,150,120,120,130])] {
        let (baseline,expected)=parse_grid(plain.as_bytes(),4096,grid);
        assert_eq!(baseline.error,0);
        for chunk in [1,7,4096] {
            let (stats,actual)=parse_grid(src.as_bytes(),chunk,grid);
            assert_eq!((stats.error,stats.filament),(0,baseline.filament));
            assert_eq!(actual,expected);
        }
    }
    for bad in ["E.80001","E.81"] {
        assert_eq!(parse(src.replace("E.8 F1200",&format!("{bad} F1200")).as_bytes(),7).0.error,FLOW);
    }
    let no_reset=src.replace("F1200\nG92 E0\nG1 X42","F1200\nG1 X42")
        .replace("E.8 F1200","E1.39493 F1200").replace("X43 E.82","X43 E1.41493");
    assert_eq!(parse(no_reset.as_bytes(),1).0.error,0);
    assert_eq!(parse(src.replace("E.59493","E.39492").as_bytes(),9).0.error,FLOW);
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

const PAPER_POINTS:[i16;9]=[4,12,9, 11,10,8, 6,14,7];

#[test]
fn plate_mapping_all_heights() {
    let g=plate::Grid::new(PAPER_POINTS).unwrap();
    assert_eq!(plate::alpha_plate_gauge(),10);
    for (i,&reading) in PAPER_POINTS.iter().enumerate() {
        let x=[10*U,375*U/10,65*U][i%3];
        let y=[70*U,40*U,10*U][i/3];
        let steps=4*(i32::from(reading)-10);
        assert_eq!(g.corrected([x,y,U/5,0]),(i32::from(reading)+10)*1000);
        assert_eq!(g.delta_steps(x,y,U),steps);
        assert_eq!(g.delta_steps(x,y,3*U),steps);
        assert_eq!(g.delta_steps(x,y,5*U),steps);
        assert_eq!(g.delta_steps(x,y,80*U),steps);
    }
    assert_eq!(g.delta_steps(0,80*U,U),-24);
    assert_eq!(g.delta_steps(80*U,80*U,U),-4);
    // Bilinear midpoint (4+12+11+10)/4 = 9.25 hundredths.
    assert_eq!(g.delta_steps(2375*U/100,55*U,U),-3);
    assert_eq!(g.delta_steps(2375*U/100,70*U,U),-8);
}
#[test]
fn signed_plate_rounding_at_half_steps() {
    let up=plate::Grid::new([10,11,10,10,10,10,10,10,10]).unwrap();
    let down=plate::Grid::new([10,9,10,10,10,10,10,10,10]).unwrap();
    let x=10*U+275*U/80;
    for z in [U/5,U,3*U,5*U,80*U] {
        assert_eq!(up.delta_steps(x,70*U,z),1);
        assert_eq!(down.delta_steps(x,70*U,z),-1);
        assert_eq!(down.delta_steps(x-1,70*U,z),0);
    }
}
const MEASURED:[i16;9]=[190,190,200,210,170,210,190,190,200];
#[test]
fn full_height_preserves_each_layer_and_all_points() {
    let g=plate::Grid::new(MEASURED).unwrap();
    for (i,&v) in MEASURED.iter().enumerate(){
        let x=[10*U,375*U/10,65*U][i%3];
        let y=[70*U,40*U,10*U][i/3];
        for layer in 1..=402 {
            let z=layer*(U/5);
            assert_eq!(g.corrected([x,y,z,0]),i32::from(v)*1000+z-U/10);
        }
    }
    assert_eq!(parse_grid(VALID.as_bytes(),9,Some([9800;9])).0.error,BOUNDS);
}
#[test]
fn full_height_uart_follows_center_on_short_and_long_moves() {
    let mut layers=String::new();
    for n in 1..=400 {
        layers+=&format!(";LAYER_CHANGE\n;Z:{0:.1}\nG1 Z{0:.1} F300\nG1 X10 Y40 F3000\nG1 X65 E1\nG1 X36\nG1 X39 E1.1\nG92 E0\n",n as f64/5.);
    }
    let src=VALID.replace("total layer number: 1","total layer number: 400")
      .replace(";LAYER_CHANGE\n;Z:0.2\nG1 X30 Y20 F3000\nG1 Z.2\nG1 X45 E.5 F4500\nG92 E0\n",&layers.replacen("G1 Z0.2","G1 X10 Y40 F3000\nG1 Z0.2",1));
    let (stats,tx)=parse_grid(src.as_bytes(),4096,Some(MEASURED));
    assert_eq!(stats.error,0,"{stats:?}");
    assert_eq!((stats.layers,stats.filament,stats.finish_z),(400,440*U as u32,87));
    // Subdivision can leave 0.00001 mm of E for the
    // next segment. The absolute endpoint and total must be exact.
    assert!(tx.iter().any(|v|v.starts_with("G1 X37.50000 Z6.60000 E0.")));
    for cmd in ["G1 Z6.90000 F300",
                "G1 X37.50000 Z6.60000 E1.05000 F2400","G1 X65 Z7 E1 F2400",
                "G1 X37.50000 Z81.60000 E1.05000 F2400","G1 Z87 F300"] {
        assert!(tx.iter().any(|v|v==cmd),"missing {cmd}");
    }
    for block in [1,7,193] {
        let other=parse_grid(src.as_bytes(),block,Some(MEASURED));
        assert_eq!(other.0,stats);
        assert!(other.1==tx);
    }
}
#[test]
fn grid_limits_and_identity() {
    for bad in [[0;9],[-1;9],[9801;9]] {
        assert!(plate::Grid::new(bad).is_none());
    }
    for valid in [[1,1,51,1,1,1,1,1,1],[151;9],[1,1,52,1,1,1,1,1,1],[9800;9]] {
        assert!(plate::Grid::new(valid).is_some());
    }
    assert_eq!(plate::Grid::new([9800;9]).unwrap().corrected([10*U,70*U,U/5,0]),98*U+U/10);
    let wide=[140,210,170,145,185,190,165,150,171];
    let grid=plate::Grid::new(wide).unwrap();
    assert_eq!(grid.corrected([2375*U/100,70*U,U/5,0]),185000);
    let file=VALID.replace("X30 Y20","X10 Y70").replace("X45 E.5","X37.5 E.5");
    let (stats,commands)=parse_grid(file.as_bytes(),7,Some(wide));
    assert_eq!(stats.error,0);
    assert!(commands.contains(&"G1 Z1.50000 F300".to_string()),"{commands:?}");
    assert!(commands.contains(&"G1 X37.50000 Z2.20000 E0.50000 F2400".to_string()),"{commands:?}");
    let plain=parse(VALID.as_bytes(),4096);
    assert_eq!(parse_grid(VALID.as_bytes(),1,Some([10;9])),plain);
    let below=VALID.replace(";Z:0.2",";Z:0.14").replace("G1 Z.2","G1 Z.14");
    assert_eq!(parse_grid(below.as_bytes(),37,Some(PAPER_POINTS)).0.error,BOUNDS);
    let mut ctx:Reader=unsafe{core::mem::zeroed()};
    ctx.stats.bytes=1;
    assert!(!plate::alpha_grid(&mut ctx,&[20;9]));
}
#[test]
fn single_sheet_uart_endpoints_preserve_orca_extrusion() {
    let src=VALID.replace("X30 Y20","X10 Y70").replace("X45 E.5","X37.5 E.5");
    let baseline=parse(src.as_bytes(),4096);
    let (stats,commands)=parse_grid(src.as_bytes(),4096,Some(PAPER_POINTS));
    assert_eq!(stats.error,0);
    assert_eq!(stats.filament,baseline.0.filament);
    assert_eq!(stats.filament,50_000);
    assert_eq!(stats.finish_z,baseline.0.finish_z);
    assert!(commands.contains(&"G1 Z0.14000 F300".to_string()),"{commands:?}");
    assert!(commands.contains(&"G1 X37.50000 Z0.22000 E0.50000 F2400".to_string()),"{commands:?}");
    for line in commands.iter().filter(|l|l.starts_with("G1 ") && l.contains(" Z0.")) {
        println!("Paper replay {line}");
    }
    for block in [1,7,64,193] {
        let other=parse_grid(src.as_bytes(),block,Some(PAPER_POINTS));
        assert_eq!(stats,other.0);assert_eq!(commands,other.1);
    }
}
#[test]
fn flat_nonzero_map_preserves_absolute_gap_and_nominal_layers() {
    for z in [14,20,22] {
        let src=VALID.replace("total layer number: 1","total layer number: 2")
           .replace("G92 E0\nM400",";LAYER_CHANGE\n;Z:0.4\nG1 Z.4\nG1 X55 E1\nG92 E0\nM400");
        let (stats,tx)=parse_grid(src.as_bytes(),16,Some([z;9]));
        assert_eq!(stats.error,0);
        assert_eq!(stats.layers,2);
        assert_eq!(stats.max_z,40000);
        assert!(tx.iter().any(|s|s.starts_with(&format!("G1 Z0.{}000 ",z+10))));
        assert!(tx.iter().any(|s|s.starts_with(&format!("G1 Z0.{}000 ",z+30))));
        assert_eq!(stats.filament,100000);
    }
}

#[test]
fn trim_rewrites_only_z_with_no_cumulative_drift(){
    for (s,delta,expected) in [
        ("G1 X37.50000 Z1.80000 E0.50000 F2400",-10,"G1 X37.50000 Z1.70000 E0.50000 F2400"),
        ("G1 Z12 F300",5,"G1 Z12.05000 F300"),
        ("G1 Z0.01250 F300",-1,"G1 Z0.00250 F300"),
        ("G1 X12 E0.00730 F2400",-5,"G1 X12 E0.00730 F2400"),
        ("G1 Z9.95000 F300",5,"G1 Z10.00000 F300"),
        ("G1 Z10 F300",-1,"G1 Z9.99000 F300")
    ]{
        let mut b=[0;84];b[..s.len()].copy_from_slice(s.as_bytes());
        assert!(alpha_shift_z(&mut b,delta)>=0);
        assert_eq!(&b[..expected.len()],expected.as_bytes());
        assert_eq!(b[expected.len()],0);
    }
    for (s,d) in [("G1 Z0.01000 F300",-1),("G1 Z85 F300",1),("G28",1)]{
        let mut b=[0;84];b[..s.len()].copy_from_slice(s.as_bytes());
        assert_eq!(alpha_shift_z(&mut b,d),-1);
    }
}

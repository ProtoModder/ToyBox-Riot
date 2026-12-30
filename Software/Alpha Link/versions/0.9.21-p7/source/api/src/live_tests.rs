use super::*;
use crate::{route, METADATA};
fn data() -> (Snapshot, Live) {
    let s = Snapshot {
        job_kind: 2,
        job_phase: 4,
        elapsed: 241,
        remaining: 103,
        temp: 20542,
        target: 20500,
        monitor: 4,
        progress: 42,
        uptime_ms: 12003,
        ..Default::default()
    };
    let mut l = Live {
        boot: 77,
        seq: 3,
        revision: 10,
        layer: 12,
        layers: 150,
        bytes: 180,
        size: 812,
        enabled: 1,
        speed: 90,
        nozzle: 205,
        rule: 0,
        after: 0,
        applied_speed: 90,
        applied_nozzle: 205,
        total_seconds: 246,
        filament: 1234567,
        filename: [0; 192],
        z_want:0,z_applied:0,z_low:-169,z_high:150,z_saved:0,z_ready:1,mesh_profile:2,mesh_trim:-10,
    };
    l.filename[..10].copy_from_slice(b"Cube.gcode");
    (s, l)
}
fn request(
    s: &Snapshot,
    l: &Live,
    op: u32,
    uri: &str,
    body: &str,
    tag: &str,
    sub: &mut Selection,
) -> Result<String, u32> {
    let mut b = [0; 2048];
    let mut req = Request {
        op,
        uri: uri.as_ptr(),
        uri_len: uri.len(),
        body: body.as_ptr(),
        body_len: body.len(),
        tag: tag.as_ptr(),
        tag_len: tag.len(),
        out: [0; 4],z_delta:0,
        size: 0,
    };
    let code = unsafe { alpha_live(&mut req, s, l, sub, b.as_mut_ptr(), b.len()) };
    if code != 200 {
        return Err(code);
    }
    Ok(str::from_utf8(&b[..req.size]).unwrap().into())
}
#[test]
fn live_layout_and_routes() {
    assert_eq!(core::mem::size_of::<Live>(), 288);
    assert_eq!(core::mem::offset_of!(Live, filename), 64);
    assert_eq!(core::mem::size_of::<Selection>(), 24);
    for (path, op, post, n) in [
        ("/printer/info", PRINTER, false, 0),
        ("/printer/objects/list", OBJECTS, false, 0),
        ("/printer/objects/query?print_stats", QUERY, false, 0),
        ("/printer/objects/query", QUERY, true, 22),
        ("/alpha/tune", TUNE, false, 0),
        ("/alpha/tune", ADJUST, true, 40),
        ("/printer/print/pause", PAUSE, true, 0),
        ("/printer/print/resume", RESUME, true, 0),
        ("/printer/print/cancel", CANCEL, true, 0),
        ("/server/files/gcodes/.thumbs/a.gcode.png", THUMB, false, 0),
        (
            "/server/files/metadata?filename=a.gcode",
            METADATA,
            false,
            0,
        ),
    ] {
        assert_eq!(route(post, path, true, n), op);
        assert_eq!(route(post, path, false, n), 401);
    }
    assert_eq!(
        route(
            false,
            "/server/files/gcodes/.thumbs/../x.gcode.png",
            true,
            0
        ),
        400
    );
    assert_eq!(route(true, "/printer/print/start", true, 0), 403);
    assert_eq!(route(true, "/printer/gcode/script", true, 30), 403);
}
#[test]
fn filtered_get_and_post() {
    let (mut s, l) = data();
    let mut sel = Selection::default();
    let a = request(
        &s,
        &l,
        QUERY,
        "?print_stats=info&extruder=temperature",
        "",
        "",
        &mut sel,
    )
    .unwrap();
    assert_eq!(
        a,
        r#"{"result":{"eventtime":12.003,"status":{"print_stats":{"info":{"total_layer":150,"current_layer":12}},"extruder":{"temperature":205.42}}}}"#
    );
    assert_eq!(
        a,
        request(
            &s,
            &l,
            QUERY,
            "",
            r#"{"objects":{"extruder":["temperature"],"print_stats":["info"]}}"#,
            "",
            &mut sel
        )
        .unwrap()
    );
    for k in [
        "?heater_bed",
        "?extruder&extruder",
        "?extruder=temperature,temperature",
        "?extruder=foo",
    ] {
        assert_eq!(request(&s, &l, QUERY, k, "", "", &mut sel), Err(400));
    }
    let all = request(&s, &l, QUERY, "", "", "", &mut sel).unwrap();
    for expected in [
        "Cube.gcode",
        r#""speed_factor":0.90"#,
        r#""progress":0.42"#,
        r#""filament_used":12.34567"#,
        r#""session":"77.3.10""#,
    ] {
        assert!(all.contains(expected))
    }
    s.monitor = 2;
    let old = request(&s, &l, QUERY, "", "", "", &mut sel).unwrap();
    assert!(
        old.contains(r#""temperature":null,"target":null"#) && old.contains(r#""available":false"#)
    );
}
#[test]
fn max_fields_fit_transport_and_tune_matches_bridge() {
    let (mut s, mut l) = data();
    let mut sel = Selection::default();
    let view = request(&s, &l, TUNE, "", "", "", &mut sel).unwrap();
    assert_eq!(view, concat!(
        r#"{"result":{"session":"77.3.10","available":true,"speed":90,"nozzle":205,"#,
        r#""rule":0,"after":0,"applied_speed":90,"applied_nozzle":205,"#,
        r#""layer":12,"layers":150,"filename":"Cube.gcode","phase":"running","#,
        r#""can_pause":true,"can_resume":false,"can_cancel":true,"remaining":103,"z_ready":true,"z_want":0,"z_applied":0,"z_low":-169,"z_high":150,"z_saved":0,"mesh_profile":2,"mesh_trim":-10}}"#
    ));
    l.filename.fill(b'a');
    l.filename[185..].copy_from_slice(b".gcode\0");
    l.boot = u32::MAX;
    l.seq = u32::MAX;
    l.revision = u32::MAX;
    s.uptime_ms = u32::MAX;
    s.elapsed = u32::MAX;
    s.remaining = u32::MAX - 1;
    let rpc = concat!(
        r#"{"jsonrpc":"2.0","id":4294967295,"method":"printer.objects.subscribe","#,
        r#""params":{"objects":{"extruder":null,"pause_resume":null,"print_stats":null,"#,
        r#""virtual_sdcard":null,"gcode_move":null,"alpha_tune":null}}}"#
    );
    for (op, body) in [(QUERY, ""), (WS, rpc), (NOTIFY, "")] {
        let msg = request(&s, &l, op, "", body, "", &mut sel).unwrap();
        assert!(msg.contains("4294967295.4294967295.4294967295"));
        assert!(msg.len() < 2048);
    }
}
#[test]
fn subscribe_bounded_read_only() {
    let (s, l) = data();
    let mut sub = Selection::default();
    let rpc = r#"{"jsonrpc":"2.0","id":9,"method":"printer.objects.subscribe","params":{"objects":{"extruder":null,"pause_resume":["is_paused"]}}}"#;
    let reply = request(&s, &l, WS, "", rpc, "", &mut sub).unwrap();
    assert!(reply.contains("\"id\":9") && !reply.contains("alpha_tune"));
    let old = sub;
    let update = request(&s, &l, NOTIFY, "", "", "", &mut sub).unwrap();
    assert_eq!(
        update,
        r#"{"jsonrpc":"2.0","method":"notify_status_update","params":[{"extruder":{"temperature":205.42,"target":205.00},"pause_resume":{"is_paused":false}},12.003]}"#
    );
    for bad in [
        rpc.replace("objects.subscribe", "print.resume"),
        rpc.replace("extruder", "machine"),
        rpc.replace("9", "9.2"),
        rpc.replace(":9", ":9,\"id\":3"),
        rpc.to_string() + "!",
    ] {
        assert_eq!(request(&s, &l, WS, "", &bad, "", &mut sub), Err(400));
        assert_eq!(old, sub);
    }
    request(
        &s,
        &l,
        WS,
        "",
        r#"{"id":1,"jsonrpc":"2.0","method":"printer.objects.subscribe","params":{"objects":{}}}"#,
        "",
        &mut sub,
    )
    .unwrap();
    assert_eq!(sub, Selection::default());
}
#[test]
fn controls_tied_to_job_and_state() {
    let (mut s, l) = data();
    let mut sub = Selection::default();
    let tune = r#"{"rule":1,"speed":75,"nozzle":206,"after":12}"#;
    assert_eq!(Parser(tune).tune(12,150), Ok([75, 206, 12, 1]));
    assert_eq!(Parser(&tune.replace("12","369")).tune(12,370),Ok([75,206,369,1]));
    assert_eq!(Parser(&tune.replace("rule\":1","rule\":3")).tune(12,370),Ok([75,206,12,3]));
    assert!(Parser(&tune.replace("12","8")).tune(1,8).is_err());
    for v in [
        tune.replace("75", "110"),
        tune.replace("75", "51"),
        tune.replace("206", "220"),
        tune.replace("12", "11"),
        tune.replace("12", "150"),
        tune.replace("75", "75,\"speed\":70"),
        tune.replace("206", "-1"),
    ] {
        assert_eq!(
            request(&s, &l, ADJUST, "", &v, "77.3.10", &mut sub),
            Err(422)
        );
    }
    for op in [ADJUST, PAUSE, RESUME, CANCEL] {
        for tag in ["", "78.3.10", "77.4.10", "77.3.11", "77.3.10.0"] {
            assert_eq!(request(&s, &l, op, "", "", tag, &mut sub), Err(409));
        }
    }
    for p in 0..=11 {
        s.job_phase = p;
        for (op, good) in [
            (ADJUST, p == 4),
            (PAUSE, p == 4),
            (RESUME, p == 6),
            (CANCEL, (1..8).contains(&p)),
        ] {
            assert_eq!(
                request(
                    &s,
                    &l,
                    op,
                    "",
                    if op == ADJUST { tune } else { "" },
                    "77.3.10",
                    &mut sub
                )
                .is_ok(),
                good
            );
        }
    }
    s.job_phase = 4;
    s.monitor = 2;
    assert!(request(&s, &l, PAUSE, "", "", "77.3.10", &mut sub).is_err());
    assert!(request(&s, &l, CANCEL, "", "", "77.3.10", &mut sub).is_ok());
    s.job_kind = 1;
    assert!(request(&s, &l, CANCEL, "", "", "77.3.10", &mut sub).is_err());
}

#[test]
fn live_z_is_incremental_and_job_bound() {
    let (s,mut l)=data();
    let mut sub=Selection::default();
    for n in [-10,-5,-1,1,5,10] {
        let text=format!("{{\"z_delta\":{n}}}");
        assert!(request(&s,&l,ADJUST,"",&text,"77.3.10",&mut sub).is_ok());
        assert_eq!(request(&s,&l,ADJUST,"",&text,"77.3.9",&mut sub),Err(409));
    }
    for body in [r#"{"z_delta":-11}"#,r#"{"z_delta":1.0}"#,r#"{"z_delta":1,"z_delta":1}"#,r#"{"z_delta":0}"#]{
        assert_eq!(request(&s,&l,ADJUST,"",body,"77.3.10",&mut sub),Err(422));
    }
    l.z_want=-5;
    let nudge=r#"{"z_delta":-5}"#;
    assert_eq!(request(&s,&l,ADJUST,"",nudge,"77.3.10",&mut sub),Err(409));
    l.z_applied=-5;l.z_low=-9;
    assert_eq!(request(&s,&l,ADJUST,"",nudge,"77.3.10",&mut sub),Err(422));
    l.z_ready=0;
    assert_eq!(request(&s,&l,ADJUST,"",nudge,"77.3.10",&mut sub),Err(409));
}

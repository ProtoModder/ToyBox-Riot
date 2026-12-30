use super::*;
fn reply(op: u32, s: &Snapshot, e: Option<&Entry>) -> String {
    let mut bytes = [0; 2304];
    let mut b = Buffer {
        dst: &mut bytes,
        len: 0,
    };
    render(&mut b, op, s, e).unwrap();
    str::from_utf8(&b.dst[..b.len]).unwrap().to_owned()
}
#[test]
fn ffi_layout() {
    assert_eq!(core::mem::size_of::<Snapshot>(), 368);
    assert_eq!(core::mem::offset_of!(Snapshot, motor_state), 312);
    assert_eq!(core::mem::size_of::<Entry>(), 204);
}
#[test]
fn live_server_and_reviewed_file() {
    let mut s = Snapshot::default();
    assert!(reply(INFO, &s, None).contains(r#""websocket_count":0"#));
    s.websockets = 1;
    assert!(reply(INFO, &s, None).contains(r#""websocket_count":1"#));
    let mut e = Entry {size: 99, modified: 88, layers: 0, name: [0; 192]};
    e.name[..7].copy_from_slice(b"x.gcode");
    let generic = reply(METADATA, &s, Some(&e));
    assert!(generic.contains(r#""thumbnails":[]"#));
    assert!(!generic.contains("estimated_time"));
    e.layers=369;
    s.file_seconds=2000;s.file_filament=98765432;s.file_z=7380000;s.file_step=20000;s.file_first=20000;
    let dynamic=reply(METADATA,&s,Some(&e));
    for field in [r#""layer_count":369"#,r#""estimated_time":2000"#,r#""object_height":73.8"#,
            r#""filament_total":987.65432"#,r#""alpha_checked":true"#]{
        assert!(dynamic.contains(field),"{field}");
    }
    assert!(!dynamic.contains(".thumbs"));
    assert!(reply(LIST,&s,Some(&e)).contains(r#""alpha_checked":true"#));
    s.job_kind=1;s.check_error=5;s.plan_line=389;
    assert!(reply(STATUS,&s,None).contains(r#""file_check":{"error":5,"line":389"#));
    let reviewed = reply(PLAN_META, &s, Some(&e));
    assert!(reviewed.contains(r#""layer_count":150"#));
    assert!(reviewed.contains(r#""relative_path":".thumbs/x.gcode.png""#));
    assert_eq!(&live::THUMBNAIL[..8], b"\x89PNG\r\n\x1a\n");
}
#[test]
fn presentation_window_is_separate_from_motor_timer() {
    let s=Snapshot{present_left:57,motor_left:297,motor_state:1,..Default::default()};
    let body=reply(STATUS,&s,None);
    assert!(body.contains(r#""present_seconds":57,"motors":{"state":"countdown","remaining":297}"#));
    assert!(reply(STATUS,&Snapshot::default(),None).contains(r#""present_seconds":0"#));
}
#[test]
fn motor_idle_telemetry() {
    for (state,left,label,value) in [
        (0,0,"unknown","null"), (1,300,"countdown","300"), (1,1,"countdown","1"),
        (1,0,"waiting","null"), (2,0,"waiting","null"), (3,0,"releasing","null"),
        (4,0,"released","null"), (5,0,"unconfirmed","null"), (6,50,"unknown","null")] {
        let s = Snapshot { motor_state:state, motor_left:left, ..Default::default() };
        let part = format!(r#""motors":{{"state":"{}","remaining":{}}}"#,label,value);
        assert!(reply(STATUS,&s,None).contains(&part));
    }
}
#[test]
fn policy_across_adapters() {
    for source in [0, 1, 2, 9] {
        let mut s = Snapshot {
            source,
            valid: 1,
            store: 1,
            ..Default::default()
        };
        let info = reply(INFO, &s, None);
        assert_eq!(info.contains("\"klippy_connected\":true"), source == 2);
        assert!(!info.contains("ready"));
        assert!(reply(STATUS, &s, None).contains("\"printing_enabled\":false"));
        for path in [
            "/printer/print/start",
            "/printer/gcode/script",
            "/server/job_queue/job",
            "/machine/reboot",
        ] {
            assert_eq!(route(true, path, true, 4), 403);
        }
        s.motion_age_ms = 5000;
        assert!(reply(INFO, &s, None).contains("disconnected"));
        assert!(reply(STATUS, &s, None).contains("\"motion_source\":\"none\""));
    }
}
#[test]
fn stale_store() {
    for age_ms in [0, 19999, 20000, u32::MAX] {
        let s = Snapshot {
            age_ms,
            store: 1,
            ..Default::default()
        };
        assert_eq!(reply(ROOTS, &s, None).contains("gcodes"), age_ms < 20000);
        assert_eq!(
            reply(INFO, &s, None).contains("file_manager"),
            age_ms < 20000
        );
        assert_eq!(
            reply(STATUS, &s, None).contains("\"link_age_ms\":null"),
            age_ms == u32::MAX
        );
    }
}
#[test]
fn routes() {
    for (p, n) in [
        ("/server/info", INFO),
        ("/alpha/status", STATUS),
        ("/alpha/homing", HOMING),
        ("/server/files/roots", ROOTS),
        ("/server/files/list?root=gcodes", LIST),
        ("/server/files/metadata?filename=ab.gcode", METADATA),
    ] {
        assert_eq!(route(false, p, true, 0), n);
        assert_eq!(route(false, p, false, 0), if n > 2 { 401 } else { n });
        assert_eq!(route(true, p, true, 2), 404);
    }
    let path = "/server/files/upload";
    assert_eq!(route(true, path, false, 2), 401);
    assert_eq!(route(true, path, true, 0), 411);
    assert_eq!(route(true, path, true, MAX_BODY), UPLOAD);
    assert_eq!(route(true, path, true, MAX_BODY + 1), 413);
    for f in ["../x.gcode", "%2fxx.g", "/bad.g", "x?.g", "a\".g", ""] {
        assert_eq!(
            route(
                false,
                &format!("/server/files/metadata?filename={f}"),
                true,
                0
            ),
            400
        );
    }
}
#[test]
fn flags_and_bounds() {
    let s = Snapshot::default();
    let mut e = Entry {
        size: 99,
        modified: 88,
        layers: 3,
        name: [0; 192],
    };
    e.name[..7].copy_from_slice(b"x.gcode");
    let msg = reply(UPLOAD, &s, Some(&e));
    assert_eq!(
        msg,
        r#"{"item":{"root":"gcodes","path":"x.gcode","modified":88,"size":99,"permissions":"r"},"action":"create_file","print_started":false,"print_queued":false}"#
    );
    let mut dst = [123; 8];
    unsafe {
        assert_eq!(alpha_render(UPLOAD, &s, &e, dst.as_mut_ptr(), 4), 0);
    }
    assert_eq!(dst[4..], [123; 4]);
    e.name[0] = b'"';
    unsafe {
        assert_eq!(alpha_render(UPLOAD, &s, &e, dst.as_mut_ptr(), 8), 0);
    }
}

#[test]
fn local_card_survives_disconnect() {
    let mut s = Snapshot {
        sd: 2,
        free: 9000000,
        limit: 6000000,
        age_ms: u32::MAX,
        ..Default::default()
    };
    assert!(reply(STATUS, &s, None).contains("\"store\":\"sd\""));
    assert!(reply(INFO, &s, None).contains("gcodes"));
    assert!(reply(ROOTS, &s, None).contains("rwd"));
    s.sd = 3;
    s.store = 1;
    s.age_ms = 0;
    assert!(!reply(ROOTS, &s, None).contains("gcodes"));
    for (p, auth, code) in [
        ("/server/files/gcodes/x.gcode", 1, REMOVE),
        ("/server/files/gcodes/x.gcode", 0, 401),
        ("/server/files/gcodes/../file.gcode", 1, 403),
        ("/printer/print/start", 1, 403),
    ] {
        assert_eq!(
            unsafe { alpha_route(2, p.as_ptr(), p.len(), auth, 0) },
            code
        );
    }
}

#[test]
fn status_never_invents_job_time() {
    for mode in 0..=4 {
        let s = Snapshot {
            monitor: mode,
            temp: 1875,
            target: 0,
            seconds: 35,
            upload_busy: 1,
            ..Default::default()
        };
        let msg = reply(STATUS, &s, None);
        assert_eq!(msg.contains("\"print_seconds\":35"), mode == 1);
        assert_eq!(
            msg.contains("\"hotend_centi_c\":1875"),
            matches!(mode, 1 | 4)
        );
        assert!(
            msg.contains("\"printing_enabled\":false")
                && msg.contains("\"motion_source\":\"none\"")
        );
    }
}

#[test]
fn job_status_is_read_only() {
    let s = Snapshot {job_phase:6, job_kind:2, progress:48, elapsed:654, remaining:702, pause_left:37, ..Default::default()};
    let r = reply(STATUS,&s,None);
    assert!(r.contains(r#""job":{"state":"paused","kind":"print","percent":48,"elapsed":654,"remaining":702,"pause_left":37}"#));
    assert!(r.contains(r#""printing_enabled":true"#));
    assert!(reply(STATUS,&Snapshot::default(),None).contains(r#""remaining":null"#));
    let fault = Snapshot {job_phase:11,job_kind:2,reason:10,first_fault:6,plan_line:12,acked:8,..Default::default()};
    assert!(reply(STATUS,&fault,None).contains(r#""job_diagnostics":{"reason":10,"first_fault":6,"plan_line":12,"acked":8}"#));
}

#[test]
fn frozen_shutdown() {
    assert_eq!(core::mem::size_of::<HeatCheck>(), 28);
    assert_eq!(core::mem::offset_of!(Snapshot, drive), 132);
    assert_eq!(core::mem::offset_of!(Snapshot, off), 224);
    assert_eq!(core::mem::offset_of!(Snapshot, intermediate), 284);
    let mut s = Snapshot {
        attempted: 1, request_ms: 400, ack_ms: 421,
        monitor: 1, drive: 0, temp: 4478,
        prior: HeatCheck { checks: 2, temp: 22000, ..Default::default() },
        off: HeatCheck { checks: 8, sample: 557, at_ms: 481, age_us: 60000,
            temp: 20984, target: 0, drive: 31 },
        ..Default::default()
    };
    let body = reply(STATUS, &s, None);
    assert!(body.contains(r#""sample":557,"hotend_centi_c":20984,"target_centi_c":0,"drive":31"#));
    assert!(body.contains(r#""drive":0,"print_seconds""#));
    assert!(body.contains(r#""prior":{"checks":2"#));
    s.off.checks = 128;
    assert!(reply(STATUS, &s, None).contains(r#""ack_ms":null,"decision":{"checks":128"#));
    s.off.checks = 32;
    assert!(reply(STATUS, &s, None).contains(r#""reading":null"#));
}

#[test]
fn shutdown_rechecks_preserve_evidence() {
    let mut s = Snapshot {
        attempted: 1, request_ms: 706693, ack_ms: 706694, rechecks: 2,
        initial: HeatCheck { checks:8, sample:833, at_ms:706752, age_us:57762, temp:21016, target:0, drive:86 },
        intermediate: HeatCheck { sample:834, at_ms:706962, age_us:60000, temp:21000, ..Default::default() },
        off: HeatCheck { sample:835, at_ms:707122, age_us:60000, temp:20984, ..Default::default() },
        ..Default::default()
    };
    let body=reply(STATUS,&s,None);
    assert!(body.contains(r#""decision":{"checks":0,"at_ms":707122"#));
    assert!(body.contains(r#""rechecks":2,"initial":{"checks":8"#));
    assert!(body.contains(r#""drive":86"#));
    assert!(body.contains(r#""intermediate":{"checks":0,"at_ms":706962"#));
    s.rechecks=1;
    s.off.checks=32;
    let failed=reply(STATUS,&s,None);
    assert!(failed.contains(r#""intermediate":null"#));
    assert!(failed.contains(r#""reading":null"#));
}

#[test]
fn tools_are_local_operations() {
    for (kind, label) in [(3, "motors_off"), (4, "filament")] {
        let s = Snapshot {job_phase:4,job_kind:kind, ..Default::default()};
        let body = reply(STATUS,&s,None);
        assert!(body.contains(&format!(r#""kind":"{}""#,label)));
        assert!(body.contains(r#""printing_enabled":false"#));
    }
}

#[test]
fn macros_are_a_local_storage_endpoint_only() {
    let p = "/alpha/macros";
    assert_eq!(route(false, p, true, 0), MACROS);
    assert_eq!(route(true, p, true, 400), MACROS);
    for len in [0, 1, 399, 400, 401, u32::MAX] {
        assert_eq!(route(true, p, false, len), 401);
        assert_eq!(route(false, p, false, len), 401);
        if len != 400 { assert_ne!(route(true, p, true, len), MACROS); }
        if len != 0 { assert_ne!(route(false, p, true, len), MACROS); }
    }
    for other in ["/alpha/macros/run", "/alpha/macros?run=1", "/alpha/macros/", "/printer/gcode/script"] {
        assert!(route(true, other, true, 400) >= 400);
    }
    assert_eq!(unsafe { alpha_route(2,p.as_ptr(),p.len(),1,0) },403);
}

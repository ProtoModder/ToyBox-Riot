use super::*;

const TEMP: &[u8] = include_bytes!("fixtures/M105.rx");
const POS: &[u8] = include_bytes!("fixtures/M114.rx");
const INFO: &[u8] = include_bytes!("fixtures/M115.rx");
const PINS: &[u8] = include_bytes!("fixtures/M119.rx");
const H: Hotend = Hotend {
    measured_centi_c: 1828,
    target_centi_c: 0,
    output: 0,
};
const P: Position = Position {
    xyze: [0; 4],
    counts: [0; 3],
};
const S: Endstops = Endstops {
    x_max: Switch::Open,
    y_max: Switch::Open,
    z_min: Switch::Open,
};
const CASES: [(Query, &[u8], Report); 5] = [
    (Query::Identity, INFO, Report::ToyboxSingle),
    (
        Query::PrintTime,
        include_bytes!("fixtures/M31.rx"),
        Report::PrintTime(0),
    ),
    (Query::Hotend, TEMP, Report::Hotend(H)),
    (Query::Position, POS, Report::Position(P)),
    (Query::Endstops, PINS, Report::Endstops(S)),
];

fn exchange(d: &mut Decoder, q: Query, data: &[u8], now: u64) -> Result<Option<Report>, Error> {
    d.begin(q, now)?;
    d.receive(data, now)
}

#[test]
fn only_information_queries() {
    assert_eq!(
        [
            Query::Identity.request(),
            Query::Hotend.request(),
            Query::Position.request(),
            Query::Endstops.request(),
            Query::PrintTime.request()
        ],
        [
            b"M115\n".as_slice(),
            b"M105\n",
            b"M114\n",
            b"M119\n",
            b"M31\n"
        ]
    );
}

#[test]
fn real_replies_at_every_boundary() {
    for (query, raw, want) in CASES {
        for at in 0..raw.len() {
            let mut d = Decoder::default();
            assert_eq!(exchange(&mut d, query, &raw[..at], 1), Ok(None));
            assert_eq!(d.readings(2), Ok(Readings::default()));
            assert_eq!(d.receive(&raw[at..], 3), Ok(Some(want)));
        }
        let mut d = Decoder::default();
        d.begin(query, 200).unwrap();
        for (i, b) in raw.iter().enumerate() {
            let result = d.receive(core::slice::from_ref(b), 200 + i as u64);
            assert_eq!(result, Ok((i + 1 == raw.len()).then_some(want)));
        }
    }
}

#[test]
fn wrong_query_and_extra_data_never_publish() {
    for (q, raw, _) in CASES {
        for (other, _, _) in CASES {
            if q != other {
                assert!(exchange(&mut Decoder::default(), other, raw, 1).is_err());
            }
        }
        for suffix in [b"ok\r\n".as_slice(), b"Error:late\n", b"!"] {
            assert_eq!(
                exchange(&mut Decoder::default(), q, &[raw, suffix].concat(), 1),
                Err(Error::Malformed)
            );
        }
    }
}

#[test]
fn no_synthetic_measurement_from_ack() {
    for (q, _, _) in CASES {
        for a in [b"ok\n".as_slice(), b"ok P15 B31\r\n"] {
            assert_eq!(
                exchange(&mut Decoder::default(), q, a, 0),
                Err(Error::AcknowledgedWithoutReport)
            );
        }
    }
}

#[test]
fn signed_coordinates_and_changed_states() {
    let mut d = Decoder::default();
    let pos = b"X:-0.08 Y:1.01 Z:233.44 E:-4.25 Count X:-10 Y:57 Z:12345\nok P3 B1\n";
    assert_eq!(
        exchange(&mut d, Query::Position, pos, 0),
        Ok(Some(Report::Position(Position {
            xyze: [-8, 101, 23344, -425],
            counts: [-10, 57, 12345]
        })))
    );
    let pins = b"Reporting endstop status\nx_max: TRIGGERED\ny_max: open\nz_min: TRIGGERED\nok\n";
    assert_eq!(
        exchange(&mut d, Query::Endstops, pins, 1),
        Ok(Some(Report::Endstops(Endstops {
            x_max: Switch::Triggered,
            y_max: Switch::Open,
            z_min: Switch::Triggered
        })))
    );
    assert_eq!(
        exchange(&mut d, Query::Hotend, b"ok T:-2.01 /120.00 @:255\n", 2),
        Ok(Some(Report::Hotend(Hotend {
            measured_centi_c: -201,
            target_centi_c: 12000,
            output: 255
        })))
    );
}

#[test]
fn reject_corrupt_reports_and_limits() {
    for bad in [
        "NaN",
        "1.1",
        "0.000",
        "-",
        "1.+2",
        "21474836.48",
        "42949672960.00",
        "--0.01",
        "1e1.00",
        "1. 0",
        "1.00 T:2.00",
    ] {
        let temp = format!("ok T:{bad} /0.00 @:0\n");
        assert_eq!(
            exchange(&mut Decoder::default(), Query::Hotend, temp.as_bytes(), 0),
            Err(Error::Malformed)
        );
    }
    for bad in [
        b"ok T:1.01 /0.00 @:256\n".as_slice(),
        b"ok T:1.01 /0.00 @:0\r \n",
        b"ok \x00\n",
        b"ok \xff\n",
    ] {
        assert_eq!(
            exchange(&mut Decoder::default(), Query::Hotend, bad, 0),
            Err(Error::Malformed)
        );
    }
    for what in [
        "y_max: open",
        "x_min: open",
        "x_max: none",
        "x_max: open:open",
    ] {
        let raw = str::from_utf8(PINS).unwrap().replace("x_max: open", what);
        assert_eq!(
            exchange(&mut Decoder::default(), Query::Endstops, raw.as_bytes(), 0),
            Err(Error::Malformed)
        );
    }
    assert_eq!(
        exchange(&mut Decoder::default(), Query::Hotend, &[b'a'; CAP + 1], 0),
        Err(Error::Overflow)
    );
}

#[test]
fn interrupted_or_late_response_locks_until_resynchronized() {
    for (q, raw, _) in CASES {
        for cut in 0..raw.len() {
            let mut d = Decoder::default();
            exchange(&mut d, Query::Hotend, TEMP, 0).unwrap();
            assert_eq!(exchange(&mut d, q, &raw[..cut], 1), Ok(None));
            assert_eq!(d.begin(Query::Identity, 1), Err(Error::Busy));
            assert_eq!(d.readings(REPLY_MS).unwrap().hotend, Some(H));
            assert_eq!(d.readings(1 + REPLY_MS), Err(Error::Timeout));
            assert_eq!(
                d.receive(&raw[cut..], 2 + REPLY_MS),
                Err(Error::Desynchronized)
            );
            assert_eq!(d.begin(q, 3 + REPLY_MS), Err(Error::Desynchronized));
            d.resynchronized();
            assert_eq!(d.readings(4 + REPLY_MS), Ok(Readings::default()));
            assert_eq!(
                exchange(&mut d, Query::Position, POS, 5 + REPLY_MS),
                Ok(Some(Report::Position(P)))
            );
            assert_eq!(d.readings(6 + REPLY_MS).unwrap().hotend, None);
        }
    }
}

#[test]
fn expiry_is_independent_no_old_values_on_reconnect() {
    let mut d = Decoder::default();
    exchange(&mut d, Query::Hotend, TEMP, 0).unwrap();
    exchange(&mut d, Query::Endstops, PINS, 1).unwrap();
    exchange(&mut d, Query::Position, POS, 2).unwrap();
    assert_eq!(
        d.readings(FRESH_MS - 1),
        Ok(Readings {
            hotend: Some(H),
            position: Some(P),
            elapsed_s: None,
            endstops: Some(S)
        })
    );
    assert_eq!(
        d.readings(FRESH_MS),
        Ok(Readings {
            hotend: None,
            position: Some(P),
            elapsed_s: None,
            endstops: Some(S)
        })
    );
    assert_eq!(d.readings(FRESH_MS + 2), Ok(Readings::default()));
    exchange(&mut d, Query::Hotend, TEMP, FRESH_MS + 3).unwrap();
    d.disconnect();
    assert_eq!(d.readings(FRESH_MS + 4), Err(Error::Desynchronized));
    d.resynchronized();
    assert_eq!(d.readings(0), Ok(Readings::default()));
    assert_eq!(
        exchange(&mut d, Query::Hotend, TEMP, 1),
        Ok(Some(Report::Hotend(H)))
    );
    assert_eq!(d.readings(0), Err(Error::Clock));
}

#[test]
fn fault_retry_reset_and_unknown_do_not_replay() {
    for (line, error) in [
        ("Error:THERMAL RUNAWAY\n", Error::Fault),
        ("!!\n", Error::Fault),
        ("start\n", Error::Reset),
        ("Resend: 4\n", Error::RetryRequested),
        ("rs 3\n", Error::RetryRequested),
        ("echo:Unknown command: M119\n", Error::Unsupported),
    ] {
        let mut d = Decoder::default();
        exchange(&mut d, Query::Hotend, TEMP, 0).unwrap();
        assert_eq!(
            exchange(&mut d, Query::Position, line.as_bytes(), 1),
            Err(error)
        );
        assert_eq!(d.readings(2), Err(Error::Desynchronized));
        assert_eq!(d.begin(Query::Position, 3), Err(Error::Desynchronized));
        d.resynchronized();
        assert_eq!(d.receive(POS, 4), Err(Error::Unsolicited));
    }
}
#[test]
fn small_bounded_state() {
    let longest = b"X:-21474836.47 Y:-21474836.47 Z:-21474836.47 E:-21474836.47 Count X:-2147483648 Y:-2147483648 Z:-2147483648\r\nok P255 B255\r\n";
    assert!(matches!(
        exchange(&mut Decoder::default(), Query::Position, longest, 1),
        Ok(Some(Report::Position(_)))
    ));
    println!(
        "Decoder size on host: {} bytes",
        core::mem::size_of::<Decoder>()
    );
    assert!(core::mem::size_of::<Decoder>() <= 320);
}

#[test]
fn timer_and_disconnect() {
    for (text, seconds) in [
        ("0s", 0),
        ("32s", 32),
        ("1m 2s", 62),
        ("2h 05m 09s", 7509),
        ("1d 2h 0m 3s", 93603),
    ] {
        let mut d = Decoder::default();
        let v = format!("echo:Print time: {text}\r\nok P15 B31\r\n");
        assert_eq!(
            exchange(&mut d, Query::PrintTime, v.as_bytes(), 2),
            Ok(Some(Report::PrintTime(seconds)))
        );
        assert_eq!(d.readings(4).unwrap().elapsed_s, Some(seconds));
        assert_eq!(d.readings(FRESH_MS + 2).unwrap().elapsed_s, None);
    }
    for text in [
        "0",
        "1h",
        "6s 6s",
        "60s",
        "3m 69s",
        "-1s",
        "1.5s",
        "123456789d 0s",
        "0s extra",
    ] {
        let v = format!("echo:Print time: {text}\r\nok\r\n");
        assert!(exchange(&mut Decoder::default(), Query::PrintTime, v.as_bytes(), 0).is_err());
    }
}
#[test]
fn panel_ffi() {
    for (code, raw, expect) in [
        (105, TEMP, [1828, 0, 0]),
        (31, include_bytes!("fixtures/M31.rx").as_slice(), [0; 3]),
        (115, INFO, [0; 3]),
        (114, POS, [0; 3]),
        (119, PINS, [0; 3]),
    ] {
        let mut out = [-1; 3];
        assert_eq!(
            unsafe { alpha_monitor_decode(code, raw.as_ptr(), raw.len(), out.as_mut_ptr()) },
            1
        );
        assert_eq!(out, expect);
        assert_eq!(
            unsafe { alpha_monitor_decode(28, raw.as_ptr(), raw.len(), out.as_mut_ptr()) },
            0
        );
    }
}

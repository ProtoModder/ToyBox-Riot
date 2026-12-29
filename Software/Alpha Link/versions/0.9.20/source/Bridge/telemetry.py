"""A bounded, read-only view of local observations and live monitor samples."""
import json
import time
from collections import deque
from datetime import datetime
from pathlib import Path

LOGS = Path(__file__).resolve().parents[2] / 'AlphaPrintLogs'
WINDOW = 3 * 60 * 60
MAX_LOG = 4 * 1024 * 1024
TERMINAL = {'complete', 'canceled', 'error'}


def number(value):
    return value if type(value) is int and abs(value) < 2**53 else None


def point(stamp, status):
    """Only copy named telemetry. Never include log text, paths or configuration."""
    mon = status['monitor']
    if mon.get('state') not in ('live', 'temperature_only'):
        return None
    actual = number(mon.get('hotend_centi_c'))
    if actual is None:
        return None
    job = status.get('job') or {}
    diag = status.get('job_diagnostics') or {}
    kind, state = job.get('kind'), job.get('state')
    if kind not in ('none', 'print', 'check', 'filament', 'motors_off', 'macro', 'present', 'jog', 'present_test'):
        kind = None
    if state not in (TERMINAL | {'idle', 'starting', 'homing', 'heating', 'running',
                                 'pausing', 'paused', 'resuming', 'stopping'}):
        state = None
    return (stamp, actual, number(mon.get('target_centi_c')), number(mon.get('drive')),
            kind, state, number(diag.get('reason')), number(job.get('percent')),
            number(status.get('uptime_ms')))


class History:
    def __init__(self, cache=None):
        self.cache = cache
        self.points = deque(maxlen=WINDOW + 1)

    def seed(self, folder=LOGS, now=None):
        now = int(time.time()) if now is None else now
        records = {}
        if self.cache and self.cache.is_file():
            try:
                with self.cache.open("rb") as f:
                    cached = json.loads(f.read(MAX_LOG))
                for row in cached:
                    if (len(row) == 9 and all(number(row[i]) is not None or row[i] is None
                                               for i in (0, 1, 2, 3, 6, 7, 8))
                            and now - WINDOW <= row[0] <= now and row[1] is not None
                            and all(isinstance(v, str) or v is None for v in row[4:6])):
                        records[row[0]] = tuple(row)
            except (OSError, ValueError, TypeError, IndexError, KeyError, RecursionError):
                pass
        try:
            files = sorted(folder.glob('*.jsonl'), key=lambda f: f.stat().st_mtime, reverse=True)
        except OSError:
            files = []
        for path in files[:12]:
            try:
                info = path.stat()
                if path.is_symlink() or info.st_mtime < now - WINDOW:
                    continue
                with path.open('rb') as src:
                    src.seek(max(0, info.st_size - MAX_LOG))
                    for line in src.read(MAX_LOG).splitlines():
                        if len(line) > 16384:
                            continue
                        try:
                            data = json.loads(line)
                            stamp = int(datetime.fromisoformat(data['observed']).timestamp())
                            if now - WINDOW <= stamp <= now:
                                row = point(stamp, data)
                                if row:
                                    records.setdefault(stamp, row)
                        except (ValueError, TypeError, KeyError, AttributeError, OverflowError, RecursionError):
                            continue
            except OSError:
                continue
        self.points.extend(records[t] for t in sorted(records))

    def save(self, rows):
        if self.cache and rows:
            cutoff = int(time.time()) - WINDOW
            rows = [r for r in rows if r[0] >= cutoff]
            temp = self.cache.with_suffix('.tmp')
            with temp.open('w', encoding='utf8') as out:
                json.dump(rows, out, separators=(',', ':'))
            temp.replace(self.cache)

    def observe(self, status):
        row = point(int(time.time()), status)
        if row:
            while self.points and self.points[0][0] < row[0] - WINDOW:
                self.points.popleft()
            if self.points and row[0] == self.points[-1][0]:
                self.points.pop()
            self.points.append(row)

    def snapshot(self, after=0):
        now = int(time.time())
        samples, changes = [], []
        previous = None
        for row in self.points:
            t, temp, target, drive, kind, state, reason, percent, uptime = row
            if not now - WINDOW <= t <= now:
                continue
            # Mark interruptions and reboots so the graph never interpolates across them.
            split = previous is None or t - previous[0] > 12 or (
                uptime is not None and previous[-1] is not None and uptime < previous[-1])
            if t > after:
                samples.append((t, temp, target, drive, split))
            if kind and state and kind != 'none' and state != 'idle':
                if split or previous[4:6] != row[4:6]:
                    changes.append((t, kind, state, reason, percent, split or previous[5] == "idle"))
            previous = row
        return dict(now=now, samples=samples, changes=changes[-200:])

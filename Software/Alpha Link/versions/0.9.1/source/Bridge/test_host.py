"""Offline host tests. Uses a temporary library and synthetic panel replies."""
import asyncio
import json
import tempfile
import time
from pathlib import Path
from datetime import datetime
from unittest.mock import patch

from aiohttp.test_utils import TestClient, TestServer
import bridge
import sdweb
from telemetry import History, WINDOW

HOST = {'Host': '127.0.0.1:8766'}
SAMPLE = {
    'firmware': '0.8.7-tools', 'mode': 'review', 'uptime_ms': 35000,
    'monitor': dict(state='live', drive=80, target_centi_c=20000, hotend_centi_c=19232),
    'job': dict(kind='filament', state='heating', percent=0),
    'shutdown': {'off': dict(rechecks=2, decision=dict(reading=dict(drive=0, target_centi_c=0)))},
    'private': 'excluded'
}


def test_cache(folder):
    now = int(time.time())
    history = History(folder/'history.json')
    with (folder/'sample.jsonl').open('w') as stream:
        for dt in [-WINDOW-5, -42, -41, -22, -21, 10]:
            data = {**SAMPLE, 'observed': datetime.fromtimestamp(now + dt).isoformat()}
            if dt == -21:
                data['uptime_ms'] = 500
            print(json.dumps(data), file=stream)
        stream.write('{"partial":')
    history.seed(folder, now)
    snap = history.snapshot()
    assert [r[4] for r in snap['samples']] == [True, False, True, True]
    assert len(history.snapshot(now-42)['samples']) == 3
    assert len(snap['changes']) == 3
    history.save(list(history.points))
    assert 'excluded' not in history.cache.read_text()
    loaded = History(history.cache)
    loaded.seed(folder/'absent', now)
    assert loaded.snapshot()['samples'] == snap['samples']
    print('PASS bounded history, gaps, restart, incremental fetch, cached samples')


class Reply:
    status = 200
    data = json.dumps(dict(result=SAMPLE)).encode()
    content_length = len(data)

    async def __aenter__(self):
        self.content = self
        return self

    async def __aexit__(self, *args):
        pass

    async def readexactly(self, length):
        return self.data


class Client(Reply):
    reads = 0

    def __init__(self, headers, timeout):
        assert headers == {}

    def get(self, url, allow_redirects):
        assert not allow_redirects and url.endswith('/alpha/status')
        Client.reads += 1
        return Reply()


async def check(ip):
    return True


async def run(root):
    test_cache(root)
    ui = root/'Bridge'
    ui.mkdir()
    (root/'Alpha Moon - Review Only.json').write_text(json.dumps(
        {'print_host': 'http://'+bridge.CONFIG['printer_ip']+':7125'}))
    desk = bridge.Desk(root/'temp-library')
    desk.seen, desk.version = time.monotonic(), SAMPLE['firmware']
    with patch.object(sdweb, 'ROOT', ui), patch.object(sdweb, 'ClientSession', Client), patch.object(bridge, 'is_printer', check):
        admin, panel = desk.apps()
        async with TestClient(TestServer(admin)) as client, TestClient(TestServer(panel)) as device:
            for url in ['/history','/monitor','/ui/desk.js','/ui/paths.js']:
                assert (await client.get(url)).status == 403
                assert (await device.get(url)).status == 404
                r = await client.get(url, headers=HOST)
                assert r.status == 200 and b'excluded' not in await r.read()
            a, b = await asyncio.gather(*(client.get('/monitor', headers=HOST) for _ in range(2)))
            values = await a.json()
            assert values == await b.json() and Client.reads == 1
            assert values['job']['kind'] == 'filament' and values['shutdown']['drive'] == 0
            assert (await client.get('/ui/settings.json', headers=HOST)).status == 404
            assert (await client.get('/files/unknown/download', headers=HOST)).status == 404
            assert (await client.get('/history?after=bad', headers=HOST)).status == 400
            desk.seen = None
            assert (await client.get('/monitor', headers=HOST)).status == 503
    print('PASS shared sampler, private fields, local routes, labelling, stale panel rejection')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as folder:
        asyncio.run(run(Path(folder)))

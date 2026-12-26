"""No device access. Exercise loopback, paired-panel guards and ALM1."""
import asyncio
import json
from pathlib import Path
import struct
import tempfile
import time
from unittest.mock import patch
import zlib

from aiohttp import web, ClientSession
from aiohttp.test_utils import TestClient, TestServer
import bridge
import macros

HOST = '127.0.0.1:8766'
HEADERS = {'Host': HOST, 'Origin': 'http://'+HOST, 'X-Api-Key': 'example-only'}


def check_wire():
    items = macros.defaults()
    packet = macros.encode(items, 0)
    assert len(packet) == 400 and macros.decode(packet) == dict(items=items, revision=0, crc='5524b77d')
    for k in (0, 8, 31, 33, 36, 37, 38, 39, 40, 395):
        bad = bytearray(packet)
        bad[k] = 255
        struct.pack_into('<I', bad, 396, zlib.crc32(bad[:396]))
        try:
            macros.decode(bad)
        except ValueError:
            continue
        raise AssertionError(k)
    print('PASS C fixture checksum, canonical padding, bounds and invalid opcodes')


async def local(root):
    desk = bridge.Desk(root)
    desk.seen = time.monotonic()
    desk.version = '0.8.7-tools'
    async def unexpected(*args):
        raise AssertionError('Must not contact an old printer')
    with patch('bridge.is_printer', unexpected), patch('sdweb.routes', return_value=[]):
        admin, panel = desk.apps()
    async with TestClient(TestServer(admin)) as c, TestClient(TestServer(panel)) as private:
        assert (await private.get('/macros')).status == 404
        assert (await c.get('/macros/sd', headers=HEADERS)).status == 503
        assert (await c.post('/macros/run', headers=HEADERS)).status == 404
        saved = await (await c.get('/macros', headers=HEADERS)).json()
        assert saved['revision'] == 0 and saved['items'] == macros.defaults()
        item = {'name':'Custom', 'steps':[{'op':'load', 'seconds':20, 'mm':3}]}
        body = {'items':[item], 'revision':0}
        for k in HEADERS:
            h = {key:v for key,v in HEADERS.items() if key != k}
            assert (await c.post('/macros', headers=h, json=body)).status == 403
        for bad in [dict(op='G28'),dict(op='home', gcode='G1 X40'),dict(op='home', mm=0),
                    dict(op='load',seconds=61,mm=1),dict(op='purge',seconds=10,mm=6),
                    dict(op='unload',seconds=20,mm=True),dict(op='load',seconds=15,mm=1,target=260)]:
            payload = dict(revision=0,items=[dict(name='Test',steps=[bad])])
            assert (await c.post('/macros', headers=HEADERS,json=payload)).status == 400
        for steps in [['cool','park'],['release','cool'],['cool']*7,[]]:
            payload = dict(revision=0,items=[dict(name='Test',steps=[dict(op=o) for o in steps])])
            assert (await c.post('/macros',headers=HEADERS,json=payload)).status == 400
        assert (await c.post('/macros',headers=HEADERS,json=body)).status == 200
        assert (await c.post('/macros',headers=HEADERS,json=body)).status == 409
        assert macros.Drafts(root).read() == dict(previous=macros.defaults(),items=[item],revision=1)
        assert (await c.post('/macros/sd',headers=HEADERS,json=body)).status == 400
        assert (await c.post('/macros/sd',headers=HEADERS,
                             json=dict(revision=1,sdRevision=0,crc='5524b77d'))).status == 503
    print('PASS local persistence and prior set, host, origin, old firmware, stale tab, no web run')


async def transfer():
    status = dict(firmware=macros.VERSION, mode='review', printing_enabled=False, sd=dict(state='ready'),
                  job=dict(state='idle'), upload_busy=False,
                  monitor=dict(state='live',drive=0,target_centi_c=0,hotend_centi_c=2510,print_seconds=0))
    packet = macros.encode(macros.defaults(), 3)
    writes = []
    corrupt = False

    async def query(req):
        return web.json_response(dict(result=status))

    async def sd(req):
        nonlocal packet
        if req.method == 'POST':
            base = macros.decode(packet)
            assert req.content_type == 'application/octet-stream'
            assert req.headers['X-Alpha-Base'] == base['crc']
            value = macros.decode(await req.read())
            assert base['revision'] == value['revision']
            writes.append(value)
            packet = macros.encode(value['items'],base['revision']+1)
            if corrupt:
                return web.Response(body=packet[:-1])
        return web.Response(body=packet)

    app = web.Application()
    app.add_routes([web.get('/alpha/status',query),web.get('/alpha/macros',sd),web.post('/alpha/macros',sd)])
    async with TestServer(app) as server, ClientSession() as c:
        url = str(server.make_url('/')).rstrip('/')
        status['firmware'] = '0.9.0-macros'
        assert (await macros.transfer(c,url,version='0.9.0-macros'))['revision']==3
        try:
            await macros.transfer(c,url,version=macros.VERSION)
            assert False
        except web.HTTPServiceUnavailable:
            pass
        status['firmware'] = macros.VERSION
        original = await macros.transfer(c,url)
        expected = (3,original['crc'])
        draft = macros.defaults()[2:5]
        for obj,key,bad in [(status,'upload_busy',True),(status['monitor'],'drive',1),
                            (status['monitor'],'target_centi_c',20500),(status['job'],'state','printing'),
                            (status['monitor'],'state','lost'),(status['monitor'],'print_seconds',10)]:
            old = obj[key]
            obj[key] = bad
            try:
                await macros.transfer(c,url,draft,expected)
                assert False
            except web.HTTPConflict:
                obj[key] = old
        assert not writes
        saved = await macros.transfer(c,url,draft,expected)
        assert saved['items'] == draft and saved['revision'] == 4
        try:
            await macros.transfer(c,url,[],expected)
            assert False
        except web.HTTPConflict:
            pass
        assert len(writes) == 1
        corrupt = True
        try:
            await macros.transfer(c,url,[],(4,saved['crc']))
            assert False
        except web.HTTPBadGateway:
            pass
        assert len(writes) == 2
    print('PASS simulated SD read, compare, save, verified reply, stale write, busy/heat guards, corrupt reply')


if __name__ == '__main__':
    check_wire()
    with tempfile.TemporaryDirectory() as d:
        asyncio.run(local(Path(d)))
    asyncio.run(transfer())

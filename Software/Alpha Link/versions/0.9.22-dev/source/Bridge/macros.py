"""Loopback editor and fixed-size ALM1 storage protocol. No run operation."""
import asyncio
import json
import os
import re
import struct
import zlib
from pathlib import Path

from aiohttp import ClientError, ClientSession, ClientTimeout, web

VERSION = '0.9.22-dev'
COMPATIBLE = ('0.9.0-macros', '0.9.1-macros', '0.9.2-macros', '0.9.3-macros', '0.9.4-macros', '0.9.5-macros', '0.9.6-macros', '0.9.7-macros', '0.9.8-macros', '0.9.9-moon', '0.9.10-bridge', '0.9.11-present', '0.9.12-check', '0.9.13-sd', '0.9.15-motion', '0.9.16-moon', '0.9.17-log', '0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10',VERSION)  # ALM1 storage format
OPS = ('home', 'release', 'preheat', 'load', 'unload', 'purge', 'park', 'cool')
NAMES = ('Home all', 'Motors off', 'Preheat PLA', 'Load filament',
         'Unload filament', 'Purge nozzle', 'Park head', 'Cooldown')
HEATED = OPS[2:6]
FEEDS = OPS[3:6]
SIZE = 400
PROFILE = Path(os.environ.get("ALPHA_DESK_DATA",Path(__file__).resolve().parents[1])) / 'Alpha Moon - Review Only.json'


def initial(op):
    step = {'op': op}
    if op in HEATED:
        step['seconds'] = 30 if op == 'purge' else 60
    if op in FEEDS:
        step['mm'] = 2 if op == 'purge' else 5
    return step


def defaults():
    return [dict(name=name, steps=[initial(op)]) for name, op in zip(NAMES, OPS)]


def require(ok, message='Invalid macro data'):
    if not ok:
        raise ValueError(message)


def integer(n, low, high):
    return type(n) is int and low <= n <= high


def encode(items, revision):
    require(integer(revision, 0, 0xffffffff))
    require(type(items) is list and len(items) <= 8, 'Up to eight macros fit on the panel')
    packet = bytearray(SIZE)
    struct.pack_into('<4sII', packet, 0, b'ALM1', revision, len(items))
    seen = set()
    for slot, item in enumerate(items):
        require(type(item) is dict and set(item) == {'name', 'steps'})
        name, steps = item['name'], item['steps']
        require(isinstance(name, str) and re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9 _-]{0,18}', name)
                and name[-1] != ' ', 'Use a short panel name starting with a letter or digit')
        require(name not in seen, 'Macro names must be unique')
        seen.add(name)
        require(type(steps) is list and 1 <= len(steps) <= 6, 'Choose one to six steps')
        offset = 12 + 48 * slot
        struct.pack_into('<20sB', packet, offset, name.encode('ascii'), len(steps))
        for i, step in enumerate(steps):
            require(type(step) is dict and step.get('op') in OPS, 'Unknown action')
            op = step['op']
            require(step.keys() == initial(op).keys(), 'Unexpected step settings')
            require(op not in ('home', 'park') or not i, 'Home and park must come first')
            require(op != 'release' or i == len(steps)-1, 'Motors off must come last')
            if op in FEEDS:
                require(integer(step['mm'], 1, 5), 'Choose 1 to 5 mm per tap')
            if op in HEATED:
                require(integer(step['seconds'], 10, 60), 'Choose 10 to 60 seconds')
            struct.pack_into('<BBB', packet, offset + 24 + 4*i, OPS.index(op)+1,
                             step.get('mm', 0), step.get('seconds', 0))
    struct.pack_into('<I', packet, SIZE-4, zlib.crc32(packet[:-4]))
    return bytes(packet)


def decode(packet):
    require(len(packet) == SIZE)
    magic, revision, count = struct.unpack_from('<4sII', packet)
    crc = struct.unpack_from('<I', packet, SIZE-4)[0]
    require(magic == b'ALM1' and count <= 8 and crc == zlib.crc32(packet[:-4]))
    items = []
    for slot in range(count):
        offset = 12 + 48 * slot
        raw, n = struct.unpack_from('<20sB', packet, offset)
        require(1 <= n <= 6)
        steps = []
        for i in range(n):
            code, mm, seconds = struct.unpack_from('<BBB', packet, offset + 24 + 4*i)
            require(1 <= code <= len(OPS))
            step = initial(OPS[code-1])
            if 'seconds' in step:
                step['seconds'] = seconds
            if 'mm' in step:
                step['mm'] = mm
            steps.append(step)
        items.append(dict(name=raw.split(b'\0')[0].decode('ascii'), steps=steps))
    require(encode(items, revision) == packet)  # includes padding, unused fields and slots
    return dict(items=items, revision=revision, crc=f'{crc:08x}')


class Drafts:
    """A save and its previous revision move together, independently of the card."""
    def __init__(self, root):
        self.path = root / 'macros.json'

    def read(self):
        if not self.path.exists():
            return dict(revision=0, items=defaults(), previous=None)
        try:
            state = json.loads(self.path.read_text('utf8'))
            require(set(state) == {'items', 'previous', 'revision'})
            encode(state['items'], state['revision'])
            encode(state['previous'], 0)
            return state
        except (ValueError, TypeError, KeyError, OSError):
            raise web.HTTPConflict(text='Cannot read macros.json. Your file has been preserved.')

    def save(self, state, items):
        revision = state['revision'] + 1
        encode(items, revision)
        changed = dict(items=items, revision=revision, previous=state['items'])
        path = self.path.with_suffix('.tmp')
        try:
            with path.open('w', encoding='utf8') as f:
                json.dump(changed, f, indent=2)
                f.flush()
                os.fsync(f.fileno())
            path.replace(self.path)
        except OSError:
            raise web.HTTPInsufficientStorage(text='Cannot save the local macro file')
        return changed


async def transfer(client, target, draft=None, expected=None, version=VERSION):
    async def read(path, limit, **options):
        method = 'POST' if 'data' in options else 'GET'
        async with client.request(method, target+path, allow_redirects=False, **options) as r:
            if r.status == 409:
                raise web.HTTPConflict(text='Panel busy or changed. Read the SD card again.')
            if r.status != 200:
                raise web.HTTPBadGateway(text=f'Panel rejected the transfer ({r.status}). Read the card again.')
            buf = bytearray()
            async for part in r.content.iter_chunked(1024):
                require(len(buf)+len(part) <= limit)
                buf.extend(part)
            return bytes(buf)

    status = json.loads(await read('/alpha/status', 32768))['result']
    if (version not in COMPATIBLE or status['firmware'] != version or status['mode'] != 'review'
            or status['printing_enabled'] is not False or status['sd']['state'] != 'ready'):
        raise web.HTTPServiceUnavailable(text='Compatible firmware and a ready SD card are required.')
    mon = status['monitor']
    if (status['upload_busy'] is not False or status['job']['state'] != 'idle'
            or mon['state'] != 'live' or mon['target_centi_c'] != 0 or mon['drive'] != 0
            or mon['print_seconds'] != 0 or not integer(mon['hotend_centi_c'], 500, 21999)):
        raise web.HTTPConflict(text='Wait for an idle printer with the heater off.')
    path = '/alpha/macros'
    actual = decode(await read(path, SIZE))
    if draft is None:
        return actual
    if (actual['revision'], actual['crc']) != expected:
        raise web.HTTPConflict(text='SD macros changed. Review the latest copy before syncing.')
    if actual['items'] == draft:
        return actual
    if actual['revision'] == 0xffffffff:
        raise web.HTTPConflict(text='SD revision limit reached.')
    sent = encode(draft, actual['revision'])
    wanted = encode(draft, actual['revision']+1)
    reply = await read(path, SIZE, data=sent, headers={
        'Content-Type': 'application/octet-stream', 'X-Alpha-Base': actual['crc']})
    if reply != wanted:
        raise web.HTTPBadGateway(text='Save could not be verified. Read the card before retrying.')
    return decode(reply)


def routes(desk, ip, check):
    drafts = Drafts(desk.library.root)
    lock = asyncio.Lock()

    async def edit(req):
        card = req.path.endswith('/sd')
        writing = req.method == 'POST'
        body = {}
        if writing:
            if req.headers.get('Origin') != 'http://'+req.host:
                raise web.HTTPForbidden()
            if req.content_type != 'application/json' or not req.content_length or req.content_length > 8192:
                raise web.HTTPBadRequest(text='Expected a small JSON document')
            try:
                body = json.loads(await req.read())
                fields = {'revision', 'sdRevision', 'crc'} if card else {'revision', 'items'}
                require(type(body) is dict and set(body) == fields)
                require(integer(body['revision'], 0, 0xffffffff))
                if card:
                    require(integer(body['sdRevision'], 0, 0xffffffff))
                    require(isinstance(body['crc'], str) and re.fullmatch('[0-9a-f]{8}', body['crc']))
                else:
                    encode(body['items'], body['revision'])
            except (ValueError, RecursionError) as err:
                raise web.HTTPBadRequest(text=str(err))
        async with lock:
            state = drafts.read()
            if writing and state['revision'] != body['revision']:
                raise web.HTTPConflict(text='Draft changed in another tab. Reload to review it.')
            if not card:
                if writing:
                    state = drafts.save(state, body['items'])
                    desk.note('Saved macros on this PC')
                return web.json_response(dict(**state, defaults=defaults(), firmware=VERSION, compatible=COMPATIBLE))
            version = desk.version
            if not desk.snapshot()['link']['recent'] or version not in COMPATIBLE or not await check(ip):
                raise web.HTTPServiceUnavailable(text='Waiting for the paired macro firmware.')
            target = f'http://{ip}:7125'
            try:
                config = json.loads(PROFILE.read_text('utf8'))
                require(config['print_host'] == target)
                headers = {'X-Api-Key': config['printhost_apikey']}
                async with ClientSession(headers=headers, timeout=ClientTimeout(total=10)) as c:
                    result = await transfer(c, target, state['items'] if writing else None,
                                            (body['sdRevision'], body['crc']) if writing else None, version)
            except (ClientError, asyncio.TimeoutError, OSError, ValueError, TypeError, KeyError,
                    AttributeError, RecursionError):
                raise web.HTTPBadGateway(text='Unable to verify the panel response. Read the card again.')
            if writing:
                desk.note('Verified macro set on the panel')
            return web.json_response(result)

    return [verb(path, edit) for path in ('/macros', '/macros/sd') for verb in (web.get, web.post)]

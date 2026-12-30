"""Alpha Link 0.9.22-dev. Separate loopback UI and printer-only storage adapter."""
import struct, sys, shutil, ctypes
import asyncio, ipaddress, json, logging, os, re, time, secrets
from pathlib import Path
from logging.handlers import RotatingFileHandler
from collections import deque
from aiohttp import web
from telemetry import History
from library import Library, ID, LIMIT

ROOT=Path(__file__).resolve().parent
DATA=Path(os.environ.get("ALPHA_DESK_DATA",ROOT))
CONFIG=json.loads((DATA/'settings.json').read_text())
HOST=CONFIG['ethernet']
PORT=CONFIG['port']
ADMIN='127.0.0.1'
WEB=8766
NET=ipaddress.ip_network(HOST+'/'+str(CONFIG.get('prefix',24)),strict=False)
events=logging.getLogger('alpha.desk')
events.setLevel(logging.INFO)
def mac_ok(text,ip,mac):
    return any(len(parts)>=2 and parts[0]==ip and parts[1].lower().replace('-',':')==mac.lower()
               for parts in (line.split() for line in text.splitlines()))

def ipv4_rows(f,layout):
    # Windows IP Helper, DWORD-aligned MIB_IPADDRTABLE / MIB_IPNETTABLE.
    # Recheck the size if the local neighbor table changed between calls.
    n=ctypes.c_uint32(0)
    for _ in range(3):
        if n.value>4194304:raise ValueError('Unexpected IP table size')
        data=ctypes.create_string_buffer(n.value) if n.value else None
        error=f(data,ctypes.byref(n),False)
        if error==122:continue
        if error or not data:raise OSError(error,'IP Helper unavailable')
        count=struct.unpack_from('<I',data)[0]
        row=struct.Struct(layout)
        if 4+count*row.size>len(data):raise ValueError('Truncated IP table')
        return row.iter_unpack(data.raw[4:4+count*row.size])
    raise OSError('IP table is changing')

def local_neighbor(ip):
    # Read the same local tables as arp.exe without a subprocess per request.
    # No network probe. Fail closed on any lookup or interface mismatch.
    api=ctypes.windll.iphlpapi
    addr=ipaddress.IPv4Address(HOST).packed
    wanted=ipaddress.IPv4Address(ip).packed
    mac=bytes.fromhex(CONFIG['printer_mac'].replace(':','').replace('-',''))
    indices={idx for a,idx in ipv4_rows(api.GetIpAddrTable,'<4sI16x') if a==addr}
    return any(idx in indices and kind in (3,4) and n==6 and a==wanted and hw[:6]==mac
               for idx,n,hw,a,kind in ipv4_rows(api.GetIpNetTable,'<II8s4sI'))

async def is_printer(ip):
    if ipaddress.ip_address(ip) not in NET or ip==HOST:return False
    if CONFIG.get('printer_ip') and CONFIG['printer_ip']!=ip:return False
    try:
        return await asyncio.wait_for(asyncio.to_thread(local_neighbor,ip),2)
    except (OSError,ValueError,KeyError,AttributeError,struct.error,asyncio.TimeoutError):
        return False


THEMES=json.loads((ROOT/'themes.json').read_text('utf8'))
assert [t['id'] for t in THEMES]==list(range(50))
def valid_prefs(obj):
    return (isinstance(obj,dict) and set(obj)=={'web','panel','linked'} and
            type(obj['linked']) is bool and all(type(obj[k]) is int and 0<=obj[k]<len(THEMES) for k in ('web','panel'))
            and (not obj['linked'] or obj['panel']==obj['web']))
def read_prefs(path):
    try:
        current=json.loads(path.read_text('utf8'))
        if valid_prefs(current):return current
    except (OSError,ValueError):pass
    return {'web':0,'panel':0,'linked':True}

WIRE=struct.Struct('<III192s')
def relative(item):
    # Immutable identity survives archive, duplicate slicer names and restarts.
    stem,ext=item['name'].rsplit('.',1)
    slug=re.sub('[^A-Za-z0-9_-]+','_',stem)[:160] or 'part'
    return f"{item['id']}_{slug}.{ext.lower()}"
def packed(item):
    return WIRE.pack(item['size'],item['uploaded']//10**9,int(item['layers'] or 0),relative(item).encode('ascii'))

class Desk:
    def __init__(self,root):
        self.history=History(Path(root)/'temperature-history.json')
        self.library=Library(root)
        self.pref_file=Path(root)/'appearance.json'
        self.look=read_prefs(self.pref_file)
        self.seen=None
        self.count=0
        self.events=deque(maxlen=24)
        self.touch=None
        self.last=None
        self.remote=None
        self.version=''
        self.note('Library opened')
    def note(self,msg):
        self.events.appendleft([time.strftime('%H:%M:%S'),msg])
        events.info('%s',msg)
    def snapshot(self):
        age=int(time.monotonic()-self.seen) if self.seen is not None else None
        return dict(remote=self.remote,printer=CONFIG['printer_ip'],listener=f'{HOST}:{PORT}',events=list(self.events),
                    link=dict(count=self.count,last=self.last,age=age,recent=age is not None and age<20,
                    touch=self.touch,version=self.version),files=self.library.files,appearance=self.look.copy(),mode='review',
                    bench=self.library.root.name=='bench-library')
    async def panel(self,req):
        if ('Origin' in req.headers or req.host!=HOST or req.headers.get('User-Agent')!='AlphaLink/1'
            or not await is_printer(req.remote)): raise web.HTTPForbidden()
        modern=req.path=='/alpha-link/v2'
        fields=req.headers.getall('X-Alpha-UI',[])
        parts=fields[0].split(',') if len(fields)==1 else []
        if len(parts)!=(7 if modern else 6) or not all(re.fullmatch('[0-9]{1,6}',s) for s in parts):raise web.HTTPBadRequest()
        page,taps,hits,custom,bus,step,*saved=map(int,parts)
        if page>(6 if modern else 4) or hits>15 or custom>1 or bus>1 or step>3 or sum(saved)>1:raise web.HTTPBadRequest()
        choice=req.headers.get('X-Alpha-File','')
        index=req.headers.get('X-Alpha-Page','0')
        if not re.fullmatch('[0-9]{1,3}',index) or choice and not ID.fullmatch(choice):raise web.HTTPBadRequest()
        self.touch=dict(screen=('Home','Network','Touch test','Device info','Calibration','Files','Details')[page],
                        taps=taps,targets=hits.bit_count(),custom=bool(custom),adc=bool(bus),step=step+1 if page==4 else None,saved=bool(sum(saved)))
        if page==0 and req.headers.get('X-Alpha-Monitor')=='1':self.touch['screen']='Print status'
        seen=req.headers.get('X-Alpha-Seen','')
        if modern and re.fullmatch(r'[0-9]{1,4},(?:[0-9a-f]{16})?',seen):
            total,first=seen.split(',')
            self.touch.update(received=int(total),first=first)
        if self.seen is None or time.monotonic()-self.seen>=20:self.note('Display connected')
        self.seen=time.monotonic()
        self.count+=1
        self.last=time.strftime('%H:%M:%S')
        self.version='0.3.0' if modern else '0.2.0'
        skins=0
        if modern and 'X-Alpha-Theme' in req.headers:
            value=req.headers['X-Alpha-Theme']
            skins={'49':49,'50':50}.get(req.headers.get('X-Alpha-Skins'),25)
            if not re.fullmatch('[0-9]{1,2}',value) or int(value)>=skins:raise web.HTTPBadRequest()
            self.touch.update(theme=int(value),skins=skins)
            self.version='0.5.0' if skins>=49 else '0.4.0'
        if self.touch is not None:self.touch['source']='SD card' if req.headers.get('X-Alpha-View')=='1' else 'Laptop'
        data=self.library.frame(int(index),choice) if modern else b'ALPHA-LINK-1\n'
        if self.version=='0.5.0' and req.headers.get('X-Alpha-Version') in ('0.6.0','0.6.1','0.7.0','0.7.1','0.8.0','0.8.1','0.8.2','0.8.3-diag','0.8.4-diag','0.8.5-diag','0.8.6-diag','0.8.7-tools','0.8.8-tools','0.9.0-macros','0.9.1-macros','0.9.2-macros','0.9.3-macros','0.9.4-macros','0.9.5-macros','0.9.6-macros','0.9.7-macros','0.9.8-macros','0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'):
            self.version=req.headers['X-Alpha-Version']
            build=req.headers.get('X-Alpha-Build','')
            if re.fullmatch('[0-9a-f]{8}',build):
                self.touch['build']=build
        if skins:
            tid=self.look['panel']
            # Keep an older panel on its current supported skin until it upgrades.
            if tid>=skins:tid=self.touch['theme']
            data=data[:10]+bytes((tid,255-tid))+data[12:]
        writable=len(self.library.items)<1000 and shutil.disk_usage(self.library.root).free>LIMIT+256*1024*1024
        return web.Response(body=data,headers={'Cache-Control':'no-store','X-Alpha-Store':str(int(writable))})
    async def store(self,req):
        if ('Origin' in req.headers or req.host!=HOST or req.headers.get('User-Agent')!='AlphaStore/1'
            or 'Content-Encoding' in req.headers or 'Transfer-Encoding' in req.headers
            or not await is_printer(req.remote)): raise web.HTTPForbidden()
        if req.method=='POST':
            if not req.content_length:raise web.HTTPLengthRequired()
            try:item=await self.library.upload(req,native=True)
            except OSError:raise web.HTTPInsufficientStorage()
            self.note('Native upload saved for review'+(' · print request ignored' if item['printIgnored'] else ''))
            return web.Response(body=packed(item))
        if 'name' in req.match_info:
            name=req.match_info['name']
            item=self.library.items.get(name[:16])
            if not item or item['archived'] or relative(item)!=name:raise web.HTTPNotFound()
            return web.Response(body=packed(item))
        return web.Response(body=b''.join(map(packed,self.library.visible)))
    async def status(self,req):return web.json_response(self.snapshot())
    async def upload(self,req):
        try:item=await self.library.upload(req)
        except (web.HTTPException,ConnectionError):
            self.note('Upload interrupted or rejected')
            raise
        self.note('Saved for review'+(' · print request ignored' if item['printIgnored'] else ''))
        return web.json_response(dict(done=True,files={'local':dict(name=item['name'],path=item['name'],origin='local')},
                                     id=item['id'],printing=False,message='Saved for review'),status=201)
    async def apply_look(self,req):
        if not req.content_length or req.content_length>256 or req.content_type!='application/json':
            raise web.HTTPBadRequest()
        try:choice=await req.json()
        except (ValueError,UnicodeError):raise web.HTTPBadRequest()
        if not valid_prefs(choice):raise web.HTTPBadRequest()
        tmp=self.pref_file.with_suffix('.tmp')
        with tmp.open('w',encoding='utf8') as stream:
            json.dump(choice,stream)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(tmp,self.pref_file)
        self.look=choice
        self.note('Appearance saved')
        return web.json_response(self.look)
    async def thumbnail(self,req):
        key=req.match_info['id']
        if key not in self.library.tiles:raise web.HTTPNotFound()
        return web.FileResponse(self.library.root/key/'thumb.png')
    async def change(self,req):
        key=req.match_info['id']
        if key not in self.library.items:raise web.HTTPNotFound()
        archive=req.match_info['action']=='archive'
        self.library.archive(key,archive)
        self.note('File archived' if archive else 'File restored')
        return web.json_response(dict(ok=True))
    def apps(self):
        @web.middleware
        async def local(req,handler):
            if req.host!=f'{ADMIN}:{WEB}':raise web.HTTPForbidden()
            origin=req.headers.get('Origin')
            if origin and origin!='http://'+req.host:raise web.HTTPForbidden()
            if req.headers.get('Sec-Fetch-Site')=='cross-site': raise web.HTTPForbidden()
            if req.method=='POST' and req.headers.get('X-Api-Key')!='example-only':
                raise web.HTTPForbidden(text='Set the local Orca API key to example-only')
            res=await handler(req)
            res.headers['Cache-Control']='no-store'
            res.headers['X-Content-Type-Options']='nosniff'
            res.headers['Content-Security-Policy']="default-src 'none'; style-src 'self' 'unsafe-inline'; script-src 'self'; font-src 'self'; connect-src 'self'; img-src 'self'; frame-ancestors 'none'; base-uri 'none'"
            return res
        async def home(req):return web.Response(text=(ROOT/'dashboard.html').read_text('utf8'),content_type='text/html')
        async def asset(req):
            name=req.match_info['name']
            if name in ('theme.css','theme.js','themes.json'):return web.FileResponse(ROOT/name)
            image=re.fullmatch(r'(panel|motif)(0|[1-9][0-9]?)\.png',name)
            if name in ('idle49.png','print49.png') or (image and int(image[2])<len(THEMES)):
                return web.FileResponse(ROOT/'Art'/name)
            raise web.HTTPNotFound()
        async def ui(req):
            name=req.match_info['name']
            if name in ('operations.js','operations.css','plate.js','plate.css','calibration.js','calibration.css','tune.js','tune.css','commands.js','commands.css'):return web.FileResponse(ROOT/'Web'/name)
            if name not in ('desk.css','desk.js','macros.css','macros.js','chart.js','viewer.js','paths.js','manrope.ttf','alpha.svg','toybox-riot.svg','OFL.txt'):
                raise web.HTTPNotFound()
            return web.FileResponse(ROOT/'Web'/name)
        async def history(req):
            cursor=req.query.get('after','0')
            if not re.fullmatch('[0-9]{1,11}',cursor):raise web.HTTPBadRequest()
            return web.json_response(self.history.snapshot(int(cursor)))
        async def download(req):
            key=req.match_info['id']
            if not ID.fullmatch(key) or key not in self.library.items:
                raise web.HTTPNotFound()
            path=self.library.root/key/'data.gcode'
            if path.is_symlink() or path.resolve().parent != self.library.root.resolve()/key or not path.is_file():
                raise web.HTTPNotFound()
            return web.FileResponse(path,headers={'Content-Type':'application/octet-stream',
                'Content-Disposition':'attachment; filename="'+relative(self.library.items[key])+'"'})
        async def version(req):return web.json_response(dict(api='0.1',server='0.9.22-dev',text='OctoPrint compatible / Alpha Link review only'))
        admin=web.Application(client_max_size=LIMIT+65536,middlewares=[local])
        admin.add_routes([web.get('/',home),web.get('/ui/{name}',ui),web.get('/history',history),
                         web.get('/files/{id}/download',download),web.get('/theme/{name}',asset),web.post('/appearance',self.apply_look),web.get('/status',self.status),web.get('/api/version',version),
                         web.post('/api/files/local',self.upload),web.get('/thumb/{id}',self.thumbnail),
                         web.post('/files/{id}/{action:archive|restore}',self.change)])
        import macros
        admin.add_routes(macros.routes(self,CONFIG['printer_ip'],is_printer))
        import commands, plate
        admin.add_routes(plate.routes(self,CONFIG['printer_ip'],is_printer))
        admin.add_routes(commands.routes(self,CONFIG['printer_ip'],is_printer))
        import tune
        admin.add_routes(tune.routes(self,CONFIG['printer_ip'],is_printer,macros.PROFILE))
        from sdweb import routes
        import operations
        admin.add_routes(operations.routes(self,CONFIG["printer_ip"],is_printer))
        admin.add_routes(routes(self,CONFIG['printer_ip'],is_printer,admin))
        panel=web.Application(client_max_size=LIMIT+65536)
        panel.add_routes([web.post('/alpha-link/store/upload',self.store),
                          web.get('/alpha-link/store/list',self.store),
                          web.get('/alpha-link/store/item/{name}',self.store)])
        panel.add_routes([web.get('/alpha-link/v1',self.panel),web.get('/alpha-link/v2',self.panel)])
        return admin,panel

async def main(stopped=None):
    sink=RotatingFileHandler(DATA/'events.log',maxBytes=256000,backupCount=2,encoding='utf-8')
    sink.setFormatter(logging.Formatter('%(asctime)s %(message)s'))
    events.addHandler(sink)
    if not ipaddress.ip_address(HOST).is_private or HOST.startswith('127.') or HOST=='0.0.0.0':raise ValueError('Require private Ethernet address')
    # Continue using the existing library across upgrades. Use a private one for standalone installs.
    previous=DATA/'Library' if DATA!=ROOT else ROOT.parents[1]/'AlphaDesk'/'Bridge'/'Library'
    if sys.argv[1:]==['--bench']:
        previous=ROOT.parents[2]/'work'/'native'/'bench-library'
        previous.mkdir(parents=True,exist_ok=True)
    elif stopped is None and sys.argv[1:]:raise ValueError('unknown option')
    desk=Desk(previous if previous.is_dir() else DATA/'Library')
    await asyncio.to_thread(desk.history.seed)
    runners=[]
    try:
        for app,addr,port in zip(desk.apps(),(ADMIN,HOST),(WEB,PORT)):
            runner=web.AppRunner(app,access_log=None,shutdown_timeout=4)
            await runner.setup()
            runners.append(runner)
            await web.TCPSite(runner,addr,port).start()
        print(f'Alpha Link / local review http://{ADMIN}:{WEB}/',flush=True)
        desk.note('Upload receiver ready')
        if stopped is not None:await stopped.wait()
        else:
            marker=DATA/'stop.request'
            while not marker.exists():await asyncio.sleep(.5)
            marker.unlink()
        desk.note('Stop requested')
    finally:
        for runner in runners:await runner.cleanup()
        events.removeHandler(sink)
        sink.close()
if __name__=='__main__':
    try:asyncio.run(main())
    except KeyboardInterrupt:pass

"""Alpha Link 0.3.0. Separate loopback upload and read-only panel interfaces."""
import asyncio, ipaddress, json, logging, os, re, time, secrets
from pathlib import Path
from logging.handlers import RotatingFileHandler
from collections import deque
from aiohttp import web
from library import Library, ID, LIMIT

ROOT=Path(__file__).resolve().parent
CONFIG=json.loads((ROOT/'settings.json').read_text())
HOST=CONFIG['ethernet']
PORT=CONFIG['port']
ADMIN='127.0.0.1'
WEB=8766
NET=ipaddress.ip_network(HOST+'/24',strict=False)
events=logging.getLogger('alpha.desk')
events.setLevel(logging.INFO)
def mac_ok(text,ip,mac):
    return any(len(parts)>=2 and parts[0]==ip and parts[1].lower().replace('-',':')==mac.lower()
               for parts in (line.split() for line in text.splitlines()))

async def is_printer(ip):
    if ipaddress.ip_address(ip) not in NET or ip==HOST:return False
    if CONFIG.get('printer_ip') and CONFIG['printer_ip']!=ip:return False
    # Local neighbor table lookup only. Never probe other LAN devices.
    try:
        arp=Path(os.environ['SystemRoot'])/'System32'/'arp.exe'
        cmd=await asyncio.create_subprocess_exec(str(arp),'-a',ip,'-N',HOST,
            stdout=asyncio.subprocess.PIPE,stderr=asyncio.subprocess.DEVNULL,
            creationflags=0x08000000)
        data,_=await asyncio.wait_for(cmd.communicate(),2)
        return cmd.returncode==0 and mac_ok(data.decode('ascii','ignore'),ip,CONFIG['printer_mac'])
    except (OSError,KeyError,asyncio.TimeoutError):
        return False


class Desk:
    def __init__(self,root):
        self.library=Library(root)
        self.seen=None
        self.count=0
        self.events=deque(maxlen=24)
        self.touch=None
        self.last=None
        self.version=''
        self.note('Library opened')
    def note(self,msg):
        self.events.appendleft([time.strftime('%H:%M:%S'),msg])
        events.info('%s',msg)
    def snapshot(self):
        age=int(time.monotonic()-self.seen) if self.seen is not None else None
        return dict(printer=CONFIG['printer_ip'],listener=f'{HOST}:{PORT}',events=list(self.events),
                    link=dict(count=self.count,last=self.last,age=age,recent=age is not None and age<20,
                    touch=self.touch,version=self.version),files=self.library.files,mode='review')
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
        seen=req.headers.get('X-Alpha-Seen','')
        if modern and re.fullmatch(r'[0-9]{1,4},(?:[0-9a-f]{16})?',seen):
            total,first=seen.split(',')
            self.touch.update(received=int(total),first=first)
        if self.seen is None or time.monotonic()-self.seen>=20:self.note('Display connected')
        self.seen=time.monotonic()
        self.count+=1
        self.last=time.strftime('%H:%M:%S')
        self.version='0.3.0' if modern else '0.2.0'
        data=self.library.frame(int(index),choice) if modern else b'ALPHA-LINK-1\n'
        return web.Response(body=data,headers={'Cache-Control':'no-store'})
    async def status(self,req):return web.json_response(self.snapshot())
    async def upload(self,req):
        try:item=await self.library.upload(req)
        except (web.HTTPException,ConnectionError):
            self.note('Upload interrupted or rejected')
            raise
        self.note('Saved for review'+(' · print request ignored' if item['printIgnored'] else ''))
        return web.json_response(dict(done=True,files={'local':dict(name=item['name'],path=item['name'],origin='local')},
                                     id=item['id'],printing=False,message='Saved for review'),status=201)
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
            res.headers['Content-Security-Policy']="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; img-src 'self'; frame-ancestors 'none'; base-uri 'none'"
            return res
        async def home(req):return web.Response(text=(ROOT/'dashboard.html').read_text('utf8'),content_type='text/html')
        async def version(req):return web.json_response(dict(api='0.1',server='0.3.0',text='OctoPrint compatible / Alpha Link review only'))
        admin=web.Application(client_max_size=LIMIT+65536,middlewares=[local])
        admin.add_routes([web.get('/',home),web.get('/status',self.status),web.get('/api/version',version),
                         web.post('/api/files/local',self.upload),web.get('/thumb/{id}',self.thumbnail),
                         web.post('/files/{id}/{action:archive|restore}',self.change)])
        panel=web.Application(client_max_size=512)
        panel.add_routes([web.get('/alpha-link/v1',self.panel),web.get('/alpha-link/v2',self.panel)])
        return admin,panel

async def main():
    sink=RotatingFileHandler(ROOT/'events.log',maxBytes=256000,backupCount=2,encoding='utf-8')
    sink.setFormatter(logging.Formatter('%(asctime)s %(message)s'))
    events.addHandler(sink)
    if not ipaddress.ip_address(HOST).is_private or HOST.startswith('127.') or HOST=='0.0.0.0':raise ValueError('Require private Ethernet address')
    desk=Desk(ROOT/'Library')
    runners=[]
    try:
        for app,addr,port in zip(desk.apps(),(ADMIN,HOST),(WEB,PORT)):
            runner=web.AppRunner(app,access_log=None,shutdown_timeout=4)
            await runner.setup()
            runners.append(runner)
            await web.TCPSite(runner,addr,port).start()
        print(f'Alpha Link / local review http://{ADMIN}:{WEB}/',flush=True)
        desk.note('Upload receiver ready')
        marker=ROOT/'stop.request'
        while not marker.exists():await asyncio.sleep(.5)
        marker.unlink()
        desk.note('Stop requested')
    finally:
        for runner in runners:await runner.cleanup()
if __name__=='__main__':
    try:asyncio.run(main())
    except KeyboardInterrupt:pass

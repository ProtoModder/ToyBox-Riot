"""Alpha Bridge. Local DDP v1 compatibility harness for one virtual or physical Alpha.
No commands, registration, updates, pairing or cloud forwarding.
"""
import asyncio, ipaddress, json, logging, os, secrets, time
from pathlib import Path
from logging.handlers import RotatingFileHandler
from collections import Counter, deque
from websockets.asyncio.server import serve
from websockets.exceptions import ConnectionClosed

ROOT=Path(__file__).resolve().parent
CONFIG=json.loads((ROOT/'settings.json').read_text())
HOST=CONFIG['ethernet']
PORT=CONFIG['port']
ADMIN='127.0.0.1'
WEB=8766
IDLE_SECONDS=25
PONG_SECONDS=20
NET=ipaddress.ip_network(HOST+'/24',strict=False)
logging.getLogger("websockets").disabled=True
log=logging.getLogger("alpha.private")
log.addHandler(logging.NullHandler())
log.propagate=False
events=logging.getLogger('alpha.events')
events.propagate=False
events.setLevel(logging.INFO)
events.addHandler(logging.NullHandler())

def valid_id(v):
    return isinstance(v,str) and 0<len(v)<=128 and v.isprintable()

def health_fields(params):
    """Only retain bounded firmware counters and a boolean from a hardware report."""
    if not isinstance(params,list):
        return {}
    result={}
    for obj in params[:8]:
        if not isinstance(obj,dict):
            continue
        if type(obj.get('connected')) is bool:
            result['connected']=obj['connected']
        for field in ('build','spversion'):
            value=obj.get(field)
            if type(value) is int and 0<=value<=65535:
                result[field]=value
    return result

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

class Session:
    def __init__(self):
        self.connected=False
        self.subs={}
        self.health={}
        self.registration_seen=False
        self.report_time=None

    def snapshot(self):
        return dict(registration_seen=self.registration_seen,
                    subscribed='print_req_id' in self.subs.values(),
                    health=self.health.copy(),report_time=self.report_time)

    def process(self,m):
        if not isinstance(m,dict):return 'Invalid frame',[dict(msg='error',reason='Object required')]
        kind=m.get('msg')
        rid=m.get('id')
        if kind=='connect' and not self.connected:
            versions=m.get('support',['1'])
            if m.get('version')!='1' or not isinstance(versions,list) or '1' not in versions:
                return 'Version mismatch',[dict(msg='failed',version='1')]
            self.connected=True
            return 'DDP v1 connected',[dict(msg='connected',session=secrets.token_hex(12))]
        if not self.connected:return 'Missing handshake',[dict(msg='error',reason='Connect first')]
        if kind=='ping':
            return 'Heartbeat',[dict(msg='pong',**({'id':rid} if valid_id(rid) else {}))]
        if kind=='pong':return 'Heartbeat',[]
        if kind not in ('method','sub','unsub') or not valid_id(rid):
            return 'Unsupported frame',[dict(msg='error',reason='Unsupported frame or id')]
        if kind=='unsub':
            self.subs.pop(rid,None)
            return 'Subscription ended',[dict(msg='nosub',id=rid)]
        if kind=='sub':
            if len(self.subs)>=16 or rid in self.subs or not valid_id(m.get('name')):
                return 'Invalid subscription',[dict(msg='nosub',id=rid,error=dict(error=400,reason='Invalid subscription'))]
            if m['name']!='print_req_id':
                return 'Subscription unsupported',[dict(msg='nosub',id=rid,error=dict(error=404,reason='Unknown publication'))]
            label='print_req_id'
            self.subs[rid]=label
            return label+' subscription (empty)',[dict(msg='ready',subs=[rid])]
        method=m.get('method')
        if method=='registerPrinter':
            self.registration_seen=True
        if method in ('setHWState','printStarted','printHeatingUp','printCompleted','printCancelled','reprintStarted','CalibrationStarted'):
            if method=='setHWState':
                self.health=health_fields(m.get('params'))
                self.report_time=time.strftime('%H:%M:%S')
            label='Report received · '+method
            answer=dict(msg='result',id=rid,result={})
        else:
            label={'registerPrinter':'Registration blocked','checkForUpdate':'Update check unsupported',
                   'getConnToken':'Pairing unsupported','respondName':'Name change unsupported',
                   'pausePrint':'Pause unsupported','resumePrint':'Resume unsupported',
                   'setFilamentModeState':'Filament operation unsupported',
                   'login':'Account login unsupported','load_print_data':'Job delivery unsupported'}.get(method,'Unsupported method') if isinstance(method,str) else 'Invalid method'
            answer=dict(msg='result',id=rid,error=dict(error=501,reason='Unavailable on local test service'))
        return label,[answer,dict(msg='updated',methods=[rid])]

class Monitor:
    def __init__(self):
        self.active=False
        self.ddp=False
        self.events=deque(maxlen=32)
        self.counts=Counter()
        self.last=None
        self.last_gap=None
        self.session=None
        self.beacon_at=None
        self.beacons=0
        self.beacon_time=None
        self.touch=None
        self.note('Listener started')
    def note(self,label):
        self.counts[label]+=1
        if label=='Heartbeat':return
        events.info('%s',label)
        if label.endswith(('unsupported','blocked','timeout')) or label in ('Unsupported method','Version mismatch','Invalid JSON','Invalid subscription','Missing handshake','Unsupported frame'):
            self.last_gap=label
        self.events.appendleft([time.strftime('%H:%M:%S'),label])
    def view(self):
        age=int(time.monotonic()-self.beacon_at) if self.beacon_at is not None else None
        link=dict(count=self.beacons,last=self.beacon_time,age=age,recent=age is not None and age<20,touch=self.touch)
        return dict(printer=CONFIG['printer_ip'],listener=f'{HOST}:{PORT}',active=self.active,ddp=self.ddp,events=list(self.events),counts=dict(self.counts),last=self.last,gap=self.last_gap,session=self.session.snapshot() if self.session else None,link=link)

    def beacon(self,touch=None):
        self.touch=touch
        if not self.view()['link']['recent']:
            self.note('Alpha Link check-in')
        self.beacon_at=time.monotonic()
        self.beacon_time=time.strftime('%H:%M:%S')
        self.beacons+=1

monitor=Monitor()

async def route(ws,req):
    if req.path not in ('/websocket','/alpha-link/v1'):return ws.respond(404,'Not found')
    if 'Origin' in req.headers:return ws.respond(403,'Device endpoint only')
    if not await is_printer(ws.remote_address[0]):
        monitor.note('Peer filter declined connection')
        return ws.respond(403,'Not available')
    if req.path=='/alpha-link/v1':
        if (req.headers.get_all('User-Agent')!=['AlphaLink/1'] or
            req.headers.get_all('Host')!=[HOST] or 'Upgrade' in req.headers):
            return ws.respond(400,'Bad request')
        headers=req.headers.get_all('X-Alpha-UI')
        touch=None
        if headers:
            parts=headers[0].split(',')
            if len(headers)!=1 or len(parts)!=6 or any(not (p.isascii() and p.isdecimal() and len(p)<=6) for p in parts):
                return ws.respond(400,'Invalid status')
            page,taps,hits,custom,bus,step=map(int,parts)
            if page>4 or hits>15 or custom>1 or bus>1 or step>3:
                return ws.respond(400,'Invalid status')
            touch=dict(screen=('Home','Network','Touch test','Device info','Calibration')[page],
                       taps=taps,targets=hits.bit_count(),custom=bool(custom),adc=bool(bus),step=step+1 if page==4 else None)
        monitor.beacon(touch)
        res=ws.respond(200,'ALPHA-LINK-1\n')
        res.headers['Cache-Control']='no-store'
        return res
    if monitor.active:return ws.respond(409,'Device session already open')
    return None

async def handle(ws):
    if monitor.active:
        await ws.close(1013);return
    monitor.active=True
    monitor.note('WebSocket accepted')
    client=Session()
    monitor.session=client
    try:
        while True:
            try:
                frame=await asyncio.wait_for(ws.recv(),IDLE_SECONDS if client.connected else 15)
            except asyncio.TimeoutError:
                if not client.connected:
                    monitor.note('Handshake timeout')
                    return
                # The firmware's DDP pong literal doesn't echo an id.
                await ws.send('{"msg":"ping"}')
                try:
                    frame=await asyncio.wait_for(ws.recv(),PONG_SECONDS)
                except asyncio.TimeoutError:
                    monitor.note('Heartbeat timeout')
                    await ws.close(1001)
                    return
            try:
                data=json.loads(frame)
                label,replies=client.process(data)
                del data,frame
            except (ValueError,TypeError,RecursionError):
                monitor.note('Invalid JSON')
                await ws.close(1007);return
            monitor.last=time.strftime('%H:%M:%S')
            monitor.ddp=client.connected
            monitor.note(label)
            if label=='Registration blocked':
                # A positive registration response could persist an identity.
                # Don't send data back to the application callback.
                await ws.close(1008,'Local registration unavailable')
                return
            for reply in replies:await ws.send(json.dumps(reply,separators=(',',':')))
    except (ConnectionClosed,asyncio.TimeoutError):pass
    finally:
        monitor.active=monitor.ddp=False
        monitor.session=None
        monitor.note('Disconnected')

def dashboard(ws,req):
    if req.headers.get('Host')!=f'{ADMIN}:{WEB}':return ws.respond(403,'Local only')
    if req.path=='/':
        content=(ROOT/'dashboard.html').read_text(encoding='utf8')
        mime='text/html'
    elif req.path=='/status':
        content=json.dumps(monitor.view())
        mime='application/json'
    elif req.path=='/rehearsal':
        from rehearsal import run
        content=json.dumps(run(Session))
        mime='application/json'
    else:return ws.respond(404,'Not found')
    res=ws.respond(200,content)
    del res.headers['Content-Type']
    res.headers['Content-Type']=mime+'; charset=utf-8'
    res.headers['Cache-Control']='no-store'
    res.headers['Content-Security-Policy']="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'"
    return res

async def main():
    sink=RotatingFileHandler(ROOT/'events.log',maxBytes=256000,backupCount=2,encoding='utf-8')
    sink.setFormatter(logging.Formatter('%(asctime)s %(message)s'))
    events.addHandler(sink)
    if not ipaddress.IPv4Address(HOST).is_private or HOST.startswith('127.') or HOST=='0.0.0.0':
        raise ValueError('Require a specific private Ethernet address')
    async with serve(handle,HOST,PORT,process_request=route,logger=log,compression=None,
                     max_size=32768,max_queue=8,open_timeout=6,close_timeout=3,ping_interval=30):
        async with serve(handle,ADMIN,WEB,process_request=dashboard,logger=log,compression=None):
            print(f'Printer listener {HOST}:{PORT} | Private monitor http://{ADMIN}:{WEB}/',flush=True)
            marker=ROOT/'stop.request'
            events.info('Listener ready')
            while not marker.exists():
                await asyncio.sleep(0.5)
            marker.unlink()
            events.info('Stop requested')
if __name__=='__main__':
    try:asyncio.run(main())
    except KeyboardInterrupt:pass


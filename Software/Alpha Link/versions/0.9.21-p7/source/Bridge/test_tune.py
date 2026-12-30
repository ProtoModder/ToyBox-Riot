"""Loopback tests for the bridge with a fake paired printer. No device requests."""
import asyncio
import json
import tempfile
import time
from pathlib import Path
from unittest.mock import patch
from aiohttp.test_utils import TestClient,TestServer
import bridge,macros,sdweb,tune

session='45.7.4'
sample={'session':session,'available':True,'can_pause':True,'can_cancel':True,'can_resume':False,
        'filename':'review.gcode','speed':100,'nozzle':210,'rule':0,'after':0,'layer':1,'layers':150,'unrelated':'hidden'}
urls=[]
class Reply:
    def __init__(self,body,code=200):
        self.body=body
        self.data=json.dumps(body).encode()
        self.status=code
        self.content=self
        self.content_length=len(self.data)
    async def __aenter__(self):return self
    async def __aexit__(self,*args):pass
    async def readexactly(self,n):return self.data
    async def json(self):return self.body

class Client(Reply):
    def __init__(self,headers,timeout):
        assert headers['X-Api-Key']=='local-test-only'
        self.headers=headers
    def post(self,url,data,allow_redirects):
        assert not allow_redirects and url.startswith('http://'+bridge.CONFIG['printer_ip']+':7125/')
        urls.append((url,data))
        return Reply({'result':'ok'},200 if self.headers['X-Alpha-Job']==session else 409)
    def get(self,url,allow_redirects):
        assert not allow_redirects
        if url.endswith('/alpha/tune'):return Reply({'result':sample})
        if url.endswith('/alpha/prints'):
            row=dict(id=37,filename='0123456789abcdef_ring.gcode',state='complete',reason=0,
                     percent=100,layer=20,layers=20,print_duration=450,total_duration=500,
                     filament_used=180.5,commands=1234,size=8192,private='not forwarded')
            return Reply({'result':dict(jobs=[row],write_error=False)})
        assert url.endswith('/alpha/status')
        return Reply({'result':{'firmware':tune.VERSION,'mode':'review','sd':{'state':'ready'},'printing_enabled':False,
            'monitor':dict(state='live',drive=30,target_centi_c=21000,hotend_centi_c=20900),
            'job':dict(kind='print',state='running',percent=15)}})
async def local(ip):return True

async def main(root):
    ui=root/'Bridge';ui.mkdir()
    profile=root/'Alpha Moon - Review Only.json'
    profile.write_text(json.dumps(dict(print_host='http://'+bridge.CONFIG['printer_ip']+':7125',printhost_apikey='local-test-only')))
    d=bridge.Desk(root/'test')
    d.seen=time.monotonic();d.version=tune.VERSION
    host={'Host':'127.0.0.1:8766'}
    auth={**host,'X-Api-Key':'example-only'}
    with patch.object(sdweb,'ROOT',ui),patch.object(macros,'PROFILE',profile),patch.object(bridge,'is_printer',local),patch.object(sdweb,'ClientSession',Client),patch.object(tune,'ClientSession',Client):
        admin,panel=d.apps()
        async with TestClient(TestServer(admin)) as c,TestClient(TestServer(panel)) as p:
            r=await c.get('/monitor',headers=host)
            assert r.status==200 and (await r.json())['tune']['session']==session
            assert 'unrelated' not in (await r.text())
            results=await c.get('/sd/prints',headers=host)
            assert results.status==200 and (await results.json())['jobs'][0]['id']==37
            assert 'private' not in await results.text()
            assert (await p.get('/sd/prints',headers=host)).status==404
            for name in ('tune.js','tune.css'):
                assert (await c.get('/ui/'+name,headers=host)).status==200
            args=dict(session=session,speed=75,nozzle=207,rule=2,after=5)
            for headers in (host,{**auth,'Origin':'https://example.invalid'}):
                assert (await c.post('/tune/apply',json=args,headers=headers)).status==403
            assert (await p.post('/tune/apply',json=args,headers=auth)).status==404
            for k,v in [('speed',True),('nozzle',220),('rule',9),('after',400),('command','G28')]:
                assert (await c.post('/tune/apply',json={**args,k:v},headers=auth)).status in (400,422)
            assert not urls
            assert (await c.post('/tune/apply',json=args,headers=auth)).status==200
            assert json.loads(urls[-1][1])=={k:v for k,v in args.items() if k!='session'}
            assert (await c.post('/tune/apply',json={**args,'after':369},headers=auth)).status==200
            assert json.loads(urls[-1][1])['after']==369
            for op in ('pause','resume','cancel'):
                assert (await c.post('/tune/'+op,json={'session':session},headers=auth)).status==200
                assert urls[-1][0].endswith('/printer/print/'+op) and urls[-1][1]==b''
            assert (await c.post('/tune/apply',json={**args,'session':'45.6.4'},headers=auth)).status==409
            assert (await c.post('/tune/start',json=args,headers=auth)).status==404
            d.version='0.9.8-macros'
            assert (await c.post('/tune/apply',json=args,headers=auth)).status==503
            d.version=tune.VERSION;d.seen=None
            assert (await c.post('/tune/apply',json=args,headers=auth)).status==503
            assert len(urls)==6
            d.seen=time.monotonic()
            for step in (-10,-5,-1,1,5,10):
                assert (await c.post('/tune/z',json=dict(session=session,z_delta=step),headers=auth)).status==200
                assert urls[-1][0].endswith('/alpha/tune') and json.loads(urls[-1][1])=={'z_delta':step}
            for step in (True,'-1',-11,0,100,1.5):
                assert (await c.post('/tune/z',json=dict(session=session,z_delta=step),headers=auth)).status==422
            d.version='0.9.21-p3'
            assert (await c.post('/tune/z',json=dict(session=session,z_delta=1),headers=auth)).status==409
            assert len(urls)==12
    print('PASS authenticated Tune bridge, request shape, stale jobs, origin, previous panel and control forwarding')

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as f:asyncio.run(main(Path(f)))

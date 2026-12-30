"""Loopback console and action tests. Only a fake printer is used."""
from aiohttp.test_utils import TestClient,TestServer
from aiohttp import web
from unittest.mock import patch
from pathlib import Path
import asyncio,tempfile,time,json
import commands

class Desk:
    version=commands.VERSION
    remote=None
    def snapshot(self):return {'link':{'recent':True}}
    def note(self,msg):pass

async def run(folder):
    profile=folder/'test.json'
    profile.write_text(json.dumps({'print_host':'http://fake:7125','printhost_apikey':'test'}))
    desk=Desk()
    sent=[]
    s={'firmware':commands.VERSION,'mode':'review','printing_enabled':False,'upload_busy':False,
       'job':{'state':'idle','kind':'none'},'sd':{'state':'ready'},
       'job_diagnostics':{'reason':0,'first_fault':0},
       'monitor':{'state':'live','drive':0,'target_centi_c':0,'print_seconds':0,'hotend_centi_c':2100}}
    tune={'session':'12.0.0'}
    bank={'revision':1,'crc':'ab123456','items':[{'name':'A','steps':[{'op':'home'},{'op':'load','seconds':30,'mm':2}]}]}
    async def paired(ip):return ip=='fake'
    async def exchange(c,base,path,method='GET',wire=None,session=None):
        if method=='GET':return {'/alpha/status':s,'/alpha/tune':tune,'/alpha/macros':bank}[path]
        assert session==tune['session']
        sent.append((path,wire))
        if path=='/alpha/console':return 'ok T:20.0 /0.0'
        assert path=='/alpha/action'
        return {'accepted':int(session.split('.')[1])+1}
    origin={'Origin':'http://127.0.0.1:8766','Host':'127.0.0.1:8766'}
    with patch.object(commands,'PROFILE',profile),patch.object(commands,'exchange',exchange):
        app=web.Application()
        app.add_routes(commands.routes(desk,'fake',paired))
        async with TestClient(TestServer(app)) as c:
            async def post(path,args,status=200,h=origin):
                r=await c.post('/commands/'+path,json={'session':tune['session'],**args},headers=h)
                assert r.status==status,(path,r.status,await r.text())
                if status==200:return await r.json()
            await post('query',{'command':'M105'},403,{'Host':origin['Host']})
            for code in ('M105\nG28','M105;','M500','G28','M104 S230','RUN','FEED','M84'):
                await post('query',{'command':code},400)
            for code in commands.READS:
                assert (await post('query',{'command':code}))['reply'].startswith('ok')
                assert sent.pop()==('/alpha/console',code)
            await post('prepare',{'command':'G28','session':'12.1.0'},409)
            await post('prepare',{'command':'M84','extra':1},400)
            desk.version=s['firmware']='0.9.19-p2'
            s['monitor']['hotend_centi_c']=9000
            assert (await post('prepare',{'command':'G28'}))['review']['spec']=={'op':'home'}
            desk.version=s['firmware']=commands.VERSION
            for temp in (4500,9000,21000,21999):
                s['monitor']['hotend_centi_c']=temp
                review=await post('prepare',{'command':'G28'})
                assert review['review']['spec']=={'op':'home'}
                assert not sent
                await post('confirm',{'token':review['token']})
                assert sent.pop()==('/alpha/action','HOME')
                await post('confirm',{'token':review['token']},409)
                desk.remote=None
            for field,value in [('drive',1),('target_centi_c',21000),('hotend_centi_c',22000),('hotend_centi_c',499)]:
                s['monitor']['hotend_centi_c']=9000
                review=await post('prepare',{'command':'G28'})
                old=s['monitor'][field]
                s['monitor'][field]=value
                await post('confirm',{'token':review['token']},409)
                s['monitor'][field]=old
            desk.version=s['firmware']='0.9.19-p1'
            s['monitor']['hotend_centi_c']=4500
            await post('prepare',{'command':'G28'},409)
            desk.version=s['firmware']=commands.VERSION
            s['monitor']['hotend_centi_c']=2000
            await post('prepare',{'command':'PRESENT'},409)
            s['present_seconds']=60
            s['monitor']['hotend_centi_c']=9000
            desk.version=s['firmware']='0.9.19-p1'
            await post('prepare',{'command':'PRESENT'},409)
            desk.version=s['firmware']=commands.VERSION
            review=await post('prepare',{'command':'PRESENT'})
            assert review['review']['spec']=={'op':'present'}
            s['present_seconds']=0
            await post('confirm',{'token':review['token']},409)
            assert not sent
            s['present_seconds']=2
            s['monitor'].update(target_centi_c=20500,drive=90)
            for code in ('G28','M84','PRESENT'):
                await post('prepare',{'command':code},409)
            desk.version=s['firmware']='0.9.21-p6'
            await post('prepare',{'command':'M104 S0'},409)
            desk.version=s['firmware']=commands.VERSION
            review=await post('prepare',{'command':'M104 S0'})
            s['job']['state']='running'
            await post('confirm',{'token':review['token']},409)
            s['job']['state']='idle'
            assert not sent
            for drive,target in ((90,0),(0,20500)):
                s['monitor'].update(target_centi_c=target,drive=drive)
                review=await post('prepare',{'command':'M104 S0'})
                await post('confirm',{'token':review['token']})
                assert sent.pop()==('/alpha/action','OFF_ONLY')
            s['monitor'].update(target_centi_c=0,drive=0)
            desk.remote=None
            for code in commands.ACTIONS:
                review=await post('prepare',{'command':code})
                assert review['review']['label']
                await post('confirm',{'token':'bad'},409)
                await post('confirm',{'token':review['token']},409)
            review=await post('prepare',{'command':'M84'})
            class Expired:
                def monotonic(self):return time.monotonic()+21
            with patch.object(commands,'time',Expired()):
                await post('confirm',{'token':review['token']},409)
            review=await post('prepare',{'command':'G28'})
            s['job']['state']='running'
            await post('confirm',{'token':review['token']},409)
            await post('query',{'command':'M105'},409)
            s['job']['state']='idle'
            args={'command':'RUN','slot':0,'revision':1,'crc':bank['crc']}
            await post('prepare',{**args,'revision':0},409)
            step=await post('prepare',args)
            assert not sent and step['review']['more']
            await post('confirm',{'token':step['token']})
            await post('confirm',{'token':step['token']},409)
            assert sent.pop()==('/alpha/action','RUN:0:0:1:'+str(int(bank['crc'],16)))
            tune['session']='12.1.1'
            s['job'].update(state='complete',kind='macro')
            bank['revision']=2
            await post('prepare',{'command':'NEXT'},409)
            bank['revision']=1
            step=await post('prepare',{'command':'NEXT'})
            assert step['review']['spec']['mm']==2 and not step['review']['more']
            await post('confirm',{'token':step['token']})
            assert sent.pop()[1].startswith('RUN:0:1:')
            tune['session']='12.2.0';s['job'].update(state='heating',kind='filament')
            await post('control',{'command':'STOP'})
            assert sent.pop()[1]=='STOP'
            tune['session']='12.3.0'
            await post('control',{'command':'STOP'},409)
            assert not sent
            s['job'].update(state='idle',kind='none')
            review=await post('prepare',{'command':'PRESENT'})
            await post('confirm',{'token':review['token']})
            assert sent.pop()==('/alpha/action','PRESENT')
            tune['session']='12.4.0'
            s['job'].update(state='complete',kind='present')
            await post('control',{'command':'DISMISS'})
            assert sent.pop()==('/alpha/action','DISMISS')
            print('PASS Present print expiry, cold checks, single confirmed command and result ownership')
            print('PASS six console queries, state and origin guards, replay, expiry, changed macro, confirmed steps, stop ownership')

with tempfile.TemporaryDirectory() as tmp:
    asyncio.run(run(Path(tmp)))

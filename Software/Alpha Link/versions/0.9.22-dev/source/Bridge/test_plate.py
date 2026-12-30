"""No networked printer. Validate typed controls against a synthetic paired session."""
import asyncio
import json
import tempfile
from pathlib import Path
from unittest.mock import patch
from aiohttp import web
from aiohttp.test_utils import TestClient,TestServer
import plate
from test_commands import Desk

async def test(root):
    desk=Desk()
    p=root/'printer.json'
    p.write_text(json.dumps(dict(print_host='http://fake:7125',printhost_apikey='demo')))
    sent=[]
    ready='43.2.1'
    gauge=10
    extra={}
    async def paired(ip):return ip=='fake'
    async def exchange(client,base,path,method='GET',wire=None,session=None):
        assert base=='http://fake:7125'
        if method=='GET':
            assert path=='/alpha/plate'
            return dict(session=ready,gauge_centi_mm=gauge,**extra)
        assert path=='/alpha/action'
        if session!=ready:raise web.HTTPConflict()
        sent.append(wire)
        if wire=='PLATE:Z-:10':raise asyncio.TimeoutError()
        return dict(accepted=3)
    app=web.Application()
    app.add_routes(plate.routes(desk,'fake',paired))
    h={'Host':'127.0.0.1:8766','Origin':'http://127.0.0.1:8766'}
    with patch.object(plate,'PROFILE',p),patch.object(plate,'exchange',exchange):
        async with TestClient(TestServer(app)) as c:
            assert (await (await c.get('/plate',headers=h)).json())['session']==ready
            async def post(op,n,expected=200,headers=h,session=ready):
                r=await c.post('/plate',json=dict(session=session,op=op,n=n),headers=headers)
                assert r.status==expected,(op,n,r.status,await r.text())
            await post('HOME',0,403,headers={'Host':h['Host']})
            await post('X-',500,409,session='43.1.1')
            for op,n in [('X+',1),('X-',-100),('Z-',True),('POINT',9),('MARK',-1),('SAVE',2),('LOAD',3),('G28',0),('Y+\nG28',100),('Z+','1'),('OFF',1),('RECENTER',2),('RECENTER',True),('LOWER',500),('LOWER',-100),('LOWER',True)]:
                await post(op,n,400)
            assert not sent
            for op,opts in plate.OPS.items():
                for n in opts:
                    if op=='Z-' and n==10:continue
                    await post(op,n)
                    assert sent.pop()==f'PLATE:{op}:{n}'
            await post('Z-',10,502)
            assert sent==['PLATE:Z-:10']
            ident='0123456789abcdef'
            await post('SET_A',-95)
            assert sent.pop()=='PLATE:SET_A:-95'
            await post('SET_B',5)
            assert sent.pop()=='PLATE:SET_B:5'
            for n in [-9800,9800,False,'-95',-0.95]:await post('SET_A',n,400)
            await post('SD_CHECK','demo.gcode',400)
            await post('SD_PRINT',ident,400)
            await post('SD_CHECK',ident)
            assert sent.pop()=='SD:CHECK:'+ident
            ready='43.3.1'
            extra.update(file_id=ident,review_ready=1,kind=1,phase=10)
            async def review():
                r=await c.get('/plate',headers=h)
                assert r.status==200
                return (await r.json()).get('review_ticket')
            key=await review()
            assert len(key)==24
            async def decide(ticket,file=ident,code=409):
                r=await c.post('/plate',headers=h,json=dict(session=ready,op='SD_PRINT',n=file,ticket=ticket))
                assert r.status==code,(r.status,await r.text())
            await decide('X'*24)
            wrong_file='1'+ident[1:]
            await decide(key,wrong_file)
            extra['review_ready']=0
            assert not await review()
            await decide(key)
            extra['review_ready']=1
            await decide(key,code=200)
            assert sent.pop()=='SD:APPROVE:'+ident
            await decide(key)
            assert not await review()
            await post('SD_DISMISS',ident,session=ready)
            assert sent.pop()=='SD:CLEAR:'+ident
            ready='43.2.1'
            extra.clear()
            print('PASS exact global offset, wrong type, interactive review, wrong file, expiry, duplicate, dismiss')
            desk.version='0.9.21-p10'
            await post('SET_A',-95,409)
            await post('SD_CHECK',ident,409)
            assert (await c.get('/plate',headers=h)).status==200
            await post('LOWER',100)
            assert sent.pop()=='PLATE:LOWER:100'
            desk.version='0.9.21-p9'
            await post('LOWER',100)
            assert sent.pop()=='PLATE:LOWER:100'
            desk.version='0.9.21-p8'
            assert (await c.get('/plate',headers=h)).status==200
            await post('LOWER',100,409)
            await post('GUIDE',1)
            assert sent.pop()=='PLATE:GUIDE:1'
            assert sent==['PLATE:Z-:10']
            desk.version='0.9.21-p7'
            assert (await c.get('/plate',headers=h)).status==200
            for op in ('GUIDE','ADVANCE','LEAVE'):
                await post(op,0,409)
            await post('RECENTER',0)
            assert sent.pop()=='PLATE:RECENTER:0'
            desk.version=plate.VERSION
            gauge=20
            assert (await c.get('/plate',headers=h)).status==409
            desk.version='0.9.21-p6'
            await post('RECENTER',1,409)
            desk.version='0.9.21'
            assert (await c.get('/plate',headers=h)).status==200
            await post('APPROACH',1,409)
            desk.version='0.9.20'
            # A current paper response must not be labeled as a relative map.
            assert (await c.get('/plate',headers=h)).status==409
            desk.version='0.9.19-p4' 
            await post('HOME',0,503)
            print('PASS plate adapter sessions, origin, field types, all moves, slots, single send and old version')

with tempfile.TemporaryDirectory() as d:asyncio.run(test(Path(d)))

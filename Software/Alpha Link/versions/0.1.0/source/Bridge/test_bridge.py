"""Local-only tests. Uses an ephemeral port and no physical device."""
import asyncio, json
from websockets.asyncio.client import connect
from websockets.asyncio.server import serve
from websockets.exceptions import InvalidStatus,ConnectionClosed
import rehearsal
import io,logging
import bridge as b

async def test():
    output=rehearsal.run(b.Session)
    assert output['passed']==len(output['steps'])
    assert b.health_fields([dict(build=True,spversion=-1,connected=1)])=={}
    assert b.health_fields([dict(build=100000,spversion=900000,connected='yes')])=={}
    assert b.health_fields(['private-test-marker'])=={}
    stream=io.StringIO()
    handler=logging.StreamHandler(stream)
    b.events.addHandler(handler)
    assert b.mac_ok(' 192.0.2.20   02-00-00-00-00-20 dynamic','192.0.2.20','02:00:00:00:00:20')
    assert not b.mac_ok(' 192.0.2.20   02-00-00-00-00-21 dynamic','192.0.2.20','02:00:00:00:00:20')
    assert not await b.is_printer('127.0.0.1')
    async with serve(b.handle,'127.0.0.1',0,process_request=b.route,logger=b.log,compression=None) as testserver:
        url='ws://127.0.0.1:%s/websocket'%testserver.sockets[0].getsockname()[1]
        async def denied():
            try:
                async with connect(url,proxy=None):raise AssertionError('unexpected acceptance')
            except InvalidStatus as e:assert e.response.status_code==403
        await denied()
        async def test_peer(ip):return ip=='127.0.0.1'
        original=b.is_printer
        idle,pong=b.IDLE_SECONDS,b.PONG_SECONDS
        b.is_printer=test_peer
        try:
            async with connect(url,proxy=None) as ws:
                async def exchange(message,kind):
                    await ws.send(json.dumps(message))
                    reply=json.loads(await asyncio.wait_for(ws.recv(),2))
                    assert reply['msg']==kind
                    return reply
                assert (await exchange(dict(msg='connect',version='2'),'failed'))['version']=='1'
                await exchange(dict(msg='method',method='setHWState',id='2'),'error')
                await exchange(dict(msg='connect',version='1',support=['2']),'failed')
                await exchange(json.loads(rehearsal.HELLO),'connected')
                assert (await exchange(dict(msg='ping',id='a'),'pong'))['id']=='a'
                for name in ['PrinterStates','toyPrints','private-test-marker']:
                    await exchange(dict(msg='sub',id='one',name=name),'nosub')
                sub=dict(msg='sub',id='print_req_id',name='print_req_id',params=[1])
                assert (await exchange(sub,'ready'))['subs']==['print_req_id']
                assert b.monitor.view()['session']['subscribed']
                await exchange(dict(msg='unsub',id='print_req_id'),'nosub')
                for method in ['setHWState','checkForUpdate','getConnToken','load_print_data','private-test-marker']:
                    params=[dict(build=327,spversion=1,connected=True,hardware_id='private-test-marker',unexpected='private-test-marker')]
                    reply=await exchange(dict(msg='method',method=method,id='id:2',params=params),'result')
                    assert ('error' in reply)==(method!='setHWState')
                    assert reply['id']=='id:2'
                    assert json.loads(await ws.recv())=={'msg':'updated','methods':['id:2']}
                assert b.monitor.view()['session']['health']==dict(build=327,spversion=1,connected=True)
                assert 'private-test-marker' not in json.dumps(b.monitor.view())
                await ws.send(json.dumps(dict(msg='method',id='registerPrinter:3',method='registerPrinter',params=['private-test-marker'])))
                try:
                    await ws.recv()
                    raise AssertionError('registration response leaked to wire')
                except ConnectionClosed as closed:
                    assert closed.rcvd.code==1008
            b.IDLE_SECONDS,b.PONG_SECONDS=.15,.25
            async with connect(url,proxy=None) as ws:
                await exchange(json.loads(rehearsal.HELLO),'connected')
                assert b.monitor.view()['session']['health']=={}
                assert json.loads(await ws.recv())=={'msg':'ping'}
                await ws.send('{"msg":"pong"}')
                assert json.loads(await ws.recv())=={'msg':'ping'}
                await asyncio.wait_for(ws.wait_closed(),2)
                assert ws.close_code==1001
            async with connect(url,proxy=None) as ws:
                await ws.send('private-test-marker')
                await asyncio.wait_for(ws.wait_closed(),2)
                assert ws.close_code==1007
        finally:
            b.is_printer=original
            b.IDLE_SECONDS,b.PONG_SECONDS=idle,pong
            b.events.removeHandler(handler)
    assert not b.monitor.active and b.monitor.view()['session'] is None
    assert 'private-test-marker' not in stream.getvalue()+json.dumps(b.monitor.view())
    print('PASS peer filter, DDP, publication, hardware status, restricted methods, safe registration close, idle ping, timeout, reconnect, invalid JSON, log and status redaction')
if __name__=='__main__':asyncio.run(test())

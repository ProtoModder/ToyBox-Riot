"""Exercise the exact firmware request on loopback, without reaching any device."""
import asyncio
from websockets.asyncio.server import serve
import bridge

async def test():
    original=bridge.is_printer
    async def allow_test(ip):
        return ip=='127.0.0.1'
    async with serve(bridge.handle,'127.0.0.1',0,process_request=bridge.route,logger=bridge.log) as server:
        async def request(host=bridge.HOST,agent='AlphaLink/1',extra=''):
            reader,writer=await asyncio.open_connection('127.0.0.1',server.sockets[0].getsockname()[1])
            msg=f'GET /alpha-link/v1 HTTP/1.1\r\nHost: {host}\r\nUser-Agent: {agent}\r\n{extra}Connection: close\r\n\r\n'
            writer.write(msg.encode('ascii'))
            await writer.drain()
            buf=await asyncio.wait_for(reader.read(640),2)
            writer.close()
            await writer.wait_closed()
            return buf
        assert (await request()).startswith(b'HTTP/1.1 403 ')
        bridge.is_printer=allow_test
        try:
            assert (await request(host='invalid')).startswith(b'HTTP/1.1 400 ')
            assert (await request(agent='browser')).startswith(b'HTTP/1.1 400 ')
            assert (await request(extra='Origin: null\r\n')).startswith(b'HTTP/1.1 403 ')
            assert bridge.monitor.view()['link']['count']==0
            for i in range(1,4):
                buf=await request()
                assert buf.startswith(b'HTTP/1.1 200 ') and buf.endswith(b'\r\n\r\nALPHA-LINK-1\n')
                link=bridge.monitor.view()['link']
                assert link['count']==i and link['recent'] and not bridge.monitor.active
            bridge.monitor.beacon_at-=21
            assert not bridge.monitor.view()['link']['recent']
            await request()
            assert bridge.monitor.view()['link']['recent']
            assert bridge.monitor.counts['Alpha Link check-in']==2
            assert (await request(extra='X-Alpha-UI: 2,7,15,1,1,0\r\n')).startswith(b'HTTP/1.1 200 ')
            assert bridge.monitor.view()['link']['touch']==dict(screen='Touch test',taps=7,targets=4,custom=True,adc=True,step=None)
            for invalid in ('1,2,3','bad','1,3,16,0,1,2','3,4,2,1,0,8'):
                assert (await request(extra='X-Alpha-UI: '+invalid+'\r\n')).startswith(b'HTTP/1.1 400 ')
            await request()
            assert bridge.monitor.view()['link']['touch'] is None
        finally:
            bridge.is_printer=original
    print('PASS Alpha Link HTTP request, source/host/origin checks, fixed reply, stale timeout and recovery')

if __name__=='__main__': asyncio.run(test())

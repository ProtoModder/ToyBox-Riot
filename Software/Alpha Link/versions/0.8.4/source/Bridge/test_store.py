"""Isolated store contract, no physical device or review library required."""
from aiohttp.test_utils import TestServer,TestClient
import aiohttp,asyncio,tempfile,hashlib
from pathlib import Path
from unittest.mock import patch
import bridge
from library import Library
async def run(root):
    desk=bridge.Desk(root)
    admin,panel=desk.apps()
    base='/alpha-link/store/'
    h={'Host':bridge.HOST,'User-Agent':'AlphaStore/1'}
    data=b'; test \n; total layer number: 16\n'*500
    async with TestClient(TestServer(panel)) as c:
        real=bridge.is_printer
        async def allowed(ip):return True
        assert (await c.get(base+'list',headers=h)).status==403
        bridge.is_printer=allowed
        try:
            assert (await c.get(base+'list',headers={**h,'Origin':'http://example.invalid'})).status==403
            assert (await c.get(base+'list',headers={**h,'User-Agent':'AlphaLink/1'})).status==403
            print('PASS LAN endpoint requires panel origin, host, no browser origin, dedicated client')
            async def upload(flag='true',store='gcodes',checksum=None,body=data,filename='Test case (A).gcode'):
                form=aiohttp.FormData(quote_fields=False)
                form.add_field('file',body,filename=filename)
                form.add_field('plateindex','1')
                form.add_field('print',flag)
                form.add_field('root',store)
                if checksum: form.add_field('checksum',checksum)
                return await c.post(base+'upload',headers=h,data=form)
            names=[]
            for flag in ['true','false']:
                r=await upload(flag,checksum=hashlib.sha256(data).hexdigest())
                assert r.status==200,(r.status,await r.text())
                row=await r.read()
                size,modified,layers,name=bridge.WIRE.unpack(row)
                name=name.rstrip(b'\0').decode()
                assert layers==16 and size==len(data) and modified and name not in names
                names.append(name)
                assert (root/name[:16]/'data.gcode').read_bytes()==data
                assert desk.library.items[name[:16]]['printIgnored']==(flag=='true')
                assert await (await c.get(base+'item/'+name,headers=h)).read()==row
            assert len(await (await c.get(base+'list',headers=h)).read())==2*204
            assert len(Library(root).items)==2
            desk.library.archive(names[0][:16],True)
            assert (await c.get(base+'item/'+names[0],headers=h)).status==404
            print('PASS duplicates, checksum, late fields, identity, restart, metadata, visibility and print policy')
            assert (await upload(store='config')).status==400
            assert (await upload(checksum='0'*64)).status==422
            assert (await upload(body=b'text\0data')).status==400
            assert (await upload(filename='../x.gcode')).status==400
            async with desk.library.lock:assert (await upload()).status==409
            with patch('library.shutil.disk_usage') as d:
                d.return_value.free=1
                assert (await upload()).status==507
            assert len(list(root.iterdir()))==2
            print('PASS full disk, busy store, invalid root, bad checksum, invalid names and bytes, no orphans')
        finally:bridge.is_printer=real
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d: asyncio.run(run(Path(d)))

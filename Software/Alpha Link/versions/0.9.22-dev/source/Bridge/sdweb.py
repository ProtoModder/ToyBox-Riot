"""Restricted loopback access to this panel's native file store."""
import asyncio, json, re, time, logging
import tune
from contextlib import suppress
from pathlib import Path
from aiohttp import web,ClientSession,ClientTimeout,ClientError
from urllib.parse import quote
NAME=re.compile(r'[0-9a-f]{16}_[a-zA-Z0-9_-]{1,156}\.(?:gcode|gco|g)')
ROOT=Path(__file__).resolve().parent
def routes(desk,ip,check,admin):
    # One host sampler serves every browser tab. The only device operation here
    # is the existing identity-checked, read-only status GET.
    latest=None
    received=0
    version=None

    async def collect():
        nonlocal latest,received,version
        saved_at=time.monotonic()
        while True:
            try:
                current=desk.version
                latest=await fetch(None)
                version=current
                received=time.monotonic()
                if received-saved_at>=60:
                    saved_at=received
                    try:
                        await asyncio.to_thread(desk.history.save,list(desk.history.points))
                    except OSError:
                        logging.getLogger('alpha.desk').warning('Could not save telemetry cache')
            except web.HTTPException:
                latest=None
            except Exception as error:
                latest=None
                logging.getLogger('alpha.desk').warning('Monitor unavailable (%s)',type(error).__name__)
            await asyncio.sleep(2.5 if latest else 3)

    async def lifetime(app):
        task=asyncio.create_task(collect())
        yield
        task.cancel()
        with suppress(asyncio.CancelledError):
            await task
        with suppress(OSError):
            await asyncio.to_thread(desk.history.save,list(desk.history.points))

    admin.cleanup_ctx.append(lifetime)

    async def monitor_view(req):
        if (not latest or version!=desk.version or time.monotonic()-received>7
                or not desk.snapshot()['link']['recent']):
            raise web.HTTPServiceUnavailable()
        return web.json_response(latest,headers={'Cache-Control':'no-store'})

    async def fetch(req):
        if not desk.snapshot()['link']['recent'] or desk.version not in ('0.7.0','0.7.1','0.8.0','0.8.1','0.8.2','0.8.3-diag','0.8.4-diag','0.8.5-diag','0.8.6-diag','0.8.7-tools','0.8.8-tools','0.9.0-macros','0.9.1-macros','0.9.2-macros','0.9.3-macros','0.9.4-macros','0.9.5-macros','0.9.6-macros','0.9.7-macros','0.9.8-macros','0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev') or not await check(ip):
            raise web.HTTPServiceUnavailable()
        monitor=req is None
        path='' if monitor else req.match_info.get('name','')
        if path and not NAME.fullmatch(path):raise web.HTTPBadRequest()
        target=f'http://{ip}:7125'
        import os
        profile=Path(os.environ.get('ALPHA_DESK_DATA',ROOT.parent))/'Alpha Moon - Review Only.json'
        config=json.loads(profile.read_text('utf8'))
        if config['print_host']!=target:raise web.HTTPServiceUnavailable()
        live=monitor and desk.version in tune.SUPPORTED
        hdr={} if monitor and not live else {'X-Api-Key':config['printhost_apikey']}
        async def request(client,part):
            async with client.get(target+part,allow_redirects=False) as resp:
                if resp.status!=200:raise web.HTTPServiceUnavailable()
                buf=await resp.content.readexactly(resp.content_length) if resp.content_length and resp.content_length<32768 else await bounded(resp)
                return json.loads(buf)['result']
        async def bounded(resp):
            b=bytearray()
            async for data in resp.content.iter_chunked(4096):
                if len(b)+len(data)>32768:raise ValueError()
                b.extend(data)
            return b
        try:
            async with ClientSession(headers=hdr,timeout=ClientTimeout(total=600 if path else 6,sock_read=10)) as c:
                status=await request(c,'/alpha/status')
                if monitor:
                    if status['firmware']!=desk.version or status['mode']!='review':
                        raise web.HTTPServiceUnavailable()
                    values=status['monitor']
                    desk.history.observe(status)
                    result={k:values.get(k) for k in ('state','hotend_centi_c','target_centi_c','print_seconds','drive','samples')}
                    if live:
                        # Keep temperature and fault telemetry even if Tune is unavailable.
                        try:
                            result['tune']=tune.project(await request(c,'/alpha/tune'))
                        except (ClientError,TimeoutError,ValueError,OSError,KeyError,TypeError,EOFError,web.HTTPException):
                            pass
                    for key,fields in (
                        ('job',('state','kind','percent','elapsed','remaining','pause_left')),
                        ('motors',('state','remaining')),
                        ('job_diagnostics',('reason','first_fault','plan_line','acked')),
                        ('file_check',('error','line','layers','estimated_time')),
                        ('heap',('free','minimum','largest')),
                        ('sd',('state','count','slots','free','upload_limit'))):
                        info=status.get(key) or {}
                        if info:result[key]={k:info.get(k) for k in fields}
                    for key in ('present_seconds','uptime_ms','motion_source','upload_busy','printing_enabled','bridge_online'):
                        result[key]=status.get(key)
                    off=(status.get('shutdown') or {}).get('off')
                    if off:
                        last=off.get('decision') or {}
                        reading=last.get('reading') or {}
                        result['shutdown']=dict(rechecks=off.get('rechecks'),checks=last.get('checks'),
                            target=reading.get('target_centi_c'),drive=reading.get('drive'),
                            request=off.get('request_ms'),ack=off.get('ack_ms'),decision=last.get('at_ms'))
                    return result
                if status['firmware']!=desk.version or status['printing_enabled'] or status['mode']!='review' or status['sd']['state']!='ready':
                    raise web.HTTPServiceUnavailable()
                if req.path=='/sd/prints':
                    if desk.version not in ('0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'):
                        raise web.HTTPNotFound()
                    if status.get('upload_busy'):raise web.HTTPConflict()
                    history=await request(c,'/alpha/prints')
                    records=history.get('jobs')
                    if not isinstance(records,list) or len(records)>32:raise ValueError()
                    fields=('id','filename','state','reason','percent','layer','layers','print_duration',
                            'total_duration','filament_used','commands','size')
                    cleaned=[]
                    for row in records:
                        if (not isinstance(row,dict) or not NAME.fullmatch(row['filename']) or
                            row['state'] not in ('complete','error','canceled') or
                            any(type(row[k]) is not int or not 0<=row[k]<=0xffffffff
                                for k in fields if k not in ('filename','state','filament_used')) or
                            not 0<=row['layer']<=row['layers']<=400 or row['percent']>100 or
                            row['filament_used'] is not None and (type(row['filament_used']) not in (int,float)
                            or not 0<=row['filament_used']<=42950)):raise ValueError()
                        cleaned.append({k:row[k] for k in fields})
                    from operations import usage
                    return web.json_response(dict(jobs=cleaned,usage=usage(history.get('usage')),write_error=history.get('write_error') is True),
                        headers={'Cache-Control':'no-store'})
                if not path:
                    rows=await request(c,'/server/files/list')
                    if len(rows)>64 or any(not NAME.fullmatch(i['path']) for i in rows):raise ValueError()
                    return web.json_response(dict(rows=rows,card=status['sd'],busy=status['upload_busy'],heap=status['heap']))
                if status['upload_busy']:raise web.HTTPConflict()
                url=target+'/server/files/gcodes/'+quote(path)
                if req.method=='POST':
                    if req.headers.get('X-Confirm-File')!=path or req.headers.get('Origin')!='http://127.0.0.1:8766':
                        raise web.HTTPForbidden()
                    async with c.delete(url,allow_redirects=False) as resp:
                        if resp.status!=200:raise web.HTTPConflict()
                        res=json.loads(await bounded(resp))['result']
                        if res['action']!='delete_file' or res['item']['path']!=path:raise ValueError()
                    desk.note('Removed a file from the SD card')
                    return web.json_response(dict(ok=True))
                async with c.get(url,allow_redirects=False) as resp:
                    if resp.status!=200:raise web.HTTPNotFound()
                    output=web.StreamResponse(headers={'Content-Type':'application/octet-stream',
                        'Content-Disposition':'attachment; filename="'+path+'"','Cache-Control':'no-store',
                        'X-Content-Type-Options':'nosniff'})
                    await output.prepare(req)
                    async for block in resp.content.iter_chunked(16384):await output.write(block)
                    await output.write_eof()
                    return output
        except (ClientError,TimeoutError,ValueError,OSError,KeyError,TypeError,EOFError):
            raise web.HTTPServiceUnavailable()
    async def handle(req):
        return await fetch(req)
    return [web.get('/monitor',monitor_view),web.get('/sd',handle),web.get('/sd/prints',handle,allow_head=False),web.get('/sd/file/{name}',handle,allow_head=False),web.post('/sd/remove/{name}',handle)]

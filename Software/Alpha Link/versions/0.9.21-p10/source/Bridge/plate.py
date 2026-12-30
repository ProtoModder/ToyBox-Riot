"""Live plate controls through the paired private adapter. No command retries."""
import asyncio
import json
from aiohttp import ClientError, ClientSession, ClientTimeout, web
from commands import PROFILE, SESSION, VERSION, exchange, require

STEPS=(100,500,1000)
OPS={'HOME':(0,), 'X-':STEPS,'X+':STEPS,'Y-':STEPS,'Y+':STEPS,
     'Z-':(1,5,10)+STEPS,'Z+':(1,5,10)+STEPS,
     'POINT':range(9),'APPROACH':(0,1),'MARK':range(9),'CLEAR':(0,),
     'SAVE':(0,1),'LOAD':(0,1),'ENABLE':(0,1),'OFF':(0,),'CLOSER':(1,5,10),'FARTHER':(1,5,10),'ZERO':(0,),'RECENTER':(0,1),
     'GUIDE':(0,1),'ADVANCE':range(9),'LEAVE':(0,),'LOWER':(100,)}

def routes(desk,ip,check):
    lock=asyncio.Lock()
    base='http://'+ip+':7125'
    async def handle(req):
        write=req.method=='POST'
        if write:
            if req.headers.get('Origin')!='http://'+req.host:
                raise web.HTTPForbidden()
            if req.content_type!='application/json' or not 0<(req.content_length or 0)<=200:
                raise web.HTTPBadRequest()
            try:
                b=await req.json()
                if type(b)!=dict or set(b)!={'session','op','n'}:raise ValueError()
                session,op,n=b['session'],b['op'],b['n']
                if type(session)!=str or not SESSION.fullmatch(session) or type(op)!=str or op not in OPS or type(n)!=int or n not in OPS[op]:
                    raise ValueError()
            except (ValueError,TypeError):
                raise web.HTTPBadRequest(text='Invalid jog or mesh request.')
        if lock.locked():
            raise web.HTTPConflict(text='Wait for the current reading.')
        async with lock:
            if desk.version not in (VERSION, "0.9.21-p9", "0.9.21-p8", "0.9.21-p7", "0.9.21-p6", "0.9.21-p5", "0.9.21-p4", "0.9.21-p3", "0.9.21-p2", "0.9.21-p1", "0.9.21", "0.9.20") or not desk.snapshot()['link']['recent'] or not await check(ip):
                raise web.HTTPServiceUnavailable(text='Waiting for paired Alpha Link '+VERSION)
            if write and op=='LOWER' and desk.version not in (VERSION,'0.9.21-p9'):
                raise web.HTTPConflict(text='Bed down before Home requires 0.9.21-p9 or later.')
            if write and op in ('GUIDE','ADVANCE','LEAVE') and desk.version not in (VERSION,'0.9.21-p9','0.9.21-p8'):
                raise web.HTTPConflict(text='Guided calibration requires 0.9.21-p8 or later.')
            if write and op=='RECENTER' and desk.version not in (VERSION,'0.9.21-p9','0.9.21-p8','0.9.21-p7'):
                raise web.HTTPConflict(text='Center recheck requires '+VERSION)
            if write and op in ('CLOSER','FARTHER','ZERO') and desk.version not in (VERSION,'0.9.21-p9','0.9.21-p8','0.9.21-p7','0.9.21-p6','0.9.21-p5','0.9.21-p4'):
                raise web.HTTPConflict(text='Saved Z offset needs 0.9.21-p4.')
            if write and op=='APPROACH' and n==1 and desk.version not in (VERSION,'0.9.21-p9','0.9.21-p8','0.9.21-p7','0.9.21-p6','0.9.21-p5','0.9.21-p4','0.9.21-p3','0.9.21-p2','0.9.21-p1'):
                raise web.HTTPConflict(text='Quick approach needs 0.9.21-p1.')
            try:
                config=json.loads(PROFILE.read_text('utf8'))
                require(base==config['print_host'])
                async with ClientSession(timeout=ClientTimeout(total=4),headers={'X-Api-Key':config['printhost_apikey']}) as c:
                    if not write:
                        state=await exchange(c,base,'/alpha/plate')
                        require(state.get('gauge_centi_mm')==(None if desk.version=="0.9.20" else 10 if desk.version in (VERSION,'0.9.21-p9','0.9.21-p8','0.9.21-p7') else 20),
                                'Mesh reference does not match the connected firmware.')
                        return web.json_response(state,headers={'Cache-Control':'no-store'})
                    receipt=await exchange(c,base,'/alpha/action','POST',f'PLATE:{op}:{n}',session)
                    accepted=receipt['accepted']
                    if type(accepted)!=int:raise ValueError()
                    desk.note('Plate request accepted · '+op+' '+str(n))
                    return web.json_response({'accepted':accepted})
            except (ClientError,asyncio.TimeoutError,OSError,ValueError,KeyError,TypeError):
                raise web.HTTPBadGateway(text='No confirmed reply. Check the panel before retrying.')
    return [web.get('/plate',handle),web.post('/plate',handle)]

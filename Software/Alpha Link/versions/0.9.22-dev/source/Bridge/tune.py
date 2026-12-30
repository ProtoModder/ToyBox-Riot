"""Narrow loopback adapter for Alpha Moon. Never retries a control request."""
import asyncio
import json
import re
from aiohttp import ClientError, ClientSession, ClientTimeout, web

VERSION = '0.9.22-dev'
SUPPORTED = ('0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10',VERSION)
ROUTES = {'apply':'/alpha/tune','z':'/alpha/tune', **{k:'/printer/print/'+k for k in ('pause','resume','cancel')}}
SESSION = re.compile(r'[0-9]{1,10}\.[0-9]{1,10}\.[0-9]{1,10}')
FIELDS = ('session','available','speed','nozzle','after','rule','applied_speed','applied_nozzle',
          'layer','layers','filename','phase','can_pause','can_resume','can_cancel','remaining',
          'z_ready','z_want','z_applied','z_saved','z_low','z_high','mesh_profile','mesh_trim')

def project(values):
    if not isinstance(values,dict) or not SESSION.fullmatch(str(values.get('session',''))):
        raise ValueError('Missing control snapshot')
    if any(type(values.get(k)) is not bool for k in ('available','can_pause','can_resume','can_cancel')):
        raise ValueError('Missing state')
    return {k:values.get(k) for k in FIELDS}

def body_for(action, payload):
    if action not in ROUTES or not isinstance(payload,dict):
        raise web.HTTPBadRequest()
    if not isinstance(payload.get('session'),str) or not SESSION.fullmatch(payload['session']):
        raise web.HTTPBadRequest()
    fields = {k:v for k,v in payload.items() if k!='session'}
    if action=='z':
        if set(fields)!={'z_delta'} or type(fields['z_delta']) is not int or fields['z_delta'] not in (-10,-5,-1,1,5,10):
            raise web.HTTPUnprocessableEntity()
        return json.dumps(fields,separators=(',',':')).encode()
    if action!='apply':
        if fields:
            raise web.HTTPBadRequest()
        return b''
    if set(fields)!={'speed','nozzle','rule','after'} or any(type(v) is not int for v in fields.values()):
        raise web.HTTPBadRequest()
    if not (fields['speed'] in range(50,101,5) and 205<=fields['nozzle']<=210 and
            ((fields['rule']==0 and fields['after']==0) or
             (fields['rule'] in (1,2,3) and 1<=fields['after']<400))):
        raise web.HTTPUnprocessableEntity()
    return json.dumps(fields,separators=(',',':')).encode()

def routes(desk,ip,check,profile):
    lock = asyncio.Lock()

    async def change(req):
        if req.content_type!='application/json' or not req.content_length or req.content_length>256:
            raise web.HTTPBadRequest()
        action=req.match_info['action']
        try:
            payload=await req.json()
        except (ValueError,UnicodeError):
            raise web.HTTPBadRequest()
        body=body_for(action,payload)
        if action=='z' and desk.version not in (VERSION,'0.9.21-p10','0.9.21-p9','0.9.21-p8','0.9.21-p7','0.9.21-p6','0.9.21-p5','0.9.21-p4'):
            raise web.HTTPConflict()
        if payload.get('rule')==3 and desk.version not in ('0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'):
            raise web.HTTPUnprocessableEntity()
        if lock.locked():
            raise web.HTTPConflict()
        async with lock:
            if desk.version not in SUPPORTED or not desk.snapshot()['link']['recent'] or not await check(ip):
                raise web.HTTPServiceUnavailable()
            try:
                config=json.loads(profile.read_text('utf8'))
                target='http://'+ip+':7125'
                if config.get('print_host')!=target:
                    raise web.HTTPServiceUnavailable()
                headers={'X-Api-Key':config['printhost_apikey'],'X-Alpha-Job':payload['session'],
                         'Content-Type':'application/json'}
                async with ClientSession(headers=headers,timeout=ClientTimeout(total=4)) as client:
                    async with client.post(target+ROUTES[action],data=body,allow_redirects=False) as resp:
                        if resp.status==409:
                            raise web.HTTPConflict()
                        if resp.status==422:
                            raise web.HTTPUnprocessableEntity()
                        if resp.status!=200 or not resp.content_length or resp.content_length>128:
                            raise web.HTTPBadGateway()
                        if await resp.json()!={'result':'ok'}:
                            raise web.HTTPBadGateway()
            except (ClientError,ValueError,KeyError,TypeError,OSError,asyncio.TimeoutError):
                raise web.HTTPBadGateway()
            desk.note('Panel accepted '+action+' request')
            return web.json_response({'result':'ok'})
    return [web.post('/tune/{action:apply|z|pause|resume|cancel}',change)]

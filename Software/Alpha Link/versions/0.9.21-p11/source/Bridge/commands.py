"""Paired, loopback-only command console and single-use service confirmations."""
import asyncio
import json
import re
import secrets
import time
from aiohttp import ClientError, ClientSession, ClientTimeout, web
from macros import decode, PROFILE
from tune import SESSION

VERSION='0.9.21-p11'
SUPPORTED=('0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10',VERSION)
READS={'M27','M31','M105','M114','M115','M119'}
ACTIONS={'PRESENT':('PRESENT','present'),'G28':('HOME','home'),'M84':('RELEASE','release'),'M104 S0':('COOL','cool')}
LABEL={'present':'Present print','home':'Home all','park':'Park head','release':'Motors off','cool':'Cooldown',
       'preheat':'Preheat PLA','load':'Load filament','unload':'Unload filament','purge':'Purge nozzle'}

def require(test, text='Printer state changed. Refresh and review again.'):
    if not test:
        raise web.HTTPConflict(text=text)

def fields(req, body, keys):
    if type(body) is not dict or set(body)!=set(keys):
        raise web.HTTPBadRequest(text='Invalid command fields.')

def ident(session):
    return session.rsplit('.',1)[0]

def check_state(s, command, previous):
    if command in ('STOP','DISMISS'):
        require(previous and s['job']['kind'] in ('filament','macro','present'))
        require(s['job']['state'] in ('starting','heating','running') if command=='STOP' else s['job']['state']=='complete')
        return
    if command=='PRESENT':
        seconds=s.get('present_seconds')
        require(s['firmware'] in ('0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10',VERSION) and type(seconds) is int and 1<=seconds<=300,
                'No current position reference. Never home Z over a print.')
    next_step=command=='NEXT'
    require((previous and s['job']['state']=='complete' and s['job']['kind'] in ('macro','filament'))
            if next_step else (s['job']['state']=='idle' and s['job']['kind']=='none'))
    m=s['monitor']
    off=command=='M104 S0' and s['firmware'] in (VERSION,'0.9.21-p10','0.9.21-p9','0.9.21-p8','0.9.21-p7')
    require(not s['upload_busy'] and not s['job_diagnostics']['reason'] and not s['job_diagnostics']['first_fault']
            and m['state']=='live' and m['print_seconds']==0
            and (off or m['drive']==m['target_centi_c']==0)
            and 500<=m['hotend_centi_c']<22000,'Wait for a live, idle printer with the heater off.')

def service(command,body,bank,previous,temp,firmware):
    selected={}
    if command in ACTIONS:
        wire,op=ACTIONS[command]
        if command=='M104 S0' and firmware in (VERSION,'0.9.21-p10','0.9.21-p9','0.9.21-p8','0.9.21-p7'):
            wire='OFF_ONLY'
        step={'op':op}
    else:
        if command=='RUN':
            slot=body['slot']
            require(type(slot) is int and 0<=slot<len(bank['items']))
            index=0
            require(body['crc']==bank['crc'] and body['revision']==bank['revision'],'Card macros changed. Read the card again.')
        elif command=='NEXT':
            require(previous and previous.get('more') and previous['crc']==bank['crc']
                    and previous['revision']==bank['revision'],'The macro changed or has ended.')
            slot=previous['slot']
            index=previous['step']+1
        else:
            raise web.HTTPBadRequest(text='Unknown action.')
        macro=bank['items'][slot]
        step=macro['steps'][index]
        op=step['op']
        wire=f"RUN:{slot}:{index}:{bank['revision']}:{int(bank['crc'],16)}"
        selected=dict(slot=slot,step=index,count=len(macro['steps']),name=macro['name'],
                      more=index+1<len(macro['steps']),revision=bank['revision'],crc=bank['crc'])
    if selected.get('more'):
        selected['next_label']=LABEL[macro['steps'][index+1]['op']]
    require(firmware in ('0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10',VERSION) or op not in ('home','park','present') or temp<4500,
            'This older firmware requires a nozzle below 45 °C.')
    require('seconds' not in step or temp<=20500,'Wait for the nozzle to cool to 205 °C or below.')
    return wire,dict(**selected,label="Heater off" if wire=="OFF_ONLY" else LABEL[op],spec=step)

async def exchange(client,base,path,method='GET',wire=None,session=None):
    headers={'X-Alpha-Job':session} if session else {}
    async with client.request(method,base+path,headers=headers,data=wire.encode('ascii') if wire else None,
                              allow_redirects=False) as r:
        if r.status in (409,422):
            raise web.HTTPConflict(text='Panel rejected the request. Check printer state and refresh.')
        limit=144 if path=='/alpha/console' else 4096
        if r.status!=200 or not r.content_length or r.content_length>limit:
            raise web.HTTPBadGateway(text='No confirmed reply. Check the printer before retrying.')
        packet=await r.content.readexactly(r.content_length)
        if path=='/alpha/macros':
            return decode(packet)
        if path=='/alpha/console':
            if any(b not in (10,13) and not 32<=b<=126 for b in packet):
                raise ValueError('Invalid response')
            return packet.decode('ascii').rstrip('\r\n')
        return json.loads(packet)['result']

def routes(desk,ip,check):
    lock=asyncio.Lock()
    pending=None
    base='http://'+ip+':7125'
    async def run(req):
        nonlocal pending
        if req.headers.get('Origin')!='http://'+req.host:
            raise web.HTTPForbidden()
        if req.content_type!='application/json' or not req.content_length or req.content_length>384:
            raise web.HTTPBadRequest(text='Expected a single command.')
        try:
            body=await req.json()
        except ValueError:
            raise web.HTTPBadRequest(text='Expected JSON.')
        path=req.match_info['op']
        if type(body) is not dict or type(body.get('session')) is not str or not SESSION.fullmatch(body['session']):
            raise web.HTTPBadRequest(text='Invalid session.')
        session=body['session']
        if lock.locked():
            raise web.HTTPConflict(text='A request is already pending.')
        async with lock:
            if path=='confirm':
                fields(req,body,['session','token'])
                item=pending
                pending=None
                require(item and session==item[0] and type(body['token']) is str
                        and body['token']==item[1] and time.monotonic()<item[2],'Confirmation expired. Review the action again.')
                _,_,deadline,command,wire,view=item
            else:
                command=body.get('command')
                if type(command) is not str:
                    raise web.HTTPBadRequest()
                fields(req,body,['session','command']+(['slot','revision','crc'] if command=='RUN' else []))
                if not ((path=='query' and command in READS) or
                        (path=='prepare' and (command in ACTIONS or command in ('RUN','NEXT'))) or
                        (path=='control' and command in ('STOP','DISMISS'))):
                    raise web.HTTPBadRequest(text='Unsupported command.')
            if desk.version not in SUPPORTED or not desk.snapshot()['link']['recent'] or not await check(ip):
                raise web.HTTPServiceUnavailable(text='Connect the paired printer with compatible firmware.')
            try:
                config=json.loads(PROFILE.read_text('utf8'))
                require(base==config['print_host'])
                async with ClientSession(timeout=ClientTimeout(total=5),headers={'X-Api-Key':config['printhost_apikey']}) as c:
                    t=await exchange(c,base,'/alpha/tune')
                    require(t['session']==session)
                    s=await exchange(c,base,'/alpha/status')
                    require(s['firmware']==desk.version and s['mode']=='review' and not s['printing_enabled'])
                    previous=desk.remote if desk.remote and desk.remote['id']==ident(session) else None
                    check_state(s,command,previous)
                    if path=='query':
                        answer=await exchange(c,base,'/alpha/console','POST',command,session)
                        desk.note('Console '+command+' acknowledged')
                        return web.json_response({'command':command,'reply':answer})
                    if path=='prepare':
                        bank=None
                        if command in ('RUN','NEXT'):
                            require(s['sd']['state']=='ready')
                            bank=await exchange(c,base,'/alpha/macros')
                        wire,view=service(command,body,bank,previous,s['monitor']['hotend_centi_c'],s['firmware'])
                        token=secrets.token_hex(16)
                        pending=(session,token,time.monotonic()+20,command,wire,view)
                        return web.json_response({'token':token,'review':view})
                    if path=='control':
                        pending=None
                        wire=command
                    else:
                        require(time.monotonic()<deadline,'Confirmation expired. Review again.')
                    receipt=await exchange(c,base,'/alpha/action','POST',wire,session)
                    seq=receipt['accepted']
                    if type(seq) is not int or not 0<=seq<=0xffffffff:
                        raise ValueError()
                    if path=='confirm':
                        desk.remote=dict(**view,id=session.split('.')[0]+'.'+str(seq))
                    elif command=='DISMISS':
                        desk.remote=None
                    desk.note('Service request accepted · '+(view['label'] if path=='confirm' else command))
                    return web.json_response({'accepted':True})
            except (ClientError,asyncio.TimeoutError,OSError,ValueError,KeyError,TypeError,IndexError,EOFError):
                raise web.HTTPBadGateway(text='No confirmed response. Check the panel before retrying.')
    return [web.post('/commands/{op:query|prepare|confirm|control}',run)]

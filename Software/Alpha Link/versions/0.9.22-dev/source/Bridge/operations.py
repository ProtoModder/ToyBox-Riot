"""Local operator preferences and explicit printer uploads. No print action."""
import asyncio, hashlib, json, os, re, tempfile
from pathlib import Path
from aiohttp import web, ClientSession, ClientTimeout, ClientError, FormData
from commands import PROFILE, VERSION
import sdweb

def settings(obj):
    if not isinstance(obj,dict) or set(obj)!={'names','interval','serviced','destination'}:
        raise ValueError('Settings are incomplete')
    names=obj['names']
    if not isinstance(names,list) or len(names)!=2 or any(type(s)!=str or len(s)>24 or s.strip()!=s or not s.isprintable() for s in names):
        raise ValueError('Enter up to 24 characters per plate')
    if type(obj['interval'])!=int or not 0<=obj['interval']<=10000 or type(obj['serviced'])!=int or not 0<=obj['serviced']<=2**53:
        raise ValueError('Choose 0 to 10000 hours')
    if obj['destination'] not in ('sd','local'):raise ValueError('Select a destination')
    return obj

def defaults():
    return dict(names=['',''],interval=0,serviced=0,destination='local')

def load(path):
    try:return settings(json.loads(path.read_text('utf8')))
    except FileNotFoundError:return defaults()

def save(path,obj):
    tmp=path.with_suffix('.tmp')
    tmp.write_text(json.dumps(settings(obj),ensure_ascii=False),'utf8')
    os.replace(tmp,path)

def usage(obj):
    if obj is None:return None
    def n(d,k,low=0,high=2**53-1):
        v=d[k]
        if type(v)!=int or not low<=v<=high:raise ValueError('Invalid printer counter')
        return v
    if not isinstance(obj,dict) or type(obj.get('fault'))!=bool:raise ValueError()
    res={k:n(obj,k) for k in ('first','last','complete','error','canceled','interrupted','longest','seconds','filament_um','unmeasured')}
    info=obj['previous']
    if not isinstance(info,dict) or type(info.get('name'))!=str or (info['name'] and not sdweb.NAME.fullmatch(info['name'])):raise ValueError()
    res['fault']=obj['fault']
    res['previous']=dict(name=info['name'],mesh=n(info,'mesh',0,2),offset=n(info,'offset',-19600,19600),
        **{k:n(info,k) for k in ('completed','layers','next_line','elapsed')})
    if info['completed']>info['layers']:raise ValueError()
    return res

MAX=110*1024*1024
def upload_reply(reply,size):
    item=reply['item']
    if (reply.get('action')!='create_file' or item['root']!='gcodes' or not sdweb.NAME.fullmatch(item['path']) or
        item['size']!=size or reply.get('print_started') is not False or reply.get('print_queued') is not False):
        raise ValueError('Unexpected upload receipt')
    return dict(done=True,path=item['path'],size=size)

async def transmit(host,key,name,data,size,checksum):
    form=FormData()
    form.add_field('file',data,filename=name,content_type='application/octet-stream')
    form.add_field('root','gcodes')
    form.add_field('checksum',checksum)
    async with ClientSession(timeout=ClientTimeout(total=920,sock_read=900),headers={'X-Api-Key':key,'X-Alpha-SD-Only':'1'}) as client:
        async with client.get(host+'/alpha/status',allow_redirects=False,timeout=6) as rep:
            if rep.status!=200:raise web.HTTPServiceUnavailable()
            st=(await rep.json())['result']
            if (st['firmware']!=VERSION or st['sd']['state']!='ready' or st['upload_busy'] or
                    st.get('job',{}).get('state')!='idle'):raise web.HTTPConflict(text='Wait for idle and an available SD card.')
            if size>st['sd']['upload_limit']:raise web.HTTPInsufficientStorage(text='Not enough space on printer SD.')
        async with client.post(host+'/server/files/upload',data=form,allow_redirects=False) as rep:
            if rep.status!=201:raise web.HTTPConflict(text='Printer refused upload. Check the SD list first.')
            return upload_reply(await rep.json(),size)

def routes(desk,ip,check):
    config=desk.library.root/'operator.json'
    mutex=asyncio.Lock()
    async def preferences(req):
        try:
            if req.method=='GET':return web.json_response(load(config))
            if req.headers.get('Origin')!='http://'+req.host:raise web.HTTPForbidden()
            if req.content_type!='application/json' or not 0<(req.content_length or 0)<=2048:raise web.HTTPBadRequest()
            obj=settings(await req.json())
            save(config,obj)
            return web.json_response(obj)
        except (TypeError,ValueError,KeyError):raise web.HTTPBadRequest(text='Check plate names and maintenance interval.')
        except OSError:raise web.HTTPServiceUnavailable(text='Cannot save Bridge preferences.')
    async def upload(req):
        if req.headers.get('Origin')!='http://'+req.host:raise web.HTTPForbidden()
        if mutex.locked():raise web.HTTPConflict()
        if req.content_type!='multipart/form-data' or not 0<(req.content_length or 0)<=MAX+65536:raise web.HTTPBadRequest()
        async with mutex:
            try:
                reader=await req.multipart()
                part=await reader.next()
                if not part or part.name!='file' or not re.fullmatch(r'[\w .()-]{1,156}\.(?:gcode|gco|g)',part.filename or '',re.I|re.ASCII):
                    raise web.HTTPBadRequest(text='Use a short plain G-code filename.')
                name=re.sub(r'[^A-Za-z0-9_.-]','_',part.filename)
                size=0;digest=hashlib.sha256()
                with tempfile.SpooledTemporaryFile(max_size=1024*1024) as tmp:
                    while chunk:=await part.read_chunk(65536):
                        size+=len(chunk)
                        if size>MAX:raise web.HTTPRequestEntityTooLarge(max_size=MAX,actual_size=size)
                        digest.update(chunk);tmp.write(chunk)
                    if not size or await reader.next() is not None:raise web.HTTPBadRequest()
                    tmp.seek(0)
                    cfg=json.loads(PROFILE.read_text('utf8'))
                    host='http://'+ip+':7125'
                    if (not desk.snapshot()['link']['recent'] or desk.version!=VERSION or
                        cfg['print_host']!=host or not await check(ip)):raise web.HTTPServiceUnavailable()
                    receipt=await transmit(host,cfg['printhost_apikey'],name,tmp,size,digest.hexdigest())
                    desk.note('Saved file to printer SD. No start requested.')
                    return web.json_response(receipt)
            except (TimeoutError,ClientError,OSError,TypeError,KeyError,ValueError,AttributeError):
                raise web.HTTPBadGateway(text='Upload unconfirmed. Check the SD list before retrying.')
    return [web.get('/operator',preferences),web.post('/operator',preferences),web.post('/sd/upload',upload)]

"""Local review library. G-code is inert and never offered on the device interface."""
import base64, hashlib, io, json, os, re, shutil, struct, tempfile, time, uuid
from pathlib import Path
from PIL import Image, ImageOps
import asyncio
from aiohttp import web, BodyPartReader

LIMIT=128*1024*1024
ENTRY=struct.Struct('<16s72s20s12s20s')
HEADER=struct.Struct('<4sHHBB2x')
EDGE=80
ID=re.compile('[0-9a-f]{16}')
def thumb(head, folder):
    best=[0,None]
    block=None
    for line in head.splitlines():
        if not line.startswith(b';'): continue
        line=line[1:].strip()
        if re.match(rb'thumbnail(?:_JPG|_PNG)? begin ',line,re.I):
            block=[]
        elif block is not None and re.match(rb'thumbnail(?:_JPG|_PNG)? end',line,re.I):
            try:
                buf=base64.b64decode(b''.join(block),validate=True)
                with Image.open(io.BytesIO(buf),formats=['JPEG','PNG']) as im:
                    if im.width>1600 or im.height>1600: raise ValueError()
                    pic=ImageOps.contain(im.convert('RGBA'),(320,320))
                    bg=Image.new('RGB',(320,320),'#172638')
                    bg.paste(pic,((320-pic.width)//2,(320-pic.height)//2),pic)
                    if pic.width*pic.height > best[0]: best[:]=[pic.width*pic.height,bg]
            except (OSError,ValueError,Image.DecompressionBombError,SyntaxError): pass
            block=None
        elif block is not None: block.append(line)
    if best[0]:
        best[1].save(folder/'thumb.png')
        raw=best[1].resize((EDGE,EDGE),Image.Resampling.LANCZOS).tobytes()
        (folder/'tile.bin').write_bytes(b''.join(struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3)) for r,g,b in zip(raw[::3],raw[1::3],raw[2::3])))
    return bool(best[0])

def extract(folder,name,digest,size,flag):
    with (folder/'data.gcode').open('rb') as f:
        head=f.read(2*1024*1024)
        f.seek(max(0,size-256*1024))
        tail=f.read()
    if b'\0' in head+tail or head.startswith(b'PK\x03\x04'):
        raise ValueError('Use plain text G-code')
    txt=(head+b'\n'+tail).decode('utf8','replace')
    def field(regex):
        m=re.search(r'(?im)^;[ \t]*(?:'+regex+r')[ \t]*[:=][ \t]*([^\r\n;]{1,120})',txt)
        return m[1].strip() if m else ''
    duration=field(r'estimated printing time(?: \(normal mode\))?|model printing time|total estimated time|estimated time')
    if not re.fullmatch(r'(?:\d{1,5}[dhms]\s*){1,4}',duration):
        seconds=field('TIME')
        duration=f'{int(seconds)//3600}h {int(seconds)//60%60}m' if re.fullmatch(r'\d{1,7}',seconds) else ''
    layers=field(r'total layer number|total layers?(?: count)?|layer_count|total_layer_number')
    if not re.fullmatch(r'\d{1,8}',layers):layers=''
    filament=''
    for unit in ['g','m','mm']:
        s=field(r'(?:total )?filament used \['+unit+r'\]')
        if s and re.fullmatch(r'\d{1,8}(?:\.\d+)?(?:,\s*\d{1,8}(?:\.\d+)?)*',s):
            amount=sum(map(float,s.split(',')))
            if amount<=0: continue
            filament=f'{amount:.2f} {unit}'
            break
    return dict(id=uuid.uuid4().hex[:16],name=name,size=size,sha256=digest,uploaded=time.time_ns(),
                duration=duration,layers=layers,filament=filament,preview=thumb(head,folder),
                printIgnored=flag,archived=False)

def field(s,n):
    b=s.encode('ascii','replace')
    return b if len(b)<n else b[:n-4]+b'...'
def record(item):
    return ENTRY.pack(*(field(item[k],n) for k,n in zip(('id','name','duration','layers','filament'),(16+1,72,20,12,20))))
class Library:
    def __init__(self,root):
        self.root=Path(root)
        self.root.mkdir(exist_ok=True,parents=True)
        self.items={}
        self.tiles={}
        self.lock=asyncio.Lock()
        for path in self.root.glob('*/index.json'):
            try:
                d=json.loads(path.read_text('utf8'))
                if ID.fullmatch(path.parent.name) and d['id']==path.parent.name and (path.parent/'data.gcode').stat().st_size==d['size']:
                    if d['preview']:
                        buf=(path.parent/'tile.bin').read_bytes()
                        if len(buf)!=2*EDGE*EDGE: continue
                        self.tiles[d['id']]=buf
                    self.items[d['id']]=d
            except (KeyError,OSError,ValueError): continue
        self.refresh()
    def refresh(self):
        self.files=sorted(self.items.values(),key=lambda d:-d['uploaded'])
        self.visible=[d for d in self.files if not d['archived']]
    def archive(self,key,value):
        new=dict(self.items[key],archived=value)
        temp=self.root/key/'next.json'
        temp.write_text(json.dumps(new),'utf8')
        os.replace(temp,self.root/key/'index.json')
        self.items[key]=new
        self.refresh()
    def frame(self,page,key=''):
        total=len(self.visible)
        page=min(page,max(0,(total-1)//3))
        item=self.items.get(key)
        detail=bool(item and not item['archived'])
        rows=[item] if detail else self.visible[page*3:page*3+3]
        tile=self.tiles[key] if detail and item['preview'] else b''
        return HEADER.pack(b'AL03',total,page,detail,bool(tile))+b''.join(map(record,rows)).ljust(3*ENTRY.size,b'\0')+tile
    async def upload(self,req,native=False):
        if self.lock.locked(): raise web.HTTPConflict(text='An upload is already in progress')
        async with self.lock:
            if req.content_length and req.content_length>LIMIT+65536: raise web.HTTPRequestEntityTooLarge(max_size=LIMIT,actual_size=req.content_length)
            if len(self.items)>=1000 or shutil.disk_usage(self.root).free<LIMIT+256*1024*1024:
                raise web.HTTPInsufficientStorage(text='Review library full')
            folder=Path(tempfile.mkdtemp(prefix='.incoming-',dir=self.root))
            try:
                if req.content_type!='multipart/form-data': raise ValueError()
                reader=await req.multipart()
                sha=hashlib.sha256()
                fields={}
                size=0
                name=None
                async with asyncio.timeout(920 if native else 180):
                    async for part in reader:
                        if not isinstance(part,BodyPartReader): raise ValueError()
                        if any(h in part.headers for h in ('Content-Encoding','Content-Transfer-Encoding')):raise ValueError()
                        if part.name=='file':
                            if name is not None:raise ValueError()
                            name=part.filename or ''
                            if not (0<len(name)<=240 and name.isprintable() and name.lower().endswith(('.gcode','.gco','.g')) and not re.search(r'[\\/:]',name)):
                                raise web.HTTPBadRequest(text='Choose a plain .gcode file with a simple filename')
                            with (folder/'data.gcode').open('xb') as f:
                                while chunk:=await part.read_chunk(65536):
                                    size+=len(chunk)
                                    if size>LIMIT:raise web.HTTPRequestEntityTooLarge(max_size=LIMIT,actual_size=size)
                                    if b'\0' in chunk:raise ValueError()
                                    sha.update(chunk)
                                    f.write(chunk)
                                f.flush()
                                os.fsync(f.fileno())
                        else:
                            allowed=('print','path','root','plateindex','checksum') if native else ('print','path','select','plateindex')
                            if part.name not in allowed or part.name in fields or part.filename is not None:raise ValueError()
                            data=await part.read_chunk(8192)
                            if len(data)>1024 or not part.at_eof():raise ValueError()
                            fields[part.name]=data
                if not name or not size:raise ValueError()
                if native:
                    if fields.get('root',b'gcodes')!=b'gcodes' or fields.get('path',b'')!=b'':raise ValueError()
                    if fields.get('print',b'false').lower() not in (b'true',b'false',b'0',b'1',b'yes',b'no'):raise ValueError()
                    if 'checksum' in fields and fields['checksum'].lower()!=sha.hexdigest().encode():raise web.HTTPUnprocessableEntity()
                    if any(c in name for c in ('<','>','"','|','?','*')):raise ValueError()
                    if not req.content.at_eof() and (await req.content.read(1)):raise ValueError()
                flag=fields.get('print',b'').lower() in (b'1',b'true',b'yes')
                item=await asyncio.to_thread(extract,folder,name,sha.hexdigest(),size,flag)
                key=item['id']
                with (folder/'index.json').open('x',encoding='utf8') as index:
                    json.dump(item,index)
                    index.flush()
                    os.fsync(index.fileno())
                tile=(folder/'tile.bin').read_bytes() if item['preview'] else None
                folder.rename(self.root/key)
                if tile:self.tiles[key]=tile
                self.items[key]=item
                self.refresh()
                return item
            except (ValueError,AssertionError,TimeoutError,LookupError,EOFError):
                raise web.HTTPBadRequest(text='Incomplete or unsupported G-code upload')
            finally:
                if folder.exists():shutil.rmtree(folder,ignore_errors=True)

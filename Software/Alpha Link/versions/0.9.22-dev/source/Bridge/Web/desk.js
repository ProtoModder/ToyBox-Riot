'use strict';
const $ = id => document.getElementById(id);
const set = (id,text) => { if($(id).textContent!==String(text)) $(id).textContent=text };
const add = (parent,tag,text='',cls='')=>{
 const e=document.createElement(tag);
 if(text!==null)e.textContent=text;
 if(cls)e.className=cls;
 parent.append(e);
 return e;
};
function icon(e,name){
 const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
 svg.setAttribute('class','ico');svg.setAttribute('aria-hidden','true');
 const use=document.createElementNS(svg.namespaceURI,'use');
 use.setAttribute('href','#i-'+name);svg.append(use);e.append(svg);
}
function action(e,label,symbol,cb,cls='icon'){
 const b=add(e,'button',cls.includes('icon')?'':label,cls);
 b.title=label;b.setAttribute('aria-label',label);
 if(symbol)icon(b,symbol);
 b.onclick=cb;
 return b;
}
const mb=v=>Number.isFinite(v)?(v/1048576).toFixed(1)+' MiB':'—';
const kb=v=>Number.isFinite(v)?Math.round(v/1024)+' KiB':'—';
const temp=v=>Number.isFinite(v)?(v/100).toFixed(1):'—';
const pad=v=>String(v).padStart(2,'0');
const clock=t=>new Date(t*1000).toTimeString().slice(0,8);
const duration=s=>!Number.isFinite(s)||s<0?'—':[Math.floor(s/3600),Math.floor(s/60)%60,Math.floor(s)%60].map(pad).join(':');
const cap=s=>s?s[0].toUpperCase()+s.slice(1).replaceAll('_',' '):'—';
const kind=k=>({filament:'Load / unload',check:'File check',print:'Print',present:'Present print',present_test:'Test Present',motors_off:'Motors off'})[k]||cap(k);
const terminal=s=>['complete','canceled','error'].includes(s);
const currentPage=()=>document.body.dataset.page;
const online=()=>Boolean(data?.link?.recent);
let data=null,sd=null,m=null,historyData={samples:[],changes:[],now:0},busy=false,lastSd=0,tab='local',order='default';
let grid=true, preferred=false;
const snapshots=new Map();
try{
 const saved=localStorage.getItem('alpha-library');
 if(['local','archive','sd'].includes(saved)){tab=saved;preferred=true}
 grid=localStorage.getItem('alpha-library-grid')!=='list';
}catch{}
function fileMode(){
 const b=$('viewMode');b.replaceChildren();icon(b,grid?'menu':'grid');
 b.title=grid?'Show file list':'Show file gallery';b.setAttribute('aria-label',b.title);
 $('rows').classList.toggle('gallery',grid);
}
$('viewMode').onclick=()=>{
 grid=!grid;fileMode();
 try{localStorage.setItem('alpha-library-grid',grid?'grid':'list')}catch{}
};
fileMode();
window.storeSnapshot=(id,image,count)=>{
 if(snapshots.size>=40)snapshots.delete(snapshots.keys().next().value);
 snapshots.set(id,{image,count});stamp='';files();
};
let displayed=[],timer,stamp='',logStamp='',lastState='',paused=false,toastId,events=[],monitorEvents=[],activeUpload=false;
function notify(text){
 set('toast',text);$('toast').hidden=false;
 clearTimeout(toastId);toastId=setTimeout(()=>$('toast').hidden=true,3500);
}
async function get(url,options={},timeout=6000){
 const r=await fetch(url,{cache:'no-store',signal:AbortSignal.timeout(timeout),...options});
 if(!r.ok)throw Error(r.status);
 return r.json();
}
const post=(url,body,headers={})=>get(url,{method:'POST',headers:{'X-Api-Key':'example-only',...headers},body},120000);
function exportFile(name,content){
 const a=document.createElement('a');
 a.href=URL.createObjectURL(new Blob([content],{type:'text/plain;charset=UTF-8'}));
 a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),10000);
}
function pairs(e,values){
 const dl=add(e,'dl');
 for(const [label,value] of Object.entries(values)){add(dl,'dt',label);add(dl,'dd',value??'—')}
 return dl;
}
function metrics(id,values){
 const parent=$(id);parent.replaceChildren();
 for(const [label,v] of Object.entries(values))add(add(parent,'div',label,'metric'),'b',v??'—');
}
function modal(title){
 if(activeUpload)return;
 set('modalTitle',title);const box=$('modalBody');box.replaceChildren();
 if(!$('dialog').open)$('dialog').showModal();
 return box;
}
function closeModal(){if(!activeUpload)$('dialog').close()}
$('close').onclick=closeModal;
$('dialog').oncancel=e=>{if(activeUpload)e.preventDefault()};
const panelNames={heat:'Temperatures',printer:'Printer status',files:'G-code files',console:'Console',diag:'Machine'};
const defaults=()=>({order:Object.keys(panelNames),hidden:[]});
function loadLayout(){
 try{
  const o=JSON.parse(localStorage.getItem('alpha-layout'));
  if(o.order.slice().sort().join()===Object.keys(panelNames).sort().join()&&Array.isArray(o.hidden)&&o.order.some(id=>!o.hidden.includes(id)))return o;
 }catch{}
 return defaults();
}
let layout=loadLayout();
function arrange(){
 const home=currentPage()==='dashboard';
 $('customize').hidden=!home;
 const visible=[];
 for(const id of layout.order){
  const el=$(id);
  $('deck').append(el);el.classList.remove('wide-card');
  if(home)el.hidden=layout.hidden.includes(id);
  if(home&&!el.hidden&&id!=='diag')visible.push(id);
 }
 if(visible.length%2)$(visible.at(-1)).classList.add('wide-card');
 document.body.classList.toggle('customized',layout.order.join()!==defaults().order.join());
}
$('customize').onclick=()=>{
 const draft={order:[...layout.order],hidden:[...layout.hidden]};
 const box=modal('Customize dashboard');
 add(box,'p','Choose the panels and their order for this browser. Machine always spans the full row.');
 const list=add(box,'div'),controls=add(box,'div','','row');
 const reset=action(controls,'Reset',null,()=>{Object.assign(draft,defaults());draw()},'');
 action(controls,'Cancel',null,closeModal,'right');
 const save=action(controls,'Save layout',null,()=>{
  layout=draft;
  try{localStorage.setItem('alpha-layout',JSON.stringify(layout))}catch{notify('Layout changed for this tab only')}
  arrange();closeModal();
 },'primary');
 function draw(){
  save.disabled=draft.hidden.length>=draft.order.length;
  list.replaceChildren();
  draft.order.forEach((id,i)=>{
   const row=add(list,'div','','row adjust'),label=add(row,'label','','row'),check=add(label,'input');
   check.type='checkbox';check.checked=!draft.hidden.includes(id);label.append(panelNames[id]);
   check.onchange=()=>{draft.hidden=check.checked?draft.hidden.filter(k=>k!==id):[...draft.hidden,id];save.disabled=draft.hidden.length>=draft.order.length};
   if(id==='diag')return;
   const move=j=>{[draft.order[i],draft.order[j]]=[draft.order[j],draft.order[i]];draw()};
   action(row,'Move '+panelNames[id]+' up','chevron',()=>move(i-1),'icon right up').disabled=!i;
   action(row,'Move '+panelNames[id]+' down','chevron',()=>move(i+1),'icon down').disabled=i>=draft.order.length-2;
  });
 }
 draw();
};

function selectPage(){
 const page=location.hash.slice(1);
 const name=page==='cyberpunk'?'themes':[...$('nav').querySelectorAll('a')].some(a=>a.hash==='#'+page)?page:'dashboard';
 document.body.dataset.page=name;
 for(const a of $('nav').querySelectorAll('a')){
  if(a.hash==='#'+name){a.setAttribute('aria-current','page');set('title',a.textContent.trim());document.title='Alpha Link · '+a.textContent.trim()}
  else a.removeAttribute('aria-current');
 }
 for(const id of ['heat','printer','files','console','diag']){
  $(id).hidden=name!=='dashboard'&&name!==id&&!(id==='heat'&&name==='history');
 }
 arrange();
 if(name!=='history')window.focusTrace(null);
 $('deck').hidden=['themes','viewer','machine','macros','calibration','plate'].includes(name);
 for(const id of ['viewer','history','machine','macros','calibration','plate'])$(id).hidden=id!==name;
 $('studio').hidden=name!=='themes';
 document.body.classList.remove('zoom');menu(false);
 window.macroPage?.(name);
 window.platePage?.(name);
 window.themesPage?.(name, page==='cyberpunk');
 if(name==='machine')machine();
 if(name==='history'){jobs();refreshResults(true)}
 stamp='';files();logStamp='';renderLog();
 window.scrollTo(0,0);
 requestAnimationFrame(()=>window.scrollTo(0,0));
}
function go(page){if(location.hash==='#'+page)selectPage();else location.hash=page}
matchMedia('(max-width:1100px)').onchange=()=>menu(false);
function menu(show){
 document.body.classList.toggle('open',show);$('scrim').hidden=!show;
}
$('menu').onclick=()=>matchMedia('(max-width:1100px)').matches?menu(true):document.body.classList.toggle('compact');
$('scrim').onclick=()=>menu(false);$('side').onclick=()=>menu(false);
$('cardLink').onclick=()=>switchTab('sd');
window.addEventListener('hashchange',selectPage);
document.addEventListener('keydown',e=>{
 if(e.key==='Escape'){menu(false);document.body.classList.remove('zoom')}
 if(e.key==='/'&&!$('dialog').open&&!['INPUT','SELECT'].includes(e.target.tagName)&&!$('deck').hidden){
  const field=currentPage()==='console'?'filter':'find';if($(field).offsetWidth){e.preventDefault();$(field).focus()}
 }
});
function render(){
 window.macroStatus?.();
 const link=data?.link,touch=link?.touch,live=online(),j=m?.job;
 window.operatorTools?.tick(j,live);
 const valid=live&&['live','temperature_only'].includes(m?.state);
 const status=!data?'Bridge offline':!live?'Panel offline':!m?'Waiting for data':valid?'Connected':cap(m.state);
 if(status!==lastState){
  monitorEvents.unshift([Math.floor(Date.now()/1000),'Monitor',status]);
  monitorEvents.length=Math.min(monitorEvents.length,60);lastState=status;
 }
 const idleHeat=valid&&j?.state==='idle'&&j.kind==='none'&&!m.print_seconds&&(m.target_centi_c>0||m.drive>0);
 const heatMessage=idleHeat?(['0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(link.version)&&m.state==='live'?'Idle heater active. Use Heater off on the panel or in Console.':'Idle heater active. Check the printer.'):'';
 const warning=!data?'Bridge unavailable. Reconnecting…':!live?'Waiting for the panel. The laptop library is available.':!m?'Waiting for fresh telemetry…':!valid?'Monitor '+cap(m.state)+'. Live readings unavailable.':heatMessage|| (data.bench?'Bench mode uses a separate file library.':'');
 $('warn').hidden=!warning;set('warn',warning);document.body.classList.toggle('online',valid);
 set('connection',status);set('ip',data?.printer||'Disconnected');
 set('firmware',live&&link.version?'v'+link.version:'No panel data');
 const mesh=valid?m?.tune?.mesh_profile:null;
 const total=(m?.tune?.mesh_trim??0)+(m?.tune?.z_applied??0);
 const knownMesh=[0,1,2].includes(mesh)&&Number.isInteger(total);
 $('meshIndicator').hidden=!knownMesh;
 const offset=total===0?'0.00':(total>0?'+':'')+(total/100).toFixed(2);
 set('meshIndicator',knownMesh?'Mesh '+(mesh&&window.operatorTools?window.operatorTools.label(mesh):['off','A','B'][mesh])+(mesh||total?' · Z offset '+offset+' mm':''):'');
 set('screen',live&&touch?touch.screen+' screen':'—');
 set('state',valid?(j?.state==='idle'?'Idle':cap(j?.state)):status);
 $('stateLight').parentNode.style.color=!valid||j?.state==='error'?'var(--bad)':j?.state==='idle'||j?.state==='complete'?'var(--ok)':'var(--accent)';
 set('hotend',valid?temp(m.hotend_centi_c):'—');set('target',!valid?'—':m.target_centi_c===0?'Off':temp(m.target_centi_c));
 set('targetUnit',valid&&m.target_centi_c>0?'°C':'');set('drive',valid?m.drive??'—':'—');
 const known=valid&&j?.state,hasJob=known&&j.state!=='idle'&&j.kind!=='none',pct=hasJob&&Number.isFinite(j.percent)?Math.max(0,Math.min(j.percent,100)):0;
 set('job',!known?'Job unavailable':!hasJob?'No active job':kind(j.kind)+' · '+cap(j.state)+(j.state==='error'?' · code '+(m.job_diagnostics?.reason??'—'):''));
 if(j?.kind==='check'&&m.file_check){
  const check=m.file_check;
  const reasons=['','Use the Alpha Link PLA preset','Unsupported command','Check start and end code','Move outside print area','Extrusion or feed outside limits','Check layer heights','Invalid progress data','Incomplete print file','Check heater settings','Command too long','Check 3 h time limit','Move takes too long','X outside 0 to 75 mm','Y outside 0 to 80 mm'];
  if(j.state==='error'&&check.error)set('job',(reasons[check.error]||'Check failed')+' · line '+check.line);
  else if(j.state==='complete'&&check.layers)set('job','Checked · '+check.layers+' layers · '+duration(check.estimated_time));
 }
 set('pct',known?(hasJob&&j.kind!=='print'?'—':pct+'%'):'—');$('bar').style.width=pct+'%';
 set('elapsed',duration(hasJob?j.elapsed:known&&m.state==='live'?m.print_seconds:null));
 const motors=known&&['idle','complete','canceled','error'].includes(j.state)?m.motors:null;
 const left=motors?.remaining;
 const countdown=motors?.state==='countdown'&&Number.isInteger(left)&&left>0&&left<=300;
 const release=({waiting:'Waiting',releasing:'Releasing',released:'Released',unconfirmed:'Unconfirmed'})[motors?.state];
 if($('remainingLabel'))set('remainingLabel',countdown?'Motors off in':release?'Motors':'Remaining');
 set('remaining',countdown?Math.floor(left/60)+':'+pad(left%60):release||duration(hasJob?j.remaining:null));
 const card=live?(m?.sd||sd?.card):null;
 set('slots',card?.slots?card.count+' / '+card.slots:'—');set('free',card?.state==='ready'?mb(card.free)+' free':card?cap(card.state):'Unavailable');
 $('storage').style.width=(card?.slots?100*card.count/card.slots:0)+'%';$('storage').parentNode.title='File slots used';
 metrics('meters',{'Panel uptime':duration(m?.uptime_ms/1000),'Last check-in':link?.age!=null?link.age+'s ago':'—','Free memory':kb(m?.heap?.free),'Motion source':cap(m?.motion_source),'Samples':m?.samples?.toLocaleString()});
 window.refreshCommands?.();window.refreshTune?.();window.refreshThemes?.(data);files();renderLog();
 if(currentPage()==='machine')machine();
 if(currentPage()==='history'){jobs();refreshResults(false)}
 window.renderChart();
}
async function poll(force=false){
 if(busy)return;
 clearTimeout(timer);busy=true;
 try{
  const next=await get('/status',{},4000);
  const cursor=historyData.samples.at(-1)?.[0]||0;
  const [now,series]=await Promise.all([next.link.recent?get('/monitor').catch(()=>null):null,get('/history?after='+cursor).catch(()=>null)]);
  data=next;m=now;
  if(series){
   historyData={...series,samples:[...historyData.samples.filter(row=>row[0]>=series.now-10800),...series.samples]};
  }
  if(!online()||m?.printing_enabled||m?.upload_busy||m?.sd&&m.sd.state!=='ready'){sd=null;lastSd=0}
  else if(force||Date.now()-lastSd>20000||m?.sd&&sd&&sd.card.count!==m.sd.count){
   lastSd=Date.now();sd=await get('/sd',{},7000).catch(()=>null);
  }
 }catch{data=sd=m=null;lastSd=0}
 finally{busy=false;timer=setTimeout(poll,document.hidden?12000:2700)}
 render();
}
$('refresh').onclick=async()=>{if(!busy){await poll(true);notify(data?'Dashboard refreshed':'Bridge unavailable')}};
document.addEventListener('visibilitychange',()=>{if(!document.hidden)poll(true)});
function collectEvents(){
 const now=new Date();
 const rows=(data?.events||[]).map(([h,text])=>{
  const t=new Date(now);t.setHours(...h.split(':').map(Number),0);
  if(t>now)t.setDate(t.getDate()-1);
  return [Math.floor(+t/1000),'Bridge',text];
 });
 for(const [t,k,s,code,p] of historyData.changes){
  rows.push([t,k==='print'?'Print':'Tools',kind(k)+' · '+cap(s)+(s==='error'?' · reason '+code:'')+(p>0?' · '+p+'%':'')]);
 }
 return [...(window.commandEvents||[]),...rows,...monitorEvents].sort((a,b)=>b[0]-a[0]);
}
function renderLog(){
 if(!paused)events=collectEvents();
 const filter=$('filter').value.toLowerCase(),source=$('source').value;
 const list=events.filter(([t,k,msg])=>(!source||k===source)&&[clock(t),k,msg].join(' ').toLowerCase().includes(filter));
 displayed=list;
 const key=JSON.stringify(list);if(logStamp===key)return;logStamp=key;
 const box=$('log');box.replaceChildren();
 for(const [t,k,msg] of list){
  const row=add(box,'div','','entry');add(row,'time',clock(t));add(row,'b',k,k);add(row,'span',msg,/error|offline|lost/i.test(msg)?'error':'');
 }
 if(!list.length)add(box,'p','No matching events','empty');
 box.scrollTop=0;
}
$('filter').oninput=$('source').onchange=renderLog;
$('pause').onclick=()=>{
 paused=!paused;const e=$('pause');e.replaceChildren();icon(e,paused?'play':'pause');e.title=paused?'Resume live events':'Pause live events';e.setAttribute('aria-label',e.title);e.style.color=paused?'var(--accent)':'';renderLog();
};
$('logExport').onclick=()=>exportFile('alpha-console.txt',displayed.map(([t,k,s])=>[clock(t),k,s].join('\t')).join('\n'));
function url(f){return f.path?'/sd/file/'+encodeURIComponent(f.path):'/files/'+f.id+'/download'}
function thumb(e,f){
 const tile=add(e,'span','','tile');
 if(f.path&&snapshots.has(f.id)){
  const image=snapshots.get(f.id).image,copy=image.cloneNode(false);
  copy.getContext('2d').drawImage(image,0,0);tile.append(copy);
 }
 else if(f.preview){const img=add(tile,'img');img.alt='';img.loading='lazy';img.src='/thumb/'+f.id;img.onerror=()=>{img.remove();icon(tile,'box')}}
 else icon(tile,'box');
 const layers=f.layers||(f.path?snapshots.get(f.id)?.count:null);
 if(layers)add(tile,'span',layers+' layers','layerbadge');

}
function files(){
 const local=(data?.files||[]).filter(f=>!f.archived),archive=(data?.files||[]).filter(f=>f.archived);
 const card=(sd?.rows||[]).map(f=>({...f,id:f.path.slice(0,16),name:f.path.slice(17),
  layers:f.alpha_checked?f.layer_count:null,duration:f.alpha_checked?duration(f.estimated_time):null}));
 const all={sd:card,local,archive};
 if(data&&!preferred&&!local.length&&card.length)tab='sd';
 const key=JSON.stringify([tab,order,all,$('find').value,!!sd,sd?.busy,!!data,m?.upload_busy]);
 if(stamp===key)return;stamp=key;
 for(const b of $('tabs').children){b.setAttribute('aria-pressed',b.value===tab);b.lastElementChild.textContent=b.value==='sd'&&!sd?'—':all[b.value].length}
 const list=all[tab].filter(f=>(f.name+' '+f.id).toLowerCase().includes($('find').value.toLowerCase()));
 if(order==='name')list.sort((a,b)=>a.name.localeCompare(b.name,undefined,{numeric:true}));
 if(order==='size')list.sort((a,b)=>b.size-a.size);
 const rows=$('rows');rows.replaceChildren();
 for(const f of list){
  const row=add(rows,'div','','file'),b=add(row,'button','','desc');b.title='Details · '+f.name;b.onclick=()=>details(f);
  thumb(b,f);const txt=add(b,'span');
  const title=add(txt,'b',f.name);title.title=f.name;
  const short=add(txt,'b',f.name.replace(/\.(gcode|gco|g)$/i,'').replace(/_\d+h\d+m$/i,'').replaceAll('_',' '),'basename');
  short.title=f.name;add(txt,'small',[mb(f.size),f.duration||null,f.id.slice(-8)].filter(Boolean).join('   ·   '));
  const meta=add(row,'div','','tilemeta');
  add(meta,'span',f.duration||mb(f.size));add(meta,'span',f.id.slice(-8));
  if(f.path && data?.link?.version==='0.9.22-dev' && !sd.busy)
    action(row,'Print',null,()=>details(f),'sd-select');
  if(!f.path||!sd.busy){
   const eye=action(row,'Preview '+f.name,'eye',()=>preview(f),'icon preview');
   add(eye,'span','Layers');
   const dl=add(row,'a','','icon');dl.href=url(f);dl.download=f.name;dl.title='Download '+f.name;dl.setAttribute('aria-label',dl.title);icon(dl,'download');
   action(row,f.path?'Remove from SD card':f.archived?'Restore':'Archive',f.path?'trash':f.archived?'history':'archive',()=>changeFile(f),f.path?'icon danger':'icon');
  }
 }
 const unavailable=tab==='sd'&&!sd;
 if(!list.length){
  const empty=add(rows,'div',!data?'Bridge unavailable':unavailable?(m?.upload_busy?'SD upload in progress':'SD card unavailable'):all[tab].length?'No matching files':tab==='archive'?'No archived files':'No files here yet','empty');
  if(unavailable)action(empty,'Browse laptop files','arrow',()=>switchTab('local'),'plain');
 }
 set('summary',unavailable?'Waiting for SD card':list.length+' file'+(list.length===1?'':'s')+'  ·  '+mb(list.reduce((n,f)=>n+f.size,0))+(tab==='sd'?'  ·  '+mb(sd.card.free)+' free':''));
}
function switchTab(t){
 tab=t;preferred=true;$('find').value='';
 try{localStorage.setItem('alpha-library',tab)}catch{}
 files();
}
for(const b of $('tabs').children)b.onclick=()=>switchTab(b.value);
$('find').oninput=files;
$('sort').onclick=()=>{
 const box=modal('Sort files');
 for(const [id,label] of Object.entries({default:'Storage order',name:'File name',size:'Largest first'})){
  action(box,label,null,()=>{order=id;files();closeModal()},order===id?'primary':'').style.cssText='width:100%;margin:5px 0';
 }
};
$('viewall').onclick=()=>go('files');
// File review never runs from upload, preview, polling or modal close.
// Separate button identities prevent a repeated Check tap from approving heat.
function sdReview(box,f){
 const area=add(box,'section','','sd-review');
 const head=add(area,'b','Printer SD · '+f.id.slice(-8));
 const status=add(area,'p','Reading printer…');status.setAttribute('role','status');
 const warning=add(area,'p','Keep the printer in view with the plate empty. Heat + print starts homing and heating.');
 const row=add(area,'div','','row');
 const check=action(row,'Check file',null,()=>send('SD_CHECK',check),'primary');
 const print=action(row,'Heat + print',null,()=>send('SD_PRINT',print),'primary');
 const clear=action(row,'Dismiss result',null,()=>send('SD_DISMISS',clear),'');
 const buttons=[check,print,clear];
 let reading=null,last=0,serial=0,writing=false,timer,notice='',until=0;
 const open=()=>area.isConnected && $('dialog').open;
 function draw(){
   const s=reading;
   const ok=s && !writing && performance.now()-last<3000 && online();
   const ended=s && [1,2].includes(s.kind) && [9,10,11].includes(s.phase);
   const same=s?.file_id===f.id && s.kind===1;
   const review=same && s.phase===10 && s.review_ready===1 && !!s.review_ticket;
   const slot=s?.active,trim=s?.trim_centi_mm?.[slot-1];
   const mesh=slot && Number.isInteger(trim)?'Mesh '+(window.operatorTools?.label(slot)||(slot===1?'A':'B'))+' · '+(trim/100).toFixed(2)+' mm':'Mesh off';
   head.textContent='Printer SD · '+f.id.slice(-8)+(s?' · '+mesh:'');
   check.hidden=!!ended;print.hidden=!review;clear.hidden=!ended;warning.hidden=!review;
   check.disabled=!ok || s.can_check!==1;
   print.disabled=!ok || !review;
   clear.disabled=!ok || !ended || !/^[0-9a-f]{16}$/.test(s.file_id);
   const cause=['','PLA preset','unsupported command','start or end code','travel limits','feed or extrusion limits',
     'layer heights','progress data','incomplete file','heater settings','line length','time limit','move time','X limits','Y limits'];
   const fixes=['','Select the matching PLA profile.','Review the command in the slicer.','Restore the profile start and end code.','Check brim and travel clearance.','Review flow and speed in the slicer.','Check layer height and the active offset.','Enable layer progress markers.','Reslice and upload a fresh copy.','Use the unheated bed preset.','Check long custom commands.','Split the model or reduce print time.','Review very slow moves.','Check the left and right edges including the brim.','Check front and rear travel including the brim.'];
   status.textContent=writing?'Sending…':notice && performance.now()<until?notice:
    !ok?'Waiting for the paired printer…':review?
     'Checked · '+s.layers+' layers · '+duration(s.eta)+'. Approval expires two minutes after the check.':
    same && s.phase===11?'Check failed · '+(cause[s.check_error]||'printer code '+s.reason)+(s.line?' · line '+s.line:'')+' · '+(fixes[s.check_error]||'Check the printer and select the SD file again.'):
    same && s.phase===10?'No current approval. Dismiss the result and check again.':
    ended?'Dismiss the previous '+(s.kind===2?'print':'file check')+' result first.':
    s.kind===1?(same?'Checking this file':'Checking another file')+' · '+s.percent+'%':
    s.kind===2?'Print in progress. Open the dashboard for controls.':
    s.can_check===1?'Check this file with the current mesh. The check runs without heat or motion.':'Waiting for idle printer and SD card.';
 }
 async function read(){
   if(!open() || writing)return;
   const token=++serial;
   try{
     const next=await get('/plate',{},4000);
     if(token!==serial || !open())return;
     reading=next;last=performance.now();
   }catch{if(token===serial)reading=null}
   finally{
     if(token===serial && open() && !writing){
       draw();timer=setTimeout(read,reading?.kind===1&&reading?.phase===4?550:1200);
     }
   }
 }
 async function send(op,button){
   if(!open() || writing || document.hidden || !online() || !reading || button.disabled || button.hidden ||
      performance.now()-last>=3000)return;
   const s=reading,n=op==='SD_DISMISS'?s.file_id:f.id;
   if(op==='SD_PRINT' && (!s.review_ticket || s.review_ready!==1 || s.file_id!==f.id))return;
   const body={session:s.session,op,n};
   if(op==='SD_PRINT')body.ticket=s.review_ticket;
   writing=true;serial++;clearTimeout(timer);draw();
   try{
     const r=await fetch('/plate',{method:'POST',cache:'no-store',signal:AbortSignal.timeout(6500),
       headers:{'X-Api-Key':'example-only','Content-Type':'application/json'},body:JSON.stringify(body)});
     if(!r.ok)throw Error(r.status===409?'Printer state changed. Check the selected file again.':'No confirmed reply. Check the printer before retrying.');
     const reply=await r.json();
     if(!Number.isInteger(reply.accepted))throw Error('No job receipt. Check the printer.');
     notice='';lastSd=0;
     if(op==='SD_PRINT'){
       if(open()){closeModal();go('dashboard')}
       notify('Print request accepted · '+f.name);poll(true);
     }
   }catch(e){
     notice=e.name==='Error'?e.message:'Check printer state before retrying.';
     until=performance.now()+4500;
   }finally{writing=false;reading=null;if(open()){draw();read()}}
 }
 for(const button of buttons)button.onkeydown=e=>{if(e.repeat)e.preventDefault()};
 draw();read();
}
function details(f){
 const box=modal('File details');if(!box)return;
 thumb(box,f);add(box,'h3',f.name);
 if(f.path && data?.link?.version==='0.9.22-dev')sdReview(box,f);
 pairs(box,{Location:f.path?'Printer SD card':f.archived?'Laptop archive':'Laptop',Size:mb(f.size),'File ID':f.id,...(!f.path?{'Added':new Date(f.uploaded/1e6).toLocaleString(),'Estimated time':f.duration||'—',Layers:f.layers||'—',Filament:f.filament||'—','SHA-256':f.sha256}:{})});
 if(f.path&&f.alpha_checked){
  pairs(box,{'File check':'Passed on printer','Estimated time':f.duration,Layers:f.layers,
   'Planned extrusion':Number.isFinite(f.filament_total)?f.filament_total.toFixed(1)+' mm':'—'});
  if(data?.link?.version!=='0.9.22-dev')add(box,'p','Confirm Start on the touchscreen with the printer in view.');
 }
 if(f.path&&sd?.busy){add(box,'p','SD card busy');return}
 const buttons=add(box,'div','','row');
 action(buttons,f.path?'Remove':f.archived?'Restore':'Archive',null,()=>changeFile(f),'');
 action(buttons,'Preview layers','eye',()=>preview(f),'primary right');
}
function preview(f){
 if(f.path&&(!m?.job||!['idle','complete','canceled','error'].includes(m.job.state)||m.upload_busy||!sd||sd.busy)){
  if($('dialog').open)closeModal();
  notify('SD previews are available when the printer is idle.');return;
 }
 closeModal();go('viewer');window.openPreview(f,url(f));
}
function changeFile(f){
 const box=modal(f.path?'Remove from SD card?':f.archived?'Restore file?':'Archive file?');
 add(box,'h3',f.name);
 add(box,'p','ID '+f.id.slice(-8)+' · '+(f.path?'This permanently removes the file from the printer SD card.':f.archived?'Return this file to the laptop library.':'Keep the original on disk and hide it from the active laptop library.'));
 const row=add(box,'div','','row');action(row,'Cancel',null,closeModal,'');
 const b=action(row,f.path?'Remove permanently':f.archived?'Restore':'Archive',null,async()=>{
  b.disabled=true;
  try{
   if(f.path)await post('/sd/remove/'+encodeURIComponent(f.path),null,{'X-Confirm-File':f.path});
   else await post('/files/'+f.id+'/'+(f.archived?'restore':'archive'));
   closeModal();lastSd=0;await poll(true);notify(f.path?'SD file removed':f.archived?'File restored':'File archived');
  }catch{b.disabled=false;add(box,'p','Could not change this file. Refresh to check the current list.')}
 },f.path?'delete right':'primary right');
}
function upload(file){
 if(activeUpload)return;
 const box=modal('Upload G-code');
 const target=add(box,'select');target.id='uploadTarget';target.setAttribute('aria-label','Destination');
 const local=add(target,'option','Laptop · review only');local.value='local';
 const printer=add(target,'option','Printer SD card · upload only');printer.value='sd';
 printer.disabled=!online() || data?.link?.version!=='0.9.22-dev';
 if(!printer.disabled)target.value=window.operatorTools?.destination()||'local';
 add(box,'p',printer.disabled?'Connect the matching 0.9.22-dev panel to upload to SD.':'Choose a destination. Uploading never starts a print.');
 const input=add(box,'input');input.type='file';input.accept='.gcode,.g,.gco';input.setAttribute('aria-label','Choose G-code');
 const note=add(box,'p'),b=action(box,'Upload G-code','upload',async()=>{
  activeUpload=true;input.disabled=b.disabled=$('close').disabled=true;
  note.textContent='Saving '+file.name+'…';
  try{
   const form=new FormData();form.append('file',file,file.name);
   const toCard=target.value==='sd';target.disabled=true;
   const r=toCard?await get('/sd/upload',{method:'POST',body:form,headers:{'X-Api-Key':'example-only'}},930000):await post('/api/files/local',form);
   if(!r.done)throw Error();
   activeUpload=false;closeModal();switchTab(toCard?'sd':'local');go('files');await poll(true);notify(toCard?'Saved to SD · '+r.path.slice(17):'Saved to the laptop library');
  }catch(e){note.textContent=target.value!=='sd'?'Check the filename and laptop storage.':
    ({400:'Use a short G-code filename without special characters.',507:'Free space on the SD card first.',409:'Check the SD list and printer state before retrying.',503:'Check the paired connection and wait until idle.'})[e.message]||'Upload not confirmed. Check the SD list before retrying.'}
  finally{target.disabled=false;activeUpload=false;input.disabled=b.disabled=$('close').disabled=false}
 },'primary right');
 function check(){
  const max=target.value==='sd'?110:128;
  const valid=file&&/\.(g|gco|gcode)$/i.test(file.name)&&file.size>0&&file.size<=max*1024*1024;
  b.disabled=!valid;note.textContent=valid?file.name+' · '+mb(file.size):'Choose a .gcode, .gco or .g file up to '+max+' MiB.';
 }
 target.onchange=check;input.onchange=()=>{file=input.files[0];check()};check();
}
$('upload').onclick=()=>upload();
document.addEventListener('dragover',e=>{
 if(!e.dataTransfer.types.includes('Files'))return;
 e.preventDefault();if(!$('dialog').open)$('drop').hidden=false;
});
document.addEventListener('dragleave',e=>{if(!e.relatedTarget)$('drop').hidden=true});
document.addEventListener('drop',e=>{
 e.preventDefault();$('drop').hidden=true;
 if(!$('dialog').open&&e.dataTransfer.files.length){
  if(currentPage()==='viewer')window.openPreview(e.dataTransfer.files[0]);else upload(e.dataTransfer.files[0]);
 }
});
function machine(){
 const root=$('machine'),l=data?.link,t=online()?l.touch:null,diag=m?.job_diagnostics,off=m?.shutdown;
 if(!root.children.length){
  for(const [name,symbol] of [['Panel','monitor'],['Job diagnostics','wave'],['Storage','sd'],['OrcaSlicer connections','sliders']]){
   const e=add(root,'section','','card'),head=add(e,'div','','head');icon(head,symbol);add(head,'h2',name);add(e,'div');
  }
 }
 window.operatorTools?.settings(root);
 const [panel,job,storage,orca]=[...root.children].map(e=>e.lastElementChild);
 [panel,job,storage].forEach(e=>e.replaceChildren());
 pairs(panel,{'Printer IP':data?.printer,'Firmware':online()?l.version:null,'Build':t?.build,'Uptime':duration(m?.uptime_ms/1000),'Display':t?.screen,'Check-ins':l?.count,'Last check-in':l?.last,'Touch sensor':t?t.adc?'Detected':'Unavailable':null,'Touch map':t?t.saved?'Saved':'Default':null,'Touch tests':Number.isInteger(t?.targets)?t.targets+' / 4':null,'Taps':t?.taps,'Free memory':kb(m?.heap?.free),'Minimum free':kb(m?.heap?.minimum)});
 pairs(job,{'Monitor':cap(m?.state),'Motion source':cap(m?.motion_source),'Job':m?.job?cap(m.job.state):null,'Plan line':diag?.plan_line,'Acknowledged':diag?.acked,'Reason code':diag?.reason,'First fault':diag?.first_fault,'Last heater shutdown':off?'Recorded':'No reading','Acknowledgment':off&&Number.isFinite(off.ack)&&Number.isFinite(off.request)?(off.ack-off.request)+' ms':'—','Rechecks':off?.rechecks,'Final target':off&&off.target!=null?temp(off.target)+' °C':null,'Final drive':off?.drive});
 const card=m?.sd||sd?.card;
 pairs(storage,{'Panel source':t?.source,'Files on display':t?.received,'SD status':cap(card?.state),'File slots':card?.slots?card.count+' / '+card.slots:null,'Free space':mb(card?.free),'Upload limit':mb(card?.upload_limit),'Transfer':m?m.upload_busy?'Busy':'Idle':null,'Laptop files':data?.files.filter(f=>!f.archived).length,'Archived':data?.files.filter(f=>f.archived).length});
 if(orca.dataset.host!==String(data?.printer)||orca.dataset.firmware!==String(l?.version)||!orca.childElementCount){
  orca.replaceChildren();orca.dataset.host=data?.printer;orca.dataset.firmware=String(l?.version);
  const host=data?'http://'+data.printer+':7125':'';
  const p=add(orca,'p');add(p,'b','Printer SD card');add(p,'br');p.append((['0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(l?.version)?
   'Select Alpha Link PLA 0.4 in OrcaSlicer. Check the selected SD file before printing. ':'Select Alpha Moon - Review Only in OrcaSlicer. ')+
   'Choose Moonraker (Klipper) and use '+(host||'the panel address')+'.');
  const q=add(orca,'p');add(q,'b','Laptop library');add(q,'br');q.append('Select Alpha Link - Review Only with OctoPrint at http://127.0.0.1:8766.');
  add(orca,'p',l?.version==='0.9.22-dev'?'Use Upload. On the Printer SD tab choose Print, Check file, then Heat + print. Orca uploads never start a job.':'Use Upload. Start the print on the touchscreen. If Upload and Print reports a start error, check the library before sending again.');
  if(host)for(const [path,name] of [['/server/info','API information'],['/alpha/status','Raw panel status']]){
   const a=add(orca,'a',name,'plain');a.href=host+path;a.target='_blank';a.rel='noreferrer';icon(a,'arrow');
  }
 }
}
let resultsBusy=false,resultsAt=0,resultsStamp='',resultsKey='';
async function refreshResults(force){
 const version=data?.link?.version,ready=online()&&['0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(version);
 const panel=$('printResults');
 panel.hidden=!ready;
 const key=(data?.printer||'')+'-'+version;
 if(key!==resultsKey||!ready){
  resultsKey=key;resultsAt=0;resultsStamp='';
  window.operatorTools?.usage(null);
  $('printLog').replaceChildren();$('printMetrics').replaceChildren();
 }
 if(!ready||resultsBusy)return;
 if(!m||m.upload_busy||m.printing_enabled){
  resultsAt=0;
  set('resultStatus','Showing prior results. The list refreshes when the SD card is free.');
  return;
 }
 if(!force&&Date.now()-resultsAt<30000)return;
 resultsBusy=true;resultsAt=Date.now();$('reloadResults').disabled=true;
 try{
  const report=await get('/sd/prints',{},7000);
  if(!online()||key!==resultsKey)return;
  window.operatorTools?.usage(report.usage);
  const rows=report.jobs,stamp=JSON.stringify(rows);
  if(!Array.isArray(rows))throw Error();
  set('resultStatus',report.write_error?'A result could not be saved. Some prints may be missing.':
     'Latest 32 prints on the SD card, newest first. Print time excludes pauses.');
  if(stamp===resultsStamp)return;
  resultsStamp=stamp;
  const done=rows.filter(r=>r.state==='complete').length;
  const measured=rows.filter(r=>Number.isFinite(r.filament_used));
  const length=measured.reduce((n,r)=>n+r.filament_used,0);
  metrics('printMetrics',{'Completed':done+' / '+rows.length,
    'Canceled':rows.filter(r=>r.state==='canceled').length,
    'Print time':duration(rows.reduce((n,r)=>n+r.print_duration,0)),
    'Reported extrusion':measured.length?(length/1000).toFixed(2)+' m':'—'});
  const root=$('printLog');root.replaceChildren();
  if(!rows.length)add(root,'p','No print results on this card yet.','empty');
  for(const r of rows){
   const card=add(root,'details','','jobrow'),head=add(card,'summary');
   add(head,'span','#'+r.id);const name=add(head,'b',r.filename.slice(17));name.title=name.textContent;
   const state=add(head,'b',cap(r.state));state.style.color=r.state==='error'?'var(--bad)':r.state==='complete'?'var(--ok)':'var(--accent)';
   add(head,'span',duration(r.print_duration));add(head,'span',r.percent+'%');
   const length=Number.isFinite(r.filament_used)?r.filament_used.toFixed(1)+' mm':'unavailable';
   add(card,'p','Layer '+r.layer+' / '+r.layers+' · Extrusion '+length+' · Total time '+duration(r.total_duration));
   add(card,'p',r.commands.toLocaleString()+' acknowledged commands · '+mb(r.size)+(r.reason?' · Fault '+r.reason:''));
  }
 }catch{
  set('resultStatus','Could not read the print results. Check the printer connection and refresh.');
 }finally{resultsBusy=false;$('reloadResults').disabled=false}
}
$('reloadResults').onclick=()=>refreshResults(true);
let jobKey='';
function jobs(){
 const list=historyData.changes,key=JSON.stringify(list);if(jobKey===key)return;jobKey=key;
 const root=$('jobs');root.replaceChildren();const sessions=[];
 for(const [t,k,s,r,p,split] of list){
  let last=sessions.at(-1);
  if(!last||split||k!==last.k||terminal(last.state)||s==='starting'||s==='homing'&&last.state!=='starting'||s===last.state){
   last={t,k,lines:[]};sessions.push(last);
  }
  last.state=s;last.end=t;last.lines.push(clock(t)+'   '+cap(s)+(p>0?'   '+p+'%':'')+(s==='error'?'   Reason '+r:''));
 }
 metrics('stats',{'Sessions':sessions.length,'Complete':sessions.filter(v=>v.state==='complete').length,'Canceled':sessions.filter(v=>v.state==='canceled').length,'Errors':sessions.filter(v=>v.state==='error').length});
 for(const {t,k,state,lines,end} of sessions.reverse()){
  const section=add(root,'details','','jobrow'),head=add(section,'summary');
  add(head,'span',clock(t));add(head,'b',kind(k));const label=add(head,'b',cap(state));label.style.color=state==='error'?'var(--bad)':state==='complete'?'var(--ok)':'var(--accent)';
  add(head,'span',lines.length+' events');add(head,'span','Details  +');
  for(const line of lines)add(section,'p',line);
  action(section,'Inspect temperature trace','wave',()=>{
   window.focusTrace({start:t-30,end:Math.min(historyData.now,Math.max(t+30,end+40)),name:kind(k)+' · '+clock(t)+' – '+clock(end)});
   window.scrollTo({top:0,behavior:'smooth'});
  },'plain');
 }
 if(!sessions.length)add(root,'p','No jobs recorded in this window','empty');
}
$('csv').onclick=()=>exportFile('alpha-telemetry.csv','time,hotend_C,target_C,drive,gap_before\n'+historyData.samples.map(([t,a,b,c,g])=>[new Date(t*1000).toISOString(),a/100,b==null?'':b/100,c,g?1:0].join(',')).join('\n'));
selectPage();poll();

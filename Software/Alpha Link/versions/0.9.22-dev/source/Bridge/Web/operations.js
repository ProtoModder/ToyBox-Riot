'use strict';
// All persisted preferences are scoped to the paired Bridge library.
window.operatorTools=(()=>{
 const el=id=>document.getElementById(id);
 const node=(p,t,v,c)=>{const n=document.createElement(t);n.textContent=v;if(c)n.className=c;p.append(n);return n};
 const slot=n=>n===1?'A':'B';
 const signed=n=>(n>0?'+':'')+(n/100).toFixed(2);
 const time=n=>Math.floor(n/3600)+'h '+Math.floor(n/60%60)+'m '+n%60+'s';
 const points=['Rear left','Rear','Rear right','Left','Center','Right','Front left','Front','Front right'];
 let prefs=null,latest=null,pausedUntil=0,jobStamp='',lastMap='',lastUsage=null,refreshAt=0,loading=false;
 function label(n){return slot(n)+(prefs?.names[n-1]?' · '+prefs.names[n-1]:'')}
 function mesh(s,allowed,send){
  latest=s;
  const button=el('restoreMesh');
  button.hidden=!Number.isInteger(s?.pinned);
  button.disabled=!allowed||!s?.active||!s?.sd;
  button.textContent=s?.pinned?'Forget startup profile':'Use '+(s?.active?label(s.active):'active plate')+' at startup';
  button.onclick=()=>{if(!button.disabled&&s===latest)send(s.pinned?0:s.active)};
  el('restoreHint').textContent=s?.pinned?
    'Startup uses '+label(s.pinned)+'. If you swap plates, turn this off and select the matching profile.':
    'For one fixed plate only. This printer cannot sense a plate swap. Switching profiles or turning compensation off clears this choice.';
  document.querySelectorAll('#pProfiles>div>b').forEach((v,i)=>v.textContent=label(i+1));
  map();
 }
 function map(){
  const root=el('surfaceMap'),s=latest;
  const mode=el('surfaceMode').value;
  const key=JSON.stringify([s?.maps,s?.active,mode,prefs?.names]);
  if(key===lastMap)return;
  lastMap=key;root.replaceChildren();el('shim').textContent='';
  if(!s?.sd||!s.maps){el('mapLegend').textContent='Waiting for the paired printer.';return}
  const [work,a,b]=s.maps,ok=v=>v.length===9&&v.every(x=>Number.isInteger(x)&&x>0);
  const at=mode==='auto'?(ok(work)?0:s.active||[0,a,b].findIndex(v=>v&&ok(v))):Number(mode);
  const diff=mode==='diff'||mode==='change';
  const before=mode==='change'?s.maps[s.active]:a,after=mode==='change'?work:b;
  if(diff&&(!ok(before)||!ok(after)||(mode==='change'&&!s.active))||!diff&&!ok(s.maps[at]||[])){
    el('mapLegend').textContent=mode==='diff'?'Save both A and B to compare them.':mode==='change'?'Enable a saved profile and complete the draft first.':'Complete all nine readings to see a surface.';return
  }
  const values=diff?after.map((v,i)=>v-before[i]):s.maps[at];
  const lo=Math.min(...values),hi=Math.max(...values),spread=hi-lo;
  el('mapLegend').textContent=(diff?(mode==='change'?'Draft minus '+label(s.active):label(2)+' minus '+label(1))+' · change in mm':
    (at?label(at):'Draft')+' · contact Z in mm · '+(spread/100).toFixed(2)+' mm spread')+' · rear at top';
  values.forEach((v,i)=>{
    const cell=node(root,'div','','surfaceCell');
    const level=diff?v:2*v-hi-lo,range=diff?Math.max(Math.abs(lo),Math.abs(hi)):spread;
    const strength=range?Math.round(Math.abs(level)/range*38):0;
    cell.style.backgroundColor='color-mix(in srgb, '+(level>0?'#ef8064':'#5599ed')+' '+strength+'%, var(--card))';
    node(cell,'small',points[i]);node(cell,'b',diff?signed(v):(v/100).toFixed(2));
    node(cell,'small',diff?(v>0?'Raised':v<0?'Lowered':'Unchanged'):v===hi?(spread?'Highest':'Even'):signed(v-hi)+' mm');
  });
  if(diff){el('shim').textContent='Blue is lower, orange is higher. Print offsets are excluded.';return}
  const lows=points.filter((v,i)=>values[i]===lo);
  el('shim').textContent=spread===0?'The nine readings match. No shim indicated.':
   'Lowest area · '+lows.join(', ')+' · '+(spread/100).toFixed(2)+' mm below the highest point. Check the plate seating and repeat the reading. If it repeats, try a thin shim under the low area and measure again. This is a height difference, not a prescribed tape thickness.';
 }
 function service(){
  const msg=el('maintenance');
  const link=el('attention');
  const review=lastUsage?.previous?.name&&lastUsage.interrupted>Number(localStorage.getItem('reviewed-interruption-'+data?.printer)||0);
  const due=prefs?.interval&&lastUsage&&lastUsage.seconds-prefs.serviced>=prefs.interval*3600;
  link.hidden=!(review||due||lastUsage?.fault);
  link.textContent=lastUsage?.fault?'SD totals need attention →':review?'Interrupted print · Review last layer →':'Maintenance reminder · View history →';
  el('serviced').disabled=!prefs||!lastUsage||lastUsage.fault||lastUsage.seconds<prefs.serviced;
  if(!prefs?.interval){msg.textContent='Set a reminder interval under Machine settings.';return}
  if(!lastUsage||lastUsage.fault){msg.textContent='Waiting for reliable printer totals.';return}
  const elapsed=lastUsage.seconds-prefs.serviced;
  const left=prefs.interval*3600-elapsed;
  msg.textContent=elapsed<0?'The card counters changed. Review your service interval.':left<=0?
    'Maintenance reminder · Inspect the nozzle, plate seating and motion hardware before the next job.':
    'Next inspection in '+time(left)+' of print time.';
 }
 function usage(u){
  el('lifetime').hidden=!u;lastUsage=u||null;
  el('attention').hidden=!u;
  if(!u)return;
  const grid=el('usageRows');grid.replaceChildren();
  const values={'Print time':time(u.seconds),'Completed':u.complete,'Canceled':u.canceled,'Failed':u.error,'Interrupted':u.interrupted,
    'Reported extrusion':(u.filament_um/1e6).toFixed(2)+' m','Longest success':time(u.longest)};
  Object.entries(values).forEach(([k,v])=>{let cell=node(grid,'div','');node(cell,'small',k);node(cell,'b',String(v))});
  el('scope').textContent=(u.fault?'Storage warning · Counts may be incomplete. ':'')+
   (u.first?'From SD result #'+u.first+'. ':'From the next recorded print. ')+
   'Time excludes pauses. Extrusion excludes interrupted jobs and '+u.unmeasured+' unmeasured results.';
  service();
  const p=u.previous,box=el('interruption');box.hidden=!p?.name;box.replaceChildren();
  if(p?.name){
   node(box,'h3','Last interrupted job');
   node(box,'b',p.name.slice(17));
   node(box,'p','Last acknowledged layer '+p.completed+' of '+p.layers+' · '+time(p.elapsed)+' · '+
       (p.mesh?'Mesh '+label(p.mesh)+' · '+signed(p.offset)+' mm':'Mesh off'));
   node(box,'p','A reset or missing completion record left this job unfinished. The controller can buffer moves. Actual height is unknown. Clear the plate, verify position and mesh, then check the file for a new print.');
   const reviewed=node(box,'button','Mark reviewed');
   const key='reviewed-interruption-'+data?.printer;
   reviewed.hidden=Number(localStorage.getItem(key)||0)>=u.interrupted;
   reviewed.onclick=()=>{localStorage.setItem(key,String(u.interrupted));reviewed.hidden=true;service()};
   const a=node(box,'a','Open SD files →');a.href='#files';a.onclick=()=>switchTab('sd');
  }
 }
 async function save(change){
   if(!prefs)return;
   const data={...prefs,...change};
   try{
     prefs=await post('/operator',JSON.stringify(data),{'Content-Type':'application/json'});
     service();map();notify('Bridge settings saved');
   }catch{notify('Could not save. Check the plate names and interval.')}
 }
 function settings(root){
  if(el('operatorForm'))return;
  const section=node(root,'section','','card op-settings');
  node(node(section,'div','','head'),'h2','Machine settings');
  const f=node(section,'form','','operatorForm');f.id='operatorForm';
  function field(text,id,tag='input'){
    const label=node(f,'label',text);const input=node(label,tag,'');input.id=id;return input;
  }
  for(let i=0;i<2;i++){
   const v=field('Plate '+slot(i+1),'name'+i);v.maxLength=24;v.placeholder='Plate name';v.value=prefs?.names[i]||'';
  }
  const dd=field('Bridge uploads','destination','select');
  for(const [key,name] of [['local','Laptop · review'],['sd','Printer SD · upload only']])node(dd,'option',name).value=key;
  dd.value=prefs?.destination||'local';
  const interval=field('Inspection interval in hours (0 = off)','interval');
  interval.type='number';interval.min=0;interval.max=10000;interval.required=true;interval.value=prefs?.interval||0;
  const button=node(f,'button','Save settings','primary');button.disabled=!prefs;
  f.onsubmit=e=>{e.preventDefault();save({names:[el('name0').value.trim(),el('name1').value.trim()],interval:Number(interval.value),destination:dd.value})};
  node(f,'p','Names and preferences stay on this Bridge. Set the startup plate under Jog & mesh.');
  for(const [id,name] of [['plate','Plate and offsets'],['themes','Appearance'],['history','Usage and maintenance']])node(f,'a',name+' →').href='#'+id;
 }
 function showPause(){
   const n=el('pauseTime');n.hidden=!pausedUntil;
   if(pausedUntil)n.textContent='Pause · '+Math.max(0,Math.ceil((pausedUntil-performance.now())/1000))+' s left to resume';
 }
 function tick(j,live){
   if(!live||j?.state!=='paused'||j.kind!=='print'){pausedUntil=0;jobStamp=''}
   else if(Number.isInteger(j.pause_left)&&j.pause_left>0){
     const stamp=[j.wall,j.pause_left].join('.');
     if(stamp!==jobStamp){pausedUntil=performance.now()+j.pause_left*1000;jobStamp=stamp}
   }
   showPause();
   if(!live||!j||j.state!=='idle'||data?.link?.version!=='0.9.22-dev'||loading||Date.now()<refreshAt||currentPage()==='history')return;
   refreshAt=Date.now()+60000;loading=true;
   get('/sd/prints',{},7000).then(r=>{if(r.usage)usage(r.usage)}).catch(()=>{}).finally(()=>{loading=false});
 }
 document.addEventListener('DOMContentLoaded',async()=>{
   el('surfaceMode').onchange=map;
   el('serviced').onclick=()=>{if(lastUsage&&!lastUsage.fault)save({serviced:lastUsage.seconds})};
   setInterval(showPause,400);
   try{
    prefs=await get('/operator');
    if(el('operatorForm')){
      el('operatorForm').closest('section').remove();settings(el('machine'));
    }
    if(lastUsage)usage(lastUsage);
    map();
   }catch{notify('Operator settings unavailable. Check your Bridge version.')}
 });
 return {mesh,settings,tick,usage,label,destination:()=>prefs?.destination||'local'};
})();

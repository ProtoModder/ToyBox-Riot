'use strict';
(()=>{
 const el=id=>document.getElementById('p'+id), mm=v=>(v/100).toFixed(2);
 const order=[4,0,1,2,5,8,7,6,3], names=['Rear left','Rear','Rear right','Left','Center','Right','Front left','Front','Front right'];
 const x=i=>1000+(i%3)*2750, y=i=>7000-Math.floor(i/3)*3000;
 const surface=(map)=>map.filter(v=>v>=0);
 const span=vs=>Math.max(...vs)-Math.min(...vs);
 const signed=v=>(v>0?'+':'')+mm(v);
 const paper=()=>[10,20].includes(state?.gauge_centi_mm);
 let state=null, seen=0, visible=false, timer, writing=false, read=null, msg='', expiry=0;
 const actions=[],steps=[];
 let coarse=100,fine=10;
 function make(parent,txt,tag='button'){
   const node=document.createElement(tag);node.textContent=txt;parent.append(node);return node;
 }
 function wire(b,op,n,allowed){
   b.disabled=true;
   actions.push([b,allowed]);
   b.onclick=()=>{
     if(!state || writing || !visible || b.disabled || performance.now()-seen>3000)return;
     const session=state.session;
     send(session,op,n());
   };
   return b;
 }
 function message(text){msg=text;expiry=performance.now()+4500}
 function stepGroup(id,items,isFine){
   for(const v of items){
     const b=make(el(id),(isFine && v<100?mm(v):v/100)+' mm');
     steps.push([b,v,isFine]);
     b.onclick=()=>{if(isFine)fine=v;else coarse=v;paint()};
   }
 }
 stepGroup('Coarse',[100,500,1000],false);stepGroup('Fine',[1,5,10,100],true);
 const axes=[...'XYZ'].map(axis=>{
   const b=make(el('Axes'),'','b');make(b,axis,'i');return make(b,'—','span');
 });
 const zero=()=>0;
 // Never use a bare suggested height from a legacy panel as evidence of
 // a reading. The enabled profile and an editable draft are independent.
 const clearance=(s,i)=>{
   if(i==null)return 0;
   const raw=s.maps[s.active]?.[i]||0;
   const active=s.active?raw+Math.max(0,s.trim_centi_mm?.[s.active-1]||0):0;
   const contact=Math.max(active,s.maps[0][i]);
   return contact>0?Math.max(20,contact+10):0;
 };
 const floor=(s,i)=>Math.max(100,s.coarse_floor||0,...(i==null?order:[i]).map(k=>clearance(s,k)));
 const indicator=make(el('Axes').parentElement,'Mesh · —','strong');
 indicator.id='pMeshIndicator';el('Live').before(indicator);
 const recheck=make(el('Adjust').parentElement,'','section');
 recheck.id='pCenterRecheck';recheck.hidden=true;
 const heading=make(recheck,'Center recheck','h3');
 const guide=make(recheck,'','p');
 const readout=make(recheck,'','div');
 const amounts=['Saved','New','Change'].map(label=>{
   const b=make(readout,label,'span');return make(b,'—','strong');
 });
 const centerButtons=make(recheck,'','div');
 wire(make(centerButtons,'Go to center'),'POINT',()=>4,s=>s.ref && s.active && here()!==4);
 const saveCenter=wire(make(centerButtons,'Save offset'),'RECENTER',()=>state.active-1,
    s=>s.ref && s.sd && s.active && here()===4 && s.center_ready===1 &&
    s.center_trim===s.Z-s.maps[s.active][4] && s.center_trim!==s.trim_centi_mm[s.active-1]);
 saveCenter.id='pSaveCenter';
 wire(el('Home'),'HOME',zero,()=>true);
 for(const [op,label,arrow,pos,can] of [
   ['Y+','Rear','↑','1/2',s=>s.Y+coarse<=8000],
   ['X-','Left','←','2/1',s=>s.X>=coarse],
   ['X+','Right','→','2/3',s=>s.X+coarse<=8000],
   ['Y-','Front','↓','3/2',s=>s.Y>=coarse],
   ['Z-','Bed up','↑','',s=>s.Z>=coarse+floor(s,here())],
   ['Z+','Bed down','↓','',s=>s.Z+coarse<=9800]]){
   const b=make(el(pos?'Pad':'Z'),'');
   if(pos)b.style.gridArea=pos;
   make(b,arrow,'b');make(b,label,'span');
   if(op==='Z+')b.id='pDown';
   wire(b,op,()=>coarse,s=>s.ref && can(s));
 }
 // Separate DOM targets keep a press from changing commands if the hold expires.
 const lower=make(el('Z'),'');
 lower.id='pLower';lower.hidden=true;
 lower.onkeydown=e=>{if(e.repeat && (e.key==='Enter'||e.key===' '))e.preventDefault()};
 make(lower,'↓','b');make(lower,'Bed down · 1 mm','span');
 const beforeHome=s=>s?.lower_mm===1 && s.seconds===0;
 wire(lower,'LOWER',()=>100,beforeHome);
 const jogHint=el('JogHint'),normalHint=jogHint.textContent;
 make(el('Pad'),'XY','span');
 wire(el('Approach'),'APPROACH',zero,s=>s.ref && s.guard>0 && s.guard<=100 && s.Z<=500 && s.Z>100);
 wire(el('Near'),'APPROACH',()=>1,s=>s.ref && s.guard>0 && s.near_z>=s.guard && s.Z<=500 && s.Z>s.near_z);
 wire(make(el('Adjust'),'↑  Bed up'),'Z-',()=>fine,s=>s.ref && s.Z>=fine && ((s.X<=7500 && fine<100) || s.Z-fine>=floor(s,here())));
 wire(make(el('Adjust'),'↓  Bed down'),'Z+',()=>fine,s=>s.ref && s.Z+fine<=9800);
 const grid=names.map((label,i)=>{
   const b=make(el('Grid'),'');b.title=label+' · X '+mm(x(i))+' · Y '+mm(y(i));
   b.setAttribute('aria-label',label);
   make(b,'—','b');make(b,'','small');
   return wire(b,'POINT',()=>i,s=>s.ref);
 });
 const next=()=>order.find(i=>state.maps[0][i]<0);
 const here=()=>order.find(i=>state.xyz[0]===x(i)&&state.xyz[1]===y(i));
 const guided=s=>s?.guide>=1 && s.guide<=9;
 // p11 verifies the last completed jog in the ESP32 session. A cached Last
 // value is for comparison only and can never override its decision.
 const canMark=s=>s.mark_ready===1 || (s.mark_ready===undefined &&
   (!Array.isArray(s.last_z) || s.last_z[here()]===s.Z));
 wire(el('GuideHome'),'GUIDE',()=>1,s=>s.sd && s.guide===0 && !s.ref);
 wire(el('Guide'),'GUIDE',zero,s=>s.sd && Number.isInteger(s.guide) && !guided(s) && s.ref);
 wire(el('Leave'),'LEAVE',zero,s=>guided(s) && s.ref);
 wire(el('Advance'),'ADVANCE',here,s=>s.ref && s.sd && guided(s) &&
   s.guide_ready===1 && order[s.guide-1]===here() && s.Z>0 && s.Z<=9800);
 wire(el('Mark'),'MARK',here,s=>!guided(s) && s.ref && s.sd && (!paper() || s.Z>0) && s.Z<=9800 && here()!=null && canMark(s));
 wire(el('NextBtn'),'POINT',next,s=>s.ref && next()!=null);
 wire(el('Reset'),'CLEAR',zero,s=>!guided(s) && s.sd && s.mask);
 wire(el('Off'),'OFF',zero,s=>s.sd && s.active);
 const trimAllowed=(s,n)=>{
   if(!s.sd||!s.active||!Array.isArray(s.trim_centi_mm))return false;
   const v=s.trim_centi_mm[s.active-1]+n;
   return s.maps[s.active].every(z=>z+v>0&&z+v<=9800);
 };
 if(el('TrimSteps')){
   for(const sign of [-1,1]){
     const row=make(el('TrimSteps'),'','div');
     make(row,sign<0?'Closer':'Farther','b');
     for(const n of [1,5,10])wire(make(row,signed(sign*n)),sign<0?'CLOSER':'FARTHER',()=>n,s=>trimAllowed(s,sign*n));
   }
   wire(make(el('Trim'),'Reset saved offset'),'ZERO',zero,s=>s.sd && s.active && !!s.trim_centi_mm?.[s.active-1]);
 }
 // Save one absolute signed value. The display follows the printer until
 // edited and never carries an unsaved entry across profiles or boots.
 const exact=el('ExactValue'),saveExact=el('ExactSave'),keep=el('Keep'),dismiss=el('Dismiss');
 let editing=false,identity='',pendingSave=null;
 function parseOffset(){
   const v=exact.value.trim().replace(',','.');
   return /^[+-]?(?:\d{1,2}(?:\.\d{1,2})?|\.\d{1,2})$/.test(v)?Math.round(Number(v)*100):null;
 }
 function offsetValid(s,n){
   const map=s?.maps?.[s.active];
   return !!s?.active && Number.isInteger(n) && Math.abs(n)<9800 && map?.length===9 &&
     map.every(z=>Number.isInteger(z) && z>0 && z+n>0 && z+n<=9800);
 }
 function saveValue(n){
   if(!visible || writing || !state?.idle || !state.sd || performance.now()-seen>3000 ||
      !offsetValid(state,n) || n===state.trim_centi_mm[state.active-1])return;
   send(state.session,state.active===1?'SET_A':'SET_B',n);
 }
 exact.oninput=()=>{editing=true;paint()};
 saveExact.onclick=()=>{if(!saveExact.disabled)saveValue(parseOffset())};
 keep.onclick=()=>{if(!keep.disabled && state?.offer_slot===state?.active)saveValue(state.offer_trim)};
 const ended=s=>[1,2].includes(s?.kind) && [9,10,11].includes(s.phase) && /^[0-9a-f]{16}$/.test(s.file_id);
 dismiss.onclick=()=>{
   if(visible && !dismiss.disabled && !writing && ended(state) && performance.now()-seen<3000)
     send(state.session,'SD_DISMISS',state.file_id);
 };
 function showOffset(s,fresh,ok){
   el('Exact').hidden=!(s?.active && Number.isInteger(s.offer_slot));
   if(el('Exact').hidden){if(s && !s.active){editing=false;identity='';pendingSave=null}return}
   const slot=s.active===1?'A':'B',key=s.session.split('.')[0]+slot;
   if(identity!==key){editing=false;pendingSave=null;identity=key}
   const old=s.trim_centi_mm[s.active-1];
   let response='';
   if(fresh && s.idle && pendingSave && pendingSave.key===key && pendingSave.session!==s.session){
      if(old===pendingSave.value && !s.error){editing=false;response='Saved to '+slot+' · '+signed(old)+' mm';}
      else response='Save unverified. Read the saved value above.';
      pendingSave=null;message(response);
   }
   if(!editing)exact.value=mm(old);
   const n=parseOffset(),valid=offsetValid(s,n);
   saveExact.textContent='Save to '+slot;
   saveExact.disabled=!ok || !s.sd || n===old || !valid;
   exact.disabled=!ok || !s.sd;
   keep.hidden=s.offer_slot!==s.active || !offsetValid(s,s.offer_trim) || s.offer_trim===old;
   keep.textContent='Save last Live Z total to '+slot+' · '+signed(s.offer_trim)+' mm';
   keep.disabled=keep.hidden || !ok || !s.sd;
   dismiss.hidden=!ended(s);dismiss.disabled=!fresh || writing || dismiss.hidden;
   el('ExactNote').textContent=response || (writing || s.busy?'Waiting for printer…':
     !fresh?'Waiting for current settings.':ended(s)?'Dismiss the result before saving an offset.':
     !s.idle?'Save after the print. Live Z stays available during printing.':
     n==null?'Enter millimeters with up to two decimal places.':
     !valid?'This offset would put a point outside Z travel.':
     n!==old?'New total '+signed(n)+' mm. The grid stays unchanged.':'Negative moves closer. Positive moves farther away.');
 }
 const slots=['A','B'].map((name,i)=>{
   const row=make(el('Profiles'),'','div');make(row,'Profile '+name,'b');
   const desc=make(row,'Empty','span'),slot=()=>i;
   const save=make(row,'Save '+name);
   save.dataset.profileSave=i;
   wire(save,'SAVE',slot,s=>s.sd && s.active!==i+1 && s.valid);
   wire(make(row,'Load'),'LOAD',slot,s=>s.sd && s.maps[i+1][0]>=0);
   wire(make(row,'Enable'),'ENABLE',slot,s=>s.sd && s.active!==i+1 && s.maps[i+1][0]>=0);
   return desc;
 });
 function paint(){
   const s=state, fresh=s && performance.now()-seen<3000;
   const ok=fresh && s.idle && !writing;
   const ref=fresh && s.seconds>1;
   showOffset(s,fresh,ok);
   window.operatorTools?.mesh(fresh?s:null,ok,n=>{
     if(!visible||writing||!state?.idle||s!==state||performance.now()-seen>3000)return;
     send(s.session,'PIN',n);
   });
   const vs=s?surface(s.maps[0]):[];
   if(el('Trim')){
     el('Trim').hidden=!Array.isArray(s?.trim_centi_mm);
     el('TrimValue').textContent=s?.active&&s.trim_centi_mm?
       (s.active===1?'A':'B')+' · '+signed(s.trim_centi_mm[s.active-1])+' mm':'Enable A or B first';
   }
   const height=el('Height');
   if(height)height.textContent=s?.full_height===1 ?
     'Z follows the mesh on every layer. Beyond the grid the ESP32 holds the nearest edge value.' :
     s ? 'This firmware fades correction between 1 and 5 mm. It holds the nearest edge value outside the grid.' :
     'The ESP32 holds edge values beyond the grid.';
   const [X,Y,Z]=s?.xyz||[];
   const guard=ref?clearance(s,here()):0;
   const view={...s,X,Y,Z,ref,guard,valid:vs.length===9 && Math.max(...vs)<=9800 && (!paper() || Math.min(...vs)>0)};
   for(const [b,allowed] of actions)b.disabled=!(ok && allowed(view));
   const manual=beforeHome(s);
   lower.hidden=!manual;
   el('Down').hidden=manual;
   jogHint.textContent=manual?'Check for room below the bed. Each tap lowers it 1 mm. Home for other moves.':normalHint;
   for(const [b,v,k] of steps){
     b.disabled=!k && manual;
     b.setAttribute('aria-pressed',v===(k?fine:manual?100:coarse));
   }
   axes.forEach((a,i)=>a.textContent=ref?mm(s.xyz[i]):'—');
   const slot=s?.active===1?'A':s?.active===2?'B':'';
   const old=s?.trim_centi_mm?.[s.active-1];
   indicator.textContent=!fresh?'Mesh · —':!s.sd?'Mesh · SD offline':slot?
     'Mesh '+slot+(Number.isInteger(old)?' · '+signed(old)+' mm':''):'Mesh off';
   recheck.hidden=guided(s)||!(fresh && s.sd && slot && Number.isInteger(old) && Number.isInteger(s.center_ready) && (s.idle||s.busy));
   if(!recheck.hidden){
     const center=ref && here()===4;
     const measured=center && s.center_ready===1 && s.center_trim===Z-s.maps[s.active][4];
     heading.textContent='Center recheck · Mesh '+slot;
     guide.textContent=!ref?'Remove the gauge and home XYZ first.':!center?
       'Remove the gauge before moving. The draft stays separate.':
       !measured?'Use one 0.10 mm sheet. Fine-jog Z until you feel light drag.':
       s.center_trim===old?'The saved offset matches this reading.':
       'At light paper drag, save to replace the offset. The nine points stay unchanged. Recheck the file.';
     amounts[0].textContent=signed(old)+' mm';
     amounts[1].textContent=measured?signed(s.center_trim)+' mm':'—';
     amounts[2].textContent=measured?signed(s.center_trim-old)+' mm':'—';
   }
   const live=el('Live');
   live.dataset.tone=ok && ref?'ok':'warn';
   live.textContent=writing?'Sending…':!fresh?msg||'Waiting for the printer…':s.busy?'Working…':
    performance.now()<expiry?msg:!s.idle?'Waiting for idle status…':
    s.error?({1:'Check the SD profile',13:'Check controller limits',14:'Position mismatch. Home again.',8:'Move outside bounds'}[s.error]||'Controller error '+s.error+'. Check the printer.'):
    ref?'Ready · '+s.seconds+' s position hold':manual?'Check below the bed before lowering. Clear the plate before Home.':'Clear the plate and remove the gauge before homing';
   el('Ref').textContent=ref?'mm':'Unreferenced';
   el('Gauge').textContent=!fresh?'Waiting for mesh reference…':paper()?
     (s.gauge_centi_mm===10?'Single sheet · 0.10 mm':'Folded paper · 0.20 mm')+'  /  Reading above, Z correction below':
     '0.9.20 · Relative mesh only. Set the gap at the lowest reading.';
   const walking=guided(s);
   el('Walk').hidden=!(fresh && Number.isInteger(s.guide));
   el('GuideHome').hidden=walking||ref;
   el('Guide').hidden=walking||!ref;
   el('Leave').hidden=!walking;
   el('Advance').hidden=!walking;
   el('Mark').hidden=walking;
   el('NextBtn').hidden=walking;
   el('Reset').hidden=walking;
   if(!fresh){
     el('Mode').textContent='Mesh status unavailable';
     el('Near').hidden=true;
     return;
   }
   const range=v=>signed(Math.min(...v)-s.gauge_centi_mm)+' to '+signed(Math.max(...v)-s.gauge_centi_mm)+' mm';

   const i=next(),at=ref?here():undefined;
   const recent=k=>s.last_z?.[k]??-1;
   const val=z=>z>=0?mm(z):'—';
   el('Near').hidden=!(guard>0 && s.near_z>=guard && at!=null);
   el('Near').textContent=s.near_z?'To '+mm(s.near_z)+' mm':'Approach';
   el('Next').textContent=at!=null?names[at]+' · Z '+mm(Z)+' · Set '+val(s.maps[0][at])+' · Last '+val(recent(at)):i==null?'All points recorded':'Next · '+names[i];
   el('NextBtn').textContent=i==null?'Complete':i===4?'Go to center':'Go to point '+(i+1);
   const assisted=Number.isInteger(s.mark_ready);
   const prompt=fine>=100?'Select 0.10 mm or smaller, then jog Z.':'Fine jog Z until one sheet has light drag.';
   const waiting=assisted && at!=null && !s.busy && s.idle && !(walking?s.guide_ready:s.mark_ready);
   el('Mark').textContent=waiting?'Fine jog first':at!=null && s.maps[0][at]>=0?'Update Z':'Record Z';
   el('Count').textContent=vs.length+' / 9';
   if(walking){
     const end=s.guide===9,point=order[s.guide-1];
     el('WalkStep').textContent=s.guide+' / 9 · '+names[point];
     el('Advance').textContent=(s.maps[0][point]>=0?'Update':'Set')+(end?' + finish':' + next');
     el('GuideNote').textContent=s.busy?'Waiting for verified position…':!s.guide_ready?
       (assisted?prompt:'Jog Z until one 0.10 mm sheet has light drag. The guide waits for your adjustment.'):
       end?'The last reading lifts Z. Save the finished grid to A or B.':
       'Next is '+names[order[s.guide]]+'. Set lifts Z before moving. Keep hands clear.';
   }else{
     el('WalkStep').textContent=s.guide===10?'9 / 9 · Complete':'Guided calibration';
     el('GuideNote').textContent=s.guide===10?'Save to A or B, or select a square to refine one point.':
        s.busy?'Waiting for verified position…':waiting?
          (guard===Z?'At approach height. ':!guard?'No reading here. Approach manually. ':'')+prompt:
        (!ref?'Clear the plate before homing. ':'')+(assisted?
          'Known points approach automatically from Z 5.00. Fine jog before recording.':
          'Start at the center and work around the edge. Tap any square for a single edit.');
   }
   grid.forEach((b,i)=>{
     const z=s.maps[0][i];
     b.dataset.saved=z>=0;
     b.setAttribute('aria-current',at===i);
     b.firstChild.textContent=z<0?String(i+1):mm(z);
     b.lastChild.textContent=z<0?(recent(i)>=0?'Last '+mm(recent(i)):x(i)/100+' · '+y(i)/100):paper()?
      'Z '+signed(z-s.gauge_centi_mm):Math.max(...vs)===z?'High':mm(Math.max(...vs)-z)+' low';
     b.title=names[i]+' · X '+mm(x(i))+' · Y '+mm(y(i))+
       (z>=0?' · Contact Z '+mm(z)+' mm · '+mm(Math.max(...vs)-z)+' mm below highest':'');
     b.setAttribute('aria-label',b.title+(z>=0 && paper()?' · Correction '+signed(z-s.gauge_centi_mm)+' mm':''));

   });
   el('Span').textContent=walking?'Exit keeps the recorded draft. A square opens an individual edit.':
    paper() && ref && at!=null && Z===0?'Z is at the endstop. Recheck the gauge and the mechanical stop.':
    view.valid?'Spread '+mm(span(vs))+' mm · '+(paper()?'Z correction '+range(vs):'reference Z '+mm(Math.min(...vs))+' mm')+'. Save to A or B below.':
    vs.length===9?'Check each point for a valid machine position.':
    !guard?'Select a point and jog Z manually for a first reading. Enable a saved mesh or record a point for assisted approach.':
    s.last_z?'Last shows your last fine adjustment. Only Record Z or Update Z changes the draft.':
    'Select a point, go to Z 1 mm, then fine tune and record Z.';
   for(const key of document.querySelectorAll('[data-profile-save]')){
     const slot=Number(key.dataset.profileSave);
     const replace=s.maps[slot+1][0]>=0;
     key.textContent=(replace?'Replace ':'Save ')+(slot?'B':'A');
     key.title=replace?'Replaces all nine readings and resets the saved offset.':'Save the current grid.';
   }
   el('Mode').textContent=!s.sd?'SD offline':s.active?'Compensating · '+(s.active===1?'A':'B'):'Compensation off';
   slots.forEach((desc,i)=>{
     const v=surface(s.maps[i+1]);
     desc.textContent=v.length?mm(span(v))+' mm spread · '+(paper()?range(v):'reference '+mm(Math.min(...v)))+(s.trim_centi_mm?' · Offset '+signed(s.trim_centi_mm[i])+' mm':'')+(s.active===i+1?' · Active':''):'Empty';
   });
   el('Compare').textContent=!s.sd?'SD unavailable':s.maps[1][0]>=0 && s.maps[2][0]>=0?
    'B minus A · '+s.maps[2].map((v,i)=>mm(v-s.maps[1][i])).join(' / ')+' mm': 'Use A before shimming and B after.';
 }
 async function send(session,op,n){
   writing=true;paint();clearTimeout(timer);
   try{
     if(read)await read;
     if(!visible || (op==='SD_DISMISS'?!ended(state):!state?.idle) || state.session!==session)throw Error('State changed. Check the printer.');
     const r=await fetch('/plate',{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},
       body:JSON.stringify({session,op,n}),signal:AbortSignal.timeout(5500)});
     if(!r.ok)throw Error((await r.text()).slice(0,110));
     await r.json();msg='';expiry=0;
     if(op==='SET_A'||op==='SET_B')pendingSave={key:identity,value:n,session};
   }catch(e){message(e.name==='Error'?e.message:'Check the panel before retrying.')}
   finally{writing=false;seen=-10000;poll()}
 }
 function poll(){
   clearTimeout(timer);
   if(read || writing || !visible)return;
   read=(async()=>{
     try{
       const r=await fetch('/plate',{cache:'no-store',signal:AbortSignal.timeout(5000)});
       if(!r.ok)throw Error((await r.text()).slice(0,110));
       const data=await r.json();
       if(!data.session || data.maps?.length!==3 || !data.maps.every(v=>v.length===9) || data.xyz?.length!==3)throw Error('Invalid plate report');
       state=data;seen=performance.now();
     }catch(e){state=null;message(e.name==='Error'?e.message:'Printer unavailable')}
     finally{read=null;paint();if(visible && !writing)timer=setTimeout(poll,state?.busy?180:state?.seconds>1?650:1150)}
   })();
 }
 window.platePage=name=>{
   visible=name==='plate';clearTimeout(timer);
   if(visible){seen=-10000;paint();poll()}
 };
 window.platePage(document.body.dataset.page);
})();

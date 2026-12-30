'use strict';
(()=>{
 let presentGuide;
 const ops = {
  home:['Home all','Home XYZ with heater off, then lift 5 mm','M3 11 12 3l9 8M6 10v10h12V10M10 20v-6h4v6'],
  release:['Motors off','Release all steppers','M12 2v9M6 5a9 9 0 1 0 12 0'],
  preheat:['Preheat PLA','Heat only, no extrusion','M9 13V5a3 3 0 0 1 6 0v8a5 5 0 1 1-6 0M12 9v8'],
  load:['Load filament','Feed only','M12 3v12m-5-5 5 5 5-5M4 16v4h16v-4'],
  unload:['Unload filament','Retract only','M12 15V3m-5 5 5-5 5 5M4 16v4h16v-4'],
  purge:['Purge nozzle','Feed only','M5 3h14v5H5zM8 8v3l4 4 4-4V8M12 18v3'],
  park:['Park head','Home XYZ with heater off, then Z5','M3 12h5m8 0h5M12 3v5m0 8v5M5 12a7 7 0 1 0 14 0 7 7 0 1 0-14 0'],
  cool:['Cooldown','Turn off and verify heater','M12 2v20M3 7l18 10M3 17 21 7M9 4l3 3 3-3M9 20l3-3 3 3']
 };
 let previousEdit=null,priorSD=null;
 let bank=null,items=[],selected=0,preview=0,pending=false,loading=false;
 const same=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const dirty=()=>bank&&!same(items,bank.items);
 const copy=x=>structuredClone(x);
 function glyph(parent,op){
  const ns='http://www.w3.org/2000/svg',svg=document.createElementNS(ns,'svg');
  const path=document.createElementNS(ns,'path');
  svg.setAttribute('viewBox','0 0 24 24');svg.setAttribute('class','ico');
  svg.setAttribute('aria-hidden','true');path.setAttribute('d',ops[op][2]);svg.append(path);parent.append(svg);
 }
 async function request(path,body){
  const response=await fetch('/macros'+path,{cache:'no-store',signal:AbortSignal.timeout(13500),
   ...(body?{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},body:JSON.stringify(body)}:{})});
  if(!response.ok)throw Error((await response.text()).slice(0,180)||'Macro request failed');
  return response.json();
 }
 function invalid(){
  for(const [i,item] of items.entries()){
   const prefix='Slot '+(i+1)+' · ';
   if(!/^[a-zA-Z0-9][a-zA-Z0-9 _-]{0,18}$/.test(item.name)||item.name.endsWith(' '))
    return prefix+'Start with a letter or number. Use letters, numbers, spaces, _ or - and end without a space.';
   if(items.some((it,j)=>j!==i&&it.name===item.name))return prefix+'Choose a unique name.';
   for(const [j,s] of item.steps.entries()){
    if(j&&['home','park'].includes(s.op))return prefix+'Homing must be the first step.';
    if(s.op==='release'&&j!==item.steps.length-1)return prefix+'Motors off must come last.';
    for(const [key,min,max,unit] of [['mm',1,5,'mm'],['seconds',10,60,'seconds']]){
     if(key in s&&(!Number.isInteger(s[key])||s[key]<min||s[key]>max))
      return prefix+'Step '+(j+1)+' needs '+min+'–'+max+' '+unit+'.';
    }
   }
  }
  return '';
 }
 function explain(s){
  return ops[s.op][0]+('seconds' in s?' · 205 °C · '+s.seconds+' s':'')+('mm' in s?' · '+s.mm+' mm/tap':'');
 }
 function homeDetail(){
  const version=data?.link?.version;
  const compatible=online()&&(bank.compatible||[bank.firmware]).includes(version);
  return compatible&&version==='0.9.0-macros'?'Home XYZ below 45 °C. No lift on v0.9.0.':
   compatible?(['0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.21-p11'].includes(version)?ops.home[1]:'Home XYZ below 45 °C, then lift 5 mm'):'Home XYZ below 45 °C. The 5 mm lift requires v0.9.1.';
 }
 function updateStatus(){
  if(!bank)return;
  const changed=dirty(),error=invalid();
  $('mcUndoEdit').disabled=pending||!previousEdit;
  $('mcRecoverSD').hidden=!priorSD;
  $('mcRecoverSD').disabled=pending;
  cacheDraft();
  const version=data?.link?.version;
  const compatible=online()&&(bank.compatible||[bank.firmware]).includes(version);
  if($('mcPresent')){
   const supported=compatible&&['0.9.2-macros','0.9.3-macros','0.9.4-macros','0.9.5-macros','0.9.6-macros','0.9.7-macros','0.9.8-macros','0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.21-p11'].includes(version);
   const timed=['0.9.7-macros','0.9.8-macros','0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.21-p11'].includes(version);
   const page3=compatible&&(timed||version==='0.9.6-macros');
   const bridgePresent=['0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.21-p11'].includes(version)&&online();
   $('mcPresent').hidden=bridgePresent;
   $('macroPresent').hidden=!bridgePresent;
   set('mcPresent',supported?'Panel only':online()?'Requires v0.9.2':'Offline');
   $('mcPresent').classList.toggle('ready',supported);
   $('mcPresentStart').hidden=!page3;
   if(page3)set('mcPresentStart',['0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.21-p11'].includes(version)?
       'Leave the axes untouched. With the heater off, you can present while the nozzle cools. Use within 5 minutes of printing or 60 seconds of homing. Never home Z over a print.':timed?
       'Leave the axes untouched and let the nozzle cool below 45 °C. After a print, use Present print within 5 minutes. After homing or presenting, the window is 60 seconds. Motors release after 5 idle minutes. Never home Z over a print.':
       'Leave the axes untouched and let the nozzle cool below 45 °C. Use Present print within 10 minutes of a verified print or 60 seconds of verified motion. Never home Z over a print.');
   if(!presentGuide)presentGuide=$('mcPresentGuide').textContent;
   set('mcPresentGuide',bridgePresent?
       'Dismiss the completed result first. If Z is below 90 mm, the bed moves to Z90. Otherwise Z stays put. Only X and Y home.':
       page3?presentGuide:supported?
       'After a completed cube, select Present print on the touchscreen once the nozzle is below 45 °C.':
       'Connect a compatible printer to see its touchscreen instructions.');
  }
  const homeHint=homeDetail();
  for(const el of $('macros').querySelectorAll('.mc-home-hint')){
   if(el.textContent!==homeHint)el.textContent=homeHint;
  }
  const ready=compatible&&m?.sd?.state==='ready'&&m.job?.state==='idle'&&m.state==='live'&&
    m.target_centi_c===0&&m.drive===0&&m.print_seconds===0&&m.upload_busy===false;
  set('mcState',changed?'Unsaved':bank.revision?'Saved · v'+bank.revision:'Defaults');
  $('mcState').classList.toggle('dirty',changed);
  set('mcProblem',error);
  $('mcSave').disabled=pending||!changed||!!error;
  $('mcReset').disabled=pending||!changed;
  $('mcUndo').disabled=pending||!bank.previous;
  $('mcDefaults').disabled=pending||same(items,bank.defaults);
  $('mcNew').disabled=pending||items.length>=8;
  $('mcTemplates').disabled=pending||!bank;
  $('mcRead').disabled=pending||!ready;
  $('mcReview').disabled=pending||!ready||changed||!!error;
  set('mcLink',!online()?'Offline':!compatible?'Local only':ready?'Ready':'Waiting');
  $('mcLink').classList.toggle('ready',ready);
  set('mcInfo',!compatible?(online()?'Panel v'+version+'. ':'')+'Sync requires v'+bank.firmware+'. You can edit and save on this PC.':
   !ready?'Wait for a ready SD card and an idle printer with heat off.':changed?'Save your edits to the bridge before syncing.':
   'Sync replaces the SD routines with your saved Bridge copy. It runs no commands.');
  $('mcEdit').inert=pending;
 }
 function previewPanel(){
  const host=$('mcPreview'),item=items[selected];host.replaceChildren();
  if(!item){set('mcCounter','');add(host,'p','Choose a macro to preview.');return}
  const s=item.steps[preview];
  set('mcCounter','Step '+(preview+1)+' / '+item.steps.length);
  const panel=add(host,'div','','mc-lcd');
  const bar=add(panel,'div','','row');add(bar,'b',item.name||'Untitled');
  glyph(bar,s.op);
  const body=add(panel,'div','','mc-lcd-body');
  add(body,'strong',ops[s.op][0]);
  if('seconds' in s)add(body,'b','205 °C  /  '+(s.seconds||'–')+' sec');
  const detail=add(body,'span',(s.op==='home'?homeDetail():ops[s.op][1])+('mm' in s?' · '+(s.mm||'–')+' mm per tap':''));
  if(s.op==='home')detail.className='mc-home-hint';
  const foot=add(panel,'div','','mc-pair row');
  add(foot,'b','Back');add(foot,'b',s.seconds!=null?'Preheat':'Run step');
  if(item.steps.length>1){
   const nav=add(host,'div','','mc-pages row');
   item.steps.forEach((_,i)=>{
    const b=action(nav,'Preview step '+(i+1),null,()=>{preview=i;draw()},'icon');
    b.textContent=i+1;b.setAttribute('aria-pressed',i===preview);
   });
  }
 }
 function field(host,s,key,title,unit,min,max,i){
  const label=add(host,'label','','mc-field');
  add(label,'span',title);
  const row=add(label,'span','','row');
  const input=add(row,'input');input.type='number';input.min=min;input.max=max;input.step=1;
  input.required=true;input.value=s[key];input.setAttribute('aria-label',title+' for step '+(i+1));
  add(row,'span',unit);
  input.onfocus=()=>{preview=i;previewPanel();highlight()};
  input.oninput=()=>{s[key]=input.value===''?null:input.valueAsNumber;previewPanel();updateStatus()};
 }
 function highlight(){
  [...$('mcEdit').querySelectorAll('.mc-step')].forEach((e,i)=>e.classList.toggle('focused',preview===i));
 }
 function stepRow(parent,item,s,i){
  const steps=item.steps,box=add(parent,'div','','mc-step');
  const top=add(box,'div','','row');
  add(top,'b',pad(i+1),'mc-num');
  const select=add(top,'select');select.setAttribute('aria-label','Action for step '+(i+1));
  for(const [op,[title]] of Object.entries(ops)){
   const option=add(select,'option',title);option.value=op;option.selected=op===s.op;
   option.disabled=(i>0&&['home','park'].includes(op))||(op==='release'&&i<steps.length-1);
  }
  select.onfocus=()=>{preview=i;previewPanel();highlight()};
  select.onchange=()=>{
   steps[i]=copy(bank.defaults.find(d=>d.steps[0].op===select.value).steps[0]);preview=i;draw();
  };
  const controls=add(top,'div','','row right');
  for(const [d,label] of [[-1,'up'],[1,'down']]){
   const j=i+d;
   const b=action(controls,'Move step '+(i+1)+' '+label,null,()=>{
    [steps[i],steps[j]]=[steps[j],steps[i]];preview=j;draw();
   });b.textContent=d<0?'↑':'↓';b.disabled=!steps[j];
  }
  action(controls,'Remove step '+(i+1),'trash',()=>{rememberEdit();steps.splice(i,1);preview=Math.min(i,steps.length-1);draw()}).disabled=steps.length===1;
  if('seconds' in s){
   const fields=add(box,'div','','mc-fields');
   const t=add(fields,'div','','mc-field fixed');add(t,'span','Target');add(t,'b','205 °C');
   if('mm' in s)field(fields,s,'mm','Per tap','mm',1,5,i);
   field(fields,s,'seconds','Hold time','sec',10,60,i);
  }
  const detail=add(box,'p',(s.op==='home'?homeDetail():ops[s.op][1])+('mm' in s?' · 1–5 mm per tap':'')+('seconds' in s?' · 10–60 sec after warmup':''));
  if(s.op==='home')detail.className='mc-home-hint';
 }
 function draw(focus=false){
  const list=$('mcList'),edit=$('mcEdit');list.replaceChildren();edit.replaceChildren();
  set('mcCapacity',items.length+' / 8');
  set('mcSpace',items.length===8?'All slots filled. Edit or remove a macro to make room.':'Each macro can hold up to six steps.');
  items.forEach((item,i)=>{
   const b=add(list,'button');b.setAttribute('aria-pressed',i===selected);
   glyph(b,item.steps[0].op);add(b,'span',item.name||'Untitled');
   add(b,'small',item.steps.length+' step'+(item.steps.length===1?'':'s'),'right');
   b.onclick=()=>{selected=i;preview=0;draw()};
  });
  const item=items[selected];
  if(item){
   const caption=add(edit,'div','','row');
   const title=add(caption,'label','Panel name');title.htmlFor='mcName';
   const count=add(caption,'span',item.name.length+' / 19','right mc-count');
   const row=add(edit,'div','','row');
   const input=add(row,'input');input.id='mcName';input.value=item.name;input.maxLength=19;
   input.oninput=()=>{
    item.name=input.value;count.textContent=input.value.length+' / 19';
    list.children[selected].querySelector('span').textContent=item.name||'Untitled';
    updateStatus();previewPanel();
   };
   action(row,'Remove macro','trash',()=>{
    rememberEdit();items.splice(selected,1);selected=Math.max(0,selected-1);preview=0;draw();
   });
   const label=add(edit,'div','','row mc-label');
   add(label,'b','Steps');add(label,'span',item.steps.length+' / 6','right mc-count');
   item.steps.forEach((s,i)=>stepRow(edit,item,s,i));
   const release=item.steps.at(-1).op==='release';
   const next=action(edit,'+ Add step',null,()=>{
    const i=item.steps.length-(release?1:0);
    item.steps.splice(i,0,{op:'cool'});preview=i;draw();
    edit.querySelectorAll('select')[i].focus();
   },'mc-add');next.disabled=item.steps.length===6;
   const heat=item.steps.some(s=>'seconds' in s),move=item.steps.some(s=>'mm' in s);
   const note=add(edit,'div','','mc-note');
   icon(note,heat?'wave':'device');
   add(note,'p',move?'Feed or retract unlocks after four readings at 200–210 °C. Each move needs a tap. Stop or timeout turns heat off.':
    heat?'Start heating separately. Feed and retract require a tap on the printer.':
    'Run each step separately. Cancel ends the sequence. A restart clears any pending step.');
   if(focus){input.focus();input.select()}
  }else add(edit,'p','Create a macro or restore the defaults to get started.');
  highlight();previewPanel();updateStatus();
 }
 function rememberEdit(){
  previousEdit={items:copy(items),selected};
 }
 let cached='';
 function cacheDraft(){
  if(!bank)return;
  try{
   const text=dirty()?JSON.stringify({revision:bank.revision,items}):'';
   if(text===cached)return;
   if(text)sessionStorage.setItem('alpha-macro-draft',text);
   else sessionStorage.removeItem('alpha-macro-draft');
   cached=text;
  }catch{}
 }
 function draft(){
  try{
   const saved=JSON.parse(sessionStorage.getItem('alpha-macro-draft')||'null');
   if(saved?.revision===bank.revision&&Array.isArray(saved.items)&&saved.items.length<=8&&
     saved.items.every(m=>typeof m?.name==='string'&&Array.isArray(m.steps)&&m.steps.length>0&&m.steps.length<=6&&
     m.steps.every(s=>Object.hasOwn(ops,s?.op))))return saved.items;
  }catch{}
  return bank.items;
 }
 function revert(itemsToUse){
  items=copy(itemsToUse);selected=Math.max(0,Math.min(selected,items.length-1));preview=0;draw();
 }
 async function send(push){
  if(pending||!bank||(push&&dirty()))return;
  const version=bank.revision;
  pending=true;updateStatus();set('mcResult','Reading panel macros…');
  try{
   const sd=await request('/sd');
   if(currentPage()!=='macros'||bank.revision!==version)return;
   if(same(sd.items,push?bank.items:items)){
    set('mcResult','Matches panel revision '+sd.revision+'.');return;
   }
   if(!push){
    rememberEdit();revert(sd.items);
    set('mcResult','Loaded SD revision '+sd.revision+' into the editor.');return;
   }
   if(dirty())return;
   priorSD=copy(sd.items);
   set('mcResult','Writing and verifying…');
   const result=await request('/sd',{revision:version,sdRevision:sd.revision,crc:sd.crc});
   set('mcResult','Verified SD revision '+result.revision+'. Prior SD copy available in this tab.');
  }catch(e){set('mcResult',e.message)}
  finally{pending=false;updateStatus()}
 }
 const recipes=[
  ['Change filament',[{op:'unload',mm:5,seconds:60},{op:'load',mm:5,seconds:60},{op:'purge',mm:2,seconds:30},{op:'cool'}]],
  ['Nozzle cleanup',[{op:'preheat',seconds:30},{op:'purge',mm:1,seconds:30},{op:'cool'}]],
  ['Prepare PLA',[{op:'home'},{op:'load',mm:3,seconds:60},{op:'purge',mm:2,seconds:30},{op:'cool'}]],
  ['Finish service',[{op:'cool'},{op:'release'}]]
 ];
 $('mcTemplates').onclick=()=>{
  if(!bank||pending)return;
  const box=modal('Routine templates');if(!box)return;
  add(box,'p','Idle printer only. Edit each step before saving. Each step runs separately.');
  const list=add(box,'div','','routine-list');
  for(const [name,steps] of recipes){
   const choice=add(list,'button');
   add(choice,'b',name);add(choice,'small',steps.map(s=>ops[s.op][0]).join(' → '));
   choice.onclick=()=>{
    if(pending)return;
    const full=items.length>=8,target=full?selected:items.length;
    const make=()=>{
     let label=name,suffix=2;
     while(items.some((v,i)=>i!==target&&v.name===label))label=name.slice(0,16)+' '+suffix++;
     items[target]={name:label,steps:copy(steps)};selected=target;preview=0;draw(true);
    };
    rememberEdit();closeModal();make();
   };
  }
  add(box,'p','During a print, use Tune for a one-time layer pause or speed change.');
 };
 $('mcNew').onclick=()=>{
  if(!bank||pending||items.length>=8)return;
  let i=1;while(items.some(it=>it.name==='Macro '+i))i++;
  selected=items.length;preview=0;items.push({name:'Macro '+i,steps:[{op:'cool'}]});draw(true);
 };
 $('mcSave').onclick=async()=>{
  if(pending||!dirty()||invalid())return;
  pending=true;updateStatus();
  try{
   bank=await request('',{revision:bank.revision,items});
   set('mcResult','');notify('Saved on this PC. SD card unchanged.');
  }catch(e){set('mcResult',e.message);notify(e.message)}
  finally{pending=false;updateStatus()}
 };
 for(const [id,key] of [['mcUndo','previous'],['mcDefaults','defaults'],['mcReset','items']]){
  $(id).onclick=()=>{
   if(!pending&&bank?.[key]){rememberEdit();revert(bank[key])}
  };
 }
 $('mcUndoEdit').onclick=()=>{
  if(pending||!previousEdit)return;
  const snap=previousEdit;previousEdit=null;selected=snap.selected;revert(snap.items);
 };
 $('mcRecoverSD').onclick=()=>{if(!pending&&priorSD){rememberEdit();revert(priorSD)}};
 $('mcRead').onclick=()=>send(false);$('mcReview').onclick=()=>send(true);
 window.macroPage=async name=>{
  if(name!=='macros'||loading)return;
  if(bank){updateStatus();return}
  loading=true;
  try{
   bank=await request('');selected=bank.items.findIndex(it=>it.steps[0].op==='load');
   revert(draft());
  }catch(e){
   set('mcEdit',e.message);
   action($('mcEdit'),'Retry',null,()=>window.macroPage('macros'),'');
  }finally{loading=false}
 };
 window.macroStatus=()=>{if(currentPage()==='macros')updateStatus()};
 window.macroPage(currentPage());
})();

'use strict';
(()=>{
 const versions=['0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'];
 let sending=false,accepted='',opened=null;
 const live=()=>online()&&versions.includes(data.link.version)?m?.tune:null;
 const cleanName=t=>(t.filename||'SD print').replace(/^[a-f0-9]{16}_/,'');
 const zmm=n=>(n>0?'+':'')+(n/100).toFixed(2);
 const zCapable=t=>Number.isInteger(t?.z_applied)&&Number.isInteger(t.z_want)&&Number.isInteger(t.z_low)&&Number.isInteger(t.z_high);
 const locked=t=>!t||sending||accepted===t.session;
 // The first two fields identify a print. The third changes on every accepted edit.
 const jobKey=t=>/^\d+\.\d+\.\d+$/.test(t?.session)?t.session.slice(0,t.session.lastIndexOf('.')):'';
 const active=t=>m?.job?.kind==='print'&&!['idle','canceled','cancelled','complete','error'].includes(m.job.state)&&
  ['starting','homing','heating','running','pausing','paused','resuming'].includes(t?.phase);
 const zVersions=['0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'];
 const zSupported=()=>zVersions.includes(data?.link?.version);
 let currentJob='',showZ=false;
 function zWait(t,key){
  if(t&&!zSupported())return 'Live Z requires 0.9.21-p4 or later';
  if(!t||!jobKey(t))return 'Waiting for printer';
  if(key&&jobKey(t)!==key)return 'Print changed. Reopen Live Z.';
  if(!active(t))return t.phase==='error'?'Check printer':'No active print';
  if(t.phase==='paused'||t.phase==='pausing')return 'Paused';
  if(t.phase!=='running')return cap(t.phase);
  if(!zCapable(t)||!Number.isInteger(t.z_saved))return 'Waiting for Z data';
  if(!t.z_low&&!t.z_high)return 'No Z travel available';
  if(t.available!==true||m.job.state!=='running')return 'Waiting for printer';
  if(sending)return 'Sending…';
  if(accepted===t.session||t.z_want!==t.z_applied)return 'Waiting for the next XY move…';
  return t.z_ready===true?'':'Waiting for extrusion';
 }
 function zEntry(anchor,id){
  const btn=document.createElement('button');
  btn.id=id;btn.type='button';btn.className='live-z-entry';btn.hidden=true;
  add(btn,'b','Live Z');
  const value=add(btn,'span');
  icon(btn,'arrow');
  btn.onclick=()=>openTune(true);
  anchor.after(btn);
  return {btn,value};
 }
 const entries=[zEntry($('liveActions'),'dashboardZ'),zEntry($('plate').querySelector('.p-strip'),'plateZ')];
 // Always give the operator a route to Live Z outside the customizable
 // dashboard card and independent of the SD profile page's readiness.
 const inline=document.createElement('div'), profile=document.createElement('div');
 inline.id='liveZbar';profile.id='liveZprofile';
 inline.hidden=profile.hidden=true;
 $('warn').after(inline);$('pTrim').before(profile);
 add(document.head,'style',`
  #liveZbar .z-live,#liveZprofile .z-live{border:1px solid var(--accent);padding:13px 16px;margin:0 0 var(--gap);background:var(--card)}
  #liveZbar .z-controls,#liveZprofile .z-controls{grid-template-columns:repeat(auto-fit,minmax(min(100%,315px),1fr));gap:6px 20px}
  #liveZbar .z-controls button,#plate #liveZprofile .z-controls button{padding:6px 2px;min-height:43px;touch-action:manipulation;white-space:nowrap;font-size:14px;font-weight:700}
  #liveZbar .tune-detail,#liveZprofile .tune-detail{margin-top:3px;line-height:1.45}
  #liveZbar .row,#liveZprofile .row{flex-wrap:wrap;gap:6px}
  #pTrim.z-print{display:none}
  #liveZbar .z-status:empty,#liveZprofile .z-status:empty{display:none}
  #liveZbar .z-live strong,#liveZprofile .z-live strong{white-space:nowrap}
 `);
 let binding='',refreshBar=null,refreshProfile=null;
 function showInline(t){
  inline.hidden=!showZ||!['dashboard','printer','plate'].includes(currentPage());
  profile.hidden=!showZ;
  if(!showZ){binding='';inline.replaceChildren();profile.replaceChildren();return}
  if(binding!==currentJob){
   binding=currentJob;
   inline.replaceChildren();profile.replaceChildren();
   refreshBar=zPanel(inline,true,'Live Z');
   refreshProfile=zPanel(profile,true,'Global offset · this print');
  }
  refreshBar(t);refreshProfile(t);
 }
 window.addEventListener('hashchange',()=>showInline(live()));
 function refreshEntries(t){
  // Keep the entry points through a missed poll. Only a fresh sample can enable a step.
  if(t&&m?.job&&jobKey(t)){
   currentJob=active(t)?jobKey(t):'';
   showZ=!!currentJob&&zSupported();
  }
  showInline(t);
  $('pTrim').classList.toggle('z-print',showZ);
  for(const {btn,value} of entries){
   btn.hidden=!showZ;
   if(!btn.hidden)value.textContent=zWait(t,currentJob)||zmm(t.z_applied)+' mm · Adjust';
  }
 }
 function zPanel(box,onlyZ,inlineTitle=''){
  const panel=add(box,'section','','tune-group z-live');
  const head=add(panel,'div','','row');
  add(head,'b',inlineTitle||(onlyZ?'This print':'Live Z'));
  const value=add(head,'strong','','right');
  const keys=add(panel,'div','','z-controls'),buttons=[];
  const detail=add(panel,'p','','tune-detail');
  const state=add(panel,'div','','z-status');state.setAttribute('role','status');
  const feedback=add(panel,'div','','tune-note');feedback.setAttribute('role','alert');
  let key=currentJob;
  function allowed(t,step){
   return !!key&&!zWait(t,key)&&t.z_applied+step>=t.z_low&&t.z_applied+step<=t.z_high;
  }
  for(const sign of [-1,1]){
   const row=add(keys,'div'),label=sign<0?'Closer':'Farther';
   add(row,'b',label);
   for(const n of [1,5,10]){
    const step=sign*n;
    const btn=action(row,zmm(step),null,()=>{
     const t=live();
     if(!btn.isConnected||!allowed(t,step))return;
     feedback.textContent='';
     send('z',t,{z_delta:step},feedback);
    },'plain');
    btn.setAttribute('aria-label',label+' '+zmm(n).slice(1)+' mm');
    buttons.push([btn,step]);
   }
  }
  return t=>{
   if(!key)key=currentJob;
   const same=!!key&&jobKey(t)===key;
   const valid=same&&active(t)&&zCapable(t)&&Number.isInteger(t.z_saved);
   panel.hidden=!onlyZ&&(!key||(t&&!zSupported()));
   value.textContent=valid?zmm(t.z_applied)+' mm':'—';
   detail.textContent=valid?'Total offset '+zmm(t.z_saved+t.z_applied)+' mm · Saved '+zmm(t.z_saved)+' mm. Each tap applies to this print only.':'';
   if(inlineTitle){
    value.textContent=valid?'Total '+zmm(t.z_saved+t.z_applied)+' mm':'—';
    const mesh=t?.mesh_profile===1?'Mesh A':t?.mesh_profile===2?'Mesh B':'Mesh off';
    detail.textContent=valid?mesh+' · Saved '+zmm(t.z_saved)+' mm · Live '+zmm(t.z_applied)+' mm'+
      (inlineTitle==='Live Z'?' · Changes apply to this print only.':' · Save the total after the print ends.'):'';
   }
   state.textContent=zWait(t,key);
   for(const [btn,step] of buttons)btn.disabled=!allowed(t,step);
   return same;
  };
 }
 function status(){
  const t=live(),known=!!t?.filename;
  refreshEntries(t);
  $('livePause').disabled=locked(t)||!t.can_pause;
  $('liveResume').disabled=locked(t)||!t.can_resume;
  $('liveCancel').disabled=locked(t)||!t.can_cancel;
  $('jobDetail').hidden=!known;
  if(known){
   const pause=t.can_resume?'Paused · Resume within 60 seconds':t.can_pause?'Pause lifts the nozzle for up to 60 seconds':'';
   const layer=t.layer?'Layer '+t.layer+' / '+t.layers:'Preparing';
   const rule=t.rule===1?'Pause after '+t.after:t.rule===2?'100% after '+t.after:t.rule===3?'Reset both after '+t.after:'';
   set('jobDetail',[cleanName(t),layer,t.available?t.applied_speed+'% XY':'',zCapable(t)&&t.z_applied?'Live Z '+zmm(t.z_applied)+' mm':'',rule,pause].filter(Boolean).join(' · '));
  }
  if(opened && $('dialog').open && opened.box.isConnected)opened.refresh();
 }
 window.refreshTune=status;
 $('dialog').addEventListener('close',()=>{opened=null});
 async function send(op,snapshot,extra,feedback){
  const t=live();
  if(locked(t)||t.session!==snapshot.session){feedback.textContent='Job changed. Reopen to review.';return}
  sending=true;status();
  try{
   const res=await fetch('/tune/'+op,{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},
    body:JSON.stringify({session:t.session,...extra}),signal:AbortSignal.timeout(5500)});
   if(!res.ok){
    if(op==='z'&&res.status===409)feedback.textContent='Printer status changed. Check the current offset before retrying.';
    else if(op==='z'&&res.status===422)feedback.textContent='Step refused. Check the travel range.';
    else feedback.textContent=res.status===409?'Job changed. Reopen to review.':res.status===422?'Choose a later layer or check your values.':'No confirmation. Check the panel before retrying.';
    return;
   }
   accepted=t.session;
   if(op==='z')return;
   if(feedback.isConnected && $('dialog').open)closeModal();
   notify('Printer accepted request. Waiting for live status.');
  }catch{feedback.textContent='No confirmation. Check the panel before retrying.'}
  finally{sending=false;status();poll(true)}
 }
 for(const op of ['pause','resume']){
  $(op==='pause'?'livePause':'liveResume').onclick=async()=>{
   const t=live();if(locked(t)||!t['can_'+op])return;
   const feedback=document.createElement('span');
   await send(op,t,{},feedback);
   if(feedback.textContent)notify(feedback.textContent);
  };
 }
 $('liveCancel').onclick=()=>{
  const t=live();
  if(locked(t)||!t.can_cancel)return;
  const box=modal('Cancel print?');if(!box)return;
  add(box,'p',cleanName(t),'tune-name');
  const note=add(box,'p','The current print will stop. You cannot resume a canceled print.');
  const feedback=add(box,'p','','tune-note');feedback.setAttribute('role','status');
  const bar=add(box,'div','','row tune-actions');
  action(bar,'Go back',null,closeModal,'');
  const confirm=action(bar,'Cancel print',null,()=>send('cancel',t,{},feedback),'right primary');
  opened={box,refresh(){
   const now=live();confirm.disabled=locked(now)||t.session!==now.session||!now.can_cancel;
   if(!now||t.session!==now.session||!now.can_cancel)note.textContent='Print changed. Reopen the controls.';
  }};
  status();
 };
 $('tuneOpen').onclick=()=>openTune(false);
 function openTune(onlyZ){
  const box=modal(onlyZ?'Live Z':'Tune print');if(!box)return;
  let initial=null;
  const name=add(box,'p','','tune-name');
  const refreshZ=zPanel(box,onlyZ);
  function refreshHeader(t){
   const same=refreshZ(t);
   name.textContent=same&&active(t)?cleanName(t)+(t.layer?' · Layer '+t.layer+' / '+t.layers:''):
     !t?'Waiting for printer':active(t)?'Print changed. Reopen the controls.':'No active print';
   return same;
  }
  if(onlyZ){
   action(add(box,'div','','row tune-actions'),'Done',null,closeModal,'right');
   opened={box,refresh(){refreshHeader(live())}};
   status();return;
  }
  const group=add(box,'div','','tune-group');
  function adjust(title,key,low,high,step,unit){
   const label=add(group,'label','','tune-field');
   const id='tune-'+key;
   const heading=add(label,'span','','row');add(heading,'b',title);
   const out=add(heading,'output','','right');
   const input=add(label,'input');input.type='range';input.id=id;input.min=low;input.max=high;input.step=step;input.value=high;
   input.oninput=()=>{out.value=input.value+unit};
   input.oninput();return input;
  }
  const speed=adjust('XY speed','speed',50,100,5,'%');
  const nozzle=adjust('Nozzle target','nozzle',205,210,1,' °C');
  const row=add(group,'div','','row rule-row');
  const select=add(row,'select');select.setAttribute('aria-label','Layer action');
  for(const [i,title] of ['No layer action','Pause after layer','Restore 100% after layer'].entries()){
   const opt=add(select,'option',title);opt.value=i;
  }
  function syncLayerOptions(){
   if(select.options.length===3&&['0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(data?.link?.version)){
    const resetBoth=add(select,'option','Restore speed and temperature after layer');resetBoth.value=3;
   }
  }
  syncLayerOptions();
  const layer=add(row,'input');layer.type='number';layer.setAttribute('aria-label','After layer');
  const detail=add(group,'p','','tune-detail');
  function describeRule(){
   layer.hidden=select.value==='0';
   detail.textContent=['Changes apply to this print only.','Pauses once before the next layer starts. Resume within 60 seconds.','Slows XY moves now and restores the original speed once.','Restores 100% XY speed and 210 °C once at the next layer boundary.'][+select.value];
  }
  let editedSpeed=false,editedNozzle=false,editedRule=false;
  speed.addEventListener('input',()=>{editedSpeed=true});
  nozzle.addEventListener('input',()=>{editedNozzle=true});
  select.onchange=()=>{
   editedRule=true;
   if(+select.value&&!layer.checkValidity())layer.value=layer.min;
   describeRule();
  };
  layer.oninput=()=>{editedRule=true};
  describeRule();
  // Keep the same form when a heating job becomes writable. Merge only untouched fields.
  function loadDraft(t){
   syncLayerOptions();
   if(!editedSpeed){speed.value=t.speed||100;speed.oninput()}
   if(!editedNozzle){nozzle.value=t.nozzle||210;nozzle.oninput()}
   if(!editedRule){
    select.value=t.rule||0;
    layer.value=t.after||Math.max(1,t.layer||1);
    describeRule();
   }
  }
  // A rule is one-shot. Keep any later draft and unrelated edits, but
  // never roll back a speed or nozzle restored by the running print.
  function consumeRule(t){
   if(!initial?.rule||initial.after>=t.layer||t.rule||t.after)return;
   const speedAfter=initial.rule===1?initial.speed:100;
   const nozzleAfter=initial.rule===3?210:initial.nozzle;
   // A concurrent manual change still requires a fresh review.
   if(t.speed!==speedAfter||t.nozzle!==nozzleAfter)return;
   if(t.speed!==initial.speed)editedSpeed=false;
   if(t.nozzle!==initial.nozzle)editedNozzle=false;
   loadDraft(t);
   initial={...t};
  }
  function bounds(t){
   const first=Math.max(1,t.layer||1),last=(t.layers||0)-1;
   // Only expire a valid scheduled layer when the print crosses it.
   // A partial number being typed on the same layer is left alone.
   if(+select.value&&+layer.value>=+layer.min&&+layer.value<first&&layer.min){
    select.value='0';layer.value='';
    if(feedback.textContent.startsWith('Choose a layer'))feedback.textContent='';
   }
   const final=first>last;
   select.disabled=layer.disabled=final;
   if(final){
    layer.removeAttribute('min');layer.removeAttribute('max');
    if(select.value!=='0'){
     select.value='0';layer.value='';
     if(feedback.textContent.startsWith('Choose a layer'))feedback.textContent='';
    }
    layer.hidden=true;
    detail.textContent=t.layers?'Final layer. No later layer is available.':'Waiting for the layer count.';
   }else{
    layer.min=first;layer.max=last;
    if(select.value==='0')layer.value=first;
    describeRule();
   }
  }
  const disabled=add(box,'div','','tune-unsupported');
  add(disabled,'b','Pending controller tests');add(disabled,'span','Flow · Fan');
  const feedback=add(box,'p','','tune-note');feedback.setAttribute('role','status');
  const bar=add(box,'div','','row tune-actions');
  const reset=action(bar,'Reset draft',null,()=>{
   editedSpeed=editedNozzle=editedRule=true;
   speed.value=100;speed.oninput();nozzle.value=210;nozzle.oninput();select.value='0';
   feedback.textContent='';bounds(live());
  },'plain');
  action(bar,'Back',null,closeModal,'right');
  const save=action(bar,'Apply',null,()=>{
   const after=+select.value?+layer.value:0;
   if(+select.value && (!after||!layer.checkValidity()||after<(live()?.layer||1))){
    feedback.textContent='Choose a layer from '+layer.min+' to '+layer.max+'.';return;
   }
   send('apply',initial,{speed:+speed.value,nozzle:+nozzle.value,rule:+select.value,after},feedback);
  },'primary');
  opened={box,refresh(){
   const t=live();
   const same=refreshHeader(t)&&active(t);
   speed.disabled=nozzle.disabled=reset.disabled=!same||sending;
   if(!same){
    select.disabled=layer.disabled=save.disabled=true;
    return;
   }
   if(!initial){
    loadDraft(t);
    if(t.available)initial={...t};
   }
   consumeRule(t);
   bounds(t);
   const unchanged=initial&&initial.speed===t.speed&&initial.nozzle===t.nozzle&&
     initial.after===t.after&&initial.rule===t.rule;
   if(unchanged&&t.available)initial.session=t.session;
   save.disabled=!unchanged||!t.available||locked(t);
   if(initial&&!unchanged&&t.available)name.textContent+=' · Reopen Tune to edit speed or temperature.';
  }};
  status();
 };
 status();
})();

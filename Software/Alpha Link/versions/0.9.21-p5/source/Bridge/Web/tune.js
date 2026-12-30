'use strict';
(()=>{
 const versions=['0.9.9-moon','0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5'];
 let sending=false,accepted='',opened=null;
 const live=()=>online()&&versions.includes(data.link.version)?m?.tune:null;
 const cleanName=t=>(t.filename||'SD print').replace(/^[a-f0-9]{16}_/,'');
 const zmm=n=>(n>0?'+':'')+(n/100).toFixed(2);
 const zCapable=t=>Number.isInteger(t?.z_applied)&&Number.isInteger(t.z_want)&&Number.isInteger(t.z_low)&&Number.isInteger(t.z_high);
 const locked=t=>!t||sending||accepted===t.session;
 function status(){
  const t=live(),known=!!t?.filename;
  $('livePause').disabled=locked(t)||!t.can_pause;
  $('liveResume').disabled=locked(t)||!t.can_resume;
  $('liveCancel').disabled=locked(t)||!t.can_cancel;
  $('jobDetail').hidden=!known;
  if(known){
   const layer=t.layer?'Layer '+t.layer+' / '+t.layers:'Preparing';
   const rule=t.rule===1?'Pause after '+t.after:t.rule===2?'100% after '+t.after:t.rule===3?'Reset both after '+t.after:'';
   set('jobDetail',[cleanName(t),layer,t.available?t.applied_speed+'% XY':'',zCapable(t)&&t.z_applied?'Live Z '+zmm(t.z_applied)+' mm':'',rule].filter(Boolean).join(' · '));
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
    feedback.textContent=res.status===409?'Job changed. Reopen to review.':res.status===422?'Choose a later layer or check your values.':'No confirmation. Check the panel before retrying.';
    return;
   }
   accepted=t.session;
   if(op==='z'){
     feedback.textContent='Waiting for the next XY move…';
     return;
   }
   if(feedback.isConnected && $('dialog').open)closeModal();
   notify('Printer accepted request. Waiting for live status.');
  }catch{feedback.textContent='No confirmation. Check the panel before retrying.'}
  finally{sending=false;status();poll(true)}
 }
 for(const op of ['Pause','Resume','Cancel']){
  $('live'+op).onclick=()=>{
   const t=live(),key='can_'+op.toLowerCase();
   if(locked(t)||!t[key])return;
   const box=modal(op+' print?');if(!box)return;
   const note=add(box,'p',cleanName(t),'tune-name');
   add(box,'p',op==='Pause'?'Pause lifts the nozzle. Resume within 60 seconds or the job stops.':
     op==='Resume'?'Confirm that the print area is clear. Motion resumes after the temperature check.':
     'The current print will stop. You cannot resume a canceled print.');
   const feedback=add(box,'p','','tune-note');feedback.setAttribute('role','status');
   const bar=add(box,'div','','row tune-actions');
   action(bar,'Go back',null,closeModal,'');
   const confirm=action(bar,op+' print',null,()=>send(op.toLowerCase(),t,{},feedback),'right primary');
   opened={box,refresh(){
    const now=live();confirm.disabled=locked(now)||t.session!==now.session||!now[key];
    if(!now||t.session!==now.session||!now[key])note.textContent='State changed. Reopen to confirm.';
   }};
   status();
  };
 }
 $('tuneOpen').onclick=()=>{
  const box=modal('Tune print');if(!box)return;
  const current=live(),initial=current?{...current}:null,edit=!!initial?.available;
  const cfg=edit?initial:{speed:100,nozzle:210,rule:0,after:1,layer:1,layers:2};
  const name=add(box,'p',edit?cleanName(cfg):'Preview · Controls require a running SD print on 0.9.9 or later.','tune-name');
  let zBox=null,zValue,zState,zFeedback;
  const zButtons=[];
  const sameJob=t=>t?.session?.split('.').slice(0,2).join('.')===initial?.session?.split('.').slice(0,2).join('.');
  if(edit&&zCapable(initial)&&(initial.z_low||initial.z_high)){
    zBox=add(box,'section','','tune-group');
    const head=add(zBox,'div','','row');add(head,'b','Live Z');zValue=add(head,'strong','','right');
    zBox.classList.add('z-live');
    const keys=add(zBox,'div','','z-controls');
    for(const sign of [-1,1]){
      const row=add(keys,'div');add(row,'b',sign<0?'Closer':'Farther');
      for(const n of [1,5,10]){
        const step=sign*n;
        const btn=action(row,zmm(step),null,()=>{
          const t=live();
          if(!sameJob(t)||!t.z_ready||locked(t))return;
          send('z',t,{z_delta:step},zFeedback);
        },'plain');
        btn.setAttribute('aria-label',(sign<0?'Closer ':'Farther ')+zmm(n).slice(1)+' mm');
        zButtons.push([btn,step]);
      }
    }
    zState=add(zBox,'p','','tune-detail');
    zFeedback=add(zBox,'div','','tune-note');zFeedback.setAttribute('role','status');
  }
  const group=add(box,'div','','tune-group');
  function adjust(title,key,low,high,step,unit){
   const label=add(group,'label','','tune-field');
   const id='tune-'+key;
   const heading=add(label,'span','','row');add(heading,'b',title);
   const out=add(heading,'output','','right');
   const input=add(label,'input');input.type='range';input.id=id;input.min=low;input.max=high;input.step=step;input.value=cfg[key];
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
  if(['0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5'].includes(data?.link?.version)){
    const resetBoth=add(select,'option','Restore speed and temperature after layer');resetBoth.value=3;
  }
  select.value=cfg.rule;
  if(Math.max(1,cfg.layer)>=cfg.layers){
   select.value='0';select.disabled=true;
   select.title='This print has no later layer';
  }
  const layer=add(row,'input');layer.type='number';layer.min=Math.max(1,cfg.layer);layer.max=Math.max(0,cfg.layers-1);
  layer.value=cfg.after||layer.min;layer.setAttribute('aria-label','After layer');
  const detail=add(group,'p','','tune-detail');
  select.onchange=()=>{
   layer.hidden=select.value==='0';
   detail.textContent=['Changes apply to this print only.','Pauses once before the next layer starts. Resume within 60 seconds.','Slows XY moves now and restores the original speed once.','Restores 100% XY speed and 210 °C once at the next layer boundary.'][+select.value];
  };
  select.onchange();
  const disabled=add(box,'div','','tune-unsupported');
  add(disabled,'b','Pending controller tests');add(disabled,'span','Flow · Fan');
  const feedback=add(box,'p','','tune-note');feedback.setAttribute('role','status');
  const bar=add(box,'div','','row tune-actions');
  const reset=action(bar,'Reset draft',null,()=>{
   speed.value=100;speed.oninput();nozzle.value=210;nozzle.oninput();select.value='0';select.onchange();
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
   if(zBox){
     const valid=sameJob(t)&&zCapable(t);
     if(valid&&t.available&&initial.speed===t.speed&&initial.nozzle===t.nozzle&&initial.after===t.after&&initial.rule===t.rule)initial.session=t.session;
     const pending=valid&&(t.z_want!==t.z_applied||accepted===t.session);
     zValue.textContent=valid?zmm(t.z_applied)+' mm':'Offline';
     zState.textContent=valid?'Total offset '+zmm(t.z_saved+t.z_applied)+' mm · Each tap takes effect during this print only.':'Job changed. Reopen Tune.';
     if(valid&&!sending){
       if(pending)zFeedback.textContent='Waiting for the next XY move…';
       else if(!t.z_ready)zFeedback.textContent=t.available?'Waiting for extrusion.':'Live Z unavailable.';
       else if(/Waiting|unavailable/.test(zFeedback.textContent))zFeedback.textContent='';
     }
     for(const [btn,step] of zButtons)btn.disabled=!valid||!t.available||locked(t)||!t.z_ready||pending||t.z_applied+step<t.z_low||t.z_applied+step>t.z_high;
   }
   const stale=!edit||!t?.available||initial.session!==t.session;
   save.disabled=stale||locked(t);
   reset.disabled=sending;
   if(edit)name.textContent=stale?'Job changed. Reopen Tune.':cleanName(t)+' · Layer '+(t.layer||'–')+' / '+t.layers;
   if(t?.layer)layer.min=t.layer;
  }};
  status();
 };
 status();
})();

'use strict';
(()=>{
 const reads={M105:'Temperature',M114:'Position',M119:'Endstops',M115:'Firmware',M27:'SD status',M31:'Print time'};
 const moves={'G28':'Home all','M84':'Motors off','M104 S0':'Cooldown'};
 const input=$('commandInput'),history=[];
 const log=window.commandEvents=[];
 let blocked=false,at=0,waiting='',waitUntil=0;
 const supported=()=>['0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(data?.link?.version);
 const active=()=>online()&&supported()&&m?.tune?.session;
 const warmAllowed=()=>['0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(data?.link?.version);
 const hot=()=>m?.hotend_centi_c>=4500;
 const offOnly=code=>code==='M104 S0'&&['0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(data?.link?.version);
 function idleLock(command=''){
   if(!online())return 'Offline';
   if(!supported())return 'Requires 0.9.10 or later';
   if(!active()||m.state!=='live')return 'Waiting for live readings';
   if(m.job?.state!=='idle'||m.job?.kind!=='none'||m.print_seconds)
     return terminal(m.job?.state)?'Dismiss the result first':'Idle printer required';
   if(m.upload_busy)return 'SD card busy';
   if(m.job_diagnostics?.reason||m.job_diagnostics?.first_fault)return 'Check printer fault';
   if(!Number.isFinite(m.hotend_centi_c)||m.hotend_centi_c<500)return 'Waiting for temperature';
   if(m.hotend_centi_c>=22000)return 'Nozzle temperature limit';
   if(!offOnly(command)&&(m.target_centi_c!==0||m.drive!==0))return 'Heater off required';
   return '';
 }
 const idle=()=>!idleLock();
 const frozen=()=>blocked||!!(waiting&&waiting===active()&&Date.now()<waitUntil);
 function line(text){
   log.unshift([Math.floor(Date.now()/1000),'Marlin',text]);log.length=Math.min(log.length,100);
   renderLog();
 }
 function report(msg){line('Error · '+msg);notify(msg)}
 function presentLock(){
   if(!online())return 'Printer offline';
   if(!['0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5','0.9.21-p6','0.9.21-p7','0.9.21-p8','0.9.21-p9','0.9.21-p10','0.9.22-dev'].includes(data.link.version))return 'Requires 0.9.11';
   if(!active()||!m?.job)return 'Waiting for printer';
   if(m.job.state==='complete')return 'Dismiss the completed result first';
   if(m.job.state!=='idle')return 'Wait for the printer to be idle';
   if(m.state!=='live')return 'Waiting for live readings';
   if(!Number.isInteger(m.present_seconds)||m.present_seconds<1||m.present_seconds>300)
     return 'No verified position';
   return idleLock()||(!warmAllowed()&&hot()?'Cool below 45 °C':'');
 }
 function reflect(){
   const key=active();
   if(key&&waiting!==key)waiting='';
   const lockReason=idleLock()||(blocked?'Sending…':frozen()?'Waiting for panel':'');
   const ready=!lockReason;
   const oldLimit=!warmAllowed()&&hot()?'This firmware needs a nozzle below 45 °C for Home':'';
   set('commandState',lockReason||oldLimit||(hot()?'Ready · Hot nozzle':'Ready · HC32'));
   $('commandSend').disabled=frozen()||!!idleLock(input.value.trim().toUpperCase().replace(/ +/g,' '));
   for(const b of document.querySelectorAll('[data-marlin]')){
     const off=offOnly(b.dataset.marlin);
     const reason=off?(idleLock(b.dataset.marlin)||(frozen()?'Waiting for panel':'')):lockReason||(b.dataset.marlin==='G28'?oldLimit:'');
     if(b.dataset.marlin==='M104 S0')b.textContent=off?'Heater off':'Cooldown';
     b.disabled=!!reason;
     b.title=reason||b.dataset.hint||'';
   }
   $('runSaved').disabled=!ready;
   const lock=presentLock();
   for(const b of document.querySelectorAll('[data-present]')){
     b.disabled=!!lock||frozen();
     const hint=lock||('Z90 or higher, then home XY · '+m.present_seconds+' s');
     b.title=hint;
     set(b.getAttribute('aria-describedby'),hint);
     b.parentNode.classList.toggle('present-ready',!lock);
   }
 
   const action=data?.remote;
   const visible=!!(key&&action&&action.id===key.split('.').slice(0,2).join('.')&&['filament','macro','present'].includes(m.job?.kind));
   for(const id of ['serviceStatus','macroService','consoleService']){
     const box=$(id);box.hidden=!visible;
     if(!visible){box.replaceChildren();box.dataset.stamp='';continue}
     const state=m.job.state;
     const stamp=JSON.stringify([action,state,frozen(),m.shutdown]);if(box.dataset.stamp===stamp)continue;
     box.dataset.stamp=stamp;box.replaceChildren();
     add(box,'b',label(action)+' · '+cap(state));
     if(action.spec?.op==='cool'&&['complete','error','cancelled'].includes(state)){
       const s=m.shutdown;
       const verified=state==='complete'&&s?.checks===0&&s.target===0&&s.drive===0&&Number.isFinite(s.ack);
       add(box,'div',verified?'Heater off verified':'Heater off unverified. Check the printer.');
     }
     const row=add(box,'div');
     if(state==='complete'){
       if(action.more)actionButton(row,action.next_label?'Run '+action.next_label:'Run next step',()=>prepare('NEXT'),'primary');
       actionButton(row,'Done',()=>control('DISMISS'));
     }else if(['starting','heating','running'].includes(state)){
       if(action.spec.mm)add(box,'div','Use the touchscreen to feed or retract filament.');
       actionButton(row,'Stop service',()=>control('STOP'),'stop');
     }else if(terminal(state))add(box,'div','Check the panel and dismiss the result there.');
   }
 }
 function actionButton(parent,title,cb,cls=''){
   const b=action(parent,title,null,cb,cls);b.disabled=frozen();return b;
 }
 window.refreshCommands=reflect;
 async function request(op,payload){
   if(frozen())throw Error('Wait for the previous request.');
   blocked=true;reflect();
   try{
     const res=await fetch('/commands/'+op,{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},
       body:JSON.stringify(payload),signal:AbortSignal.timeout(10500)});
     if(!res.ok)throw Error((await res.text()).slice(0,160)||'No confirmed reply.');
     return await res.json();
   }catch(err){
     if(err.name!=='Error')throw Error('No confirmation. Check the panel before retrying.');
     throw err;
   }finally{blocked=false;reflect()}
 }
 function pending(key){
   waiting=key;waitUntil=Date.now()+7000;
   reflect();setTimeout(()=>poll(true),400);
 }
 function label(v){return v.name?v.name+' · '+(v.step+1)+' / '+v.count+' · '+v.label:v.label}
 // One explicit gesture, one matching action. Preserve server-side token,
 // freshness, identity and state checks across the two protocol requests.
 async function prepare(command,more={}){
  const session=active(),present=command==='PRESENT';
  if(!session||frozen()||(present&&presentLock())||(command!=='NEXT'&&!present&&idleLock(command)))return;
  const started=performance.now();
  try{
   const plan=await request('prepare',{command,session,...more});
   const changed=session!==active()||performance.now()-started>=19000||
      (present?presentLock():command==='NEXT'?'':idleLock(command));
   if(changed){report('Printer state changed. Action skipped.');return}
   if(command==='RUN'&&$('dialog').open)closeModal();
   await request('confirm',{session,token:plan.token});
   line(label(plan.review)+' · accepted, waiting for controller');
   pending(session);
  }catch(e){report(e.message)}
 }
 async function control(command){
   const session=active();if(!session||frozen())return;
   try{
     await request('control',{session,command});
     line(command==='STOP'?'Stop requested':'Result dismissed');pending(session);
   }catch(e){report(e.message)}
 }
 async function openSaved(){
   const session=active();if(!idle()||frozen())return;
   const box=modal('Run from SD');if(!box)return;
   const loading=add(box,'p','Reading saved steps…','service-detail');
   try{
     const bank=await get('/macros/sd',{},9000);
     if(!loading.isConnected||!$('dialog').open)return;
     if(!idle()||session!==active())throw Error();
     loading.textContent=bank.items.length?'Run the first step of a saved routine. Each further step starts separately.':'No routines saved on the card.';
     const list=add(box,'div','','routine-list');
     bank.items.forEach((item,slot)=>{
       const button=add(list,'button');
       add(button,'b','Run '+item.name);add(button,'small',item.steps.map(s=>s.op).join(' → '));
       button.onclick=()=>{
         if(session!==active()||!idle()){loading.textContent='Printer state changed. Reopen this list.';return}
         prepare('RUN',{slot,revision:bank.revision,crc:bank.crc});
       };
     });
   }catch{loading.textContent='Card unavailable. Wait for an idle printer and try again.'}
 }
 $('runSaved').onclick=openSaved;
 async function send(text){
   const command=text.trim().toUpperCase().replace(/ +/g,' ');
   if(idleLock(command)||frozen())return;
   if(!Object.hasOwn(reads,command)&&!Object.hasOwn(moves,command)){
     report('Unsupported command. Choose Commands for the list.');return;
   }
   input.value='';
   if(command!==history.at(-1))history.push(command);
   if(history.length>30)history.shift();at=history.length;
   if(Object.hasOwn(moves,command)){await prepare(command);return}
   const session=active();line('› '+command);
   try{
     const answer=await request('query',{session,command});
     if(answer.command!==command||typeof answer.reply!=='string')throw Error('Unexpected response.');
     line(command+'  ←  '+answer.reply);
     if(paused)notify('Reply received. Resume console events to view.');
   }catch(e){report(e.message)}
 }
 input.addEventListener('input',reflect);
 input.onkeydown=e=>{
   if(['ArrowUp','ArrowDown'].includes(e.key)){
     e.preventDefault();at=Math.min(history.length,Math.max(0,at+(e.key==='ArrowUp'?-1:1)));input.value=history[at]||'';
   }
 };
 $('commandForm').onsubmit=e=>{e.preventDefault();send(input.value)};
 $('commandHelp').onclick=()=>{
   const box=modal('Marlin commands');if(!box)return;
   pairs(box,reads);
   add(box,'p','These queries return live controller replies. Position is reported in the controller’s coordinates and does not establish homing.','service-detail');
   pairs(box,{'G28':'Home XYZ, then lift to Z5','M84':'Release motors','M104 S0':'Verify heater off'});
   add(box,'p','Printer actions run immediately. Keep the plate clear. Send one listed command at a time while idle. Use the SD file controls for printing.','service-detail');
 };
 for(const [code,title] of Object.entries(reads)){
   const b=add($('commandChips'),'button');add(b,'b',code);add(b,'span',title);
   b.dataset.marlin=code;b.onclick=()=>send(code);
 }
 for(const id of ['dashboardPresent','consolePresent','macroPresent']){
   const parent=$(id);
   const b=action(parent,'Present print',null,()=>prepare('PRESENT'),'present-button');
   b.disabled=true;b.dataset.present='';b.setAttribute('aria-describedby',id+'Hint');
   const hint=add(parent,'span','Waiting for printer');hint.id=id+'Hint';
 }
 for(const id of ['serviceButtons','consoleActions']){
   for(const [code,title] of Object.entries(moves)){
     const b=action($(id),title,null,()=>prepare(code),'');b.dataset.marlin=code;
     b.dataset.hint=code==='G28'?'Clear the bed. Home XYZ and lift Z to 5 mm.':code==='M84'?'Release all steppers and clear position.':'Request heater off.';
   }
   action($(id),'Run macro',null,openSaved,'').dataset.marlin='RUN';
 }
 reflect();
})();

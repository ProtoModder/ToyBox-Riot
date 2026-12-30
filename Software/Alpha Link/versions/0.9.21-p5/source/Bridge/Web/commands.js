'use strict';
(()=>{
 const reads={M105:'Temperature',M114:'Position',M119:'Endstops',M115:'Firmware',M27:'SD status',M31:'Print time'};
 const moves={'G28':'Home all','M84':'Motors off','M104 S0':'Cooldown'};
 const input=$('commandInput'),history=[];
 const log=window.commandEvents=[];
 let blocked=false,at=0,waiting='',waitUntil=0,review=null;
 const supported=()=>['0.9.10-bridge','0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5'].includes(data?.link?.version);
 const active=()=>online()&&supported()&&m?.tune?.session;
 const warmAllowed=()=>['0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5'].includes(data?.link?.version);
 const hot=()=>m?.hotend_centi_c>=4500;
 function idleLock(){
   if(!online())return 'Offline';
   if(!supported())return 'Requires 0.9.10 or later';
   if(!active()||m.state!=='live')return 'Waiting for live readings';
   if(m.job?.state!=='idle'||m.job?.kind!=='none'||m.print_seconds)
     return terminal(m.job?.state)?'Dismiss the result first':'Idle printer required';
   if(m.upload_busy)return 'SD card busy';
   if(m.job_diagnostics?.reason||m.job_diagnostics?.first_fault)return 'Check printer fault';
   if(!Number.isFinite(m.hotend_centi_c)||m.hotend_centi_c<500)return 'Waiting for temperature';
   if(m.hotend_centi_c>=22000)return 'Nozzle temperature limit';
   if(m.target_centi_c!==0||m.drive!==0)return 'Heater off required';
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
   if(!['0.9.11-present','0.9.12-check','0.9.13-sd','0.9.15-motion','0.9.16-moon','0.9.17-log','0.9.18-tune','0.9.19-recovery','0.9.19-p1','0.9.19-p2','0.9.19-p3','0.9.19-p4','0.9.20','0.9.21','0.9.21-p1','0.9.21-p2','0.9.21-p3','0.9.21-p4','0.9.21-p5'].includes(data.link.version))return 'Requires 0.9.11';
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
   $('commandSend').disabled=!ready;
   for(const b of document.querySelectorAll('[data-marlin]')){
     const reason=lockReason||(b.dataset.marlin==='G28'?oldLimit:'');
     b.disabled=!!reason;
     b.title=reason;
   }
   $('runSaved').disabled=!ready;
   const lock=presentLock();
   for(const b of document.querySelectorAll('[data-present]')){
     b.disabled=!!lock||frozen();
     const hint=lock||('Ready · '+m.present_seconds+' s left');
     b.title=hint;
     set(b.getAttribute('aria-describedby'),hint);
     b.parentNode.classList.toggle('present-ready',!lock);
   }
   if(review&&review.box.isConnected&&$('dialog').open)review.check();
   const action=data?.remote;
   const visible=!!(key&&action&&action.id===key.split('.').slice(0,2).join('.')&&['filament','macro','present'].includes(m.job?.kind));
   for(const id of ['serviceStatus','macroService','consoleService']){
     const box=$(id);box.hidden=!visible;
     if(!visible){box.replaceChildren();box.dataset.stamp='';continue}
     const state=m.job.state;
     const stamp=JSON.stringify([action,state,frozen()]);if(box.dataset.stamp===stamp)continue;
     box.dataset.stamp=stamp;box.replaceChildren();
     add(box,'b',label(action)+' · '+cap(state));
     const row=add(box,'div');
     if(state==='complete'){
       if(action.more)actionButton(row,'Review next step',()=>prepare('NEXT'),'primary');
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
 function describe(s){
   if(s.op==='present')return 'If Z is below 90 mm, the bed moves to Z90 first. At Z90 or higher, Z stays put. Only X and Y home. Leave the axes untouched and keep hands clear.';
   if(s.op==='home'||s.op==='park')return 'Homes all three axes, then lifts Z to 5 mm. Remove any print and clear the bed first.';
   if(s.op==='release')return 'Releases all motors. The axes will lose holding torque and the position reference will clear.';
   if(s.op==='cool')return 'Requests heater off and verifies the result. For idle service only.';
   return 'Heats the nozzle to 205 °C. The service window lasts '+s.seconds+' seconds once hot. '+
    (s.mm?'Use the touchscreen to '+(s.op==='unload'?'retract':'feed')+' '+s.mm+' mm per tap.':'No extrusion.');
 }
 async function prepare(command,more={}){
   const session=active(),present=command==='PRESENT';
   if(!session||frozen()||(present&&presentLock()))return;
   let plan;
   try{plan=await request('prepare',{command,session,...more})}catch(e){report(e.message);return}
   if(session!==active()){report('Job changed. Review again.');return}
   const box=modal(present?'Present print':'Confirm printer action');if(!box)return;
   box.replaceChildren();
   const expires=Date.now()+19000;
   add(box,'div',present?'Home X and Y only':label(plan.review),'service-title');
   add(box,'p',describe(plan.review.spec),'service-detail');
   add(box,'p','Watch the printer and keep clear of travel.','service-detail');
   const heat=add(box,'div','','service-note');
   const note=add(box,'div','','service-note');note.setAttribute('role','alert');
   const row=add(box,'div','','row');
   action(row,'Back',null,closeModal,'plain');
   const go=action(row,present?'Confirm presentation':plan.review.label,null,async()=>{
     if(go.disabled||Date.now()>=expires||session!==active()||(present&&presentLock()))return;
     review=null;go.disabled=true;
     try{
       await request('confirm',{session,token:plan.token});
       line(label(plan.review)+' · accepted, waiting for the controller');
       if(go.isConnected)closeModal();
       pending(session);
     }catch(e){note.textContent=e.message;report(e.message)}
   },'right primary');
   function check(){
     if(!go.isConnected)return;
     const expired=Date.now()>=expires,changed=session!==active();
     const lock=present?presentLock():command==='NEXT'?'':idleLock();
     heat.textContent=hot()?'Hot nozzle · '+(m.hotend_centi_c/100).toFixed(1)+' °C':'';
     go.disabled=expired||changed||frozen()||!!lock;
     note.textContent=expired?'Confirmation expired. Review again.':changed?'Job changed. Review again.':lock;
   }
   review={box,check};check();
   setTimeout(()=>{if(review?.check===check)check()},19100);
 }
 $('dialog').addEventListener('close',()=>{review=null});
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
     loading.textContent=bank.items.length?'Only the saved SD copy runs. Review each step before starting it.':'No routines saved on the card.';
     const list=add(box,'div','','routine-list');
     bank.items.forEach((item,slot)=>{
       const button=add(list,'button');
       add(button,'b',item.name);add(button,'small',item.steps.map(s=>s.op).join(' → '));
       button.onclick=()=>{
         if(session!==active()||!idle()){loading.textContent='Printer state changed. Reopen this list.';return}
         prepare('RUN',{slot,revision:bank.revision,crc:bank.crc});
       };
     });
   }catch{loading.textContent='Card unavailable. Wait for an idle printer and try again.'}
 }
 $('runSaved').onclick=openSaved;
 async function send(text){
   if(!idle()||frozen())return;
   const command=text.trim().toUpperCase().replace(/ +/g,' ');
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
   add(box,'p','Printer actions open a confirmation. Send one listed command at a time while idle. Printing still starts on the touchscreen.','service-detail');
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
   }
   action($(id),'Run macro',null,openSaved,'').dataset.marlin='RUN';
 }
 reflect();
})();

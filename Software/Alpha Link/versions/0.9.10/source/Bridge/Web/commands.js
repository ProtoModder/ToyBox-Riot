'use strict';
(()=>{
 const reads={M105:'Temperature',M114:'Position',M119:'Endstops',M115:'Firmware',M27:'SD status',M31:'Print time'};
 const moves={'G28':'Home all','M84':'Motors off','M104 S0':'Cooldown'};
 const input=$('commandInput'),history=[];
 const log=window.commandEvents=[];
 let blocked=false,at=0,waiting='',waitUntil=0,review=null;
 const active=()=>online()&&data?.link?.version==='0.9.10-bridge'&&m?.tune?.session;
 const idle=()=>!!active()&&m.state==='live'&&m.job?.state==='idle'&&m.job?.kind==='none'&&
   m.target_centi_c===0&&m.drive===0&&!m.print_seconds&&!m.upload_busy;
 const frozen=()=>blocked||!!(waiting&&waiting===active()&&Date.now()<waitUntil);
 function line(text){
   log.unshift([Math.floor(Date.now()/1000),'Marlin',text]);log.length=Math.min(log.length,100);
   renderLog();
 }
 function report(msg){line('Error · '+msg);notify(msg)}
 function reflect(){
   const key=active();
   if(key&&waiting!==key)waiting='';
   const ready=idle()&&!frozen();
   set('commandState',!online()?'Offline':data?.link?.version!=='0.9.10-bridge'?'Requires 0.9.10':
    !key?'Waiting for telemetry':blocked?'Sending…':frozen()?'Waiting for panel':ready?'Ready · HC32':
    m?.job?.state!=='idle'?'Idle printer required':m?.upload_busy?'Waiting for printer…':m?.state!=='live'?'Waiting for telemetry':'Heater off required');
   $('commandSend').disabled=!ready;
   for(const b of document.querySelectorAll('[data-marlin]')){
     b.disabled=!ready||(b.dataset.marlin==='G28'&&m.hotend_centi_c>=4500);
   }
   $('runSaved').disabled=!ready;
   if(review&&review.box.isConnected&&$('dialog').open)review.check();
   const action=data?.remote;
   const visible=!!(key&&action&&action.id===key.split('.').slice(0,2).join('.')&&['filament','macro'].includes(m.job?.kind));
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
   if(s.op==='home'||s.op==='park')return 'Homes all three axes, then lifts Z to 5 mm. Remove any print and clear the bed first.';
   if(s.op==='release')return 'Releases all motors. The axes will lose holding torque and the position reference will clear.';
   if(s.op==='cool')return 'Requests heater off and verifies the result. For idle service only.';
   return 'Heats the nozzle to 205 °C. The service window lasts '+s.seconds+' seconds once hot. '+
    (s.mm?'Use the touchscreen to '+(s.op==='unload'?'retract':'feed')+' '+s.mm+' mm per tap.':'No extrusion.');
 }
 async function prepare(command,more={}){
   const session=active();
   if(!session||frozen())return;
   let plan;
   try{plan=await request('prepare',{command,session,...more})}catch(e){report(e.message);return}
   if(session!==active()){report('Job changed. Review again.');return}
   const box=modal('Confirm printer action');if(!box)return;
   box.replaceChildren();
   const expires=Date.now()+19000;
   add(box,'div',label(plan.review),'service-title');
   add(box,'p',describe(plan.review.spec),'service-detail');
   const ack=add(box,'label','','service-confirm');
   const tick=add(ack,'input');tick.type='checkbox';
   add(ack,'span','I’m watching the printer and the travel area is clear.');
   const note=add(box,'div','','service-note');note.setAttribute('role','alert');
   const row=add(box,'div','','row');
   action(row,'Back',null,closeModal,'plain');
   const go=action(row,'Confirm step',null,async()=>{
     if(go.disabled||Date.now()>=expires||session!==active())return;
     review=null;go.disabled=true;tick.disabled=true;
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
     go.disabled=expired||changed||!tick.checked||frozen();
     note.textContent=expired?'Confirmation expired. Review again.':changed?'Job changed. Review again.':'';
   }
   tick.onchange=check;review={box,check};check();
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
 for(const id of ['serviceButtons','consoleActions']){
   for(const [code,title] of Object.entries(moves)){
     const b=action($(id),title,null,()=>prepare(code),'');b.dataset.marlin=code;
   }
   action($(id),'Run macro',null,openSaved,'').dataset.marlin='RUN';
 }
 reflect();
})();

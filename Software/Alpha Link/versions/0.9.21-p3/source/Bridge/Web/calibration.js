'use strict';
// Generate a real closed STL in millimetres. No printer requests or changes
// to saved calibration, extrusion, steps, offsets or heater limits.
(()=>{
 const dims=[20,20,10],axes=['X','Y','Z'];
 const fields=axes.map(id=>$('measure'+id));
 const store='alpha-dimension-checks-v1';
 let notes=[];
 try{
  const saved=JSON.parse(localStorage.getItem(store)||'[]');
  if(Array.isArray(saved))notes=saved.filter(v=>Array.isArray(v)&&v.length===4&&Number.isSafeInteger(v[0])&&
    v[0]>0&&v[0]<8640000000000000&&v.slice(1).every(x=>Number.isFinite(x)&&x>0&&x<=80)).slice(0,20);
 }catch{}
 function solid(){
  const points=Array.from({length:8},(_,i)=>dims.map((v,k)=>i&(1<<k)?v:0));
  const faces=[[0,2,3,1],[4,5,7,6],[0,1,5,4],[1,3,7,5],[3,2,6,7],[2,0,4,6]];
  const out=new ArrayBuffer(84+12*50),view=new DataView(out);
  view.setUint32(80,12,true);let offset=84;
  for(const [a,b,c,d] of faces){
   for(const tri of [[a,b,c],[a,c,d]]){
    const [p,q,r]=tri.map(i=>points[i]);
    const u=q.map((x,i)=>x-p[i]),v=r.map((x,i)=>x-p[i]);
    const normal=[0,1,2].map(i=>Math.sign(u[(i+1)%3]*v[(i+2)%3]-u[(i+2)%3]*v[(i+1)%3]));
    for(const x of [...normal,...p,...q,...r]){view.setFloat32(offset,x,true);offset+=4}
    offset+=2;
   }
  }
  return out;
 }
 $('downloadGauge').onclick=()=>{
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([solid()],{type:'model/stl'}));a.download='Alpha-20x20x10.stl';a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),10000);
 };
 function delta(value,i){
  const d=Math.round((value-dims[i])*100)/100;
  return (d>0?'+':'')+d.toFixed(2)+' mm';
 }
 function update(){
  const ok=fields.every(e=>e.value!==''&&e.validity.valid);
  $('saveGauge').disabled=!ok;
  fields.forEach((e,i)=>set('delta'+axes[i],e.value!==''&&e.validity.valid?delta(e.valueAsNumber,i):'—'));
 }
 function renderChecks(){
  const root=$('gaugeLog');root.replaceChildren();
  if(!notes.length)add(root,'p','Saved measurements will appear here.','empty');
  for(const [stamp,...values] of notes){
   const row=add(root,'div','','measureRow');
   add(row,'time',new Date(stamp).toLocaleString());
   for(let i=0;i<3;i++)add(row,'span',axes[i]+' '+delta(values[i],i));
  }
  $('exportGauge').disabled=!notes.length;
 }
 $('saveGauge').onclick=()=>{
  update();if($('saveGauge').disabled)return;
  const next=[[Date.now(),...fields.map(e=>e.valueAsNumber)],...notes].slice(0,20);
  try{localStorage.setItem(store,JSON.stringify(next))}
  catch{notify('This browser could not save measurements.');return}
  notes=next;renderChecks();fields.forEach(e=>e.value='');update();
  notify('Measurements saved in this browser.');
 };
 $('exportGauge').onclick=()=>exportFile('alpha-dimensions.csv','timestamp_utc,x_mm,y_mm,z_mm\n'+
   notes.map(([stamp,...v])=>[new Date(stamp).toISOString(),...v].join(',')).join('\n'));
 $('calTune').onclick=()=>$('tuneOpen').click();
 fields.forEach(e=>e.addEventListener('input',update));update();renderChecks();
})();

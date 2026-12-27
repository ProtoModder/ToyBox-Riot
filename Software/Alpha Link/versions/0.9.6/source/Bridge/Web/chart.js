'use strict';
(()=>{
 const el=id=>document.getElementById(id),canvas=el('plot').querySelector('canvas'),ctx=canvas.getContext('2d');
 let trace=null,range=3600,mouse=null,points=[],index=null;
 function draw(){
  const w=canvas.clientWidth,h=canvas.clientHeight;if(!w||!h||typeof historyData==='undefined')return;
  const ratio=devicePixelRatio||1;
  canvas.width=w*ratio;canvas.height=h*ratio;ctx.scale(ratio,ratio);
  const css=getComputedStyle(document.body),color=k=>css.getPropertyValue('--'+k).trim();
  const x1=34,x2=w-8,y1=13,y2=h-28,now=trace?.end||historyData.now||Math.floor(Date.now()/1000);
  const start=trace?.start||now-range,span=Math.max(1,now-start);
  points=historyData.samples.filter(p=>p[0]>=start&&p[0]<=now);
  el('noSamples').hidden=!!points.length;
  const peak=points.reduce((v,row)=>Math.max(v,row[1],row[2]??0),0)/100;
  const tick=Math.max(10,Math.ceil(peak/50)*10);
  const ceil=5*tick, x=t=>x1+(x2-x1)*(t-start)/span,y=v=>y2-(y2-y1)*v/100/ceil;
  ctx.font='11px Consolas, monospace';ctx.fillStyle=color('dim');ctx.lineWidth=1;
  const line=(a,b,c,d)=>{ctx.beginPath();ctx.moveTo(a,b);ctx.lineTo(c,d);ctx.stroke()};
  const grid=(a,b,c,d)=>{ctx.strokeStyle=color('ink');ctx.globalAlpha=.09;line(a,b,c,d);ctx.globalAlpha=1};
  ctx.textAlign='right';
  for(let i=0;i<=5;i++){
   const py=Math.round(y(i*tick*100))+.5;grid(x1,py,x2,py);ctx.fillText(i*tick+'°',x1-8,py+3);
  }
  const n=w<380?4:6;
  for(let i=0;i<=n;i++){
   const t=start+span*i/n,px=Math.round(x(t))+.5;
   grid(px,y1,px,y2);
   ctx.textAlign=i===n?'right':i===0?'left':'center';
   ctx.fillText(i===n&&!trace?'Now':clock(t).slice(0,span<360?8:5),px,h-5);
  }
  const groups=[];
  for(const row of points){if(!groups.length||row[4])groups.push([]);groups.at(-1).push(row)}
  ctx.save();ctx.beginPath();ctx.rect(x1,y1-2,x2-x1,y2-y1+3);ctx.clip();
  for(const group of groups){
   if(!group.length)continue;
   const first=group[0],last=group.at(-1);
   ctx.beginPath();ctx.moveTo(x(first[0]),y(first[1]));
   for(const r of group)ctx.lineTo(x(r[0]),y(r[1]));
   ctx.strokeStyle=color('accent');ctx.lineWidth=2;ctx.lineJoin='round';ctx.stroke();
   ctx.lineTo(x(last[0]),y2);ctx.lineTo(x(first[0]),y2);ctx.closePath();
   const fill=ctx.createLinearGradient(0,y1,0,y2);
   fill.addColorStop(0,color('accent')+'62');fill.addColorStop(1,color('accent')+'08');
   ctx.fillStyle=fill;ctx.fill();
   ctx.beginPath();let prev=null;
   for(const [t,,v] of group){
    if(v==null){prev=null;continue}
    if(prev!=null)ctx.lineTo(x(t),y(prev));else ctx.moveTo(x(t),y(v));
    ctx.lineTo(x(t),y(v));prev=v;
   }
   ctx.setLineDash([5,5]);ctx.lineWidth=1.4;ctx.strokeStyle=color('second');ctx.stroke();ctx.setLineDash([]);
  }
  ctx.restore();
  function dot(p){
   ctx.fillStyle=color('accent');ctx.beginPath();ctx.arc(x(p[0])-1,y(p[1]),3.5,0,2*Math.PI);ctx.fill();
  }
  if(points.length)dot(points.at(-1));
  const tip=el('cursor');tip.hidden=true;
  if(!points.length||mouse==null&&index==null)return;
  const t=start+span*(mouse-x1)/(x2-x1);
  const p=index!=null?points[Math.min(index,points.length-1)]:points.reduce((a,b)=>Math.abs(a[0]-t)<Math.abs(b[0]-t)?a:b);
  const px=x(p[0]);
  ctx.strokeStyle=color('dim');line(px,y1,px,y2);dot(p);
  tip.textContent=clock(p[0])+'\nHotend  '+temp(p[1])+' °C\nTarget  '+(p[2]===0?'Off':temp(p[2])+' °C')+'\nDrive   '+(p[3]??'—');
  tip.hidden=false;tip.style.left=Math.max(0,px+(px>w/2?-tip.offsetWidth-10:10))+'px';tip.style.top='5px';
 }
 canvas.onpointermove=e=>{index=null;mouse=e.offsetX;draw()};
 canvas.onpointerleave=canvas.onblur=()=>{mouse=index=null;draw()};
 canvas.onkeydown=e=>{
  if(['ArrowLeft','ArrowRight'].includes(e.key)){e.preventDefault();index=Math.max(0,Math.min(points.length-1,(index??points.length-1)+(e.key==='ArrowLeft'?-1:1)));draw()}
 };
 for(const b of el('range').children)b.onclick=()=>{
  range=Number(b.value);window.focusTrace(null);index=null;
  for(const o of el('range').children)o.setAttribute('aria-pressed',b===o);
  draw();
 };
 document.querySelector('.expand').onclick=()=>document.body.classList.toggle('zoom');
 window.focusTrace=value=>{
  trace=value;index=mouse=null;
  el('timeSlice').hidden=!trace;el('timeName').textContent=trace?.name||'';
  el('range').hidden=!!trace;
  document.querySelector('.heatbody .readings').hidden=!!trace;
  draw();
 };
 el('resume').onclick=()=>window.focusTrace(null);
 window.renderChart=draw;
 new ResizeObserver(()=>requestAnimationFrame(draw)).observe(el('plot'));
})();

'use strict';
(()=>{
 const el=id=>document.getElementById(id),canvas=el('paths'),ctx=canvas.getContext('2d'),slider=el('slice');
 let previewKey=null,model,controller,worker,mode='3d',angle=-.55,pitch=.52,zoom=1,drag,scheduled=false;
 function reset(){angle=-.55;pitch=.52;zoom=1;draw()}
 function draw(){
  if(scheduled)return;
  scheduled=true;
  requestAnimationFrame(()=>{
   scheduled=false;
   const w=canvas.clientWidth,h=canvas.clientHeight,ratio=devicePixelRatio||1;
   if(!w||!h)return;
   canvas.width=w*ratio;canvas.height=h*ratio;ctx.scale(ratio,ratio);
   const css=getComputedStyle(document.body),color=k=>css.getPropertyValue('--'+k).trim();
   const top=mode==='2d',a=top?0:angle,co=Math.cos(a),si=Math.sin(a),sin=top?1:Math.sin(pitch),cos=top?0:Math.cos(pitch);
   const {x0,x1,y0,y1,slices}=model||{x0:0,x1:50,y0:0,y1:50,slices:[{z:0}]};
   const cx=(x0+x1)/2,cy=(y0+y1)/2,cz=slices.at(-1).z/2;
   const width=x1-x0,depth=y1-y0,radius=Math.max(1,width,depth);
   const scale=zoom*.76*Math.min(w/(radius*(top?1:1.35)),h/(radius*1.25*sin+Math.abs(cz*2)*cos||1));
   function point(x,y,z,move){
    const px=w/2+((x-cx)*co-(y-cy)*si)*scale;
    const py=h/2-(((x-cx)*si+(y-cy)*co)*sin+(z-cz)*cos)*scale;
    if(move)ctx.moveTo(px,py);else ctx.lineTo(px,py);
   }
   const size=radius*.88;
   ctx.beginPath();
   for(let i=-12;i<=12;i++){
    const d=i*size/12;
    point(cx+d,cy-size,0,true);point(cx+d,cy+size,0);
    point(cx-size,cy+d,0,true);point(cx+size,cy+d,0);
   }
   ctx.strokeStyle=color('ink');ctx.globalAlpha=.13;ctx.lineWidth=.8;ctx.stroke();
   ctx.globalAlpha=1;
   if(!model)return;
   const selected=+slider.value-1;
   el('zlabel').textContent=slider.value+' / '+slices.length+'   ·   Z '+slices[selected].z.toFixed(2)+' mm';
   ctx.lineCap=ctx.lineJoin='round';
   // Bucket extrusion segments by their angle to the light so the sides stay legible.
   const rgb=color('second').slice(1).match(/../g).map(v=>parseInt(v,16));
   const shades=Array.from({length:7},(_,i)=>'rgb('+rgb.map(v=>Math.round(v*(.39+i*.096))).join(',')+')');
   const light=Math.cos(a+.45),cross=Math.sin(a+.45);
   for(let l=top?selected:0;l<=selected;l++){
    const {xy,z}=slices[l],current=l===selected;
    ctx.lineWidth=Math.min(6,Math.max(1,scale*(top ? .29 : .21)));
    const paths=Array.from({length:current?1:7},()=>new Path2D());
    for(let i=0;i<xy.length;i+=4){
     const x=xy[i]-cx,y=xy[i+1]-cy,dx=xy[i+2]-xy[i],dy=xy[i+3]-xy[i+1];
     const dot=Math.abs(dx*light-dy*cross)/Math.max(1e-7,Math.sqrt(dx*dx+dy*dy));
     const line=paths[current?0:Math.min(6,Math.round(6*dot))];
     const px=w/2+(x*co-y*si)*scale,py=h/2-((x*si+y*co)*sin+(z-cz)*cos)*scale;
     line.moveTo(px,py);line.lineTo(px+(dx*co-dy*si)*scale,py-(dx*si+dy*co)*sin*scale);
    }
    ctx.globalAlpha=current?1:.76;
    for(let i=0;i<paths.length;i++){
     ctx.strokeStyle=current?color('accent'):shades[i];
     ctx.stroke(paths[i]);
    }
   }
   ctx.globalAlpha=1;
   if(previewKey&&selected===slices.length-1&&!top){
    const image=document.createElement('canvas'),size=Math.min(canvas.width,canvas.height);
    image.width=image.height=240;
    image.getContext('2d').drawImage(canvas,(canvas.width-size)/2,(canvas.height-size)/2,size,size,0,0,240,240);
    window.storeSnapshot(previewKey,image,slices.length);previewKey=null;
   }
  });
 }
 function message(text){el('viewmsg').hidden=!text;el('viewmsg').textContent=text}
 function fail(text){message(text);el('viewnote').textContent='Choose another file to preview.';worker?.terminate()}
 window.openPreview=async(file,url)=>{
  controller?.abort();worker?.terminate();model=null;previewKey=file.path?file.id:null;
  mode='3d';for(const b of el('projection').children)b.setAttribute('aria-pressed',b.value===mode);
  reset();
  const request=new AbortController();controller=request;
  el('viewcontrols').hidden=true;el('viewmeta').replaceChildren();el('viewname').textContent=file.name;
  el('viewnote').textContent='Reading linear extrusion moves…';message('Reading file…');
  const limit=32*1024*1024;
  if(file.size>limit||!/\.(g|gco|gcode)$/i.test(file.name))return fail('Preview supports G-code up to 32 MiB.');
  try{
   if(url){
    const response=await fetch(url,{signal:AbortSignal.any([request.signal,AbortSignal.timeout(120000)])});
    if(!response.ok)throw Error();
    const body=await response.blob();
    if(body.size!==file.size||body.size>limit)throw Error();
    file=body;
   }
   if(request.signal.aborted)return;
   message('Building layers…');
   worker=new Worker('/ui/paths.js');
   worker.onerror=()=>fail('Preview could not be loaded.');
   worker.onmessage=({data})=>{
    worker.terminate();
    if(data.error)return fail(data.error);
    model=data;slider.max=String(data.slices.length);slider.value=slider.max;
    el('viewcontrols').hidden=false;message('');
    const size=[data.x1-data.x0,data.y1-data.y0,data.slices.at(-1).z].map(n=>n.toFixed(1)).join(' × ')+' mm';
    pairs(el('viewmeta'),{'Extents':size,'Layers':data.slices.length,'Extrusion moves':data.count.toLocaleString()});
    el('viewnote').textContent='Drag to rotate. Scroll to zoom. Preview shows linear extrusion only.'+(data.arcs?' Arc moves omitted.':'');
    reset();
   };
   worker.postMessage(file);
  }catch{if(!request.signal.aborted)fail('Incomplete download. Check the connection and retry.')}
 };
 el('choose').onclick=()=>el('previewInput').click();
 el('previewInput').onchange=e=>{if(e.target.files[0])window.openPreview(e.target.files[0]);e.target.value=''};
 slider.oninput=draw;
 for(const id of ['plus','minus'])el(id).onclick=()=>{slider.value=+slider.value+(id==='plus'?1:-1);draw()};
 for(const b of el('projection').children)b.onclick=()=>{
  mode=b.value;
  for(const o of el('projection').children)o.setAttribute('aria-pressed',o===b);
  reset();
 };
 el('resetView').onclick=reset;
 canvas.onwheel=e=>{if(model){e.preventDefault();zoom=Math.max(.3,Math.min(5,zoom*Math.exp(-e.deltaY*.001)));draw()}};
 canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);drag=[e.clientX,e.clientY,angle,pitch]};
 canvas.onpointermove=e=>{
  if(!drag||mode!=='3d')return;
  angle=drag[2]+(e.clientX-drag[0])/110;pitch=Math.min(1.54,Math.max(.05,drag[3]+(e.clientY-drag[1])/140));draw();
 };
 canvas.onlostpointercapture=()=>{drag=null};
 new ResizeObserver(draw).observe(canvas);
})();

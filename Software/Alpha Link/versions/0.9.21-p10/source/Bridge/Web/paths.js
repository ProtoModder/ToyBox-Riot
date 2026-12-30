'use strict';
// Parse inert extrusion geometry off the UI thread. No G-code is ever submitted.
onmessage=async({data:file})=>{
 try{
  const text=await file.text();
  if(text.includes('\0'))throw Error('A plain text G-code file is required.');
  const markers=/^;\s*(?:LAYER_CHANGE|LAYER:\s*\d+)/im;
  let started=!markers.test(text),relative=false,re=false,pos={X:0,Y:0,Z:0,E:0};
  let x0=Infinity,x1=-Infinity,y0=Infinity,y1=-Infinity,count=0,arcs=0;
  const layers=new Map();
  let start=0;
  while(start<text.length){
   const end=text.indexOf('\n',start);
   let line=text.slice(start,end===-1?text.length:end).trim();
   start=end===-1?text.length:end+1;
   if(!started&&markers.test(line))started=true;
   if(!line||line[0]===';')continue;
   line=line.split(';',1)[0].trim().toUpperCase();
   const command=/^(?:N\d+\s*)?([GM])0*(\d+)/.exec(line);
   if(!command)continue;
   const cmd=command[1]+Number(command[2]);
   if(cmd==='G90'||cmd==='G91'){relative=re=cmd==='G91';continue}
   if(cmd==='M82'||cmd==='M83'){re=cmd==='M83';continue}
   if(cmd==='G20')throw Error('Preview requires millimeter units.');
   if(!['G0','G1','G2','G3','G92'].includes(cmd))continue;
   const next={...pos};
   for(const match of line.matchAll(/([XYZE])\s*([-+]?(?:\d+(?:\.\d*)?|\.\d+))/g)){
    const axis=match[1];
    next[axis]=Number(match[2])+(cmd!=='G92'&&(axis==='E'?re:relative)?pos[axis]:0);
    if(!Number.isFinite(next[axis])||Math.abs(next[axis])>1e7)throw Error('Coordinate out of range.');
   }
   if(cmd==='G2'||cmd==='G3')arcs++;
   else if(started&&cmd!=='G92'&&next.E>pos.E&&(pos.X!==next.X||pos.Y!==next.Y)){
    const z=Math.round(next.Z*1000)/1000;
    if(!layers.has(z))layers.set(z,[]);
    if(++count>800000||layers.size>5000)throw Error('This toolpath exceeds the preview limit.');
    layers.get(z).push(pos.X,pos.Y,next.X,next.Y);
    x0=Math.min(x0,pos.X,next.X);x1=Math.max(x1,pos.X,next.X);
    y0=Math.min(y0,pos.Y,next.Y);y1=Math.max(y1,pos.Y,next.Y);
   }
   pos=next;
  }
  if(!count)throw Error('No linear extrusion moves found.');
  const slices=[...layers.entries()].sort((a,b)=>a[0]-b[0]).map(([z,xy])=>({z,xy:Float32Array.from(xy)}));
  postMessage({slices,x0,x1,y0,y1,count,arcs},slices.map(s=>s.xy.buffer));
 }catch(e){postMessage({error:e.message})}
};

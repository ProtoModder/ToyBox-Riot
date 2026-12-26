// Theme drafts stay in the browser until Apply. The device only receives a palette index.
(()=>{
const by=id=>document.getElementById(id)
let catalog=[],saved=null,draft=null,dest='both',filter='All',favorites=[],busy=false,painted=-1,live=null
try{favorites=JSON.parse(localStorage.getItem('alpha-favorites')||'[]').filter(Number.isInteger)}catch{}
const chosen=()=>draft[dest==='panel'?'panel':'web']
const asset=(kind,i)=>'/theme/'+kind+i+'.png'
function paint(id){
 if(!catalog.length||painted===id)return
 const t=catalog[id],body=document.body
 painted=id
 const [bg,card,primary,secondary,warning,fg,dim,accent]=t.colors
 body.dataset.family=t.family
 body.dataset.cyber=id>=25?'yes':'no'
 by('designName').textContent=id>=25?'CP / '+id+'    '+t.name:'Local workspace'
 for(const k of ['bg','card','mint','blue','amber','white','dim','pop','tile','line'])body.style.removeProperty('--'+k)
 if(id){
  const vars={bg,card,mint:primary,blue:secondary,amber:warning,white:fg,dim,pop:accent,
     tile:'color-mix(in srgb,'+primary+' 9%,'+card+')',line:'color-mix(in srgb,'+dim+' 32%,'+card+')'}
  for(const k in vars)body.style.setProperty('--'+k,vars[k])
 }
 body.style.colorScheme=parseInt(bg.slice(1,3),16)>140?'light':'dark'
 by('emblem').hidden=!id
 if(id)by('emblem').src=asset('motif',id)
}
function status(){
 if(!saved||!catalog.length)return
 by('webActive').textContent=catalog[saved.web].name
 by('panelActive').textContent=catalog[saved.panel].name
 const match=live?.recent && live.touch?.theme===saved.panel
 by('applied').textContent=match?'Display confirmed · '+(saved.linked?'Matched':'Independent'):
   !live?.recent?'Waiting for display to reconnect':(live.version!=='0.5.0' && (live.version!=='0.4.0'||saved.panel>=25))?'Panel update required':'Waiting for display confirmation'
 by('applied').classList.toggle('waiting',!match)
 if(!draft)paint(saved.web)
}
window.refreshThemes=d=>{
 if(d?.appearance)saved=d.appearance
 live=d?.link
 status()
}
function controls(){
 if(!draft)return
 const t=catalog[chosen()]
 by('selection').textContent=String(t.id).padStart(2,'0')+'  /  '+t.name
 by('large').src=asset('panel',t.id)
 by('webLabel').textContent=catalog[draft.web].name
 by('panelLabel').textContent=catalog[draft.panel].name
 by('favorite').textContent=favorites.includes(t.id)?'★':'☆'
 by('favorite').setAttribute('aria-pressed',favorites.includes(t.id))
 by('help').textContent=dest==='both'?'Keep both screens matched. Preview uses sample files.':dest==='web'?'Change the dashboard independently. The image shows the matching panel design.':'Change only the touchscreen. The laptop keeps its selected theme.'
 for(const b of by('dest').children)b.setAttribute('aria-pressed',b.dataset.dest===dest)
 for(const b of by('choices').querySelectorAll('button'))b.setAttribute('aria-pressed',+b.dataset.id===t.id)
 by('themeNote').textContent=''
 paint(draft.web)
}
function pick(id){
 if(busy)return
 if(dest!=='panel')draft.web=id
 if(dest!=='web')draft.panel=id
 draft.linked=dest==='both'
 controls()
 if(matchMedia('(max-width:760px)').matches)by('dest').scrollIntoView({block:'start',behavior:'instant'})
}
function render(){
 const grid=by('choices');grid.replaceChildren()
 for(const b of by('filters').children)b.setAttribute('aria-pressed',b.value===filter)
 for(const t of catalog){
  if(filter==='Favorites'?!favorites.includes(t.id):filter==='Cyberpunk'?t.id<25:filter==='Original'?t.id>=25:filter!=='All'&&filter!==t.family)continue
  const b=add(grid,'button','');b.dataset.id=t.id;b.setAttribute('title',t.family+' / '+t.name)
  const img=add(b,'img','');img.alt='';img.src=asset('panel',t.id);img.width=320;img.height=240
  const row=add(b,'span','','row')
  add(row,'strong',t.name);add(row,'small',(favorites.includes(t.id)?'★ ':'')+String(t.id).padStart(2,'0'))
  b.onclick=()=>pick(t.id)
 }
 if(!grid.childElementCount)add(grid,'p','Select a theme and tap its star to save a favorite in this browser.')
 controls()
}
function toggle(open){
 by('studio').hidden=!open
 by('desk').hidden=open
 by('themes').setAttribute('aria-expanded',open)
 by('tryBar').hidden=true
 window.scrollTo(0,0)
}
function close(){
 if(busy)return
 draft=null;toggle(false);status()
 if(['#themes','#cyberpunk'].includes(location.hash))history.replaceState(null,'',location.pathname)
}
function open(){
 if(!saved||!catalog.length||busy)return
 if(draft){if(by('studio').hidden)toggle(true);else close();return}
 draft={...saved};dest=draft.linked?'both':'web'
 filter=location.hash==='#cyberpunk'?'Cyberpunk':'All';toggle(true);render()
}
for(const b of by('dest').children)b.onclick=()=>{
 if(busy)return
 const next=b.dataset.dest,selected=chosen()
 if(dest==='both'&&next==='web')draft.panel=saved.panel
 if(dest==='both'&&next==='panel')draft.web=saved.web
 dest=next
 draft.linked=dest==='both'
 if(draft.linked)draft.panel=draft.web=selected
 controls()
}
by('favorite').onclick=()=>{
 const id=chosen()
 favorites=favorites.includes(id)?favorites.filter(i=>i!==id):[...favorites,id]
 try{localStorage.setItem('alpha-favorites',JSON.stringify(favorites))}catch{}
 render()
}
by('themes').onclick=open;by('editLook').onclick=open
by('cancel').onclick=close
by('try').onclick=()=>{
 const id=chosen()
 toggle(false);paint(id);by('tryBar').hidden=false
 by('tryName').textContent=catalog[id].name+' · Preview only'
}
by('back').onclick=()=>{toggle(true);controls()}
by('apply').onclick=async()=>{
 if(!draft||busy)return
 busy=true;by('apply').disabled=true
 try{
  const response=await fetch('/appearance',{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},body:JSON.stringify(draft),signal:AbortSignal.timeout(5000)})
  if(!response.ok)throw Error()
  saved=await response.json()
  busy=false;close();poll()
 }catch{by('themeNote').textContent='Could not save. Check the laptop connection and retry.'}
 finally{busy=false;by('apply').disabled=false}
}
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&draft){if(!by('tryBar').hidden)by('back').click();else close()}})
window.addEventListener('hashchange',()=>{if(['#themes','#cyberpunk'].includes(location.hash)){if(!draft)open();else{filter=location.hash==='#cyberpunk'?'Cyberpunk':'All';toggle(true);render()}}})
async function init(){
 try{
  const r=await fetch('/theme/themes.json')
  if(!r.ok)throw Error()
  catalog=await r.json()
  if(!saved)window.refreshThemes(await (await fetch('/status')).json())
  for(const label of ['All','Cyberpunk','Original','Favorites',...new Set(catalog.slice(25).map(t=>t.family)),...new Set(catalog.slice(1,25).map(t=>t.family))]){
   const b=add(by('filters'),'button',label);b.value=label;b.setAttribute('aria-label',label);b.onclick=()=>{filter=label;render()}
  }
  status()
  if(['#themes','#cyberpunk'].includes(location.hash))open()
 }catch{by('applied').textContent='Theme studio unavailable. Reload to retry.'}
}
init()
})()

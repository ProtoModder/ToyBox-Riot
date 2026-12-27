// Theme drafts stay in the browser until Apply. The device only receives a palette index.
(()=>{
const by=id=>document.getElementById(id)
let catalog=[],saved=null,draft=null,dest='both',filter='All',favorites=[],busy=false,painted=-1,live=null
try{favorites=JSON.parse(localStorage.getItem('alpha-favorites')||'[]').filter(Number.isInteger)}catch{}
const chosen=()=>draft[dest==='panel'?'panel':'web']
const asset=(kind,i)=>'/theme/'+kind+i+'.png'
let trying=false
function paint(id){
 if(!catalog[id]||painted===id)return
 painted=id
 document.documentElement.dataset.skin=String(id)
 const [bg,card,accent,second,,ink,dim]=catalog[id].colors
 const light=parseInt(bg.slice(1,3),16)>140
 const vars={bg,card,accent,second,ink,dim,solid:light?'#ffffff':'#0c1015',ok:light?'#09704a':'#55d59f',bad:light?'#b52320':'#ff7775'}
 const style=document.documentElement.style
 // Foundry uses neutral graphite panels and the amber selected on the touchscreen.
 for(const key in vars){
  if(id===1)style.removeProperty('--'+key)
  else style.setProperty('--'+key,vars[key])
 }
 style.colorScheme=light?'light':'dark'
 window.renderChart()
}
function panelNeedsUpdate(id){
 if(!live?.recent)return false
 return live.touch?.theme==null || id>=(live.touch.skins??(live.version==='0.4.0'?25:49))
}
function status(){
 if(!saved||!catalog.length)return
 if(draft){
  showHelp()
  if(draft.web!==saved.web||draft.panel!==saved.panel||draft.linked!==saved.linked){
   by('applied').textContent='Preview only · Apply to save'
   by('applied').classList.add('waiting')
   return
  }
 }
 const match=live?.recent && live.touch?.theme===saved.panel
 by('applied').textContent=match?'Display confirmed · '+(saved.linked?'Matched':'Independent'):
   !live?.recent?'Waiting for display to reconnect':panelNeedsUpdate(saved.panel)?'Panel update required':'Waiting for display confirmation'
 by('applied').classList.toggle('waiting',!match)
 if(!draft)paint(saved.web)
}
window.refreshThemes=d=>{
 if(d?.appearance)saved=d.appearance
 live=d?.link
 status()
 if(saved&&catalog.length&&currentPage()==='themes'&&!draft)window.themesPage('themes',location.hash==='#cyberpunk')
}
function controls(){
 if(!draft)return
 const t=catalog[chosen()]
 by('selection').textContent=String(t.id).padStart(2,'0')+'  /  '+t.name
 by('large').src=asset('panel',t.id)
 by('webLabel').textContent=catalog[draft.web].name
 by('panelLabel').textContent=catalog[draft.panel].name
 by('favorite').setAttribute('aria-pressed',favorites.includes(t.id))
 for(const b of by('dest').children)b.setAttribute('aria-pressed',b.dataset.dest===dest)
 for(const b of by('choices').querySelectorAll('button'))b.setAttribute('aria-pressed',+b.dataset.id===t.id)
 by('themeNote').textContent=''
 paint(draft.web)
 status()
}
function showHelp(){
 if(dest==='web')by('help').textContent='Change the dashboard independently. The image shows the matching panel design.'
 else if(draft.panel===49 && (!live?.recent || panelNeedsUpdate(49))){
  by('help').textContent='ToyBox-Riot needs panel firmware 0.9.8 or later. Older panels keep their current theme.'
 }else if(panelNeedsUpdate(draft.panel))by('help').textContent='Your display will keep its current theme until updated.'
 else by('help').textContent=dest==='both'?'Keep both screens matched. Preview uses sample files.':'Change only the touchscreen. The laptop keeps its selected theme.'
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
 by('filters').value=filter
 for(const t of catalog){
  if(filter==='Favorites'?!favorites.includes(t.id):filter==='Cyberpunk'?t.id<25||t.id>48:filter==='Original'?t.id>=25:filter!=='All'&&filter!==t.family)continue
  const b=add(grid,'button','');b.dataset.id=t.id;b.setAttribute('title',t.family+' / '+t.name)
  if(filter==='Signature'&&t.id===49){
   b.classList.add('signature')
   const banner=add(b,'img','','riot-banner')
   banner.alt='ToyBox-Riot · ProtoModder'
   banner.src='/ui/toybox-riot.svg'
   const screens=add(b,'span','','riot-screens')
   for(const [kind,caption] of [['panel','Menu'],['idle','Idle'],['print','Printing']]){
    const sample=add(screens,'span','')
    const img=add(sample,'img','')
    img.alt='';img.src=asset(kind,t.id);img.width=320;img.height=240
    add(sample,'small',caption)
   }
  }else{
   const img=add(b,'img','');img.alt='';img.loading='lazy';img.src=asset('panel',t.id);img.width=320;img.height=240
  }
  const row=add(b,'span','','row')
  add(row,'strong',t.name);add(row,'small',(favorites.includes(t.id)?'★ ':'')+String(t.id).padStart(2,'0'))
  b.onclick=()=>pick(t.id)
 }
 if(!grid.childElementCount)add(grid,'p','Select a theme and tap its star to save a favorite in this browser.')
 controls()
}
function close(){
 draft=null;trying=false;by('tryBar').hidden=true;status();go('dashboard')
}
window.themesPage=(page,cyber)=>{
 if(!catalog.length||!saved)return
 if(page==='themes'){
  if(!draft){draft={...saved};dest=draft.linked?'both':'web'}
  trying=false;by('tryBar').hidden=true
  filter=cyber?'Cyberpunk':filter
  render()
 }else if(trying&&page==='dashboard'){
  by('tryBar').hidden=false;paint(chosen())
 }else{
  draft=null;trying=false;filter='All';by('tryBar').hidden=true;status()
 }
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
by('cancel').onclick=close
by('try').onclick=()=>{
 const id=chosen()
 trying=true;go('dashboard')
 by('tryName').textContent=catalog[id].name+' · Preview only'
}
by('back').onclick=()=>go('themes')
by('apply').onclick=async()=>{
 if(!draft||busy)return
 busy=true;by('apply').disabled=true
 try{
  const response=await fetch('/appearance',{method:'POST',headers:{'Content-Type':'application/json','X-Api-Key':'example-only'},body:JSON.stringify(draft),signal:AbortSignal.timeout(5000)})
  if(!response.ok)throw Error()
  saved=await response.json()
  busy=false;close();notify('Appearance saved');poll()
 }catch{by('themeNote').textContent='Could not save. Check the laptop connection and retry.'}
 finally{busy=false;by('apply').disabled=false}
}
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&draft){if(!by('tryBar').hidden)by('back').click();else close()}})
async function init(){
 try{
  const r=await fetch('/theme/themes.json')
  if(!r.ok)throw Error()
  catalog=await r.json()
  if(!saved)window.refreshThemes(await (await fetch('/status')).json())
  for(const label of new Set(['All',...catalog.slice(49).map(t=>t.family),'Cyberpunk','Original','Favorites',...catalog.slice(25,49).map(t=>t.family),...catalog.slice(1,25).map(t=>t.family)])){
   const b=add(by('filters'),'option',label);b.value=label
  }
  status()
  by('filters').onchange=()=>{filter=by('filters').value;render()}
  window.themesPage(currentPage(),location.hash==='#cyberpunk')
 }catch{by('applied').textContent='Theme studio unavailable. Reload to retry.'}
}
init()
})()

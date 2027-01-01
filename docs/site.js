'use strict'
const $=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)]
const mobile=$('#mobile'),menu=$('#menu'),dlg=$('#finder'),q=$('.query input'),results=$('#results')
function drawer(open){
 mobile.hidden=!open;menu.setAttribute('aria-expanded',String(open));document.body.classList.toggle('lock',open)
 menu.setAttribute('aria-label',open?'Закрыть меню':'Открыть меню')
}
menu.onclick=()=>drawer(mobile.hidden)
mobile.onclick=e=>{if(e.target.closest('a'))drawer(false)}
matchMedia('(min-width:921px)').onchange=()=>drawer(false)
$('#theme').onclick=()=>{
 const root=document.documentElement
 root.dataset.theme=root.dataset.theme==='light'?'dark':'light'
 try{localStorage.theme=root.dataset.theme}catch{}
}
function search(){
 const term=q.value.trim().toLowerCase().replaceAll('ё','е'), hits=[]
 for(const [key,title,folder,body] of index140){
  const text=body.toLowerCase().replaceAll('ё','е')
  const parts=term.split(/\s+/)
  if(!parts.every(x=>text.includes(x)||key.includes(x)||folder.toLowerCase().includes(x)))continue
  const i=Math.max(0,text.indexOf(parts[0])),match=title.toLowerCase().includes(term)
  const score=!term?0:match?100:key===term?98:key==='api'?1:50-i/text.length
  hits.push({key,title,folder,score,desc:!term||match?folder:(i>32?'…':'')+body.slice(Math.max(0,i-32),i+82)+'…'})
 }
 results.replaceChildren()
 for(const {key,title,desc} of hits.sort((a,b)=>b.score-a.score).slice(0,14)){
  const a=document.createElement('a'),small=document.createElement('small')
  a.href=key+'.html';a.textContent=title;small.textContent=desc;a.append(small);results.append(a)
 }
 if(!hits.length){const p=document.createElement('p');p.textContent='Ничего не найдено. Попробуйте имя функции или команды.';results.append(p)}
}
$('#search').onclick=()=>{drawer(false);if(!dlg.open)dlg.showModal();q.value='';search();q.focus()}
$('#close').onclick=()=>dlg.close()
dlg.onclick=e=>{if(e.target===dlg)dlg.close()}
q.oninput=search
document.addEventListener('keydown',e=>{
 if(e.code==='KeyK'&&(e.ctrlKey||e.metaKey)){e.preventDefault();$('#search').click()}
 if(e.key==='Escape'&&!mobile.hidden){drawer(false);menu.focus()}
 if(!dlg.open)return
 const links=all('#results a')
 if(e.key==='Enter'&&document.activeElement===q&&links.length){e.preventDefault();links[0].click()}
 if(e.key==='ArrowDown'||e.key==='ArrowUp'){
  e.preventDefault();const n=links.indexOf(document.activeElement)+(e.key==='ArrowDown'?1:-1)
  ;(links[n]||q).focus()
 }
})
function paint(target,s,numbers=false){
 target.replaceChildren()
 const rx=/(\/\/.*|"(?:[^"\\]|\\.)*"|\b(?:fn|class|let|var|const|for|while|in|if|else|return|match|import|struct|interface|extends|implements|async|await|defer|true|false|null|enum|break|continue)\b|\b\d+(?:\.\d+)?\b|[A-Za-z_]\w*(?=\())/g
 s.split('\n').forEach((line,i)=>{
  if(i)target.append('\n')
  if(numbers){const span=document.createElement('span');span.className='ln';span.textContent=i+1;target.append(span)}
  let offset=0
  for(const match of line.matchAll(rx)){
   const v=match[0],x=document.createElement('span')
   x.className=v.startsWith('//')?'comment':v[0]==='"'?'str':/^\d/.test(v)?'num':line[match.index+v.length]==='('?'fn':'kw'
   x.textContent=v;target.append(line.slice(offset,match.index),x);offset=match.index+v.length
  }
  target.append(line.slice(offset))
 })
}
all('.kx').forEach(c=>paint(c,c.textContent))
for(const btn of all('.copy'))btn.onclick=async()=>{
 const code=btn.closest('.snippet').querySelector('code')
 try{await navigator.clipboard.writeText(code.textContent);btn.textContent='Скопировано'}
 catch{const selection=getSelection();selection.selectAllChildren(code);btn.textContent='Код выделен'}
 setTimeout(()=>btn.textContent='Копировать',2000)
}
const demos=[
 ['fn greet(name) {\n    return "Привет, {name}!"\n}\n\nlet name = "Кликс"\nprint(greet(name))','Привет, Кликс!'],
 ['let xs = [1, 2, 3, 4, 5]\nlet result = xs\n    .filter(x => x > 2)\n    .map(x => x * 2)\n\nprint(json(result))','[6,8,10]'],
 ['async fn square(n) {\n    await delay(10)\n    return n * n\n}\n\nprint(await square(7))','49']
]
for(const b of all('.tabs button'))b.onclick=()=>{
 for(const t of all('.tabs button'))t.setAttribute('aria-pressed',String(t===b))
 const [code,result]=demos[b.dataset.id];paint($('#demo'),code,true);$('#filename').textContent=b.textContent;$('#result').textContent=result
}
$('.tabs button')?.click()
for(const b of all('.preset button'))b.onclick=()=>{$('#kxcode').value='fn compute(x) => '+b.dataset.formula;evaluate140()}
const active=$('.left [aria-current]')
if(active&&active.offsetTop>$('.left').clientHeight-100)$('.left').scrollTop=active.offsetTop-150
function track(){
 const current=all('main h2[id]').filter(x=>x.getBoundingClientRect().top<=112).pop()
 for(const a of all('.right a[href^="#"]'))a.classList.toggle('active',!!current&&a.hash==='#'+current.id)
}
track();addEventListener('scroll',track,{passive:true})
if(location.hash==='#playground'&&$('#demo'))location.replace('playground.html')

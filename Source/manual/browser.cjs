const {chromium}=require('playwright-core'),fs=require('fs'),assert=require('assert/strict')
;(async()=>{
let browser=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--no-sandbox']})
try{
const p=await browser.newPage({viewport:{width:1440,height:940},permissions:['clipboard-write','clipboard-read']})
const issues=[]
p.on('pageerror',err=>issues.push(err.message))
const go=f=>p.goto('http://127.0.0.1:8140/'+f+'.html')
for(const [w,f] of [[1440,'index'],[1440,'tasks'],[360,'index'],[360,'playground'],[768,'sql']]){
 await p.setViewportSize({width:w,height:880});await go(f);await p.screenshot({path:'/tmp/k'+w+f+'.png'})
}
await p.click('#menu');await p.click('#mobile a[href="web.html"]');await p.click('#search');await p.fill('.query input','awaitAny');await p.keyboard.press('Enter');await p.waitForURL(/tasks.html$/,{timeout:2500})
await p.click('.copy');assert.ok(await p.evaluate(()=>navigator.clipboard.readText()))
await p.click('#theme');await go('playground');assert.equal(await p.getAttribute('html','data-theme'),'light')
await p.click('button[data-formula="x*6"]');assert.match(await p.textContent('#answer140'),/42/)
await p.fill('#kxcode','fn compute(x) => x/0');await p.click('#run140 button');assert.doesNotMatch(await p.textContent('#answer140'),/42/)
await p.click('button[data-formula="x*x"]');assert.match(await p.textContent('#answer140'),/49/)
await p.screenshot({path:'/tmp/k-light.png'})
await go('index');for(const b of await p.locator('.tabs button').all()){
 await b.click()
 const sample=await p.evaluate(()=>{let e=document.querySelector('#demo').cloneNode(true);e.querySelectorAll('span.ln').forEach(x=>x.remove());return e.textContent})
 fs.writeFileSync('/tmp/demo140.kx',sample);assert.equal(require('child_process').execFileSync('./Source/out/klyx',['run','--native','/tmp/demo140.kx']).toString().trim(),await p.textContent('#result'))
}
for(let w of [360,768,1440,320]){
 await p.setViewportSize({width:w,height:800})
 for(const f of fs.readdirSync('docs').filter(n=>n.endsWith('.html'))){
 await go(f.slice(0,-5))
 let overflow=await p.evaluate(()=>document.documentElement.scrollWidth-window.innerWidth)
 if(overflow>1)issues.push([w,f,overflow])
 }}
console.log("Layout and interactions",issues);assert.deepEqual(issues,[])
}finally{await browser.close()}})().catch(e=>{console.error(e);process.exit(1)})

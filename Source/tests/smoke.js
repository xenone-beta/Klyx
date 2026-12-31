'use strict';
const fs=require('node:fs'),path=require('node:path'),cp=require('node:child_process'),assert=require('node:assert/strict'),os=require('node:os');
const home=fs.mkdtempSync(path.join(os.tmpdir(),'Klyx тест ')),exe=path.resolve('out/klyx'),env={...process.env,HOME:home};
function cmd(cwd,file,...args){
 return cp.execFileSync(file,args,{cwd,env,encoding:'utf8',timeout:12000});
}
const run=(...args)=>cmd('.',exe,...args);
async function server(name,port,check){
 const cwd=path.join(home,name);
 fs.cpSync('examples/'+name,cwd,{recursive:true});
 const p=cp.spawn(exe,['run'],{cwd,env:{...env,KLYX_TOKEN:'local-demo-validation'}});
 try{
  await new Promise((ok,no)=>{const t=setTimeout(()=>no(Error('server timeout')),4000);p.stdout.once('data',d=>{clearTimeout(t);if(!String(d).includes(String(port)))no(Error(d));else ok()})});
  await check((route,opts)=>fetch('http://127.0.0.1:'+port+route,{...opts,signal:AbortSignal.timeout(2500)}));
 }finally{p.kill()}
}
async function smoke(){
 for(const file of ['hello','basic','update','demo','standard_test','core']){
  let src='tests/'+file+'.kx',bin=path.join(home,file+'.kxb'),app=path.join(home,file);
  let expected=run('run',src);
  run('compile',src,'-o',bin);assert.equal(run('run',bin),expected);
  run('build',src,'-o',app);run('build',src,'-o',app);assert.equal(cmd(home,app),expected);
  console.log(file,'source + bytecode + app OK');
 }
 cmd(home,exe,'new','Проект');
 const dir=path.join(home,'Проект');
 cmd(dir,exe,'test');cmd(dir,exe,'build','--release');assert.match(cmd(dir,'./build/Проект'),/Привет/);
 cmd(dir,exe,'add',path.resolve('tests/math.kxl'));
 fs.writeFileSync(path.join(dir,'src/main.kx'),'import math\npersistent var counter = 0\ncounter++\nprint(twice(counter))');
 assert.equal(cmd(dir,exe,'run').trim(),'2');assert.equal(cmd(dir,exe,'run').trim(),'4');
 fs.writeFileSync(path.join(dir,'owned.txt'),'original');
 assert.throws(()=>cmd(dir,exe,'build','-o','owned.txt'));assert.equal(fs.readFileSync(path.join(dir,'owned.txt'),'utf8'),'original');
 assert.throws(()=>cp.execFileSync(exe,['check','test.kx','--stdin'],{cwd:dir,input:'let x = '}));
 for(const name of fs.readdirSync('examples'))cmd('examples/'+name,exe,'check');
 await server('Chat',8081,async get=>{
  for(let i=0;i<18;i++)assert.equal((await get('/send',{method:'POST',body:'Привет '+i})).status,200);
  assert.equal((await (await get('/messages')).json()).at(-1),'Привет 17');
  assert.match(await (await get('/')).text(),/Klyx Chat/);
 });
 await server('Web',8082,async get=>{
  const headers={Authorization:'Bearer local-demo-validation'};
  assert.equal((await get('/notes')).status,401);
  assert.equal((await get('/notes',{headers,method:'POST',body:'Привет'})).status,200);
  assert.equal((await (await get('/notes',{headers})).json())[0].title,'Привет');
 });
 console.log('projects + state + KPM + chat + auth + SQLite OK');
}
smoke().finally(()=>fs.rmSync(home,{recursive:true,force:true}));

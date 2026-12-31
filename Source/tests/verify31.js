'use strict';
const fs=require('node:fs'),os=require('node:os'),p=require('node:path'),cp=require('node:child_process'),assert=require('node:assert/strict');
const tmp=fs.mkdtempSync(p.join(os.tmpdir(),'Klyx проба ')),exe=p.resolve('out/klyx'),env={...process.env,HOME:tmp};
const runAt=(cwd,...args)=>cp.execFileSync(exe,args,{cwd,env,encoding:'utf8',timeout:12000});
const run=(...args)=>runAt('.',...args);
const path=f=>p.join(tmp,f);
try{
 let compiler='compiler/kxc.kx';
 run('self',compiler,'-o',path('boot.kxb'));
 run('run',path('boot.kxb'),'--',compiler,path('again.kxb'));
 assert.deepEqual(fs.readFileSync(path('boot.kxb')),fs.readFileSync(path('again.kxb')));
 assert.deepEqual(fs.readFileSync(path('boot.kxb')),fs.readFileSync('out/stage3.kxb'));
 console.log('KXC embedded + bootstrap OK');
 for(let name of ['hello','core','update','basic','demo','standard_test','preview']){
  let file='tests/'+name+'.kx',expected=run('run',file);
  assert.equal(run('run',file,'--self'),expected);
  run('build','--self',file,'--release','-o',path(name));
  assert.equal(cp.execFileSync(path(name),[],{env,encoding:'utf8'}),expected);
 }
 console.log('7 dual compiler + standalone tests OK');
 const file=path('test.kx');
 const test=source=>{
  fs.writeFileSync(file,source);
  const ref=run('run','--no-jit',file);
  assert.equal(run('run',file),ref);
  assert.equal(run('run','--self',file),ref);
  return ref;
 };
 let rows=['fn poly(x) => (x-12)*(x+5)%37','var sum=0'];
 for(const op of ['+=','-=','*=','='])for(const expr of ['i','(i+3)*i-5','(i-2)%37','sum+i*2','i/3','poly(i)','-i%31','i+sum*3','(i+123)*(sum-5)']){
  rows.push('sum=17','for i in -1200..750 { sum'+op+expr+' }','print(sum)');
 }
 test(rows.join('\n'));
 test('var n=0 var hits=0 watch n { hits+=1 } for j in 0..920 { n+=j } assert(hits==919)');
 test('var n=0 var hits=0 fn inc(x){hits+=1 return x} for j in 0..970 { n+=inc(j) } assert(hits==970)');
 test('var n=0 try { for j in 0..920 { n+=j%0 } } catch err { print(err) } assert(n==0)');
 test('let a=[] repeat 650 { a.add(1) } a.add(1.5) var n=0 for i in a { n+=i } assert(n==651.5)');
 test('let a=sorted([3,0,1,2,8,2,2]) assert(json.stringify(a)=="[0,1,2,2,2,3,8]")');
 test('var i=0 try { for k in 0..20 step 0 { i+=k } } catch e { i=1 } assert(i==1)');
 test('var calls=0 fn start(){ calls+=1 return 1 } var total=start() total+=2 assert(calls==1)');
 test('let data=[1,2,3] var z=0 for j in 1..12 step 2 { if j==3 {continue} z+=j } assert(z==33)');
 test('let x=123 assert((1/0 or x)==123) print("Готово")');
 console.log('JIT / interpreter, mixed arrays, zero divisor, watch and side effects OK');
 for(const type of ['game','desktop','library','bot','web','service']){
  runAt(tmp,'new',type,'--'+type);
  runAt(path(type),'test','--self');
  runAt(path(type),'build','--self','--release');
  runAt(path(type),'check');
 }
 for(const name of fs.readdirSync('examples'))runAt('examples/'+name,'build','--self','--release','-o',path('app'+name));
 fs.writeFileSync(file,'write("target","hello")\nlet id=watchFile("target",fn(){print("changed") cancelJob(id)})\nafter 40ms { write("target","updated") }');
 assert.equal(runAt(tmp,'run',file).trim(),'changed');
 console.log('6 project templates, 7 example builds, file watcher OK');
 run('wasm','tests/wasm.kx','-o',path('m.wasm'));
 const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(path('m.wasm')))).exports;
 assert.equal(w.distance2(3n,4n),25n);assert.equal(w.abs(-37n),37n);assert.equal(w.offset(1n),1921n);assert.equal(w.factorial(7n),5040n);
 console.log('WebAssembly i64 exports OK');
}finally{fs.rmSync(tmp,{recursive:true,force:true});}

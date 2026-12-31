const fs=require('fs'),cp=require('child_process'),p=require('path'),os=require('os'),assert=require('assert/strict')
const root=fs.mkdtempSync(p.join(os.tmpdir(),'Klyx 121 проект ')), exe=p.resolve('out/klyx')
const run=(args,input='')=>cp.execFileSync(exe,args,{encoding:'utf8',cwd:root,env:{...process.env,HOME:root,KLYX_REGISTRY:root},input,timeout:20000})
function write(name,src){fs.writeFileSync(p.join(root,name),src)}
try {
 for(let s of ['language121','collections']){
  const file=p.resolve('tests/'+s+'.kx')
  const result=run(['run',file])
  for(let flags of [[],['--self'],['--no-jit','--release']]){
   assert.equal(run(['run',file,...flags]),result)
   run(['compile',file,...flags,'-o','sample.kxb'])
   assert.equal(run(['run','sample.kxb']),result)
   run(['build',file,...flags,'-o','sample'])
   assert.equal(cp.execFileSync(p.join(root,'sample'),[],{encoding:'utf8'}),result)
  }
 }
 for(let src of ['enum X {a,a}', 'let y=match 1 {1=>0}', 'for a,a in [1] {}','strict fn broken(x) => x']){
  write('bad.kx',src)
  for(let flags of [[],['--self']])assert.throws(()=>run(['check','bad.kx',...flags]))
 }
 assert.match(run(['doctor']),/dictionary OK/)
 assert.match(run(['repl'],'let n=3\n=n+1\n.exit\n'),/4/)
 for(let i=1;i<=2;i++){
  write('tools.kxl','fn number() => '+i)
  run(['publish','tools.kxl',i+'.0.0'])
  run(i==1?['add','tools']:['update'])
  write('main.kx','import tools\nfn main(){\nprint(number())\n}\n')
  assert.equal(run(['run']).trim(),String(i))
 }
 assert.match(run(['fmt']),/    print/)
 assert.match(run(['doc']),/main/)
 assert.match(run(['profile']),/tracked/)
 assert.match(run(['coverage']),/hits/)
 assert.match(run(['debug'],'c\n'),/step/)
 run(['lint'])
 run(['build'])
 run(['clean'])
 assert(!fs.existsSync(p.join(root,'build/main')))
 run(['remove','tools'])
 assert(!fs.existsSync(p.join(root,'packages/tools.kxl')))
 console.log('CLI / registry / syntax / embedded executables OK')
}finally{fs.rmSync(root,{recursive:true,force:true})}

const fs=require('fs'),cp=require('child_process'),path=require('path'),assert=require('assert/strict'),os=require('os');
const exes=process.argv.slice(2).map(x=>path.resolve(x));
assert.equal(exes.length,2,'node bench/compare.js old-klyx new-klyx');
const run=(exe,args)=>cp.execFileSync(exe,args,{encoding:'utf8',timeout:20000}).trim();
const work=fs.mkdtempSync(path.join(os.tmpdir(),'klyx-bench-'));
try{
 const src=path.join(work,'large.kx');
 fs.writeFileSync(src,Array.from({length:7500},(_,i)=>'fn f'+i+'(x) { let z=x*'+i+'+2 return z%97 }\n').join('')+'print(f3499(55))\n');
 console.log(os.platform(),os.arch(),os.cpus()[0].model,exes.map(e=>run(e,['--version'])));
 for(let file of ['loops','calls','vector','mixed','sort','compile']){
  let build=file==='compile',bin=path.join(work,'large.kxb');
  const args=build?['compile',src,'-o',bin]:['run','bench/'+file+'.kx'];
  const times=[[],[]];let answer;
  for(let round=0;round<=7;round++){
   for(let k of [round%2,1-round%2]){
    if(build)fs.rmSync(bin,{force:true});
    const t=process.hrtime.bigint(),res=run(exes[k],args),ms=Number(process.hrtime.bigint()-t)/1e6;
    const check=build?run(exes[k],['run',bin]):res;
    if(answer===undefined)answer=check;assert.equal(answer,check);
    if(round)times[k].push(ms);
   }
  }
  const [a,b]=times.map(t=>t.sort((a,b)=>a-b)[3]);
  console.log(file,a.toFixed(2),b.toFixed(2),(a/b).toFixed(2)+'x',answer);
 }
}finally{fs.rmSync(work,{recursive:true,force:true});}

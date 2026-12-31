const cp=require('node:child_process'),p=require('node:path'),assert=require('node:assert/strict');
const exe=p.resolve(process.argv[2]||'out/klyx'),cwd=p.resolve('examples/Relay');
function sample(){
 const log=cp.execFileSync(exe,['run','--headless','--frames','600','--self','--release'],{cwd,encoding:'utf8'}).trim();
 console.log(log);
 const match=log.match(/600 frames .*?([\d.]+) fps/);assert(match);return Number(match[1]);
}
sample();
const rows=Array.from({length:5},sample);
console.log('Median frames/s',rows.sort((a,b)=>a-b)[2]);

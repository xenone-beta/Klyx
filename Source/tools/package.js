const fs=require('fs'),p=require('path'),cp=require('child_process'),assert=require('assert/strict');
process.chdir(p.resolve(__dirname,'..'));
const run=(s,...a)=>cp.execFileSync(s,a),read=f=>fs.readFileSync(f),write=(f,b)=>fs.writeFileSync(f,b);
const demoPath=fs.mkdtempSync('out/web-')+'/demo.wasm';
run('out/klyx','wasm','tests/wasm.kx','-o',demoPath);
const wasm=read(demoPath), exp=new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
assert.equal(exp.factorial(7n),5040n);
assert.equal(exp.square(7n),49n);
const docs=run('pandoc','-f','gfm','-t','html5','--no-highlight','../README.md').toString();
const demo=`<section><h2 id="demo">Пример WebAssembly</h2>
<p>Двигайте ползунок, чтобы вызвать две функции из скомпилированного примера tests/wasm.kx. Код работает локально. Для изменения программы используйте компилятор из архива.</p>
<pre>${read('tests/wasm.kx').toString().replaceAll('<','&lt;')}</pre>
<label for="n">Аргумент <b id="val">7</b></label><input id="n" type="range" min="0" max="20" value="7">
<div id="out" aria-live="polite">Для запуска нужен браузер с WebAssembly и JavaScript.</div>
<script>
const el=id=>document.getElementById(id);
const w=new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob('${wasm.toString('base64')}'),c=>c.charCodeAt(0)))).exports;
function update(){let x=BigInt(el('n').value);el('val').textContent=x;el('out').textContent='square('+x+') = '+w.square(x)+'    •    factorial('+x+') = '+w.factorial(x)}
el('n').oninput=update;update()
</script></section>`;
const nav=[...docs.matchAll(/<h2 id="([^"]+)">([^<]+)<\/h2>/g)].map(m=>'<a href="#'+m[1]+'">'+m[2]+'</a>').join('');
write('../Guide.html',`<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Klyx 1.4.0 · Руководство</title>
<style>*{box-sizing:border-box}body{margin:0;color:#172944;font:16px/1.65 system-ui,sans-serif;overflow-wrap:anywhere}header{padding:17px 5%;color:white;background:#13233e;display:flex;align-items:center;gap:14px}strong{font-size:20px}header b{display:grid;place-items:center;background:#3564cd;width:36px;height:40px;clip-path:polygon(50% 0,100% 25%,100% 75%,50% 100%,0 75%,0 25%);font-size:23px}header span{margin-left:auto}main{max-width:1170px;margin:3em auto;padding:0 4%;display:grid;grid-template-columns:220px minmax(0,1fr);gap:5%}nav{align-self:start;position:sticky;top:2em;font-size:14px}nav a{display:block;padding:7px 0}a{color:#2855ac;text-decoration:none}a:hover{text-decoration:underline}h1,h2{line-height:1.25;letter-spacing:-.03em}h1{font-size:clamp(32px,5vw,54px);margin:0}h2{margin-top:2em;border-top:1px solid #d8dfeb;padding-top:1em}pre{background:#14243b;color:#e5f0fc;padding:20px;border-radius:9px;overflow:auto;font:14px/1.6 Consolas,monospace}table{border-collapse:collapse}td,th{padding:10px;text-align:left;border-bottom:1px solid #dde4ed;vertical-align:top}th,#out{background:#eff4fc}input{width:100%;accent-color:#2956ba;margin:20px 0}#out{padding:16px;font:16px/1.8 monospace}@media(max-width:840px){main{display:block;margin:1em auto}nav{position:static;margin-bottom:25px}nav a{display:inline-block;margin-right:15px}td{padding:6px}}</style>
<header><b>K</b><strong>Klyx</strong><span>Руководство · 1.4.0</span></header><main><nav><a href="#playground">Playground</a>${nav}<a href="#demo">Пример WebAssembly</a></nav><article>${docs}${read("tools/playground.html")}${demo}</article></main></html>`);
const v=fs.mkdtempSync('out/extension-'),ext=v+'/extension',vsix='Klyx-1.4.0.vsix';
fs.cpSync('editor',ext,{recursive:true});
for(let n of ['klyx.exe','README.md','Guide.html','klyx.ico'])fs.copyFileSync('../'+n,ext+'/'+n);
fs.copyFileSync('tools/extension.vsixmanifest',v+'/extension.vsixmanifest');
const types={json:'application/json',exe:'application/octet-stream',js:'application/javascript',svg:'image/svg+xml',png:'image/png',ico:'image/x-icon',md:'text/markdown',html:'text/html',vsixmanifest:'text/xml'};
write(v+'/[Content_Types].xml','<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'+Object.entries(types).map(([k,t])=>'<Default Extension="'+k+'" ContentType="'+t+'"/>').join('')+'</Types>');
cp.execFileSync('zip',['-qr',p.resolve(v+'.zip'),'.'],{cwd:v});
run('unzip','-tq',v+'.zip');fs.copyFileSync(v+'.zip','../'+vsix);
const u=n=>{const b=Buffer.alloc(4);b.writeUInt32LE(n);return b},image=read('../klyx.exe'),parts=[image];
for(const f of ['klyx.ico','Guide.html',vsix,'KlyxStudio.exe','kpm.cmd','LICENSE','README.md']){
 const b=read('../'+f);parts.push(u(f.length),u(b.length),Buffer.from(f),b);
}
write('../Setup.exe',Buffer.concat([...parts,u(image.length),Buffer.from('KXSETUP3')]));

'use strict';
// Optional LSP stdio server for editors other than the bundled VS Code client.
const fs=require('node:fs'),cp=require('node:child_process'),path=require('node:path'),{fileURLToPath}=require('node:url');
const docs=new Map();
const executable=process.platform==='win32'?'klyx.exe':'klyx';
const compiler=process.env.KLYX_CLI||[path.join(__dirname,executable),path.join(__dirname,'..',executable),path.join(__dirname,'../out',executable)].find(f=>fs.existsSync(f))||executable;
const vmHelp=require('./vm.json');
const words='match enum extends implements interface async await defer struct fn strict var let class if else for in while continue break return import print codepoints keys values find reduce typeOf'.split(' ');
let input=Buffer.alloc(0),stop=false;
function send(msg){
 const body=Buffer.from(JSON.stringify({jsonrpc:'2.0',...msg}));
 process.stdout.write('Content-Length: '+body.length+'\r\n\r\n');process.stdout.write(body);
}
function diagnostic(uri){
 const doc=docs.get(uri);if(!doc||!uri.startsWith('file:'))return;
 const file=fileURLToPath(uri);
 const proc=cp.execFile(compiler,['check',file,'--vm','--stdin'],{cwd:path.dirname(file),timeout:6000,windowsHide:true},(error,out)=>{
  if(docs.get(uri)!==doc)return;
  const hit=out.match(/Klyx: compiler[\\/]kxc[.]kx:\d+:\d+: (.*?):(\d+):() (.*)/)||out.match(/Klyx: (.*?):(\d+):(\d+): (.*)/);
  const lines=doc.text.split('\n');
  const line=hit?Math.min(lines.length-1,Math.max(0,+hit[2]-1)):0;
  const range={start:{line,character:0},end:{line,character:lines[line].length}};
  send({method:'textDocument/publishDiagnostics',params:{uri,version:doc.version,diagnostics:error?[{severity:1,source:'Klyx',range,message:hit?hit[4]:error.message}]:[]}});
 });
 proc.stdin.on('error',()=>{});proc.stdin.end(doc.text);
}
function scan(uri){
 const text=docs.get(uri)?.text||'',found=[];
 const re=/"""[\s\S]*?"""|"(?:[^"\\]|\\.)*"|\/\*[\s\S]*?\*\/|(?:\/\/|#)[^\n]*|([\p{L}_][\p{L}\p{N}_]*)/gu;
 const kinds={fn:12,let:14,var:13,const:14,class:5,struct:23,interface:11,enum:10};
 let prev='',line=0,start=0;
 for(const m of text.matchAll(re)){
  while(start<m.index){if(text[start++]==='\n')line++}
  if(!m[1])continue;
  const name=m[1],character=m.index-text.lastIndexOf('\n',m.index-1)-1;
  const range={start:{line,character},end:{line,character:character+name.length}};
  found.push({name,kind:Object.hasOwn(kinds,prev)?kinds[prev]:0,range,uri});prev=name;
 }
 return found;
}
function handle({method,id,params:p={}}){
 const doc=p.textDocument,uri=doc?.uri;
 const reply=result=>send({id,result});
 if(method==='initialize')return reply({serverInfo:{name:'Klyx',version:'1.5.0-dev'},capabilities:{textDocumentSync:1,documentSymbolProvider:true,definitionProvider:true,referencesProvider:true,completionProvider:{},hoverProvider:true}});
 if(method==='shutdown'){stop=true;return reply(null)}
 if(method==='exit')return process.exit(stop?0:1);
 if(method==='textDocument/didClose'){docs.delete(uri);return send({method:'textDocument/publishDiagnostics',params:{uri,diagnostics:[]}})}
 if(method==='textDocument/didOpen'||method==='textDocument/didChange'){
  docs.set(uri,{text:doc.text??p.contentChanges.at(-1).text,version:doc.version});return diagnostic(uri);
 }
 if(id==null)return;
 const local=scan(uri),symbols=local.filter(s=>s.kind);
 if(method==='textDocument/documentSymbol')return reply(symbols.map(({name,range,kind})=>({name,kind,range,selectionRange:range})));
 if(method==='textDocument/completion')return reply([...new Set([...words,...Object.keys(vmHelp),...symbols.map(x=>x.name)])].map(label=>({label,documentation:Object.hasOwn(vmHelp,label)?vmHelp[label]:undefined})));
 const pos=p.position,word=local.find(s=>s.range.start.line===pos?.line&&s.range.start.character<=pos.character&&pos.character<s.range.end.character);
 const hits=word?[...local,...[...docs.keys()].filter(u=>u!==uri).flatMap(scan)].filter(s=>s.name===word.name):[];
 const def=hits.find(s=>s.kind);
 if(method==='textDocument/definition')return reply(def?{uri:def.uri,range:def.range}:null);
 if(method==='textDocument/hover'&&!def&&word&&Object.hasOwn(vmHelp,word.name))return reply({contents:{kind:'plaintext',value:vmHelp[word.name]}});
 if(method==='textDocument/hover')return reply(def?{contents:{kind:'plaintext',value:docs.get(def.uri).text.split('\n')[def.range.start.line].trim()}}:null);
 if(method==='textDocument/references')return reply(hits.filter(s=>!s.kind||p.context?.includeDeclaration).map(({uri,range})=>({uri,range})));
 send({id,error:{code:-32601,message:'Unsupported LSP method'}});
}
process.stdin.on('data',data=>{
 input=Buffer.concat([input,data]);
 for(;;){
  const pos=input.indexOf('\r\n\r\n');if(pos<0)return;
  const n=Number(input.subarray(0,pos).toString().match(/Content-Length:\s*(\d+)/i)?.[1]);
  if(!Number.isSafeInteger(n)||n>16777216)process.exit(2);
  if(input.length<pos+4+n)return;
  const frame=input.subarray(pos+4,pos+4+n);input=input.subarray(pos+4+n);
  try{handle(JSON.parse(frame))}catch(e){send({id:null,error:{code:-32603,message:e.message}})}
 }
});

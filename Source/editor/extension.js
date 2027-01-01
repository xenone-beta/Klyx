'use strict';
const v=require('vscode'), path=require('path'),fs=require('fs'),cp=require('child_process');
const modules={game:["create", "onUpdate", "onDraw", "run", "fps", "time", "frame", "delta", "quit", "limit", "backend", "nativeCalls"],graphics:["png","camera","tri3","quad3","clear", "width", "height", "pixel", "rect", "line", "triangle", "circle", "rgb", "sample", "text", "sprite", "texture", "rgba", "bmp", "target", "sky", "wall", "ceiling", "floor", "renderWorld", "billboard", "fov", "capture"],input:["capture", "down", "pressed", "released", "mouseX", "mouseY", "cursorX", "cursorY"],audio:["play", "wav", "pcm", "emit", "at", "stop", "volume"],math:["pi", "sin", "cos", "tan", "rad", "deg", "sqrt", "hypot", "abs", "floor", "ceil", "atan2", "pow", "vec2", "vec3", "dot", "cross", "normalize", "length", "rotate", "transform", "lerp", "clamp", "min", "max", "mat4", "mul4", "transform4"],physics:["map", "setTile", "tile", "raycast", "blocked", "overlap"],binary:["read", "write"],memory:["alloc", "free"],fs:['read','write','exists','mkdir','append_file'],http:['get','getAsync','download'],time:['millis','epoch'],database:['sql'],json:['parse','stringify'],system:['stats','env'],config:['load','save'],process:['launch','open'],log:['info','warn','error']};
const methods=['filter','sorted','reversed','put','patch','delete','keys','values','has','reduce','find','any','all','codepoints','onUpdate','onDraw','run','limit','quit','forward','strafe','move','rotate','u8','u16','u32','f32','i32','fill','size','copy','free','fps','add','remove','pop','clear','map','filter','sum','join','length','text','title','grid','checkbox','checked','enable','editor','button','input','notify','value','show','set','listen','bearer','get','post'];
const vmHelp=require('./vm.json');
const words='extends implements serveWeb sql editText urlEncode ram cpuTime environment startsWith endsWith checkedAdd checkedSub checkedMul clockMs unixTime sorted reversed form alert prompt confirm chars substr httpGetAsync httpPostAsync httpGet httpPost status poll onComplete awaitAny awaitAll delay spawn spawnMap contains split join freeze getOr parseJson writeText appendText read serveLocal tcpLocal udpLocal heapBytes telegramSend discordSend csvRead csvWrite zipStore strict interface implements enum async await defer match typeOf programDir codepoints keys values has find reduce all any Game Player native daily watchFile cancelJob epoch modified asset assetBytes uuid or step slice byte_at write_bytes import let var const persistent computed fn return for in repeat if else while break continue watch retry delay after every measure try catch class struct init self assert print input int str float bool exists read write millis sleep len chars Web Window trim split sql system_stats'.split(' ');
const decl=/\b(?:fn|class|struct|let|var|const|computed)\s+([a-zA-Z_]\w*)/g;
function root(file){
 let dir=path.dirname(file),d=dir;
 while(true){if(fs.existsSync(path.join(d,'klyx.toml')))return d;if(path.dirname(d)===d)return dir;d=path.dirname(d)}
}
function activate(c){
 const add=(...items)=>c.subscriptions.push(...items),lang='klyx';
 const exe=c.asAbsolutePath('klyx.exe'),jobs=new Set(),pending=new Map();
 const diag=v.languages.createDiagnosticCollection('kx3');add(diag);
 function check(doc){
  if(doc.languageId!==lang||doc.uri.scheme!=='file'||!v.workspace.isTrusted||process.platform!=='win32')return;
  const key=doc.uri.toString(),version=doc.version;
  clearTimeout(pending.get(key));
  pending.set(key,setTimeout(()=>{
    const child=cp.execFile(exe,['check',doc.fileName,'--vm','--stdin'],{cwd:root(doc.fileName),windowsHide:true,timeout:6000},(err,out)=>{
      if(doc.isClosed||doc.version!==version)return;
      const m=out.match(/Klyx: compiler[\\/]kxc[.]kx:\d+:\d+: (.*?):(\d+):() (.*)/)||out.match(/Klyx: (.*?):(\d+):(\d+): (.*)/);
      if(!m){diag.delete(doc.uri);return}
      const i=Math.min(doc.lineCount-1,Math.max(0,+m[2]-1));
      diag.set(doc.uri,[new v.Diagnostic(doc.lineAt(i).range,m[1]===doc.fileName?m[4]:m[0],v.DiagnosticSeverity.Error)]);
    });
    child.stdin.on('error',()=>{});child.stdin.end(doc.getText());
  },420));
 }
 add(v.workspace.onDidOpenTextDocument(check),v.workspace.onDidChangeTextDocument(e=>check(e.document)),
 v.workspace.onDidCloseTextDocument(doc=>{let k=doc.uri.toString();clearTimeout(pending.get(k));pending.delete(k);diag.delete(doc.uri)}));
 v.workspace.textDocuments.forEach(check);
 add(v.languages.registerCompletionItemProvider(lang,{provideCompletionItems(doc,pos){
  const prefix=doc.lineAt(pos).text.slice(0,pos.character),m=prefix.match(/(\w+)\.\w*$/);
  let candidates=m?(Object.hasOwn(modules,m[1])?modules[m[1]]:methods):[...words,...Object.keys(vmHelp),...Object.keys(modules),...Array.from(doc.getText().matchAll(decl),x=>x[1])];
  return [...new Set(candidates)].map(w=>new v.CompletionItem(w,m?v.CompletionItemKind.Method:v.CompletionItemKind.Text));
 }},'.'));
 add(v.languages.registerDefinitionProvider(lang,{provideDefinition(doc,pos){
  const range=doc.getWordRangeAtPosition(pos);if(!range)return;
  for(const m of doc.getText().matchAll(decl))if(m[1]===doc.getText(range))return new v.Location(doc.uri,doc.positionAt(m.index+m[0].lastIndexOf(m[1])));
 }}));
 add(v.languages.registerRenameProvider(lang,{provideRenameEdits(doc,pos,newName){
  const r=doc.getWordRangeAtPosition(pos);if(!r||!/^\w+$/.test(doc.getText(r))||!/^[a-zA-Z_]\w*$/.test(newName))throw Error('Недопустимое имя');
  const edit=new v.WorkspaceEdit(),name=doc.getText(r);
  for(const m of doc.getText().matchAll(/"""[\s\S]*?"""|"(?:[^"\\]|\\.)*"|\/\*[\s\S]*?\*\/|(?:\/\/|#)[^\n]*|\b\w+\b/g))if(m[0]===name)edit.replace(doc.uri,new v.Range(doc.positionAt(m.index),doc.positionAt(m.index+name.length)),newName);
  return edit;
 }}));
 add(v.languages.registerDocumentSymbolProvider(lang,{provideDocumentSymbols(doc){
  return [...doc.getText().matchAll(decl)].map(m=>{
   const start=doc.positionAt(m.index),end=doc.positionAt(m.index+m[0].length);
   const range=new v.Range(start,end);
   return new v.DocumentSymbol(m[1],m[0].split(/\s/)[0],m[0].startsWith('fn')?v.SymbolKind.Function:/^(class|struct)/.test(m[0])?v.SymbolKind.Class:v.SymbolKind.Variable,range,range);
  });
 }}));
 add(v.languages.registerHoverProvider(lang,{provideHover(doc,pos){
  let r=doc.getWordRangeAtPosition(pos);if(!r)return;
  const help={match:'match value { 1, 2 => "yes", _ => "no" }',strict:'strict fn f(x:int)->int => x проверяет тип входа и результата при вызове.',defer:'Блок выполняется при выходе из текущего блока, в обратном порядке.',await:'Выполняет отложенную задачу и возвращает её результат.',reduce:'list.reduce(initial, fn(total, item) => total + item)',camera:'graphics.camera(x, y, z, yaw, focal, horizon)',Game:'Game(title, width, height, scale) создаёт игровой экран.',native:'@native включает компиляцию поддерживаемых числовых выражений x64.',renderWorld:'graphics.renderWorld(player) рисует карту из physics.map.',onUpdate:'onUpdate(fn(dt) { ... }) получает время кадра в секундах.',step:'Шаг диапазона. for i in 10..0 step -2 { print(i) }',asset:'asset("file.txt") встраивает текст в байткод при сборке.',or:'read("config.json") or "{}" возвращает запасное значение при ошибке.',cache:'@cache сохраняет результат целочисленных вызовов чистой функции.',limit:'@limit(5, 1s) ограничивает число вызовов за интервал.',watchFile:'watchFile(path, callback) возвращает номер задачи.',daily:'daily("09:30", callback) использует локальное время.'};
  const name=doc.getText(r);if(Object.hasOwn(vmHelp,name))return new v.Hover(vmHelp[name],r);if(Object.hasOwn(help,name))return new v.Hover(help[name],r);
 }}));
 add(v.languages.registerDocumentFormattingEditProvider(lang,{
  provideDocumentFormattingEdits(doc){
   if(!v.workspace.isTrusted || process.platform!=='win32' || doc.isDirty || doc.uri.scheme!=='file')return [];
   const version=doc.version;
   return new Promise(resolve=>cp.execFile(exe,['fmt',doc.fileName],{cwd:root(doc.fileName),windowsHide:true,timeout:8000},(err,out)=>{
    if(err||doc.version!==version)return resolve([]);
    resolve([v.TextEdit.replace(new v.Range(doc.positionAt(0),doc.positionAt(doc.getText().length)),out)]);
   }));
  }
 }));
 function register(n,fn){add(v.commands.registerCommand('klyx.'+n,fn))}
 register('docs',()=>v.env.openExternal(v.Uri.file(c.asAbsolutePath('Guide.html'))));
 register('new',async()=>{
   if(!v.workspace.isTrusted)return;
   const dest=await v.window.showSaveDialog({title:'Новая папка проекта',saveLabel:'Создать'});if(!dest||fs.existsSync(dest.fsPath))return;
   const type=await v.window.showQuickPick(['console','native','game','desktop','web','bot','service','library'],{title:'Тип проекта Klyx'});
   if(!type)return;
   cp.execFile(exe,['new',dest.fsPath,...(type==='console'?[]:['--'+type])],{windowsHide:true},err=>err?v.window.showErrorMessage(err.message):v.commands.executeCommand('vscode.openFolder',dest,true));
 });
 register('stop',()=>jobs.forEach(j=>j.terminate()));
 add(v.tasks.onDidEndTask(e=>jobs.delete(e.execution)));
 for(const cmd of ['run','test','build','profile','debug','lint','coverage','runNative','buildNative','buildArm64','checkStrict','debugNative','profileNative'])register(cmd,async()=>{
  const op=({debugNative:'debug',profileNative:'profile',runNative:'run',buildNative:'build',buildArm64:'build',checkStrict:'check'})[cmd]||cmd;
  const doc=v.window.activeTextEditor?.document;
  if(!v.workspace.isTrusted||doc?.languageId!==lang||doc.uri.scheme!=='file')return;
  if(process.platform!=='win32')return v.window.showWarningMessage('Эта версия расширения предназначена для Windows x64.');
  if(!(await v.workspace.saveAll(false)))return;
  const cwd=root(doc.fileName),args=[op];
  if(cmd!==op)args.push('--native');
  if(cmd==='checkStrict')args.push('--strict');
  if(cmd==='buildArm64'){
   const dest=await v.window.showSaveDialog({defaultUri:v.Uri.file(path.join(cwd,path.parse(doc.fileName).name+'.arm64.elf'))});
   if(!dest)return;
   args.push('--target','linux-arm64','-o',dest.fsPath);
  }
  const settings=v.workspace.getConfiguration('klyx',doc.uri);
  if(op!=='lint'&&settings.get('selfHosted'))args.push('--self');
  if(op==='build'&&settings.get('release'))args.push('--release');
  if(op==='run'&&!settings.get('jit',true))args.push('--no-jit');
  if(op!=='test'&&!fs.existsSync(path.join(cwd,'klyx.toml')))args.push(doc.fileName);
  const task=new v.Task({type:'klyx',op},v.workspace.getWorkspaceFolder(doc.uri)||v.TaskScope.Global,op,'Klyx',new v.ProcessExecution(exe,args,{cwd}));
  task.presentationOptions={clear:true,focus:op==='run'||op==='debug',reveal:v.TaskRevealKind.Always};
  jobs.add(await v.tasks.executeTask(task));
 });
}
module.exports={activate};


function compile140(source) {
 if(source.length>512)throw Error('Слишком длинный пример')
 const t=source.match(/[a-zA-Z_]+|\d+|=>|\S/g)||[]
 let pos=0
 const need=v=>{if(t[pos++]!==v)throw Error('Ожидается '+v)}
 for(const k of ['fn','compute','(','x',')','=>'])need(k)
 function leb(n,signed=false){let out=[];do{let b=Number(n&127n);n>>=7n
 let last=signed?(n===0n&&!(b&64)||n===-1n&&(b&64)):n===0n
 out.push(last?b:b|128);if(last)return out}while(true)}
 const code=[],op={'+':124,'-':125,'*':126,'/':127,'%':129}
 function expr(level=1,depth=0){
  if(depth>40)throw Error('Слишком много вложенных операций')
  let v=t[pos++]
  if(v==='('){expr(1,depth+1);need(')')}
  else if(v==='x')code.push(32,0)
  else if(v==='-'){code.push(66,0);expr(3,depth+1);code.push(125)}
  else if(/^\d+$/.test(v)&&BigInt(v)<2n**63n)code.push(66,...leb(BigInt(v),true))
  else throw Error('Ожидается x, число или скобка')
  while(Object.hasOwn(op,t[pos])){
   let z=t[pos],p=z==='+'||z==='-'?1:2;if(p<level)break
   pos++;expr(p+1,depth+1);code.push(op[z])
  }
 }
 expr();if(pos!==t.length)throw Error('Лишний символ '+t[pos])
 const bytes=b=>[...leb(BigInt(b.length)),...b]
 const module=new Uint8Array([0,97,115,109,1,0,0,0,1,6,1,96,1,126,1,126,3,2,1,0,7,5,1,1,102,0,0,10,...bytes([1,...bytes([0,...code,11])])])
 return new WebAssembly.Instance(new WebAssembly.Module(module)).exports.f
}
function evaluate140(){
 const out=document.getElementById('answer140')
 try{const fn=compile140(document.getElementById('kxcode').value),x=BigInt(document.getElementById('kxarg').value)
 if(BigInt.asIntN(64,x)!==x)throw Error('Нужно целое число i64')
 out.textContent='compute('+x+') = '+fn(x)}catch(e){out.textContent=e.message}
}
document.getElementById('run140').onsubmit=e=>{e.preventDefault();evaluate140()}
evaluate140()

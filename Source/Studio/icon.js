const ico=require('fs').readFileSync('editor/klyx.ico');
let b=Buffer.alloc(65536),p=0;
function w(x){b.writeUInt16LE(x,p);p+=2}
function d(x){b.writeUInt32LE(x>>>0,p);p+=4}
function dir(n){p+=14;w(n)}
function entry(id,to,sub=true){d(id);d(to+(sub?0x80000000:0))}
dir(2);entry(3,32);entry(14,80);
for(let n of [128,144]){dir(1);entry(1,p+8);dir(1);entry(0,n,false)}
let png=ico.subarray(ico.readUInt32LE(18));
console.log('.section .rsrc,"dr"\n.byte '+[...b.subarray(0,p)].join(',')+'\n.rva icon_data\n.long '+png.length+',0,0\n.rva icon_group\n.long 20,0,0\nicon_group:\n.byte '+[...ico.subarray(0,18),1,0].join(',')+'\nicon_data:\n.incbin "editor/klyx.ico",22,'+png.length+'\n.zero '+(65536-png.length))

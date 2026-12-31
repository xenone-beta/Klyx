#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"/..
mkdir -p out
gcc tools/asm.c -lLLVM-${LLVM_VERSION:-17} -o out/asm
gcc -S runtime/app.c -o out/k.s -std=gnu11 -O2 -Wall -Wno-misleading-indentation -DKWIN -fshort-wchar -fno-stack-protector -fstack-clash-protection -fno-asynchronous-unwind-tables -mabi=ms -maccumulate-outgoing-args -mno-red-zone -fpie -fno-builtin -fno-reorder-functions -fno-reorder-blocks-and-partition -fno-jump-tables -fno-ident -Werror=implicit-function-declaration
sed -E '/^\s*\.(type|size|file|ident|local|hidden|section[[:space:]]+\.note)/d; s/\.section[[:space:]]+\.rodata.*/.section .rdata,"dr"/;s/@PLT//g' out/k.s | awk -f tools/coff.awk | out/asm out/k.obj
libs=()
while read -r lib names; do
 { echo LIBRARY "$lib.dll"; echo EXPORTS; for f in $names;do echo "$f";done; } > out/$lib.def
 { echo '.text';for f in $names;do echo ".globl $f";echo "$f: ret";done; } | out/asm out/stub.obj
 ld -mi386pep --dll -o out/stub.tmp --out-implib out/$lib.lib out/stub.obj out/$lib.def
 libs+=(out/$lib.lib)
done < tools/imports
ld -mi386pep -s --subsystem console -e start -o out/app-win out/k.obj "${libs[@]}"
gcc -s -O2 -maccumulate-outgoing-args runtime/app.c -l:libcurl.so.4 -lm -o out/app-linux
node - <<'JS'
const fs=require('fs')
let h=''
for(let n of ['win','linux']){
 let b=fs.readFileSync('out/app-'+n),i=b.indexOf('KLYX127NATIVE')-3
 if(i<0||b[i]!=49||i+262144>b.length)throw Error('entry')
 h+='static const unsigned char image_'+n+'[]={'+b.slice(0,i).join(',')+', [ '+(i+262144)+' ]='+b.slice(i+262144).join(',')+'};\n#define start_'+n+' '+i+'\n'
}
fs.writeFileSync('src/templates127.h',h)
JS

#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"/..
mkdir -p out
gcc tools/asm.c -lLLVM-${LLVM_VERSION:-17} -o out/asm
gcc -S src/main.c -o out/k.s -std=gnu11 -O2 -Wall -Wno-misleading-indentation -DKWIN -fshort-wchar -fno-stack-protector -fstack-clash-protection -fno-asynchronous-unwind-tables -mabi=ms -maccumulate-outgoing-args -mno-red-zone -fpie -fno-builtin -fno-reorder-functions -fno-reorder-blocks-and-partition -fno-jump-tables -fno-ident -Werror=implicit-function-declaration
sed -E '/^\s*\.(type|size|file|ident|local|hidden|section[[:space:]]+\.note)/d; s/\.section[[:space:]]+\.rodata.*/.section .rdata,"dr"/;s/@PLT//g' out/k.s | awk -f tools/coff.awk | out/asm out/k.obj
libs=()
while read -r lib names; do
 { echo LIBRARY "$lib.dll"; echo EXPORTS; for f in $names;do echo "$f";done; } > out/$lib.def
 { echo '.text';for f in $names;do echo ".globl $f";echo "$f: ret";done; } | out/asm out/stub.obj
 ld -mi386pep --dll -o out/stub.tmp --out-implib out/$lib.lib out/stub.obj out/$lib.def
 libs+=(out/$lib.lib)
done < tools/imports
node tools/icon.js | out/asm out/icon.obj
ld -mi386pep --stack 33554432,131072 -s --subsystem console -e start -o out/klyx.exe out/k.obj out/icon.obj "${libs[@]}"
printf 'LIBRARY KlyxRuntime.dll\nEXPORTS\nKlyxCall\n' >out/exports.def
ld -mi386pep --dll -s --subsystem windows -e KlyxEntry -o out/KlyxRuntime.dll out/k.obj out/icon.obj out/exports.def "${libs[@]}"
bash tools/audit.sh out/klyx.exe out/KlyxRuntime.dll

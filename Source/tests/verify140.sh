#!/bin/bash
set -eu
kx="$PWD/out/klyx"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for mode in "" --self; do
 for test in types14 parallel14 async14 io14;do
  "$kx" run tests/$test.kx --typed $mode
  "$kx" build tests/$test.kx --release --typed $mode -o "$d/$test-$mode"
  "$d/$test-$mode"
 done
 for s in 'let xs:[int] = [1,"oops"]' 'let xs:[int]=[1] xs.add(false)' 'fn id<T>(x:[T])->T =>x[0] let bad:str=id([2])' 'fn score(x:int)->int => x print(score(x="x"))' 'fn value()->int => "text"' 'var v=0 for i in 0..3 {v="bad"}' 'let a:[int]=[1] a[0]=true' 'let items:[[str]]=[[1]]';do
 echo "$s" >"$d/bad.kx"
 if "$kx" check "$d/bad.kx" $mode --typed >"$d/log" 2>&1;then echo "MISSED $s";exit 1;fi
 grep 'Type mismatch' "$d/log"
 done
done
"$kx" aot tests/native14.kx -o "$d/app"
"$kx" aot tests/native14.kx -o "$d/app.exe"
result=0
"$d/app" || result=$?
test "$result" = 122
objcopy -O binary -j .text "$d/app.exe" "$d/win.bin"
python3 - "$d" <<'PY'
import sys,pathlib
d=pathlib.Path(sys.argv[1])
a=(d/'app').read_bytes()[512:]
b=(d/'win.bin').read_bytes()
assert b[9]==195 and b[:5]==a[:5] and int.from_bytes(b[5:9],"little")==1 and int.from_bytes(a[5:9],"little")==9 and b[10:]==a[18:18+len(b)-10]
PY
echo 'fn recurse(n)=>1+recurse(n) fn main()=>recurse(1)' >"$d/recur.kx"
if "$kx" aot "$d/recur.kx" -o "$d/invalid";then exit 1;fi
echo 'PASS 1.4'

#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cat >"$d/logic.kx" <<'KX'
var xs=[0,2,4]
var i=1
xs[i]=11
xs[i]*=2
let bad=-1
let ok = bad >= 0 && xs[bad] > 0
print(xs[i],ok,!ok,true || xs[bad]>0)
print("sum="+str(xs[0]+xs[1]+xs[2]))
KX
out/klyx check tests/report126.kx --strict --self
for t in tests/report126.kx "$d/logic.kx"; do
 out/klyx run "$t" >"$d/ref" 
 out/klyx aot "$t" -o "$d/app"
 out/klyx aot "$t" -o "$d/test.exe"
 timeout 5 "$d/app" >"$d/result"
 diff -u "$d/ref" "$d/result"
 objdump -p "$d/test.exe" | grep ExitProcess
 if [ -n "${PE_TEST:-}" ];then "$PE_TEST" "$d/test.exe" >"$d/pe";diff -u "$d/ref" "$d/pe";fi
 rm "$d/test.exe" "$d/app"
done
for i in -1 3 9223372036854775807;do
 for op in 'print(xs[i])' 'xs[i]=42' 'xs[i]+=1';do
 echo "let xs=[1,2,3] let i=$i $op" >"$d/b.kx"
 out/klyx aot "$d/b.kx" -o "$d/b"
 rc=0; "$d/b" >"$d/error" || rc=$?
 test "$rc" = 70
 grep -q 'out of bounds' "$d/error"
 if [ -n "${PE_TEST:-}" ];then
 out/klyx aot "$d/b.kx" -o "$d/b.exe"
 rc=0;"$PE_TEST" "$d/b.exe" >"$d/pe" || rc=$?
 test "$rc" = 70;diff -u "$d/error" "$d/pe";rm "$d/b.exe"
 fi
 rm "$d/b"
 done
done
echo PASS126

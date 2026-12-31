#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx=$PWD/out/klyx
for f in syntax features monitor contracts editor bot chat;do
 "$kx" build "tests/${f}140.kx" --native --release -o "$d/$f.exe"
 objdump -p "$d/$f.exe" > "$d/pe"
 grep -qi 'msvcrt.dll' "$d/pe"
 "$kx" build "tests/${f}140.kx" --native --release -o "$d/$f"
done
for f in syntax features monitor contracts;do "$d/$f";done
export KLYX_MIRROR=$PWD/../Registry KLYX_REGISTRY=$d/reg
cd "$d"
mkdir reg
cat >demo.kx <<'KX'
fn square(x){
    let y=x*x
    return y
}
print(square(7))
KX
printf 'p x\nbt\nc\n'|"$kx" debug demo.kx --native --break 2 >debug.log
grep -q 'x = 7' debug.log
grep -q 'square' debug.log
"$kx" profile demo.kx --native |grep 'hits '
"$kx" search unit|grep units
"$kx" fetch units@1.0.0
"$kx" vendor
"$kx" audit
echo '// edit' >>packages/units.kxl
if "$kx" audit;then exit 1;fi
for src in 'interface A {fn f()} class B implements A {}' 'fn f(a,b)=>a+b print(f(a:2,a:3))' 'let a=[1] print(a.map(x=>missing+x))';do
 echo "$src" >bad.kx
 if "$kx" check bad.kx --native;then exit 1;fi
done
for src in 'let (a,b)=[1]' 'print(checkedAdd(9223372036854775807,1))' 'print(checkedMul(9223372036854775807,2))' 'print(sql(":memory:","select ?; select 2",[1]))';do
 echo "$src" >bad.kx
 rc=0;"$kx" run bad.kx --native || rc=$?
 test "$rc" = 70
done
echo 'fn unused()=>123 print(42)' >small.kx
"$kx" build small.kx --native --release -o small
test "$(./small)" = 42

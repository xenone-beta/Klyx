#!/bin/bash
set -euo pipefail
root=$PWD
kx=$root/out/klyx
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
export KLYX_REGISTRY=$d/reg KLYX_MIRROR=$root/../Registry
mkdir "$d/reg"
for src in workers130 release130 load130 lists130 notes130 server130 heap130 strict130 form130 fold130 money130;do
 "$kx" check tests/$src.kx --native
 "$kx" build tests/$src.kx --native --target windows-x64 -o "$d/$src.exe"
 objdump -p "$d/$src.exe" >"$d/obj"
 grep -qi 'winhttp.dll' "$d/obj"
done
"$kx" run tests/release130.kx --native >"$d/ref"
grep -q 'Итого: 19' "$d/ref"
for i in 1 2 3;do
 "$kx" run --native tests/workers130.kx >"$d/events"
 grep -q '^4,9,25$' "$d/events"
 test "$(grep -c 'event ready' "$d/events")" = 1
done
"$kx" run --native tests/heap130.kx|grep 'heap ok'
test "$("$kx" run --native tests/strict130.kx --strict)" = 81
test "$("$kx" run --native tests/load130.kx)" = 23999785
test "$("$kx" run --native tests/load130.kx --no-jit)" = 23999785
test "$("$kx" run --native tests/lists130.kx)" = 479604
test "$("$kx" run --native tests/fold130.kx)" = 42
"$kx" ir tests/fold130.kx --release >"$d/ir";grep 'NUM .* 42$' "$d/ir"
cd "$d"
"$kx" new Demo --native
cd Demo
"$kx" check --strict
"$kx" test
"$kx" build
"$kx" build
test "$(./build/Demo)" = 'Klyx 42'
"$kx" clean
test ! -e build/Demo
echo keep > build/Demo
if "$kx" build;then exit 1;fi
grep -qx keep build/Demo
"$kx" fetch units@1.0.0
"$kx" vendor
rm packages/units.kxl
export KLYX_REGISTRY=$d/empty
mkdir "$d/empty"
"$kx" restore --offline
cmp packages/units.kxl "$KLYX_MIRROR/units/1.0.0.kxl"
echo 'import units print(secondsToMs(5))' >main.kx
test "$("$kx" run main.kx)" = 5000
echo '// safe' >>packages/units.kxl
if "$kx" restore --offline;then exit 1;fi
grep -q '// safe' packages/units.kxl
for bad in 'let k:int=await delay(1)' 'let x=await 123' 'let t=delay("1")' 'async fn f()->int {return true}' 'let x=prompt(3,4,5)';do
 echo "$bad">bad.kx
 if "$kx" check bad.kx --strict;then echo "MISSED $bad";exit 1;fi
done
for bad in 'print([1][2])' 'let x=freeze([1]) x[0]=2' 'let x=[1] x.add(x) print(json(x))' 'print(parseJson("[1,]"))' 'print(1/0)' 'fn f(x)=>f(x+1) print(f(0))';do
 echo "$bad">bad.kx
 rc=0;"$kx" run bad.kx || rc=$?
 if [ "$rc" != 70 ];then echo "BAD STATUS $rc $bad";exit 1;fi
done
echo 'fn square(n){
 let x=n*n
 return x
}
print(square(5))' >debug.kx
printf 'bt\np n\nc\np x\nc\n'|"$kx" debug debug.kx --vm --break 2 --break 3 >debug.txt
grep '#0 square' debug.txt
grep 'x = 25' debug.txt
cd "$root"
echo 'fn main()->int {return 23}' > "$d/status.kx"
"$kx" build --native "$d/status.kx" -o "$d/status"
rc=0
"$d/status" || rc=$?
test "$rc" = 23
"$kx" run --native tests/money130.kx | grep 'Кликс 10 5'

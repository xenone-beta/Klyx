#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx=out/klyx
"$kx" run --vm tests/freezeGraph150.kx
"$kx" run --vm --strict tests/collections150.kx
"$kx" compile --vm --strict tests/collections150.kx -o "$d/verified.kxb"
"$kx" run "$d/verified.kxb" | grep 'Strict collections OK'
bad(){
 printf '%s\n' "$1" >"$d/bad.kx"
 if "$kx" check --vm --strict "$d/bad.kx" >"$d/log" 2>&1;then
  echo "unexpected success: $1";exit 1
 fi
 grep -F "$2" "$d/log" || { cat "$d/log";exit 1; }
}
bad 'let score=1 score+=1' 'immutable binding score'
bad 'let x=1 if true {var x=2 x+=1} x=4' 'immutable binding x'
bad 'for i in 0..4 {i+=1}' 'immutable binding i'
bad 'let xs:[int]=[] xs.add("x")' 'expected int, got str'
bad 'let xs:[[int]]=[[],["bad"]]' 'expected int, got str'
bad 'let xs:[int]=[] xs.pop(1)' 'takes no arguments'
bad 'let xs:[int]=[] xs.push()' 'expects one value'
bad 'let xs:[int]=[] xs.length=9' 'read-only'
bad 'let xs=[]' 'ambiguous type'
bad 'fn f()->int=>1 fn f()->int=>2' 'duplicate binding'
bad 'fn empty()->[int] {return ["x"]}' 'expected int, got str'
bad 'var xs:[int]=[] xs=["x"]' 'expected int, got str'
printf 'let score=1\nscore=2\n' >"$d/immutable.kx"
if [[ $(uname -m) == x86_64 ]];then
 "$kx" run --native --strict tests/collections150.kx
 "$kx" run --native tests/freezeGraph150.kx
 if "$kx" check --native --strict "$d/immutable.kx" >"$d/log" 2>&1;then exit 1;fi
 grep -F 'immutable binding score' "$d/log"
fi
# The ARM64 integer backend validates bindings independently on either host.
if "$kx" build --native --target linux-arm64 "$d/immutable.kx" -o "$d/bad.elf" >"$d/log" 2>&1;then exit 1;fi
grep -F 'expected mutable variable' "$d/log"
test ! -e "$d/bad.elf"

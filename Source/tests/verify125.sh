#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for i in console125 flow125;do
 out/klyx run tests/$i.kx >"$d/ref"
 out/klyx aot tests/$i.kx -o "$d/$i"
 out/klyx aot tests/$i.kx -o "$d/$i.exe"
 timeout 5 "$d/$i" >"$d/native"
 diff -u "$d/ref" "$d/native"
 objdump -p "$d/$i.exe" |grep WriteFile
 if [ -n "${PE_TEST:-}" ];then
 timeout 5 "$PE_TEST" "$d/$i.exe" >"$d/pe"
 diff -u "$d/ref" "$d/pe"
 fi
done

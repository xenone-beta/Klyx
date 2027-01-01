#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
out/klyx build --vm compiler/kxc.kx -o "$d/kxc"
"$d/kxc" compiler/kxc.kx "$d/stage.kxb"
cmp out/stage3.kxb "$d/stage.kxb"
"$d/kxc" tests/arm150.kx "$d/app.arm64.elf"
out/klyx build --native --target linux-arm64 tests/arm150.kx -o "$d/ref"
cmp "$d/app.arm64.elf" "$d/ref"
cp "$d/kxc" out/kxc

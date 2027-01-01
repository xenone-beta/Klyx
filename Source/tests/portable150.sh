#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/sdk" "$d/vsix"
cp -R editor "$d/vsix/extension"
cp out/klyx.exe "$d/vsix/extension/"
cp DEVELOPMENT-150.md "$d/vsix/extension/README.md"
printf '%s\n' '<!doctype html><meta charset="utf-8"><title>Klyx</title><a href="https://xenone-beta.github.io/Klyx/start.html">Klyx 1.4.0 · Документация</a><p>Новое в 1.5.0-dev описано в DEVELOPMENT-150.md в комплекте поставки.</p>' >"$d/vsix/extension/Guide.html"
cp tools/extension.vsixmanifest "$d/vsix/"
python3 - "$d/vsix" <<'PY'
from pathlib import Path
import sys
types=dict(json='application/json',exe='application/octet-stream',js='application/javascript',svg='image/svg+xml',png='image/png',ico='image/x-icon',md='text/markdown',html='text/html',vsixmanifest='text/xml')
(Path(sys.argv[1])/'[Content_Types].xml').write_text('<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'+''.join(f'<Default Extension="{k}" ContentType="{v}"/>' for k,v in types.items())+'</Types>')
PY
(cd "$d/vsix"; zip -qr "$d/sdk/Klyx-1.5.0-dev.vsix" .)
cp out/klyx.exe ../LICENSE compiler/kxc.kx DEVELOPMENT-150.md tests/{collections150,strictTasks150,safety150,arm150}.kx "$d/sdk/"
out/klyx build --vm --target windows-x64 compiler/kxc.kx -o "$d/sdk/kxc.exe"
(cd "$d/sdk"; sha256sum *.exe *.vsix >SHA256SUMS)
mkdir -p out/windows150
cp "$d/sdk/"* out/windows150/

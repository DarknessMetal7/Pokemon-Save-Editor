#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/).
# Uso: sh tools/check_sintaxe.sh
# savefile.c e pksmcore_wrap.cpp NAO entram aqui: precisam dos
# headers do PKSM-Core (pasta core/, baixada so no build do
# Actions). O build real e o GitHub Actions (ver build.yml).
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
# audio.c usa NDSP + threads (stubs em tools/stubs/3ds/ndsp/
# e tools/stubs/3ds.h); listas_full.c e gerado por
# tools/gerar_listas_full.py (ver o relatorio em tools/).
for f in source/main.c source/sprite.c source/lodepng.c source/database.c source/listas.c source/listas_full.c source/audio.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -Wextra -I tools/stubs -I source -I include "$f"
done
echo "== sprites (indice <-> especie) =="
python3 tools/check_sprites.py
echo "OK"

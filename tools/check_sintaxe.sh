#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/).
# Uso: sh tools/check_sintaxe.sh
# pksmcore_wrap.cpp NAO entra aqui: precisa dos headers do
# PKSM-Core (pasta core/, baixada so no build do Actions).
# savefile.c entra (auditoria 2026-12-20: passava e nao era
# conferido). O build real e o GitHub Actions (ver build.yml).
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
# audio.c usa NDSP + threads (stubs em tools/stubs/3ds/ndsp/
# e tools/stubs/3ds.h); listas_full.c e gerado por
# tools/gerar_listas_full.py (ver o relatorio em tools/).
for f in source/main.c source/builds_db.c source/sprite.c source/lodepng.c source/database.c source/listas.c source/listas_full.c source/audio.c source/savefile.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -Wextra -I tools/stubs -I source -I include "$f"
done
echo "== base 3+3 (builds.bin) =="
gcc -std=gnu11 -Wall -Wextra -I tools/stubs -I source tools/test_builds_db.c source/builds_db.c -o /tmp/test_builds_db
/tmp/test_builds_db romfs/builds/builds.bin
echo "== sprites (indice <-> especie) =="
python3 tools/check_sprites.py
echo "== sprites de formas (mapa <-> arquivos <-> zip) =="
python3 tools/check_formas_sprites.py
echo "== regressoes (grade / escrita do save) =="
python3 - <<'PYEOF'
main = open("source/main.c").read()
# Grade: testar pelo indice, nunca pela posicao com count velho.
assert "entradaInjetavelIdx(i)" in main
assert "!entradaInjetavel(n)" not in main
save = open("source/savefile.c").read()
# Escrita via tmp+rename e backup verificado (igual ao Cloner).
assert 'snprintf(tmp, sizeof(tmp), "%s.tmp", path)' in save
assert "rename(tmp, path)" in save
assert "ferror(in)" in save
assert save.count("rename(tmp,") == 2  # escrita do save + copia backup/restore
print("OK: grade sem truncar, escrita tmp+rename, backup verificado")
PYEOF
echo "OK"

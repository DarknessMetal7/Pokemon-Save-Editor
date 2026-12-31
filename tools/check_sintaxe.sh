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
for f in source/main.c source/builds_db.c source/sprite.c source/lodepng.c source/database.c source/listas.c source/listas_full.c source/audio.c source/logo_som.c source/savefile.c; do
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
# Saida sem crash (2026-12-22): GPU sincronizada antes de apagar
# textura, textBuf antes do romfsExit, romfs so se montou,
# targets apagados antes do C3D_Fini; thread de audio sem
# liberar recurso se o join falhar.
saida = main[main.rindex("C3D_FrameSync();"):]
assert saida.index("C3D_FrameSync();") < saida.index("sprite_liberar(&curSprite);")
assert saida.index("C2D_TextBufDelete(textBuf)") < saida.index("romfsExit();")
assert "if (romfsOk) romfsExit();" in saida
assert saida.index("C3D_RenderTargetDelete(topTarget)") < saida.index("C3D_Fini();")
audio = open("source/audio.c").read()
assert "if (threadJoin(g_thread" in audio and "!= 0)" in audio
assert audio.count("ndspChnSetPaused(AUDIO_CHN, true);") == 2
print("OK: grade sem truncar, escrita tmp+rename, backup verificado")
print("OK: saida sincronizada/ordenada, thread de audio sem use-after-free")
# Logo Team Darkness Metal (2026-12-29): romfs 400x240 pelo loader
# existente, apos romfsInit e antes de audio/scanSaves/UI, nao pulavel,
# HOME limpo, textura liberada apos FrameSync; versao consistente.
import struct
cab = open("romfs/logo_team.png", "rb").read(24)
assert cab[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", cab[16:24]) == (400, 240)
sprite_c = open("source/sprite.c").read()
assert "int sprite_carregar_caminho(const char *path, Sprite *sp)" in sprite_c
assert "return tentar_carregar(path, sp, 0);" in sprite_c
assert "sprite_carregar_caminho" in open("source/sprite.h").read()
splash = main[main.index("static int mostrarLogoTeam"):main.index("/* ---------- LOOP PRINCIPAL")]
assert 'sprite_carregar_caminho("romfs:/logo_team.png", &logo)' in splash
assert "aptMainLoop()" in splash and "hidKeysDown()" in splash
assert splash.index("C3D_FrameSync();") < splash.rindex("sprite_liberar(&logo);")
assert "LOGO_TEAM_QUADROS 144" in main
corpo = main[main.index("int main("):]
assert corpo.index("romfsInit()") < corpo.index("mostrarLogoTeam()") < corpo.index("audio_init();")
assert corpo.index("mostrarLogoTeam()") < corpo.index("scanSaves();")
assert "if (!mostrarLogoTeam()) goto saida;" in corpo
assert '#define APP_VERSAO "2.1.0"' in main
assert "v2.1.0" in open("Makefile").read()
assert "-major 2 -minor 1 -micro 0" in open(".github/workflows/build.yml").read()
assert "Versão 2.1.0" in open("README.md").read()
print("OK: logo romfs/144 quadros/nao pulavel/HOME, loader reaproveitado, versao 2.1.0")
PYEOF
# Som oficial da logo (riff aprovado 2026-12-29): embutido
# 22050 Hz, toca na logo, para antes da BGM, falha silenciosa.
python3 -c "
main=open('source/main.c').read(); som=open('source/logo_som.c').read(); dados=open('source/logo_som_data.h').read()
assert 'logo_som_tocar();' in main and 'logo_som_parar();' in main
assert main.index('logo_som_tocar();') < main.index('logo_som_parar();')
assert 'LOGO_SOM_VOLUME 0.55f' in som and 'ndspExit();' in som
assert 'dspfirm.cdc' in som and '22050 Hz' in dados
efeito=open('source/logo_efeito.h').read()
assert 'logo_efeito_escala' in main and 'logo_efeito_alfa' in main and 'logo_efeito_brilho' in main
assert '0.958f' in efeito and 'escala > 1.0f ? 1.0f' in efeito
print('  ok som/efeito da logo: riff, fade/zoom/brilho, parar antes da BGM')
"
echo "OK"

# Intro desenvolvedora (2026-12-30): etapa "Team Darkness Metal
# Apresenta" (90 quadros) antes da logo com riff; intro inteira
# NAO pulavel (botao/toque consumido), HOME via aptMainLoop.
python3 -c "
main=open('source/main.c').read(); efeito=open('source/logo_efeito.h').read()
assert 'LOGO_APRESENTA_QUADROS 90' in efeito and 'logo_apresenta_alfa' in main
assert main.index('\"Apresenta\"') < main.index('logo_som_tocar();')
assert 'hidKeysDown() != 0) break' not in main and 'para pular' not in main
print('  ok intro: Apresenta 90q + logo 144q nao pulavel, riff depois do texto')
"

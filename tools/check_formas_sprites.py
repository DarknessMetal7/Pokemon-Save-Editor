#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Verifica os sprites de formas embutidos do Pokemon Save Editor V2.

1. romfs/sprites/formas/ tem 289 PNGs 96x96 (de 297 formas; faltam
   so os indices 284-291, montarias/modos de Koraidon/Miraidon).
2. tools/sprites.zip contem os 1.025 base + os 289 de formas
   (e o que o build.yml extrai para o romfs).
3. source/formas_sprites.h tem 289 entradas (uma por forma do
   Editor), indices em -1..296, todo indice >= 0 tem arquivo, e
   250 formas usam sprite proprio / 39 usam o da especie base.
4. A tela usa o sprite da forma (grade + grande) com fallback para
   a base e o aviso "(sprite da especie base)" so no fallback;
   nenhum texto de selo na tela; contorno vermelho intacto.
5. O build.yml conta sprites com *.png (a pasta formas/ nao pode
   quebrar a contagem) e confere os 289 de formas.

Uso: python3 tools/check_formas_sprites.py
"""
import os
import re
import struct
import sys
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def ler(rel):
    with open(os.path.join(RAIZ, rel), "r", encoding="utf-8") as fh:
        return fh.read()


def falhar(msg):
    print("FALHOU: %s" % msg)
    sys.exit(1)


def main():
    # 1. Arquivos embutidos.
    pasta = os.path.join(RAIZ, "romfs", "sprites", "formas")
    arquivos = sorted(os.listdir(pasta)) if os.path.isdir(pasta) else []
    indices = []
    for nome in arquivos:
        m = re.fullmatch(r"(\d{3})\.png", nome)
        if not m:
            falhar("arquivo inesperado em romfs/sprites/formas/: %s" % nome)
        indices.append(int(m.group(1)))
        with open(os.path.join(pasta, nome), "rb") as fh:
            cab = fh.read(24)
        if cab[:8] != b"\x89PNG\r\n\x1a\n":
            falhar("%s nao e PNG" % nome)
        w, h = struct.unpack(">II", cab[16:24])
        if (w, h) != (96, 96):
            falhar("%s e %dx%d, esperado 96x96" % (nome, w, h))
    if len(indices) != 289:
        falhar("esperava 289 sprites de formas, achei %d" % len(indices))
    faltantes = [i for i in range(297) if i not in indices]
    if faltantes != list(range(284, 292)):
        falhar("faltantes deveriam ser 284-291, sao %s" % faltantes)
    print("OK: 289 PNGs 96x96 em romfs/sprites/formas/ "
          "(faltam so 284-291, Koraidon/Miraidon)")

    # 2. Zip que o CI extrai.
    with zipfile.ZipFile(os.path.join(RAIZ, "tools", "sprites.zip")) as z:
        nomes = z.namelist()
        if z.testzip() is not None:
            falhar("tools/sprites.zip corrompido")
    base = [n for n in nomes if re.fullmatch(r"sprites/\d{4}\.png", n)]
    formas = [n for n in nomes
              if re.fullmatch(r"sprites/formas/\d{3}\.png", n)]
    if len(base) != 1025 or len(formas) != 289:
        falhar("sprites.zip: %d base + %d formas (esperado 1025 + 289)"
               % (len(base), len(formas)))
    if sorted(formas) != ["sprites/formas/%03d.png" % i for i in indices]:
        falhar("sprites.zip diverge de romfs/sprites/formas/")
    print("OK: tools/sprites.zip com 1025 base + 289 formas")

    # 3. Mapa Editor -> indice global.
    mapa = ler("source/formas_sprites.h")
    entradas = [int(v) for v in re.findall(r"^\s*(-?\d+), /\*", mapa, re.M)]
    if len(entradas) != 289:
        falhar("formas_sprites.h: %d entradas, esperado 289"
               % len(entradas))
    if any(v < -1 or v > 296 for v in entradas):
        falhar("formas_sprites.h com indice fora de -1..296")
    sem_arquivo = [v for v in entradas if v >= 0 and v not in indices]
    if sem_arquivo:
        falhar("mapa aponta para sprite ausente: %s" % sem_arquivo)
    com_sprite = sum(1 for v in entradas if v >= 0)
    if com_sprite != 250:
        falhar("esperava 250 formas com sprite proprio, achei %d"
               % com_sprite)
    # Casos que nao podem regredir (nome/ordem diferem da Pokedex).
    esperado = {1: 3,    # Mega Charizard X -> Charizard Mega X
                91: 10,  # Alolan (Rattata) -> Rattata de Alola
                206: 131,  # Wash Rotom (unica clonavel)
                245: 244,  # Gulping (Arrokuda)
                246: 243}  # Gorging (Pikachu)
    for pos, idx in esperado.items():
        if entradas[pos] != idx:
            falhar("mapa[%d] = %d, esperado %d" % (pos, entradas[pos], idx))
    print("OK: mapa com 289 entradas, 250 com sprite da forma, "
          "39 com o da especie base")

    # 4. Tela: forma na grade e no grande, fallback com aviso.
    main_c = ler("source/main.c")
    sprite_c = ler("source/sprite.c")
    for trecho in ("sprite_carregar_forma(formaGlobal, &curSprite)",
                   "sprite_carregar_forma_reduzido(formaGlobal,",
                   "listEntryFormaSprite(listSel)",
                   "curSpriteEhBase"):
        if trecho not in main_c:
            falhar("main.c sem %s" % trecho)
    if len(re.findall(r"drawTextCentro\([^)]*sprite da especie base",
                      main_c)) != 2:
        falhar("aviso de sprite da base deveria estar na grade e na pagina")
    if "listFormas && curSpriteEhBase" not in main_c:
        falhar("aviso da grade nao esta condicionado ao fallback")
    for trecho in ('"/formas/%03d.png"', "__builtin_bswap32"):
        if trecho not in sprite_c:
            falhar("sprite.c sem %s" % trecho)
    # Nenhum selo na tela: strings desenhadas nao podem ter o rotulo.
    for m in re.finditer(r'"([^"]*)"', main_c):
        if "vitrine" in m.group(1).lower():
            falhar("texto de selo na tela: %r" % m.group(1))
    if "drawAuraVermelha" not in main_c:
        falhar("contorno vermelho sumiu")
    print("OK: grade e sprite grande usam a forma; fallback avisa; "
          "sem selo na tela; contorno vermelho intacto")

    # 5. build.yml nao quebra com a pasta formas/.
    yml = ler(".github/workflows/build.yml")
    if 'ls romfs/sprites/*.png' not in yml:
        falhar("build.yml nao conta sprites com *.png")
    if 'ls romfs/sprites | wc -l' in yml:
        falhar("build.yml ainda conta a pasta formas/ como sprite")
    if "romfs/sprites/formas/*.png" not in yml or "-eq 289" not in yml:
        falhar("build.yml nao confere os 289 sprites de formas")
    print("OK: build.yml conta *.png e confere 1025 + 289")

    print("Tudo certo.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

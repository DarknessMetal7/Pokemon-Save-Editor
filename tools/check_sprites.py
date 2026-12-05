#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Verifica o mapeamento sprite <-> espécie do Pokemon Save Editor V2.

1. Toda espécie das listas (source/listas.c) está em 1..721
   (MAX_POKEMON de database.h) e tem arquivo %04d.png definido.
2. O --dex auto do tools/download_sprites.py baixa exatamente as
   espécies únicas das listas (nem mais, nem menos).
3. O carregador (source/sprite.c) usa o mesmo caminho/padrão
   (%04d.png em sdmc:/3ds/PokemonSaveEditor/sprites) e o main.c
   mostra o sprite da build selecionada, do clone e do time.
4. A lógica de clone/backup/checksum não mudou: as ações de edição
   ainda fazem .bak antes, verificam relendo do disco e restauram
   o .bak se a verificação falhar.

Uso: python3 tools/check_sprites.py
"""
import os
import re
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def ler(rel):
    with open(os.path.join(RAIZ, rel), "r", encoding="utf-8") as fh:
        return fh.read()


def falhar(msg):
    print("FALHOU: %s" % msg)
    sys.exit(1)


def main():
    listas = ler("source/listas.c")
    main_c = ler("source/main.c")
    sprite_c = ler("source/sprite.c")

    # 1. Espécies das listas.
    entradas = re.findall(r"^\s*\{(\d+),", listas, re.M)
    if len(entradas) != 60:
        falhar("esperava 60 builds em listas.c, achei %d" % len(entradas))
    especies = sorted(set(int(e) for e in entradas))
    fora = [e for e in especies if e < 1 or e > 721]
    if fora:
        falhar("especies fora de 1..721: %s" % fora)
    print("OK: 60 builds, %d especies unicas, todas em 1..721" % len(especies))

    # 2. O --dex auto do script de download baixa as mesmas espécies.
    sys.path.insert(0, os.path.join(RAIZ, "tools"))
    import download_sprites
    auto = download_sprites.dex_da_lista()
    if auto != especies:
        falhar("--dex auto (%d) != especies das listas (%d)" % (len(auto), len(especies)))
    print("OK: --dex auto baixa exatamente as %d especies das listas" % len(auto))
    for dex in especies:
        nome = "%04d.png" % dex
        assert len(nome) == 8, nome
    print("OK: nome de arquivo %%04d.png valido para todas (%s ... %s)"
          % ("%04d.png" % especies[0], "%04d.png" % especies[-1]))

    # 3. Carregador e telas.
    if 'SPRITE_DIR "sdmc:/3ds/PokemonSaveEditor/sprites"' not in sprite_c:
        falhar("sprite.c nao usa sdmc:/3ds/PokemonSaveEditor/sprites")
    if '"/%04d.png"' not in sprite_c:
        falhar("sprite.c nao usa o padrao %%04d.png")
    if "spriteDexAtual" not in main_c or "ensureSprite" not in main_c:
        falhar("main.c sem spriteDexAtual/ensureSprite")
    for tela in ("SCR_LIST", "SCR_BUILD", "SCR_CLONE_DEST", "SCR_CLONE_SLOT"):
        if tela not in main_c:
            falhar("main.c sem %s" % tela)
    if "curParty[partySel].species" not in main_c:
        falhar("tela do time nao usa a especie do slot selecionado")
    if "drawSpriteOuPlaceholder" not in main_c:
        falhar("main.c sem drawSpriteOuPlaceholder (placeholder)")
    # No máximo 1 textura viva: só um Sprite no main.c (o cache atual).
    if len(re.findall(r"static Sprite \w+;", main_c)) != 1:
        falhar("main.c deveria ter exatamente 1 Sprite (cache atual)")
    print("OK: sprite.c usa o padrao %%04d.png; telas lista/detalhes/clone/time mostram o sprite")

    # 4. Lógica de clone/backup/checksum intacta.
    for funcao in ("doMoneyMax", "doLevel100", "doToggleShiny", "doClone"):
        if ("static int %s" % funcao) not in main_c:
            falhar("funcao %s sumiu do main.c" % funcao)
    if main_c.count("if (!savefile_backup(curPath))") != 4:
        falhar("esperava 4 backups antes de editar (dinheiro/nivel/shiny/clone)")
    if "Verificacao falhou. Backup restaurado." not in main_c:
        falhar("verificacao pos-edicao sumiu do main.c")
    if "savefile_clone_build(b," not in main_c:
        falhar("chamada de clone sumiu do main.c")
    # Trava de clone por conteudo (desde a expansao Gen 1-7): o clone
    # so acontece com save reconhecido pelo core (geracao 1-7) e com
    # o gate do shim aprovando o build. O bloqueio antigo por falta
    # de Title ID na pasta foi removido de proposito (injects Gen 3
    # e hacks com formato original passam quando o core valida o save
    # ao abrir); a seguranca agora esta no reconhecimento do core +
    # no gate, nao no nome da pasta.
    if "savefile_generation() < 1 || savefile_generation() > 7" not in main_c:
        falhar("trava de clone sem save reconhecido sumiu do main.c")
    if "pksmcore_gate_build(" not in main_c:
        falhar("gate de vitrine do shim sumiu do doClone")
    if "savefile_read_box(curBuf, curGame, box, bslot, &chk)" not in main_c:
        falhar("verificacao do clone na caixa sumiu do main.c")
    print("OK: backup antes de editar (4x), verificacao depois e restore do .bak intactos")

    print("Tudo certo.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera source/formas_sprites.h: mapa das formas do Editor -> sprite.

O Editor tem 289 entradas em FORMAS_FULL (source/listas_full.c), mas
elas NAO sao as 297 formas da Pokedex (POKE_FORMAS, em
../pokedex-3ds-edition/source/formas.c): ordem e nomes diferem
(ex.: Editor "Mega Charizard X" = Pokedex "Charizard Mega X";
Editor "Alolan" do dex 19 = Pokedex "Rattata de Alola"), e o Editor
tem entradas agregadas ("Nucleo (7 cores)", "Letras (A-Z; !; ?)")
que a Pokedex nao tem como entrada unica. Copiar os PNGs por indice
direto poria o sprite errado na maioria das formas.

Por isso os PNGs embutidos mantem o indice GLOBAL da Pokedex
(romfs/sprites/formas/%%03d.png, 289 arquivos de 297; faltam os 8
indices 284-291, montarias/modos de Koraidon/Miraidon, sem sprite
na fonte) e este mapa traduz: FORMAS_SPRITE_IDX[i] = indice do
sprite da forma i do Editor, ou -1 quando nao ha sprite daquela
forma (o app cai para o sprite da especie base e avisa na tela).

Uso: python3 tools/gerar_mapa_formas_sprites.py
     [--pokedex ../pokedex-3ds-edition/source/formas.c]
"""
import argparse
import os
import re
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Entradas do Editor sem forma equivalente na Pokedex (sprite da
# base): evolucoes novas de Hisui e Paradoxos sao especies proprias
# (o sprite base JA e o certo), e as agregadas sem representante
# unico ficam com a base (ex.: Unown letras, Vivillon padroes).
# Agregadas COM representante claro usam um sprite da forma:
# Castform Sunny (primeira citada), Minior nucleo vermelho,
# Squawkabilly plumagem amarela.
MANUAL = {
    # (dex, nome no Editor) -> nome na Pokedex
    (479, "Heat Rotom"): "Rotom (Forma Calor)",
    (479, "Wash Rotom"): "Rotom (Forma Lavagem)",
    (479, "Frost Rotom"): "Rotom (Forma Gelo)",
    (479, "Fan Rotom"): "Rotom (Forma Ventilador)",
    (479, "Mow Rotom"): "Rotom (Forma Corte)",
    (386, "Attack Forme"): "Deoxys (Forma Ataque)",
    (386, "Defense Forme"): "Deoxys (Forma Defesa)",
    (386, "Speed Forme"): "Deoxys (Forma Velocidade)",
    (413, "Sandy Cloak"): "Wormadam (Capa Areia)",
    (413, "Trash Cloak"): "Wormadam (Capa Lixo)",
    (492, "Sky Forme"): "Shaymin (Forma Ceu)",
    (487, "Origin Forme"): "Giratina (Forma Origem)",
    (555, "Zen Mode"): "Darmanitan (Modo Zen)",
    (641, "Therian Forme"): "Tornadus (Forma Therian)",
    (642, "Therian Forme"): "Thundurus (Forma Therian)",
    (905, "Therian Forme"): "Enamorus (Forma Therian)",
    (646, "Black Kyurem"): "Kyurem Negro",
    (646, "White Kyurem"): "Kyurem Branco",
    (648, "Pirouette Forme"): "Meloetta (Forma Pirueta)",
    (647, "Resolute Forme"): "Keldeo (Forma Resoluta)",
    (681, "Blade Forme"): "Aegislash (Forma Lamina)",
    (710, "Small Size"): "Pumpkaboo (Small)",
    (710, "Large Size"): "Pumpkaboo (Large)",
    (710, "Super Size"): "Pumpkaboo (Super)",
    (711, "Small Size"): "Gourgeist (Small)",
    (711, "Large Size"): "Gourgeist (Large)",
    (711, "Super Size"): "Gourgeist (Super)",
    (720, "Unbound"): "Hoopa Desvinculado",
    (746, "School Forme"): "Wishiwashi (Forma Cardume)",
    (745, "Midnight Forme"): "Lycanroc (Forma Noturna)",
    (745, "Dusk Forme"): "Lycanroc (Forma Crepuscular)",
    (774, "Nucleo (7 cores)"): "Minior (Red)",
    (778, "Busted Forme"): "Mimikyu (Forma Danificada)",
    (800, "Dusk Mane"): "Necrozma (Forma Crepuscular)",
    (800, "Dawn Wings"): "Necrozma (Dawn)",
    (800, "Ultra Necrozma"): "Necrozma Ultra",
    (718, "10% Forme"): "Zygarde (10)",
    (718, "Complete Forme"): "Zygarde (Complete)",
    (658, "Ash-Greninja"): "Greninja Ash",
    (744, "Own Tempo"): "Rockruff (Ritmo Proprio)",
    (849, "Low Key Forme"): "Toxtricity (Forma Grave)",
    # Gulping = Arrokuda no bico; Gorging = Pikachu no bico.
    (845, "Gulping Forme"): "Cramorant (Forma Engolindo)",
    (845, "Gorging Forme"): "Cramorant (Forma Devorando)",
    (877, "Hangry Mode"): "Morpeko (Forma Faminta)",
    (892, "Rapid Strike Style"): "Urshifu (Golpe Rapido)",
    (888, "Crowned Sword"): "Zacian (Forma Coroada)",
    (889, "Crowned Shield"): "Zamazenta (Forma Coroada)",
    (890, "Eternamax"): "Eternatus (Forma Eternamax)",
    (898, "Ice Rider"): "Calyrex (Jinete do Gelo)",
    (898, "Shadow Rider"): "Calyrex (Jinete Sombrio)",
    (1017, "Wellspring Mask"): "Ogerpon (Mascara do Poco)",
    (1017, "Hearthflame Mask"): "Ogerpon (Mascara do Chama)",
    (1017, "Cornerstone Mask"): "Ogerpon (Mascara do Pedra)",
    (1024, "Terastal Forme"): "Terapagos (Forma Terastal)",
    (1024, "Stellar Forme"): "Terapagos (Forma Estelar)",
    (901, "Bloodmoon Forme"): "Ursaluna (Lua de Sangue)",
    (351, "Sunny/Rainy/Snowy"): "Castform (Forma Sol)",
    (550, "Blue-Striped"): "Basculin (Listra Azul)",
    (550, "White-Striped"): "Basculin (Listra Branca)",
    (902, "Female"): "Basculegion (Femea)",
    (876, "Female"): "Indeedee (Femea)",
    (925, "Family of Three"): "Maushold (Familia de Tres)",
    (931, "Plumagens (4)"): "Squawkabilly (Plumagem Amarela)",
    (964, "Hero Forme"): "Palafin (Forma Heroi)",
    (978, "Droopy Forme"): "Tatsugiri (Caida)",
    (978, "Stretchy Forme"): "Tatsugiri (Elastica)",
    (982, "Three-Segment Forme"): "Dudunsparce (Tres Segmentos)",
    (999, "Roaming Forme"): "Gimmighoul (Forma Errante)",
    (916, "Female"): "Oinkologne (Femea)",
    (875, "Noice Face"): "Eiscue (Forma Sem Gelo)",
    (555, "Galarian"): "Darmanitan (Galar Standard)",
    (128, "Paldean (Combat Breed)"): "Tauros de Paldea (Combate)",
    (128, "Paldean (Blaze Breed)"): "Tauros de Paldea (Fogo)",
    (128, "Paldean (Aqua Breed)"): "Tauros de Paldea (Agua)",
    (670, "Mega Floette (Eternal)"): "Floette Mega",
    # Gigantamax duplicado na Pokedex (Toxtricity/Urshifu): os dois
    # arquivos do Toxtricity sao identicos; no Urshifu, 261 e o
    # vermelho (Single Strike) e 262 o azul (Rapid Strike).
    (892, "Gigantamax (Single Strike)"): ("Urshifu Gigantamax", 261),
    (892, "Gigantamax (Rapid Strike)"): ("Urshifu Gigantamax", 262),
}


def ler_editor():
    with open(os.path.join(RAIZ, "source", "listas_full.c"),
              encoding="utf-8") as fh:
        texto = fh.read()
    # Nomes das especies (para montar "Mega X" -> "X Mega" etc.).
    especies = {}
    for m in re.finditer(
            r'\{(\d+),\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,\d+,'
            r'"([^"]*)",', texto):
        especies[int(m.group(1))] = m.group(2)
    sec = texto[texto.index("const FormaFull FORMAS_FULL[]"):
                texto.index("const u32 LEARN_OFFSET")]
    formas = []
    for linha in sec.splitlines():
        m = re.match(r'\s*\{(\d+),(\d+),(\d+),"([^"]*)","([^"]*)",', linha)
        if m:
            formas.append((int(m.group(1)), m.group(4)))
    return especies, formas


def ler_pokedex(caminho):
    with open(caminho, encoding="utf-8") as fh:
        texto = fh.read()
    formas = []
    for linha in texto.splitlines():
        m = re.match(r'\{(\d+),"([^"]*)"', linha)
        if m:
            formas.append((int(m.group(1)), m.group(2)))
    return formas


def mapear(dex, nome, especies, poke_por_nome):
    """Indice global do sprite na Pokedex, ou -1 (base)."""
    especie = especies.get(dex, "")
    alvo = MANUAL.get((dex, nome))
    if isinstance(alvo, tuple):
        return alvo[1], alvo[0]
    if alvo:
        return poke_por_nome.get((dex, alvo), -1), alvo
    candidatos = []
    if nome.startswith("Mega "):
        resto = nome[5:]
        # "Mega Charizard X" -> "Charizard Mega X"; "Mega Venusaur"
        # -> "Venusaur Mega"; "Mega Absol Z" -> "Absol Mega Z".
        if resto.startswith(especie + " "):
            candidatos.append(especie + " Mega " + resto[len(especie) + 1:])
        candidatos.append(resto + " Mega")
        candidatos.append(especie + " Mega")
    elif nome == "Alolan":
        candidatos.append(especie + " de Alola")
    elif nome == "Galarian":
        candidatos.append(especie + " de Galar")
    elif nome == "Hisuian":
        candidatos.append(especie + " de Hisui")
    elif nome == "Paldean":
        candidatos.append(especie + " de Paldea")
    elif nome == "Gigantamax":
        candidatos.append(especie + " Gigantamax")
    for cand in candidatos:
        if (dex, cand) in poke_por_nome:
            return poke_por_nome[(dex, cand)], cand
    return -1, ""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pokedex",
                    default=os.path.join(RAIZ, "..", "pokedex-3ds-edition",
                                         "source", "formas.c"))
    args = ap.parse_args()
    especies, formas_editor = ler_editor()
    formas_poke = ler_pokedex(args.pokedex)
    if len(formas_poke) != 297:
        print("ERRO: esperava 297 formas na Pokedex, achei %d"
              % len(formas_poke), file=sys.stderr)
        return 1
    poke_por_nome = {}
    for i, (dex, nome) in enumerate(formas_poke):
        # Duplicados (Garchomp Mega Z, Toxtricity/Urshifu Giga):
        # fica o primeiro; o MANUAL desambigua quando importa.
        poke_por_nome.setdefault((dex, nome), i)

    linhas = []
    com_sprite = 0
    sem_sprite = []
    for i, (dex, nome) in enumerate(formas_editor):
        idx, alvo = mapear(dex, nome, especies, poke_por_nome)
        if idx >= 0:
            com_sprite += 1
            linhas.append("    %4d, /* %3d dex %4d %-34s -> %s */"
                          % (idx, i, dex, '"' + nome + '"', alvo))
        else:
            sem_sprite.append((i, dex, nome))
            linhas.append("      -1, /* %3d dex %4d %-34s -> base */"
                          % (i, dex, '"' + nome + '"'))

    cab = """/* Mapa forma do Editor -> sprite da forma (GERADO — NAO EDITE
 * A MAO: rode tools/gerar_mapa_formas_sprites.py).
 *
 * FORMAS_SPRITE_IDX[i] e o indice GLOBAL da forma na Pokedex
 * (POKE_FORMAS de pokedex-3ds-edition/source/formas.c), que e o
 * nome do arquivo embutido romfs/sprites/formas/%%03d.png
 * (289 arquivos de 297 formas; faltam 284-291, montarias/modos
 * de Koraidon/Miraidon, sem sprite na fonte). As 289 entradas
 * FORMAS_FULL do Editor NAO estao na mesma ordem nem com os
 * mesmos nomes das 297 da Pokedex — este mapa e a traducao,
 * conferida entrada a entrada pelo gerador.
 *
 * -1 = sem sprite proprio da forma (entrada agregada, evolucao
 * nova ou Paradoxo, cuja especie base ja e o sprite certo, ou
 * forma que a Pokedex nao lista): o app mostra o sprite da
 * especie base e avisa "(sprite da especie base)" na tela.
 * Agregadas com representante claro (Castform, Minior,
 * Squawkabilly) apontam para um sprite da forma. */
#pragma once

#include <3ds.h>

#define FORMAS_SPRITE_COUNT %d

static const s16 FORMAS_SPRITE_IDX[FORMAS_SPRITE_COUNT] = {
%s
};
""" % (len(formas_editor), "\n".join(linhas))
    destino = os.path.join(RAIZ, "source", "formas_sprites.h")
    with open(destino, "w", encoding="utf-8") as fh:
        fh.write(cab)
    print("OK: %d formas do Editor, %d com sprite da forma, %d com base"
          % (len(formas_editor), com_sprite, len(sem_sprite)))
    for i, dex, nome in sem_sprite:
        print("  base: %3d dex %4d %s" % (i, dex, nome))
    print("escrito:", destino)
    return 0


if __name__ == "__main__":
    sys.exit(main())

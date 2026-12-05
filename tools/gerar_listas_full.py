#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera source/listas_full.c/.h do Pokemon Save Editor V2 (PKSM-Core):
TODOS os 1025 Pokemon (Gens 1-9) com builds semi-prontos para
competitivo (variacao 1 do pksmfull) + historia, formas, learnsets
Gen 1-7 para a tela de edicao e itens para a tela de edicao.

MULTI-GERACAO (2026-12-05): o editor funciona com Gen 1 (GB/GBC VC),
Gen 2 (GBC VC), Gen 3 (GBA VC), Gen 4/5 (DS) e Gen 6/7 (3DS).
Os builds em si continuam Gen 6/7 (como antes); o que e multi-
geracao sao as tabelas de legalidade (especies, learnsets, itens,
habilidades, formas) + as funcoes habilidade_legal_em_gen() e
build_legal_em_gen() em listas_full.h/.c, que a UI usa para decidir
vitrine do build editado em cada geracao.

Fontes (todas citadas; nenhuma inventada):
  - ~/workspace/pokemon-save-editor-pksmfull/data/: especies.csv
    (1025 especies, tipos, habilidades), formas.csv (290 formas),
    lista_competitiva.csv (5125 = 1025 x 5 variacoes; usa-se a
    variacao 1), lista_historia.csv (1025), itens.csv (238 itens,
    com coluna geracao = geracao de estreia), natures.csv (25),
    habilidades.csv (314, com coluna geracao = geracao de estreia,
    em algarismos romanos III-IX).
  - .../referencia/: moves.csv (golpes 1-621), habilidades_ids.csv
    (habilidade -> ID), itens_ids.csv (item -> ID).
  - ~/workspace/.pokeapi_cache/veekun/*.csv (CSVs da PokeAPI;
    ATENCAO: o caminho e ~/workspace/.pokeapi_cache/veekun/, nao
    ~/.pokeapi_cache/veekun/): pokemon_moves.csv (learnset por
    grupo de versao), pokemon_species.csv (gender_rate e cadeia
    evolutiva), pokemon_evolution.csv, pokemon.csv (formas),
    moves.csv (tipo, classe, poder), types.csv, version_groups.csv.
    IMPORTANTE: a legalidade usa a UNIAO DA CADEIA EVOLUTIVA — golpes
    de ovo/level-up/TM de uma pre-evolucao valem para a forma evoluida
    (a PokeAPI lista golpes de ovo so na forma base que nasce do ovo;
    sem a uniao, Wish do Vaporeon/Umbreon e Extreme Speed do
    Dragonite pareceriam ilegais).
  - Grupos de versao veekun (lidos de version_groups.csv; ids
    confirmados no arquivo): Gen 1 = red-blue (1), yellow (2);
    Gen 2 = gold-silver (3), crystal (4); Gen 3 = ruby-sapphire (5),
    emerald (6), firered-leafgreen (7); Gen 4 = diamond-pearl (8),
    platinum (9), heartgold-soulsilver (10); Gen 5 = black-white
    (11), black-2-white-2 (14); Gen 6 = x-y (15),
    omega-ruby-alpha-sapphire (16); Gen 7 = sun-moon (17),
    ultra-sun-ultra-moon (18). EXCLUIDOS (fora do escopo do app):
    red-green-japan (28) e blue-japan (29, so JP), colosseum (12) e
    xd (13, GameCube, nao GBA VC), lets-go-pikachu-lets-go-eevee
    (19, Switch, nao 3DS). Golpes aprendidos SO nesses grupos ou so
    em Gen 8/9 (vg >= 20) levam MOVE_LATER (vitrine).
  - Caps de especies por geracao (National Dex de cada geracao):
    Gen 1 = 151, Gen 2 = 251, Gen 3 = 386, Gen 4 = 493,
    Gen 5 = 649, Gen 6 = 721, Gen 7 = 807.

Regras de legalidade aplicadas (REGRA GERAL 2026-12-04 23:39):
  - Especies (EspecieFull.jogos, 7 bits): a especie EXISTE na
    geracao quando dex <= cap da geracao E (para Gen 6/7) a coluna
    jogos do CSV inclui XY/ORAS (Gen 6) ou SM/USUM (Gen 7). Para
    Gen 1-5 vale o cap: toda especie do National Dex existe nos
    dados do jogo daquela geracao (inclui lendarios de evento, que
    o PKSM injeta como ja fazia em Gen 6/7). O que nao for
    confirmado fica 0 naquela geracao = vitrine por padrao.
  - Golpes: cada build so usa golpes que a especie aprende de verdade
    nos jogos em que ela e injetavel (Gen 6+Gen 7 para especies
    XY/ORAS/SM/USUM; so Gen 7 para especies SM/USUM; learnset mais
    recente para especies vitrine). Golpe ilegal e SUBSTITUIDO por um
    golpe legal (preferencia: mesmo tipo e mesma classe de dano, depois
    mesmo tipo, depois mesma classe, depois menor ID) — nunca mantido.
    Especies com menos de 4 golpes legais completam com 0 (slot vazio).
    O learnset da tela de edicao (LEARN_MOVES) traz, por especie, a
    uniao dos golpes aprendidos em Gen 1-7, com flags por geracao
    (MOVE_LEGAL_GEN1..GEN7); golpes aprendidos SO em LGPE/Gen 8/9
    levam MOVE_LATER (vitrine); golpes que so existiam em Gen 1-5 e
    foram removidos depois VOLTAM com flags Gen 1-5 e sem flag
    Gen 6/7 (sao legais nos saves antigos). Golpes aprendidos so em
    Colosseum/XD (12/13) ou so nos grupos JP (28/29) nao entram em
    nenhuma geracao do app e sao podados (contados no relatorio).
  - Habilidade: o slot V2 (0=hab1, 1=hab2, 2=oculta) e derivado do NOME
    da habilidade do CSV contra hab1/hab2/oculta de especies.csv (o
    campo habilidade_slot do CSV nao e confiavel: builds gerados sempre
    trazem 1). Habilidade impossivel para a especie vira hab1 (slot 0).
    Primeira geracao de cada habilidade (hab1_gen/hab2_gen/
    hab_oculta_gen em EspecieFull + tabela HAB_FIRST_GEN) vem da
    coluna geracao de habilidades.csv (casada por nome -> ID via
    referencia/habilidades_ids.csv). Habilidade oculta nao existe em
    Gen 3 e Gen 4; habilidades nao existem em Gen 1/2 (o campo e
    ignorado pelo core nesses saves — ver build_legal_em_gen).
  - Genero: 'padrao' resolvido pelo gender_rate da especie
    (-1 -> 2 sem genero, 0 -> 0 macho, 8 -> 1 femea, resto -> 0 macho).
    Genero explicito impossivel (ex.: macho numa especie so-femea)
    e corrigido. Genero 0/1/2 e o que o shim V2 aceita (sem "padrao").
  - Itens: so os itens com ID confirmado em referencia/itens_ids.csv
    entram em ITENS_EDIT (62 dos 238 do CSV; o resto fica fora =
    vitrine por padrao). ItemEdit.jogos tem 7 bits: o item existe
    desde a geracao de estreia (coluna geracao de itens.csv) ate
    Gen 7. Bits Gen 2/Gen 3 SO quando ha equivalente confirmado:
    itens de estreia Gen 1/Gen 2 da lista explicita ITENS_GEN2_3
    (os 13 itens de boost de tipo Gen 1 + os 16 itens de estreia
    Gen 2 — todos existem em G/S/C e em R/S/E; a confirmar contra
    a conversao nacional->G2/G3 do core pelo agente do shim).
    Sem equivalente, sem bit naquela geracao.
  - Injetavel/vitrine: da coluna jogos/injetavel dos CSVs; o app decide
    por jogo carregado (Gen 1-7) em tempo de execucao.
  - Formas: entradas proprias com info; clonavel SOMENTE quando existe
    build no CSV para (dex, forma) e a forma nao duplica a entrada da
    especie (ex.: Rotom-Wash v3). Sem indice de forma confirmado, a
    forma fica so de vitrine (inconfirmado = vitrine por padrao).
    FORMAS_FULL.jogos tem 7 bits, por geracao de estreia da forma
    (coluna jogos de formas.csv: "Gen N" ou "Gen N+ ... em diante"
    = estreia e continua ate Gen 7). Unown Gen 2+, Deoxys Gen 3+,
    Rotom Gen 4+, Castform Gen 3+, Megas so Gen 6/7; Gigantamax e
    formas Gen 8/9 = vitrine em TODAS as geracoes deste app.
  - Natures: sem mudanca de dados (25 natures, Gen 3+; Gen 1/2 nao
    tem nature — a UI esconde, nao e trabalho deste gerador).
  - Nada aqui e "curado" alem dos 30+30 builds curados do pksmfull
    (que entram intactos, salvo as correcoes de legalidade acima).

Nota Gen 1-3 (split fisico/especial): em Gen 1-3 o golpe e fisico
ou especial PELO TIPO (ex.: todos os golpes Fire sao especiais, todos
os golpes Normal sao fisicos); o split fisico/especial por golpe so
existe a partir de Gen 4. Isso NAO muda os dados (golpe e golpe), mas
as builds de Gen 1-3 devem ser lidas com essa regra — e a
substituicao de golpes do gerador, quando precisa trocar um golpe
ilegal, deve preferir mesmo tipo (a classe de dano pre-Gen 4 e
derivada do tipo). O substituto atual ja prefere mesmo tipo +
mesma classe (classe Gen 4+), o que para Gen 1-3 equivale a preferir
mesmo tipo.

Saidas:
  - source/listas_full.h e source/listas_full.c (dados embutidos,
    incluindo as tabelas de nomes extras para golpes >= 622 e
    habilidades que faltam em database.c)
  - tools/gerar_listas_full_report.json (contagens por geracao +
    todas as correcoes)

Uso: python3 tools/gerar_listas_full.py [--report CAMINHO]
"""

import argparse
import csv
import json
import os
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

PROJ = Path(__file__).resolve().parent.parent
PKSMFULL = Path(os.path.expanduser("~/workspace/pokemon-save-editor-pksmfull"))
DATA = PKSMFULL / "data"
REF = PKSMFULL / "referencia"

VG_GEN = {1: {1, 2},      # red-blue, yellow
          2: {3, 4},      # gold-silver, crystal
          3: {5, 6, 7},   # ruby-sapphire, emerald, firered-leafgreen
          4: {8, 9, 10},  # diamond-pearl, platinum, heartgold-soulsilver
          5: {11, 14},    # black-white, black-2-white-2
          6: {15, 16},    # x-y, omega-ruby-alpha-sapphire
          7: {17, 18}}    # sun-moon, ultra-sun-ultra-moon
VG_GEN6 = VG_GEN[6]
VG_GEN7 = VG_GEN[7]
VG_LATER_MIN = 19  # lets-go (19) e Gen 8/9 (20+): fora do escopo do app
VG_LATEST_CAP = 30   # legends-za (mesmo limite do gerar_dados.py)

# Cap de especies (National Dex) por geracao.
CAP_DEX = {1: 151, 2: 251, 3: 386, 4: 493, 5: 649, 6: 721, 7: 807}

# Bit da geracao g (1-7) nas mascaras de 7 bits.
GEN_BIT = {g: 1 << (g - 1) for g in range(1, 8)}

MOVE_LATER = 0x80  # golpe aprendido so em LGPE/Gen 8+ (vitrine)

# Algarismos romanos da coluna geracao de habilidades.csv.
ROMANO = {"I": 1, "II": 2, "III": 3, "IV": 4, "V": 5, "VI": 6,
          "VII": 7, "VIII": 8, "IX": 9}

# Itens com equivalente Gen 2/Gen 3 CONFIRMADO (existem em G/S/C e em
# R/S/E): os 13 itens de boost de tipo de Gen 1 + os 16 itens de
# estreia Gen 2 da lista curada. Fonte: coluna jogos de itens.csv
# (geracao de estreia + presenca em XY/ORAS/SM/USUM) + dados dos
# jogos (esses itens seguraveis padrao persistem em Gen 2 e Gen 3).
# A confirmar contra a conversao nacional->G2/G3 do core pelo agente
# do shim: se o core nao tiver equivalente, o bit deve ser removido.
# Itens de estreia Gen 1/Gen 2 fora desta lista NAO ganham bit Gen 2/3.
ITENS_GEN2_3 = {
    # Gen 1: boost de tipo (existem em G/S/C e R/S/E)
    "Black Belt", "Charcoal", "Dragon Fang", "Hard Stone", "Magnet",
    "Miracle Seed", "Mystic Water", "Never-Melt-Ice", "Poison Barb",
    "Silver Powder", "Soft Sand", "Spell Tag", "Twisted Spoon",
    # Gen 2: estreia Gen 2 (existem em R/S/E)
    "Black Glasses", "Bright Powder", "Dragon Scale", "Focus Band",
    "King's Rock", "Leftovers", "Light Ball", "Lucky Punch",
    "Metal Coat", "Metal Powder", "Quick Claw", "Scope Lens",
    "Sharp Beak", "Stick", "Thick Club", "Up-Grade",
}

LOG = []          # correcoes aplicadas (para o relatorio)
AVISOS = []       # inconsistencias encontradas (nao corrigidas)


def log_fix(kind, msg):
    LOG.append({"tipo": kind, "detalhe": msg})


def aviso(msg):
    AVISOS.append(msg)


def load_csv(path, fieldnames=None):
    with open(path, encoding="utf-8") as f:
        lines = [l for l in f if not l.startswith("#") and l.strip()]
    return list(csv.DictReader(lines, fieldnames=fieldnames))


def nome_exibicao(ident):
    """identifier 'swords-dance' -> 'Swords Dance' (mesma regra do
    gerar_dados.py do Comparator)."""
    excecoes = {
        "double-edge": "Double-Edge",
        "trick-or-treat": "Trick-or-Treat",
        "power-up-punch": "Power-Up Punch",
        "topsy-turvy": "Topsy-Turvy",
        "wake-up-slap": "Wake-Up Slap",
    }
    if ident in excecoes:
        return excecoes[ident]
    out = []
    for p in ident.split("-"):
        if len(p) == 1:
            out.append(p.upper())
        elif p == "or":
            out.append("or")
        else:
            out.append(p[:1].upper() + p[1:])
    return " ".join(out)


# ------------------------------------------------------------------ dados
def carregar():
    d = {}
    esp_fn = ["dex", "nome", "tipo1", "tipo2", "hab1", "hab2",
              "hab_oculta", "hp", "atk", "def", "spa", "spd", "spe"]
    d["especies"] = load_csv(DATA / "especies.csv", esp_fn)
    frm_fn = ["especie_dex", "forma", "jogos", "injetavel_ou_vitrine",
              "observacao"]
    d["formas"] = load_csv(DATA / "formas.csv", frm_fn)
    d["comp"] = load_csv(DATA / "lista_competitiva.csv")
    d["hist"] = load_csv(DATA / "lista_historia.csv")
    d["itens"] = load_csv(DATA / "itens.csv",
                          ["item", "geracao", "jogos",
                           "injetavel_ou_vitrine", "observacao"])
    hab_fn = ["habilidade", "geracao", "jogos", "injetavel_ou_vitrine",
              "observacao"]
    d["habilidades"] = load_csv(DATA / "habilidades.csv", hab_fn)
    # referencia: id,nome
    def ref_id_nome(path):
        out = {}
        with open(path, encoding="utf-8") as f:
            for l in f:
                if l.startswith("#") or not l.strip():
                    continue
                if l.startswith("id,"):
                    continue
                a = l.strip().split(",", 1)
                if len(a) == 2 and a[0].strip().isdigit():
                    out[a[1].strip()] = int(a[0])
        return out
    d["hab_id"] = ref_id_nome(REF / "habilidades_ids.csv")
    d["item_id"] = ref_id_nome(REF / "itens_ids.csv")
    mv = ref_id_nome(REF / "moves.csv")
    d["move_id"] = mv  # nome -> id (golpes 1-621)
    d["move_nome"] = {v: k for k, v in mv.items()}
    return d


def jogos_para_mask(jogos):
    """'XY/ORAS/SM/USUM' -> 3; 'SM/USUM' -> 2; 'nenhum...' -> 0.
    Mascara ANTIGA de 2 bits (Gen 6/7), usada SO pela correcao dos
    builds (que sao Gen 6/7). Para a tabela de especies, ver
    jogos_para_mask7()."""
    if not jogos:
        return 0
    if "nenhum jogo de 3DS" in jogos:
        return 0
    mask = 0
    if "XY" in jogos or "ORAS" in jogos:
        mask |= 1
    if "SM" in jogos or "USUM" in jogos:
        mask |= 2
    return mask


def jogos_para_mask7(jogos, dex):
    """Mascara de 7 bits da especie (EspecieFull.jogos): a especie
    EXISTE na geracao g quando dex <= CAP_DEX[g] E (para Gen 6/7) a
    coluna jogos do CSV inclui XY/ORAS (Gen 6) ou SM/USUM (Gen 7).
    Para Gen 1-5 vale o cap: toda especie do National Dex existe nos
    dados do jogo daquela geracao. Nao confirmado = 0 (vitrine)."""
    mask = 0
    for g in range(1, 6):
        if dex <= CAP_DEX[g]:
            mask |= GEN_BIT[g]
    if dex <= CAP_DEX[6] and ("XY" in jogos or "ORAS" in jogos):
        mask |= GEN_BIT[6]
    if dex <= CAP_DEX[7] and ("SM" in jogos or "USUM" in jogos):
        mask |= GEN_BIT[7]
    return mask


def jogos_forma_para_mask(jogos):
    """Parse do campo jogos de formas.csv -> mascara de 7 bits.
    Regra: geracao de ESTREIA da forma; a forma continua nas
    geracoes seguintes ate Gen 7. A estreia vem de "(Gen N)" ou
    "(Gen N+)" no texto ("XY/ORAS (Gen 6)" -> 6; "R/S/E em diante
    (Gen 3+)" -> 3; "SwSh (Gen 8)" -> 8). Estreia Gen 8/9 = 0
    (vitrine em todas as geracoes deste app). Exemplos confirmados
    no CSV: Megas "XY/ORAS (Gen 6)" -> Gen 6+7; Unown "G/S/C em
    diante (Gen 2+)" -> Gen 2-7; Deoxys/Castform Gen 3+; Rotom
    Gen 4+; Therian/Kyurem Gen 5+; Alolan e Ultra Necrozma Gen 7."""
    if not jogos:
        return 0
    m = re.search(r"\(Gen (\d+)\+?\)", jogos)
    if m:
        debut = int(m.group(1))
    else:
        debut = 0
        for nome, g in [("G/S/C", 2), ("R/S/E", 3), ("D/P/Pt", 4),
                        ("Pt/HGSS", 4), ("B/W", 5), ("B2/W2", 5),
                        ("XY/ORAS", 6), ("ORAS", 6), ("SM/USUM", 7),
                        ("USUM", 7), ("SwSh", 8), ("Legends: Arceus", 8),
                        ("SV", 9), ("Legends: Z-A", 9), ("Champions", 9)]:
            if nome in jogos:
                debut = g
                break
        if debut == 0:
            return 0
    if debut >= 8:
        return 0
    mask = 0
    for g in range(debut, 8):
        mask |= GEN_BIT[g]
    return mask


def jogos_item_para_mask(jogos, nome=None):
    """Itens -> mascara de 7 bits (ItemEdit.jogos). O item existe
    desde a geracao de estreia (coluna geracao / campo jogos de
    itens.csv) ate Gen 7. Bits Gen 2/Gen 3 SO com equivalente
    confirmado (ITENS_GEN2_3): item de estreia Gen 1/Gen 2 fora
    da lista nao ganha bit Gen 2/3. Estreia Gen 8/9 = 0 (vitrine)."""
    if not jogos:
        return 0
    m = re.search(r"Gen (\d+)", jogos)
    if not m:
        return 0
    debut = int(m.group(1))
    if debut >= 8:
        return 0
    mask = 0
    for g in range(max(debut, 4), 8):
        mask |= GEN_BIT[g]
    if debut == 3:
        mask |= GEN_BIT[3]
    elif debut <= 2:
        if nome in ITENS_GEN2_3:
            mask |= GEN_BIT[2] | GEN_BIT[3]
        else:
            aviso("item '%s': estreia Gen %d sem equivalente Gen 2/3 "
                  "confirmado -> sem bit Gen 2/3" % (nome, debut))
    return mask


def carregar_hab_primeira_geracao(d):
    """nome da habilidade -> primeira geracao em que existe (0 =
    desconhecido), da coluna geracao de habilidades.csv (romano)."""
    out = {}
    for r in d["habilidades"]:
        g = ROMANO.get((r["geracao"] or "").strip(), 0)
        if g == 0:
            aviso("habilidade '%s': geracao '%s' nao reconhecida"
                  % (r["habilidade"], r["geracao"]))
        out[r["habilidade"]] = g
    return out


# ------------------------------------------------- veekun (CSVs da PokeAPI)
VEEKUN = Path(os.path.expanduser("~/workspace/.pokeapi_cache/veekun"))
BRUTO = {}  # pokemon_id -> move_id -> set(version_group_id)


def carregar_veekun():
    """Learnsets a partir dos CSVs veekun (a mesma base da PokeAPI),
    com a UNIAO DA CADEIA EVOLUTIVA: os golpes de ovo/level-up/TM de
    uma pre-evolucao sao legais para a forma evoluida (o Pokemon
    aprende como pre-evolucao e evolui mantendo os golpes; a evolucao
    pode ser adiada no jogo). Sem isso, golpes como Wish do Vaporeon
    e do Umbreon (ovo do Eevee) ou Extreme Speed do Dragonite (ovo do
    Dratini) pareceriam ilegais — a PokeAPI lista golpes de ovo so na
    forma base que nasce do ovo.
    Retorna (learn, gender, move_info, move_ident) onde:
      learn[dex] = {'gen1'..'gen7','all','recente','vg_recente',
                    'vg_por_move'}; 'genN' = golpes aprendidos na
      geracao N (uniao da cadeia evolutiva, grupos VG_GEN[N]).
      'all' = qualquer grupo; 'recente' = learnset do grupo de
      versao mais recente (ordem <= VG_LATEST_CAP).
      gender[dex] = gender_rate
      move_info[move_id] = (tipo, classe, poder)
      move_ident[move_id] = identifier ('swords-dance')
    """
    global BRUTO
    # --- version groups: id -> ordem cronologica
    vg_ordem = {}
    with open(VEEKUN / "version_groups.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            vg_ordem[int(r["id"])] = int(r["order"])
    # --- tipos e golpes
    tipo_nome = {}
    with open(VEEKUN / "types.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            tipo_nome[int(r["id"])] = r["identifier"]
    classe_nome = {1: "status", 2: "physical", 3: "special"}
    move_info = {}
    move_ident = {}
    with open(VEEKUN / "moves.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            mid = int(r["id"])
            move_ident[mid] = r["identifier"]
            poder = int(r["power"]) if r["power"] else 0
            move_info[mid] = (tipo_nome.get(int(r["type_id"]), ""),
                              classe_nome.get(int(r["damage_class_id"]),
                                              ""),
                              poder)
    # --- pokemon_moves: pokemon_id -> move_id -> set(vg)
    bruto = defaultdict(lambda: defaultdict(set))
    with open(VEEKUN / "pokemon_moves.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            bruto[int(r["pokemon_id"])][int(r["move_id"])].add(
                int(r["version_group_id"]))
    BRUTO = bruto
    # --- especies: de quem evolui + gender_rate
    evolui_de = {}
    gender = {}
    with open(VEEKUN / "pokemon_species.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            sid = int(r["id"])
            evolui_de[sid] = int(r["evolves_from_species_id"]) \
                if r["evolves_from_species_id"] else 0
            gender[sid] = int(r["gender_rate"]) \
                if r["gender_rate"] else None

    def cadeia(dex):
        out = []
        cur = dex
        while cur:
            out.append(cur)
            cur = evolui_de.get(cur, 0)
        return out

    # --- learnsets por especie (uniao da cadeia)
    learn = {}
    for dex in range(1, 1026):
        por_gen = {g: set() for g in range(1, 8)}
        allm = set()
        por_vg = defaultdict(set)
        vg_por_move = defaultdict(set)
        for anc in cadeia(dex):
            for mid, vgs in bruto.get(anc, {}).items():
                allm.add(mid)
                vg_por_move[mid] |= vgs
                for vg in vgs:
                    por_vg[vg].add(mid)
                    for g in range(1, 8):
                        if vg in VG_GEN[g]:
                            por_gen[g].add(mid)
        # learnset mais recente (ordem <= 30 = Legends: Z-A)
        cands = [g for g in por_vg
                 if vg_ordem.get(g, 99) <= VG_LATEST_CAP]
        vg = max(cands, key=lambda g: vg_ordem.get(g, 99)) if cands \
            else max(por_vg, key=lambda g: vg_ordem.get(g, 99))
        ent = {"all": allm, "recente": set(por_vg[vg]),
               "vg_recente": vg, "vg_max": vg,
               "vg_por_move": dict(vg_por_move)}
        for g in range(1, 8):
            ent["gen%d" % g] = por_gen[g]
        learn[dex] = ent
    return learn, gender, move_info, move_ident


# ------------------------------------------------------- correcao de builds
def resolver_genero(genero_csv, gender_rate, dex, nome, lista):
    """'padrao' -> genero legal pela taxa da especie. Explicito
    impossivel -> corrigido. Retorna 0 macho, 1 femea, 2 sem genero."""
    if gender_rate is None:
        aviso("dex %d (%s): sem gender_rate; genero mantido como veio" % (dex, nome))
        return {"padrao": 0, "0": 0, "1": 1, "2": 2}.get(genero_csv, 0)
    if genero_csv == "padrao":
        if gender_rate == -1:
            return 2
        if gender_rate == 0:
            return 0
        if gender_rate == 8:
            return 1
        return 0
    g = int(genero_csv)
    if gender_rate == -1 and g != 2:
        log_fix("genero", "dex %d %s (%s): genero %d impossivel "
                "(especie sem genero) -> 2" % (dex, nome, lista, g))
        return 2
    if gender_rate == 0 and g != 0:
        log_fix("genero", "dex %d %s (%s): genero %d impossivel "
                "(especie so-macho) -> 0" % (dex, nome, lista, g))
        return 0
    if gender_rate == 8 and g != 1:
        log_fix("genero", "dex %d %s (%s): genero %d impossivel "
                "(especie so-femea) -> 1" % (dex, nome, lista, g))
        return 1
    return g


def resolver_slot_habilidade(hab_nome, hab_id_csv, esp, dex, nome, lista,
                             forma):
    """Slot V2 (0=hab1, 1=hab2, 2=oculta) a partir do NOME da habilidade
    contra hab1/hab2/oculta da especie. Para formas, a habilidade da
    forma nem sempre esta na lista da especie base (ex.: Intimidate do
    Landorus-Therian) -> slot 0 (primeira habilidade da forma)."""
    hab1, hab2, haboc = esp["hab1"], esp["hab2"], esp["hab_oculta"]
    if hab_nome == hab1:
        return 0, hab_id_csv
    if hab2 and hab_nome == hab2:
        return 1, hab_id_csv
    if haboc and hab_nome == haboc:
        return 2, hab_id_csv
    if forma != 0:
        # habilidade propria da forma (nao esta na especie base)
        return 0, hab_id_csv
    # habilidade impossivel para a especie -> hab1 (slot 0)
    log_fix("habilidade", "dex %d %s (%s): habilidade '%s' (id %s) nao "
            "existe para a especie -> hab1 '%s'" % (dex, nome, lista,
            hab_nome, hab_id_csv, hab1 or "-"))
    return 0, None  # id resolvido depois (hab1)


def _escolher_substituto(cands, alvo_tipo, alvo_classe, alvo_dano,
                         move_info):
    """Escolhe um golpe substituto da lista de candidatos: mesmo tipo
    + mesma classe, depois mesmo tipo, depois mesma classe, depois
    qualquer um. Golpe de dano prefere o MAIS FORTE (poder do veekun);
    empate ou golpe de status: menor id (deterministico)."""
    for pref in (0, 1, 2, 3):
        matches = []
        for m in cands:
            t, c, _p = move_info.get(m, ("", "", 0))
            if pref == 0 and alvo_tipo and t == alvo_tipo \
                    and c == alvo_classe:
                matches.append(m)
            elif pref == 1 and alvo_tipo and t == alvo_tipo:
                matches.append(m)
            elif pref == 2 and alvo_classe and c == alvo_classe:
                matches.append(m)
            elif pref == 3:
                matches.append(m)
        if matches:
            if alvo_dano:
                matches.sort(key=lambda m: (
                    -(move_info.get(m, ("", "", 0))[2] or 0), m))
            return matches[0]
    return None


def corrigir_golpes(row, legais, move_info, dex, nome, lista):
    """Garante 4 golpes legais e distintos. `legais` = set de move ids
    legais nos jogos exigidos. Retorna (lista de 4 ids, n_trocas).
    Golpe de dano so e substituido por golpe de status quando nao
    existe nenhum golpe de dano legal sobrando."""
    golpes_ids = [int(v) for v in row["golpes_ids"].split(";")]
    golpes_nomes = row["golpes"].split(";")
    usados = set()
    out = []
    trocas = 0
    for mid, mname in zip(golpes_ids, golpes_nomes):
        if mid in legais and mid not in usados and mid != 0:
            out.append(mid)
            usados.add(mid)
            continue
        alvo_tipo, alvo_classe, _ = move_info.get(mid, ("", "", 0))
        alvo_dano = alvo_classe in ("physical", "special")
        cands = [m for m in sorted(legais) if m not in usados and m != 0]
        cands_dano = [m for m in cands
                      if move_info.get(m, ("", "", 0))[1]
                      in ("physical", "special")]
        escolha = None
        # golpe de dano: tenta so golpes de dano primeiro
        for pool in ([cands_dano, cands] if alvo_dano else [cands]):
            escolha = _escolher_substituto(pool, alvo_tipo, alvo_classe,
                                           alvo_dano, move_info)
            if escolha is not None:
                break
        if escolha is None:
            out.append(0)  # sem golpe legal sobrando: slot vazio
        else:
            out.append(escolha)
            usados.add(escolha)
        trocas += 1
        log_fix("golpe", "dex %d %s (%s): golpe '%s' (id %d) nao e "
                "aprendido nos jogos exigidos -> %s" % (
                    dex, nome, lista, mname, mid,
                    ("id %d" % escolha) if escolha else "slot vazio"))
    while len(out) < 4:
        out.append(0)
    return out[:4], trocas


def desc_curta(row, papel):
    """Descricao curta para a tela de detalhes (max 120 chars).
    Curados mantem a descricao do CSV; gerados ganham um rotulo."""
    if row["curado_ou_gerado"] == "curado":
        d = row.get("descricao", "") or ""
        d = d.replace("[gerado]", "").strip()
        return d[:120]
    return "[gerado] %s - build modelo, golpes legais revisados." % papel


def processar_build(row, esp, learn, gender_rate, move_info, hab_id_map,
                    lista):
    """Aplica todas as correcoes a uma linha do CSV e retorna o dict
    com os campos do BuildPokemon + metadados. `esp` = linha de
    especies.csv da especie."""
    dex = int(row["dex"])
    nome = row["nome"]
    forma = int(row["forma"])
    jogos_mask = jogos_para_mask(row["jogos"])
    # --- jogos exigidos para os golpes ---
    if jogos_mask == 3:
        legais = learn[dex]["gen6"] & learn[dex]["gen7"]
        exig = "Gen6+Gen7"
    elif jogos_mask == 2:
        legais = learn[dex]["gen7"]
        exig = "Gen7"
    elif jogos_mask == 0:
        # vitrine: learnset mais recente (como o gerar_dados.py)
        vg_max = learn[dex]["vg_max"]
        legais = set(learn[dex].get("recente", learn[dex]["all"]))
        exig = "recente(vg %d)" % vg_max
    else:  # Gen6 apenas (nao ocorre nos CSVs, mas por seguranca)
        legais = set(learn[dex]["gen6"])
        exig = "Gen6"
    # formas: o learnset da forma (ex.: Hydro Pump do Wash Rotom) se
    # soma ao da especie base
    if forma != 0 and (dex, forma) in FORM_POKEMON:
        fpid = FORM_POKEMON[(dex, forma)]
        for mid, vgs in BRUTO.get(fpid, {}).items():
            if jogos_mask == 3 and (vgs & VG_GEN6) and (vgs & VG_GEN7):
                legais.add(mid)
            elif jogos_mask == 2 and (vgs & VG_GEN7):
                legais.add(mid)
            elif jogos_mask == 0 and learn[dex]["vg_recente"] in vgs:
                legais.add(mid)
    golpes, n_trocas = corrigir_golpes(row, legais, move_info, dex, nome,
                                       lista)
    # --- habilidade ---
    hab_nome = row["habilidade"]
    hab_id_csv = int(row["habilidade_id"]) if row["habilidade_id"] else 0
    slot, hab_id_ok = resolver_slot_habilidade(
        hab_nome, hab_id_csv, esp, dex, nome, lista, forma)
    if hab_id_ok is None:
        # habilidade impossivel -> hab1 (id pelo mapa de nomes)
        hab_id_ok = hab_id_map.get(esp["hab1"], 0)
        slot = 0
    elif hab_id_map.get(hab_nome, hab_id_csv) != hab_id_csv:
        log_fix("habilidade", "dex %d %s (%s): id da habilidade '%s' "
                "divergente (CSV %d, mapa %d) -> %d" % (
                    dex, nome, lista, hab_nome, hab_id_csv,
                    hab_id_map.get(hab_nome, hab_id_csv),
                    hab_id_map.get(hab_nome, hab_id_csv)))
        hab_id_ok = hab_id_map.get(hab_nome, hab_id_csv)
    # --- genero ---
    genero = resolver_genero(row["genero"], gender_rate, dex, nome, lista)
    # --- IVs/EVs ---
    ivs = [int(v) for v in row["ivs"].split(";")]
    evs = [int(v) for v in row["evs"].split(";")]
    assert len(ivs) == 6 and len(evs) == 6, (dex, nome)
    assert sum(evs) <= 510, (dex, nome, sum(evs))
    return {
        "dex": dex, "nome": nome, "forma": forma,
        "level": int(row["nivel"]),
        "nature": int(row["nature_id"]),
        "ability": hab_id_ok, "ability_slot": slot,
        "ability_nome": hab_nome,
        "item": int(row["item_id"]) if row["item_id"] else 0,
        "item_nome": row["item"],
        "moves": golpes, "ivs": ivs, "evs": evs,
        "shiny": int(row["shiny"]),
        "gender": genero,
        "curado": 1 if row["curado_ou_gerado"] == "curado" else 0,
        "papel": row["papel"],
        "jogos_mask": jogos_mask,
        "desc": desc_curta(row, row["papel"]),
        "golpes_trocados": n_trocas,
        "exigencia_golpes": exig,
    }


def calcular_form_learn():
    """Learnset das formas com pokemon_id proprio (FORM_POKEMON):
    lista de (dex, forma_idx, move_id, flags) com flags Gen 1-7
    (+ MOVE_LATER quando so em LGPE/Gen 8+). Usado por
    build_legal_em_gen() para golpes exclusivos da forma (ex.:
    Hydro Pump do Wash Rotom, que nao esta no learnset da especie
    base). BRUTO vem de carregar_veekun(); formas nao tem cadeia
    evolutiva, entao usa-se o pokemon_id da forma direto."""
    out = []
    for (dex, forma), fpid in FORM_POKEMON.items():
        for mid, vgs in sorted(BRUTO.get(fpid, {}).items()):
            flags = 0
            for g in range(1, 8):
                if vgs & VG_GEN[g]:
                    flags |= GEN_BIT[g]
            if flags == 0:
                if any(vg >= VG_LATER_MIN for vg in vgs):
                    flags = MOVE_LATER
                else:
                    continue
            out.append((dex, forma, mid, flags))
    return sorted(out)


# ------------------------------------------------------------- emissao em C
# Transliteracao para ASCII (a fonte do 3DS nao tem esses glifos e o
# escape \xNN do C e guloso: "\x2640" vira um unico escape fora do
# alcance). Segue o padrao do database.c ("Nidoran F"/"Nidoran M").
_ASCII_MAP = {
    "♀": " F", "♂": " M",
    "á": "a", "à": "a", "â": "a", "ã": "a", "ä": "a",
    "é": "e", "è": "e", "ê": "e", "ë": "e",
    "í": "i", "ì": "i", "î": "i", "ï": "i",
    "ó": "o", "ò": "o", "ô": "o", "õ": "o", "ö": "o",
    "ú": "u", "ù": "u", "û": "u", "ü": "u",
    "ç": "c", "ñ": "n",
    "Á": "A", "À": "A", "Â": "A", "Ã": "A", "Ä": "A",
    "É": "E", "È": "E", "Ê": "E", "Ë": "E",
    "Í": "I", "Ì": "I", "Î": "I", "Ï": "I",
    "Ó": "O", "Ò": "O", "Ô": "O", "Õ": "O", "Ö": "O",
    "Ú": "U", "Ù": "U", "Û": "U", "Ü": "U",
    "Ç": "C", "Ñ": "N",
}


def para_ascii(s):
    return "".join(_ASCII_MAP.get(ch, ch) for ch in str(s))


def cstr(s):
    if s is None:
        return '""'
    out = []
    for ch in para_ascii(s):
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ord(ch) < 32 or ord(ch) > 126:
            out.append("?")  # nao deve ocorrer apos para_ascii()
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


TIPO_ORDEM = ["normal", "fire", "water", "electric", "grass", "ice",
              "fighting", "poison", "ground", "flying", "psychic",
              "bug", "rock", "ghost", "dragon", "dark", "steel", "fairy"]
TIPO_NOME_EXIB = ["Normal", "Fire", "Water", "Electric", "Grass", "Ice",
                  "Fighting", "Poison", "Ground", "Flying", "Psychic",
                  "Bug", "Rock", "Ghost", "Dragon", "Dark", "Steel",
                  "Fairy"]


def tipo_idx(nome):
    try:
        return TIPO_ORDEM.index((nome or "").strip().lower())
    except ValueError:
        return 0


def emitir_header(path):
    h = """/* Listas completas do Pokemon Save Editor V2 (GERADO — NAO EDITE
 * A MAO: rode tools/gerar_listas_full.py).
 * TODAS as 1025 especies (Gens 1-9) com builds semi-prontos para
 * competitivo (variacao 1 do pacote pksmfull) + historia, formas,
 * learnsets Gen 1-7 para a tela de edicao e itens para a tela de
 * edicao. Os builds sao Gen 6/7; as tabelas de legalidade cobrem
 * Gen 1-7 (GB/GBC VC, GBA VC, DS, 3DS). Fontes e regras de
 * legalidade: ver o gerador.
 * ASCII: sem acentos em nenhuma string. */
#pragma once

#include <3ds.h>
#include "listas.h"

/* Jogos (bitmask de 7 bits): em quais geracoes a especie/forma/item
 * existe. Gen 1 = GB/GBC VC, Gen 2 = GBC VC, Gen 3 = GBA VC,
 * Gen 4/5 = DS, Gen 6/7 = 3DS. 0 = so de vitrine. */
#define JOGO_GEN1 0x01
#define JOGO_GEN2 0x02
#define JOGO_GEN3 0x04
#define JOGO_GEN4 0x08
#define JOGO_GEN5 0x10
#define JOGO_GEN6 0x20
#define JOGO_GEN7 0x40

/* Legalidade de golpe no learnset (bitmask de 8 bits). */
#define MOVE_LEGAL_GEN1 0x01
#define MOVE_LEGAL_GEN2 0x02
#define MOVE_LEGAL_GEN3 0x04
#define MOVE_LEGAL_GEN4 0x08
#define MOVE_LEGAL_GEN5 0x10
#define MOVE_LEGAL_GEN6 0x20
#define MOVE_LEGAL_GEN7 0x40
#define MOVE_LATER 0x80  /* aprendido so em LGPE/Gen 8+ (vitrine) */

/* Jogos em que o item existe (bitmask de 7 bits). */
#define ITEM_GEN1 0x01
#define ITEM_GEN2 0x02
#define ITEM_GEN3 0x04
#define ITEM_GEN4 0x08
#define ITEM_GEN5 0x10
#define ITEM_GEN6 0x20
#define ITEM_GEN7 0x40

extern const char* const TIPO_NOMES[18];

/* Uma especie (entrada da lista). `jogos` diz em quais geracoes
 * ela existe (0 = so de vitrine). Os builds sao semi-prontos
 * para competitivo (comp = variacao 1 do pksmfull) e historia. A
 * habilidade efetiva do clone vem do slot (ver listas.h). hab1/hab2/
 * hab_oculta sao os IDs das habilidades da especie BASE (0 = nao
 * tem); hab1_gen/hab2_gen/hab_oculta_gen sao a PRIMEIRA geracao em
 * que aquela habilidade existe (0 = desconhecido/vitrine), para a
 * UI filtrar habilidades por geracao. Para builds com forma != 0,
 * a habilidade da forma e a do proprio build. */
typedef struct {
    u16 dex;
    u8 jogos;
    u8 curado_comp;
    u8 curado_hist;
    u8 tipo1, tipo2;   /* indices em TIPO_NOMES; tipo2 = 0xFF sem tipo 2 */
    u8 forma_comp;
    u8 forma_hist;
    u16 hab1, hab2, hab_oculta;
    u8 hab1_gen, hab2_gen, hab_oculta_gen;
    const char* nome;
    BuildPokemon comp;
    BuildPokemon hist;
} EspecieFull;

extern const EspecieFull ESPECIES_FULL[1025];
extern const int ESPECIES_FULL_COUNT;

/* Uma forma (entrada propria na lista de formas). `clonavel` = 1
 * somente quando existe build no CSV para (dex, forma) e a forma nao
 * duplica a entrada da especie; nos demais casos a forma e so de
 * vitrine (info, aura vermelha, sem clone). `build` so e valido
 * quando clonavel == 1. */
typedef struct {
    u16 dex;
    u8 jogos;
    u8 clonavel;
    const char* nome;
    const char* jogos_txt;
    BuildPokemon build;
} FormaFull;

extern const FormaFull FORMAS_FULL[];
extern const int FORMAS_FULL_COUNT;

/* Learnset para a tela de edicao: por especie, a uniao dos golpes
 * que ela aprende em Gen 1-7 ou em jogos posteriores, em ordem
 * alfabetica pelo nome. Cada entrada empacota id e flags:
 *   LEARN_MOVES[i] = move_id | (flags << 13)
 *   flags: MOVE_LEGAL_GEN1..GEN7 (legal naquela geracao),
 *   MOVE_LATER (so em LGPE/Gen 8+). Golpes com MOVE_LATER e sem
 *   flag da geracao atual aparecem como vitrine (aura vermelha) e
 *   nao podem ser escolhidos. Golpes que so existiam em Gen 1-5
 *   (removidos depois) entram com flags Gen 1-5 e sem flag Gen 6/7.
 *   flags tem 8 bits (bits 13-20), por isso LEARN_MOVES e u32
 *   (move_id < 8192). ATENCAO (UI): main.c ainda le LEARN_MOVES
 *   como u16 — trocar para u32 ao usar as flags Gen 1-5/LATER. */
extern const u32 LEARN_OFFSET[1027];
extern const u32 LEARN_MOVES[];
extern const u32 LEARN_TOTAL;

/* Flags do learnset de um golpe para uma especie (0 = o golpe nao
 * esta no learnset da especie). Retorna a mascara de 8 bits
 * MOVE_LEGAL_GEN1..GEN7 | MOVE_LATER. */
int learn_flags(u16 dex, u16 move);

/* 1 quando a habilidade existe na geracao dada (primeira geracao
 * <= gen; 0 = desconhecido/vitrine). ability == 0 (sem habilidade)
 * retorna 1. Habilidades nao existem em Gen 1/2: para ability != 0
 * e gen 1/2 retorna 0 (a habilidade nao existe nesses jogos). */
int habilidade_legal_em_gen(u16 ability, int gen);

/* 1 quando o build (ja editado ou nao) e legal na geracao dada.
 * Valida: especie (jogos da especie), forma (jogos da forma;
 * indice de forma nao confirmado = vitrine), os 4 golpes (flags
 * do learnset naquela geracao — inclui golpes exclusivos da forma,
 * ex.: Hydro Pump do Wash Rotom; golpe 0 = slot vazio, ok),
 * habilidade (primeira geracao + slot: oculta nao existe em Gen 3
 * e Gen 4; em Gen 1/2 a habilidade nao e verificada — o campo e
 * ignorado pelo core nesses saves) e item (Gen 1 = sem item,
 * qualquer item -> ilegal; Gen 2/3 = precisa de equivalente;
 * item fora de ITENS_EDIT = desconhecido -> ilegal). Nature nao e
 * verificada (Gen 1/2 nao tem nature; a UI esconde). */
int build_legal_em_gen(const BuildPokemon* b, int gen);

/* Nomes de golpes com id >= 622 (nao estao em database.c).
 * MOVE_NOME_EXTRA[id - 622]; NULL quando o id nao tem nome. */
extern const char* const MOVE_NOME_EXTRA[];
extern const u16 MOVE_NOME_EXTRA_MAX;

/* Nome de exibicao de um golpe (database.c, ou a tabela extra,
 * ou "Golpe #id"). */
const char* full_move_name(u16 move);

/* Nome de exibicao de uma habilidade (database.c, ou a tabela extra
 * de referencia completa, ou "Ability"). */
const char* full_ability_name(u16 ability);

/* Itens seguraveis com ID conhecido, para a tela de edicao.
 * `jogos` diz em quais geracoes (Gen 1-7) o item existe
 * (0 = so vitrine). Gen 2/3 so com equivalente confirmado
 * (ver gerador). A lista cobre os itens relevantes de
 * competitivo/historia; itens sem ID confirmado no pacote ficam
 * fora (vitrine por padrao). */
typedef struct {
    u16 id;
    u8 jogos;
    const char* nome;
} ItemEdit;

extern const ItemEdit ITENS_EDIT[];
extern const int ITENS_EDIT_COUNT;
"""
    Path(path).write_text(h, encoding="utf-8")


def emitir_c(path, especies, formas, learn_union, move_nome_extra,
             move_nome_extra_max, itens_edit, hab_extra, hab_first_gen,
             form_gen, form_learn):
    out = []
    w = out.append
    w("/* Listas completas do Pokemon Save Editor V2 (GERADO — NAO EDITE\n")
    w(" * A MAO: rode tools/gerar_listas_full.py). Ver listas_full.h. */\n")
    w('#include "listas_full.h"\n#include "database.h"\n#include <string.h>\n\n')
    w("const int ESPECIES_FULL_COUNT = 1025;\n\n")
    w("const char* const TIPO_NOMES[18] = {\n")
    for n in TIPO_NOME_EXIB:
        w("    %s,\n" % cstr(n))
    w("};\n\n")

    def build_init(b):
        ivs = ",".join(str(v) for v in b["ivs"])
        evs = ",".join(str(v) for v in b["evs"])
        mvs = ",".join(str(v) for v in b["moves"])
        return ("{%d,%d,%d,%d,%d,%d,%d,{%s},{%s},{%s},%d,%d,%s,%s}"
                % (b["dex"], b["forma"], b["level"], b["nature"],
                   b["ability"], b["ability_slot"], b["item"], mvs,
                   ivs, evs, b["shiny"], b["gender"],
                   cstr(b["nome"]), cstr(b["desc"])))

    w("const EspecieFull ESPECIES_FULL[1025] = {\n")
    for e in especies:
        w("    {%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,\n"
          "     %s,\n     %s},\n" % (
              e["dex"], e["jogos"], e["curado_comp"], e["curado_hist"],
              e["tipo1"], e["tipo2"], e["forma_comp"], e["forma_hist"],
              e["hab1"], e["hab2"], e["hab_oculta"], e["hab1_gen"],
              e["hab2_gen"], e["hab_oculta_gen"], cstr(e["nome"]),
              build_init(e["comp"]), build_init(e["hist"])))
    w("};\n\n")

    w("const int FORMAS_FULL_COUNT = %d;\n\n" % len(formas))
    w("const FormaFull FORMAS_FULL[] = {\n")
    for f in formas:
        if f["clonavel"]:
            binit = build_init(f["build"])
        else:
            binit = "{0,0,0,0,0,0,0,{0,0,0,0},{0,0,0,0,0,0},{0,0,0,0,0,0},0,0,\"\",\"\"}"
        w("    {%d,%d,%d,%s,%s,%s},\n" % (
            f["dex"], f["jogos"], f["clonavel"], cstr(f["nome"]),
            cstr(f["jogos_txt"]), binit))
    w("};\n\n")

    # learnsets (empacotados: id | flags<<13; flags com 8 bits, u32)
    offsets = [0]
    total = 0
    for dex in range(1, 1026):
        total += len(learn_union[dex])
        offsets.append(total)
    offsets.append(total)  # LEARN_OFFSET[1026]
    w("const u32 LEARN_OFFSET[1027] = {\n")
    for i in range(0, 1027, 12):
        w("    %s\n" % ", ".join(str(o) for o in offsets[i:i + 12]) + ",")
    w("};\n\n")
    w("const u32 LEARN_TOTAL = %d;\n\n" % total)
    w("const u32 LEARN_MOVES[] = {\n")
    n = 0
    for dex in range(1, 1026):
        for mid, flags in learn_union[dex]:
            w("    %d,%s" % (mid | (flags << 13),
                             "\n" if n % 12 == 11 else " "))
            n += 1
    w("};\n\n")

    w("const u16 MOVE_NOME_EXTRA_MAX = %d;\n\n" % move_nome_extra_max)
    w("const char* const MOVE_NOME_EXTRA[] = {\n")
    for mid in range(622, move_nome_extra_max + 1):
        nome = move_nome_extra.get(mid)
        w("    %s,%s" % (cstr(nome) if nome else "0",
                         "\n" if (mid - 622) % 4 == 3 else " "))
    w("};\n\n")
    w("const char* full_move_name(u16 move) {\n")
    w("    const char* n;\n")
    w("    if (move == 0) return \"-\";\n")
    w("    n = move_get_name(move);\n")
    w("    if (n != NULL && strncmp(n, \"Golpe #\", 7) != 0) return n;\n")
    w("    if (move >= 622 && move <= MOVE_NOME_EXTRA_MAX) {\n")
    w("        n = MOVE_NOME_EXTRA[move - 622];\n")
    w("        if (n != NULL) return n;\n")
    w("    }\n")
    w("    return move_get_name(move);\n")
    w("}\n\n")

    # nomes de habilidades (tabela de referencia completa)
    w("static const struct { u16 id; const char* nome; } HAB_EXTRA[] = {\n")
    for hid, nome in sorted(hab_extra.items()):
        w("    {%d,%s},\n" % (hid, cstr(nome)))
    w("};\n\n")
    w("const char* full_ability_name(u16 ability) {\n")
    w("    const char* n;\n")
    w("    size_t i;\n")
    w("    n = ability_get_name(ability);\n")
    w("    if (n != NULL && strcmp(n, \"Ability\") != 0) return n;\n")
    w("    for (i = 0; i < sizeof(HAB_EXTRA) / sizeof(HAB_EXTRA[0]); i++)\n")
    w("        if (HAB_EXTRA[i].id == ability) return HAB_EXTRA[i].nome;\n")
    w("    return ability_get_name(ability);\n")
    w("}\n\n")

    w("const int ITENS_EDIT_COUNT = %d;\n\n" % len(itens_edit))
    w("const ItemEdit ITENS_EDIT[] = {\n")
    for it in itens_edit:
        w("    {%d,%d,%s},\n" % (it["id"], it["jogos"], cstr(it["nome"])))
    w("};\n\n")

    # primeira geracao de cada habilidade (indice = ability id)
    max_hab = max(hab_first_gen) if hab_first_gen else 0
    w("/* Primeira geracao de cada habilidade (indice = ability id;\n")
    w(" * 0 = desconhecido/vitrine). Fonte: coluna geracao de\n")
    w(" * habilidades.csv (pksmfull). */\n")
    w("static const u8 HAB_FIRST_GEN[%d] = {\n" % (max_hab + 1))
    for i in range(0, max_hab + 1, 16):
        w("    %s\n" % ", ".join(
            str(hab_first_gen.get(j, 0)) for j in range(i, min(i + 16, max_hab + 1))) + ",")
    w("};\n\n")

    # formas com indice numerico confirmado -> jogos por geracao
    w("/* (dex, forma, jogos) das formas com indice numerico\n")
    w(" * confirmado (Rotom 1-5, Therian 1). Outras formas: indice\n")
    w(" * nao confirmado -> build_legal_em_gen retorna 0 (vitrine). */\n")
    w("static const struct { u16 dex; u8 forma; u8 jogos; } FORM_GEN[] = {\n")
    for dex, forma, jogos in sorted(form_gen):
        w("    {%d,%d,%d},\n" % (dex, forma, jogos))
    w("};\n\n")

    # learnset das formas (golpes exclusivos da forma)
    w("/* Learnset das formas com pokemon_id proprio (Rotom-Wash,\n")
    w(" * Landorus-Therian): golpes que so a forma aprende (ex.:\n")
    w(" * Hydro Pump do Wash Rotom). build_legal_em_gen() consulta\n")
    w(" * esta tabela quando o golpe nao esta no learnset da especie. */\n")
    w("static const struct { u16 dex; u8 forma; u16 move; u8 flags; }\n")
    w("    FORM_LEARN[] = {\n")
    for dex, forma, mid, flags in form_learn:
        w("    {%d,%d,%d,%d},\n" % (dex, forma, mid, flags))
    w("};\n\n")

    w("int learn_flags(u16 dex, u16 move) {\n")
    w("    u32 start, end, i;\n")
    w("    if (dex < 1 || dex > 1025 || move == 0) return 0;\n")
    w("    start = LEARN_OFFSET[dex];\n")
    w("    end = LEARN_OFFSET[dex + 1];\n")
    w("    for (i = start; i < end; i++) {\n")
    w("        u32 entry = LEARN_MOVES[i];\n")
    w("        if ((u16)(entry & 0x1FFF) == move)\n")
    w("            return (int)((entry >> 13) & 0xFF);\n")
    w("    }\n")
    w("    return 0;\n")
    w("}\n\n")

    w("int habilidade_legal_em_gen(u16 ability, int gen) {\n")
    w("    u8 first;\n")
    w("    if (gen < 1 || gen > 7) return 0;\n")
    w("    if (ability == 0) return 1;\n")
    w("    if (ability >= sizeof(HAB_FIRST_GEN) / sizeof(HAB_FIRST_GEN[0]))\n")
    w("        return 0;\n")
    w("    first = HAB_FIRST_GEN[ability];\n")
    w("    if (first == 0) return 0;\n")
    w("    return first <= gen;\n")
    w("}\n\n")

    w("int build_legal_em_gen(const BuildPokemon* b, int gen) {\n")
    w("    u8 bit;\n")
    w("    int i;\n")
    w("    size_t k;\n")
    w("    if (b == NULL || gen < 1 || gen > 7) return 0;\n")
    w("    bit = (u8)(1u << (gen - 1));\n")
    w("    if (b->species < 1 || b->species > 1025) return 0;\n")
    w("    if ((ESPECIES_FULL[b->species - 1].jogos & bit) == 0) return 0;\n")
    w("    if (b->form != 0) {\n")
    w("        int ok = 0;\n")
    w("        for (k = 0; k < sizeof(FORM_GEN) / sizeof(FORM_GEN[0]); k++) {\n")
    w("            if (FORM_GEN[k].dex == b->species &&\n")
    w("                    FORM_GEN[k].forma == b->form) {\n")
    w("                ok = (FORM_GEN[k].jogos & bit) != 0;\n")
    w("                break;\n")
    w("            }\n")
    w("        }\n")
    w("        if (!ok) return 0;\n")
    w("    }\n")
    w("    for (i = 0; i < 4; i++) {\n")
    w("        u16 mv = b->moves[i];\n")
    w("        int fl;\n")
    w("        if (mv == 0) continue;\n")
    w("        fl = learn_flags(b->species, mv);\n")
    w("        if (fl == 0 && b->form != 0) {\n")
    w("            for (k = 0; k < sizeof(FORM_LEARN) /\n")
    w("                    sizeof(FORM_LEARN[0]); k++) {\n")
    w("                if (FORM_LEARN[k].dex == b->species &&\n")
    w("                        FORM_LEARN[k].forma == b->form &&\n")
    w("                        FORM_LEARN[k].move == mv) {\n")
    w("                    fl = FORM_LEARN[k].flags;\n")
    w("                    break;\n")
    w("                }\n")
    w("            }\n")
    w("        }\n")
    w("        if (fl == 0 || (fl & bit) == 0) return 0;\n")
    w("    }\n")
    w("    if (gen >= 3) {\n")
    w("        if (b->ability != 0 && !habilidade_legal_em_gen(b->ability, gen))\n")
    w("            return 0;\n")
    w("        if (b->ability_slot == 2 && gen < 5) return 0;\n")
    w("    }\n")
    w("    if (gen == 1) {\n")
    w("        if (b->item != 0) return 0;\n")
    w("    } else if (b->item != 0) {\n")
    w("        int ok = 0;\n")
    w("        for (k = 0; k < (size_t)ITENS_EDIT_COUNT; k++) {\n")
    w("            if (ITENS_EDIT[k].id == b->item) {\n")
    w("                ok = (ITENS_EDIT[k].jogos & bit) != 0;\n")
    w("                break;\n")
    w("            }\n")
    w("        }\n")
    w("        if (!ok) return 0;\n")
    w("    }\n")
    w("    return 1;\n")
    w("}\n")
    Path(path).write_text("".join(out), encoding="utf-8")


# ------------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--report", default=None)
    args = ap.parse_args()
    report_path = args.report or str(PROJ / "tools" /
                                     "gerar_listas_full_report.json")

    print("Carregando CSVs do pksmfull...")
    d = carregar()
    esp_by_dex = {int(r["dex"]): r for r in d["especies"]}
    assert len(esp_by_dex) == 1025, len(esp_by_dex)
    comp_v1 = {}
    comp_all = defaultdict(list)
    for r in d["comp"]:
        comp_all[int(r["dex"])].append(r)
        if r["variacao"] == "1":
            comp_v1[int(r["dex"])] = r
    hist_by_dex = {int(r["dex"]): r for r in d["hist"]}
    assert len(comp_v1) == 1025 and len(hist_by_dex) == 1025
    hab_id_map = d["hab_id"]
    # habilidades.csv: linha N = ID N (verificado contra habilidades_ids)
    hab_por_id = {}
    for i, r in enumerate(d["habilidades"]):
        hab_por_id[i + 1] = r["habilidade"]
    for nome, hid in hab_id_map.items():
        if hab_por_id.get(hid) != nome:
            aviso("habilidades_ids.csv diverge de habilidades.csv: "
                  "%s id %d" % (nome, hid))
    # primeira geracao de cada habilidade (nome -> gen; id -> gen)
    hab_gen_nome = carregar_hab_primeira_geracao(d)
    hab_first_gen = {}
    for nome, hid in hab_id_map.items():
        g = hab_gen_nome.get(nome, 0)
        if g:
            hab_first_gen[hid] = g
        else:
            aviso("habilidade '%s' (id %d) sem geracao de estreia em "
                  "habilidades.csv" % (nome, hid))
    for nome, g in hab_gen_nome.items():
        if nome not in hab_id_map:
            aviso("habilidade '%s' em habilidades.csv sem ID em "
                  "habilidades_ids.csv" % nome)

    print("Carregando veekun (learnsets + genero + golpes)...")
    learn, gender, move_info, move_ident = carregar_veekun()

    print("Processando builds (correcao de legalidade)...")
    especies = []
    n_trocas_golpes = 0
    for dex in range(1, 1026):
        esp = esp_by_dex[dex]
        c = processar_build(comp_v1[dex], esp, learn, gender[dex],
                            move_info, hab_id_map, "competitiva")
        h = processar_build(hist_by_dex[dex], esp, learn, gender[dex],
                            move_info, hab_id_map, "historia")
        n_trocas_golpes += c["golpes_trocados"] + h["golpes_trocados"]
        # habilidades da especie base (IDs)
        def hab_id_nome(nome):
            return hab_id_map.get(nome, 0) if nome else 0

        def hab_gen_nome_fn(nome):
            return hab_gen_nome.get(nome, 0) if nome else 0
        for slot_nome in (esp["hab1"], esp["hab2"], esp["hab_oculta"]):
            if slot_nome and slot_nome not in hab_gen_nome:
                aviso("dex %d (%s): habilidade '%s' sem geracao de "
                      "estreia em habilidades.csv" % (dex, esp["nome"],
                                                      slot_nome))
        especies.append({
            "dex": dex,
            "jogos": jogos_para_mask7(comp_v1[dex]["jogos"], dex),
            "curado_comp": c["curado"],
            "curado_hist": h["curado"],
            "tipo1": tipo_idx(esp["tipo1"]),
            "tipo2": (tipo_idx(esp["tipo2"]) if esp["tipo2"] else 0xFF),
            "forma_comp": c["forma"],
            "forma_hist": h["forma"],
            "hab1": hab_id_nome(esp["hab1"]),
            "hab2": hab_id_nome(esp["hab2"]),
            "hab_oculta": hab_id_nome(esp["hab_oculta"]),
            "hab1_gen": hab_gen_nome_fn(esp["hab1"]),
            "hab2_gen": hab_gen_nome_fn(esp["hab2"]),
            "hab_oculta_gen": hab_gen_nome_fn(esp["hab_oculta"]),
            "nome": esp["nome"],
            "comp": c, "hist": h,
        })

    print("Processando formas...")
    formas = []
    form_gen = []  # (dex, forma_idx, jogos7) p/ FORM_GEN em listas_full.c
    n_formas_clonaveis = 0
    n_formas_puladas = 0
    for f in d["formas"]:
        dex = int(f["especie_dex"])
        mask = jogos_forma_para_mask(f["jogos"])
        csv_vitrine = (f["injetavel_ou_vitrine"] == "vitrine")
        if csv_vitrine:
            mask = 0
        elif mask == 0:
            aviso("forma %s (dex %d): CSV diz injetavel mas o parse de "
                  "jogos '%s' deu mascara 0 -> usando Gen6+Gen7"
                  % (f["forma"], dex, f["jogos"]))
            mask = GEN_BIT[6] | GEN_BIT[7]
        fn_idx = _forma_numero(f["forma"], dex)
        if fn_idx > 0:
            form_gen.append((dex, fn_idx, mask))
        # build existente para (dex, forma)?
        build = None
        for r in comp_all[dex] + [hist_by_dex[dex]]:
            if int(r["forma"]) == _forma_numero(f["forma"], dex):
                build = r
                break
        # duplica a entrada da especie? (comp ou hist ja tem essa forma)
        ent = especies[dex - 1]
        if _forma_numero(f["forma"], dex) in (ent["forma_comp"],
                                              ent["forma_hist"]):
            n_formas_puladas += 1
            continue
        clonavel = 0
        bproc = None
        if build is not None and mask != 0:
            esp = esp_by_dex[dex]
            bproc = processar_build(build, esp, learn, gender[dex],
                                    move_info, hab_id_map,
                                    "forma:" + f["forma"])
            clonavel = 1
            n_formas_clonaveis += 1
        formas.append({
            "dex": dex, "jogos": mask,
            "clonavel": clonavel, "nome": f["forma"],
            "jogos_txt": f["jogos"],
            "build": bproc,
        })

    print("Montando learnsets da tela de edicao...")
    learn_union = {}
    move_nome_extra = {}
    n_podados = 0        # so Colosseum/XD (12/13) ou grupos JP (28/29)
    n_restaurados = 0    # Gen 1-5, sem flag Gen 6/7 (voltaram p/ a lista)
    n_later = 0          # so LGPE (19) / Gen 8+ (20+) -> MOVE_LATER
    entradas_por_gen = {g: 0 for g in range(1, 8)}
    for dex in range(1, 1026):
        vg_por_move = learn[dex]["vg_por_move"]
        lst = []
        for mid in sorted(learn[dex]["all"],
                          key=lambda m: nome_exibicao(move_ident.get(m, ""))):
            flags = 0
            for g in range(1, 8):
                if mid in learn[dex]["gen%d" % g]:
                    flags |= GEN_BIT[g]
            if flags == 0:
                if any(vg >= VG_LATER_MIN
                       for vg in vg_por_move.get(mid, ())):
                    flags = MOVE_LATER
                    n_later += 1
                else:
                    # golpe so de Colosseum/XD ou so dos grupos JP:
                    # nao e aprendido em nenhum save do app
                    n_podados += 1
                    continue
            else:
                for g in range(1, 8):
                    if flags & GEN_BIT[g]:
                        entradas_por_gen[g] += 1
                if not (flags & (GEN_BIT[6] | GEN_BIT[7])):
                    n_restaurados += 1
            lst.append((mid, flags))
            if mid >= 622:
                move_nome_extra[mid] = nome_exibicao(
                    move_ident.get(mid, ""))
        learn_union[dex] = lst
    move_nome_extra_max = max(move_nome_extra) if move_nome_extra else 621
    print("   golpes Gen 1-5 restaurados: %d | so LGPE/Gen 8+ (LATER): "
          "%d | podados (so Colosseum/XD/JP): %d"
          % (n_restaurados, n_later, n_podados))

    print("Montando itens da tela de edicao...")
    itens_edit = []
    for r in d["itens"]:
        nome = r["item"]
        iid = d["item_id"].get(nome)
        if iid is None:
            continue  # sem ID confirmado -> fora (vitrine por padrao)
        if "segur" in (r["observacao"] or "") and "o item segur" not in (r["observacao"] or ""):
            continue  # key item / nao seguravel
        if "Key item" in (r["observacao"] or ""):
            continue
        mask = jogos_item_para_mask(r["jogos"], nome)
        itens_edit.append({"id": iid, "jogos": mask, "nome": nome})
    itens_edit.sort(key=lambda x: x["nome"])
    # "Nenhum" e opcao da UI (id 0), nao entra na tabela.

    # nomes de habilidades (tabela completa de referencia; o lookup em
    # full_ability_name tenta database.c primeiro e cai aqui)
    hab_extra = dict(hab_por_id)

    print("Emitindo listas_full.h/.c...")
    emitir_header(PROJ / "source" / "listas_full.h")
    form_learn = calcular_form_learn()
    emitir_c(PROJ / "source" / "listas_full.c", especies, formas,
             learn_union, move_nome_extra, move_nome_extra_max,
             itens_edit, hab_extra, hab_first_gen, form_gen, form_learn)

    print("Verificando builds contra build_legal_em_gen (Gen 6/7)...")
    item_jogos = {it["id"]: it["jogos"] for it in itens_edit}
    form_gen_map = {(dx, fm): jg for dx, fm, jg in form_gen}
    learn_flags_py = {dx: dict(learn_union[dx]) for dx in range(1, 1026)}
    form_learn_py = {(dx, fm, mv): fl
                     for dx, fm, mv, fl in form_learn}

    def hab_legal_py(ability, gen):
        if ability == 0:
            return True
        first = hab_first_gen.get(ability, 0)
        return first != 0 and first <= gen

    def build_legal_py(b, gen):
        """Espelho em Python de build_legal_em_gen() (listas_full.c)."""
        bit = GEN_BIT[gen]
        if b["dex"] < 1 or b["dex"] > 1025:
            return False
        if not (especies[b["dex"] - 1]["jogos"] & bit):
            return False
        if b["forma"] != 0:
            jg = form_gen_map.get((b["dex"], b["forma"]))
            if jg is None or not (jg & bit):
                return False
        lf = learn_flags_py[b["dex"]]
        for mv in b["moves"]:
            if mv == 0:
                continue
            fl = lf.get(mv, 0)
            if fl == 0 and b["forma"] != 0:
                fl = form_learn_py.get((b["dex"], b["forma"], mv), 0)
            if not (fl & bit):
                return False
        if gen >= 3:
            if b["ability"] != 0 and not hab_legal_py(b["ability"], gen):
                return False
            if b["ability_slot"] == 2 and gen < 5:
                return False
        if gen == 1:
            if b["item"] != 0:
                return False
        elif b["item"] != 0:
            jg = item_jogos.get(b["item"])
            if jg is None or not (jg & bit):
                return False
        return True

    n_builds_ok = 0
    n_builds_falha = 0
    itens_sem_id = Counter()
    for e in especies:
        for b, lista in ((e["comp"], "competitiva"),
                         (e["hist"], "historia")):
            if b["item"] != 0 and b["item"] not in item_jogos:
                itens_sem_id[(b["item"], b["item_nome"])] += 1
            for gen in (6, 7):
                if not (e["jogos"] & GEN_BIT[gen]):
                    continue
                if build_legal_py(b, gen):
                    n_builds_ok += 1
                else:
                    n_builds_falha += 1
                    aviso("build %s dex %d (%s) FALHA em "
                          "build_legal_em_gen gen %d"
                          % (lista, e["dex"], e["nome"], gen))
    for f in formas:
        if f["clonavel"] and f["build"] is not None:
            b = f["build"]
            for gen in (6, 7):
                if not (f["jogos"] & GEN_BIT[gen]):
                    continue
                if build_legal_py(b, gen):
                    n_builds_ok += 1
                else:
                    n_builds_falha += 1
                    aviso("build forma %s dex %d FALHA em "
                          "build_legal_em_gen gen %d"
                          % (f["nome"], f["dex"], gen))
    if itens_sem_id:
        aviso("itens de builds sem ID em ITENS_EDIT: %s"
              % sorted(itens_sem_id.items()))
    print("   builds verificados OK: %d | falhas: %d"
          % (n_builds_ok, n_builds_falha))

    # contagens e relatorio
    esp_por_gen = {g: sum(1 for e in especies if e["jogos"] & GEN_BIT[g])
                   for g in range(1, 8)}
    formas_por_gen = {g: sum(1 for f in formas if f["jogos"] & GEN_BIT[g])
                      for g in range(1, 8)}
    formas_clon_por_gen = {g: sum(1 for f in formas
                                  if f["clonavel"]
                                  and (f["jogos"] & GEN_BIT[g]))
                           for g in range(1, 8)}
    itens_por_gen = {g: sum(1 for i in itens_edit
                            if i["jogos"] & GEN_BIT[g])
                     for g in range(1, 8)}
    hab_por_gen = Counter(hab_gen_nome.values())
    total_learn = sum(len(v) for v in learn_union.values())
    report = {
        "especies": 1025,
        "especies_injetaveis_gen6": esp_por_gen[6],
        "especies_injetaveis_gen7": esp_por_gen[7],
        "especies_vitrine": sum(1 for e in especies if e["jogos"] == 0),
        "especies_clonaveis_por_geracao": esp_por_gen,
        "especies_vitrine_por_geracao": {
            g: 1025 - esp_por_gen[g] for g in range(1, 8)},
        "builds_curados_comp": sum(e["curado_comp"] for e in especies),
        "builds_curados_hist": sum(e["curado_hist"] for e in especies),
        "golpes_trocados_total": n_trocas_golpes,
        "builds_verificados_ok_gen6_7": n_builds_ok,
        "builds_verificados_falha_gen6_7": n_builds_falha,
        "formas_total_csv": len(d["formas"]),
        "formas_emitidas": len(formas),
        "formas_clonaveis": n_formas_clonaveis,
        "formas_puladas_duplicadas": n_formas_puladas,
        "formas_com_jogos_por_geracao": formas_por_gen,
        "formas_clonaveis_por_geracao": formas_clon_por_gen,
        "form_learn_entradas": len(form_learn),
        "learnset_total_entradas": total_learn,
        "learnset_media_por_especie": round(total_learn / 1025, 1),
        "learnset_entradas_por_geracao": entradas_por_gen,
        "learnset_restaurados_gen1_5": n_restaurados,
        "learnset_move_later_somente": n_later,
        "learnset_podados_so_colosseum_xd_jp": n_podados,
        "move_nome_extra_max_id": move_nome_extra_max,
        "itens_editaveis": len(itens_edit),
        "itens_editaveis_gen6": itens_por_gen[6],
        "itens_editaveis_gen7": itens_por_gen[7],
        "itens_editaveis_por_geracao": itens_por_gen,
        "habilidades_extra": len(hab_extra),
        "habilidades_primeira_geracao": {
            "gen%d" % g: hab_por_gen.get(g, 0) for g in range(1, 10)},
        "fontes": {
            "veekun_path": "~/workspace/.pokeapi_cache/veekun/",
            "version_groups_por_geracao": {
                "gen%d" % g: sorted(VG_GEN[g]) for g in range(1, 8)},
            "version_groups_excluidos": {
                "28": "red-green-japan (so JP)",
                "29": "blue-japan (so JP)",
                "12": "colosseum (GameCube, nao GBA VC)",
                "13": "xd (GameCube, nao GBA VC)",
                "19": "lets-go-pikachu-lets-go-eevee (Switch, nao 3DS)"},
            "caps_dex_por_geracao": CAP_DEX,
        },
        "nota_gen1_3_split": "Em Gen 1-3 o golpe e fisico ou especial "
            "PELO TIPO (ex.: Fire sempre especial, Normal sempre "
            "fisico); o split fisico/especial por golpe so existe a "
            "partir de Gen 4. Isso nao muda os dados (golpe e golpe), "
            "mas as builds de Gen 1-3 devem ser lidas com essa regra; "
            "a substituicao de golpes do gerador prefere mesmo tipo "
            "(a classe de dano pre-Gen 4 e derivada do tipo).",
        "mudancas_versao": [
            "Mascaras JOGO_GEN6=0x01/JOGO_GEN7=0x02 substituidas por "
            "JOGO_GEN1..GEN7 = 0x01/0x02/0x04/0x08/0x10/0x20/0x40.",
            "MOVE_LEGAL_GEN1..GEN7 = 0x01..0x40; MOVE_LATER = 0x80 "
            "(antes 0x04) e so quando o golpe e aprendido SOMENTE em "
            "LGPE/Gen 8+.",
            "ITEM_GEN1..GEN7 = 0x01..0x40.",
            "LEARN_MOVES passa de u16 para u32 (flags com 8 bits, "
            "bits 13-20; empacotamento move_id | (flags << 13) "
            "inalterado). main.c ainda le como u16 — a UI precisa "
            "trocar para u32 (ver listas_full.h).",
            "EspecieFull ganha hab1_gen/hab2_gen/hab_oculta_gen "
            "(primeira geracao da habilidade, 0 = desconhecido).",
            "Novas funcoes: learn_flags(), habilidade_legal_em_gen(), "
            "build_legal_em_gen() (ver listas_full.h).",
            "Golpes Gen 1-5 restaurados no learnset (antes podados: "
            "3.003); golpes so de Colosseum/XD/JP podados.",
            "Formas: mascara de 7 bits por geracao de estreia "
            "(Megas Gen 6+7 — antes so Gen 6 no parse antigo).",
            "Itens: mascara de 7 bits; bits Gen 2/3 so com "
            "equivalente confirmado (ITENS_GEN2_3).",
            "Tabela FORM_LEARN (golpes exclusivos da forma, ex.: "
            "Hydro Pump do Wash Rotom) consultada por "
            "build_legal_em_gen().",
            "Caminho veekun corrigido no docstring: "
            "~/workspace/.pokeapi_cache/veekun/.",
        ],
        "nao_validado": [
            "Itens Gen 1/2 sem ID: nenhum item de estreia Gen 1 "
            "(13 boosters de tipo) e varios de Gen 2 tem ID em "
            "referencia/itens_ids.csv (65 IDs) — ITENS_EDIT tem 0 "
            "itens Gen 1, 8 Gen 2 e 14 Gen 3 (de 62). Para cobrir "
            "Gen 2/3 no editor, itens_ids.csv precisa ganhar os IDs "
            "nacionais desses itens (dado do core/database.c, nao "
            "inventado aqui).",
            "Equivalencia Gen 2/3 dos itens (ITENS_GEN2_3): baseada "
            "na coluna jogos de itens.csv + dados dos jogos; falta "
            "confirmar contra a conversao nacional->G2/G3 do "
            "PKSM-Core (agente do shim).",
            "Existencia de especies em Gen 1-5 por cap de dex "
            "(National Dex), nao por dados de encontro de cada jogo; "
            "lendarios de evento contam como existentes (o PKSM "
            "injeta como ja fazia em Gen 6/7).",
            "Indices numericos de forma confirmados so para Rotom "
            "1-5 e Therian 1: outras formas (Megas etc.) retornam "
            "vitrine em build_legal_em_gen() ate o indice ser "
            "confirmado (core/PKHeX). Nenhum build enviado usa "
            "essas formas (so (645,1) Therian).",
            "Golpes exclusivos de forma (ex.: Hydro Pump do Wash "
            "Rotom) NAO entram na tabela LEARN da especie (tela de "
            "edicao); so build_legal_em_gen() os conhece (FORM_LEARN).",
            "Exemplo da tarefa ('Cursed Body so Gen 7') diverge da "
            "fonte: habilidades.csv traz Cursed Body como Gen V — "
            "usado o CSV (fonte citada).",
            "Nao testado em 3DS real; compilacao checada so com "
            "tools/check_sintaxe.sh (stubs).",
        ],
        "correcoes": LOG,
        "avisos": AVISOS,
    }
    with open(report_path, "w", encoding="utf-8") as fh:
        json.dump(report, fh, indent=2, ensure_ascii=False)
    print("OK. Especies: 1025 (por gen: %s; vitrine total: %d)" %
          (esp_por_gen, sum(1 for e in especies if e["jogos"] == 0)))
    print("Golpes trocados: %d | Formas: %d emitidas, %d clonavels, "
          "%d puladas | Itens editaveis: %d | Learnset: %d entradas" % (
              n_trocas_golpes, len(formas), n_formas_clonaveis,
              n_formas_puladas, len(itens_edit), total_learn))
    print("Relatorio: %s" % report_path)
    print("Correcoes: %d | Avisos: %d" % (len(LOG), len(AVISOS)))


def _forma_numero(forma_nome, dex):
    """Indice numerico da forma no jogo (alternativeForm), quando
    conhecido: formas do Rotom (1-5) e formas Terianas (1). Demais
    formas: -1 (indice nao confirmado -> forma so de vitrine)."""
    if dex == 479:
        return {"Heat Rotom": 1, "Wash Rotom": 2, "Frost Rotom": 3,
                "Fan Rotom": 4, "Mow Rotom": 5}.get(forma_nome, -1)
    if forma_nome == "Therian Forme" and dex in (641, 642, 645):
        return 1
    return -1


# pokemon_id (veekun) das formas com build no CSV, para o learnset
# da forma (ex.: Hydro Pump so existe no learnset do Wash Rotom).
FORM_POKEMON = {(479, 2): 10009, (645, 1): 10021}


if __name__ == "__main__":
    main()

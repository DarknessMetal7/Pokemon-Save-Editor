#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera source/listas_full.c/.h do Pokemon Save Editor V2 (PKSM-Core):
TODOS os 1025 Pokemon (Gens 1-9) com builds semi-prontos para
competitivo (variacao 1 do pksmfull) + historia, formas, learnsets
Gen 6/7 para a tela de edicao e itens para a tela de edicao.

Fontes (todas citadas; nenhuma inventada):
  - ~/workspace/pokemon-save-editor-pksmfull/data/: especies.csv
    (1025 especies, tipos, habilidades), formas.csv (290 formas),
    lista_competitiva.csv (5125 = 1025 x 5 variacoes; usa-se a
    variacao 1), lista_historia.csv (1025), itens.csv (238 itens),
    natures.csv (25), habilidades.csv (314).
  - .../referencia/: moves.csv (golpes 1-621), habilidades_ids.csv
    (habilidade -> ID), itens_ids.csv (item -> ID).
  - ~/.pokeapi_cache/veekun/*.csv (CSVs da PokeAPI): pokemon_moves.csv
    (learnset por grupo de versao — Gen 6 = x-y (15) e
    omega-ruby-alpha-sapphire (16); Gen 7 = sun-moon (17) e
    ultra-sun-ultra-moon (18)), pokemon_species.csv (gender_rate e
    cadeia evolutiva), pokemon_evolution.csv, pokemon.csv (formas),
    moves.csv (tipo, classe, poder), types.csv, version_groups.csv.
    IMPORTANTE: a legalidade usa a UNIAO DA CADEIA EVOLUTIVA — golpes
    de ovo/level-up/TM de uma pre-evolucao valem para a forma evoluida
    (a PokeAPI lista golpes de ovo so na forma base que nasce do ovo;
    sem a uniao, Wish do Vaporeon/Umbreon e Extreme Speed do
    Dragonite pareceriam ilegais).

Regras de legalidade aplicadas (REGRA GERAL 2026-12-04 23:39):
  - Golpes: cada build so usa golpes que a especie aprende de verdade
    nos jogos em que ela e injetavel (Gen 6+Gen 7 para especies
    XY/ORAS/SM/USUM; so Gen 7 para especies SM/USUM; learnset mais
    recente para especies vitrine). Golpe ilegal e SUBSTITUIDO por um
    golpe legal (preferencia: mesmo tipo e mesma classe de dano, depois
    mesmo tipo, depois mesma classe, depois menor ID) — nunca mantido.
    Especies com menos de 4 golpes legais completam com 0 (slot vazio).
  - Habilidade: o slot V2 (0=hab1, 1=hab2, 2=oculta) e derivado do NOME
    da habilidade do CSV contra hab1/hab2/oculta de especies.csv (o
    campo habilidade_slot do CSV nao e confiavel: builds gerados sempre
    trazem 1). Habilidade impossivel para a especie vira hab1 (slot 0).
  - Genero: 'padrao' resolvido pelo gender_rate da especie
    (-1 -> 2 sem genero, 0 -> 0 macho, 8 -> 1 femea, resto -> 0 macho).
    Genero explicito impossivel (ex.: macho numa especie so-femea)
    e corrigido. Genero 0/1/2 e o que o shim V2 aceita (sem "padrao").
  - Itens: so os 15 itens dos CSVs (todos existem em Gen 6/7).
  - Injetavel/vitrine: da coluna jogos/injetavel dos CSVs; o app decide
    por jogo carregado (Gen 6 ou Gen 7) em tempo de execucao.
  - Formas: entradas proprias com info; clonavel SOMENTE quando existe
    build no CSV para (dex, forma) e a forma nao duplica a entrada da
    especie (ex.: Rotom-Wash v3). Sem indice de forma confirmado, a
    forma fica so de vitrine (inconfirmado = vitrine por padrao).
  - Nada aqui e "curado" alem dos 30+30 builds curados do pksmfull
    (que entram intactos, salvo as correcoes de legalidade acima).

Saidas:
  - source/listas_full.h e source/listas_full.c (dados embutidos,
    incluindo as tabelas de nomes extras para golpes >= 622 e
    habilidades que faltam em database.c)
  - tools/gerar_listas_full_report.json (contagens + todas as correcoes)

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

VG_GEN6 = {15, 16}   # x-y, omega-ruby-alpha-sapphire
VG_GEN7 = {17, 18}   # sun-moon, ultra-sun-ultra-moon
VG_LATEST_CAP = 30   # legends-za (mesmo limite do gerar_dados.py)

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
    """'XY/ORAS/SM/USUM' -> 3; 'SM/USUM' -> 2; 'nenhum...' -> 0."""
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


def jogos_forma_para_mask(jogos):
    """Parse do campo jogos de formas.csv. 'em diante' = existe desde
    uma geracao anterior e continua em Gen 6/7. Gen 8/9 = 0."""
    if not jogos:
        return 0
    if "em diante" in jogos:
        return 3
    if ("Gen 8" in jogos or "Gen 9" in jogos or "SwSh" in jogos
            or "Legends: Arceus" in jogos or "Legends: Z-A" in jogos
            or "Champions" in jogos or "SV (" in jogos):
        return 0
    mask = 0
    if "XY" in jogos or "ORAS" in jogos or "Gen 6" in jogos:
        mask |= 1
    if "SM" in jogos or "USUM" in jogos or "Gen 7" in jogos:
        mask |= 2
    return mask


def jogos_item_para_mask(jogos):
    """Itens: 'Gen N (...)' = geracao de estreia; o item continua nos
    jogos seguintes. Gen 8/9 = so vitrine."""
    if not jogos:
        return 0
    m = re.search(r"Gen (\d+)", jogos)
    if not m:
        return 0
    gen = int(m.group(1))
    if gen >= 8:
        return 0
    if gen <= 6:
        return 3
    return 2  # Gen 7: so Gen 7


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
      learn[dex] = {'gen6','gen7','all','recente','vg_recente',
                    'vg_por_move'}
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
        gen6, gen7, allm = set(), set(), set()
        por_vg = defaultdict(set)
        vg_por_move = defaultdict(set)
        for anc in cadeia(dex):
            for mid, vgs in bruto.get(anc, {}).items():
                allm.add(mid)
                vg_por_move[mid] |= vgs
                for vg in vgs:
                    por_vg[vg].add(mid)
                    if vg in VG_GEN6:
                        gen6.add(mid)
                    if vg in VG_GEN7:
                        gen7.add(mid)
        # learnset mais recente (ordem <= 30 = Legends: Z-A)
        cands = [g for g in por_vg
                 if vg_ordem.get(g, 99) <= VG_LATEST_CAP]
        vg = max(cands, key=lambda g: vg_ordem.get(g, 99)) if cands \
            else max(por_vg, key=lambda g: vg_ordem.get(g, 99))
        learn[dex] = {"gen6": gen6, "gen7": gen7, "all": allm,
                      "recente": set(por_vg[vg]), "vg_recente": vg,
                      "vg_max": vg, "vg_por_move": dict(vg_por_move)}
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
 * learnsets Gen 6/7 para a tela de edicao e itens para a tela de
 * edicao. Fontes e regras de legalidade: ver o gerador.
 * ASCII: sem acentos em nenhuma string. */
#pragma once

#include <3ds.h>
#include "listas.h"

/* Jogos de 3DS (bitmask). */
#define JOGO_GEN6 0x01
#define JOGO_GEN7 0x02

/* Legalidade de golpe no learnset (bitmask). */
#define MOVE_LEGAL_GEN6 0x01
#define MOVE_LEGAL_GEN7 0x02
#define MOVE_LATER 0x04  /* aprendido so em jogo posterior (vitrine) */

/* Jogos em que o item existe (bitmask). */
#define ITEM_GEN6 0x01
#define ITEM_GEN7 0x02

extern const char* const TIPO_NOMES[18];

/* Uma especie (entrada da lista). `jogos` diz em quais jogos de 3DS
 * ela e injetavel (0 = so de vitrine). Os builds sao semi-prontos
 * para competitivo (comp = variacao 1 do pksmfull) e historia. A
 * habilidade efetiva do clone vem do slot (ver listas.h). hab1/hab2/
 * hab_oculta sao os IDs das habilidades da especie BASE (0 = nao
 * tem); para builds com forma != 0, a habilidade da forma e a do
 * proprio build. */
typedef struct {
    u16 dex;
    u8 jogos;
    u8 curado_comp;
    u8 curado_hist;
    u8 tipo1, tipo2;   /* indices em TIPO_NOMES; tipo2 = 0xFF sem tipo 2 */
    u8 forma_comp;
    u8 forma_hist;
    u16 hab1, hab2, hab_oculta;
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
 * que ela aprende em Gen 6/7 ou em jogos posteriores, em ordem
 * alfabetica pelo nome (golpes so de Gen 1-5, removidos depois, nao
 * entram). Cada entrada empacota id e flags:
 *   LEARN_MOVES[i] = move_id | (flags << 13)
 *   flags: MOVE_LEGAL_GEN6 e/ou MOVE_LEGAL_GEN7 (legal no jogo),
 *   MOVE_LATER (so em jogo posterior). Golpes com MOVE_LATER e sem
 *   flag Gen 6/7 aparecem como vitrine (aura vermelha) e nao podem
 *   ser escolhidos. */
extern const u32 LEARN_OFFSET[1027];
extern const u16 LEARN_MOVES[];
extern const u32 LEARN_TOTAL;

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
 * `jogos` diz em quais jogos de 3DS o item existe (0 = so vitrine).
 * A lista cobre os itens relevantes de competitivo/historia; itens
 * sem ID confirmado no pacote ficam fora (vitrine por padrao). */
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
             move_nome_extra_max, itens_edit, hab_extra):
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
        w("    {%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,\n"
          "     %s,\n     %s},\n" % (
              e["dex"], e["jogos"], e["curado_comp"], e["curado_hist"],
              e["tipo1"], e["tipo2"], e["forma_comp"], e["forma_hist"],
              e["hab1"], e["hab2"], e["hab_oculta"], cstr(e["nome"]),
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

    # learnsets (empacotados: id | flags<<14)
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
    w("const u16 LEARN_MOVES[] = {\n")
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
    w("};\n")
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
        especies.append({
            "dex": dex,
            "jogos": jogos_para_mask(comp_v1[dex]["jogos"]),
            "curado_comp": c["curado"],
            "curado_hist": h["curado"],
            "tipo1": tipo_idx(esp["tipo1"]),
            "tipo2": (tipo_idx(esp["tipo2"]) if esp["tipo2"] else 0xFF),
            "forma_comp": c["forma"],
            "forma_hist": h["forma"],
            "hab1": hab_id_nome(esp["hab1"]),
            "hab2": hab_id_nome(esp["hab2"]),
            "hab_oculta": hab_id_nome(esp["hab_oculta"]),
            "nome": esp["nome"],
            "comp": c, "hist": h,
        })

    print("Processando formas...")
    formas = []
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
            mask = 3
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
    n_podados = 0
    for dex in range(1, 1026):
        vg_por_move = learn[dex]["vg_por_move"]
        lst = []
        for mid in sorted(learn[dex]["all"],
                          key=lambda m: nome_exibicao(move_ident.get(m, ""))):
            flags = 0
            if mid in learn[dex]["gen6"]:
                flags |= 1
            if mid in learn[dex]["gen7"]:
                flags |= 2
            if any(vg >= 19 for vg in vg_por_move.get(mid, ())):
                flags |= 4  # aprendido em jogo posterior (vitrine)
            if flags == 0:
                # golpe so de Gen 1-5 (removido depois): fora da lista
                n_podados += 1
                continue
            lst.append((mid, flags))
            if mid >= 622:
                move_nome_extra[mid] = nome_exibicao(
                    move_ident.get(mid, ""))
        learn_union[dex] = lst
    move_nome_extra_max = max(move_nome_extra) if move_nome_extra else 621
    print("   golpes Gen 1-5 (removidos) podados da lista: %d" % n_podados)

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
        mask = jogos_item_para_mask(r["jogos"])
        itens_edit.append({"id": iid, "jogos": mask, "nome": nome})
    itens_edit.sort(key=lambda x: x["nome"])
    # "Nenhum" e opcao da UI (id 0), nao entra na tabela.

    # nomes de habilidades (tabela completa de referencia; o lookup em
    # full_ability_name tenta database.c primeiro e cai aqui)
    hab_extra = dict(hab_por_id)

    print("Emitindo listas_full.h/.c...")
    emitir_header(PROJ / "source" / "listas_full.h")
    emitir_c(PROJ / "source" / "listas_full.c", especies, formas,
             learn_union, move_nome_extra, move_nome_extra_max,
             itens_edit, hab_extra)

    # contagens e relatorio
    inj6 = sum(1 for e in especies if e["jogos"] & 1)
    inj7 = sum(1 for e in especies if e["jogos"] & 2)
    vitrine = sum(1 for e in especies if e["jogos"] == 0)
    total_learn = sum(len(v) for v in learn_union.values())
    report = {
        "especies": 1025,
        "especies_injetaveis_gen6": inj6,
        "especies_injetaveis_gen7": inj7,
        "especies_vitrine": vitrine,
        "builds_curados_comp": sum(e["curado_comp"] for e in especies),
        "builds_curados_hist": sum(e["curado_hist"] for e in especies),
        "golpes_trocados_total": n_trocas_golpes,
        "formas_total_csv": len(d["formas"]),
        "formas_emitidas": len(formas),
        "formas_clonaveis": n_formas_clonaveis,
        "formas_puladas_duplicadas": n_formas_puladas,
        "learnset_total_entradas": total_learn,
        "learnset_media_por_especie": round(total_learn / 1025, 1),
        "learnset_podados_gen15": n_podados,
        "move_nome_extra_max_id": move_nome_extra_max,
        "itens_editaveis": len(itens_edit),
        "itens_editaveis_gen6": sum(1 for i in itens_edit if i["jogos"] & 1),
        "itens_editaveis_gen7": sum(1 for i in itens_edit if i["jogos"] & 2),
        "habilidades_extra": len(hab_extra),
        "correcoes": LOG,
        "avisos": AVISOS,
    }
    with open(report_path, "w", encoding="utf-8") as fh:
        json.dump(report, fh, indent=2, ensure_ascii=False)
    print("OK. Especies: 1025 (Gen6: %d, Gen7: %d, vitrine: %d)" %
          (inj6, inj7, vitrine))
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

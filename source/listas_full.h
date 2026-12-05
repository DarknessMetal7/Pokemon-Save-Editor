/* Listas completas do Pokemon Save Editor V2 (GERADO — NAO EDITE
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

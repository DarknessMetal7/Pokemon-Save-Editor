/* Listas completas do Pokemon Save Editor V2 (GERADO — NAO EDITE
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

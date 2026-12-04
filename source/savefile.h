#pragma once

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listas.h"

/* Acesso ao save descriptografado do Checkpoint ("main").
 * V2: o motor de saves e o PKSM-Core (source/pksmcore_wrap.*).
 * O save continua sendo reconhecido pelo TAMANHO do arquivo (como
 * o PKSM faz), mas offsets, criptografia de PKM, checksums dos
 * blocos e re-assinatura (Gen 7) sao responsabilidade do core.
 * Por isso GameInfo nao tem mais offsets: so identificacao do jogo.
 * O buffer do save continua sendo um malloc do lado C; o shim do
 * core o edita em place (ver pksmcore_wrap.h). */

#define PKM_PARTY_SIZE 0x104 /* 260 bytes: PKM + stats do time */
#define PKM_STORED_SIZE 0xE8 /* 232 bytes: PKM na caixa */

typedef struct {
    const char* title_id;   /* ex: "0004000000055D00" */
    const char* name;       /* nome em pt-BR */
    long size;              /* tamanho exato do "main" */
    int gen;                /* 6 ou 7 (informativo; o core decide) */
} GameInfo;

extern const GameInfo GAME_LIST[8];
extern const int GAME_COUNT;

const GameInfo* game_by_size(long size);
const GameInfo* game_by_title(const char* title_id);

/* Info lida de um slot do time (PKM descriptografado pelo core). */
typedef struct {
    u16 species;
    u8 level;
    u8 shiny;
    u8 nature;
    u16 moves[4];
    u16 tid, sid;
    char ot_name[16]; /* nome do treinador original (ASCII) */
    int empty;
} PartyPkm;

/* Carrega o save inteiro na memoria e abre a sessao do PKSM-Core
 * sobre o buffer. Retorna 0 se ok; -1 nao abriu; -2 tamanho
 * desconhecido (jogo nao suportado); -3 erro de leitura; -4 sem
 * memoria; -5 o core nao reconheceu o save. O buffer deve ser
 * liberado com free() DEPOIS de savefile_close(). */
int savefile_load(const char* path, u8** out_buf, long* out_size,
                  const GameInfo** out_game);
/* Fecha a sessao do core sobre o buffer. Chamar antes de free(). */
void savefile_close(void);
/* 1 se os checksums do save estavam validos quando foi aberto,
 * 0 se ja estavam invalidos (aviso: o save ja estava estranho
 * antes de editar), -1 sem sessao aberta. */
int savefile_open_checksums_ok(void);
/* Grava o buffer inteiro de volta. 0 ok, -1 erro. */
int savefile_write(const char* path, const u8* buf, long size);
/* Copia o save para "<path>.bak". 1 ok, 0 falhou. */
int savefile_backup(const char* path);
/* Restaura "<path>.bak" por cima do save. 1 ok, 0 falhou. */
int savefile_restore(const char* path);

u32 savefile_money(const u8* buf, const GameInfo* g);
int savefile_party_count(const u8* buf, const GameInfo* g);
int savefile_party_slot_empty(const u8* buf, const GameInfo* g, int slot);
/* Le um slot do time (via core). 0 ok, -1 slot vazio/invalido. */
int savefile_read_party(const u8* buf, const GameInfo* g, int slot, PartyPkm* out);
/* Dinheiro maximo (9.999.999). O core re-assina o save.
 * 0 ok, -1 erro. */
int savefile_set_money_max(u8* buf, const GameInfo* g);
/* Nivel 100 num slot do time (o core calcula o EXP pela taxa de
 * crescimento da especie). 0 ok; -1 slot vazio; -2 erro. */
int savefile_set_level100(u8* buf, const GameInfo* g, int slot);
/* Alterna shiny num slot do time (o core gera um PID valido).
 * Retorna 1 se ficou shiny, 2 se ficou normal; -1 slot vazio;
 * -2 erro. */
int savefile_toggle_shiny(u8* buf, const GameInfo* g, int slot);

/* Procura o primeiro espaco vazio da caixa. 0 ok (box/slot saidos);
 * -1 caixa cheia. */
int savefile_find_free_box(const u8* buf, const GameInfo* g,
                           int* out_box, int* out_slot);
/* Especie no slot da caixa (0 = vazio). Para verificar o clone. */
int savefile_box_species(const u8* buf, const GameInfo* g, int box, int slot);
/* Le um slot da caixa (mesmo layout de PartyPkm). 0 ok,
 * -1 slot vazio/invalido. Para verificar o clone na caixa
 * (especie, nivel e shiny). */
int savefile_read_box(const u8* buf, const GameInfo* g, int box, int slot, PartyPkm* out);

/* Constroi um PKM a partir da build com o PKSM-Core e o grava no
 * destino (dest: 0 = time/slot, 1 = caixa/box, box_slot).
 * seed alimenta o RNG do core; met_year e o ano completo (2026).
 * TID/SID/OT/versao/idioma sao lidos do proprio save pelo core.
 * Retorna 0 ok, -1 argumentos invalidos, -2 falha ao finalizar. */
int savefile_clone_build(const BuildPokemon* b, u32 seed,
                         int met_year, int met_month, int met_day,
                         int dest, int slot, int box, int box_slot);

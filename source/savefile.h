#pragma once

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listas.h"

/* Acesso ao save descriptografado do Checkpoint ("main").
 * V2: o motor de saves e o PKSM-Core (source/pksmcore_wrap.*).
 * O save e reconhecido pelo CONTEUDO (Sav::getSave do core), nao
 * pelo tamanho do arquivo: qualquer arquivo e carregado e o core
 * decide se e um save valido e de qual jogo/geracao (Gen 1-7).
 * O tamanho e o Title ID da pasta do Checkpoint sao so DICAS para
 * exibir o nome do jogo antes de abrir — ver
 * docs/deteccao-multigeracao.md. Por isso GameInfo nao tem mais
 * offsets: so identificacao do jogo.
 * O buffer do save continua sendo um malloc do lado C; o shim do
 * core o edita em place (ver pksmcore_wrap.h). */

#define PKM_PARTY_SIZE 0x104 /* 260 bytes: PKM + stats do time */
#define PKM_STORED_SIZE 0xE8 /* 232 bytes: PKM na caixa */

typedef struct {
    const char* title_id;   /* 16 hex do Title ID 3DS/VC (ex:
                               "0004000000055D00"), codigo de 4
                               letras do cartucho DS (ex: "ADAE"),
                               ou NULL (sem dica de titulo: e o
                               caso do GBA VC inject, que usa Title
                               IDs arbitrarios) */
    const char* name;       /* nome em pt-BR */
    long size;              /* tamanho exato do "main" quando
                               conhecido; -1 = tamanho desconhecido,
                               o core decide (ex: Crystal JPN, que
                               pode entregar 32 KiB ou 64 KiB) */
    int gen;                /* 1-7 (informativo; o core decide) */
} GameInfo;

extern const GameInfo GAME_LIST[57];
extern const int GAME_COUNT;

const GameInfo* game_by_size(long size);
/* Procura pelo identificador no INICIO do nome da pasta do
 * Checkpoint ("<id> <nome do jogo>", ex: "0004000000171000
 * Pokemon Red Version" ou "ADAE POKEMON D"). Entradas com
 * title_id NULL sao ignoradas. NULL se nao achou. */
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
 * sobre o buffer. Qualquer tamanho e aceito: o core decide se o
 * arquivo e um save valido (por tamanho exato + marcadores
 * internos, com tolerancia a embrulho de emulador/flash cart).
 * Retorna 0 se ok; -1 nao abriu; -2 tamanho desconhecido (LEGADO:
 * nao e mais retornado — o tamanho nao rejeita mais nada; main.c
 * ainda trata -2, mas ele nao ocorre); -3 erro de leitura;
 * -4 sem memoria; -5 o core nao reconheceu o save (ex: hack ROM
 * com formato desconhecido — NADA foi escrito); -6 geracao fora
 * de 1-7 (ex: LGPE, Gen 8/9 — o core reconhece, o app nao cobre).
 * *out_game vem preenchida com a GameInfo correspondente: por
 * Title ID da pasta quando houver, senao por geracao+tamanho,
 * senao uma entrada generica com gen = geracao do core e nome de
 * pksmcore_game_name(). O buffer deve ser liberado com free()
 * DEPOIS de savefile_close(). */
int savefile_load(const char* path, u8** out_buf, long* out_size,
                  const GameInfo** out_game);
/* Fecha a sessao do core sobre o buffer. Chamar antes de free(). */
void savefile_close(void);
/* 1 se os checksums do save estavam validos quando foi aberto,
 * 0 se ja estavam invalidos (aviso: o save ja estava estranho
 * antes de editar), -1 sem sessao aberta. O V2 so AVISA e nao
 * recusa (diferente do Cloner): em Gen 1/2 o checksumsValid do
 * core verifica pouco (ver docs/deteccao-multigeracao.md §6). */
int savefile_open_checksums_ok(void);
/* Geracao do save aberto (1-7). 0 sem sessao. */
int savefile_generation(void);
/* Nome do jogo do save aberto (fonte: o Sav, nao a pasta).
 * 0 ok, -1 erro. */
int savefile_game_name(char* out, size_t n);
/* Codigo de versao do save aberto (pksmcore_version_id). 0 sem
 * sessao. Liga o save ao grupo da base 3+3 sem adivinhar. */
int savefile_version_id(void);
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
/* Dinheiro maximo DA GERACAO do save aberto (999999 em Gen 1-5,
 * 9999999 em Gen 6/7). O core re-assina o save. 0 ok, -1 erro. */
int savefile_set_money_max(u8* buf, const GameInfo* g);
/* Nivel 100 num slot do time (o core calcula o EXP pela taxa de
 * crescimento da especie). Vale para todas as geracoes.
 * 0 ok; -1 slot vazio; -2 erro. */
int savefile_set_level100(u8* buf, const GameInfo* g, int slot);
/* Alterna shiny num slot do time (o core gera um PID valido).
 * Em Gen 1 nao existe shiny: recusa com -2 sem tocar no save.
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
 * Retorna CLONE_OK (0) ok, ou um motivo CLONE_VITRINE_* /
 * CLONE_ERRO_* (ver pksmcore_wrap.h). */
int savefile_clone_build(const BuildPokemon* b, u32 seed,
                         int met_year, int met_month, int met_day,
                         int dest, int slot, int box, int box_slot);

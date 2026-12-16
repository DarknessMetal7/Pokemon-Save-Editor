#pragma once

#include <stdint.h>
#include "listas.h"

/* Base 3+3 variacoes por jogo (romfs:/builds/builds.bin), aprovada
 * pelo Guigo em 2026-12-11: para cada especie legitima em cada um
 * dos 16 grupos de jogos Gen 1-7, 3 variacoes competitivas + 3 de
 * historia, legais naquele jogo. Formato v1 (gerador fora do app):
 * cabecalho de 64 B ("PKVB"), tabela de 16 jogos, bitmask de
 * legitimidade por jogo (129 B), dicionarios de padroes IV/DV e
 * EV/Stat Exp e 46.728 registros fixos de 24 B ordenados por
 * jogo, dex e modo_var (0-2 competitivo, 3-5 historia).
 *
 * Leitura SOB DEMANDA (Old 3DS, 64 MB): a abertura valida magic,
 * versao, offsets, tamanho exato e o CRC32 (registros+dicionarios)
 * e guarda so cabecalho/tabela/bitmasks/dicionarios (~2,3 KB).
 * Cada variacao e lida com um seek de 24 B; a base inteira
 * (~1,07 MiB) nunca entra na memoria. Se o arquivo faltar ou
 * estiver corrompido, builds_db_ok() fica 0 e a UI cai para os
 * builds antigos de listas_full.c (nada e injetado sem os gates
 * de sempre: build_legal_em_gen + gate do PKSM-Core).
 *
 * ASCII: sem acentos nas strings (fonte padrao do 3DS). */

#define BUILDS_DB_JOGOS 16
#define BUILDS_DB_CRC_ESPERADO 0xC05CF56Au

/* Info de exibicao de uma variacao (alem do BuildPokemon). */
typedef struct {
    const char* papel;   /* Físico/Especial/Defensor/... (ASCII) */
    const char* origem;  /* "curado", "curado adaptado" ou "sugestao" */
    int modo_var;        /* 0-2 competitivo, 3-5 historia */
    int habilidade_oculta;
    /* Padroes originais na ordem HP, Atk, Def, SpA, SpD, Spe:
     * Gen 1/2 = DV (0-15) e Stat Exp; Gen 3+ = IV e EV. */
    uint8_t ivs_orig[6];
    uint16_t evs_orig[6];
    int sistema_antigo;  /* 1 = DV/Stat Exp (Gen 1/2) */
} BuildsDbInfo;

/* Abre e valida romfs:/builds/builds.bin. Idempotente.
 * Retorna 1 se a base esta utilizavel, 0 se nao. */
int builds_db_abrir(void);
/* Igual, com caminho explicito (teste no PC, tools/test_builds_db.c). */
int builds_db_abrir_caminho(const char* path);
int builds_db_ok(void);
uint32_t builds_db_crc32(void); /* 0 se a base nao abriu */
/* Fecha o builds.bin (handle do romfs). OBRIGATORIO antes do
 * romfsExit() na saida: desmontar o romfs com o arquivo aberto
 * crashava ao sair pelo START no Homebrew Launcher (2026-12-15;
 * o Cloner ja fechava, o Editor nao). Idempotente. */
void builds_db_fechar(void);

/* Grupo de jogo 0-15 (ordem da base): nome, geracao e teto. */
const char* builds_db_jogo_nome(int jogo);
int builds_db_jogo_geracao(int jogo);
int builds_db_jogo_teto(int jogo);

/* 1 se a especie e legitima (injetavel) naquele grupo de jogo.
 * Sem base ou dex invalido: 0 (contorno vermelho por padrao). */
int builds_db_legitimo(int jogo, int dex);
/* Primeiro grupo em que a especie e legitima (-1 = nenhum).
 * Usado so para mostrar as variacoes de consulta de uma especie
 * com contorno vermelho no jogo atual. */
int builds_db_primeiro_jogo_legitimo(int dex);

/* Grupo da base a partir do codigo de versao do core
 * (pksmcore_version_id). -1 = versao desconhecida: quem chama
 * NAO adivinha o grupo para injetar. */
int builds_db_jogo_por_version(int version_id);

/* Le a variacao modo_var (0-5) da especie no grupo e converte
 * para BuildPokemon (ordem de stats HP, Atk, Def, Spe, SpA, SpD;
 * DV 0-15 vira IV 0-31 e Stat Exp vira EV>0, que e o que o shim
 * espera; slot de habilidade 1/2/3 da base vira 0/1/2; nature
 * 255 = sem nature vira 0). name/desc do BuildPokemon ficam NULL:
 * quem chama preenche. Retorna 1 ok, 0 se nao legitimo/erro. */
int builds_db_ler(int jogo, int dex, int modo_var,
                  BuildPokemon* out, BuildsDbInfo* info);

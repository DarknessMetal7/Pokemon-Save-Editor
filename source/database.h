#pragma once

#include <3ds.h>
#include <stdio.h>
#include <string.h>

/* Pokemon Save Editor for 3DS by Darkness Metal
 * Banco de dados - X / Y / ORAS / Sun / Moon / Ultra Sun / Ultra Moon
 * Versao corrigida V1 (baseada no database.h/database.c originais).
 *
 * AVISO: os structs PokemonSlot/SaveData do original NAO representam o
 * formato real de um save de Pokemon (o save real e um arquivo "main"
 * do Checkpoint com blocos, PKMs criptografados e checksums; veja
 * source/savefile.h). Eles sao mantidos apenas por compatibilidade
 * com o codigo original, e save_load/save_write agora verificam
 * tamanho e retorno de leitura/escrita em vez de ler as cegas.
 * O editor real trabalha com os bytes do save (savefile.h) e com
 * as tabelas abaixo. */

#define MAX_POKEMON 721
#define MAX_MOVES 621
#define PARTY_SIZE 6

typedef struct {
    u16 species;
    u8 level;
    u16 hp;
    u16 max_hp;
    u8 shiny;
    u8 nature;
    u16 moves[4];
} PokemonSlot;

typedef struct {
    char trainer_name[16];
    u32 money;
    u32 play_time;
    PokemonSlot party[PARTY_SIZE];
} SaveData;

/* --- Nomes (nomes oficiais dos jogos; os jogos de 3DS nao tem
 * pt-BR, por isso os nomes de especies e golpes sao os oficiais
 * em ingles. Toda a interface e as descricoes sao em pt-BR.) --- */
const char* pokemon_get_name(u16 species);
const char* move_get_name(u16 move);
u16 move_get_pp(u16 move); /* PP base do golpe (0 = desconhecido) */
const char* nature_get_name(u8 nature);
const char* nature_get_desc(u8 nature); /* descricao curta em pt-BR */
u8 pokemon_is_dark_type(u16 species);

/* --- Taxa de crescimento (para calcular o EXP do nivel 100) ---
 * Retorna 0 se a taxa da especie NAO foi verificada (nesse caso o
 * editor NAO permite a edicao de nivel/clonagem daquela especie).
 * 1=Erratic 2=Fast 3=Medium Fast 4=Medium Slow 5=Slow 6=Fluctuating */
#define GROWTH_UNKNOWN 0
#define GROWTH_ERRATIC 1
#define GROWTH_FAST 2
#define GROWTH_MEDIUM_FAST 3
#define GROWTH_MEDIUM_SLOW 4
#define GROWTH_SLOW 5
#define GROWTH_FLUCTUATING 6
u8 pokemon_growth_rate(u16 species);
u32 growth_exp_level100(u8 growth); /* EXP exato do nivel 100, 0 se desconhecido */

/* --- Itens e habilidades (IDs verificados na base veekun/pokedex) --- */
const char* item_get_name(u16 item);       /* nome oficial em ingles */
const char* item_get_desc(u16 item);       /* descricao curta em pt-BR */
const char* ability_get_name(u16 ability); /* nome oficial em ingles */
const char* ability_get_desc(u16 ability); /* descricao curta em pt-BR */

/* --- Funcoes de save (formato antigo, mantidas com verificacao) ---
 * Retornos de save_load: 1 ok; 0 nao abriu; -1 tamanho errado;
 * -2 erro de leitura. Retornos de save_write: 1 ok; 0 nao abriu;
 * -1 erro de escrita. */
int save_load(SaveData* save, const char* path);
int save_write(SaveData* save, const char* path);

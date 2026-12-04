#pragma once

#include <3ds.h>

/* Listas de Pokemon pre-montados (dados embutidos no app).
 * COMPETITIVO: builds prontas para batalha competitiva.
 * HISTORIA: builds para modo historia e pos-game.
 * V2: a construcao do PKM a partir da build e feita pelo
 * PKSM-Core (savefile_clone_build() -> pksmcore_clone_build()).
 * Este arquivo so guarda os DADOS das listas (as 30 + 30 builds),
 * que nao mudaram. O campo "ability" continua como referencia;
 * a habilidade efetiva do clone vem do slot (ability_slot) via
 * PKX::setAbility() do core (ver README). */

typedef struct {
    u16 species;
    u8 form;            /* 0 = normal; ex: Rotom-Wash = 2 */
    u8 level;           /* sempre 100 nas listas */
    u8 nature;          /* 0-24 (ver database.h) */
    u16 ability;        /* ID da habilidade (referencia) */
    u8 ability_slot;    /* 0, 1 ou 2 (2 = hidden ability) */
    u16 item;           /* ID do item segurado (0 = nenhum) */
    u16 moves[4];       /* IDs dos 4 golpes */
    u8 ivs[6];          /* HP, Atk, Def, Spe, SpA, SpD */
    u8 evs[6];          /* HP, Atk, Def, Spe, SpA, SpD */
    u8 shiny;           /* 0 normal, 1 shiny */
    u8 gender;          /* 0 macho, 1 femea, 2 sem genero */
    const char* name;   /* nome de exibicao */
    const char* desc;   /* descricao curta em pt-BR */
} BuildPokemon;

extern const BuildPokemon LISTA_COMPETITIVO[];
extern const int LISTA_COMPETITIVO_COUNT;
extern const BuildPokemon LISTA_HISTORIA[];
extern const int LISTA_HISTORIA_COUNT;

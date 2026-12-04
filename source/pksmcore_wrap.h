#pragma once

/* Shim fino em C++ (source/pksmcore_wrap.cpp) sobre o PKSM-Core.
 * Este header e C puro: nosso codigo C (savefile.c) chama estas
 * funcoes e o shim traduz para as classes do core (pksm::Sav,
 * pksm::PKX). Nada aqui conhece offsets de save, criptografia de
 * PKM ou checksums — isso tudo e responsabilidade do core.
 *
 * Modelo de memoria: o buffer do save continua sendo um malloc do
 * lado C (o mesmo da V1). O shim o referencia com um shared_ptr
 * de deleter vazio (nao e dono do buffer): o pksm::Sav edita o
 * buffer do C em place, e o C continua gravando o buffer no disco
 * como antes. A sessao do shim DEVE ser fechada (pksmcore_close)
 * antes de liberar o buffer.
 *
 * Assinaturas do core usadas (fontes):
 *   pksm::Sav::getSave(const std::shared_ptr<u8[]>&, size_t)
 *     -> std::unique_ptr<Sav>  (include/sav/Sav.hpp)
 *   Sav::money()/money(u32), partyCount(), pkm(slot), pkm(box, slot),
 *   pkm(const PKX&, slot), pkm(const PKX&, box, slot, bool),
 *   maxBoxes(), generation(), version(), TID(), SID(), otName(),
 *   gender(), language(), country(), subRegion(), consoleRegion(),
 *   finishEditing(), beginEditing(), checksumsValid()
 *     (include/sav/Sav.hpp, include/sav/Sav6.hpp, include/sav/Sav7.hpp)
 *   pksm::PKX::getPKM(Generation, u8*, size_t, bool)
 *     (include/pkx/PKX.hpp)
 *   PKX::species(), TID(), SID(), version(), nature(), gender(),
 *   alternativeForm(), setAbility(u8), shiny(bool), level(u8),
 *   move(u8, Move), healPP(u8), PPUp(u8, u8), iv(Stat, u8),
 *   ev(Stat, u16), heldItem(u16), ball(Ball), metDate(Date),
 *   metLevel(u8), metLocation(u16), otName(string_view),
 *   otGender(Gender), otFriendship(u8), baseFriendship(), language(Language),
 *   currentHandler(PKXHandler), partyLevel(u8), updatePartyData(),
 *   encryptionConstant(u32)
 *     (include/pkx/PKX.hpp, include/pkx/PK6.hpp)
 *   PK6/PK7 (SO nas subclasses, NAO na base PKX — ver C1):
 *   country(u8), region(u8), consoleRegion(u8)
 *     (include/pkx/PK6.hpp, include/pkx/PK7.hpp)
 *   pksm::seedRand(u32), pksm::randomNumber(u32, u32)
 *     (include/utils/random.hpp)
 *   Date(u8 dia, u8 mes, u32 ano)  (include/utils/DateTime.hpp)
 *   Enums: Species/None, Nature, Gender (Male 0/Female 1/Genderless 2),
 *   Ball::Poke (= 4), Stat (HP, ATK, DEF, SPD, SPATK, SPDEF),
 *   PKXHandler::OT, Generation::SIX/SEVEN, GameVersion (X 24, Y 25,
 *   AS 26, OR 27, SN 30, MN 31, US 32, UM 33).
 */

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Parametros de uma build para clonar (mesmos campos de dados de
 * BuildPokemon em listas.h, sem nome/descricao, que sao so UI).
 * ivs/evs na ordem: HP, Atk, Def, Spe, SpA, SpD. ability_slot:
 * 0, 1 ou 2 (2 = habilidade oculta). gender: 0 macho, 1 femea,
 * 2 sem genero. */
typedef struct {
    uint16_t species;
    uint8_t form;
    uint8_t level;
    uint8_t nature;
    uint16_t ability;      /* ID de referencia (o core deriva a
                              habilidade do slot via setAbility) */
    uint8_t ability_slot;
    uint16_t item;
    uint16_t moves[4];
    uint8_t ivs[6];
    uint8_t evs[6];
    uint8_t shiny;
    uint8_t gender;
} PksmBuild;

/* Info lida de um slot do time (mesmo layout de PartyPkm). */
typedef struct {
    uint16_t species;
    uint8_t level;
    uint8_t shiny;
    uint8_t nature;
    uint16_t moves[4];
    uint16_t tid, sid;
    char ot_name[16];
    int empty;
} PksmPartyPkm;

/* Abre o save que ja esta no buffer (buf/size). O buffer precisa
 * continuar vivo ate pksmcore_close(). Retorna 0 se ok;
 * -1 se o save nao foi reconhecido pelo core (Sav::getSave nulo). */
int pksmcore_open(uint8_t* buf, uint32_t size);
/* Fecha a sessao (destroi o Sav). Chamar antes de liberar o buffer. */
void pksmcore_close(void);
/* 1 se os checksums do save estavam validos na abertura, 0 se
 * invalidos, -1 sem sessao. So informativo (o resign corrige os
 * checksums ao editar). */
int pksmcore_open_checksums_ok(void);

/* Dinheiro atual do treinador (Sav::money). 0 sem sessao. */
uint32_t pksmcore_money(void);
/* Dinheiro para v; faz finishEditing + verifica checksums.
 * 0 ok, -1 erro. */
int pksmcore_set_money(uint32_t v);

/* Quantidade de Pokemon no time (Sav::partyCount). 0 sem sessao. */
int pksmcore_party_count(void);
/* 1 se o slot do time esta vazio, 0 se ocupado, -1 erro. */
int pksmcore_party_slot_empty(int slot);
/* Le um slot do time para out. 0 ok, -1 vazio/invalido. */
int pksmcore_read_party(int slot, PksmPartyPkm* out);

/* Nivel 100 no slot do time (PKX::level(100) calcula o EXP pela
 * taxa de crescimento do core; partyLevel + updatePartyData
 * atualizam os stats do time). 0 ok; -1 slot vazio; -2 erro. */
int pksmcore_set_level100(int slot);
/* Alterna shiny no slot do time (PKX::shiny(!shiny) gera um PID
 * valido via getRandomPID). Retorna 1 se ficou shiny, 2 se ficou
 * normal; -1 slot vazio; -2 erro. */
int pksmcore_toggle_shiny(int slot);

/* Primeiro espaco vazio da caixa (Sav::maxBoxes x 30 slots).
 * 0 ok (box/slot saidos); -1 caixa cheia; -2 erro. */
int pksmcore_find_free_box(int* out_box, int* out_slot);
/* Especie no slot da caixa (para verificar o clone). 0 se vazio,
 * -1 erro. */
int pksmcore_box_species(int box, int slot);
/* Le um slot da caixa para out (mesmo layout de PksmPartyPkm:
 * especie, nivel, shiny, etc.). 0 ok, -1 vazio/invalido.
 * Usado pela verificacao pos-clone da caixa (M3). */
int pksmcore_read_box(int box, int slot, PksmPartyPkm* out);

/* Constroi um PKM a partir da build com o core e o grava no
 * destino (dest: 0 = time/slot, 1 = caixa/box, box_slot).
 * seed alimenta o RNG do core (PID, encryption constant);
 * met_year e o ano completo (ex.: 2026), met_month 1-12,
 * met_day 1-31. TID/SID/OT/versao/idioma/pais/regiao sao lidos
 * do proprio save (Sav), nao dos parametros.
 * Retorna 0 ok, -1 argumentos invalidos, -2 falha ao finalizar
 * (finishEditing/checksums). */
int pksmcore_clone_build(const PksmBuild* b, uint32_t seed,
                         int met_year, int met_month, int met_day,
                         int dest, int slot, int box, int box_slot);

#ifdef __cplusplus
}
#endif

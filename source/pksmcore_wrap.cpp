/* Shim fino sobre o PKSM-Core. Traduz as chamadas C do nosso editor
 * para as classes do core (pksm::Sav / pksm::PKX). Nenhum offset de
 * save, criptografia de PKM ou checksum aparece aqui: o core e a
 * fonte da verdade para tudo isso.
 *
 * Fluxo (verificado no codigo do core):
 *  - pksmcore_open: o buffer do C e referenciado por um shared_ptr
 *    de deleter vazio (o C continua dono do buffer); Sav::getSave
 *    compartilha esse buffer, entao o Sav edita o buffer do C em
 *    place. Depois de finishEditing(), o buffer ja contem o save
 *    re-assinado e o C o grava no disco como antes.
 *  - Cada edicao termina com Sav::finishEditing() (resign: re-cripto-
 *    grafa as caixas, recalcula os checksums dos blocos e, em Gen 7,
 *    re-assina com memecrypto) + Sav::checksumsValid() como
 *    auto-verificacao. Se a verificacao falhar, a funcao retorna
 *    erro e o app restaura o .bak (mesmo fluxo da V1).
 *  - Leitura de PKM: Sav::pkm(slot) / pkm(box, slot) devolve um PKX
 *    descriptografado (o construtor PK6/PK7 descriptografa sozinho);
 *    escrita: Sav::pkm(pk, ...) criptografa o PKM antes de copiar.
 *  - Clone: PKX::getPKM(gen, nullptr, 232) cria um PKM zerado;
 *    os campos sao preenchidos na ordem que o core exige (shiny()
 *    precisa de especie, TID/SID, versao, nature, genero, forma e
 *    abilityNumber ja definidos, pois usa getRandomPID).
 *  - O core e praticamente livre de excecoes (README do core: so
 *    a descriptografia de Gen 8 pode lancar, e nunca a usamos);
 *    mesmo assim cada funcao C que chama o core e protegida por
 *    try/catch para nenhuma excecao atravessar para o C
 *    (a unica sem try/catch e pksmcore_open_checksums_ok, que so
 *    devolve um int e nao chama o core).
 */

#include "pksmcore_wrap.h"

#include "enums/PKXHandler.hpp"
#include "enums/Stat.hpp"
#include "pkx/PK6.hpp"
#include "pkx/PK7.hpp"
#include "pkx/PKX.hpp"
#include "sav/Sav.hpp"
#include "utils/DateTime.hpp"
#include "utils/random.hpp"

#include <cstring>
#include <memory>
#include <string>

namespace
{

std::shared_ptr<u8[]> g_buf; /* deleter vazio: aponta p/ o buffer do C */
std::unique_ptr<pksm::Sav> g_sav;
int g_openChecksumsOk = -1;

/* Finaliza a edicao e verifica: 1 ok, 0 falhou. */
int finishAndVerify(void)
{
    if (!g_sav)
    {
        return 0;
    }
    g_sav->finishEditing();
    return g_sav->checksumsValid() ? 1 : 0;
}

/* Ordem dos IVs/EVs do core: HP, Atk, Def, Spe, SpA, SpD — a mesma
 * das nossas listas (ver listas.h). */
const pksm::Stat STATS[6] = {pksm::Stat::HP, pksm::Stat::ATK, pksm::Stat::DEF,
                             pksm::Stat::SPD, pksm::Stat::SPATK, pksm::Stat::SPDEF};

} // namespace

extern "C" int pksmcore_open(uint8_t* buf, uint32_t size)
{
    try
    {
        if (!buf || size == 0)
        {
            return -1;
        }
        pksmcore_close();
        /* shared_ptr com deleter vazio: compartilha o ponteiro sem
         * assumir a posse (o buffer e malloc do C e liberado pelo C). */
        g_buf = std::shared_ptr<u8[]>(buf, [](u8*) {});
        g_sav = pksm::Sav::getSave(g_buf, size);
        if (!g_sav)
        {
            g_buf.reset();
            return -1;
        }
        g_openChecksumsOk = g_sav->checksumsValid() ? 1 : 0;
        g_sav->beginEditing();
        return 0;
    }
    catch (...)
    {
        pksmcore_close();
        return -1;
    }
}

extern "C" void pksmcore_close(void)
{
    try
    {
        g_sav.reset();
        g_buf.reset();
        g_openChecksumsOk = -1;
    }
    catch (...)
    {
    }
}

extern "C" int pksmcore_open_checksums_ok(void)
{
    return g_openChecksumsOk;
}

extern "C" uint32_t pksmcore_money(void)
{
    try
    {
        if (!g_sav)
        {
            return 0;
        }
        return g_sav->money();
    }
    catch (...)
    {
        return 0;
    }
}

extern "C" int pksmcore_set_money(uint32_t v)
{
    try
    {
        if (!g_sav)
        {
            return -1;
        }
        g_sav->money(v);
        return finishAndVerify() ? 0 : -1;
    }
    catch (...)
    {
        return -1;
    }
}

extern "C" int pksmcore_party_count(void)
{
    try
    {
        if (!g_sav)
        {
            return 0;
        }
        return (int)g_sav->partyCount();
    }
    catch (...)
    {
        return 0;
    }
}

extern "C" int pksmcore_party_slot_empty(int slot)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        if (!g_sav || slot < 0 || slot >= 6)
        {
            return -1;
        }
        pk = g_sav->pkm((u8)slot);
        if (!pk)
        {
            return -1;
        }
        return pk->species() == pksm::Species::None ? 1 : 0;
    }
    catch (...)
    {
        return -1;
    }
}

extern "C" int pksmcore_read_party(int slot, PksmPartyPkm* out)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        std::string ot;
        if (!g_sav || !out || slot < 0 || slot >= 6)
        {
            return -1;
        }
        pk = g_sav->pkm((u8)slot);
        if (!pk || pk->species() == pksm::Species::None)
        {
            if (out)
            {
                memset(out, 0, sizeof(*out));
                out->empty = 1;
            }
            return -1;
        }
        memset(out, 0, sizeof(*out));
        out->species = (uint16_t)pk->species();
        out->level   = pk->level();
        out->shiny   = pk->shiny() ? 1 : 0;
        out->nature  = static_cast<uint8_t>(pk->nature());
        for (int i = 0; i < 4; i++)
        {
            out->moves[i] = (uint16_t)pk->move((u8)i);
        }
        out->tid = pk->TID();
        out->sid = pk->SID();
        ot       = pk->otName();
        /* Nome do treinador original (so exibicao): copia ate 15
         * bytes e termina em NUL. */
        size_t n = ot.size() < 15 ? ot.size() : 15;
        memcpy(out->ot_name, ot.c_str(), n);
        out->ot_name[n] = '\0';
        out->empty      = 0;
        return 0;
    }
    catch (...)
    {
        return -1;
    }
}

extern "C" int pksmcore_set_level100(int slot)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        if (!g_sav || slot < 0 || slot >= 6)
        {
            return -2;
        }
        pk = g_sav->pkm((u8)slot);
        if (!pk || pk->species() == pksm::Species::None)
        {
            return -1;
        }
        /* level() ajusta o EXP pela taxa de crescimento do core
         * (Personal*); partyLevel() ajusta o byte 0xEC do time e
         * updatePartyData() recalcula HP/stats de batalha. */
        pk->level(100);
        pk->partyLevel(100);
        pk->updatePartyData();
        g_sav->pkm(*pk, (u8)slot);
        return finishAndVerify() ? 0 : -2;
    }
    catch (...)
    {
        return -2;
    }
}

extern "C" int pksmcore_toggle_shiny(int slot)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        bool wasShiny;
        if (!g_sav || slot < 0 || slot >= 6)
        {
            return -2;
        }
        pk = g_sav->pkm((u8)slot);
        if (!pk || pk->species() == pksm::Species::None)
        {
            return -1;
        }
        /* shiny() gera um PID valido (getRandomPID) com o mesmo
         * genero/nature/forma/habilidade e o estado shiny pedido. */
        wasShiny = pk->shiny();
        pk->shiny(!wasShiny);
        g_sav->pkm(*pk, (u8)slot);
        if (!finishAndVerify())
        {
            return -2;
        }
        return wasShiny ? 2 : 1;
    }
    catch (...)
    {
        return -2;
    }
}

extern "C" int pksmcore_find_free_box(int* out_box, int* out_slot)
{
    try
    {
        int boxes;
        if (!g_sav || !out_box || !out_slot)
        {
            return -2;
        }
        boxes = g_sav->maxBoxes();
        for (int box = 0; box < boxes; box++)
        {
            for (int slot = 0; slot < 30; slot++)
            {
                std::unique_ptr<pksm::PKX> pk = g_sav->pkm((u8)box, (u8)slot);
                if (pk && pk->species() == pksm::Species::None)
                {
                    *out_box  = box;
                    *out_slot = slot;
                    return 0;
                }
            }
        }
        return -1;
    }
    catch (...)
    {
        return -2;
    }
}

extern "C" int pksmcore_box_species(int box, int slot)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        if (!g_sav || box < 0 || box >= g_sav->maxBoxes() || slot < 0 || slot >= 30)
        {
            return -1;
        }
        pk = g_sav->pkm((u8)box, (u8)slot);
        if (!pk)
        {
            return -1;
        }
        return (int)(uint16_t)pk->species();
    }
    catch (...)
    {
        return -1;
    }
}

extern "C" int pksmcore_read_box(int box, int slot, PksmPartyPkm* out)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        std::string ot;
        if (!g_sav || !out || box < 0 || box >= g_sav->maxBoxes() || slot < 0 || slot >= 30)
        {
            return -1;
        }
        pk = g_sav->pkm((u8)box, (u8)slot);
        if (!pk || pk->species() == pksm::Species::None)
        {
            if (out)
            {
                memset(out, 0, sizeof(*out));
                out->empty = 1;
            }
            return -1;
        }
        memset(out, 0, sizeof(*out));
        out->species = (uint16_t)pk->species();
        out->level   = pk->level();
        out->shiny   = pk->shiny() ? 1 : 0;
        out->nature  = static_cast<uint8_t>(pk->nature());
        for (int i = 0; i < 4; i++)
        {
            out->moves[i] = (uint16_t)pk->move((u8)i);
        }
        out->tid = pk->TID();
        out->sid = pk->SID();
        ot       = pk->otName();
        size_t n = ot.size() < 15 ? ot.size() : 15;
        memcpy(out->ot_name, ot.c_str(), n);
        out->ot_name[n] = '\0';
        out->empty      = 0;
        return 0;
    }
    catch (...)
    {
        return -1;
    }
}

extern "C" int pksmcore_clone_build(const PksmBuild* b, uint32_t seed,
                                    int met_year, int met_month, int met_day,
                                    int dest, int slot, int box, int box_slot)
{
    try
    {
        std::unique_ptr<pksm::PKX> pk;
        pksm::Generation gen;
        if (!b || !g_sav)
        {
            return -1;
        }
        if (dest != 0 && dest != 1)
        {
            return -1;
        }
        /* Limite 807 (nao 721): o editor lista TODAS as especies e o
         * save de Gen 7 (SM/USUM) aceita as especies 722-807. O
         * PKSM-Core suporta Gen 7 nativamente; o limite antigo era
         * da epoca em que o editor so tinha listas de Gen 6 (o
         * listas.c de 30+30). Especies 808+ (Gen 8/9) continuam
         * recusadas aqui: sao so de vitrine e o app nem tenta
         * clona-las (a trava de vitrine esta em main.c, doClone).
         * UNICA excecao a regra de nao mexer neste arquivo. */
        if (b->species == 0 || b->species > 807 || b->level == 0 || b->level > 100 ||
            b->nature > 24 || b->ability_slot > 2 || b->gender > 2)
        {
            return -1;
        }
        if (met_year < 2000 || met_year > 2099 || met_month < 1 || met_month > 12 ||
            met_day < 1 || met_day > 31)
        {
            return -1;
        }

        pksm::seedRand(seed ? seed : 0x12345678u);

        gen = g_sav->generation();
        /* So Gen 6/7: o editor so abre os 4 tamanhos de "main" do
         * 3DS (XY/ORAS/SM/USUM). Qualquer outra geracao aqui seria
         * um erro interno — recusar em vez de montar um PKM do
         * formato errado. */
        if (gen != pksm::Generation::SIX && gen != pksm::Generation::SEVEN)
        {
            return -1;
        }
        /* PKM zerado de 232 bytes (caixa); o setter do time expande
         * para 260 via partyClone() + updatePartyData(). */
        pk = pksm::PKX::getPKM(gen, nullptr, 232);
        if (!pk)
        {
            return -1;
        }

        /* Ordem importa: shiny() usa especie, TID/SID, versao,
         * nature, genero, forma e abilityNumber (getRandomPID). */
        pk->encryptionConstant(pksm::randomNumber(1, 0xFFFFFFFFu));
        pk->species(pksm::Species(b->species));
        pk->TID(g_sav->TID());
        pk->SID(g_sav->SID());
        pk->version(g_sav->version());
        pk->nature(pksm::Nature(b->nature));
        pk->gender(pksm::Gender(b->gender));
        pk->alternativeForm(b->form);
        /* setAbility(slot): abilityNumber 1/2/4 e habilidade da
         * tabela Personal do core para a especie/forma. O campo
         * ability da build fica como referencia (ver README). */
        pk->setAbility(b->ability_slot);
        pk->shiny(b->shiny != 0);
        /* level() calcula o EXP pela taxa de crescimento do core. */
        pk->level(b->level);
        for (int i = 0; i < 4; i++)
        {
            pk->move((u8)i, pksm::Move(b->moves[i]));
            pk->healPP((u8)i); /* PP maximo do golpe (tabela do core) */
            pk->PPUp((u8)i, 0);
        }
        for (int i = 0; i < 6; i++)
        {
            pk->iv(STATS[i], b->ivs[i]);
            pk->ev(STATS[i], b->evs[i]);
        }
        pk->heldItem(b->item);
        pk->ball(pksm::Ball::Poke);
        pk->metDate(Date((u8)met_day, (u8)met_month, (u32)met_year));
        pk->metLevel(b->level);
        pk->metLocation(0);
        /* Treinador dono do save (herdado do save, nao da lista):
         * OT, genero do OT, idioma, pais, regiao e regiao do console.
         * nicknamed fica falso (buffer zerado): o jogo mostra o nome
         * da especie no idioma do save. */
        pk->otName(g_sav->otName());
        pk->otGender(g_sav->gender());
        /* Amizade base da especie/forma (tabela Personal do core),
         * nao um valor fixo: cada especie tem a sua. */
        pk->otFriendship(pk->baseFriendship());
        pk->language(g_sav->language());
        /* country/region/consoleRegion NAO existem na base PKX
         * (so em PK6/PK7): cast conforme a geracao do save
         * (gen ja foi validado como SIX ou SEVEN acima). */
        if (gen == pksm::Generation::SIX)
        {
            auto pk6 = static_cast<pksm::PK6*>(pk.get());
            pk6->country(g_sav->country());
            pk6->region(g_sav->subRegion());
            pk6->consoleRegion(g_sav->consoleRegion());
        }
        else
        {
            auto pk7 = static_cast<pksm::PK7*>(pk.get());
            pk7->country(g_sav->country());
            pk7->region(g_sav->subRegion());
            pk7->consoleRegion(g_sav->consoleRegion());
        }
        pk->currentHandler(pksm::PKXHandler::OT);

        if (dest == 0)
        {
            if (slot < 0 || slot >= 6)
            {
                return -1;
            }
            /* O setter do time nao atualiza a contagem: ajustar. */
            if (slot + 1 > (int)g_sav->partyCount())
            {
                g_sav->partyCount((u8)(slot + 1));
            }
            g_sav->pkm(*pk, (u8)slot);
        }
        else
        {
            if (box < 0 || box >= g_sav->maxBoxes() || box_slot < 0 || box_slot >= 30)
            {
                return -1;
            }
            g_sav->pkm(*pk, (u8)box, (u8)box_slot, false);
        }
        return finishAndVerify() ? 0 : -2;
    }
    catch (...)
    {
        return -2;
    }
}

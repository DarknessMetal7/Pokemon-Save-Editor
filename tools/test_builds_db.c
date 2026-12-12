/* Teste no PC do leitor da base 3+3 (source/builds_db.c).
 * Uso: gcc -I tools/stubs -I source tools/test_builds_db.c \
 *        source/builds_db.c -o /tmp/test_builds_db
 *      /tmp/test_builds_db romfs/builds/builds.bin
 * Confere CRC, contagens por jogo, Umbreon em Black 2/White 2
 * (Foul Play + Heal Bell), Umbreon fora de Red/Blue, Deoxys fora
 * de Emerald e a conversao DV/Stat Exp da Gen 1. */
#include <stdio.h>
#include <string.h>
#include "builds_db.h"

static int falhas = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FALHA: %s\n", msg); falhas++; } \
} while (0)

int main(int argc, char** argv) {
    const char* path = (argc > 1) ? argv[1] : "romfs/builds/builds.bin";
    BuildPokemon b;
    BuildsDbInfo info;
    int j, dex, total = 0;
    static const int legitimos_esperados[16] = {
        151, 151, 251, 251, 386, 385, 385, 493,
        493, 493, 649, 649, 721, 721, 802, 807
    };

    CHECK(builds_db_abrir_caminho(path) == 1, "abrir builds.bin");
    if (!builds_db_ok()) { printf("base nao abriu\n"); return 1; }
    printf("CRC32: %08x (esperado %08x)\n", builds_db_crc32(),
           (unsigned)BUILDS_DB_CRC_ESPERADO);
    CHECK(builds_db_crc32() == BUILDS_DB_CRC_ESPERADO, "CRC32 da base");

    for (j = 0; j < 16; j++) {
        int n = 0;
        for (dex = 1; dex <= 1025; dex++)
            if (builds_db_legitimo(j, dex)) n++;
        printf("%-38s gen %d legitimos %d\n", builds_db_jogo_nome(j),
               builds_db_jogo_geracao(j), n);
        CHECK(n == legitimos_esperados[j], "contagem de legitimos por jogo");
        total += n;
    }
    CHECK(total == 7788, "7788 combinacoes especie x jogo");

    /* Umbreon (197) em Black 2/White 2 (jogo 11), competitivo 1:
     * Calm, Synchronize, Leftovers, Foul Play/Heal Bell/Wish/Protect. */
    CHECK(builds_db_ler(11, 197, 0, &b, &info) == 1, "ler Umbreon B2W2");
    CHECK(b.species == 197 && b.level == 100, "Umbreon especie/nivel");
    CHECK(b.nature == 20, "Umbreon nature Calm (20)");
    CHECK(b.ability == 28 && b.ability_slot == 0, "Umbreon Synchronize slot 0");
    CHECK(b.item == 211, "Umbreon Leftovers (211)");
    CHECK(b.moves[0] == 492 && b.moves[1] == 215 &&
          b.moves[2] == 273 && b.moves[3] == 182,
          "Umbreon golpes Foul Play/Heal Bell/Wish/Protect");
    CHECK(strcmp(info.papel, "Defensor") == 0, "Umbreon papel Defensor");
    CHECK(strcmp(info.origem, "curado") == 0, "Umbreon origem curado");
    /* EVs base HP252 Atk0 Def4 SpA0 SpD252 Spe0 ->
     * BuildPokemon HP Atk Def Spe SpA SpD = 252 0 4 0 0 252. */
    CHECK(b.evs[0] == 252 && b.evs[2] == 4 && b.evs[5] == 252 &&
          b.evs[3] == 0, "Umbreon EVs convertidos de ordem");

    /* Umbreon nao existe em Red/Blue: sem leitura, contorno vermelho. */
    CHECK(builds_db_legitimo(0, 197) == 0, "Umbreon fora de Red/Blue");
    CHECK(builds_db_ler(0, 197, 0, &b, &info) == 0, "nao le Umbreon em RB");
    CHECK(builds_db_primeiro_jogo_legitimo(197) == 2,
          "primeiro jogo do Umbreon = Gold/Silver");

    /* Deoxys (386): legitimo em Ruby/Sapphire, fora de Emerald/FRLG. */
    CHECK(builds_db_legitimo(4, 386) == 1, "Deoxys em RS");
    CHECK(builds_db_legitimo(5, 386) == 0, "Deoxys fora de Emerald");
    CHECK(builds_db_legitimo(6, 386) == 0, "Deoxys fora de FRLG");

    /* Gen 1: Pikachu em Yellow, DV 15 -> IV 31, Stat Exp -> EV 252,
     * sem nature/habilidade/item. */
    CHECK(builds_db_ler(1, 25, 3, &b, &info) == 1, "ler Pikachu Yellow hist");
    CHECK(info.sistema_antigo == 1, "Gen1 sistema DV/Stat Exp");
    CHECK(b.ivs[0] == 31 && b.evs[0] == 252, "Gen1 DV15->IV31, StatExp->EV252");
    CHECK(b.nature == 0 && b.ability == 0 && b.item == 0,
          "Gen1 sem nature/habilidade/item");

    /* Todas as variacoes de todos os legitimos leem e conferem. */
    {
        int lidas = 0, mv;
        for (j = 0; j < 16; j++)
            for (dex = 1; dex <= 1025; dex++) {
                if (!builds_db_legitimo(j, dex)) continue;
                for (mv = 0; mv < 6; mv++) {
                    if (builds_db_ler(j, dex, mv, &b, &info) != 1 ||
                        b.species != dex) {
                        printf("FALHA: ler jogo %d dex %d var %d\n", j, dex, mv);
                        falhas++;
                    } else lidas++;
                }
            }
        printf("variacoes lidas: %d (esperado 46728)\n", lidas);
        CHECK(lidas == 46728, "46728 variacoes");
    }

    /* Mapeamento versao do core -> grupo. */
    CHECK(builds_db_jogo_por_version(23) == 11, "B2 -> Black 2/White 2");
    CHECK(builds_db_jogo_por_version(38) == 1, "YW -> Yellow");
    CHECK(builds_db_jogo_por_version(999) == -1, "versao desconhecida -> -1");

    if (falhas == 0) printf("OK: todos os testes passaram\n");
    else printf("%d falha(s)\n", falhas);
    return falhas ? 1 : 0;
}

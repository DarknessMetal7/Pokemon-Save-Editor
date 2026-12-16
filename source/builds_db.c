/* Leitor da base 3+3 (builds.bin v1) — ver builds_db.h.
 * Layout exato (little-endian, gerador variacoes-por-jogo):
 *   cabecalho 64 B: "PKVB", u16 versao=1, u16 tam_cabecalho=64,
 *     u8 n_jogos=16, u8 tam_registro=24, u16 reservado,
 *     u32 total_registros, u32 off_tabela, u32 off_bitmask,
 *     u32 off_dicionarios, u32 off_registros, u32 crc32, 28 B zero.
 *     O CRC cobre registros seguidos dos dicionarios (nessa ordem).
 *   tabela de jogos: 16 x 12 B {u8 version_group, u8 geracao,
 *     u16 teto, u32 primeiro_registro, u16 legitimos, u16 zero}
 *   bitmasks: 16 x 129 B (bit dex-1 = especie legitima)
 *   dicionarios: u8 n_iv, u8 n_ev, n_iv x 6 B, n_ev x 6 x u16
 *   registros: 24 B {u16 dex, u8 jogo, u8 modo_var, u8 papel,
 *     u8 origem, u8 nature (255=sem), u8 hab_slot (0=sem,1,2,3=oculta),
 *     u16 habilidade, u16 item, u16 golpes[4], u8 padrao_iv,
 *     u8 padrao_ev, u8 nivel, u8 flags}
 *     flags: 1 oculta, 2 macho, 4 femea, 8 sem genero, 16 slot vazio.
 * Registros ordenados por jogo, dex, modo_var: o indice de uma
 * especie no jogo e o rank do dex na bitmask (popcount dos bits
 * anteriores), entao nao precisa de indice em memoria. */

#include "builds_db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BITMASK_BYTES 129 /* ceil(1025/8) */
#define MAX_PADROES 32

static FILE* db_file = NULL;
static int db_ok = 0;
static int db_tentou = 0;
static uint32_t db_crc = 0;
static uint32_t db_off_registros = 0;
static uint32_t db_total = 0;

typedef struct {
    uint8_t version_group;
    uint8_t geracao;
    uint16_t teto;
    uint32_t primeiro;
    uint16_t legitimos;
} JogoDb;
static JogoDb db_jogos[BUILDS_DB_JOGOS];
static uint8_t db_bitmask[BUILDS_DB_JOGOS][BITMASK_BYTES];
static uint8_t db_iv[MAX_PADROES][6];
static uint16_t db_ev[MAX_PADROES][6];
static int db_n_iv = 0, db_n_ev = 0;

/* Nomes dos 16 grupos, na ordem da base (dados/jogos.csv). */
static const char* const JOGO_NOMES[BUILDS_DB_JOGOS] = {
    "Pokemon Red/Blue", "Pokemon Yellow",
    "Pokemon Gold/Silver", "Pokemon Crystal",
    "Pokemon Ruby/Sapphire", "Pokemon Emerald",
    "Pokemon FireRed/LeafGreen",
    "Pokemon Diamond/Pearl", "Pokemon Platinum",
    "Pokemon HeartGold/SoulSilver",
    "Pokemon Black/White", "Pokemon Black 2/White 2",
    "Pokemon X/Y", "Pokemon Omega Ruby/Alpha Sapphire",
    "Pokemon Sun/Moon", "Pokemon Ultra Sun/Ultra Moon"
};

/* Papeis na ordem do dicionario da base (ordenados no gerador).
 * ASCII, sem acentos. */
static const char* const PAPEL_NOMES[] = {
    "Clima", "Defensivo", "Defensor", "Equilibrado", "Especial",
    "Fisico", "Misto", "Ofensivo", "Setup", "Suporte",
    "Trick Room", "Utilidade", "Velocidade"
};
#define N_PAPEIS ((int)(sizeof(PAPEL_NOMES) / sizeof(PAPEL_NOMES[0])))

static uint16_t rd16(const uint8_t* p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}
static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* CRC32 IEEE (mesmo do zlib.crc32 do gerador), em blocos. */
static uint32_t crc32_bloco(uint32_t crc, const uint8_t* dados, size_t n) {
    size_t i;
    int k;
    crc = ~crc;
    for (i = 0; i < n; i++) {
        crc ^= dados[i];
        for (k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1u));
    }
    return ~crc;
}

static int ler_em(uint32_t off, uint8_t* dst, size_t n) {
    if (db_file == NULL) return 0;
    if (fseek(db_file, (long)off, SEEK_SET) != 0) return 0;
    return fread(dst, 1, n, db_file) == n;
}

int builds_db_abrir_caminho(const char* path) {
    uint8_t cab[64];
    uint8_t buf[4096];
    uint32_t off_tabela, off_bitmask, off_dic, off_reg, crc_esperado;
    long tamanho;
    int i;

    if (db_ok) return 1;
    if (db_tentou && path == NULL) return 0;
    db_tentou = 1;
    if (db_file) { fclose(db_file); db_file = NULL; }

    db_file = fopen(path ? path : "romfs:/builds/builds.bin", "rb");
    if (!db_file) return 0;
    if (fseek(db_file, 0, SEEK_END) != 0) goto falha;
    tamanho = ftell(db_file);
    if (tamanho < 64) goto falha;
    if (!ler_em(0, cab, sizeof(cab))) goto falha;
    if (memcmp(cab, "PKVB", 4) != 0) goto falha;
    if (rd16(cab + 4) != 1 || rd16(cab + 6) != 64) goto falha;
    if (cab[8] != BUILDS_DB_JOGOS || cab[9] != 24) goto falha;
    db_total = rd32(cab + 12);
    off_tabela = rd32(cab + 16);
    off_bitmask = rd32(cab + 20);
    off_dic = rd32(cab + 24);
    off_reg = rd32(cab + 28);
    crc_esperado = rd32(cab + 32);
    /* Offsets crescentes e tamanho exato: arquivo truncado ou de
     * outra versao nao e usado (UI cai para os builds antigos). */
    if (off_tabela != 64) goto falha;
    if (off_bitmask != off_tabela + BUILDS_DB_JOGOS * 12u) goto falha;
    if (off_dic != off_bitmask + BUILDS_DB_JOGOS * BITMASK_BYTES) goto falha;
    if (off_reg <= off_dic || off_reg > (uint32_t)tamanho) goto falha;
    if ((uint32_t)tamanho != off_reg + db_total * 24u) goto falha;
    db_off_registros = off_reg;

    for (i = 0; i < BUILDS_DB_JOGOS; i++) {
        uint8_t t[12];
        if (!ler_em(off_tabela + (uint32_t)i * 12u, t, sizeof(t))) goto falha;
        db_jogos[i].version_group = t[0];
        db_jogos[i].geracao = t[1];
        db_jogos[i].teto = rd16(t + 2);
        db_jogos[i].primeiro = rd32(t + 4);
        db_jogos[i].legitimos = rd16(t + 8);
        if (db_jogos[i].geracao < 1 || db_jogos[i].geracao > 7) goto falha;
        if (db_jogos[i].primeiro + (uint32_t)db_jogos[i].legitimos * 6u > db_total)
            goto falha;
    }
    if (!ler_em(off_bitmask, &db_bitmask[0][0],
                BUILDS_DB_JOGOS * BITMASK_BYTES)) goto falha;

    /* Dicionarios: cabem entre off_dic e off_reg. */
    {
        uint8_t cab_dic[2];
        uint32_t esperado;
        if (!ler_em(off_dic, cab_dic, 2)) goto falha;
        db_n_iv = cab_dic[0];
        db_n_ev = cab_dic[1];
        if (db_n_iv == 0 || db_n_iv > MAX_PADROES ||
            db_n_ev == 0 || db_n_ev > MAX_PADROES) goto falha;
        esperado = 2u + (uint32_t)db_n_iv * 6u + (uint32_t)db_n_ev * 12u;
        if (off_dic + esperado != off_reg) goto falha;
        if (!ler_em(off_dic + 2, &db_iv[0][0], (size_t)db_n_iv * 6u)) goto falha;
        for (i = 0; i < db_n_ev; i++) {
            uint8_t t[12];
            int s;
            if (!ler_em(off_dic + 2u + (uint32_t)db_n_iv * 6u +
                        (uint32_t)i * 12u, t, sizeof(t))) goto falha;
            for (s = 0; s < 6; s++) db_ev[i][s] = rd16(t + s * 2);
        }
    }

    /* CRC32 de registros + dicionarios (ordem do gerador). Le em
     * blocos de 4 KB: ~1,1 MB uma vez na abertura, sem guardar. */
    {
        uint32_t crc = 0;
        uint32_t restante = db_total * 24u;
        if (fseek(db_file, (long)off_reg, SEEK_SET) != 0) goto falha;
        while (restante > 0) {
            size_t ler = restante > sizeof(buf) ? sizeof(buf) : restante;
            if (fread(buf, 1, ler, db_file) != ler) goto falha;
            crc = crc32_bloco(crc, buf, ler);
            restante -= (uint32_t)ler;
        }
        restante = off_reg - off_dic;
        if (fseek(db_file, (long)off_dic, SEEK_SET) != 0) goto falha;
        while (restante > 0) {
            size_t ler = restante > sizeof(buf) ? sizeof(buf) : restante;
            if (fread(buf, 1, ler, db_file) != ler) goto falha;
            crc = crc32_bloco(crc, buf, ler);
            restante -= (uint32_t)ler;
        }
        if (crc != crc_esperado) goto falha;
        db_crc = crc;
    }

    db_ok = 1;
    return 1;

falha:
    if (db_file) { fclose(db_file); db_file = NULL; }
    db_ok = 0;
    db_crc = 0;
    return 0;
}

int builds_db_abrir(void) {
    if (db_ok) return 1;
    if (db_tentou) return 0;
    return builds_db_abrir_caminho(NULL);
}

void builds_db_fechar(void) {
    if (db_file) { fclose(db_file); db_file = NULL; }
    db_ok = 0;
    db_crc = 0;
}

int builds_db_ok(void) { return db_ok; }
uint32_t builds_db_crc32(void) { return db_ok ? db_crc : 0; }

const char* builds_db_jogo_nome(int jogo) {
    if (jogo < 0 || jogo >= BUILDS_DB_JOGOS) return "?";
    return JOGO_NOMES[jogo];
}
int builds_db_jogo_geracao(int jogo) {
    if (!db_ok || jogo < 0 || jogo >= BUILDS_DB_JOGOS) return 0;
    return db_jogos[jogo].geracao;
}
int builds_db_jogo_teto(int jogo) {
    if (!db_ok || jogo < 0 || jogo >= BUILDS_DB_JOGOS) return 0;
    return db_jogos[jogo].teto;
}

int builds_db_legitimo(int jogo, int dex) {
    int bit;
    if (!db_ok || jogo < 0 || jogo >= BUILDS_DB_JOGOS) return 0;
    if (dex < 1 || dex > 1025) return 0;
    bit = dex - 1;
    return (db_bitmask[jogo][bit / 8] >> (bit % 8)) & 1;
}

int builds_db_primeiro_jogo_legitimo(int dex) {
    int j;
    for (j = 0; j < BUILDS_DB_JOGOS; j++)
        if (builds_db_legitimo(j, dex)) return j;
    return -1;
}

/* Codigos de versao do core (pksmcore_version_id, valores do enum
 * GameVersion documentados em pksmcore_wrap.h) -> grupo da base.
 * Gemeos que o core nao distingue (Ruby/Sapphire, FireRed/LeafGreen)
 * caem no mesmo grupo, que e o agrupamento da base. */
int builds_db_jogo_por_version(int version_id) {
    switch (version_id) {
    case 35: case 36: case 37: return 0;  /* RD/GN/BU */
    case 38: return 1;                    /* YW */
    case 39: case 40: return 2;           /* GD/SV */
    case 41: return 3;                    /* C */
    case 1: case 2: return 4;             /* S/R */
    case 3: return 5;                     /* E */
    case 4: case 5: return 6;             /* FR/LG */
    case 10: case 11: return 7;           /* D/P */
    case 12: return 8;                    /* Pt */
    case 7: case 8: return 9;             /* HG/SS */
    case 20: case 21: return 10;          /* W/B */
    case 22: case 23: return 11;          /* W2/B2 */
    case 24: case 25: return 12;          /* X/Y */
    case 26: case 27: return 13;          /* AS/OR */
    case 30: case 31: return 14;          /* SN/MN */
    case 32: case 33: return 15;          /* US/UM */
    default: return -1;
    }
}

/* Rank do dex entre os legitimos do jogo (0-based), -1 se nao for. */
static int rank_no_jogo(int jogo, int dex) {
    int bit = dex - 1, i, rank = 0;
    if (!builds_db_legitimo(jogo, dex)) return -1;
    for (i = 0; i < bit / 8; i++) {
        uint8_t b = db_bitmask[jogo][i];
        while (b) { rank += b & 1; b >>= 1; }
    }
    {
        uint8_t b = (uint8_t)(db_bitmask[jogo][bit / 8] &
                              ((1u << (bit % 8)) - 1u));
        while (b) { rank += b & 1; b >>= 1; }
    }
    return rank;
}

int builds_db_ler(int jogo, int dex, int modo_var,
                  BuildPokemon* out, BuildsDbInfo* info) {
    uint8_t r[24];
    int rank, geracao, s;
    uint32_t indice;
    /* Ordem da base -> ordem do BuildPokemon:
     * base  HP Atk Def SpA SpD Spe (0 1 2 3 4 5)
     * build HP Atk Def Spe SpA SpD (0 1 2 5 3 4) */
    static const int ORDEM[6] = {0, 1, 2, 5, 3, 4};

    if (!db_ok || !out) return 0;
    if (modo_var < 0 || modo_var > 5) return 0;
    rank = rank_no_jogo(jogo, dex);
    if (rank < 0) return 0;
    indice = db_jogos[jogo].primeiro + (uint32_t)rank * 6u + (uint32_t)modo_var;
    if (indice >= db_total) return 0;
    if (!ler_em(db_off_registros + indice * 24u, r, sizeof(r))) return 0;
    /* Confere o registro: base desalinhada nao vira build errado. */
    if (rd16(r) != (uint16_t)dex || r[2] != (uint8_t)jogo ||
        r[3] != (uint8_t)modo_var) return 0;
    if (r[20] >= db_n_iv || r[21] >= db_n_ev) return 0;

    geracao = db_jogos[jogo].geracao;
    memset(out, 0, sizeof(*out));
    out->species = (u16)dex;
    out->form = 0;
    out->level = r[22] ? r[22] : 100;
    out->nature = (r[6] == 255 || r[6] > 24) ? 0 : r[6];
    /* Slot da base: 0 sem habilidade, 1/2 normais, 3 oculta.
     * BuildPokemon/shim: 0, 1, 2 (2 = oculta). */
    out->ability_slot = (r[7] >= 1 && r[7] <= 3) ? (u8)(r[7] - 1) : 0;
    out->ability = rd16(r + 8);
    out->item = rd16(r + 10);
    for (s = 0; s < 4; s++) out->moves[s] = rd16(r + 12 + s * 2);
    for (s = 0; s < 6; s++) {
        uint8_t iv = db_iv[r[20]][ORDEM[s]];
        uint16_t ev = db_ev[r[21]][ORDEM[s]];
        if (geracao <= 2) {
            /* DV 0-15 -> IV 0-31 (o shim faz IV*15/31 de volta);
             * Stat Exp (65535) -> EV 252, pois o shim liga o
             * Stat Exp maximo para qualquer EV > 0. */
            out->ivs[s] = (u8)((iv * 31 + 7) / 15);
            out->evs[s] = ev ? 252 : 0;
        } else {
            out->ivs[s] = iv > 31 ? 31 : iv;
            out->evs[s] = ev > 252 ? 252 : (u8)ev;
        }
    }
    out->shiny = 0; /* a base nao forca shiny */
    if (r[23] & 8) out->gender = 2;       /* sem genero */
    else if (r[23] & 4) out->gender = 1;  /* femea */
    else out->gender = 0;                 /* macho / qualquer */
    out->name = NULL;
    out->desc = NULL;

    if (info) {
        memset(info, 0, sizeof(*info));
        info->papel = (r[4] < N_PAPEIS) ? PAPEL_NOMES[r[4]] : "?";
        /* Origem honesta: gerado aparece como sugestao. */
        info->origem = (r[5] == 1) ? "curado" :
                       (r[5] == 2) ? "curado adaptado" : "sugestao";
        info->modo_var = modo_var;
        info->habilidade_oculta = (r[23] & 1) ? 1 : 0;
        for (s = 0; s < 6; s++) {
            info->ivs_orig[s] = db_iv[r[20]][s];
            info->evs_orig[s] = db_ev[r[21]][s];
        }
        info->sistema_antigo = (geracao <= 2) ? 1 : 0;
    }
    return 1;
}

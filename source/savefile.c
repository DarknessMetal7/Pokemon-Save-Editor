#include "savefile.h"
#include "pksmcore_wrap.h"

/* V2: toda a edicao do save passa pelo PKSM-Core (shim
 * pksmcore_wrap.*). Este arquivo so adapta a API antiga (usada por
 * main.c) para o shim e cuida do arquivo/.bak. Os parametros
 * (buf, g) das funcoes de leitura sao mantidos por compatibilidade
 * com main.c; o trabalho real usa a sessao do core aberta em
 * savefile_load. */

/* Title IDs e tamanhos — ver docs/deteccao-multigeracao.md §2-3
 * (fontes citadas la). Os offsets/checksums por jogo nao estao
 * aqui: o core os conhece (SavXY/SavORAS/SavSUMO/SavUSUM,
 * Sav1/Sav2/Sav3/Sav4/Sav5). O tamanho e o Title ID sao so DICAS:
 * o save e reconhecido pelo conteudo em savefile_load().
 * Ordem: dentro de cada (geracao, tamanho), a entrada mais comum
 * vem primeiro (Red ENG, Gold ENG, Diamond, X) — ela e o
 * "palpite" de game_by_size()/game_by_gen_size() quando a pasta
 * nao traz um identificador conhecido. */
const GameInfo GAME_LIST[57] = {
    /* 3DS (Gen 6/7) — Title IDs verificados no PKHeX (como na V1). */
    {"0004000000055D00", "Pokemon X", 0x65600, 6},
    {"0004000000055E00", "Pokemon Y", 0x65600, 6},
    {"000400000011C400", "Pokemon Omega Ruby", 0x76000, 6},
    {"000400000011C500", "Pokemon Alpha Sapphire", 0x76000, 6},
    {"0004000000164800", "Pokemon Sun", 0x6BE00, 7},
    {"0004000000175E00", "Pokemon Moon", 0x6BE00, 7},
    {"00040000001B5000", "Pokemon Ultra Sun", 0x6CC00, 7},
    {"00040000001B5100", "Pokemon Ultra Moon", 0x6CC00, 7},
    /* Virtual Console Gen 1 — ENG (USA/EUR: o mesmo Title ID e
     * vendido nas duas regioes). Save "main" de 32 KiB (0x8000). */
    {"0004000000171000", "Pokemon Red (VC)", 0x8000, 1},
    {"0004000000171100", "Pokemon Blue (VC)", 0x8000, 1},
    {"0004000000171200", "Pokemon Yellow (VC)", 0x8000, 1},
    /* Virtual Console Gen 1 — JPN. */
    {"0004000000170C00", "Pokemon Red (VC, JPN)", 0x8000, 1},
    {"0004000000170D00", "Pokemon Green (VC, JPN)", 0x8000, 1},
    {"0004000000170E00", "Pokemon Blue (VC, JPN)", 0x8000, 1},
    {"0004000000170F00", "Pokemon Yellow (VC, JPN)", 0x8000, 1},
    /* Virtual Console Gen 1 — GER / FRA / ESP / ITA. */
    {"0004000000171300", "Pokemon Red (VC, ALE)", 0x8000, 1},
    {"0004000000171400", "Pokemon Blue (VC, ALE)", 0x8000, 1},
    {"0004000000171500", "Pokemon Yellow (VC, ALE)", 0x8000, 1},
    {"0004000000171600", "Pokemon Red (VC, FRA)", 0x8000, 1},
    {"0004000000171700", "Pokemon Blue (VC, FRA)", 0x8000, 1},
    {"0004000000171800", "Pokemon Yellow (VC, FRA)", 0x8000, 1},
    {"0004000000171900", "Pokemon Red (VC, ESP)", 0x8000, 1},
    {"0004000000171A00", "Pokemon Blue (VC, ESP)", 0x8000, 1},
    {"0004000000171B00", "Pokemon Yellow (VC, ESP)", 0x8000, 1},
    {"0004000000171C00", "Pokemon Red (VC, ITA)", 0x8000, 1},
    {"0004000000171D00", "Pokemon Blue (VC, ITA)", 0x8000, 1},
    {"0004000000171E00", "Pokemon Yellow (VC, ITA)", 0x8000, 1},
    /* Virtual Console Gen 2 — ENG (USA/EUR). Save "main" de 32 KiB. */
    {"0004000000172600", "Pokemon Gold (VC)", 0x8000, 2},
    {"0004000000172700", "Pokemon Silver (VC)", 0x8000, 2},
    {"0004000000172800", "Pokemon Crystal (VC)", 0x8000, 2},
    /* Virtual Console Gen 2 — JPN. Crystal JPN: tamanho -1 (a
     * confirmar — o cartucho JPN de Crystal usa SRAM de 64 KiB;
     * o VC pode entregar 32 KiB ou 64 KiB; o core decide). */
    {"0004000000172300", "Pokemon Gold (VC, JPN)", 0x8000, 2},
    {"0004000000172400", "Pokemon Silver (VC, JPN)", 0x8000, 2},
    {"0004000000172500", "Pokemon Crystal (VC, JPN)", -1, 2},
    /* Virtual Console Gen 2 — GER / FRA / ESP / ITA / KOR. */
    {"0004000000172900", "Pokemon Gold (VC, ALE)", 0x8000, 2},
    {"0004000000172A00", "Pokemon Silver (VC, ALE)", 0x8000, 2},
    {"0004000000172B00", "Pokemon Crystal (VC, ALE)", 0x8000, 2},
    {"0004000000172C00", "Pokemon Gold (VC, FRA)", 0x8000, 2},
    {"0004000000172D00", "Pokemon Silver (VC, FRA)", 0x8000, 2},
    {"0004000000172E00", "Pokemon Crystal (VC, FRA)", 0x8000, 2},
    {"0004000000172F00", "Pokemon Gold (VC, ESP)", 0x8000, 2},
    {"0004000000173000", "Pokemon Silver (VC, ESP)", 0x8000, 2},
    {"0004000000173100", "Pokemon Crystal (VC, ESP)", 0x8000, 2},
    {"0004000000173200", "Pokemon Gold (VC, ITA)", 0x8000, 2},
    {"0004000000173300", "Pokemon Silver (VC, ITA)", 0x8000, 2},
    {"0004000000173400", "Pokemon Crystal (VC, ITA)", 0x8000, 2},
    {"0004000000173500", "Pokemon Gold (VC, COR)", 0x8000, 2},
    {"0004000000173600", "Pokemon Silver (VC, COR)", 0x8000, 2},
    /* Cartucho DS (Gen 4/5) — a pasta do Checkpoint comeca com o
     * codigo de 4 letras do cartucho (ex: "ADAE POKEMON D").
     * Save "main" de 512 KiB (0x80000). */
    {"ADAE", "Pokemon Diamond", 0x80000, 4},
    {"APAE", "Pokemon Pearl", 0x80000, 4},
    {"CPUE", "Pokemon Platinum", 0x80000, 4},
    {"IPKE", "Pokemon HeartGold", 0x80000, 4},
    {"IPGE", "Pokemon SoulSilver", 0x80000, 4},
    {"IRBO", "Pokemon Black", 0x80000, 5},
    {"IRAO", "Pokemon White", 0x80000, 5},
    {"IREO", "Pokemon Black 2", 0x80000, 5},
    {"IRDO", "Pokemon White 2", 0x80000, 5},
    /* GBA VC inject (Gen 3) — NAO existe Pokemon GBA VC oficial
     * (ver doc §4): injects usam Title IDs arbitrarios, entao nao
     * ha dica de titulo (NULL). O tamanho 128 KiB (0x20000) e o
     * do .sav 1024kbit que o Checkpoint entrega. O core distingue
     * RS/E/FRLG pelo conteudo; o nome sai combinado (o core nao
     * distingue Ruby/Sapphire nem FireRed/LeafGreen). */
    {NULL, "Pokemon GBA (Gen 3, VC inject)", 0x20000, 3},
};
const int GAME_COUNT = 57;

const GameInfo* game_by_size(long size) {
    int i;
    for (i = 0; i < GAME_COUNT; i++)
        if (GAME_LIST[i].size >= 0 && GAME_LIST[i].size == size) return &GAME_LIST[i];
    return NULL;
}
const GameInfo* game_by_title(const char* title_id) {
    int i;
    size_t n;
    if (!title_id) return NULL;
    /* Comparacao por PREFIXO: a pasta do Checkpoint e
     * "<identificador> <nome do jogo>" (ex: "0004000000171000
     * Pokemon Red Version", "ADAE POKEMON D"). O identificador
     * tem 16 hex (3DS/VC) ou 4 letras (DS). Antes era strcmp do
     * nome inteiro, que nunca casava com o sufixo. */
    for (i = 0; i < GAME_COUNT; i++) {
        if (!GAME_LIST[i].title_id) continue;
        n = strlen(GAME_LIST[i].title_id);
        if (strncmp(title_id, GAME_LIST[i].title_id, n) == 0) return &GAME_LIST[i];
    }
    return NULL;
}

/* Primeira entrada com esta geracao E este tamanho (dica quando a
 * pasta nao traz identificador). Entradas com size -1 nao casam. */
static const GameInfo* game_by_gen_size(int gen, long size) {
    int i;
    for (i = 0; i < GAME_COUNT; i++)
        if (GAME_LIST[i].gen == gen && GAME_LIST[i].size >= 0 &&
            GAME_LIST[i].size == size) return &GAME_LIST[i];
    return NULL;
}

/* Entradas genericas (uma por geracao) para o caso em que nem o
 * Title ID nem geracao+tamanho identificam o jogo: o nome vem do
 * core (pksmcore_game_name), que e sempre exato. Sao estaticas
 * porque main.c guarda o ponteiro em curGame. */
static GameInfo g_generic[7];
static char g_generic_names[7][48];
static const GameInfo* generic_game(int gen, long size) {
    int idx = gen - 1;
    char name[48];
    if (gen < 1 || gen > 7) return NULL;
    if (pksmcore_game_name(name, sizeof(name)) != 0)
        snprintf(name, sizeof(name), "Pokemon (Gen %d)", gen);
    snprintf(g_generic_names[idx], sizeof(g_generic_names[idx]), "%s", name);
    g_generic[idx].title_id = NULL;
    g_generic[idx].name = g_generic_names[idx];
    g_generic[idx].size = size;
    g_generic[idx].gen = gen;
    return &g_generic[idx];
}

/* Extrai a pasta do jogo de um caminho
 * ".../saves/<pasta-do-jogo>/<slot>/main" -> "<pasta-do-jogo>".
 * NULL se o caminho nao tiver esse formato. */
static const char* game_folder_from_path(const char* path, char* out, size_t n) {
    const char* end;
    const char* slash1;
    const char* slash2;
    size_t len;
    if (!path || !out || n == 0) return NULL;
    end = strrchr(path, '/'); /* antes de "main" */
    if (!end || end == path) return NULL;
    slash1 = end - 1;
    while (slash1 > path && *slash1 != '/') slash1--; /* antes do slot */
    if (*slash1 != '/') return NULL;
    slash2 = slash1 - 1;
    while (slash2 > path && *slash2 != '/') slash2--; /* antes da pasta do jogo */
    if (*slash2 != '/') return NULL;
    len = (size_t)(slash1 - slash2 - 1);
    if (len == 0 || len >= n) return NULL;
    memcpy(out, slash2 + 1, len);
    out[len] = '\0';
    return out;
}

static int g_openChecksumsOk = -1;

int savefile_load(const char* path, u8** out_buf, long* out_size,
                  const GameInfo** out_game) {
    FILE* f;
    long sz;
    u8* buf;
    const GameInfo* g = NULL;
    char folder[128];
    int gen;
    if (!path || !out_buf || !out_size || !out_game) return -1;
    f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return -1; }
    /* Nao rejeita mais por tamanho (-2 some como rejeicao): carrega
     * qualquer arquivo e deixa o core decidir se e um save valido.
     * Um arquivo de outro formato (ex: hack ROM com layout que o
     * core nao conhece) cai no -5 abaixo, SEM escrever nada. */
    buf = (u8*)malloc((size_t)sz);
    if (!buf) { fclose(f); return -4; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf); fclose(f); return -3;
    }
    fclose(f);
    /* Abre a sessao do core sobre o buffer (o core edita o buffer
     * em place; a sessao morre em savefile_close, antes do free). */
    if (pksmcore_open(buf, (u32)sz) != 0) {
        free(buf);
        return -5;
    }
    gen = pksmcore_generation();
    if (gen < 1 || gen > 7) {
        /* O core reconheceu (LGPE, Gen 8/9), mas o app so cobre
         * Gen 1-7: recusa SEM escrever nada. */
        savefile_close();
        free(buf);
        return -6;
    }
    /* Identificacao do jogo (so para exibicao; o core ja decidiu a
     * geracao e a versao): 1) Title ID/codigo da pasta, 2) geracao
     * + tamanho, 3) entrada generica com o nome exato do core. */
    if (game_folder_from_path(path, folder, sizeof(folder)) != NULL)
        g = game_by_title(folder);
    if (!g) g = game_by_gen_size(gen, sz);
    if (!g) g = generic_game(gen, sz);
    g_openChecksumsOk = pksmcore_open_checksums_ok();
    *out_buf = buf; *out_size = sz; *out_game = g;
    return 0;
}

void savefile_close(void) {
    pksmcore_close();
    g_openChecksumsOk = -1;
}

int savefile_open_checksums_ok(void) {
    return g_openChecksumsOk;
}

int savefile_generation(void) {
    return pksmcore_generation();
}

int savefile_version_id(void) {
    return pksmcore_version_id();
}

int savefile_game_name(char* out, size_t n) {
    return pksmcore_game_name(out, n);
}

static long file_size_of(const char* path) {
    FILE* f = fopen(path, "rb");
    long sz;
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fclose(f);
    return sz;
}

/* Grava via temporario + rename, checando fwrite/fclose e o
 * tamanho final — igual ao Cloner. Antes abria o save direto com
 * "wb": se a escrita falhasse no meio (SD cheio/removido), o
 * original ja tinha sido truncado e so o .bak salvava. */
int savefile_write(const char* path, const u8* buf, long size) {
    char tmp[600];
    FILE* f;
    if (!path || !buf || size <= 0) return -1;
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) return -1;
    if (fwrite(buf, 1, (size_t)size, f) != (size_t)size) {
        fclose(f); remove(tmp); return -1;
    }
    if (fclose(f) != 0) { remove(tmp); return -1; }
    if (file_size_of(tmp) != size) { remove(tmp); return -1; }
    if (rename(tmp, path) != 0) { remove(tmp); return -1; }
    if (file_size_of(path) != size) return -1;
    return 0;
}

/* Copia atomica (tmp+rename): backup nao trunca o .bak anterior e
 * restore nao trunca o save antes de a copia estar completa e com
 * o tamanho conferido (auditoria 2026-12-20, irmaos Editor/Cloner/
 * Tomodachi). */
static int copy_file(const char* src, const char* dst) {
    FILE* in = fopen(src, "rb");
    FILE* out;
    u8 buf[8192];
    char tmp[600];
    size_t n;
    int ok = 1;
    if (!in) return 0;
    snprintf(tmp, sizeof(tmp), "%s.tmp", dst);
    out = fopen(tmp, "wb");
    if (!out) { fclose(in); return 0; }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { ok = 0; break; }
    }
    if (ferror(in)) ok = 0;
    if (fclose(out) != 0) ok = 0;
    fclose(in);
    if (ok && file_size_of(tmp) != file_size_of(src)) ok = 0;
    if (!ok) { remove(tmp); return 0; }
    if (rename(tmp, dst) != 0) { remove(tmp); return 0; }
    return file_size_of(dst) == file_size_of(src);
}

int savefile_backup(const char* path) {
    char bak[600];
    if (!path) return 0;
    snprintf(bak, sizeof(bak), "%s.bak", path);
    if (!copy_file(path, bak)) { remove(bak); return 0; }
    return 1;
}
int savefile_restore(const char* path) {
    char bak[600];
    if (!path) return 0;
    snprintf(bak, sizeof(bak), "%s.bak", path);
    return copy_file(bak, path);
}

u32 savefile_money(const u8* buf, const GameInfo* g) {
    (void)buf; (void)g;
    return pksmcore_money();
}

int savefile_party_count(const u8* buf, const GameInfo* g) {
    (void)buf; (void)g;
    return pksmcore_party_count();
}

int savefile_party_slot_empty(const u8* buf, const GameInfo* g, int slot) {
    int r;
    (void)buf; (void)g;
    r = pksmcore_party_slot_empty(slot);
    return r < 0 ? 1 : r;
}

int savefile_read_party(const u8* buf, const GameInfo* g, int slot, PartyPkm* out) {
    PksmPartyPkm tmp;
    int i, r;
    (void)buf; (void)g;
    if (!out || slot < 0 || slot >= 6) return -1;
    memset(out, 0, sizeof(*out));
    r = pksmcore_read_party(slot, &tmp);
    if (r != 0) { out->empty = 1; return -1; }
    out->species = tmp.species;
    out->level = tmp.level;
    out->shiny = tmp.shiny;
    out->nature = tmp.nature;
    for (i = 0; i < 4; i++) out->moves[i] = tmp.moves[i];
    out->tid = tmp.tid;
    out->sid = tmp.sid;
    snprintf(out->ot_name, sizeof(out->ot_name), "%s", tmp.ot_name);
    out->empty = 0;
    return 0;
}

int savefile_set_money_max(u8* buf, const GameInfo* g) {
    (void)buf; (void)g;
    /* Cap da geracao do save aberto (999999 em Gen 1-5, 9999999
     * em Gen 6/7); o shim tambem limita por dentro. */
    return pksmcore_set_money(pksmcore_money_max());
}

int savefile_set_level100(u8* buf, const GameInfo* g, int slot) {
    (void)buf; (void)g;
    return pksmcore_set_level100(slot);
}

int savefile_toggle_shiny(u8* buf, const GameInfo* g, int slot) {
    (void)buf; (void)g;
    return pksmcore_toggle_shiny(slot);
}

int savefile_find_free_box(const u8* buf, const GameInfo* g,
                           int* out_box, int* out_slot) {
    (void)buf; (void)g;
    return pksmcore_find_free_box(out_box, out_slot);
}

int savefile_box_species(const u8* buf, const GameInfo* g, int box, int slot) {
    (void)buf; (void)g;
    return pksmcore_box_species(box, slot);
}

int savefile_read_box(const u8* buf, const GameInfo* g, int box, int slot, PartyPkm* out) {
    PksmPartyPkm tmp;
    int i, r;
    (void)buf; (void)g;
    if (!out || box < 0 || slot < 0 || slot >= 30) return -1;
    memset(out, 0, sizeof(*out));
    r = pksmcore_read_box(box, slot, &tmp);
    if (r != 0) { out->empty = 1; return -1; }
    out->species = tmp.species;
    out->level = tmp.level;
    out->shiny = tmp.shiny;
    out->nature = tmp.nature;
    for (i = 0; i < 4; i++) out->moves[i] = tmp.moves[i];
    out->tid = tmp.tid;
    out->sid = tmp.sid;
    snprintf(out->ot_name, sizeof(out->ot_name), "%s", tmp.ot_name);
    out->empty = 0;
    return 0;
}

int savefile_clone_build(const BuildPokemon* b, u32 seed,
                         int met_year, int met_month, int met_day,
                         int dest, int slot, int box, int box_slot) {
    PksmBuild pb;
    int i;
    if (!b) return CLONE_ERRO_ARGS;
    memset(&pb, 0, sizeof(pb));
    pb.species = b->species;
    pb.form = b->form;
    pb.level = b->level;
    pb.nature = b->nature;
    pb.ability = b->ability;
    pb.ability_slot = b->ability_slot;
    pb.item = b->item;
    for (i = 0; i < 4; i++) pb.moves[i] = b->moves[i];
    for (i = 0; i < 6; i++) { pb.ivs[i] = b->ivs[i]; pb.evs[i] = b->evs[i]; }
    pb.shiny = b->shiny;
    pb.gender = b->gender;
    return pksmcore_clone_build(&pb, seed, met_year, met_month, met_day,
                                dest, slot, box, box_slot);
}

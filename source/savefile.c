#include "savefile.h"
#include "pksmcore_wrap.h"

/* V2: toda a edicao do save passa pelo PKSM-Core (shim
 * pksmcore_wrap.*). Este arquivo so adapta a API antiga (usada por
 * main.c) para o shim e cuida do arquivo/.bak. Os parametros
 * (buf, g) das funcoes de leitura sao mantidos por compatibilidade
 * com main.c; o trabalho real usa a sessao do core aberta em
 * savefile_load. */

/* Title IDs e tamanhos verificados no PKHeX (como na V1). Os
 * offsets/checksums por jogo nao estao mais aqui: o core os
 * conhece (SavXY/SavORAS/SavSUMO/SavUSUM). */
const GameInfo GAME_LIST[8] = {
    {"0004000000055D00", "Pokemon X", 0x65600, 6},
    {"0004000000055E00", "Pokemon Y", 0x65600, 6},
    {"000400000011C400", "Pokemon Omega Ruby", 0x76000, 6},
    {"000400000011C500", "Pokemon Alpha Sapphire", 0x76000, 6},
    {"0004000000164800", "Pokemon Sun", 0x6BE00, 7},
    {"0004000000175E00", "Pokemon Moon", 0x6BE00, 7},
    {"00040000001B5000", "Pokemon Ultra Sun", 0x6CC00, 7},
    {"00040000001B5100", "Pokemon Ultra Moon", 0x6CC00, 7},
};
const int GAME_COUNT = 8;

const GameInfo* game_by_size(long size) {
    int i;
    for (i = 0; i < GAME_COUNT; i++)
        if (GAME_LIST[i].size == size) return &GAME_LIST[i];
    return NULL;
}
const GameInfo* game_by_title(const char* title_id) {
    int i;
    if (!title_id) return NULL;
    for (i = 0; i < GAME_COUNT; i++)
        if (strcmp(GAME_LIST[i].title_id, title_id) == 0) return &GAME_LIST[i];
    return NULL;
}

static int g_openChecksumsOk = -1;

int savefile_load(const char* path, u8** out_buf, long* out_size,
                  const GameInfo** out_game) {
    FILE* f;
    long sz;
    u8* buf;
    const GameInfo* g;
    if (!path || !out_buf || !out_size || !out_game) return -1;
    f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    g = game_by_size(sz);
    if (!g) { fclose(f); return -2; }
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

int savefile_write(const char* path, const u8* buf, long size) {
    FILE* f;
    if (!path || !buf || size <= 0) return -1;
    f = fopen(path, "wb");
    if (!f) return -1;
    if (fwrite(buf, 1, (size_t)size, f) != (size_t)size) {
        fclose(f); return -1;
    }
    fclose(f);
    return 0;
}

static int copy_file(const char* src, const char* dst) {
    FILE* in = fopen(src, "rb");
    FILE* out;
    u8 tmp[8192];
    size_t n;
    if (!in) return 0;
    out = fopen(dst, "wb");
    if (!out) { fclose(in); return 0; }
    while ((n = fread(tmp, 1, sizeof(tmp), in)) > 0) {
        if (fwrite(tmp, 1, n, out) != n) {
            fclose(in); fclose(out); return 0;
        }
    }
    fclose(in); fclose(out);
    return 1;
}

int savefile_backup(const char* path) {
    char bak[600];
    if (!path) return 0;
    snprintf(bak, sizeof(bak), "%s.bak", path);
    return copy_file(path, bak);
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
    return pksmcore_set_money(9999999);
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
    if (!b) return -1;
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

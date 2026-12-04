#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include "database.h"
#include "savefile.h"
#include "listas.h"
#include "enciclopedia.h"

/* Pokemon Save Editor V2 (PKSM-Core) - por Darkness Metal
 * Editor de saves de Pokemon X/Y, ORAS e Sun/Moon/USUM no 3DS.
 * Le saves descriptografados do Checkpoint (arquivo "main").
 * Interface toda em pt-BR. SEMPRE faz .bak antes de editar e
 * restaura de verdade se a verificacao falhar. O motor de saves
 * e o PKSM-Core do FlagBrew (GPL-3.0): a cada edicao ele re-cripto-
 * grafa os PKMs, recalcula os checksums de TODOS os blocos e
 * re-assina o save (Gen 7), e o app verifica os checksums antes
 * de confirmar. Se o jogo recusar o save, restaure o .bak (Y). */

#define COL_RESET   "\x1b[0m"
#define COL_RED     "\x1b[31;1m"
#define COL_GREEN   "\x1b[32;1m"
#define COL_YELLOW  "\x1b[33;1m"
#define COL_MAGENTA "\x1b[35;1m"
#define COL_CYAN    "\x1b[36;1m"
#define COL_WHITE   "\x1b[37;1m"
#define COL_GRAY    "\x1b[90m"
#define COL_DARK    COL_MAGENTA
#define COL_BALL    COL_YELLOW

#define MAX_SAVES 20
#define MAX_PATH 512
#define MONEY_MAX 9999999

enum {
    SCR_MENU = 0, SCR_SAVES, SCR_PARTY, SCR_LIST, SCR_BUILD,
    SCR_CLONE_DEST, SCR_CLONE_SLOT, SCR_AJUDA, SCR_AJUDA_TEXTO, SCR_TM
};
enum { CONF_NONE = 0, CONF_MONEY, CONF_LEVEL, CONF_SHINY, CONF_CLONE };

typedef struct {
    char name[64];      /* nome da pasta do backup */
    char folder[MAX_PATH];
    char file[MAX_PATH];
    long size;
    const GameInfo* game;
    int versionKnown;   /* 1 se o title ID da pasta era conhecido */
} SaveEntry;

static SaveEntry saves[MAX_SAVES];
static int saveCount = 0;
static int screen = SCR_MENU;
static int menuSel = 0;
static int saveSel = 0;
static int partySel = 0;
static int listType = 0; /* 0 = competitivo, 1 = historia */
static int listSel = 0;
static int ajudaSel = 0;
static int ajudaScroll = 0;
static int tmSel = 0;
static int cloneDestSel = 0;
static int cloneSlotSel = 0;
static int needConfirm = 0;
static int confirmKind = CONF_NONE;
static int clonePending = 0; /* 1 = veio da lista de builds, falta escolher o save */
static char msg[160] = "";
static char msgColor[16] = "\x1b[32;1m";
static int needRedraw = 1;
static PrintConsole* topConsole = NULL;
static PrintConsole* botConsole = NULL;

/* Save carregado na memoria (buf do arquivo "main"). */
static u8* curBuf = NULL;
static long curSize = 0;
static const GameInfo* curGame = NULL;
static char curPath[MAX_PATH] = "";
static int curSaveIdx = -1;
static PartyPkm curParty[6];
static int curPartyCount = 0;

static void setMsg(const char* m, const char* color) {
    snprintf(msg, sizeof(msg), "%s", m);
    snprintf(msgColor, sizeof(msgColor), "%s", color);
    needRedraw = 1;
}
static void truncLine(char* dst, const char* src, int max) {
    if ((int)strlen(src) <= max) { strcpy(dst, src); return; }
    strncpy(dst, src, max - 3); dst[max - 3] = '\0'; strcat(dst, "...");
}

/* Imprime texto com quebra de linha por palavras (max colunas). */
static void printWrapped(const char* text, int maxCol) {
    char line[128];
    int li = 0, i = 0, lastSpace = -1, lastSpaceLi = 0;
    if (!text) return;
    while (text[i]) {
        char c = text[i];
        if (c == '\n') {
            line[li] = '\0'; printf("%s\n", line); li = 0; lastSpace = -1; i++; continue;
        }
        if (li >= maxCol) {
            if (lastSpace >= 0) {
                line[lastSpace] = '\0'; printf("%s\n", line);
                /* move o resto para o comeco */
                int j, k = 0;
                for (j = lastSpace + 1; j < li; j++) line[k++] = line[j];
                li = k; lastSpace = -1;
            } else {
                line[li] = '\0'; printf("%s\n", line); li = 0; lastSpace = -1;
            }
        }
        if (c == ' ') { lastSpace = li; }
        line[li++] = c; i++;
    }
    if (li > 0) { line[li] = '\0'; printf("%s\n", line); }
}

/* Conta as linhas de um texto com \n (para rolagem da ajuda). */
static int countLines(const char* text) {
    int n = 1, i;
    if (!text || !text[0]) return 0;
    for (i = 0; text[i]; i++) if (text[i] == '\n') n++;
    return n;
}
/* Imprime as linhas [from, from+count) de um texto com \n. */
static void printLinesFrom(const char* text, int from, int count) {
    int line = 0, i = 0, shown = 0;
    char buf[128]; int bi = 0;
    if (!text) return;
    while (text[i] && shown < count) {
        char c = text[i++];
        if (c == '\n' || c == '\0') {
            buf[bi] = '\0';
            if (line >= from) { printf("%s\n", buf); shown++; }
            line++; bi = 0;
        } else if (bi < 120) buf[bi++] = c;
    }
    if (bi > 0 && shown < count && line >= from) { buf[bi] = '\0'; printf("%s\n", buf); }
}

static void freeCurSave(void) {
    /* A sessao do core referencia o buffer: fechar antes do free. */
    savefile_close();
    if (curBuf) { free(curBuf); curBuf = NULL; }
    curSize = 0; curGame = NULL; curPath[0] = '\0'; curSaveIdx = -1;
    curPartyCount = 0;
    memset(curParty, 0, sizeof(curParty));
}

static void refreshPartyCache(void) {
    int i;
    curPartyCount = 0;
    if (!curBuf || !curGame) return;
    curPartyCount = savefile_party_count(curBuf, curGame);
    for (i = 0; i < 6; i++) {
        if (savefile_read_party(curBuf, curGame, i, &curParty[i]) != 0)
            curParty[i].empty = 1;
    }
}

/* Carrega o save idx na memoria. 0 ok, <0 erro. */
static int loadSave(int idx) {
    const GameInfo* g = NULL;
    u8* buf = NULL;
    long sz = 0;
    int r;
    if (idx < 0 || idx >= saveCount) return -1;
    freeCurSave();
    r = savefile_load(saves[idx].file, &buf, &sz, &g);
    if (r != 0) return r;
    curBuf = buf; curSize = sz; curGame = saves[idx].game;
    snprintf(curPath, sizeof(curPath), "%s", saves[idx].file);
    curSaveIdx = idx;
    refreshPartyCache();
    if (savefile_open_checksums_ok() == 0)
        setMsg("Aviso: checksums invalidos no save original.", COL_YELLOW);
    return 0;
}

/* Grava o buffer atual no disco e recarrega para verificar. */
static int writeCurSave(void) {
    if (!curBuf || !curPath[0]) return -1;
    return savefile_write(curPath, curBuf, curSize);
}

/* Restaura o .bak do save atual e recarrega. 1 ok, 0 falhou. */
static int restoreCurBackup(void) {
    int ok;
    if (!curPath[0]) return 0;
    ok = savefile_restore(curPath);
    if (ok && curSaveIdx >= 0) loadSave(curSaveIdx);
    return ok;
}

static void scanSaves(void) {
    DIR* d;
    struct dirent* e;
    saveCount = 0;
    d = opendir("sdmc:/3ds/Checkpoint/saves");
    if (!d) return;
    while ((e = readdir(d)) != NULL) {
        const GameInfo* g;
        char gpath[MAX_PATH];
        DIR* dg;
        struct dirent* eb;
        if (e->d_name[0] == '.') continue;
        g = game_by_title(e->d_name); /* os 16 primeiros chars sao o title ID */
        snprintf(gpath, sizeof(gpath), "%s/%s", "sdmc:/3ds/Checkpoint/saves", e->d_name);
        dg = opendir(gpath);
        if (!dg) continue;
        while ((eb = readdir(dg)) != NULL) {
            char sub[MAX_PATH], mainFile[MAX_PATH];
            struct stat st;
            if (eb->d_name[0] == '.') continue;
            snprintf(sub, sizeof(sub), "%s/%s", gpath, eb->d_name);
            if (stat(sub, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
            snprintf(mainFile, sizeof(mainFile), "%s/main", sub);
            if (stat(mainFile, &st) != 0 || S_ISDIR(st.st_mode)) continue;
            if (saveCount >= MAX_SAVES) break;
            {
                const GameInfo* gg = g ? g : game_by_size(st.st_size);
                SaveEntry* s = &saves[saveCount];
                memset(s, 0, sizeof(*s));
                snprintf(s->name, sizeof(s->name), "%s", eb->d_name);
                snprintf(s->folder, sizeof(s->folder), "%s", sub);
                snprintf(s->file, sizeof(s->file), "%s", mainFile);
                s->size = st.st_size;
                s->game = gg;
                s->versionKnown = (g != NULL) ? 1 : 0;
                saveCount++;
            }
        }
        closedir(dg);
    }
    closedir(d);
    if (saveSel >= saveCount) saveSel = 0;
}

/* ---------- ACOES DE EDICAO (sempre com .bak antes) ---------- */

/* Dinheiro maximo. Retorna 0 ok, <0 erro (mensagem ja definida). */
static int doMoneyMax(void) {
    int r;
    if (!curBuf || !curGame) return -1;
    if (savefile_money(curBuf, curGame) == (u32)MONEY_MAX) return 1;
    if (!savefile_backup(curPath)) { setMsg("Falha no backup. Nao editei.", COL_RED); return -1; }
    r = savefile_set_money_max(curBuf, curGame);
    if (r != 0) {
        if (restoreCurBackup()) setMsg("Falha ao editar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    if (writeCurSave() != 0) {
        if (restoreCurBackup()) setMsg("Falha ao gravar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    /* Verificacao: reler do disco. */
    {
        int idx = curSaveIdx;
        if (loadSave(idx) != 0) { setMsg("Erro ao reler o save.", COL_RED); return -1; }
        if (savefile_money(curBuf, curGame) != (u32)MONEY_MAX) {
            if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
            else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
            return -1;
        }
    }
    setMsg("OK! Dinheiro no MAX! Restaure no Checkpoint.", COL_GREEN);
    return 0;
}

static int doLevel100(int slot) {
    int r;
    if (!curBuf || !curGame) return -1;
    if (slot < 0 || slot >= 6) return -1;
    if (curParty[slot].empty) { setMsg("Slot vazio, nao ha Pokemon.", COL_RED); return -1; }
    if (curParty[slot].level >= 100) { setMsg("Ja esta no nivel 100!", COL_GREEN); return 1; }
    if (!savefile_backup(curPath)) { setMsg("Falha no backup. Nao editei.", COL_RED); return -1; }
    r = savefile_set_level100(curBuf, curGame, slot);
    if (r != 0) {
        if (restoreCurBackup()) setMsg("Falha ao editar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    if (writeCurSave() != 0) {
        if (restoreCurBackup()) setMsg("Falha ao gravar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    {
        int idx = curSaveIdx;
        if (loadSave(idx) != 0) { setMsg("Erro ao reler o save.", COL_RED); return -1; }
        if (curParty[slot].empty || curParty[slot].level != 100) {
            if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
            else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
            return -1;
        }
    }
    setMsg("OK! Pokemon no nivel 100! Restaure no Checkpoint.", COL_GREEN);
    return 0;
}

static int doToggleShiny(int slot) {
    int r;
    int wasShiny;
    if (!curBuf || !curGame) return -1;
    if (slot < 0 || slot >= 6) return -1;
    if (curParty[slot].empty) { setMsg("Slot vazio, nao ha Pokemon.", COL_RED); return -1; }
    wasShiny = curParty[slot].shiny;
    if (!savefile_backup(curPath)) { setMsg("Falha no backup. Nao editei.", COL_RED); return -1; }
    r = savefile_toggle_shiny(curBuf, curGame, slot);
    if (r < 0) {
        if (restoreCurBackup()) setMsg("Falha ao editar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    if (writeCurSave() != 0) {
        if (restoreCurBackup()) setMsg("Falha ao gravar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    {
        int idx = curSaveIdx;
        if (loadSave(idx) != 0) { setMsg("Erro ao reler o save.", COL_RED); return -1; }
        if (curParty[slot].empty || curParty[slot].shiny == wasShiny) {
            if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
            else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
            return -1;
        }
    }
    if (r == 1) setMsg("OK! Agora o Pokemon e SHINY!", COL_GREEN);
    else setMsg("OK! Agora o Pokemon e normal.", COL_GREEN);
    return 0;
}

/* Clona a build para o time (slot) ou para a caixa (primeiro livre).
 * dest: 0 = time, 1 = caixa. Retorna 0 ok, <0 erro. */
static int doClone(const BuildPokemon* b, int dest, int slot) {
    time_t now;
    struct tm* tmv;
    int r, box = 0, bslot = 0;
    if (!b || !curBuf || !curGame) return -1;
    if (!saves[curSaveIdx].versionKnown) {
        setMsg("Jogo nao identificado (pasta sem title ID). Clone bloqueado.", COL_RED);
        return -1;
    }
    /* V2: TID/SID/OT sao lidos do proprio save pelo PKSM-Core, entao
     * o clone funciona mesmo com o time vazio. */
    if (dest == 1) {
        if (savefile_find_free_box(curBuf, curGame, &box, &bslot) != 0) {
            setMsg("Caixa cheia! Libere um espaco.", COL_RED);
            return -1;
        }
    }
    if (!savefile_backup(curPath)) { setMsg("Falha no backup. Nao clonei.", COL_RED); return -1; }
    now = time(NULL);
    tmv = localtime(&now);
    r = savefile_clone_build(b, (u32)svcGetSystemTick(),
                             tmv ? (tmv->tm_year + 1900) : 2026,
                             tmv ? (tmv->tm_mon + 1) : 1,
                             tmv ? tmv->tm_mday : 1,
                             dest, slot, box, bslot);
    if (r != 0) {
        if (restoreCurBackup()) setMsg("Falha ao clonar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    if (writeCurSave() != 0) {
        if (restoreCurBackup()) setMsg("Falha ao gravar. Backup restaurado.", COL_RED);
        else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
        return -1;
    }
    {
        int idx = curSaveIdx;
        if (loadSave(idx) != 0) { setMsg("Erro ao reler o save.", COL_RED); return -1; }
        /* Verificacao pos-clone: especie, nivel e shiny (antes era
         * so a especie — um clone com o nivel ou o shiny errado
         * passaria batido). */
        if (dest == 0) {
            if (curParty[slot].empty || curParty[slot].species != b->species ||
                curParty[slot].level != b->level ||
                curParty[slot].shiny != (b->shiny != 0)) {
                if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
                else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
                return -1;
            }
        } else {
            PartyPkm chk;
            if (savefile_read_box(curBuf, curGame, box, bslot, &chk) != 0 ||
                chk.species != b->species || chk.level != b->level ||
                chk.shiny != (b->shiny != 0)) {
                if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
                else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
                return -1;
            }
        }
    }
    if (dest == 0) setMsg("OK! Pokemon clonado p/ o time! Restaure no Checkpoint.", COL_GREEN);
    else setMsg("OK! Pokemon clonado p/ a caixa! Restaure no Checkpoint.", COL_GREEN);
    return 0;
}

/* ---------- TELAS ---------- */

static const BuildPokemon* curBuild(void) {
    if (listType == 0) {
        if (listSel < 0 || listSel >= LISTA_COMPETITIVO_COUNT) return NULL;
        return &LISTA_COMPETITIVO[listSel];
    }
    if (listSel < 0 || listSel >= LISTA_HISTORIA_COUNT) return NULL;
    return &LISTA_HISTORIA[listSel];
}

static void drawTop(void) {
    int i;
    if (topConsole) consoleSelect(topConsole);
    printf("%s", "\x1b[2J");
    switch (screen) {
    case SCR_MENU:
        printf("%s", COL_DARK); printf("%s", "Pokemon Save Editor V2\n");
        printf("%s", COL_GRAY); printf("%s", "por Darkness Metal\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_WHITE);
        {
            const char* items[] = {
                "Meus Saves (editar time e dinheiro)",
                "Lista COMPETITIVO (clonar p/ o save)",
                "Lista HISTORIA / POS-GAME (clonar)",
                "Enciclopedia / Ajuda"
            };
            for (i = 0; i < 4; i++) {
                if (i == menuSel) printf("%s> %s\n", COL_GREEN, items[i]);
                else printf("%s  %s\n", COL_WHITE, items[i]);
            }
        }
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_YELLOW); printf("%s", "X/Y, ORAS, Sun/Moon, Ultra Sun/Moon\n");
        printf("%s", COL_WHITE); printf("%s", "Saves do Checkpoint (arquivo \"main\").\n");
        if (curBuf && curGame) {
            printf("%s", COL_GREEN); printf("%s", "Save carregado: %s\n", curGame->name);
            printf("%s", COL_WHITE); printf("%s", "Treinador: %s\n", curParty[0].empty ? "?" : curParty[0].ot_name);
        } else {
            printf("%s", COL_GRAY); printf("%s", "Nenhum save carregado.\n");
        }
        break;
    case SCR_SAVES:
        printf("%s", COL_DARK); printf("%s", "MEUS SAVES\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        if (saveCount == 0) {
            printf("%s", COL_RED); printf("%s", "NENHUM SAVE ACHADO!\n");
            printf("%s", COL_WHITE);
            printf("%s", "1. Abra o Checkpoint no 3DS\n");
            printf("%s", "2. Faca backup do jogo Pokemon\n");
            printf("%s", "3. Aperte X pra atualizar\n");
        } else {
            for (i = 0; i < saveCount; i++) {
                SaveEntry* s = &saves[i];
                char nameT[48]; truncLine(nameT, s->name, 44);
                if (i == saveSel) printf("%s> ", COL_GREEN); else printf("%s  ", COL_WHITE);
                printf("%s\n", nameT);
                printf("%s", COL_CYAN);
                printf("%s", "   ");
                if (s->game) printf("%s", s->game->name);
                else printf("%s", "Jogo desconhecido");
                printf(" - %ld KB", (long)(s->size / 1024));
                if (!s->versionKnown) printf("%s", COL_RED), printf(" (versao?)");
                printf("\n");
            }
        }
        break;
    case SCR_PARTY:
        if (!curBuf || !curGame) {
            printf("%s", COL_RED); printf("%s", "Nenhum save carregado.\n");
            break;
        }
        printf("%s", COL_DARK); printf("%s", "TIME - %s\n", curGame->name);
        printf("%s", COL_WHITE); printf("%s", "Treinador: %s\n", curParty[0].empty ? "?" : curParty[0].ot_name);
        printf("%s", COL_YELLOW); printf("%s", "Dinheiro: %u / 9.999.999\n", (unsigned)savefile_money(curBuf, curGame));
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        for (i = 0; i < 6; i++) {
            if (i == partySel) printf("%s> ", COL_GREEN); else printf("%s  ", COL_WHITE);
            if (curParty[i].empty) {
                printf("%s", COL_GRAY); printf("Slot %d: (vazio)\n", i + 1);
            } else {
                printf("[%d] %s  Nv %d%s\n", i + 1,
                       pokemon_get_name(curParty[i].species),
                       curParty[i].level,
                       curParty[i].shiny ? " SHINY!" : "");
                printf("%s", COL_CYAN);
                printf("     Nature: %s | %s, %s, %s, %s\n",
                       nature_get_name(curParty[i].nature),
                       move_get_name(curParty[i].moves[0]),
                       move_get_name(curParty[i].moves[1]),
                       move_get_name(curParty[i].moves[2]),
                       move_get_name(curParty[i].moves[3]));
            }
        }
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_YELLOW); printf("%s", "Aviso: o PKSM-Core recalcula checksums e\nre-assina o save a cada edicao.\nSe o jogo recusar o save, aperte Y p/ restaurar o .bak.\n");
        break;
    case SCR_LIST:
        printf("%s", COL_DARK);
        if (listType == 0) printf("%s", "LISTA COMPETITIVO\n");
        else printf("%s", "LISTA HISTORIA / POS-GAME\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        {
            int count = (listType == 0) ? LISTA_COMPETITIVO_COUNT : LISTA_HISTORIA_COUNT;
            int page = listSel / 10, start = page * 10, end = start + 10;
            if (end > count) end = count;
            printf("%s", COL_WHITE); printf("Pagina %d/%d  (%d builds)\n", page + 1, (count + 9) / 10, count);
            for (i = start; i < end; i++) {
                const BuildPokemon* b = (listType == 0) ? &LISTA_COMPETITIVO[i] : &LISTA_HISTORIA[i];
                if (i == listSel) printf("%s> ", COL_GREEN); else printf("%s  ", COL_WHITE);
                printf("%s (Nv %d)\n", b->name, b->level);
            }
        }
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_WHITE); printf("%s", "A: ver detalhes e clonar\n");
        break;
    case SCR_BUILD:
        {
            const BuildPokemon* b = curBuild();
            if (!b) { printf("%s", COL_RED); printf("%s", "Build invalida.\n"); break; }
            printf("%s", COL_DARK); printf("%s\n", b->name);
            printf("%s", COL_WHITE); printf("Especie: %s  Nv %d%s\n",
                   pokemon_get_name(b->species), b->level, b->shiny ? " SHINY" : "");
            printf("Nature: %s\n", nature_get_name(b->nature));
            printf("%s", COL_CYAN); printf("  %s\n", nature_get_desc(b->nature));
            /* A habilidade do clone vem do SLOT (tabela Personal do
             * save), nao do ID da lista. Gengar e o unico da lista
             * cuja habilidade muda de geracao: Levitate (26) em
             * Gen 6, Cursed Body (130) em Gen 7. Sem save carregado,
             * mostra a da lista (Gen 6). */
            {
                u16 dispAbility = b->ability;
                if (b->species == 94 && b->ability_slot == 0 && curGame && curGame->gen == 7)
                    dispAbility = 130; /* Cursed Body */
                printf("%s", COL_WHITE); printf("Ability: %s%s\n", ability_get_name(dispAbility),
                       b->ability_slot == 2 ? " (oculta)" : "");
                printf("%s", COL_CYAN); printf("  %s\n", ability_get_desc(dispAbility));
            }
            printf("%s", COL_WHITE); printf("Item: %s\n", b->item ? item_get_name(b->item) : "Nenhum");
            if (b->item) { printf("%s", COL_CYAN); printf("  %s\n", item_get_desc(b->item)); }
            printf("%s", COL_WHITE); printf("Golpes:\n");
            for (i = 0; i < 4; i++) printf("  - %s\n", move_get_name(b->moves[i]));
            printf("IVs: %d/%d/%d/%d/%d/%d\n", b->ivs[0], b->ivs[1], b->ivs[2], b->ivs[3], b->ivs[4], b->ivs[5]);
            printf("EVs: %d HP %d Atk %d Def %d Spe %d SpA %d SpD\n",
                   b->evs[0], b->evs[1], b->evs[2], b->evs[3], b->evs[4], b->evs[5]);
            printf("%s", COL_CYAN); printWrapped(b->desc, 48);
        }
        break;
    case SCR_CLONE_DEST:
        printf("%s", COL_DARK); printf("%s", "CLONAR PARA ONDE?\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        {
            const BuildPokemon* b = curBuild();
            if (b) { printf("%s", COL_WHITE); printf("Pokemon: %s\n\n", b->name); }
            printf("%s", COL_WHITE);
            if (cloneDestSel == 0) printf("%s> Time (escolher o slot)\n", COL_GREEN);
            else printf("%s  Time (escolher o slot)\n", COL_WHITE);
            if (cloneDestSel == 1) printf("%s> Caixa (primeiro espaco livre)\n", COL_GREEN);
            else printf("%s  Caixa (primeiro espaco livre)\n", COL_WHITE);
            printf("\n%s", COL_YELLOW);
            printf("%s", "O save atual sera copiado p/ .bak antes.\n");
            if (curGame) printf("Save: %s\n", curGame->name);
        }
        break;
    case SCR_CLONE_SLOT:
        printf("%s", COL_DARK); printf("%s", "ESCOLHA O SLOT DO TIME\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_YELLOW); printf("%s", "O Pokemon que estiver no slot sera SUBSTITUIDO!\n\n");
        for (i = 0; i < 6; i++) {
            if (i == cloneSlotSel) printf("%s> ", COL_GREEN); else printf("%s  ", COL_WHITE);
            if (!curBuf || curParty[i].empty) printf("Slot %d: (vazio)\n", i + 1);
            else printf("Slot %d: %s Nv %d\n", i + 1, pokemon_get_name(curParty[i].species), curParty[i].level);
        }
        break;
    case SCR_AJUDA:
        printf("%s", COL_DARK); printf("%s", "ENCICLOPEDIA / AJUDA\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        for (i = 0; i < AJUDA_N_TOPICOS; i++) {
            if (i == ajudaSel) printf("%s> %s\n", COL_GREEN, AJUDA_TITULOS[i]);
            else printf("%s  %s\n", COL_WHITE, AJUDA_TITULOS[i]);
        }
        if (ajudaSel == AJUDA_N_TOPICOS) printf("%s> Lista de TMs (TM01-TM100)\n", COL_GREEN);
        else printf("%s  Lista de TMs (TM01-TM100)\n", COL_WHITE);
        printf("\n%s", COL_GRAY);
        printf("%s", "A: ler o topico   B: voltar\n");
        break;
    case SCR_AJUDA_TEXTO:
        printf("%s", COL_DARK); printf("%s\n", AJUDA_TITULOS[ajudaSel]);
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        printf("%s", COL_WHITE);
        printLinesFrom(AJUDA_TEXTOS[ajudaSel], ajudaScroll, 12);
        {
            int total = countLines(AJUDA_TEXTOS[ajudaSel]);
            printf("\n%s", COL_GRAY);
            printf("Linhas %d-%d de %d (Cima/Baixo rola)\n",
                   ajudaScroll + 1, ajudaScroll + 12 < total ? ajudaScroll + 12 : total, total);
        }
        break;
    case SCR_TM:
        printf("%s", COL_DARK); printf("%s", "LISTA DE TMs\n");
        printf("%s", COL_GRAY); printf("%s", "--------------------------------------------------\n");
        {
            int page = tmSel / 10, start = page * 10, end = start + 10;
            if (end > 100) end = 100;
            printf("%s", COL_WHITE); printf("Pagina %d/10\n", page + 1);
            for (i = start; i < end; i++) {
                if (i == tmSel) printf("%s> ", COL_GREEN); else printf("%s  ", COL_WHITE);
                printf("TM%02d - %s\n", i + 1, move_get_name(TM_MOVES[i + 1]));
            }
            printf("\n%s", COL_GRAY);
            printf("%s", "HM01 Cut, HM02 Fly, HM03 Surf, HM04 Strength\nHM05 Waterfall, HM06 Rock Smash, HM07 Dive\n(SM/USUM usam Ride Pager, sem HM.)\n");
        }
        break;
    }
    printf("%s", COL_RESET);
}

static void drawBottom(void) {
    if (botConsole) consoleSelect(botConsole);
    printf("%s", "\x1b[2J");
    printf("%s", COL_CYAN); printf("%s", "--- CONTROLES ---\n");
    printf("%s", COL_WHITE);
    switch (screen) {
    case SCR_MENU:
        printf("%s", "Cima/Baixo: escolher\nA: abrir   START: sair\n");
        break;
    case SCR_SAVES:
        printf("%s", "Cima/Baixo: escolher\nA: abrir o time   X: atualizar\nB: voltar   START: sair\n");
        break;
    case SCR_PARTY:
        printf("%s", "A: Nivel 100 (2x p/ confirmar)\nX: trocar Shiny (2x p/ confirmar)\nSELECT: dinheiro MAX (2x)\nB: voltar   Y: restaurar .bak\nSTART: sair\n");
        break;
    case SCR_LIST:
        printf("%s", "Cima/Baixo: escolher (10 por pagina)\nA: detalhes   B: voltar\nSTART: sair\n");
        break;
    case SCR_BUILD:
        printf("%s", "A: CLONAR p/ o save (2x p/ confirmar)\nB: voltar p/ a lista   START: sair\n");
        break;
    case SCR_CLONE_DEST:
        printf("%s", "Cima/Baixo: escolher\nA: confirmar   B: voltar\n");
        break;
    case SCR_CLONE_SLOT:
        printf("%s", "Cima/Baixo: escolher o slot\nA: CLONAR (2x p/ confirmar)\nB: voltar\n");
        break;
    case SCR_AJUDA:
        printf("%s", "Cima/Baixo: escolher\nA: ler   B: voltar   START: sair\n");
        break;
    case SCR_AJUDA_TEXTO:
        printf("%s", "Cima/Baixo: rolar o texto\nB: voltar   START: sair\n");
        break;
    case SCR_TM:
        printf("%s", "Cima/Baixo: rolar a lista\nB: voltar   START: sair\n");
        break;
    }
    if (needConfirm) { printf("%s", COL_YELLOW); printf("%s", "Aperte A DE NOVO pra confirmar!\n"); }
    printf("%s", COL_GRAY); printf("%s", "--------------------------------------\n");
    printf("%s", COL_YELLOW); printf("%s", "Backup .bak antes de cada edicao.\nSe o jogo recusar, Y restaura o .bak.\n");
    printf("%s%s\n", msgColor, msg);
    printf("%s", COL_RESET);
    gfxFlushBuffers(); gspWaitForVBlank();
}

static void drawUI(void) {
    drawTop();
    drawBottom();
}

/* ---------- LOOP PRINCIPAL ---------- */

static void cancelConfirm(void) { needConfirm = 0; confirmKind = CONF_NONE; }

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    int romfsOk;
    gfxInitDefault();
    /* Monta o romfs embutido (.3dsx/.cia): o PKSM-Core le as
     * tabelas Personal de romfs:/personal/ (ver PKSMCORE_CONFIG.h).
     * Sem romfs, clone/nivel 100 falham e o .bak e restaurado. */
    romfsOk = (romfsInit() == 0);
    topConsole = consoleInit(GFX_TOP, NULL);
    botConsole = consoleInit(GFX_BOTTOM, NULL);
    scanSaves();
    if (!romfsOk) setMsg("AVISO: romfs nao montado! Clone e nivel 100 vao falhar.", COL_RED);
    else if (saveCount == 0) setMsg("Nenhum save. Abra o Checkpoint e faca backup.", COL_RED);
    else setMsg("Pronto. Escolha uma opcao.", COL_GREEN);
    drawUI();

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        int acted = 0;

        if ((kDown & KEY_START) != 0) break;

        if ((kDown & KEY_DUP) != 0) {
            switch (screen) {
            case SCR_MENU: menuSel = (menuSel + 3) % 4; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + saveCount - 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 5) % 6; break;
            case SCR_LIST: {
                int c = (listType == 0) ? LISTA_COMPETITIVO_COUNT : LISTA_HISTORIA_COUNT;
                listSel = (listSel + c - 1) % c; break;
            }
            case SCR_CLONE_DEST: cloneDestSel = (cloneDestSel + 1) % 2; break;
            case SCR_CLONE_SLOT: cloneSlotSel = (cloneSlotSel + 5) % 6; break;
            case SCR_AJUDA: ajudaSel = (ajudaSel + AJUDA_N_TOPICOS) % (AJUDA_N_TOPICOS + 1); break;
            case SCR_AJUDA_TEXTO: if (ajudaScroll > 0) ajudaScroll--; break;
            case SCR_TM: tmSel = (tmSel + 99) % 100; break;
            }
            cancelConfirm(); acted = 1;
        }
        if ((kDown & KEY_DDOWN) != 0) {
            switch (screen) {
            case SCR_MENU: menuSel = (menuSel + 1) % 4; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 1) % 6; break;
            case SCR_LIST: {
                int c = (listType == 0) ? LISTA_COMPETITIVO_COUNT : LISTA_HISTORIA_COUNT;
                listSel = (listSel + 1) % c; break;
            }
            case SCR_CLONE_DEST: cloneDestSel = (cloneDestSel + 1) % 2; break;
            case SCR_CLONE_SLOT: cloneSlotSel = (cloneSlotSel + 1) % 6; break;
            case SCR_AJUDA: ajudaSel = (ajudaSel + 1) % (AJUDA_N_TOPICOS + 1); break;
            case SCR_AJUDA_TEXTO: {
                int total = countLines(AJUDA_TEXTOS[ajudaSel]);
                if (ajudaScroll + 12 < total) ajudaScroll++;
                break;
            }
            case SCR_TM: tmSel = (tmSel + 1) % 100; break;
            }
            cancelConfirm(); acted = 1;
        }

        if ((kDown & KEY_X) != 0) {
            if (screen == SCR_SAVES) {
                scanSaves();
                setMsg("Lista atualizada.", COL_CYAN);
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_PARTY) {
                /* Trocar shiny do slot selecionado */
                if (!needConfirm || confirmKind != CONF_SHINY) {
                    needConfirm = 1; confirmKind = CONF_SHINY;
                    setMsg("X de novo p/ trocar o Shiny!", COL_YELLOW);
                } else {
                    cancelConfirm();
                    setMsg("Trocando o shiny, aguarde...", COL_YELLOW); drawUI();
                    doToggleShiny(partySel);
                }
                acted = 1;
            }
        }

        if ((kDown & KEY_SELECT) != 0) {
            if (screen == SCR_PARTY) {
                if (!needConfirm || confirmKind != CONF_MONEY) {
                    needConfirm = 1; confirmKind = CONF_MONEY;
                    setMsg("SELECT de novo p/ dinheiro MAX!", COL_YELLOW);
                } else {
                    cancelConfirm();
                    setMsg("Editando o dinheiro, aguarde...", COL_YELLOW); drawUI();
                    doMoneyMax();
                }
                acted = 1;
            }
        }

        if ((kDown & KEY_A) != 0) {
            switch (screen) {
            case SCR_MENU:
                cancelConfirm();
                if (menuSel == 0) { screen = SCR_SAVES; }
                else if (menuSel == 1) { listType = 0; listSel = 0; screen = SCR_LIST; }
                else if (menuSel == 2) { listType = 1; listSel = 0; screen = SCR_LIST; }
                else if (menuSel == 3) { ajudaSel = 0; screen = SCR_AJUDA; }
                acted = 1;
                break;
            case SCR_SAVES:
                cancelConfirm();
                if (saveCount == 0) { setMsg("Sem save pra abrir.", COL_RED); }
                else {
                    int r = loadSave(saveSel);
                    if (r == 0) { screen = SCR_PARTY; partySel = 0; setMsg("Save carregado.", COL_GREEN); }
                    else if (r == -2) setMsg("Tamanho de save desconhecido.", COL_RED);
                    else if (r == -5) setMsg("Save nao reconhecido pelo PKSM-Core.", COL_RED);
                    else setMsg("Falha ao abrir o save.", COL_RED);
                }
                acted = 1;
                break;
            case SCR_PARTY:
                if (!needConfirm || confirmKind != CONF_LEVEL) {
                    needConfirm = 1; confirmKind = CONF_LEVEL;
                    setMsg("A de novo p/ por no nivel 100!", COL_YELLOW);
                } else {
                    cancelConfirm();
                    setMsg("Subindo p/ o nivel 100, aguarde...", COL_YELLOW); drawUI();
                    doLevel100(partySel);
                }
                acted = 1;
                break;
            case SCR_LIST:
                cancelConfirm();
                screen = SCR_BUILD;
                acted = 1;
                break;
            case SCR_BUILD:
                if (!needConfirm || confirmKind != CONF_CLONE) {
                    needConfirm = 1; confirmKind = CONF_CLONE;
                    setMsg("A de novo p/ CLONAR este Pokemon!", COL_YELLOW);
                } else {
                    cancelConfirm();
                    if (!curBuf || !curGame) {
                        clonePending = 1;
                        screen = SCR_SAVES;
                        setMsg("Escolha o save p/ clonar.", COL_YELLOW);
                    } else {
                        cloneDestSel = 0;
                        screen = SCR_CLONE_DEST;
                    }
                }
                acted = 1;
                break;
            case SCR_CLONE_DEST:
                cancelConfirm();
                if (cloneDestSel == 0) { cloneSlotSel = 0; screen = SCR_CLONE_SLOT; }
                else {
                    setMsg("Clonando p/ a caixa, aguarde...", COL_YELLOW); drawUI();
                    doClone(curBuild(), 1, 0);
                    screen = SCR_PARTY;
                }
                acted = 1;
                break;
            case SCR_CLONE_SLOT:
                if (!needConfirm || confirmKind != CONF_CLONE) {
                    needConfirm = 1; confirmKind = CONF_CLONE;
                    /* Slot ocupado nao e bloqueado: o usuario pode
                     * substituir o Pokemon, mas o aviso agora diz
                     * que vai SUBSTITUIR (antes era generico) e a
                     * tela ja mostra quem esta no slot. */
                    if (curBuf && curGame &&
                        !savefile_party_slot_empty(curBuf, curGame, cloneSlotSel) &&
                        !curParty[cloneSlotSel].empty)
                        setMsg("Slot OCUPADO! A de novo p/ SUBSTITUIR o Pokemon!", COL_YELLOW);
                    else
                        setMsg("A de novo p/ clonar neste slot!", COL_YELLOW);
                } else {
                    cancelConfirm();
                    setMsg("Clonando p/ o time, aguarde...", COL_YELLOW); drawUI();
                    doClone(curBuild(), 0, cloneSlotSel);
                    screen = SCR_PARTY;
                }
                acted = 1;
                break;
            case SCR_AJUDA:
                cancelConfirm();
                if (ajudaSel < AJUDA_N_TOPICOS) { ajudaScroll = 0; screen = SCR_AJUDA_TEXTO; }
                else { tmSel = 0; screen = SCR_TM; }
                acted = 1;
                break;
            default:
                cancelConfirm();
                acted = 1;
                break;
            }
        }

        if ((kDown & KEY_B) != 0) {
            cancelConfirm();
            switch (screen) {
            case SCR_SAVES: screen = SCR_MENU; clonePending = 0; break;
            case SCR_PARTY: screen = SCR_SAVES; break;
            case SCR_LIST: screen = SCR_MENU; break;
            case SCR_BUILD: screen = SCR_LIST; break;
            case SCR_CLONE_DEST: screen = SCR_BUILD; break;
            case SCR_CLONE_SLOT: screen = SCR_CLONE_DEST; break;
            case SCR_AJUDA: screen = SCR_MENU; break;
            case SCR_AJUDA_TEXTO: screen = SCR_AJUDA; break;
            case SCR_TM: screen = SCR_AJUDA; break;
            default: break;
            }
            acted = 1;
        }

        if ((kDown & KEY_Y) != 0) {
            if (screen == SCR_PARTY) {
                if (curBuf && curPath[0]) {
                    if (restoreCurBackup()) setMsg("Backup .bak restaurado!", COL_GREEN);
                    else setMsg("Sem backup .bak pra restaurar.", COL_RED);
                } else setMsg("Sem save carregado.", COL_RED);
                cancelConfirm(); acted = 1;
            }
        }

        /* Se veio da lista de builds e escolheu o save no SCR_SAVES,
         * o A do SCR_SAVES ja carregou o save; aqui desviamos para o
         * destino do clone em vez do time. */
        if (clonePending && screen == SCR_PARTY) {
            clonePending = 0;
            cloneDestSel = 0;
            screen = SCR_CLONE_DEST;
            setMsg("Save escolhido. Para onde clonar?", COL_YELLOW);
            acted = 1;
        }

        if (acted || needRedraw) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
    }

    freeCurSave();
    romfsExit();
    gfxExit();
    return 0;
}

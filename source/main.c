#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wparentheses"
#include <3ds.h>
#include <citro2d.h>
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
#include "sprite.h"

/* Pokemon Save Editor V2 (PKSM-Core) - por Darkness Metal
 * Editor de saves de Pokemon X/Y, ORAS e Sun/Moon/USUM no 3DS.
 * Le saves descriptografados do Checkpoint (arquivo "main").
 * Interface toda em pt-BR. SEMPRE faz .bak antes de editar e
 * restaura de verdade se a verificacao falhar. O motor de saves
 * e o PKSM-Core do FlagBrew (GPL-3.0): a cada edicao ele re-cripto-
 * grafa os PKMs, recalcula os checksums de TODOS os blocos e
 * re-assina o save (Gen 7), e o app verifica os checksums antes
 * de confirmar. Se o jogo recusar o save, restaure o .bak (Y).
 *
 * Interface grafica (citro2d) com SPRITES: a tela de cima mostra o
 * sprite do Pokemon selecionado (lista, detalhes do clone, time),
 * carregado do cartao SD sob demanda (ver source/sprite.c). Sem o
 * arquivo no SD, aparece um placeholder e tudo continua em texto.
 * A logica de save/clone/backup/checksum e a mesma da V2 de console:
 * so a forma de desenhar mudou (antes era PrintConsole). */

/* Cores citro2d (RGBA). Fundo escuro, como o Comparator. */
#define COL_BG      C2D_Color32(0x0A, 0x10, 0x1C, 0xFF)
#define COL_PANEL   C2D_Color32(0x00, 0x00, 0x00, 0x8C)
#define COL_RED     C2D_Color32(0xFF, 0x55, 0x55, 0xFF)
#define COL_GREEN   C2D_Color32(0x33, 0xDD, 0x66, 0xFF)
#define COL_YELLOW  C2D_Color32(0xFF, 0xD9, 0x4D, 0xFF)
#define COL_MAGENTA C2D_Color32(0xFF, 0x66, 0xFF, 0xFF)
#define COL_CYAN    C2D_Color32(0x4D, 0xD9, 0xFF, 0xFF)
#define COL_WHITE   C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF)
#define COL_GRAY    C2D_Color32(0xB0, 0xB8, 0xC8, 0xFF)
#define COL_DARK    COL_MAGENTA
#define COL_BALL    COL_YELLOW

/* Layout: texto citro2d em escala 0.5 (~6.4 px por caractere, 13 px
 * por linha na tela de cima, 15 px na de baixo — mesmo padrao do
 * Pokemon Comparator). Tela de cima: 400x240 (62 colunas, 18 linhas).
 * Tela de baixo: 320x240 (49 colunas, 16 linhas). */
#define TOP_STEP 13
#define BOT_STEP 15
#define AJUDA_PAGE_LINES 14
#define SAVE_ROWS 13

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
static int saveScroll = 0; /* janela de rolagem da lista de saves */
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
/* Sem inicializador estatico: C2D_Color32 nao e expressao constante
 * (o mesmo erro do build #5 do Tomodachi) — o valor inicial e dado
 * no main(), antes do primeiro drawUI(). */
static u32 msgColor;
static int needRedraw = 1;
static C3D_RenderTarget* topTarget = NULL;
static C3D_RenderTarget* botTarget = NULL;
static C2D_TextBuf textBuf = NULL;

/* Cache de sprite: no maximo 1 textura viva (o sprite atual). */
static Sprite curSprite;
static u16 curSpriteDex = 0;
static int curSpriteLoaded = 0;

/* Save carregado na memoria (buf do arquivo "main"). */
static u8* curBuf = NULL;
static long curSize = 0;
static const GameInfo* curGame = NULL;
static char curPath[MAX_PATH] = "";
static int curSaveIdx = -1;
static PartyPkm curParty[6];
static int curPartyCount = 0;

static void setMsg(const char* m, u32 color) {
    snprintf(msg, sizeof(msg), "%s", m);
    msgColor = color;
    needRedraw = 1;
}
static void truncLine(char* dst, const char* src, int max) {
    if ((int)strlen(src) <= max) { strcpy(dst, src); return; }
    strncpy(dst, src, max - 3); dst[max - 3] = '\0'; strcat(dst, "...");
}

/* Conta as linhas de um texto com \n (para rolagem da ajuda). */
static int countLines(const char* text) {
    int n = 1, i;
    if (!text || !text[0]) return 0;
    for (i = 0; text[i]; i++) if (text[i] == '\n') n++;
    return n;
}

/* ---------- desenho (citro2d) ---------- */

static void drawTextLine(float x, float y, const char* text, u32 color) {
    C2D_Text t;
    if (textBuf == NULL || text == NULL || text[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, 0.5f, 0.5f, color);
}

/* Escreve `texto` quebrado em linhas de no maximo `maxChars`
 * caracteres (quebra em espacos), a partir de (x, y), avancando y
 * por `step`. Retorna a proxima y livre. */
static float escrever_quebrado(const char* texto, float x, float y, int maxChars, u32 cor, float step) {
    char linha[96];
    int li = 0;
    const char* p;
    if (texto == NULL) return y;
    p = texto;
    while (*p != '\0') {
        const char* w;
        int wl;
        while (*p == ' ') p++;
        if (*p == '\0') break;
        w = p;
        while (*p != '\0' && *p != ' ') p++;
        wl = (int)(p - w);
        if (li > 0 && li + 1 + wl > maxChars) {
            linha[li] = '\0';
            drawTextLine(x, y, linha, cor);
            y += step;
            li = 0;
        }
        if (li > 0) linha[li++] = ' ';
        if (li + wl >= (int)sizeof(linha)) wl = (int)sizeof(linha) - li - 1;
        if (wl > 0) {
            memcpy(linha + li, w, (size_t)wl);
            li += wl;
        }
    }
    if (li > 0) {
        linha[li] = '\0';
        drawTextLine(x, y, linha, cor);
        y += step;
    }
    return y;
}

/* Desenha as linhas [from, from+count) de um texto com \n. */
static void drawLinesFrom(const char* text, int from, int count, float x, float y) {
    int line = 0, i = 0, shown = 0;
    char buf[128]; int bi = 0;
    if (!text) return;
    while (text[i] && shown < count) {
        char c = text[i++];
        if (c == '\n' || c == '\0') {
            buf[bi] = '\0';
            if (line >= from) { drawTextLine(x, y, buf, COL_WHITE); y += (float)TOP_STEP; shown++; }
            line++; bi = 0;
        } else if (bi < 120) buf[bi++] = c;
    }
    if (bi > 0 && shown < count && line >= from) { buf[bi] = '\0'; drawTextLine(x, y, buf, COL_WHITE); }
}

static const BuildPokemon* curBuild(void) {
    if (listType == 0) {
        if (listSel < 0 || listSel >= LISTA_COMPETITIVO_COUNT) return NULL;
        return &LISTA_COMPETITIVO[listSel];
    }
    if (listSel < 0 || listSel >= LISTA_HISTORIA_COUNT) return NULL;
    return &LISTA_HISTORIA[listSel];
}

/* Dex do sprite a mostrar na tela atual (0 = nenhum sprite).
 * Formas usam o sprite da especie base (ver sprite.c). */
static u16 spriteDexAtual(void) {
    const BuildPokemon* b;
    switch (screen) {
    case SCR_LIST:
    case SCR_BUILD:
    case SCR_CLONE_DEST:
    case SCR_CLONE_SLOT:
        b = curBuild();
        return b ? b->species : 0;
    case SCR_PARTY:
        if (!curBuf || partySel < 0 || partySel >= 6) return 0;
        return curParty[partySel].empty ? 0 : curParty[partySel].species;
    default:
        return 0;
    }
}

/* Cache de 1 sprite: recarrega so quando o dex muda. dex 0 = sem
 * sprite (libera o atual). Um dex sem arquivo no SD fica em cache
 * como "ausente" (ok = 0) para nao reabrir o arquivo a cada frame —
 * o desenho mostra o placeholder nesse caso. */
static void ensureSprite(u16 dex) {
    if (dex == 0) {
        if (curSpriteLoaded) { sprite_liberar(&curSprite); curSpriteLoaded = 0; curSpriteDex = 0; }
        return;
    }
    if (curSpriteLoaded && dex == curSpriteDex) return;
    sprite_liberar(&curSprite);
    curSpriteDex = dex;
    curSpriteLoaded = 1;
    sprite_carregar(dex, &curSprite);
}

/* Desenha o sprite atual (px x px) em (x, y), ou um placeholder
 * (bola + "?") quando nao ha sprite. */
static void drawSpriteOuPlaceholder(float x, float y, float px) {
    float cx = x + px / 2.0f;
    float cy = y + px / 2.0f;
    float scale;
    if (curSprite.ok && curSprite.img.tex != NULL && curSprite.img.subtex != NULL) {
        scale = px / curSprite.img.subtex->width;
        C2D_DrawImageAt(curSprite.img, x, y, 0.5f, NULL, scale, scale);
    } else {
        float r = px / 2.0f;
        C2D_DrawCircleSolid(cx, cy, 0.4f, r, C2D_Color32(0x28, 0x3C, 0x5A, 0xFF));
        C2D_DrawCircleSolid(cx, cy, 0.45f, r * 0.8f, C2D_Color32(0x0A, 0x10, 0x1C, 0xFF));
        drawTextLine(cx - 3.0f, cy + 5.0f, "?", COL_WHITE);
    }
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

/* ---------- TELAS (citro2d) ---------- */

static void drawTop(void) {
    int i;
    char buf[192];
    /* Separador da tela de cima (62 colunas). */
    const char* sep = "--------------------------------------------------------------";
    switch (screen) {
    case SCR_MENU:
        drawTextLine(8.0f, 6.0f, "Pokemon Save Editor V2", COL_DARK);
        drawTextLine(8.0f, 19.0f, "por Darkness Metal", COL_GRAY);
        drawTextLine(8.0f, 32.0f, sep, COL_GRAY);
        {
            const char* items[] = {
                "Meus Saves (editar time e dinheiro)",
                "Lista COMPETITIVO (clonar p/ o save)",
                "Lista HISTORIA / POS-GAME (clonar)",
                "Enciclopedia / Ajuda"
            };
            for (i = 0; i < 4; i++) {
                snprintf(buf, sizeof(buf), "%s %s", (i == menuSel) ? ">" : " ", items[i]);
                drawTextLine(8.0f, 45.0f + (float)i * (float)TOP_STEP, buf,
                             (i == menuSel) ? COL_GREEN : COL_WHITE);
            }
        }
        drawTextLine(8.0f, 97.0f, sep, COL_GRAY);
        drawTextLine(8.0f, 110.0f, "X/Y, ORAS, Sun/Moon, Ultra Sun/Moon", COL_YELLOW);
        drawTextLine(8.0f, 123.0f, "Saves do Checkpoint (arquivo \"main\").", COL_WHITE);
        if (curBuf && curGame) {
            snprintf(buf, sizeof(buf), "Save carregado: %s", curGame->name);
            truncLine(buf, buf, 60);
            drawTextLine(8.0f, 136.0f, buf, COL_GREEN);
            snprintf(buf, sizeof(buf), "Treinador: %s", curParty[0].empty ? "?" : curParty[0].ot_name);
            truncLine(buf, buf, 60);
            drawTextLine(8.0f, 149.0f, buf, COL_WHITE);
        } else {
            drawTextLine(8.0f, 136.0f, "Nenhum save carregado.", COL_GRAY);
        }
        break;
    case SCR_SAVES:
        drawTextLine(8.0f, 6.0f, "MEUS SAVES", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        if (saveCount == 0) {
            drawTextLine(8.0f, 32.0f, "NENHUM SAVE ACHADO!", COL_RED);
            drawTextLine(8.0f, 45.0f, "1. Abra o Checkpoint no 3DS", COL_WHITE);
            drawTextLine(8.0f, 58.0f, "2. Faca backup do jogo Pokemon", COL_WHITE);
            drawTextLine(8.0f, 71.0f, "3. Aperte X pra atualizar", COL_WHITE);
        } else {
            int end;
            if (saveSel < saveScroll) saveScroll = saveSel;
            if (saveSel >= saveScroll + SAVE_ROWS) saveScroll = saveSel - SAVE_ROWS + 1;
            if (saveCount <= SAVE_ROWS) saveScroll = 0;
            else if (saveScroll > saveCount - SAVE_ROWS) saveScroll = saveCount - SAVE_ROWS;
            if (saveScroll < 0) saveScroll = 0;
            end = saveScroll + SAVE_ROWS;
            if (end > saveCount) end = saveCount;
            for (i = saveScroll; i < end; i++) {
                SaveEntry* s = &saves[i];
                char nameT[48];
                truncLine(nameT, s->name, 40);
                snprintf(buf, sizeof(buf), "%s %s - %s - %ld KB%s",
                         (i == saveSel) ? ">" : " ", nameT,
                         s->game ? s->game->name : "Jogo desconhecido",
                         (long)(s->size / 1024),
                         s->versionKnown ? "" : " (versao?)");
                truncLine(buf, buf, 60);
                drawTextLine(8.0f, 32.0f + (float)(i - saveScroll) * (float)TOP_STEP, buf,
                             (i == saveSel) ? COL_GREEN : COL_WHITE);
            }
            if (saveCount > SAVE_ROWS)
                snprintf(buf, sizeof(buf), "Mostrando %d-%d de %d saves", saveScroll + 1, end, saveCount);
            else
                snprintf(buf, sizeof(buf), "%d save(s) achado(s)", saveCount);
            drawTextLine(8.0f, 207.0f, buf, COL_GRAY);
        }
        break;
    case SCR_PARTY:
        if (!curBuf || !curGame) {
            drawTextLine(8.0f, 6.0f, "Nenhum save carregado.", COL_RED);
            break;
        }
        snprintf(buf, sizeof(buf), "TIME - %s", curGame->name);
        truncLine(buf, buf, 44);
        drawTextLine(8.0f, 6.0f, buf, COL_DARK);
        snprintf(buf, sizeof(buf), "Treinador: %s", curParty[0].empty ? "?" : curParty[0].ot_name);
        drawTextLine(8.0f, 19.0f, buf, COL_WHITE);
        snprintf(buf, sizeof(buf), "Dinheiro: %u / 9.999.999", (unsigned)savefile_money(curBuf, curGame));
        drawTextLine(8.0f, 32.0f, buf, COL_YELLOW);
        for (i = 0; i < 6; i++) {
            float y1 = 48.0f + (float)i * 2.0f * (float)TOP_STEP;
            if (curParty[i].empty) {
                snprintf(buf, sizeof(buf), "%s Slot %d: (vazio)", (i == partySel) ? ">" : " ", i + 1);
                drawTextLine(8.0f, y1, buf, (i == partySel) ? COL_GREEN : COL_GRAY);
            } else {
                char l2[128];
                snprintf(buf, sizeof(buf), "%s [%d] %s  Nv %d%s", (i == partySel) ? ">" : " ", i + 1,
                       pokemon_get_name(curParty[i].species),
                       curParty[i].level,
                       curParty[i].shiny ? " SHINY!" : "");
                truncLine(buf, buf, 46);
                drawTextLine(8.0f, y1, buf, (i == partySel) ? COL_GREEN : COL_WHITE);
                snprintf(l2, sizeof(l2), "     Nature: %s | %s, %s, %s, %s",
                       nature_get_name(curParty[i].nature),
                       move_get_name(curParty[i].moves[0]),
                       move_get_name(curParty[i].moves[1]),
                       move_get_name(curParty[i].moves[2]),
                       move_get_name(curParty[i].moves[3]));
                truncLine(l2, l2, 46);
                drawTextLine(8.0f, y1 + (float)TOP_STEP, l2, COL_CYAN);
            }
        }
        drawTextLine(8.0f, 210.0f, "Aviso: o PKSM-Core recalcula checksums e re-assina", COL_YELLOW);
        drawTextLine(8.0f, 223.0f, "o save a cada edicao. Se recusar, Y restaura o .bak.", COL_YELLOW);
        drawSpriteOuPlaceholder(300.0f, 6.0f, 88.0f);
        break;
    case SCR_LIST:
        drawTextLine(8.0f, 6.0f, (listType == 0) ? "LISTA COMPETITIVO" : "LISTA HISTORIA / POS-GAME", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        {
            int count = (listType == 0) ? LISTA_COMPETITIVO_COUNT : LISTA_HISTORIA_COUNT;
            int page = listSel / 10, start = page * 10, end = start + 10;
            if (end > count) end = count;
            snprintf(buf, sizeof(buf), "Pagina %d/%d  (%d builds)", page + 1, (count + 9) / 10, count);
            drawTextLine(8.0f, 32.0f, buf, COL_WHITE);
            for (i = start; i < end; i++) {
                const BuildPokemon* b = (listType == 0) ? &LISTA_COMPETITIVO[i] : &LISTA_HISTORIA[i];
                snprintf(buf, sizeof(buf), "%s %s (Nv %d)", (i == listSel) ? ">" : " ", b->name, b->level);
                drawTextLine(8.0f, 45.0f + (float)(i - start) * (float)TOP_STEP, buf,
                             (i == listSel) ? COL_GREEN : COL_WHITE);
            }
        }
        drawTextLine(8.0f, 178.0f, sep, COL_GRAY);
        drawTextLine(8.0f, 191.0f, "A: ver detalhes e clonar", COL_WHITE);
        drawSpriteOuPlaceholder(296.0f, 32.0f, 96.0f);
        break;
    case SCR_BUILD:
        {
            const BuildPokemon* b = curBuild();
            float y;
            if (!b) { drawTextLine(8.0f, 6.0f, "Build invalida.", COL_RED); break; }
            truncLine(buf, b->name, 60);
            drawTextLine(8.0f, 6.0f, buf, COL_DARK);
            drawSpriteOuPlaceholder(8.0f, 24.0f, 88.0f);
            y = 24.0f;
            snprintf(buf, sizeof(buf), "Especie: %s  Nv %d%s",
                   pokemon_get_name(b->species), b->level, b->shiny ? " SHINY" : "");
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            snprintf(buf, sizeof(buf), "Nature: %s", nature_get_name(b->nature));
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            /* A habilidade do clone vem do SLOT (tabela Personal do
             * save), nao do ID da lista. Gengar e o unico da lista
             * cuja habilidade muda de geracao: Levitate (26) em
             * Gen 6, Cursed Body (130) em Gen 7. Sem save carregado,
             * mostra a da lista (Gen 6). */
            {
                u16 dispAbility = b->ability;
                if (b->species == 94 && b->ability_slot == 0 && curGame && curGame->gen == 7)
                    dispAbility = 130; /* Cursed Body */
                snprintf(buf, sizeof(buf), "Ability: %s%s", ability_get_name(dispAbility),
                       b->ability_slot == 2 ? " (oculta)" : "");
                drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
                y = escrever_quebrado(ability_get_desc(dispAbility), 104.0f, y, 46, COL_CYAN, (float)TOP_STEP);
            }
            snprintf(buf, sizeof(buf), "Item: %s", b->item ? item_get_name(b->item) : "Nenhum");
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            if (b->item) y = escrever_quebrado(item_get_desc(b->item), 104.0f, y, 46, COL_CYAN, (float)TOP_STEP);
            snprintf(buf, sizeof(buf), "Golpes: %s, %s, %s, %s",
                   move_get_name(b->moves[0]), move_get_name(b->moves[1]),
                   move_get_name(b->moves[2]), move_get_name(b->moves[3]));
            y = escrever_quebrado(buf, 104.0f, y, 46, COL_WHITE, (float)TOP_STEP);
            snprintf(buf, sizeof(buf), "IVs: %d/%d/%d/%d/%d/%d", b->ivs[0], b->ivs[1], b->ivs[2], b->ivs[3], b->ivs[4], b->ivs[5]);
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            snprintf(buf, sizeof(buf), "EVs: %d HP %d Atk %d Def %d Spe %d SpA %d SpD",
                   b->evs[0], b->evs[1], b->evs[2], b->evs[3], b->evs[4], b->evs[5]);
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            /* Descricao da build em largura total, abaixo do sprite.
             * (As descricoes de nature e item ficaram so na
             * enciclopedia — nao cabiam aqui com o sprite.) */
            if (y < 120.0f) y = 120.0f;
            escrever_quebrado(b->desc, 8.0f, y, 62, COL_CYAN, (float)TOP_STEP);
        }
        break;
    case SCR_CLONE_DEST:
        drawTextLine(8.0f, 6.0f, "CLONAR PARA ONDE?", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        {
            const BuildPokemon* b = curBuild();
            if (b) { snprintf(buf, sizeof(buf), "Pokemon: %s", b->name); drawTextLine(8.0f, 32.0f, buf, COL_WHITE); }
            snprintf(buf, sizeof(buf), "%s Time (escolher o slot)", (cloneDestSel == 0) ? ">" : " ");
            drawTextLine(8.0f, 58.0f, buf, (cloneDestSel == 0) ? COL_GREEN : COL_WHITE);
            snprintf(buf, sizeof(buf), "%s Caixa (primeiro espaco livre)", (cloneDestSel == 1) ? ">" : " ");
            drawTextLine(8.0f, 71.0f, buf, (cloneDestSel == 1) ? COL_GREEN : COL_WHITE);
            drawTextLine(8.0f, 97.0f, "O save atual sera copiado p/ .bak antes.", COL_YELLOW);
            if (curGame) { snprintf(buf, sizeof(buf), "Save: %s", curGame->name); drawTextLine(8.0f, 110.0f, buf, COL_YELLOW); }
        }
        drawSpriteOuPlaceholder(296.0f, 30.0f, 96.0f);
        break;
    case SCR_CLONE_SLOT:
        drawTextLine(8.0f, 6.0f, "ESCOLHA O SLOT DO TIME", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        drawTextLine(8.0f, 32.0f, "O Pokemon que estiver no slot sera SUBSTITUIDO!", COL_YELLOW);
        for (i = 0; i < 6; i++) {
            if (!curBuf || curParty[i].empty) snprintf(buf, sizeof(buf), "%s Slot %d: (vazio)", (i == cloneSlotSel) ? ">" : " ", i + 1);
            else snprintf(buf, sizeof(buf), "%s Slot %d: %s Nv %d", (i == cloneSlotSel) ? ">" : " ", i + 1, pokemon_get_name(curParty[i].species), curParty[i].level);
            truncLine(buf, buf, 44);
            drawTextLine(8.0f, 45.0f + (float)i * (float)TOP_STEP, buf,
                         (i == cloneSlotSel) ? COL_GREEN : COL_WHITE);
        }
        drawSpriteOuPlaceholder(296.0f, 130.0f, 96.0f);
        break;
    case SCR_AJUDA:
        drawTextLine(8.0f, 6.0f, "ENCICLOPEDIA / AJUDA", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        for (i = 0; i < AJUDA_N_TOPICOS; i++) {
            snprintf(buf, sizeof(buf), "%s %s", (i == ajudaSel) ? ">" : " ", AJUDA_TITULOS[i]);
            drawTextLine(8.0f, 32.0f + (float)i * (float)TOP_STEP, buf,
                         (i == ajudaSel) ? COL_GREEN : COL_WHITE);
        }
        snprintf(buf, sizeof(buf), "%s Lista de TMs (TM01-TM100)", (ajudaSel == AJUDA_N_TOPICOS) ? ">" : " ");
        drawTextLine(8.0f, 32.0f + (float)AJUDA_N_TOPICOS * (float)TOP_STEP, buf,
                     (ajudaSel == AJUDA_N_TOPICOS) ? COL_GREEN : COL_WHITE);
        drawTextLine(8.0f, 150.0f, "A: ler o topico   B: voltar", COL_GRAY);
        break;
    case SCR_AJUDA_TEXTO:
        drawTextLine(8.0f, 6.0f, AJUDA_TITULOS[ajudaSel], COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        drawLinesFrom(AJUDA_TEXTOS[ajudaSel], ajudaScroll, AJUDA_PAGE_LINES, 8.0f, 32.0f);
        {
            int total = countLines(AJUDA_TEXTOS[ajudaSel]);
            int fim = ajudaScroll + AJUDA_PAGE_LINES < total ? ajudaScroll + AJUDA_PAGE_LINES : total;
            snprintf(buf, sizeof(buf), "Linhas %d-%d de %d (Cima/Baixo rola)",
                   ajudaScroll + 1, fim, total);
            drawTextLine(8.0f, 220.0f, buf, COL_GRAY);
        }
        break;
    case SCR_TM:
        drawTextLine(8.0f, 6.0f, "LISTA DE TMs", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        {
            int page = tmSel / 10, start = page * 10, end = start + 10;
            if (end > 100) end = 100;
            snprintf(buf, sizeof(buf), "Pagina %d/10", page + 1);
            drawTextLine(8.0f, 32.0f, buf, COL_WHITE);
            for (i = start; i < end; i++) {
                snprintf(buf, sizeof(buf), "%s TM%02d - %s", (i == tmSel) ? ">" : " ", i + 1, move_get_name(TM_MOVES[i + 1]));
                drawTextLine(8.0f, 45.0f + (float)(i - start) * (float)TOP_STEP, buf,
                             (i == tmSel) ? COL_GREEN : COL_WHITE);
            }
            drawTextLine(8.0f, 188.0f, "HM01 Cut, HM02 Fly, HM03 Surf, HM04 Strength", COL_GRAY);
            drawTextLine(8.0f, 201.0f, "HM05 Waterfall, HM06 Rock Smash, HM07 Dive", COL_GRAY);
            drawTextLine(8.0f, 214.0f, "(SM/USUM usam Ride Pager, sem HM.)", COL_GRAY);
        }
        break;
    }
}

static void drawBottom(void) {
    float y = 8.0f;
    drawTextLine(8.0f, y, "--- CONTROLES ---", COL_CYAN); y += (float)BOT_STEP;
    switch (screen) {
    case SCR_MENU:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: abrir   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_SAVES:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: abrir o time   X: atualizar", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_PARTY:
        drawTextLine(8.0f, y, "A: Nivel 100 (2x p/ confirmar)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "X: trocar Shiny (2x p/ confirmar)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "SELECT: dinheiro MAX (2x)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar   Y: restaurar .bak", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_LIST:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher (10 por pagina)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: detalhes   B: voltar", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_BUILD:
        drawTextLine(8.0f, y, "A: CLONAR p/ o save (2x p/ confirmar)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar p/ a lista   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_CLONE_DEST:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: confirmar   B: voltar", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_CLONE_SLOT:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher o slot", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: CLONAR (2x p/ confirmar)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_AJUDA:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: ler   B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_AJUDA_TEXTO:
        drawTextLine(8.0f, y, "Cima/Baixo: rolar o texto", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_TM:
        drawTextLine(8.0f, y, "Cima/Baixo: rolar a lista", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    }
    if (needConfirm) { drawTextLine(8.0f, y, "Aperte A DE NOVO pra confirmar!", COL_YELLOW); y += (float)BOT_STEP; }
    drawTextLine(8.0f, y, "-------------------------------------------------", COL_GRAY); y += (float)BOT_STEP;
    drawTextLine(8.0f, y, "Backup .bak antes de cada edicao.", COL_YELLOW); y += (float)BOT_STEP;
    drawTextLine(8.0f, y, "Se o jogo recusar, Y restaura o .bak.", COL_YELLOW); y += (float)BOT_STEP;
    escrever_quebrado(msg, 8.0f, y, 48, msgColor, (float)BOT_STEP);
}

static void drawUI(void) {
    u16 dex = spriteDexAtual();
    ensureSprite(dex);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topTarget, COL_BG);
    C2D_TargetClear(botTarget, COL_BG);
    C2D_SceneBegin(topTarget);
    drawTop();
    C2D_SceneBegin(botTarget);
    drawBottom();
    C3D_FrameEnd(0);
}

/* ---------- LOOP PRINCIPAL ---------- */

static void cancelConfirm(void) { needConfirm = 0; confirmKind = CONF_NONE; }

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    int romfsOk;
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(96 * 64);
    msgColor = COL_GREEN; /* valor inicial (ver comentario na declaracao) */
    /* Monta o romfs embutido (.3dsx/.cia): o PKSM-Core le as
     * tabelas Personal de romfs:/personal/ (ver PKSMCORE_CONFIG.h).
     * Sem romfs, clone/nivel 100 falham e o .bak e restaurado. */
    romfsOk = (romfsInit() == 0);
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
                if (ajudaScroll + AJUDA_PAGE_LINES < total) ajudaScroll++;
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
    sprite_liberar(&curSprite);
    if (textBuf != NULL) C2D_TextBufDelete(textBuf);
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}

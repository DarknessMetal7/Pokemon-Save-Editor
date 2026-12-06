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
#include "pksmcore_wrap.h"
#include "listas.h"
#include "listas_full.h"
#include "enciclopedia.h"
#include "sprite.h"
#include "audio.h"

/* Pokemon Save Editor V2 (PKSM-Core) - por Darkness Metal
 * Editor de saves de Pokemon Gen 1-7 no 3DS: VC (GB/GBC/GBA),
 * cartucho DS (Gen 4/5) e 3DS (Gen 6/7).
 * Le saves descriptografados do Checkpoint (arquivo "main").
 * Interface toda em pt-BR. SEMPRE faz .bak antes de editar e
 * restaura de verdade se a verificacao falhar. O motor de saves
 * e o PKSM-Core do FlagBrew (GPL-3.0): a cada edicao ele re-cripto-
 * grafa os PKMs, recalcula os checksums de TODOS os blocos e
 * re-assina o save (Gen 7), e o app verifica os checksums antes
 * de confirmar. Se o jogo recusar o save, restaure o .bak (Y).
 *
 * Listas COMPLETAS (source/listas_full.c, gerado): as 1025
 * especies (Gens 1-9) com builds semi-prontos (competitivo variacao
 * 1 + historia) e as 289 formas. O que nao e aceito no jogo
 * carregado fica SO DE VITRINE: aparece na lista com aura
 * vermelha, nao pode ser clonado nem escolhido na edicao. A tela
 * de edicao (X nos detalhes) deixa trocar os 4 golpes, a
 * habilidade, a nature e o item, escolhendo so entre opcoes
 * legais no jogo carregado (learnset real da especie, habilidades
 * possiveis, itens do jogo). O clone tem trava final em doClone().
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
    SCR_CLONE_DEST, SCR_CLONE_SLOT, SCR_AJUDA, SCR_AJUDA_TEXTO, SCR_TM,
    SCR_EDIT, SCR_PICK
};
enum { CONF_NONE = 0, CONF_MONEY, CONF_LEVEL, CONF_SHINY, CONF_CLONE };

/* Fronteiras de dex das geracoes (pulo de L/R na lista). */
static const int GEN_STARTS[9] = {1, 152, 252, 387, 494, 650, 722, 810, 906};

typedef struct {
    char name[64];      /* nome da pasta do backup */
    char folder[MAX_PATH];
    char file[MAX_PATH];
    long size;
    const GameInfo* game;
    int versionKnown;   /* 1 se o core reconheceu o save no load (ver loadSave) */
} SaveEntry;

static SaveEntry saves[MAX_SAVES];
static int saveCount = 0;
static int screen = SCR_MENU;
static int menuSel = 0;
static int saveSel = 0;
static int saveScroll = 0; /* janela de rolagem da lista de saves */
static int partySel = 0;
static int listType = 0; /* 0 = competitivo, 1 = historia */
static int listSel = 0;  /* posicao em listIdx[] */
static int listFormas = 0; /* 0 = especies, 1 = formas */
static int listIdx[1025]; /* posicao -> indice em ESPECIES_FULL/FORMAS_FULL */
static int listIdxCount = 0;
static char listSearch = 0; /* 0 = sem filtro, senao a letra 'A'..'Z' */
static int listSoDoJogo = 1; /* Opcao B (Guigo, 2026-12-05): 1 = so os do jogo
 * carregado na lista; 0 = ver todos (o resto com aura de vitrine).
 * X alterna (so com save carregado). Sem save, o filtro nao se
 * aplica e a lista mostra tudo (a aura usa a visao Gen 7). */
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

/* Busca por letra (modal, padrao do Comparator): Y abre, Cima/Baixo
 * muda a letra, A aplica o filtro, B cancela, X limpa o filtro.
 * Vale para a lista (SCR_LIST) e para o seletor (SCR_PICK). */
static int letterMode = 0;
static char pickLetter = 'A';

/* Edicao de build: copia na pilha do build selecionado. Detalhes e
 * clone usam a copia quando editDirty == 1. Zera ao trocar de
 * especie ou voltar ao menu. */
static BuildPokemon editBuild;
static int editDirty = 0;
static int editSel = 0; /* 0-3 golpes, 4 habilidade, 5 nature, 6 item */

/* Seletor de opcoes (SCR_PICK) para o campo em edicao. */
static int pickField = 0;
typedef struct { u16 id; u8 vitrine; u8 slot; } PickOpt;
static PickOpt pickOpts[400]; /* learnset maximo: 356 golpes */
static int pickCount = 0;
static int pickSel = 0;       /* posicao em pickIdx[] */
static char pickSearch = 0;   /* 0 = sem filtro, senao 'A'..'Z' */
static int pickIdx[400];
static int pickIdxCount = 0;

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

/* ---------- contexto de jogo e vitrine ---------- */

/* Geracao do jogo carregado (1-7), a partir da geracao REAL do
 * save (o core decide pelo conteudo — ver savefile_generation()).
 * Sem save, 7 (a visao mais permissiva: Gen 7 aceita 807 especies,
 * Gen 1 so 151). */
static int jogo_atual_gen(void) {
    int g = savefile_generation();
    if (g >= 1 && g <= 7) return g;
    if (curGame && curGame->gen >= 1 && curGame->gen <= 7) return curGame->gen;
    return 7;
}

/* Converte uma build da lista para o formato do shim (gate/clone).
 * Mesmos campos, sem nome/descricao (que sao so UI). */
static void build_to_pksm(const BuildPokemon* b, PksmBuild* out) {
    int i;
    memset(out, 0, sizeof(*out));
    if (b == NULL) return;
    out->species = b->species;
    out->form = b->form;
    out->level = b->level;
    out->nature = b->nature;
    out->ability = b->ability;
    out->ability_slot = b->ability_slot;
    out->item = b->item;
    for (i = 0; i < 4; i++) out->moves[i] = b->moves[i];
    for (i = 0; i < 6; i++) { out->ivs[i] = b->ivs[i]; out->evs[i] = b->evs[i]; }
    out->shiny = b->shiny;
    out->gender = b->gender;
}

/* 1 = o build e SO DE VITRINE na geracao `gen` (nao pode clonar
 * nem ser escolhido), 0 = injetavel. A decisao e do
 * build_legal_em_gen() (dados): especie, forma, 4 golpes (flags
 * do learnset na geracao, incl. exclusivos de forma), habilidade
 * (oculta vetada em Gen 3/4, ignorada em Gen 1/2) e item. Assim
 * um build EDITADO para golpes legais da geracao pode clonar
 * mesmo que o build padrao tenha um golpe ilegal nela.
 * Excecao Gen 1: o item nao existe no jogo (o byte e o catchRate)
 * e o shim descarta o item — o gate ignora o motivo ITEM em Gen 1
 * (pksmcore_wrap.cpp, quirk (a)). Avaliar sem o item: senao todo
 * build com item viraria vitrine em Gen 1, e o campo item fica
 * escondido nessa geracao (o usuario nao poderia zerar o item).
 * Incompatibilidade nao confirmada = vitrine por padrao (dex
 * invalido, build NULL). */
static int build_e_vitrine(const BuildPokemon* b, int gen) {
    BuildPokemon tmp;
    if (b == NULL) return 1;
    if (b->species < 1 || b->species > 1025) return 1;
    if (gen < 1 || gen > 7) gen = 7;
    if (gen == 1 && b->item != 0) {
        tmp = *b;
        tmp.item = 0;
        return build_legal_em_gen(&tmp, gen) ? 0 : 1;
    }
    return build_legal_em_gen(b, gen) ? 0 : 1;
}

/* Texto dos jogos de uma especie (bitmask de 7 bits JOGO_GEN1..7).
 * Ex.: "Gen 1 (GB VC) + Gen 2 (GBC VC)", "XY/ORAS (Gen 6)".
 * O buffer e estatico: o retorno so vale ate a proxima chamada. */
static const char* jogos_txt(u8 jogos) {
    static char buf[160];
    static const char* const nomes[7] = {
        "Gen 1 (GB VC)", "Gen 2 (GBC VC)", "Gen 3 (GBA VC)",
        "Gen 4 (DS)", "Gen 5 (DS)", "XY/ORAS (Gen 6)", "SM/USUM (Gen 7)"
    };
    int g, pos = 0, first = 1;
    buf[0] = '\0';
    for (g = 0; g < 7; g++) {
        if (jogos & (u8)(1 << g)) {
            pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
                            "%s%s", first ? "" : " + ", nomes[g]);
            first = 0;
            if (pos >= (int)sizeof(buf) - 1) break;
        }
    }
    if (first) return "nenhum (vitrine)";
    return buf;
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

/* Contorno retangular fino (4 retangulos). */
static void drawRectOutline(float x, float y, float w, float h, float t, u32 color) {
    C2D_DrawRectSolid(x, y, 0.6f, w, t, color);
    C2D_DrawRectSolid(x, y + h - t, 0.6f, w, t, color);
    C2D_DrawRectSolid(x, y, 0.6f, t, h, color);
    C2D_DrawRectSolid(x + w - t, y, 0.6f, t, h, color);
}

/* Aura vermelha de showcase: 3 contornos concentricos ao redor do
 * quadro (x, y, w, h) — externo translucido, meio, interno vivo.
 * So aparece nos showcase; injetaveis continuam com o visual
 * normal. Nas listas de opcoes (seletor) nao ha quadro de sprite,
 * entao o equivalente e a linha em vermelho + "(vitrine)". */
static void drawAuraVermelha(float x, float y, float w, float h) {
    drawRectOutline(x - 5.0f, y - 5.0f, w + 10.0f, h + 10.0f, 1.0f,
                    C2D_Color32(0xFF, 0x55, 0x55, 0x66));
    drawRectOutline(x - 3.0f, y - 3.0f, w + 6.0f, h + 6.0f, 2.0f,
                    C2D_Color32(0xFF, 0x44, 0x44, 0xBB));
    drawRectOutline(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 2.0f,
                    C2D_Color32(0xFF, 0x22, 0x22, 0xFF));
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

/* ---------- lista de especies/formas (indice filtrado) ---------- */

/* Reconstroi listIdx[] a partir da visao atual (especies/formas),
 * do tipo (competitivo/historia) e do filtro por letra. Com
 * listSoDoJogo (padrao, Opcao B) E save carregado, fora so as
 * entradas do jogo carregado: o mesmo teste de listEntryVitrine()
 * (bit da geracao em ESPECIES_FULL/FORMAS_FULL.jogos; forma sem
 * build de clone nunca entra). Sem save nao ha jogo para filtrar:
 * a lista mostra tudo, como antes. */
static void rebuildListIndex(void) {
    int i, n = 0;
    int total = listFormas ? FORMAS_FULL_COUNT : ESPECIES_FULL_COUNT;
    u8 bit = (u8)(1 << (jogo_atual_gen() - 1));
    /* Opcao B, requisito 4: o filtro so vale com save carregado. */
    int soDoJogo = listSoDoJogo && curBuf && curGame;
    for (i = 0; i < total; i++) {
        const char* nome = listFormas ? FORMAS_FULL[i].nome : ESPECIES_FULL[i].nome;
        if (listSearch && nome[0] != listSearch) continue;
        if (soDoJogo) {
            if (listFormas) {
                if (!FORMAS_FULL[i].clonavel || !(FORMAS_FULL[i].jogos & bit)) continue;
            } else {
                if (!(ESPECIES_FULL[i].jogos & bit)) continue;
            }
        }
        listIdx[n++] = i;
    }
    listIdxCount = n;
    if (listSel >= n) listSel = (n > 0) ? n - 1 : 0;
    if (listSel < 0) listSel = 0;
}

/* Build da entrada na posicao `pos` (NULL se invalida). Na visao
 * de formas, o build so e valido quando clonavel == 1; nas demais
 * formas o build vem zerado (especie 0) e build_e_vitrine() o
 * trata como vitrine. */
static const BuildPokemon* listEntryBuild(int pos) {
    int i;
    if (pos < 0 || pos >= listIdxCount) return NULL;
    i = listIdx[pos];
    if (listFormas) return &FORMAS_FULL[i].build;
    return (listType == 0) ? &ESPECIES_FULL[i].comp : &ESPECIES_FULL[i].hist;
}

static int listEntryDex(int pos) {
    int i;
    if (pos < 0 || pos >= listIdxCount) return 0;
    i = listIdx[pos];
    return listFormas ? FORMAS_FULL[i].dex : ESPECIES_FULL[i].dex;
}

static const char* listEntryName(int pos) {
    int i;
    if (pos < 0 || pos >= listIdxCount) return "?";
    i = listIdx[pos];
    return listFormas ? FORMAS_FULL[i].nome : ESPECIES_FULL[i].nome;
}

/* Vitrine da ENTRADA da lista na geracao atual (bit 1 << (gen-1)).
 * Visao de especies: usa esp->jogos (a especie existe na geracao?).
 * Visao de formas: so a forma clonavel e com o bit da geracao
 * passa; forma sem build de clone e sempre vitrine (info, aura
 * vermelha, sem clone). A vitrine do BUILD (detalhes/doClone) e
 * outra coisa: build_e_vitrine() sobre o build (possivelmente
 * editado). */
static int listEntryVitrine(int pos) {
    int i;
    u8 bit = (u8)(1 << (jogo_atual_gen() - 1));
    if (pos < 0 || pos >= listIdxCount) return 1;
    i = listIdx[pos];
    if (listFormas) {
        if (i < 0 || i >= FORMAS_FULL_COUNT) return 1;
        if (!FORMAS_FULL[i].clonavel) return 1;
        return (FORMAS_FULL[i].jogos & bit) == 0;
    }
    if (i < 0 || i >= ESPECIES_FULL_COUNT) return 1;
    return (ESPECIES_FULL[i].jogos & bit) == 0;
}

/* Forma da entrada selecionada (NULL na visao de especies). */
static const FormaFull* curForm(void) {
    int i;
    if (!listFormas || listSel < 0 || listSel >= listIdxCount) return NULL;
    i = listIdx[listSel];
    if (i < 0 || i >= FORMAS_FULL_COUNT) return NULL;
    return &FORMAS_FULL[i];
}

static const BuildPokemon* curBuild(void) {
    return listEntryBuild(listSel);
}

/* Build efetivo para detalhes/clone: a copia editada, se houver. */
static const BuildPokemon* effectiveBuild(void) {
    if (editDirty) return &editBuild;
    return curBuild();
}

/* Nome da regiao por geracao, para o cabecalho da lista (Opcao B):
 * "Lista — Unova (649)" filtrada, "Lista — Todos (1025)" completa. */
static const char* GEN_REGIAO[8] = {
    "", "Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos", "Alola"
};

/* Contagens do cabecalho da lista no jogo atual. */
static void contarLista(int* total, int* clon, int* vitr) {
    int gen = jogo_atual_gen();
    u8 bit = (u8)(1 << (gen - 1));
    int i, c = 0, t;
    if (listFormas) {
        t = FORMAS_FULL_COUNT;
        for (i = 0; i < t; i++)
            if (FORMAS_FULL[i].clonavel && (FORMAS_FULL[i].jogos & bit)) c++;
    } else {
        t = ESPECIES_FULL_COUNT;
        for (i = 0; i < t; i++)
            if (ESPECIES_FULL[i].jogos & bit) c++;
    }
    *total = t; *clon = c; *vitr = t - c;
}

/* L/R: pula para a primeira entrada da proxima/anterior geracao
 * (fronteiras em GEN_STARTS). Com filtro de letra ativo, pula para
 * a primeira entrada filtrada daquela geracao. */
static void listJumpGen(int dir) {
    int curDex, curGen = 0, g, target, i, pos = -1;
    if (listIdxCount == 0) return;
    curDex = listEntryDex(listSel);
    for (g = 0; g < 9; g++) if (GEN_STARTS[g] <= curDex) curGen = g;
    if (dir > 0) target = (curGen + 1 < 9) ? GEN_STARTS[curGen + 1] : GEN_STARTS[0];
    else target = (curGen - 1 >= 0) ? GEN_STARTS[curGen - 1] : GEN_STARTS[8];
    for (i = 0; i < listIdxCount; i++) {
        if (listEntryDex(i) >= target) { pos = i; break; }
    }
    if (pos < 0) pos = listIdxCount - 1;
    if (pos >= 0) listSel = pos;
}

/* ---------- edicao de build / seletor ---------- */

static const char* const EDIT_FIELD_NAMES[7] = {
    "Golpe 1", "Golpe 2", "Golpe 3", "Golpe 4",
    "Habilidade", "Nature", "Item"
};

static const char* itemEditName(u16 id) {
    int i;
    for (i = 0; i < ITENS_EDIT_COUNT; i++)
        if (ITENS_EDIT[i].id == id) return ITENS_EDIT[i].nome;
    return NULL;
}

static void editItemDisplay(char* dst, int dstsz, u16 item) {
    const char* n;
    if (item == 0) { snprintf(dst, dstsz, "Nenhum"); return; }
    n = itemEditName(item);
    if (n) snprintf(dst, dstsz, "%s", n);
    else snprintf(dst, dstsz, "%s", item_get_name(item));
}

/* 1 se o campo `field` existe na geracao do save carregado.
 * Habilidade e nature nao existem em Gen 1/2 (Gen 2 deriva a
 * nature da EXP — o shim resolve; nao ha escolha a oferecer).
 * Item nao existe em Gen 1. Campos escondidos nao sao navegaveis
 * nem abrem o seletor (ver editMoveSel e o A de SCR_EDIT). */
static int editFieldVisible(int field) {
    int gen = jogo_atual_gen();
    if (field == 4) return gen >= 3;
    if (field == 5) return gen >= 3;
    if (field == 6) return gen >= 2;
    return 1;
}

/* Avanca editSel em `dir` (+1/-1) ate o proximo campo visivel. */
static void editMoveSel(int dir) {
    int k;
    for (k = 0; k < 7; k++) {
        editSel = (editSel + dir + 7) % 7;
        if (editFieldVisible(editSel)) return;
    }
}

/* Valor atual do campo `field` do build em edicao, para exibicao.
 * Campos que nao existem na geracao mostram "sem ..." em vez de
 * um valor que o jogo nao usa. */
static void editFieldValue(int field, char* dst, int dstsz) {
    const BuildPokemon* b = &editBuild;
    if (field <= 3) snprintf(dst, dstsz, "%s", full_move_name(b->moves[field]));
    else if (field == 4) {
        if (jogo_atual_gen() < 3) snprintf(dst, dstsz, "sem habilidade");
        else if (b->ability_slot == 2) snprintf(dst, dstsz, "%s (oculta)", full_ability_name(b->ability));
        else snprintf(dst, dstsz, "%s", full_ability_name(b->ability));
    }
    else if (field == 5) {
        if (jogo_atual_gen() < 3) snprintf(dst, dstsz, "sem nature");
        else snprintf(dst, dstsz, "%s", nature_get_name(b->nature));
    }
    else {
        if (jogo_atual_gen() < 2) snprintf(dst, dstsz, "sem item");
        else editItemDisplay(dst, dstsz, b->item);
    }
}

/* Monta as opcoes do seletor para o campo `pickField`, a partir do
 * build em edicao e do jogo atual (bit 1 << (gen-1)).
 * Golpes: learnset da especie (LEARN_OFFSET), sem os 3 golpes dos
 * outros slots; vitrine nos golpes sem a flag da geracao carregada
 * (inclui MOVE_LATER). LEARN_MOVES e u32: as flags Gen 1-7 +
 * MOVE_LATER vivem nos bits 13-20 — ler como u16 TRUNCAVA os bits
 * 16-20 (flags Gen 4-7 e MOVE_LATER) e marcava esses golpes como
 * legais em qualquer geracao. Habilidade: so as legais na geracao
 * (habilidade_legal_em_gen / hab*_gen); oculta nao existe em
 * Gen 3/4 e some da lista nessas geracoes; em Gen 1/2 o campo nem
 * abre (ver editFieldVisible). Nature: as 25, todas legais, so em
 * Gen 3+. Item: "Nenhum" + os itens da tabela, com vitrine nos
 * que nao existem na geracao (ITEM_GEN); em Gen 1 o campo nem
 * abre. Formas nao passam por aqui: a lista de formas ja filtra
 * por FORMAS_FULL.jogos (ver listEntryVitrine). */
static void rebuildPickIndex(void);
static void buildPickOptions(void) {
    const BuildPokemon* b = &editBuild;
    int gen = jogo_atual_gen();
    u8 bit = (u8)(1 << (gen - 1));
    int i, n = 0;
    pickCount = 0; pickSel = 0; pickSearch = 0;
    if (b->species < 1 || b->species > 1025) { rebuildPickIndex(); return; }
    if (pickField <= 3) {
        u32 start = LEARN_OFFSET[b->species];
        u32 end = LEARN_OFFSET[b->species + 1];
        for (i = (int)start; i < (int)end && n < 400; i++) {
            u32 entry = LEARN_MOVES[i];
            u16 mv = (u16)(entry & 0x1FFF);
            u8 flags = (u8)((entry >> 13) & 0xFF);
            int j, dup = 0;
            if (mv == 0) continue;
            for (j = 0; j < 4; j++) {
                if (j != pickField && b->moves[j] == mv) { dup = 1; break; }
            }
            if (dup) continue;
            pickOpts[n].id = mv;
            pickOpts[n].vitrine = ((flags & bit) == 0) ? 1 : 0;
            pickOpts[n].slot = 0;
            n++;
        }
        /* Rotom-Wash (forma 2): Hydro Pump (id 56) e o golpe
         * exclusivo da forma; o learnset acima e o da especie
         * base e nao o inclui. Flags 120 = Gen 4-7, iguais as
         * de FORM_LEARN em listas_full.c ({479,2,56,120}) — o
         * gate build_legal_em_gen ja aceita o golpe, faltava
         * so aparecer no seletor. */
        if (b->species == 479 && b->form == 2 && n < 400) {
            int j, dup = 0;
            for (j = 0; j < 4; j++) {
                if (j != pickField && b->moves[j] == 56) { dup = 1; break; }
            }
            if (!dup) {
                for (j = 0; j < n; j++) {
                    if (pickOpts[j].id == 56) { dup = 1; break; }
                }
            }
            if (!dup) {
                pickOpts[n].id = 56;
                pickOpts[n].vitrine = ((120 & bit) == 0) ? 1 : 0;
                pickOpts[n].slot = 0;
                n++;
            }
        }
    } else if (pickField == 4) {
        const EspecieFull* esp = &ESPECIES_FULL[b->species - 1];
        if (gen < 3) {
            /* Gen 1/2 nao tem habilidade: sem opcoes (o campo nem
             * abre — ver editFieldVisible). */
        } else if (b->form != 0) {
            pickOpts[n].id = b->ability;
            pickOpts[n].vitrine = habilidade_legal_em_gen(b->ability, gen) ? 0 : 1;
            pickOpts[n].slot = b->ability_slot; n++;
        } else {
            if (esp->hab1) { pickOpts[n].id = esp->hab1; pickOpts[n].vitrine = habilidade_legal_em_gen(esp->hab1, gen) ? 0 : 1; pickOpts[n].slot = 0; n++; }
            if (esp->hab2) { pickOpts[n].id = esp->hab2; pickOpts[n].vitrine = habilidade_legal_em_gen(esp->hab2, gen) ? 0 : 1; pickOpts[n].slot = 1; n++; }
            if (esp->hab_oculta) { pickOpts[n].id = esp->hab_oculta; pickOpts[n].vitrine = habilidade_legal_em_gen(esp->hab_oculta, gen) ? 0 : 1; pickOpts[n].slot = 2; n++; }
        }
    } else if (pickField == 5) {
        /* Gen 1/2 nao tem nature: sem opcoes (o campo nem abre). */
        if (gen >= 3) {
            for (i = 0; i < 25; i++) { pickOpts[n].id = (u16)i; pickOpts[n].vitrine = 0; pickOpts[n].slot = 0; n++; }
        }
    } else if (pickField == 6) {
        /* Gen 1 nao tem item: sem opcoes (o campo nem abre). */
        if (gen >= 2) {
            pickOpts[n].id = 0; pickOpts[n].vitrine = 0; pickOpts[n].slot = 0; n++;
            for (i = 0; i < ITENS_EDIT_COUNT && n < 400; i++) {
                pickOpts[n].id = ITENS_EDIT[i].id;
                pickOpts[n].vitrine = ((ITENS_EDIT[i].jogos & bit) == 0) ? 1 : 0;
                pickOpts[n].slot = 0;
                n++;
            }
        }
    }
    pickCount = n;
    rebuildPickIndex();
}

static void pickOptName(int opt, char* dst, int dstsz) {
    const PickOpt* o = &pickOpts[opt];
    const char* n;
    if (pickField <= 3) n = full_move_name(o->id);
    else if (pickField == 4) n = full_ability_name(o->id);
    else if (pickField == 5) n = nature_get_name((u8)o->id);
    else if (o->id == 0) n = "Nenhum";
    else {
        n = itemEditName(o->id);
        if (!n) n = item_get_name(o->id);
    }
    snprintf(dst, dstsz, "%s", n ? n : "?");
}

static void rebuildPickIndex(void) {
    int i, n = 0;
    char nm[64];
    for (i = 0; i < pickCount; i++) {
        pickOptName(i, nm, sizeof(nm));
        if (pickSearch && nm[0] != pickSearch) continue;
        pickIdx[n++] = i;
    }
    pickIdxCount = n;
    if (pickSel >= n) pickSel = (n > 0) ? n - 1 : 0;
    if (pickSel < 0) pickSel = 0;
}

/* 1 se a opcao e o valor atual do campo em edicao. */
static int pickOptIsCurrent(int opt) {
    u16 id = pickOpts[opt].id;
    if (pickField <= 3) return editBuild.moves[pickField] == id;
    if (pickField == 4) return editBuild.ability == id;
    if (pickField == 5) return editBuild.nature == (u8)id;
    return editBuild.item == id;
}

/* Aplica a opcao escolhida ao build em edicao. */
static void applyPickOption(int opt) {
    PickOpt* o = &pickOpts[opt];
    if (pickField <= 3) editBuild.moves[pickField] = o->id;
    else if (pickField == 4) { editBuild.ability = o->id; editBuild.ability_slot = o->slot; }
    else if (pickField == 5) editBuild.nature = (u8)o->id;
    else if (pickField == 6) editBuild.item = o->id;
    editDirty = 1;
}

/* Dex do sprite a mostrar na tela atual (0 = nenhum sprite).
 * Formas usam o sprite da especie base (ver sprite.c). Na lista e
 * nos detalhes, o dex vem da entrada selecionada (nao do build,
 * que e zerado nas formas so de vitrine). */
static u16 spriteDexAtual(void) {
    switch (screen) {
    case SCR_LIST:
    case SCR_BUILD:
    case SCR_CLONE_DEST:
    case SCR_CLONE_SLOT:
        return (u16)listEntryDex(listSel);
    case SCR_EDIT:
    case SCR_PICK:
        return editBuild.species;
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

/* Carrega o save idx na memoria. 0 ok, <0 erro (-5: o core nao
 * reconheceu o save; -6: geracao fora de 1-7). O jogo exibido e o
 * *out_game devolvido por savefile_load (nome exato do core, por
 * Title ID da pasta quando houver, senao por geracao+tamanho,
 * senao generico com o nome do Sav) — nao o palpite da varredura.
 * Em falha, NADA foi escrito: o arquivo em disco nao muda. */
static int loadSave(int idx) {
    const GameInfo* g = NULL;
    u8* buf = NULL;
    long sz = 0;
    int r;
    if (idx < 0 || idx >= saveCount) return -1;
    freeCurSave();
    r = savefile_load(saves[idx].file, &buf, &sz, &g);
    if (r != 0) return r;
    curBuf = buf; curSize = sz; curGame = g;
    saves[idx].versionKnown = 1; /* o core reconheceu o save */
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

/* Lista TODO arquivo "main" em
 * sdmc:/3ds/Checkpoint/saves/<jogo>/<slot>/main — sem filtro por
 * Title ID (modelo do Cloner): hack ROMs e injects Gen 3 entram
 * assim, com a pasta sem Title ID conhecido. `game` e so um
 * palpite por game_by_title (prefix match: "<id> <nome>") quando
 * houver; sem palpite, NULL — o jogo de verdade so e conhecido
 * depois do load, quando o core reconhece o save pelo conteudo
 * (versionKnown so vira 1 em loadSave). */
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
        g = game_by_title(e->d_name); /* prefix match no nome da pasta */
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
                SaveEntry* s = &saves[saveCount];
                memset(s, 0, sizeof(*s));
                snprintf(s->name, sizeof(s->name), "%s", eb->d_name);
                snprintf(s->folder, sizeof(s->folder), "%s", sub);
                snprintf(s->file, sizeof(s->file), "%s", mainFile);
                s->size = st.st_size;
                s->game = g; /* palpite da pasta; NULL = o core decide ao abrir */
                s->versionKnown = 0;
                saveCount++;
            }
        }
        closedir(dg);
    }
    closedir(d);
    if (saveSel >= saveCount) saveSel = 0;
}

/* ---------- ACOES DE EDICAO (sempre com .bak antes) ---------- */

/* Dinheiro maximo DA GERACAO do save aberto (999999 em Gen 1-5,
 * 9999999 em Gen 6/7 — pksmcore_money_max()). Comparar e escrever
 * contra o cap da geracao: com o MONEY_MAX fixo, o valor certo
 * de Gen 1-5 seria reprovado na verificacao e restauraria o
 * backup a toa. Retorna 0 ok, <0 erro (mensagem ja definida). */
static int doMoneyMax(void) {
    u32 cap;
    int r;
    if (!curBuf || !curGame) return -1;
    cap = pksmcore_money_max();
    if (cap == 0) cap = (u32)MONEY_MAX;
    if (savefile_money(curBuf, curGame) == cap) return 1;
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
        if (savefile_money(curBuf, curGame) != cap) {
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
    if (jogo_atual_gen() == 1) {
        /* Gen 1 nao tem shiny no jogo: o shim recusa com -2 sem
         * tocar no save. Mensagem especifica, sem backup nem
         * tentativa de escrita. */
        setMsg("Gen 1 nao tem shiny.", COL_RED);
        return -1;
    }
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
    PksmBuild pb;
    if (!b || !curBuf || !curGame) return -1;
    if (curSaveIdx < 0 || curSaveIdx >= saveCount) return -1;
    /* TRAVA DE VITRINE (garantia final): antes de qualquer backup
     * ou escrita, recusa builds showcase na geracao atual. A tela de
     * detalhes ja recusa antes, mas esta trava protege todos os
     * caminhos que chegam aqui. Nao escreve nada. */
    if (build_e_vitrine(b, jogo_atual_gen())) {
        setMsg("So de vitrine neste jogo. Nao pode clonar.", COL_RED);
        return -1;
    }
    /* O save so e "conhecido" de verdade quando o core o reconheceu
     * pelo conteudo (loadSave ok). Pasta sem Title ID conhecido
     * NAO bloqueia mais: e o caso dos injects Gen 3 e das hack ROMs
     * com formato original — o core ja validou o save ao abrir.
     * Sem save carregado ou sem reconhecimento do core, bloqueia. */
    if (savefile_generation() < 1 || savefile_generation() > 7) {
        setMsg("Save nao reconhecido pelo core. Nao clonei.", COL_RED);
        return -1;
    }
    /* Gate do core (dry-run, sem escrever nada): valida especie,
     * golpes, forma, habilidade, item e bola com as tabelas do
     * proprio core e devolve o motivo exato da recusa. */
    build_to_pksm(b, &pb);
    r = pksmcore_gate_build(&pb, (u32)svcGetSystemTick());
    if (r != CLONE_OK) {
        setMsg(pksmcore_reason_text(r), COL_RED);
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
        int gen;
        if (loadSave(idx) != 0) { setMsg("Erro ao reler o save.", COL_RED); return -1; }
        gen = jogo_atual_gen();
        /* Verificacao pos-clone: especie, nivel e shiny (antes era
         * so a especie — um clone com o nivel ou o shiny errado
         * passaria batido). Em Gen 1 NAO ha shiny no jogo: um build
         * shiny clonado nasce normal, entao a checagem de shiny e
         * pulada nessa geracao (senao ela falharia e restauraria
         * o backup a toa). Em Gen 2 o shiny e derivado dos DVs e a
         * checagem continua valida. */
        if (dest == 0) {
            if (curParty[slot].empty || curParty[slot].species != b->species ||
                curParty[slot].level != b->level ||
                (gen != 1 && curParty[slot].shiny != (b->shiny != 0))) {
                if (restoreCurBackup()) setMsg("Verificacao falhou. Backup restaurado.", COL_RED);
                else setMsg("Falhou e NAO restaurei o .bak!", COL_RED);
                return -1;
            }
        } else {
            PartyPkm chk;
            if (savefile_read_box(curBuf, curGame, box, bslot, &chk) != 0 ||
                chk.species != b->species || chk.level != b->level ||
                (gen != 1 && chk.shiny != (b->shiny != 0))) {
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

/* ---------- toque (tela de baixo, 320x240) ---------- */

/* A tela de cima nao tem toque: no PKSM os elementos interativos
 * (grade da caixa, campos do editor, botoes) vivem todos na tela
 * de baixo e a de cima so mostra informacao (ver
 * docs/controles-pksm.md). Aqui e igual: a tela de baixo desenha as
 * linhas e os botoes tocaveis que espelham a selecao da tela de
 * cima, e o toque COMPLEMENTA os botoes fisicos (nunca os
 * substitui). Igual ao ClickButton do PKSM (common/source/gui/
 * ClickButton.cpp), o toque dispara 1x por pressao: so vale no
 * frame em que KEY_TOUCH entra em hidKeysDown(). Tocar numa linha
 * seleciona; tocar DE NOVO na linha ja selecionada executa a acao
 * primaria (o mesmo que A) — igual ao clickIndex/clickBottomIndex
 * do PKSM (EditSelectorScreen.cpp, StorageScreen.cpp). Botoes de
 * acao ([Clonar], [Ver todos], [Voltar]...) executam no toque.
 * A geometria aqui TEM que ser igual a de handleTouch(). */
#define TCH_Y0 8
#define TCH_H_LISTA 13   /* listas de 10 linhas (LISTA/PICK/TM/SAVES/AJUDA) */
#define TCH_H_CURTA 15   /* listas curtas (MENU/TIME/EDITAR/DESTINO/SLOT) */
#define TCH_X 8
#define TCH_W 304
#define TCH_H_BOTAO 20   /* altura dos botoes de acao */
/* y da linha de botoes de acao abaixo de `n` linhas de altura `step`. */
#define TCH_BOTOES_Y(n, step) (TCH_Y0 + (n) * (step) + 4)

static int touchDentro(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

/* Linha tocada numa lista vertical (y0 = topo da 1a linha): -1 fora. */
static int touchLinha(int py, int y0, int step, int count) {
    int r;
    if (py < y0) return -1;
    r = (py - y0) / step;
    return (r >= 0 && r < count) ? r : -1;
}

/* Botao de acao com contorno (texto a esquerda, com margem). */
static void drawTouchButton(float x, float y, float w, float h, const char* label, u32 cor) {
    char buf[48];
    drawRectOutline(x, y, w, h, 1.0f, cor);
    snprintf(buf, sizeof(buf), "%s", label);
    truncLine(buf, buf, (int)(w / 6.4f) - 2);
    drawTextLine(x + 4.0f, y + 4.0f, buf, cor);
}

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
            /* Musica de fundo (PKSM 6.x, Mewmore): A muta/desmuta.
             * Nao conflita com nenhum controle (A confirma aqui). */
            snprintf(buf, sizeof(buf), "%s Musica: %s",
                     (menuSel == 4) ? ">" : " ",
                     audio_is_muted() ? "desligada" : "ligada");
            drawTextLine(8.0f, 45.0f + 4.0f * (float)TOP_STEP, buf,
                         (menuSel == 4) ? COL_GREEN : COL_WHITE);
        }
        drawTextLine(8.0f, 110.0f, sep, COL_GRAY);
        drawTextLine(8.0f, 123.0f, "Gen 1-7: VC, DS e 3DS (ver enciclopedia)", COL_YELLOW);
        drawTextLine(8.0f, 136.0f, "Saves do Checkpoint (arquivo \"main\").", COL_WHITE);
        if (curBuf && curGame) {
            snprintf(buf, sizeof(buf), "Save carregado: %s (Gen %d)", curGame->name, curGame->gen);
            truncLine(buf, buf, 60);
            drawTextLine(8.0f, 149.0f, buf, COL_GREEN);
            snprintf(buf, sizeof(buf), "Treinador: %s", curParty[0].empty ? "?" : curParty[0].ot_name);
            truncLine(buf, buf, 60);
            drawTextLine(8.0f, 162.0f, buf, COL_WHITE);
        } else {
            drawTextLine(8.0f, 149.0f, "Nenhum save carregado.", COL_GRAY);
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
                         s->game ? "" : " (o core decide ao abrir)");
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
        snprintf(buf, sizeof(buf), "TIME - %s (Gen %d)", curGame->name, curGame->gen);
        truncLine(buf, buf, 44);
        drawTextLine(8.0f, 6.0f, buf, COL_DARK);
        snprintf(buf, sizeof(buf), "Treinador: %s", curParty[0].empty ? "?" : curParty[0].ot_name);
        drawTextLine(8.0f, 19.0f, buf, COL_WHITE);
        {
            /* Cap de dinheiro da geracao (999999 em Gen 1-5,
             * 9999999 em Gen 6/7). */
            u32 cap = pksmcore_money_max();
            if (cap == 0) cap = (u32)MONEY_MAX;
            snprintf(buf, sizeof(buf), "Dinheiro: %u / %u", (unsigned)savefile_money(curBuf, curGame), (unsigned)cap);
        }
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
    case SCR_LIST: {
        int page, start, end, pages, total, clon, vitr;
        if (listFormas) drawTextLine(8.0f, 6.0f, "LISTA FORMAS", COL_DARK);
        else drawTextLine(8.0f, 6.0f, (listType == 0) ? "LISTA COMPETITIVO" : "LISTA HISTORIA / POS-GAME", COL_DARK);
        /* Jogo atual + filtro de letra. */
        if (curBuf && curGame) snprintf(buf, sizeof(buf), "Jogo: %s (Gen %d)", curGame->name, curGame->gen);
        else snprintf(buf, sizeof(buf), "Sem save — visao Gen 7");
        if (listSearch) {
            char tmp[192];
            snprintf(tmp, sizeof(tmp), "%s  Filtro: %c", buf, listSearch);
            snprintf(buf, sizeof(buf), "%s", tmp);
        }
        truncLine(buf, buf, 60);
        drawTextLine(8.0f, 19.0f, buf, COL_WHITE);
        contarLista(&total, &clon, &vitr);
        page = (listIdxCount > 0) ? listSel / 10 : 0;
        pages = (listIdxCount + 9) / 10;
        if (pages < 1) pages = 1;
        /* Cabecalho da visao (Opcao B) + o botao do toggle, desenhado
         * na propria tela da lista: "Lista — Unova (649) — Pag 1/65 —
         * X: Ver todos" filtrada, "Lista — Todos (1025) — Pag 1/103 —
         * X: So do jogo" completa. Sem save o filtro nao se aplica e
         * a visao e sempre a completa. */
        if (listSoDoJogo && curBuf && curGame) {
            if (listFormas)
                snprintf(buf, sizeof(buf), "Lista — %s (%d formas) — Pag %d/%d — X: Ver todos",
                         GEN_REGIAO[jogo_atual_gen()], listIdxCount, page + 1, pages);
            else
                snprintf(buf, sizeof(buf), "Lista — %s (%d) — Pag %d/%d — X: Ver todos",
                         GEN_REGIAO[jogo_atual_gen()], listIdxCount, page + 1, pages);
        } else if (listFormas)
            snprintf(buf, sizeof(buf), "Lista — Todos (%d formas) — Pag %d/%d — X: So do jogo",
                     total, page + 1, pages);
        else
            snprintf(buf, sizeof(buf), "Lista — Todos (%d) — Pag %d/%d — X: So do jogo",
                     total, page + 1, pages);
        drawTextLine(8.0f, 32.0f, buf, COL_WHITE);
        start = page * 10; end = start + 10;
        if (end > listIdxCount) end = listIdxCount;
        for (i = start; i < end; i++) {
            float y1 = 45.0f + (float)(i - start) * (float)TOP_STEP;
            int vit = listEntryVitrine(i);
            snprintf(buf, sizeof(buf), "%s #%04d %s", (i == listSel) ? ">" : " ",
                     listEntryDex(i), listEntryName(i));
            truncLine(buf, buf, 44);
            drawTextLine(8.0f, y1, buf, (i == listSel) ? COL_GREEN : COL_WHITE);
            if (vit) {
                /* "[VITRINE]" em vermelho apos o nome (~6.4 px/char). */
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "[VITRINE]", COL_RED);
            }
        }
        if (listIdxCount == 0) {
            if (listSearch)
                drawTextLine(8.0f, 45.0f, "Nada com essa letra. X limpa o filtro.", COL_RED);
            else
                drawTextLine(8.0f, 45.0f, "Nada clonavel neste jogo. X ve todos.", COL_RED);
        }
        drawTextLine(8.0f, 178.0f, sep, COL_GRAY);
        if (letterMode) {
            snprintf(buf, sizeof(buf), "Escolha a letra: %c", pickLetter);
            drawTextLine(8.0f, 191.0f, buf, COL_YELLOW);
        } else if (listFormas) {
            drawTextLine(8.0f, 191.0f, "A: detalhes  SELECT: especies  Y: busca", COL_WHITE);
        } else {
            drawTextLine(8.0f, 191.0f, "A: detalhes  SELECT: formas  Y: busca", COL_WHITE);
        }
        /* Sprite do selecionado, com aura vermelha se for vitrine. */
        drawSpriteOuPlaceholder(296.0f, 45.0f, 96.0f);
        if (listIdxCount > 0 && listEntryVitrine(listSel))
            drawAuraVermelha(296.0f, 45.0f, 96.0f, 96.0f);
        break;
    }
    case SCR_BUILD: {
        const BuildPokemon* b = effectiveBuild();
        const FormaFull* f = curForm();
        const EspecieFull* esp = NULL;
        int vitrine, curado = 0;
        float y;
        if (!b) { drawTextLine(8.0f, 6.0f, "Build invalida.", COL_RED); break; }
        if (b->species >= 1 && b->species <= 1025) esp = &ESPECIES_FULL[b->species - 1];
        vitrine = build_e_vitrine(b, jogo_atual_gen());
        /* Build curado: descricao real, sem o prefixo [gerado]. */
        if (b->desc && b->desc[0] && strncmp(b->desc, "[gerado]", 8) != 0) curado = 1;
        if (b->species == 0 && f != NULL) {
            /* Forma so de vitrine (build zerado, sem clone): mostra
             * a info da forma, nao os campos do build. */
            truncLine(buf, f->nome, 56);
            drawTextLine(8.0f, 6.0f, buf, COL_DARK);
            drawSpriteOuPlaceholder(8.0f, 24.0f, 88.0f);
            drawAuraVermelha(8.0f, 24.0f, 88.0f, 88.0f);
            y = 24.0f;
            snprintf(buf, sizeof(buf), "Especie: %s  #%04d", pokemon_get_name(f->dex), f->dex);
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            if (f->dex >= 1 && f->dex <= 1025) {
                const EspecieFull* fe = &ESPECIES_FULL[f->dex - 1];
                if (fe->tipo2 == 0xFF) snprintf(buf, sizeof(buf), "Tipos: %s", TIPO_NOMES[fe->tipo1]);
                else snprintf(buf, sizeof(buf), "Tipos: %s/%s", TIPO_NOMES[fe->tipo1], TIPO_NOMES[fe->tipo2]);
                drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            }
            snprintf(buf, sizeof(buf), "Jogos: %s", f->jogos_txt);
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            drawTextLine(104.0f, y, "SO DE VITRINE — nao pode clonar", COL_RED); y += (float)TOP_STEP;
            drawTextLine(104.0f, y, "neste jogo.", COL_RED); y += (float)TOP_STEP;
            escrever_quebrado("Esta forma nao tem build de clone neste jogo. Ela fica na lista so para consulta.", 104.0f, y, 46, COL_GRAY, (float)TOP_STEP);
            break;
        }
        snprintf(buf, sizeof(buf), "%s%s", b->name, curado ? " [curado]" : "");
        truncLine(buf, buf, 56);
        drawTextLine(8.0f, 6.0f, buf, COL_DARK);
        drawSpriteOuPlaceholder(8.0f, 24.0f, 88.0f);
        if (vitrine) drawAuraVermelha(8.0f, 24.0f, 88.0f, 88.0f);
        y = 24.0f;
        snprintf(buf, sizeof(buf), "Especie: %s  Nv %d%s",
               pokemon_get_name(b->species), b->level, b->shiny ? " SHINY" : "");
        drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
        if (esp) {
            char tj[64];
            if (esp->tipo2 == 0xFF) snprintf(tj, sizeof(tj), "Tipos: %s", TIPO_NOMES[esp->tipo1]);
            else snprintf(tj, sizeof(tj), "Tipos: %s/%s", TIPO_NOMES[esp->tipo1], TIPO_NOMES[esp->tipo2]);
            if (f) snprintf(buf, sizeof(buf), "%s  Jogos: %s", tj, f->jogos_txt);
            else snprintf(buf, sizeof(buf), "%s  Jogos: %s", tj, jogos_txt(esp->jogos));
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
        }
        if (vitrine) {
            drawTextLine(104.0f, y, "SO DE VITRINE — nao pode clonar", COL_RED); y += (float)TOP_STEP;
            drawTextLine(104.0f, y, "neste jogo.", COL_RED); y += (float)TOP_STEP;
        }
        if (jogo_atual_gen() == 1 && b->shiny) {
            drawTextLine(104.0f, y, "Shiny nao existe em Gen 1: nasce normal.", COL_YELLOW); y += (float)TOP_STEP;
        }
        /* Nature nao existe em Gen 1/2 (em Gen 2 ela vem da EXP). */
        if (jogo_atual_gen() < 3) snprintf(buf, sizeof(buf), "Nature: (nao existe nesta geracao)");
        else snprintf(buf, sizeof(buf), "Nature: %s", nature_get_name(b->nature));
        drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
        /* A habilidade do clone vem do SLOT (tabela Personal do
         * save), nao do ID da lista. Gengar e o unico da lista
         * cuja habilidade muda de geracao: Levitate (26) em
         * Gen 6, Cursed Body (130) em Gen 7. Sem save carregado,
         * mostra a da lista (Gen 6). Em Gen 1/2 nao ha habilidade. */
        if (jogo_atual_gen() < 3) {
            drawTextLine(104.0f, y, "Ability: (nao existe nesta geracao)", COL_GRAY); y += (float)TOP_STEP;
        } else {
            u16 dispAbility = b->ability;
            if (b->species == 94 && b->ability_slot == 0 && curGame && curGame->gen == 7)
                dispAbility = 130; /* Cursed Body */
            snprintf(buf, sizeof(buf), "Ability: %s%s", ability_get_name(dispAbility),
                   b->ability_slot == 2 ? " (oculta)" : "");
            drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
            y = escrever_quebrado(ability_get_desc(dispAbility), 104.0f, y, 46, COL_CYAN, (float)TOP_STEP);
        }
        /* Item nao existe em Gen 1 (o byte e o catchRate). */
        if (jogo_atual_gen() == 1) snprintf(buf, sizeof(buf), "Item: (nao existe em Gen 1)");
        else snprintf(buf, sizeof(buf), "Item: %s", b->item ? item_get_name(b->item) : "Nenhum");
        drawTextLine(104.0f, y, buf, COL_WHITE); y += (float)TOP_STEP;
        if (b->item && jogo_atual_gen() != 1) y = escrever_quebrado(item_get_desc(b->item), 104.0f, y, 46, COL_CYAN, (float)TOP_STEP);
        snprintf(buf, sizeof(buf), "Golpes: %s, %s, %s, %s",
               full_move_name(b->moves[0]), full_move_name(b->moves[1]),
               full_move_name(b->moves[2]), full_move_name(b->moves[3]));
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
        break;
    }
    case SCR_EDIT: {
        char val[64];
        int fld;
        drawTextLine(8.0f, 6.0f, "EDITAR BUILD", COL_DARK);
        snprintf(buf, sizeof(buf), "%s  Nv %d%s", pokemon_get_name(editBuild.species),
                 editBuild.level, editBuild.shiny ? " SHINY" : "");
        truncLine(buf, buf, 48);
        drawTextLine(8.0f, 19.0f, buf, COL_WHITE);
        drawSpriteOuPlaceholder(344.0f, 6.0f, 48.0f);
        for (fld = 0; fld < 7; fld++) {
            editFieldValue(fld, val, sizeof(val));
            snprintf(buf, sizeof(buf), "%s %s: %s", (fld == editSel) ? ">" : " ",
                     EDIT_FIELD_NAMES[fld], val);
            truncLine(buf, buf, 48);
            drawTextLine(8.0f, 45.0f + (float)fld * (float)TOP_STEP, buf,
                         (fld == editSel) ? COL_GREEN : (editFieldVisible(fld) ? COL_WHITE : COL_GRAY));
        }
        if (jogo_atual_gen() < 3)
            drawTextLine(8.0f, 45.0f + 8.0f * (float)TOP_STEP, "Gen 1/2: sem habilidade e sem nature.", COL_GRAY);
        else if (jogo_atual_gen() == 1)
            drawTextLine(8.0f, 45.0f + 8.0f * (float)TOP_STEP, "Gen 1: sem item.", COL_GRAY);
        if (editDirty)
            drawTextLine(8.0f, 45.0f + 7.0f * (float)TOP_STEP, "Build editada — Y restaura a original.", COL_YELLOW);
        else
            drawTextLine(8.0f, 45.0f + 7.0f * (float)TOP_STEP, "Build original (sem edicoes).", COL_GRAY);
        break;
    }
    case SCR_PICK: {
        char val[64], nm[64];
        int page, start, end, pages;
        snprintf(buf, sizeof(buf), "ESCOLHER: %s", EDIT_FIELD_NAMES[pickField]);
        drawTextLine(8.0f, 6.0f, buf, COL_DARK);
        editFieldValue(pickField, val, sizeof(val));
        snprintf(buf, sizeof(buf), "%s — Atual: %s", pokemon_get_name(editBuild.species), val);
        truncLine(buf, buf, 60);
        drawTextLine(8.0f, 19.0f, buf, COL_WHITE);
        page = (pickIdxCount > 0) ? pickSel / 10 : 0;
        start = page * 10; end = start + 10;
        if (end > pickIdxCount) end = pickIdxCount;
        pages = (pickIdxCount + 9) / 10;
        if (pages < 1) pages = 1;
        if (pickSearch)
            snprintf(buf, sizeof(buf), "Pagina %d/%d  (%d opcoes)  Filtro: %c",
                     page + 1, pages, pickIdxCount, pickSearch);
        else
            snprintf(buf, sizeof(buf), "Pagina %d/%d  (%d opcoes)",
                     page + 1, pages, pickIdxCount);
        drawTextLine(8.0f, 32.0f, buf, COL_WHITE);
        for (i = start; i < end; i++) {
            float y1 = 45.0f + (float)(i - start) * (float)TOP_STEP;
            int opt = pickIdx[i];
            u32 cor;
            pickOptName(opt, nm, sizeof(nm));
            snprintf(buf, sizeof(buf), "%s %s", (i == pickSel) ? ">" : " ", nm);
            truncLine(buf, buf, 44);
            if (i == pickSel) cor = COL_GREEN;
            else if (pickOpts[opt].vitrine) cor = COL_RED;
            else cor = COL_WHITE;
            drawTextLine(8.0f, y1, buf, cor);
            /* Sufixo em vermelho (vitrine) ou ciano (valor atual).
             * O equivalente da aura aqui: nao ha quadro de sprite
             * nesta lista de opcoes. */
            if (pickOpts[opt].vitrine) {
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "(vitrine)", COL_RED);
            } else if (pickOptIsCurrent(opt)) {
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "(atual)", COL_CYAN);
            }
        }
        if (pickIdxCount == 0)
            drawTextLine(8.0f, 45.0f, "Nada com essa letra. X limpa o filtro.", COL_RED);
        drawTextLine(8.0f, 178.0f, sep, COL_GRAY);
        if (letterMode) {
            snprintf(buf, sizeof(buf), "Escolha a letra: %c", pickLetter);
            drawTextLine(8.0f, 191.0f, buf, COL_YELLOW);
        } else {
            drawTextLine(8.0f, 191.0f, "A: escolher  B: cancelar  Y: busca", COL_WHITE);
        }
        break;
    }
    case SCR_CLONE_DEST:
        drawTextLine(8.0f, 6.0f, "CLONAR PARA ONDE?", COL_DARK);
        drawTextLine(8.0f, 19.0f, sep, COL_GRAY);
        {
            const BuildPokemon* b = effectiveBuild();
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
            drawTextLine(8.0f, 214.0f, "(SM/USUM usam Ride Pager, sem HM. Tabela Gen 6.)", COL_GRAY);
        }
        break;
    }
}

/* Desenha as linhas/botoes tocaveis da tela atual na tela de
 * baixo (espelhos da selecao da tela de cima) e devolve a proxima
 * y livre, para o texto de ajuda. A geometria aqui TEM que ser
 * igual a de handleTouch(). Na tela de SAVES a janela de baixo
 * mostra as 10 primeiras linhas da janela de cima (13 linhas):
 * as linhas 11-13 so aparecem no topo ate rolar (nao cabem botoes
 * + ajuda + mensagem em 240 px com 13 linhas). */
static float drawBottomTouch(void) {
    char buf[192];
    char nm[64];
    int i;
    float y;
    switch (screen) {
    case SCR_MENU: {
        const char* items[] = {
            "Meus Saves (editar time e dinheiro)",
            "Lista COMPETITIVO (clonar p/ o save)",
            "Lista HISTORIA / POS-GAME (clonar)",
            "Enciclopedia / Ajuda"
        };
        for (i = 0; i < 4; i++) {
            snprintf(buf, sizeof(buf), "%s %s", (i == menuSel) ? ">" : " ", items[i]);
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_CURTA), buf,
                         (i == menuSel) ? COL_GREEN : COL_WHITE);
        }
        snprintf(buf, sizeof(buf), "%s Musica: %s", (menuSel == 4) ? ">" : " ",
                 audio_is_muted() ? "desligada" : "ligada");
        truncLine(buf, buf, 46);
        drawTextLine(8.0f, (float)(TCH_Y0 + 4 * TCH_H_CURTA), buf,
                     (menuSel == 4) ? COL_GREEN : COL_WHITE);
        return (float)(TCH_Y0 + 5 * TCH_H_CURTA + 4);
    }
    case SCR_SAVES: {
        int end, shown = 0;
        if (saveCount == 0) {
            drawTextLine(8.0f, (float)TCH_Y0, "NENHUM SAVE ACHADO!", COL_RED);
        } else {
            end = saveScroll + 10;
            if (end > saveCount) end = saveCount;
            for (i = saveScroll; i < end; i++) {
                char nameT[48];
                truncLine(nameT, saves[i].name, 40);
                snprintf(buf, sizeof(buf), "%s %s - %s", (i == saveSel) ? ">" : " ", nameT,
                         saves[i].game ? saves[i].game->name : "Jogo desconhecido");
                truncLine(buf, buf, 46);
                drawTextLine(8.0f, (float)(TCH_Y0 + shown * TCH_H_LISTA), buf,
                             (i == saveSel) ? COL_GREEN : COL_WHITE);
                shown++;
            }
        }
        y = (float)TCH_BOTOES_Y(10, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 80.0f, (float)TCH_H_BOTAO, "Atualizar", COL_CYAN);
        drawTouchButton(92.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_PARTY: {
        if (!curBuf || !curGame) {
            drawTextLine(8.0f, (float)TCH_Y0, "Nenhum save carregado.", COL_RED);
            return (float)(TCH_Y0 + TCH_H_CURTA + 4);
        }
        for (i = 0; i < 6; i++) {
            if (curParty[i].empty)
                snprintf(buf, sizeof(buf), "%s Slot %d: (vazio)", (i == partySel) ? ">" : " ", i + 1);
            else
                snprintf(buf, sizeof(buf), "%s [%d] %s Nv %d%s", (i == partySel) ? ">" : " ", i + 1,
                       pokemon_get_name(curParty[i].species), curParty[i].level,
                       curParty[i].shiny ? " SHINY" : "");
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_CURTA), buf,
                         (i == partySel) ? COL_GREEN : COL_WHITE);
        }
        y = (float)TCH_BOTOES_Y(6, TCH_H_CURTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Nv 100", COL_WHITE);
        drawTouchButton(76.0f, y, 64.0f, (float)TCH_H_BOTAO, "Shiny", COL_WHITE);
        drawTouchButton(144.0f, y, 64.0f, (float)TCH_H_BOTAO, "$ MAX", COL_YELLOW);
        drawTouchButton(212.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_LIST: {
        int page, start, end;
        page = (listIdxCount > 0) ? listSel / 10 : 0;
        start = page * 10; end = start + 10;
        if (end > listIdxCount) end = listIdxCount;
        for (i = start; i < end; i++) {
            float y1 = (float)(TCH_Y0 + (i - start) * TCH_H_LISTA);
            int vit = listEntryVitrine(i);
            snprintf(buf, sizeof(buf), "%s #%04d %s", (i == listSel) ? ">" : " ",
                     listEntryDex(i), listEntryName(i));
            truncLine(buf, buf, 44);
            drawTextLine(8.0f, y1, buf, (i == listSel) ? COL_GREEN : COL_WHITE);
            if (vit) {
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "[VITRINE]", COL_RED);
            }
        }
        if (listIdxCount == 0)
            drawTextLine(8.0f, (float)TCH_Y0, "Nada aqui. X ve todos.", COL_RED);
        y = (float)TCH_BOTOES_Y(10, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 80.0f, (float)TCH_H_BOTAO,
                        (listSoDoJogo && curBuf && curGame) ? "Ver todos" : "So do jogo", COL_CYAN);
        drawTouchButton(92.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_BUILD: {
        const BuildPokemon* b = effectiveBuild();
        int vitrine = build_e_vitrine(b, jogo_atual_gen());
        u32 corC = vitrine ? COL_GRAY : COL_GREEN;
        u32 corX = (vitrine || !curBuf || !curGame) ? COL_GRAY : COL_CYAN;
        y = (float)TCH_Y0;
        drawTouchButton(8.0f, y, 96.0f, 24.0f, "Clonar", corC);
        drawTouchButton(112.0f, y, 96.0f, 24.0f, "Editar", corX);
        drawTouchButton(216.0f, y, 96.0f, 24.0f, "Voltar", COL_WHITE);
        return y + 24.0f + 4.0f;
    }
    case SCR_EDIT: {
        int fld;
        for (fld = 0; fld < 7; fld++) {
            char val[64];
            editFieldValue(fld, val, sizeof(val));
            snprintf(buf, sizeof(buf), "%s %s: %s", (fld == editSel) ? ">" : " ",
                     EDIT_FIELD_NAMES[fld], val);
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + fld * TCH_H_LISTA), buf,
                         (fld == editSel) ? COL_GREEN : (editFieldVisible(fld) ? COL_WHITE : COL_GRAY));
        }
        y = (float)TCH_BOTOES_Y(7, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 80.0f, (float)TCH_H_BOTAO, "Restaurar", COL_YELLOW);
        drawTouchButton(92.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_PICK: {
        int page, start, end;
        page = (pickIdxCount > 0) ? pickSel / 10 : 0;
        start = page * 10; end = start + 10;
        if (end > pickIdxCount) end = pickIdxCount;
        for (i = start; i < end; i++) {
            float y1 = (float)(TCH_Y0 + (i - start) * TCH_H_LISTA);
            int opt = pickIdx[i];
            u32 cor;
            pickOptName(opt, nm, sizeof(nm));
            snprintf(buf, sizeof(buf), "%s %s", (i == pickSel) ? ">" : " ", nm);
            truncLine(buf, buf, 44);
            if (i == pickSel) cor = COL_GREEN;
            else if (pickOpts[opt].vitrine) cor = COL_RED;
            else cor = COL_WHITE;
            drawTextLine(8.0f, y1, buf, cor);
            if (pickOpts[opt].vitrine) {
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "(vitrine)", COL_RED);
            } else if (pickOptIsCurrent(opt)) {
                float sx = 8.0f + 6.4f * (float)strlen(buf) + 2.0f;
                drawTextLine(sx, y1, "(atual)", COL_CYAN);
            }
        }
        if (pickIdxCount == 0)
            drawTextLine(8.0f, (float)TCH_Y0, "Nada aqui. X limpa o filtro.", COL_RED);
        y = (float)TCH_BOTOES_Y(10, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Busca", COL_CYAN);
        drawTouchButton(76.0f, y, 64.0f, (float)TCH_H_BOTAO, "Limpar", COL_CYAN);
        drawTouchButton(144.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_CLONE_DEST: {
        snprintf(buf, sizeof(buf), "%s Time (escolher o slot)", (cloneDestSel == 0) ? ">" : " ");
        drawTextLine(8.0f, (float)TCH_Y0, buf, (cloneDestSel == 0) ? COL_GREEN : COL_WHITE);
        snprintf(buf, sizeof(buf), "%s Caixa (primeiro espaco livre)", (cloneDestSel == 1) ? ">" : " ");
        drawTextLine(8.0f, (float)(TCH_Y0 + TCH_H_CURTA), buf, (cloneDestSel == 1) ? COL_GREEN : COL_WHITE);
        y = (float)TCH_BOTOES_Y(2, TCH_H_CURTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_CLONE_SLOT: {
        for (i = 0; i < 6; i++) {
            if (!curBuf || curParty[i].empty)
                snprintf(buf, sizeof(buf), "%s Slot %d: (vazio)", (i == cloneSlotSel) ? ">" : " ", i + 1);
            else
                snprintf(buf, sizeof(buf), "%s Slot %d: %s Nv %d", (i == cloneSlotSel) ? ">" : " ", i + 1,
                       pokemon_get_name(curParty[i].species), curParty[i].level);
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_CURTA), buf,
                         (i == cloneSlotSel) ? COL_GREEN : COL_WHITE);
        }
        y = (float)TCH_BOTOES_Y(6, TCH_H_CURTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_AJUDA: {
        for (i = 0; i < AJUDA_N_TOPICOS; i++) {
            snprintf(buf, sizeof(buf), "%s %s", (i == ajudaSel) ? ">" : " ", AJUDA_TITULOS[i]);
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_LISTA), buf,
                         (i == ajudaSel) ? COL_GREEN : COL_WHITE);
        }
        snprintf(buf, sizeof(buf), "%s Lista de TMs (TM01-TM100)",
                 (ajudaSel == AJUDA_N_TOPICOS) ? ">" : " ");
        truncLine(buf, buf, 46);
        drawTextLine(8.0f, (float)(TCH_Y0 + AJUDA_N_TOPICOS * TCH_H_LISTA), buf,
                     (ajudaSel == AJUDA_N_TOPICOS) ? COL_GREEN : COL_WHITE);
        y = (float)TCH_BOTOES_Y(AJUDA_N_TOPICOS + 1, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_AJUDA_TEXTO: {
        y = (float)TCH_Y0;
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    case SCR_TM: {
        int page = tmSel / 10, start = page * 10, end = start + 10;
        if (end > 100) end = 100;
        for (i = start; i < end; i++) {
            snprintf(buf, sizeof(buf), "%s TM%02d - %s", (i == tmSel) ? ">" : " ", i + 1,
                     move_get_name(TM_MOVES[i + 1]));
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + (i - start) * TCH_H_LISTA), buf,
                         (i == tmSel) ? COL_GREEN : COL_WHITE);
        }
        y = (float)TCH_BOTOES_Y(10, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
    }
    default:
        return (float)TCH_Y0;
    }
}

static void drawBottom(void) {
    float y;
    char buf[192];
    if (letterMode && (screen == SCR_LIST || screen == SCR_PICK)) {
        /* Modal de busca por letra: grade A-Z tocavel + botoes
         * (mesma geometria de handleTouch no modo letra). */
        int col, r2;
        char letra[2];
        for (r2 = 0; r2 < 2; r2++) {
            for (col = 0; col < 13; col++) {
                int idx = r2 * 13 + col;
                float cx = 8.0f + (float)col * 24.0f;
                float cy = 8.0f + (float)r2 * 24.0f;
                letra[0] = (char)('A' + idx);
                letra[1] = '\0';
                if (letra[0] == pickLetter) {
                    drawRectOutline(cx, cy, 24.0f, 24.0f, 1.0f, COL_YELLOW);
                    drawTextLine(cx + 9.0f, cy + 5.0f, letra, COL_YELLOW);
                } else {
                    drawTextLine(cx + 9.0f, cy + 5.0f, letra, COL_WHITE);
                }
            }
        }
        drawTouchButton(8.0f, 60.0f, 72.0f, 20.0f, "Aplicar", COL_GREEN);
        drawTouchButton(84.0f, 60.0f, 64.0f, 20.0f, "Limpar", COL_CYAN);
        drawTouchButton(152.0f, 60.0f, 72.0f, 20.0f, "Cancelar", COL_WHITE);
        y = 84.0f;
        snprintf(buf, sizeof(buf), "Letra: %c - toque escolhe (2x aplica)", pickLetter);
        drawTextLine(8.0f, y, buf, COL_YELLOW); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "Cima/Baixo: muda   A: aplicar   B: cancelar", COL_WHITE); y += (float)BOT_STEP;
    } else {
        /* Linhas/botoes tocaveis primeiro, depois a ajuda condensada
         * (2-3 linhas por tela; o texto completo esta em
         * docs/controles-pksm.md). O titulo "--- CONTROLES ---" e as
         * duas linhas estaticas de backup sairam: a info de backup
         * ja esta na tela de cima (time e destino do clone) e a
         * mensagem de cada backup/restaure aparece na linha de msg. */
        y = drawBottomTouch();
        switch (screen) {
    case SCR_MENU:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: abrir   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_SAVES:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher   A: abrir o time", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "X: atualizar   B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_PARTY:
        drawTextLine(8.0f, y, "A: Nivel 100 (2x)   X: Shiny (2x)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "SELECT: dinheiro MAX (2x)   Y: .bak", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_LIST:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher   L/R: geracao   Y: busca", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "SELECT: formas  X: lista  A: detalhes  B: voltar", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_BUILD: {
        const BuildPokemon* b = effectiveBuild();
        if (build_e_vitrine(b, jogo_atual_gen())) {
            drawTextLine(8.0f, y, "So de vitrine neste jogo. Nao pode clonar.", COL_RED); y += (float)BOT_STEP;
            drawTextLine(8.0f, y, "B: voltar p/ a lista   START: sair", COL_WHITE); y += (float)BOT_STEP;
        } else {
            drawTextLine(8.0f, y, "A: CLONAR p/ o save (2x p/ confirmar)", COL_WHITE); y += (float)BOT_STEP;
            if (!curBuf || !curGame)
                drawTextLine(8.0f, y, "X: editar (carregue um save primeiro)", COL_GRAY);
            else
                drawTextLine(8.0f, y, "X: editar build   B: voltar   START: sair", COL_WHITE);
            y += (float)BOT_STEP;
        }
        break;
    }
    case SCR_EDIT:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher o campo", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "A: escolher   B: voltar (mantem edicoes)", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "Y: restaurar build original   START: sair", COL_WHITE); y += (float)BOT_STEP;
        break;
    case SCR_PICK:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher   A: escolher   B: cancelar", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "Y: busca   X: limpar filtro   START: sair", COL_WHITE); y += (float)BOT_STEP;
        if (pickField <= 3)
            drawTextLine(8.0f, y, "Os outros 3 golpes nao aparecem aqui.", COL_YELLOW);
        else
            drawTextLine(8.0f, y, "Vermelho = vitrine (nao pode escolher).", COL_YELLOW);
        y += (float)BOT_STEP;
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
    }
    if (needConfirm) { drawTextLine(8.0f, y, "Aperte A DE NOVO pra confirmar!", COL_YELLOW); y += (float)BOT_STEP; }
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

/* Le um toque (borda de descida de KEY_TOUCH) e executa a acao da
 * linha/botao tocado. Devolve bits de hidKeysDown() a sintetizar
 * (ex.: KEY_A quando o toque repete a selecao) e poe 1 em *acted
 * quando so mudou a selecao. A geometria e a MESMA de
 * drawBottomTouch(). Como o toque sintetiza teclas, todos os
 * fluxos existentes (dupla confirmacao, travas de vitrine/sem-save,
 * backup/restore) continuam valendo sem mudar nenhum handler. */
static u32 handleTouch(touchPosition* touch, int* acted) {
    int px = touch->px, py = touch->py;
    int row;
    *acted = 0;
    /* Modal de busca por letra: grade A-Z + botoes (mesma geometria
     * do drawBottom no modo letra). */
    if (letterMode && (screen == SCR_LIST || screen == SCR_PICK)) {
        int col, r2;
        if (touchDentro(px, py, 8, 8, 13 * 24, 2 * 24)) {
            char letra;
            col = (px - 8) / 24;
            r2 = (py - 8) / 24;
            letra = (char)('A' + r2 * 13 + col);
            if (letra != pickLetter) { pickLetter = letra; *acted = 1; return 0; }
            return KEY_A; /* 2o toque na mesma letra = aplicar */
        }
        if (touchDentro(px, py, 8, 60, 72, 20)) return KEY_A;     /* Aplicar */
        if (touchDentro(px, py, 84, 60, 64, 20)) return KEY_X;    /* Limpar */
        if (touchDentro(px, py, 152, 60, 72, 20)) return KEY_B;   /* Cancelar */
        return 0;
    }
    switch (screen) {
    case SCR_MENU:
        row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 5);
        if (row < 0) return 0;
        if (row != menuSel) { menuSel = row; cancelConfirm(); *acted = 1; return 0; }
        return KEY_A;
    case SCR_SAVES: {
        int i;
        if (saveCount > 0) {
            row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 10);
            if (row >= 0) {
                i = saveScroll + row;
                if (i >= saveCount) return 0;
                if (i != saveSel) { saveSel = i; cancelConfirm(); *acted = 1; return 0; }
                return KEY_A;
            }
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(10, TCH_H_LISTA), 80, 20)) return KEY_X;  /* Atualizar */
        if (touchDentro(px, py, 92, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    }
    case SCR_PARTY:
        if (!curBuf || !curGame) return 0;
        row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 6);
        if (row >= 0) {
            if (row != partySel) { partySel = row; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(6, TCH_H_CURTA), 64, 20)) return KEY_A;       /* Nv 100 */
        if (touchDentro(px, py, 76, TCH_BOTOES_Y(6, TCH_H_CURTA), 64, 20)) return KEY_X;      /* Shiny */
        if (touchDentro(px, py, 144, TCH_BOTOES_Y(6, TCH_H_CURTA), 64, 20)) return KEY_SELECT; /* $ MAX */
        if (touchDentro(px, py, 212, TCH_BOTOES_Y(6, TCH_H_CURTA), 64, 20)) return KEY_B;     /* Voltar */
        return 0;
    case SCR_LIST: {
        int page, start, i;
        row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 10);
        if (row >= 0) {
            page = (listIdxCount > 0) ? listSel / 10 : 0;
            start = page * 10;
            i = start + row;
            if (i >= listIdxCount) return 0;
            if (i != listSel) { listSel = i; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(10, TCH_H_LISTA), 80, 20)) return KEY_X;  /* Ver todos */
        if (touchDentro(px, py, 92, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    }
    case SCR_BUILD:
        if (touchDentro(px, py, 8, TCH_Y0, 96, 24)) return KEY_A;   /* Clonar */
        if (touchDentro(px, py, 112, TCH_Y0, 96, 24)) return KEY_X; /* Editar */
        if (touchDentro(px, py, 216, TCH_Y0, 96, 24)) return KEY_B; /* Voltar */
        return 0;
    case SCR_EDIT:
        row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 7);
        if (row >= 0) {
            if (!editFieldVisible(row)) {
                setMsg("Este campo nao existe nesta geracao.", COL_RED);
                *acted = 1;
                return 0;
            }
            if (row != editSel) { editSel = row; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(7, TCH_H_LISTA), 80, 20)) return KEY_Y;  /* Restaurar */
        if (touchDentro(px, py, 92, TCH_BOTOES_Y(7, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    case SCR_PICK: {
        int page, start, i;
        row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 10);
        if (row >= 0) {
            page = (pickIdxCount > 0) ? pickSel / 10 : 0;
            start = page * 10;
            i = start + row;
            if (i >= pickIdxCount) return 0;
            if (i != pickSel) { pickSel = i; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_Y;  /* Busca */
        if (touchDentro(px, py, 76, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_X; /* Limpar */
        if (touchDentro(px, py, 144, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    }
    case SCR_CLONE_DEST:
        row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 2);
        if (row >= 0) {
            if (row != cloneDestSel) { cloneDestSel = row; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(2, TCH_H_CURTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    case SCR_CLONE_SLOT:
        row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 6);
        if (row >= 0) {
            if (row != cloneSlotSel) { cloneSlotSel = row; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(6, TCH_H_CURTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    case SCR_AJUDA:
        row = touchLinha(py, TCH_Y0, TCH_H_LISTA, AJUDA_N_TOPICOS + 1);
        if (row >= 0) {
            if (row != ajudaSel) { ajudaSel = row; cancelConfirm(); *acted = 1; return 0; }
            return KEY_A;
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(AJUDA_N_TOPICOS + 1, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    case SCR_AJUDA_TEXTO:
        if (touchDentro(px, py, 8, TCH_Y0, 64, 20)) return KEY_B; /* Voltar */
        return 0;
    case SCR_TM: {
        int page, start, i;
        row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 10);
        if (row >= 0) {
            page = tmSel / 10;
            start = page * 10;
            i = start + row;
            if (i >= 100) return 0;
            if (i != tmSel) { tmSel = i; cancelConfirm(); *acted = 1; return 0; }
            return 0; /* na lista de TMs o toque so seleciona */
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20)) return KEY_B; /* Voltar */
        return 0;
    }
    default:
        return 0;
    }
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    int romfsOk;
    char tmpMsg[160];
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
    /* Musica de fundo (PKSM 6.x, Mewmore): inicia o NDSP e a thread
     * de audio. Nunca trava a abertura nem o save: se falhar, o app
     * continua normal, sem musica. */
    audio_init();
    scanSaves();
    if (!romfsOk) setMsg("AVISO: romfs nao montado! Clone e nivel 100 vao falhar.", COL_RED);
    else if (saveCount == 0) setMsg("Nenhum save. Abra o Checkpoint e faca backup.", COL_RED);
    else setMsg("Pronto. Escolha uma opcao.", COL_GREEN);
    drawUI();

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        int acted = 0;
        /* Toque (PKSM: hidTouchRead a cada frame em Gui::mainLoop,
         * 3ds/source/gui/gui.cpp): so vale no frame em que o toque
         * comeca (KEY_TOUCH em kDown) — igual ao ClickButton do
         * PKSM. handleTouch() pode sintetizar uma tecla (o 2o toque
         * na linha selecionada equivale a A) ou so mudar a selecao
         * (acted = 1). O toque complementa os botoes fisicos. */
        if ((kDown & KEY_TOUCH) != 0) {
            touchPosition touch;
            hidTouchRead(&touch);
            kDown |= handleTouch(&touch, &acted);
        }
        /* Modal de busca por letra ativo na lista ou no seletor:
         * consome as teclas antes do tratamento normal da tela. */
        int inLetter = letterMode && (screen == SCR_LIST || screen == SCR_PICK);

        if ((kDown & KEY_START) != 0) break;

        if (inLetter) {
            if ((kDown & KEY_DUP) != 0) {
                pickLetter = (pickLetter == 'A') ? 'Z' : (char)(pickLetter - 1);
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                pickLetter = (pickLetter == 'Z') ? 'A' : (char)(pickLetter + 1);
                acted = 1;
            }
            if ((kDown & KEY_A) != 0) {
                letterMode = 0;
                if (screen == SCR_LIST) {
                    listSearch = pickLetter;
                    rebuildListIndex();
                    listSel = 0;
                    snprintf(tmpMsg, sizeof(tmpMsg), "Filtro: %c (%d)", pickLetter, listIdxCount);
                } else {
                    pickSearch = pickLetter;
                    rebuildPickIndex();
                    pickSel = 0;
                    snprintf(tmpMsg, sizeof(tmpMsg), "Filtro: %c (%d)", pickLetter, pickIdxCount);
                }
                setMsg(tmpMsg, COL_YELLOW);
                cancelConfirm(); acted = 1;
            }
            if ((kDown & KEY_B) != 0) {
                letterMode = 0;
                setMsg("Busca por letra cancelada.", COL_GRAY);
                cancelConfirm(); acted = 1;
            }
            if ((kDown & KEY_X) != 0) {
                letterMode = 0;
                if (screen == SCR_LIST) { listSearch = 0; rebuildListIndex(); listSel = 0; }
                else { pickSearch = 0; rebuildPickIndex(); pickSel = 0; }
                setMsg("Filtro limpo.", COL_GREEN);
                cancelConfirm(); acted = 1;
            }
        } else {

        if ((kDown & KEY_DUP) != 0) {
            switch (screen) {
            case SCR_MENU: menuSel = (menuSel + 4) % 5; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + saveCount - 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 5) % 6; break;
            case SCR_LIST: if (listIdxCount > 0) listSel = (listSel + listIdxCount - 1) % listIdxCount; break;
            case SCR_EDIT: editMoveSel(-1); break;
            case SCR_PICK: if (pickIdxCount > 0) pickSel = (pickSel + pickIdxCount - 1) % pickIdxCount; break;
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
            case SCR_MENU: menuSel = (menuSel + 1) % 5; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 1) % 6; break;
            case SCR_LIST: if (listIdxCount > 0) listSel = (listSel + 1) % listIdxCount; break;
            case SCR_EDIT: editMoveSel(1); break;
            case SCR_PICK: if (pickIdxCount > 0) pickSel = (pickSel + 1) % pickIdxCount; break;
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

        /* L/R na lista: pula para a primeira entrada da geracao
         * seguinte/anterior. */
        if ((kDown & KEY_L) != 0) {
            if (screen == SCR_LIST) { listJumpGen(-1); cancelConfirm(); acted = 1; }
        }
        if ((kDown & KEY_R) != 0) {
            if (screen == SCR_LIST) { listJumpGen(1); cancelConfirm(); acted = 1; }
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
            } else if (screen == SCR_BUILD) {
                /* X = editar o build (so se injetavel e com save). */
                const BuildPokemon* b = effectiveBuild();
                if (build_e_vitrine(b, jogo_atual_gen())) {
                    setMsg("So de vitrine neste jogo.", COL_RED);
                } else if (!curBuf || !curGame) {
                    setMsg("Carregue um save primeiro p/ editar (as opcoes dependem do jogo).", COL_RED);
                } else {
                    if (!editDirty) editBuild = *curBuild();
                    editSel = 0;
                    screen = SCR_EDIT;
                    setMsg("Edite o build. A escolhe, Y restaura.", COL_CYAN);
                }
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_LIST) {
                if (listSearch) {
                    listSearch = 0;
                    rebuildListIndex();
                    listSel = 0;
                    setMsg("Filtro limpo.", COL_GREEN);
                } else if (!curBuf || !curGame) {
                    /* Sem save nao ha jogo para filtrar: a lista ja
                     * mostra tudo; X so alterna com save carregado. */
                    setMsg("Sem save: mostrando tudo. Carregue um save p/ filtrar.", COL_YELLOW);
                } else {
                    /* Opcao B: X alterna "so os do jogo" <-> "ver todos". */
                    listSoDoJogo = listSoDoJogo ? 0 : 1;
                    listSel = 0;
                    rebuildListIndex();
                    setMsg(listSoDoJogo ? "So os do jogo." : "Ver todos (vitrine com aura).", COL_CYAN);
                }
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_PICK) {
                if (pickSearch) {
                    pickSearch = 0;
                    rebuildPickIndex();
                    pickSel = 0;
                    setMsg("Filtro limpo.", COL_GREEN);
                }
                cancelConfirm(); acted = 1;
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
            } else if (screen == SCR_LIST) {
                /* SELECT alterna especies <-> formas. */
                listFormas = listFormas ? 0 : 1;
                listSel = 0;
                rebuildListIndex();
                setMsg(listFormas ? "Visao: FORMAS." : "Visao: ESPECIES.", COL_CYAN);
                cancelConfirm(); acted = 1;
            }
        }

        if ((kDown & KEY_A) != 0) {
            switch (screen) {
            case SCR_MENU:
                cancelConfirm();
                if (menuSel == 0) { screen = SCR_SAVES; }
                else if (menuSel == 1) {
                    listType = 0; listFormas = 0; listSearch = 0; listSel = 0;
                    rebuildListIndex(); editDirty = 0; screen = SCR_LIST;
                }
                else if (menuSel == 2) {
                    listType = 1; listFormas = 0; listSearch = 0; listSel = 0;
                    rebuildListIndex(); editDirty = 0; screen = SCR_LIST;
                }
                else if (menuSel == 3) { ajudaSel = 0; screen = SCR_AJUDA; }
                else if (menuSel == 4) {
                    if (audio_toggle_mute()) setMsg("Musica mutada.", COL_YELLOW);
                    else setMsg("Musica ligada.", COL_GREEN);
                }
                acted = 1;
                break;
            case SCR_SAVES:
                cancelConfirm();
                if (saveCount == 0) { setMsg("Sem save pra abrir.", COL_RED); }
                else {
                    int r = loadSave(saveSel);
                    if (r == 0) { screen = SCR_PARTY; partySel = 0; setMsg("Save carregado.", COL_GREEN); }
                    else if (r == -2) setMsg("Tamanho de save desconhecido.", COL_RED);
                    else if (r == -5) setMsg("Save nao reconhecido. Nao editei nada.", COL_RED);
                    else if (r == -6) setMsg("Geracao nao suportada (Gen 8/9?). Nao editei nada.", COL_RED);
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
                if (listIdxCount == 0) {
                    setMsg("Nada com essa letra. X limpa o filtro.", COL_RED);
                    acted = 1;
                    break;
                }
                editDirty = 0;
                screen = SCR_BUILD;
                acted = 1;
                break;
            case SCR_BUILD: {
                const BuildPokemon* b = effectiveBuild();
                if (build_e_vitrine(b, jogo_atual_gen())) {
                    /* Showcase: recusa e nao faz nada (nem vai para
                     * o destino do clone, nem escreve). A trava em
                     * doClone() e a garantia final. */
                    setMsg("So de vitrine neste jogo. Nao pode clonar.", COL_RED);
                    cancelConfirm();
                    acted = 1;
                    break;
                }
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
            }
            case SCR_EDIT:
                cancelConfirm();
                if (!editFieldVisible(editSel)) {
                    /* Campo escondido na geracao (ex.: habilidade em
                     * Gen 1/2): nao abre o seletor. A navegacao ja
                     * pula esses campos; este e so o guarda extra. */
                    setMsg("Este campo nao existe nesta geracao.", COL_RED);
                } else {
                    pickField = editSel;
                    buildPickOptions();
                    screen = SCR_PICK;
                }
                acted = 1;
                break;
            case SCR_PICK: {
                if (pickIdxCount == 0) {
                    setMsg("Nada com essa letra. X limpa o filtro.", COL_RED);
                } else {
                    int opt = pickIdx[pickSel];
                    if (pickOpts[opt].vitrine) {
                        setMsg("So de vitrine, nao pode escolher.", COL_RED);
                    } else {
                        char nm[64];
                        applyPickOption(opt);
                        pickOptName(opt, nm, sizeof(nm));
                        snprintf(tmpMsg, sizeof(tmpMsg), "Escolhido: %s", nm);
                        setMsg(tmpMsg, COL_GREEN);
                        screen = SCR_EDIT;
                    }
                }
                cancelConfirm();
                acted = 1;
                break;
            }
            case SCR_CLONE_DEST:
                cancelConfirm();
                if (cloneDestSel == 0) { cloneSlotSel = 0; screen = SCR_CLONE_SLOT; }
                else {
                    setMsg("Clonando p/ a caixa, aguarde...", COL_YELLOW); drawUI();
                    doClone(effectiveBuild(), 1, 0);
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
                    doClone(effectiveBuild(), 0, cloneSlotSel);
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
            case SCR_LIST: screen = SCR_MENU; editDirty = 0; break;
            case SCR_BUILD: screen = SCR_LIST; editDirty = 0; break;
            case SCR_EDIT: screen = SCR_BUILD; break;
            case SCR_PICK: screen = SCR_EDIT; break;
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
            } else if (screen == SCR_LIST) {
                letterMode = 1;
                pickLetter = listSearch ? listSearch : 'A';
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_PICK) {
                letterMode = 1;
                pickLetter = pickSearch ? pickSearch : 'A';
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_EDIT) {
                editBuild = *curBuild();
                editDirty = 0;
                setMsg("Build original restaurado.", COL_GREEN);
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

        } /* fim do else (nao e o modal de letra) */

        if (acted || needRedraw) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
    }

    freeCurSave();
    sprite_liberar(&curSprite);
    /* Desliga o NDSP ANTES de sair: com um canal ativo e a thread
     * alimentando, o aperto de HOME/START pode travar na espera do
     * DSP (licao do 3dsFM — ver README, secao de musica). */
    audio_exit();
    if (textBuf != NULL) C2D_TextBufDelete(textBuf);
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}

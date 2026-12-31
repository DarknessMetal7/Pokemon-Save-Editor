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
#include "formas_sprites.h"
#include "builds_db.h"
#include "audio.h"
#include "logo_som.h"
#include "logo_efeito.h" /* fade/zoom/brilho da logo */ /* riff oficial da logo Team Darkness Metal */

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
 * REFORMULACAO OPCAO A (estilo PKSM, igual a Pokedex aprovada):
 * grade de toque 6x5 na tela de baixo (sprite grande + numero,
 * barrinha lateral tocavel), selecionado grande na tela de cima e
 * pagina do Pokemon com as 6 variacoes em cards. A base 3+3 por
 * jogo (romfs:/builds/builds.bin, source/builds_db.c) traz, para
 * cada especie legitima em cada um dos 16 grupos Gen 1-7, 3
 * variacoes competitivas + 3 de historia legais naquele jogo.
 * Sem save, da para navegar escolhendo o jogo (START na grade);
 * com save, o jogo do contexto e o do save (versao lida pelo
 * core, nunca adivinhada). Quem nao injeta no jogo do contexto
 * aparece igual aos demais, so com CONTORNO VERMELHO na celula e
 * nos cards, sem nenhum texto de selo na tela. A variacao focada
 * preenche a tela de edicao legal (A na pagina: so golpes que o
 * Pokemon aprende, habilidades possiveis e itens do jogo
 * carregado) e o clone (X) passa pelos mesmos gates de sempre.
 * As formas continuam com o build unico de listas_full.c.
 *
 * Botoes na grade/pagina (mesmos da Pokedex): D-pad/Circle Pad
 * move, A abre/edita, B volta, L/R rola a grade de pagina (na
 * pagina, troca a variacao focada), X troca especies/formas (na
 * pagina, clona), Y busca por letra, START menu de contexto,
 * SELECT segurado ajuda. Toque: primeiro seleciona, segundo abre.
 * Sprites EMBUTIDOS no romfs com a cor corrigida (bswap32 em
 * source/sprite.c): cache da pagina da grade (30 pre-reduzidos a
 * 48px) + sprite grande, ~544 KB, seguro no Old 3DS. Na grade de
 * formas, celula e sprite grande usam o sprite DA FORMA
 * (romfs:/sprites/formas/%03d.png, 289 de 297, mapa em
 * source/formas_sprites.h); forma sem sprite proprio cai para o
 * da especie base, com o aviso "(sprite da especie base)". */

/* Versao visivel (menu principal + tela da logo) e do .cia
 * (makerom -major/-minor/-micro no build.yml): manter iguais. */
#define APP_VERSAO "2.1.0"
#define LOGO_TEAM_QUADROS 144 /* 2,4 s a 60 fps, nao pulavel */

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
#define COL_PURPLE  C2D_Color32(0x93, 0x52, 0xFF, 0xFF)
#define COL_VIOLET  C2D_Color32(0xC4, 0x84, 0xFF, 0xFF)
#define COL_PANEL2  C2D_Color32(0x1B, 0x12, 0x36, 0xF2)
#define COL_LINE    C2D_Color32(0x5B, 0x37, 0xA0, 0xFF)
#define COL_BG2     C2D_Color32(0x07, 0x05, 0x18, 0xFF)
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
    SCR_EDIT, SCR_PICK, SCR_CONTEXTO
};
enum { CONF_NONE = 0, CONF_MONEY, CONF_LEVEL, CONF_SHINY, CONF_CLONE,
       CONF_SAIR };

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
static int listSoDoJogo = 1; /* 1 = so os injetaveis no jogo do
 * contexto (padrao ao escolher/trocar o jogo ou carregar save:
 * a grade abre so com os daquele jogo); 0 = ver todos, quem nao
 * injeta so ganha contorno vermelho (menu START da grade). */
static int ctxJogoBrowse = 11; /* grupo navegado sem save (11 = B2W2) */
static int contextoSel = 0;
static int contextoRetorno = SCR_LIST;
static int contextoJogos = 0; /* 1 = sublista dos 16 jogos */
static int jogoSel = 11;
/* Variacoes da pagina atual (3 competitivo + 3 historia da base,
 * ou 2 builds antigos/1 de forma como reserva). */
static BuildPokemon varBuilds[6];
static BuildsDbInfo varInfos[6];
static char varDesc[6][72];
static int varCount = 0;
static int varSel = 0;
static int varJogo = -1;     /* grupo de onde vieram as variacoes */
static int varInjetavel = 0; /* 1 = pode editar/clonar no contexto */
static int gradeVersao = 0;  /* invalida o cache de sprites da grade */
static int ajudaSelect = 0;  /* SELECT segurado: ajuda da tela */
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

/* Cache de sprite: no maximo 1 textura viva (o sprite atual).
 * A chave e dex + forma: curSpriteForma = -1 e o sprite da
 * especie base; >= 0 e o indice global do sprite da forma
 * (formas_sprites.h). curSpriteEhBase = 1 quando a forma
 * selecionada esta mostrando o sprite da base (sem sprite
 * proprio) — e o que liga o aviso na tela. */
static Sprite curSprite;
static u16 curSpriteDex = 0;
static int curSpriteForma = -1;
static int curSpriteEhBase = 1;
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

/* Grupo de jogos do contexto (0-15 da base 3+3): com save, o jogo
 * do SAVE, pela versao que o core leu do conteudo
 * (savefile_version_id -> builds_db_jogo_por_version); sem save, o
 * grupo navegado (menu START da grade). -1 = save carregado mas
 * versao nao reconhecida: nao adivinhamos o grupo para injetar
 * (a grade continua consultavel e nada e clonado). */
static int ctxJogo(void) {
    if (curBuf && curGame) return builds_db_jogo_por_version(savefile_version_id());
    return ctxJogoBrowse;
}
static int ctxGen(void) {
    int j = ctxJogo();
    if (builds_db_ok() && j >= 0) return builds_db_jogo_geracao(j);
    return jogo_atual_gen();
}
static const char* ctxJogoNome(void) {
    int j = ctxJogo();
    if (j >= 0) return builds_db_jogo_nome(j);
    return curGame ? curGame->name : "?";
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

/* ---------- desenho (citro2d) ---------- */

static void drawTextLine(float x, float y, const char* text, u32 color) {
    C2D_Text t;
    if (textBuf == NULL || text == NULL || text[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, 0.5f, 0.5f, color);
}

/* Texto em escala livre e centralizado (padrao da Pokedex). */
static float larguraTexto(const char* texto, float escala) {
    C2D_Text tx;
    float w = 0.0f, h = 0.0f;
    if (textBuf == NULL || texto == NULL) return 0.0f;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&tx, textBuf, texto);
    C2D_TextOptimize(&tx);
    C2D_TextGetDimensions(&tx, escala, escala, &w, &h);
    return w;
}
static void drawTextEscala(float x, float y, const char* texto, float escala, u32 cor) {
    C2D_Text tx;
    if (textBuf == NULL || texto == NULL || texto[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&tx, textBuf, texto);
    C2D_TextOptimize(&tx);
    C2D_DrawText(&tx, C2D_WithColor, x, y, 0.75f, escala, escala, cor);
}
static void drawTextCentro(float cx, float y, const char* texto, float escala, u32 cor) {
    drawTextEscala(cx - larguraTexto(texto, escala) / 2.0f, y, texto, escala, cor);
}
static void drawTextCentroFit(float cx, float y, const char* texto, float maxW,
                              float escala, u32 cor) {
    while (escala > 0.30f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    drawTextCentro(cx, y, texto, escala, cor);
}
static void drawTextFitEsq(float x, float y, const char* texto, float maxW,
                           float escala, u32 cor) {
    while (escala > 0.28f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    drawTextEscala(x, y, texto, escala, cor);
}
static void drawCabecalho(float largura, const char* titulo, const char* sub) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, largura, 34.0f,
                      C2D_Color32(0x0D, 0x08, 0x1F, 0xF5));
    C2D_DrawRectSolid(0.0f, 34.0f, 0.15f, largura, 2.0f, COL_PURPLE);
    drawTextFitEsq(10.0f, 6.0f, titulo,
                   largura - 20.0f - ((sub && sub[0]) ? larguraTexto(sub, 0.45f) + 12.0f : 0.0f),
                   0.62f, COL_WHITE);
    if (sub && sub[0])
        drawTextEscala(largura - 10.0f - larguraTexto(sub, 0.45f), 10.0f, sub,
                       0.45f, COL_GRAY);
}
static void drawRodape(float largura, const char* texto, u32 cor) {
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 22.0f,
                      C2D_Color32(0x0B, 0x07, 0x1B, 0xF5));
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 1.0f, COL_LINE);
    drawTextCentroFit(largura / 2.0f, 221.0f, texto, largura - 12.0f, 0.42f, cor);
}

/* Contorno retangular fino (4 retangulos). */
static void drawRectOutline(float x, float y, float w, float h, float t, u32 color) {
    C2D_DrawRectSolid(x, y, 0.6f, w, t, color);
    C2D_DrawRectSolid(x, y + h - t, 0.6f, w, t, color);
    C2D_DrawRectSolid(x, y, 0.6f, t, h, color);
    C2D_DrawRectSolid(x + w - t, y, 0.6f, t, h, color);
}

/* Painel com borda (padrao da Pokedex). */
static void drawPainel(float x, float y, float w, float h, u32 fill, u32 borda) {
    C2D_DrawRectSolid(x, y, 0.2f, w, h, fill);
    drawRectOutline(x, y, w, h, 1.0f, borda);
}
static void drawBotaoGrade(float x, float y, float w, float h,
                           const char* rotulo, int ativo) {
    drawPainel(x, y, w, h, ativo ? COL_PURPLE : COL_PANEL2,
               ativo ? COL_CYAN : COL_LINE);
    drawTextCentroFit(x + w / 2.0f, y + h / 2.0f - 7.0f, rotulo, w - 6.0f,
                      0.48f, COL_WHITE);
}

/* Contorno vermelho: UNICO sinal de que nao injeta no jogo do
 * contexto (celula da grade, quadro do sprite grande, card da
 * variacao, linha do seletor). Sem texto de selo na tela. */
static void drawAuraVermelha(float x, float y, float w, float h) {
    drawRectOutline(x, y, w, h, 2.0f, C2D_Color32(0xFF, 0x22, 0x22, 0xFF));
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

/* 1 se a entrada da posicao `pos` injeta no jogo do contexto.
 * Especies: legitimidade da base 3+3 naquele grupo (sem base, o
 * bit da geracao de listas_full). Formas: build de clone + bit da
 * geracao do contexto. Save com versao nao reconhecida: nada
 * injeta (nao adivinhamos o grupo). */
static int entradaInjetavelIdx(int i);
static void rebuildListIndex(void) {
    int i, n = 0;
    int total = listFormas ? FORMAS_FULL_COUNT : ESPECIES_FULL_COUNT;
    for (i = 0; i < total; i++) {
        const char* nome = listFormas ? FORMAS_FULL[i].nome : ESPECIES_FULL[i].nome;
        if (listSearch && nome[0] != listSearch) continue;
        /* Testar pelo indice i, NUNCA pela posicao n: durante a
         * reconstrucao listIdxCount ainda e o da lista anterior
         * (0 na primeira vez), e entradaInjetavel(n) recusava tudo
         * a partir de n >= listIdxCount — grade vazia ao abrir e
         * truncada ao trocar p/ um jogo com mais especies. */
        if (listSoDoJogo && !entradaInjetavelIdx(i)) continue;
        listIdx[n++] = i;
    }
    listIdxCount = n;
    if (listSel >= n) listSel = (n > 0) ? n - 1 : 0;
    if (listSel < 0) listSel = 0;
    gradeVersao++;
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

/* Indice global do sprite da forma da posicao `pos` da grade
 * (formas_sprites.h), ou -1 na visao de especies e nas formas
 * sem sprite proprio (essas mostram o sprite da especie base). */
static int listEntryFormaSprite(int pos) {
    int i;
    if (!listFormas || pos < 0 || pos >= listIdxCount) return -1;
    i = listIdx[pos];
    if (i < 0 || i >= FORMAS_SPRITE_COUNT) return -1;
    return (int)FORMAS_SPRITE_IDX[i];
}

static int entradaInjetavelIdx(int i) {
    int j;
    u8 bit;
    if (curBuf && curGame && ctxJogo() < 0) return 0;
    if (listFormas) {
        if (i < 0 || i >= FORMAS_FULL_COUNT) return 0;
        if (!FORMAS_FULL[i].clonavel) return 0;
        bit = (u8)(1 << (ctxGen() - 1));
        return (FORMAS_FULL[i].jogos & bit) != 0;
    }
    if (i < 0 || i >= ESPECIES_FULL_COUNT) return 0;
    j = ctxJogo();
    if (builds_db_ok() && j >= 0)
        return builds_db_legitimo(j, ESPECIES_FULL[i].dex);
    bit = (u8)(1 << (ctxGen() - 1));
    return (ESPECIES_FULL[i].jogos & bit) != 0;
}

static int entradaInjetavel(int pos) {
    if (pos < 0 || pos >= listIdxCount) return 0;
    return entradaInjetavelIdx(listIdx[pos]);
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

/* Build efetivo para detalhes/clone: a copia editada, se houver;
 * senao a variacao focada da pagina. */
static const BuildPokemon* effectiveBuild(void) {
    if (editDirty) return &editBuild;
    if (varCount > 0 && varSel >= 0 && varSel < varCount)
        return &varBuilds[varSel];
    return curBuild();
}

/* Carrega as variacoes da entrada selecionada para a pagina.
 * Especies com a base 3+3: 6 variacoes do jogo do contexto; se a
 * especie nao injeta nele, as 6 do primeiro jogo em que ela e
 * legitima, so para consulta (cards com contorno vermelho, sem
 * editar/clonar — o cabecalho da pagina diz de qual jogo sao).
 * Formas e reserva sem base: builds de listas_full.c (1 forma ou
 * competitivo+historia). Chamado ao abrir a pagina, ao trocar o
 * contexto e ao escolher o save de um clone pendente (revalida
 * jogo/especie/variacao antes de liberar a escrita). */
static void carregarVariacoes(void) {
    int dex = listEntryDex(listSel);
    int i;
    varCount = 0;
    varJogo = -1;
    varInjetavel = 0;
    if (!listFormas && builds_db_ok() && dex >= 1 && dex <= 1025) {
        int j = ctxJogo();
        if (j >= 0 && builds_db_legitimo(j, dex)) {
            varJogo = j;
            varInjetavel = 1;
        } else {
            varJogo = builds_db_primeiro_jogo_legitimo(dex);
            varInjetavel = 0;
        }
        if (varJogo >= 0) {
            for (i = 0; i < 6; i++) {
                if (!builds_db_ler(varJogo, dex, i, &varBuilds[i], &varInfos[i]))
                    break;
                varBuilds[i].name = ESPECIES_FULL[dex - 1].nome;
                snprintf(varDesc[i], sizeof(varDesc[i]), "%s %d - %s (%s)",
                         i < 3 ? "Competitivo" : "Historia",
                         (i % 3) + 1, varInfos[i].papel, varInfos[i].origem);
                varBuilds[i].desc = varDesc[i];
                varCount++;
            }
            if (varCount == 6) {
                if (varSel >= varCount) varSel = 0;
                return;
            }
            varCount = 0;
            varInjetavel = 0;
        }
    }
    /* Reserva: formas (1 build) ou especies sem a base (2 builds). */
    if (listFormas) {
        const FormaFull* f = curForm();
        if (f) {
            varBuilds[0] = f->build;
            memset(&varInfos[0], 0, sizeof(varInfos[0]));
            varInfos[0].papel = "Forma";
            varInfos[0].origem = "curado";
            snprintf(varDesc[0], sizeof(varDesc[0]), "%s", f->nome);
            varBuilds[0].desc = varDesc[0];
            varCount = 1;
        }
    } else if (dex >= 1 && dex <= 1025) {
        varBuilds[0] = ESPECIES_FULL[dex - 1].comp;
        varBuilds[1] = ESPECIES_FULL[dex - 1].hist;
        for (i = 0; i < 2; i++) {
            memset(&varInfos[i], 0, sizeof(varInfos[i]));
            varInfos[i].papel = i == 0 ? "Competitivo" : "Historia";
            varInfos[i].origem = "sugestao";
            varInfos[i].modo_var = i == 0 ? 0 : 3;
            snprintf(varDesc[i], sizeof(varDesc[i]), "%s",
                     varBuilds[i].desc ? varBuilds[i].desc : "");
            varBuilds[i].desc = varDesc[i];
        }
        varCount = 2;
    }
    varInjetavel = entradaInjetavel(listSel);
    if (varSel >= varCount) varSel = 0;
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
        /* LEARN_OFFSET[k] = fim do bloco da especie k (cumulativo);
         * o bloco da especie dex e [OFFSET[dex-1], OFFSET[dex]).
         * Ler [dex]..[dex+1] pegava o learnset da especie SEGUINTE
         * (ex.: Charizard mostrava os golpes do Squirtle). */
        u32 start = LEARN_OFFSET[b->species - 1];
        u32 end = LEARN_OFFSET[b->species];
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
            /* Oculta nao existe em Gen 3/4 (o shim recusa): contorno
             * vermelho e nao selecionavel nessas geracoes. */
            if (esp->hab_oculta) { pickOpts[n].id = esp->hab_oculta; pickOpts[n].vitrine = (gen >= 5 && habilidade_legal_em_gen(esp->hab_oculta, gen)) ? 0 : 1; pickOpts[n].slot = 2; n++; }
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
 * Na lista e nos detalhes, o dex vem da entrada selecionada (nao
 * do build, que e zerado nas formas so de consulta). */
static u16 spriteDexAtual(void) {
    switch (screen) {
    case SCR_LIST:
    case SCR_BUILD:
    case SCR_CONTEXTO:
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

/* Forma (indice global do sprite) a mostrar na tela atual, ou -1
 * para o sprite da especie base. So a grade de formas (e as telas
 * que saem dela: pagina, editar, seletor, clone) tem forma; o
 * time do save nao guarda a forma, entao mostra a base. */
static int spriteFormaAtual(void) {
    switch (screen) {
    case SCR_LIST:
    case SCR_BUILD:
    case SCR_CONTEXTO:
    case SCR_CLONE_DEST:
    case SCR_CLONE_SLOT:
    case SCR_EDIT:
    case SCR_PICK:
        return listEntryFormaSprite(listSel);
    default:
        return -1;
    }
}

/* Cache de 1 sprite: recarrega so quando dex ou forma mudam.
 * dex 0 = sem sprite (libera o atual). Forma com sprite proprio
 * (formaGlobal >= 0) carrega romfs:/sprites/formas/%03d.png; se o
 * arquivo nao existir (8 montarias/modos sem sprite na fonte),
 * cai para o sprite da especie base e curSpriteEhBase avisa a
 * tela. Um dex sem arquivo fica em cache como "ausente" (ok = 0)
 * para nao reabrir o arquivo a cada frame — o desenho mostra o
 * placeholder nesse caso. */
static void ensureSprite(u16 dex, int formaGlobal) {
    if (dex == 0) {
        if (curSpriteLoaded) {
            sprite_liberar(&curSprite);
            curSpriteLoaded = 0;
            curSpriteDex = 0;
            curSpriteForma = -1;
            curSpriteEhBase = 1;
        }
        return;
    }
    if (curSpriteLoaded && dex == curSpriteDex &&
        formaGlobal == curSpriteForma) return;
    sprite_liberar(&curSprite);
    curSpriteDex = dex;
    curSpriteForma = formaGlobal;
    curSpriteLoaded = 1;
    curSpriteEhBase = 1;
    if (formaGlobal >= 0 &&
        sprite_carregar_forma(formaGlobal, &curSprite)) {
        curSpriteEhBase = 0;
        return;
    }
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

/* --- Grade 6x5 (Opcao A, geometria identica a da Pokedex) --- */
#define GRID_COLS 6
#define GRID_ROWS 5
#define GRID_PER_PAGE (GRID_COLS * GRID_ROWS)
#define GRADE_X0 3.0f
#define GRADE_Y0 26.0f
#define GRADE_CW 50.0f
#define GRADE_CH 37.0f
#define GRADE_CELL_W 48.0f
#define GRADE_CELL_H 35.0f
#define GRADE_SPRITE_TAM 40.0f
#define BARRA_X 305.0f
#define BARRA_Y GRADE_Y0
#define BARRA_W 11.0f
#define BARRA_H (GRID_ROWS * GRADE_CH - 2.0f)
static Sprite gradeSprites[GRID_PER_PAGE];
static int gradeSpritesPagina = -1;
static int gradeSpritesVersao = -1;

static int gradePaginaAtual(void) {
    if (listIdxCount <= 0) return 0;
    return listSel / GRID_PER_PAGE;
}
static int gradeTotalPaginas(void) {
    if (listIdxCount <= 0) return 1;
    return (listIdxCount + GRID_PER_PAGE - 1) / GRID_PER_PAGE;
}
static void retCelula(int i, float* x, float* y) {
    *x = GRADE_X0 + (float)(i % GRID_COLS) * GRADE_CW;
    *y = GRADE_Y0 + (float)(i / GRID_COLS) * GRADE_CH;
}
/* Botoes da grade: Buscar / Jogo / Formas / Ajuda. */
static void retBotaoGrade(int i, float* x, float* y, float* w, float* h) {
    *x = 5.0f + (float)i * 78.0f; *y = 214.0f; *w = 74.0f; *h = 22.0f;
}

/* Cache da pagina da grade: 30 sprites pre-reduzidos a 48px
 * (textura 64x64 = 16 KB cada, ~480 KB). So recarrega quando a
 * pagina ou a lista (busca/filtro/contexto) muda — mover o cursor
 * dentro da pagina nao decodifica nada. Chamado ANTES do frame. */
static void carregarPaginaGrade(void) {
    int pagina = gradePaginaAtual();
    int base, i;
    if (gradeSpritesPagina == pagina && gradeSpritesVersao == gradeVersao)
        return;
    for (i = 0; i < GRID_PER_PAGE; i++) sprite_liberar(&gradeSprites[i]);
    base = pagina * GRID_PER_PAGE;
    for (i = 0; i < GRID_PER_PAGE; i++) {
        int pos = base + i;
        int formaGlobal;
        if (pos >= listIdxCount) break;
        /* Grade de formas: celula com o sprite da forma; sem
         * sprite proprio (mapa -1 ou arquivo ausente), o da base. */
        formaGlobal = listEntryFormaSprite(pos);
        if (formaGlobal < 0 ||
            !sprite_carregar_forma_reduzido(formaGlobal,
                                            &gradeSprites[i], 48))
            sprite_carregar_reduzido((u16)listEntryDex(pos),
                                     &gradeSprites[i], 48);
    }
    gradeSpritesPagina = pagina;
    gradeSpritesVersao = gradeVersao;
}
static const Sprite* spriteDaGrade(int pos) {
    int idx;
    if (gradeSpritesPagina != gradePaginaAtual() ||
        gradeSpritesVersao != gradeVersao) return NULL;
    idx = pos - gradeSpritesPagina * GRID_PER_PAGE;
    if (idx < 0 || idx >= GRID_PER_PAGE) return NULL;
    if (!gradeSprites[idx].ok) return NULL;
    return &gradeSprites[idx];
}

/* Desenha um sprite centrado em (cx, cy) com o maior lado = tam,
 * ou um emblema simples quando nao ha sprite. */
static void drawSpriteCentrado(const Sprite* sp, float cx, float cy, float tam) {
    if (sp != NULL && sp->ok && sp->img.tex != NULL && sp->img.subtex != NULL) {
        float w = sp->img.subtex->width;
        float h = sp->img.subtex->height;
        float maior = (w > h) ? w : h;
        float s = (maior > 0.0f) ? tam / maior : 1.0f;
        C2D_DrawImageAt(sp->img, cx - (w * s) / 2.0f, cy - (h * s) / 2.0f,
                        0.6f, NULL, s, s);
        return;
    }
    C2D_DrawCircleSolid(cx, cy, 0.6f, tam / 2.0f,
                        C2D_Color32(0x28, 0x3C, 0x5A, 0xFF));
    C2D_DrawCircleSolid(cx, cy, 0.65f, tam * 0.4f, COL_BG2);
    drawTextCentro(cx, cy - 6.0f, "?", 0.5f, COL_WHITE);
}

/* Rola a grade para a pagina pedida (L/R e barrinha), mantendo a
 * celula dentro da pagina. */
static void rolarGrade(int deltaPaginas) {
    int pagina, pos;
    if (listIdxCount <= 0) return;
    pagina = gradePaginaAtual() + deltaPaginas;
    if (pagina < 0) pagina = 0;
    if (pagina >= gradeTotalPaginas()) pagina = gradeTotalPaginas() - 1;
    pos = pagina * GRID_PER_PAGE + (listSel % GRID_PER_PAGE);
    if (pos >= listIdxCount) pos = listIdxCount - 1;
    listSel = pos;
}
static void gradeIrParaPagina(int pagina) {
    int pos;
    if (listIdxCount <= 0) return;
    if (pagina < 0) pagina = 0;
    if (pagina >= gradeTotalPaginas()) pagina = gradeTotalPaginas() - 1;
    pos = pagina * GRID_PER_PAGE + (listSel % GRID_PER_PAGE);
    if (pos >= listIdxCount) pos = listIdxCount - 1;
    listSel = pos;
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
        setMsg("Nao da pra injetar neste jogo. Nao clonei.", COL_RED);
        return -1;
    }
    /* Trava da base 3+3: a especie precisa ser legitima no grupo
     * do save (versao lida pelo core). Versao nao reconhecida ou
     * especie fora do grupo: recusa sem escrever nada. */
    if (builds_db_ok()) {
        int jogoSave = builds_db_jogo_por_version(savefile_version_id());
        if (jogoSave < 0) {
            setMsg("Nao reconheci a versao exata do save. Nao clonei.", COL_RED);
            return -1;
        }
        if (!builds_db_legitimo(jogoSave, b->species)) {
            setMsg("Nao da pra injetar neste jogo. Nao clonei.", COL_RED);
            return -1;
        }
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
        drawTextLine(8.0f, 6.0f, "Pokemon Save Editor V" APP_VERSAO, COL_DARK);
        drawTextLine(8.0f, 19.0f, "por Darkness Metal - Team Darkness Metal", COL_GRAY);
        drawTextLine(8.0f, 32.0f, sep, COL_GRAY);
        {
            const char* items[] = {
                "Meus Saves (editar time e dinheiro)",
                "Pokemon (grade e variacoes 3+3)",
                "Enciclopedia / Ajuda"
            };
            for (i = 0; i < 3; i++) {
                snprintf(buf, sizeof(buf), "%s %s", (i == menuSel) ? ">" : " ", items[i]);
                drawTextLine(8.0f, 45.0f + (float)i * (float)TOP_STEP, buf,
                             (i == menuSel) ? COL_GREEN : COL_WHITE);
            }
            /* Musica de fundo (PKSM 6.x, Mewmore): A muta/desmuta.
             * Nao conflita com nenhum controle (A confirma aqui). */
            snprintf(buf, sizeof(buf), "%s Musica: %s",
                     (menuSel == 3) ? ">" : " ",
                     audio_is_muted() ? "desligada" : "ligada");
            drawTextLine(8.0f, 45.0f + 3.0f * (float)TOP_STEP, buf,
                         (menuSel == 3) ? COL_GREEN : COL_WHITE);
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
        /* Opcao A: selecionado grande em cima, grade embaixo. */
        char sub[96];
        int dex = listEntryDex(listSel);
        const EspecieFull* esp =
            (dex >= 1 && dex <= 1025) ? &ESPECIES_FULL[dex - 1] : NULL;
        if (curBuf && curGame)
            snprintf(sub, sizeof(sub), "%s - save carregado", ctxJogoNome());
        else
            snprintf(sub, sizeof(sub), "%s - sem save", ctxJogoNome());
        drawCabecalho(400.0f, listFormas ? "Formas" : "Pokemon - grade", sub);
        if (listIdxCount == 0 || dex == 0) {
            drawPainel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
            drawTextCentro(200.0f, 96.0f, "Nenhum Pokemon encontrado.", 0.6f, COL_YELLOW);
            drawTextCentro(200.0f, 124.0f,
                           listSearch ? "Y busca outra letra, X limpa o filtro."
                                      : "START abre o menu do contexto.",
                           0.48f, COL_GRAY);
            drawRodape(400.0f, msg[0] ? msg : "Y: buscar   START: menu   B: voltar",
                       msg[0] ? msgColor : COL_GRAY);
            break;
        }
        /* Painel esquerdo: sprite grande + numero + nome + tipos.
         * Contorno vermelho no quadro = nao injeta neste jogo. */
        drawPainel(10.0f, 44.0f, 140.0f, 164.0f, COL_PANEL, COL_PURPLE);
        C2D_DrawCircleSolid(80.0f, 99.0f, 0.25f, 45.0f,
                            C2D_Color32(0x2A, 0x19, 0x52, 0xFF));
        drawSpriteCentrado(&curSprite, 80.0f, 99.0f, 88.0f);
        if (!entradaInjetavel(listSel))
            drawAuraVermelha(10.0f, 44.0f, 140.0f, 164.0f);
        snprintf(buf, sizeof(buf), "#%04d", dex);
        drawTextCentro(80.0f, 148.0f, buf, 0.48f, COL_CYAN);
        drawTextCentroFit(80.0f, 163.0f, listEntryName(listSel), 132.0f,
                          0.66f, COL_WHITE);
        if (esp) {
            if (esp->tipo2 == 0xFF)
                snprintf(buf, sizeof(buf), "%s", TIPO_NOMES[esp->tipo1]);
            else
                snprintf(buf, sizeof(buf), "%s / %s",
                         TIPO_NOMES[esp->tipo1], TIPO_NOMES[esp->tipo2]);
            /* Com o aviso da base embaixo, o tipo sobe um pouco
             * para o aviso nao cortar na borda do painel (208). */
            drawTextCentro(80.0f,
                           (listFormas && curSpriteEhBase) ? 182.0f : 188.0f,
                           buf, 0.48f, COL_VIOLET);
        }
        if (listFormas && curSpriteEhBase)
            drawTextCentro(80.0f, 197.0f, "(sprite da especie base)", 0.34f, COL_GRAY);
        /* Painel direito: contexto e o que a pagina oferece. */
        drawPainel(160.0f, 44.0f, 230.0f, 164.0f, COL_PANEL, COL_LINE);
        drawTextEscala(175.0f, 50.0f, "Jogo do contexto", 0.48f, COL_GRAY);
        drawTextFitEsq(175.0f, 68.0f, ctxJogoNome(), 204.0f, 0.55f, COL_WHITE);
        snprintf(buf, sizeof(buf), "Gen %d%s", ctxGen(),
                 (curBuf && curGame) ? " (do save)" : " (navegando)");
        drawTextEscala(175.0f, 90.0f, buf, 0.46f, COL_GRAY);
        if (listFormas) {
            const FormaFull* f = curForm();
            drawTextFitEsq(175.0f, 112.0f,
                           entradaInjetavel(listSel)
                               ? "Forma com build de clone."
                               : "Forma so para consulta aqui.",
                           204.0f, 0.48f, COL_WHITE);
            if (f) {
                snprintf(buf, sizeof(buf), "Jogos: %s", f->jogos_txt);
                drawTextFitEsq(175.0f, 134.0f, buf, 204.0f, 0.44f, COL_GRAY);
            }
        } else if (entradaInjetavel(listSel)) {
            drawTextEscala(175.0f, 112.0f, "3 competitivas + 3 historia", 0.5f, COL_GREEN);
            drawTextEscala(175.0f, 134.0f, "prontas para este jogo.", 0.48f, COL_WHITE);
            drawTextEscala(175.0f, 156.0f, "A abre a pagina e escolhe.", 0.46f, COL_GRAY);
        } else {
            int primeiro = builds_db_ok()
                ? builds_db_primeiro_jogo_legitimo(dex) : -1;
            drawTextEscala(175.0f, 112.0f, "Nao injeta neste jogo.", 0.5f, COL_RED);
            if (primeiro >= 0) {
                snprintf(buf, sizeof(buf), "Variacoes de %s",
                         builds_db_jogo_nome(primeiro));
                drawTextFitEsq(175.0f, 134.0f, buf, 204.0f, 0.46f, COL_GRAY);
                drawTextEscala(175.0f, 156.0f, "na pagina, so p/ consulta.", 0.46f, COL_GRAY);
            }
        }
        if (listSearch) {
            snprintf(buf, sizeof(buf), "Busca: letra %c | %d na grade",
                     listSearch, listIdxCount);
        } else {
            snprintf(buf, sizeof(buf), "%s | %d na grade",
                     listSoDoJogo ? "So os deste jogo" : "Todos",
                     listIdxCount);
        }
        drawTextFitEsq(175.0f, 188.0f, buf, 204.0f, 0.42f, COL_GRAY);
        if (letterMode) {
            snprintf(buf, sizeof(buf), "Escolha a letra: %c", pickLetter);
            drawRodape(400.0f, buf, COL_YELLOW);
        } else if (msg[0]) {
            drawRodape(400.0f, msg, msgColor);
        } else {
            drawRodape(400.0f,
                       "D-pad: mover   A: pagina   L/R: rolar grade   B: voltar",
                       COL_GRAY);
        }
        break;
    }
    case SCR_BUILD: {
        /* Pagina do Pokemon: sprite grande + variacao focada em
         * cima, 6 cards de toque embaixo. */
        char sub[96];
        int dex = listEntryDex(listSel);
        const EspecieFull* esp =
            (dex >= 1 && dex <= 1025) ? &ESPECIES_FULL[dex - 1] : NULL;
        const BuildPokemon* b = effectiveBuild();
        float y;
        snprintf(buf, sizeof(buf), "#%04d  %s", dex, listEntryName(listSel));
        if (varJogo >= 0 && varJogo != ctxJogo())
            snprintf(sub, sizeof(sub), "Variacoes: %s", builds_db_jogo_nome(varJogo));
        else
            snprintf(sub, sizeof(sub), "%s", ctxJogoNome());
        drawCabecalho(400.0f, buf, sub);
        drawPainel(10.0f, 44.0f, 132.0f, 164.0f, COL_PANEL, COL_PURPLE);
        C2D_DrawCircleSolid(76.0f, 101.0f, 0.25f, 49.0f,
                            C2D_Color32(0x2B, 0x1A, 0x54, 0xFF));
        drawSpriteCentrado(&curSprite, 76.0f, 101.0f, 92.0f);
        if (!varInjetavel) drawAuraVermelha(10.0f, 44.0f, 132.0f, 164.0f);
        if (esp) {
            if (esp->tipo2 == 0xFF)
                snprintf(buf, sizeof(buf), "%s", TIPO_NOMES[esp->tipo1]);
            else
                snprintf(buf, sizeof(buf), "%s / %s",
                         TIPO_NOMES[esp->tipo1], TIPO_NOMES[esp->tipo2]);
            drawTextCentro(76.0f, 158.0f, buf, 0.48f, COL_VIOLET);
        }
        if (!listFormas)
            drawTextCentro(76.0f, 180.0f, "Nv 100", 0.4f, COL_GRAY);
        else if (curSpriteEhBase)
            drawTextCentro(76.0f, 180.0f, "(sprite da especie base)",
                           0.34f, COL_GRAY);
        /* Detalhe da variacao focada. */
        drawPainel(152.0f, 44.0f, 238.0f, 164.0f, COL_PANEL, COL_LINE);
        if (!b || varCount == 0) {
            drawTextEscala(167.0f, 60.0f, "Sem variacao para mostrar.", 0.5f, COL_RED);
        } else {
            int gen = (varJogo >= 0 && builds_db_ok())
                ? builds_db_jogo_geracao(varJogo) : ctxGen();
            const BuildsDbInfo* info =
                (varSel >= 0 && varSel < varCount) ? &varInfos[varSel] : NULL;
            y = 48.0f;
            snprintf(buf, sizeof(buf), "%s%s",
                     b->desc ? b->desc : "",
                     editDirty ? " (editada)" : "");
            drawTextFitEsq(167.0f, y, buf, 210.0f, 0.55f, COL_WHITE); y += 20.0f;
            if (!varInjetavel) {
                drawTextEscala(167.0f, y, "Nao injeta no jogo do contexto.",
                               0.46f, COL_RED);
                y += 17.0f;
            }
            if (gen < 3) {
                snprintf(buf, sizeof(buf), "Sem nature e sem habilidade (Gen %d)", gen);
                drawTextFitEsq(167.0f, y, buf, 210.0f, 0.46f, COL_GRAY); y += 17.0f;
            } else {
                snprintf(buf, sizeof(buf), "Nature: %s   Hab: %s%s",
                         nature_get_name(b->nature),
                         full_ability_name(b->ability),
                         b->ability_slot == 2 ? " (oculta)" : "");
                drawTextFitEsq(167.0f, y, buf, 210.0f, 0.46f, COL_WHITE); y += 17.0f;
            }
            if (gen == 1) snprintf(buf, sizeof(buf), "Item: (nao existe em Gen 1)");
            else {
                char itemNome[64];
                editItemDisplay(itemNome, sizeof(itemNome), b->item);
                snprintf(buf, sizeof(buf), "Item: %s", itemNome);
            }
            drawTextFitEsq(167.0f, y, buf, 210.0f, 0.46f, COL_WHITE); y += 19.0f;
            {
                int m;
                for (m = 0; m < 4; m++) {
                    if (b->moves[m] == 0) continue;
                    snprintf(buf, sizeof(buf), "- %s", full_move_name(b->moves[m]));
                    drawTextFitEsq(167.0f, y, buf, 210.0f, 0.48f, COL_CYAN);
                    y += 16.0f;
                }
            }
            if (info && info->sistema_antigo) {
                snprintf(buf, sizeof(buf),
                         "DV %d/%d/%d/%d/%d/%d  Stat Exp max",
                         info->ivs_orig[0], info->ivs_orig[1], info->ivs_orig[2],
                         info->ivs_orig[3], info->ivs_orig[4], info->ivs_orig[5]);
            } else if (info) {
                snprintf(buf, sizeof(buf),
                         "IV %d/%d/%d/%d/%d/%d  EV %d/%d/%d/%d/%d/%d",
                         info->ivs_orig[0], info->ivs_orig[1], info->ivs_orig[2],
                         info->ivs_orig[3], info->ivs_orig[4], info->ivs_orig[5],
                         info->evs_orig[0], info->evs_orig[1], info->evs_orig[2],
                         info->evs_orig[3], info->evs_orig[4], info->evs_orig[5]);
            } else {
                snprintf(buf, sizeof(buf), "IVs %d/%d/%d/%d/%d/%d",
                         b->ivs[0], b->ivs[1], b->ivs[2],
                         b->ivs[4], b->ivs[5], b->ivs[3]);
            }
            drawTextFitEsq(167.0f, 190.0f, buf, 210.0f, 0.4f, COL_GRAY);
            (void)y;
        }
        if (msg[0]) drawRodape(400.0f, msg, msgColor);
        else if (varInjetavel)
            drawRodape(400.0f, "A: editar   X: clonar   L/R: variacao   B: grade",
                       COL_GRAY);
        else
            drawRodape(400.0f, "L/R: variacao   B: grade   START: trocar o jogo",
                       COL_GRAY);
        break;
    }
    case SCR_CONTEXTO: {
        drawCabecalho(400.0f, "Menu do contexto",
                      (curBuf && curGame) ? "save carregado" : "sem save");
        drawPainel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_LINE);
        if (contextoJogos) {
            int start = jogoSel - 5, shown = 0;
            if (start < 0) start = 0;
            if (start > 16 - 10) start = 16 - 10;
            drawTextEscala(25.0f, 52.0f, "Escolha o jogo para navegar:", 0.52f, COL_WHITE);
            for (i = start; i < 16 && shown < 10; i++, shown++) {
                snprintf(buf, sizeof(buf), "%s %s (Gen %d)",
                         i == jogoSel ? ">" : " ", builds_db_jogo_nome(i),
                         builds_db_jogo_geracao(i));
                drawTextEscala(25.0f, 78.0f + (float)shown * 13.0f, buf, 0.46f,
                               i == jogoSel ? COL_GREEN : COL_WHITE);
            }
        } else {
            const char* rotulos[5];
            char jogoBuf[96], mostraBuf[64], vistaBuf[64];
            snprintf(jogoBuf, sizeof(jogoBuf), "Jogo: %s%s", ctxJogoNome(),
                     (curBuf && curGame) ? " (do save)" : "");
            snprintf(mostraBuf, sizeof(mostraBuf), "Mostrar: %s",
                     listSoDoJogo ? "so os deste jogo" : "todos");
            snprintf(vistaBuf, sizeof(vistaBuf), "Grade: %s",
                     listFormas ? "formas" : "especies");
            rotulos[0] = jogoBuf;
            rotulos[1] = mostraBuf;
            rotulos[2] = vistaBuf;
            rotulos[3] = "Enciclopedia / Ajuda";
            rotulos[4] = "Voltar";
            for (i = 0; i < 5; i++) {
                snprintf(buf, sizeof(buf), "%s %s",
                         i == contextoSel ? ">" : " ", rotulos[i]);
                drawTextFitEsq(25.0f, 62.0f + (float)i * 26.0f, buf, 350.0f,
                               0.55f, i == contextoSel ? COL_GREEN : COL_WHITE);
            }
            if (builds_db_ok()) {
                snprintf(buf, sizeof(buf), "Base 3+3: CRC %08x",
                         (unsigned)builds_db_crc32());
                drawTextEscala(25.0f, 196.0f, buf, 0.4f, COL_GRAY);
            }
        }
        drawRodape(400.0f, msg[0] ? msg : "A: escolher   B: voltar",
                   msg[0] ? msgColor : COL_GRAY);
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
            else cor = COL_WHITE;
            drawTextLine(8.0f, y1, buf, cor);
            /* Nao escolhevel neste jogo: contorno vermelho na
             * linha, sem texto de selo. */
            if (pickOpts[opt].vitrine)
                drawAuraVermelha(6.0f, y1 - 1.0f, 300.0f, 13.0f);
            if (pickOptIsCurrent(opt)) {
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
            "Pokemon (grade e variacoes 3+3)",
            "Enciclopedia / Ajuda"
        };
        for (i = 0; i < 3; i++) {
            snprintf(buf, sizeof(buf), "%s %s", (i == menuSel) ? ">" : " ", items[i]);
            truncLine(buf, buf, 46);
            drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_CURTA), buf,
                         (i == menuSel) ? COL_GREEN : COL_WHITE);
        }
        snprintf(buf, sizeof(buf), "%s Musica: %s", (menuSel == 3) ? ">" : " ",
                 audio_is_muted() ? "desligada" : "ligada");
        truncLine(buf, buf, 46);
        drawTextLine(8.0f, (float)(TCH_Y0 + 3 * TCH_H_CURTA), buf,
                     (menuSel == 3) ? COL_GREEN : COL_WHITE);
        return (float)(TCH_Y0 + 4 * TCH_H_CURTA + 4);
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
        /* Grade de toque 6x5 + barrinha lateral + botoes. */
        static const char* botoes[4] = {"Buscar", "Jogo", "Formas", "Ajuda"};
        int base = gradePaginaAtual() * GRID_PER_PAGE;
        C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 24.0f,
                          C2D_Color32(0x0D, 0x08, 0x1F, 0xF5));
        C2D_DrawRectSolid(0.0f, 24.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
        drawTextEscala(8.0f, 3.0f, "Escolha um Pokemon", 0.55f, COL_WHITE);
        snprintf(buf, sizeof(buf), "Pagina %d/%d - %d",
                 gradePaginaAtual() + 1, gradeTotalPaginas(), listIdxCount);
        drawTextEscala(312.0f - larguraTexto(buf, 0.45f), 5.0f, buf, 0.45f, COL_GRAY);
        for (i = 0; i < GRID_PER_PAGE; i++) {
            float x, y;
            retCelula(i, &x, &y);
            drawPainel(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_PANEL2, COL_LINE);
        }
        for (i = 0; i < GRID_PER_PAGE; i++) {
            int pos = base + i;
            float x, y, cx, cy;
            if (pos >= listIdxCount) break;
            retCelula(i, &x, &y);
            cx = x + GRADE_CELL_W / 2.0f;
            cy = y + GRADE_CELL_H / 2.0f - 2.0f;
            drawSpriteCentrado(spriteDaGrade(pos), cx, cy, GRADE_SPRITE_TAM);
            C2D_DrawRectSolid(x + 2.0f, y + GRADE_CELL_H - 12.0f, 0.65f,
                              31.0f, 10.0f, C2D_Color32(0x07, 0x05, 0x12, 0xC8));
            snprintf(buf, sizeof(buf), "%03d", listEntryDex(pos));
            drawTextCentro(x + 17.5f, y + GRADE_CELL_H - 11.0f, buf, 0.36f, COL_GRAY);
            if (!entradaInjetavel(pos))
                drawAuraVermelha(x, y, GRADE_CELL_W, GRADE_CELL_H);
            if (pos == listSel) {
                drawRectOutline(x - 2.0f, y - 2.0f, GRADE_CELL_W + 4.0f,
                                GRADE_CELL_H + 4.0f, 3.0f, COL_CYAN);
                drawRectOutline(x, y, GRADE_CELL_W, GRADE_CELL_H, 1.0f, COL_YELLOW);
            }
        }
        /* Barrinha lateral tocavel/arrastavel. */
        drawPainel(BARRA_X, BARRA_Y, BARRA_W, BARRA_H, COL_PANEL, COL_LINE);
        {
            int paginas = gradeTotalPaginas();
            float cursorH, cursorY;
            if (paginas <= 1 || listIdxCount <= 0) {
                cursorH = BARRA_H - 4.0f;
                cursorY = BARRA_Y + 2.0f;
            } else {
                cursorH = BARRA_H * (float)GRID_PER_PAGE / (float)listIdxCount;
                if (cursorH < 20.0f) cursorH = 20.0f;
                if (cursorH > BARRA_H - 4.0f) cursorH = BARRA_H - 4.0f;
                cursorY = BARRA_Y + (BARRA_H - cursorH) *
                          (float)gradePaginaAtual() / (float)(paginas - 1);
            }
            C2D_DrawRectSolid(BARRA_X + 2.0f, cursorY, 0.5f,
                              BARRA_W - 4.0f, cursorH,
                              paginas <= 1 ? COL_LINE : COL_PURPLE);
            drawRectOutline(BARRA_X + 2.0f, cursorY, BARRA_W - 4.0f,
                            cursorH, 1.0f, COL_CYAN);
        }
        for (i = 0; i < 4; i++) {
            float x, y2, w, h;
            retBotaoGrade(i, &x, &y2, &w, &h);
            drawBotaoGrade(x, y2, w, h, botoes[i],
                           (i == 2 && listFormas) ? 1 : 0);
        }
        return 240.0f;
    }
    case SCR_BUILD: {
        /* 6 cards (3 competitivo em cima, 3 historia embaixo) +
         * botoes Editar/Clonar/Voltar. */
        int gen = (varJogo >= 0 && builds_db_ok())
            ? builds_db_jogo_geracao(varJogo) : ctxGen();
        C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 24.0f,
                          C2D_Color32(0x0D, 0x08, 0x1F, 0xF5));
        C2D_DrawRectSolid(0.0f, 24.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
        drawTextEscala(8.0f, 3.0f, "Variacoes prontas", 0.55f, COL_WHITE);
        if (varJogo >= 0) {
            snprintf(buf, sizeof(buf), "%s", builds_db_jogo_nome(varJogo));
            drawTextEscala(312.0f - larguraTexto(buf, 0.42f), 5.0f, buf,
                           0.42f, COL_GRAY);
        }
        for (i = 0; i < varCount && i < 6; i++) {
            const BuildPokemon* cb = (editDirty && i == varSel)
                ? &editBuild : &varBuilds[i];
            float x = 5.0f + (float)(i % 3) * 104.0f;
            float y2 = 28.0f + (float)(i / 3) * 86.0f;
            float cy = y2 + 3.0f;
            int m;
            drawPainel(x, y2, 100.0f, 82.0f,
                       i == varSel ? COL_PANEL2 : COL_PANEL,
                       i == varSel ? COL_CYAN : COL_LINE);
            snprintf(buf, sizeof(buf), "%s %d",
                     varCount == 6 ? (i < 3 ? "Competitivo" : "Historia")
                                   : varInfos[i].papel,
                     (i % 3) + 1);
            drawTextFitEsq(x + 5.0f, cy, buf, 90.0f, 0.40f,
                           i < 3 ? COL_CYAN : COL_GREEN);
            cy += 13.0f;
            snprintf(buf, sizeof(buf), "%s (%s)", varInfos[i].papel,
                     varInfos[i].origem);
            drawTextFitEsq(x + 5.0f, cy, buf, 90.0f, 0.36f, COL_VIOLET);
            cy += 12.0f;
            if (gen >= 3) {
                snprintf(buf, sizeof(buf), "%s / %s",
                         nature_get_name(cb->nature),
                         full_ability_name(cb->ability));
                drawTextFitEsq(x + 5.0f, cy, buf, 90.0f, 0.34f, COL_GRAY);
                cy += 12.0f;
            }
            for (m = 0; m < 4; m++) {
                if (cb->moves[m] == 0) continue;
                if (cy > y2 + 72.0f) break;
                drawTextFitEsq(x + 5.0f, cy, full_move_name(cb->moves[m]),
                               90.0f, 0.38f, COL_WHITE);
                cy += 10.0f;
            }
            if (!varInjetavel) drawAuraVermelha(x, y2, 100.0f, 82.0f);
            if (i == varSel)
                drawRectOutline(x - 2.0f, y2 - 2.0f, 104.0f, 86.0f, 2.0f,
                                COL_YELLOW);
        }
        if (varCount == 0)
            drawTextCentro(160.0f, 90.0f, "Sem variacao para mostrar.",
                           0.5f, COL_RED);
        drawBotaoGrade(5.0f, 200.0f, 100.0f, 32.0f, "Editar (A)",
                       varInjetavel && curBuf && curGame);
        drawBotaoGrade(110.0f, 200.0f, 100.0f, 32.0f, "Clonar (X)",
                       varInjetavel);
        drawBotaoGrade(215.0f, 200.0f, 100.0f, 32.0f, "Voltar (B)", 0);
        return 240.0f;
    }
    case SCR_CONTEXTO: {
        if (contextoJogos) {
            int start = jogoSel - 5, shown = 0;
            if (start < 0) start = 0;
            if (start > 16 - 10) start = 16 - 10;
            for (i = start; i < 16 && shown < 10; i++, shown++) {
                snprintf(buf, sizeof(buf), "%s %s (Gen %d)",
                         i == jogoSel ? ">" : " ", builds_db_jogo_nome(i),
                         builds_db_jogo_geracao(i));
                truncLine(buf, buf, 46);
                drawTextLine(8.0f, (float)(TCH_Y0 + shown * TCH_H_LISTA), buf,
                             i == jogoSel ? COL_GREEN : COL_WHITE);
            }
        } else {
            const char* rotulos[5] = {"Jogo do contexto", "Mostrar",
                                      "Grade", "Enciclopedia / Ajuda",
                                      "Voltar"};
            for (i = 0; i < 5; i++) {
                snprintf(buf, sizeof(buf), "%s %s",
                         i == contextoSel ? ">" : " ", rotulos[i]);
                drawTextLine(8.0f, (float)(TCH_Y0 + i * TCH_H_CURTA), buf,
                             i == contextoSel ? COL_GREEN : COL_WHITE);
            }
        }
        y = (float)TCH_BOTOES_Y(10, TCH_H_LISTA);
        drawTouchButton(8.0f, y, 64.0f, (float)TCH_H_BOTAO, "Voltar", COL_WHITE);
        return y + (float)TCH_H_BOTAO + 4.0f;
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
            cor = (i == pickSel) ? COL_GREEN : COL_WHITE;
            drawTextLine(8.0f, y1, buf, cor);
            if (pickOpts[opt].vitrine)
                drawAuraVermelha(6.0f, y1 - 1.0f, 300.0f, 13.0f);
            if (pickOptIsCurrent(opt)) {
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
    } else if (screen == SCR_LIST || screen == SCR_BUILD) {
        /* Grade e pagina ocupam a tela de baixo inteira; a ajuda e
         * a mensagem vivem no rodape da tela de cima. */
        drawBottomTouch();
        return;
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
    case SCR_BUILD:
        break; /* ajuda no rodape da tela de cima */
    case SCR_CONTEXTO:
        drawTextLine(8.0f, y, "Cima/Baixo: escolher   A: confirmar", COL_WHITE); y += (float)BOT_STEP;
        drawTextLine(8.0f, y, "B: voltar", COL_WHITE); y += (float)BOT_STEP;
        break;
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
            drawTextLine(8.0f, y, "Contorno vermelho: nao pode escolher.", COL_YELLOW);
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
    if (needConfirm) {
        drawTextLine(8.0f, y,
                     confirmKind == CONF_SAIR
                         ? "Aperte START DE NOVO pra sair!"
                         : "Aperte A DE NOVO pra confirmar!",
                     COL_YELLOW);
        y += (float)BOT_STEP;
    }
    escrever_quebrado(msg, 8.0f, y, 48, msgColor, (float)BOT_STEP);
}

static void drawUI(void) {
    u16 dex = spriteDexAtual();
    ensureSprite(dex, spriteFormaAtual());
    if (screen == SCR_LIST) carregarPaginaGrade();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topTarget, COL_BG);
    C2D_TargetClear(botTarget, COL_BG);
    C2D_SceneBegin(topTarget);
    drawTop();
    if (ajudaSelect && (screen == SCR_LIST || screen == SCR_BUILD)) {
        /* SELECT segurado: ajuda da tela (igual a Pokedex). */
        drawPainel(40.0f, 40.0f, 320.0f, 150.0f,
                   C2D_Color32(0x07, 0x05, 0x12, 0xF5), COL_PURPLE);
        drawTextEscala(56.0f, 52.0f, "Ajuda", 0.6f, COL_WHITE);
        if (screen == SCR_LIST) {
            drawTextEscala(56.0f, 84.0f, "D-pad/Circle Pad: mover na grade", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 104.0f, "A: pagina   L/R: rolar a grade", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 124.0f, "X: especies/formas   Y: buscar", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 144.0f, "START: menu do contexto   B: voltar", 0.48f, COL_WHITE);
        } else {
            drawTextEscala(56.0f, 84.0f, "D-pad/L/R: variacao focada", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 104.0f, "A: editar a variacao", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 124.0f, "X: clonar (2x confirma)", 0.48f, COL_WHITE);
            drawTextEscala(56.0f, 144.0f, "START: menu do contexto   B: grade", 0.48f, COL_WHITE);
        }
        drawTextEscala(56.0f, 166.0f, "Contorno vermelho: nao injeta aqui.",
                       0.46f, COL_RED);
    }
    C2D_SceneBegin(botTarget);
    drawBottom();
    C3D_FrameEnd(0);
}

/* ---------- LOGO TEAM DARKNESS METAL (abertura) ---------- */
/* Primeira tela do app (2026-12-29, igual aos outros projetos):
 * logo aprovada em tela cheia na tela de cima por ~144 quadros
 * (2,4 s), com fade de entrada/saida; botao/toque nao pula
 * (os primeiros quadros ignoram o botao que abriu o app). A
 * botao/toque e consumido aqui (hidScanInput proprio), entao
 * nao vaza para a UI. Este app nao tem gfx/tex3ds: a logo vai
 * em romfs:/logo_team.png (400x240) e carrega pelo loader
 * existente (sprite_carregar_caminho -> tentar_carregar/
 * lodepng). Se nao carregar, retorna 1 na hora e o app abre
 * normal: falha da logo nunca impede o uso (nem toca em save).
 * Retorna 0 so se o HOME fechou o app durante a logo
 * (aptMainLoop falso): quem chama vai direto para a limpeza de
 * saida, sem iniciar audio/scanSaves/UI (audio_exit e
 * builds_db_fechar sao guardados, entao a limpeza e segura).
 * A textura e liberada aqui mesmo, apos C3D_FrameSync (o ultimo
 * frame pode estar na fila; apagar textura em uso crasha —
 * mesmo defeito da saida, 2026-12-22). */
static int mostrarLogoTeam(void) {
    Sprite logo;
    int quadro, continuar = 1;
    /* Etapa 1 da intro da desenvolvedora (2026-12-30): texto
     * "Team Darkness Metal Apresenta" por 90 quadros (1,5 s),
     * fade de entrada/saida, fundo preto (sem branco), ANTES
     * da logo com o riff (etapa 2, logo abaixo). NAO pulavel:
     * botao/toque e consumido e ignorado (nao vaza pra UI);
     * so o HOME do sistema fecha: aptMainLoop falso devolve o
     * retorno de saida e o main vai pra limpeza, sem UI/BGM. */
    if (topTarget != NULL && botTarget != NULL) {
        int qa;
        for (qa = 0; qa < LOGO_APRESENTA_QUADROS; qa++) {
            int alfa;
            if (!aptMainLoop()) return 0; /* HOME */
            hidScanInput();
            (void)hidKeysDown(); /* consome: nao pula */
            alfa = logo_apresenta_alfa(qa);
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topTarget);
            drawTextCentroFit(200.0f, 96.0f, "Team Darkness Metal", 380.0f, 0.70f, COL_WHITE);
            drawTextCentro(200.0f, 132.0f, "Apresenta", 0.52f, COL_PURPLE);
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
            C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(botTarget);
            C3D_FrameEnd(0);
        }
    }
    if (!sprite_carregar_caminho("romfs:/logo_team.png", &logo) ||
        !logo.ok || logo.img.subtex == NULL ||
        logo.img.subtex->width <= 0.0f ||
        logo.img.subtex->height <= 0.0f) {
        sprite_liberar(&logo);
        return 1;
    }
    logo_som_tocar(); /* riff junto da logo, antes da UI/BGM */
    for (quadro = 0; quadro < LOGO_TEAM_QUADROS; quadro++) {
        int alfa = 0;
        if (!aptMainLoop()) { continuar = 0; break; } /* HOME */
        hidScanInput();
        (void)hidKeysDown(); /* nao pulavel: consome o botao */
        alfa = logo_efeito_alfa(quadro); /* fade-in/out suave */
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topTarget);
        {
            float escala = logo_efeito_escala(quadro);
            int brilho = logo_efeito_brilho(quadro);
            C2D_DrawImageAt(logo.img, (400.0f - 400.0f * escala) / 2.0f,
                            (240.0f - 240.0f * escala) / 2.0f, 0.1f, NULL,
                            400.0f * escala / logo.img.subtex->width,
                            240.0f * escala / logo.img.subtex->height);
            if (brilho > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 400.0f, 240.0f,
                                  C2D_Color32(255, 255, 255, (u8)brilho));
        }
        if (alfa > 0)
            C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 400.0f, 240.0f,
                              C2D_Color32(0, 0, 0, (u8)alfa));
        C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(botTarget);
        drawTextCentro(160.0f, 104.0f,
                       "Pokemon Save Editor V" APP_VERSAO,
                       0.55f, COL_WHITE);
        if (alfa > 0)
            C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 320.0f, 240.0f,
                              C2D_Color32(0, 0, 0, (u8)alfa));
        C3D_FrameEnd(0);
    }
    logo_som_parar(); /* HOME/fim corta o riff antes da BGM */
    C3D_FrameSync();
    sprite_liberar(&logo);
    return continuar;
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
        row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 4);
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
        int i;
        /* Barrinha lateral: toque rola para a pagina proporcional. */
        if (touchDentro(px, py, (int)BARRA_X, (int)BARRA_Y,
                        (int)BARRA_W + 4, (int)BARRA_H)) {
            int paginas = gradeTotalPaginas();
            if (paginas > 1) {
                int pagina = (int)(((float)(py - (int)BARRA_Y) / BARRA_H) *
                                   (float)paginas);
                gradeIrParaPagina(pagina);
            }
            cancelConfirm(); *acted = 1;
            return 0;
        }
        for (i = 0; i < GRID_PER_PAGE; i++) {
            float x, y;
            int pos = gradePaginaAtual() * GRID_PER_PAGE + i;
            if (pos >= listIdxCount) break;
            retCelula(i, &x, &y);
            if (touchDentro(px, py, (int)x - 2, (int)y - 2,
                            (int)GRADE_CELL_W + 4, (int)GRADE_CELL_H + 4)) {
                if (pos != listSel) {
                    listSel = pos; cancelConfirm(); *acted = 1;
                    return 0;
                }
                return KEY_A; /* 2o toque abre a pagina */
            }
        }
        for (i = 0; i < 4; i++) {
            float x, y, w, h;
            retBotaoGrade(i, &x, &y, &w, &h);
            if (!touchDentro(px, py, (int)x, (int)y, (int)w, (int)h))
                continue;
            if (i == 0) return KEY_Y;        /* Buscar */
            if (i == 1) {                    /* Jogo: menu do contexto */
                contextoRetorno = SCR_LIST;
                contextoJogos = (curBuf && curGame) ? 0 : 1;
                jogoSel = ctxJogo() >= 0 ? ctxJogo() : ctxJogoBrowse;
                contextoSel = 0;
                screen = SCR_CONTEXTO;
                cancelConfirm(); *acted = 1;
                return 0;
            }
            if (i == 2) return KEY_X;        /* Formas */
            /* Ajuda: enciclopedia */
            ajudaSel = 0;
            screen = SCR_AJUDA;
            cancelConfirm(); *acted = 1;
            return 0;
        }
        return 0;
    }
    case SCR_BUILD: {
        int i;
        for (i = 0; i < varCount && i < 6; i++) {
            int x = 5 + (i % 3) * 104;
            int y = 28 + (i / 3) * 86;
            if (touchDentro(px, py, x - 2, y - 2, 104, 86)) {
                if (i != varSel) {
                    varSel = i; editDirty = 0;
                    cancelConfirm(); *acted = 1;
                    return 0;
                }
                return KEY_A; /* 2o toque edita a variacao */
            }
        }
        if (touchDentro(px, py, 5, 200, 100, 32)) return KEY_A;   /* Editar */
        if (touchDentro(px, py, 110, 200, 100, 32)) return KEY_X; /* Clonar */
        if (touchDentro(px, py, 215, 200, 100, 32)) return KEY_B; /* Voltar */
        return 0;
    }
    case SCR_CONTEXTO: {
        if (contextoJogos) {
            int start = jogoSel - 5, shown;
            if (start < 0) start = 0;
            if (start > 16 - 10) start = 16 - 10;
            row = touchLinha(py, TCH_Y0, TCH_H_LISTA, 10);
            if (row >= 0) {
                shown = start + row;
                if (shown >= 16) return 0;
                if (shown != jogoSel) {
                    jogoSel = shown; cancelConfirm(); *acted = 1;
                    return 0;
                }
                return KEY_A;
            }
        } else {
            row = touchLinha(py, TCH_Y0, TCH_H_CURTA, 5);
            if (row >= 0) {
                if (row != contextoSel) {
                    contextoSel = row; cancelConfirm(); *acted = 1;
                    return 0;
                }
                return KEY_A;
            }
        }
        if (touchDentro(px, py, 8, TCH_BOTOES_Y(10, TCH_H_LISTA), 64, 20))
            return KEY_B;
        return 0;
    }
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
    /* Logo Team Darkness Metal logo apos o romfs, antes da base
     * 3+3, do audio, do scanSaves e da UI. Se o HOME fechar
     * durante a logo, vai direto para a limpeza (audio/base nem
     * iniciaram; os exits guardados nao fazem nada). */
    if (!mostrarLogoTeam()) goto saida;
    /* Base 3+3 embutida: valida magic/CRC e guarda so as tabelas
     * (~2,3 KB). Se faltar, a grade usa os builds antigos. */
    builds_db_abrir();
    rebuildListIndex();
    /* Musica de fundo (PKSM 6.x, Mewmore): inicia o NDSP e a thread
     * de audio. Nunca trava a abertura nem o save: se falhar, o app
     * continua normal, sem musica. */
    audio_init();
    scanSaves();
    if (!romfsOk) setMsg("AVISO: romfs nao montado! Clone e nivel 100 vao falhar.", COL_RED);
    else if (!builds_db_ok()) setMsg("Base 3+3 nao carregou. Usando builds antigos.", COL_YELLOW);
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
        /* Arrastar a barrinha lateral rola a grade junto do dedo. */
        if (screen == SCR_LIST && (hidKeysHeld() & KEY_TOUCH) != 0) {
            touchPosition touch;
            hidTouchRead(&touch);
            if (touch.px >= (int)BARRA_X - 4 &&
                touch.px < (int)BARRA_X + (int)BARRA_W + 4 &&
                touch.py >= (int)BARRA_Y &&
                touch.py < (int)BARRA_Y + (int)BARRA_H &&
                gradeTotalPaginas() > 1) {
                int antes = listSel;
                gradeIrParaPagina((int)(((float)(touch.py - (int)BARRA_Y) /
                                         BARRA_H) *
                                        (float)gradeTotalPaginas()));
                if (listSel != antes) { cancelConfirm(); acted = 1; }
            }
        }
        /* Circle Pad equivale ao D-pad (igual a Pokedex). */
        if ((kDown & KEY_CPAD_UP) != 0) kDown |= KEY_DUP;
        if ((kDown & KEY_CPAD_DOWN) != 0) kDown |= KEY_DDOWN;
        if ((kDown & KEY_CPAD_LEFT) != 0) kDown |= KEY_DLEFT;
        if ((kDown & KEY_CPAD_RIGHT) != 0) kDown |= KEY_DRIGHT;
        /* Repeticao ao segurar na grade/pagina/contexto: atraso
         * inicial de 18 frames, depois a cada 6. */
        {
            static u32 heldAntes = 0;
            static int heldFrames = 0;
            u32 dirs = hidKeysHeld() &
                (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT |
                 KEY_CPAD_UP | KEY_CPAD_DOWN | KEY_CPAD_LEFT | KEY_CPAD_RIGHT);
            if (dirs != 0 && dirs == heldAntes) {
                heldFrames++;
                if (heldFrames > 18 && (heldFrames % 6) == 0 &&
                    (screen == SCR_LIST || screen == SCR_BUILD ||
                     screen == SCR_CONTEXTO)) {
                    if ((dirs & (KEY_DUP | KEY_CPAD_UP)) != 0) kDown |= KEY_DUP;
                    if ((dirs & (KEY_DDOWN | KEY_CPAD_DOWN)) != 0) kDown |= KEY_DDOWN;
                    if ((dirs & (KEY_DLEFT | KEY_CPAD_LEFT)) != 0) kDown |= KEY_DLEFT;
                    if ((dirs & (KEY_DRIGHT | KEY_CPAD_RIGHT)) != 0) kDown |= KEY_DRIGHT;
                }
            } else {
                heldAntes = dirs;
                heldFrames = 0;
            }
        }
        /* SELECT segurado mostra a ajuda da grade/pagina. */
        {
            int ajudaAgora = ((hidKeysHeld() & KEY_SELECT) != 0) &&
                (screen == SCR_LIST || screen == SCR_BUILD);
            if (ajudaAgora != ajudaSelect) { ajudaSelect = ajudaAgora; acted = 1; }
        }
        /* Modal de busca por letra ativo na lista ou no seletor:
         * consome as teclas antes do tratamento normal da tela. */
        int inLetter = letterMode && (screen == SCR_LIST || screen == SCR_PICK);

        /* START: na grade/pagina abre o menu do contexto (igual a
         * Pokedex); no contexto volta; nas outras telas pede
         * confirmacao e so sai no segundo START (padrao B/B dos
         * irmaos — sair de uma vez crashava no Homebrew Launcher
         * em 2026-12-15 e ainda era facil apertar sem querer). */
        if ((kDown & KEY_START) != 0) {
            if (screen == SCR_LIST || screen == SCR_BUILD) {
                contextoRetorno = screen;
                contextoJogos = 0;
                contextoSel = 0;
                screen = SCR_CONTEXTO;
                cancelConfirm(); acted = 1;
                kDown &= ~(u32)KEY_START;
            } else if (screen == SCR_CONTEXTO) {
                screen = contextoRetorno;
                contextoJogos = 0;
                cancelConfirm(); acted = 1;
                kDown &= ~(u32)KEY_START;
            } else if (needConfirm && confirmKind == CONF_SAIR) {
                break;
            } else {
                needConfirm = 1; confirmKind = CONF_SAIR;
                setMsg("START de novo pra sair do Editor.", COL_YELLOW);
                acted = 1;
                kDown &= ~(u32)KEY_START;
            }
        }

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
            case SCR_MENU: menuSel = (menuSel + 3) % 4; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + saveCount - 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 5) % 6; break;
            case SCR_LIST:
                if (listIdxCount > 0) {
                    listSel -= GRID_COLS;
                    if (listSel < 0) listSel = 0;
                }
                break;
            case SCR_BUILD:
                if (varCount > 0) {
                    int novo = varSel - 3;
                    if (novo < 0) novo = varSel;
                    if (novo != varSel) { varSel = novo; editDirty = 0; }
                }
                break;
            case SCR_CONTEXTO:
                if (contextoJogos) { if (jogoSel > 0) jogoSel--; }
                else contextoSel = (contextoSel + 4) % 5;
                break;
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
            case SCR_MENU: menuSel = (menuSel + 1) % 4; break;
            case SCR_SAVES: if (saveCount > 0) saveSel = (saveSel + 1) % saveCount; break;
            case SCR_PARTY: partySel = (partySel + 1) % 6; break;
            case SCR_LIST:
                if (listIdxCount > 0) {
                    listSel += GRID_COLS;
                    if (listSel >= listIdxCount) listSel = listIdxCount - 1;
                }
                break;
            case SCR_BUILD:
                if (varCount > 0) {
                    int novo = varSel + 3;
                    if (novo >= varCount) novo = varSel;
                    if (novo != varSel) { varSel = novo; editDirty = 0; }
                }
                break;
            case SCR_CONTEXTO:
                if (contextoJogos) { if (jogoSel < 15) jogoSel++; }
                else contextoSel = (contextoSel + 1) % 5;
                break;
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

        /* Esquerda/Direita: celula vizinha na grade, variacao
         * vizinha na pagina. L/R: rola a grade de pagina; na
         * pagina troca a variacao focada (igual a Pokedex). */
        if ((kDown & KEY_DLEFT) != 0) {
            if (screen == SCR_LIST && listIdxCount > 0) {
                if (listSel > 0) listSel--;
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_BUILD && varCount > 0) {
                if (varSel > 0) { varSel--; editDirty = 0; }
                cancelConfirm(); acted = 1;
            }
        }
        if ((kDown & KEY_DRIGHT) != 0) {
            if (screen == SCR_LIST && listIdxCount > 0) {
                if (listSel < listIdxCount - 1) listSel++;
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_BUILD && varCount > 0) {
                if (varSel < varCount - 1) { varSel++; editDirty = 0; }
                cancelConfirm(); acted = 1;
            }
        }
        if ((kDown & KEY_L) != 0) {
            if (screen == SCR_LIST) { rolarGrade(-1); cancelConfirm(); acted = 1; }
            else if (screen == SCR_BUILD && varCount > 0) {
                varSel = (varSel + varCount - 1) % varCount;
                editDirty = 0; cancelConfirm(); acted = 1;
            }
        }
        if ((kDown & KEY_R) != 0) {
            if (screen == SCR_LIST) { rolarGrade(1); cancelConfirm(); acted = 1; }
            else if (screen == SCR_BUILD && varCount > 0) {
                varSel = (varSel + 1) % varCount;
                editDirty = 0; cancelConfirm(); acted = 1;
            }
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
                /* X = clonar a variacao focada (2x confirma). A
                 * trava final continua em doClone(). */
                if (!varInjetavel || varCount == 0) {
                    setMsg("Nao da pra injetar neste jogo.", COL_RED);
                    cancelConfirm();
                } else if (!needConfirm || confirmKind != CONF_CLONE) {
                    needConfirm = 1; confirmKind = CONF_CLONE;
                    setMsg("X de novo p/ CLONAR este Pokemon!", COL_YELLOW);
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
            } else if (screen == SCR_LIST) {
                /* X troca especies/formas (igual ao X da Pokedex). */
                listFormas = listFormas ? 0 : 1;
                listSel = 0;
                rebuildListIndex();
                setMsg(listFormas ? "Grade: FORMAS." : "Grade: ESPECIES.", COL_CYAN);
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
            }
            /* Na grade/pagina, SELECT segurado mostra a ajuda
             * (tratado no inicio do loop). */
        }

        if ((kDown & KEY_A) != 0) {
            switch (screen) {
            case SCR_MENU:
                cancelConfirm();
                if (menuSel == 0) { screen = SCR_SAVES; }
                else if (menuSel == 1) {
                    listFormas = 0; listSearch = 0;
                    rebuildListIndex(); editDirty = 0; screen = SCR_LIST;
                }
                else if (menuSel == 2) { ajudaSel = 0; screen = SCR_AJUDA; }
                else if (menuSel == 3) {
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
                    if (r == 0) {
                        listSoDoJogo = 1; /* grade so com os do jogo do save */
                        rebuildListIndex();
                        screen = SCR_PARTY; partySel = 0; setMsg("Save carregado.", COL_GREEN);
                    }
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
                varSel = 0;
                carregarVariacoes();
                screen = SCR_BUILD;
                acted = 1;
                break;
            case SCR_BUILD: {
                /* A = editar a variacao focada (so opcoes legais no
                 * jogo carregado; sem save nao da, as opcoes
                 * dependem do jogo). */
                cancelConfirm();
                if (!varInjetavel || varCount == 0) {
                    setMsg("Nao da pra injetar neste jogo.", COL_RED);
                } else if (!curBuf || !curGame) {
                    setMsg("Carregue um save primeiro p/ editar.", COL_RED);
                } else if (build_e_vitrine(effectiveBuild(), jogo_atual_gen())) {
                    setMsg("Nao da pra injetar neste jogo.", COL_RED);
                } else {
                    if (!editDirty) editBuild = varBuilds[varSel];
                    editSel = 0;
                    screen = SCR_EDIT;
                    setMsg("Edite a variacao. A escolhe, Y restaura.", COL_CYAN);
                }
                acted = 1;
                break;
            }
            case SCR_CONTEXTO:
                cancelConfirm();
                if (contextoJogos) {
                    if (curBuf && curGame) {
                        setMsg("Com save, o jogo e o do save.", COL_YELLOW);
                    } else {
                        ctxJogoBrowse = jogoSel;
                        listSoDoJogo = 1; /* grade abre so com os deste jogo */
                        contextoJogos = 0;
                        listSel = 0;
                        rebuildListIndex();
                        if (contextoRetorno == SCR_BUILD) carregarVariacoes();
                        snprintf(tmpMsg, sizeof(tmpMsg), "Navegando: %s",
                                 builds_db_jogo_nome(ctxJogoBrowse));
                        setMsg(tmpMsg, COL_CYAN);
                        screen = contextoRetorno;
                    }
                } else if (contextoSel == 0) {
                    if (curBuf && curGame)
                        setMsg("Com save, o jogo e o do save.", COL_YELLOW);
                    else {
                        contextoJogos = 1;
                        jogoSel = ctxJogoBrowse;
                    }
                } else if (contextoSel == 1) {
                    listSoDoJogo = listSoDoJogo ? 0 : 1;
                    listSel = 0;
                    rebuildListIndex();
                    setMsg(listSoDoJogo ? "So os deste jogo." : "Mostrando todos.",
                           COL_CYAN);
                } else if (contextoSel == 2) {
                    listFormas = listFormas ? 0 : 1;
                    listSel = 0;
                    rebuildListIndex();
                    if (contextoRetorno == SCR_BUILD) {
                        varSel = 0; editDirty = 0; carregarVariacoes();
                    }
                    setMsg(listFormas ? "Grade: FORMAS." : "Grade: ESPECIES.",
                           COL_CYAN);
                } else if (contextoSel == 3) {
                    ajudaSel = 0;
                    screen = SCR_AJUDA;
                } else {
                    screen = contextoRetorno;
                }
                acted = 1;
                break;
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
                        setMsg("Nao pode escolher neste jogo.", COL_RED);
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
            case SCR_CONTEXTO:
                if (contextoJogos) contextoJogos = 0;
                else screen = contextoRetorno;
                break;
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
            } else if (screen == SCR_BUILD) {
                screen = SCR_LIST;
                letterMode = 1;
                pickLetter = listSearch ? listSearch : 'A';
                cancelConfirm(); acted = 1;
            } else if (screen == SCR_EDIT) {
                if (varCount > 0) editBuild = varBuilds[varSel];
                editDirty = 0;
                setMsg("Variacao original restaurada.", COL_GREEN);
                cancelConfirm(); acted = 1;
            }
        }

        /* Se veio da lista de builds e escolheu o save no SCR_SAVES,
         * o A do SCR_SAVES ja carregou o save; aqui desviamos para o
         * destino do clone em vez do time. */
        if (clonePending && screen == SCR_PARTY) {
            /* O contexto trocou para o jogo do save: recarrega as
             * variacoes e revalida antes de liberar a escrita. Se
             * a especie nao injeta neste save, volta para a pagina
             * com contorno vermelho e nada e escrito. */
            clonePending = 0;
            editDirty = 0;
            rebuildListIndex();
            carregarVariacoes();
            if (!varInjetavel) {
                screen = SCR_BUILD;
                setMsg("Nao da pra injetar neste save.", COL_RED);
            } else {
                cloneDestSel = 0;
                screen = SCR_CLONE_DEST;
                setMsg("Save escolhido. Para onde clonar?", COL_YELLOW);
            }
            acted = 1;
        }

        } /* fim do else (nao e o modal de letra) */

        if (acted || needRedraw) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
        svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM: sem desenhar, o vblank retorna na hora e o laco (prioridade 16) sufocava a musica */
    }

saida:
    /* Saida (crash ao sair reportado de novo em 2026-12-22, apos
     * a correcao de 2026-12-15): sincronizar a GPU ANTES de
     * apagar qualquer textura/target — o ultimo frame pode
     * ainda estar na fila do citro3d quando o START confirma a
     * saida ou o aptMainLoop() volta falso (fechar pelo HOME),
     * e apagar textura em uso crasha. Depois: sessao do core
     * fechada antes do free (freeCurSave), sprites/textBuf
     * apagados com o citro2d ainda vivo, NDSP desligado, base
     * fechada e romfs desmontado (so se montou) ANTES do
     * C2D_Fini; targets apagados entre C2D_Fini e C3D_Fini.
     * Vale tambem para o HOME durante a logo (goto acima):
     * freeCurSave/sprites vazios sem efeito, audio/base nao
     * iniciados nao fazem nada, romfs so desmonta se montou. */
    C3D_FrameSync();
    freeCurSave();
    sprite_liberar(&curSprite);
    {
        int i;
        for (i = 0; i < GRID_PER_PAGE; i++) sprite_liberar(&gradeSprites[i]);
    }
    if (textBuf != NULL) { C2D_TextBufDelete(textBuf); textBuf = NULL; }
    audio_exit();
    builds_db_fechar();
    if (romfsOk) romfsExit();
    C2D_Fini();
    if (topTarget != NULL) { C3D_RenderTargetDelete(topTarget); topTarget = NULL; }
    if (botTarget != NULL) { C3D_RenderTargetDelete(botTarget); botTarget = NULL; }
    C3D_Fini();
    gfxExit();
    return 0;
}

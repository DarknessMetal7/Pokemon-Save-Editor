/* Pokemon Save Editor V2 — Sprites EMBUTIDOS no romfs (sob demanda)
 * por DarknessMetal7.
 *
 * Os sprites dos 1.025 Pokémon vão EMBUTIDOS no .cia/.3dsx, em
 * romfs:/sprites/%04d.png (96x96, fonte PokeAPI/sprites — ver
 * `tools/download_sprites.py`), e o app carrega do romfs só o
 * sprite do Pokémon exibido/selecionado (no máximo 1 textura viva
 * por vez — o cache abaixo guarda só o sprite atual) e libera ao
 * trocar. Sem nenhuma configuração do usuário, tudo funciona.
 *
 * ORDEM DE BUSCA (sprite_carregar): (1) o cartão SD, em
 * sdmc:/3ds/PokemonSaveEditor/sprites/%04d.png, se o arquivo
 * existir — é uma sobrescrita OPCIONAL, para sprites
 * personalizados; (2) senão o romfs embutido. Sem o arquivo em
 * nenhum dos dois lugares, o app desenha um placeholder (bola +
 * "?") e continua com todas as informações em texto. O app
 * funciona 100% offline.
 *
 * POR QUE SÓ 1 TEXTURA VIVA: os sprites dos 1.025 Pokémon não
 * cabem na VRAM do 3DS (só 6 MB), então o app nunca carrega o
 * pacote inteiro — só o sprite atual. O pacote embutido pesa
 * ~1,1 MB no romfs (PNGs 96x96), então o .cia/.3dsx cresce só
 * ~1,1 MB (o artefato atual tem ~7,8 MB com o MP3 de 3 MB).
 *
 * DE ONDE VÊM OS SPRITES: o PKSM original NÃO usa PNGs soltos — ele
 * usa uma única folha de sprites tex3ds (`pkm_spritesheet.t3x`,
 * 354 KB), baixada para `sdmc:/3ds/PKSM/assets/` do repositório
 * piepie62/PKResources (commit 0ae3c9850fb338ad03cce656b55b7fcd63d5993e,
 * com hash SHA-256 conferido em `3ds/source/AssetStore.cpp` do PKSM)
 * e carregada com `C2D_SpriteSheetLoad`. Uma folha .t3x não pode ser
 * fatiada em PNGs por espécie pelo app, então este editor usa os
 * MESMOS sprites do jogo como PNGs individuais (96x96), redistribuídos
 * pelo projeto PokeAPI (ver `tools/download_sprites.py`) — o mesmo
 * padrão do Pokemon Comparator. Formas usam o sprite da espécie base.
 *
 * Como funciona: o lodepng decodifica o PNG para RGBA8 (linha 0 = topo
 * da imagem); o 3DS guarda texturas em blocos 8x8 (ordem de Morton),
 * então os pixels são reescritos nessa ordem (mesma fórmula usada
 * pelo Anemone3DS e pelo exemplo de imagem em memória do citro2d).
 * A textura precisa ter dimensões potência de 2 (mín. 64, máx. 1024),
 * então o PNG é colocado no canto de uma textura POT maior e a
 * subtextura aponta só para a região usada. UVs: top=1.0f,
 * bottom=1-h/th (padrão do citro2d/tex3ds).
 *
 * ORIENTAÇÃO: o sprite aparece DE PÉ, sem precisar de correção. A
 * escrita (linha j do PNG -> linha j da textura) e as UVs
 * top=1.0/bottom=1-h/th reproduzem exatamente o layout e as UVs do
 * conversor tex3ds oficial e do carregador de PNG em tempo de execução
 * do Anemone3DS (source/loading.c), dois pipelines conhecidos como
 * corretos. Se mesmo assim aparecer de cabeça para baixo no teste no
 * 3DS, troque top/bottom aqui (é uma linha só) — mas pelas fontes
 * acima isso não deve acontecer.
 *
 * Caminho (ordem de busca): (1) SD, sobrescrita opcional,
 * sdmc:/3ds/PokemonSaveEditor/sprites/%04d.png; (2) romfs embutido,
 * romfs:/sprites/%04d.png (padrão, sem configuração).
 * (ex.: 0001.png = Bulbasaur). Formas usam o sprite da espécie base.
 * O lodepng.c/h é o LodePNG oficial (licença zlib, incluído aqui para
 * o build não depender de pacote portlibs; compilado como C). */

#include "sprite.h"
#include "lodepng.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SPRITE_DIR "sdmc:/3ds/PokemonSaveEditor/sprites"
#define SPRITE_ROMFS_DIR "romfs:/sprites"
#define SPRITE_TEX_MIN 64
#define SPRITE_TEX_MAX 1024

/* Menor potência de 2 >= n, entre 64 e 1024. */
static u32 pot_acima(u32 n) {
    u32 p = SPRITE_TEX_MIN;
    while (p < n && p < SPRITE_TEX_MAX) p <<= 1;
    return p;
}

/* Tenta carregar o PNG de `path` (decodifica e monta a textura).
 * Retorna 1 e preenche sp se carregou; 0 se o arquivo não existe,
 * não é PNG válido ou é grande demais. */
static int tentar_carregar(const char *path, Sprite *sp) {
    unsigned char *rgba = NULL;
    unsigned w = 0, h = 0;
    unsigned erro;
    C3D_Tex *tex;
    Tex3DS_SubTexture *sub;
    u32 tw, th, i, j;

    erro = lodepng_decode32_file(&rgba, &w, &h, path);
    if (erro != 0 || rgba == NULL || w == 0 || h == 0 ||
        w > SPRITE_TEX_MAX || h > SPRITE_TEX_MAX) {
        free(rgba);
        return 0;
    }

    tw = pot_acima(w);
    th = pot_acima(h);
    tex = (C3D_Tex*)malloc(sizeof(C3D_Tex));
    sub = (Tex3DS_SubTexture*)malloc(sizeof(Tex3DS_SubTexture));
    if (tex == NULL || sub == NULL) {
        free(tex); free(sub); free(rgba);
        return 0;
    }
    if (C3D_TexInit(tex, (u16)tw, (u16)th, GPU_RGBA8) == false) {
        free(tex); free(sub); free(rgba);
        return 0;
    }
    C3D_TexSetFilter(tex, GPU_NEAREST, GPU_NEAREST);
    memset(tex->data, 0, (size_t)tw * th * sizeof(u32));

    /* Reescreve o RGBA linear em blocos 8x8 (ordem de Morton), como a
     * GPU do 3DS espera. j = linha da imagem (0 = topo). */
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            u32 off = ((((j >> 3) * (tw >> 3) + (i >> 3)) << 6) +
                       ((i & 1) | ((j & 1) << 1) | ((i & 2) << 1) | ((j & 2) << 2) |
                        ((i & 4) << 2) | ((j & 4) << 3)));
            ((u32*)tex->data)[off] = ((u32*)rgba)[(size_t)j * w + i];
        }
    }
    free(rgba);
    C3D_TexFlush(tex);

    sub->width = (float)w;
    sub->height = (float)h;
    sub->left = 0.0f;
    sub->top = 1.0f;
    sub->right = (float)w / (float)tw;
    sub->bottom = 1.0f - ((float)h / (float)th);

    sp->img.tex = tex;
    sp->img.subtex = sub;
    sp->ok = 1;
    return 1;
}

int sprite_carregar(u16 dex, Sprite *sp) {
    char path[128];

    if (sp == NULL) return 0;
    memset(sp, 0, sizeof(*sp));

    /* (1) SD: sobrescrita opcional (sprites personalizados). */
    snprintf(path, sizeof(path), SPRITE_DIR "/%04d.png", (int)dex);
    if (tentar_carregar(path, sp)) return 1;

    /* (2) RomFS embutido: padrão, sem configuração do usuário. */
    snprintf(path, sizeof(path), SPRITE_ROMFS_DIR "/%04d.png", (int)dex);
    if (tentar_carregar(path, sp)) return 1;

    /* Sem sprite em nenhum lugar: placeholder (sp->ok = 0). */
    return 0;
}

void sprite_liberar(Sprite *sp) {
    if (sp == NULL) return;
    if (sp->img.tex != NULL) {
        C3D_TexDelete(sp->img.tex);
        free(sp->img.tex);
    }
    if (sp->img.subtex != NULL) {
        free((void*)sp->img.subtex);
    }
    memset(sp, 0, sizeof(*sp));
}

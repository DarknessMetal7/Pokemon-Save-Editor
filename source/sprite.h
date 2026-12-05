/* Pokemon Save Editor V2 — Sprites do cartão SD (sob demanda)
 * por DarknessMetal7.
 *
 * Um sprite carregado do SD (ou vazio = placeholder). Mesmo padrão
 * do Pokemon Comparator (source/sprite.c): o lodepng decodifica o
 * PNG para RGBA8 e os pixels são reescritos em blocos 8x8 (ordem de
 * Morton), como a GPU do 3DS espera. */

#pragma once

#include <3ds.h>
#include <citro2d.h>

typedef struct {
    C2D_Image img; /* img.tex / img.subtex são NULL quando vazio */
    int ok;
} Sprite;

/* Carrega sdmc:/3ds/PokemonSaveEditor/sprites/%04d.png (dex).
 * Retorna 1 e preenche sp (sp->ok = 1) se carregou; retorna 0 se o
 * arquivo não existe, não é PNG válido ou é grande demais — nesse
 * caso o app desenha um placeholder e continua normalmente. Formas
 * usam o sprite da espécie base (ex.: Rotom-Wash mostra o Rotom). */
int sprite_carregar(u16 dex, Sprite *sp);

/* Libera a textura (chamar antes de recarregar ou ao sair). */
void sprite_liberar(Sprite *sp);

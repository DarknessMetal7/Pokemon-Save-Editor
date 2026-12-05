/* Stub minimo de libctru <3ds/ndsp/ndsp.h> SO para checagem de
 * sintaxe no PC (gcc -fsyntax-only). NAO e a header real do
 * devkitARM e NAO serve para compilar o app de verdade — o build
 * real e o GitHub Actions (ver .github/workflows/build.yml).
 * Os nomes, campos e valores seguem a ndsp.h da libctru atual.
 * ATENCAO: o antigo <3ds/ndsp.h> (arquivo unico) NAO existe mais
 * na libctru — a API foi dividida em ndsp/ndsp.h e
 * ndsp/channel.h. O stub antigo (tools/stubs/3ds/ndsp.h) dizia
 * que o campo se chamava "loop" e que NDSP_WBUF_DONE era 2;
 * o certo e "looping" e DONE = 3 — foi esse stub errado que
 * escondeu o bug que quebrou o build #30 (run 47559547237). */
#pragma once

#include <3ds.h>

typedef enum {
    NDSP_OUTPUT_MONO,
    NDSP_OUTPUT_STEREO,
    NDSP_OUTPUT_SURROUND
} ndspOutputMode;

enum {
    NDSP_WBUF_FREE    = 0,
    NDSP_WBUF_QUEUED  = 1,
    NDSP_WBUF_PLAYING = 2,
    NDSP_WBUF_DONE    = 3
};

typedef struct {
    u16 index;
    s16 history0;
    s16 history1;
} ndspAdpcmData;

typedef struct tag_ndspWaveBuf ndspWaveBuf;

struct tag_ndspWaveBuf {
    union {
        s8*         data_pcm8;
        s16*        data_pcm16;
        u8*         data_adpcm;
        const void* data_vaddr;
    };
    u32 nsamples;
    ndspAdpcmData* adpcm_data;
    u32  offset;
    bool looping;
    u8   status;
    u16 sequence_id;
    ndspWaveBuf* next;
};

Result ndspInit(void);
void ndspExit(void);
void ndspSetOutputMode(ndspOutputMode mode);

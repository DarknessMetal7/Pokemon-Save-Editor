/* Stub minimo de libctru/ndsp.h SO para checagem de sintaxe no PC
 * (gcc -fsyntax-only). NAO e a header real do devkitARM e NAO serve
 * para compilar o app de verdade — o build real e o GitHub Actions
 * (ver .github/workflows/build.yml). Os nomes e assinaturas seguem
 * a ndsp.h da libctru; os valores dos enums sao os da libctru. */
#pragma once

#include <3ds.h>

typedef enum {
    NDSP_OUTPUT_MONO,
    NDSP_OUTPUT_STEREO,
    NDSP_OUTPUT_SURROUND
} ndspOutputMode;

typedef enum {
    NDSP_INTERP_NONE,
    NDSP_INTERP_LINEAR,
    NDSP_INTERP_POLYPHASE
} ndspInterpType;

typedef enum {
    NDSP_FORMAT_MONO_PCM8,
    NDSP_FORMAT_MONO_PCM16,
    NDSP_FORMAT_STEREO_PCM8,
    NDSP_FORMAT_STEREO_PCM16
} ndspFormat;

typedef enum {
    NDSP_WBUF_FREE,
    NDSP_WBUF_QUEUED,
    NDSP_WBUF_DONE
} ndspWaveBufStatus;

typedef struct {
    void* data_vaddr;
    u32 nsamples;
    volatile u16 status;
    bool loop;
} ndspWaveBuf;

Result ndspInit(void);
void ndspExit(void);
void ndspSetOutputMode(ndspOutputMode mode);
void ndspChnReset(int id);
void ndspChnSetInterp(int id, ndspInterpType type);
void ndspChnSetRate(int id, float rate);
void ndspChnSetFormat(int id, u16 format);
void ndspChnSetMix(int id, float mix[12]);
void ndspChnWaveBufAdd(int id, ndspWaveBuf* waveBuf);
void ndspChnWaveBufClear(int id);

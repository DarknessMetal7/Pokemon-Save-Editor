#include <3ds.h>
/* NDSP na libctru atual: o antigo <3ds/ndsp.h> NAO existe mais
 * (foi o erro do build #30, run 47559547237: "fatal error:
 * 3ds/ndsp.h: No such file or directory"). A API foi dividida em
 * <3ds/ndsp/ndsp.h> (init, output, wavebuf) e <3ds/ndsp/channel.h>
 * (canal: formato, taxa, mix, wavebufs). O <3ds.h> ja inclui os
 * dois, mas o include explicito e o correto aqui. */
#include <3ds/ndsp/ndsp.h>
#include <3ds/ndsp/channel.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include "audio.h"

#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

/* ------------------------------------------------------------------ */
/* Configuracao.                                                       */
/* ------------------------------------------------------------------ */
#define AUDIO_CHN 0
#define AUDIO_NBUF 4            /* 1 tocando + 4 na fila = limite do NDSP */
#define AUDIO_BUF_SAMPLES 8192  /* ~186 ms a 44.1 kHz por buffer */
#define AUDIO_INBUF 32768       /* buffer de leitura do MP3 */
#define AUDIO_THREAD_PRIO 0x2F  /* acima da UI (0x30), como o 3dsFM */
#define AUDIO_THREAD_STACK 8192
#define AUDIO_MAX_FAIXAS 64
#define AUDIO_TAXA 44100.0f     /* taxa fixa: so MP3 44.1 kHz toca */
#define AUDIO_DIR_SONGS "sdmc:/3ds/PokemonSaveEditor/songs"
#define AUDIO_DIR_APP "sdmc:/3ds/PokemonSaveEditor"
#define AUDIO_CONFIG AUDIO_DIR_APP "/config.txt"
#define AUDIO_EMBUTIDO "romfs:/audio.mp3"

/* ------------------------------------------------------------------ */
/* Estado.                                                             */
/* ------------------------------------------------------------------ */
static volatile bool g_stop = false;
static volatile bool g_muted = false;
static int g_started = 0;
static int g_tocando = 0;
static Thread g_thread = 0;

static char g_faixas[AUDIO_MAX_FAIXAS][256];
static int g_nfaixas = 0;
static int g_faixa_atual = 0;

static ndspWaveBuf g_wave[AUDIO_NBUF];
static void* g_bufmem[AUDIO_NBUF];

static FILE* g_arq = NULL;
static mp3dec_t g_dec;
static u8 g_inbuf[AUDIO_INBUF];
static int g_inpos = 0;
static int g_inlen = 0;
static int g_eof = 0;
static int g_primeiro_frame = 1;
static int g_faixa_invalida = 0;

/* ------------------------------------------------------------------ */
/* Config (mudo) persistida no SD.                                     */
/* ------------------------------------------------------------------ */
static int audio_ler_config(void)
{
    FILE* f = fopen(AUDIO_CONFIG, "r");
    char buf[64];
    int v = 1;
    if (!f) return 0; /* sem config: musica ligada */
    if (fgets(buf, sizeof(buf), f) != NULL &&
        sscanf(buf, "musica=%d", &v) == 1) {
        fclose(f);
        return v == 0; /* musica=0 -> mutado */
    }
    fclose(f);
    return 0;
}

static void audio_salvar_config(void)
{
    FILE* f;
    mkdir(AUDIO_DIR_APP, 0777);
    f = fopen(AUDIO_CONFIG, "w");
    if (!f) return; /* sem SD gravavel: o mudo vale so na sessao */
    fprintf(f, "musica=%d\n", g_muted ? 0 : 1);
    fclose(f);
}

/* ------------------------------------------------------------------ */
/* Playlist: MP3s do usuario primeiro; sem eles, o embutido.          */
/* ------------------------------------------------------------------ */
static int cmp_str(const void* a, const void* b)
{
    return strcmp((const char*)a, (const char*)b);
}

static void audio_montar_playlist(void)
{
    DIR* d = opendir(AUDIO_DIR_SONGS);
    g_nfaixas = 0;
    if (d) {
        struct dirent* e;
        while ((e = readdir(d)) != NULL &&
               g_nfaixas < AUDIO_MAX_FAIXAS) {
            const char* n = e->d_name;
            size_t L = strlen(n);
            if (L > 4 && strcasecmp(n + L - 4, ".mp3") == 0) {
                snprintf(g_faixas[g_nfaixas],
                         sizeof(g_faixas[0]),
                         AUDIO_DIR_SONGS "/%s", n);
                g_nfaixas++;
            }
        }
        closedir(d);
        qsort(g_faixas, (size_t)g_nfaixas, sizeof(g_faixas[0]), cmp_str);
    }
    if (g_nfaixas == 0) {
        /* Embutido no romfs (PKSM 6.x: assets/romfs/audio.mp3). */
        snprintf(g_faixas[0], sizeof(g_faixas[0]), "%s", AUDIO_EMBUTIDO);
        g_nfaixas = 1;
    }
    g_faixa_atual = 0;
}

/* ------------------------------------------------------------------ */
/* Decodificacao (minimp3, streaming).                                 */
/* Retorna: n. de amostras mono decodificadas; 0 = fim da faixa;
 * -1 = faixa invalida (taxa diferente de 44.1 kHz ou sem quadro).   */
/* ------------------------------------------------------------------ */
static int audio_decodificar(s16* out, int max_amostras)
{
    int total = 0;
    while (total < max_amostras) {
        mp3dec_frame_info_t info;
        mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
        int n, usar, i;
        if (g_inlen - g_inpos < 1024 && !g_eof && g_arq) {
            if (g_inpos > 0) {
                memmove(g_inbuf, g_inbuf + g_inpos,
                        (size_t)(g_inlen - g_inpos));
                g_inlen -= g_inpos;
                g_inpos = 0;
            }
            g_inlen += (int)fread(g_inbuf + g_inlen, 1,
                                  (size_t)(AUDIO_INBUF - g_inlen), g_arq);
            if (g_inlen == g_inpos) g_eof = 1;
        }
        if (g_inlen - g_inpos <= 0) break; /* sem mais dados */
        memset(&info, 0, sizeof(info));
        n = mp3dec_decode_frame(&g_dec, g_inbuf + g_inpos,
                                g_inlen - g_inpos, pcm, &info);
        if (info.frame_bytes <= 0) {
            /* Quadro incompleto ou lixo (ex.: tag): avanca 1 byte. */
            if (g_inlen - g_inpos <= 1) break;
            g_inpos++;
            continue;
        }
        g_inpos += info.frame_bytes;
        if (n <= 0) continue; /* quadro sem amostras (ex.: Xing) */
        if (g_primeiro_frame) {
            g_primeiro_frame = 0;
            /* So MP3 44.1 kHz toca (a taxa do NDSP e fixa). MP3 de
             * outra taxa e ignorado em silencio; a proxima faixa
             * tenta. Canais: 1 (mono) ou 2 (downmix p/ mono). */
            if (info.hz != 44100 || (info.channels != 1 &&
                                      info.channels != 2)) {
                g_faixa_invalida = 1;
                return -1;
            }
        }
        usar = n < (max_amostras - total) ? n : (max_amostras - total);
        if (info.channels == 2) {
            for (i = 0; i < usar; i++)
                out[total + i] = (s16)(((int)pcm[2 * i] +
                                        (int)pcm[2 * i + 1]) / 2);
        } else {
            memcpy(out + total, pcm, (size_t)usar * sizeof(s16));
        }
        total += usar;
        /* Se o buffer encheu no meio do quadro, o resto do quadro
         * e descartado (menos de 26 ms); o proximo quadro continua. */
    }
    return total;
}

static int audio_abrir_faixa(void)
{
    if (g_arq) { fclose(g_arq); g_arq = NULL; }
    if (g_nfaixas <= 0) return 0;
    g_arq = fopen(g_faixas[g_faixa_atual], "rb");
    if (!g_arq) return 0;
    mp3dec_init(&g_dec);
    g_inpos = 0;
    g_inlen = 0;
    g_eof = 0;
    g_primeiro_frame = 1;
    g_faixa_invalida = 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Thread de audio: decodifica e alimenta o DSP. Nunca toca na UI
 * nem no save; se tudo falhar, ela termina em silencio.              */
/* ------------------------------------------------------------------ */
static void audio_thread(void* arg)
{
    int falhas = 0;
    int i;
    (void)arg;
    while (!g_stop) {
        if (!audio_abrir_faixa()) {
            falhas++;
            if (falhas >= 3 * g_nfaixas + 3) {
                g_tocando = 0;
                return; /* nenhuma faixa valida: sem musica */
            }
            g_faixa_atual = (g_faixa_atual + 1) % g_nfaixas;
            svcSleepThread(100 * 1000 * 1000LL);
            continue;
        }
        falhas = 0;
        g_tocando = 1;
        /* Enche os buffers livres (os que ainda tocam a faixa
         * anterior continuam tocando; sao reenchidos quando o DSP
         * terminar cada um — a transicao nao tem corte). */
        for (i = 0; i < AUDIO_NBUF && !g_stop; i++) {
            int n;
            if (g_wave[i].status != NDSP_WBUF_DONE &&
                g_wave[i].status != NDSP_WBUF_FREE) continue;
            if (g_muted) {
                memset((void*)g_wave[i].data_vaddr, 0, /* data_vaddr e const na ndsp.h real; o buffer e nosso */
                       AUDIO_BUF_SAMPLES * sizeof(s16));
                n = AUDIO_BUF_SAMPLES;
            } else {
                n = audio_decodificar((s16*)g_wave[i].data_vaddr,
                                      AUDIO_BUF_SAMPLES);
            }
            if (n < 0) goto proxima_faixa; /* taxa invalida */
            if (n == 0 && !g_muted) {
                /* Faixa vazia: se nenhum buffer foi enfileirado,
                 * pula a faixa; senao, o laco interno cuida. */
                if (i == 0) goto proxima_faixa;
                break;
            }
            g_wave[i].nsamples = (u32)n;
            g_wave[i].status = NDSP_WBUF_FREE;
            ndspChnWaveBufAdd(AUDIO_CHN, &g_wave[i]);
        }
        while (!g_stop) {
            for (i = 0; i < AUDIO_NBUF; i++) {
                int n;
                if (g_wave[i].status != NDSP_WBUF_DONE) continue;
                if (g_muted) {
                    /* Mutado: silencio, sem avancar o decodificador
                     * (ao desmutar, a musica continua de onde parou). */
                    memset((void*)g_wave[i].data_vaddr, 0, /* data_vaddr e const na ndsp.h real; o buffer e nosso */
                           AUDIO_BUF_SAMPLES * sizeof(s16));
                    n = AUDIO_BUF_SAMPLES;
                } else {
                    n = audio_decodificar((s16*)g_wave[i].data_vaddr,
                                          AUDIO_BUF_SAMPLES);
                }
                if (n < 0) goto proxima_faixa; /* taxa invalida */
                if (n == 0 && !g_muted) goto proxima_faixa; /* fim */
                g_wave[i].nsamples = (u32)n;
                ndspChnWaveBufAdd(AUDIO_CHN, &g_wave[i]);
            }
            svcSleepThread(10 * 1000 * 1000LL); /* 10 ms */
        }
    proxima_faixa:
        if (g_arq) { fclose(g_arq); g_arq = NULL; }
        g_faixa_atual = (g_faixa_atual + 1) % g_nfaixas;
    }
    if (g_arq) { fclose(g_arq); g_arq = NULL; }
}

/* ------------------------------------------------------------------ */
/* API publica.                                                        */
/* ------------------------------------------------------------------ */
void audio_init(void)
{
    int i;
    float mix[12] = {1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    if (g_started) return;
    g_muted = audio_ler_config();
    audio_montar_playlist();
    if (g_nfaixas <= 0) return; /* sem musica: silencioso */
    if (ndspInit() != 0) return; /* DSP indisponivel: sem musica */
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(AUDIO_CHN);
    ndspChnSetInterp(AUDIO_CHN, NDSP_INTERP_LINEAR);
    ndspChnSetRate(AUDIO_CHN, AUDIO_TAXA);
    ndspChnSetFormat(AUDIO_CHN, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(AUDIO_CHN, mix);
    for (i = 0; i < AUDIO_NBUF; i++) {
        g_bufmem[i] = linearAlloc(AUDIO_BUF_SAMPLES * sizeof(s16));
        if (!g_bufmem[i]) {
            while (--i >= 0) linearFree(g_bufmem[i]);
            ndspExit();
            return;
        }
        memset(&g_wave[i], 0, sizeof(g_wave[i]));
        g_wave[i].data_vaddr = g_bufmem[i];
        g_wave[i].nsamples = 0;
        g_wave[i].status = NDSP_WBUF_FREE;
        g_wave[i].looping = false; /* campo se chama "looping" na ndsp.h real (o stub antigo dizia "loop" — errado) */
    }
    g_stop = false;
    g_thread = threadCreate(audio_thread, NULL, AUDIO_THREAD_STACK,
                            AUDIO_THREAD_PRIO, 0, false);
    if (!g_thread) {
        for (i = 0; i < AUDIO_NBUF; i++) linearFree(g_bufmem[i]);
        ndspExit();
        return;
    }
    g_started = 1;
}

void audio_exit(void)
{
    int i;
    if (!g_started) return;
    g_started = 0;
    g_stop = true;
    if (g_thread) {
        /* A thread dorme 10 ms por vez; 5 s e folga. Se ela nao
         * sair (ex.: SD travada), o processo esta saindo mesmo. */
        threadJoin(g_thread, 5LL * 1000 * 1000 * 1000);
        threadFree(g_thread);
        g_thread = 0;
    }
    ndspChnWaveBufClear(AUDIO_CHN);
    ndspExit();
    for (i = 0; i < AUDIO_NBUF; i++) {
        if (g_bufmem[i]) { linearFree(g_bufmem[i]); g_bufmem[i] = NULL; }
    }
    if (g_arq) { fclose(g_arq); g_arq = NULL; }
}

int audio_toggle_mute(void)
{
    g_muted = !g_muted;
    audio_salvar_config();
    return g_muted ? 1 : 0;
}

int audio_is_muted(void)
{
    return g_muted ? 1 : 0;
}

int audio_is_playing(void)
{
    return (g_started && g_tocando) ? 1 : 0;
}

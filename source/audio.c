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
#define AUDIO_THREAD_PRIO 0x18  /* maior prioridade de usuario; a UI e prioridade 16 (RSF) e cede CPU com svcSleepThread no laco */
#define AUDIO_THREAD_STACK 32768 /* minimp3: pcm[2304] na pilha da thread; 8192 estourava */
#define AUDIO_MAX_FAIXAS 64
#define AUDIO_TAXA 44100.0f     /* taxa fixa: so MP3 44.1 kHz toca */
#define AUDIO_DIR_SONGS "sdmc:/3ds/PokemonSaveEditor/songs"
#define AUDIO_DIR_APP "sdmc:/3ds/PokemonSaveEditor"
#define AUDIO_CONFIG AUDIO_DIR_APP "/config.txt"
/* Faixa embutida principal (2026-12-12): stoner rock nosso, WAV
 * PCM16 mono 22050 Hz em romfs:/bgm.wav, em loop sem corte (a
 * leitura volta ao inicio do chunk "data" dentro do mesmo buffer).
 * O MP3 do Mewmore (romfs:/audio.mp3) continua embutido como
 * RESERVA: so toca se o WAV faltar ou estiver invalido. MP3s do
 * usuario em songs/ continuam com prioridade sobre os dois. */
#define AUDIO_EMBUTIDO_WAV "romfs:/bgm.wav"
#define AUDIO_EMBUTIDO_MP3 "romfs:/audio.mp3"
#define AUDIO_WAV_TAXA 22050    /* metade de 44100: upsample x2 */
#define AUDIO_WAV_BUF 2048      /* amostras de leitura por vez */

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
static int g_tem_mp3_usuario = 0; /* songs/ no SD: caminho streaming */

/* BGM embutida em loop unico (correcao 2026-12-12, mesma da
 * Pokedex): PCM inteiro na memoria linear, UM wavebuf com
 * looping=true, sem thread e sem refill — quem repete e o
 * hardware do DSP. O streaming com thread travava no 3DS real
 * (musica so avancava ao apertar botao). So os MP3s do SD
 * (songs/) mantem o caminho streaming, quando existirem. */
static int g_loop_modo = 0;
static void* g_loop_pcm = NULL;
static ndspWaveBuf g_loop_wave;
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

/* Estado da faixa WAV embutida (so usado quando g_eh_wav). */
static int g_eh_wav = 0;
static long g_wav_inicio = 0;   /* offset do chunk "data" */
static long g_wav_tamanho = 0;  /* bytes do chunk "data" (par) */
static long g_wav_restante = 0; /* bytes ainda nao lidos do data */
static s16 g_wav_buf[AUDIO_WAV_BUF]; /* WAV e little-endian, igual ao ARM11 do 3DS */
static int g_wav_pos = 0;       /* proxima amostra do staging */
static int g_wav_len = 0;       /* amostras validas no staging */
static s16 g_wav_prev = 0;      /* ultima amostra (upsample x2) */
static int g_wav_tem_prev = 0;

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
    g_tem_mp3_usuario = 0;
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
        g_tem_mp3_usuario = g_nfaixas > 0;
    }
    if (g_nfaixas == 0) {
        /* Embutidos no romfs, nesta ordem: o WAV nosso primeiro
         * (loop infinito; o MP3 so e alcancado se o WAV faltar ou
         * estiver invalido). So entram os que existem de verdade,
         * para a thread nao ficar tentando abrir arquivo ausente
         * a cada volta da playlist. */
        const char* embutidos[2] = {AUDIO_EMBUTIDO_WAV,
                                    AUDIO_EMBUTIDO_MP3};
        int i;
        for (i = 0; i < 2; i++) {
            FILE* f = fopen(embutidos[i], "rb");
            if (!f) continue;
            fclose(f);
            snprintf(g_faixas[g_nfaixas], sizeof(g_faixas[0]),
                     "%s", embutidos[i]);
            g_nfaixas++;
        }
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

/* ------------------------------------------------------------------ */
/* WAV embutido (romfs:/bgm.wav): PCM16 mono 22050 Hz, loop sem
 * corte. O canal NDSP continua a 44100 Hz (o mesmo do MP3): cada
 * amostra do WAV vira 2 por interpolacao linear com a anterior,
 * inclusive na volta do loop (a ultima amostra interpola com a
 * primeira). Assim nada muda no canal, no mute nem nos buffers.   */
/* ------------------------------------------------------------------ */
static u32 audio_le32(const u8* p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) |
           ((u32)p[3] << 24);
}

static u16 audio_le16(const u8* p)
{
    return (u16)((u16)p[0] | ((u16)p[1] << 8));
}

/* Le o cabecalho RIFF/WAVE de g_arq (ja aberto). So aceita o
 * formato exato do nosso bgm.wav: PCM (1), mono, 22050 Hz, 16 bits.
 * Qualquer outra coisa = faixa invalida e a thread cai para a
 * proxima (o MP3 de reserva). Retorna 1 se o WAV e tocavel. */
static int audio_wav_abrir(void)
{
    u8 cab[12];
    int fmt_ok = 0;
    long data_inicio = -1;
    long data_tamanho = 0;
    if (fread(cab, 1, sizeof(cab), g_arq) != sizeof(cab)) return 0;
    if (memcmp(cab, "RIFF", 4) != 0 ||
        memcmp(cab + 8, "WAVE", 4) != 0) return 0;
    for (;;) {
        u8 ch[8];
        u32 tam;
        long pos;
        if (fread(ch, 1, sizeof(ch), g_arq) != sizeof(ch)) break;
        tam = audio_le32(ch + 4);
        pos = ftell(g_arq);
        if (pos < 0) return 0;
        if (memcmp(ch, "fmt ", 4) == 0 && tam >= 16) {
            u8 fmt[16];
            if (fread(fmt, 1, sizeof(fmt), g_arq) != sizeof(fmt))
                return 0;
            if (audio_le16(fmt) != 1 ||          /* PCM */
                audio_le16(fmt + 2) != 1 ||      /* mono */
                audio_le32(fmt + 4) != AUDIO_WAV_TAXA ||
                audio_le16(fmt + 14) != 16)      /* 16 bits */
                return 0;
            fmt_ok = 1;
        } else if (memcmp(ch, "data", 4) == 0) {
            data_inicio = pos;
            data_tamanho = (long)(tam & ~1u); /* amostras inteiras */
            if (fmt_ok) break; /* fmt antes do data: caminho normal */
        }
        /* Pula o resto do chunk (+ byte de alinhamento se impar). */
        if (fseek(g_arq, pos + (long)tam + (long)(tam & 1u),
                  SEEK_SET) != 0) break;
        if (fmt_ok && data_inicio >= 0) break;
    }
    if (!fmt_ok || data_inicio < 0 || data_tamanho <= 0) return 0;
    /* Confere que o data cabe no arquivo (WAV truncado nao toca). */
    if (fseek(g_arq, 0, SEEK_END) != 0) return 0;
    if (ftell(g_arq) < data_inicio + data_tamanho) return 0;
    if (fseek(g_arq, data_inicio, SEEK_SET) != 0) return 0;
    g_wav_inicio = data_inicio;
    g_wav_tamanho = data_tamanho;
    g_wav_restante = data_tamanho;
    g_wav_pos = 0;
    g_wav_len = 0;
    g_wav_tem_prev = 0;
    return 1;
}

/* Proxima amostra do WAV; no fim do data volta ao inicio (loop).
 * Retorna 1 e grava em *out, ou 0 se o arquivo falhou de vez. */
static int audio_wav_amostra(s16* out)
{
    if (g_wav_pos >= g_wav_len) {
        long quer;
        size_t lidos;
        if (g_wav_restante <= 0) { /* fim: loop sem corte */
            if (fseek(g_arq, g_wav_inicio, SEEK_SET) != 0) return 0;
            g_wav_restante = g_wav_tamanho;
        }
        quer = g_wav_restante;
        if (quer > (long)sizeof(g_wav_buf))
            quer = (long)sizeof(g_wav_buf);
        lidos = fread(g_wav_buf, 1, (size_t)quer, g_arq);
        if (lidos < 2) return 0; /* arquivo quebrou no meio */
        g_wav_restante -= (long)(lidos & ~(size_t)1);
        g_wav_len = (int)(lidos / 2);
        g_wav_pos = 0;
    }
    *out = g_wav_buf[g_wav_pos++];
    return 1;
}

/* Enche out com max_amostras a 44100 Hz (upsample x2 do WAV).
 * Nunca retorna 0 (loop infinito); -1 so se o arquivo falhar,
 * e ai a thread pula para a faixa de reserva. */
static int audio_decodificar_wav(s16* out, int max_amostras)
{
    int total = 0;
    while (total + 2 <= max_amostras) {
        s16 s;
        if (!audio_wav_amostra(&s)) return -1;
        if (!g_wav_tem_prev) {
            g_wav_prev = s;
            g_wav_tem_prev = 1;
        }
        out[total++] = (s16)(((int)g_wav_prev + (int)s) / 2);
        out[total++] = s;
        g_wav_prev = s;
    }
    return total;
}

/* Despacha para o decodificador da faixa atual (WAV ou MP3). */
static int audio_preencher(s16* out, int max_amostras)
{
    if (g_eh_wav) return audio_decodificar_wav(out, max_amostras);
    return audio_decodificar(out, max_amostras);
}

static int audio_abrir_faixa(void)
{
    const char* caminho;
    size_t L;
    if (g_arq) { fclose(g_arq); g_arq = NULL; }
    if (g_nfaixas <= 0) return 0;
    caminho = g_faixas[g_faixa_atual];
    g_arq = fopen(caminho, "rb");
    if (!g_arq) return 0;
    L = strlen(caminho);
    g_eh_wav = (L > 4 && strcasecmp(caminho + L - 4, ".wav") == 0);
    if (g_eh_wav && !audio_wav_abrir()) {
        fclose(g_arq);
        g_arq = NULL;
        g_eh_wav = 0;
        return 0; /* WAV invalido: a thread tenta a proxima faixa */
    }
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
                n = audio_preencher((s16*)g_wave[i].data_vaddr,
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
            DSP_FlushDataCache(g_bufmem[i], AUDIO_BUF_SAMPLES * sizeof(s16));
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
                    n = audio_preencher((s16*)g_wave[i].data_vaddr,
                                          AUDIO_BUF_SAMPLES);
                }
                if (n < 0) goto proxima_faixa; /* taxa invalida */
                if (n == 0 && !g_muted) goto proxima_faixa; /* fim */
                g_wave[i].nsamples = (u32)n;
                DSP_FlushDataCache(g_bufmem[i], AUDIO_BUF_SAMPLES * sizeof(s16));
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
/* BGM embutida: loop unico no DSP (sem thread/streaming).            */
/* ------------------------------------------------------------------ */
#define AUDIO_LOOP_MAX_BYTES (2 * 1024 * 1024)

/* Le o WAV inteiro e devolve o PCM (malloc; chamador copia p/
 * memoria linear). So o formato exato da BGM: PCM mono 22050
 * Hz 16 bits. Qualquer desvio = NULL (cai p/ reserva). */
static unsigned char* audio_loop_ler_pcm(u32* out_bytes)
{
    FILE* f = fopen(AUDIO_EMBUTIDO_WAV, "rb");
    long tamanho;
    unsigned char* dados;
    u32 pos, pcm_inicio = 0, pcm_bytes = 0;
    int fmt_ok = 0;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    tamanho = ftell(f);
    if (tamanho < 44 || tamanho > AUDIO_LOOP_MAX_BYTES) {
        fclose(f);
        return NULL;
    }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    dados = (unsigned char*)malloc((size_t)tamanho);
    if (!dados) { fclose(f); return NULL; }
    if (fread(dados, 1, (size_t)tamanho, f) != (size_t)tamanho) {
        free(dados);
        fclose(f);
        return NULL;
    }
    fclose(f);
    if (memcmp(dados, "RIFF", 4) != 0 ||
        memcmp(dados + 8, "WAVE", 4) != 0) {
        free(dados);
        return NULL;
    }
    pos = 12;
    while (pos + 8 <= (u32)tamanho) {
        u32 chunk = audio_le32(dados + pos + 4);
        if (pos + 8 + chunk > (u32)tamanho) break;
        if (memcmp(dados + pos, "fmt ", 4) == 0 && chunk >= 16) {
            const unsigned char* fmt = dados + pos + 8;
            fmt_ok = audio_le16(fmt) == 1 &&
                     audio_le16(fmt + 2) == 1 &&
                     audio_le32(fmt + 4) == AUDIO_WAV_TAXA &&
                     audio_le16(fmt + 14) == 16;
        } else if (memcmp(dados + pos, "data", 4) == 0) {
            pcm_inicio = pos + 8;
            pcm_bytes = chunk;
        }
        pos += 8 + chunk + (chunk & 1);
    }
    if (!fmt_ok || pcm_bytes == 0 || (pcm_bytes & 1) != 0) {
        free(dados);
        return NULL;
    }
    memmove(dados, dados + pcm_inicio, pcm_bytes);
    *out_bytes = pcm_bytes;
    return dados;
}

static void audio_loop_aplicar_mix(void)
{
    float v = g_muted ? 0.0f : 1.0f;
    float mix[12] = {v, v, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    ndspChnSetMix(AUDIO_CHN, mix);
}

/* Tenta iniciar a BGM embutida em loop unico. Retorna 1 se
 * conseguiu (sem thread); 0 = chamador usa o streaming. */
static int audio_loop_iniciar(void)
{
    unsigned char* pcm;
    u32 bytes = 0;
    pcm = audio_loop_ler_pcm(&bytes);
    if (!pcm) return 0;
    g_loop_pcm = linearAlloc(bytes);
    if (!g_loop_pcm) { free(pcm); return 0; }
    memcpy(g_loop_pcm, pcm, bytes);
    free(pcm);
    if (ndspInit() != 0) {
        linearFree(g_loop_pcm);
        g_loop_pcm = NULL;
        return 0;
    }
    DSP_FlushDataCache(g_loop_pcm, bytes);
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(AUDIO_CHN);
    ndspChnSetInterp(AUDIO_CHN, NDSP_INTERP_LINEAR);
    ndspChnSetRate(AUDIO_CHN, (float)AUDIO_WAV_TAXA);
    ndspChnSetFormat(AUDIO_CHN, NDSP_FORMAT_MONO_PCM16);
    audio_loop_aplicar_mix();
    memset(&g_loop_wave, 0, sizeof(g_loop_wave));
    g_loop_wave.data_vaddr = g_loop_pcm;
    g_loop_wave.nsamples = bytes / sizeof(s16);
    g_loop_wave.looping = true;
    g_loop_wave.status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(AUDIO_CHN, &g_loop_wave);
    g_loop_modo = 1;
    g_tocando = 1;
    g_started = 1;
    return 1;
}

/* ------------------------------------------------------------------ */
/* API publica.                                                        */
/* ------------------------------------------------------------------ */
static int dsp_disponivel(void) {
    /* Sem dspfirm.cdc no SD o NDSP pode crashar em titulo instalado
     * (o HBL fornece DSP, por isso no .3dsx funcionava). Sem o
     * arquivo: silencio, app segue normal. */
    FILE *f = fopen("sdmc:/3ds/dspfirm.cdc", "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

void audio_init(void)
{
    int i;
    float mix[12] = {1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    if (g_started) return;
    g_muted = audio_ler_config();
    audio_montar_playlist();
    if (g_nfaixas <= 0) return; /* sem musica: silencioso */
    if (!dsp_disponivel()) return; /* sem dspfirm: silencioso */
    /* Sem MP3 do usuario: BGM embutida em loop unico, sem
     * thread. Se o WAV faltar/invalido, cai p/ streaming
     * (MP3 de reserva). Com MP3s em songs/, streaming direto. */
    if (!g_tem_mp3_usuario && audio_loop_iniciar()) return;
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
    if (g_loop_modo) {
        g_loop_modo = 0;
        g_tocando = 0;
        ndspChnSetPaused(AUDIO_CHN, true);
        ndspChnWaveBufClear(AUDIO_CHN);
        ndspExit();
        if (g_loop_pcm) { linearFree(g_loop_pcm); g_loop_pcm = NULL; }
        return;
    }
    g_stop = true;
    if (g_thread) {
        /* A thread dorme 10 ms por vez; 5 s e folga. Se o join
         * falhar (ex.: SD travada), a thread AINDA pode estar
         * usando g_wave/g_bufmem/g_arq: nao liberar nada disso
         * nem desligar o NDSP por baixo dela (crash ao sair,
         * 2026-12-22) — vazamento no fim do processo e seguro,
         * use-after-free nao. */
        if (threadJoin(g_thread, 5LL * 1000 * 1000 * 1000) != 0)
            return;
        threadFree(g_thread);
        g_thread = 0;
    }
    ndspChnSetPaused(AUDIO_CHN, true);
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
    if (g_loop_modo) audio_loop_aplicar_mix();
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

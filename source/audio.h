#pragma once

/* Musica de fundo do Pokemon Save Editor V2.
 *
 * A faixa embutida principal e o stoner rock nosso (2026-12-12),
 * WAV PCM16 mono 22050 Hz em romfs:/bgm.wav, em loop sem corte.
 * O remix eletronico de Pokemon do Mewmore (o MP3 original do
 * PKSM 6.x, romfs:/audio.mp3) continua embutido como RESERVA: so
 * toca se o WAV faltar ou estiver invalido. A musica toca sozinha
 * depois que o app abre, em loop, e NAO pode ser parada — so mutada
 * (menu principal, item "Musica"). O usuario pode por os proprios
 * MP3s em sdmc:/3ds/PokemonSaveEditor/songs/ — eles tem prioridade
 * sobre os embutidos e tocam em ordem alfabetica, em loop.
 *
 * Audio via NDSP (libctru) a 44100 Hz: o WAV de 22050 Hz e
 * convertido x2 por interpolacao linear e o MP3 e decodificado em
 * tempo de execucao com minimp3 (single-header, dominio publico —
 * ver source/minimp3.h), numa thread propria (prioridade 0x2F,
 * acima da UI), com 4 buffers de 8192 amostras (o limite seguro do
 * NDSP: um tocando + 4 na fila). A thread nunca trava a UI nem a
 * escrita do save: ela so le a faixa e alimenta o DSP. Se o audio
 * falhar (sem faixa, NDSP indisponivel, arquivo corrompido), o app
 * continua normal, sem musica e sem erro.
 * Credito obrigatorio da faixa de reserva: "Mewmore for the
 * default background music" (README + tela Sobre/Creditos).
 *
 * ASCII: sem acentos em nenhuma string. */

void audio_init(void);       /* inicia NDSP + thread; nunca falha fatal */
void audio_exit(void);       /* para a thread e desliga o NDSP */
int audio_toggle_mute(void); /* 1 = mutado agora, 0 = tocando */
int audio_is_muted(void);    /* 1 = mutado */
int audio_is_playing(void);  /* 1 = musica tocando (ou tentando tocar) */

/* Copyright (c) 2026 bhgv
 * EN: Carry the host's recent playback into the owner-side microphone suppressor.
 * RU: Передать недавний звук хоста в подавитель эха у владельца микрофона.
 */
#ifndef FVM_MICROPHONE_ECHO_H
#define FVM_MICROPHONE_ECHO_H /* Private host and capture contract. */
#include "flashvm/avm1_microphone.h"

#define FVM_MICROPHONE_ECHO_RATE FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ     /* Band-limited comparison clock, Hz. */
#define FVM_MICROPHONE_ECHO_HISTORY FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES  /* 256 ms of reference at the comparison clock. */
#define FVM_MICROPHONE_ECHO_WINDOW 64U     /* Compare up to 16 ms of one captured block. */
#define FVM_MICROPHONE_ECHO_FLOOR 0.25     /* Maximum suppression is 12 dB of amplitude. */


/* EN: Own a mono reference snapshot, oldest played sample first.
 * RU: Владеть моноснимком. Первый отсчёт — самый старый проигранный. */
typedef struct FVM_MicrophoneReference
{
    size_t count;                           /* Initialized samples at the comparison rate. */
    short samples[FVM_MICROPHONE_ECHO_HISTORY]; /* Native-endian PCM supplied by the playback host. */
} FVM_MicrophoneReference;


/* EN: Copy current playback into out, or set count to zero when unavailable.
 * RU: Скопировать воспроизведение в out либо обнулить count при отсутствии данных. */
typedef void (*FVM_MicrophoneReferenceQuery)(void *userdata, FVM_MicrophoneReference *out);


#ifdef __cplusplus
extern "C"
{
#endif


/* [GC:] EN: Read whether the current host-granted input requests suppression.
 * RU: Прочитать запрос подавления эха для разрешённого хостом входа. */
int fvm_microphone_echo_enabled(FVM_Context *context);


/* [GC:] EN: Deliver captured PCM with an optional borrowed playback reference.
 * RU: Передать захваченный PCM с необязательным заимствованным звуком воспроизведения. */
FVM_Result fvm_microphone_echo_frame(FVM_Context *, const FVM_MediaFrame *, const FVM_MicrophoneReference *);

#ifdef __cplusplus
}


/* EN: Compare a validated S16 capture window to the played reference and return a gain.
 * RU: Сравнить проверенный блок S16 с проигранными отсчётами и вернуть усиление. */
double fvm_microphone_echo_gain(const unsigned char *, size_t frames, unsigned int rate, const FVM_MicrophoneReference *);

#endif
#endif

/* Copyright (c) 2026 bhgv
 * EN: Carry a bounded stereo snapshot and its disclosure result to the VM owner.
 * RU: Передавать владельцу снимок стереозвука и результат проверки доступа.
 */
#ifndef FVM_SOUND_ANALYSIS_H
#define FVM_SOUND_ANALYSIS_H /* Private C89 mixer snapshot. */
#include "flashvm/value.h"

#define FVM_SOUND_ANALYSIS_RATE 44100U /* Nominal Player 9 spectrum sample rate. */
#define FVM_SOUND_ANALYSIS_FRAMES 512U /* PCM window used by Player 9 SoundMixer. */
#define FVM_SOUND_ANALYSIS_BINS 256U /* Float values written for each channel. */
#define FVM_SOUND_ANALYSIS_CHANNELS 2U /* Native interleaved stereo before analysis. */


/* EN: Return normalized geometry and authorization in the same owner call.
 * RU: Вернуть стереоданные и решение о доступе в одном вызове владельца. */
typedef struct FVM_SoundAnalysis
{
    short pcm[FVM_SOUND_ANALYSIS_FRAMES * FVM_SOUND_ANALYSIS_CHANNELS]; /* Interleaved S16, oldest frame first. */
    int restricted; /* The caller cannot inspect this mix. PCM remains empty. */
} FVM_SoundAnalysis;


#ifdef __cplusplus
extern "C"
{
#endif


/* [GC:] EN: Copy the current authorized window for root without running script.
 * RU: Скопировать разрешённое звуковое окно для root без запуска сценария. */
typedef FVM_Result (*FVM_SoundAnalysisCallback)(FVM_Object *root, FVM_SoundAnalysis *, void *);


/* [GC:] EN: Borrow an owner-thread snapshot provider until it is detached.
 * RU: Заимствовать поставщика снимков в потоке владельца до снятия привязки. */
FVM_Result fvm_sound_analysis_set(FVM_Context *, FVM_SoundAnalysisCallback, void *);

#ifdef __cplusplus
}
#endif

#endif

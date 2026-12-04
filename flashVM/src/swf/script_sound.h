/* Copyright (c) 2026 bhgv
 * EN: Route linked AVM1 sounds through a host-owned native mixer.
 * RU: Направлять связанные звуки AVM1 в нативный микшер хоста.
 */
#ifndef FVM_SWF_SCRIPT_SOUND_H
#define FVM_SWF_SCRIPT_SOUND_H /* Private C host contract. */
#include "flashvm/swf_sound_mixer.h"

#define FVM_SCRIPT_SOUND_START 1U     /* Prepare and adopt a linked sound voice. */
#define FVM_SCRIPT_SOUND_STOP 2U      /* Stop a linkage ID or every active voice. */
#define FVM_SCRIPT_SOUND_TRANSFORM 3U /* Update gain on voices of one Sound instance. */
#define FVM_SCRIPT_SOUND_POSITION 4U  /* Read the latest mixed source position. */
#define FVM_SCRIPT_SOUND_MAX_PLAYS 65535U /* Match authored SWF loop-counter width. */
#define FVM_SCRIPT_SOUND_GAIN_MAX 100 /* Whole-volume percent and absolute pan limit. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Owner-thread Sound request. / RU: Запрос Sound в потоке владельца. */
typedef struct FVM_ScriptSoundRequest
{
    unsigned int operation; /* FVM_SCRIPT_SOUND_* selector. */
    unsigned int sound_id;  /* Root dictionary ID, or zero to stop all. */
    unsigned long instance; /* Context-local instance token, zero for whole-movie STOP. */
    unsigned int plays;     /* Number of plays, including the first. */
    double seconds;         /* Source offset for START, filled position for POSITION. */
    int volume;             /* Gain from 0 to FVM_SCRIPT_SOUND_GAIN_MAX. */
    int pan;                /* Signed stereo balance percentage. */
} FVM_ScriptSoundRequest;

/* Synchronous owner callback. May prepare native PCM, never borrow a managed object after return. */
typedef FVM_Result (*FVM_ScriptSoundCallback)(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *, void *);

/* [GC:] Register borrowed audio state, or clear before releasing that state. */
FVM_Result fvm_script_sound_set_callback(FVM_Context *, FVM_ScriptSoundCallback, void *);
/* [GC:] Check linked sound exports on a validated root without invoking script. */
int fvm_script_sound_has_exports(const FVM_Object *);
/* Own an independently decoded voice and charge it to both the source and explicit host budgets. */
FVM_Result fvm_script_sound_open(FVM_Context *, const FVM_ScriptSoundRequest *, size_t, FVM_SWFSoundVoice **);
/* Route a prepared mixer command while the host owns the mixer lock. */
FVM_Result fvm_script_sound_mixer_control(FVM_SWFSoundMixer *, FVM_ScriptSoundRequest *);
/* Inspect the voice's numeric Sound identity and initial channel gains. */
unsigned long fvm_script_sound_voice_gains(const FVM_SWFSoundVoice *, double *, double *);
/* Convert public percentages to per-channel native gains without allocations. */
void fvm_script_sound_gains(int, int, double *, double *);

#ifdef __cplusplus
}
#endif
#endif

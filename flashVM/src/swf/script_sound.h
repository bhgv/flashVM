/* Copyright (c) 2026 bhgv
 * EN: Route linked AVM1 sounds through a host-owned native mixer.
 * RU: Направлять связанные звуки AVM1 в нативный микшер хоста.
 */
#ifndef FVM_SWF_SCRIPT_SOUND_H
#define FVM_SWF_SCRIPT_SOUND_H /* Private C host contract. */
#include "flashvm/swf_sound_mixer.h"
#include "sound_analysis.h"

#define FVM_SCRIPT_SOUND_START 1U     /* Prepare and adopt a linked sound voice. */
#define FVM_SCRIPT_SOUND_STOP 2U      /* Stop a linkage ID or every active voice. */
#define FVM_SCRIPT_SOUND_TRANSFORM 3U /* Update one Sound instance or a clip scope. */
#define FVM_SCRIPT_SOUND_POSITION 4U  /* Read the latest mixed source position. */
#define FVM_SCRIPT_SOUND_POLL 5U      /* Observe the latest playback's completion. */
#define FVM_SCRIPT_SOUND_APPEND 6U    /* Add decoded PCM to the current progressive voice. */
#define FVM_SCRIPT_SOUND_TIMELINE 7U  /* Adopt PCM belonging to an entered child timeline frame. */
#define FVM_SCRIPT_SOUND_LEVELS 8U    /* Read the latest mixed stereo peaks for one voice. */
#define FVM_SCRIPT_SOUND_MASTER 9U    /* Replace the overall output matrix. */
#define FVM_SCRIPT_SOUND_INACTIVE 0U /* No tracked playback or a cancelled ticket. */
#define FVM_SCRIPT_SOUND_PENDING 1U  /* The owner must poll this playback again. */
#define FVM_SCRIPT_SOUND_COMPLETE 2U /* Natural completion, acknowledged once. */
#define FVM_SCRIPT_SOUND_MAX_TICKET 0xffffffffUL /* Exact numeric context-local identities. */
#define FVM_SCRIPT_SOUND_MAX_PLAYS 65535U /* Match authored SWF loop-counter width. */
#define FVM_SCRIPT_SOUND_GAIN_MAX 100 /* Whole-volume percent and absolute pan limit. */
#define FVM_SCRIPT_SOUND_LL 0U /* Left input to left output. */
#define FVM_SCRIPT_SOUND_LR 1U /* Right input to left output, named lr in AVM1. */
#define FVM_SCRIPT_SOUND_RL 2U /* Left input to right output, named rl in AVM1. */
#define FVM_SCRIPT_SOUND_RR 3U /* Right input to right output. */
#define FVM_SCRIPT_SOUND_MATRIX_SIZE 4U /* Stereo routing coefficients. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Effective numeric routing for one clip, independent of VM ownership.
 * RU: Действующая числовая матрица клипа без ссылок на VM. */
typedef struct FVM_ScriptSoundRouting
{
    unsigned long scope;                       /* Context-local MovieClip identity. */
    double gains[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Composed left and right routing. */
} FVM_ScriptSoundRouting;


/* EN: Owner-thread Sound request. / RU: Запрос Sound в потоке владельца. */
typedef struct FVM_ScriptSoundRequest
{
    unsigned int operation; /* FVM_SCRIPT_SOUND_* selector. */
    unsigned int sound_id;  /* Root dictionary ID, or zero to stop all. */
    unsigned long instance; /* Context-local instance token, zero for whole-movie STOP. */
    unsigned long scope;    /* Context-local clip owning an authored or targeted event voice. */
    unsigned long source;   /* Private detached dictionary identity, or zero for context audio. */
    unsigned int plays;     /* Number of plays, including the first. */
    double seconds;         /* Source offset for START, filled position for POSITION. */
    int volume;             /* Gain from 0 to FVM_SCRIPT_SOUND_GAIN_MAX. */
    int transform[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* LL, LR, RL and RR routing percentages. */
    unsigned long ticket;   /* Unique START identity echoed by a later POLL. */
    unsigned int outcome;   /* Provider reports INACTIVE, PENDING or COMPLETE. */
    const short *pcm;       /* Borrowed interleaved PCM during START or APPEND. */
    size_t pcm_frames;      /* Count of borrowed frames, zero for an empty final APPEND. */
    unsigned int pcm_rate;  /* Source PCM sample rate, zero for a linked sound. */
    unsigned int pcm_channels; /* One or two source channels. */
    unsigned int stream_open;   /* START/APPEND promises more PCM until a closing APPEND. */
    unsigned long timeline_source; /* Child frame table identity, or zero for script-owned audio. */
    unsigned int timeline_previous_frame; /* Previous contiguous nonempty block, or zero. */
    unsigned int timeline_seek_frame; /* Earlier admitted PCM block for a discontinuous start, or zero. */
    size_t timeline_seek_first; /* First source frame within timeline_seek_frame. */
    size_t timeline_seek_skip;  /* Source frames to skip across newly entered blocks on a restart. */
    int has_effective_gains;    /* A targeted voice supplies composed coefficients below. */
    double effective_gains[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Scope routing for a new voice. */
    const FVM_ScriptSoundRouting *routing; /* Borrowed targeted updates through callback return. */
    size_t routing_count;       /* Number of entries in routing. */
    unsigned int compact_pcm; /* Allow a progressive voice to discard samples already consumed by the mixer. */
    double left_peak;          /* LEVELS output as a normalized value from 0 to 1. */
    double right_peak;         /* LEVELS output as a normalized value from 0 to 1. */
} FVM_ScriptSoundRequest;

/* Synchronous owner callback. May prepare native PCM, never borrow a managed object after return. */
typedef FVM_Result (*FVM_ScriptSoundCallback)(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *, void *);

/* [GC:] Register borrowed audio state, or clear before releasing that state. */
FVM_Result fvm_script_sound_set_callback(FVM_Context *, FVM_ScriptSoundCallback, void *);
/* [GC:] EN: Register an owner provider that supports START, POSITION and progressive PCM APPEND.
 * RU: Установить транспорт владельца с поддержкой START, POSITION и пополнения PCM через APPEND. */
FVM_Result fvm_script_sound_set_streaming_callback(FVM_Context *, FVM_ScriptSoundCallback, void *);
/* Deliver ready onSoundComplete calls at a rooted owner safe point, outside native audio callbacks. */
FVM_Result fvm_script_sound_poll(FVM_Context *);
/* [GC:] Check linked sound exports on a validated root without invoking script. */
int fvm_script_sound_has_exports(const FVM_Object *);
/* Own an independently decoded voice and charge it to both the source and explicit host budgets. */
FVM_Result fvm_script_sound_open(FVM_Context *, const FVM_ScriptSoundRequest *, size_t, FVM_SWFSoundVoice **);


/* [GC:] Prepare a restarted child voice on its owner. Prepend the samples of an
 * earlier child block only when the stored seek point selects them. Copy all PCM.
 * RU: Подготовить новый голос у владельца, при необходимости добавив отсчёты
 * более раннего блока перед текущим. Голос получает свою копию PCM. */
FVM_Result fvm_clip_pcm_seek_voice(FVM_Context *, FVM_Object *, unsigned int selected,
    const FVM_ScriptSoundRequest *, size_t budget, FVM_SWFSoundVoice **);
/* Route a prepared mixer command while the host owns the mixer lock. */
FVM_Result fvm_script_sound_mixer_control(FVM_SWFSoundMixer *, FVM_ScriptSoundRequest *);


/* EN: Identify AS3 movie audio and initialize a new mixer from its owner profile.
 * RU: Определить звук фильма AS3 и настроить новый микшер по профилю владельца. */
int fvm_script_sound_has_master(const FVM_Context *);
void fvm_script_sound_init_master(const FVM_Context *, FVM_SWFSoundMixer *);



/* EN: Copy request PCM into its mixer voice under the host's mixer lock. Budget
 * bounds additional retained storage. An empty closed request seals the voice.
 * RU: Скопировать PCM запроса в голос под блокировкой микшера. Budget ограничивает
 * прирост хранимой памяти. Пустой закрывающий запрос завершает приём данных. */
FVM_Result fvm_script_sound_mixer_append(FVM_SWFSoundMixer *mixer,
    const FVM_ScriptSoundRequest *request, size_t budget);


/* EN: Test whether instance still occupies a progressive mixer slot. Hold
 * the same mixer lock used for submit and read. No references are retained.
 * RU: Проверить, остался ли прогрессивный голос instance в микшере. Держать
 * ту же блокировку, что при запуске и чтении. Ссылки не сохраняются. */
int fvm_script_sound_mixer_stream_active(const FVM_SWFSoundMixer *mixer, unsigned long instance);


/* EN: Observe up to maximum output frames of this progressive instance on
 * the current mixer grid. Zero means no playable input, not necessarily
 * EOF. The mixer is unchanged; hold its native owner lock. Invalid input
 * (including a zero/over-limit maximum or zero instance) leaves out unchanged.
 * RU: Прочитать до maximum выходных кадров потокового экземпляра на текущей
 * сетке. Ноль означает отсутствие доступного PCM, не обязательно EOF.
 * Микшер неизменен; держать блокировку владельца. При неверных аргументах
 * (включая нулевой/слишком большой maximum или нулевой instance) out неизменен. */
FVM_Result fvm_script_sound_mixer_stream_horizon(const FVM_SWFSoundMixer *mixer,
    unsigned long instance, size_t maximum, size_t *out);


/* EN: Inspect or change one timeline slot under the native mixer lock. A hold
 * preserves its PCM cursor; discard removes all future samples immediately.
 * RU: Проверить или изменить голос шкалы под блокировкой микшера. Пауза
 * сохраняет позицию PCM, отмена сразу снимает все будущие сэмплы. */
int fvm_script_sound_mixer_timeline_active(const FVM_SWFSoundMixer *, unsigned long instance);
void fvm_script_sound_mixer_timeline_hold(FVM_SWFSoundMixer *, unsigned long instance, int hold);
void fvm_script_sound_mixer_timeline_discard(FVM_SWFSoundMixer *, unsigned long instance);


/* [GC:] EN: Read the current child PCM table identity without creating one.
 * RU: Прочитать идентификатор текущей таблицы PCM дочернего клипа без её создания. */
FVM_Result fvm_clip_pcm_stream_id(FVM_Context *, FVM_Object *, unsigned long *);


/* [GC:] EN: Check whether the validated root library has authored sprite PCM.
 * RU: Проверить наличие авторского PCM спрайтов в проверенной библиотеке корня. */
FVM_Result fvm_clip_pcm_sprite_streams(FVM_Object *, int *);
/* Inspect the voice's numeric Sound identity and initial stereo matrix. */
unsigned long fvm_script_sound_voice_gains(const FVM_SWFSoundVoice *, double *, unsigned long *);
void fvm_script_sound_voice_dictionary(const FVM_SWFSoundVoice *, unsigned long *, unsigned int *);


/* EN: Inspect a detached source's live native voices under the mixer lock.
 * RU: Проверить активные голоса отдельного источника под блокировкой микшера. */
int fvm_script_sound_mixer_source_active(const FVM_SWFSoundMixer *, unsigned long, unsigned int);


/* [GC:] EN: Borrow the outer timeline supplying the authored voices' play clock.
 * RU: Получить верхнюю шкалу, задающую часы авторского звука. */
FVM_Object *fvm_clip_sound_root(FVM_Object *);


/* [GC:] EN: Copy clip identity and its routing for an authored voice without retaining the clip.
 * RU: Скопировать идентификатор клипа и его матрицу для авторского голоса без удержания клипа. */
FVM_Result fvm_clip_sound_profile(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *);


/* EN: Set the initial clip routing before adopting an authored native voice.
 * RU: Установить исходную матрицу клипа перед принятием авторского голоса. */
void fvm_script_sound_voice_set_profile(FVM_SWFSoundVoice *, const FVM_ScriptSoundRequest *);
/* Combine public volume and routing percentages without allocating. */
void fvm_script_sound_gains(int, const int *, double *);

#ifdef __cplusplus
}
#endif
#endif

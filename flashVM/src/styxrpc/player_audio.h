/* Copyright (c) 2026 bhgv
 * EN: Owner-side authored sound output through the delegated DQP1 queue.
 * RU: Вывод авторского звука владельцем через выданную очередь DQP1.
 */
#ifndef FVM_STYXRPC_PLAYER_AUDIO_H
#define FVM_STYXRPC_PLAYER_AUDIO_H
#include "flashvm/styxrpc_pcm_queue_worker.h"
#include "flashvm/styxrpc_playback.h"
#include "flashvm/swf_sound_mixer.h"

typedef struct FVM_PairedAudioSource
{
    const char *path; /* Borrowed relative VFS path, NULL disables output. */
    unsigned rate;
    unsigned channels;
} FVM_PairedAudioSource;

#define FVM_PAIRED_AUDIO_BUDGET (32UL * 1024UL * 1024UL)
#define FVM_PAIRED_AUDIO_TICKETS 64U

/* EN: Only numeric identities; never retain VM objects.
 * RU: Только числовые идентификаторы; не хранить VM-объекты. */
typedef struct FVM_PairedAudioTicket
{
    unsigned long instance, ticket, scope, source;
    unsigned sound_id;
    double end_frame; /* Last contributed FIFO frame (finite deadline or progressive cursor). */
    int streaming; /* The instance may have more PCM or a sealed tail. */
} FVM_PairedAudioTicket;


/* [GC:] EN: A pinned timeline clip (root or child), valid only within the active context generation.
 * RU: Закреплённый клип шкалы (корень/спрайт), только в текущем поколении контекста. */
typedef struct FVM_PairedChildStream
{
    FVM_Object *clip;          /* Pin belongs to the active movie context. */
    unsigned long instance;   /* Numeric mixer identity. */
    unsigned long source;     /* Identity of the imported PCM table. */
    unsigned long navigation; /* Explicit navigation counter at last block. */
    unsigned frame;           /* Last entered nonempty or timing block. */
    size_t skip;              /* Remaining source frames to skip after seek. */
    int started;              /* Has this contiguous run submitted a voice? */
    int open;                 /* More authored blocks are expected. */
} FVM_PairedChildStream;

typedef struct FVM_PairedAudio
{
    FVM_PairedAudioSource source;
    struct StyxClient *session;
    FVM_SWFSoundMixer *mixer;
    FVM_StyxPcmQueueWorker *worker;
    unsigned long epoch;
    int retiring;
    int unavailable;
    int clear_requested;
    size_t pending_frames;
    double mixed_frames, submitted_frames, dequeued_frames; /* Exact software FIFO epoch. */
    FVM_PairedAudioTicket tickets[FVM_PAIRED_AUDIO_TICKETS];
    FVM_PairedChildStream children[FVM_SWF_SOUND_MIXER_MAX_VOICES]; /* Owner pins, never cross the wire. */
    short pcm[FVM_STYX_PCM_QUEUE_MAX_BYTES / 2U]; /* Unacknowledged block, not remixed on refusal. */
} FVM_PairedAudio;

/* EN: Parse explicit path, rate, channels. No local paths.
 * RU: Разобрать явно заданные путь, частоту и каналы. Без локальных путей. */
int fvm_paired_audio_parse(FVM_PairedAudioSource *, char *const *);

/* EN: Owner safe point, before advance and after presentation. No wire wait.
 * RU: Безопасная точка владельца до advance и после показа. Без ожидания сети. */
FVM_Result fvm_paired_audio_poll(FVM_PairedAudio *, FVM_StyxRpcPlayback *, int *wait_ms);

/* EN: Cancel at session exit; destroy only after the context and transport shutdown.
 * RU: Отмена при выходе; освобождать после контекста и остановки транспорта. */
void fvm_paired_audio_cancel(FVM_PairedAudio *);
void fvm_paired_audio_destroy(FVM_PairedAudio *);
#endif

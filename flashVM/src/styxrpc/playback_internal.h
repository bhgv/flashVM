/* Copyright (c) 2026 bhgv
 * EN: Private paired-playback state and owner dependencies.
 * RU: Внутреннее состояние парного плеера и его зависимости.
 */
#ifndef FLASHVM_STYXRPC_PLAYBACK_INTERNAL_H
#define FLASHVM_STYXRPC_PLAYBACK_INTERNAL_H
#include "flashvm/styxrpc_playback.h"
#include "playback_abc.h"
#include "playback_debug.h"
#include "movie_load.h"
#include "player_services.h"
#include "worker_vfs.h"
#include "phy.h"
#include "../../ports/styxrpc_stats_port.h"

typedef struct PlaybackSymbols
{
    unsigned char *pair; /* Owned SWF and SWD bytes in order. */
    size_t size;         /* Total length. */
    size_t swf;          /* Length before the SWD. */
} PlaybackSymbols;

#define FVM_PLAYBACK_SYMBOL_PAIRS 8U /* Additional pairs kept across movie restart. */

typedef enum PlaybackState
{
    PLAYBACK_EMPTY,   /* No upload has passed validation. */
    PLAYBACK_READY,   /* Prepared movie at its initial timeline position. */
    PLAYBACK_RUNNING, /* Subsequent owner ticks advance the movie. */
    PLAYBACK_PAUSED,  /* Owner ticks leave the timeline unchanged. */
    PLAYBACK_DEBUG,   /* Paused with the optional debugger configured on the selected engine. */
    PLAYBACK_FAILED   /* A timeline operation failed; restart can rebuild the image. */
} PlaybackState;

struct FVM_StyxRpcPlayback
{
    FVM_StyxRpcPlaybackSpec spec; /* Copied settings and borrowed host services. */
    struct StyxClient *named;    /* Borrowed channel service for a FlashVM pair. */
    FVM_StyxRpcWorkerScope *movie_scope;  /* Borrowed direct-call PID and bus for the owner. */
    FVM_StyxRpcWorkerScopes *worker_scopes; /* Borrowed reverse identities until worker teardown. */
    const FVM_PeerRefs *refs;     /* Borrowed negotiated module-ref routing for this pair. */
    int awaiting_session;        /* Reject movie staging until the peer mount is attached. */
    int retain_root_pcm;         /* Explicit paired PCM endpoint admits root timeline streams. */
    int (*host_command)(void *, const char *, size_t); /* Optional owner request, -1 if unknown. */
    int defer_command_tick;      /* Clocked player acknowledges start before executing the first frame. */
    StyxRpcControl *control;     /* Owns .upload and .state node callbacks. */
    FVM_Context *context;         /* Current movie context, NULL until a successful upload. */
    StyxRpcModuleSlot *slot;      /* Owned published tree while serving. */
    unsigned long worker_revision; /* Atomic notification sequence from detached owners. */
    RemotePhy *wake_lane;         /* Borrowed dispatch lane through movie retirement. */
    StyxRpcServer *message_server; /* Borrowed stock server for script exchange roots. */
    FVM_StyxRpcPlayerServices *script;  /* Owned per-movie ActionScript services. */
    FVM_StyxRpcMovies *movies;   /* Owned deferred SWF loader for the current paired context. */
    FVM_Object *root;             /* [GC:] Root clip pinned in the current context. */
    unsigned char *swf;           /* Owned standalone file or complete project backing store. */
    size_t size;                  /* Length of the retained SWF, in bytes. */
    const unsigned char *symbols; /* Borrowed SWD or ABC1 bytes through player shutdown. */
    size_t symbol_size;           /* Byte extent of symbols. */
    FVM_PlaybackAbcSources abc;    /* Source sidecar borrowed by the admitted image. */
    FVM_PlaybackProject *project; /* Owned views into swf, shared with the active loader. */
    unsigned char *reload_bytes; /* Owned staged SWF/SWD pair, scoped to one timeline stop. */
    size_t reload_length;        /* Expected combined number of bytes. */
    size_t reload_used;          /* Confirmed contiguous prefix. */
    FVM_PlaybackProject *reload_project; /* Committed views into reload_bytes, awaiting the safe point. */
    int symbol_upload;           /* Shared staging area currently holds a late source pair. */
    PlaybackSymbols maps[FVM_PLAYBACK_SYMBOL_PAIRS]; /* Late companions to reattach on restart. */
    unsigned int map_count;       /* Populated prefix of maps. */
    unsigned long scene_epoch;   /* Identity of the movie context, independent of symbol changes. */
    unsigned long reload_stop;   /* Exact retained stop of the upload owner. */
    unsigned long source_epoch; /* Generation of the exact source snapshot for the current image. */
    unsigned long reload_count;  /* Successful replacements on this control connection. */
    int symbol_state;             /* Zero without a map, positive on match, negative on refusal. */
    PlaybackState state;         /* State reported to the controller. */
    FVM_Result last;              /* Last timeline or control operation status. */
    PlaybackDebug debug;          /* Stop bookkeeping for the paired owner. */
    FVM_DebugTasks *debug_tasks;   /* Optional task registry shared by this session's workers. */
    unsigned long schedule;        /* Changes when start establishes a new frame deadline. */
    unsigned long ticks;          /* Successfully advanced ticks for the current movie. */
    double last_wall;             /* Last available monotonic sample in seconds. */
    double last_cpu;              /* Last available owner CPU sample in seconds. */
    FVM_StyxRpcProcessStats process; /* Previous kernel sample for matching CPU deltas by thread identity. */
};


/* EN: Consume the local startup image on the owner. Run at the first clock tick on success.
 * RU: Принять стартовый образ у владельца. При успехе запустить на первом такте. */
int fvm_styxrpc_playback_start_local(FVM_StyxRpcPlayback *playback, unsigned char *bytes, size_t size);


/* EN: Copy a bounded owner and VM snapshot for the current .state fid.
 * RU: Скопировать ограниченный снимок владельца и VM для текущего fid .state. */
int fvm_styxrpc_playback_snapshot(void *data, char *bytes, size_t capacity, size_t *used);
/* EN: Join the movie's workers and retire its members before detaching transport.
 * RU: Дождаться потоков фильма и снять публикации перед отключением транспорта. */
void fvm_styxrpc_playback_retire_movie(FVM_StyxRpcPlayback *playback);

/* EN: Stage or validate a rebuild command on the current stopped owner.
 * RU: Подготовить или проверить пересборку на текущей остановке владельца. */
int fvm_styxrpc_reload_command(FVM_StyxRpcPlayback *, const char *, size_t, int symbols);


/* EN: Set or clear one source line from a counted path in the owner's catalog.
 * RU: Установить либо снять точку строки по пути из указателя владельца. */
int fvm_styxrpc_source_breakpoint(FVM_StyxRpcPlayback *, const char *, size_t, unsigned long line, int enabled);


/* EN: Decode the counted path and parsed condition for one source line.
 * RU: Прочитать путь и условие для одной строки исходника. */
int fvm_styxrpc_conditional_point(FVM_StyxRpcPlayback *, const char *, size_t, unsigned long line);


/* EN: Transfer one immutable malloc-owned source snapshot to the control fid.
 * RU: Передать fid неизменяемый снимок исходников, выделенный через malloc. */
int fvm_styxrpc_playback_sources(void *, unsigned char **, size_t *);

#endif

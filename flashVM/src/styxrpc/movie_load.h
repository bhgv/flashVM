/* Copyright (c) 2026 bhgv
 * EN: Deferred SWF navigation for a playback owner connected to Dis VFS.
 * RU: Отложенная загрузка SWF плеером из подключённой VFS Dis.
 */
#ifndef FVM_STYXRPC_MOVIE_LOAD_H
#define FVM_STYXRPC_MOVIE_LOAD_H
#include "flashvm/flashvm.h"
#include "flashvm/value.h"
#include "flashvm/styxrpc_session.h"
#include "flashvm/swf.h"
#include "styxrpc/vfs_client.h"
#include "styxrpc/channel_arguments.h"
#include "styxrpc/serve.h"
#include "peer_refs.h"
#include "playback_project.h"

#define FVM_STYXRPC_MOVIE_QUEUE 16U /* Maximum outstanding requests per playback owner. */
#define FVM_STYXRPC_MOVIE_PATH (STYXRPC_VFS_PATH_MAX + 2U) /* Absolute path, slash and NUL included. */

typedef struct FVM_StyxRpcMovieRequest
{
    FVM_Object *target;                  /* [GC:] Exact receiver pinned until delivery. */
    char path[FVM_STYXRPC_MOVIE_PATH];   /* Owned canonical path on the attached session. */
} FVM_StyxRpcMovieRequest;

typedef struct FVM_StyxRpcMovies
{
    FVM_Context *context;                /* Borrowed owner. */
    FVM_Object *root;                    /* [GC:] Borrowed playback root pin. */
    struct StyxClient *session;          /* Borrowed ordinary VFS root. */
    struct StyxClient *named;            /* Optional borrowed pair-wide channel service. */
    const FVM_PeerRefs *refs;             /* Optional borrowed module-ref route for the pair. */
    StyxRpcArgumentBus *argument_bus;   /* Borrowed reverse bus for scoped calls. */
    struct FVM_StyxPublishedRef *live_refs; /* Rooted ADTs issued on this movie's reverse route. */
    StyxRpcServer *reverse;              /* Same-thread native progress for direct movie calls. */
    uint32_t caller_pid;                 /* Dedicated main movie PID, zero on detached tasks. */
    FVM_StyxRpcSession *binding;         /* Borrowed AS binding for shared cwd. */
    const FVM_PlaybackProject *project;  /* Optional borrowed exact-path replacements through retirement. */
    size_t limit;                         /* Maximum wire bytes per child. */
    size_t pending;                       /* Number of queued requests. */
    unsigned long loaded;                /* Complete committed movie replacements since upload. */
    unsigned long failed;                /* Rejected or failed requests since upload. */
    FVM_Result last;                     /* Most recent individual rejection or completion. */
    FVM_StyxRpcMovieRequest queue[FVM_STYXRPC_MOVIE_QUEUE]; /* FIFO in call order. */
} FVM_StyxRpcMovies;


/* [GC:] EN: Bind AVM1 movie requests to this owner before the first timeline activation.
 * RU: Подключить запросы AVM1 к владельцу до первого выполнения кадра. */
FVM_Result fvm_styxrpc_movies_bind(FVM_StyxRpcMovies *movies);


/* EN: Resolve an SWF reference on the same attached VFS or project overlay.
 * RU: Разрешить ссылку SWF в той же подключённой VFS или наложении проекта. */
FVM_Result fvm_styxrpc_movie_source(const char *base, const char *reference, FVM_SWFLibrarySource *out,
                                    void *state);


/* EN: Open reference on one held fid using the player's VFS policy and byte limit.
 * Native mux-backed sessions use owner-side polling for metadata and reads.
 * Project overlay assets use the complete-buffer reader instead.
 * RU: Открыть reference через один fid по правилам VFS и лимиту плеера.
 * Сеансы с нативным мультиплексором опрашивают готовность метаданных и чтений.
 * Ресурсы наложения проекта передаются обработчику полного буфера. */
FVM_Result fvm_styxrpc_movie_stream(const char *base, const char *reference, FVM_SWFLibraryStream *out,
                                    void *state);


/* EN: Resolve counted reference against the inherited base within the mounted tree.
 * The caller supplies a path buffer of FVM_STYXRPC_MOVIE_PATH bytes. Return 1
 * with the absolute path or 0 for an invalid reference.
 * RU: Разрешить ссылку reference заданной длины относительно base в подключённом
 * дереве. Вызывающий выделяет FVM_STYXRPC_MOVIE_PATH байтов в path.
 * Вернуть 1 с абсолютным путём или 0 при недопустимой ссылке. */
int fvm_styxrpc_movie_resolve(const FVM_Value *base, const char *reference, size_t size, char *path);


/* EN: Check that the counted absolute path already matches the movie loader's canonical spelling.
 * RU: Проверить, что абсолютный путь указан в канонической форме загрузчика. */
int fvm_styxrpc_movie_path_canonical(const char *path, size_t length);


/* [GC:] EN: Resolve one counted native reference and retain its destination at admission.
 * RU: Разрешить ссылку с длиной и удержать назначение при приёме. */
FVM_Result fvm_styxrpc_movie_queue(FVM_StyxRpcMovies *movies, FVM_Object *origin, FVM_Object *target,
    const char *reference, size_t length);


/* EN: Record one rejected request without poisoning the calling timeline.
 * RU: Учесть отклонённый запрос без остановки вызвавшего кадра. */
FVM_Result fvm_styxrpc_movie_reject(FVM_StyxRpcMovies *movies, FVM_Result result);


/* EN: Read a complete asset from one borrowed fid independently of the script cursor.
 * RU: Прочитать ресурс с одного заимствованного fid независимо от курсора скрипта. */
FVM_Result fvm_styxrpc_read_open_asset(StyxRpcVfsFile *, size_t, unsigned char **, size_t *);

/* EN: Read a nonempty file through one VFS fid up to limit bytes. Caller frees *bytes on success.
 * RU: Прочитать непустой файл до limit байт через один fid VFS. При успехе владелец освобождает *bytes. */
FVM_Result fvm_styxrpc_read_asset(struct StyxClient *session, const char *path, size_t limit,
    unsigned char **bytes, size_t *length);


/* EN: Read one complete file on a single fid, watching stop(state) during I/O.
 * With allow_empty, a successful empty file still returns owned storage.
 * RU: Прочитать файл через один fid с проверкой stop(state) во время I/O.
 * При allow_empty результат пустого файла также содержит собственный буфер. */
FVM_Result fvm_styxrpc_read_asset_until(struct StyxClient *session, const char *path, size_t limit,
    unsigned char **bytes, size_t *length, int allow_empty, StyxRpcVfsStop stop, void *state);


/* [GC:] EN: Release or apply pending requests in order on the owner after a timeline call.
 * RU: Освободить либо применить запросы по порядку у владельца после выполнения кадра. */
void fvm_styxrpc_movies_finish(FVM_StyxRpcMovies *movies, int apply);

/* EN: Install file methods on attached vfs and expose os as the same object.
 * RU: Установить файловые методы в vfs и выставить тот же объект как os. */
FVM_Result fvm_styxrpc_os_install(FVM_StyxRpcMovies *);

#endif

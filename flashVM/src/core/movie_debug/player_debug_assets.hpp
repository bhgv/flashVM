/* Copyright (c) 2026 bhgv
 * EN: Relay guest SWF requests to the editor's existing VFS without sharing VM objects.
 * RU: Передавать запросы SWF в штатную VFS редактора без передачи объектов VM.
 */
#ifndef FVM_PLAYER_DEBUG_ASSETS_HPP
#define FVM_PLAYER_DEBUG_ASSETS_HPP
#include "player_movie_guest.hpp"

struct MovieDebug;

enum
{
    debug_asset_slots = 16,             /* Maximum queued loads in one guest. */
    debug_asset_path_limit = 1024      /* Exact VFS path, including any relative source base. */
};


/* EN: Share only counted paths and owned replies between the two threads.
 * RU: Передавать между потоками только пути с длиной и буферы ответа. */
struct DebugAssetMailbox
{
    unsigned long ticket;                       /* Active VFS request, published once. */
    unsigned long seen;                         /* Request already published on the AS handle. */
    char path[debug_asset_path_limit + 1];        /* Exact path for the active ticket. */
    size_t path_size;                           /* Counted path before the terminator. */
    bool answered;                              /* Editor is done, including a reported read failure. */
    fvm_detail::vector<unsigned char> swf;       /* Reply image, empty on failure. */
    fvm_detail::vector<unsigned char> swd;       /* Optional sidecar map. */
    fvm_detail::vector<char> sources;            /* New embedded source rows consumed by tick. */
};


/* [GC:] EN: Keep the queued receivers rooted on their own guest thread until delivery.
 * RU: Удерживать назначения в собственном потоке гостя до доставки. */
class FVM_PlayerDebugAssets
{
    struct Load
    {
        FVM_Object *target;                 /* Pinned destination, null for a free slot. */
        FVM_Object *observer;               /* Optional pinned MovieClipLoader listener owner. */
        size_t length;                      /* Number of bytes in path; zero for an unload. */
        char path[debug_asset_path_limit + 1]; /* VFS path relative to the originating SWF when needed. */
    };

    PairedMovieGuest &guest_;   /* Borrowed owner VM and display root. */
    MovieDebug &movie_;         /* Borrowed editor mailbox. */
    Load queue_[debug_asset_slots]; /* FIFO of owner-only roots and copied paths. */
    unsigned front_;            /* Slot being sent or imported. */
    unsigned count_;            /* Remaining queue length. */
    void pop();                  /* Release both roots and remove the front operation. */
    unsigned long ticket_;      /* The last advertised request ID. */

  public:

    /* EN: Prepare an empty owner-only queue. / RU: Подготовить пустую очередь владельца. */
    FVM_PlayerDebugAssets(PairedMovieGuest &guest, MovieDebug &movie);

    /* EN: Retire any pinned receivers before the owner shuts down.
     * RU: Освободить назначения перед завершением владельца. */
    ~FVM_PlayerDebugAssets();

    /* EN: Install the movie-target callbacks before the first frame.
     * RU: Подключить обработчики загрузки в клип перед первым кадром. */
    FVM_Result bind();

    /* EN: Queue a counted request for the exact target in the running activation.
     * RU: Поставить запрос с длиной для точного назначения в выполняемом кадре. */
    FVM_Result push(FVM_Object *target, const FVM_Value &url);

    /* EN: Copy the path or queue an unload when path is null; optionally retain an observer.
     * RU: Скопировать путь или поставить выгрузку при null, при наличии удержать наблюдателя. */
    FVM_Result queue(FVM_Object *target, FVM_Object *observer, const char *path, size_t length);

    /* EN: Publish or import one queued load, only outside AVM1. Report a changed scene.
     * RU: Опубликовать либо применить одну загрузку вне AVM1. Вернуть изменение сцены. */
    FVM_Result cycle(bool &changed);
};


/* EN: Register the editor reply method on a borrowed debug handle.
 * RU: Зарегистрировать метод ответа редактора на дескрипторе отладчика. */
FVM_Result fvm_debug_asset_reply_install(FVM_Context *, FVM_Object *, MovieDebug *);

/* EN: Publish copied path, ticket and sources from the guest on the editor thread.
 * RU: Опубликовать в потоке редактора копии пути, номера запроса и исходников. */
FVM_Result fvm_debug_asset_poll(FVM_Context *, FVM_Object *, MovieDebug &);
#endif

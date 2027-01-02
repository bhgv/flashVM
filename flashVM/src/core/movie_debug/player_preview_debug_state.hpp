/* Copyright (c) 2026 bhgv
 * EN: Share copied controls, stop data and images between the IDE and a debug guest.
 * RU: Обмениваться копиями команд, остановок и изображений между IDE и отлаживаемой VM.
 */
#ifndef FVM_PAIRED_PREVIEW_DEBUG_STATE_HPP
#define FVM_PAIRED_PREVIEW_DEBUG_STATE_HPP
#include "player_movie_guest.hpp"
#include "player_debug_scene.hpp"
#include "player_debug_assets.hpp"
#include "preview_abc_sources.hpp"
#include "../../../ports/channel_sync.h"

#include "../debug_tasks.h"
#include "flashvm/source_debug.h"

#define FVM_DEBUG_MOVIE_INPUT_CAPACITY 24U /* Pending primary pointer transitions. */

enum MovieCommand
{
    MovieIdle = 0,     /* No pending control. */
    MoviePause = 1,    /* Stop at a rooted action boundary. */
    MovieContinue = 2, /* Resume the acknowledged activation. */
    MovieStep = 3,     /* Enter a call. */
    MovieNext = 4,     /* Step over a call. */
    MovieFinish = 5,       /* Stop in a caller. */
    MovieSourceStep = 6,   /* Enter calls and seek the next source line. */
    MovieSourceNext = 7,   /* Seek the next source line at the current depth or above. */
    MovieSourceFinish = 8, /* Stop in a caller and seek a source line there. */
    MoviePauseAll = 9,     /* Request a pause on each current owner. */
    MovieContinueAll = 10  /* Resume all owners, cancelling pending pauses. */
};


/* EN: One copied mouse transition in surface pixels.
 * RU: Копия одного события указателя в координатах поверхности. */
struct MoviePointer
{
    FVM_MouseEventType phase; /* Move, press or release of the primary button. */
    double x;                 /* Surface x in pixels. */
    double y;                 /* Surface y in pixels. */
};


/* EN: One copied source-point command with acknowledgement on the debugger handle.
 * RU: Одна команда точки исходника с подтверждением на дескрипторе отладчика. */
struct MoviePoint
{
    unsigned long unit; /* Exact source unit in the loaded SWD. */
    unsigned long line; /* One-based executable source line. */
    int enabled;        /* Nonzero to set the point; zero to clear it. */
    char condition[FVM_DEBUG_CONDITION_MAX + 1]; /* Copied condition or an empty unconditional point. */
    size_t condition_size; /* Counted bytes preceding the terminator. */
    bool pending;       /* The VM owner has not processed this request. */
    unsigned long ack;  /* Last completed command number. */
    int status;         /* FVM_Result of the last completed command. */
};


/* EN: One copied replacement for an existing scalar field at an exact timeline stop.
 * RU: Копия нового скалярного значения существующего поля на точной остановке таймлайна. */
struct MovieValueEdit
{
    unsigned long stop;   /* Timeline token expected by the submitting controller. */
    unsigned long parent; /* Frame index or stop-local object ID. */
    char kind;            /* 'f' identifies a frame, 'o' identifies an object. */
    char name[40];        /* Exact copied field name, excluding clipped names. */
    size_t name_size;     /* UTF-8 bytes in name. */
    char value[1024];     /* Copied replacement text. */
    size_t value_size;    /* Counted bytes, excluding the numeric parser's terminator. */
    bool pending;        /* The guest has not processed this edit. */
    bool accepted;       /* The guest wrote the requested value. */
};


/* EN: Share only native buffers. The preview thread creates and destroys its own heap.
 * RU: Передавать только нативные буферы. Поток просмотра создаёт и удаляет свою кучу. */
struct MovieDebug
{
    FVM_PortSync *sync;                     /* Latch for mutable fields shared by both threads. */
    FVM_DebugTasks *tasks;                  /* Shared native worker stop registry. */
    void (*notice)(void *);                 /* Borrowed nonblocking editor wake; cleared before retirement. */
    void *notice_state;                     /* Borrowed native host state, never an AS value. */
    unsigned int owners;                    /* Editor handle and running guest hold separate references. */
    fvm_detail::vector<unsigned char> swf;  /* Owned by the debug thread once it starts. */
    fvm_detail::vector<unsigned char> symbols; /* Copied SWD or native ABC project index. */
    FVM_AbcPreviewSources abc;              /* Copied unit names, immutable after thread startup. */
    int abc_index;                          /* ABC catalog decode result, immutable after startup. */
    PairedMovieFont font;                   /* Font bytes copied before the isolated owner starts. */
    FVM_ExecutionMode mode;                 /* Copied editor dispatch preference. */
    bool start_at_source;                   /* The AS controller requests a mapped first stop. */
    double requested_rate;                  /* Explicit override in FPS, zero uses the SWF rate. */
    double rate;                            /* Actual guest frame rate once startup succeeds. */
    MovieCommand command;                   /* One control waiting for the guest. */
    FVM_DebugSnapshot sample;                   /* Latest committed stop, copied from the VM owner. */
    FVM_DebugWatchMailbox watch;            /* One on-demand page on a retained timeline stop. */
    MovieValueEdit edit;                    /* One on-demand scalar replacement on the timeline. */
    unsigned long source_unit;              /* Exact source unit of sample, or zero. */
    unsigned long source_line;              /* Line of the current sampled stop, or zero. */
    MoviePoint point;                        /* One queued source point and its latest result. */
    MoviePointer input[FVM_DEBUG_MOVIE_INPUT_CAPACITY]; /* FIFO transitions between guest calls. */
    size_t input_count;                     /* Initialized prefix of input. */
    DebugAssetMailbox assets;               /* Copied VFS requests and responses. */
    FVM_DebugSceneInput scene_input;         /* One copied selection, focus or paused hit-test request. */
    fvm_detail::vector<char> scene_info;     /* Latest copied tree, scope and selection rectangle. */
    unsigned long scene_revision;            /* Changes when the copied tree or view state changes. */
    unsigned long scene_ack;                 /* Number of the last processed scene request. */
    unsigned long seen_scene;                /* Last scene revision published by the editor thread. */
    unsigned long seen_scene_ack;            /* Last scene acknowledgement written to the AS handle. */
    fvm_detail::vector<unsigned char> pixels; /* Latest image pending editor publication. */
    unsigned width;                         /* Surface width in pixels. */
    unsigned height;                        /* Surface height in pixels. */
    unsigned long frame;                    /* Last completed root frame. */
    char trace[FVM_PAIRED_TRACE_BYTES];      /* Copied output tail, including trace before a stop. */
    size_t trace_size;                       /* Valid prefix of trace. */
    unsigned long trace_revision;           /* Changes with guest trace output. */
    unsigned long seen_trace;               /* Last published output revision, editor thread only. */
    unsigned long seen_task;                /* Last selected task, editor thread only. */
    unsigned long seen_stop;                /* Last published stop token, editor thread only. */
    const char *seen_status;                 /* Last running or failure message, editor thread only. */
    double seen_rate;                       /* Last published frame rate, editor thread only. */
    bool seen_stopped;                      /* Last published paused state, editor thread only. */
    bool ready;                             /* Guest startup and first action admission succeeded. */
    bool cancel;                            /* Always releases a held breakpoint. */
    bool failed;                            /* Guest startup or execution failed. */
    const char *failure;                    /* Borrowed static diagnostic on the failure path. */
};


/* EN: Wake the editor after committing native data. The movie latch must
 * be held; close clears the callback under the same latch before the host
 * can retire its state. The callback never executes ActionScript.
 * RU: Разбудить редактор после публикации данных. Замок movie должен
 * удерживаться; закрытие снимает callback под ним до освобождения хоста.
 * Callback не исполняет ActionScript. */
inline void fvm_paired_debug_notice(MovieDebug &movie)
{
    if (movie.notice && !movie.cancel)
    {
        movie.notice(movie.notice_state);
    }
}


/* EN: Create, run and destroy a normal guest on the thread that owns it.
 * RU: Создать, исполнить и освободить штатную VM в потоке её владельца. */
void fvm_paired_run_debug_movie(void *);


/* [GC:] EN: Drop one reference to movie; the last owner releases its native state.
 * RU: Отпустить ссылку movie. Последний владелец освобождает нативное состояние. */
void fvm_paired_relinquish_debug(MovieDebug &movie);

/* EN: Attach an owner-local stop handler and register its teardown.
 * RU: Установить обработчик остановки и зарегистрировать очистку владельца. */
FVM_Result fvm_paired_debug_worker(FVM_Context *, void *);

#endif

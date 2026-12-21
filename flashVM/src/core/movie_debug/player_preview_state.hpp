/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exchange copied input and render results with the Test Movie owner.
 * RU: Обмениваться копиями ввода и результатов растера с владельцем Test Movie.
 */
#ifndef FVM_PAIRED_PREVIEW_STATE_HPP
#define FVM_PAIRED_PREVIEW_STATE_HPP

#include "player_movie_guest.hpp"
#include "../../../ports/channel_sync.h"
#include "../../../ports/thread_port.h"

namespace fvm_preview
{
const size_t PointerCapacity = 24; /* Bound the pending primary pointer transitions. */


/* EN: One copied primary pointer transition in stage surface pixels.
 * RU: Копия события основного указателя в пикселях поверхности сцены. */
struct Pointer
{
    FVM_MouseEventType phase; /* Move, press or release. */
    double x;                /* Horizontal coordinate on the surface. */
    double y;                /* Vertical coordinate on the surface. */
};


/* [GC:] EN: Native mailbox. The worker exclusively owns the guest VM.
 * The latch protects input, flags and published output after the thread starts.
 * RU: Нативный почтовый ящик. Куча гостя принадлежит рабочему потоку.
 * После запуска блокировка защищает ввод, флаги и опубликованные копии. */
struct State
{
    FVM_PortSync *sync;                     /* Short native mailbox lock and wake condition. */
    FVM_PortThread *thread;                 /* Owned by the editor; joined once on close. */
    fvm_detail::vector<unsigned char> swf;  /* Owned SWF bytes, immutable until moved by the worker. */
    PairedMovieFont font;                   /* Font bytes copied before the isolated owner starts. */
    FVM_ExecutionMode mode;                 /* Editor's dispatch mode, copied before startup. */
    Pointer inputs[PointerCapacity];        /* FIFO prefix of copied pointer transitions. */
    size_t input_count;                     /* Number of queued transitions. */
    bool cancelled;                         /* Wake the guest and end its current operation. */
    bool failed;                            /* Startup, execution or rendering ended with an error. */
    bool advance;                           /* At most one requested tick waiting for the worker. */
    double rate;                            /* Authored frames per second, zero until startup. */
    unsigned long frame;                    /* Last completed timeline frame, zero until first tick. */
    unsigned width;                         /* Copied surface width in pixels. */
    unsigned height;                        /* Copied surface height in pixels. */
    fvm_detail::vector<unsigned char> pixels; /* Latest changed RGBA snapshot awaiting publication. */
    char trace[FVM_PAIRED_TRACE_BYTES];      /* Copied trace tail independent of the guest heap. */
    size_t trace_size;                      /* Number of valid trace bytes. */
    unsigned long trace_revision;           /* Guest trace revision shared under the latch. */
    unsigned long seen_trace;               /* Latest trace written by the editor owner. */
};


/* [GC:] EN: Open, advance and destroy the VM owned by this thread. Borrow
 * state until the editor observes termination and joins the thread.
 * RU: Открыть, продвигать и освободить VM в потоке владельца. Заимствовать
 * state до завершения и присоединения потока редактором. */
void run(void *state);
}
#endif

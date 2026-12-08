/* Copyright (c) 2026 bhgv
 * EN: Native guest state shared by Test Movie and Debug Movie on their VM owner's thread.
 * RU: Состояние ролика для Test Movie и Debug Movie в потоке владельца VM.
 */
#ifndef FVM_PAIRED_MOVIE_GUEST_HPP
#define FVM_PAIRED_MOVIE_GUEST_HPP
#include "player_preview_bytes.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/movieclip.h"
#include "flashvm/mouse.h"

#define FVM_PAIRED_TRACE_BYTES 2048U /* Counted UTF-8 output retained by one movie. */


/* [GC:] EN: Own the guest heap, display and trace. No managed reference leaves this owner.
 * RU: Владеть кучей гостя, изображением и журналом. Ссылки не покидают этого владельца. */
struct PairedMovieGuest
{
    FVM_Runtime *runtime;                     /* Owned guest runtime. */
    FVM_Context *context;                     /* Owned guest context, zero after close. */
    FVM_Object *root;                          /* Borrowed timeline root of context. */
    FVM_RasterSurface surface;                 /* Raster dimensions and temporary pixel pointer. */
    FVM_Affine viewport;                       /* Stage-origin translation in pixels. */
    fvm_detail::vector<unsigned char> pixels;  /* Owned, most recent render in straight RGBA. */
    char trace[FVM_PAIRED_TRACE_BYTES];        /* Counted guest output. */
    size_t trace_size;                         /* Valid output bytes. */
    unsigned long trace_revision;              /* Changes only when Trace appends text. */

    PairedMovieGuest();                        /* Start without any native or managed handles. */
    ~PairedMovieGuest();                       /* Destroy on the thread that opened the guest. */

    /* EN: Prepare an ordinary VM using a borrowed complete SWF and copied dispatch policy.
     * RU: Подготовить штатную VM из готового SWF с заданным режимом исполнения. */
    bool open(const fvm_detail::vector<unsigned char> &, FVM_ExecutionMode);

    /* EN: Destroy the exact guest. Repeated closure is harmless.
     * RU: Освободить ресурсы ролика. Повторное закрытие безопасно. */
    void close();

    /* EN: Poll timers and advance one frame, propagating guest errors to the owner.
     * RU: Опросить таймеры и продвинуть кадр, передав ошибки владельцу. */
    FVM_Result advance();

    /* EN: Dispatch one already validated transition in surface coordinates.
     * RU: Передать проверенное событие указателя в координатах поверхности. */
    bool pointer(FVM_MouseEventType phase, double x, double y);

    /* EN: Render into pixels between guest calls. May invoke rendering callbacks.
     * RU: Отрисовать в pixels между вызовами. Возможны вызовы отрисовки. */
    FVM_Result render();

private:
    PairedMovieGuest(const PairedMovieGuest &);              /* Unique native ownership. */
    PairedMovieGuest &operator=(const PairedMovieGuest &);   /* No copies across VM threads. */
};


/* [GC:] EN: Publish an owned copy of straight RGBA and advance the editor image revision.
 * RU: Опубликовать копию RGBA и сменить ревизию изображения редактора. */
FVM_Result fvm_paired_movie_pixels(FVM_Context *, FVM_Object *, unsigned, unsigned,
    const fvm_detail::vector<unsigned char> &);


/* [GC:] EN: Copy counted guest text into a named property of the rooted editor handle.
 * RU: Скопировать текст гостя с длиной в свойство удерживаемого дескриптора редактора. */
FVM_Result fvm_paired_movie_text(FVM_Context *, FVM_Object *, const char *name, const char *, size_t);


/* [GC:] EN: Register the debug guest factory on input, rooted in context.
 * RU: Установить фабрику отлаживаемого гостя на input с корнем в context. */
FVM_Result fvm_paired_debug_movie_install(FVM_Context *context, FVM_Object *input);
#endif

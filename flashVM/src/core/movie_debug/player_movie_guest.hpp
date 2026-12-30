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

struct FVM_PreviewLayers; /* Detached layer cache. */
struct FVM_MovieRaster;   /* Detached debugger recording. */

/* EN: Render a borrowed VM root into an owned bitmap on its owner thread.
 * RU: Рисовать заимствованный корень VM в собственный растр потока-владельца. */
struct PairedMovieView
{
    FVM_Context *context;                     /* Borrowed rendering context. */
    FVM_Object *root;                         /* Borrowed module root. */
    FVM_RasterSurface surface;                /* Raster dimensions and temporary pixel pointer. */
    FVM_Affine viewport;                      /* Stage origin and scale in pixels. */
    fvm_detail::vector<unsigned char> pixels; /* Owned straight RGBA. */
    FVM_PreviewLayers *layers;                 /* Owned cache, nullable for exact rendering. */
    bool moving;                               /* Detached interpolation admitted by the last capture. */

    /* EN: Prepare an empty borrowed view. / RU: Подготовить пустой заимствованный вид. */
    PairedMovieView();
    ~PairedMovieView();

    /* EN: Prepare an optional layer cache on the guest VM thread.
     * RU: Подготовить необязательный кэш слоёв в потоке VM гостя. */
    void enable_layers();

    /* EN: Render between VM calls. May invoke getters.
     * RU: Отрисовать между вызовами VM. Возможны вызовы getter. */
    FVM_Result render();


    /* EN: Record the stage at background for debugger picking. If track is
     * true, also keep detached tiles. On success out receives the recording.
     * RU: Записать сцену с фоном background для выбора в отладчике. При track
     * также сохранить независимые плитки. При успехе передать запись в out. */
    FVM_Result capture_debug(FVM_RasterColor background, FVM_MovieRaster **out, bool track);


    /* EN: Forget cached poses after a debugger stop. / RU: Забыть сохранённые позы при остановке. */
    void reset_motion();

    /* EN: Render only the retained tiles for a fraction of an authored transition.
     * RU: Нарисовать только сохранённые плитки для доли перехода таймлайна. */
    FVM_Result sample(double fraction);
};


/* EN: Own a copy of the owner's configured default face for transfer.
 * RU: Владеть копией основного шрифта владельца для передачи. */
struct PairedMovieFont
{
    fvm_detail::string name;                 /* Empty if the owner has no default face. */
    fvm_detail::vector<unsigned char> bytes; /* Private serialized font data. */
    long index;                             /* Collection index, used only with bytes. */

    /* EN: Copy from the source context on its owner thread. May allocate.
     * RU: Скопировать шрифт в потоке владельца контекста. Возможно выделение памяти. */
    void capture(const FVM_Context &owner);
};


/* [GC:] EN: Own the guest heap, display and trace. No managed reference leaves this owner.
 * RU: Владеть кучей гостя, изображением и журналом. Ссылки не покидают этого владельца. */
struct PairedMovieGuest : PairedMovieView
{
    FVM_Runtime *runtime;                      /* Owned guest runtime. */
    char trace[FVM_PAIRED_TRACE_BYTES];        /* Counted guest output. */
    size_t trace_size;                         /* Valid output bytes. */
    unsigned long trace_revision;              /* Changes only when Trace appends text. */

    PairedMovieGuest();                        /* Start without any native or managed handles. */
    ~PairedMovieGuest();                       /* Destroy on the thread that opened the guest. */

    /* EN: Start a VM from the borrowed SWF bytes, dispatch mode and font snapshot.
     * Register the face in the guest before it executes. Return false on startup failure.
     * RU: Запустить VM из байтов SWF с заданным режимом и снимком шрифта.
     * Зарегистрировать шрифт до начала исполнения. При ошибке запуска вернуть false. */
    bool open(const fvm_detail::vector<unsigned char> &, FVM_ExecutionMode, const PairedMovieFont &);

    /* EN: Destroy the exact guest. Repeated closure is harmless.
     * RU: Освободить ресурсы ролика. Повторное закрытие безопасно. */
    void close();

    /* EN: Poll timers and advance one frame, propagating guest errors to the owner.
     * RU: Опросить таймеры и продвинуть кадр, передав ошибки владельцу. */
    FVM_Result advance();

    /* EN: Dispatch one already validated transition in surface coordinates.
     * RU: Передать проверенное событие указателя в координатах поверхности. */
    bool pointer(FVM_MouseEventType phase, double x, double y);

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


// EN: Install the debugger factory on the borrowed terminal in the owning context.
// RU: Установить создание отладчика на заимствованном терминале контекста-владельца.
FVM_Result fvm_paired_debug_terminal_install(FVM_Context *context, FVM_Object *terminal);


// EN: Return the permitted callback for a rooted debug guest method name, or null.
// RU: Вернуть разрешённую функцию удерживаемого метода гостя по имени либо null.
FVM_NativeFunction fvm_paired_debug_movie_callback(const char *name);
#endif

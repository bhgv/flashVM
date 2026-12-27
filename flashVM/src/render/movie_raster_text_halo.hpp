/* Copyright (c) 2026 bhgv
 * EN: Detached, bounded text viewport lookahead.
 * RU: Независимая ограниченная подготовка областей текста вне экрана.
 */
#ifndef FVM_MOVIE_RASTER_TEXT_HALO_HPP
#define FVM_MOVIE_RASTER_TEXT_HALO_HPP /* Native text lookahead declarations. */
#include "flashvm/render_queue.h"
#include "flashvm/standard_text.h"
#include "../details/vector.hpp"


#define FVM_TEXT_HALO_SCREENS 3U /* Number of neighboring viewports along each direction. */
#define FVM_TEXT_HALO_PAGES (4U * FVM_TEXT_HALO_SCREENS) /* Both directions on each axis. */
#define FVM_TEXT_HALO_MAX_INKS 32U /* Limit lookahead work for complex rich-text palettes. */

struct FVM_TextLayout;
struct FVM_RasterCache;


/* EN: Exact grouping of glyphs painted in one ink pass.
 * RU: Точная группировка глифов, которые рисуются одним проходом цвета. */
struct FVM_TextHaloInk
{
    unsigned long key;                         /* Owner-only identity of ink and decoration mode. */
    fvm_detail::vector<FVM_TextPathRange> runs; /* Sorted, copied source ranges in UTF-8 bytes. */
};


/* EN: Borrow the layout/cache until submission; the worker retains both on success.
 * RU: Заимствовать раскладку и кэш до отправки; при успехе задача удерживает оба. */
struct FVM_TextHalo
{
    FVM_TextLayout *layout;                           /* Fully built, immutable glyph layout. */
    FVM_RasterCache *cache;                           /* Native cache for the upcoming viewport. */
    FVM_Affine world;                                 /* Field-to-raster transform. */
    fvm_detail::vector<FVM_TextHaloInk> inks;         /* Empty for uniform ink. */
    FVM_TextFieldScrollInfo pages[FVM_TEXT_HALO_PAGES]; /* Candidate viewport poses. */
    unsigned count;                                   /* Number of initialized poses. */
    unsigned width, height;                           /* Bounds of the destination raster. */
    double line_shift;                                /* Uniform horizontal margin in field pixels. */
    bool antialias;                                   /* Coverage mode used by the foreground. */
};


/* EN: Schedule immutable lookahead on this context's dedicated native worker.
 * RU: Поставить неизменяемые снимки на отдельный рабочий поток контекста. */
FVM_Result fvm_text_halo_submit(FVM_RenderQueue **queue, const FVM_TextHalo &source);


/* EN: Retire a completed lookahead. wait is reserved for explicit tests.
 * RU: Освободить завершённую задачу подготовки. Ожидание предназначено для проверок. */
FVM_Result fvm_text_halo_retire(FVM_RenderQueue *queue, bool wait);
#endif

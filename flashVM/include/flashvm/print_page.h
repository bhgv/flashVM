/* Copyright (c) 2026 bhgv
 * EN: Portable vector page snapshots for the Player 9 print callback.
 * RU: Переносимые снимки векторных страниц для обработчика печати Player 9.
 */
#ifndef FLASHVM_PRINT_PAGE_H
#define FLASHVM_PRINT_PAGE_H /* Vector spool API / API буфера векторных страниц. */
#include "movieclip.h"
#include "player9.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PRINT_MAX_PAINTS 16384UL    /* Paints per snapshot / Число отрисовок на страницу. */
#define FVM_PRINT_MAX_COMMANDS 262144UL /* Total path verbs / Общий предел команд путей. */

typedef struct FVM_PrintPage FVM_PrintPage; /* Host-owned native copy / Нативная копия хоста. */


/* EN: Page geometry in points. The host clips to the supplied rectangle at (0,0).
 * RU: Геометрия страницы в пунктах. Хост ограничивает вывод прямоугольником от (0,0). */
typedef struct FVM_PrintPageInfo
{
    size_t struct_size;       /* Set before capture / Задать перед захватом. */
    unsigned int paper_width; /* Sheet width / Ширина листа. */
    unsigned int paper_height;/* Sheet height / Высота листа. */
    unsigned int page_width;  /* Printable width / Ширина области печати. */
    unsigned int page_height; /* Printable height / Высота области печати. */
    int landscape;            /* Nonzero for landscape / Альбомная ориентация. */
    double clip_width;        /* Effective output width / Ширина отсечения. */
    double clip_height;       /* Effective output height / Высота отсечения. */
    size_t paints;            /* Captured solid contours / Одноцветные контуры. */
    size_t commands;          /* Total path commands / Всего команд путей. */
} FVM_PrintPageInfo;


/* [GC:] EN: During FVM_PLAYER9_PRINT_PAGE on the owner thread, pass context,
 * count and args unmodified. On success write info and a new snapshot to out.
 * Bitmap requests, non-current frames and unsupported paints return UNSUPPORTED.
 * Invalid parameters or geometry return INVALID_ARGUMENT. Errors leave outputs intact.
 * RU: В FVM_PLAYER9_PRINT_PAGE у владельца передать исходные context, count и args.
 * При успехе записать геометрию info и новый снимок out. Растр, выбор кадра и
 * недоступные стили дают UNSUPPORTED, неверные аргументы или геометрия —
 * INVALID_ARGUMENT. При ошибке выходы не меняются. */
FVM_API FVM_Result fvm_print_page_capture(FVM_Context *context, size_t count,
    const FVM_Value *args, FVM_PrintPageInfo *info, FVM_PrintPage **out);


/* EN: Visit page paths in painter order on any thread with the borrowed sink and
 * userdata. Paths remain owned by page. Stop on first sink failure. No VM access.
 * RU: Обойти пути page по порядку в любом потоке с заимствованными sink и userdata.
 * Владельцем путей остаётся page. Остановка при первой ошибке sink. Без вызова VM. */
FVM_API FVM_Result fvm_print_page_replay(const FVM_PrintPage *page, FVM_MoviePathSink sink, void *userdata);


/* EN: Free page after all readers finish. Null is allowed. No VM required.
 * RU: Удалить page после завершения чтения. Допустим ноль. VM не требуется. */
FVM_API void fvm_print_page_destroy(FVM_PrintPage *page);

#ifdef __cplusplus
}
#endif
#endif

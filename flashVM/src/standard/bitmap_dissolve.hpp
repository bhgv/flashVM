/* Copyright (c) 2026 bhgv
 * EN: Stage BitmapData dissolve pixels and return the continuation seed.
 * RU: Подготовить пиксели растворения BitmapData и вернуть состояние продолжения.
 */
#ifndef FVM_BITMAP_DISSOLVE_HPP
#define FVM_BITMAP_DISSOLVE_HPP /* Include guard for pixel dissolve integration. */
#include "../core/runtime.hpp"
#include "bitmap_region.hpp"


/* [GC:] EN: One local operation on rooted bitmaps. Keep the output private
 * until the caller has also secured the return value.
 * RU: Одна операция над удерживаемыми растрами. Скрывать новые пиксели
 * до успешного выделения возвращаемого значения. */
struct FVM_BitmapDissolve
{
    FVM_BitmapRegion region; /* [GC:] Borrowed source / Удерживаемый источник. */
    fvm_detail::vector<unsigned char> pixels; /* Staged RGBA / Новые пиксели RGBA. */
    double next; /* Continuation or -1 on invalid geometry / Продолжение или -1 при отказе. */


    /* [GC:] EN: Clip, check the scratch budget and prepare an atomic write.
     * RU: Отсечь область, проверить бюджет и подготовить атомарную запись. */
    FVM_Result stage(FVM_Context *c, FVM_Object *self, double seed, double count, double color,
        bool use_default, size_t budget, FVM_ExecutionWorkScope &work);


    /* [GC:] EN: Copy staged rows to the same target without allocation or callbacks.
     * RU: Скопировать готовые строки в тот же растр без выделений и обратных вызовов. */
    void apply(FVM_BitmapState &target) const;
};



/* [GC:] EN: Coerce rooted legacy arguments and publish pixels atomically.
 * RU: Привести удерживаемые аргументы прежнего API и опубликовать пиксели атомарно. */
FVM_Result fvm_bitmap_pixel_dissolve(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Dissolve from rooted, already coerced AVM2 arguments. Explicit zero
 * pixels uses the same default as omission. The return value is the next seed.
 * RU: Выполнить растворение по удерживаемым и уже приведённым аргументам AVM2.
 * Явный ноль пикселей использует значение по умолчанию. Вернуть новое состояние. */
FVM_Result fvm_bitmap_pixel_dissolve_avm2(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *);
#endif

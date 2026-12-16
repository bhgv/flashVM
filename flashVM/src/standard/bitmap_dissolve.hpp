/* Copyright (c) 2026 bhgv
 * EN: Stage BitmapData dissolve pixels and return the continuation seed.
 * RU: Подготовить пиксели растворения BitmapData и вернуть состояние продолжения.
 */
#ifndef FVM_BITMAP_DISSOLVE_HPP
#define FVM_BITMAP_DISSOLVE_HPP /* Include guard for pixel dissolve integration. */
#include "../core/runtime.hpp"


/* [GC:] EN: Coerce rooted legacy arguments and publish pixels atomically.
 * RU: Привести удерживаемые аргументы прежнего API и опубликовать пиксели атомарно. */
FVM_Result fvm_bitmap_pixel_dissolve(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Dissolve from rooted, already coerced AVM2 arguments. Explicit zero
 * pixels uses the same default as omission. The return value is the next seed.
 * RU: Выполнить растворение по удерживаемым и уже приведённым аргументам AVM2.
 * Явный ноль пикселей использует значение по умолчанию. Вернуть новое состояние. */
FVM_Result fvm_bitmap_pixel_dissolve_avm2(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *);
#endif

/* Copyright (c) 2026 bhgv
 * EN: Private stage registry for independent numbered AVM1 movie roots.
 * RU: Закрытый реестр отдельных нумерованных корней сцены AVM1.
 */
#ifndef FVM_MOVIECLIP_LEVELS_HPP
#define FVM_MOVIECLIP_LEVELS_HPP /* Owner-thread movie-level declarations. */
#include "../core/runtime.hpp"

#define FVM_MOVIECLIP_LEVEL_MAX 2147483647UL /* Largest nonnegative signed AVM1 level. */
#define FVM_MOVIECLIP_LEVEL_KEY "avm1_level" /* Private level number preserved on content replacement. */
#define FVM_MOVIECLIP_LEVEL_VISIBLE_KEY "avm1_level_visible" /* Level published by a start event. */

namespace fvm_movieclip_levels
{

/* EN: Parse a counted _levelN name with the caller's case sensitivity.
 * RU: Разобрать имя _levelN длины size с заданной чувствительностью к регистру. */
bool name(const char *text, size_t size, bool sensitive, unsigned long &level);


/* [GC:] EN: Borrow the published root for level or return null if it is absent.
 * RU: Заимствовать опубликованный корень level или вернуть null. */
FVM_Object *lookup(FVM_Context *context, unsigned long level);


/* [GC:] EN: Borrow the level root visible to scripts and display traversal.
 * RU: Заимствовать корень уровня, доступный скриптам и обходу сцены. */
FVM_Object *published(FVM_Context *context, unsigned long level);


/* [GC:] EN: Create or find a level target. Set created for a newly reserved root.
 * RU: Создать или найти цель level. В created отметить новый корень. */
FVM_Result reserve(FVM_Context *context, unsigned long level, FVM_Object *&clip, bool &created);


/* [GC:] EN: Forget the registry entry for clip if it is still the specified level root.
 * RU: Удалить запись, если clip по-прежнему является корнем указанного уровня. */
void forget(FVM_Context *context, unsigned long level, FVM_Object *clip);


/* [GC:] EN: Capture the active levels above root in ascending display order.
 * The caller holds the native barrier for the borrowed entries.
 * RU: Снять снимок уровней сцены над root в порядке отображения.
 * Заимствованные записи требуют нативного барьера у вызывающего. */
void snapshot(FVM_Context *context, FVM_Object *root, fvm_detail::vector<FVM_Object *> &out);
}
#endif

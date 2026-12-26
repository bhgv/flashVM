/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native TextBlock line-chain operations on the context owner thread.
 * RU: Нативные операции цепочки строк TextBlock в потоке владельца контекста.
 */
#ifndef FVM_AVM2_FTE_LINE_CHAIN_H
#define FVM_AVM2_FTE_LINE_CHAIN_H
#include "flashvm/value.h"
#define FVM_FTE_MAX_LINE_WIDTH 1000000.0

#ifdef __cplusplus
extern "C" {
#endif
struct FVM_AVM2Movie;

/* [GC:] EN: Borrow rooted block/previous; null previous starts at index zero.
 * Publish a real display node or null; failures leave chain/out unchanged.
 * RU: Заимствовать удерживаемые блок/предыдущую строку; null начинает с нуля.
 * Опубликовать узел сцены или null; при ошибке цепочка и out неизменны. */
FVM_Result fvm_fte_create_text_line(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *block, FVM_Object *previous, double width, double offset, int fit, FVM_Value *out);

/* [GC:] EN: Release an inclusive rooted range; following lines become invalid.
 * RU: Освободить включительный удерживаемый диапазон; последующие строки недействительны. */
FVM_Result fvm_fte_release_lines(FVM_Context *context, FVM_Object *block,
    FVM_Object *first, FVM_Object *last);

/* [GC:] EN: Lookup an already composed valid line by a UTF-16 index.
 * RU: Найти уже скомпонованную действительную строку по индексу UTF-16. */
FVM_Result fvm_fte_line_at_char(FVM_Context *context, FVM_Object *block, long index, FVM_Value *out);
/* [GC:] EN: Set validity of a rooted owner-local line from a counted String.
 * User invalidation is reversible, runtime invalidation is not. STATIC detaches
 * the line and discards its atom table, retaining painted outlines. Null and
 * POSSIBLY_INVALID reject. Custom text is copied into context storage.
 * RU: Установить validity удерживаемой локальной строки из String с длиной.
 * Пользовательское состояние обратимо, нативная инвалидизация — нет. STATIC
 * отсоединяет строку и таблицу атомов, сохраняя контуры. Null и POSSIBLY_INVALID
 * отклоняются. Пользовательская строка копируется в память контекста. */
FVM_Result fvm_fte_set_line_validity(FVM_Context *context, FVM_Object *line, const FVM_Value *value);
#ifdef __cplusplus
}
#endif
#endif

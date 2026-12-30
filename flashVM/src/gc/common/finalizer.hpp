/* Copyright (c) 2026 bhgv
 * [GC:] EN: Distinguish actual finalizer dispatch from clearing an empty finalizer slot.
 * RU: Отличать вызов финализатора от обработки пустого слота финализации.
 */
#ifndef FVM_GC_FINALIZER_HPP
#define FVM_GC_FINALIZER_HPP
#include "flashvm/flashvm.h"


/* [GC:] EN: On the VM owner, finalize object and set dispatched when a native or
 * script callback may have published references. Return the finalizer's status.
 * RU: Финализировать object у владельца VM и установить dispatched, если нативный
 * или сценарный вызов мог опубликовать ссылки. Вернуть статус финализации. */
extern "C" FVM_Result fvm_gc_finalize(FVM_Context *context, FVM_Object *object, bool *dispatched);

#endif

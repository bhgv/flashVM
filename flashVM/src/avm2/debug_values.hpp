/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read raw declared ABC fields for read-only debugging.
 * RU: Читать данные объявленных полей ABC для отладки без записи.
 */
#ifndef FVM_AVM2_DEBUG_VALUES_HPP
#define FVM_AVM2_DEBUG_VALUES_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{

/* [GC:] EN: Read a counted public member on rooted receiver into out.
 * Return NOT_FOUND for an absent trait and UNSUPPORTED for an opaque value.
 * RU: Прочитать открытый член по имени name длиной size у удерживаемого
 * receiver. Вернуть NOT_FOUND для отсутствующего члена и UNSUPPORTED
 * для значения, чтение которого требует выполнения кода. */
FVM_Result debug_declared_field(FVM_Object &receiver, const char *name, size_t size, FVM_Value &out);
}
#endif

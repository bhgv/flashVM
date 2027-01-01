/* Copyright (c) 2026 bhgv
 * [GC:] EN: Internal checked storage operations used by FRE entry points.
 * RU: Закрытые проверяемые операции хранилища для входов FRE.
 */
#ifndef FVM_FRE_COLLECTIONS_HPP
#define FVM_FRE_COLLECTIONS_HPP /* Private header / Внутренний заголовок. */
#include "fre_frame.hpp"
#include "../avm2/vector_value.hpp"
#include "../core/runtime.hpp"

namespace fvm_fre_collections
{


/* EN: Recognize a native method without dispatching own alternate descriptors
 * or a prototype chain. Plain ByteArray and Vector instances have no prototype.
 * RU: Распознать встроенный метод без вызова альтернативных дескрипторов или
 * цепочки прототипов. Обычные ByteArray и Vector не имеют прототипа. */
inline bool direct_method(const FVM_Object &object, const char *name)
{
    return !object.prototype && !object.metatable && !object.properties.get(name) &&
        !object.accessors.get_entry(name) && !object.watchers.get_entry(name) &&
        object.methods.find(name) == object.methods.end();
}


/* EN: Translate native status without an AS exception.
 * RU: Преобразовать статус без создания исключения AS. */
FREResult result(FVM_Result status);


/* [GC:] EN: Borrow a native collection from token, returning logical length.
 * RU: Заимствовать локальную коллекцию token, вернуть логическую длину. */
FREResult resolve(FREObject token, FVM_Object *&array, fvm_avm2::VectorValue *&vector, uint32_t &length);


/* EN: Refuse alternate descriptors; readonly prevents writes, not reads.
 * RU: Отклонить альтернативные дескрипторы; readonly блокирует запись. */
FREResult index_policy(FVM_Object &array, const char *name, bool write);


/* EN: Write a never-valid token in out. RU: Выдать недействительный токен. */
FREResult missing(FREObject *out);


/* EN: Check exact representable element type. RU: Проверить точный тип элемента. */
bool matches(FVM_Context *owner, fvm_avm2::Type type, const FVM_Value &value);


/* EN: Require an exact uint Number and return the validated length.
 * RU: Проверить точное значение Number в диапазоне uint и вернуть длину. */
FREResult vector_length(const FVM_Value &value, uint32_t &length);


/* [GC:] EN: Resize vector from frame budget, leaving reserved bytes for a pending value.
 * RU: Изменить длину vector из бюджета frame, сохранив reserved байтов для новой ячейки. */
FREResult resize_vector(fvm_fre::Frame &frame, fvm_avm2::VectorValue &vector, uint32_t length, size_t reserved);


/* [GC:] EN: Change sparse length with preflight checks of affected slots.
 * RU: Изменить разреженную длину с предварительной проверкой затронутых ячеек. */
FREResult resize_array(FVM_Object &array, uint32_t prior, uint32_t length);


/* [GC:] EN: Prepare value for VM storage if cost fits frame. No budget debit on failure.
 * RU: Подготовить value для VM при достаточном cost. При отказе бюджет не расходуется. */
FREResult retain_value(fvm_fre::Frame &frame, FVM_Value &value, size_t cost);
}
#endif

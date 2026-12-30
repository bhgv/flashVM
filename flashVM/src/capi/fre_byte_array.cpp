/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage a fixed-size edit of a caller-rooted AVM2 ByteArray. No
 * VM storage pointer or arena lock crosses into the extension. The owning
 * callback frame discards unfinished writes on every exceptional exit.
 * RU: Подготовить правку ByteArray AVM2, удерживаемого вызывающим, без
 * изменения размера. Расширение не получает адрес памяти VM или блокировку
 * арены. При исключении кадр обработчика удаляет незавершённые изменения.
 */
#include "fre_frame.hpp"
#include "../avm2/byte_array.hpp"
#include <cstring>
#include <new>


namespace fvm_fre
{


/* [GC:] EN/RU: Contract in fre_frame.hpp. / Договор в fre_frame.hpp. */
bool byte_argument(FVM_Context *owner, const FVM_Value &value)
{
    return fvm_avm2::byte_array(owner, value) != 0;
}
}


namespace
{


/* [GC:] EN: Resolve an owner-local, complete array from entry. Exclude worker
 * storage and private URLStream prefixes at both acquisition and writeback.
 * RU: Найти в entry полный локальный массив владельца. Отказать общей памяти
 * Worker и внутренним префиксам URLStream при захвате и при записи. */
fvm_avm2::ByteArray *local_array(const FVM_Value &entry)
{
    fvm_avm2::ByteArray *array = fvm_avm2::byte_array(fvm_fre::current->owner, entry);
    return array && !array->shared() && array->read_end == static_cast<size_t>(-1) ? array : 0;
}
}


/* [GC:] EN: Give the callback a writable copy of object in out, counting
 * its bytes against this frame until release. Publish only after allocation.
 * RU: Выдать обработчику изменяемую копию object в out, учесть её байты
 * в бюджете кадра до освобождения. Публиковать только после выделения. */
extern "C" FREResult FREAcquireByteArray(FREObject object, FREByteArray *out)
{
    fvm_fre::Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!out)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = frame->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    if (entry->type != FVM_VALUE_OBJECT || !fvm_fre::byte_argument(frame->owner, *entry))
    {
        return FRE_TYPE_MISMATCH;
    }
    fvm_avm2::ByteArray *array = local_array(*entry);
    if (!array)
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t size = array->data.size();
    if (size > frame->available || size > static_cast<uint32_t>(-1))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    uint8_t *copy = 0;
    if (size)
    {
        copy = new (std::nothrow) uint8_t[size];
        if (!copy)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        std::memcpy(copy, array->data.begin(), size);
    }
    frame->acquired = object;
    frame->scratch = copy;
    frame->extent = size;
    frame->available -= size;
    out->length = static_cast<uint32_t>(size);
    out->bytes = copy;
    return FRE_OK;
}


/* [GC:] EN: Match the exact acquired token, including when two arguments
 * alias one array. Recheck attachment and size before touching its data.
 * RU: Сверить точный токен захвата, даже если два аргумента указывают на
 * один массив. До записи повторно проверить привязку и длину. */
extern "C" FREResult FREReleaseByteArray(FREObject object)
{
    fvm_fre::Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    const FVM_Value *entry = frame->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    if (entry->type != FVM_VALUE_OBJECT || !fvm_fre::byte_argument(frame->owner, *entry))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (object != frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    fvm_avm2::ByteArray *array = local_array(*entry);
    if (!array || array->data.size() != frame->extent)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (frame->extent)
    {
        std::memcpy(array->data.begin(), frame->scratch, frame->extent);
    }
    delete[] frame->scratch;
    frame->scratch = 0;
    frame->available += frame->extent;
    frame->extent = 0;
    frame->acquired = 0;
    return FRE_OK;
}

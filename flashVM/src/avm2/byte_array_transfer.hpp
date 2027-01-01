/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared range checks and commit for local ByteArray readBytes
 * and writeBytes in AVM2 and FRE. Backing scopes belong to the caller.
 * RU: Общая проверка и перенос локальных данных ByteArray для readBytes
 * и writeBytes в AVM2 и FRE. Области заимствования удерживает вызывающий.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_TRANSFER_HPP
#define FVM_AVM2_BYTE_ARRAY_TRANSFER_HPP
#include "byte_array.hpp"
#include "../core/numeric_constants.h"
#include "flashvm/acceleration.h"
#include <algorithm>

namespace fvm_avm2
{


/* EN: Capture offsets, never raw pointers, before a possibly aliasing resize.
 * RU: Сохранить смещения до изменения размера, в том числе при самокопировании. */
struct ByteTransfer
{
    ByteArray &receiver;       /* Cursor to advance / Перемещаемый курсор. */
    ByteArray &source;         /* Borrowed input / Заимствованный источник. */
    ByteArray &target;         /* Borrowed output / Заимствованный приёмник. */
    const bool reading;        /* readBytes direction / Направление readBytes. */
    const size_t start;        /* First source byte / Первый байт источника. */
    const size_t destination;  /* Output offset / Смещение результата. */
    const size_t available;    /* Readable span / Доступный диапазон. */
    const size_t amount;       /* Requested length / Длина переноса. */


    /* EN: Offset addresses the other array. Zero length selects all remaining
     * source bytes. Both arrays are local, rooted by the caller and may alias.
     * RU: Смещение относится к другому массиву. Нулевая длина выбирает остаток
     * источника. Оба массива локальны, удерживаются вызывающим и могут совпадать. */
    ByteTransfer(ByteArray &bytes, ByteArray &other, bool read, size_t offset, size_t length) :
        receiver(bytes), source(read ? bytes : other), target(read ? other : bytes), reading(read),
        start(read ? bytes.position : std::min(offset, source.data.size())),
        destination(read ? offset : bytes.position),
        available(read ? bytes.available() : source.data.size()-start),
        amount(length ? length : available)
    {
    }


    /* EN: Check both spans before adding count to a uint32 position.
     * RU: Проверить диапазоны до прибавления длины к позиции uint32. */
    bool valid() const
    {
        return amount <= available && amount <= FVM_UINT32_MASK-destination;
    }


    /* EN: After a successful capacity check and any required resize, use
     * the runtime's overlap-aware copy. Clamp a distinct read destination
     * cursor only on expansion. Do not retain any pointer across this call.
     * RU: После проверки ёмкости и увеличения массива скопировать с учётом
     * перекрытия. При чтении ограничить курсор отдельного приёмника только
     * после роста. Указатели не сохранять. */
    FVM_Result commit(FVM_Runtime *runtime, bool grew) const
    {
        if (amount)
        {
            const FVM_Result status = fvm_runtime_copy_bytes(runtime,
                target.data.begin()+destination, source.data.begin()+start, amount);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (grew && reading && &source != &target)
        {
            target.position = std::min(target.position, target.data.size());
        }
        receiver.position += amount;
        return FVM_OK;
    }
};
}
#endif

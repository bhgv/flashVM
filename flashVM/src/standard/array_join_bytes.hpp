/* Copyright (c) 2027 bhgv
 * EN: Append counted strings during Array.join without per-byte vector growth.
 * RU: Добавлять строки в Array.join без поэлементного расширения массива.
 */
#ifndef FVM_ARRAY_JOIN_BYTES_HPP
#define FVM_ARRAY_JOIN_BYTES_HPP /* Private Array.join helper / Внутренний помощник Array.join. */
#include "array_work.hpp"
#include "../core/string_internal.hpp"
#include <cstring>


/* EN: Charge the same bytes and cancellation polls as the scalar loop.
 * Reserve geometrically, then copy the entire counted (possibly NUL-containing)
 * string. Nothing is published until the caller finishes the join.
 * RU: Учесть те же байты и проверки отмены, что в скалярном цикле.
 * Расти геометрически, копировать строку с явной длиной, включая NUL.
 * До завершения join вызывающий не публикует временный массив. */
static inline FVM_Result fvm_array_join_append(FVM_ArrayWorkScope &work,
                                               fvm_detail::vector<char> &bytes,
                                               const FVM_Value &text)
{
    const size_t count = fvm_string_size(text);
    const size_t start = bytes.size();
    if (count > static_cast<size_t>(-1)-1-start)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = work.step(count);
    if (result != FVM_OK || !count)
    {
        return result;
    }
    const size_t end = start+count;
    if (end > bytes.capacity())
    {
        const size_t capacity = bytes.capacity();
        size_t next = capacity < 8 ? 8 : capacity;
        if (capacity && next <= static_cast<size_t>(-1)/2)
        {
            next *= 2;
        }
        bytes.reserve(next < end ? end : next);
    }
    bytes.resize(end);
    std::memcpy(bytes.begin()+start,text.string,count);
    return FVM_OK;
}
#endif

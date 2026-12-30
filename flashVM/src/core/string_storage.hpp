/* Copyright (c) 2026 bhgv
 * EN: Track owned string storage and bounded decoded views on the context owner.
 * RU: Учитывать строки и ограниченный кэш их декодированных видов у владельца контекста.
 */
#ifndef FVM_STRING_STORAGE_HPP
#define FVM_STRING_STORAGE_HPP /* Private context string storage. */

#include "flashvm/value.h"
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"
#include "../gc/common/string_pages.hpp"

#define FVM_STRING_READ_SLOTS 4U             /* Recent long strings decoded on each VM owner. */
#define FVM_STRING_READ_MIN_BYTES 96U        /* Short operands bypass the cache. */
#define FVM_STRING_READ_MAX_BYTES 1048576U   /* Maximum input payload in one cache entry. */

typedef fvm_detail::map<size_t, size_t>::entry FVM_StringIndexEntry; /* Address and descriptor position. */


/* [GC:] EN: Describe a buffer released by the enclosing context.
 * RU: Описать буфер, который освобождает контекст. */
struct FVM_ContextString
{
    char *data;    /* Context-owned bytes, with a final terminator. */
    size_t length; /* Payload bytes, including any embedded NUL. */
    size_t units;  /* Validated UTF-16 length, or SIZE_MAX until first measured. */
    size_t *slot;  /* Stable address-map value, null in a worker snapshot. */


    /* [GC:] EN: Initialize an unused descriptor without a buffer.
     * RU: Инициализировать свободную запись без буфера. */
    FVM_ContextString() : data(0), length(0), units(static_cast<size_t>(-1)), slot(0)
    {
    }


    /* [GC:] EN: Record bytes, payload count and optional owner index position.
     * RU: Сохранить bytes, длину count и необязательную позицию в индексе владельца. */
    FVM_ContextString(char *bytes, size_t count, size_t *position = 0)
        : data(bytes), length(count), units(static_cast<size_t>(-1)), slot(position)
    {
    }
};


/* EN: Count units and remember the result for a complete immutable owned string.
 * RU: Сосчитать единицы и сохранить результат для полной неизменяемой строки текущего контекста. */
FVM_Result fvm_context_string_length(FVM_Context *context, const FVM_Value &text, size_t bytes, size_t &units);


/* [GC:] EN: Own decoded units and weakly identify their immutable source.
 * RU: Владеть декодированными единицами и слабо ссылаться на неизменяемый исходник. */
struct FVM_StringReadView
{
    const char *source;                    /* Weak allocation identity, invalidated before free. */
    size_t bytes;                          /* Exact source payload length. */
    fvm_detail::vector<unsigned int> units; /* Owned UTF-16 units, independent of source lifetime. */


    /* EN: Make an empty entry. / RU: Создать пустую запись. */
    FVM_StringReadView() : source(0), bytes(0)
    {
    }
};


/* [GC:] EN: Keep a bounded set of recent decoded strings on each context thread.
 * RU: Хранить ограниченный набор недавних декодированных строк в контексте. */
struct FVM_StringReadCache
{
    FVM_StringReadView views[FVM_STRING_READ_SLOTS]; /* Decoded immutable strings. */
    unsigned next;                                  /* Next replacement slot. */


    /* EN: Begin with empty entries. / RU: Начать с пустых записей. */
    FVM_StringReadCache() : next(0)
    {
    }


    /* [GC:] EN: Invalidate a buffer before rollback, or all buffers before sweep with null.
     * RU: Сбросить запись перед откатом или все записи перед сборкой при нулевом указателе. */
    void forget(const char *data)
    {
        for (unsigned i = 0; i < FVM_STRING_READ_SLOTS; ++i)
        {
            if (!data || views[i].source == data)
            {
                views[i].source = 0;
            }
        }
    }
};


/* [GC:] EN: Borrow the UTF-16 view of an owned long string from context. Return
 * NOT_FOUND for unsupported storage or size. Use before any callback, collection
 * or subsequent indexed lookup can replace it. Call only on the context thread.
 * RU: Заимствовать вид UTF-16 длинной строки владельца context. Для другого
 * хранилища или длины вернуть NOT_FOUND. Использовать до вызова скрипта, сборки
 * или следующего поиска, который может заменить вид. Вызывать в потоке контекста. */
FVM_Result fvm_string_read_view(FVM_Context *context, const FVM_Value &text,
                               const fvm_detail::vector<unsigned int> *&units);

#endif

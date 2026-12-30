/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded primitive handles shared by FRE initialization, function
 * calls and finalization. Each scope owns its strings even after VM teardown.
 * RU: Ограниченные по памяти примитивы для создания контекста, вызова функций
 * и финализации FRE. Копии строк принадлежат кадру даже после удаления VM.
 */
#ifndef FVM_FRE_FRAME_HPP
#define FVM_FRE_FRAME_HPP /* Private scope / Внутренняя область. */
#include "fre_values_private.hpp"
#include "flashvm/utf8.h"
#include "../details/hash_table.hpp"
#include <cstring>
#include <new>


namespace fvm_fre
{
typedef fvm_detail::map<uintptr_t, FVM_Value> Values; /* Per-call values / Значения вызова. */


/* EN: Return the primitive budget of a live owner in bytes.
 * RU: Получить бюджет примитивов действующей VM owner в байтах. */
size_t budget_for(const FVM_Context *owner);


/* [GC:] EN: Own independent primitive snapshots for one callback. The null
 * value has no token and can be returned directly by native code.
 * RU: Владеть независимыми снимками примитивов одного вызова. Для null
 * токен не нужен, нативный код может вернуть нулевой указатель. */
struct Frame
{
    Values values;        /* Owned primitive entries / Собственные записи примитивов. */
    FVM_Value null_value; /* AS null / Значение null AS. */
    size_t available;     /* Remaining logical bytes / Остаток бюджета в байтах. */


    /* EN: Prepare the null sentinel and remaining budget after argv charges.
     * RU: Подготовить значение null и остаток бюджета после учёта argv. */
    explicit Frame(size_t budget) : available(budget)
    {
        fvm_value_undefined(&null_value);
        null_value.type = FVM_VALUE_NULL;
    }


    /* EN: Drop all string copies on both normal and exceptional exits.
     * RU: Освободить копии строк при обычном выходе и при исключении. */
    ~Frame()
    {
        for (Values::iterator it = values.begin(); it != values.end(); ++it)
        {
            if (it->second.type == FVM_VALUE_STRING)
            {
                delete[] it->second.string;
            }
        }
    }


    /* EN: Resolve the object token by identity only. No caller-supplied
     * pointer is dereferenced. A missing entry indicates an invalid handle.
     * RU: Найти object только по номеру, не разыменовывая указатель извне.
     * Отсутствие записи означает недействительный дескриптор. */
    const FVM_Value *find(FREObject object) const
    {
        if (!object)
        {
            return &null_value;
        }
        Values::const_iterator it = values.find(reinterpret_cast<uintptr_t>(object));
        return it == values.end() ? 0 : &it->second;
    }


    /* EN: Copy primitive input to a fresh local token in out. Reserve counted
     * string storage with its own NUL. Keep out unchanged on any failure.
     * RU: Скопировать примитив input в новый токен out. Для строки сохранить
     * отдельный конечный ноль. При любой ошибке out остаётся прежним. */
    FREResult store(const FVM_Value &input, FREObject *out)
    {
        if (!out)
        {
            return FRE_INVALID_ARGUMENT;
        }
        if (input.type == FVM_VALUE_NULL)
        {
            *out = 0;
            return FRE_OK;
        }
        if (available < sizeof(FVM_Value))
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        FVM_Value value;
        size_t bytes = 0;
        if (input.type == FVM_VALUE_BOOLEAN)
        {
            fvm_value_boolean(&value, input.boolean != 0);
        }
        else if (input.type == FVM_VALUE_NUMBER)
        {
            fvm_value_number(&value, input.number);
        }
        else if (input.type == FVM_VALUE_STRING)
        {
            const size_t size = fvm_value_string_size(&input);
            if (size >= available - sizeof(FVM_Value))
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            if (fvm_utf8_validate(input.string, size, 0) != FVM_UTF8_OK)
            {
                return FRE_INVALID_ARGUMENT;
            }
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_STRING;
            value.string_size = size;
            bytes = size + 1;
        }
        else
        {
            return FRE_TYPE_MISMATCH;
        }
        const uintptr_t token = fvm_fre_next_token();
        if (!token)
        {
            return FRE_ILLEGAL_STATE;
        }
        char *copy = 0;
        try
        {
            if (bytes)
            {
                copy = new char[bytes];
                std::memcpy(copy, input.string, bytes - 1);
                copy[bytes - 1] = 0;
                value.string = copy;
            }
            values[token] = value;
        }
        catch (...)
        {
            delete[] copy;
            return FRE_INSUFFICIENT_MEMORY;
        }
        available -= sizeof(FVM_Value) + bytes;
        *out = reinterpret_cast<FREObject>(token);
        return FRE_OK;
    }

  private:

    /* EN: Disable copying owned string buffers. RU: Запретить копирование владельца строк. */
    Frame(const Frame &);


    /* EN: Disable assignment of the owning frame. RU: Запретить присваивание владельца строк. */
    Frame &operator=(const Frame &);
};

extern FVM_FRE_TLS Frame *current; /* Active callback on this thread / Текущий вызов потока. */


/* EN: Publish the frame to the callback thread only during native execution.
 * RU: Открыть кадр потоку вызова только на время выполнения нативного кода. */
struct Activation
{
    /* EN: Expose the borrowed frame after the reentry check.
     * RU: Установить заимствованный frame после проверки повторного входа. */
    explicit Activation(Frame &frame)
    {
        current = &frame;
    }


    /* EN: Clear the thread slot even on exceptions from the callback.
     * RU: Очистить слот потока и при исключениях обработчика. */
    ~Activation()
    {
        current = 0;
    }
};
}
#endif
